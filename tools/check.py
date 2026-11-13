#!/usr/bin/env python3
"""contracts check: the I0 checker (INTEGRATION.md 5) over a theia tap recording.

    python3 tools/check.py <recording dir> [--json]

Reads the decoded `msg` of every system_contracts_<Msg>.jsonl (or .jsonl.gz) the tap wrote (no
proto needed) and checks each contract's rules, written from the package header:

- every field finite; enums known;
- stamps: capture times (sim_ns / stamp_ns) never go back within a run;
  the tap's rx_wall_ns is increasing;
- frames: headings in [-pi, pi] (ENU, rad), steer in rad within the wheels' range,
  throttle/brake in [0, 1];
- answers name what they answer: AckermannCmd / ControlDiagnostics (run, tick,
  frame) is an EgoState that was recorded; Trajectory.tick is a recorded
  EgoState and its stamp_ns that state's sim_ns; PlanStatus / Route
  (stamp_ns, sequence) is a recorded Trajectory; ControlDiagnostics.traj_sequence
  a recorded Trajectory. (Checked only when the answered contract was recorded too.)

Exit 0 when every rule holds, 1 otherwise; prints one line per violation (at most
--max per rule) and a summary.
"""
from __future__ import annotations

import argparse
import json
import math
import sys
from collections import defaultdict
from pathlib import Path

PI = math.pi + 1e-6
STEER_MAX = 1.2          # rad at the front wheels; any vehicle of the stack is well inside
ENUMS = {
    "BehaviourKind": {"KEEP", "FOLLOW", "STOP_AT", "YIELD", "CHANGE_LEFT", "CHANGE_RIGHT", "PASS_OPPOSITE"},
    "RouteTurn": {"TURN_STRAIGHT", "TURN_LEFT", "TURN_RIGHT"},
    "ControlKind": {"CTRL_LIGHT", "CTRL_STOP_SIGN", "CTRL_YIELD_SIGN"},
    "SprSource": {"PERCEPTION", "SIM_TRUTH", "REPLAY"},
    "SprLaneMarking": {"LM_UNKNOWN", "LM_NONE", "LM_SOLID", "LM_BROKEN", "LM_SOLID_SOLID", "LM_SOLID_BROKEN",
                       "LM_BROKEN_SOLID", "LM_BROKEN_BROKEN", "LM_BOTTS_DOTS", "LM_GRASS", "LM_CURB", "LM_OTHER"},
    "SprLaneColor": {"LC_UNKNOWN", "LC_WHITE", "LC_YELLOW", "LC_BLUE", "LC_GREEN", "LC_RED", "LC_OTHER"},
    "SprLaneKind": {"LK_DRIVING", "LK_SHOULDER", "LK_PARKING", "LK_BIKING", "LK_SIDEWALK", "LK_OTHER"},
    "SprStopKind": {"SK_UNKNOWN", "SK_STOP_SIGN", "SK_TRAFFIC_LIGHT", "SK_YIELD"},
    "LightState": {"LIGHT_UNKNOWN", "LIGHT_RED", "LIGHT_YELLOW", "LIGHT_GREEN", "LIGHT_OFF"},
    "PlanState": {"PLAN_OK", "PLAN_HOLD", "PLAN_STANDSTILL", "PLAN_OCP_FALLBACK", "PLAN_LANE"},
    "LimitKind": {"LIMIT_NONE", "LIMIT_LEAD", "LIMIT_STATIC", "LIMIT_STOP_LINE", "LIMIT_CROSSING"},
    "ChangeState": {"CHANGE_NONE", "CHANGE_ACTIVE", "CHANGE_DONE", "CHANGE_REFUSED_NO_GAP",
                    "CHANGE_REFUSED_NO_LANE", "CHANGE_ABORTED", "CHANGE_ABORT_BLOCKED"},
}


class Report:
    def __init__(self, max_per_rule: int):
        self.max = max_per_rule
        self.n = defaultdict(int)
        self.w = defaultdict(int)          # warnings: reported, never a FAIL
        self.lines: list[str] = []
        self.checked: dict[str, int] = {}

    def bad(self, contract: str, rule: str, i: int, what: str) -> None:
        k = f"{contract}.{rule}"
        self.n[k] += 1
        if self.n[k] <= self.max:
            self.lines.append(f"{contract}[{i}] {rule}: {what}")

    def warn(self, contract: str, rule: str, i: int, what: str) -> None:
        k = f"{contract}.{rule}"
        self.w[k] += 1
        if self.w[k] <= self.max:
            self.lines.append(f"WARNING {contract}[{i}] {rule}: {what}")

    @property
    def ok(self) -> bool:
        return not self.n


def load(d: Path, msg: str) -> "list[dict] | None":
    f = d / f"system_contracts_{msg}.jsonl"
    if f.is_file():
        text = f.read_text()
    elif f.with_suffix(".jsonl.gz").is_file():      # a committed golden is gzipped
        import gzip
        text = gzip.decompress(f.with_suffix(".jsonl.gz").read_bytes()).decode()
    else:
        return None
    out = []
    for line in text.splitlines():
        if line.strip():
            rec = json.loads(line)
            m = rec.get("msg") or {}
            m["_rx"] = rec.get("rx_wall_ns", 0)
            out.append(m)
    return out


def _finite(r: Report, c: str, i: int, m: dict, prefix: str = "") -> None:
    for k, v in m.items():
        if k.startswith("_"):
            continue
        if isinstance(v, float) and not math.isfinite(v):
            r.bad(c, "finite", i, f"{prefix}{k} = {v}")
        elif isinstance(v, dict):
            _finite(r, c, i, v, prefix + k + ".")
        elif isinstance(v, list):
            for j, x in enumerate(v):
                if isinstance(x, dict):
                    _finite(r, c, i, x, f"{prefix}{k}[{j}].")


def _common(r: Report, c: str, ms: list[dict], stamp: str) -> None:
    r.checked[c] = len(ms)
    last_rx = 0
    last: dict[int, int] = {}
    for i, m in enumerate(ms):
        _finite(r, c, i, m)
        if m["_rx"] < last_rx:
            r.bad(c, "rx_monotonic", i, f"rx_wall_ns {m['_rx']} < {last_rx}")
        last_rx = m["_rx"]
        run = int(m.get("run", 0))
        s = int(m.get(stamp, 0))
        if run in last and s < last[run]:
            r.bad(c, "stamp_monotonic", i, f"{stamp} {s} < {last[run]} (run {run})")
        last[run] = max(s, last.get(run, 0))


def _range(r, c, i, m, k, lo, hi) -> None:
    v = m.get(k, 0)
    if not (lo <= v <= hi):
        r.bad(c, f"range_{k}", i, f"{k} = {v} not in [{lo}, {hi}]")


def _enum(r, c, i, m, k, kind) -> None:
    v = m.get(k)
    # The generated proto names a value <Enum>_<VALUE> (artheia's lowering): accept both.
    if isinstance(v, str) and v.startswith(kind + "_"):
        v = v[len(kind) + 1:]
    if v is not None and v not in ENUMS[kind] and not (isinstance(v, int) and v == 0):
        r.bad(c, f"enum_{k}", i, f"{k} = {v!r} is not a {kind}")


def check(d: Path, max_per_rule: int = 5) -> Report:
    r = Report(max_per_rule)
    ego, traj = load(d, "EgoState"), load(d, "Trajectory")
    ego_by = {(int(m.get("run", 0)), int(m.get("tick", 0))): m for m in ego or []}
    # The recorded span per run: an answer to a state just before the recording
    # started (or after it stopped) cannot be checked, the tap's groups start and
    # stop a few ticks apart. Only answers INSIDE the span must find their state.
    ego_span: dict[int, tuple[int, int]] = {}
    for m in ego or []:
        run, t = int(m.get("run", 0)), int(m.get("tick", 0))
        lo, hi = ego_span.get(run, (t, t))
        ego_span[run] = (min(lo, t), max(hi, t))
    seqs = [int(m.get("sequence", 0)) for m in traj or []]
    traj_span = (min(seqs), max(seqs)) if seqs else (0, -1)

    def in_ego_span(m) -> bool:
        lo, hi = ego_span.get(int(m.get("run", 0)), (1, 0))
        return lo <= int(m.get("tick", 0)) <= hi

    def in_traj_span(seq: int) -> bool:
        return traj_span[0] <= seq <= traj_span[1]
    traj_by = {(int(m.get("stamp_ns", 0)), int(m.get("sequence", 0))) for m in traj or []}
    traj_seq = {int(m.get("sequence", 0)) for m in traj or []}

    if ego is not None:
        _common(r, "EgoState", ego, "sim_ns")
        last_tick: dict[int, int] = {}
        for i, m in enumerate(ego):
            _range(r, "EgoState", i, m, "heading", -PI, PI)
            _range(r, "EgoState", i, m, "steer", -STEER_MAX, STEER_MAX)
            _range(r, "EgoState", i, m, "throttle", 0.0, 1.0)
            _range(r, "EgoState", i, m, "brake", 0.0, 1.0)
            run, t = int(m.get("run", 0)), int(m.get("tick", 0))
            if run in last_tick and t <= last_tick[run]:
                r.bad("EgoState", "tick_increasing", i, f"tick {t} after {last_tick[run]} (run {run})")
            last_tick[run] = t

    def answers_ego(c: str, i: int, m: dict) -> None:
        if ego is None or not in_ego_span(m):
            return
        e = ego_by.get((int(m.get("run", 0)), int(m.get("tick", 0))))
        if e is None:
            r.bad(c, "answers_ego", i, f"(run {m.get('run', 0)}, tick {m.get('tick', 0)}) is no recorded EgoState")
        elif "frame" in m and int(m.get("frame", 0)) != int(e.get("frame", 0)):
            r.bad(c, "answers_ego", i, f"frame {m.get('frame')} != that EgoState's {e.get('frame')}")

    if traj is not None:
        _common(r, "Trajectory", traj, "stamp_ns")
        for i, m in enumerate(traj):
            pts = m.get("points") or []
            if not 1 <= len(pts) <= 80:
                r.bad("Trajectory", "points_count", i, f"{len(pts)} points")
            t_prev = -1.0
            for j, p in enumerate(pts):
                if p.get("time_from_start", 0) <= t_prev:
                    r.bad("Trajectory", "time_from_start_increasing", i, f"point {j}")
                    break
                t_prev = p.get("time_from_start", 0)
                if not -PI <= p.get("heading", 0) <= PI:
                    r.bad("Trajectory", "range_heading", i, f"point {j} heading {p.get('heading')}")
                    break
            if ego is not None and in_ego_span(m):
                e = ego_by.get((int(m.get("run", 0)), int(m.get("tick", 0))))
                if e is None:
                    r.bad("Trajectory", "answers_ego", i, f"tick {m.get('tick', 0)} is no recorded EgoState")
                elif int(m.get("stamp_ns", 0)) != int(e.get("sim_ns", 0)):
                    r.bad("Trajectory", "stamp_is_state", i,
                          f"stamp_ns {m.get('stamp_ns')} != EgoState sim_ns {e.get('sim_ns')}")

    ack = load(d, "AckermannCmd")
    if ack is not None:
        _common(r, "AckermannCmd", ack, "frame")
        for i, m in enumerate(ack):
            _range(r, "AckermannCmd", i, m, "steer", -STEER_MAX, STEER_MAX)
            _range(r, "AckermannCmd", i, m, "throttle", 0.0, 1.0)
            _range(r, "AckermannCmd", i, m, "brake", 0.0, 1.0)
            if int(m.get("path", 0)) not in (0, 1, 2):
                r.bad("AckermannCmd", "range_path", i, f"path {m.get('path')}")
            answers_ego("AckermannCmd", i, m)

    cd = load(d, "ControlDiagnostics")
    if cd is not None:
        _common(r, "ControlDiagnostics", cd, "sim_ns")
        for i, m in enumerate(cd):
            _range(r, "ControlDiagnostics", i, m, "heading", -PI, PI)
            _range(r, "ControlDiagnostics", i, m, "steer", -STEER_MAX, STEER_MAX)
            _range(r, "ControlDiagnostics", i, m, "head_err", -2 * PI, 2 * PI)
            if int(m.get("stale", 0)) not in (0, 1, 2):
                r.bad("ControlDiagnostics", "range_stale", i, f"stale {m.get('stale')}")
            answers_ego("ControlDiagnostics", i, m)
            if (traj is not None and m.get("traj_sequence") and in_traj_span(int(m["traj_sequence"]))
                    and int(m["traj_sequence"]) not in traj_seq):
                r.bad("ControlDiagnostics", "answers_trajectory", i,
                      f"traj_sequence {m['traj_sequence']} is no recorded Trajectory")

    for name, extra in (("PlanStatus", ("cmd", "state", "limit", "change")), ("Route", ())):
        ms = load(d, name)
        if ms is None:
            continue
        _common(r, name, ms, "stamp_ns")
        for i, m in enumerate(ms):
            for k, kind in zip(extra, ("BehaviourKind", "PlanState", "LimitKind", "ChangeState")):
                _enum(r, name, i, m, k, kind)
            if (traj is not None and in_traj_span(int(m.get("sequence", 0)))
                    and (int(m.get("stamp_ns", 0)), int(m.get("sequence", 0))) not in traj_by):
                r.bad(name, "answers_trajectory", i,
                      f"(stamp_ns {m.get('stamp_ns')}, sequence {m.get('sequence')}) is no recorded Trajectory")
            if name == "Route":
                n = len(m.get("lanes") or [])
                if n == 0:      # no committed chain this cycle: a WARNING for now (pascal, 2026-11-13)
                    r.warn(name, "lanes_empty", i, "0 lanes")
                elif n > 16:
                    r.bad(name, "lanes_count", i, f"{n} lanes")
                if int(m.get("target_lane", -1)) < -1:
                    r.bad(name, "range_target_lane", i, f"target_lane {m.get('target_lane')}")

    beh = load(d, "BehaviourCmd")
    if beh is not None:
        _common(r, "BehaviourCmd", beh, "stamp_ns")
        last = -1
        for i, m in enumerate(beh):
            _enum(r, "BehaviourCmd", i, m, "kind", "BehaviourKind")
            if int(m.get("seq", 0)) < last:
                r.bad("BehaviourCmd", "seq_monotonic", i, f"seq {m.get('seq')} < {last}")
            last = int(m.get("seq", 0))

    # G1: one TrafficControlSet per EgoState tick, CARLA's truth.
    tcs = load(d, "TrafficControlSet")
    if tcs is not None:
        _common(r, "TrafficControlSet", tcs, "stamp_ns")
        for i, m in enumerate(tcs):
            answers_ego("TrafficControlSet", i, m)
            if ego is not None and in_ego_span(m):
                e = ego_by.get((int(m.get("run", 0)), int(m.get("tick", 0))))
                if e is not None and int(m.get("stamp_ns", 0)) != int(e.get("sim_ns", 0)):
                    r.bad("TrafficControlSet", "stamp_is_state", i,
                          f"stamp_ns {m.get('stamp_ns')} != EgoState sim_ns {e.get('sim_ns')}")
            cs = m.get("controls") or []
            if len(cs) > 32:
                r.bad("TrafficControlSet", "controls_count", i, f"{len(cs)} controls")
            # nearest first: the on-path controls ascending by distance, then the -1s
            ds = [float(c.get("distance", 0)) for c in cs]
            k = next((j for j, x in enumerate(ds) if x == -1), len(ds))
            if ds[:k] != sorted(ds[:k]) or any(x != -1 for x in ds[k:]):
                r.bad("TrafficControlSet", "nearest_first", i, f"distances {ds} (want ascending, -1 last)")
            for j, c in enumerate(cs):
                _enum(r, "TrafficControlSet", i, c, "kind", "ControlKind")
                _enum(r, "TrafficControlSet", i, c, "state", "LightState")
                n = len(c.get("stop_x") or [])
                if not 1 <= n <= 8 or len(c.get("stop_y") or []) != n:
                    r.bad("TrafficControlSet", "stop_points", i, f"control {j}: {n} stop_x, {len(c.get('stop_y') or [])} stop_y")
                for k in ("stop_road", "stop_lane"):
                    if c.get(k) and len(c[k]) != n:
                        r.bad("TrafficControlSet", "stop_points", i, f"control {j}: {len(c[k])} {k} for {n} points")
                if float(c.get("remaining_s", 0)) < -1:
                    r.bad("TrafficControlSet", "range_remaining_s", i, f"control {j}: {c.get('remaining_s')}")
                if float(c.get("time_in_state", 0)) < 0:
                    r.bad("TrafficControlSet", "range_time_in_state", i, f"control {j}: {c.get('time_in_state')}")
                if float(c.get("distance", 0)) < 0 and float(c.get("distance", 0)) != -1:
                    r.bad("TrafficControlSet", "range_distance", i, f"control {j}: {c.get('distance')}")

    # G3: the route command (an input to the planner).
    rc = load(d, "RouteCmd")
    if rc is not None:
        _common(r, "RouteCmd", rc, "stamp_ns")
        last = -1
        for i, m in enumerate(rc):
            n = len(m.get("wx") or [])
            if n != len(m.get("wy") or []):
                r.bad("RouteCmd", "waypoints", i, f"{n} wx, {len(m.get('wy') or [])} wy")
            if n == 0 and not m.get("turns"):
                r.bad("RouteCmd", "empty", i, "no waypoints and no turns")
            for t in m.get("turns") or []:
                _enum(r, "RouteCmd", i, {"turn": t}, "turn", "RouteTurn")
            if int(m.get("seq", 0)) < last:
                r.bad("RouteCmd", "seq_monotonic", i, f"seq {m.get('seq')} < {last}")
            last = int(m.get("seq", 0))
    # spr's lane truth (bond002): one SprLaneSet per SPR frame; the ids it uses resolve in it.
    ls = load(d, "SprLaneSet")
    if ls is not None:
        _common(r, "SprLaneSet", ls, "stamp_ns")
        for i, m in enumerate(ls):
            _enum(r, "SprLaneSet", i, m, "source", "SprSource")
            lanes = m.get("lanes") or []
            bnds = m.get("boundaries") or []
            lane_ids = {int(x.get("id", 0)) for x in lanes}
            bnd_ids = {int(x.get("id", 0)) for x in bnds}
            if int(m.get("ego_lane", 0)) and int(m["ego_lane"]) not in lane_ids:
                r.bad("SprLaneSet", "ego_lane", i, f"ego_lane {m['ego_lane']} is no lane of the set")
            def poly(what, pl):
                if len((pl or {}).get("xy_cm") or []) % 2:
                    r.bad("SprLaneSet", "polyline_xy", i, f"{what}: an odd number of coordinates")
            for x in lanes:
                _enum(r, "SprLaneSet", i, x, "kind", "SprLaneKind")
                if int(x.get("direction", 1)) not in (1, -1):
                    r.bad("SprLaneSet", "range_direction", i, f"lane {x.get('id')}: direction {x.get('direction')}")
                for k in ("left_boundary", "right_boundary"):
                    if int(x.get(k, 0)) and int(x[k]) not in bnd_ids:
                        r.bad("SprLaneSet", "refs", i, f"lane {x.get('id')}: {k} {x[k]} is no boundary of the set")
                for k in ("left_lane", "right_lane"):
                    if int(x.get(k, 0)) and int(x[k]) not in lane_ids:
                        r.bad("SprLaneSet", "refs", i, f"lane {x.get('id')}: {k} {x[k]} is no lane of the set")
                if int(x.get("conf", 0)) > 255:
                    r.bad("SprLaneSet", "range_conf", i, f"lane {x.get('id')}: conf {x.get('conf')}")
                poly(f"lane {x.get('id')} centre", x.get("centre"))
            for x in bnds:
                _enum(r, "SprLaneSet", i, x, "marking", "SprLaneMarking")
                _enum(r, "SprLaneSet", i, x, "color", "SprLaneColor")
                poly(f"boundary {x.get('id')}", x.get("line"))
            for x in m.get("stop_lines") or []:
                _enum(r, "SprLaneSet", i, x, "kind", "SprStopKind")
                if int(x.get("lane", 0)) and int(x["lane"]) not in lane_ids:
                    r.bad("SprLaneSet", "refs", i, f"stop line {x.get('id')}: lane {x['lane']} is no lane of the set")
                poly(f"stop line {x.get('id')}", x.get("line"))
            for x in m.get("crosswalks") or []:
                poly(f"crosswalk {x.get('id')}", x.get("outline"))
    return r


def main(argv=None) -> int:
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("dir")
    ap.add_argument("--max", type=int, default=5, help="violations printed per rule")
    ap.add_argument("--json", action="store_true")
    a = ap.parse_args(argv)
    d = Path(a.dir)
    if not d.is_dir():
        ap.error(f"{d} is not a directory")
    r = check(d, a.max)
    if not r.checked:
        print(f"contracts check: no system_contracts_*.jsonl in {d}", file=sys.stderr)
        return 1
    if a.json:
        print(json.dumps({"ok": r.ok, "checked": r.checked, "violations": dict(r.n), "warnings": dict(r.w)}))
    else:
        for line in r.lines:
            print(line)
        print(f"contracts check: {'PASS' if r.ok else 'FAIL'} "
              f"({', '.join(f'{k} {v}' for k, v in r.checked.items())}; "
              f"{sum(r.n.values())} violation(s) in {len(r.n)} rule(s)"
              + (f"; {sum(r.w.values())} warning(s): {', '.join(r.w)}" if r.w else "") + ")")
    return 0 if r.ok else 1


if __name__ == "__main__":
    sys.exit(main())
