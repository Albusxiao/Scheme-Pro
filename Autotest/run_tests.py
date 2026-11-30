#!/usr/bin/env python3
"""Build and run the focused Reader and Analyzer suites."""

from __future__ import annotations

import argparse
import os
import subprocess
import sys
from pathlib import Path


ROOT = Path(__file__).resolve().parent.parent


def run_suite(name: str, build_dir: Path) -> bool:
    target = f"{name}_auto_test"
    subprocess.run(
        ["cmake", "--build", str(build_dir), "--target", target],
        cwd=ROOT,
        check=True,
    )
    executable = build_dir / "Autotest" / target
    if os.name == "nt":
        executable = executable.with_suffix(".exe")
    result = subprocess.run([str(executable)], cwd=ROOT, check=False)
    return result.returncode == 0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("suite", choices=("reader", "analyzer", "both"))
    parser.add_argument("--build-dir", type=Path, default=ROOT / "build")
    args = parser.parse_args()
    build_dir = args.build_dir.resolve()
    subprocess.run(
        ["cmake", "-S", str(ROOT), "-B", str(build_dir)],
        cwd=ROOT,
        check=True,
    )
    suites = ("reader", "analyzer") if args.suite == "both" else (args.suite,)
    results = [run_suite(suite, build_dir) for suite in suites]
    return 0 if all(results) else 1


if __name__ == "__main__":
    sys.exit(main())
