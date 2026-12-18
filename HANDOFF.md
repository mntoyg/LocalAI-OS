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

Owner approved serialized concurrent start/stop behavior. P5 was committed as
`2e03d568a96054d00b091dbc144374bff21324fc` and pushed on
`codex/localaios-p5-serialized-lifecycle`. GitHub Actions run #12 passed Linux
and failed Windows compilation because MSVC requires explicit lambda capture
of `startCallers`. The local follow-up captures it explicitly and passes the
focused MinGW default and Release tests. Follow-up commit
`8f7adae935fe28eba1e2a3b0bdf25a4ea3835ffe` passed GitHub Actions run #13 on
Linux and Windows. The P4 draft PR #3 is separate and includes the P3 config
prerequisite because P3 has not been merged.

## Must not change

- Do not merge or force-push.
- Do not edit owner-untracked `LocalAIOS/docs/project-plan.md` or
  `LocalAIOS/tools/__pycache__/`.
- Preserve C++17, CLI/config contracts, scheduler timing/policies, and plugin
  ABI/fallback behavior.

## Acceptance tests

- Concurrent start/start, stop/stop, and mixed start/stop tests pass.
- Default and Release builds and full CTest pass; clang-tidy exits 0.
- Review the full diff and preserve the no-worker `stop()` behavior.
- Decide separately whether to open a P5 draft PR. Keep both branches unmerged.

## Out of scope

Concurrent destruction with method calls and merging the P4 branch.
