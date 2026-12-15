#!/usr/bin/env python3
"""Build meshes_embedded.h v4: keep all 36 v3 meshes 1:1 and append
8 HD hero meshes (ids 36..43): detailed van/sedan/police/hatch cars
(subdivided lofts, 16-side wheels with spokes, mirrors, handles,
door seams, wipers, mudflaps, exhaust), HD oak/pine (subdivided
canopy blobs, more trunk/branch tubes) and HD houses A/B (gutters,
downpipes, shutters, sills, door canopy, lantern, round gable
windows). Same ABI as build_meshes_v3.py; vertex cap raised by the
engine to 2048 (HD meshes stay below 2000 verts / 3200 tris).

Usage:
  python build_meshes_v4.py --src-header ../meshes_embedded.h \
      --out-header ../meshes_embedded.h
"""
import argparse
import importlib.util
import math
import os
import sys

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
spec = importlib.util.spec_from_file_location(
    "build_meshes_v3", os.path.join(HERE, "build_meshes_v3.py"))
v3 = importlib.util.module_from_spec(spec)
spec.loader.exec_module(v3)

Builder = v3.Builder
_col = v3._col
GLASS, TIRE, HUB, TRIM, BUMPER = v3.GLASS, v3.TIRE, v3.HUB, v3.TRIM, v3.BUMPER
HEADLIGHT, TAILLIGHT, PLATE, ARCH_COL = (v3.HEADLIGHT, v3.TAILLIGHT,
                                         v3.PLATE, v3.ARCH_COL)
ORANGE = (0.95, 0.52, 0.10)
DARKMETAL = (0.16, 0.16, 0.18)

NEW_NAMES = [
    "MESH_CAR_VAN_HD", "MESH_CAR_SEDAN_HD", "MESH_CAR_POLICE_HD",
    "MESH_CAR_HATCH_HD", "MESH_TREE_OAK_HD", "MESH_TREE_PINE_HD",
    "MESH_HOUSE_A_HD", "MESH_HOUSE_B_HD",
]
MAX_VERTS_HD = 2000
MAX_TRIS_HD = 3200


def rot_x(a):
    """Rotation about +X axis (columns are images of the local axes)."""
    c, s = math.cos(a), math.sin(a)
    return np.array([[1.0, 0.0, 0.0], [0.0, c, s], [0.0, -s, c]])


def interp_stations(stations, subdiv=3):
    """Linear-interpolate (y, ws, zt) stations with light smoothing."""
    out = []
    for i in range(len(stations) - 1):
        a, b = stations[i], stations[i + 1]
        for k in range(subdiv):
            f = k / float(subdiv)
            out.append(tuple(a[j] + (b[j] - a[j]) * f for j in range(3)))
    out.append(stations[-1])
    sm = [out[0]]
    for i in range(1, len(out) - 1):
        sm.append((out[i][0],
                   0.25 * out[i - 1][1] + 0.5 * out[i][1] + 0.25 * out[i + 1][1],
                   0.25 * out[i - 1][2] + 0.5 * out[i][2] + 0.25 * out[i + 1][2]))
    sm.append(out[-1])
    return sm


def body_ring_hd(y, ws, zt, zb=0.20):
    wb, wt = ws - 0.13, ws - 0.10
    return [(-wb, y, zb), (-ws, y, 0.34), (-ws, y, 0.55), (-ws, y, 0.74),
            (-wt + 0.03, y, zt - 0.07), (-wt, y, zt),
            (wt, y, zt), (wt - 0.03, y, zt - 0.07),
            (ws, y, 0.74), (ws, y, 0.55), (ws, y, 0.34), (wb, y, zb)]


def body_color_hd(paint):
    def fn(seg, j, cen):
        if seg < 0:
            return paint
        if j in (0, 10):
            return _col(paint, 0.68)
        if j == 11:
            return (0.07, 0.07, 0.08)
        if j in (1, 9):
            return _col(paint, 0.90)
        if j in (2, 8):
            return _col(paint, 0.96)
        return paint
    return fn


def cabin_ring_hd(y, ws, zt, zb, side_z):
    wb, wt = ws - 0.04, ws - 0.07
    mid = (side_z + zb) * 0.5
    return [(-wb, y, zb), (-ws, y, mid), (-ws, y, side_z), (-wt, y, zt),
            (wt, y, zt), (ws, y, side_z), (ws, y, mid), (wb, y, zb)]


def zone_intervals(stations, segs):
    """Y-intervals of loft segments (between station i and i+1)."""
    return [(stations[i][0], stations[i + 1][0]) for i in segs]


def in_zones(y, zones):
    return any(min(a, b) - 0.01 <= y <= max(a, b) + 0.01 for a, b in zones)


def cabin_color_hd(paint, glass_zones, pillar_zones):
    def fn(seg, j, cen):
        if seg < 0:
            return paint
        y = cen[1]
        if j in (0, 7):
            return _col(paint, 0.80)
        if j in (3, 4):
            return GLASS if in_zones(y, glass_zones) else paint
        if j in (2, 5):
            return GLASS if in_zones(y, glass_zones) else _col(paint, 0.92)
        return paint if in_zones(y, pillar_zones) else GLASS
    return fn


def wheel_hd(b, sign, x_out, cy, radius, width):
    """16-side tire with tread groove rings, hub disc, brake disc,
    5 spokes and center cap. Outer face at x_out."""
    sides = 16
    zc = radius
    x_in = x_out - sign * width
    x_mid = x_out - sign * width * 0.5
    start = len(b.tris)
    rings = []
    for (x, rr) in ((x_in, radius * 0.97), (x_mid, radius * 0.90),
                    (x_out, radius * 0.97)):
        ring = []
        for k in range(sides):
            a = math.pi + 2.0 * math.pi * k / sides
            ring.append(b._v((x, cy + rr * math.sin(a), zc + rr * math.cos(a))))
        rings.append(ring)
    for r_i in range(2):
        for k in range(sides):
            j = (k + 1) % sides
            b.quad(rings[r_i][k], rings[r_i][j], rings[r_i + 1][j],
                   rings[r_i + 1][k], TIRE, "wheel")
    for ring, flip in ((rings[2], False), (rings[0], True)):
        ci = b._v((b.verts[ring[0]][0], cy, zc))
        for k in range(sides):
            j = (k + 1) % sides
            if flip:
                b.tri(ci, ring[k], ring[j], TIRE, "wheel")
            else:
                b.tri(ci, ring[j], ring[k], TIRE, "wheel")
    b.fix_component(start)
    b.disc((x_out + sign * 0.004, cy, zc), radius * 0.58, (sign, 0, 0),
           DARKMETAL, "brake", sides=16)
    b.disc((x_out + sign * 0.010, cy, zc), radius * 0.80, (sign, 0, 0),
           HUB, "wheel", sides=16)
    for s_i in range(5):
        a = 2.0 * math.pi * s_i / 5.0 + 0.3
        dy, dz = math.sin(a) * radius * 0.44, math.cos(a) * radius * 0.44
        b.box((x_out + sign * 0.016, cy + dy, zc + dz),
              (0.028, 0.055, radius * 0.66), _col(HUB, 0.82), "spoke",
              rot=rot_x(a))
    b.disc((x_out + sign * 0.020, cy, zc), radius * 0.20, (sign, 0, 0),
           _col(HUB, 0.65), "hubcap", sides=12)


def arch_hd(b, sign, x, cy, radius=0.42):
    """Dark wheel-well backdrop plus a trim tube along the arch."""
    v3._arch(b, sign, x, cy, radius)
    path = []
    for k in range(7):
        a = math.pi * k / 6.0
        path.append(((x + sign * 0.012, cy + (radius + 0.035) * math.cos(a),
                      0.20 + (radius + 0.035) * math.sin(a)), 0.032, 0.032))
    b.tube(path, 6, TRIM, "archtrim", up_hint=(1.0, 0.0, 0.0))


def finish_car_hd(b, kind, paint, axle_f, axle_r, ws_wheel, radius, width,
                  front_y, rear_y, mirror_y):
    b.box((0, front_y - 0.07, 0.34), (1.74, 0.16, 0.22), BUMPER, "bumper")
    b.box((0, rear_y + 0.07, 0.34), (1.74, 0.16, 0.22), BUMPER, "bumper")
    for wy in (axle_f, axle_r):
        for s in (-1, 1):
            wheel_hd(b, s, s * (ws_wheel + 0.01), wy, radius, width)
            arch_hd(b, s, s * (ws_wheel - 0.02), wy)
            b.box((s * ws_wheel, wy - radius - 0.10, 0.17),
                  (0.27, 0.035, 0.30), TRIM, "mudflap")
    for s in (-1, 1):
        x = s * (ws_wheel + 0.005)
        for yy in (1.12, 0.06, -1.06):
            b.flat_quad((x, yy, 0.36), (x, yy, 0.73), (x, yy + 0.028, 0.73),
                        (x, yy + 0.028, 0.36), TRIM, "seam", hint=(s, 0, 0))
        b.flat_quad((x, -1.48, 0.735), (x, -1.48, 0.765), (x, 1.48, 0.765),
                    (x, 1.48, 0.735), _col(paint, 0.80), "sill", hint=(s, 0, 0))
        for hy in (0.88, -0.82):
            b.box((x + s * 0.012, hy, 0.66), (0.035, 0.17, 0.04), TRIM,
                  "handle")
        b.box((s * (ws_wheel - 0.05), 0.0, 0.19), (0.09, 2.3, 0.15), TRIM,
              "skirt")
        b.tube([((s * 0.74, mirror_y - 0.05, 1.04), 0.020, 0.018),
                ((s * (ws_wheel + 0.06), mirror_y + 0.03, 1.10), 0.018, 0.016)],
               6, TRIM, "mirrorstalk", up_hint=(0.0, 0.0, 1.0))
        b.box((s * (ws_wheel + 0.10), mirror_y + 0.03, 1.10),
              (0.07, 0.17, 0.13), paint, "mirror")
        mx = s * (ws_wheel + 0.10)
        b.flat_quad((mx - 0.055, mirror_y - 0.062, 1.045),
                    (mx + 0.055, mirror_y - 0.062, 1.045),
                    (mx + 0.055, mirror_y - 0.062, 1.155),
                    (mx - 0.055, mirror_y - 0.062, 1.155),
                    GLASS, "mirrorglass", hint=(0, -1, 0))
        b.disc((s * 0.56, front_y + 0.012, 0.37), 0.070, (0, 1, 0),
               HEADLIGHT, "fog", sides=10)
        b.flat_quad((s * 0.80, front_y - 0.004, 0.50),
                    (s * 0.88, front_y - 0.004, 0.50),
                    (s * 0.88, front_y - 0.004, 0.57),
                    (s * 0.80, front_y - 0.004, 0.57),
                    ORANGE, "indicator", hint=(0, 1, 0))
        b.flat_quad((s * 0.80, rear_y + 0.004, 0.62),
                    (s * 0.88, rear_y + 0.004, 0.62),
                    (s * 0.88, rear_y + 0.004, 0.68),
                    (s * 0.80, rear_y + 0.004, 0.68),
                    ORANGE, "indicator", hint=(0, -1, 0))
    v3._car_lights(b, front_y + 0.005, rear_y - 0.005, ws_wheel, paint)
    b.tube([((0.55, rear_y - 0.02, 0.24), 0.034, 0.034),
            ((0.55, rear_y - 0.22, 0.24), 0.030, 0.030)], 8,
           (0.30, 0.30, 0.32), "exhaust", up_hint=(0.0, 0.0, 1.0))
    b.box((0.0, -0.45, 1.47), (0.035, 0.24, 0.10), _col(paint, 0.85), "fin",
          rot=rot_x(0.45))
    b.disc((ws_wheel + 0.008, -1.48, 0.60), 0.075, (1, 0, 0),
           _col(paint, 0.82), "fuelflap", sides=10)
    for s in (-1, 1):
        b.box((s * 0.34, mirror_y + 0.16, 1.10), (0.52, 0.028, 0.045), TRIM,
              "wiper", rot=rot_x(-0.95))


def build_car_hd(kind):
    """Sedan/police/hatch HD: subdivided body+cabin lofts + detail."""
    b = Builder()
    if kind == "hatch":
        paint = (0.07, 0.45, 0.22)
        stations = [(-1.82, 0.84, 0.80), (-1.65, 0.88, 0.88), (-0.9, 0.90, 0.90),
                    (0.2, 0.90, 0.91), (1.15, 0.87, 0.89),
                    (1.58, 0.84, 0.79), (1.82, 0.80, 0.66)]
        cabin = [(-0.92, 0.79, 0.94), (-0.68, 0.77, 1.22), (-0.44, 0.75, 1.40),
                 (0.34, 0.75, 1.42), (0.62, 0.77, 1.18), (0.90, 0.79, 0.95)]
        glass_top, pillar = {0, 1, 3, 4}, {2}
        axle_f, axle_r = 1.24, -1.24
        ws_wheel, radius, width = 0.88, 0.32, 0.22
        mirror_y = 0.62
    else:
        paint = (0.52, 0.09, 0.11) if kind == "sedan" else (0.93, 0.94, 0.96)
        stations = [(-2.00, 0.86, 0.80), (-1.85, 0.90, 0.88), (-1.0, 0.92, 0.90),
                    (0.0, 0.92, 0.91), (1.05, 0.90, 0.91),
                    (1.72, 0.86, 0.80), (2.00, 0.82, 0.66)]
        cabin = [(-1.02, 0.80, 0.94), (-0.80, 0.77, 1.20), (-0.58, 0.75, 1.40),
                 (-0.10, 0.75, 1.43), (0.16, 0.75, 1.43), (0.66, 0.77, 1.18),
                 (0.95, 0.80, 0.94)]
        glass_top, pillar = {0, 1, 4, 5}, {3}
        axle_f, axle_r = 1.32, -1.32
        ws_wheel, radius, width = 0.92, 0.33, 0.22
        mirror_y = 0.72
    rings = [body_ring_hd(y, ws, zt) for (y, ws, zt) in interp_stations(stations, 3)]
    b.loft(rings, body_color_hd(paint), "body")
    crings = [cabin_ring_hd(y, ws, zt, 0.76, 1.02)
              for (y, ws, zt) in interp_stations(cabin, 3)]
    b.loft(crings, cabin_color_hd(paint, zone_intervals(cabin, glass_top),
                                  zone_intervals(cabin, pillar)), "cabin")
    half = 2.10 if kind != "hatch" else 1.95
    finish_car_hd(b, kind, paint, axle_f, axle_r, ws_wheel, radius, width,
                  half - 0.10, -(half - 0.10), mirror_y)
    if kind == "police":
        blue = (0.08, 0.22, 0.80)
        for s in (-1, 1):
            x = s * (0.925 + 0.004)
            b.flat_quad((x, -1.55, 0.78), (x, -1.55, 0.58), (x, 1.15, 0.58),
                        (x, 1.15, 0.78), blue, "stripe", hint=(s, 0, 0))
            x2 = s * (0.925 + 0.006)
            b.flat_quad((x2, -0.62, 0.66), (x2, -0.62, 0.50), (x2, 0.62, 0.50),
                        (x2, 0.62, 0.66), (0.15, 0.32, 0.85), "stripe2",
                        hint=(s, 0, 0))
        for i, xc in enumerate((-0.44, -0.22, 0.0, 0.22, 0.44)):
            col = ((0.85, 0.08, 0.08) if i in (0, 1) else
                   (0.92, 0.93, 0.95) if i == 2 else blue)
            b.box((xc, -0.02, 1.51), (0.19, 0.26, 0.13), col, "lightbar")
        b.box((0, -0.02, 1.44), (1.15, 0.30, 0.045), TRIM, "lightbarbase")
        fy = half - 0.10
        b.tube([((-0.58, fy + 0.20, 0.28), 0.030, 0.030),
                ((-0.58, fy + 0.06, 0.46), 0.030, 0.030),
                ((0.0, fy + 0.03, 0.50), 0.030, 0.030),
                ((0.58, fy + 0.06, 0.46), 0.030, 0.030),
                ((0.58, fy + 0.20, 0.28), 0.030, 0.030)], 7, TRIM, "pushbar",
               up_hint=(0.0, 0.0, 1.0))
    if kind == "hatch":
        for s in (-1, 1):
            b.box((s * 0.55, -0.88, 1.36), (0.06, 0.16, 0.10), TRIM, "spoilerpost")
        b.box((0, -0.90, 1.44), (1.30, 0.26, 0.045), paint, "spoiler")
    if kind == "sedan":
        b.box((0, -1.78, 0.92), (1.05, 0.10, 0.05), _col(paint, 0.85), "trunklip")
    return b


def build_van_hd():
    """Heim-Bulli HD: subdivided cargo/cab lofts, rear ladder, spare
    wheel, roof vents, sliding-door seams, detailed wheels."""
    b = Builder()
    paint = (0.13, 0.28, 0.68)
    stations = [(-2.00, 0.90, 0.98), (-1.00, 0.94, 1.00), (0.6, 0.94, 1.00),
                (1.55, 0.92, 0.94), (2.00, 0.84, 0.72)]
    rings = [body_ring_hd(y, ws, zt, zb=0.22)
             for (y, ws, zt) in interp_stations(stations, 3)]
    b.loft(rings, body_color_hd(paint), "body")
    upper = [(-2.03, 0.90, 1.94), (-1.85, 0.91, 1.97), (0.55, 0.91, 1.98),
             (0.95, 0.91, 1.98), (1.28, 0.90, 1.74), (1.52, 0.90, 1.16),
             (1.78, 0.88, 1.03)]
    urings = [cabin_ring_hd(y, ws, zt, 0.88, 1.32)
              for (y, ws, zt) in interp_stations(upper, 3)]
    glass_z = zone_intervals(upper, {3, 4})

    def van_color(seg, j, cen):
        if seg < 0:
            return paint
        if j in (0, 7):
            return _col(paint, 0.85)
        if j in (3, 4):
            return GLASS if in_zones(cen[1], glass_z) else paint
        if j in (2, 5):
            return GLASS if in_zones(cen[1], glass_z) else _col(paint, 0.92)
        return GLASS if in_zones(cen[1], zone_intervals(upper, {2, 3, 4})) else paint

    b.loft(urings, van_color, "cabin")
    finish_car_hd(b, "van", paint, 1.35, -1.35, 0.94, 0.34, 0.24,
                  2.00, -2.00, 1.30)
    for s in (-1, 1):
        x0 = s * 0.904
        x1 = s * 0.868
        b.flat_quad((x0, -1.75, 1.42), (x0, 0.70, 1.42), (x1, 0.70, 1.76),
                    (x1, -1.75, 1.76), GLASS, "glassband", hint=(s, 0, 0))
        b.flat_quad((s * 0.947, -1.85, 0.66), (s * 0.947, -1.85, 0.50),
                    (s * 0.947, 1.55, 0.50), (s * 0.947, 1.55, 0.66),
                    (0.82, 0.84, 0.86), "stripe", hint=(s, 0, 0))
        for yy in (-1.75, 0.70):
            b.flat_quad((x0, yy, 1.42), (x0, yy, 1.76), (x1, yy, 1.76),
                        (x1, yy, 1.42), TRIM, "glassframe", hint=(s, 0, 0))
    b.flat_quad((-0.55, -2.036, 1.30), (0.55, -2.036, 1.30),
                (0.55, -2.036, 1.78), (-0.55, -2.036, 1.78), GLASS, "rearglass",
                hint=(0, -1, 0))
    xs = 0.947
    for yy in (0.55, -0.65):
        b.flat_quad((xs, yy, 0.45), (xs, yy, 1.35), (xs, yy + 0.03, 1.35),
                    (xs, yy + 0.03, 0.45), TRIM, "slidedoor", hint=(1, 0, 0))
    b.flat_quad((0.0, -2.045, 0.45), (0.03, -2.045, 0.45), (0.03, -2.045, 1.90),
                (0.0, -2.045, 1.90), TRIM, "rearsplit", hint=(0, -1, 0))
    for sx in (-1, 1):
        for hz in (0.70, 1.65):
            b.box((sx * 0.78, -2.05, hz), (0.10, 0.04, 0.14), TRIM, "hinge")
    for s in (-1, 1):
        b.box((s * 0.55, -0.55, 2.005), (0.05, 2.1, 0.05), TRIM, "rack")
    for yy in (-1.45, 0.35):
        b.box((0, yy, 2.005), (1.15, 0.05, 0.05), TRIM, "rack")
    b.box((-0.35, -1.30, 2.03), (0.55, 0.45, 0.09), _col(paint, 0.9), "roofvent")
    b.box((0.35, 0.10, 2.03), (0.45, 0.40, 0.09), _col(paint, 0.9), "roofvent")
    for lx in (-0.68, -0.38):
        b.tube([((lx, -2.10, 0.55), 0.022, 0.022),
                ((lx, -2.10, 1.85), 0.022, 0.022)], 6, TRIM, "ladder",
               up_hint=(0.0, -1.0, 0.0))
    for lz in (0.80, 1.15, 1.50):
        b.box((-0.53, -2.10, lz), (0.34, 0.04, 0.045), TRIM, "rung")
    b.disc((0.48, -2.10, 1.12), 0.30, (0, -1, 0), TIRE, "spare", sides=16)
    b.disc((0.48, -2.115, 1.12), 0.17, (0, -1, 0), HUB, "sparehub", sides=12)
    return b


def blob_hd(b, center, radii, col, group="", seed=1, jitter=0.16):
    """Subdivided icosphere blob (80 tris) with radial jitter."""
    start = len(b.tris)
    t = (1.0 + math.sqrt(5.0)) / 2.0
    raw = [(-1, t, 0), (1, t, 0), (-1, -t, 0), (1, -t, 0),
           (0, -1, t), (0, 1, t), (0, -1, -t), (0, 1, -t),
           (t, 0, -1), (t, 0, 1), (-t, 0, -1), (-t, 0, 1)]
    faces = [(0, 11, 5), (0, 5, 1), (0, 1, 7), (0, 7, 10), (0, 10, 11),
             (1, 5, 9), (5, 11, 4), (11, 10, 2), (10, 7, 6), (7, 1, 8),
             (3, 9, 4), (3, 4, 2), (3, 2, 6), (3, 6, 8), (3, 8, 9),
             (4, 9, 5), (2, 4, 11), (6, 2, 10), (8, 6, 7), (9, 8, 1)]
    verts = [np.array(p, dtype=float) for p in raw]
    verts = [v / np.linalg.norm(v) for v in verts]
    mid_cache = {}

    def midpoint(i, j):
        key = (min(i, j), max(i, j))
        if key not in mid_cache:
            m = (verts[i] + verts[j]) * 0.5
            m = m / np.linalg.norm(m)
            mid_cache[key] = len(verts)
            verts.append(m)
        return mid_cache[key]

    sub = []
    for (a, bb, c) in faces:
        ab, bc, ca = midpoint(a, bb), midpoint(bb, c), midpoint(c, a)
        sub += [(a, ab, ca), (bb, bc, ab), (c, ca, bc), (ab, bc, ca)]
    rng = np.random.default_rng(seed)
    scale = np.array(radii, dtype=float)
    cen = np.array(center, dtype=float)
    idx = []
    for p in verts:
        w = p * (1.0 + rng.uniform(-jitter, jitter)) * scale + cen
        idx.append(b._v(tuple(w)))
    for fi, (a, bb, c) in enumerate(sub):
        f = 0.80 + 0.40 * ((fi * 37 + seed * 11) % 10) / 9.0
        b.tri(idx[a], idx[bb], idx[c], _col(col, f), group)
    b.fix_component(start)
    return idx


def build_oak_hd():
    b = Builder()
    v3._loft_z(b, [(0.0, 0.34, 0.34, 0.0), (0.08, 0.24, 0.24, 0.0),
                   (0.45, 0.175, 0.175, 0.0), (1.10, 0.140, 0.140, 0.0),
                   (1.90, 0.105, 0.105, 0.0), (2.55, 0.080, 0.080, 0.0),
                   (2.90, 0.060, 0.060, 0.0)], 12, v3.BARK, "trunk")
    limbs = [(0.0, 0.0, 1.05, 0.55, 3.25), (0.0, 0.0, -0.95, -0.45, 3.15),
             (0.0, 0.0, 0.15, -0.75, 3.35), (0.0, 0.0, -0.55, 0.80, 3.30),
             (0.0, 0.0, 0.85, -0.60, 3.40), (0.0, 0.0, 0.05, 0.10, 3.70)]
    for (tx, ty, bx, by, bz) in limbs:
        mx, my, mz = bx * 0.45, by * 0.45, (2.55 + bz) * 0.5 + 0.12
        b.tube([((tx, ty, 2.55), 0.065, 0.060),
                ((mx, my, mz), 0.045, 0.042),
                ((bx, by, bz), 0.030, 0.027)], 7, v3.BARK, "branch")
    leaf = v3.OAK_LEAF
    blob_hd(b, (0.0, 0.0, 3.82), (1.32, 1.42, 1.06), leaf, "canopy", seed=3)
    blob_hd(b, (1.02, 0.55, 3.20), (0.78, 0.75, 0.68), _col(leaf, 1.12),
            "canopy", seed=5)
    blob_hd(b, (-0.98, -0.48, 3.16), (0.76, 0.73, 0.66), _col(leaf, 0.88),
            "canopy", seed=7)
    blob_hd(b, (0.24, -0.92, 3.40), (0.75, 0.69, 0.65), _col(leaf, 1.05),
            "canopy", seed=11)
    blob_hd(b, (-0.14, 0.85, 3.45), (0.77, 0.71, 0.66), _col(leaf, 0.95),
            "canopy", seed=13)
    blob_hd(b, (0.05, 0.10, 4.66), (0.98, 0.98, 0.82), _col(leaf, 1.08),
            "canopy", seed=17)
    blob_hd(b, (-0.55, 0.80, 4.05), (0.62, 0.60, 0.54), _col(leaf, 0.92),
            "canopy", seed=19)
    blob_hd(b, (0.70, -0.55, 4.00), (0.60, 0.58, 0.52), _col(leaf, 1.03),
            "canopy", seed=23)
    return b


def build_pine_hd():
    b = Builder()
    v3._loft_z(b, [(0.0, 0.26, 0.26, 0.0), (0.12, 0.18, 0.18, 0.0),
                   (0.70, 0.130, 0.130, 0.0), (1.60, 0.100, 0.100, 0.0),
                   (2.60, 0.075, 0.075, 0.0), (3.30, 0.055, 0.055, 0.0)],
               10, v3.BARK_D, "trunk")
    tiers = [(1.35, 1.12, 2.90), (2.45, 0.96, 3.95), (3.50, 0.74, 4.85),
             (4.45, 0.48, 5.55)]
    for ti, (z0, r0, z1) in enumerate(tiers):
        col = _col(v3.PINE_LEAF, 0.90 + 0.08 * ti)
        h = z1 - z0
        rr = [v3.ring_z(0.0, 0.0, z0, r0, r0, 14),
              v3.ring_z(0.0, 0.0, z0 + 0.18 * h, r0 * 0.88, r0 * 0.88, 14),
              v3.ring_z(0.0, 0.0, z0 + 0.52 * h, r0 * 0.52, r0 * 0.52, 14),
              v3.ring_z(0.0, 0.0, z0 + 0.82 * h, r0 * 0.20, r0 * 0.20, 14),
              v3.ring_z(0.0, 0.0, z1, 0.05, 0.05, 14)]
        b.loft(rr, col, "canopy", cap_start=False, cap_end=True)
    for k in range(5):
        a = 2.0 * math.pi * k / 5.0 + 0.4
        dx, dy = math.cos(a), math.sin(a)
        b.tube([((dx * 0.10, dy * 0.10, 1.55), 0.030, 0.026),
                ((dx * 0.85, dy * 0.85, 1.78), 0.020, 0.014)], 5,
               v3.BARK_D, "branch")
    return b


def _house_hd_details(b, walls, roof_half_y, roof_x, eave_z, wall_c, roof_c,
                      ridge_z, front_wins, back_wins, door_x, door_y):
    wx, wy, wz = walls
    dark = (0.22, 0.23, 0.24)
    for s in (1, -1):
        gy = s * (roof_half_y + 0.07)
        b.tube([((-roof_x + 0.05, gy, eave_z - 0.04), 0.045, 0.045),
                ((roof_x - 0.05, gy, eave_z - 0.04), 0.045, 0.045)], 7, dark,
               "gutter", up_hint=(0.0, 0.0, 1.0))
        if s > 0:
            for cx in (-wx / 2.0 + 0.10, wx / 2.0 - 0.10):
                b.tube([((cx, wy / 2.0 + 0.09, 0.10), 0.035, 0.035),
                        ((cx, wy / 2.0 + 0.09, eave_z - 0.05), 0.035, 0.035)],
                       7, dark, "downpipe", up_hint=(1.0, 0.0, 0.0))
    b.tube([((-roof_x + 0.08, 0.0, ridge_z + 0.02), 0.055, 0.055),
            ((roof_x - 0.08, 0.0, ridge_z + 0.02), 0.055, 0.055)],
           7, _col(roof_c, 0.8), "ridge", up_hint=(0.0, 0.0, 1.0))
    shutter_c = (0.25, 0.38, 0.30)
    for (x, z) in list(front_wins):
        b.box((x, wy / 2.0 + 0.05, z - 0.53), (1.05, 0.13, 0.07),
              v3.FOUND_C, "sill")
        for s in (-1, 1):
            sx = x + s * 0.62
            b.flat_quad((sx - 0.11, wy / 2.0 + 0.045, z - 0.42),
                        (sx + 0.11, wy / 2.0 + 0.045, z - 0.42),
                        (sx + 0.11, wy / 2.0 + 0.045, z + 0.42),
                        (sx - 0.11, wy / 2.0 + 0.045, z + 0.42),
                        shutter_c, "shutter", hint=(0, 1, 0))
    for (x, z) in list(back_wins):
        b.box((x, -wy / 2.0 - 0.05, z - 0.53), (1.05, 0.13, 0.07),
              v3.FOUND_C, "sill")
    b.box((door_x, door_y + 0.30, 2.22), (1.55, 0.72, 0.07), roof_c,
          "canopy", rot=rot_x(-0.38))
    for s in (-1, 1):
        b.tube([((door_x + s * 0.68, door_y + 0.55, 0.02), 0.032, 0.032),
                ((door_x + s * 0.68, door_y + 0.55, 2.02), 0.032, 0.032)], 7,
               dark, "canopypost", up_hint=(1.0, 0.0, 0.0))
    b.box((door_x + 0.72, door_y + 0.10, 1.92), (0.16, 0.10, 0.24), dark,
          "lantern")
    b.flat_quad((door_x + 0.65, door_y + 0.155, 1.84),
                (door_x + 0.79, door_y + 0.155, 1.84),
                (door_x + 0.79, door_y + 0.155, 2.00),
                (door_x + 0.65, door_y + 0.155, 2.00),
                (0.98, 0.85, 0.55), "lanternglass", hint=(0, 1, 0))
    b.box((door_x + 0.95, door_y + 0.18, 0.72), (0.34, 0.20, 0.42),
          (0.18, 0.30, 0.22), "mailbox")
    b.box((door_x + 0.95, door_y + 0.18, 0.95), (0.38, 0.24, 0.06), dark,
          "mailboxlid")
    for s in (-1, 1):
        # 326-haus: round gable window on the recessed gable wall
        # plane (wx/2), centred in the gable triangle (apex ridge-0.16).
        gx = s * (wx / 2.0 + 0.015)
        gz = wz + (ridge_z - 0.16 - wz) * 0.42
        b.disc((gx, 0.0, gz), 0.36, (s, 0, 0), v3.FRAME_C,
               "gableframe", sides=14)
        b.disc((gx + s * 0.012, 0.0, gz), 0.29, (s, 0, 0),
               v3.WIN_GLASS, "gableglass", sides=14)
    return b


def build_house_a_hd():
    fw = [(-2.4, 1.55), (-0.9, 1.55), (2.3, 1.55)]
    bw = [(-1.8, 1.55), (1.4, 1.55)]
    b = v3._house(walls=(6.9, 5.2, 2.60), roof_half_y=2.92, roof_x=3.75,
                  eave_z=2.75, ridge_z=4.62, under_z=2.62, wall_c=v3.WALL_A,
                  roof_c=v3.ROOF_A, front_wins=fw, back_wins=bw,
                  side_wins=[(1, 0.0, 1.55), (-1, 0.0, 1.55)],
                  door_x=0.85, door_y=2.60, chimney_x=2.2, height=4.81,
                  dormer=True, reveal_c=v3.REVEAL_A)
    _house_hd_details(b, (6.9, 5.2, 2.60), 2.92, 3.75, 2.75, v3.WALL_A,
                      v3.ROOF_A, 4.62, fw, bw, 0.85, 2.60)
    return b


def build_house_b_hd():
    fw = [(-2.2, 1.05), (-2.2, 2.35), (0.4, 2.35), (2.2, 2.35), (0.4, 1.05)]
    bw = [(-1.4, 1.35), (1.4, 1.35)]
    b = v3._house(walls=(6.8, 4.1, 3.05), roof_half_y=2.285, roof_x=3.685,
                  eave_z=3.20, ridge_z=4.30, under_z=3.07, wall_c=v3.WALL_B,
                  roof_c=v3.ROOF_B, front_wins=fw, back_wins=bw,
                  side_wins=[(1, 0.0, 2.35), (-1, 0.0, 2.35)],
                  door_x=2.2, door_y=2.05, chimney_x=-2.4, height=4.51,
                  dormer=False, reveal_c=v3.REVEAL_B)
    _house_hd_details(b, (6.8, 4.1, 3.05), 2.285, 3.685, 3.20, v3.WALL_B,
                      v3.ROOF_B, 4.30, fw, bw, 2.2, 2.05)
    return b


def main(argv=None):
    ap = argparse.ArgumentParser()
    ap.add_argument("--src-header", required=True)
    ap.add_argument("--out-header", required=True)
    args = ap.parse_args(argv)
    kept = v3.parse_header(args.src_header)
    meshes = {}
    for name in v3.MESH_NAMES:
        meshes[name] = v3.clean_kept(kept[name])

    def add(name, builder, fit_axis=None, fit_target=None):
        v3.fit_builder(builder, fit_axis, fit_target)
        m = v3.finalize(builder, name)
        nv, nt = len(m["verts_mm"]), len(m["tris"])
        zmin = int(m["verts_mm"][:, 2].min()) if nv else 0
        dims = ((m["verts_mm"].max(axis=0) - m["verts_mm"].min(axis=0))
                / 1000.0).tolist() if nv else [0, 0, 0]
        print(f"{name}: {nv} verts, {nt} tris, "
              f"dims={[round(x, 2) for x in dims]} zmin_mm={zmin}")
        assert nv <= MAX_VERTS_HD, f"{name}: {nv} verts > {MAX_VERTS_HD}"
        assert nt <= MAX_TRIS_HD, f"{name}: {nt} tris > {MAX_TRIS_HD}"
        assert zmin == 0, f"{name}: zmin_mm={zmin} != 0"
        meshes[name] = m
        return m

    add("MESH_CAR_VAN_HD", build_van_hd(), "y", 4.20)
    add("MESH_CAR_SEDAN_HD", build_car_hd("sedan"), "y", 4.20)
    add("MESH_CAR_POLICE_HD", build_car_hd("police"), "y", 4.20)
    add("MESH_CAR_HATCH_HD", build_car_hd("hatch"), "y", 3.90)
    add("MESH_TREE_OAK_HD", build_oak_hd(), "z", 5.5)
    add("MESH_TREE_PINE_HD", build_pine_hd(), "z", 6.0)
    add("MESH_HOUSE_A_HD", build_house_a_hd())
    add("MESH_HOUSE_B_HD", build_house_b_hd())
    v3.MESH_NAMES = list(v3.MESH_NAMES) + NEW_NAMES
    assert set(meshes) == set(v3.MESH_NAMES)
    nv, nt = v3.write_header(meshes, args.out_header)
    txt = open(args.out_header, encoding="utf-8").read()
    txt = txt.replace(
        "Generated by tools/build_meshes_v3.py (hero meshes procedural,\n"
        "   furniture meshes carried over from the previous header).",
        "Generated by tools/build_meshes_v4.py (36 v3 meshes kept 1:1\n"
        "   plus 8 HD hero meshes ids 36..43: cars, trees, houses).")
    open(args.out_header, "w", encoding="utf-8", newline="\n").write(txt)
    total_bin = sum(len(m["verts_mm"]) * 6 + len(m["tris"]) * 12
                    for m in meshes.values())
    print(f"header: {nv} verts, {nt} tris, binary payload {total_bin} "
          f"bytes, file {os.path.getsize(args.out_header)} bytes")
    return 0


if __name__ == "__main__":
    sys.exit(main())
