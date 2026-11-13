# contracts — the driving stack's interfaces

`.art` messages and interfaces ONLY (no nodes), imported by every component of the stack, so that components
depend on contracts and never on each other (the user, 2026-11-13: "contracts in a new repo").

Holds: the ego state, the trajectory, the behaviour command, the actuation command, the controller's
diagnostics, the safety limits, the route; their frames and stamp conventions written once. The perception
frame (the structured perception representation) keeps its own contract package, `spr`.

**Status: empty, to be scaffolded** (`theia init --kind package --name contracts`). The plan and the current
interfaces are in perotheia-packages/carla_ws `docs/INTEGRATION.md`.
