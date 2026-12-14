#!/usr/bin/env python3
"""Eingebettete PS2-Texturen aus den CC0-Bildern erzeugen (GS-Fassung).

Liest textures-cc0/<name>_ps2_256.png (Poly Haven, CC0, siehe
TEXTUREN_MANIFEST.md), verkleinert auf 128x128, quantisiert auf 64
Farben je Bild und schreibt textures_embedded.h: je Textur Palette
(64x RGB) plus 128x128 Farbnummern. Reihenfolge wie enum TEX_* in
main_ps2.cpp: 0 Kopfstein, 1 Putz, 2 Asphalt, 3 Bretter,
4 Dachziegel, 5 Ziegel (Schildtafel), 6 Gras/Fels (TEX_GRAS).
genTexture in main_ps2.cpp rechnet 2x2 auf 256x256 hoch.
Aufruf: python3 tools/gen_eingebettete_texturen.py [Projektordner]
"""
import sys
from pathlib import Path
from PIL import Image

NAMES = ["cobblestone_floor_01", "plastered_wall_04", "asphalt_02",
         "brown_planks_04", "ceramic_roof_01", "brown_brick_02",
         "aerial_grass_rock"]
SIZE = 128
COLORS = 64

def main() -> None:
    here = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(__file__).resolve().parent.parent
    src_dir = here / "textures-cc0"
    out = ["// Erzeugt von tools/gen_eingebettete_texturen.py - nicht von Hand aendern.",
           "// CC0-Bilder von Poly Haven (siehe TEXTUREN_MANIFEST.md), verkleinert",
           "// auf 128x128 und auf 64 Farben je Bild quantisiert. Reihenfolge:",
           "// 0 Kopfstein, 1 Putz, 2 Asphalt, 3 Bretter, 4 Dachziegel, 5 Ziegel, 6 Gras/Fels.",
           f"static const unsigned char kCc0Pal[7][{COLORS}][3] = {{"]
    blocks = []
    for name in NAMES:
        img = Image.open(src_dir / f"{name}_ps2_256.png").convert("RGB")
        img = img.resize((SIZE, SIZE), Image.LANCZOS)
        q = img.quantize(colors=COLORS, method=Image.MEDIANCUT)
        pal = q.getpalette()
        if pal is None or len(pal) < COLORS * 3:
            raise SystemExit(f"Palette fehlt: {name}")
        out.append("    {" + ",".join("{%d,%d,%d}" % (pal[i*3], pal[i*3+1], pal[i*3+2]) for i in range(COLORS)) + "},")
        px = list(q.getdata())
        blocks.append("{" + ",".join(",".join(str(v) for v in px[y*SIZE:(y+1)*SIZE]) for y in range(SIZE)) + "}")
    out.append("};")
    out.append(f"static const unsigned char kCc0Idx[7][{SIZE*SIZE}] = {{")
    for b in blocks:
        out.append("    " + b + ",")
    out.append("};")
    target = here / "textures_embedded.h"
    target.write_text("\n".join(out) + "\n", encoding="utf-8")
    print("wrote", target, target.stat().st_size, "bytes")

if __name__ == "__main__":
    main()
