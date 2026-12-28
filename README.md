# chariot-contracts

Shared .art messages and interfaces, frames, clocks, units, versioning, model contract.

| | |
|---|---|
| Boundary | L2 shared contracts |
| Governing docs | [CH-IF-001-interface-baseline](https://github.com/chariot-ai-dev/chariot-docs/blob/main/interfaces/CH-IF-001-interface-baseline.md) |
| Layout decision | [ADR-005](https://github.com/chariot-ai-dev/chariot-docs/blob/main/adr/ADR-005-repository-layout-and-locks.md), [CH-ARC-002](https://github.com/chariot-ai-dev/chariot-docs/blob/main/architecture/CH-ARC-002-platform-and-repositories.md) |
| Prototype provenance | contracts; spr message headers; the twist and source types duplicated across prototype repos |
| Status | Skeleton. No code migrated yet; each move is its own PR with a [migration record](https://github.com/chariot-ai-dev/chariot-docs/blob/main/migration/README.md). |

## Layout

| Path | Purpose |
|---|---|
| `system/contracts/` | .art messages and interfaces that cross a repository boundary: EgoState, DriveCmd, UserInput, Mav*, Cam*, Spr*, Route |
| `recording/` | the one recording schema shared by live capture, simulator capture and dataset import |
| `model/` | perception model contract: input view and preprocessing, classes, depth bins, output units, ONNX I/O |
| `docs/` | frames (base_link, base_footprint), clock domains, units, versioning rules |

## Rules

- Depends only on `chariot-contracts`, the pinned platform (Theia/Artheia), and libraries approved in `chariot/manifests/dependencies.yaml`. No production dependency on chariot-workbench, chariot-testing or chariot-learning.
- System compositions live in the `chariot` master, not here.
- No binaries, model weights, datasets or key material in Git: artefacts are referenced by id and hash.
