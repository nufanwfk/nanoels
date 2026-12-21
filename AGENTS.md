# Repository instructions

## Panel interface

- Treat Nextion compatibility as a requirement for every panel-interface change.
- Use Nextion-compatible commands and behavior that work with physical Nextion
  panels and openHASP's Nextion emulation.
- Keep controller-to-panel behavior independent of openHASP-specific commands,
  metadata, and styles.

## Central project backlog and diary

- The documentation-only branch `local/tasks` is the canonical home of
  all NanoELS project TODOs, development decisions, results and handoff.
  Before starting or resuming work, read `git show local/tasks:BACKLOG.md`
  and `git show local/tasks:DEVELOPMENT.md`. Imported UI and bench tasks
  are at `local/tasks:UI_BACKLOG.md` and
  `local/tasks:h5/UI_BENCH_BACKLOG.md`.
- Update TODOs and diary on `local/tasks`; do not create independent
  backlogs on code branches or merge `local/tasks` into firmware.
  See `TASKS.md`. Read the central `local/tasks:AGENTS.md` and
  `local/tasks:docs/motion-rmt-contract.md` before motion changes. Preserve current checkout and all applicable
  architecture, safety, compilation and test-approval rules.
