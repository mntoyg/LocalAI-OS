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

## Current Slice

P4 implementation, local review, publication, and hosted CI are complete for
commit `59aa6f0c1f47b6c62a0b18117a351f9dd96f4af2`. No PR has been created and
the branch has not been merged. See `HANDOFF.md` for follow-up planning.

## Role Assignments

- Architect: preserved existing contracts and separated reliability behavior
  into reviewable slices.
- Scheduler/Plugin: added callback failure coverage, sleep-bound validation,
  and sequential lifecycle characterization without changing synchronization.
- Config/CLI: added EOF cleanup and checked task-ID/sleep-tick parsing.
- QA: reviewed the sleep boundaries and lifecycle tests; no open findings.
- Security: P4 diff scan completed with 0 reportable findings across 15 changed
  text files; concurrent lifecycle semantics remain a product follow-up.
- PM: local and hosted acceptance gates passed; P4 remains an unmerged branch.

## Next Slices

1. Decide whether to open a draft PR for `codex/localaios-p4-reliability`.
2. Keep the branch unmerged until separately authorized.

## Open Risks

- Concurrent start/stop support has no approved public contract. Do not change
  synchronization or promise that behavior in this slice.
- Local MSVC Release compilation failed because MSVC and MSYS UCRT headers were
  mixed. Hosted P3 Windows CI passed; local toolchain contamination remains
  unisolated.
- P4 is pushed but has no PR yet. No merge authorization has been given.

## Must Not Change

- Keep C++17, CFS-lite default, policy ordering, scheduler tick defaults,
  plugin ABI V1, config schema, and plugin fallback semantics.
- Do not claim runtime plugins are sandboxed or able to stop a hung callback.
- Do not edit `LocalAIOS/docs/project-plan.md` or
  `LocalAIOS/tools/__pycache__/`.
- Do not merge without explicit owner authorization.
