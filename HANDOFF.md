# Handoff

## Goal

Serialize concurrent `SchedulerV2::start()` and `stop()` calls while preserving
existing sequential behavior and plugin lifetime ordering.

## Read

- `AGENTS.md` and `LocalAIOS/AGENTS.md`
- `git status --short`, `git diff --stat`, and the complete lifecycle diff
- `TASK.md`, the latest P5 entry in `PROGRESS.md`, and
  `LocalAIOS/docs/design-decisions.md`
- `LocalAIOS/include/core/SchedulerV2.h`, `LocalAIOS/src/core/SchedulerV2.cpp`,
  and `LocalAIOS/tests/scheduler_v2_test.cpp`

## Change

Owner approved serialized concurrent start/stop behavior. A failing test was
observed on the prior implementation, then lifecycle locking and concurrent
tests were added on `codex/localaios-p5-serialized-lifecycle`. The P4 draft PR
#3 is open against `main` and includes the P3 config prerequisite because P3
has not been merged. Do not mix P5 changes into that PR.

## Must not change

- Do not commit or push P5 without explicit owner authorization.
- Do not merge or force-push.
- Do not edit owner-untracked `LocalAIOS/docs/project-plan.md` or
  `LocalAIOS/tools/__pycache__/`.
- Preserve C++17, CLI/config contracts, scheduler timing/policies, and plugin
  ABI/fallback behavior.

## Acceptance tests

- Concurrent start/start, stop/stop, and mixed start/stop tests pass.
- Default and Release builds and full CTest pass; clang-tidy exits 0.
- Review the full diff and preserve the no-worker `stop()` behavior.
- Obtain authorization before committing or publishing P5. Keep P4 unmerged.

## Out of scope

Concurrent destruction with method calls and merging the P4 branch.
