#!/usr/bin/env python3
# 535b W5.1: Graffiti-Textur v2 (128x64, Palette mit transparentem
# Index 0, Alpha 0; Upload im Spiel als PSM32-Expand, 16 GS-Seiten).
# Echter Sprueh-Look: unregelmaessige schraege
# Buchstaben, dicke dunkle Outline, Doppelpass (Overspray-Schatten),
# Tropfnasen, Tags/Krakel, blaues Auge + Geige als Symbole.
# Erzeugt feat_535_graffiti.h im Worktree + Vorschau-PNG (auf Putz).
# Aufruf: python -X utf8 gen_graffiti535.py
import math
import os
import random

from PIL import Image, ImageChops, ImageDraw, ImageFilter, ImageFont

W, H = 128, 64
SS = 4
SW, SH = W * SS, H * SS
PLASTER = (208, 196, 176)
FLIP_H = False
FONT_PATH = r"C:\Windows\Fonts\arialbd.ttf"
rng = random.Random(53511)
_FONTCACHE = {}


def font(size):
    size = int(size)
    if size not in _FONTCACHE:
        _FONTCACHE[size] = ImageFont.truetype(FONT_PATH, size * SS)
    return _FONTCACHE[size]


def paste_guarded(img, tile, px, py):
    """535d: Dunkle Outline-/Schattenpixel duerfen das helle Fill des
    vorherigen Buchstabens nicht uebermalen. Sonst frisst die Outline des
    Folgezeichens Stiel (l, i) und Unterlaenge (g) weg -> "B'aues Auce"."""
    x0 = max(0, px)
    y0 = max(0, py)
    x1 = min(img.width, px + tile.width)
    y1 = min(img.height, py + tile.height)
    if x1 <= x0 or y1 <= y0:
        return
    sub = tile.crop((x0 - px, y0 - py, x1 - px, y1 - py))
    dest = img.crop((x0, y0, x1, y1))
    dl = dest.convert("L").point(lambda v: 255 if v > 90 else 0)
    tl = sub.convert("L").point(lambda v: 255 if v < 90 else 0)
    block = ImageChops.multiply(dl, tl)
    keep = block.point(lambda v: 255 - v)
    mask = ImageChops.multiply(sub.split()[3], keep)
    img.paste(sub, (x0, y0), mask)


def draw_tracked(img, x, y, text, size, fill, tracking=-0.08):
    """Buchstabe fuer Buchstabe: Groessen-/Winkel-/Lage-Jitter,
    Schatten-Doppelpass (Spruehnebel) + Hauptpass mit Outline."""
    d0 = ImageDraw.Draw(Image.new("RGBA", (8, 8)))
    cx = x * SS
    cy = y * SS
    for ch in text:
        upper = ch.isupper()  # 535c A1: Grossbuchstaben ohne Jitter/Doppelpass, duennere Outline (B lesbar)
        fs = size if upper else size + rng.choice([-1, 0, 0, 1])
        fnt = font(fs)
        w = d0.textlength(ch, font=fnt)
        jy = 0.0 if upper else rng.uniform(-1.6, 1.6) * SS
        jx = 0.0 if upper else rng.uniform(-0.8, 0.8) * SS
        ja = 0.0 if upper else rng.uniform(-0.10, 0.10)
        ol = int(1.3 * SS) if upper else int(2.2 * SS)
        pad = int((fs * 0.55) * SS) + 4 * SS
        th = int(fs * 2.3 * SS)  # 535d: mehr Raum unten (Unterlaenge g unter Rotation)
        tile = Image.new("RGBA", (int(w + 2 * pad), th), (0, 0, 0, 0))
        td = ImageDraw.Draw(tile)
        if not upper:
            # Schattenpass: versetzt, halbtransparent (Spruehnebel)
            td.text((pad + 1.3 * SS, pad // 2 + 1.3 * SS), ch, font=fnt,
                    fill=fill[:3] + (110,), stroke_width=ol,
                    stroke_fill=(20, 16, 14, 110))
        td.text((pad, pad // 2), ch, font=fnt, fill=fill,
                stroke_width=ol, stroke_fill=(18, 13, 11, 255))
        if abs(ja) > 0.004:
            tile = tile.rotate(math.degrees(ja), resample=Image.BICUBIC, expand=False)
        paste_guarded(img, tile, int(cx + jx - pad), int(cy + jy - pad // 2))  # 535d Guard-Paste
        cx += w * (1.0 + tracking)
    return cx / SS


def spray_haze(img, n, colors):
    """Spruehpunkte nur in Buchstabennähe (maskiert)."""
    small = img.resize((W, H), Image.LANCZOS)
    mask = small.split()[3].filter(ImageFilter.MaxFilter(11))
    mp = mask.load()
    px = img.load()
    placed = 0
    tries = 0
    while placed < n and tries < n * 30:
        tries += 1
        x = rng.uniform(0, W - 1)
        y = rng.uniform(0, H - 1)
        if mp[int(x), int(y)] < 25:
            continue
        c = rng.choice(colors)
        a = int(rng.uniform(80, 165))
        r = rng.uniform(0.6, 1.5) * SS * 0.5
        for yy in range(int(y * SS - r), int(y * SS + r) + 1):
            for xx in range(int(x * SS - r), int(x * SS + r) + 1):
                if 0 <= xx < SW and 0 <= yy < SH:
                    if (xx - x * SS) ** 2 + (yy - y * SS) ** 2 <= r * r:
                        old = px[xx, yy]
                        inv = 255 - a
                        px[xx, yy] = tuple((c[i] * a + old[i] * inv) // 255 for i in range(3)) + (max(old[3], a),)
        placed += 1


def drip(draw, x, y, length, color):
    for i in range(int(length * SS)):
        a = max(60, 240 - int(190 * i / max(1, length * SS)))
        wdt = max(1, int(1.5 * SS * (1.0 - i / max(1, length * SS))))
        draw.line([(x * SS, (y + i / SS) * SS), (x * SS, (y + i / SS) * SS)],
                  fill=color + (a,), width=wdt)


def draw_eye(draw, cx, cy):
    w, h = 13 * SS, 7 * SS
    draw.ellipse([cx - w * 1.0, cy + h * 0.15, cx + w * 0.45, cy + h * 1.7],
                 fill=(88, 70, 175, 150))
    draw.ellipse([cx - w * 0.6, cy + h * 0.5, cx + w * 0.8, cy + h * 1.5],
                 fill=(55, 62, 160, 140))
    pts = []
    for i in range(25):
        t = i / 24.0
        pts.append((cx - w + 2 * w * t, cy - h * math.sin(math.pi * t) * 0.95))
    for i in range(24, -1, -1):
        t = i / 24.0
        pts.append((cx - w + 2 * w * t, cy + h * math.sin(math.pi * t) * 0.95))
    draw.polygon(pts, fill=(245, 244, 238, 255), outline=(12, 10, 9, 255), width=max(2, SS))
    r = 4.0 * SS
    draw.ellipse([cx - r, cy - r, cx + r, cy + r], fill=(28, 88, 205, 255),
                 outline=(10, 8, 8, 255), width=max(2, SS))
    r2 = 2.0 * SS
    draw.ellipse([cx - r2, cy - r2, cx + r2, cy + r2], fill=(8, 6, 6, 255))
    draw.ellipse([cx - r2 - 1, cy - r2 - 1, cx - r2 + SS, cy - r2 + SS], fill=(255, 255, 255, 255))
    draw.arc([cx - w * 0.85, cy - h * 2.0, cx + w * 0.85, cy - h * 0.4],
             start=195, end=345, fill=(12, 10, 9, 255), width=max(2, SS + 1))


def draw_violin(draw, cx, cy):
    brown = (176, 102, 46, 255)
    dark = (24, 16, 11, 255)
    draw.ellipse([cx - 6.5 * SS, cy - 1 * SS, cx + 6.5 * SS, cy + 12 * SS], fill=brown, outline=dark, width=max(2, SS))
    draw.ellipse([cx - 5.0 * SS, cy - 9 * SS, cx + 5.0 * SS, cy + 2 * SS], fill=brown, outline=dark, width=max(2, SS))
    draw.line([(cx - 6.2 * SS, cy + 0.5 * SS), (cx - 4.0 * SS, cy + 1.2 * SS)], fill=dark, width=max(2, SS))
    draw.line([(cx + 6.2 * SS, cy + 0.5 * SS), (cx + 4.0 * SS, cy + 1.2 * SS)], fill=dark, width=max(2, SS))
    draw.line([(cx, cy + 2.5 * SS), (cx, cy + 7 * SS)], fill=dark, width=max(2, SS))
    draw.line([(cx + 2.5 * SS, cy - 7.5 * SS), (cx + 10.5 * SS, cy - 14 * SS)], fill=(128, 70, 32, 255), width=int(2.4 * SS))
    draw.ellipse([cx + 9.5 * SS, cy - 15.5 * SS, cx + 12.5 * SS, cy - 12 * SS], fill=(96, 52, 24, 255), outline=dark, width=max(1, SS // 2))
    draw.line([(cx - 8 * SS, cy - 5 * SS), (cx + 7 * SS, cy + 10 * SS)], fill=(232, 222, 192, 255), width=max(2, SS))


def scribble(draw, x0, y0, x1, y1, color, width=1.1):
    pts = []
    x, y = x0 * SS, y0 * SS
    steps = 26
    for i in range(steps + 1):
        t = i / steps
        pts.append((x0 * SS + (x1 - x0) * SS * t + rng.uniform(-2.4, 2.4) * SS * 0.4,
                    y0 * SS + (y1 - y0) * SS * t + rng.uniform(-1.8, 1.8) * SS * 0.4 +
                    math.sin(t * 9.0) * 1.6 * SS))
    draw.line(pts, fill=color, width=max(1, int(width * SS)), joint="curve")


def build():
    img = Image.new("RGBA", (SW, SH), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    cyan = (70, 175, 255, 255)
    magenta = (248, 80, 155, 255)
    black = (20, 15, 12, 235)

    # Zeile 1 + 2 cyan, Zeile 3 magenta (Satz aus 3 Zeilen)
    draw_tracked(img, 3, 4, "Blaues Auge +", 13, cyan, tracking=-0.09)
    draw_tracked(img, 3, 21, "Arschgeige =", 13, cyan, tracking=-0.09)
    d.line([(4 * SS, 36.5 * SS), (56 * SS, 35.4 * SS)], fill=cyan, width=2 * SS)
    draw_tracked(img, 3, 39, "Blaues Arschgeige", 14, magenta, tracking=-0.13)
    d.line([(4 * SS, 55.5 * SS), (72 * SS, 54.2 * SS)], fill=magenta, width=2 * SS)

    # Symbole rechts: Auge oben, Geige darunter
    draw_eye(d, 113 * SS, 11 * SS)
    draw_violin(d, 112 * SS, 30 * SS)

    # Tags/Krakel: Signatur-Wisch links unten, Kleintag rechts unten, Stern
    scribble(d, 4, 60, 34, 58, black)
    scribble(d, 5, 57, 26, 61, (70, 175, 255, 235))
    tagimg = Image.new("RGBA", (44 * SS, 14 * SS), (0, 0, 0, 0))
    td = ImageDraw.Draw(tagimg)
    td.text((2 * SS, 1 * SS), "AZZ!", font=font(8), fill=magenta,
            stroke_width=int(1.2 * SS), stroke_fill=(18, 13, 11, 255))
    tagimg = tagimg.rotate(-14, resample=Image.BICUBIC, expand=True)
    img.paste(tagimg, (88 * SS, 50 * SS), tagimg)
    for (sx, sy) in [(64, 8), (98, 36)]:
        r = 2.4 * SS
        d.line([(sx * SS - r, sy * SS), (sx * SS + r, sy * SS)], fill=(242, 198, 60, 255), width=SS)
        d.line([(sx * SS, sy * SS - r), (sx * SS, sy * SS + r)], fill=(242, 198, 60, 255), width=SS)
        d.line([(sx * SS - r * 0.7, sy * SS - r * 0.7), (sx * SS + r * 0.7, sy * SS + r * 0.7)], fill=(242, 198, 60, 255), width=SS)
    # Pfeil zum Auge
    d.line([(96 * SS, 13 * SS), (103 * SS, 12 * SS)], fill=black, width=SS)
    d.line([(103 * SS, 12 * SS), (100 * SS, 10 * SS)], fill=black, width=SS)
    d.line([(103 * SS, 12 * SS), (100 * SS, 14 * SS)], fill=black, width=SS)

    # Tropfnasen unter den Buchstaben
    drip(d, 12, 18, 6, cyan[:3])
    drip(d, 34, 18, 4, cyan[:3])
    drip(d, 20, 35, 5, cyan[:3])
    drip(d, 52, 35, 7, cyan[:3])
    drip(d, 16, 53, 6, magenta[:3])
    drip(d, 46, 53, 4, magenta[:3])
    drip(d, 80, 53, 5, magenta[:3])

    # Spruehnebel nur um die Buchstaben
    spray_haze(img, 260, [cyan[:3], magenta[:3], (32, 27, 24)])

    small = img.resize((W, H), Image.LANCZOS)
    if FLIP_H:
        small = small.transpose(Image.FLIP_LEFT_RIGHT)
    return small


def to_palette(img):
    px = img.load()
    rgb = Image.new("RGB", (W, H), PLASTER)
    rp = rgb.load()
    opaque = []
    for y in range(H):
        for x in range(W):
            r, g, b, a = px[x, y]
            if a < 110:
                continue
            n = rng.randint(-6, 6)
            rp[x, y] = (max(0, min(255, r + n)), max(0, min(255, g + n)), max(0, min(255, b + n)))
            opaque.append((x, y))
    q = rgb.quantize(colors=250, method=Image.MEDIANCUT)
    pal = q.getpalette() + [0] * (768 - len(q.getpalette()))
    qp = q.load()
    idx = bytearray(W * H)
    for (x, y) in opaque:
        idx[y * W + x] = qp[x, y] + 1  # Eintrag 0 bleibt transparent
    used = max(idx) + 1 if idx else 1
    pal_rgba = bytearray()
    pal_rgba += bytes([PLASTER[0], PLASTER[1], PLASTER[2], 0])  # Index 0: Alpha 0 (Alpha-Test)
    for i in range(1, 256):
        pal_rgba += bytes([pal[(i - 1) * 3], pal[(i - 1) * 3 + 1], pal[(i - 1) * 3 + 2], 255])
    return bytes(pal_rgba), bytes(idx), used


def write_header(path, pal, idx):
    lines = []
    lines.append("// 535b W5.1 Graffiti-Textur 128x64, Upload als PSM32-Expand (gen_graffiti535.py).")
    lines.append("// Eintrag 0: Alpha 0 (Transparent, Bucket-Alpha-Test), sonst opak.")
    lines.append("static const unsigned char kGraffiti535Pal[256 * 4] = {")
    for i in range(0, 256 * 4, 16):
        lines.append("    " + ",".join(str(v) for v in pal[i:i + 16]) + ",")
    lines.append("};")
    lines.append("static const unsigned char kGraffiti535Idx[128 * 64] = {")
    for y in range(H):
        row = idx[y * W:(y + 1) * W]
        lines.append("    " + ",".join(str(v) for v in row) + ",")
    lines.append("};")
    data = "\r\n".join(lines) + "\r\n"
    with open(path, "wb") as f:
        f.write(data.encode("ascii"))


def main():
    here = os.path.dirname(os.path.abspath(__file__))
    img = build()
    pal, idx, used = to_palette(img)
    out_h = os.path.join(here, "feat_535_graffiti.h")
    write_header(out_h, pal, idx)
    prev = Image.new("RGBA", (W, H), PLASTER + (255,))
    prev = Image.alpha_composite(prev, img).resize((W * 4, H * 4), Image.NEAREST)
    tmp = os.environ.get("TEMP", here)
    prev_path = os.path.join(tmp, "asylheim-patches", "535-graffiti-pass", "graffiti_vorschau.png")
    os.makedirs(os.path.dirname(prev_path), exist_ok=True)
    prev.save(prev_path)
    print("header:", out_h)
    print("preview:", prev_path)
    print("palette entries used (inkl. transparent):", used)


if __name__ == "__main__":
    main()
