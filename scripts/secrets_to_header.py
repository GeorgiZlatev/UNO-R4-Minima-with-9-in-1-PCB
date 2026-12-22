#!/usr/bin/env python3
"""Generate the ignored Arduino secrets header from a local dotenv-style file."""

from __future__ import annotations

import argparse
import json
import os
from pathlib import Path


REQUIRED_KEYS = ("WIFI_SSID", "WIFI_PASSWORD")


def parse_env(path: Path) -> dict[str, str]:
    """Read the small, documented .env format without third-party packages."""
    values: dict[str, str] = {}
    try:
        lines = path.read_text(encoding="utf-8").splitlines()
    except OSError as exc:
        raise ValueError("Could not read the local environment file.") from exc

    for line_number, raw_line in enumerate(lines, start=1):
        line = raw_line.strip()
        if not line or line.startswith("#"):
            continue
        if "=" not in line:
            raise ValueError(f"Invalid .env entry on line {line_number}.")
        key, raw_value = line.split("=", 1)
        key = key.strip()
        raw_value = raw_value.strip()
        if key not in REQUIRED_KEYS:
            raise ValueError(f"Unsupported .env key on line {line_number}.")
        if key in values:
            raise ValueError(f"Duplicate .env key on line {line_number}.")
        if raw_value.startswith('"'):
            try:
                value = json.loads(raw_value)
            except json.JSONDecodeError as exc:
                raise ValueError(f"Invalid quoted value on line {line_number}.") from exc
            if not isinstance(value, str):
                raise ValueError(f"Expected a string value on line {line_number}.")
        else:
            value = raw_value
        if "\x00" in value or "\n" in value or "\r" in value:
            raise ValueError(f"Unsupported control character on line {line_number}.")
        values[key] = value

    missing = [key for key in REQUIRED_KEYS if key not in values]
    if missing:
        raise ValueError("Missing required .env key(s): " + ", ".join(missing))
    if not values["WIFI_SSID"]:
        raise ValueError("WIFI_SSID must not be empty.")
    return values


def c_string(value: str) -> str:
    """Escape a Python string as a single-line C/C++ string literal."""
    escaped = (
        value.replace("\\", "\\\\")
        .replace('"', '\\"')
        .replace("\t", "\\t")
    )
    return f'"{escaped}"'


def render_header(values: dict[str, str]) -> str:
    return (
        "#pragma once\n\n"
        "// Generated from a local .env file. Do not commit this file.\n"
        f"#define WIFI_SECRET_SSID {c_string(values['WIFI_SSID'])}\n"
        f"#define WIFI_SECRET_PASSWORD {c_string(values['WIFI_PASSWORD'])}\n"
    )


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--env", type=Path, default=Path(".env"), help="Input file (default: .env)")
    parser.add_argument(
        "--output",
        type=Path,
        default=Path("main/arduino_secrets.h"),
        help="Generated header (default: main/arduino_secrets.h)",
    )
    args = parser.parse_args()

    try:
        values = parse_env(args.env)
        args.output.parent.mkdir(parents=True, exist_ok=True)
        args.output.write_text(render_header(values), encoding="utf-8", newline="\n")
        try:
            os.chmod(args.output, 0o600)
        except OSError:
            # Some Windows-mounted filesystems do not implement POSIX modes.
            pass
    except ValueError as exc:
        parser.error(str(exc))

    print(f"Generated local Arduino secrets header: {args.output}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
