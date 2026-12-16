#!/usr/bin/env python3
"""Embed the checked-in System Debug Font linear I8 atlas for DEBUG builds."""

from pathlib import Path
import sys


def embed(source: Path, output: Path) -> None:
    font = source.read_bytes()
    if len(font) != 256 * 256:
        raise ValueError("expected a 256x256 8-bit intensity atlas")
    lines = ["// System Debug Font; derived from Liberation Mono Bold 2.1.5.",
             "// OFL-1.1: see assets/debug-font/OFL.txt and README.md.",
             "const unsigned char CFont::sSystemFont[65536] = {"]
    for i in range(0, len(font), 16):
        lines.append("  " + ", ".join(f"0x{b:02x}" for b in font[i:i + 16]) + ",")
    lines.append("};\n")
    content = "\n".join(lines)
    output.parent.mkdir(parents=True, exist_ok=True)
    if not output.exists() or output.read_text() != content:
        output.write_text(content)


if __name__ == "__main__":
    embed(Path(sys.argv[1]), Path(sys.argv[2]))
