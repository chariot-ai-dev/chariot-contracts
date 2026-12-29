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
- Move the chair's cross-repository interfaces in as their components migrate: Cam*, the WC types (SPR headers and Mav* are in, below). Unify the twist/drive command types (E3).
- Fill `docs/` (frames, clocks, units: today in the package.art header), `model/` (the perception model contract: `network_view.json` 384x288 hfov 100) and `recording/` (the recording schema).
- `clients/` and `golden/` belong to the car/road stack. Re-home them to chariot-workbench if no chair consumer appears.

## 2026-12-28: Theia main ea17965 (hermetic nanopb)
- Theia main now generates nanopb codecs hermetically: protoc comes from `@protobuf`, and the generator and runtime from one pinned nanopb release (`nanopb_codec` in `platform/runtime/nanopb.bzl`).
- The codegen was regenerated with artheia `7f78e98` (Theia ea17965's submodule). It changes only `proto/system/contracts/BUILD.bazel`, which now uses `nanopb_codec` instead of a host `nanopb_generator` genrule.
- Removed the host-nanopb parts: `wire_test` no longer links `libprotobuf-nanopb.a`, and `.bazelrc` no longer adds `-I/usr/include/nanopb`.
- Through the chariot master with a clean environment (`env -i`, default PATH, no `env.sh`), `@chariot_contracts//test:wire_test` PASSED. The compile's dependency file names `external/pero_theia++http_archive+nanopb/pb.h`, not the host header.
- This replaces the "Prerequisite until the Theia nanopb fix" line above. The run record is linked from the chariot master's lock bump.

## 2026-12-28: the SPR schema from spr@5dd0c62

| Field | Content |
|---|---|
| Source | perotheia-packages/spr, branch `main`, `5dd0c623b344a5aa6eb852258687f4e20025b27f` (2026-11-23). `main` contains every branch except `perception-ext` (3 commits adding SprObject probabilities and covariance, P10), which is not taken; that is an owner decision. |
| What moved | `system/spr/package.art` with its history: `git filter-repo --path system/spr/package.art` on a fresh clone (31 commits), merged with `--allow-unrelated-histories`. filter-repo rewrites SHAs. The path list and the old-to-new commit map are kept here: [`docs/migration/spr-5dd0c62-schema.paths`](docs/migration/spr-5dd0c62-schema.paths) and [`docs/migration/spr-5dd0c62-schema.commit-map`](docs/migration/spr-5dd0c62-schema.commit-map) (31 kept commits). |
| Cut | The nodes (from `// ---- nodes` to the end) and `import system.contracts.*`, which only the SprLaneTruth node needed. The nodes move with their code: SprConsumer, SprTerrain (and later SprStereo) to chariot-spatial; truth, recording and replay nodes to chariot-workbench; SprPerceptFront to chariot-perception. |
| Compatibility | Package name `system.spr`, message names, field numbers and options unchanged. The generated `spr.proto` (sha256 `f1e41b82…`) and `spr.options` (`d09311b1…`) are **byte-identical** to the ones artheia 7f78e98 generates from spr@5dd0c62's full package. `spr_codecs.hh` is smaller, because codecs for the nodes' inbound types are generated with the nodes. |
| Generated | `src/spr/lib/`, `src/spr/impl/` and `proto/system/spr/` (artheia 7f78e98, `gen-fc-lib system/spr/package.art --out src/spr --proto-out proto --ns ara::spr`), tracked and diffed by CI like the contracts package. |
| Licence | No licence file in the source (spr@5dd0c62); the org licence is an open owner decision. `license_review: pending` in the master lock. Same as chariot-spatial MIGRATION.md, Licence row. |
| Secrets | Full-history scan of the filtered history: no keys, tokens, key files or addresses. |
| Tests | `test/spr_wire_test.cc`: the frame header with every repeated field at its cap (16 layers, 32 movers, 32 objects, 16 boundaries), an over-full count refused, the range set at 128 observations, and the enum values that fix the wire. |
| Archive pointer | perotheia-packages/spr (`https://github.com/perotheia-packages/spr.git`) stays as is until migration acceptance. Same as chariot-spatial MIGRATION.md, Archive pointer row. |

## 2026-12-29: P10 from spr perception-ext 39436fe (owner: merge the extension branch)

- SprObject gains the P10 fields (SPR-EXTENSIONS §6): `filled`, `class_probs[16]`, `n_views`, `exist_logodds_c`, `z_bottom_cm`, the (x, y, yaw) pose covariance (upper triangle), and the variances of the extents and of `z_bottom`. Proto field numbers are 13 to 27, all after `source = 12`, so old decoders skip them.
- The branch was rebased on 5dd0c62, the imported commit, without conflicts. Its `package.art` part is commit 78eeec1, with the original author kept. Its test part went to chariot-spatial.
- The header's static nanopb max is now 14,197 B, up from 8,341 B. The limit is 65,000. `spr_wire_test` passes at every cap.
- The fields are for the 3D-objects work on subject s-03e95497: multi-view mask hulls on the sides and stereo fusion at front and back.

| Field | Content |
|---|---|
| Source | perotheia-packages/spr, branch `perception-ext`, `39436fef68c5b8039607dd363cde55bd8c0fa1f0`: three commits on `0d7cbdfa35b854b0c3f0887c3ecb742e6e4b7ad5` (`b6f397101b80483a65799a5202cf55b80cd0351d`, `1740c2afce911189b411cd57077fee29975d0a23`, `39436fef68c5b8039607dd363cde55bd8c0fa1f0`). Paths: `system/spr/package.art`, `src/impl/spr_compat_test.cc`, `docs/SPR-EXTENSIONS.md`. Replaces "not taken" in the SPR section's Source row. |
| Destination | `system/spr/package.art` here (78eeec1). The test and the docs are in chariot-spatial (commit map below). |
| Split method | Rebased on 5dd0c62 without conflicts, then each part applied to the repository that owns its path. No squash. 39436fe is split one-to-two: its `package.art` hunk is 78eeec1 here, its test hunk is chariot-spatial 01ca8b1. Author and author date kept. The intermediate rebased SHAs are not kept; the map uses the original branch SHAs. |
| Generated | `proto/system/spr/spr.proto` (SprObject fields 13-27) and `spr.options` (`class_probs max_count:16`) regenerated in 78eeec1 with artheia 7f78e98; `src/spr/lib/` unchanged. The source tracks no generated proto. |
| Removed | Nothing beyond the SPR section's cut. The P10 hunk touches only `SprObject`. |
| Licence | No licence file in the source (`39436fe`, `5dd0c62`); the org licence is an open owner decision. `license_review: pending` in the master lock. |
| Secrets | The three source commits (messages and diffs), the full content of every file they touch at those commits, and the diffs of the four destination commits (78eeec1; chariot-spatial 46ac402, 8239bed, 01ca8b1): **none** (scan below). |
| Compatibility | Master [`08d7b8c`](https://github.com/chariot-ai-dev/chariot/commit/08d7b8c7f19bef788ed95256652229b190cedd3a) pins this repository at `ca8e8bd` and chariot-spatial at `23213e0`; the pins are the same at `3c4e107` and `74aa5b3`. Current run record: [chariot-testing 8971afb runs/2026-12-29-chariot-3c4e107-cold-g0.md](https://github.com/chariot-ai-dev/chariot-testing/blob/8971afb7e3659933039ecf70353461a0d8cb3f6a/runs/2026-12-29-chariot-3c4e107-cold-g0.md): cold G0 PASS at master 3c4e107, `@chariot_contracts//test:all` 2/2 (spr_wire_test, wire_test), `@chariot_spatial//test:all` 5/5 (spr_compat_test carries T8/T9). Earlier: the master lock bump [`74aa5b3`](https://github.com/chariot-ai-dev/chariot/commit/74aa5b3520131a95d23994a83da5666614373189), 7/7 uncached. |
| Archive pointer | perotheia-packages/spr (`https://github.com/perotheia-packages/spr.git`), branch `perception-ext` at `39436fe`, kept read-only until migration acceptance. This is policy only: the GitHub archive flag is not set. |

Commit map, both destinations:

| spr `perception-ext` | chariot-contracts | chariot-spatial | Relation | Content check |
|---|---|---|---|---|
| `b6f397101b80483a65799a5202cf55b80cd0351d` (§6 worked example) | none | `46ac402481501fac2c3febeea416a2802c1b8db7` | one-to-one | patch-id `3e095d7c…` and `docs/SPR-EXTENSIONS.md` blob `f686a3fa…` on both sides |
| `1740c2afce911189b411cd57077fee29975d0a23` (§6 P10 revision) | none | `8239bed71f8241189395c0a57e65a53ff0d8f149` | one-to-one | patch-id `5d0c50f4…` and blob `efa7c7e2…` on both sides |
| `39436fef68c5b8039607dd363cde55bd8c0fa1f0` (P10 schema, T8/T9) | `78eeec18b15e40995308bfeb8d126c87b804dc56` (`system/spr/package.art`) | `01ca8b19511897c5be2a6145b77b3d78c4a05fd6` (`src/impl/spr_compat_test.cc` → `test/spr_compat_test.cc`) | one-to-two split | `package.art` patch-id `4a8bc89b…` on both sides. Test: the 52 non-blank added lines hash to sha256 `ab00881e…` on both sides; the context differs only by the restructure's include paths (`impl/` → `spr/`) |
| none | `ca8e8bd117322c8ade4c3a0632878dd786086aea` | `23213e0aa6d5f16c124d1effe46c38fb7fde2a19` | record only | `MIGRATION.md` |

Codegen check: the rebase rebuilt in a scratch clone and regenerated gives `spr.proto` sha256 `74cafbb9…` and `spr.options` `7a89d01c…`, byte-identical to `ca8e8bd`'s. The same method on 5dd0c62 reproduces `f1e41b82…`/`d09311b1…` above.

Method (pascal, 2026-12-29; `$SPR` a clone of perotheia-packages/spr, `$C` this repository, `$S` chariot-spatial):

```sh
# messages, author and author date
git -C $SPR log --format='%H %an %ad %s' --date=iso-strict 0d7cbdf..origin/perception-ext
git -C $C   log --format='%H %an %ad %s' --date=iso-strict 7d55e6b..ca8e8bd
git -C $S   log --format='%H %an %ad %s' --date=iso-strict 1be624b..23213e0
# per-file patch-id and blob hash
pid() { git -C $1 show $2 -- $3 | git patch-id --stable; }
pid $SPR b6f3971 docs/SPR-EXTENSIONS.md;  pid $S 46ac402 docs/SPR-EXTENSIONS.md   # 3e095d7c…
pid $SPR 1740c2a docs/SPR-EXTENSIONS.md;  pid $S 8239bed docs/SPR-EXTENSIONS.md   # 5d0c50f4…
pid $SPR 39436fe system/spr/package.art;  pid $C 78eeec1 system/spr/package.art   # 4a8bc89b…
git -C $SPR rev-parse 1740c2a:docs/SPR-EXTENSIONS.md; git -C $S rev-parse 8239bed:docs/SPR-EXTENSIONS.md   # efa7c7e2…
git -C $SPR show 39436fe -- src/impl/spr_compat_test.cc | grep '^+[^+]' | sha256sum   # ab00881e…
git -C $S   show 01ca8b1 -- test/spr_compat_test.cc     | grep '^+[^+]' | sha256sum   # ab00881e…
# codegen: in a scratch clone, on a detached origin/perception-ext
git rebase --onto 5dd0c62 0d7cbdf
#   export HEAD; replace system/contracts (a symlink to a sibling checkout) with this repository's 43494de:system/contracts
artheia gen-fc-lib system/spr/package.art --out $G/src --proto-out $G/proto --ns ara::spr   # artheia 7f78e98
sha256sum $G/proto/system/spr/spr.proto $G/proto/system/spr/spr.options
```

Secret scan: `git -C $SPR show b6f3971 1740c2a 39436fe`, `git show <commit>:<file>` for every file those commits touch, `git -C $C show 78eeec1` and `git -C $S show 46ac402 8239bed 01ca8b1`, each searched with `grep -cE` for PEM private keys; GitHub, Hugging Face, AWS, Slack, OpenAI-style and Google API keys; password, secret, token and API-key assignments; signed-URL parameters (`X-Amz-Signature`, `X-Amz-Credential`, `sig=`, `token=`, `Signature=`); private IPv4 ranges (10/8, 172.16/12, 192.168/16); home-directory paths; `claude.ai`; `.pem`, `.key`, `.p12` names. Result: 0 hits. Also 0 IPv4 addresses of any range and 0 URLs. A planted positive control hit 5/5. gitleaks and trufflehog are not installed on pascal.

## 2026-12-29: the system.mavlink schema from chariot_ws@7a03231

The messages, enums and interfaces of the MAVLink connector. Its nodes and libraries go to chariot-vehicle in a step of their own.

| Field | Content |
|---|---|
| Source | perotheia-packages/chariot_ws, branch `main`, `7a032319d196cffa8bcfb4542c75ab69f1feb43d`, path `packages/mavlink/system/mavlink/package.art`. |
| Destination | `system/mavlink/package.art` |
| Split method | One `git filter-repo` pass on a fresh clone of `main`: that path only, renamed; 3 commits, merged with `--allow-unrelated-histories`. Authors, dates and file contents are unchanged. In the commit messages the subject (without test counts) and the `Co-Authored-By` lines are kept; the bodies are dropped, because they describe parts of the source commits that are not here. Rules and old-to-new map (the kept commits): [`.paths`](docs/migration/chariot_ws-7a03231-mavlink-schema.paths), [`.message-callback.py`](docs/migration/chariot_ws-7a03231-mavlink-schema.message-callback.py), [`.commit-map`](docs/migration/chariot_ws-7a03231-mavlink-schema.commit-map). |
| Cut | The nodes `MavCtrl` and `MavLink` (from `// ---- nodes` to the end), and `import system.contracts.*`, which only they needed. They become the package `system.vehicle` in chariot-vehicle. |
| Changed | The header comment. Every message, enum and interface is verbatim, `MavDriveCmd` included: unifying it with `AckermannCmd` is a change of its own. |
| Compatibility | Package name `system.mavlink`, message names, field numbers, enum values and options unchanged. `mavlink.proto` (sha256 `3075b185…`) and `mavlink.options` (`86f4e8f0…`) are **byte-identical** to the ones generated from the undivided package at 7a03231. That holds for artheia `d210760` (the prototype's), `7f78e98` (this CI's) and `3c8e4a3` (the Theia pin's). |
| Generated | `src/mavlink/lib/`, `src/mavlink/impl/` and `proto/system/mavlink/` (`gen-fc-lib system/mavlink/package.art --out src/mavlink --proto-out proto --ns ara::mavlink`), tracked and diffed by CI like the other packages. |
| Tests | `test/mavlink_wire_test.cc`: golden bytes for the 7 messages, encoded by `protoc` from the prototype's schema with every field set, strings and repeated fields full. nanopb must write exactly these bytes and read them back; every enum value and the number of values are fixed at compile time; a repeated field over its cap is refused. |
| Licence | Project-owned; no licence file in the source. Apache-2.0 here ([LICENSE](LICENSE), owner decision 2026-12-29). No third-party source moved. |
| Secrets and privacy | Every blob, path, commit message and identity added by this import: no keys, tokens, passwords, network addresses, host names, home or data paths, or binaries. Each pattern was first shown to find a planted example that a later commit deletes. The commits keep the prototype's author identity, as in the earlier imports. |
| Archive pointer | perotheia-packages/chariot_ws stays as is until migration acceptance. |

Open, carried over unchanged:
- `MavRequest` and `MavRequestCast` have the same fields on purpose: Theia keeps one handler per message type and node, and a type used for both a call and a feed would never answer the call.

## 2026-12-29: additions for the connector's behaviour

Only new fields and values, each after the last one of its message or enum. No name, number or type that existed has changed, so the import's compatibility row still holds for the part taken from the prototype.

| Where | Added | Meaning |
|---|---|---|
| `MavRefuse` | 11 `STALE_DATA`, 12 `CONFIG`, 13 `STOPPING`, 14 `TOO_SOON` | 11 was in use without a name; 12: the connector's parameters cannot be used; 13: a stop is not confirmed yet; 14: within 2 s of a refused mode |
| `MavEventKind` | 22 `WITHDRAWN`, 23 `CONDITION_LOST`, 24 `CMD_REFUSED`, 25 `RELEASE_NEEDED` | an accepted request that never left; the EKF's position lost or a failsafe while driving; a command not taken; the controller's parking brake waits for a person |
| `MavCmdRefuse` | new enum, 0 to 8 | why a command was not taken |
| `MavState` | 35 `samples`, 36 to 43 `*_age_ms`, 44 `parking_brake` with the new enum `MavBrake` | which reports have come on this connection, and how old each is; the brake as the status texts tell |
| `MavHealth` | 19 `tx_withdrawn`, 20 `cmds_refused`, 21 `last_cmd_refuse`, 22 `config_error`, 23 `stops`, 24 `stop_tries`, 25 `stop_age_ms` | the counters and texts for the above; which stops nobody has confirmed yet |
| `AckermannCmd` | 13 `ts_ms` | when the command was made, CLOCK_MONOTONIC of the computer, ms. 0 = not dated: chariot-vehicle refuses it, other consumers do not look at it |

`MavDriveCmd` had its `ts_ms` from the start, but the prototype did not look at it. chariot-vehicle now refuses a command without one, too (`MAV_CMD_UNDATED`): a publisher that left it at 0 no longer drives.

Comments that no longer matched the connector are corrected: a command gap is a stop (rule 1), `CMD_STALE` and `ZEROING` no longer occur, an OK to a request means accepted, not sent. An unknown battery percentage is -1, not NaN; and without a GPS fix `lat` and `lon` can be 0 / 0 although the position bit is set, so a reader looks at `gps_fix`.

Compatibility, checked in both directions with `protoc`: for the 7 `system.mavlink` messages the old and the new schema give the same bytes for the old fields; an old reader keeps every field it knows and skips the new ones; a new reader of old bytes finds 0 in the new fields. Of the 74 messages and enums of the three packages none lost or changed a field. `test/mavlink_golden.hh` (the prototype's bytes) is unchanged; `test/mavlink_golden_2.hh` holds messages with the new fields.
