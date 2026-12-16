# Active Task

## Goal

Deliver P2 runtime scheduler plugins with a documented C ABI, Windows/Linux
loader, deterministic fallback, and lifecycle tests.

## Done

- Added ABI V1, loader, sample plugin, CLI startup option, fallback, and loader
  fixtures.
- Default MinGW CTest and MSVC Release CTest passed 4/4.
- clang-tidy completed with exit code 0.
- Pre-commit hook passed on the staged source.
- GitHub Actions run #3 passed Linux clang-tidy/build/CTest and Windows
  configure/build/CTest.

## Next

- Keep PR #2 as a draft stacked on PR #1. Do not merge either PR without owner
  approval.

## Open edges

- Plugins are trusted in-process code. A callback that hangs or crashes cannot
  be isolated by the current design.
- Local Windows Release build emits a conversion warning in the existing
  `Kernel::getUptime()` return path.
