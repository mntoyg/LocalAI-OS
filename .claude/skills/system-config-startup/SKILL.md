---
name: system-config-startup
description: Use when implementing or reviewing LocalAIOS YAML startup configuration, CLI precedence, or scheduler/plugin settings.
---

# System Configuration Startup

## When to use

Use for changes to `config/system.yaml`, startup arguments, or policy and plugin
selection before `Kernel` construction.

## Preconditions

- Read `HANDOFF.md`, `AGENTS.md`, `LocalAIOS/AGENTS.md`, and
  `LocalAIOS/docs/design-decisions.md`.
- Preserve the CFS-lite default and the P2 plugin fallback contract.
- Make yaml-cpp 0.9.0 available through the CMake package config. CI uses the
  pinned `LocalAIOS/vcpkg.json` baseline.

## Steps

1. Add typed declarations in `LocalAIOS/include/utils/Config.h` and parsing in
   `LocalAIOS/src/utils/Config.cpp`.
2. Accept only the approved scheduler keys. Reject unknown or duplicate keys,
   malformed or multi-document YAML, unsupported policies, and wrong scalar
   types.
3. Treat a missing implicit `config/system.yaml` as the existing defaults. A
   missing explicit `--config` path is an error.
4. Resolve relative YAML plugin paths from the config file directory. Keep
   `--scheduler-plugin` relative to the current working directory and give it
   precedence over YAML scheduler selection.
5. Add deterministic parser and CLI tests plus an application startup test in
   `LocalAIOS/tests/`.
6. Update `LocalAIOS/docs/design-decisions.md`, `LocalAIOS/README.md`, `API.md`,
   `PRD.md`, and `ARCHITECTURE.md` with the approved behavior.

## Verify

```powershell
cmake -S LocalAIOS -B LocalAIOS/build
cmake --build LocalAIOS/build --parallel 2
ctest --test-dir LocalAIOS/build --output-on-failure
python LocalAIOS/tools/run_clang_tidy.py --build-dir LocalAIOS/build
git diff --check
```

The local P3 MinGW run passed build, 7/7 CTests, clang-tidy exit 0, and
`git diff --check`. Hosted CI and local MSVC Release still require separate
verification.

## Pitfalls

- YAML plain scalars can represent booleans and numbers. Require strings for
  policy and path values while allowing quoted ambiguous paths.
- `YAML::Load` may ignore later documents. Use `YAML::LoadAll` and enforce the
  single-document config contract.
- Plugins are trusted in-process code. The ABI does not sandbox a crashing or
  non-returning callback.

## Provenance

Verified on 2026-12-17 in LocalAIOS P3 startup configuration work. The security
diff scan reported zero findings for its captured snapshot. Final parser
hardening after that snapshot received direct review and local tests.
