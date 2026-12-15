#!/usr/bin/env python3
"""Schilder-Atlas fuer die PS2-Fassung erzeugen (256x256 als PSMCT32-Quelle).

Erzeugt signs_embedded.h mit einem 256x256-Texturatlas aus deutschen
Laden- und Raumschildern. Layout 16 (Vorgabe): 16 Schilder zu je
128x32, 2 Spalten x 8 Reihen. Layout 8: 8 Schilder zu je 128x64,
2 Spalten x 4 Reihen.

Format wie textures_embedded.h je Textur (siehe
tools/gen_eingebettete_texturen.py): eine gemeinsame 64-Farben-
Palette (RGB) plus ein uint8-Index je Pixel (65536). Die Palette
besteht aus den flachen Signalfarben der Schilder und festen
Mischstufen (25/50/75 Prozent) je Vordergrund/Hintergrund-Paar;
der Uebergang vom 4-fach ueberabtasteten Schriftbild auf die
niedrige Mittlere Stufe bleibt gegen Verluste sicher. Erweiterung
zu 32-Bit-Pixeln erfolgt im Programm wie bei kCc0Pal/kCc0Idx.

Aufruf: python3 tools/gen_signs_atlas.py [Projektordner]
        [--layout 16|8] [--preview PFAD] [--preview-scale N]
"""
import argparse
import math
import sys
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

SS = 4  # Ueberabtastung je Achse beim Zeichnen (danach LANCZOS herunter)
ATLAS = 256
PALETTE_COLORS = 64
MIX_LEVELS = (0.25, 0.5, 0.75)

FONT_CANDIDATES = [
    "C:/Windows/Fonts/arialbd.ttf",
    "C:/Windows/Fonts/segoeuib.ttf",
    "/usr/share/fonts/truetype/liberation/LiberationSans-Bold.ttf",
    "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",
    "/usr/share/fonts/truetype/freefont/FreeSansBold.ttf",
]

# Flache Signalfarben (RGB). Reihenfolge = Palettenreihenfolge.
C = {
    "white": (255, 255, 255),
    "navy": (23, 58, 107),
    "red": (226, 0, 26),
    "orange": (232, 119, 34),
    "charcoal": (36, 38, 40),
    "green": (30, 158, 74),
    "yellow": (245, 197, 24),
    "blue": (15, 76, 156),
    "cream": (244, 239, 224),
    "brown": (74, 56, 38),
    "aqua": (47, 127, 196),
    "slate": (76, 94, 115),
    "gold": (232, 185, 62),
    "sand": (232, 220, 192),
    "teal": (15, 118, 110),
    "dgreen": (30, 70, 52),
}
FLAT_ORDER = [
    "white", "navy", "red", "orange", "charcoal", "green", "yellow",
    "blue", "cream", "brown", "aqua", "slate", "gold", "sand", "teal",
    "dgreen",
]

# Schilddefinitionen: (Enum-Name, Zeilen, Hintergrund, Vordergrund,
# Rahmenfarbe oder None = Vordergrund, Symbol oder None).
# Symbole: "s_badge" (S im Kasten), "p_badge" (P im Kasten),
# "price" (Preisschild rechts), "star" (Stern links),
# "droplet" (Tropfen links), "van" (Kastenwagen links).
# 354: Slots 1/2/4 sind echte Logos (s. apply_354_schilder.py im Patch 354,
# NACHWEIS.md). Neu-Generierung mit diesem Skript ueberschreibt sie mit
# 428: Slots 1/2 (Bank/Baumarkt) laufen ueber logos_embedded.h (apply_428.py);
# Slot 4 (Tankstelle) bleibt Atlas, Lexi-Maus dort setzt apply_428.py.
# Schrifttext - danach apply_354_schilder.py erneut laufen lassen.
LAYOUT16 = [
    ("SIGN_ASYLHEIM_HESEPE", ("ASYLHEIM HESEPE",), "navy", "white", None, None),
    ("SIGN_SPARKASSE", ("KREISSPARKASSE", "BERSENBRÜCK"), "red", "white", None, "s_badge"),
    ("SIGN_BAUMARKT", ("THOMAS PHILIPPS",), "red", "white", None, None),
    ("SIGN_MARKT", ("MARKT",), "green", "white", None, None),
    ("SIGN_TANKSTELLE", ("LEX", "TANKSTELLE"), "yellow", "blue", None, "droplet"),
    ("SIGN_SYNAGOGE", ("SYNAGOGE",), "cream", "navy", None, "star"),
    ("SIGN_ANMELDUNG", ("ANMELDUNG",), "navy", "gold", None, None),
    ("SIGN_KUECHE", ("KUECHE",), "cream", "brown", None, None),
    ("SIGN_DUSCHEN", ("DUSCHEN",), "aqua", "white", None, "droplet"),
    ("SIGN_BERATUNG", ("BERATUNG",), "slate", "white", None, None),
    ("SIGN_POLIZEI", ("POLIZEI",), "blue", "white", None, None),
    ("SIGN_WERKSTATT", ("WERKSTATT",), "charcoal", "orange", None, None),
    ("SIGN_BETTEN", ("BETTEN",), "sand", "brown", None, None),
    ("SIGN_HEIM_BULLI", ("HEIM-BULLI",), "teal", "white", None, "van"),
    ("SIGN_TOR_HESEPE", ("TOR HESEPE",), "dgreen", "yellow", None, None),
    ("SIGN_PARKEN", ("PARKEN",), "blue", "white", None, "p_badge"),
]

LAYOUT8 = [
    ("SIGN_ASYLHEIM_HESEPE", ("ASYLHEIM", "HESEPE"), "navy", "white", None, None),
    ("SIGN_SPARKASSE", ("SPARKASSE",), "red", "white", None, "s_badge"),
    ("SIGN_BAUMARKT", ("BAUMARKT",), "orange", "charcoal", None, None),
    ("SIGN_NAHVERSORGER", ("NAHVERSORGER",), "green", "white", None, None),
    ("SIGN_TANKSTELLE", ("TANKSTELLE",), "yellow", "blue", None, "price"),
    ("SIGN_ANMELDUNG", ("ANMELDUNG",), "navy", "gold", None, None),
    ("SIGN_KUECHE_DUSCHEN", ("KUECHE", "DUSCHEN"), "cream", "brown", None, None),
    ("SIGN_WERKSTATT", ("WERKSTATT",), "charcoal", "orange", None, None),
]


def find_font_path() -> str:
    for path in FONT_CANDIDATES:
        if Path(path).is_file():
            return path
    raise SystemExit(
        "Keine fette Schrift gefunden; erwartet eine von:\n  "
        + "\n  ".join(FONT_CANDIDATES))


def load_font(path: str, size: int) -> ImageFont.FreeTypeFont:
    return ImageFont.truetype(path, size)


def text_size(draw: ImageDraw.ImageDraw, text: str,
              font: ImageFont.FreeTypeFont) -> tuple:
    box = draw.textbbox((0, 0), text, font=font)
    return box[2] - box[0], box[3] - box[1]


def fit_font_size(draw: ImageDraw.ImageDraw, lines: tuple, path: str,
                  avail_w: int, avail_h: int) -> int:
    """Groesste Schriftgroesse (SS-Pixel), deren Zeilenblock passt."""
    lo, hi = 4, avail_h * 2 + 8
    best = lo
    while lo <= hi:
        mid = (lo + hi) // 2
        font = load_font(path, mid)
        widths = []
        heights = []
        for line in lines:
            w, h = text_size(draw, line, font)
            widths.append(w)
            heights.append(h)
        total_h = sum(heights) + int(mid * 0.22) * (len(lines) - 1)
        if max(widths) <= avail_w and total_h <= avail_h:
            best = mid
            lo = mid + 1
        else:
            hi = mid - 1
    return best


def draw_centered(draw: ImageDraw.ImageDraw, cx: float, cy: float,
                  text: str, font: ImageFont.FreeTypeFont, fill) -> None:
    draw.text((cx, cy), text, font=font, fill=fill, anchor="mm")


def draw_badge(draw, box, letter, badge_rgb, letter_rgb, font_path):
    """Weisser Kasten mit Buchstabe (Sparkassen-S, Parken-P)."""
    draw.rounded_rectangle(box, radius=3 * SS, fill=badge_rgb)
    bw = box[2] - box[0]
    bh = box[3] - box[1]
    size = fit_font_size(draw, (letter,), font_path,
                         int(bw * 0.78), int(bh * 0.92))
    font = load_font(font_path, size)
    draw_centered(draw, (box[0] + box[2]) / 2.0, (box[1] + box[3]) / 2.0,
                  letter, font, letter_rgb)


def tri_points(cx, cy, radius, up):
    pts = []
    start = -math.pi / 2.0 if up else math.pi / 2.0
    for k in range(3):
        a = start + k * 2.0 * math.pi / 3.0
        pts.append((cx + radius * math.cos(a), cy + radius * math.sin(a)))
    return pts


def draw_star(draw, cx, cy, radius, color):
    width = max(2, SS)
    draw.polygon(tri_points(cx, cy, radius, True), outline=color, width=width)
    draw.polygon(tri_points(cx, cy, radius, False), outline=color, width=width)


def draw_droplet(draw, cx, cy, w, h, color):
    top = cy - h / 2.0
    bot = cy + h / 2.0
    half = w * 0.38
    mid = cy - h * 0.02
    draw.polygon([(cx, top), (cx - half, mid - w * 0.10),
                  (cx + half, mid - w * 0.10)], fill=color)
    draw.ellipse([cx - half, mid - w * 0.18, cx + half, bot], fill=color)


def draw_van(draw, x0, y0, w, h, body, window):
    """Einfacher Kastenwagen, Seitenansicht, nach rechts fahrend."""
    cab_x = x0 + w * 0.62
    draw.rounded_rectangle([x0, y0, x0 + w * 0.62, y0 + h * 0.78],
                           radius=2 * SS, fill=body)
    draw.polygon([(x0 + w * 0.60, y0 + h * 0.14),
                  (x0 + w * 0.84, y0 + h * 0.14),
                  (x0 + w, y0 + h * 0.52),
                  (x0 + w, y0 + h * 0.78),
                  (x0 + w * 0.60, y0 + h * 0.78)], fill=body)
    draw.rectangle([x0 + w * 0.65, y0 + h * 0.20,
                    x0 + w * 0.83, y0 + h * 0.48], fill=window)
    draw.rectangle([x0 + w * 0.85, y0 + h * 0.22,
                    x0 + w * 0.94, y0 + h * 0.48], fill=window)
    wheel_r = h * 0.17
    for wx in (x0 + w * 0.20, x0 + w * 0.80):
        wy = y0 + h * 0.78
        draw.ellipse([wx - wheel_r, wy - wheel_r, wx + wheel_r,
                      wy + wheel_r], fill=window)


def draw_price_pill(draw, box, pill_rgb, text_rgb, font_path):
    """Blaues Preisschild '1.69' ueber 'EUR' auf gelbem Feld."""
    draw.rounded_rectangle(box, radius=3 * SS, fill=pill_rgb)
    bw = box[2] - box[0]
    bh = box[3] - box[1]
    cx = (box[0] + box[2]) / 2.0
    size1 = fit_font_size(draw, ("1.69",), font_path,
                          int(bw * 0.86), int(bh * 0.52))
    size2 = fit_font_size(draw, ("EUR",), font_path,
                          int(bw * 0.80), int(bh * 0.38))
    draw_centered(draw, cx, box[1] + bh * 0.32, "1.69",
                  load_font(font_path, size1), text_rgb)
    draw_centered(draw, cx, box[1] + bh * 0.74, "EUR",
                  load_font(font_path, size2), text_rgb)


def icon_extent(icon, slot_w, slot_h):
    """Symbolplatz in nativen Pixeln: (Breite, Seite) links/rechts."""
    if icon in ("s_badge", "p_badge"):
        return min(slot_h - 12, 38), "left"
    if icon == "price":
        return min(int(slot_h * 1.35), int(slot_w * 0.28)), "right"
    if icon == "star":
        return slot_h - 10, "left"
    if icon == "droplet":
        return int(slot_h * 0.48), "left"
    if icon == "van":
        return int(slot_h * 1.15), "left"
    return 0, "left"


def draw_symbol(draw, icon, x0, slot_w, slot_h, bg_rgb, fg_rgb, font_path):
    """Symbol in das Feld ab x0 (SS-Koordinaten) zeichnen."""
    cy = slot_h * SS / 2.0
    if icon == "s_badge":
        s = min(slot_h - 12, 38) * SS
        draw_badge(draw, [x0, cy - s / 2.0, x0 + s, cy + s / 2.0],
                   "S", C["white"], bg_rgb, font_path)
    elif icon == "p_badge":
        s = min(slot_h - 12, 38) * SS
        draw_badge(draw, [x0, cy - s / 2.0, x0 + s, cy + s / 2.0],
                   "P", C["white"], bg_rgb, font_path)
    elif icon == "price":
        pw = min(slot_h * 1.35, slot_w * 0.28) * SS
        ph = min(slot_h - 8, 44) * SS
        draw_price_pill(draw, [x0, cy - ph / 2.0, x0 + pw, cy + ph / 2.0],
                        fg_rgb, bg_rgb, font_path)
    elif icon == "star":
        d = (slot_h - 10) * SS
        draw_star(draw, x0 + d / 2.0, cy, d / 2.0, fg_rgb)
    elif icon == "droplet":
        w = slot_h * 0.42 * SS
        h = slot_h * 0.62 * SS
        draw_droplet(draw, x0 + w / 2.0, cy, w, h, fg_rgb)
    elif icon == "van":
        w = slot_h * 1.15 * SS
        h = slot_h * 0.58 * SS
        draw_van(draw, x0, cy - h / 2.0, w, h, fg_rgb, bg_rgb)


def render_slot(defn, slot_w, slot_h, font_path) -> Image.Image:
    """Ein Schild in nativer Groesse rendern (Rueckgabe RGB)."""
    _name, lines, bg, fg, frame, icon = defn
    bg_rgb = C[bg]
    fg_rgb = C[fg]
    frame_rgb = C[frame] if frame else fg_rgb
    work = Image.new("RGB", (slot_w * SS, slot_h * SS), bg_rgb)
    draw = ImageDraw.Draw(work)
    inset = 2 * SS
    draw.rounded_rectangle(
        [inset, inset, slot_w * SS - inset - 1, slot_h * SS - inset - 1],
        radius=3 * SS, outline=frame_rgb, width=2 * SS)
    # Textfeld in nativen Pixeln: Rahmen (2+2) plus Innenabstand 4.
    tx0 = 8
    tx1 = slot_w - 8
    extent, side = icon_extent(icon, slot_w, slot_h)
    if icon:
        if side == "left":
            draw_symbol(draw, icon, tx0 * SS, slot_w, slot_h,
                        bg_rgb, fg_rgb, font_path)
            tx0 += extent + 5
        else:
            draw_symbol(draw, icon, (slot_w - 8 - extent) * SS,
                        slot_w, slot_h, bg_rgb, fg_rgb, font_path)
            tx1 -= extent + 5
    avail_w = (tx1 - tx0) * SS
    avail_h = (slot_h - 16) * SS
    size = fit_font_size(draw, lines, font_path, avail_w, avail_h)
    font = load_font(font_path, size)
    cx = (tx0 + tx1) * SS / 2.0
    cy = slot_h * SS / 2.0
    step = size * 1.22
    for i, line in enumerate(lines):
        ly = cy + (i - (len(lines) - 1) / 2.0) * step
        draw_centered(draw, cx, ly, line, font, fg_rgb)
    return work.resize((slot_w, slot_h), Image.LANCZOS)


def mix_color(a, b, t):
    return tuple(int(round(a[i] + (b[i] - a[i]) * t)) for i in range(3))


def slot_pairs(defn):
    """Farppaare, deren Mischstufen (Kanten) in die Palette gehoeren."""
    _name, _lines, bg, fg, frame, icon = defn
    pairs = [(C[fg], C[bg])]
    if frame:
        pairs.append((C[frame], C[bg]))
    if icon in ("s_badge", "p_badge"):
        pairs.append((C[bg], C["white"]))
    return pairs


def build_palette(defs):
    palette = [C[name] for name in FLAT_ORDER]
    seen_pairs = []

    def add(color):
        if color not in palette:
            palette.append(color)

    for defn in defs:
        for a, b in slot_pairs(defn):
            key = frozenset((a, b))
            if key in seen_pairs:
                continue
            seen_pairs.append(key)
            for t in MIX_LEVELS:
                add(mix_color(a, b, t))
    if len(palette) > PALETTE_COLORS:
        raise SystemExit(
            "Palette braucht %d Farben, erlaubt sind %d"
            % (len(palette), PALETTE_COLORS))
    while len(palette) < PALETTE_COLORS:
        palette.append((0, 0, 0))
    return palette


def map_to_palette(atlas: Image.Image, palette):
    """Jeden Pixel auf die naechste Palettenfarbe abbilden."""
    cache = {}

    def nearest(color):
        hit = cache.get(color)
        if hit is not None:
            return hit
        best_idx = 0
        best_dist = None
        for i, p in enumerate(palette):
            d = ((color[0] - p[0]) ** 2 + (color[1] - p[1]) ** 2
                 + (color[2] - p[2]) ** 2)
            if best_dist is None or d < best_dist:
                best_dist = d
                best_idx = i
        cache[color] = best_idx
        return best_idx

    return [nearest(px) for px in atlas.getdata()]


def slot_uv(index, slot_w, slot_h):
    col = index % 2
    row = index // 2
    eps = 0.5 / ATLAS  # 386: 0,5-Texel-Inset (Texelzentren, kein Slot-Bluten)
    u0 = col * slot_w / ATLAS + eps
    v0 = row * slot_h / ATLAS + eps
    return (u0, v0, u0 + slot_w / ATLAS - 2 * eps, v0 + slot_h / ATLAS - 2 * eps)


def f3(value):
    return "%.3ff" % value


def write_header(path: Path, defs, slot_w, slot_h, palette, indices):
    lines = [
        "// Erzeugt von tools/gen_signs_atlas.py - nicht von Hand aendern.",
        "// Schilder-Atlas 256x256: %d Schilder zu je %dx%d,"
        % (len(defs), slot_w, slot_h),
        "// 2 Spalten x %d Reihen, Zeile 0 oben (v=0)." % (len(defs) // 2),
        "// Format wie textures_embedded.h: 64-Farben-Palette (RGB)"
        " plus Index je Pixel.",
        "// Erweiterung zu 32-Bit-Pixeln wie kCc0Pal/kCc0Idx:",
        "//   c = kSignAtlasPal[kSignAtlasIdx[p]];"
        " texChain[p] = texPack(c[0], c[1], c[2]);",
        "// kSignUv je Schild: {u0, v0, u1, v1}, Werte 0..1.",
        "#ifndef SIGNS_EMBEDDED_H",
        "#define SIGNS_EMBEDDED_H",
        "",
        "static const unsigned char kSignAtlasPal[64][3]"
        " __attribute__((unused)) = {",
    ]
    for i in range(0, PALETTE_COLORS, 8):
        chunk = palette[i:i + 8]
        lines.append("    " + ", ".join(
            "{%d,%d,%d}" % c for c in chunk) + ",")
    lines.append("};")
    lines.append(
        "static const unsigned char kSignAtlasIdx[65536]"
        " __attribute__((unused)) = {")
    for y in range(ATLAS):
        row = indices[y * ATLAS:(y + 1) * ATLAS]
        lines.append("    " + ",".join(str(v) for v in row) + ",")
    lines.append("};")
    lines.append("")
    lines.append("enum SignSlot {")
    for i, defn in enumerate(defs):
        text = " / ".join(defn[1])
        lines.append("    %s = %d, // %s" % (defn[0], i, text))
    lines.append("    SIGN_COUNT = %d" % len(defs))
    lines.append("};")
    lines.append("")
    lines.append(
        "static const float kSignUv[SIGN_COUNT][4]"
        " __attribute__((unused)) = {")
    for i in range(len(defs)):
        u0, v0, u1, v1 = slot_uv(i, slot_w, slot_h)
        lines.append("    {%s, %s, %s, %s},"
                     % ("%.6ff" % u0, "%.6ff" % v0, "%.6ff" % u1, "%.6ff" % v1))  # 386
    lines.append("};")
    lines.append("")
    lines.append("#endif // SIGNS_EMBEDDED_H")
    path.write_text("\n".join(lines) + "\n", encoding="utf-8")


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("project", nargs="?", default=None,
                        help="Projektordner (Vorgabe: Ordner dieses Skripts)")
    parser.add_argument("--layout", choices=("16", "8"), default="16",
                        help="16 = 16 Schilder 128x32, 8 = 8 Schilder 128x64")
    parser.add_argument("--preview",
                        default="/var/tmp/r3-signs/signs_atlas_preview.png",
                        help="Zielpfad des Vorschau-PNG")
    parser.add_argument("--preview-scale", type=int, default=3,
                        help="Skalierung der Vorschau (naechster Nachbar)")
    args = parser.parse_args()

    here = (Path(args.project) if args.project
            else Path(__file__).resolve().parent.parent)
    if args.layout == "16":
        defs, slot_w, slot_h = LAYOUT16, 128, 32
    else:
        defs, slot_w, slot_h = LAYOUT8, 128, 64
    font_path = find_font_path()

    atlas = Image.new("RGB", (ATLAS, ATLAS), C["charcoal"])
    for i, defn in enumerate(defs):
        col = i % 2
        row = i // 2
        tile = render_slot(defn, slot_w, slot_h, font_path)
        atlas.paste(tile, (col * slot_w, row * slot_h))

    palette = build_palette(defs)
    used = len({c for c in palette if c != (0, 0, 0)})
    indices = map_to_palette(atlas, palette)

    target = here / "signs_embedded.h"
    write_header(target, defs, slot_w, slot_h, palette, indices)
    print("wrote %s %d bytes (layout %s, %d Farben belegt)"
          % (target, target.stat().st_size, args.layout, used))

    flat = Image.new("RGB", (ATLAS, ATLAS))
    flat.putdata([palette[i] for i in indices])
    preview = Path(args.preview)
    preview.parent.mkdir(parents=True, exist_ok=True)
    scale = max(1, args.preview_scale)
    shown = flat.resize((ATLAS * scale, ATLAS * scale),
                        Image.NEAREST) if scale > 1 else flat
    shown.save(preview)
    print("wrote %s %d bytes (%dx%d, %dx nah)"
          % (preview, preview.stat().st_size,
             shown.size[0], shown.size[1], scale))
    for i, defn in enumerate(defs):
        u0, v0, u1, v1 = slot_uv(i, slot_w, slot_h)
        print("slot %2d %-22s uv %.3f %.3f %.3f %.3f"
              % (i, defn[0], u0, v0, u1, v1))


if __name__ == "__main__":
    main()



