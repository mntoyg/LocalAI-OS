# HANDOFF: Local Pre-Commit and CI Quality Gates

## Goal
Add a repository-managed Git pre-commit hook and GitHub Actions workflow that lint and test LocalAIOS changes.

## Read
- `LocalAIOS/AGENTS.md`
- `LocalAIOS/TASK.md`
- `LocalAIOS/CMakeLists.txt`
- `LocalAIOS/.gitignore`
- Existing root `.github/` and `.githooks/` paths, if present
- Relevant C++ source/test files and current README build instructions

## Change
Create a tracked local hook, an automated GitHub Actions workflow, and concise setup documentation. Preserve the existing scheduler implementation and all user-owned changes.

## Must not change
- Do not read or print `.git/config` or secrets.
- Do not install packages or weaken checks. Commit and push only when the owner explicitly requests it.
- Do not modify `LocalAIOS/docs/project-plan.md` or existing P1 scheduler behavior.
- Keep CI read-only (`contents: read`), avoid secrets, and pin third-party actions to full commit SHAs.

## Steps
1. Inspect status, handoff, project instructions, tool availability, and baseline build/CTest.
2. Choose a linter that can run deterministically in CI without introducing a package dependency into the project build.
3. Add the hook and CI workflow with least permissions. Configure a compilation database before invoking clang-tidy so checks use the selected C++ compiler's standard-library flags.
4. Verify workflow syntax, hook behavior, test gates, full diff, and whitespace; record unavailable checks honestly.

## Acceptance
- CI runs lint plus build and CTest on pull requests and pushes to `main`.
- Pre-commit runs clang-analyzer checks from the compilation database, then build and CTest; it blocks commits on failure.
- Setup instructions explain one-time hook activation and required tools.
- No secrets, write-capable workflow token permissions, or unpinned external actions.

## Out of scope
Installing local tools or changing product code unrelated to a demonstrated lint baseline failure.
