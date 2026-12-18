---
name: p4-scheduler-cli-reliability
description: Use when hardening LocalAIOS CLI inputs, sleep transitions, plugin failure fallback, or scheduler lifecycle behavior.
---

# P4 Scheduler and CLI Reliability

## When to use

Use for bounded CLI numeric parsing, EOF cleanup, scheduler sleep validation,
plugin callback failure coverage, or sequential scheduler lifecycle tests.

## Preconditions

- Read `HANDOFF.md`, both `AGENTS.md` files, `TASK.md`, and `PROGRESS.md`.
- Record `git status --short` and preserve owner-owned untracked files.
- Verify CLI, syscall, scheduler, plugin, and test signatures before editing.
- Keep public behavior, policy ordering, scheduler timing, and plugin ABI stable
  unless the owner approves a contract change.

## Steps

1. From `LocalAIOS/`, run `cmake --build build` and
   `ctest --test-dir build --output-on-failure` before editing.
2. For PID or tick inputs, parse into a wide signed type, require full input
   consumption, validate the destination type's bounds, then cast.
3. Accept sleep durations only from 1 through `INT_MAX` before syscall
   dispatch. Keep the scheduler's lower-bound guard before state mutation.
4. On `std::getline` failure, stop the scheduler and return from the CLI.
5. Test plugin nonzero statuses and thrown exceptions. Verify plugin disablement
   and continued CFS-lite fallback without claiming sandboxing.
6. Characterize only sequential scheduler start/stop/restart/destruction unless
   the owner approves a concurrent lifecycle contract. Join workers before
   restoring any test output buffer.
7. Use deterministic process or state assertions. Make checks active in Release
   builds. Demonstrate the regression test failing before a production fix.
8. Run default and Release builds/CTest, `python tools/run_clang_tidy.py
   --build-dir build/<release-dir>`, and `git diff --check`.
9. Request read-only QA, perform a security diff review, inspect every diff hunk,
   then record measured results in `TASK.md` and append to `PROGRESS.md`.

## Verify

Expected result is all registered CTests passing in both configurations,
clang-tidy exiting 0, and `git diff --check` exiting 0. Report warnings and any
unavailable compiler or hosted CI separately.

## Pitfalls

- `long` width differs between Windows and LP64 platforms. Reject values above
  `INT_MAX` before passing them to an `int` scheduler API.
- Zero-tick sleep can leave a task sleeping indefinitely. Reject it at both the
  CLI and scheduler boundaries.
- End-of-input can otherwise cause a prompt loop. Exercise `run` followed by
  closed stdin in a process-level test.
- Capturing `std::cout` while the worker runs requires synchronized writes and
  restoration only after the worker has stopped.
- Do not infer concurrent lifecycle guarantees from sequential tests.

## Provenance

Verified on 2026-12-17 in LocalAIOS P4 reliability work. MinGW default and
Release CTest each passed 7/7, clang-tidy exited 0, and `git diff --check`
passed. Hosted CI and local MSVC Release remain unverified for the P4 changes.
