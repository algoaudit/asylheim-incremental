# -*- coding: utf-8 -*-
"""579 HD-Bau: Bestand (570+576) + f859 (574b) + Acker-Neubau (farm_soil)
+ Schilder/Figuren/Plaque (Rotext-Redraw bzw. 4x-Lanczos-Schaerfung).
Ziel: hdliefer579/SLES-99999/replacements/*.png, <=35 MB gesamt."""
import pathlib, shutil
import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

ARB = pathlib.Path(r"C:\Users\arnje\AppData\Local\Temp\asylheim-patches\579-boden-strassen-hd")
DUMP = ARB / "dump579"
QUELLEN = pathlib.Path(r"G:\Arnold\VS-Code\Asylheim-PS2\assets_quellen\579")
REPL = ARB / "hdliefer579" / "SLES-99999" / "replacements"
REPL.mkdir(parents=True, exist_ok=True)
FONT_B = r"C:\Windows\Fonts\arialbd.ttf"
FONT_BI = r"C:\Windows\Fonts\arialbi.ttf"
FONT_R = r"C:\Windows\Fonts\arial.ttf"

def kopiere(src, name):
    shutil.copyfile(src, REPL / name); print("KOPIE", name)

def upscale(srcname, outname, factor):
    im = Image.open(DUMP / srcname).convert("RGB")
    w, h = im.size
    im2 = im.resize((w * factor, h * factor), Image.LANCZOS)
    im2 = im2.filter(ImageFilter.UnsharpMask(radius=2, percent=65, threshold=2))
    im2.save(REPL / outname, optimize=True)
    print("UPSCALE", outname, im2.size)

def bbox_of(arr, pred):
    ys, xs = np.where(pred)
    return int(xs.min()), int(ys.min()), int(xs.max()), int(ys.max())

def text_fit(draw, text, fontpath, maxw, start=200):
    size = start
    while size > 8:
        f = ImageFont.truetype(fontpath, size)
        if draw.textlength(text, font=f) <= maxw:
            return f
        size -= 4
    return ImageFont.truetype(fontpath, size)

# ---------- 1) Bestand 570 (14) + 576 (1) ----------
s570 = pathlib.Path(r"C:\Users\arnje\AppData\Local\Temp\asylheim-patches\570-hd-texturen\liefer\Asylheim-PCSX2-Profil-V66\textures\SLES-99999\replacements")
for p in sorted(s570.glob("*.png")):
    kopiere(p, p.name)
kopiere(pathlib.Path(r"C:\Users\arnje\AppData\Local\Temp\asylheim-patches\576-baeume-hd\liefer\SLES-99999\replacements\fdcf94860a4fca6b-e72788a80936ab0e-00002213.png"),
        "fdcf94860a4fca6b-e72788a80936ab0e-00002213.png")
# ---------- 2) f859 FIG550 aus 574b-HD ----------
kopiere(pathlib.Path(r"C:\Users\arnje\AppData\Local\Temp\asylheim-patches\574b-figuren-hd\hdliefer574\SLES-99999\replacements\f859d66ad81834a5-00002200.png"),
        "f859d66ad81834a5-00002200.png")

# ---------- 3) Acker 48644d9f Neubau aus farm_soil (Mittelwert-LUT aufs Original) ----------
orig = np.asarray(Image.open(DUMP / "48644d9f48d12965-00001dc0.png").convert("RGB")).astype(np.float32)
src_im = Image.open(QUELLEN / "farm_soil" / "farm_soil_diff_1k.jpg").convert("RGB")
src_im.thumbnail((800, 800), Image.LANCZOS)
# crop quadratisch mittig auf 640
w, h = src_im.size; s = min(w, h, 640)
src_im = src_im.crop(((w - s) // 2, (h - s) // 2, (w + s) // 2, (h + s) // 2)).resize((1024, 1024), Image.LANCZOS)
src = np.asarray(src_im).astype(np.float32)
lut = np.zeros((3, 256), np.float32)
for c in range(3):
    o = orig[:, :, c].ravel(); q = src[:, :, c].ravel()
    A = np.vstack([q, np.ones_like(q)]).T
    a, b = np.linalg.lstsq(A, np.full(q.shape, o.mean(), np.float32), rcond=None)[0]
    # Ziel: gleiche Mittelwert+Streuung wie Original
    a2 = o.std() / max(q.std(), 1e-6); b2 = o.mean() - a2 * q.mean()
    lut[c] = np.clip(a2 * np.arange(256) + b2, 0, 255)
out = np.stack([lut[c][src[:, :, c].astype(int)] for c in range(3)], axis=2).astype(np.uint8)
Image.fromarray(out).filter(ImageFilter.UnsharpMask(radius=2, percent=50, threshold=2)).save(REPL / "48644d9f48d12965-00001dc0.png", optimize=True)
print("ACKER NEU 48644d9f aus farm_soil")

# ---------- 4) Redraw Ortsschilder 91f0 (1024) ----------
def redraw_orts():
    src = np.asarray(Image.open(DUMP / "91f0e6d5ec57b193-609711fe11c4b784-00002213.png").convert("RGB"))
    yellow = (src[:, :, 0] > 200) & (src[:, :, 1] > 130) & (src[:, :, 1] < 220) & (src[:, :, 2] < 80)
    canvas = Image.new("RGB", (1024, 1024), (0, 0, 0))
    dr = ImageDraw.Draw(canvas)
    gelb = (247, 181, 0)
    jobs = [(0, 0, "Hesepe", False), (128, 0, "Hesepe", True), (0, 128, "Bramsche", False), (128, 128, "Bramsche", True)]
    for qx, qy, txt, strike in jobs:
        sub = yellow[qy:qy + 128, qx:qx + 128]
        x0, y0, x1, y1 = bbox_of(sub, sub)
        X0, Y0, X1, Y1 = (qx + x0) * 4, (qy + y0) * 4, (qx + x1) * 4, (qy + y1) * 4
        dr.rectangle([X0, Y0, X1, Y1], fill=gelb)
        f = text_fit(dr, txt, FONT_B, (X1 - X0) * 0.90)
        dr.text(((X0 + X1) / 2, (Y0 + Y1) / 2), txt, font=f, fill=(0, 0, 0), anchor="mm")
        if strike:
            dr.line([(X0 - 6, Y1 + 10), (X1 + 10, Y0 - 14)], fill=(0, 0, 0), width=26)
    canvas.save(REPL / "91f0e6d5ec57b193-609711fe11c4b784-00002213.png", optimize=True)
    print("REDRAW 91f0 Ortsschilder")

def redraw_e7b2():
    src = np.asarray(Image.open(DUMP / "e7b25dea1cc0856f-bdf2d2c308fe6d15-00001dd3.png").convert("RGB"))
    canvas = Image.new("RGB", (512, 512), (18, 18, 18))
    dr = ImageDraw.Draw(canvas)
    # oberes Gelb-Rechteck (nur obere Haelfte, weisses 30-Zentrum waere sonst falsch gelb)
    yellow = (src[:64, :, 0] > 200) & (src[:64, :, 1] > 150) & (src[:64, :, 2] < 120)
    x0, y0, x1, y1 = bbox_of(yellow, yellow)
    dr.rectangle([x0 * 4, y0 * 4, (x1 + 1) * 4, (y1 + 1) * 4], fill=(242, 199, 28))
    f = text_fit(dr, "Hesepe", FONT_B, (x1 - x0) * 4 * 0.94)
    dr.text(((x0 + x1) * 2, (y0 + y1) * 2), "Hesepe", font=f, fill=(0, 0, 0), anchor="mm")
    # 30-Kreis unten links: rote Maske im Vollbild
    red = (src[:, :64, 0] > 150) & (src[:, :64, 1] < 90) & (src[:, :64, 2] < 90)
    rx0, ry0, rx1, ry1 = bbox_of(red, red)
    cx, cy = (rx0 + rx1) / 2 * 4, (ry0 + ry1) / 2 * 4
    radx, rady = (rx1 - rx0 + 1) / 2 * 4, (ry1 - ry0 + 1) / 2 * 4
    dr.ellipse([cx - radx, cy - rady, cx + radx, cy + rady], fill=(214, 0, 0))
    insetx, insety = radx * 0.72, rady * 0.72
    dr.ellipse([cx - insetx, cy - insety, cx + insetx, cy + insety], fill=(255, 255, 255))
    f2 = text_fit(dr, "30", FONT_B, radx * 1.15)
    dr.text((cx, cy), "30", font=f2, fill=(0, 0, 0), anchor="mm")
    # P-Schild unten rechts: Blau-Maske
    blue = (src[64:, 64:, 2] > 120) & (src[64:, 64:, 0] < 90)
    bx0, by0, bx1, by1 = bbox_of(blue, blue)
    BX0, BY0, BX1, BY1 = (bx0 + 64) * 4, (by0 + 64) * 4, (bx1 + 64) * 4, (by1 + 64) * 4
    dr.rectangle([BX0, BY0, BX1, BY1], fill=(0, 48, 190))
    dr.rectangle([BX0 - 8, BY0 - 8, BX1 + 8, BY1 + 8], outline=(255, 255, 255), width=10)
    f3 = text_fit(dr, "P", FONT_B, (BX1 - BX0) * 0.8)
    dr.text(((BX0 + BX1) / 2, (BY0 + BY1) / 2), "P", font=f3, fill=(255, 255, 255), anchor="mm")
    canvas.save(REPL / "e7b25dea1cc0856f-bdf2d2c308fe6d15-00001dd3.png", optimize=True)
    print("REDRAW e7b2")

def redraw_lex():
    canvas = Image.new("RGB", (1024, 256), (24, 48, 59))
    dr = ImageDraw.Draw(canvas)
    flex = text_fit(dr, "LEX", FONT_BI, 360, start=210)
    dr.text((28, 128), "LEX", font=flex, fill=(255, 255, 255), anchor="lm")
    fh = text_fit(dr, "HESEPE", FONT_R, 560, start=150)
    dr.text((420, 128), "HESEPE", font=fh, fill=(255, 255, 255), anchor="lm")
    canvas.save(REPL / "b15c74585087f863-00001a00.png", optimize=True)
    print("REDRAW b15c LEX")

redraw_orts(); redraw_e7b2(); redraw_lex()

# ---------- 5) Upscales ----------
upscale("30a6be52309de764-00001a00.png", "30a6be52309de764-00001a00.png", 4)
upscale("70885996f7874fca-cb95fadfc58f3562-00001e53.png", "70885996f7874fca-cb95fadfc58f3562-00001e53.png", 2)
upscale("ab0a06bf91d8a867-00001a00.png", "ab0a06bf91d8a867-00001a00.png", 4)
upscale("ab74f41672724a01-00002200.png", "ab74f41672724a01-00002200.png", 4)
upscale("48c43d93cc7ecc61-e86f0e79ce8da0ae-00002213.png", "48c43d93cc7ecc61-e86f0e79ce8da0ae-00002213.png", 4)
upscale("dc6810d1a932e564-12bb2b00fece9684-000021d3.png", "dc6810d1a932e564-12bb2b00fece9684-000021d3.png", 4)
upscale("edad01427c3906a6-9d61605d8006684d-000021d3.png", "edad01427c3906a6-9d61605d8006684d-000021d3.png", 4)
upscale("d2f48884c891099a-530e6c3764117a78-00002293.png", "d2f48884c891099a-530e6c3764117a78-00002293.png", 2)

files = sorted(REPL.glob("*.png"))
total = sum(p.stat().st_size for p in files)
print(f"REPLACEMENTS {len(files)} total {total/1048576:.1f} MiB")
for p in files:
    print(" ", p.name, p.stat().st_size)
print("BUILD579 OK")
