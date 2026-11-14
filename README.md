# contracts — the driving stack's interfaces

`.art` messages and interfaces ONLY (no nodes), imported by every component of the stack, so that components
depend on contracts and never on each other (the user, 2026-11-13: "contracts in a new repo").
The perception frame (the structured perception representation) keeps its own contract package, `spr`.
The plan is perotheia-packages/carla_ws `docs/INTEGRATION.md`.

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

## Consuming it from a workspace

```sh
git submodule add https://github.com/perotheia-packages/contracts.git packages/contracts
ln -s ../packages/contracts/system/contracts system/contracts
```

`MODULE.bazel`:

```python
bazel_dep(name = "contracts", version = "0.1.0")
local_path_override(module_name = "contracts", path = "packages/contracts")
```

In the `.art`: `import system.contracts.*`. Regenerate the package first (its `.proto` and `src/lib` are
generated, never committed), then the workspace:

```sh
(cd packages/contracts && artheia gen-fc-lib system/contracts/package.art --out src --proto-out proto --ns ara::contracts)
```

C++ links `@contracts//proto/system/contracts:contracts_proto` (the nanopb types,
`system/contracts/contracts.pb.h`) and, for the enum aliases in `ara::contracts`, `@contracts//src/lib:contracts_lib`.

## The I0 checker

`python3 tools/check.py <tap recording>`: field ranges, stamps monotonic, ENU headings / steer in rad,
answers name what they answer (AckermannCmd and ControlDiagnostics -> a recorded EgoState, Trajectory.tick
-> an EgoState with stamp_ns = its sim_ns, PlanStatus / Route -> a recorded Trajectory, TrafficControlSet -> the EgoState of its tick with
stamp_ns = its sim_ns, stop points paired, nearest first; RouteCmd waypoints paired, turns known). Goldens live in
`golden/` (see its README); CI (`.github/workflows/check.yml`) runs the checker's tests and every golden.

## Its own check (I0)

```sh
source local_setup.sh
artheia gen-fc-lib system/contracts/package.art --out src --proto-out proto --ns ara::contracts
artheia parse system/system.art
USE_BAZEL_VERSION=9.1.1 bazel test //test:wire_test     # every contract round-trips at its limits
```
