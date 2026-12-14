# -*- coding: utf-8 -*-
"""Erzeugt font_embedded.h (256x128 PS2-Font-Atlas) und die HUD-Vorschau.

Atlas: 16 Spalten x 8 Reihen, Zellen 16x16. Zellen 0..95 = ASCII 32..127,
96..103 = Ä Ö Ü ä ö ü ß €, 104..127 leer. Glyphen weiss mit 1-px-Schlagschatten
und 8-Bit-Alpha (4x Supersampling, premultipliziert verkleinert).
Speicherformat: 64-Farben-RGBA-Palette + Index je Pixel (32 KB), im Spiel
zu 256x128 PSMCT32 expandierbar (64 GS-Pages = 128 KB VRAM).
"""
import os
import sys
from pathlib import Path

from PIL import Image, ImageChops, ImageDraw, ImageFont

SS = 4                      # Supersampling-Faktor
CELL = 16                   # Zellgroesse in Pixeln (1x)
COLS, ROWS = 16, 8
ATLAS_W, ATLAS_H = 256, 128
FONT_PX = 13                # Em-Groesse der Atlas-Glyphen (1x-Pixel)
BASELINE_Y = 11             # Grundlinie in der Zelle (1x, von oben)
LEFT_PAD = 1                # Innenabstand links in der Zelle (1x)
SHADOW_RGB = (16, 16, 22)
SPACE_ADV = 5

BASE = Path(__file__).resolve().parent.parent
# Red Hat Display/Text Bold (OFL) bevorzugt: variable TTF aus dem
# google/fonts-Repository beim Gewicht 700 instanziiert. FONT_TTF
# ueberschreibt die Suche (beliebiger Ablageort der Bold-TTF).
FONT_CANDIDATES = [
    os.environ.get("FONT_TTF", ""),
    str(BASE / "fonts" / "RedHatDisplay-Bold.ttf"),
    str(BASE / "fonts" / "RedHatText-Bold.ttf"),
    "/var/tmp/r10b-inv-world/fonts/RedHatDisplay-Bold.ttf",
    "/usr/share/fonts/truetype/liberation/LiberationSans-Bold.ttf",
    "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",
]
FONT_CANDIDATES = [p for p in FONT_CANDIDATES if p]
HEADER_OUT = BASE / "font_embedded.h"
PREVIEW_OUT = Path("/tmp/r4-ui/font_and_hud_preview.png")

EXTRAS = ["Ä", "Ö", "Ü", "ä", "ö", "ü", "ß", "€"]


def find_font():
    for path in FONT_CANDIDATES:
        if Path(path).is_file():
            return path
    raise SystemExit("Keine Bold-TTF gefunden: " + str(FONT_CANDIDATES))


def build_palette():
    """64 RGBA-Eintraege: transparent, Schatten-Alpha, Weiss-Alpha, Mischungen."""
    pal = [(0, 0, 0, 0)]
    for i in range(1, 21):                    # Schatten mit Alpha-Stufen
        pal.append((SHADOW_RGB[0], SHADOW_RGB[1], SHADOW_RGB[2],
                    round(255 * i / 20)))
    for i in range(1, 21):                    # Weiss mit Alpha-Stufen
        pal.append((255, 255, 255, round(255 * i / 20)))
    for i in range(1, 24):                    # Weiss ueber Schatten, deckend
        t = i / 24.0
        pal.append(tuple(round(SHADOW_RGB[c] + (255 - SHADOW_RGB[c]) * t)
                         for c in range(3)) + (255,))
    assert len(pal) == 64, len(pal)
    return pal


def nearest(pal, r, g, b, a):
    best, best_d = 0, 1 << 62
    for i, (pr, pg, pb, pa) in enumerate(pal):
        d = (r - pr) * (r - pr) + (g - pg) * (g - pg) + (b - pb) * (b - pb) \
            + 2 * (a - pa) * (a - pa)
        if d < best_d:
            best, best_d = i, d
    return best


def render_cell(ch, font_ss):
    """Liefert (RGBA-Zelle 16x16, Tintenbreite 1x) fuer ein Zeichen."""
    if ch == " " or ch == "\x7f":
        return Image.new("RGBA", (CELL, CELL), (0, 0, 0, 0)), 0
    # Messung: Glyphe auf grosser Flaeche zeichnen und Tinte begrenzen.
    probe = Image.new("RGBA", (96, 96), (0, 0, 0, 0))
    ImageDraw.Draw(probe).text((16, 16), ch, font=font_ss,
                               fill=(255, 255, 255, 255), anchor="la")
    bbox = probe.getbbox()
    if bbox is None:
        return Image.new("RGBA", (CELL, CELL), (0, 0, 0, 0)), 0
    ascent, _descent = font_ss.getmetrics()
    baseline_probe = 16 + ascent
    ink_w_ss = bbox[2] - bbox[0]
    ink_top_cell = BASELINE_Y * SS + (bbox[1] - baseline_probe)
    org_x = LEFT_PAD * SS - (bbox[0] - 16)
    org_y = ink_top_cell - (bbox[1] - 16)
    cell_ss = Image.new("RGBA", (CELL * SS, CELL * SS), (0, 0, 0, 0))
    draw = ImageDraw.Draw(cell_ss)
    draw.text((org_x + SS, org_y + SS), ch, font=font_ss,
              fill=SHADOW_RGB + (255,), anchor="la")
    draw.text((org_x, org_y), ch, font=font_ss,
              fill=(255, 255, 255, 255), anchor="la")
    # Premultipliziert verkleinern (kein dunkler/heller Saum an den Raendern).
    alpha = cell_ss.split()[3]
    rgb = cell_ss.convert("RGB")
    alpha_rgb = Image.merge("RGB", (alpha, alpha, alpha))
    premult = ImageChops.multiply(rgb, alpha_rgb)
    premult16 = premult.resize((CELL, CELL), Image.LANCZOS)
    alpha16 = alpha.resize((CELL, CELL), Image.LANCZOS)
    out = Image.new("RGBA", (CELL, CELL), (0, 0, 0, 0))
    px_p, px_a, px_o = premult16.load(), alpha16.load(), out.load()
    for y in range(CELL):
        for x in range(CELL):
            a = px_a[x, y]
            if a:
                px_o[x, y] = (min(255, px_p[x, y][0] * 255 // a),
                              min(255, px_p[x, y][1] * 255 // a),
                              min(255, px_p[x, y][2] * 255 // a), a)
    ink_w = (ink_w_ss + SS - 1) // SS
    return out, ink_w


def build_atlas(font_path):
    font_ss = ImageFont.truetype(font_path, FONT_PX * SS)
    atlas = Image.new("RGBA", (ATLAS_W, ATLAS_H), (0, 0, 0, 0))
    adv = [0] * 128
    chars = [chr(c) for c in range(32, 128)] + EXTRAS
    max_ink = 0
    for idx, ch in enumerate(chars):
        cell_img, ink_w = render_cell(ch, font_ss)
        max_ink = max(max_ink, ink_w)
        cx, cy = (idx % COLS) * CELL, (idx // COLS) * CELL
        atlas.paste(cell_img, (cx, cy), cell_img)
        if ch == " " or ch == "\x7f":
            adv[idx] = SPACE_ADV
        else:
            adv[idx] = ink_w + 2        # Tinte + Schatten (1) + Abstand (1)
    return atlas, adv, max_ink


def quantize(atlas, pal):
    idx = bytearray(ATLAS_W * ATLAS_H)
    px = atlas.load()
    used = set()
    for y in range(ATLAS_H):
        for x in range(ATLAS_W):
            r, g, b, a = px[x, y]
            k = 0 if a == 0 else nearest(pal, r, g, b, a)
            idx[y * ATLAS_W + x] = k
            used.add(k)
    return bytes(idx), used


def write_header(pal, idx, adv, font_label=""):
    lines = []
    lines.append("// Erzeugt von tools/gen_ps2_font.py - nicht von Hand aendern.")
    if font_label:
        lines.append("// Schrift: %s (OFL, Gewicht 700 instanziiert)." % font_label)
    lines.append("// Proportionale PS2-Textschrift: Atlas 256x128, 16 Spalten x 8 Reihen,")
    lines.append("// Zellen 16x16. Zeile 0 oben (v=0), Index zeilenweise links nach rechts.")
    lines.append("// Zellen 0..95: ASCII 32..127 (Zelle = ASCII-32).")
    lines.append("// Zellen 96..103: Ä Ö Ü ä ö ü ß €. Zellen 104..127: leer (Alpha 0).")
    lines.append("// Glyphen: weiss (255) + 1-px-dunkler Schlagschatten, echtes Alpha.")
    lines.append("// Kompaktformat: kFontPal[64][4] (RGBA) + kFontIdx je Pixel = 32 KB.")
    lines.append("// Expandieren wie die CC0-Texte zu 256x128 PSMCT32 (64 Pages, 128 KB):")
    lines.append("//   c = kFontPal[kFontIdx[p]]; tex[p] = pack(c[0], c[1], c[2], c[3]);")
    lines.append("// Mit ABE=1 an den GS ausgeben; Weiss wird per Vertexfarbe getoent.")
    lines.append("// kFontAdv[g] = Laufweite in Pixeln (Tinte + Schatten + 1 Abstand).")
    lines.append("// VRAM: FB 560 + Z16 280 + 10xCC0 320 + SIGN 128 + WAND 512 + FONT 64")
    lines.append("//     = 1864/2048 Pages, Reserve 184 Pages.")
    lines.append("//")
    lines.append("// HUD-Spezifikation (640x448, Panels 65% dunkel = Alpha 166):")
    lines.append("//  TL (8,8,190x78, 1 px Akzentrand): 'Tag 0/6' + 6 Status-Pips")
    lines.append("//    (gruen erledigt, grau offen) + 'M 0/10'; Zeile 2")
    lines.append("//    'Ziel: Aufnahme (8m W)'; Zeile 3 'Papiere 0 . Betreuer 0 .")
    lines.append("//    B0 S0 A0 Q0' (im Spiel Punkt, da der Atlas kein Mittelpunkt-Zeichen hat).")
    lines.append("//  TR (457,8,175x54 Kapsel): '65 EUR' gruen gross + '+5';")
    lines.append("//    'Ruf 70' mit Balken, '11:30', 'W1 1:45'.")
    lines.append("//  Meldung (208,8,220x54, oben Mitte, ohne Ueberlappung zu TL/TR).")
    lines.append("//  Aktions-Pille (190,416,260x24, unten Mitte):")
    lines.append("//    '[X] Aufnahme starten . [R3] Kamera . [START] Menue'.")
    lines.append("//  Radar (544,352,88x88, unten rechts, 1-px-Rahmen).")
    lines.append("//  Bildmitte bleibt frei; Vorschau: /var/tmp/r4-ui/font_and_hud_preview.png.")
    lines.append("//")
    lines.append("// Textausgabe je Zeichen: g = ps2FontGlyphUtf8(p, &len); Zelle g mit")
    lines.append("// Oberkante an y, danach x += kFontAdv[g]; p += len (len>=1 bei g>=0).")
    lines.append("#ifndef FONT_EMBEDDED_H")
    lines.append("#define FONT_EMBEDDED_H")
    lines.append("")
    lines.append("static const int kFontCellW __attribute__((unused)) = 16;")
    lines.append("static const int kFontCellH __attribute__((unused)) = 16;")
    lines.append("static const unsigned char kFontPal[64][4] __attribute__((unused)) = {")
    for i in range(0, 64, 8):
        row = "".join("{%d,%d,%d,%d}," % pal[j] for j in range(i, i + 8))
        lines.append("    " + row)
    lines.append("};")
    lines.append("static const unsigned char kFontAdv[128] __attribute__((unused)) = {")
    for i in range(0, 128, 16):
        lines.append("    " + ",".join(str(v) for v in adv[i:i + 16]) + ",")
    lines.append("};")
    lines.append("static const unsigned char kFontIdx[32768] __attribute__((unused)) = {")
    for y in range(ATLAS_H):
        row = idx[y * ATLAS_W:(y + 1) * ATLAS_W]
        lines.append("    " + ",".join(str(v) for v in row) + ",")
    lines.append("};")
    lines.append("")
    lines.append("// Einzelbyte: ASCII 32..127 -> 0..95; Latin-1-Bytes der Sonderzeichen")
    lines.append("// (0xC4=Ä 0xD6=Ö 0xDC=Ü 0xE4=ä 0xF6=ö 0xFC=ü 0xDF=ß) -> 96..102.")
    lines.append("// 0xC3/0xE2 (UTF-8-Anfang) liefern -1: fuer UTF-8-Text unten nutzen.")
    lines.append("static inline int ps2FontGlyph(unsigned char c) {")
    lines.append("    if (c >= 32 && c <= 127) return (int)c - 32;")
    lines.append("    switch (c) {")
    lines.append("    case 0xC4: return 96;")
    lines.append("    case 0xD6: return 97;")
    lines.append("    case 0xDC: return 98;")
    lines.append("    case 0xE4: return 99;")
    lines.append("    case 0xF6: return 100;")
    lines.append("    case 0xFC: return 101;")
    lines.append("    case 0xDF: return 102;")
    lines.append("    default: return -1;")
    lines.append("    }")
    lines.append("}")
    lines.append("")
    lines.append("// UTF-8-Folge ab s: liefert Glyph-Index, *consumed = Byteanzahl.")
    lines.append("// 0xC3-Folgen: 0x84=Ä 0x96=Ö 0x9C=Ü 0xA4=ä 0xB6=ö 0xBC=ü 0x9F=ß;")
    lines.append("// 0xE2 0x82 0xAC = € (103). Unbekannt -> '?' (31), *consumed = 1.")
    lines.append("// Am Stringende (s[0]==0) liefert die Funktion -1 mit *consumed == 0.")
    lines.append("static inline int ps2FontGlyphUtf8(const unsigned char* s, int* consumed) {")
    lines.append("    unsigned char c0, c1;")
    lines.append("    *consumed = 0;")
    lines.append("    if (s == 0) return -1;")
    lines.append("    c0 = s[0];")
    lines.append("    if (c0 == 0) return -1;")
    lines.append("    if (c0 >= 32 && c0 <= 127) { *consumed = 1; return (int)c0 - 32; }")
    lines.append("    if (c0 == 0xC3) {")
    lines.append("        c1 = s[1];")
    lines.append("        if (c1 == 0) { *consumed = 1; return 31; }")
    lines.append("        *consumed = 2;")
    lines.append("        switch (c1) {")
    lines.append("        case 0x84: return 96;")
    lines.append("        case 0x96: return 97;")
    lines.append("        case 0x9C: return 98;")
    lines.append("        case 0xA4: return 99;")
    lines.append("        case 0xB6: return 100;")
    lines.append("        case 0xBC: return 101;")
    lines.append("        case 0x9F: return 102;")
    lines.append("        default: return 31;")
    lines.append("        }")
    lines.append("    }")
    lines.append("    if (c0 == 0xE2 && s[1] == 0x82 && s[2] == 0xAC) {")
    lines.append("        *consumed = 3;")
    lines.append("        return 103;")
    lines.append("    }")
    lines.append("    {")
    lines.append("        int g = ps2FontGlyph(c0);")
    lines.append("        *consumed = 1;")
    lines.append("        return g >= 0 ? g : 31;")
    lines.append("    }")
    lines.append("}")
    lines.append("")
    lines.append("#endif")
    text = "\n".join(lines) + "\n"
    HEADER_OUT.write_text(text, encoding="utf-8")
    return len(text.encode("utf-8"))


def expanded_atlas(pal, idx):
    img = Image.new("RGBA", (ATLAS_W, ATLAS_H), (0, 0, 0, 0))
    px = img.load()
    for y in range(ATLAS_H):
        for x in range(ATLAS_W):
            px[x, y] = pal[idx[y * ATLAS_W + x]]
    return img


def draw_atlas_text(img, atlas_exp, adv, xy, text):
    """Zeichnet Text aus dem expandierten Atlas (so wie spaeter im Spiel)."""
    x, y = xy
    for ch in text:
        if 32 <= ord(ch) <= 127:
            g = ord(ch) - 32
        else:
            g = 96 + EXTRAS.index(ch)
        cx, cy = (g % COLS) * CELL, (g // COLS) * CELL
        cell_img = atlas_exp.crop((cx, cy, cx + CELL, cy + CELL))
        img.alpha_composite(cell_img, (x, y))
        x += adv[g]
    return x


def panel(draw_img, box, radius, accent):
    x0, y0, x1, y1 = box
    draw_img.rounded_rectangle(box, radius=radius,
                               fill=(10, 14, 20, 166), outline=accent, width=1)


def write_preview(font_path, atlas_exp, adv):
    W, H = 640, 448
    img = Image.new("RGBA", (W, H), (18, 26, 38, 255))
    d = ImageDraw.Draw(img)
    for y in range(280):                    # Himmel-Verlauf
        t = y / 279.0
        d.line([(0, y), (W, y)],
               fill=(round(24 + 14 * t), round(36 + 16 * t),
                     round(52 + 18 * t), 255))
    d.rectangle([0, 280, W, H], fill=(38, 48, 36, 255))       # Boden
    d.rectangle([0, 372, W, 392], fill=(52, 56, 62, 255))     # Weg
    for bx, bw, bh in [(30, 90, 120), (150, 70, 90), (470, 80, 105),
                       (570, 60, 80)]:
        d.rectangle([bx, 280 - bh, bx + bw, 280], fill=(30, 38, 48, 255))
        for wy in range(280 - bh + 12, 268, 18):
            for wx in range(bx + 8, bx + bw - 8, 18):
                d.rectangle([wx, wy, wx + 7, wy + 9],
                            fill=(214, 178, 92, 255))
    small = ImageFont.truetype(font_path, 12)
    tiny = ImageFont.truetype(font_path, 11)
    money = ImageFont.truetype(font_path, 17)
    white = (240, 244, 248, 255)
    grey = (168, 180, 192, 255)
    accent = (96, 165, 190, 235)

    def text(xy, s, font, color=white):
        d.text((xy[0] + 1, xy[1] + 1), s, font=font, fill=(0, 0, 0, 220))
        d.text(xy, s, font=font, fill=color)

    # Oben links: kompakte Tageskarte 190x78.
    panel(d, [8, 8, 198, 86], 6, accent)
    text((16, 13), "Tag 0/6", small)
    for i in range(6):
        col = (60, 200, 110, 255) if i < 2 else (90, 100, 112, 255)
        px = 78 + i * 13
        d.ellipse([px, 16, px + 8, 24], fill=col,
                  outline=(220, 230, 238, 255), width=1)
    mw = d.textlength("M 0/10", font=small)
    text((190 - mw, 13), "M 0/10", small)
    text((16, 34), "Ziel: Aufnahme (8m W)", small)
    s3 = "Papiere 0 · Betreuer 0 · B0 S0 A0 Q0"
    f3 = tiny
    for _sz in (11, 10, 9, 8):
        _f = ImageFont.truetype(font_path, _sz)
        f3 = _f
        if d.textlength(s3, font=_f) <= 174:
            break
    text((16, 55), s3, f3, grey)
    # Oben rechts: Geld-/Zeit-Kapsel 175x54.
    panel(d, [457, 8, 632, 62], 27, (80, 95, 110, 235))
    text((472, 12), "65 EUR", money, (70, 220, 120, 255))
    gw = d.textlength("65 EUR", font=money)
    text((478 + gw, 18), "+5", small, (140, 240, 170, 255))
    text((472, 38), "Ruf 70", tiny, grey)
    d.rounded_rectangle([512, 42, 548, 49], radius=3,
                        fill=(50, 60, 70, 255))
    d.rounded_rectangle([512, 42, 537, 49], radius=3,
                        fill=(80, 200, 180, 255))
    text((552, 38), "11:30", tiny, grey)
    text((584, 38), "W1 1:45", tiny, grey)
    # Oben Mitte: schlanke Meldungskarte, ohne Ueberlappung.
    panel(d, [208, 8, 428, 62], 8, (230, 180, 70, 235))
    text((218, 12), "Beschwerde", small, (240, 196, 90, 255))
    text((218, 30), "Lärm im Flur nach 22 Uhr.", tiny, white)
    text((218, 44), "[X] Gelesen", tiny, grey)
    # Unten Mitte: Aktions-Pille 260x24.
    pill_s = "[X] Aufnahme starten · [R3] Kamera · [START] Menue"
    panel(d, [190, 416, 450, 440], 12, accent)
    fp = tiny
    for _sz in (11, 10, 9, 8):
        _f = ImageFont.truetype(font_path, _sz)
        fp = _f
        if d.textlength(pill_s, font=_f) <= 238:
            break
    pw = d.textlength(pill_s, font=fp)
    text(((640 - pw) / 2, 421), pill_s, fp)
    # Unten rechts: Radar 88x88.
    panel(d, [544, 352, 632, 440], 6, accent)
    cx, cy = 588, 396
    for r in (36, 24, 12):
        d.ellipse([cx - r, cy - r, cx + r, cy + r],
                  outline=(90, 120, 140, 255), width=1)
    d.line([(cx - 40, cy), (cx + 40, cy)], fill=(70, 92, 112, 255))
    d.line([(cx, cy - 40), (cx, cy + 40)], fill=(70, 92, 112, 255))
    d.line([(cx, cy), (cx + 26, cy - 26)], fill=(240, 244, 248, 255),
           width=2)
    for bx, by, col in [(cx + 18, cy - 10, (80, 220, 120, 255)),
                        (cx - 22, cy + 14, (80, 220, 120, 255)),
                        (cx - 8, cy - 28, (230, 80, 70, 255))]:
        d.ellipse([bx - 3, by - 3, bx + 3, by + 3], fill=col)
    d.polygon([(cx, cy - 5), (cx - 4, cy + 4), (cx + 4, cy + 4)],
              fill=(240, 244, 248, 255))
    text((cx - 3, cy - 40), "N", tiny, grey)
    text((8, 428), "Font 1864/2048 Pages", tiny,
         (120, 132, 144, 255))
    # Mitte (nur Vorschau): Atlas 1:1 auf Schachbrett + Atlas-Textproben.
    px0, py0 = 182, 104
    d.rounded_rectangle([px0, py0, px0 + 276, py0 + 168], radius=8,
                        fill=(12, 16, 22, 235), outline=accent, width=1)
    text((px0 + 10, py0 + 6), "FONT-ATLAS 256x128", small)
    text((px0 + 158, py0 + 6), "16x16 · Alpha", tiny, grey)
    chk = Image.new("RGBA", (256, 128), (58, 64, 72, 255))
    cd = ImageDraw.Draw(chk)
    for yy in range(0, 128, 16):
        for xx in range(0, 256, 16):
            if ((xx // 16) + (yy // 16)) % 2:
                cd.rectangle([xx, yy, xx + 15, yy + 15],
                             fill=(38, 44, 54, 255))
    img.alpha_composite(chk, (px0 + 10, py0 + 28))
    img.alpha_composite(atlas_exp, (px0 + 10, py0 + 28))
    d = ImageDraw.Draw(img)
    samples = ["Asylheim 0123456789", "ÄÖÜ äöü ß € 65 EUR",
               "[X] Start? Ja! (8m W)"]
    for i, s in enumerate(samples):
        w = sum(adv[(ord(c) - 32) if 32 <= ord(c) <= 127
                     else 96 + EXTRAS.index(c)] for c in s)
        draw_atlas_text(img, atlas_exp, adv,
                        ((640 - w) // 2, py0 + 174 + i * 18), s)
    PREVIEW_OUT.parent.mkdir(parents=True, exist_ok=True)
    img.convert("RGB").save(PREVIEW_OUT, "PNG")
    return PREVIEW_OUT.stat().st_size


def main():
    font_path = find_font()
    pal = build_palette()
    atlas, adv, max_ink = build_atlas(font_path)
    idx, used = quantize(atlas, pal)
    header_bytes = write_header(pal, idx, adv, Path(font_path).name)
    exp = expanded_atlas(pal, idx)
    preview_bytes = write_preview(font_path, exp, adv)
    print("Schrift: %s (Em %d px, 4x Supersampling)" % (font_path, FONT_PX))
    print("Atlas: 256x128, 104 Glyphen, max. Tintenbreite %d px" % max_ink)
    print("Laufweiten: min %d, max %d, Leerzeichen %d"
          % (min(v for v in adv[:104] if v), max(adv[:104]), adv[0]))
    print("Sonderzeichen ÄÖÜ äöü ß€ Laufweiten: %s"
          % [adv[i] for i in range(96, 104)])
    print("Palette genutzt: %d/64 Farben" % len(used))
    print("Header: %s (%d Bytes, Index 32768 B + Palette 256 B + Adv 128 B)"
          % (HEADER_OUT, header_bytes))
    print("Vorschau: %s (%d Bytes, 640x448)" % (PREVIEW_OUT, preview_bytes))
    print("VRAM: 560+280+320+128+512+64 = 1864/2048 Pages (Reserve 184)")


if __name__ == "__main__":
    main()
