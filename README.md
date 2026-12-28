# chariot-contracts

Shared .art messages and interfaces, frames, clocks, units, versioning, model contract.

| | |
|---|---|
| Boundary | L2 shared contracts |
| Governing docs | [CH-IF-001-interface-baseline](https://github.com/chariot-ai-dev/chariot-docs/blob/main/interfaces/CH-IF-001-interface-baseline.md) |
| Layout decision | [ADR-005](https://github.com/chariot-ai-dev/chariot-docs/blob/main/adr/ADR-005-repository-layout-and-locks.md), [CH-ARC-002](https://github.com/chariot-ai-dev/chariot-docs/blob/main/architecture/CH-ARC-002-platform-and-repositories.md) |
| Prototype provenance | contracts; spr message headers; the twist and source types duplicated across prototype repos |
| Status | Migrated from perotheia-packages/contracts@43494deb26fb38f19e343651c9844ecf8da27883 (history kept); see [MIGRATION.md](MIGRATION.md). |

## Layout

| Path | Purpose |
|---|---|
| `system/contracts/package.art` | the contracts: messages and interfaces, with the FRAMES and STAMP conventions in its header |
| `system/system.art` | the package's system model (parse check) |
| `proto/system/contracts/` | nanopb build of the generated `.proto` (the `.proto`/`.options` are generated, never committed) |
| `src/impl/` | write-once impl slice; `src/lib/` is generated |
| `test/wire_test.cc` | every contract round-trips on the wire at its limits |
| `tools/check.py` | the I0 checker: field ranges, monotonic stamps, units, answer pairing on a tap recording |
| `golden/` | small recorded test vectors the checker must pass (car stack, CARLA rig) |
| `clients/` | the road domain's typed Python client, mock and mTLS gate (certificates are passed in, never stored) |
| `docs/`, `model/`, `recording/` | frames/clocks/units notes, the perception model contract, the recording schema (to be filled as their owners migrate) |

## Build and test

```sh
source <theia checkout>/env.sh                       # artheia codegen
artheia gen-fc-lib system/contracts/package.art --out src --proto-out proto --ns ara::contracts
artheia parse system/system.art
# Theia comes from the master lock; for a local build write the overlay once:
#   ../chariot/scripts/lock.py dev-flags --dev theia=<theia checkout> > .bazelrc.user
bazel test //test:wire_test
python3 -m pytest -q tools/ && for d in golden/*/; do python3 tools/check.py "$d"; done
```

Consumers depend on the module `chariot_contracts`; C++ links `@chariot_contracts//proto/system/contracts:contracts_proto`, and for the enum aliases in `ara::contracts`, `@chariot_contracts//src/lib:contracts_lib`. In `.art`: `import system.contracts.*`.
## Rules

- Depends only on `chariot-contracts`, the pinned platform (Theia/Artheia), and libraries approved in `chariot/manifests/dependencies.yaml`. No production dependency on chariot-workbench, chariot-testing or chariot-learning.
- System compositions live in the `chariot` master, not here.
- No binaries, model weights, datasets or key material in Git: artefacts are referenced by id and hash.

## Contract notes (carried over)

## What it holds

| interface | message(s) | moved from (owner) | producer -> consumers |
|---|---|---|---|
| `EgoStateFeed` | `EgoState` | system.wayplan, now planner (bond004) | C1 SimEgo -> planner, controller, SprTruth, viz |
| `TrajectoryFeed` | `Trajectory`, `TrajectoryPoint` (<= 80) | system.wayplan, now planner (bond004) | C5 TrajPlanner / TrajSource -> controller, viz |
| `BehaviourFeed` | `BehaviourCmd`, `BehaviourKind` | system.wayplan, now planner (bond004) | BehaviourStub (Metis later) -> planner |
| `PlanStatusFeed` | `PlanStatus`, `PlanState`, `LimitKind`, `ChangeState` | system.wayplan, now planner (bond004) | C5 TrajPlanner (one per Trajectory) -> behaviour, viz, tests |
| `RouteFeed` | `Route` (<= 16 lanes) | new, planner (bond004) | C5 TrajPlanner (one per Trajectory) -> viz |
| `RouteCmdFeed` | `RouteCmd` (<= 64 waypoints, <= 32 turns), `RouteTurn` | new, bond004 (G3) | the harness (Scenario / acceptance) -> C5 TrajPlanner |
| `TrafficControlFeed` | `TrafficControlSet`, `TrafficControl` (<= 32, <= 8 stop points each), `ControlKind`, `LightState` | new, bond004 + bond003 (G1) | C1 SimTick (CARLA truth, one per EgoState tick) -> C5 TrajPlanner, viz |
| `ControlDiagnosticsFeed` | `ControlDiagnostics` | system.carla (bond003) | C6 Controller -> viz, tests |
| `SprLaneFeed` | `SprLaneSet` (<= 32 lanes / boundaries, 8 stop lines, 8 crosswalks), `SprLane`, `SprLaneBoundary`, `SprStopLine`, `SprCrosswalk`, `SprPolyline`, `SprSource` + the lane enums | system.spr (bond002), step 10 | spr SprLaneTruth (one per SPR frame) -> planner, viz |
| `RoadDomainIf` (clientServer) + `RoadReplyFeed` | `RoadIntent`, `RoadAck`, `RoadRead`, `RoadReadOut`, `RoadMark`, `RoadReply` | new, P3 (bond008's shapes, bond's ns0/ns1) | the road domain component (bond) <- the CHAT / PI sidecars through Theia com's TLS gateway (`clients/road_client.py`) |
| `AckermannCmdFeed` | `AckermannCmd` | system.carla (bond003) | C6 Controller -> C1 SimTick |

Named, added when its producer defines it: `Limits`.

`BehaviourKind` has `PASS_OPPOSITE` (G5: pass through the opposite-direction lane, then back).
RouteCmd, TrafficControlSet and PASS_OPPOSITE: pascal's ruling 2026-11-13 (no wire name of an
existing message changed: additive).

Step 8 (pascal's rulings): EgoState is ENU at the rear axle (`heading` rad, `steer` rad + left; `yaw_deg`, `wheel_deg` gone), converted once in C1; AckermannCmd.steer is + left.

The FRAMES and STAMP conventions are written once, in the header of `system/contracts/package.art`.

## The wire name changes

A pg group is keyed on the message's wire name: `system_wayplan_EgoState` becomes `system_contracts_EgoState`.
The fields and their numbers are verbatim (the generated `.proto` is field-for-field the owners'), but a producer
and its consumers must import the SAME package: they switch together, in one regeneration of the workspace.

## The I0 checker

`python3 tools/check.py <tap recording>`: field ranges, stamps monotonic, ENU headings / steer in rad,
answers name what they answer (AckermannCmd and ControlDiagnostics -> a recorded EgoState, Trajectory.tick
-> an EgoState with stamp_ns = its sim_ns, PlanStatus / Route -> a recorded Trajectory, TrafficControlSet -> the EgoState of its tick with
stamp_ns = its sim_ns, stop points paired, nearest first; RouteCmd waypoints paired, turns known). Goldens live in
`golden/` (see its README); CI (`.github/workflows/check.yml`) runs the checker's tests and every golden.

