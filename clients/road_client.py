#!/usr/bin/env python3
"""The road domain's external interface, typed (contracts' Road* messages), through Theia
com's TLS gateway (theia services/com/proto/gateway.proto: Call / Stream, raw bytes).

    from road_client import RoadDomain
    rd = RoadDomain("vehicle-host:7720", certs="<ws>/dist/manifest/<machine>/certs")
    ack = rd.submit(id="c7", domain="task", verb="LANE", args_json='{"side":"LEFT"}')
    for seq, reply in rd.replies(since=0):        # reply = DESIGN.md's generic reply (dict)
        ...
    out = rd.read(tool="state", domain="task")
    rd.mark(n=1, edge="start", k0=1234, words="cut in")

TLS: the stack's staged mTLS set (theia tools/gen_dev_certs.sh, staged by `theia manifest`):
<certs>/ca.crt + client.crt + client.key. certs=None = an insecure channel (a stack with no
certs staged). Another host: `road_client.py bundle <dir>` writes the two .proto files and
the generated Python stubs into <dir>; copy it with the three cert files.

The interface (the contract owner's words): contracts system/contracts/package.art
"the ROAD DOMAIN's external interface". The domain (bond) serves RoadDomainIf and publishes
RoadReplyFeed; com's gateway allowlist names them (gateway_calls / gateway_feeds).
"""
from __future__ import annotations

import json
import os
import shutil
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
CONTRACTS = HERE.parent
THEIA_ROOT = Path(os.environ.get("THEIA_ROOT", Path.home() / "repo/theia"))
IFACE = "RoadDomainIf"
REPLY_TYPE = "system_contracts_RoadReply"


def _protos() -> "tuple[Path, Path]":
    """(contracts.proto, gateway.proto): a bundle beside this file wins, else the repos."""
    b = HERE / "road_bundle"
    if (b / "contracts.proto").is_file() and (b / "gateway.proto").is_file():
        return b / "contracts.proto", b / "gateway.proto"
    c = CONTRACTS / "proto/system/contracts/contracts.proto"
    g = THEIA_ROOT / "services/com/proto/gateway.proto"
    for p, how in ((c, "artheia gen-fc-lib system/contracts/package.art --out src --proto-out proto "
                       "--ns ara::contracts (in contracts)"), (g, "THEIA_ROOT=<theia checkout>")):
        if not p.is_file():
            raise SystemExit(f"road_client: {p} missing ({how}), or use a bundle")
    return c, g


def _stubs(out: Path | None = None):
    """Generate + import contracts_pb2, gateway_pb2, gateway_pb2_grpc (cached per process)."""
    from grpc_tools import protoc
    c, g = _protos()
    d = Path(out) if out else Path(tempfile.mkdtemp(prefix="road_client_"))
    d.mkdir(parents=True, exist_ok=True)
    for src, inc in ((c, c.parent), (g, g.parent)):
        args = ["protoc", f"-I{inc}", f"--python_out={d}", str(src)]
        if src == g:
            args.insert(2, f"--grpc_python_out={d}")
        if protoc.main(args) != 0:
            raise SystemExit(f"road_client: protoc failed on {src}")
    if out is None:
        sys.path.insert(0, str(d))
    import contracts_pb2, gateway_pb2, gateway_pb2_grpc   # noqa: E401
    return contracts_pb2, gateway_pb2, gateway_pb2_grpc


class RoadDomain:
    def __init__(self, target: str, certs: str | Path | None = None, timeout_ms: int = 2000):
        import grpc
        self.C, self.G, self.Gg = _stubs()
        if certs:
            d = Path(certs)
            creds = grpc.ssl_channel_credentials(
                root_certificates=(d / "ca.crt").read_bytes(),
                private_key=(d / "client.key").read_bytes() if (d / "client.key").is_file() else None,
                certificate_chain=(d / "client.crt").read_bytes() if (d / "client.crt").is_file() else None)
            # the dev certs name the vehicle by its cluster name; override for an IP / other name
            opts = [("grpc.ssl_target_name_override", os.environ.get("ROAD_TLS_NAME", "localhost"))]
            self.ch = grpc.secure_channel(target, creds, options=opts)
        else:
            self.ch = grpc.insecure_channel(target)
        self.stub = self.Gg.ComGatewayStub(self.ch)
        self.timeout_ms = timeout_ms

    # ---- the intent interface ----------------------------------------------------------
    def submit(self, id: str, domain: str, verb: str, args_json: str = "{}"):
        return self._call("system_contracts_RoadIntent",
                          self.C.RoadIntent(id=id, domain=domain, verb=verb, args_json=args_json),
                          self.C.RoadAck)

    def replies(self, since: int = 0):
        """Every reply after gateway seq `since`, then live (a generator; resume with the
        last seq after a reconnect). Yields (gateway seq, the reply's JSON as a dict, the
        RoadReply message)."""
        for fr in self.stub.Stream(self.G.GwStream(msg_type=REPLY_TYPE, since_seq=since)):
            r = self.C.RoadReply()
            r.ParseFromString(fr.payload)
            try:
                body = json.loads(r.json) if r.json else {}
            except json.JSONDecodeError:
                body = {"_unparsed": r.json}
            yield fr.seq, body, r

    # ---- the state / REPL interface ----------------------------------------------------
    def read(self, tool: str, domain: str = "", args_json: str = "{}"):
        return self._call("system_contracts_RoadRead",
                          self.C.RoadRead(tool=tool, domain=domain, args_json=args_json),
                          self.C.RoadReadOut)

    def mark(self, n: int, edge: str, k0: int = 0, k1: int = 0, words: str = "",
             ns0: int = 0, ns1: int = 0):
        return self._call("system_contracts_RoadMark",
                          self.C.RoadMark(n=n, edge=edge, k0=k0, k1=k1, words=words, ns0=ns0, ns1=ns1),
                          self.C.RoadAck)

    def _call(self, req_type: str, req, reply_cls):
        rep = self.stub.Call(self.G.GwCall(iface=IFACE, req_type=req_type,
                                           payload=req.SerializeToString(), timeout_ms=self.timeout_ms))
        if rep.status != 0:
            raise RuntimeError(f"gateway: status {rep.status}: {rep.error}")
        out = reply_cls()
        out.ParseFromString(rep.payload)
        return out


def main(argv: list[str]) -> int:
    if len(argv) == 2 and argv[0] == "bundle":
        d = Path(argv[1]); d.mkdir(parents=True, exist_ok=True)
        c, g = _protos()
        shutil.copy(c, d / "contracts.proto"); shutil.copy(g, d / "gateway.proto")
        shutil.copy(__file__, d / "road_client.py")
        _stubs(d)
        print(f"road_client: bundle in {d} (copy it + ca.crt/client.crt/client.key; "
              f"keep road_client.py and the protos in a dir named road_bundle beside it)")
        return 0
    print(__doc__)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
