# Migration record: contracts → chariot-contracts

Format: [chariot-docs migration](https://github.com/chariot-ai-dev/chariot-docs/blob/main/migration/README.md). Verification case: VT-01 (G0) in CH-VV-001.

| Field | Content |
|---|---|
| Source | perotheia-packages/contracts, branch `main`, `43494deb26fb38f19e343651c9844ecf8da27883` (2026-11-26), the whole repository. `main` contains `wip/chariot-2026-11-21` and `host-pascal`. |
| Destination | chariot-ai-dev/chariot-contracts, repository root |
| Split method | Whole-repository import, merged with `--allow-unrelated-histories`. All 18 original commits keep their SHAs, so the old-to-new commit map is the identity. |
| Licence | No licence file in the source; the code is project-owned. `license_review: pending` until the owner picks the licence. |
| Secrets | Full-history scan (`git log -p --all`) for private keys, GitHub, Hugging Face and AWS tokens, Slack tokens and password literals: **none**. No `.key/.pem/.crt/.p12` file was ever committed. `clients/gate_road_gateway.py` takes a certificate directory as an argument. |
| Removed | `.theia`, `.mcp.json` and `local_setup.sh`: sibling-path developer config (`../../theia`). The `local_path_override` for `pero_theia` is replaced by master lock resolution (ADR-006). |
| Changed | Module `contracts` → `chariot_contracts` (lock module id). `.bazelversion` 9.1.0 → 9.1.1 (the master's). `.bazelrc` imports an untracked `.bazelrc.user` overlay. |
| Generated | `src/lib/` and `proto/system/contracts/contracts.{proto,options}` (artheia gen-fc-lib) are now **tracked**, because consumers fetch this repository at a commit through the master lock and cannot run codegen. CI regenerates them with artheia `d210760` (the Theia lock's submodule) in a clean export and compares the whole generated trees, so new, obsolete and changed files all fail. `MODULE.bazel.lock` stays untracked here (the master lock enforces resolution; ADR-006). |
| Compatibility | Wire names and field numbers are unchanged. Consumers in chariot_ws resolve the older `136b615`; `43494de` only adds fields with defaults (EgoState.yaw_rate, UserInput). Each consumer migration switches to `@chariot_contracts` and re-runs its own tests. |
| Archive pointer | perotheia-packages/contracts stays as is until migration acceptance |

## Evidence (pascal, 2026-12-28)

- **Codegen:** `artheia gen-fc-lib` and `artheia parse system/system.art` with Theia `36c97f4e4f0cbeb8b096a8c43b0fd3f865ba743f` (artheia submodule `d210760`). Clean.
- **Wire test:** `bazel test //test:wire_test` with Bazel 9.1.1, Theia overlay `--override_module=pero_theia=<checkout at 36c97f4e4f0cbeb8b096a8c43b0fd3f865ba743f>`. **PASSED.**
- **Checker:** `python3 -m pytest -q tools/`, 9 passed. `tools/check.py` on golden/crossing_walker, parked_in_lane and slow_lead: all PASS.
- **Master-resolved evidence (VT-01, contracts scope):** [chariot-testing run record 2026-12-28-contracts-scope](https://github.com/chariot-ai-dev/chariot-testing/blob/d74eca3b9e815cdbd206d271d6d067658fbd5ead/runs/2026-12-28-contracts-scope.md).
  - It covers master `083b27e6de215dd1499f7ff9b535bf2d6e244070`, with lock sha256 `ca9a4585…` pinning this repository at `ab68ca6`.
  - `@chariot_contracts//test:wire_test` PASSED through the generated `git_override` resolution, in update and error lockfile modes, with no source override.
  - check-checkout and the edge check PASS.
  - Prerequisite until the Theia nanopb fix: Theia's `env.sh` on PATH. Without it the build FAILS (exit 127), so hermetic G0 is BLOCKED.
- **Not run:** VT-02 producer/consumer fixtures with incompatible revisions (frame, units, clock epoch, identity). The wire test round-trips matching encoders only, which VT-02 calls insufficient. They come with the spatial and consumer migrations.

## Follow-ups owned here
- Move the chair's cross-repository interfaces in as their components migrate: Mav*, Cam*, the WC types, SPR headers. Unify the twist/drive command types (E3).
- Fill `docs/` (frames, clocks, units: today in the package.art header), `model/` (the perception model contract: `network_view.json` 384x288 hfov 100) and `recording/` (the recording schema).
- `clients/` and `golden/` belong to the car/road stack. Re-home them to chariot-workbench if no chair consumer appears.

## 2026-12-28: Theia main ea17965 (hermetic nanopb)
- Theia main now generates nanopb codecs hermetically: protoc comes from `@protobuf`, and the generator and runtime from one pinned nanopb release (`nanopb_codec` in `platform/runtime/nanopb.bzl`).
- The codegen was regenerated with artheia `7f78e98` (Theia ea17965's submodule). It changes only `proto/system/contracts/BUILD.bazel`, which now uses `nanopb_codec` instead of a host `nanopb_generator` genrule.
- Removed the host-nanopb parts: `wire_test` no longer links `libprotobuf-nanopb.a`, and `.bazelrc` no longer adds `-I/usr/include/nanopb`.
- Through the chariot master with a clean environment (`env -i`, default PATH, no `env.sh`), `@chariot_contracts//test:wire_test` PASSED. The compile's dependency file names `external/pero_theia++http_archive+nanopb/pb.h`, not the host header.
- This replaces the "Prerequisite until the Theia nanopb fix" line above. The run record is linked from the chariot master's lock bump.
