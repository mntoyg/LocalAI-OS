# Active Task

## Goal

Deliver P3 config-file startup wiring with validated policy/plugin settings,
CLI overrides, and deterministic tests.

## Done

- Owner approved yaml-cpp after source and GitHub Advisory Database checks.
- Owner approved the schema, defaults, error behavior, and plugin fallback.
- Owner chose config-file-directory resolution for relative YAML plugin paths.
- Owner approved AI_ADAPTIVE inference for a plugin path with omitted policy,
  and rejection when an explicit non-plugin policy is combined with a path.
- Verified yaml-cpp 0.9.0#1 is available at the vcpkg baseline used on both CI
  runner images.
- Created branch `codex/localaios-p3-config-startup` from current `origin/main`.
- Baseline MinGW build passed and CTest passed 4/4.
- Confirmed Config header/source, default YAML, and CLI test are empty scaffolds.
- Implemented strict yaml-cpp schema parsing, automatic/explicit config loading,
  CLI override precedence, config-relative plugin paths, and Kernel policy
  construction while retaining 10 ticks / 800 ms defaults.
- Added config, CLI, and process-startup tests. Default and MinGW Release builds
  each passed CTest 7/7. clang-tidy exited 0 and `git diff --check` passed.
- QA review found that malformed YAML and unknown keys lacked executable-level
  error assertions. Added both startup cases and reran default and MinGW Release
  CTest, each passing 7/7.
- Security diff scan completed with 0 findings for its captured snapshot. Later
  scalar-type and multi-document hardening was directly reviewed and tested.
- Added a project skill under `.claude/skills/system-config-startup/`.
- Created the ignored Codex mirror at
  `.codex/skills/system-config-startup/SKILL.md` and verified matching SHA-256.

## Next

1. **PM/Owner** — review the local P3 diff. Do not commit or publish until the
   owner explicitly authorizes it.
2. **Architect + QA** — after authorized publication, verify the pinned vcpkg
   baseline on hosted Linux and Windows CI. MSVC Release is still unverified.
3. **Config/CLI** — hold the approved schema stable unless CI or review exposes
   a defect.
4. **Scheduler/Plugin** — keep the reviewed CFS-lite defaults, timing, ABI, and
   fallback contract unchanged.
5. **Security** — zero findings on the P3 source/config snapshot. The final
   change after the scan only added CLI integration assertions.
6. **P4 scope approved** — defer ThreadPool/demo and prioritize reliability and
   regression coverage for scheduler, configuration, and plugins.

## Open edges

- Budget meter is unavailable in this environment.
- GitHub Actions has not run on this branch. MSVC Release configure succeeded,
  but its build stalled before compilation and was stopped with owner approval;
  MinGW Release passed.
- The latest security scan returned 0 findings for P3 source/config changes.
  The only later change was additional startup-test assertions.
