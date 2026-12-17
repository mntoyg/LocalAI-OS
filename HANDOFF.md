# Handoff

## Goal

Implement P3 configuration-file startup wiring for LocalAIOS.

## Read

- `AGENTS.md`, `LocalAIOS/AGENTS.md`, `ARCHITECTURE.md`, `PRD.md`, `API.md`
- `LocalAIOS/docs/design-decisions.md` and `LocalAIOS/docs/plugin-abi.md`
- `LocalAIOS/main.cpp`, `LocalAIOS/include/utils/Config.h`, and
  `LocalAIOS/src/utils/Config.cpp`
- `LocalAIOS/include/core/Kernel.h`, `LocalAIOS/src/core/Kernel.cpp`,
  `LocalAIOS/include/core/SchedulerV2.h`, and
  `LocalAIOS/src/core/SchedulerV2.cpp`
- `LocalAIOS/include/core/SchedulerPolicy.h`,
  `LocalAIOS/src/core/SchedulerPolicy.cpp`, `LocalAIOS/src/plugin/PluginLoader.cpp`,
  `LocalAIOS/CMakeLists.txt`, `LocalAIOS/config/system.yaml`, and existing tests

## Change

Parse and validate the approved YAML schema, merge CLI overrides, construct the
selected scheduler, and add deterministic config and CLI tests. Use yaml-cpp.

Approved contract:

- Auto-load `config/system.yaml`; absence of this implicit default keeps the
  existing CFS-lite startup behavior. An explicit `--config PATH` must exist.
- Support only `scheduler.policy` and `scheduler.plugin_path`. Policy values are
  the existing names `CFS_LITE`, `FIFO`, `PRIORITY`, and `AI_ADAPTIVE`.
- If `plugin_path` is present without `policy`, infer `AI_ADAPTIVE`. If a
  plugin path accompanies an explicit non-`AI_ADAPTIVE` policy, reject it.
- Resolve relative YAML plugin paths from the config file's directory.
- Keep `--scheduler-plugin PATH`; it overrides YAML scheduler selection and
  plugin path, selecting `AI_ADAPTIVE`, and retains current-working-directory
  resolution.
- Keep scheduler tick defaults at 10 ticks and 800 ms.
- Reject malformed YAML, unknown keys, wrong types, and unsupported policies
  with actionable startup errors. An explicit plugin load failure retains the
  P2 CFS-lite fallback behavior.

## Must not change

- Preserve existing CLI behavior when no config file is present.
- Do not change scheduler timing, policy ordering, plugin ABI, or plugin trust
  boundary.
- Do not edit the owner's untracked `LocalAIOS/docs/project-plan.md` or
  `LocalAIOS/tools/__pycache__/`.
- Do not commit or push.

## Acceptance tests

- Missing implicit default config uses CFS-lite; missing explicit config fails.
- Valid policy and plugin settings are parsed; relative plugin paths are
  config-directory-relative.
- Malformed YAML, unknown keys, invalid node types, invalid policies, and empty
  plugin paths fail with useful messages.
- Executable-level startup tests assert malformed YAML and unknown keys exit
  nonzero with stable error text.
- `--config` and legacy `--scheduler-plugin` parsing work, with the legacy
  plugin option taking precedence over YAML.
- Plugin load failure falls back to CFS-lite as specified by P2.
- Baseline and final MinGW build, CTest, clang-tidy, and `git diff --check` pass.
  Run the available Release build and CTest as well.
- Pin yaml-cpp for both CI platforms through the runner-provided vcpkg registry
  baseline and declare the project dependency in a vcpkg manifest.
- Update architecture, product/API/README docs and record measured results in
  `PROGRESS.md`.

## Out of scope

Configurable scheduler timing, general-purpose CLI command tests, hot reload,
and broader YAML schema expansion.
