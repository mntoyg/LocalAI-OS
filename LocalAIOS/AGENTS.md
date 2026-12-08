# LocalAI-OS Agent Rules

## C++ style
- Use C++17 and follow the naming, formatting, and file layout of nearby code.
- Keep APIs small and focused; prefer explicit types, `const` references for read-only inputs, and standard-library ownership types.
- Use RAII for resources and locks. Avoid raw owning pointers, hidden global state, and broad exception handling.
- Include the headers a file uses directly. Keep headers self-contained and avoid unnecessary dependencies.
- Write code comments and user-facing strings in English. Comment on intent or invariants, not obvious statements.
- Return clear errors; never silently ignore invalid input or substitute a fake success result.

## Regression control
- Read the active handoff and inspect `git status` before editing; preserve unrelated and untracked work.
- Before behavior changes, run the existing relevant build/tests and record any baseline failures.
- For bug fixes, add a deterministic regression test that fails before the fix; for features, test the new behavior and its boundary cases.
- Trace callers, CLI/config paths, and tests before changing a public API. Preserve existing defaults and behavior unless the owner approves a contract change.
- Make one reviewable change at a time. Avoid sleeps, real network access, and timing-dependent tests.
- Run the project build and CTest suite after a code change; inspect the full diff and `git diff --check` before reporting.
