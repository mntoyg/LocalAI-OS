# Handoff

## Goal

Prepare the verified P4 reliability changes for hosted Linux and Windows CI
after the owner authorizes publication.

## Read

- `AGENTS.md` and `LocalAIOS/AGENTS.md`
- `git status --short`, `git diff --stat`, and the complete P4 diff
- `TASK.md` and the latest P4 entries in `PROGRESS.md`
- `.githooks/pre-commit` and `.github/workflows/ci.yml`

## Change

Only after explicit owner authorization, create or select a P4 branch, run the
pre-commit hook, commit the approved changes, push that branch, and review the
resulting GitHub Actions runs.

## Must not change

- Do not commit or push before explicit owner authorization for P4.
- Do not merge or force-push.
- Do not edit owner-untracked `LocalAIOS/docs/project-plan.md` or
  `LocalAIOS/tools/__pycache__/`.
- Preserve C++17, CLI/config contracts, scheduler timing/policies, and plugin
  ABI/fallback behavior.

## Acceptance tests

- Hook passes on the exact staged P4 snapshot.
- Hosted Linux lint/build/tests and Windows build/tests pass on the pushed P4
  head.
- Report the exact commit and CI run results. Leave the PR unmerged unless the
  owner separately authorizes merge.

## Out of scope

Changing the concurrency contract, redesigning scheduler synchronization, and
merging the P4 branch.
