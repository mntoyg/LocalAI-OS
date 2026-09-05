# LocalAIOS

A miniature operating-system simulator written in C++17. It boots a fake kernel,
runs tasks through a CFS-lite scheduler on a background thread, and exposes
everything through a shell-like CLI (`ps`, `top`, `kill`, `sleep`, `wake`, ...).

The long-term goal is a pluggable AI scheduling layer: policies and plugins that
decide *which* task runs next, instead of a fixed algorithm.

## Status

Working today:

- **Kernel** — boot sequence, uptime, OS info, task control facade
- **SchedulerV2** — CFS-lite selection by `vruntime`, preemptive tick loop on its
  own thread (runs 10 ticks at 800 ms, then stops), sleep/wake/kill
- **Task** — PID, name, priority, state machine (`READY / RUNNING / SLEEPING / TERMINATED`),
  `vruntime` + runtime accounting
- **Syscall layer** — `SYS_PS`, `SYS_TOP`, `SYS_SLEEP`, `SYS_WAKE`, `SYS_KILL`
- **CLI** — command parsing, `ps | grep <keyword>`, mutex-guarded console output
- **Logger / Console** — timestamped logging, shared `gConsoleMutex` so the
  scheduler thread and the prompt don't interleave

Scaffolded but not implemented yet (empty headers/sources on purpose):
memory manager, allocator, sandbox, plugin loader, scheduling policies
(safe / balanced / aggressive), `Config`, `ThreadPool`, demo mode, tests, docs.

## Layout

```
LocalAIOS/
├── main.cpp              # entry point: Kernel + runCLI
├── CMakeLists.txt
├── include/              # headers (core, cli, kernel, memory, plugin, policy, utils)
├── src/                  # implementations
├── plugins/              # AI plugin experiments (rule-based, adaptive priority, NLP)
├── tests/                # unit test placeholders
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

1. Fill in the memory subsystem (allocator, sandboxed regions)
2. Make `SchedulerPolicy` real and swap CFS-lite behind the `IScheduler` interface
3. Load AI plugins at runtime through `PluginLoader` / `AIPlugin`
4. Wire `config/system.yaml` into `Config`
5. Actual tests in `tests/`
