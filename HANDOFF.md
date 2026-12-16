# Handoff

## Goal

Finish the P2 runtime scheduler plugin slice on the current feature branch.

## Read

- `AGENTS.md`
- `LocalAIOS/docs/design-decisions.md`
- `LocalAIOS/docs/plugin-abi.md`
- `LocalAIOS/include/plugin/PluginApi.h`
- `LocalAIOS/src/plugin/PluginLoader.cpp`

## Change

Complete review and verification for ABI V1, dynamic loading, fallback, sample
plugin startup, and plugin-instance destruction.

## Must not change

- Do not edit the owner's untracked `LocalAIOS/docs/project-plan.md` or
  `LocalAIOS/tools/__pycache__/`.
- Do not alter the default CFS-lite policy or merge the stacked branch.
- The owner approved pushing this feature branch and opening a draft PR for
  Linux CI. Do not merge that PR.

## Steps and acceptance tests

1. Review every changed hunk and the plugin ABI trust boundary.
2. Build all targets with MinGW and MSVC Release.
3. Pass CTest in both build directories, including ABI rejection, missing
   entry point, load failure, invalid index fallback, and instance destruction.
4. Run clang-tidy and `git diff --check`.
5. Push the feature branch, open a draft PR against the P1 branch, record Linux
   CI evidence, and append the result to `PROGRESS.md`.

## Edge cases

Empty candidate lists, invalid ABI version or descriptor, absent callbacks,
failed initialization, callback failure, invalid index, and loader destruction.

## Out of scope

Hot reload, config-file wiring, plugin sandboxing, and callback timeouts.
