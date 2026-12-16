---
name: p1-scheduler-policies
description: Use when adding or reviewing deterministic in-process scheduling policies in LocalAIOS while preserving SchedulerV2 behavior.
---

# P1 Scheduler Policy Workflow

## When to use
Use for changes to `SchedulerV2` policy selection, CFS-lite/FIFO/PRIORITY behavior, or vruntime arithmetic.

## Preconditions
- Read `HANDOFF.md`, `AGENTS.md`, `TASK.md`, and `docs/design-decisions.md`.
- Record `git status --short`; preserve existing and untracked files.
- Confirm policy order, tie-breaks, empty-candidate behavior, and numeric-bound behavior with the owner before changing the contract.

## Steps
1. From `LocalAIOS/`, run `cmake --build build` and `ctest --test-dir build --output-on-failure` before edits.
2. Trace policy callers and task lifecycle code in `include/core/SchedulerV2.h`, `src/core/SchedulerV2.cpp`, `include/core/Task.h`, and `src/core/Task.cpp`.
3. For a bug, add a deterministic regression test and run it red before changing production code.
4. Keep policy inputs read-only and READY-only. Keep task ownership, state changes, accounting, locks, and thread lifecycle in `SchedulerV2`.
5. Reject unsupported policies explicitly. Keep tests deterministic and active in Release builds.
6. Run default and Release build/CTest, inspect the complete diff (including new files), and run `git diff --check`.
7. Route changes through read-only QA, then Security review, then PM diff and gate review; record results in `PROGRESS.md` and `TASK.md`.

## Verify
```powershell
cmake --build build
ctest --test-dir build --output-on-failure
cmake --build build/cmake-build-release --config Release
ctest --test-dir build/cmake-build-release -C Release --output-on-failure
git diff --check
```
Expected result: all build commands exit 0, CTest reports all registered tests passed in both configurations, and diff check reports no whitespace errors.

## Pitfalls
- `assert` may compile out under `NDEBUG`; use always-active checks.
- Static reselection tests do not prove selection changes after dispatch changes vruntime.
- Adding one to a selected task at `LONG_MAX` can overflow signed `long`; test the scheduler-level boundary and saturate before addition.
- README must distinguish constructor-based policy selection from future YAML startup wiring and plugin loading.

## Provenance
- 2026-12-08, LocalAIOS P1: default and Release build/CTest each passed 3/3 after QA and Security review. QA re-review reported 0 findings; Security read-only review reported 0 findings. Pre-fix LONG_MAX regression failure was reported by the implementation handoff and is recorded in `PROGRESS.md`.
- Not verified: other compilers/platforms and runtime plugin loading.
