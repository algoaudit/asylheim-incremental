#!/usr/bin/env python3
"""Wandbild-Textur (armenischer Spruch) erzeugen: PNG + eingebettete Worte.

Bild: 1024x256, Putzgrund passend zur Baumarkt-Wand, Spruch als dunkler
Spray mit Zufalls-Jitter, Sprenkeln und Tropfen (fester Samen, daher
bei jedem Lauf gleich). Schrift: DejaVu Sans Bold (vorhanden auf dem
Host, deckt Armenisch ab). Schreibt textures/wandbild_armenisch.png
und wandbild_embedded.h (PSMCT32-Worte, R im niedrigsten Byte).

Aufruf: python3 tools/gen_wandbild.py [poc-ps2-ordner]
"""
import random
import sys
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

SATZ = ("Ապամոնտաժումից հետո տարածքը կբարեկարգվի՝ ձևավորելով "
        "ավելի կոկիկ և հարմարավետ միջավայր։")
ZEILEN = ["Ապամոնտաժումից հետո տարածքը",
          "կբարեկարգվի՝ ձևավորելով ավելի",
          "կոկիկ և հարմարավետ միջավայր։"]
W, H = 1024, 256

def main() -> None:
    here = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(__file__).resolve().parent.parent
    assert " ".join(ZEILEN) == SATZ, "Zeilen ergeben nicht den Satz"
    rng = random.Random(20261214)
    img = Image.new("RGB", (W, H), (196, 188, 168))
    px = img.load()
    for yy in range(H):
        for xx in range(W):
            n = rng.randint(-13, 13)
            px[xx, yy] = (196 + n, 188 + n, 168 + n - 4)
    d = ImageDraw.Draw(img, "RGBA")
    for yy in (64, 128, 192):
        d.line([(0, yy), (W, yy)], fill=(172, 162, 140, 80), width=2)
    for _ in range(22):
        x, y = rng.randrange(W), rng.randrange(H)
        r = rng.randrange(8, 40)
        d.ellipse([x - r, y - r // 2, x + r, y + r // 2], fill=(152, 140, 114, 26))
    font = ImageFont.truetype("/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf", 38)
    y = 22
    for ln in ZEILEN:
        w = d.textlength(ln, font=font)
        x = (W - w) / 2
        for dx, dy in ((-2, 0), (2, 0), (0, -2), (0, 2)):
            d.text((x + dx, y + dy), ln, font=font, fill=(35, 45, 94, 55))
        cx = x
        for ch in ln:
            cw = d.textlength(ch, font=font)
            jy = rng.randint(-2, 2)
            d.text((cx, y + jy), ch, font=font, fill=(26, 36, 86, 238))
            for _ in range(3):
                sx = cx + rng.uniform(0, max(cw, 1))
                sy = y + jy + rng.uniform(-3, 32)
                d.ellipse([sx, sy, sx + 2, sy + 2], fill=(26, 36, 86, 110))
            cx += cw
        y += 74
    for _ in range(6):
        x = rng.randrange(50, W - 50)
        y0 = rng.choice([92, 158, 224])
        ln_ = rng.randrange(10, 30)
        d.line([(x, y0), (x, y0 + ln_)], fill=(26, 36, 86, 140), width=3)
    (here / "textures").mkdir(exist_ok=True)
    img.save(here / "textures" / "wandbild_armenisch.png")
    words = []
    for yy in range(H):
        for xx in range(W):
            r, g, b = px[xx, yy]
            words.append(r | (g << 8) | (b << 16) | (0xFF << 24))
    out = ["// Erzeugt von tools/gen_wandbild.py - nicht von Hand aendern.",
           "// Wandbild 1024x256 PSMCT32-Worte (R unten, A oben), Zeile 0 = Bildoberkante.",
           "static const unsigned int kWandbildPx[%d] = {" % len(words)]
    for i in range(0, len(words), 8):
        out.append(",".join("0x%08xu" % w for w in words[i:i + 8]) + ",")
    out.append("};")
    (here / "wandbild_embedded.h").write_text("\n".join(out) + "\n", encoding="utf-8")
    print("wandbild png+header erzeugt:", W, "x", H, "worte", len(words))

if __name__ == "__main__":
    main()
