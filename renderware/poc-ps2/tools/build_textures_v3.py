#!/usr/bin/env python3
"""PS2-Texturen v3 und Schilder-Atlas erzeugen (GS-Fassung, 128x128).

Ersetzt die CC0-Ableitung aus tools/gen_textures_v2.py durch
vollstaendig rechnerisch erzeugte, nahtlos kachelnde Texturen im
GTA-San-Andreas-PS2-Stil: jede Oberflaeche wird bei 512x512 mit
periodischen Mustern (Ziegelraster, Plattenfugen, Wellenprofilen)
und synthetischem Verlaufsgrain aufgebaut, auf 128x128 gebrochen
und auf 64 Farben je Textur quantisiert (Floyd-Steinberg).
Zusatzdetails (Risse, Aeste, Blaetter, Rostflecken) werden auf
einer 3x3 gekachelten Arbeitsflaeche gezeichnet und danach mittig
zurueckgeschnitten, sodass an den Kaesten nichts reibt.

Vertrag zu main_ps2.cpp (unveraendert):
  kCc0Pal[10][64][3] und kCc0Idx[10][16384], 128x128 je Slot,
  Slotfolge 0 TEX_STONE, 1 TEX_PLASTER, 2 TEX_ASPHALT, 3 TEX_WOOD,
  4 TEX_ROOF, 5 TEX_BRICK, 6 TEX_GRASS, 7 TEX_FLOOR_TILE,
  8 TEX_HEDGE, 9 TEX_METAL. Die Schilder bleiben ein 256x256-Atlas
  mit kSignAtlasPal[64][3], kSignAtlasIdx[65536], enum ab
  SIGN_ASYLHEIM_HESEPE und kSignUv[16][4] (Layout 16, siehe
  tools/gen_signs_atlas.py, dessen Logik hier mit schaerferem
  Rahmen und Textschatten fortgesetzt wird).

Aufruf: python3 tools/build_textures_v3.py [Projektordner]
          [--no-signs] [--verify]
          [--contact-sheet PFAD --before-textures PFAD
                            --before-signs PFAD]
"""
import argparse
import math
import os
import re
import sys
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

S = 512          # Arbeitsgroesse (4x Ueberabtastung zu 128)
SIZE = 128
COLORS = 64
SEED = 20261215

SLOTS = [
    "TEX_STONE", "TEX_PLASTER", "TEX_ASPHALT", "TEX_WOOD", "TEX_ROOF",
    "TEX_BRICK", "TEX_GRASS", "TEX_FLOOR_TILE", "TEX_HEDGE", "TEX_METAL",
]


def rng_for(tag):
    return np.random.default_rng(SEED + tag)


def value_noise(rng, w, h, nx, ny):
    """Bilinear interpoliertes Gitter mit umlaufenden Raendern."""
    grid = rng.random((ny, nx))
    xs = (np.arange(w) / w * nx) % nx
    ys = (np.arange(h) / h * ny) % ny
    x0 = np.floor(xs).astype(int)
    y0 = np.floor(ys).astype(int)
    fx = xs - x0
    fy = ys - y0
    fx = fx * fx * (3 - 2 * fx)
    fy = fy * fy * (3 - 2 * fy)
    x1 = (x0 + 1) % nx
    y1 = (y0 + 1) % ny
    top = grid[np.ix_(y0, x0)] * (1 - fx) + grid[np.ix_(y0, x1)] * fx
    bot = grid[np.ix_(y1, x0)] * (1 - fx) + grid[np.ix_(y1, x1)] * fx
    return top * (1 - fy[:, None]) + bot * fy[:, None]


def fbm(rng, w, h, octaves):
    """Summe aus Wertgittern; Rueckgabe 0..1, Schwerpunkt 0.5."""
    total = np.zeros((h, w))
    weight = 0.0
    for nx, ny, amp in octaves:
        total += value_noise(rng, w, h, nx, ny) * amp
        weight += amp
    return total / weight


def grid_tint(rng, cells_y, cells_x):
    return rng.random((cells_y, cells_x))


def shade_field(img, factor):
    return np.clip(img * factor[:, :, None], 0, 255)


def to_image(arr):
    return Image.fromarray(np.clip(np.round(arr), 0, 255).astype(np.uint8))


def tiled_canvas(img):
    """3x3-Kachel um das Bild; Details am Rand laufen um die Ecke."""
    s = img.size[0]
    big = Image.new("RGB", (3 * s, 3 * s))
    for yy in range(3):
        for xx in range(3):
            big.paste(img, (xx * s, yy * s))
    return big


def crop_center(big):
    s = big.size[0] // 3
    return big.crop((s, s, 2 * s, 2 * s))


def speckle(img, rng, count, color_lo, color_hi, r_lo, r_hi):
    """Helle und dunkle Koerner auf der 3x3-Flache streuen."""
    big = tiled_canvas(img)
    s = img.size[0]
    draw = ImageDraw.Draw(big)
    for _ in range(count):
        cx = s + rng.random() * s
        cy = s + rng.random() * s
        r = r_lo + rng.random() * (r_hi - r_lo)
        t = rng.random()
        col = tuple(int(color_lo[i] + (color_hi[i] - color_lo[i]) * t)
                    for i in range(3))
        draw.ellipse([cx - r, cy - r, cx + r, cy + r], fill=col)
    return crop_center(big)


def crack(img, rng, points, color, width):
    """Duenner Riss mit zufaelligem Knickverlauf (umlaufend)."""
    big = tiled_canvas(img)
    s = img.size[0]
    draw = ImageDraw.Draw(big)
    x = s + rng.random() * s * 0.6
    y = s + rng.random() * s * 0.6
    ang = rng.random() * 2 * math.pi
    pts = [(x, y)]
    for _ in range(points):
        ang += (rng.random() - 0.5) * 1.1
        step = 14 + rng.random() * 22
        x += math.cos(ang) * step
        y += math.sin(ang) * step
        pts.append((x, y))
    draw.line(pts, fill=color, width=width, joint="curve")
    return crop_center(big)


def bevel_grid(base, grout, cell, grout_w, bevel, light, dark, rng, tint_span):
    """Quadratplatten mit Fugen, Fase und Plattenvariation."""
    n = S // cell
    tints = grid_tint(rng, n, n)
    ys, xs = np.mgrid[0:S, 0:S]
    lx = xs % cell
    ly = ys % cell
    in_x = (lx >= grout_w) & (lx < cell)
    in_y = (ly >= grout_w) & (ly < cell)
    plate = in_x & in_y
    tint = tints[ys // cell, xs // cell]
    factor = 1.0 + (tint - 0.5) * tint_span
    top = np.clip(1.0 - (ly - grout_w) / bevel, 0, 1) * (ly >= grout_w)
    left = np.clip(1.0 - (lx - grout_w) / bevel, 0, 1) * (lx >= grout_w)
    bot = np.clip(1.0 - (cell - 1 - ly) / bevel, 0, 1) * (ly < cell - 1)
    right = np.clip(1.0 - (cell - 1 - lx) / bevel, 0, 1) * (lx < cell - 1)
    factor = factor + light * np.maximum(top, left) - dark * np.maximum(bot, right)
    out = np.where(plate[:, :, None], shade_field(base, factor), grout)
    return out, plate


def tex_stone():
    """370-PFLASTER: Gehweg-/Hofplatten mit feinen Sandfugen, Halbverband,
    gedeckter Fase, Platten-Farbspiel und Abnutzung (Flecken, Haarisse).
    Massstab: Kachel 2,0 m (texTileWorld in main_ps2.cpp) / 4 Platten =
    0,50 m je Platte (Gehwegplattenmass); Fuge 5 px @512 ~ 2 cm.
    Nahtlos kachelbar: Versatz 64 px in ungeraden Reihen (Periode 256 px
    in y, 128 px in x), Wertgitter/FBM laufen um die Ecke, Speckle und
    Risse werden auf der 3x3-Flache gezeichnet.
    """
    rng = rng_for(0)
    base = np.array([156.0, 146.0, 122.0])
    grout_col = np.array([120.0, 112.0, 95.0])
    pitch = 128
    grout_w = 5
    bevel = 5
    n = S // pitch
    tints = grid_tint(rng, n, n)
    warm = grid_tint(rng, n, n)
    ys, xs = np.mgrid[0:S, 0:S]
    row = ys // pitch
    off = (row % 2) * (pitch // 2)
    col = ((xs + off) // pitch) % n
    lx = (xs + off) % pitch
    ly = ys % pitch
    plate = (lx >= grout_w) & (ly >= grout_w)
    tint = tints[row, col]
    factor = 1.0 + (tint - 0.5) * 0.22
    top = np.clip(1.0 - (ly - grout_w) / bevel, 0, 1) * (ly >= grout_w)
    left = np.clip(1.0 - (lx - grout_w) / bevel, 0, 1) * (lx >= grout_w)
    bot = np.clip(1.0 - (pitch - 1 - ly) / bevel, 0, 1) * (ly < pitch - 1)
    right = np.clip(1.0 - (pitch - 1 - lx) / bevel, 0, 1) * (lx < pitch - 1)
    factor = factor + 0.07 * np.maximum(top, left) - 0.09 * np.maximum(bot, right)
    edge_d = np.minimum(np.minimum(lx - grout_w, pitch - 1 - lx),
                        np.minimum(ly - grout_w, pitch - 1 - ly))
    factor = factor * (1.0 - 0.07 * np.clip(1.0 - edge_d / 6.0, 0, 1))
    arr = np.where(plate[:, :, None],
                   shade_field(np.broadcast_to(base, (S, S, 3)).copy(), factor),
                   grout_col)
    wv = (warm[row, col] - 0.5) * 2.0
    arr[:, :, 0] = arr[:, :, 0] * np.where(plate, 1.0 + 0.025 * wv, 1.0)
    arr[:, :, 2] = arr[:, :, 2] * np.where(plate, 1.0 - 0.025 * wv, 1.0)
    grain = fbm(rng, S, S, [(16, 16, 0.5), (48, 48, 0.3), (128, 128, 0.2)])
    arr = shade_field(arr, 1.0 + (grain - 0.5) * 0.16)
    stain_n = value_noise(rng, S, S, 5, 5)
    stain = np.clip((stain_n - 0.60) * 1.6, 0, 0.10)
    arr = arr * (1 - stain[:, :, None]) + np.array([140.0, 132.0, 112.0]) * stain[:, :, None]
    img = to_image(arr)
    img = crack(img, rng, 4, (124, 116, 100), 2)
    img = crack(img, rng, 3, (120, 112, 96), 1)
    img = speckle(img, rng, 320, (132, 122, 102), (184, 174, 150), 1, 2)
    return speckle(img, rng, 45, (122, 114, 96), (148, 140, 120), 2, 3)

def tex_plaster():
    """Warmer Hallenputz mit Wolkengang und Feinrissen."""
    rng = rng_for(1)
    base = np.array([199.0, 185.0, 161.0])
    mottle = fbm(rng, S, S, [(4, 4, 0.55), (8, 8, 0.3), (16, 16, 0.15)])
    fine = fbm(rng, S, S, [(64, 64, 0.6), (160, 160, 0.4)])
    arr = np.broadcast_to(base, (S, S, 3)).copy()
    arr = shade_field(arr, 1.0 + (mottle - 0.5) * 0.13 + (fine - 0.5) * 0.06)
    drift = 1.0 + 0.012 * np.sin(np.arange(S) * 2 * math.pi / S)[:, None]
    arr = shade_field(arr, drift)
    stain = np.clip((value_noise(rng, S, S, 5, 5) - 0.62) * 2.2, 0, 0.16)
    arr = arr * (1 - stain[:, :, None]) + np.array([172.0, 156.0, 128.0]) * stain[:, :, None]
    img = to_image(arr)
    for _ in range(3):
        img = crack(img, rng, 7, (118, 106, 88), 2)
    return speckle(img, rng, 500, (178, 166, 142), (216, 204, 182), 1, 2)


def tex_asphalt():
    """Dunkler Fahrbahnbelag mit Zuschlagkorn und Reifenschemen."""
    rng = rng_for(2)
    base = np.array([68.0, 66.0, 62.0])
    grain = fbm(rng, S, S, [(24, 24, 0.45), (72, 72, 0.35), (180, 180, 0.2)])
    arr = shade_field(np.broadcast_to(base, (S, S, 3)).copy(),
                      1.0 + (grain - 0.5) * 0.42)
    xs = np.arange(S)
    band = np.zeros(S)
    for c in (S // 4, 3 * S // 4):
        band += np.exp(-(((xs - c) / 72.0) ** 2))
    band = np.clip(band, 0, 1)
    arr = arr * (1 - 0.10 * band[None, :, None])
    arr[:, :, 2] += band[None, :] * 3.0
    img = to_image(arr)
    img = crack(img, rng, 10, (38, 37, 35), 2)
    img = crack(img, rng, 8, (42, 41, 39), 2)
    img = speckle(img, rng, 800, (44, 43, 41), (116, 112, 104), 1, 3)
    return speckle(img, rng, 140, (122, 118, 108), (150, 146, 134), 1, 2)


def tex_wood():
    """Eichenbretter mit Laengsmaserung, Aesten und dunkler Fuge."""
    rng = rng_for(3)
    plank_h = S // 4
    tints = 0.86 + grid_tint(rng, 4, 1)[:, 0] * 0.28
    ys, xs = np.mgrid[0:S, 0:S]
    plank = ys // plank_h
    ly = ys % plank_h
    base = np.array([158.0, 110.0, 66.0])
    warm = np.array([1.0, 0.96, 0.90])
    grain = value_noise(rng, S, S, 9, 64)
    grain2 = value_noise(rng, S, S, 4, 28)
    wave = 0.5 + 0.5 * np.sin(xs * 2 * math.pi * 3 / S
                             + grain2 * 5.0 + plank[:, :] * 1.7)
    factor = tints[plank] * (0.88 + 0.20 * grain + 0.08 * (wave - 0.5))
    arr = shade_field(np.broadcast_to(base * warm, (S, S, 3)).copy(), factor)
    gap = ly < 7
    arr = np.where(gap[:, :, None], np.array([82.0, 58.0, 36.0]), arr)
    hi = (ly >= 7) & (ly < 13)
    arr = shade_field(arr, np.where(hi, 1.14, 1.0))
    sh = (ly >= plank_h - 9)
    arr = shade_field(arr, np.where(sh, 0.86, 1.0))
    img = to_image(arr)
    big = tiled_canvas(img)
    draw = ImageDraw.Draw(big)
    for _ in range(3):
        cx = S + rng.random() * S
        cy = S + rng.random() * S
        for r in (13, 9, 5):
            col = (110, 74, 42) if r > 5 else (88, 58, 34)
            draw.ellipse([cx - r * 1.5, cy - r, cx + r * 1.5, cy + r],
                         outline=col, width=3)
        draw.ellipse([cx - 4, cy - 3, cx + 4, cy + 3], fill=(96, 64, 38))
    img = crop_center(big)
    return speckle(img, rng, 420, (120, 84, 50), (180, 130, 84), 1, 2)


def finish_rows(pitch_x, pitch_y, mortar):
    """Gemeinsamer Verband: Zeilenversatz, Fuge, AO an der Unterkante."""
    ys, xs = np.mgrid[0:S, 0:S]
    row = ys // pitch_y
    off = (row % 2) * (pitch_x // 2)
    lx = (xs + off) % pitch_x
    ly = ys % pitch_y
    bx = ((xs + off) // pitch_x) % (S // pitch_x)
    by = row % (S // pitch_y)
    brick = (lx < pitch_x - mortar) & (ly < pitch_y - mortar)
    return brick, lx, ly, bx, by


def tex_roof():
    """Terrakotta-Schindeln: helle Ueberlappungskante, dunkler Zeilenschatten."""
    rng = rng_for(4)
    pitch_x, pitch_y = 64, 64
    ys, xs = np.mgrid[0:S, 0:S]
    row = ys // pitch_y
    off = (row % 2) * (pitch_x // 2)
    lx = (xs + off) % pitch_x
    ly = ys % pitch_y
    by = row % (S // pitch_y)
    bx = ((xs + off) // pitch_x) % (S // pitch_x)
    tints = grid_tint(rng, S // pitch_y, S // pitch_x)
    slate = rng.random(tints.shape) < 0.05
    f = tints[by, bx]
    arr = np.broadcast_to(np.array([172.0, 88.0, 58.0]), (S, S, 3)).copy()
    arr = np.where(slate[by, bx][:, :, None],
                   np.array([112.0, 90.0, 86.0]), arr)
    arr = shade_field(arr, 0.84 + f * 0.32)
    rib = 1.0 + 0.07 * np.sin(np.clip(lx / pitch_x, 0, 1) * math.pi)
    arr = shade_field(arr, rib)
    t = ly / float(pitch_y)
    lap = 1.16 - 0.54 * np.power(t, 1.25)
    arr = shade_field(arr, lap)
    joint = np.clip(1.0 - lx / 4.0, 0, 1)
    arr = shade_field(arr, 1.0 - 0.28 * joint)
    grain = fbm(rng, S, S, [(40, 40, 0.5), (120, 120, 0.5)])
    arr = shade_field(arr, 1.0 + (grain - 0.5) * 0.15)
    return speckle(to_image(arr), rng, 520, (126, 64, 42), (198, 118, 80), 1, 3)


def tex_brick():
    """Norddeutscher Klinker: rote Brauntoene, dunkle Fuge, Sockelschmutz."""
    rng = rng_for(5)
    pitch_x, pitch_y, mortar = 128, 64, 12
    brick, lx, ly, bx, by = finish_rows(pitch_x, pitch_y, mortar)
    tints = grid_tint(rng, S // pitch_y, S // pitch_x)
    kind = rng.random(tints.shape)
    f = 0.80 + tints[by, bx] * 0.38
    arr = np.broadcast_to(np.array([148.0, 68.0, 48.0]), (S, S, 3)).copy()
    kcol = kind[by, bx]
    pale = kcol > 0.92
    dark = kcol < 0.16
    arr = np.where(pale[:, :, None], np.array([172.0, 100.0, 70.0]), arr)
    arr = np.where(dark[:, :, None], np.array([96.0, 46.0, 40.0]), arr)
    arr = shade_field(arr, f)
    bh = pitch_y - mortar
    ao = np.clip((ly - (bh - 10)) / 10.0, 0, 1)
    arr = shade_field(arr, 1.0 - 0.22 * ao)
    hi = np.clip(1.0 - ly / 5.0, 0, 1)
    arr = shade_field(arr, 1.0 + 0.08 * hi)
    grain = fbm(rng, S, S, [(48, 48, 0.5), (144, 144, 0.5)])
    arr = shade_field(arr, 1.0 + (grain - 0.5) * 0.20)
    mort = np.array([150.0, 138.0, 118.0])
    arr = np.where(brick[:, :, None], arr, mort)
    below = np.clip(1.0 - np.maximum(ly - bh, 0) / 6.0, 0, 1) * (~brick)
    arr = shade_field(arr, 1.0 - 0.25 * below)
    return speckle(to_image(arr), rng, 550, (104, 50, 38), (176, 104, 72), 1, 3)


def tex_grass():
    """Geschichtetes Dorfgras in Oliv und Trockenstroh, nie neon."""
    rng = rng_for(6)
    base = np.array([98.0, 114.0, 56.0])
    patch = fbm(rng, S, S, [(4, 4, 0.5), (10, 10, 0.3), (26, 26, 0.2)])
    mid = fbm(rng, S, S, [(36, 36, 0.6), (90, 90, 0.4)])
    arr = shade_field(np.broadcast_to(base, (S, S, 3)).copy(),
                      0.78 + patch * 0.44)
    dry = np.clip((patch - 0.58) * 2.4, 0, 0.65)
    arr = arr * (1 - dry[:, :, None]) + np.array([142.0, 130.0, 76.0]) * dry[:, :, None]
    earth = np.clip((mid - 0.66) * 2.0, 0, 0.5)
    arr = arr * (1 - earth[:, :, None]) + np.array([104.0, 88.0, 60.0]) * earth[:, :, None]
    arr = shade_field(arr, 1.0 + (mid - 0.5) * 0.18)
    img = to_image(arr)
    big = tiled_canvas(img)
    draw = ImageDraw.Draw(big)
    cols = [(70, 92, 40), (86, 108, 48), (112, 126, 58), (126, 120, 66), (58, 80, 36)]
    for _ in range(1500):
        cx = S + rng.random() * S
        cy = S + rng.random() * S
        ln = 5 + rng.random() * 7
        lean = (rng.random() - 0.5) * 4
        col = cols[int(rng.random() * len(cols))]
        draw.line([(cx, cy), (cx + lean, cy - ln)], fill=col, width=2)
    img = crop_center(big)
    return speckle(img, rng, 500, (72, 88, 42), (138, 130, 78), 1, 2)


def tex_floor_tile():
    """Warme Hallenfliesen mit Fase, Fuge und Gebrauchsspur."""
    rng = rng_for(7)
    base = np.array([174.0, 166.0, 148.0])
    grout = np.array([104.0, 98.0, 86.0])
    arr, plate = bevel_grid(base, grout, 128, 10, 8, 0.12, 0.16, rng, 0.15)
    grain = fbm(rng, S, S, [(40, 40, 0.5), (120, 120, 0.5)])
    arr = shade_field(arr, 1.0 + (grain - 0.5) * 0.12)
    stain = np.clip((value_noise(rng, S, S, 6, 6) - 0.64) * 2.0, 0, 0.10)
    arr = arr * (1 - stain[:, :, None]) + np.array([150.0, 138.0, 114.0]) * stain[:, :, None]
    img = to_image(arr)
    img = speckle(img, rng, 650, (142, 134, 116), (192, 184, 166), 1, 3)
    return speckle(img, rng, 110, (120, 112, 96), (156, 148, 130), 2, 4)


def tex_hedge():
    """Dunkles Laub mit Lichtkante je Blattballen."""
    rng = rng_for(8)
    base = np.array([36.0, 54.0, 32.0])
    grain = fbm(rng, S, S, [(20, 20, 0.6), (64, 64, 0.4)])
    arr = shade_field(np.broadcast_to(base, (S, S, 3)).copy(),
                      0.80 + grain * 0.40)
    img = to_image(arr)
    big = tiled_canvas(img)
    draw = ImageDraw.Draw(big)
    dark = (26, 42, 24)
    for _ in range(520):
        cx = S + rng.random() * S
        cy = S + rng.random() * S
        r = 4 + rng.random() * 7
        t = rng.random()
        lo = np.array([44.0, 72.0, 34.0])
        hi = np.array([78.0, 112.0, 50.0])
        if rng.random() < 0.08:
            hi = np.array([104.0, 132.0, 60.0])
        col = tuple(int(lo[i] + (hi[i] - lo[i]) * t) for i in range(3))
        draw.ellipse([cx - r + r * 0.25, cy - r + r * 0.25,
                      cx + r + r * 0.25, cy + r + r * 0.25], fill=dark)
        draw.ellipse([cx - r, cy - r, cx + r, cy + r], fill=col)
        hr = r * 0.45
        hcol = tuple(min(255, int(c * 1.12)) for c in col)
        draw.ellipse([cx - hr - r * 0.25, cy - hr - r * 0.30,
                      cx + hr - r * 0.25, cy + hr - r * 0.30], fill=hcol)
    img = crop_center(big)
    return speckle(img, rng, 500, (34, 54, 32), (92, 116, 54), 1, 3)


def tex_metal():
    """Wellblech mit Rippenlicht, Rostadern und Blechnaehten."""
    rng = rng_for(9)
    base = np.array([124.0, 134.0, 126.0])
    ys, xs = np.mgrid[0:S, 0:S]
    phase = (xs % 64) / 64.0
    prof = 0.5 + 0.5 * np.sin(2 * math.pi * (phase - 0.30))
    rib = 0.78 + 0.34 * np.power(prof, 1.25)
    streak = value_noise(rng, S, S, 56, 5)
    fine = value_noise(rng, S, S, 128, 128)
    arr = shade_field(np.broadcast_to(base, (S, S, 3)).copy(),
                      rib * (0.92 + (streak - 0.5) * 0.16 + (fine - 0.5) * 0.08))
    valley = np.clip((np.abs(phase - 0.85) * 2), 0, 1)
    rust_a = np.clip((streak - 0.60) * 2.6, 0, 1) * (1.0 - valley * 0.55) * 0.55
    arr = arr * (1 - rust_a[:, :, None]) + np.array([140.0, 86.0, 48.0]) * rust_a[:, :, None]
    seam_h = (np.abs(ys - S // 2) <= 3)
    arr = shade_field(arr, np.where(seam_h, 0.68, 1.0))
    seam_hi = (ys == S // 2 + 4) | (ys == S // 2 + 5)
    arr = shade_field(arr, np.where(seam_hi, 1.12, 1.0))
    seam_v = (np.abs(xs - S // 2) <= 2)
    arr = shade_field(arr, np.where(seam_v, 0.78, 1.0))
    img = to_image(arr)
    big = tiled_canvas(img)
    draw = ImageDraw.Draw(big)
    for sx in (64, 192, 320, 448):
        px = S + sx
        py = S + S // 2
        draw.ellipse([px - 5, py - 5, px + 5, py + 5], fill=(96, 104, 100))
        draw.ellipse([px - 2, py - 2, px + 2, py + 2], fill=(150, 158, 152))
    img = crop_center(big)
    return speckle(img, rng, 240, (118, 84, 54), (150, 98, 62), 1, 3)


BUILDERS = [tex_stone, tex_plaster, tex_asphalt, tex_wood, tex_roof,
            tex_brick, tex_grass, tex_floor_tile, tex_hedge, tex_metal]


# ---- Schilder-Atlas (Fortschreibung von tools/gen_signs_atlas.py) ----
SS = 4
ATLAS = 256
SIGN_W, SIGN_H = 128, 32

C = {
    "white": (255, 255, 255), "navy": (23, 58, 107), "red": (226, 0, 26),
    "orange": (232, 119, 34), "charcoal": (36, 38, 40),
    "green": (30, 158, 74), "yellow": (245, 197, 24), "blue": (15, 76, 156),
    "cream": (244, 239, 224), "brown": (74, 56, 38), "aqua": (47, 127, 196),
    "slate": (76, 94, 115), "gold": (232, 185, 62), "sand": (232, 220, 192),
    "teal": (15, 118, 110), "dgreen": (30, 70, 52),
}
FLAT_ORDER = ["white", "navy", "red", "orange", "charcoal", "green",
              "yellow", "blue", "cream", "brown", "aqua", "slate", "gold",
              "sand", "teal", "dgreen"]
MIX_LEVELS = (0.25, 0.5, 0.75)

SIGN_DEFS = [
    ("SIGN_ASYLHEIM_HESEPE", ("ASYLHEIM HESEPE",), "navy", "white", None),
    ("SIGN_SPARKASSE", ("SPARKASSE",), "red", "white", None),
    ("SIGN_BAUMARKT", ("BAUMARKT",), "orange", "charcoal", None),
    ("SIGN_MARKT", ("MARKT",), "green", "white", None),
    ("SIGN_TANKSTELLE", ("TANKSTELLE",), "yellow", "blue", None),
    ("SIGN_SYNAGOGE", ("SYNAGOGE",), "cream", "navy", None),
    ("SIGN_ANMELDUNG", ("ANMELDUNG",), "navy", "gold", None),
    ("SIGN_KUECHE", ("KUECHE",), "cream", "brown", None),
    ("SIGN_DUSCHEN", ("DUSCHEN",), "aqua", "white", None),
    ("SIGN_BERATUNG", ("BERATUNG",), "slate", "white", None),
    ("SIGN_POLIZEI", ("POLIZEI",), "blue", "white", None),
    ("SIGN_WERKSTATT", ("WERKSTATT",), "charcoal", "orange", None),
    ("SIGN_BETTEN", ("BETTEN",), "sand", "brown", None),
    ("SIGN_HEIM_BULLI", ("HEIM-BULLI",), "teal", "white", None),
    ("SIGN_TOR_HESEPE", ("TOR HESEPE",), "dgreen", "yellow", None),
    ("SIGN_PARKEN", ("PARKEN",), "blue", "white", None),
]
SIGN_ICONS = {1: "s_badge", 4: "price", 5: "star", 8: "droplet",
              13: "van", 15: "p_badge"}
SHADE_PRIORITY = ["cream", "yellow", "sand", "aqua", "slate", "orange",
                  "navy", "red", "green", "blue", "teal", "dgreen"]


def darkened(rgb, f=0.60):
    return tuple(int(round(c * f)) for c in rgb)


def mix_color(a, b, t):
    return tuple(int(round(a[i] + (b[i] - a[i]) * t)) for i in range(3))


def sign_font_candidates(here):
    yield Path(os.environ.get("FONT_TTF", ""))
    yield here / "fonts" / "RedHatDisplay-Bold.ttf"
    yield here / "fonts" / "RedHatText-Bold.ttf"
    yield here / "_preview" / "RedHatDisplay-Bold.ttf"
    yield here / "_preview" / "RedHatDisplayVar.ttf"
    yield here.parent / "_preview" / "RedHatDisplay-Bold.ttf"
    yield here.parent / "_preview" / "RedHatDisplayVar.ttf"
    yield here.parent.parent / "_preview" / "RedHatDisplay-Bold.ttf"
    yield here.parent.parent / "_preview" / "RedHatDisplayVar.ttf"
    yield Path(r"C:\Windows\Fonts\segoeuib.ttf")
    yield Path(r"C:\Windows\Fonts\arialbd.ttf")
    yield Path(r"C:\Windows\Fonts\calibrib.ttf")
    yield Path("/usr/share/fonts/truetype/liberation/LiberationSans-Bold.ttf")
    yield Path("/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf")


def find_sign_font(here):
    for path in sign_font_candidates(here):
        if str(path) and Path(path).is_file():
            return Path(path)
    raise SystemExit("Keine fette Schrift gefunden; FONT_TTF setzen.")


def load_font(path, size):
    font = ImageFont.truetype(str(path), size)
    try:
        axes = font.get_variation_axes()
    except Exception:
        axes = []
    if axes:
        try:
            font.set_variation_by_axes([700])
        except Exception:
            pass
    return font


def text_size(draw, text, font):
    box = draw.textbbox((0, 0), text, font=font)
    return box[2] - box[0], box[3] - box[1]


def fit_font_size(draw, lines, path, avail_w, avail_h):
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


def draw_centered(draw, cx, cy, text, font, fill):
    draw.text((cx, cy), text, font=font, fill=fill, anchor="mm")


def draw_badge(draw, box, letter, badge_rgb, letter_rgb, font_path):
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


def render_sign(defn, icon, font_path):
    """Ein Schild mit Doppelrahmen, Schattensaum und Textschatten."""
    _name, lines, bg, fg, _frame = defn
    bg_rgb = C[bg]
    fg_rgb = C[fg]
    shade_rgb = darkened(bg_rgb)
    hi_rgb = mix_color(bg_rgb, (255, 255, 255), 0.20)
    slot_w, slot_h = SIGN_W, SIGN_H
    work = Image.new("RGB", (slot_w * SS, slot_h * SS), bg_rgb)
    draw = ImageDraw.Draw(work)
    w_px = slot_w * SS
    h_px = slot_h * SS
    draw.rectangle([0, 0, w_px - 1, 3 * SS], fill=hi_rgb)
    draw.rectangle([0, h_px - 4 * SS, w_px - 1, h_px - 1], fill=shade_rgb)
    draw.rounded_rectangle(
        [1 * SS, 1 * SS, w_px - 1 * SS - 1, h_px - 1 * SS - 1],
        radius=3 * SS, outline=shade_rgb, width=2 * SS)
    draw.rounded_rectangle(
        [3 * SS, 3 * SS, w_px - 3 * SS - 1, h_px - 3 * SS - 1],
        radius=3 * SS, outline=fg_rgb, width=2 * SS)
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
    avail_w = int((tx1 - tx0) * SS * 0.94)
    avail_h = (slot_h - 13) * SS
    size = fit_font_size(draw, lines, font_path, avail_w, avail_h)
    font = load_font(font_path, size)
    cx = (tx0 + tx1) * SS / 2.0
    cy = slot_h * SS / 2.0
    step = size * 1.22
    for i, line in enumerate(lines):
        ly = cy + (i - (len(lines) - 1) / 2.0) * step
        draw_centered(draw, cx + SS, ly + SS, line, font, shade_rgb)
        draw_centered(draw, cx, ly, line, font, fg_rgb)
    return work.resize((slot_w, slot_h), Image.LANCZOS)


def sign_palette():
    """Gleiche Basis wie gen_signs_atlas; freie Plaetze werden Schattentoene."""
    palette = [C[name] for name in FLAT_ORDER]
    seen = []

    def add(color):
        if color not in palette:
            palette.append(color)

    for idx, defn in enumerate(SIGN_DEFS):
        _name, _lines, bg, fg, _frame = defn
        icon = SIGN_ICONS.get(idx)
        pairs = [(C[fg], C[bg])]
        if icon in ("s_badge", "p_badge"):
            pairs.append((C[bg], C["white"]))
        for a, b in pairs:
            key = frozenset((a, b))
            if key in seen:
                continue
            seen.append(key)
            for t in MIX_LEVELS:
                add(mix_color(a, b, t))
    for name in SHADE_PRIORITY:
        if len(palette) >= COLORS:
            break
        add(darkened(C[name]))
    if len(palette) > COLORS:
        raise SystemExit("Schilderpalette zu gross: %d" % len(palette))
    while len(palette) < COLORS:
        palette.append((0, 0, 0))
    return palette


def map_to_palette(atlas_img, palette):
    pal = np.array(palette, dtype=np.int32)
    px = np.array(atlas_img.convert("RGB"), dtype=np.int32).reshape(-1, 3)
    cache = {}
    out = []
    for pix in px:
        key = (int(pix[0]), int(pix[1]), int(pix[2]))
        hit = cache.get(key)
        if hit is None:
            d = ((pal - pix) ** 2).sum(axis=1)
            hit = int(np.argmin(d))
            cache[key] = hit
        out.append(hit)
    return out


def slot_uv(index):
    col = index % 2
    row = index // 2
    u0 = col * SIGN_W / ATLAS
    v0 = row * SIGN_H / ATLAS
    return (u0, v0, u0 + SIGN_W / ATLAS, v0 + SIGN_H / ATLAS)


def quantize_texture(img512):
    """Auf 128 brechen, leicht weichzeichnen, 64 Farben (FS-Raster).

    Skalierung und Weichzeichnung laufen auf der 3x3-Kachel, damit
    die Filterkerne an den Raendern um die Ecke sehen und die
    fertige 128er-Kachel exakt periodisch bleibt.
    """
    big = tiled_canvas(img512).resize((3 * SIZE, 3 * SIZE), Image.LANCZOS)
    big = big.filter(ImageFilter.GaussianBlur(0.4))
    small = crop_center(big)
    q = small.quantize(colors=COLORS, method=Image.MEDIANCUT,
                       dither=Image.Dither.FLOYDSTEINBERG)
    pal = q.getpalette()[:COLORS * 3]
    pal_arr = np.array(pal, dtype=np.uint8).reshape(COLORS, 3)
    idx = np.array(q, dtype=np.uint8).reshape(SIZE, SIZE)
    rgb = pal_arr[idx]
    return pal_arr, idx, rgb


def seam_score(rgb):
    """Sprung ueber die Kante gegen den staerksten inneren Uebergang.

    Strukturierte Muster (Fugen, Stosszeilen) erzeugen innen ebenso
    grosse Spruenge; eine echte Naht faellt nur auf, wenn der
    Randuebergang alle inneren Uebergaenge deutlich uebertrifft.
    Rueckgabe: wrap_x, wrap_y, max_innen_x, max_innen_y.
    """
    arr = rgb.astype(np.float64)
    step_x = np.abs(np.diff(arr, axis=1)).mean(axis=(0, 2))
    step_y = np.abs(np.diff(arr, axis=0)).mean(axis=(1, 2))
    wrap_x = float(np.abs(arr[:, 0, :] - arr[:, -1, :]).mean())
    wrap_y = float(np.abs(arr[0, :, :] - arr[-1, :, :]).mean())
    return wrap_x, wrap_y, float(step_x.max()), float(step_y.max())


def write_textures_header(path, palettes, indices):
    slot_line = ", ".join("%d %s" % (i, n) for i, n in enumerate(SLOTS))
    out = ["// Erzeugt von tools/build_textures_v3.py - nicht von Hand aendern.",
           "// Vollstaendig rechnerisch erzeugte Texturen (512x512 aufgebaut,",
           "// auf 128x128 gebrochen, 64 Farben je Bild, Floyd-Steinberg).",
           "// Reihenfolge:",
           "// %s." % slot_line,
           "// TEX_SIGN (256x256, Atlas) und TEX_WAND (1024x256) bleiben ausserhalb",
           "// dieser Datei wie bisher.",
           "static const unsigned char kCc0Pal[10][64][3] = {"]
    for pal in palettes:
        out.append("    {" + ",".join("{%d,%d,%d}" % tuple(c) for c in pal) + "},")
    out.append("};")
    out.append("static const unsigned char kCc0Idx[10][16384] = {")
    for idx in indices:
        flat = idx.reshape(-1)
        rows = [",".join(str(int(v)) for v in flat[y * SIZE:(y + 1) * SIZE])
                for y in range(SIZE)]
        out.append("    {" + ",".join(rows) + "},")
    out.append("};")
    path.write_text("\n".join(out) + "\n", encoding="utf-8")


def write_signs_header(path, palette, indices):
    lines = [
        "// Erzeugt von tools/build_textures_v3.py (Schilderteil) - nicht von Hand aendern.",
        "// Schilder-Atlas 256x256: 16 Schilder zu je 128x32,",
        "// 2 Spalten x 8 Reihen, Zeile 0 oben (v=0).",
        "// Format wie textures_embedded.h: 64-Farben-Palette (RGB) plus Index je Pixel.",
        "// Erweiterung zu 32-Bit-Pixeln wie kCc0Pal/kCc0Idx:",
        "//   c = kSignAtlasPal[kSignAtlasIdx[p]]; texChain[p] = texPack(c[0], c[1], c[2]);",
        "// kSignUv je Schild: {u0, v0, u1, v1}, Werte 0..1.",
        "#ifndef SIGNS_EMBEDDED_H",
        "#define SIGNS_EMBEDDED_H",
        "",
        "static const unsigned char kSignAtlasPal[64][3] __attribute__((unused)) = {",
    ]
    for i in range(0, COLORS, 8):
        chunk = palette[i:i + 8]
        lines.append("    " + ", ".join("{%d,%d,%d}" % c for c in chunk) + ",")
    lines.append("};")
    lines.append("static const unsigned char kSignAtlasIdx[65536] __attribute__((unused)) = {")
    for y in range(ATLAS):
        row = indices[y * ATLAS:(y + 1) * ATLAS]
        lines.append("    " + ",".join(str(int(v)) for v in row) + ",")
    lines.append("};")
    lines.append("")
    lines.append("enum SignSlot {")
    for i, defn in enumerate(SIGN_DEFS):
        text = " / ".join(defn[1])
        lines.append("    %s = %d, // %s" % (defn[0], i, text))
    lines.append("    SIGN_COUNT = %d" % len(SIGN_DEFS))
    lines.append("};")
    lines.append("")
    lines.append("static const float kSignUv[SIGN_COUNT][4] __attribute__((unused)) = {")
    for i in range(len(SIGN_DEFS)):
        u0, v0, u1, v1 = slot_uv(i)
        lines.append("    {%.3ff, %.3ff, %.3ff, %.3ff}," % (u0, v0, u1, v1))
    lines.append("};")
    lines.append("")
    lines.append("#endif // SIGNS_EMBEDDED_H")
    path.write_text("\n".join(lines) + "\n", encoding="utf-8")


def parse_textures_header(path):
    text = Path(path).read_text(encoding="utf-8", errors="replace")
    pal_m = re.search(r"kCc0Pal\[10\]\[64\]\[3\]\s*=\s*\{(.*?)\n\};", text, re.S)
    idx_m = re.search(r"kCc0Idx\[10\]\[16384\]\s*=\s*\{(.*?)\n\};", text, re.S)
    if not pal_m or not idx_m:
        raise SystemExit("Header-Aufbau nicht lesbar: %s" % path)
    pal = np.array(re.findall(r"\{(\d+),(\d+),(\d+)\}", pal_m.group(1)),
                   dtype=np.int64).reshape(10, COLORS, 3)
    idx = np.array([int(v) for v in re.findall(r"\d+", idx_m.group(1))],
                   dtype=np.int64).reshape(10, SIZE * SIZE)
    return pal, idx


def parse_signs_header(path):
    text = Path(path).read_text(encoding="utf-8", errors="replace")
    pal_m = re.search(r"kSignAtlasPal\[64\]\[3\][^=]*=\s*\{(.*?)\n\};", text, re.S)
    idx_m = re.search(r"kSignAtlasIdx\[65536\][^=]*=\s*\{(.*?)\n\};", text, re.S)
    if not pal_m or not idx_m:
        raise SystemExit("Schilder-Aufbau nicht lesbar: %s" % path)
    pal = np.array(re.findall(r"\{(\d+),(\d+),(\d+)\}", pal_m.group(1)),
                   dtype=np.int64).reshape(COLORS, 3)
    idx = np.array([int(v) for v in re.findall(r"\d+", idx_m.group(1))],
                   dtype=np.int64).reshape(ATLAS * ATLAS)
    return pal, idx


def verify_files(tex_path, sign_path, main_path):
    """Strukturpruefung gegen den Vertrag aus main_ps2.cpp."""
    ok = True

    def check(cond, msg):
        nonlocal ok
        print(("OK   " if cond else "FEHL ") + msg)
        ok = ok and cond

    tex_text = Path(tex_path).read_text(encoding="utf-8", errors="replace")
    check("kCc0Pal[10][64][3]" in tex_text, "kCc0Pal Deklaration 10x64x3")
    check("kCc0Idx[10][16384]" in tex_text, "kCc0Idx Deklaration 10x16384")
    pal, idx = parse_textures_header(tex_path)
    check(pal.shape == (10, 64, 3), "Palettenform %s" % (pal.shape,))
    check(idx.shape == (10, 16384), "Indexform %s" % (idx.shape,))
    check(int(pal.min()) >= 0 and int(pal.max()) <= 255, "Palettenwerte 0..255")
    check(int(idx.min()) >= 0 and int(idx.max()) <= 63, "Indizes 0..63")
    for i, name in enumerate(SLOTS):
        used = len(np.unique(idx[i]))
        print("slot %2d %-14s Farben=%2d  Naht x=%.2f y=%.2f (max innen x=%.2f y=%.2f)"
              % (i, name, used, *seam_score(pal[i][idx[i].reshape(SIZE, SIZE)])))
        check(used >= 16, "slot %s Farbpalette genutzt (%d)" % (name, used))
    if sign_path:
        sign_text = Path(sign_path).read_text(encoding="utf-8", errors="replace")
        check("kSignAtlasPal[64][3]" in sign_text, "kSignAtlasPal Deklaration")
        check("kSignAtlasIdx[65536]" in sign_text, "kSignAtlasIdx Deklaration")
        check("kSignUv[SIGN_COUNT][4]" in sign_text, "kSignUv Deklaration")
        spal, sidx = parse_signs_header(sign_path)
        check(int(sidx.min()) >= 0 and int(sidx.max()) <= 63, "Schilder Indizes 0..63")
        for i, defn in enumerate(SIGN_DEFS):
            check(defn[0] in sign_text, "Enum %s vorhanden" % defn[0])
        uv_vals = re.findall(r"\{([\d.]+)f,\s*([\d.]+)f,\s*([\d.]+)f,\s*([\d.]+)f\}",
                             sign_text)
        check(len(uv_vals) == 16, "16 UV-Zeilen (%d)" % len(uv_vals))
        for i, uv in enumerate(uv_vals):
            got = tuple(float(v) for v in uv)
            want = slot_uv(i)
            check(all(abs(g - w) < 0.001 for g, w in zip(got, want)),
                  "UV %s" % SIGN_DEFS[i][0])
    if main_path:
        main_text = Path(main_path).read_text(encoding="utf-8", errors="replace")
        for sym in ("kCc0Pal", "kCc0Idx", "kSignAtlasPal", "kSignAtlasIdx",
                    "kSignUv", "TEX_STONE", "TEX_BRICK", "TEX_FLOOR_TILE",
                    "TEX_METAL", "TEX_COUNT = 13"):
            check(sym in main_text, "main_ps2.cpp nutzt %s" % sym)
    print("VERIFY %s" % ("OK" if ok else "FEHLER"))
    return ok


def contact_sheet(before_pal, before_idx, after_imgs, before_signs_img,
                  after_signs_img, out_path, here):
    """VOR/NACH je Slot plus 2x2-Kachelprobe, dazu beide Schilderatlanten."""
    disp = 256
    label_w = 196
    gap = 12
    margin = 16
    head_h = 36
    row_h = disp + 10
    signs_h = 2 * ATLAS + 56
    width = margin * 2 + label_w + gap + disp + gap + disp + gap + 2 * disp
    height = margin * 2 + head_h + 10 * row_h + signs_h + 20
    sheet = Image.new("RGB", (width, height), (24, 24, 26))
    draw = ImageDraw.Draw(sheet)
    font_path = find_sign_font(here)
    f_title = load_font(font_path, 24)
    f_label = load_font(font_path, 20)
    f_small = load_font(font_path, 17)
    x_label = margin
    x_before = margin + label_w + gap
    x_after = x_before + disp + gap
    x_tile = x_after + disp + gap
    y = margin
    draw.text((x_before, y), "VOR (v2)", font=f_title, fill=(235, 235, 235))
    draw.text((x_after, y), "NACH (v3)", font=f_title, fill=(235, 235, 235))
    draw.text((x_tile, y), "NACH 2x2 Kachelprobe", font=f_title, fill=(235, 235, 235))
    y += head_h
    descs = ["Kopfstein / Gehweg", "Hallenputz", "Asphalt Strasse",
             "Holz Bretter", "Dachziegel", "Klinker Bramsche/Hesepe",
             "Gras", "Hallenfliesen", "Hecke / Laub", "Wellblech Container"]
    for i, name in enumerate(SLOTS):
        before_rgb = before_pal[i][before_idx[i].reshape(SIZE, SIZE)]
        before_img = Image.fromarray(before_rgb.astype(np.uint8)).resize(
            (disp, disp), Image.NEAREST)
        sheet.paste(before_img, (x_before, y))
        sheet.paste(after_imgs[i].resize((disp, disp), Image.NEAREST),
                    (x_after, y))
        tile = Image.new("RGB", (disp, disp))
        for ty in range(2):
            for tx in range(2):
                tile.paste(after_imgs[i].resize((disp // 2, disp // 2),
                                                 Image.NEAREST),
                           (tx * disp // 2, ty * disp // 2))
        sheet.paste(tile, (x_tile, y))
        ly = y + disp // 2 - 30
        draw.text((x_label, ly), "%d %s" % (i, name), font=f_label,
                  fill=(240, 240, 240))
        draw.text((x_label, ly + 26), descs[i], font=f_small, fill=(170, 170, 170))
        y += row_h
    y += 8
    draw.text((x_before, y), "Schilder VOR", font=f_title, fill=(235, 235, 235))
    draw.text((x_after + 180, y), "Schilder NACH (v3)", font=f_title,
              fill=(235, 235, 235))
    y += head_h
    sheet.paste(before_signs_img.resize((2 * ATLAS, 2 * ATLAS), Image.NEAREST),
                (x_before, y))
    sheet.paste(after_signs_img.resize((2 * ATLAS, 2 * ATLAS), Image.NEAREST),
                (x_after + 180, y))
    out_path = Path(out_path)
    out_path.parent.mkdir(parents=True, exist_ok=True)
    sheet.save(out_path)
    print("wrote %s %d bytes (%dx%d)" % (out_path, out_path.stat().st_size,
                                         sheet.size[0], sheet.size[1]))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("project", nargs="?", default=None,
                        help="Projektordner (Vorgabe: Ordner dieses Skripts)")
    parser.add_argument("--no-signs", action="store_true",
                        help="Schilder-Atlas nicht miterneuern")
    parser.add_argument("--verify", action="store_true",
                        help="nach dem Schreiben Strukturpruefung laufen lassen")
    parser.add_argument("--contact-sheet", default=None, help="Zielpfad Kontaktblatt")
    parser.add_argument("--before-textures", default=None,
                        help="alter textures_embedded_v2.h Stand fuer das Blatt")
    parser.add_argument("--before-signs", default=None,
                        help="alter signs_embedded.h Stand fuer das Blatt")
    args = parser.parse_args()
    here = (Path(args.project) if args.project
            else Path(__file__).resolve().parent.parent)
    tex_target = here / "textures_embedded_v2.h"
    sign_target = here / "signs_embedded.h"

    palettes = []
    indices = []
    after_imgs = []
    for i, build in enumerate(BUILDERS):
        img512 = build()
        pal, idx, rgb = quantize_texture(img512)
        palettes.append(pal)
        indices.append(idx)
        after_imgs.append(Image.fromarray(rgb))
        wx, wy, ix, iy = seam_score(rgb)
        print("slot %2d %-14s Farben=%2d Naht x=%.2f y=%.2f maxinnen x=%.2f y=%.2f"
              % (i, SLOTS[i], len(np.unique(idx)), wx, wy, ix, iy))
    write_textures_header(tex_target, palettes, indices)
    print("wrote %s %d bytes" % (tex_target, tex_target.stat().st_size))

    after_signs_img = None
    if not args.no_signs:
        font_path = find_sign_font(here)
        print("Schilder-Schrift: %s" % font_path)
        atlas = Image.new("RGB", (ATLAS, ATLAS), C["charcoal"])
        for i, defn in enumerate(SIGN_DEFS):
            tile = render_sign(defn, SIGN_ICONS.get(i), font_path)
            atlas.paste(tile, ((i % 2) * SIGN_W, (i // 2) * SIGN_H))
        palette = sign_palette()
        sidx = map_to_palette(atlas, palette)
        write_signs_header(sign_target, palette, sidx)
        pal_arr = np.array(palette, dtype=np.uint8)
        after_signs_img = Image.fromarray(pal_arr[np.array(sidx).reshape(ATLAS, ATLAS)])
        print("wrote %s %d bytes (Schilderpalette %d belegt)"
              % (sign_target, sign_target.stat().st_size,
                 len(set(sidx))))

    if args.contact_sheet:
        if not args.before_textures or not args.before_signs or after_signs_img is None:
            raise SystemExit("--contact-sheet braucht --before-textures, "
                             "--before-signs und Schilder (ohne --no-signs)")
        bpal, bidx = parse_textures_header(args.before_textures)
        spal, sidx = parse_signs_header(args.before_signs)
        bsigns = Image.fromarray(spal[sidx.reshape(ATLAS, ATLAS)].astype(np.uint8))
        contact_sheet(bpal, bidx, after_imgs, bsigns, after_signs_img,
                      args.contact_sheet, here)

    if args.verify:
        ok = verify_files(tex_target,
                          None if args.no_signs else sign_target,
                          here / "main_ps2.cpp")
        if not ok:
            sys.exit(1)


if __name__ == "__main__":
    main()
