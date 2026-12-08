# LocalAI-OS Task: Pre-Commit and CI Quality Gates

## Goal
Set up a repository-managed pre-commit hook and GitHub Actions lint/test workflow for LocalAIOS.

## Done
- Added a repository-managed `.githooks/pre-commit` gate for staged whitespace, staged C++ clang-tidy checks, and build/CTest. It rejects unstaged or untracked build inputs so checks match the commit.
- Added GitHub Actions on pull requests and pushes to `main`: Ubuntu 24.04 builds, runs clang-tidy and tests; Windows Server 2022 builds/tests with MSVC. Workflow permissions are read-only and checkout is SHA-pinned.
- Added a CTest wrapper that fails if no tests are registered.
- Added documentation for required local tools and one-time hook activation.
- Owner approved the P0 contract; see `docs/design-decisions.md`.
- Baseline build and CTest pass before feature edits.
- Added concise project-specific agent style and regression rules in `AGENTS.md`.
- Added CFS-lite characterization tests for lowest `vruntime`, changing `vruntime` between dispatches, insertion-order tie breaks, empty scheduler, and non-READY tasks.
- QA reviewed and closed two test-quality findings; Security review reported no findings for the test/CMake slice.
- PM verification: default and Release build/CTest pass 2/2; `git diff --check` passes.
- Implemented CFS-lite, FIFO, and PRIORITY behind a read-only READY-candidate selection interface; CFS-lite remains the default.
- Added policy tests for enum ordinal stability, FIFO reselection, PRIORITY ordering/ties, empty/non-READY candidates, unsupported values, and task controls.
- Updated README to document in-process selection and defer `system.yaml` startup wiring to P3.

## Next
1. Rerun `git hook run pre-commit` and require clang-tidy/build/CTest to pass.
2. After the hook passes, commit and push the reviewed P1 plus quality-gate changes to a review branch, then inspect the first GitHub Actions run.

## Open edge cases
- The owner installed `clang-tidy` 23.1.7; the first hook attempt exposed a missing compilation database and C-vs-C++ header parsing.
- Compile-database lint also showed pre-existing broad `bugprone-*` diagnostics; the gate now selects clang-analyzer checks only.
- GitHub Actions remain unverified until the workflow is committed and pushed.
- The apt repository resolves the current `clang-tidy` package version, so lint behavior can change when that package updates.
- Resolved: `vruntime` now saturates at numeric bounds; a READY task at `LONG_MAX` remains schedulable.
- Exact `system.yaml` key/value schema and invalid-config behavior belong to P3.
- Plugin ABI, ownership/lifetime, and failure fallback belong to P2.
- P1 must not imply a stable dynamic-library ABI; that boundary belongs to P2.

## Verification
- Baseline: `cmake --build LocalAIOS/build` -> pass.
- Baseline: `ctest --test-dir LocalAIOS/build --output-on-failure` -> 1/1 passed.
- Post-slice: `cmake --build LocalAIOS/build` -> pass; `ctest --test-dir LocalAIOS/build --output-on-failure` -> 2/2 passed.
- Release: `cmake --build LocalAIOS/build/cmake-build-release --config Release` -> pass; `ctest --test-dir LocalAIOS/build/cmake-build-release -C Release --output-on-failure` -> 2/2 passed.
- `git diff --check` -> pass.
- P1 baseline: `cmake --build LocalAIOS/build` -> pass; `ctest --test-dir LocalAIOS/build --output-on-failure` -> 2/2 passed.
- P1 default: `cmake --build LocalAIOS/build` -> pass; `ctest --test-dir LocalAIOS/build --output-on-failure` -> 3/3 passed.
- P1 Release: `cmake --build LocalAIOS/build/cmake-build-release --config Release` -> pass; `ctest --test-dir LocalAIOS/build/cmake-build-release -C Release --output-on-failure` -> 3/3 passed.
- P1 `git diff --check` -> pass.
- QA re-review: FIFO-after-wake and README status findings -> closed by static review; no tests rerun.
- PM verification after those fixes: default and Release build/CTest -> pass, 3/3 each; `git diff --check` -> pass.
- LONG_MAX regression: pre-fix `policy_test` failed with the expected saturation assertion; after the fix, default and Release build/CTest passed 3/3 each (recorded by implementer; PM reran below).
- QA re-review of vruntime boundary handling: 0 findings; verified positive/negative overflow guards, LONG_MIN including `v == LONG_MIN`, in-range arithmetic, and the LONG_MAX schedulability test. QA did not rerun tests in that pass.
- Security review of P1: 0 findings; read-only review, no build/tests run.
- Final PM gates after QA and Security: `cmake --build LocalAIOS/build` -> pass; `ctest --test-dir LocalAIOS/build --output-on-failure` -> 3/3 passed; `cmake --build LocalAIOS/build/cmake-build-release --config Release` -> pass; `ctest --test-dir LocalAIOS/build/cmake-build-release -C Release --output-on-failure` -> 3/3 passed; `git diff --check` -> pass (Git reported LF-to-CRLF working-copy warnings only).
- Quality-gate baseline: default build/CTest -> pass, 3/3; clang-format and clang-tidy were initially absent. Strict compiler baseline exposed existing Logger `DEBUG` switch and Windows `time_t`-to-`long` warnings; no product files were changed for those unrelated findings.
- `run_clang_tidy.py` Python syntax check -> pass; traversal attempt -> rejected as outside LocalAIOS; clang-tidy 23.1.7 is now available.
- Corrected full hook: `git hook run pre-commit` -> pass; clang-tidy analyzed the MinGW compilation database, Release build passed, and CTest passed 3/3.
- Workflow YAML structural parse -> pass; assertions confirmed pull-request/push-to-main triggers and `contents: read` permissions.
- `git check-attr text eol -- .githooks/pre-commit` -> `text: set`, `eol: lf`; `git diff --check` -> pass.
- `run_ctest.cmake` default build -> 3/3 passed; Release build -> 3/3 passed; empty-test fixture -> rejected with `CTest found no registered tests`.
- QA review -> 3 findings (1 Medium, 2 Low), all closed by static re-review; Security review -> 2 findings (1 Medium, 1 Low), both closed by static re-review.
- Initial hook after clang-tidy installation -> failed because direct-file invocation lacked C++ compilation flags; full compile-database run identified baseline bugprone diagnostics and an out-of-range enum cast test.
- Manual MinGW compile-database clang-tidy (`clang-analyzer-*`) -> pass; Release build -> pass; CTest -> 3/3 passed.
- GitHub Actions remain unverified until the workflow is pushed and runs on GitHub.
- Commit/push remain pending the full hook and owner-authorized review-branch push.
