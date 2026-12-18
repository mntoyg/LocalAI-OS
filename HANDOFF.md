# Handoff

## Goal

Continue P4 after hosted CI passed for the published reliability branch.

## Read

- `AGENTS.md` and `LocalAIOS/AGENTS.md`
- `git status --short`, `git diff --stat`, and the complete P4 diff
- `TASK.md` and the latest P4 entries in `PROGRESS.md`
- `.githooks/pre-commit` and `.github/workflows/ci.yml`

## Change

The P4 implementation is committed and pushed on
`codex/localaios-p4-reliability`. GitHub Actions run #9 passed Linux
clang-tidy/build/tests and Windows build/tests. No PR has been created. If the
owner requests a PR, open it as draft and leave it unmerged unless separately
authorized.

## Must not change

- Do not merge or force-push.
- Do not edit owner-untracked `LocalAIOS/docs/project-plan.md` or
  `LocalAIOS/tools/__pycache__/`.
- Preserve C++17, CLI/config contracts, scheduler timing/policies, and plugin
  ABI/fallback behavior.

## Acceptance tests

- Published commit `59aa6f0c1f47b6c62a0b18117a351f9dd96f4af2` passes Linux and
  Windows GitHub Actions.
- Report the exact commit and CI run results. Leave the branch unmerged unless
  the owner separately authorizes merge.

## Out of scope

Changing the concurrency contract, redesigning scheduler synchronization, and
merging the P4 branch.
