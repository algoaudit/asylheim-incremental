#!/usr/bin/env python3
# 535 W5.1: Graffiti-Textur (128x64, PSM8-Palette) fuer
# "Blaues Auge + Arschgeige = Blaues Arschgeige".
# Erzeugt feat_535_graffiti.h (Paletten- und Index-Arrays) im
# Worktree-Wurzelverzeichnis sowie eine Vorschau-PNG.
# Aufruf: python -X utf8 gen_graffiti535.py
import math
import os
import random
import sys

from PIL import Image, ImageDraw, ImageFont

W, H = 128, 64
SS = 4  # Supersampling-Faktor
SW, SH = W * SS, H * SS
PLASTER = (208, 196, 176)
FLIP_H = False  # Emulator-Beleg 535-ship7: Text war gespiegelt, daher ohne Flip

FONT_PATH = r"C:\Windows\Fonts\arialbd.ttf"
rng = random.Random(535)


def font(size):
    return ImageFont.truetype(FONT_PATH, int(size * SS))


def draw_tracked(img, x, y, text, fnt, fill, stroke=0, stroke_fill=(20, 16, 14, 255),
                 tracking=-0.06, jitter=0.0):
    """Text Buchstabe fuer Buchstabe mit Krakel-Jitter auf img pasten."""
    d0 = ImageDraw.Draw(Image.new("RGBA", (8, 8)))
    cx = x
    pad = int(max(3, stroke + 1) * SS) + 2 * SS
    th = int(fnt.size * 1.9)
    for ch in text:
        w = d0.textlength(ch, font=fnt)
        jy = rng.uniform(-jitter, jitter) if jitter else 0.0
        ja = rng.uniform(-0.05, 0.05) if jitter else 0.0
        tile = Image.new("RGBA", (int(w + 2 * pad), th), (0, 0, 0, 0))
        td = ImageDraw.Draw(tile)
        td.text((pad, pad // 2), ch, font=fnt, fill=fill,
                stroke_width=int(stroke * SS), stroke_fill=stroke_fill)
        if abs(ja) > 0.001:
            tile = tile.rotate(math.degrees(ja), resample=Image.BICUBIC, expand=False)
        img.paste(tile, (int(cx - pad), int(y + jy - pad // 2)), tile)
        cx += w * (1.0 + tracking)
    return cx


def spray_dots(img, n, bbox, colors):
    px = img.load()
    x0, y0, x1, y1 = bbox
    for _ in range(n):
        x = rng.uniform(x0, x1) * SS
        y = rng.uniform(y0, y1) * SS
        r = rng.uniform(0.7, 1.8) * SS * 0.5
        c = rng.choice(colors)
        a = int(rng.uniform(35, 150))
        col = (c[0], c[1], c[2], a)
        for yy in range(int(y - r), int(y + r) + 1):
            for xx in range(int(x - r), int(x + r) + 1):
                if 0 <= xx < SW and 0 <= yy < SH:
                    if (xx - x) ** 2 + (yy - y) ** 2 <= r * r:
                        old = px[xx, yy]
                        inv = 255 - a
                        px[xx, yy] = tuple((col[i] * a + old[i] * inv) // 255 for i in range(3)) + (max(old[3], a),)


def drip(draw, x, y, length, color):
    for i in range(int(length * SS)):
        a = max(30, 230 - int(200 * i / (length * SS)))
        wdt = max(1, int(1.6 * SS * (1.0 - i / (length * SS))))
        draw.line([(x * SS, (y + i / SS) * SS), (x * SS, (y + i / SS) * SS)],
                  fill=color + (a,), width=wdt)


def draw_eye(draw, cx, cy):
    # Blaues (geschlagenes) Auge: weisses Mandel-Auge, blaue Iris.
    w, h = 11 * SS, 6 * SS
    # Bruise (blau-violetter Fleck unter dem Auge)
    draw.ellipse([cx - w * 0.95, cy + h * 0.1, cx + w * 0.35, cy + h * 1.5],
                 fill=(88, 70, 170, 120))
    draw.ellipse([cx - w * 0.55, cy + h * 0.45, cx + w * 0.75, cy + h * 1.35],
                 fill=(60, 60, 150, 110))
    pts = []
    for i in range(25):
        t = i / 24.0
        ang = math.pi * t
        pts.append((cx - w + 2 * w * t, cy - h * math.sin(ang) * 0.9))
    for i in range(24, -1, -1):
        t = i / 24.0
        ang = math.pi * t
        pts.append((cx - w + 2 * w * t, cy + h * math.sin(ang) * 0.9))
    draw.polygon(pts, fill=(245, 244, 238, 255), outline=(15, 12, 10, 255), width=max(2, SS))
    r = 3.4 * SS
    draw.ellipse([cx - r, cy - r, cx + r, cy + r], fill=(30, 90, 200, 255),
                 outline=(12, 10, 10, 255), width=max(2, SS))
    r2 = 1.7 * SS
    draw.ellipse([cx - r2, cy - r2, cx + r2, cy + r2], fill=(10, 8, 8, 255))
    draw.ellipse([cx - r2 - 1, cy - r2 - 1, cx - r2 + SS, cy - r2 + SS], fill=(255, 255, 255, 255))
    # Braue
    draw.arc([cx - w * 0.8, cy - h * 1.9, cx + w * 0.8, cy - h * 0.4],
             start=200, end=340, fill=(15, 12, 10, 255), width=max(2, SS + 1))


def draw_violin(draw, cx, cy):
    # Kleine Geige: Korpus (zwei Boegen), Hals diagonal, Bogen-Strich.
    brown = (168, 98, 44, 255)
    dark = (26, 18, 12, 255)
    # Korpus unten gross, oben kleiner
    draw.ellipse([cx - 5.5 * SS, cy - 1 * SS, cx + 5.5 * SS, cy + 10 * SS], fill=brown, outline=dark, width=max(2, SS))
    draw.ellipse([cx - 4.2 * SS, cy - 7.5 * SS, cx + 4.2 * SS, cy + 1.5 * SS], fill=brown, outline=dark, width=max(2, SS))
    # Taille dunkel nachzeichnen
    draw.line([(cx - 5.2 * SS, cy + 0.5 * SS), (cx - 3.4 * SS, cy + 1.0 * SS)], fill=dark, width=max(2, SS))
    draw.line([(cx + 5.2 * SS, cy + 0.5 * SS), (cx + 3.4 * SS, cy + 1.0 * SS)], fill=dark, width=max(2, SS))
    # Steg + Loch dunkel
    draw.line([(cx, cy + 2 * SS), (cx, cy + 6 * SS)], fill=dark, width=max(2, SS))
    # Hals + Schnecke diagonal nach oben rechts
    draw.line([(cx + 2 * SS, cy - 6 * SS), (cx + 9 * SS, cy - 12 * SS)], fill=(120, 66, 30, 255), width=int(2.2 * SS))
    draw.ellipse([cx + 8 * SS, cy - 13.5 * SS, cx + 11 * SS, cy - 10.5 * SS], fill=(90, 48, 22, 255), outline=dark, width=max(1, SS // 2))
    # Bogen: heller Strich quer ueber den Korpus
    draw.line([(cx - 7 * SS, cy - 4 * SS), (cx + 6 * SS, cy + 9 * SS)], fill=(230, 220, 190, 255), width=max(2, SS))


def build():
    img = Image.new("RGBA", (SW, SH), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    cyan = (64, 168, 255, 255)
    magenta = (244, 76, 152, 255)
    black = (18, 14, 12, 255)

    # Zeile 1: Blaues Auge +   (Auge rechts daneben auf Zeile 2)
    draw_tracked(img, 3 * SS, 5 * SS, "Blaues Auge +", font(14), cyan,
                 stroke=1.6, tracking=-0.10, jitter=1.2 * SS)
    # Zeile 2: Arschgeige =    (Geige rechts daneben auf Zeile 1/2)
    draw_tracked(img, 3 * SS, 23 * SS, "Arschgeige =", font(14), cyan,
                 stroke=1.6, tracking=-0.10, jitter=1.2 * SS)
    # Unterstrich-Wisch unter "Arschgeige"
    d.line([(4 * SS, 39.5 * SS), (58 * SS, 38.2 * SS)], fill=cyan, width=2 * SS)
    # Zeile 3: Blaues Arschgeige (fett, gross)
    draw_tracked(img, 3 * SS, 42 * SS, "Blaues Arschgeige", font(15), magenta,
                 stroke=2.0, tracking=-0.14, jitter=1.4 * SS)

    # Symbole rechts
    draw_violin(d, 112 * SS, 16 * SS)
    draw_eye(d, 113 * SS, 33 * SS)

    # Kleiner Tag + Sternchen links unten / oben
    d.line([(3 * SS, 61.5 * SS), (20 * SS, 60.8 * SS), (30 * SS, 61.8 * SS)],
           fill=(18, 14, 12, 220), width=SS)
    for (sx, sy) in [(87, 7), (93, 41)]:
        r = 2.2 * SS
        d.line([(sx * SS - r, sy * SS), (sx * SS + r, sy * SS)], fill=(240, 200, 60, 255), width=SS)
        d.line([(sx * SS, sy * SS - r), (sx * SS, sy * SS + r)], fill=(240, 200, 60, 255), width=SS)

    # Tropfnasen unter Zeilen
    drip(d, 12, 20, 5, cyan[:3])
    drip(d, 30, 38, 6, cyan[:3])
    drip(d, 48, 38, 4, cyan[:3])
    drip(d, 20, 58, 5, magenta[:3])
    drip(d, 66, 58, 6, magenta[:3])
    drip(d, 96, 58, 4, magenta[:3])

    # Overspray
    spray_dots(img, 700, (0, 2, 128, 62), [cyan[:3], magenta[:3], (30, 26, 24)])

    small = img.resize((W, H), Image.LANCZOS)
    if FLIP_H:
        small = small.transpose(Image.FLIP_LEFT_RIGHT)
    return small


def to_palette(img):
    px = img.load()
    # Alpha-Baender: <60 transparent, 60..190 Saum gegen Putzfarbe geblendet.
    rgb = Image.new("RGB", (W, H), PLASTER)
    rp = rgb.load()
    opaque = []
    for y in range(H):
        for x in range(W):
            r, g, b, a = px[x, y]
            if a < 60:
                continue
            if a < 190:
                f = (190 - a) / 130.0 * 0.72
                r = int(r * (1 - f) + PLASTER[0] * f)
                g = int(g * (1 - f) + PLASTER[1] * f)
                b = int(b * (1 - f) + PLASTER[2] * f)
            n = rng.randint(-7, 7)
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
    pal_rgba += bytes([PLASTER[0], PLASTER[1], PLASTER[2], 255])  # opak: kein Alpha-Test mehr (s. Bericht)
    for i in range(1, 256):
        pal_rgba += bytes([pal[(i - 1) * 3], pal[(i - 1) * 3 + 1], pal[(i - 1) * 3 + 2], 255])
    return bytes(pal_rgba), bytes(idx), used


def write_header(path, pal, idx):
    lines = []
    lines.append("// 535 W5.1 Graffiti-Textur 128x64 PSM8 (gen_graffiti535.py).")
    lines.append("// Eintrag 0: transparent (Alpha-Test), RGB = Putzton als Fallback.")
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
    # Vorschau: auf Putzgrund komponiert, 4x
    prev = Image.new("RGBA", (W, H), PLASTER + (255,))
    flat = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    fp = flat.load()
    src = img.load()
    for y in range(H):
        for x in range(W):
            fp[x, y] = src[x, y]
    prev = Image.alpha_composite(prev, flat).resize((W * 4, H * 4), Image.NEAREST)
    tmp = os.environ.get("TEMP", here)
    prev_path = os.path.join(tmp, "asylheim-patches", "535-graffiti-pass", "graffiti_vorschau.png")
    os.makedirs(os.path.dirname(prev_path), exist_ok=True)
    prev.save(prev_path)
    print("header:", out_h)
    print("preview:", prev_path)
    print("palette entries used (inkl. transparent):", used)
    print("index bytes:", len(idx), "pages PSM8:", (W * H + 2047) // 2048, "+ 1 CLUT =", (W * H + 2047) // 2048 + 1)


if __name__ == "__main__":
    main()
