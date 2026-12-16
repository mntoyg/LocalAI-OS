# Active Task

## Goal

Deliver P2 runtime scheduler plugins with a documented C ABI, Windows/Linux
loader, deterministic fallback, and lifecycle tests.

## Done

- Added ABI V1, loader, sample plugin, CLI startup option, fallback, and loader
  fixtures.
- Default MinGW CTest and MSVC Release CTest passed 4/4.
- clang-tidy completed with exit code 0.

## Next

- Push the feature branch and open a draft PR against the P1 branch to run Linux
  CI. Do not merge without owner approval.
- Record the Linux result after CI completes.

## Open edges

- Plugins are trusted in-process code. A callback that hangs or crashes cannot
  be isolated by the current design.
- Local Windows Release build emits a conversion warning in the existing
  `Kernel::getUptime()` return path.
- Linux dynamic loading has not been built or executed locally.
