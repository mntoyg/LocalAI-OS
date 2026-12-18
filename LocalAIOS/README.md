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
- **CLI** — command parsing, `ps | grep <keyword>`, mutex-guarded console output,
  with clean scheduler shutdown on end-of-input
- **Startup configuration** — validated `config/system.yaml` settings for
  scheduler policy and plugin path, with `--config` and legacy plugin overrides
- **Logger / Console** — timestamped logging, shared `gConsoleMutex` so the
  scheduler thread and the prompt don't interleave

Startup reads `config/system.yaml` relative to the current working directory
when the file exists. If it is absent, CFS-lite remains the default. Use
`--config <path>` to select an explicit config file. The supported YAML schema
contains `scheduler.policy` (`CFS_LITE`, `FIFO`, `PRIORITY`, or `AI_ADAPTIVE`)
and `scheduler.plugin_path`. Relative YAML plugin paths are resolved from the
config file's directory. A plugin path without a policy selects
`AI_ADAPTIVE`. A plugin path combined with another explicit policy is rejected.
Quote plugin paths that could otherwise parse as a YAML boolean, number, or null.

The legacy `--scheduler-plugin <library-path>` option remains available. It
selects `AI_ADAPTIVE`, overrides YAML scheduler selection and plugin path, and
resolves relative paths from the current working directory. If the selected
plugin cannot load, the scheduler uses the P2 CFS-lite fallback. Malformed YAML,
unknown keys, wrong types, unsupported policies, and a missing explicit config
file fail startup with an error.

Example `config/system.yaml`:

```yaml
scheduler:
  policy: CFS_LITE
```

To load an ABI V1 plugin from YAML, set `scheduler.plugin_path`. Use
`--config path/to/system.yaml` to choose another config file, or pass
`--scheduler-plugin path/to/plugin.dll` to override the configured policy and
plugin path.

Current tests cover memory management, scheduler selection, scheduling
policies, plugin loading, configuration validation, CLI option parsing, and
startup precedence/fallback.

`ThreadPool` and demo mode are not implemented yet.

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

Requires CMake 3.10+, a C++17 compiler, and yaml-cpp 0.9.0. The repository's
`vcpkg.json` pins the dependency baseline for CI. Local CMake builds must make
the yaml-cpp CMake package visible to `find_package`.

For MSYS2 UCRT64, install the verified package with
`pacman -S --needed mingw-w64-ucrt-x86_64-yaml-cpp`. For a local vcpkg build,
configure with
`-DCMAKE_TOOLCHAIN_FILE="$env:VCPKG_INSTALLATION_ROOT/scripts/buildsystems/vcpkg.cmake"`.

```bash
cd LocalAIOS
cmake -S . -B build
cmake --build build
./build/LocalAIOS
```

Tests use no external framework. CTest covers memory, scheduler selection,
policies, plugin loading, config validation, CLI parsing, and startup behavior:

```bash
ctest --test-dir build --output-on-failure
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
sleep <pid> <ticks>   put a task to sleep (1..INT_MAX ticks)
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

Task ID arguments must be nonnegative and no greater than the platform's
`int` maximum. Negative and out-of-range IDs are rejected before dispatch.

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
4. ~~Wire `config/system.yaml` into `Config` and test CLI/config behavior~~ done
5. Prioritize reliability and regression coverage for scheduler, config, and
   plugins; keep ThreadPool and demo mode outside the near-term roadmap
