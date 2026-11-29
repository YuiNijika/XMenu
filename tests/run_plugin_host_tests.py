#!/usr/bin/env python3
"""Run the XMenu plugin-host regression tests without starting the game."""

from pathlib import Path
import shutil
import subprocess
import sys


ROOT = Path(__file__).resolve().parents[1]


def main() -> int:
    node = shutil.which("node")
    if node is None:
        print("node was not found; install Node.js 20 or newer.", file=sys.stderr)
        return 1

    test_files = sorted((ROOT / "tests").glob("plugin_host.test.mjs"))
    if not test_files:
        print("no plugin host test files were found.", file=sys.stderr)
        return 1

    command = [node, "--test", "--test-reporter=spec", *(str(path) for path in test_files)]
    print("> " + " ".join(command), flush=True)
    return subprocess.run(command, cwd=ROOT, check=False).returncode


if __name__ == "__main__":
    raise SystemExit(main())
