# Scheduling and Runtime Plugin Contract

**P0 status:** Approved by the project owner on 2026-12-08.

**P2 status:** Approved by the project owner on 2026-12-16.

- Keep `SchedulerV2` as the application's active scheduler.
- Keep CFS-lite as the default policy and preserve its current lowest-`vruntime` selection and insertion-order tie break.
- The initial policy set is CFS-lite, FIFO, and PRIORITY.
- Policies receive only a read-only view of READY tasks and choose a candidate or no candidate. `SchedulerV2` remains responsible for task state, runtime accounting, locking, and scheduler-thread lifecycle.
- FIFO follows the original `addTask` insertion order. Dispatch and wake do not move a task to the end; consequently, the earliest still-READY task may be selected again.
- PRIORITY chooses the numerically highest priority. Equal priorities use original `addTask` order.
- `vruntime` saturates at `LONG_MAX` rather than overflowing; a task at `LONG_MAX` remains schedulable and its counter stays at the maximum.
- If there is no READY task, selection returns no candidate. The background loop keeps its existing tick bookkeeping and sleeping-task countdown behavior.
- The application will select its startup policy through `config/system.yaml`. P1 adds a testable policy-injection seam; parsing, schema validation, and startup wiring are P3.
- Runtime plugin ABI, ownership/lifetime, and failure behavior are specified below and in `docs/plugin-abi.md`.

## P2 runtime plugin decisions

- Runtime plugins use the versioned, C-compatible ABI V1 in `include/plugin/PluginApi.h`; the C++ `AIPlugin` interface is not loaded across the runtime boundary.
- Plugins receive an immutable READY-candidate snapshot containing PID, priority, and vruntime. They return an index, while `SchedulerV2` retains all task ownership and state changes.
- Plugin loading occurs during scheduler construction. The plugin instance and library remain alive until scheduler shutdown, with the instance destroyed before the library is unloaded. Hot reload is out of scope.
- Load, initialization, callback, and invalid-index failures use CFS-lite for the rest of that scheduler's lifetime.
- Plugins execute in-process and are trusted code. Callbacks must return promptly and must not throw across the ABI. Process isolation and hard callback timeouts are out of scope.
- The CLI selects a plugin with `--scheduler-plugin <library-path>` until P3 config startup wiring is implemented.

Details and the API lifecycle are documented in `docs/plugin-abi.md`.

## P1 acceptance

- CFS-lite remains the default and matches its characterized behavior.
- FIFO and PRIORITY follow the ordering rules above with deterministic tests.
- Policy code cannot mutate task state; scheduler controls remain intact.
- Policy selection is injectable for tests without adding YAML parsing or a runtime CLI command in P1.
