#!/usr/bin/env python3
"""A MOCK road domain (test only, the P3 gate): serves RoadDomainIf on a TIPC address and
publishes RoadReply on the stack's pg group, like the real domain component (bond) will.

    mock_road_domain.py --instance N [--tipc 0xd0400001:0] [--seconds 60]

Submit: a known verb (PACE LANE TURN STOP GO PASS FOLLOW RESUME AROUND) -> accepted, then
replies progress + done for its id; LANE with {"side":"LEFT"} -> refused at once ("no lane on
the left") with an alternative; an unknown verb -> refused ("unknown verb"). Read -> applied +
a small state; Mark -> accepted. Every reply carries k and sim_ns (a fake clock).
"""
from __future__ import annotations

import argparse
import json
import os
import socket
import sys
import threading
import time
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
THEIA_ROOT = Path(os.environ.get("THEIA_ROOT", Path.home() / "repo/theia"))

VERBS = {"PACE", "LANE", "TURN", "STOP", "GO", "PASS", "FOLLOW", "RESUME", "AROUND"}


def main(argv=None) -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--instance", type=int, required=True, help="the stack's supervisor instance")
    ap.add_argument("--tipc", default="0xd0400001:0")
    ap.add_argument("--seconds", type=float, default=60)
    a = ap.parse_args(argv)

    import road_client
    C, _, _ = road_client._stubs()
    sys.path.insert(0, str(THEIA_ROOT / "artheia"))
    from artheia.gen_server.probe import wire, transport
    from artheia.gen_server.probe import ArtheiaContext
    from artheia.gen_server.probe.pg import PgProbe

    ctx = ArtheiaContext(str(THEIA_ROOT / "system/supervisor/component.art"),
                         proto_root=str(THEIA_ROOT / "platform/proto"))
    probe = ctx.probe_external(0x80ff0000, (os.getpid() & 0xFFFF) | (a.instance << 16),
                               name="mock-road").start()
    pg = PgProbe(probe, node_name="mock-road", sup_instance_=a.instance)
    rep = pg._sup_join_call(road_client.REPLY_TYPE, join=False)       # resolve the group
    gtype = int(rep.get("group_type", 0))
    if not gtype:
        print(f"mock: cannot resolve {road_client.REPLY_TYPE}: {rep}", file=sys.stderr)
        return 1
    seq = [0]
    t0 = time.monotonic()
    lock = threading.Lock()

    def clock():
        dt = time.monotonic() - t0
        return int(dt * 20), int(dt * 1e9)            # k at 20 Hz, sim_ns

    def publish(body: dict):
        with lock:
            seq[0] += 1
            k, ns = clock()
            m = C.RoadReply(seq=seq[0], json=json.dumps({**body, "k": k, "sim_ns": ns}))
        raw = m.SerializeToString()
        hdr = wire.Header(msg_type=wire.MSG_GEN_CAST, proto_len=len(raw),
                          service_id=wire.service_id(road_client.REPLY_TYPE))
        transport.tipc_multicast_send(gtype, hdr.pack() + raw)

    def later(delay, body):
        threading.Timer(delay, publish, args=(body,)).start()

    SID = {wire.service_id(n): n for n in
           ("system_contracts_RoadIntent", "system_contracts_RoadRead", "system_contracts_RoadMark")}

    def on_frame(hdr, payload, sk):
        name = SID.get(hdr.service_id)
        if hdr.msg_type != wire.MSG_GEN_CALL or not name:
            return
        if name.endswith("RoadIntent"):
            i = C.RoadIntent(); i.ParseFromString(payload)
            args = json.loads(i.args_json or "{}")
            if i.verb not in VERBS:
                out = C.RoadAck(id=i.id, status="refused", reason=f"unknown verb {i.verb}")
            elif i.verb == "LANE" and args.get("side") == "LEFT":
                out = C.RoadAck(id=i.id, status="refused", reason="no lane on the left")
                later(0.05, {"domain": i.domain, "kind": "result", "id": i.id, "status": "refused",
                             "reason": "no lane on the left", "alternatives": ["LANE RIGHT"],
                             "text": "I can't change to the left lane: there is none."})
            else:
                out = C.RoadAck(id=i.id, status="accepted")
                later(0.2, {"domain": i.domain, "kind": "result", "id": i.id, "status": "progress"})
                later(0.6, {"domain": i.domain, "kind": "result", "id": i.id, "status": "done",
                            "text": f"{i.verb} done."})
                later(0.8, {"domain": i.domain, "kind": "event", "event": f"{i.verb.lower()}[D=ok]"})
        elif name.endswith("RoadRead"):
            r = C.RoadRead(); r.ParseFromString(payload)
            k, ns = clock()
            out = C.RoadReadOut(status="applied", output=json.dumps({"tool": r.tool, "k": k, "sim_ns": ns,
                                                                     "state": "cruising"}))
        else:
            m = C.RoadMark(); m.ParseFromString(payload)
            out = C.RoadAck(id=str(m.n), status="accepted")
        raw = out.SerializeToString()
        rh = wire.Header(msg_type=wire.MSG_GEN_CALL_REPLY, proto_len=len(raw), service_id=hdr.service_id,
                         correlation_id=hdr.correlation_id)
        sk.send(rh.pack() + raw)

    t, i = (int(x, 0) for x in a.tipc.split(":"))
    srv = transport.TipcServer(t, i, on_frame)
    srv.start()
    print(f"mock: serving RoadDomainIf on 0x{t:08x}:{i}, replies to group 0x{gtype:08x}", file=sys.stderr)
    try:
        time.sleep(a.seconds)
    except KeyboardInterrupt:
        pass
    srv.stop()
    probe.stop()
    return 0


if __name__ == "__main__":
    sys.exit(main())
