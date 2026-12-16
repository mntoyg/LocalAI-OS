---
name: runtime-scheduler-plugin
description: Use when adding or reviewing a LocalAIOS C++17 runtime scheduler plugin.
---

# Runtime Scheduler Plugin

## When to use

Use for changes to the runtime scheduler-plugin ABI, loader, sample modules, or
failure handling.

## Preconditions

- Read `HANDOFF.md`, `LocalAIOS/docs/design-decisions.md`, and
  `LocalAIOS/docs/plugin-abi.md`.
- Keep the current branch and preserve owner files shown by `git status`.

## Steps

1. Define plugin-facing fields in `LocalAIOS/include/plugin/PluginApi.h` using
   fixed-width C types. Keep C++ objects and ownership inside the host.
2. Load the versioned entry point in `LocalAIOS/src/plugin/PluginLoader.cpp`.
   Validate the version, descriptor size, callbacks, and returned candidate
   index. Destroy the plugin instance before closing the library handle.
3. Pass only the READY-candidate snapshot from `SchedulerV2`. Keep CFS-lite as
   the failure fallback and report why the plugin was disabled.
4. Add a sample module under `LocalAIOS/plugins/` and deterministic fixtures
   under `LocalAIOS/tests/plugins/` for loader failures and result validation.
5. Document the contract in `LocalAIOS/docs/plugin-abi.md` and preserve the
   default scheduler behavior.

## Verify

```powershell
cmake --build LocalAIOS/build/p2-red --parallel 2
ctest --test-dir LocalAIOS/build/p2-red --output-on-failure
python LocalAIOS/tools/run_clang_tidy.py --build-dir LocalAIOS/build/p2-red
git diff --check
```

Expected results are a successful build, all CTests passing, clang-tidy exit 0,
and no whitespace errors. Also run Release CTest when the MSVC generator is
available.

## Pitfalls

- The runtime ABI is C-compatible. The legacy `AIPlugin` C++ interface is not
  the dynamic-loading contract.
- Plugins execute in-process. A crash or a callback that never returns cannot
  be sandboxed or stopped by the loader.
- On Windows, build the example DLL and pass its path to
  `LocalAIOS --scheduler-plugin <library-path>`.

## Provenance

Verified on 2026-12-16 in LocalAIOS. MinGW CTest and MSVC Release CTest passed
4/4. clang-tidy returned exit 0. Linux runtime loading was not exercised locally.
