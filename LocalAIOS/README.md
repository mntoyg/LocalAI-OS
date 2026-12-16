# LocalAIOS

A miniature operating-system simulator written in C++17. It boots a fake kernel,
runs tasks through a CFS-lite scheduler on a background thread, and exposes
everything through a shell-like CLI (`ps`, `top`, `kill`, `sleep`, `wake`, ...).

The long-term goal is a pluggable AI scheduling layer: policies and plugins that
decide *which* task runs next, instead of a fixed algorithm.

## Status

Working today:

- **Kernel** — boot sequence, uptime, OS info, task control facade
- **SchedulerV2** — CFS-lite by default, with in-process CFS-lite, FIFO, and
  PRIORITY policy selection; preemptive tick loop on its own thread (runs 10
  ticks at 800 ms, then stops), sleep/wake/kill
- **Task** — PID, name, priority, state machine (`READY / RUNNING / SLEEPING / TERMINATED`),
  `vruntime` + runtime accounting
- **Syscall layer** — `SYS_PS`, `SYS_TOP`, `SYS_SLEEP`, `SYS_WAKE`, `SYS_KILL`,
  `SYS_ALLOC`, `SYS_FREE`, `SYS_MEMINFO`, `SYS_MEMMAP`, `SYS_TOUCH`, `SYS_QUOTA`
- **Memory subsystem** — three layers:
  - `Allocator` — one linear 64 KB pool, 8-byte alignment, first-fit / best-fit /
    worst-fit, splitting on allocate and coalescing of neighbouring holes on
    free, plus a fragmentation metric
  - `Sandbox` — per-task byte quotas and ownership verdicts, so a task cannot
    read another task's block (`OK` / `UNMAPPED` / `OUT_OF_BOUNDS` / `FOREIGN`);
    pid 0 is the kernel and is exempt
  - `MemoryManager` — the kernel-facing facade, the only layer that locks
  Killing a task reclaims everything it held.
- **CLI** — command parsing, `ps | grep <keyword>`, mutex-guarded console output
- **Logger / Console** — timestamped logging, shared `gConsoleMutex` so the
  scheduler thread and the prompt don't interleave

Policy selection is currently an in-process scheduler constructor option.
Startup selection through `config/system.yaml` is planned for P3. Until then,
an ABI V1 scheduler plugin can be selected at startup with
`--scheduler-plugin <library-path>`.

Current tests cover memory management, scheduler selection, scheduling
policies, and plugin loading. CLI and config parsing do not have tests yet.

`Config`, `ThreadPool`, and demo mode are not implemented yet.

Runtime plugins use the versioned C ABI in `include/plugin/PluginApi.h`. The
host passes a read-only snapshot of READY candidates containing PID, priority,
and vruntime. A plugin returns one candidate index. The plugin instance and
library stay loaded for the lifetime of `SchedulerV2`, then the host destroys
the instance before unloading the library. Loading, initialization, callback,
or result validation failures disable the plugin and use CFS-lite for the rest
of that scheduler's lifetime. Plugins run in-process and must be trusted and
return promptly. A plugin crash or a callback that never returns cannot be
contained by this ABI.

Build the sample shared library with `cmake --build build --target
example_scheduler_plugin`, then launch it with `LocalAIOS --scheduler-plugin
<library-path>`. See [`docs/plugin-abi.md`](docs/plugin-abi.md) for the ABI,
lifecycle, and fallback contract.

## Layout

```
LocalAIOS/
├── main.cpp              # entry point: Kernel + runCLI
├── CMakeLists.txt
├── include/              # headers (core, cli, kernel, memory, plugin, policy, utils)
├── src/                  # implementations
├── plugins/              # AI plugin experiments (rule-based, adaptive priority, NLP)
├── tests/                # unit tests
├── config/system.yaml
└── docs/
```

## Build

Requires CMake 3.10+ and a C++17 compiler (developed with MinGW-w64 / MSYS2 UCRT64).

```bash
cd LocalAIOS
cmake -S . -B build
cmake --build build
./build/LocalAIOS
```

Tests use no external framework. `cmake --build build` also produces
`memory_test`, `scheduler_v2_test`, and `policy_test`; run them directly or
through ctest:

```bash
./build/memory_test      # 43 checks over the allocator, sandbox and manager
ctest --test-dir build
```

The repository also provides a local pre-commit hook and GitHub Actions quality
gates. See [`docs/development-workflow.md`](docs/development-workflow.md) to
enable the hook and run clang-tidy, build, and tests.

## Commands

```
ps                    list all tasks
ps | grep <keyword>   filter tasks by name
n                     run the next task once
run | start           start the preemptive scheduler
stop                  stop the scheduler
top                   show the currently running task
sleep <pid> <ticks>   put a task to sleep
wake <pid>            wake a sleeping task
kill <pid>            terminate a task
kill -9 <pid>         force terminate
mem                   memory summary + per-task usage
mem map               block map of the pool
alloc <pid> <bytes>   allocate for a task
free <pid> <addr>     release a block (addr accepts 0x hex)
touch <pid> <a> <n>   sandbox access check, prints the verdict
quota <pid> <bytes>   change a task's quota
strategy <first|best|worst>
os                    kernel info
uptime                seconds since boot
help                  command list
q                     halt the system
```

## Working with multiple AI tools

This repo is edited by several AI coding tools (codex, claude, aider, hermes).
Each has its own ignore file at the repo root - `.codexignore`, `.claudeignore`,
`.aiderignore`, `.hermesignore` - all with the same rules, so no tool wastes
context on build output, binaries, logs, or another tool's session state.

`.gitignore` is the authoritative list (tools that only honour `.gitignore` still
get the right behaviour). `.gitattributes` pins line endings to LF in the repo so
tools on different platforms don't produce whole-file diffs.

## Roadmap

1. ~~Fill in the memory subsystem (allocator, sandboxed regions)~~ done
2. ~~Add selectable CFS-lite, FIFO, and PRIORITY policies to `SchedulerV2`~~ done
3. ~~Load ABI V1 scheduler plugins at runtime through `PluginLoader`~~ done
4. Wire `config/system.yaml` into `Config`
5. Add tests for CLI behavior and config parsing
