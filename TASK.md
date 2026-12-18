# Active Task

## Goal

Improve scheduler, configuration, and runtime-plugin reliability with small,
deterministic regression-coverage slices. Keep ThreadPool and demo mode deferred.

## Done

- P3 startup configuration is committed and pushed on
  `codex/localaios-p3-config-startup` at
  `e0d4dddfc2b2ae82e805b4efa7e5f5e2e1d3f6cf`.
- GitHub Actions run #8 passed Linux lint/build/tests and Windows build/tests.
- Owner approved graceful CLI exit and scheduler stop on stdin EOF.
- Owner approved sleep durations from 1 through `INT_MAX` only.
- P4 plugin callback tests cover nonzero callback status and exceptions,
  plugin disablement, and persistent CFS-lite fallback.
- P4 EOF handling stops the scheduler cleanly with process-level regression
  coverage for active scheduler shutdown on closed stdin.
- P4 sleep validation rejects zero/negative ticks before scheduler mutation and
  CLI syscall dispatch; one-tick wake behavior is tested.
- P4 task-ID parsing validates all seven PID-bearing CLI commands before
  syscall dispatch. Tests cover `INT_MAX`, above-range, negative, PID 0, and
  both `kill` forms.
- Sleep ticks now accept only `1..INT_MAX` at CLI dispatch. Process tests cover
  `INT_MAX`, `INT_MAX + 1`, zero, negative, and malformed input with stable
  diagnostics before syscall dispatch.
- Plugin, EOF, sleep minimum/maximum, and task-ID slices passed MinGW default
  and Release CTest 7/7, clang-tidy exit 0, and `git diff --check`. Independent
  QA found no blockers in the sleep-tick boundary slice.
- Sequential scheduler lifecycle tests now cover initial stopped state,
  start, duplicate start, stop, repeated stop, restart, and destruction while
  running. QA closed the duplicate-start coverage finding after synchronized
  output capture was added.
- The P4 Codex Security diff scan reviewed 15 changed-text files against the
  working-tree snapshot and reported 0 findings. It records concurrent
  lifecycle semantics as follow-up because no public contract is approved.
- Final MinGW default and Release CTest passed 7/7. clang-tidy exited 0 with
  warning-generated notices and one filtered warning. `git diff --check` passed.
- Added the reusable `p4-scheduler-cli-reliability` project skill and verified
  its ignored Codex mirror matches the `.claude/skills/` source.
- Codex Security scan of P3 revision `e0d4ddd` completed with 0 reportable
  findings. CLI and scheduler-input issues were treated as reliability work,
  not security findings.
- Owner authorized P4 branch publication. P4 was committed as
  `59aa6f0c1f47b6c62a0b18117a351f9dd96f4af2` on
  `codex/localaios-p4-reliability` and pushed. GitHub Actions run #9 passed
  Linux clang-tidy/build/tests and Windows build/tests.
- Owner approved concurrent `SchedulerV2::start()` and `stop()` calls being
  serialized per instance. P4 draft PR #3 is open against `main`; it includes
  the unmerged P3 configuration prerequisite. GitHub Actions run #11 passed on
  the P4 head.
- Added the verified `scheduler-lifecycle-concurrency` project skill under
  `.claude/skills/` and mirrored it in ignored `.codex/skills/`.

## Current Slice

P4 has a draft PR and passing hosted CI. P5 lifecycle changes were committed
and pushed as `2e03d568a96054d00b091dbc144374bff21324fc` on
`codex/localaios-p5-serialized-lifecycle`. The follow-up capture fix is
`8f7adae935fe28eba1e2a3b0bdf25a4ea3835ffe`. GitHub Actions run #12 exposed an
MSVC test-lambda capture error and run #13 passed Linux clang-tidy/build/tests
and Windows build/tests.

## Role Assignments

- Architect: retained CFS-lite, policy, timing, and plugin ABI contracts. The
  owner approved serialized concurrent start/stop calls.
- Scheduler/Plugin: added a lifecycle mutex for worker creation, join, and
  transitions. Destruction concurrent with method calls remains unsupported.
- Config/CLI: no changes in P5.
- QA: test-first reproduced `terminate called without an active exception` on
  concurrent starts before the fix. The follow-up commit's pre-commit hook
  passed clang-tidy, build, and CTest 7/7.
- Security: manual review checked lifecycle lock order and join-before-plugin-
  destruction with no issue found. The automated diff scan was canceled before
  review because its inventory included owner-untracked project-plan.md.
- PM: P4 draft PR #3 is open. P5 run #13 passed Linux and Windows CI.

## Next Slices

1. Decide whether to open a draft PR for P5, keeping it separate from P4 PR #3.
2. Keep both branches unmerged until separately authorized.

## Open Risks

- Concurrent destruction with method calls remains unsupported.
- Local MSVC Release compilation failed because MSVC and MSYS UCRT headers were
  mixed. Hosted P3/P4 Windows CI passed; local toolchain contamination remains
  unisolated.
- The P5 security diff scan was canceled before review because its inventory
  included owner-untracked `LocalAIOS/docs/project-plan.md`; manual review found
  no issue, and no automated security result is claimed.

## Must Not Change

- Keep C++17, CFS-lite default, policy ordering, scheduler tick defaults,
  plugin ABI V1, config schema, and plugin fallback semantics.
- Do not claim runtime plugins are sandboxed or able to stop a hung callback.
- Do not edit `LocalAIOS/docs/project-plan.md` or
  `LocalAIOS/tools/__pycache__/`.
- Do not merge without explicit owner authorization.
