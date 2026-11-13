# Goldens (I0)

One directory per golden recording, as `theia tap record` writes it, from a live run
after the step 8 switch (INTEGRATION.md 5). CI runs `tools/check.py` on each; a golden
must pass its checker. Recorded by bond003 on the CARLA rig:

    theia tap record golden/<name> --tipc EgoStateFeed,TrajectoryFeed,AckermannCmdFeed,ControlDiagnosticsFeed,PlanStatusFeed,RouteFeed,BehaviourFeed --instance 3 --seconds 60

Keep a golden small (a minute); only the `.jsonl` + `meta.yaml` are committed.
