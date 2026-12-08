# Development Quality Gates

## Local pre-commit hook

The repository stores the hook in `.githooks/pre-commit`. Enable it once from the repository root:

```sh
git add --chmod=+x .githooks/pre-commit
git config --local core.hooksPath .githooks
```

The hook checks staged whitespace, requires build inputs to match their staged versions, configures a compilation database, runs `clang-tidy` (`clang-analyzer-*`) on project C++ translation units, then builds and runs CTest. On MSYS2 it uses the MinGW Makefiles generator so clang-tidy reads the same compiler flags and system include paths as the build. It requires Git Bash, CMake, a C++17 compiler, Python 3, and `clang-tidy` on `PATH`. Stage all relevant source, tests, CMake files, and gate scripts before committing; the hook rejects unstaged or untracked build inputs so tests cannot pass against different source than the commit contains.

## GitHub Actions

`.github/workflows/ci.yml` runs on pull requests and pushes to `main`. Ubuntu 24.04 builds and tests with CMake, runs `clang-tidy` on the C++ translation units in the compilation database, and Windows Server 2022 builds/tests with MSVC. The workflow uses read-only repository permissions and pins `actions/checkout` to a full commit SHA.

## Run the checks manually

```sh
cmake -S LocalAIOS -B LocalAIOS/build/ci -DCMAKE_BUILD_TYPE=Release -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
cmake --build LocalAIOS/build/ci --parallel 2
python3 LocalAIOS/tools/run_clang_tidy.py --build-dir LocalAIOS/build/ci
cmake -DTEST_BUILD_DIR=LocalAIOS/build/ci -P LocalAIOS/tools/run_ctest.cmake
```

The local hook configuration is repository-local and is not shared by clone. Each developer enables it with the command above.
