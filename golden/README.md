# Goldens (I0)

One directory per golden recording, as `theia tap record` writes it, from a live run
after the step 8 switch (INTEGRATION.md 5). CI runs `tools/check.py` on each; a golden
must pass its checker. Recorded by bond003 on the CARLA rig:

    theia tap record golden/<name> --tipc EgoStateFeed,TrajectoryFeed,AckermannCmdFeed,ControlDiagnosticsFeed,PlanStatusFeed,RouteFeed,BehaviourFeed --instance 3 --seconds 60

Keep a golden small (a minute); only the `.jsonl` + `meta.yaml` are committed.

## The goldens (2026-11-13, bond003, the switched stack)

carla_ws day0 b0a07c6 (contracts e2fc3ce, planner f7fb496, spr de7a33b, theia e40ddab);
CARLA 0.9.15 real time, Town01, planner + Controller, statics on within 20 m, SprTruth movers;
`theia tap record --tipc EgoStateFeed,TrajectoryFeed,AckermannCmdFeed,BehaviourFeed,PlanStatusFeed,ControlDiagnosticsFeed --instance 3 --seconds 30`.
The `.jsonl` are gzipped (`gzip -9 -n`); `tools/check.py` reads either.

| golden | EgoState | Trajectory | AckermannCmd | ControlDiagnostics | PlanStatus | BehaviourCmd |
|---|---|---|---|---|---|---|
| parked_in_lane  | 669 | 301 | 670 | 673 | 302 | 251 |
| slow_lead       | 675 | 302 | 677 | 680 | 303 | 249 |
| crossing_walker | 667 | 301 | 668 | 672 | 303 | 243 |

Not in them: RouteFeed (not recorded in this run).
