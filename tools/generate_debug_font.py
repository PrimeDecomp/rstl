#!/usr/bin/env python3
# /// script
# requires-python = ">=3.10"
# dependencies = [
#     "Pillow==12.3.0",
# ]
# ///
"""Rasterize the OFL font into System Debug Font's 256x256 linear I8 atlas.

Regeneration only: uv supplies the declared Pillow dependency. Normal builds use the
checked-in atlas and tools/embed_debug_font.py (Python standard library).
"""

import argparse
import hashlib
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

FONT_SHA256 = "bd62a0672d0b9b6710b01df434c80ad54fa5f0835207eb7b17b7a761463067bb"


def generate(font_path: Path) -> Image.Image:
    if hashlib.sha256(font_path.read_bytes()).hexdigest() != FONT_SHA256:
        raise ValueError("expected Liberation Mono Bold 2.1.5 from the bundled OFL release")
    scale, cell = 4, 16
    font = ImageFont.truetype(str(font_path), 14 * scale, layout_engine=ImageFont.Layout.BASIC)
    boxes = [font.getbbox(chr(c), anchor="ls") for c in range(32, 127)]
    top, bottom = min(b[1] for b in boxes), max(b[3] for b in boxes)
    baseline = (cell * scale - (bottom - top)) // 2 - top
    atlas = Image.new("L", (256, 256))
    for c in range(128):
        glyph = Image.new("L", (cell * scale, cell * scale))
        draw = ImageDraw.Draw(glyph)
        if 32 <= c < 127:
            x = (cell * scale - font.getlength(chr(c))) / 2
            draw.text((x, baseline), chr(c), font=font, fill=255, anchor="ls")
        elif c in (8, 13):
            # Prime's menu markers. These simple triangles are drawn here;
            # no Quake III, demo, or OpenArena artwork is used.
            points = [(4, 3), (12, 8), (4, 13)]
            if c == 8:
                points = [(16 - x, y) for x, y in points]
            draw.polygon([(x * scale, y * scale) for x, y in points], fill=255)
        glyph = glyph.resize((cell, cell), Image.Resampling.LANCZOS)
        # The high-bit bank repeats the same glyphs, including 0x88/0x8d.
        for code in (c, c + 128):
            atlas.paste(glyph, ((code & 15) * cell, (code >> 4) * cell))
    return atlas


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--font", type=Path, default=Path("assets/debug-font/LiberationMono-Bold.ttf"))
    parser.add_argument("--output", type=Path, default=Path("assets/debug-font/SystemDebugFont.i8"))
    parser.add_argument("--preview", type=Path)
    args = parser.parse_args()
    atlas = generate(args.font)
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_bytes(atlas.tobytes())
    if args.preview:
        atlas.save(args.preview)
