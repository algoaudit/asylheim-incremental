#!/usr/bin/env python3
"""Eingebettete PS2-Texturen v2 aus den CC0-Bildern erzeugen (GS-Fassung).

Liest textures-cc0/<Asset>_256.png (Poly Haven, CC0, siehe
textures-cc0/LICENSES.txt), verkleinert auf 128x128, quantisiert auf
64 Farben je Bild (Floyd-Steinberg) und schreibt
textures_embedded_v2.h: je Textur Palette (64x RGB) plus 128x128
Farbnummern. Die Slots 0..6 behalten die TEX_*-Bedeutung und die
Datenform von textures_embedded.h (kCc0Pal/kCc0Idx), sodass ein
vorhandener Build mit getauschter Include-Zeile weiterlaeuft; die
Slots 7..9 sind neu. In den 256er-PNGs ist die Farbgebung der
Assets sparse_grass, forest_leaves_03 (gruenlich aufgefrischt)
und corrugated_iron (abgedunkelt) bereits enthalten; die Faktoren
stehen in textures-cc0/LICENSES.txt.

Reihenfolge (wie enum TEX_* nach der Einbindung):
0 TEX_STONE Kopfsteinpflaster, 1 TEX_PLASTER Putz, 2 TEX_ASPHALT,
3 TEX_WOOD Bretter, 4 TEX_ROOF Dachziegel, 5 TEX_BRICK Ziegel,
6 TEX_GRASS Gras, 7 TEX_FLOOR_TILE Innenraum-Fliesen,
8 TEX_HEDGE Hecke/Laub, 9 TEX_METAL Wellblech (Container).

Einbindung in main_ps2.cpp (naechste Runde): im enum
TEX_FLOOR_TILE=7, TEX_HEDGE=8, TEX_METAL=9 ergaenzen, TEX_SIGN und
TEX_WAND danach auf 10 bzw. 11 setzen, TEX_COUNT=12 und drei
Werte in texTileWorld. Der Upload-Zweig fuer die CC0-Bilder
deckt dann die IDs 0..9 ab; TEX_SIGN (256x256, verfahrensmaessig)
und TEX_WAND (1024x256) bleiben unveraendert.

Aufruf: python3 tools/gen_textures_v2.py [Projektordner]
"""
import sys
from pathlib import Path
from PIL import Image

SLOTS = [
    ("TEX_STONE", "square_cobblestone"),
    ("TEX_PLASTER", "painted_plaster_wall"),
    ("TEX_ASPHALT", "asphalt_01"),
    ("TEX_WOOD", "oak_wood_planks"),
    ("TEX_ROOF", "clay_roof_tiles_02"),
    ("TEX_BRICK", "red_brick"),
    ("TEX_GRASS", "sparse_grass"),
    ("TEX_FLOOR_TILE", "interior_tiles"),
    ("TEX_HEDGE", "forest_leaves_03"),
    ("TEX_METAL", "corrugated_iron"),
]
SIZE = 128
COLORS = 64


def main() -> None:
    here = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(__file__).resolve().parent.parent
    src_dir = here / "textures-cc0"
    slot_line = ", ".join(f"{i} {name}" for i, (name, _) in enumerate(SLOTS))
    out = ["// Erzeugt von tools/gen_textures_v2.py - nicht von Hand aendern.",
           "// CC0-Bilder von Poly Haven (siehe textures-cc0/LICENSES.txt),",
           "// auf 128x128 verkleinert und auf 64 Farben je Bild quantisiert",
           "// (Floyd-Steinberg). Reihenfolge:",
           f"// {slot_line}.",
           "// TEX_SIGN (256x256) und TEX_WAND (1024x256) bleiben ausserhalb",
           "// dieser Datei; zur Einbindung siehe Kommentar in",
           "// tools/gen_textures_v2.py.",
           f"static const unsigned char kCc0Pal[{len(SLOTS)}][{COLORS}][3] = {{"]
    blocks = []
    for texname, asset in SLOTS:
        path = src_dir / f"{asset}_256.png"
        img = Image.open(path).convert("RGB")
        img = img.resize((SIZE, SIZE), Image.LANCZOS)
        q = img.quantize(colors=COLORS, method=Image.MEDIANCUT,
                         dither=Image.Dither.FLOYDSTEINBERG)
        pal = q.getpalette()
        if pal is None or len(pal) < COLORS * 3:
            raise SystemExit(f"Palette fehlt: {asset}")
        out.append("    {" + ",".join("{%d,%d,%d}" % (pal[i * 3], pal[i * 3 + 1], pal[i * 3 + 2]) for i in range(COLORS)) + "},")
        px = list(q.getdata())
        blocks.append("{" + ",".join(",".join(str(v) for v in px[y * SIZE:(y + 1) * SIZE]) for y in range(SIZE)) + "}")
        used = len(set(px))
        print(f"slot {texname:14s} asset={asset:24s} palette_used={used}")
    out.append("};")
    out.append(f"static const unsigned char kCc0Idx[{len(SLOTS)}][{SIZE * SIZE}] = {{")
    for b in blocks:
        out.append("    " + b + ",")
    out.append("};")
    target = here / "textures_embedded_v2.h"
    target.write_text("\n".join(out) + "\n", encoding="utf-8")
    print("wrote", target, target.stat().st_size, "bytes")


if __name__ == "__main__":
    main()
