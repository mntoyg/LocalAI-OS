"""Run the project's selected clang-tidy checks on compiled project files."""

from __future__ import annotations

import argparse
import json
import os
import subprocess
import sys
from pathlib import Path


PROJECT_ROOT = Path(__file__).resolve().parents[1]
REPOSITORY_ROOT = PROJECT_ROOT.parent
ALLOWED_SUFFIXES = {".cc", ".cpp", ".cxx", ".h", ".hh", ".hpp"}
CHECKS = "-*,clang-analyzer-*"


def project_file(path_value: str, base: Path) -> Path:
    candidate = Path(path_value)
    if not candidate.is_absolute():
        candidate = base / candidate

    lexical_path = Path(os.path.abspath(candidate))
    try:
        relative_path = lexical_path.relative_to(PROJECT_ROOT)
    except ValueError as error:
        raise ValueError(f"File is outside LocalAIOS: {path_value}") from error

    resolved = PROJECT_ROOT
    for part in relative_path.parts:
        resolved = resolved / part
        if resolved.is_symlink():
            raise ValueError(f"Symbolic links are not allowed as C++ inputs: {path_value}")

    resolved = resolved.resolve(strict=True)
    try:
        resolved.relative_to(PROJECT_ROOT)
    except ValueError as error:
        raise ValueError(f"File is outside LocalAIOS: {path_value}") from error

    if resolved.suffix.lower() not in ALLOWED_SUFFIXES:
        raise ValueError(f"Unsupported source file: {path_value}")
    if not resolved.is_file():
        raise ValueError(f"Not a regular source file: {path_value}")
    return resolved


def compiled_files(build_dir: Path) -> list[Path]:
    canonical_build_dir = build_dir.resolve(strict=True)
    database_path = (canonical_build_dir / "compile_commands.json").resolve(strict=True)
    try:
        database_path.relative_to(canonical_build_dir)
    except ValueError as error:
        raise ValueError("Compilation database must remain inside the build directory") from error

    with database_path.open("r", encoding="utf-8") as database_file:
        commands = json.load(database_file)

    files: set[Path] = set()
    for entry in commands:
        directory = Path(entry["directory"])
        files.add(project_file(entry["file"], directory))
    return sorted(files)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build-dir", type=Path, required=True)
    args = parser.parse_args()

    try:
        build_dir = args.build_dir.resolve(strict=True)
        build_dir.relative_to(PROJECT_ROOT)
        files = compiled_files(build_dir)
    except (OSError, KeyError, TypeError, ValueError, json.JSONDecodeError) as error:
        print(f"clang-tidy setup error: {error}", file=sys.stderr)
        return 2

    if not files:
        print("No C++ files found for clang-tidy.")
        return 0

    command = [
        "clang-tidy",
        f"--checks={CHECKS}",
        f"--warnings-as-errors={CHECKS}",
    ]
    command.extend(["-p", str(build_dir)])
    command.extend(str(path) for path in files)

    try:
        return subprocess.run(command, cwd=REPOSITORY_ROOT, check=False).returncode
    except FileNotFoundError:
        print("clang-tidy executable was not found on PATH.", file=sys.stderr)
        return 127


if __name__ == "__main__":
    raise SystemExit(main())
