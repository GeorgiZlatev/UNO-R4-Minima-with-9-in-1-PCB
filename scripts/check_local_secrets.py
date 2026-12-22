#!/usr/bin/env python3
"""Check that local Wi-Fi credentials cannot be included in the Git changeset."""

from __future__ import annotations

import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "scripts"))

from secrets_to_header import parse_env  # noqa: E402


def ignored(path: str) -> bool:
    result = subprocess.run(
        ["git", "check-ignore", "-q", path], cwd=ROOT, check=False
    )
    return result.returncode == 0


def main() -> int:
    required_ignored = (".env", "main/arduino_secrets.h")
    missing = [path for path in required_ignored if not ignored(path)]
    if missing:
        print("ERROR: Git ignore rules are missing for: " + ", ".join(missing))
        return 1

    env_file = ROOT / ".env"
    if not env_file.exists():
        print("OK: local credential files are ignored; no local .env to scan.")
        return 0

    try:
        secrets = parse_env(env_file)
        changed_files = subprocess.run(
            ["git", "ls-files", "--cached", "--others", "--exclude-standard", "-z"],
            cwd=ROOT,
            check=True,
            stdout=subprocess.PIPE,
        ).stdout.decode("utf-8", errors="surrogateescape").split("\0")
    except (ValueError, OSError, subprocess.CalledProcessError) as exc:
        print("ERROR: Could not safely inspect local credentials and Git files.")
        return 1

    leaked_paths: list[str] = []
    for relative_path in filter(None, changed_files):
        path = ROOT / relative_path
        if not path.is_file():
            continue
        try:
            contents = path.read_text(encoding="utf-8")
        except (UnicodeDecodeError, OSError):
            continue
        if any(value and value in contents for value in secrets.values()):
            leaked_paths.append(relative_path)

    if leaked_paths:
        print("ERROR: Local Wi-Fi value(s) found in publishable file(s):")
        for path in leaked_paths:
            print(" - " + path)
        return 1

    print("OK: local Wi-Fi values are ignored and absent from publishable files.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
