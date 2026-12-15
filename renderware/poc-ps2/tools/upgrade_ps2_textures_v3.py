#!/usr/bin/env python3
"""PS2-Grafik Pfeiler 3: HD-Kontrast- und Material-Feinschliff v3.

Liest textures_embedded_v2.h (kCc0Pal[10][64][3] + kCc0Idx[10][16384],
je 128x128, 64 Farben je Slot, Floyd-Steinberg), wertet die Bilder
pro Slot auf (Unsharp-Maske + Mikro-Kontrast + periodisches
Mikro-Korn + dezentes Farb-Grading) und quantisiert neu auf exakt
64 Farben je Textur (Median-Cut + Bayer-Ordnungsdither). Ergebnis:
identische Aufloesung (128x128), identische C-Symbole und identische
Array-Groessen, also 0 Extra-VRAM und 0 ms Extra-Ladezeit im
GS-Upload (main_ps2.cpp bleibt unveraendert).

Vertrag zu main_ps2.cpp (nur lesend geprueft, keine Aenderung):
  Slots 0 TEX_STONE, 1 TEX_PLASTER, 2 TEX_ASPHALT, 3 TEX_WOOD,
  4 TEX_ROOF, 5 TEX_BRICK, 6 TEX_GRASS, 7 TEX_FLOOR_TILE,
  8 TEX_HEDGE, 9 TEX_METAL; Upload expandiert Palette+Indizes zu
  128x128 PSMCT32 (64 KB je Textur) in den GS-VRAM, Filter LINEAR,
  Wrap REPEAT. TEX_SIGN/TEX_WAND/TEX_FONT liegen in anderen
  Headern und sind nicht Teil dieser Datei.

Nahtlosigkeit: Alle Filter arbeiten toroidal. Die Schaerfung nutzt
eine periodische FFT-Gaussfaltung (kein Rand), das Korn ist eine
Summe ganzzahliger Sinusfrequenzen (exakt kachelbar), der Dither
hat Periode 4 (teilt 128) und zusaetzlich heilt eine gekoppelte
Randfaltung die Nahtkanten. Farbwerte bleiben im Bereich 0..255
(Original-Header), Indizes 0..63, weiche Knie-Kurve gegen Clipping.

Aufruf:
  python3 tools/upgrade_ps2_textures_v3.py [--input PFAD]
      [--output PFAD] [--preview PNG] [--seed N]
Standard: Input textures_embedded_v2.h neben dem tools-Ordner,
Output textures_embedded_v3.h daneben (ueberschreibt v2 nie).
"""
import argparse
import math
import re
import sys
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw

SIZE = 128
NSLOT = 10
NCOL = 64

SLOT_NAMES = [
    "TEX_STONE", "TEX_PLASTER", "TEX_ASPHALT", "TEX_WOOD", "TEX_ROOF",
    "TEX_BRICK", "TEX_GRASS", "TEX_FLOOR_TILE", "TEX_HEDGE", "TEX_METAL",
]

# Pro Slot: (unsharp_sigma1, lokal_sigma3, Helligkeit, Saettigung,
# Kontrast, Korn-Amplitude, Reifen-Nuance [nur Asphalt])
RECIPES = {
    "TEX_STONE":      (0.38, 0.12, 1.00, 1.04, 1.05, 1.6, 0.0),
    "TEX_PLASTER":    (0.30, 0.14, 1.00, 1.03, 1.04, 1.2, 0.0),
    "TEX_ASPHALT":    (0.48, 0.10, 0.86, 0.96, 1.10, 2.6, 2.2),
    "TEX_WOOD":       (0.40, 0.14, 1.01, 1.08, 1.06, 1.8, 0.0),
    "TEX_ROOF":       (0.52, 0.16, 1.00, 1.07, 1.08, 1.5, 0.0),
    "TEX_BRICK":      (0.50, 0.16, 1.00, 1.06, 1.08, 1.8, 0.0),
    "TEX_GRASS":      (0.26, 0.10, 1.02, 1.14, 1.05, 3.2, 0.0),
    "TEX_FLOOR_TILE": (0.36, 0.12, 1.00, 1.05, 1.06, 1.6, 0.0),
    "TEX_HEDGE":      (0.42, 0.12, 1.00, 1.10, 1.07, 2.4, 0.0),
    "TEX_METAL":      (0.44, 0.14, 1.00, 1.03, 1.09, 1.6, 0.0),
}

BAYER4 = np.array(
    [[0, 2, 8, 10], [12, 14, 4, 6], [3, 1, 11, 9], [15, 13, 5, 7]],
    dtype=np.float64,
) / 16.0 - 0.5


def parse_header(text):
    """Palette [10,64,3] und Indizes [10,16384] als uint8 zurueckgeben."""
    pal_at = text.index("kCc0Pal")
    idx_at = text.index("kCc0Idx")
    pal_seg = text[pal_at:idx_at]
    idx_seg = text[idx_at:]
    pal_nums = [int(v) for v in re.findall(r"\d+", pal_seg.split("=", 1)[1])]
    idx_nums = [int(v) for v in re.findall(r"\d+", idx_seg.split("=", 1)[1])]
    if len(pal_nums) != NSLOT * NCOL * 3:
        raise ValueError("kCc0Pal: %d Zahlen, erwartet %d"
                         % (len(pal_nums), NSLOT * NCOL * 3))
    if len(idx_nums) != NSLOT * SIZE * SIZE:
        raise ValueError("kCc0Idx: %d Zahlen, erwartet %d"
                         % (len(idx_nums), NSLOT * SIZE * SIZE))
    pal = np.array(pal_nums, dtype=np.uint8).reshape(NSLOT, NCOL, 3)
    idx = np.array(idx_nums, dtype=np.uint8).reshape(NSLOT, SIZE * SIZE)
    return pal, idx


def reconstruct(pal, idx, slot):
    """RGB-Bild [128,128,3] float64 aus Palette + Indizes eines Slots."""
    grid = idx[slot].reshape(SIZE, SIZE)
    return pal[slot][grid].astype(np.float64)


def fft_blur(img, sigma):
    """Periodische Gaussfaltung (toroidal) per FFT, je Kanal."""
    fy = np.fft.fftfreq(SIZE)[:, None]
    fx = np.fft.fftfreq(SIZE)[None, :]
    kern = np.exp(-2.0 * (math.pi * sigma) ** 2 * (fx * fx + fy * fy))
    out = np.empty_like(img)
    for c in range(3):
        out[:, :, c] = np.real(
            np.fft.ifft2(np.fft.fft2(img[:, :, c]) * kern))
    return out


def periodic_grain(rng, amp, ncomp=48):
    """Toroidales Korn: Summe ganzzahliger Sinusfrequenzen, std=amp."""
    yy, xx = np.mgrid[0:SIZE, 0:SIZE].astype(np.float64)
    field = np.zeros((SIZE, SIZE), dtype=np.float64)
    for _ in range(ncomp):
        fx = int(rng.integers(-16, 17))
        fy = int(rng.integers(-16, 17))
        if fx == 0 and fy == 0:
            continue
        phase = float(rng.uniform(0.0, 2.0 * math.pi))
        field += np.cos(2.0 * math.pi * (fx * xx + fy * yy) / SIZE + phase)
    sigma = float(field.std())
    if sigma <= 0:
        return field
    return field * (amp / sigma)


def tire_nuance(amp):
    """Dezente, ganzzahlige Querbaender entlang y (toroidal)."""
    yy = np.arange(SIZE, dtype=np.float64)[:, None] * np.ones((1, SIZE))
    return amp * (0.6 * np.cos(2.0 * math.pi * 2.0 * yy / SIZE)
                  + 0.4 * np.cos(2.0 * math.pi * 5.0 * yy / SIZE + 1.3))


def seam_heal(img, width=5, strength=0.62, sigma=1.5):
    """Randzonen mit der toroidal gefalteten Fassung mischen."""
    soft = fft_blur(img, sigma)
    ramp = np.array([max(0.0, 1.0 - min(i, SIZE - 1 - i) / float(width))
                     for i in range(SIZE)])
    wx = strength * ramp[None, :, None] * np.ones((SIZE, SIZE, 1))
    wy = strength * ramp[:, None, None] * np.ones((SIZE, SIZE, 1))
    wgt = np.maximum(wx, wy)
    return img * (1.0 - wgt) + soft * wgt


def soft_knee(img, lo=14.0, hi=242.0, span=13.0):
    """Weiche Begrenzung gegen Clipping, monoton und umkehrnah."""
    out = img.copy()
    low = out < lo
    out[low] = lo - span * np.tanh((lo - out[low]) / span) + span * 0.0
    out[low] = np.where(out[low] < 0.0, out[low] * 0.35, out[low])
    high = out > hi
    out[high] = hi + span * np.tanh((out[high] - hi) / span)
    return np.clip(out, 0.0, 255.0)


def enhance(img, slot_name, seed):
    """Ein Bild aufwerten: Schaerfe, Korn, Grading, Nahtheilung."""
    unsharp, local, bright, sat, contrast, grain_amp, tire_amp = \
        RECIPES[slot_name]
    rng = np.random.default_rng(seed)
    out = img * bright
    blur1 = fft_blur(out, 1.0)
    blur2 = fft_blur(out, 3.0)
    out = out + unsharp * (out - blur1) + local * (out - blur2)
    if grain_amp > 0:
        grain = periodic_grain(rng, grain_amp)
        out = out + grain[:, :, None]
    if tire_amp > 0:
        out = out - tire_nuance(tire_amp)[:, :, None]
    gray = (0.299 * out[:, :, 0] + 0.587 * out[:, :, 1]
            + 0.114 * out[:, :, 2])
    mean_gray = float(gray.mean())
    out = mean_gray + (out - mean_gray) * contrast
    gray = (0.299 * out[:, :, 0] + 0.587 * out[:, :, 1]
            + 0.114 * out[:, :, 2])
    out = gray[:, :, None] + (out - gray[:, :, None]) * sat
    out = seam_heal(out)
    out = soft_knee(out)
    return out


def median_cut(pixels, ncolor=NCOL):
    """Deterministischer Median-Cut auf uint8-Pixel [N,3] -> Palette."""
    boxes = [pixels]
    while len(boxes) < ncolor:
        best_i, best_key = -1, None
        for i, box in enumerate(boxes):
            if len(box) < 2:
                continue
            spread = box.max(axis=0) - box.min(axis=0)
            ch = int(np.argmax(spread))
            key = (int(spread[ch]), len(box), -i)
            if best_key is None or key > best_key:
                best_i, best_key, best_ch = i, key, ch
        if best_i < 0:
            break
        box = boxes.pop(best_i)
        others = [c for c in range(3) if c != best_ch]
        order = np.lexsort((box[:, others[1]], box[:, others[0]],
                            box[:, best_ch]))
        box = box[order]
        half = len(box) // 2
        boxes.append(box[:half])
        boxes.append(box[half:])
    pal = []
    for box in boxes:
        pal.append(np.rint(box.mean(axis=0)).astype(np.uint8))
    while len(pal) < ncolor:  # nur falls Eingangsbild zu flach war
        pal.append(pal[-1].copy())
    return np.array(pal[:ncolor], dtype=np.uint8)


def assign_dither(img, pal, dither_amp=7.0):
    """Naechste Palettenfarbe mit Bayer-4-Dither (Periode 4, toroidal)."""
    dith = np.tile(BAYER4, (SIZE // 4, SIZE // 4)) * dither_amp
    work = img + dith[:, :, None]
    flat = work.reshape(-1, 3)
    palf = pal.astype(np.float64)
    idx = np.empty(len(flat), dtype=np.uint8)
    for start in range(0, len(flat), 2048):
        block = flat[start:start + 2048]
        dist = ((block[:, None, :] - palf[None, :, :]) ** 2).sum(axis=2)
        idx[start:start + len(block)] = np.argmin(dist, axis=1).astype(
            np.uint8)
    return idx


def emit_header(pal, idx, path):
    """Header mit identischen Symbolen/Formen wie textures_embedded_v2.h."""
    lines = [
        "// Erzeugt von tools/upgrade_ps2_textures_v3.py - nicht von Hand aendern.",
        "// Pfeiler 3: toroidaler Kontrast-/Material-Feinschliff (Unsharp,",
        "// Mikro-Kontrast, periodisches Korn), neu auf 64 Farben je Slot",
        "// quantisiert (Median-Cut + Bayer-Dither). 128x128 je Slot,",
        "// nahtlos kachelbar, 0..255 Farbwerte, Indizes 0..63.",
        "// Reihenfolge:",
        "// 0 TEX_STONE, 1 TEX_PLASTER, 2 TEX_ASPHALT, 3 TEX_WOOD,",
        "// 4 TEX_ROOF, 5 TEX_BRICK, 6 TEX_GRASS, 7 TEX_FLOOR_TILE,",
        "// 8 TEX_HEDGE, 9 TEX_METAL.",
        "static const unsigned char kCc0Pal[10][64][3] = {",
    ]
    for slot in range(NSLOT):
        triplets = ",".join(
            "{%d,%d,%d}" % (int(pal[slot, c, 0]), int(pal[slot, c, 1]),
                            int(pal[slot, c, 2])) for c in range(NCOL))
        lines.append("    {%s}%s" % (triplets, "," if slot < NSLOT - 1 else ""))
    lines.append("};")
    lines.append("static const unsigned char kCc0Idx[10][16384] = {")
    for slot in range(NSLOT):
        grid = idx[slot].reshape(SIZE, SIZE)
        lines.append("    {")
        for row in range(SIZE):
            nums = ",".join(str(int(v)) for v in grid[row])
            comma = "," if row < SIZE - 1 else ""
            lines.append("        %s%s" % (nums, comma))
        lines.append("    }%s" % ("," if slot < NSLOT - 1 else ""))
    lines.append("};")
    lines.append("")
    Path(path).write_text("\n".join(lines), encoding="utf-8")


def sharpness(img):
    """Mittlere absolute Laplace-Energie (4-Nachbarn, toroidal)."""
    lap = (np.roll(img, 1, 0) + np.roll(img, -1, 0)
           + np.roll(img, 1, 1) + np.roll(img, -1, 1) - 4.0 * img)
    return float(np.abs(lap).mean())


def make_preview(orig_imgs, new_imgs, path):
    """Vorher/Nachher-Tafel: je Slot v2 | v3 | v3 als 2x2-Kacheln."""
    scale = 2
    cell = SIZE * scale
    label_w, gap, pad = 168, 14, 14
    title_h, head_h = 44, 26
    row_h = cell + gap
    width = pad + label_w + gap + cell + gap + cell + gap + cell + pad
    height = title_h + head_h + NSLOT * row_h + pad
    canvas = Image.new("RGB", (width, height), (24, 24, 28))
    draw = ImageDraw.Draw(canvas)
    draw.text((pad, 12), "PS2 Texturen v2 -> v3 (Pfeiler 3), 128x128, "
                         "2x vergroessert, rechts 2x2-Kacheltest",
              fill=(235, 235, 235))
    col_x = [pad + label_w + gap, pad + label_w + gap + cell + gap,
             pad + label_w + gap + 2 * (cell + gap)]
    for x, caption in zip(col_x, ["v2 Original", "v3 Feinschliff",
                                  "v3 Kachel 2x2 (nativ)"]):
        draw.text((x, title_h + 6), caption, fill=(200, 200, 200))
    for slot in range(NSLOT):
        y0 = title_h + head_h + slot * row_h
        draw.text((pad, y0 + cell // 2 - 10),
                  "%d %s" % (slot, SLOT_NAMES[slot]), fill=(235, 235, 235))
        orig = Image.fromarray(
            np.rint(orig_imgs[slot]).astype(np.uint8), "RGB")
        new = Image.fromarray(
            np.rint(new_imgs[slot]).astype(np.uint8), "RGB")
        canvas.paste(orig.resize((cell, cell), Image.NEAREST),
                     (col_x[0], y0))
        canvas.paste(new.resize((cell, cell), Image.NEAREST),
                     (col_x[1], y0))
        tile = Image.new("RGB", (cell, cell))
        for ty in (0, 1):
            for tx in (0, 1):
                tile.paste(new, (tx * SIZE, ty * SIZE))
        canvas.paste(tile, (col_x[2], y0))
        for x in col_x:
            draw.rectangle([x, y0, x + cell - 1, y0 + cell - 1],
                           outline=(90, 90, 96))
    Path(path).parent.mkdir(parents=True, exist_ok=True)
    canvas.save(path)


def main(argv=None):
    here = Path(__file__).resolve().parent.parent
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--input", default=str(here / "textures_embedded_v2.h"))
    ap.add_argument("--output",
                    default=str(here / "textures_embedded_v3.h"))
    ap.add_argument("--preview", default=None,
                    help="Vorher/Nachher-Vergleichs-PNG schreiben")
    ap.add_argument("--seed", type=int, default=20261215)
    args = ap.parse_args(argv)
    src, dst = Path(args.input), Path(args.output)
    if src.resolve() == dst.resolve():
        ap.error("Output darf Input nicht ueberschreiben (v2 bleibt "
                 "unveraendert): %s" % src)
    pal, idx = parse_header(src.read_text(encoding="utf-8"))
    print("Input: %s (%d Slots, 128x128, Pal %dx%dx3, Idx %d)"
          % (src, NSLOT, NSLOT, NCOL, SIZE * SIZE))
    new_pal = np.empty_like(pal)
    new_idx = np.empty_like(idx)
    orig_imgs, new_imgs = [], []
    for slot in range(NSLOT):
        name = SLOT_NAMES[slot]
        orig = reconstruct(pal, idx, slot)
        tuned = enhance(orig, name, args.seed + slot)
        pixels = np.rint(np.clip(tuned, 0.0, 255.0)).astype(np.uint8)
        slot_pal = median_cut(pixels.reshape(-1, 3), NCOL)
        slot_idx = assign_dither(tuned, slot_pal)
        new_pal[slot] = slot_pal
        new_idx[slot] = slot_idx
        rebuilt = reconstruct(new_pal, new_idx, slot)
        orig_imgs.append(orig)
        new_imgs.append(rebuilt)
        print("Slot %2d %-13s Schaerfe v2=%.2f -> v3=%.2f (x%.2f) "
              "Mittel v2=%.1f -> v3=%.1f"
              % (slot, name, sharpness(orig), sharpness(rebuilt),
                 sharpness(rebuilt) / max(sharpness(orig), 1e-9),
                 float(orig.mean()), float(rebuilt.mean())))
    dst.parent.mkdir(parents=True, exist_ok=True)
    emit_header(new_pal, new_idx, dst)
    print("Output: %s (%d Bytes)" % (dst, dst.stat().st_size))
    if args.preview:
        make_preview(orig_imgs, new_imgs, args.preview)
        print("Preview: %s (%d Bytes)"
              % (args.preview, Path(args.preview).stat().st_size))
    return 0


if __name__ == "__main__":
    sys.exit(main())
