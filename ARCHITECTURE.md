# Architecture

The C++17 simulator is under `LocalAIOS/`.

- `src/core/Kernel.cpp` provides the kernel facade and owns the scheduler and
  memory manager.
- `src/core/SchedulerV2.cpp` owns task state, dispatch, accounting, and the
  scheduler thread.
- `src/core/SchedulerPolicy.cpp` implements in-process selection policies.
- `src/plugin/PluginLoader.cpp` adapts the runtime C ABI to the selection
  policy interface and owns the dynamic-library handle.
- `src/utils/Config.cpp` validates `config/system.yaml` and merges startup CLI
  overrides before `main.cpp` constructs the kernel.
- `src/memory/` implements allocation, sandbox ownership checks, and the
  memory-manager facade.
- `src/cli/CLI.cpp` handles interactive commands.
- `tests/` contains standalone C++ test executables registered with CTest.

Runtime plugins receive only a READY-candidate snapshot. See
`LocalAIOS/docs/plugin-abi.md` for its ownership and failure contract.
