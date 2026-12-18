#!/usr/bin/env python3
"""Ortsschilder nach DIN (Zeichen 310/311) fuer die PS2-V-Linie.

Nach Vorlage aus der Parallel-Linie (tools/gen_ortsschilder_din.py
dort), angepasst: ein 256x256-Atlas (Palette + Index je Pixel wie
tools/gen_signs_atlas.py) mit vier Kacheln zu je 128x85 (3:2 wie das
amtliche Schild 900x600 mm) in den Quadranten:
  Slot 0 = Zeichen 310 Ortseingang "Hesepe"     (Quadrant oben links)
  Slot 1 = Zeichen 311 Ortsausgang "Hesepe"    (oben rechts)
  Slot 2 = Zeichen 310 Ortseingang "Bramsche"  (unten links)
  Slot 3 = Zeichen 311 Ortsausgang "Bramsche"  (unten rechts)
Verkehrsgelbes Feld, durchgehender schwarzer Rahmen, Ortsname
schwarz zentriert in Engschrift-Anmutung (fette Schrift auf 70 %
Breite gestaucht), Zeichen 311 mit schwarzem Diagonalbalken.
Zeile 0 oben (v=0). Nicht von Hand aendern: Header neu erzeugen.

Aufruf: python gen_ortsschilder558.py [Ausgabepfad] [--preview PNG]
Standard-Ausgabe: p558_signs.h neben diesem Skript.
"""
import argparse
import sys
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

SS = 4                      # Ueberabtastung je Achse beim Zeichnen
ATLAS = 256
TILE_W, TILE_H = 192, 128   # Render-Kachel 3:2; im Atlas 128x85
QUAD_W, QUAD_H = 128, 85    # Kachel im Atlas-Quadranten
QUAD_Y = 21                 # Schildfeld in der Quadrantenmitte (128-85)/2 abgerundet
YELLOW = (247, 181, 0)      # Verkehrs-Gelb, RAL-1023-Naehe
BLACK = (12, 12, 12)
BORDER_PX = 9               # Rahmenstaerke in finalen Render-Pixeln (~4,7 %)
BAR_PX = 13                 # 311-Diagonalbalken in finalen Render-Pixeln
SQUASH_X = 0.70             # Engschrift-Stauchung
FONT_CANDIDATES = [
    "/usr/share/fonts/truetype/liberation/LiberationSans-Bold.ttf",
    "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",
    r"C:\Windows\Fonts\arialbd.ttf",
]
PALETTE_COLORS = 16
SLOTS = [("Hesepe", False), ("Hesepe", True),
         ("Bramsche", False), ("Bramsche", True)]  # (Name, Diagonalbalken=311)


def mix(a, b, t):
    return tuple(int(round(a[i] + (b[i] - a[i]) * t)) for i in range(3))


def build_palette():
    pal = [YELLOW, BLACK]
    for t in (0.25, 0.5, 0.75):
        pal.append(mix(YELLOW, BLACK, t))
    while len(pal) < PALETTE_COLORS:
        pal.append((0, 0, 0))
    return pal


def find_font():
    for p in FONT_CANDIDATES:
        if Path(p).is_file():
            return p
    raise SystemExit("Keine fette Schrift gefunden: " + ", ".join(FONT_CANDIDATES))


def fit_font(draw, text, path, avail_w, avail_h):
    """Groesste Schriftgroesse (SS-Pixel), deren Text ins Feld passt."""
    lo, hi, best = 4, avail_h * 2 + 8, 4
    while lo <= hi:
        mid = (lo + hi) // 2
        font = ImageFont.truetype(path, mid)
        box = draw.textbbox((0, 0), text, font=font)
        if box[2] - box[0] <= avail_w and box[3] - box[1] <= avail_h:
            best = mid
            lo = mid + 1
        else:
            hi = mid - 1
    return ImageFont.truetype(path, best)


def render_tile(path, name, diagonal):
    """Ein Schild in Render-Groesse (RGB, 192x128)."""
    w, h = TILE_W * SS, TILE_H * SS
    img = Image.new("RGB", (w, h), BLACK)
    d = ImageDraw.Draw(img)
    bw = BORDER_PX * SS
    d.rounded_rectangle([bw, bw, w - bw - 1, h - bw - 1],
                        radius=3 * SS, fill=YELLOW)
    avail_w = int(w * 0.80 / SQUASH_X)
    avail_h = int(h * 0.42)
    font = fit_font(d, name, path, avail_w, avail_h)
    layer_w = max(w, int(round(w / SQUASH_X)))
    layer = Image.new("RGBA", (layer_w, h), (0, 0, 0, 0))
    ld = ImageDraw.Draw(layer)
    ld.text((layer_w / 2.0, h / 2.0), name, font=font,
            fill=BLACK + (255,), anchor="mm")
    squeezed = layer.resize((w, h), Image.BILINEAR)
    sr, sg, sb, sa = squeezed.split()
    sa = sa.point(lambda a: 255 if a > 96 else 0)
    squeezed = Image.merge("RGBA", (sr, sg, sb, sa))
    img.paste(squeezed, ((w - squeezed.size[0]) // 2, 0), squeezed)
    if diagonal:
        d.line([(bw, h - bw), (w - bw, bw)], fill=BLACK, width=BAR_PX * SS)
    return img.resize((TILE_W, TILE_H), Image.LANCZOS)


def map_to_palette(atlas, palette):
    cache = {}

    def nearest(color):
        hit = cache.get(color)
        if hit is not None:
            return hit
        best_idx, best_dist = 0, None
        for i, p in enumerate(palette):
            dist = ((color[0] - p[0]) ** 2 + (color[1] - p[1]) ** 2
                    + (color[2] - p[2]) ** 2)
            if best_dist is None or dist < best_dist:
                best_idx, best_dist = i, dist
        cache[color] = best_idx
        return best_idx

    return [nearest(px) for px in atlas.getdata()]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("out", nargs="?", default=None)
    parser.add_argument("--preview", default=None)
    args = parser.parse_args()
    here = Path(__file__).resolve().parent
    out = Path(args.out) if args.out else here / "p558_signs.h"
    font_path = find_font()

    atlas = Image.new("RGB", (ATLAS, ATLAS), (0, 0, 0))
    uvs = []
    slot_names = ["ORTS558_HESEPE310", "ORTS558_HESEPE311",
                  "ORTS558_BRAMSCHE310", "ORTS558_BRAMSCHE311"]
    for i, (name, diagonal) in enumerate(SLOTS):
        tile = render_tile(font_path, name, diagonal).resize(
            (QUAD_W, QUAD_H), Image.LANCZOS)
        qx, qy = (i % 2) * 128, (i // 2) * 128
        atlas.paste(tile, (qx, qy + QUAD_Y))
        uvs.append((qx / ATLAS, (qy + QUAD_Y) / ATLAS,
                    (qx + QUAD_W) / ATLAS, (qy + QUAD_Y + QUAD_H) / ATLAS))
    if args.preview:
        atlas.resize((ATLAS * 3, ATLAS * 3), Image.NEAREST).save(args.preview)
    palette = build_palette()
    indices = map_to_palette(atlas, palette)

    lines = [
        "// Erzeugt von gen_ortsschilder558.py - nicht von Hand aendern.",
        "// DIN-Ortsschilder (Zeichen 310/311), Vorlage aus der Parallel-Linie.",
        "// Atlas 256x256, 4 Schilder zu je 128x85 (3:2) in den Quadranten:",
        "// Slot 0/1 = Hesepe 310/311 (oben), Slot 2/3 = Bramsche 310/311",
        "// (unten). Ortsname in Engschrift-Anmutung (fett x0.70 gestaucht).",
        "// Zeile 0 oben (v=0). Format: 16-Farben-Palette (RGB) plus Index",
        "// je Pixel; Upload als GS_PSM_8 ueber den 502-Texturcache.",
        "// kOrts558Uv je Slot: {u0, v0, u1, v1}, Werte 0..1.",
        "#ifndef P558_SIGNS_H",
        "#define P558_SIGNS_H",
        "",
        "static const unsigned char kOrts558Pal[16][3]"
        " __attribute__((unused)) = {",
    ]
    for i in range(0, PALETTE_COLORS, 8):
        chunk = palette[i:i + 8]
        lines.append("    " + ", ".join("{%d,%d,%d}" % c for c in chunk) + ",")
    lines.append("};")
    lines.append(
        "static const unsigned char kOrts558Idx[65536]"
        " __attribute__((unused)) = {")
    for y in range(ATLAS):
        row = indices[y * ATLAS:(y + 1) * ATLAS]
        lines.append("    " + ",".join(str(v) for v in row) + ",")
    lines.append("};")
    lines.append("")
    lines.append("enum Orts558Slot {")
    for i, sn in enumerate(slot_names):
        ort = "Eingang" if i % 2 == 0 else "Ausgang mit Diagonalbalken"
        lines.append("    %s = %d, // %s/Zeichen %s"
                     % (sn, i, SLOTS[i][0], "310 " + ort if i % 2 == 0 else "311 " + ort))
    lines.append("    ORTS558_COUNT = 4")
    lines.append("};")
    lines.append("")
    lines.append("static const float kOrts558Uv[ORTS558_COUNT][4]"
                 " __attribute__((unused)) = {")
    for uv in uvs:
        lines.append("    {%.6ff, %.6ff, %.6ff, %.6ff},"
                     % uv)
    lines.append("};")
    lines.append("")
    lines.append("#endif // P558_SIGNS_H")
    out.write_text("\n".join(lines) + "\n", encoding="utf-8")
    print("geschrieben:", out, "Schrift:", font_path)


if __name__ == "__main__":
    main()
