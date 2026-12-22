#!/usr/bin/env python3
"""Embed the separate dashboard HTML, CSS, and JavaScript as a local C++ header."""

from __future__ import annotations

import argparse
from pathlib import Path


ASSETS = (
    ("WEB_INDEX_HTML", "index.html", "HYHTML"),
    ("WEB_STYLES_CSS", "styles.css", "HYCSS"),
    ("WEB_APP_JS", "app.js", "HYJS"),
)


def render_header(source_dir: Path) -> str:
    sections = [
        "#pragma once\n",
        "#include <Arduino.h>\n\n",
        "// Generated from main/web/. Edit those source files instead.\n",
    ]
    for symbol, filename, delimiter in ASSETS:
        content = (source_dir / filename).read_text(encoding="utf-8")
        if f"){delimiter}\"" in content:
            raise ValueError(f"The {filename} asset contains a reserved raw-string terminator.")
        content = content.rstrip("\n")
        sections.append(
            f"static const char {symbol}[] PROGMEM = R\"{delimiter}(\n"
            f"{content}\n"
            f"){delimiter}\";\n\n"
        )
    return "".join(sections)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--source-dir", type=Path, default=Path("main/web"), help="Web source files (default: main/web)"
    )
    parser.add_argument(
        "--output", type=Path, default=Path("main/web_assets.h"), help="Generated header output"
    )
    args = parser.parse_args()
    try:
        header = render_header(args.source_dir)
        args.output.parent.mkdir(parents=True, exist_ok=True)
        args.output.write_text(header, encoding="utf-8", newline="\n")
    except (OSError, ValueError) as exc:
        parser.error(str(exc))
    print(f"Generated embedded web assets: {args.output}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
