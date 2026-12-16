# System Debug Font

The 256×256 intensity atlas is generated from **Liberation Mono Bold 2.1.5**,
licensed under **SIL Open Font License 1.1**. The unmodified source font is
`LiberationMono-Bold.ttf`; `OFL.txt` preserves the copyright and license.
The derived bitmap is named **System Debug Font**, avoiding the reserved
font name. It is distributed under the same OFL-1.1 license.

Source: [Liberation Fonts 2.1.5 release](https://github.com/liberationfonts/liberation-fonts/releases/tag/2.1.5),
[TTF archive](https://github.com/liberationfonts/liberation-fonts/files/7261482/liberation-fonts-ttf-2.1.5.tar.gz).
Source TTF SHA-256:
`bd62a0672d0b9b6710b01df434c80ad54fa5f0835207eb7b17b7a761463067bb`.

Regenerate from the repository root:

```sh
uv run tools/generate_debug_font.py
```

The script declares its Pillow dependency inline; uv manages its environment.
The checked-in atlas was rendered with Pillow 12.3.0 / FreeType 2.14.3.
Rasterizer versions can affect antialiasing; normal builds embed the checked-in
bytes with a Python standard-library tool and do not require Pillow or FreeType.
Atlas SHA-256:
`b1ad8246d6ac3b685103da1be93d09fd9cc831bc26f51b92d9e59ec23fd5ef1d`.

The atlas uses 16×16 cells, a common baseline, 4× supersampling, and grayscale
coverage. ASCII 32–126 uses the source font. Cells 8 and 13 contain simple
left/right triangles drawn by the generator for the developer menu; other
control cells are blank. The upper 128 cells repeat the lower bank, preserving
Prime's 0x88/0x8d menu markers. No demo, Quake III, or OpenArena artwork is used.

`tools/embed_debug_font.py` converts the linear I8 bytes into a generated C++
include for DEBUG builds. `CFont::LinearToTile8` creates GX tiles at runtime.
Retail builds do not generate or link the atlas. Demo code and map evidence
are used only for the renderer's interfaces and texture lifecycle.
