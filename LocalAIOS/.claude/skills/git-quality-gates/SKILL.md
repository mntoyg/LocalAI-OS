---
name: git-quality-gates
description: Use when adding, activating, or reviewing LocalAIOS pre-commit and GitHub Actions lint/test gates.
---

# LocalAIOS Git Quality Gates

## When to use
Use when changing `.githooks/pre-commit`, `.github/workflows/ci.yml`, C++ lint tooling, or CTest automation.

## Preconditions
- Read `HANDOFF.md`, `AGENTS.md`, and `docs/development-workflow.md`.
- Inspect `git status --short`; keep existing and untracked owner work intact.
- Do not read `.git/config` or install local tools without authorization.

## Steps
1. Run the baseline build and CTest before edits.
2. Keep the hook read-only: check staged whitespace, require tested build inputs to match the index, configure a compilation database, run the selected clang-analyzer checks, then build and test.
3. Use NUL-delimited staged path capture and argument arrays; do not pass user paths through a shell.
4. Fence source paths and compilation databases against traversal and symlink escapes.
5. Make CTest fail if its listing reports zero registered tests.
6. In CI, use pull-request and `main` push triggers, read-only token permissions, full-SHA action pins, and Linux plus Windows build/test coverage.
7. Run the available local gates, obtain read-only QA then Security reviews, fix findings, and inspect the final diff.

## Verify
```sh
cmake -S LocalAIOS -B LocalAIOS/build/ci -DCMAKE_BUILD_TYPE=Release -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
cmake --build LocalAIOS/build/ci --parallel 2
python3 LocalAIOS/tools/run_clang_tidy.py --build-dir LocalAIOS/build/ci
cmake -DTEST_BUILD_DIR=LocalAIOS/build/ci -P LocalAIOS/tools/run_ctest.cmake
git diff --check
```
Expected result: clang-tidy exits 0 using the compiler flags from the compilation database, CTest reports a positive test count and all tests pass, and diff check is clean.

## Pitfalls
- The local hook is inactive until `core.hooksPath` is configured; retain the hook's executable mode when staging it.
- On MSYS2, use MinGW Makefiles so clang-tidy can parse the same standard library used by the local C++ compiler.
- Local clang-tidy availability varies; the hook fails closed when it is missing.
- GitHub's apt package version can drift unless pinned.
- GitHub Actions cannot be verified before the workflow is pushed and run.

## Provenance
- 2026-12-08, LocalAIOS: CTest wrapper passed default and Release builds (3/3 each), rejected an empty test registry, YAML structure parsed, path traversal rejected, and QA/Security static re-reviews closed all findings.
- 2026-12-08, LocalAIOS: MinGW clang-tidy 23.1.7 passed the selected clang-analyzer checks; Release build and CTest passed 3/3 after using a compile database.
- 2026-12-08, LocalAIOS: full `git hook run pre-commit` passed on the staged snapshot; clang-tidy, Release build, and CTest 3/3 passed.
- 2026-12-08, LocalAIOS: GitHub Actions run #1 for PR #1 passed Linux lint/build/CTest and Windows MSVC build/CTest.
