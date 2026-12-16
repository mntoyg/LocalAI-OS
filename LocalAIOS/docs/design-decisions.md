# Scheduling Policy Contract (P0)

**Status:** Approved by the project owner on 2026-12-08.

- Keep `SchedulerV2` as the application's active scheduler.
- Keep CFS-lite as the default policy and preserve its current lowest-`vruntime` selection and insertion-order tie break.
- The initial policy set is CFS-lite, FIFO, and PRIORITY.
- Policies receive only a read-only view of READY tasks and choose a candidate or no candidate. `SchedulerV2` remains responsible for task state, runtime accounting, locking, and scheduler-thread lifecycle.
- FIFO follows the original `addTask` insertion order. Dispatch and wake do not move a task to the end; consequently, the earliest still-READY task may be selected again.
- PRIORITY chooses the numerically highest priority. Equal priorities use original `addTask` order.
- `vruntime` saturates at `LONG_MAX` rather than overflowing; a task at `LONG_MAX` remains schedulable and its counter stays at the maximum.
- If there is no READY task, selection returns no candidate. The background loop keeps its existing tick bookkeeping and sleeping-task countdown behavior.
- The application will select its startup policy through `config/system.yaml`. P1 adds a testable policy-injection seam; parsing, schema validation, and startup wiring are P3.
- Runtime plugin ABI, ownership/lifetime, and failure behavior remain P2 decisions and must not be inferred from the internal P1 policy interface.

## P1 acceptance

- CFS-lite remains the default and matches its characterized behavior.
- FIFO and PRIORITY follow the ordering rules above with deterministic tests.
- Policy code cannot mutate task state; scheduler controls remain intact.
- Policy selection is injectable for tests without adding YAML parsing or a runtime CLI command in P1.
