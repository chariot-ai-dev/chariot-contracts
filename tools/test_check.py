"""The I0 checker on a synthetic recording (the golden's shape): clean passes,
each broken rule is caught. A live golden (theia tap from a CARLA lap) runs the
same: python3 tools/check.py <dir>."""
import json
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import check  # noqa: E402


def _write(d: Path, msg: str, rows: list) -> None:
    with open(d / f"system_contracts_{msg}.jsonl", "w") as f:
        for i, m in enumerate(rows):
            f.write(json.dumps({"rx_wall_ns": 1_000 + i, "msg": m}) + "\n")


def _lap(d: Path, n: int = 20) -> dict:
    ego = [{"run": 1, "tick": t, "frame": 100 + t, "sim_ns": t * 50_000_000, "x": 0.4 * t, "y": 2.0,
            "z": 0.0, "heading": 0.1, "speed": 8.0, "accel": 0.0, "steer": 0.02, "throttle": 0.3,
            "brake": 0.0, "wall_ns": 5} for t in range(n)]
    traj = [{"stamp_ns": e["sim_ns"], "sequence": k, "run": 1, "tick": e["tick"],
             "points": [{"x": e["x"] + j, "y": 2.0, "heading": 0.1, "curvature": 0.0, "velocity": 8.0,
                         "acceleration": 0.0, "time_from_start": 0.1 * (j + 1)} for j in range(30)]}
            for k, e in enumerate(ego[::2])]
    ack = [{"run": 1, "tick": e["tick"], "frame": e["frame"], "steer": 0.03, "steer_speed": 0.5,
            "speed": 8.0, "accel": 0.1, "jerk": 0.0, "path": 2, "throttle": 0.0, "brake": 0.0} for e in ego]
    cd = [{"run": 1, "tick": e["tick"], "frame": e["frame"], "sim_ns": e["sim_ns"], "x": e["x"], "y": 2.0,
           "heading": 0.1, "steer": 0.03, "head_err": 0.01, "stale": 0, "traj_sequence": 0} for e in ego]
    ps = [{"stamp_ns": t["stamp_ns"], "sequence": t["sequence"], "cmd": "KEEP", "state": "PLAN_OK",
           "limit": "LIMIT_NONE", "change": "CHANGE_NONE"} for t in traj]
    route = [{"stamp_ns": t["stamp_ns"], "sequence": t["sequence"], "lanes": [3, 4], "s_start": 1.0,
              "target_lane": -1} for t in traj]
    rec = {"EgoState": ego, "Trajectory": traj, "AckermannCmd": ack, "ControlDiagnostics": cd,
           "PlanStatus": ps, "Route": route}
    for k, v in rec.items():
        _write(d, k, v)
    return rec


def test_clean_lap_passes(tmp_path):
    _lap(tmp_path)
    r = check.check(tmp_path)
    assert r.ok, r.lines
    assert r.checked["EgoState"] == 20 and r.checked["Route"] == 10
    assert check.main([str(tmp_path)]) == 0


def _broken(tmp_path, msg, i, **patch):
    rec = _lap(tmp_path)
    rec[msg][i].update(patch)
    _write(tmp_path, msg, rec[msg])
    return check.check(tmp_path)


def test_each_rule_is_caught(tmp_path):
    cases = [
        ("EgoState", 5, {"heading": 275.0}, "EgoState.range_heading"),       # CARLA degrees leaking in
        ("EgoState", 5, {"sim_ns": 1}, "EgoState.stamp_monotonic"),
        ("EgoState", 5, {"tick": 3}, "EgoState.tick_increasing"),
        ("EgoState", 5, {"throttle": 1.5}, "EgoState.range_throttle"),
        ("AckermannCmd", 2, {"frame": 9999}, "AckermannCmd.answers_ego"),
        ("AckermannCmd", 2, {"path": 7}, "AckermannCmd.range_path"),
        ("Trajectory", 1, {"stamp_ns": 123}, "Trajectory.stamp_is_state"),
        ("ControlDiagnostics", 1, {"stale": 4}, "ControlDiagnostics.range_stale"),
        ("PlanStatus", 1, {"stamp_ns": 7}, "PlanStatus.answers_trajectory"),
        ("PlanStatus", 1, {"cmd": "BehaviourKind_SIDEWAYS"}, "PlanStatus.enum_cmd"),
        ("PlanStatus", 1, {"change": "CHANGE_SIDEWAYS"}, "PlanStatus.enum_change"),
        ("Route", 1, {"lanes": []}, "Route.lanes_count"),
    ]
    for msg, i, patch, rule in cases:
        for f in tmp_path.glob("*.jsonl"):
            f.unlink()
        r = _broken(tmp_path, msg, i, **patch)
        assert rule in r.n, (rule, dict(r.n), r.lines)


def test_answers_inside_the_span_only(tmp_path):
    """The tap's groups start a few ticks apart: an answer to a state outside the
    recorded span is not checked; a missing one inside it is a violation."""
    rec = _lap(tmp_path)
    rec["AckermannCmd"].append(dict(rec["AckermannCmd"][-1], tick=25, frame=125))   # after the last state
    rec["ControlDiagnostics"][2]["traj_sequence"] = 77                            # after the last trajectory
    _write(tmp_path, "AckermannCmd", rec["AckermannCmd"])
    _write(tmp_path, "ControlDiagnostics", rec["ControlDiagnostics"])
    assert check.check(tmp_path).ok
    del rec["Trajectory"][4]                       # sequence 4 now missing inside the span
    rec["ControlDiagnostics"][2]["traj_sequence"] = 4
    _write(tmp_path, "Trajectory", rec["Trajectory"])
    _write(tmp_path, "ControlDiagnostics", rec["ControlDiagnostics"])
    r = check.check(tmp_path)
    assert "ControlDiagnostics.answers_trajectory" in r.n and "PlanStatus.answers_trajectory" in r.n


def test_prefixed_enum_names_are_accepted(tmp_path):
    rec = _lap(tmp_path)
    for m in rec["PlanStatus"]:
        m.update(cmd="BehaviourKind_KEEP", state="PlanState_PLAN_HOLD", limit="LimitKind_LIMIT_NONE",
                 change="ChangeState_CHANGE_ABORT_BLOCKED")
    _write(tmp_path, "PlanStatus", rec["PlanStatus"])
    assert check.check(tmp_path).ok


def test_time_from_start_and_nan(tmp_path):
    rec = _lap(tmp_path)
    rec["Trajectory"][0]["points"][3]["time_from_start"] = 0.0
    rec["EgoState"][0]["x"] = float("nan")
    _write(tmp_path, "Trajectory", rec["Trajectory"])
    _write(tmp_path, "EgoState", rec["EgoState"])
    r = check.check(tmp_path)
    assert "Trajectory.time_from_start_increasing" in r.n and "EgoState.finite" in r.n


def test_empty_dir_fails(tmp_path):
    assert check.main([str(tmp_path)]) == 1
