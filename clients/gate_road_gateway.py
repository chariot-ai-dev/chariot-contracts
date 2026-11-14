#!/usr/bin/env python3
"""The P3 GATE: a scripted client over TLS through Theia com's gateway to the road domain
(the mock, mock_road_domain.py, or the real one). PASS/FAIL per check, exit 0 = all PASS.

    gate_road_gateway.py <host:port> <certs dir> [--insecure]
"""
from __future__ import annotations

import sys
import threading
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from road_client import RoadDomain   # noqa: E402


def main(argv) -> int:
    target, certs = argv[0], (None if "--insecure" in argv else argv[1])
    rd = RoadDomain(target, certs=certs)
    results = []

    def check(name, ok, detail=""):
        results.append((name, ok, detail))
        print(f"  {'PASS' if ok else 'FAIL'}  {name}  {detail}")

    got = []
    stop = threading.Event()

    def listen():
        try:
            for seq, body, _ in rd.replies(since=0):
                got.append((seq, body))
                if stop.is_set():
                    return
        except Exception as e:      # the channel closing at the end
            got.append((-1, {"_error": str(e)}))

    threading.Thread(target=listen, daemon=True).start()
    time.sleep(0.5)

    a = rd.submit(id="g1", domain="task", verb="GO")
    check("submit GO -> accepted", a.status == "accepted" and a.id == "g1", f"ack {a.status!r}")
    r = rd.submit(id="g2", domain="task", verb="LANE", args_json='{"side":"LEFT"}')
    check("submit LANE LEFT -> refused with a reason", r.status == "refused" and bool(r.reason),
          f"reason {r.reason!r}")
    u = rd.submit(id="g3", domain="task", verb="FLY")
    check("submit an unknown verb -> refused", u.status == "refused", f"reason {u.reason!r}")
    out = rd.read(tool="state", domain="task")
    check("read state -> applied", out.status == "applied" and "state" in out.output, out.output[:60])
    m = rd.mark(n=1, edge="start", k0=10, words="gate", ns0=500000000)
    check("mark -> accepted", m.status == "accepted")

    time.sleep(1.5)
    stop.set()
    bodies = [b for _, b in got if b]
    by = lambda i, st: any(b.get("id") == i and b.get("status") == st for b in bodies)
    check("stream: g1 progress then done", by("g1", "progress") and by("g1", "done"))
    check("stream: g2 refused with reason + alternatives",
          any(b.get("id") == "g2" and b.get("status") == "refused" and b.get("alternatives") for b in bodies))
    check("stream: an event", any(b.get("kind") == "event" for b in bodies))
    check("stream: every reply carries k + sim_ns",
          bool(bodies) and all("k" in b and "sim_ns" in b for b in bodies if "_error" not in b))
    seqs = [s for s, _ in got if s > 0]
    check("stream: gateway seq strictly increasing", seqs == sorted(set(seqs)) and len(seqs) >= 4,
          f"{len(seqs)} frames")
    # resume: from the 2nd frame on, a new stream must start after it
    if len(seqs) >= 2:
        it = rd.replies(since=seqs[1])
        s3, _, _ = next(it)
        check("stream: resume after seq", s3 == seqs[2], f"since {seqs[1]} -> {s3}")
    # the allowlist
    from road_client import IFACE   # noqa: F401
    rep = rd.stub.Call(rd.G.GwCall(iface="SomethingElseIf", req_type="system_contracts_RoadIntent",
                                   payload=b"", timeout_ms=500))
    check("gateway: a non-allowlisted interface is refused", rep.status == 3, rep.error)
    try:
        next(iter(rd.stub.Stream(rd.G.GwStream(msg_type="system_contracts_EgoState", since_seq=0))))
        check("gateway: a non-allowlisted feed is refused", False)
    except Exception as e:
        check("gateway: a non-allowlisted feed is refused", "PERMISSION_DENIED" in str(e), str(e)[:60])

    # ---- the NEGATIVE mTLS cases (step 15): com serves MUTUAL TLS, so a client without a
    # cert and a plaintext client must both be refused before any gateway call is served
    if certs:
        import grpc
        G, Gg = rd.G, rd.Gg
        d = Path(certs)
        def refused(ch):
            try:
                Gg.ComGatewayStub(ch).Call(G.GwCall(iface="RoadDomainIf", req_type="system_contracts_RoadRead",
                                                    payload=b"", timeout_ms=500), timeout=5)
                return False, "the call was SERVED"
            except grpc.RpcError as e:
                return e.code() in (grpc.StatusCode.UNAVAILABLE, grpc.StatusCode.UNAUTHENTICATED), \
                       f"{e.code().name}: {(e.details() or '')[:70]}"
        import os
        opts = [("grpc.ssl_target_name_override", os.environ.get("ROAD_TLS_NAME", "localhost"))]
        nocert = grpc.secure_channel(target, grpc.ssl_channel_credentials(
            root_certificates=(d / "ca.crt").read_bytes()), options=opts)
        ok, why = refused(nocert)
        check("mTLS: a TLS client WITHOUT a client cert is refused", ok, why)
        ok, why = refused(grpc.insecure_channel(target))
        check("mTLS: a PLAINTEXT client is refused", ok, why)

    bad = [n for n, ok, _ in results if not ok]
    print(f"GATE {'PASS' if not bad else 'FAIL'}: {len(results) - len(bad)}/{len(results)}")
    return 0 if not bad else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
