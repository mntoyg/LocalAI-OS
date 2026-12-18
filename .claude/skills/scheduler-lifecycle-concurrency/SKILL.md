---
name: scheduler-lifecycle-concurrency
description: Use when changing concurrent SchedulerV2 start, stop, worker join, or destruction behavior.
---

# Scheduler Lifecycle Concurrency

## When to use

Use for changes to `SchedulerV2::start()` or `SchedulerV2::stop()` and their
worker-thread lifecycle.

## Preconditions

- Read `HANDOFF.md`, `TASK.md`, `LocalAIOS/docs/design-decisions.md`, and
  `LocalAIOS/AGENTS.md`.
- Confirm the owner-approved lifecycle contract. Current behavior serializes
  concurrent start/stop calls per instance. Concurrent destruction with method
  calls is unsupported.
- Record the default and Release build/CTest baseline before editing.

## Steps

1. Add a deterministic `ThreadGate` using `std::condition_variable` to release
   multiple callers together. Do not add sleeps to tests.
2. Characterize concurrent starts, concurrent stops, mixed start/stop calls,
   and `stop()` when no worker was started.
3. Confirm the test fails on the old lifecycle code. The reproduced symptom was
   `terminate called without an active exception` under concurrent starts.
4. Guard scheduler thread creation, join, and lifecycle transitions with one
   per-instance lifecycle mutex. Do not hold the task mutex while joining.
5. Keep plugin destruction after the scheduler worker has joined. Preserve
   `stop()` as a no-op for manual dispatch when no worker was running.
6. Document the public contract in `API.md` and the decision record.

## Verify

- `cmake --build LocalAIOS/build` and
  `ctest --test-dir LocalAIOS/build --output-on-failure`
- Build and run the full CTest suite in the configured Release directory.
- `python LocalAIOS/tools/run_clang_tidy.py --build-dir LocalAIOS/build/p4-mingw-release`
- `git diff --check`
- Run Linux and Windows GitHub Actions after authorized publication.

## Pitfalls

- Capture local values explicitly in test lambdas for MSVC. Missing capture of
  `startCallers` produced C3493 in the first Windows CI run.
- A stopped scheduler may still hold a joinable worker after automatic tick
  completion. Join it before starting another worker or destroying plugins.
- Do not claim concurrent object destruction is safe.

## Provenance

- Verified on LocalAI-OS commits `2e03d56` and `8f7adae`.
- The initial Windows CI run exposed MSVC C3493. The corrected commit passed
  Linux and Windows GitHub Actions run #13.
