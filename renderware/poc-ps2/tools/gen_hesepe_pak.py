#!/usr/bin/env python3
"""Generate HESEPE.PAK: the disc-streamed Hesepe data pack.

Contents (all consumed at runtime by main_ps2.cpp):
  * Per-section detail geometry (128-m sections over the OSM world,
    same raster as the engine's updateSections): pitched roofs,
    gables, chimneys, glowing windows, doors, porches, garden
    fences, hedges, driveway pads with parked HD cars, garden
    trees/bushes/bins for every OSM house (typ 7 in village_data.h),
    plus roadside reflector posts, hedgerows, trees and sidewalk
    slabs along the OSM road segments. The engine streams the
    3x3 sections around the player from this file into a reserved
    box/mesh window (no restart, no portal).
  * 30 composed radio tracks (10 per sender: HESEPE LO-FI FM,
    BRAMSCHE DORF-FUNK, NACHTSCHICHT SYNTH), 22050 Hz/mono/16-bit
    PCM, rendered here with numpy (chords, bass, melody, drums).
    The audio thread loads them sender-wise from disc.

Format (little-endian, all offsets absolute):
  header: "HSPK", u32 version=1, u32 secCols=34, u32 secRows=25,
          u32 trackCount, u32 audioDirOffset, u32 totalRecords
  index:  secCols*secRows x {u32 offset, u32 bytes} (0,0 = empty)
  section blob: u32 count, then records:
    kind 0 box:  u8=0, f32 cen[3], f32 ax0[3], ax1[3], ax2[3],
                 f32 hx,hy,hz, u8 r,g,b, u8 pattern, u8 glow,
                 i8 texTop, i8 texSide
    kind 1 mesh: u8=1, u8 meshId, u8 tr,tg,tb,
                 f32 x,y,z,yaw,sx,sy,sz,maxDist
  audio dir: trackCount x {u32 offset, u32 samples, u8 sender, u8 pad[3]}
  audio data: int16 LE samples per track

Usage: python3 tools/gen_hesepe_pak.py [--out HESEPE.PAK]
"""
import argparse
import math
import os
import re
import struct
import sys

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
POC = os.path.dirname(HERE)
SEC_SIZE = 128.0
SEC_COLS, SEC_ROWS = 34, 25
WORLD_MIN_X, WORLD_MIN_Y = -1740.0, -1707.0
SR = 22050
MESH_OAK_HD, MESH_PINE_HD = 40, 41
MESH_CAR_SEDAN_HD, MESH_CAR_HATCH_HD = 37, 39
MESH_BUSH, MESH_TRASH_BIN = 6, 26
TEX_STONE, TEX_ASPHALT, TEX_HEDGE = 0, 2, 8
MAX_PER_SECTION = 800


def sec_of(x, y):
    sx = min(SEC_COLS - 1, max(0, int((x - WORLD_MIN_X) / SEC_SIZE)))
    sy = min(SEC_ROWS - 1, max(0, int((y - WORLD_MIN_Y) / SEC_SIZE)))
    return sx + sy * SEC_COLS


def parse_village(path):
    txt = open(path, encoding="utf-8").read()
    houses = []
    m = re.search(r"kVillageBuildings\[\] = \{(.*?)\n\};", txt, re.S)
    for line in m.group(1).splitlines():
        hm = re.search(
            r'\{"([^"]+)",\s*(-?\d+),\s*(-?[\d.]+)f,\s*(-?[\d.]+)f,\s*'
            r'(-?[\d.]+)f,\s*(-?[\d.]+)f,\s*(-?\d+),\s*(\d+),\s*(\d+),\s*'
            r'(\d+),\s*(\d+),\s*(\d+),\s*(\d+),\s*(-?\d+),\s*(-?[\d.]+)f,\s*'
            r'(-?[\d.]+)f,\s*(-?[\d.]+)f,\s*(-?[\d.]+)f,\s*(-?[\d.]+)f,\s*'
            r'(-?[\d.]+)f\}', line)
        if not hm:
            continue
        g = hm.groups()
        houses.append({
            "id": g[0], "typ": int(g[1]), "x": float(g[2]), "y": float(g[3]),
            "w": float(g[4]), "d": float(g[5]), "tuerNord": int(g[6]),
            "wr": int(g[7]), "wg": int(g[8]), "wb": int(g[9]),
            "sr": int(g[10]), "sg": int(g[11]), "sb": int(g[12]),
            "yaw": float(g[18]), "hoehe": float(g[19]),
        })
    roads = []
    m = re.search(r"kOsmRoadSegs\[\] = \{(.*?)\n\};", txt, re.S)
    for line in m.group(1).splitlines():
        rm = re.search(r"\{(-?[\d.]+)f,\s*(-?[\d.]+)f,\s*(-?[\d.]+)f,\s*"
                       r"(-?[\d.]+)f,\s*(\d+)\}", line)
        if rm:
            g = rm.groups()
            roads.append((float(g[0]), float(g[1]), float(g[2]),
                          float(g[3]), int(g[4])))
    return houses, roads


class Rec:
    __slots__ = ("kind", "data", "x", "y", "prio")

    def __init__(self, kind, data, x, y, prio):
        self.kind, self.data, self.x, self.y, self.prio = kind, data, x, y, prio


def box_rec(cen, ax0, ax1, ax2, half, col, pattern=0, glow=0,
            tex_top=-1, tex_side=-1, prio=1):
    data = struct.pack("<B", 0)
    data += struct.pack("<12f", *(list(cen) + list(ax0) + list(ax1) + list(ax2)))
    data += struct.pack("<3f", *half)
    data += bytes([col[0] & 255, col[1] & 255, col[2] & 255, pattern & 255,
                   glow & 255])
    data += struct.pack("<bb", tex_top, tex_side)
    return Rec(0, data, cen[0], cen[1], prio)


def mesh_rec(mesh_id, x, y, z, yaw, sx, sy, sz, tint, max_dist=120.0, prio=3):
    data = struct.pack("<BB", 1, mesh_id) + bytes(tint)
    data += struct.pack("<8f", x, y, z, yaw, sx, sy, sz, max_dist)
    return Rec(1, data, x, y, prio)


def house_records(h, road_pt, rng):
    """Detail records for one OSM house (typ 7), matching the static
    wall box the engine builds (wallH formula and yaw axes)."""
    recs = []
    x, y, w, d, yaw = h["x"], h["y"], h["w"], h["d"], h["yaw"]
    wall_h = h["hoehe"] * 1.35 if h["hoehe"] > 0.5 else 5.8
    wall_h = max(wall_h, 6.5 if w * d >= 120.0 else 5.8)
    cy, sy = math.cos(yaw), math.sin(yaw)
    a0 = (cy, sy, 0.0)
    a1 = (-sy, cy, 0.0)

    def pt(off0, off1, z):
        return (x + a0[0] * off0 + a1[0] * off1,
                y + a0[1] * off0 + a1[1] * off1, z)

    f = 1.0
    if road_pt is not None:
        dot = (road_pt[0] - x) * a1[0] + (road_pt[1] - y) * a1[1]
        f = 1.0 if dot >= 0 else -1.0
    roof_c = (h["sr"], h["sg"], h["sb"])
    wall_dark = (h["wr"] * 70 // 100, h["wg"] * 70 // 100, h["wb"] * 70 // 100)
    rise = min(3.2, max(1.2, d * 0.32))
    eave_z = wall_h + 0.55
    ridge_z = eave_z + rise
    slope_len = math.hypot(d / 2.0 + 0.3, rise)
    ct, st = (d / 2.0 + 0.3) / slope_len, rise / slope_len
    for sgn in (1.0, -1.0):
        off = sgn * ((d / 2.0 + 0.3) * 0.5)
        cen = pt(0.0, off, eave_z + rise * 0.5)
        if sgn > 0:
            ax0 = a0
            ax1 = (a1[0] * ct, a1[1] * ct, -st)
            ax2 = (a1[0] * st, a1[1] * st, ct)
        else:
            ax0 = (-a0[0], -a0[1], 0.0)
            ax1 = (-a1[0] * ct, -a1[1] * ct, -st)
            ax2 = (-a1[0] * st, -a1[1] * st, ct)
        recs.append(box_rec(cen, ax0, ax1, ax2,
                            (w / 2.0 + 0.25, slope_len * 0.5, 0.07),
                            roof_c, pattern=4, prio=0))
    recs.append(box_rec(pt(0.0, 0.0, ridge_z + 0.04), a0, a1, (0, 0, 1),
                        (w / 2.0 + 0.3, 0.13, 0.09),
                        tuple(c * 78 // 100 for c in roof_c), prio=0))
    for sgn in (1.0, -1.0):
        cen = pt(sgn * (w / 2.0 - 0.10), 0.0, eave_z + rise * 0.42)
        recs.append(box_rec(cen, a0, a1, (0, 0, 1),
                            (0.09, d / 2.0 - 0.12, rise * 0.46),
                            wall_dark, prio=0))
    ch_off = rng.uniform(-0.28, 0.28) * w
    recs.append(box_rec(pt(ch_off, 0.0, ridge_z + 0.38), a0, a1, (0, 0, 1),
                        (0.27, 0.27, 0.55), (150, 92, 74), pattern=6, prio=0))
    recs.append(box_rec(pt(ch_off, 0.0, ridge_z + 0.97), a0, a1, (0, 0, 1),
                        (0.36, 0.36, 0.06), (120, 116, 108), prio=0))
    door_off = rng.uniform(-0.25, 0.25) * w
    nw = max(1, int(w / 3.0))
    for side in (f, -f):
        for i in range(nw):
            off = -w / 2.0 + (i + 0.5) * (w / max(1, nw))
            if side == f and abs(off - door_off) < 0.95:
                continue
            for wz in ((1.65,) if side < 0 or wall_h < 6.2 else (1.65, 4.25)):
                cen = pt(off, side * (d / 2.0 + 0.04), wz)
                recs.append(box_rec(cen, a0, a1, (0, 0, 1),
                                    (0.55, 0.05, 0.62), (255, 196, 105),
                                    glow=1, prio=0))
    recs.append(box_rec(pt(door_off, f * (d / 2.0 + 0.04), 1.05), a0, a1,
                        (0, 0, 1), (0.48, 0.06, 1.02), (92, 64, 42), prio=0))
    recs.append(box_rec(pt(door_off, f * (d / 2.0 + 0.42), 0.07), a0, a1,
                        (0, 0, 1), (0.62, 0.34, 0.07), (150, 146, 136), prio=1))
    recs.append(box_rec(pt(door_off, f * (d / 2.0 + 0.30), 2.32), a0, a1,
                        (0, 0, 1), (0.68, 0.30, 0.05), roof_c, prio=1))
    fence_off = f * (d / 2.0 + 2.3)
    x0f, x1f = -w / 2.0 - 1.2, w / 2.0 + 1.2
    npost = max(2, int((x1f - x0f) / 1.8))
    for i in range(npost + 1):
        off = x0f + (x1f - x0f) * i / npost
        if abs(off - door_off) < 0.75:
            continue
        recs.append(box_rec(pt(off, fence_off, 0.55), a0, a1, (0, 0, 1),
                            (0.055, 0.055, 0.55), (112, 88, 58), prio=1))
    segs = []
    cur = x0f
    for edge in (door_off - 0.8, door_off + 0.8):
        if cur < edge - 0.3:
            segs.append((cur, edge))
        cur = max(cur, edge)
    if cur < x1f - 0.3:
        segs.append((cur, x1f))
    for (s0, s1) in segs:
        for rz in (0.78, 0.46):
            recs.append(box_rec(pt((s0 + s1) * 0.5, fence_off, rz), a0, a1,
                                (0, 0, 1), ((s1 - s0) * 0.5, 0.03, 0.05),
                                (126, 100, 66), prio=1))
    for sgn in (1.0, -1.0):
        off0 = sgn * (w / 2.0 + 0.7)
        nseg = max(1, int(d / 2.2))
        for i in range(nseg):
            if rng.random() < 0.22:
                continue
            off1 = -d / 2.0 + (i + 0.5) * (d / nseg)
            recs.append(box_rec(pt(off0, off1, 0.52), a0, a1, (0, 0, 1),
                                (0.24, 1.05, 0.52), (54, 94, 46),
                                tex_side=TEX_HEDGE, prio=2))
    tdir = -f
    tx, ty, _tz = pt(rng.uniform(-1, 1) * (w / 2.0 + 1.4),
                     tdir * (d / 2.0 + 2.6), 0.0)
    if rng.random() < 0.45:
        ts = rng.uniform(1.65, 2.0)
        recs.append(mesh_rec(MESH_PINE_HD, tx, ty, 0.0, rng.uniform(0, 6.28),
                             ts * 0.82, ts * 0.82, ts, (104, 116, 98), prio=3))
    else:
        ts = rng.uniform(1.85, 2.15)
        recs.append(mesh_rec(MESH_OAK_HD, tx, ty, 0.0, rng.uniform(0, 6.28),
                             ts * 0.82, ts * 0.82, ts, (107, 121, 98), prio=3))
    for sgn in (1.0, -1.0):
        bx, by, _bz = pt(sgn * (w / 2.0 - 0.4), f * (d / 2.0 + 0.55), 0.0)
        recs.append(mesh_rec(MESH_BUSH, bx, by, 0.0, rng.uniform(0, 6.28),
                             1.5, 1.5, 1.25, (104, 128, 92), prio=3))
    if rng.random() < 0.35:
        bx, by, _bz = pt(door_off + 1.1, fence_off + f * 0.35, 0.0)
        recs.append(mesh_rec(MESH_TRASH_BIN, bx, by, 0.0, rng.uniform(0, 6.28),
                             1.0, 1.0, 1.0, (128, 128, 128), prio=3))
    if rng.random() < 0.22:
        coff = w * 0.26
        cen = pt(coff, f * (d / 2.0 + 1.9), 0.02)
        recs.append(box_rec(cen, a0, a1, (0, 0, 1), (1.35, 2.7, 0.05),
                            (122, 122, 120), tex_top=TEX_ASPHALT, prio=2))
        car_dir = (a1[0] * f, a1[1] * f)
        cyaw = math.atan2(car_dir[1], car_dir[0])
        tint = [(150, 150, 162), (172, 140, 130), (138, 162, 150),
                (182, 172, 150)][int(rng.integers(0, 4))]
        mid = MESH_CAR_SEDAN_HD if rng.random() < 0.6 else MESH_CAR_HATCH_HD
        recs.append(mesh_rec(mid, cen[0], cen[1], 0.05, cyaw,
                             0.87, 1.07, 1.0, tint, max_dist=135.0, prio=3))
    return recs


ROAD_W = {0: 7.5, 1: 6.0, 2: 5.5, 3: 3.5, 4: 2.5, 5: 1.8}


def road_records(road, rng):
    """Reflector posts, hedgerows, trees, sidewalk slabs per segment."""
    recs = []
    x1, y1, x2, y2, kl = road
    dx, dy = x2 - x1, y2 - y1
    length = math.hypot(dx, dy)
    if length < 4.0 or kl > 3:
        return recs
    ux, uy = dx / length, dy / length
    nx, ny = -uy, ux
    ax0 = (ux, uy, 0.0)
    ax1 = (nx, ny, 0.0)
    half_w = ROAD_W.get(kl, 5.5) * 0.5
    # reflector posts every ~15 m, alternating sides
    n = max(1, int(length / 15.0))
    for i in range(n):
        t = (i + 0.5) / n
        s = 1.0 if i % 2 == 0 else -1.0
        cx = x1 + dx * t + nx * s * (half_w + 0.7)
        cy = y1 + dy * t + ny * s * (half_w + 0.7)
        recs.append(box_rec((cx, cy, 0.45), ax0, ax1, (0, 0, 1),
                            (0.06, 0.06, 0.45), (235, 235, 230), prio=2))
        if i % 3 == 2:
            recs.append(box_rec((cx, cy, 0.88), ax0, ax1, (0, 0, 1),
                                (0.065, 0.065, 0.11), (205, 55, 45), prio=2))
    # hedgerow segments offset from the road (seeded gaps)
    n = max(1, int(length / 9.0))
    for i in range(n):
        if rng.random() < 0.3:
            continue
        t = (i + 0.5) / n
        s = 1.0 if rng.random() < 0.5 else -1.0
        cx = x1 + dx * t + nx * s * (half_w + 2.4)
        cy = y1 + dy * t + ny * s * (half_w + 2.4)
        recs.append(box_rec((cx, cy, 0.45), ax0, ax1, (0, 0, 1),
                            (4.2, 0.38, 0.45), (56, 96, 48),
                            tex_side=TEX_HEDGE, prio=2))
    # roadside trees every ~45 m (seeded)
    n = max(0, int(length / 45.0))
    for i in range(n):
        if rng.random() < 0.55:
            continue
        t = (i + 0.5) / max(1, n) + rng.uniform(-0.06, 0.06)
        s = 1.0 if rng.random() < 0.5 else -1.0
        cx = x1 + dx * t + nx * s * (half_w + 3.6)
        cy = y1 + dy * t + ny * s * (half_w + 3.6)
        if rng.random() < 0.5:
            ts = rng.uniform(1.65, 2.0)
            recs.append(mesh_rec(MESH_PINE_HD, cx, cy, 0.0,
                                 rng.uniform(0, 6.28), ts * 0.82, ts * 0.82,
                                 ts, (104, 116, 98), prio=3))
        else:
            ts = rng.uniform(1.85, 2.15)
            recs.append(mesh_rec(MESH_OAK_HD, cx, cy, 0.0,
                                 rng.uniform(0, 6.28), ts * 0.82, ts * 0.82,
                                 ts, (107, 121, 98), prio=3))
    # sidewalk slabs for higher-class short segments near the village
    if kl <= 1 and length < 90.0:
        n = max(1, int(length / 6.0))
        for s in (1.0, -1.0):
            for i in range(n):
                t = (i + 0.5) / n
                cx = x1 + dx * t + nx * s * (half_w + 0.85)
                cy = y1 + dy * t + ny * s * (half_w + 0.85)
                recs.append(box_rec((cx, cy, 0.03), ax0, ax1, (0, 0, 1),
                                    (2.9, 0.8, 0.05), (168, 160, 140),
                                    pattern=4, tex_top=TEX_STONE, prio=2))
    return recs


# ---------------------------------------------------------------- audio
MINOR = [0, 2, 3, 5, 7, 8, 10]


def _midi_freq(m):
    return 440.0 * (2.0 ** ((m - 69) / 12.0))


def _tone(out, t0, dur, freq, amp, harmonics, decay=4.0, attack=0.01):
    n0 = int(t0 * SR)
    n = int(dur * SR)
    if n0 >= len(out) or n <= 0:
        return
    n = min(n, len(out) - n0)
    t = np.arange(n) / SR
    env = (1.0 - np.exp(-decay * t)) * np.exp(-decay * 0.55 * t)
    a = min(n, max(1, int(attack * SR)))
    if a > 1:
        env[:a] *= np.linspace(0.0, 1.0, a)
    sig = np.zeros(n)
    for mult, ha in harmonics:
        sig += ha * np.sin(2.0 * math.pi * freq * mult * t)
    out[n0:n0 + n] += amp * env * sig


def _noise(out, t0, dur, amp, rng, smooth=1):
    n0 = int(t0 * SR)
    n = int(dur * SR)
    if n0 >= len(out) or n <= 0:
        return
    n = min(n, len(out) - n0)
    sig = rng.standard_normal(n)
    if smooth > 1:
        sig = np.convolve(sig, np.ones(smooth) / smooth, mode="same")
    env = np.exp(-3.0 * np.arange(n) / SR)
    out[n0:n0 + n] += amp * env * sig


def _kick(out, t0, amp, rng):
    n0 = int(t0 * SR)
    n = int(0.14 * SR)
    if n0 >= len(out):
        return
    n = min(n, len(out) - n0)
    t = np.arange(n) / SR
    f = 45.0 + 85.0 * np.exp(-t * 30.0)
    ph = 2.0 * math.pi * np.cumsum(f) / SR
    out[n0:n0 + n] += amp * np.sin(ph) * np.exp(-t * 18.0)
    _noise(out, t0, 0.03, amp * 0.25, rng, smooth=2)


def render_track(sender, seed, dur_s):
    rng = np.random.default_rng(seed)
    out = np.zeros(int(dur_s * SR) + SR)
    tempo = {1: rng.uniform(70, 78), 2: rng.uniform(94, 100),
             3: rng.uniform(102, 108)}[sender]
    beat = 60.0 / tempo
    root_midi = int(rng.integers(45, 53))  # A2..F3 area
    # chord progression in scale degrees, seeded per track
    progs = [[0, 5, 3, 4], [0, 3, 5, 4], [0, 4, 5, 3], [0, 5, 4, 3],
             [0, 2, 5, 4]]
    prog = progs[int(rng.integers(0, len(progs)))]
    minor_mode = sender != 2

    def chord_freqs(deg):
        base = MINOR[deg % 7] + 12 * (deg // 7)
        if minor_mode:
            return root_midi + 12 + base
        return root_midi + base

    def chord_tones(deg, octave=0):
        b = chord_freqs(deg) + 12 * octave
        iv = [0, 3, 7, 10] if minor_mode else [0, 4, 7, 11]
        return [_midi_freq(b + i) for i in iv]

    def scale_freq(deg, octave=1):
        return _midi_freq(root_midi + 12 * octave + MINOR[deg % 7]
                          + 12 * (deg // 7))

    bars = int(dur_s / (beat * 4)) + 1
    mel_deg = int(rng.integers(2, 6))
    for bar in range(bars):
        deg = prog[bar % len(prog)]
        t_bar = bar * beat * 4
        tones = chord_tones(deg)
        bass_f = _midi_freq(chord_freqs(deg) - 12)
        if sender == 1:  # LO-FI: pad stabs, soft groove, sparse melody
            for f in tones[:3]:
                _tone(out, t_bar, beat * 3.2, f, 0.16,
                      [(1, 1.0), (2, 0.35)], decay=1.6, attack=0.06)
            for bt, amp in ((0, 0.5), (2, 0.42)):
                _kick(out, t_bar + bt * beat, amp * 0.7, rng)
                _tone(out, t_bar + bt * beat, beat * 0.9, bass_f, 0.30,
                      [(1, 1.0), (2, 0.2)], decay=2.2)
            _tone(out, t_bar + 3.5 * beat, beat * 0.8, bass_f, 0.22,
                  [(1, 1.0)], decay=2.0)
            for step in range(8):
                _noise(out, t_bar + step * beat * 0.5, 0.05,
                       0.10 if step % 2 else 0.16, rng, smooth=1)
            for bt in (1, 3):
                _noise(out, t_bar + bt * beat, 0.14, 0.30, rng, smooth=3)
            # melody: random walk on the minor pentatonic-ish scale
            for step in range(8):
                if rng.random() < 0.42:
                    mel_deg += int(rng.integers(-2, 3))
                    mel_deg = max(0, min(9, mel_deg))
                    f = scale_freq(mel_deg, 1)
                    _tone(out, t_bar + step * beat * 0.5, beat * 0.55, f,
                          0.20, [(1, 1.0), (2, 0.25), (3, 0.12)], decay=3.0)
                    _tone(out, t_bar + step * beat * 0.5, beat * 0.55,
                          f * 1.003, 0.06, [(1, 1.0)], decay=3.0)
        elif sender == 2:  # DORF-FUNK: octave bass, stabs, 16th hats
            for step in range(16):
                t_s = t_bar + step * beat * 0.25
                oct_up = step % 4 == 2
                f = bass_f * (2.0 if oct_up else 1.0)
                _tone(out, t_s, beat * 0.24, f, 0.34,
                      [(1, 1.0), (3, 0.30)], decay=7.0, attack=0.004)
                _noise(out, t_s, 0.03, 0.13 if step % 2 else 0.07, rng,
                       smooth=1)
            for bt in range(4):
                _kick(out, t_bar + bt * beat, 0.62, rng)
            for bt in (1, 3):
                _noise(out, t_bar + bt * beat, 0.13, 0.34, rng, smooth=2)
                _tone(out, t_bar + bt * beat, 0.08, _midi_freq(62), 0.10,
                      [(1, 1.0)], decay=9.0)
            # brass stabs on seeded syncopated steps
            for step in rng.choice(16, size=3, replace=False):
                t_s = t_bar + float(step) * beat * 0.25
                for f in tones[:3]:
                    _tone(out, t_s, beat * 0.42, f * 2.0, 0.17,
                          [(1, 1.0), (2, 0.55), (3, 0.22), (4, 0.10)],
                          decay=5.0, attack=0.012)
            for step in range(16):
                if rng.random() < 0.30:
                    mel_deg += int(rng.integers(-2, 3))
                    mel_deg = max(0, min(11, mel_deg))
                    _tone(out, t_bar + step * beat * 0.25, beat * 0.3,
                          scale_freq(mel_deg, 2), 0.15,
                          [(1, 1.0), (2, 0.3)], decay=5.0)
        else:  # NACHTSCHICHT SYNTH: arp 16ths, pad, four-on-floor
            arp = [tones[0], tones[1], tones[2], tones[3],
                   tones[2], tones[1]]
            for step in range(16):
                f = arp[step % len(arp)] * 2.0
                _tone(out, t_bar + step * beat * 0.25, beat * 0.26, f, 0.20,
                      [(1, 1.0), (2, 0.45), (3, 0.16)], decay=6.0,
                      attack=0.005)
            for f in tones[:3]:
                _tone(out, t_bar, beat * 4.0, f, 0.13,
                      [(1, 1.0), (2, 0.3)], decay=0.9, attack=0.25)
            for bt in range(4):
                _kick(out, t_bar + bt * beat, 0.58, rng)
                _tone(out, t_bar + bt * beat, beat * 0.85, bass_f, 0.30,
                      [(1, 1.0), (2, 0.15)], decay=2.4)
            for step in range(8):
                _noise(out, t_bar + (step + 0.5) * beat * 0.5, 0.06, 0.16,
                       rng, smooth=1)
            for bt in (1, 3):
                _noise(out, t_bar + bt * beat, 0.16, 0.30, rng, smooth=2)
            if rng.random() < 0.8:
                _tone(out, t_bar + 2 * beat, beat * 1.8,
                      scale_freq(mel_deg + 2, 2), 0.13,
                      [(1, 1.0), (2, 0.25)], decay=1.8, attack=0.05)
    out = out[:int(dur_s * SR)]
    # gentle master smoothing for sender 3 (one-pole via moving average)
    if sender == 3:
        out = np.convolve(out, np.ones(3) / 3.0, mode="same")
    if sender == 1:  # vinyl crackle: sparse impulses + dust noise
        n_click = int(dur_s * 6)
        pos = rng.integers(0, len(out), size=n_click)
        out[pos] += rng.standard_normal(n_click) * 0.20
        out += rng.standard_normal(len(out)) * 0.006
    # fades + soft clip + peak normalize to -1 dBFS
    fade = int(0.08 * SR)
    out[:fade] *= np.linspace(0.0, 1.0, fade)
    out[-fade:] *= np.linspace(1.0, 0.0, fade)
    out = np.tanh(out * 1.15) * 0.85
    peak = np.max(np.abs(out)) or 1.0
    out = out * (0.89 / peak)
    return np.clip(np.rint(out * 32767.0), -32768, 32767).astype("<i2")


def nearest_road_point(houses_xy, roads):
    """For each house, the closest point on any road segment."""
    out = []
    for (hx, hy) in houses_xy:
        best, bd = None, 1e18
        for (x1, y1, x2, y2, _kl) in roads:
            dx, dy = x2 - x1, y2 - y1
            L2 = dx * dx + dy * dy
            t = 0.0 if L2 <= 0 else max(0.0, min(1.0,
                ((hx - x1) * dx + (hy - y1) * dy) / L2))
            px, py = x1 + dx * t, y1 + dy * t
            d2 = (hx - px) ** 2 + (hy - py) ** 2
            if d2 < bd:
                bd, best = d2, (px, py)
        out.append(best)
    return out


def build_geometry(houses, roads):
    sections = {}
    rng = np.random.default_rng(20261215)
    typ7 = [h for h in houses if h["typ"] == 7]
    road_pts = nearest_road_point([(h["x"], h["y"]) for h in typ7], roads)
    n_houses = 0
    for h, rp in zip(typ7, road_pts):
        # core village already carries dense static detail in the ELF
        if abs(h["x"]) < 170.0 and abs(h["y"]) < 170.0:
            continue
        n_houses += 1
        for rec in house_records(h, rp, rng):
            sections.setdefault(sec_of(rec.x, rec.y), []).append(rec)
    for road in roads:
        for rec in road_records(road, rng):
            sections.setdefault(sec_of(rec.x, rec.y), []).append(rec)
    # priority order + per-section cap (engine window must hold 3x3)
    packed = {}
    total = 0
    dropped = 0
    for sec, recs in sections.items():
        recs.sort(key=lambda r: (r.prio, r.y, r.x))
        keep = recs[:MAX_PER_SECTION]
        dropped += len(recs) - len(keep)
        blob = struct.pack("<I", len(keep)) + b"".join(r.data for r in keep)
        packed[sec] = blob
        total += len(keep)
    return packed, total, dropped, n_houses


def main(argv=None):
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", default=os.path.join(POC, "HESEPE.PAK"))
    ap.add_argument("--tracks-per-sender", type=int, default=10)
    ap.add_argument("--skip-audio", action="store_true",
                    help="geometry only (fast test builds)")
    args = ap.parse_args(argv)

    houses, roads = parse_village(os.path.join(POC, "village_data.h"))
    print(f"houses={len(houses)} roads={len(roads)}")
    packed, total, dropped, n_houses = build_geometry(houses, roads)
    print(f"geometry: houses7={n_houses} records={total} "
          f"dropped_by_cap={dropped} sections={len(packed)}")

    tracks = []  # (sender, int16 array)
    if not args.skip_audio:
        seed = 7000
        for sender in (1, 2, 3):
            for i in range(args.tracks_per_sender):
                seed += 131
                dur = 48.0 + (seed % 9)
                pcm = render_track(sender, seed, dur)
                tracks.append((sender, pcm))
                peak = int(np.max(np.abs(pcm.astype(np.int32))))
                rms = float(np.sqrt(np.mean(pcm.astype(np.float64) ** 2)))
                print(f"track sender={sender} idx={i} dur={dur:.0f}s "
                      f"samples={len(pcm)} peak={peak} rms={rms:.0f}")
    n_sec = SEC_COLS * SEC_ROWS
    header_len = 28
    index_len = n_sec * 8
    audio_dir_off = header_len + index_len + sum(len(v) for v in packed.values())
    audio_dir_len = len(tracks) * 12
    data_off = audio_dir_off + audio_dir_len

    index = []
    off = header_len + index_len
    for sec in range(n_sec):
        blob = packed.get(sec)
        if blob:
            index.append((off, len(blob)))
            off += len(blob)
        else:
            index.append((0, 0))
    audio_dir = []
    aoff = data_off
    for (sender, pcm) in tracks:
        audio_dir.append((aoff, len(pcm), sender))
        aoff += len(pcm) * 2

    with open(args.out, "wb") as f:
        f.write(struct.pack("<4s6I", b"HSPK", 1, SEC_COLS, SEC_ROWS,
                            len(tracks), audio_dir_off, total))
        for (o, ln) in index:
            f.write(struct.pack("<II", o, ln))
        for sec in range(n_sec):
            if sec in packed:
                f.write(packed[sec])
        for (o, samples, sender) in audio_dir:
            f.write(struct.pack("<IIB3x", o, samples, sender))
        for (_sender, pcm) in tracks:
            f.write(pcm.tobytes())
    size = os.path.getsize(args.out)
    audio_bytes = sum(len(p) * 2 for _, p in tracks)
    geo_bytes = sum(len(v) for v in packed.values())
    print(f"PAK written: {args.out} total={size} bytes "
          f"geometry={geo_bytes} audio={audio_bytes} "
          f"tracks={len(tracks)} records={total}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
