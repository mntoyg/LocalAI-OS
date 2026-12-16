# Agent Instructions

This file is the repository source of truth for coding agents. Read
`HANDOFF.md` before implementation and verify each named path or signature.

- Keep the simulator on C++17 and preserve existing defaults and public behavior.
- Establish a build and CTest baseline before edits. Add deterministic tests that
  fail before a bug fix, then run build, CTest, and clang-tidy.
- Keep changes small, review the complete diff, and document behavior changes
  with tests and user-facing documentation.
- Runtime plugins are trusted in-process code. Never claim that the plugin ABI
  provides sandboxing or can stop a hung or crashing callback.
- Do not commit or push unless the owner explicitly requests it.

Talk to the owner in Thai. Write code, code comments, and commit messages in
English.
