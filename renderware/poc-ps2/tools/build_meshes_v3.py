#!/usr/bin/env python3
"""Build meshes_embedded.h: crisp PS2-era hero meshes generated
procedurally (cars, humans, trees, houses, street props) plus the
interior furniture meshes carried over 1:1 from the previous header.

ABI contract (consumed by main_ps2.cpp, do not change):
  enum Ps2MeshId order MESH_COUNT=36, Ps2MeshVert/Ps2MeshTri/Ps2MeshDef
  layout, vertices are millimeter shorts, Z-up, X/Y centered, base z=0,
  forward is +Y, triangles CCW outward with i8 face normal + RGB color.
Hero meshes target <=480 triangles and <=500 vertices each; the hard
loader limit is 512 vertices (fixed emitter buffer in main_ps2.cpp).

Usage:
  python build_meshes_v3.py --src-header ../meshes_embedded.h \
      --out-header ../meshes_embedded.h
"""
import argparse
import math
import os
import re
import sys

import numpy as np

MESH_NAMES = [
    "MESH_CAR_SEDAN", "MESH_CAR_VAN", "MESH_CAR_POLICE", "MESH_CAR_HATCH",
    "MESH_TREE_OAK", "MESH_TREE_PINE", "MESH_BUSH", "MESH_ROCK",
    "MESH_CHAR_FULL", "MESH_CHAR_TORSO_HEAD", "MESH_CHAR_ARM", "MESH_CHAR_LEG",
    "MESH_BED", "MESH_DESK", "MESH_CHAIR", "MESH_COMPUTER", "MESH_STOVE",
    "MESH_FRIDGE", "MESH_SINK", "MESH_SHOWER", "MESH_TOILET", "MESH_SHELF",
    "MESH_BENCH", "MESH_TABLE", "MESH_CRATE", "MESH_POT", "MESH_TRASH_BIN",
    "MESH_LAMP_FLOOR", "MESH_STREET_LAMP", "MESH_HYDRANT", "MESH_STREET_SIGN",
    "MESH_CONE", "MESH_HOUSE_A", "MESH_HOUSE_B", "MESH_BARRIER",
    "MESH_UTILITY_BOX",
]
# Meshes carried over 1:1 (geometry, normals, colors, dims) from the
# previous header: interior furniture and small props that already read
# well at PS2 distance. Everything else is regenerated below.
KEPT = {
    "MESH_BED", "MESH_DESK", "MESH_CHAIR", "MESH_COMPUTER", "MESH_STOVE",
    "MESH_FRIDGE", "MESH_SINK", "MESH_SHOWER", "MESH_TOILET", "MESH_SHELF",
    "MESH_TABLE", "MESH_CRATE", "MESH_POT", "MESH_LAMP_FLOOR",
    "MESH_HYDRANT", "MESH_STREET_SIGN", "MESH_CONE", "MESH_BARRIER",
    "MESH_UTILITY_BOX",
}
MAX_TRIS_HERO = 480
MAX_VERTS = 500


def _col(c, f=1.0):
    return tuple(min(1.0, max(0.0, float(x) * f)) for x in c)


class Builder:
    """Triangle soup builder in meters (x right, y forward, z up).

    Closed primitives get an automatic outward-winding fix via their
    signed volume, so ring order conventions cannot invert a part.
    Flat quads/discs are oriented against an explicit outward hint.
    """

    def __init__(self):
        self.verts = []
        self.tris = []
        self.cols = []
        self.groups = []

    def _v(self, p):
        self.verts.append((float(p[0]), float(p[1]), float(p[2])))
        return len(self.verts) - 1

    def tri(self, a, b, c, col, group=""):
        self.tris.append((a, b, c))
        self.cols.append(tuple(float(x) for x in col))
        self.groups.append(group)

    def quad(self, a, b, c, d, col, group=""):
        # triangles (a,b,c) (a,c,d); a-b-c-d around the quad
        self.tri(a, b, c, col, group)
        self.tri(a, c, d, col, group)

    def fix_component(self, start):
        """Flip tris[start:] if their signed volume is negative."""
        v = self.verts
        vol = 0.0
        for a, b, c in self.tris[start:]:
            p0 = np.array(v[a]); p1 = np.array(v[b]); p2 = np.array(v[c])
            vol += float(np.dot(p0, np.cross(p1, p2)))
        if vol < 0.0:
            for i in range(start, len(self.tris)):
                a, b, c = self.tris[i]
                self.tris[i] = (a, c, b)

    def box(self, center, size, col, group="", rot=None):
        """Box; rot is a 3x3 whose columns are the local axes in world."""
        cx, cy, cz = center
        sx, sy, sz = (size[0] / 2.0, size[1] / 2.0, size[2] / 2.0)
        start = len(self.tris)
        corners = []
        for dx, dy, dz in ((-sx, -sy, -sz), (sx, -sy, -sz), (sx, sy, -sz),
                           (-sx, sy, -sz), (-sx, -sy, sz), (sx, -sy, sz),
                           (sx, sy, sz), (-sx, sy, sz)):
            p = np.array([dx, dy, dz])
            if rot is not None:
                p = rot @ p
            corners.append(self._v((p[0] + cx, p[1] + cy, p[2] + cz)))
        faces = [(0, 3, 2, 1), (4, 5, 6, 7), (0, 1, 5, 4),
                 (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)]
        for a, b, c, d in faces:
            self.quad(corners[a], corners[b], corners[c], corners[d], col, group)
        self.fix_component(start)
        return corners

    def flat_quad(self, p0, p1, p2, p3, col, group="", hint=(0, 1, 0)):
        """Single quad p0-p1-p2-p3, wound so its normal matches hint."""
        n = np.cross(np.array(p1) - np.array(p0), np.array(p2) - np.array(p0))
        if float(np.dot(n, np.array(hint, dtype=float))) < 0.0:
            p1, p3 = p3, p1
        a = self._v(p0); b = self._v(p1); c = self._v(p2); d = self._v(p3)
        self.quad(a, b, c, d, col, group)

    def disc(self, center, radius, axis, col, group="", sides=10, upper_only=False):
        """Flat fan disc perpendicular to axis (+x/-x/+y/-y), facing along
        axis sign. For wheels/arches axis is x in the Y-Z plane."""
        ax = np.array(axis, dtype=float)
        ax = ax / (np.linalg.norm(ax) or 1.0)
        # plane basis u x v = ax
        ref = np.array([0.0, 0.0, 1.0])
        if abs(float(ax @ ref)) > 0.9:
            ref = np.array([0.0, 1.0, 0.0])
        u = np.cross(ref, ax); u = u / (np.linalg.norm(u) or 1.0)
        w = np.cross(ax, u)
        c = np.array(center, dtype=float)
        ci = self._v(c)
        ring = []
        n = sides
        for i in range(n):
            th = 2.0 * math.pi * i / n
            p = c + u * (math.cos(th) * radius) + w * (math.sin(th) * radius)
            ring.append(self._v(p))
        for i in range(n):
            j = (i + 1) % n
            self.tri(ci, ring[i], ring[j], col, group)
        # orient: fan normal must point along +ax
        a, b, cc = self.tris[-1]
        nrm = np.cross(np.array(self.verts[b]) - np.array(self.verts[a]),
                       np.array(self.verts[cc]) - np.array(self.verts[a]))
        if float(nrm @ ax) < 0.0:
            for i in range(len(self.tris) - n, len(self.tris)):
                x, y, z = self.tris[i]
                self.tris[i] = (x, z, y)
        return ci, ring

    def loft(self, rings, color_fn, group="", cap_start=True, cap_end=True):
        """Connect closed rings (equal point counts, ordered around the
        profile). color_fn(seg, quad_j, center)->rgb. Caps are fans to
        the ring centroid. Closed lofts are winding-fixed by volume."""
        start = len(self.tris)
        ring_idx = [[self._v(p) for p in ring] for ring in rings]
        n = len(rings[0])
        for s in range(len(rings) - 1):
            lo, hi = ring_idx[s], ring_idx[s + 1]
            for j in range(n):
                k = (j + 1) % n
                cen = tuple((np.array(rings[s][j]) + np.array(rings[s + 1][j]) +
                             np.array(rings[s][k]) + np.array(rings[s + 1][k])) / 4.0)
                col = color_fn(s, j, cen) if callable(color_fn) else color_fn
                self.quad(lo[j], lo[k], hi[k], hi[j], col, group)
        if cap_start:
            cen = tuple(np.mean(np.array(rings[0]), axis=0))
            ci = self._v(cen)
            col = color_fn(-1, 0, cen) if callable(color_fn) else color_fn
            for j in range(n):
                k = (j + 1) % n
                self.tri(ci, ring_idx[0][k], ring_idx[0][j], col, group)
        if cap_end:
            cen = tuple(np.mean(np.array(rings[-1]), axis=0))
            ci = self._v(cen)
            col = color_fn(len(rings) - 1, 0, cen) if callable(color_fn) else color_fn
            for j in range(n):
                k = (j + 1) % n
                self.tri(ci, ring_idx[-1][j], ring_idx[-1][k], col, group)
        if cap_start and cap_end:
            self.fix_component(start)
        return ring_idx

    def tube(self, path, sides, color_fn, group="", cap_start=True, cap_end=True,
             up_hint=(0.0, 1.0, 0.0), phase=0.0):
        """Swept tube along path [(center, radius_a, radius_b), ...].
        Closed (capped) tubes are winding-fixed by volume."""
        start = len(self.tris)
        centers = [np.array(p[0], dtype=float) for p in path]
        up = np.array(up_hint, dtype=float)
        ring_idx = []
        for i, c3 in enumerate(centers):
            if i == 0:
                tang = centers[1] - centers[0]
            elif i == len(centers) - 1:
                tang = centers[-1] - centers[-2]
            else:
                tang = centers[i + 1] - centers[i - 1]
            tang = tang / (np.linalg.norm(tang) or 1.0)
            u = np.cross(up, tang)
            if np.linalg.norm(u) < 1e-6:
                u = np.cross(np.array([1.0, 0.0, 0.0]), tang)
            u = u / (np.linalg.norm(u) or 1.0)
            w = np.cross(tang, u)
            ra, rb = path[i][1], path[i][2]
            idx = []
            for kk in range(sides):
                th = phase + 2.0 * math.pi * kk / sides
                p = c3 + u * (math.cos(th) * ra) + w * (math.sin(th) * rb)
                idx.append(self._v(p))
            ring_idx.append(idx)
        for s in range(len(ring_idx) - 1):
            lo, hi = ring_idx[s], ring_idx[s + 1]
            for j in range(sides):
                k = (j + 1) % sides
                cen = tuple((centers[s] + centers[s + 1]) / 2.0)
                col = color_fn(s, j, cen) if callable(color_fn) else color_fn
                self.quad(lo[j], lo[k], hi[k], hi[j], col, group)
        if cap_start:
            ci = self._v(centers[0])
            col = color_fn(-1, 0, tuple(centers[0])) if callable(color_fn) else color_fn
            for j in range(sides):
                k = (j + 1) % sides
                self.tri(ci, ring_idx[0][k], ring_idx[0][j], col, group)
        if cap_end:
            ci = self._v(centers[-1])
            col = color_fn(len(path) - 1, 0, tuple(centers[-1])) if callable(color_fn) else color_fn
            for j in range(sides):
                k = (j + 1) % sides
                self.tri(ci, ring_idx[-1][j], ring_idx[-1][k], col, group)
        if cap_start and cap_end:
            self.fix_component(start)
        return ring_idx

    def blob(self, center, radii, col, group="", seed=1, jitter=0.10):
        """Faceted icosahedron foliage/rock blob with per-face tint jitter."""
        start = len(self.tris)
        t = (1.0 + math.sqrt(5.0)) / 2.0
        raw = [(-1, t, 0), (1, t, 0), (-1, -t, 0), (1, -t, 0),
               (0, -1, t), (0, 1, t), (0, -1, -t), (0, 1, -t),
               (t, 0, -1), (t, 0, 1), (-t, 0, -1), (-t, 0, 1)]
        faces = [(0, 11, 5), (0, 5, 1), (0, 1, 7), (0, 7, 10), (0, 10, 11),
                 (1, 5, 9), (5, 11, 4), (11, 10, 2), (10, 7, 6), (7, 1, 8),
                 (3, 9, 4), (3, 4, 2), (3, 2, 6), (3, 6, 8), (3, 8, 9),
                 (4, 9, 5), (2, 4, 11), (6, 2, 10), (8, 6, 7), (9, 8, 1)]
        rng = np.random.default_rng(seed)
        scale = np.array(radii, dtype=float)
        jit = 1.0 + rng.uniform(-jitter, jitter, size=(len(raw), 3))
        idx = []
        for i, p in enumerate(raw):
            q = np.array(p, dtype=float)
            q = q / np.linalg.norm(q)
            w = (q * jit[i] * scale) + np.array(center, dtype=float)
            idx.append(self._v(w))
        for fi, (a, b, c) in enumerate(faces):
            f = 0.82 + 0.38 * ((fi * 37 + seed * 11) % 10) / 9.0
            self.tri(idx[a], idx[b], idx[c], _col(col, f), group)
        self.fix_component(start)
        return idx


def ring_z(cx, cy, z, rx, ry, sides, yoff=0.0):
    pts = []
    for i in range(sides):
        th = 2.0 * math.pi * i / sides
        pts.append((cx + rx * math.cos(th), cy + yoff + ry * math.sin(th), z))
    return pts


# ------------------------------------------------------------------- cars
GLASS = (0.07, 0.11, 0.17)
TIRE = (0.05, 0.05, 0.055)
HUB = (0.72, 0.74, 0.78)
TRIM = (0.09, 0.09, 0.11)
BUMPER = (0.17, 0.17, 0.19)
HEADLIGHT = (0.97, 0.90, 0.68)
TAILLIGHT = (0.82, 0.07, 0.06)
PLATE = (0.92, 0.92, 0.90)
ARCH_COL = (0.06, 0.06, 0.07)


def _body_ring(y, ws, zt, zb=0.20):
    wb = ws - 0.13
    wt = ws - 0.10
    return [(-wb, y, zb), (-ws, y, 0.34), (-ws, y, 0.74), (-wt, y, zt),
            (wt, y, zt), (ws, y, 0.74), (ws, y, 0.34), (wb, y, zb)]


def _cabin_ring(y, ws, zt, zb, side_z):
    wb = ws - 0.04
    wt = ws - 0.07
    return [(-wb, y, zb), (-ws, y, side_z), (-wt, y, zt),
            (wt, y, zt), (ws, y, side_z), (wb, y, zb)]


def _wheel(b, sign, x_out, cy, radius, width, hub=HUB):
    """Closed 8-gon tire with hub disc, outer face at x_out (sign side).
    A ring vertex sits exactly at the bottom so the tire rests at z=0."""
    sides = 8
    zc = radius
    x_in = x_out - sign * width
    start = len(b.tris)
    rings = []
    for x in (x_in, x_out):
        ring = []
        for k in range(sides):
            a = math.pi + 2.0 * math.pi * k / sides  # a=pi -> bottom point
            ring.append(b._v((x, cy + radius * math.sin(a), zc + radius * math.cos(a))))
        rings.append(ring)
    for k in range(sides):
        j = (k + 1) % sides
        b.quad(rings[0][k], rings[0][j], rings[1][j], rings[1][k], TIRE, "wheel")
    for ring, flip in ((rings[1], False), (rings[0], True)):
        ci = b._v((sign * abs(ring[0][0]) if False else b.verts[ring[0]][0], cy, zc))
        for k in range(sides):
            j = (k + 1) % sides
            if flip:
                b.tri(ci, ring[k], ring[j], TIRE, "wheel")
            else:
                b.tri(ci, ring[j], ring[k], TIRE, "wheel")
    b.fix_component(start)
    # hubcap disc just proud of the outer face
    b.disc((x_out + sign * 0.005, cy, zc), radius * 0.54, (sign, 0, 0), hub, "wheel", sides=8)


def _arch(b, sign, x, cy, radius=0.42):
    """Dark half-disc wheel-well backdrop on the body side."""
    start = len(b.tris)
    zc = 0.20
    ci = b._v((x, cy, zc))
    pts = []
    for k in range(9):
        a = math.pi * k / 8.0
        pts.append(b._v((x, cy + radius * math.cos(a), zc + radius * math.sin(a))))
    for k in range(8):
        b.tri(ci, pts[k], pts[k + 1], ARCH_COL, "arch")
    a, bb, c = b.tris[start]
    n = np.cross(np.array(b.verts[bb]) - np.array(b.verts[a]),
                 np.array(b.verts[c]) - np.array(b.verts[a]))
    if float(n[0]) * sign < 0.0:
        for i in range(start, len(b.tris)):
            x0, y0, z0 = b.tris[i]
            b.tris[i] = (x0, z0, y0)


def _car_lights(b, front_y, rear_y, ws, paint):
    hinge = HEADLIGHT
    for s in (-1, 1):
        b.flat_quad((s * 0.44, front_y, 0.46), (s * 0.78, front_y, 0.46),
                    (s * 0.78, front_y, 0.60), (s * 0.44, front_y, 0.60),
                    hinge, "light", hint=(0, 1, 0))
        b.flat_quad((s * 0.44, rear_y, 0.50), (s * 0.78, rear_y, 0.50),
                    (s * 0.78, rear_y, 0.64), (s * 0.44, rear_y, 0.64),
                    TAILLIGHT, "light", hint=(0, -1, 0))
    b.flat_quad((-0.30, front_y, 0.36), (0.30, front_y, 0.36),
                (0.30, front_y, 0.57), (-0.30, front_y, 0.57), TRIM, "grill", hint=(0, 1, 0))
    b.flat_quad((-0.23, front_y + 0.012, 0.27), (0.23, front_y + 0.012, 0.27),
                (0.23, front_y + 0.012, 0.41), (-0.23, front_y + 0.012, 0.41),
                PLATE, "plate", hint=(0, 1, 0))
    b.flat_quad((-0.23, rear_y - 0.012, 0.30), (0.23, rear_y - 0.012, 0.30),
                (0.23, rear_y - 0.012, 0.44), (-0.23, rear_y - 0.012, 0.44),
                PLATE, "plate", hint=(0, -1, 0))


def _body_color(paint):
    def fn(seg, j, cen):
        if seg < 0:
            return paint
        if j == 7:      # bottom wrap (fake AO under the chassis)
            return (0.07, 0.07, 0.08)
        if j in (0, 6):  # lower bevel / sill shadow band
            return _col(paint, 0.68)
        if j in (1, 5):  # side face
            return _col(paint, 0.96)
        return paint     # shoulder chamfer + top
    return fn


def _cabin_color(paint, glass_top_segs, pillar_segs):
    def fn(seg, j, cen):
        if seg < 0:
            return paint
        if j == 5:
            return TRIM
        if j == 2:  # top: roof panel or windshield / rear glass
            return GLASS if seg in glass_top_segs else paint
        if seg in pillar_segs:
            return paint
        return GLASS
    return fn


def _finish_car(b, kind, paint, axle_f, axle_r, ws_wheel, radius, width,
                front_y, rear_y, mirror_y, mirror_x, mirror_z):
    b.box((0, front_y - 0.07, 0.34), (1.74, 0.16, 0.22), BUMPER, "bumper")
    b.box((0, rear_y + 0.07, 0.34), (1.74, 0.16, 0.22), BUMPER, "bumper")
    for s in (-1, 1):
        b.box((s * (mirror_x + 0.055), mirror_y, mirror_z),
              (0.09, 0.17, 0.12), paint, "mirror")
    for wy in (axle_f, axle_r):
        for s in (-1, 1):
            _wheel(b, s, s * (ws_wheel + 0.01), wy, radius, width)
            _arch(b, s, s * (ws_wheel - 0.02), wy)
    _car_lights(b, front_y + 0.005, rear_y - 0.005, ws_wheel, paint)
    if kind == "sedan":
        b.tube([((0.55, -1.92, 0.24), 0.034, 0.034),
                ((0.55, -2.12, 0.24), 0.031, 0.031)], 6,
               (0.30, 0.30, 0.32), "exhaust", up_hint=(0.0, 0.0, 1.0))


def build_sedan_like(kind):
    """Sedan / police / hatch share the loft body; cabin and trim differ."""
    b = Builder()
    if kind == "hatch":
        paint = (0.07, 0.45, 0.22)
        stations = [(-1.82, 0.84, 0.80), (-1.65, 0.88, 0.88), (-0.9, 0.90, 0.90),
                    (0.2, 0.90, 0.91), (1.15, 0.87, 0.89),
                    (1.58, 0.84, 0.79), (1.82, 0.80, 0.66)]
        cabin = [(-0.92, 0.79, 0.94), (-0.68, 0.77, 1.22), (-0.44, 0.75, 1.40),
                 (0.34, 0.75, 1.42), (0.62, 0.77, 1.18), (0.90, 0.79, 0.95)]
        glass_top = {0, 1, 3, 4}
        pillar = {2}
        axle_f, axle_r = 1.24, -1.24
        ws_wheel, radius, width = 0.88, 0.32, 0.22
    else:
        paint = (0.52, 0.09, 0.11) if kind == "sedan" else (0.93, 0.94, 0.96)
        stations = [(-2.00, 0.86, 0.80), (-1.85, 0.90, 0.88), (-1.0, 0.92, 0.90),
                    (0.0, 0.92, 0.91), (1.05, 0.90, 0.91),
                    (1.72, 0.86, 0.80), (2.00, 0.82, 0.66)]
        cabin = [(-1.02, 0.80, 0.94), (-0.80, 0.77, 1.20), (-0.58, 0.75, 1.40),
                 (-0.10, 0.75, 1.43), (0.16, 0.75, 1.43), (0.66, 0.77, 1.18),
                 (0.95, 0.80, 0.94)]
        glass_top = {0, 1, 4, 5}
        pillar = {3}
        axle_f, axle_r = 1.32, -1.32
        ws_wheel, radius, width = 0.92, 0.33, 0.22
    rings = [_body_ring(y, ws, zt) for (y, ws, zt) in stations]
    b.loft(rings, _body_color(paint), "body")
    crings = [_cabin_ring(y, ws, zt, 0.76, 1.02) for (y, ws, zt) in cabin]
    b.loft(crings, _cabin_color(paint, glass_top, pillar), "cabin")
    half = 2.10 if kind != "hatch" else 1.95
    _finish_car(b, kind, paint, axle_f, axle_r, ws_wheel, radius, width,
                half - 0.10, -(half - 0.10), 0.72, cabin[-2][1], 1.12)
    if kind == "police":
        blue = (0.08, 0.22, 0.80)
        for s in (-1, 1):
            x = s * (0.925 + 0.004)
            b.flat_quad((x, -1.55, 0.78), (x, -1.55, 0.58), (x, 1.15, 0.58),
                        (x, 1.15, 0.78), blue, "stripe", hint=(s, 0, 0))
        b.box((-0.295, -0.02, 1.50), (0.55, 0.26, 0.14), (0.85, 0.08, 0.08), "lightbar")
        b.box((0.295, -0.02, 1.50), (0.55, 0.26, 0.14), blue, "lightbar")
    if kind == "hatch":
        b.box((0, -0.86, 1.29), (1.34, 0.20, 0.045), paint, "spoiler")
    return b


def build_van():
    """Heim-Bulli: high-roof municipal van, cargo box + sloped cab front."""
    b = Builder()
    paint = (0.13, 0.28, 0.68)
    stations = [(-2.00, 0.90, 0.98), (-1.00, 0.94, 1.00), (0.6, 0.94, 1.00),
                (1.55, 0.92, 0.94), (2.00, 0.84, 0.72)]
    rings = [_body_ring(y, ws, zt, zb=0.22) for (y, ws, zt) in stations]
    b.loft(rings, _body_color(paint), "body")
    upper = [(-2.03, 0.90, 1.94), (-1.85, 0.91, 1.97), (0.55, 0.91, 1.98),
             (0.95, 0.91, 1.98), (1.28, 0.90, 1.74), (1.52, 0.90, 1.16),
             (1.78, 0.88, 1.03)]
    urings = []
    for (y, ws, zt) in upper:
        urings.append(_cabin_ring(y, ws, zt, 0.88, 1.32))
    # segs: 0 rear, 1 cargo roof, 2 cab roof, 3-4 windshield, 5 cowl
    def van_color(seg, j, cen):
        if seg < 0:
            return paint
        if j == 5:
            return TRIM
        if j == 2:
            return GLASS if seg in (3, 4) else paint
        return GLASS if seg in (2, 3, 4) else paint
    b.loft(urings, van_color, "cabin")
    _finish_car(b, "van", paint, 1.35, -1.35, 0.94, 0.34, 0.24,
                2.00, -2.00, 1.30, 0.90, 1.35)
    # cargo side window bands (follow the side slant), cab glass, rear glass
    for s in (-1, 1):
        x0 = s * 0.904
        x1 = s * 0.868
        b.flat_quad((x0, -1.75, 1.42), (x0, 0.70, 1.42), (x1, 0.70, 1.76),
                    (x1, -1.75, 1.76), GLASS, "glassband", hint=(s, 0, 0))
        # light side stripe along the lower body
        b.flat_quad((s * 0.947, -1.85, 0.66), (s * 0.947, -1.85, 0.50),
                    (s * 0.947, 1.55, 0.50), (s * 0.947, 1.55, 0.66),
                    (0.82, 0.84, 0.86), "stripe", hint=(s, 0, 0))
    b.flat_quad((-0.55, -2.036, 1.30), (0.55, -2.036, 1.30),
                (0.55, -2.036, 1.78), (-0.55, -2.036, 1.78), GLASS, "rearglass",
                hint=(0, -1, 0))
    # roof rack: two rails + two cross bars on the cargo roof
    for s in (-1, 1):
        b.box((s * 0.55, -0.55, 2.005), (0.05, 2.1, 0.05), TRIM, "rack")
    for yy in (-1.45, 0.35):
        b.box((0, yy, 2.005), (1.15, 0.05, 0.05), TRIM, "rack")
    return b


# ------------------------------------------------------------------ human
SKIN = (0.76, 0.55, 0.42)
HAIR_C = (0.16, 0.11, 0.08)
JACKET = (0.22, 0.27, 0.40)
JACKET_D = (0.14, 0.17, 0.27)
SHIRT_C = (0.80, 0.78, 0.72)
BELT_C = (0.25, 0.17, 0.10)
TROUSERS = (0.30, 0.31, 0.40)
SHOES_C = (0.17, 0.12, 0.09)


def _loft_z(b, rings, sides, color, group, cap_start=True, cap_end=True):
    """Elliptical vertical loft. rings: (z, rx, ry, yoff) bottom to top."""
    rr = [ring_z(0.0, 0.0, z, rx, ry, sides, yoff) for (z, rx, ry, yoff) in rings]
    return b.loft(rr, color, group, cap_start=cap_start, cap_end=cap_end)


def build_human():
    """Stylized PS2 pedestrian, 1.76 m, facing +Y, feet at z=0.

    Shaped head with a tapered jaw and a hairline that sits lower at
    the back, a tapered neck seated in a wider jacket collar, a torso
    whose top ring slopes from the raised back down to the shoulder
    tips, arms hanging with a slight forward elbow bend, and hands
    tilted to continue the forearm line, tapered to the fingertips.
    Primitive counts, sides, colors and overall height are unchanged
    from the previous build (341-figur)."""
    b = Builder()

    def shaped(z, rx, ry, sides, yoff=0.0):
        return [list(p) for p in ring_z(0.0, 0.0, z, rx, ry, sides, yoff)]

    # head: jaw -> cheek -> cranium -> crown (8-sided, flat shaded)
    rr = []
    for (z, rx, ry, yoff) in [(1.524, 0.069, 0.078, 0.004), (1.628, 0.092, 0.100, -0.002),
                              (1.735, 0.062, 0.070, -0.006)]:
        ring = shaped(z, rx, ry, 8, yoff)
        if z < 1.60:  # jaw: front/back pulled in, side points slightly down
            for p in ring:
                p[1] = yoff + (p[1] - yoff) * 0.90
            ring[0][2] -= 0.006; ring[4][2] -= 0.006
        else:
            for p in ring:
                p[1] += (z - 1.628) * 0.05  # crown leans a touch forward
        rr.append([tuple(p) for p in ring])
    b.loft(rr, SKIN, "head")
    # hair shell: lower at the back, raised hairline in front
    def hair_col(seg, j, cen):
        return HAIR_C
    rr = []
    for (z, rx, ry, yoff) in [(1.650, 0.098, 0.106, -0.006), (1.742, 0.070, 0.078, -0.010)]:
        ring = shaped(z, rx, ry, 6, yoff)
        if z < 1.70:  # 6-sided ring: i=4,5 back, i=1,2 front
            ring[4][2] -= 0.012; ring[5][2] -= 0.012
            ring[1][2] += 0.006; ring[2][2] += 0.006
        rr.append([tuple(p) for p in ring])
    b.loft(rr, hair_col, "hair", cap_start=False, cap_end=True)
    # nose: small tilted wedge on the face front (+Y)
    ang = math.radians(-18.0)
    rot = np.array([[1, 0, 0], [0, math.cos(ang), -math.sin(ang)],
                    [0, math.sin(ang), math.cos(ang)]])
    b.box((0.0, 0.098, 1.608), (0.030, 0.034, 0.052), SKIN, "head", rot=rot)
    # neck + collar: tapered neck seated in a wider collar
    b.tube([((0.0, 0.001, 1.445), 0.057, 0.063),
            ((0.0, 0.005, 1.550), 0.051, 0.057)], 6, SKIN, "neck")
    _loft_z(b, [(1.442, 0.116, 0.101, 0.009), (1.502, 0.095, 0.086, 0.005)],
            6, JACKET_D, "collar")
    # torso: jacket hem -> chest -> shoulders (8-sided loft); the top
    # ring slopes from the raised back down to the shoulder tips
    def torso_col(seg, j, cen):
        return JACKET_D if seg == 0 else JACKET
    rr = []
    for (z, rx, ry, yoff) in [(0.930, 0.150, 0.107, 0.000), (1.200, 0.160, 0.112, 0.002),
                              (1.400, 0.188, 0.122, 0.000), (1.495, 0.166, 0.105, -0.004)]:
        ring = shaped(z, rx, ry, 8, yoff)
        if z > 1.49:  # shoulder line: tips drop, back rises toward the neck
            ring[0][2] -= 0.020; ring[4][2] -= 0.020
            ring[6][2] += 0.007; ring[2][2] += 0.003
        elif z > 1.39:  # deltoid rounding on the shoulder ring
            ring[0][2] -= 0.008; ring[4][2] -= 0.008
        rr.append([tuple(p) for p in ring])
    b.loft(rr, torso_col, "torso")
    # shirt front panel in the jacket opening
    rows = [(1.360, 0.046, 0.123), (1.240, 0.040, 0.118), (1.185, 0.032, 0.115)]
    prev = None
    for (z, hw, sy) in rows:
        cur = ((-hw, sy, z), (hw, sy, z))
        if prev is not None:
            b.flat_quad(prev[0], prev[1], cur[1], cur[0], SHIRT_C, "torso", hint=(0, 1, 0))
        prev = cur
    # belt + pelvis
    _loft_z(b, [(0.925, 0.161, 0.117, 0.0), (0.995, 0.161, 0.117, 0.0)],
            6, BELT_C, "belt")
    _loft_z(b, [(0.855, 0.140, 0.102, 0.0), (0.950, 0.154, 0.111, 0.0)],
            6, TROUSERS, "pelvis")
    # arms: sleeve tubes with a slight forward elbow bend; hands tilted
    # to continue the forearm line, tapered toward the fingertips
    for s, sname in ((-1, "left"), (1, "right")):
        fwd = 0.004 if s > 0 else 0.0  # subtle right-hand lead
        b.tube([((s * 0.190, -0.002, 1.428), 0.056, 0.052),
                ((s * 0.242, 0.020, 1.208), 0.045, 0.042)], 6, JACKET, f"arm-{sname}")
        b.tube([((s * 0.242, 0.020, 1.228), 0.044, 0.041),
                ((s * 0.254, 0.052 + fwd, 0.882), 0.034, 0.030)], 6, JACKET, f"arm-{sname}")
        tilt = math.radians(13.0)
        rot = np.array([[1, 0, 0], [0, math.cos(tilt), -math.sin(tilt)],
                        [0, math.sin(tilt), math.cos(tilt)]])
        center = (s * 0.2555, 0.058 + fwd, 0.802)
        corners = b.box(center, (0.050, 0.030, 0.140), SKIN, f"hand-{sname}", rot=rot)
        tip = np.array([b.verts[i] for i in corners[:4]])
        c0 = tip.mean(axis=0)
        for ci in corners[:4]:  # taper the fingertip ring (first 4 corners)
            p = c0 + (np.array(b.verts[ci]) - c0) * 0.68
            b.verts[ci] = tuple(p)
    # legs: tapered trouser tubes hip -> knee -> ankle, then shoes
    for s, sname in ((-1, "left"), (1, "right")):
        b.tube([((s * 0.094, 0.000, 0.985), 0.082, 0.086),
                ((s * 0.104, 0.004, 0.520), 0.066, 0.070),
                ((s * 0.112, 0.010, 0.095), 0.047, 0.051)], 6, TROUSERS, f"leg-{sname}")
        rr = [ring_z(s * 0.112, 0.0, 0.018, 0.047, 0.096, 6, 0.038),
              ring_z(s * 0.112, 0.0, 0.105, 0.045, 0.062, 6, 0.004)]
        b.loft(rr, SHOES_C, f"shoe-{sname}", cap_start=True, cap_end=False)
    return b


# ------------------------------------------------------------------ trees
# 337-ps2baum tree core: organic near/driver-height trees for the two
# actually placed meshes MESH_TREE_OAK (id 4) and MESH_TREE_PINE (id 5).
# Oak: 7-ring tapered trunk with root flare, elliptical sections and a
# slight bend; three limbs with staggered collared bases and arced
# paths; six displaced, tilted foliage lobes plus one small lower tuft.
# Per-face leaf colours form a shadow gradient (cool/dark underside ->
# warm/bright top) so the crown reads from below at driver height.
# Pine: tapered flared trunk and four scalloped drooping tiers (12
# sides, angular radius/height wave) instead of three plain cones;
# shade rises from the dark rim to the bright tips.
# Counts stay near the previous slices: oak 193 verts / 330 tris
# (exact), pine 185 verts / 306 -> 310 tris. Heights (fit 5.5 / 6.0 m),
# mesh ids, placements, far-proxy silhouettes and all other meshes are
# unchanged. No boxes/quads-as-blocks in the tree builders.
BARK = (0.33, 0.21, 0.12)
BARK_D = (0.26, 0.17, 0.10)
OAK_LEAF = (0.16, 0.36, 0.16)
PINE_LEAF = (0.10, 0.28, 0.14)
BUSH_LEAF = (0.15, 0.38, 0.16)
ROCK_C = (0.50, 0.50, 0.48)

_ICO337_FACES = [(0, 11, 5), (0, 5, 1), (0, 1, 7), (0, 7, 10), (0, 10, 11),
                 (1, 5, 9), (5, 11, 4), (11, 10, 2), (10, 7, 6), (7, 1, 8),
                 (3, 9, 4), (3, 4, 2), (3, 2, 6), (3, 6, 8), (3, 8, 9),
                 (4, 9, 5), (2, 4, 11), (6, 2, 10), (8, 6, 7), (9, 8, 1)]


def _ico337_dirs():
    t = (1.0 + math.sqrt(5.0)) / 2.0
    raw = [(-1, t, 0), (1, t, 0), (-1, -t, 0), (1, -t, 0),
           (0, -1, t), (0, 1, t), (0, -1, -t), (0, 1, -t),
           (t, 0, -1), (t, 0, 1), (-t, 0, -1), (-t, 0, 1)]
    out = []
    for p in raw:
        q = np.array(p, dtype=float)
        out.append(q / np.linalg.norm(q))
    return out


def _tree337_shape(d, seed):
    """Smooth direction-only displacement (shared verts stay welded,
    so lobes deform without cracks or per-vertex noise)."""
    s = seed * 1.37
    n = (math.sin(d[0] * 4.3 + s) * math.sin(d[2] * 5.1 - s * 0.7) * 0.55
         + math.sin(d[1] * 5.7 + d[0] * 3.1 + s * 2.0) * 0.30
         + math.sin(d[2] * 9.0 + d[1] * 4.0 - s) * 0.15)
    return max(0.74, min(1.28, 1.0 + 0.20 * n))


def _tree337_cluster(b, center, radii, seed, tint):
    """One organic foliage lobe: yawed/tilted displaced icosahedron with
    a gently flattened underside; per-face gradient paints the shaded
    underside cool and dark, the sunlit top warm and bright."""
    start = len(b.tris)
    yaw = seed * 0.91
    cy_, sy_ = math.cos(yaw), math.sin(yaw)
    tilt_x = math.sin(seed * 2.3) * 0.20
    tilt_y = math.cos(seed * 1.9) * 0.14
    ctx_, stx = math.cos(tilt_x), math.sin(tilt_x)
    cty_, sty = math.cos(tilt_y), math.sin(tilt_y)
    idx = []
    cen = np.array(center, dtype=float)
    rad = np.array(radii, dtype=float)
    for d in _ico337_dirs():
        q = np.array([cy_ * d[0] - sy_ * d[1], sy_ * d[0] + cy_ * d[1], d[2]])
        q = np.array([q[0], ctx_ * q[1] - stx * q[2], stx * q[1] + ctx_ * q[2]])
        q = np.array([cty_ * q[0] + sty * q[2], q[1], -sty * q[0] + cty_ * q[2]])
        sp = _tree337_shape(q, seed)
        lp = q * sp * rad
        lp[0] += 0.10 * math.sin(seed * 1.7) * lp[2]
        flat = -0.58 * rad[2]
        if lp[2] < flat:
            lp[2] = flat + (lp[2] - flat) * 0.72
        idx.append(b._v(tuple(lp + cen)))
    for (a, bb, c) in _ICO337_FACES:
        pts = [np.array(b.verts[idx[a]]), np.array(b.verts[idx[bb]]),
               np.array(b.verts[idx[c]])]
        cz = float(np.mean([p[2] for p in pts]))
        h = max(0.0, min(1.0, (cz - (center[2] - radii[2] * 0.55)) / (radii[2] * 1.5)))
        f = tint * (0.68 + 0.62 * h)
        warm = 1.0 + 0.16 * h
        col = (OAK_LEAF[0] * f * warm * 1.06,
               OAK_LEAF[1] * f,
               OAK_LEAF[2] * f * (1.14 - 0.22 * h))
        b.tri(idx[a], idx[bb], idx[c], _col(col, 1.0), "canopy")
    b.fix_component(start)
    return idx


def _tree337_octa(b, center, radii, seed, tint):
    """Small 6-vertex lobe (8 faces) for a tucked lower side tuft."""
    start = len(b.tris)
    yaw = seed * 0.77
    cy_, sy_ = math.cos(yaw), math.sin(yaw)
    raw = [(1, 0, 0), (-1, 0, 0), (0, 1, 0), (0, -1, 0), (0, 0, 1), (0, 0, -1)]
    idx = []
    cen = np.array(center, dtype=float)
    rad = np.array(radii, dtype=float)
    for d in raw:
        q = np.array([cy_ * d[0] - sy_ * d[1], sy_ * d[0] + cy_ * d[1], d[2]], float)
        sp = _tree337_shape(q, seed)
        idx.append(b._v(tuple(q * sp * rad + cen)))
    faces = [(0, 2, 4), (2, 1, 4), (1, 3, 4), (3, 0, 4),
             (2, 0, 5), (1, 2, 5), (3, 1, 5), (0, 3, 5)]
    for (a, bb, c) in faces:
        pts = [np.array(b.verts[idx[a]]), np.array(b.verts[idx[bb]]),
               np.array(b.verts[idx[c]])]
        cz = float(np.mean([p[2] for p in pts]))
        h = max(0.0, min(1.0, (cz - (center[2] - radii[2])) / (2.0 * radii[2])))
        f = tint * (0.66 + 0.60 * h)
        col = (OAK_LEAF[0] * f, OAK_LEAF[1] * f, OAK_LEAF[2] * f * (1.12 - 0.2 * h))
        b.tri(idx[a], idx[bb], idx[c], _col(col, 1.0), "canopy")
    b.fix_component(start)
    return idx


# Oak trunk axis rings (z, cx, cy, r): root flare -> taper, slight bend.
_OAK337_AXIS = [(0.00, 0.00, 0.00, 0.335),
                (0.10, 0.01, 0.01, 0.255),
                (0.55, 0.03, 0.00, 0.198),
                (1.20, 0.02, -0.02, 0.158),
                (1.85, 0.05, -0.03, 0.126),
                (2.45, 0.04, -0.05, 0.102),
                (3.02, 0.06, -0.04, 0.078)]


def _oak337_axis_at(z):
    ax = _OAK337_AXIS
    if z <= ax[0][0]:
        return ax[0][1], ax[0][2]
    for i in range(len(ax) - 1):
        z0, x0, y0, _r0 = ax[i]
        z1, x1, y1, _r1 = ax[i + 1]
        if z0 <= z <= z1:
            t = (z - z0) / max(1e-6, z1 - z0)
            return x0 + (x1 - x0) * t, y0 + (y1 - y0) * t
    return ax[-1][1], ax[-1][2]


def _oak337_trunk_col(seg, j, cen):
    f = 0.66 + 0.44 * (seg / 5.0 if seg >= 0 else 0.0)
    f *= 1.0 + (((j * 29 + seg * 7) % 5) - 2) * 0.03
    return _col(BARK, f)


def build_oak():
    """Oak (337): tapered trunk with root flare, elliptical sections and
    a slight bend; three limbs with staggered collared bases (origins at
    different heights on the axis, thick base rings seated in the trunk)
    and arced two-segment paths into the crown; six displaced tilted
    lobes plus one small lower tuft, shaded by a per-face gradient from
    the cool dark underside to the warm bright top. Fit to 5.5 m as
    before; 193 verts / 330 tris (slice-neutral)."""
    b = Builder()
    rings = []
    for (z, cx, cy, r) in _OAK337_AXIS:
        k = 1.05 if (rings and len(rings) % 2) else 0.95
        rings.append(ring_z(cx, cy, z, r * k, r / k, 8))
    b.loft(rings, _oak337_trunk_col, "trunk")
    limbs = [  # (origin z on axis, azimuth deg, tip xyz)
        (2.42, 25.0, (1.02, 0.52, 3.28)),
        (2.66, 160.0, (-0.95, -0.45, 3.18)),
        (2.82, 285.0, (0.18, -0.88, 3.38)),
    ]
    for (oz, azd, tip) in limbs:
        ox, oy = _oak337_axis_at(oz)
        az = math.radians(azd)
        dx, dy = math.cos(az), math.sin(az)
        mid = (ox + (tip[0] - ox) * 0.45, oy + (tip[1] - oy) * 0.45,
               oz + (tip[2] - oz) * 0.45 + 0.16)
        b.tube([((ox, oy, oz), 0.088, 0.082),
                (mid, 0.050, 0.047),
                (tip, 0.020, 0.019)], 6, _col(BARK, 1.16), "branch",
               cap_start=False, cap_end=True)
    _tree337_cluster(b, (0.0, 0.0, 3.86), (1.28, 1.36, 1.02), seed=3, tint=1.00)
    _tree337_cluster(b, (1.04, 0.58, 3.28), (0.72, 0.70, 0.62), seed=5, tint=0.92)
    _tree337_cluster(b, (-1.00, -0.52, 3.22), (0.78, 0.74, 0.66), seed=7, tint=1.06)
    _tree337_cluster(b, (0.26, -0.96, 3.52), (0.72, 0.66, 0.60), seed=11, tint=0.97)
    _tree337_cluster(b, (-0.16, 0.88, 3.58), (0.80, 0.74, 0.68), seed=13, tint=1.10)
    _tree337_cluster(b, (0.08, 0.12, 4.70), (0.92, 0.92, 0.78), seed=17, tint=1.14)
    _tree337_octa(b, (-0.70, -0.80, 2.98), (0.50, 0.48, 0.40), seed=19, tint=0.86)
    return b


def _pine337_trunk_col(seg, j, cen):
    f = 0.68 + 0.38 * (seg / 3.0 if seg >= 0 else 0.0)
    f *= 1.0 + (((j * 31 + seg * 11) % 5) - 2) * 0.03
    return _col(BARK_D, f)


_PINE337_AXIS = [(0.00, 0.00, 0.00, 0.255),
                 (0.12, 0.01, 0.00, 0.190),
                 (0.90, 0.02, -0.01, 0.136),
                 (1.90, 0.01, -0.02, 0.098),
                 (3.10, 0.03, -0.02, 0.068)]


def _pine337_tier(b, z0, r0, z1, sides, phase, tint):
    """One drooping tier: rim ring with angular radius/height wave, a
    narrower mid ring and a small apex ring leaning slightly off-axis.
    Face colour is darkest at the rim, brightest toward the tip, so
    the stacked tiers separate in shade from below."""
    h = z1 - z0
    apex_off = 0.05 * (phase % 3 + 1) * (1 if phase % 2 == 0 else -1)
    rings = []
    profiles = [(z0, r0, 0.0), (z0 + 0.48 * h, r0 * 0.54, 0.45), (z1, 0.055, 1.0)]
    for (rz, rr, ri) in profiles:
        pts = []
        for k in range(sides):
            th = 2.0 * math.pi * k / sides
            rm = 1.0 + 0.10 * math.sin(3 * th + phase) + 0.05 * math.sin(6 * th + phase * 1.7)
            zm = 0.0
            if ri == 0.0:
                zm = 0.07 * r0 * (math.sin(5 * th + phase * 2.3))
            cxo = apex_off * ri
            pts.append((cxo + rr * rm * math.cos(th), rr * rm * math.sin(th), rz + zm))
        rings.append(pts)

    def tier_col(seg, j, cen, _t=tint, _z0=z0, _h=h):
        f = _t
        if seg == 0:
            f *= 0.88
        elif seg == 1:
            f *= 1.00
        if seg < 0:
            f *= 1.05
        warm_h = max(0.0, min(1.0, (cen[2] - _z0) / _h))
        return _col((PINE_LEAF[0] * (0.94 + 0.14 * warm_h),
                     PINE_LEAF[1],
                     PINE_LEAF[2] * (1.10 - 0.20 * warm_h)), f)

    b.loft(rings, tier_col, "canopy", cap_start=False, cap_end=True)


def build_pine():
    """Pine (337): tapered trunk with root flare and four scalloped,
    drooping tiers (12 sides with angular wave) instead of three plain
    stacked cones; per-face shade rises from the dark rim to the bright
    tips. Fit to 6.0 m as before; 185 verts / 310 tris (was 306)."""
    b = Builder()
    rings = [ring_z(cx, cy, z, r, r, 7) for (z, cx, cy, r) in _PINE337_AXIS]
    b.loft(rings, _pine337_trunk_col, "trunk")
    tiers = [(1.30, 1.03, 2.78, 0.88, 1.3),
             (2.38, 0.87, 3.88, 0.94, 2.9),
             (3.38, 0.66, 4.78, 1.04, 4.4),
             (4.28, 0.44, 5.35, 1.14, 5.8)]
    for (z0, r0, z1, tint, phase) in tiers:
        _pine337_tier(b, z0, r0, z1, 12, phase, tint)
    return b



def build_bush():
    """Three squashed foliage blobs on a stub trunk, 1.10 m tall."""
    b = Builder()
    _loft_z(b, [(0.0, 0.09, 0.09, 0.0), (0.22, 0.055, 0.055, 0.0)],
            6, BARK, "trunk")
    b.blob((0.0, 0.0, 0.62), (0.72, 0.72, 0.48), BUSH_LEAF, "canopy", seed=4)
    b.blob((0.55, 0.30, 0.50), (0.48, 0.46, 0.36), _col(BUSH_LEAF, 1.12), "canopy", seed=6)
    b.blob((-0.52, -0.28, 0.52), (0.50, 0.48, 0.38), _col(BUSH_LEAF, 0.88), "canopy", seed=8)
    return b


def build_rock():
    """Faceted rock, flattened underside, 0.90 m tall after fitting."""
    b = Builder()
    b.blob((0.0, 0.0, 0.42), (0.85, 0.85, 0.48), ROCK_C, "rock", seed=9, jitter=0.22)
    v = np.array(b.verts)
    v[:, 2] = np.maximum(v[:, 2], 0.0)
    b.verts = [tuple(p) for p in v]
    return b


# ----------------------------------------------------------------- houses
# 326-haus house core: modeled wall panels with real window/door
# openings, recessed reveals (Fensterlaibung), thin-shell roof with
# eave break (Traufe), fascia + soffit bands, recessed gables with
# Ortgang verge boards. House A = red clinker (Klinker), house B =
# plaster (Putz). Outer extents (roof_x, roof_half_y, ridge_z, height)
# stay as passed in, so placement scaling, AABB collision and the
# mesh radius/halfZ culling envelope are unchanged.
WALL_A = (0.58, 0.32, 0.22)
ROOF_A = (0.50, 0.19, 0.12)
WALL_B = (0.84, 0.81, 0.75)
ROOF_B = (0.38, 0.42, 0.52)
WIN_GLASS = (0.10, 0.14, 0.20)
FRAME_C = (0.92, 0.92, 0.90)
DOOR_C = (0.32, 0.22, 0.16)
FOUND_C = (0.46, 0.46, 0.44)
HOUSE_FOUND_C = (0.32, 0.31, 0.30)
REVEAL_A = (0.88, 0.83, 0.72)
REVEAL_B = (0.80, 0.77, 0.69)
SOFFIT_C = (0.80, 0.76, 0.68)
ROOF_T = 0.16


def _vcache(b, cache, p):
    key = (round(float(p[0]), 4), round(float(p[1]), 4), round(float(p[2]), 4))
    i = cache.get(key)
    if i is None:
        i = b._v(p)
        cache[key] = i
    return i


def _quad_hint(b, cache, pts, col, group, hint):
    """Shared-vertex quad pts[0..3] around, wound so normal matches hint."""
    idx = [_vcache(b, cache, p) for p in pts]
    n = np.cross(np.array(pts[1], float) - np.array(pts[0], float),
                 np.array(pts[2], float) - np.array(pts[0], float))
    if float(np.dot(n, np.array(hint, float))) < 0.0:
        idx = [idx[0], idx[3], idx[2], idx[1]]
    b.quad(idx[0], idx[1], idx[2], idx[3], col, group)
    return idx


def _tri_hint(b, cache, pts, col, group, hint):
    idx = [_vcache(b, cache, p) for p in pts]
    n = np.cross(np.array(pts[1], float) - np.array(pts[0], float),
                 np.array(pts[2], float) - np.array(pts[0], float))
    if float(np.dot(n, np.array(hint, float))) < 0.0:
        idx = [idx[0], idx[2], idx[1]]
    b.tri(idx[0], idx[1], idx[2], col, group)
    return idx


def _fan_hint(b, cache, pts, col, group, hint):
    """Flat fan over a planar polygon pts (3D), normal along hint."""
    cen = tuple(np.mean(np.array(pts, float), axis=0))
    ci = _vcache(b, cache, cen)
    idx = [_vcache(b, cache, p) for p in pts]
    n = np.cross(np.array(pts[1], float) - np.array(cen, float),
                 np.array(pts[2], float) - np.array(cen, float))
    if float(np.dot(n, np.array(hint, float))) < 0.0:
        idx.reverse()
    for i in range(len(idx)):
        b.tri(ci, idx[i], idx[(i + 1) % len(idx)], col, group)


def _wall_panel(b, cache, axis, fixed, u0, u1, z0, z1, openings, col,
                group, vary=0.03):
    """Wall face grid with rectangular holes, shared vertices.

    axis 'y': plane y=fixed, u=x. axis 'x': plane x=fixed, u=y.
    Cells whose centre falls in an opening are skipped; grid lines
    align with every opening edge, so holes are exact rectangles.
    The top cell row is darkened slightly (eave shadow band)."""
    s = 1.0 if fixed >= 0 else -1.0
    us = sorted(set([u0, u1] + [o[0] for o in openings] + [o[1] for o in openings]))
    zs = sorted(set([z0, z1] + [o[2] for o in openings] + [o[3] for o in openings]))
    for ci in range(len(us) - 1):
        for ri in range(len(zs) - 1):
            cu0, cu1, zr0, zr1 = us[ci], us[ci + 1], zs[ri], zs[ri + 1]
            if cu1 - cu0 < 1e-6 or zr1 - zr0 < 1e-6:
                continue
            mu, mz = (cu0 + cu1) / 2.0, (zr0 + zr1) / 2.0
            if any(o[0] + 1e-9 < mu < o[1] - 1e-9 and
                   o[2] + 1e-9 < mz < o[3] - 1e-9 for o in openings):
                continue
            f = 1.0 + vary * (((ci * 7 + ri * 13) % 3) - 1)
            if zr1 >= z1 - 1e-9:
                f *= 0.94
            cc = _col(col, f)
            if axis == "y":
                pts = [(cu0, fixed, zr0), (cu1, fixed, zr0),
                       (cu1, fixed, zr1), (cu0, fixed, zr1)]
                hint = (0.0, s, 0.0)
            else:
                pts = [(fixed, cu0, zr0), (fixed, cu1, zr0),
                       (fixed, cu1, zr1), (fixed, cu0, zr1)]
                hint = (s, 0.0, 0.0)
            _quad_hint(b, cache, pts, cc, group, hint)


def _opening_finish(b, cache, axis, fixed, rect, depth, reveal_c,
                    frame_c, glass_c, kind="window", inset_m=0.09,
                    inset_g=0.06, sill_rise_v=0.045):
    """Recessed opening: reveal jambs (Laibung) from the wall face to
    an inner frame plane at `depth`, frame strips, glass (window) or
    door leaf + door glass. Bottom reveal slopes up inward (sill)."""
    u0, u1, z0, z1 = rect
    s = 1.0 if fixed >= 0 else -1.0

    def P(u, z, inward):
        off = fixed - s * inward
        return (u, off, z) if axis == "y" else (off, u, z)

    if axis == "y":
        h_left, h_right, h_out = (1.0, 0.0, 0.0), (-1.0, 0.0, 0.0), (0.0, s, 0.0)
    else:
        h_left, h_right, h_out = (0.0, 1.0, 0.0), (0.0, -1.0, 0.0), (s, 0.0, 0.0)
    m = inset_m
    iu0, iu1, iz1 = u0 + m, u1 - m, z1 - m
    iz0 = z0 if kind == "door" else z0 + m
    sill_rise = sill_rise_v if (kind != "door" and z0 > 0.001) else 0.0
    o00, o10, o11, o01 = P(u0, z0, 0.0), P(u1, z0, 0.0), P(u1, z1, 0.0), P(u0, z1, 0.0)
    i00 = P(iu0, iz0 + sill_rise, depth)
    i10 = P(iu1, iz0 + sill_rise, depth)
    i11 = P(iu1, iz1, depth)
    i01 = P(iu0, iz1, depth)
    _quad_hint(b, cache, [o00, o01, i01, i00], reveal_c, "reveal", h_left)
    _quad_hint(b, cache, [o10, i10, i11, o11], reveal_c, "reveal", h_right)
    _quad_hint(b, cache, [o01, o11, i11, i01], reveal_c, "reveal", (0.0, 0.0, -1.0))
    if z0 > 0.001:
        _quad_hint(b, cache, [o00, i00, i10, o10], reveal_c, "reveal", (0.0, 0.0, 1.0))
    if kind == "door":
        _quad_hint(b, cache, [i00, i10, i11, i01], DOOR_C, "door", h_out)
        uc = (u0 + u1) / 2.0
        gz0, gz1 = z0 + 1.42, z0 + 1.82
        _quad_hint(b, cache,
                   [P(uc - 0.24, gz0, depth - 0.004), P(uc + 0.24, gz0, depth - 0.004),
                    P(uc + 0.24, gz1, depth - 0.004), P(uc - 0.24, gz1, depth - 0.004)],
                   glass_c, "doorglass", h_out)
        return
    g = inset_g
    gu0, gu1 = iu0 + g, iu1 - g
    gz0, gz1 = iz0 + sill_rise + g, iz1 - g
    f00 = P(iu0, iz0 + sill_rise, depth)
    f10 = P(iu1, iz0 + sill_rise, depth)
    f11 = P(iu1, iz1, depth)
    f01 = P(iu0, iz1, depth)
    g00 = P(gu0, gz0, depth)
    g10 = P(gu1, gz0, depth)
    g11 = P(gu1, gz1, depth)
    g01 = P(gu0, gz1, depth)
    _quad_hint(b, cache, [f00, f10, g10, g00], frame_c, "winframe", h_out)
    _quad_hint(b, cache, [g00, g10, g11, g01], glass_c, "winglass", h_out)
    _quad_hint(b, cache, [g01, g11, f11, f01], frame_c, "winframe", h_out)
    _quad_hint(b, cache, [f00, g00, g01, f01], frame_c, "winframe", h_out)
    _quad_hint(b, cache, [g10, f10, f11, g11], frame_c, "winframe", h_out)
    dd = depth - 0.004
    uc, zc = (gu0 + gu1) / 2.0, (gz0 + gz1) / 2.0
    _quad_hint(b, cache,
               [P(uc - 0.035, gz0, dd), P(uc + 0.035, gz0, dd),
                P(uc + 0.035, gz1, dd), P(uc - 0.035, gz1, dd)],
               frame_c, "winframe", h_out)
    _quad_hint(b, cache,
               [P(gu0, zc - 0.035, dd), P(gu1, zc - 0.035, dd),
                P(gu1, zc + 0.035, dd), P(gu0, zc + 0.035, dd)],
               frame_c, "winframe", h_out)


def _slope_z(y, rh, yb, eave, ridge):
    """Outer roof slope height at |y| (eave break at yb)."""
    ay = abs(y)
    zb = eave + 0.22 * (ridge - eave)
    if ay <= yb:
        return zb + (ridge - zb) * (yb - ay) / max(yb, 1e-6)
    return eave + (zb - eave) * (rh - ay) / max(rh - yb, 1e-6)


def _win_rect(u, z):
    return (u - 0.45, u + 0.45, z - 0.525, z + 0.525)


def _house(walls, roof_half_y, roof_x, eave_z, ridge_z, under_z, wall_c,
           roof_c, front_wins, back_wins, side_wins, door_x, door_y,
           chimney_x, height, dormer=False, reveal_c=(0.85, 0.81, 0.71)):
    # under_z is kept for call compatibility; the roof underside now
    # follows the outer profile at ROOF_T below it (thin shell).
    b = Builder()
    cache = {}
    wx, wy, wz = walls
    rh = roof_half_y
    yb = rh * 0.72
    zb = eave_z + 0.22 * (ridge_z - eave_z)
    b.box((0, 0, 0.11), (wx + 0.10, wy + 0.10, 0.22), HOUSE_FOUND_C,
          "foundation")
    door_rect = (door_x - 0.49, door_x + 0.49, 0.0, 1.96)
    front_rects = [_win_rect(x, z) for (x, z) in front_wins]
    back_rects = [_win_rect(x, z) for (x, z) in back_wins]
    z_top_fb = _slope_z(wy / 2.0, rh, yb, eave_z, ridge_z) - ROOF_T
    _wall_panel(b, cache, "y", wy / 2.0, -wx / 2.0, wx / 2.0, 0.0, z_top_fb,
                front_rects + [door_rect], wall_c, "walls")
    _wall_panel(b, cache, "y", -wy / 2.0, -wx / 2.0, wx / 2.0, 0.0, z_top_fb,
                back_rects, wall_c, "walls")
    for (x, z) in front_wins:
        _opening_finish(b, cache, "y", wy / 2.0, _win_rect(x, z), 0.15,
                        reveal_c, FRAME_C, WIN_GLASS)
    _opening_finish(b, cache, "y", wy / 2.0, door_rect, 0.12, reveal_c,
                    FRAME_C, WIN_GLASS, kind="door")
    for (x, z) in back_wins:
        _opening_finish(b, cache, "y", -wy / 2.0, _win_rect(x, z), 0.15,
                        reveal_c, FRAME_C, WIN_GLASS)
    for s in (1, -1):
        if s > 0:
            rects = [_win_rect(y, z) for (ss, y, z) in side_wins if ss > 0]
        else:
            rects = [_win_rect(y, z) for (ss, y, z) in side_wins if ss < 0]
        _wall_panel(b, cache, "x", s * wx / 2.0, -wy / 2.0, wy / 2.0, 0.0,
                    wz, rects, wall_c, "walls")
        for r in rects:
            _opening_finish(b, cache, "x", s * wx / 2.0, r, 0.15,
                            reveal_c, FRAME_C, WIN_GLASS)
    # recessed gable walls (in the wx/2 plane, under the roof shell)
    zu = _slope_z(wy / 2.0, rh, yb, eave_z, ridge_z) - ROOF_T
    gpts = [(-wy / 2.0, wz), (-wy / 2.0, zu)]
    if yb < wy / 2.0:
        gpts.append((-yb, zb - ROOF_T))
    gpts.append((0.0, ridge_z - ROOF_T))
    if yb < wy / 2.0:
        gpts.append((yb, zb - ROOF_T))
    gpts += [(wy / 2.0, zu), (wy / 2.0, wz)]
    for s in (1, -1):
        pts = [(s * wx / 2.0, y, z) for (y, z) in gpts]
        _fan_hint(b, cache, pts, _col(wall_c, 0.94), "gable", (float(s), 0.0, 0.0))
    # thin-shell roof: outer profile with eave break, underside offset
    outer = [(-rh, eave_z), (-yb, zb), (0.0, ridge_z), (yb, zb), (rh, eave_z)]
    under = [(-(rh - 0.02), eave_z - ROOF_T), (-yb, zb - ROOF_T),
             (0.0, ridge_z - ROOF_T), (yb, zb - ROOF_T),
             (rh - 0.02, eave_z - ROOF_T)]
    loop_yz = outer + list(reversed(under))
    rings = [[(x, yy, zz) for (yy, zz) in loop_yz]
             for x in (-roof_x, -wx / 2.0, wx / 2.0, roof_x)]
    fascia_c = _col(roof_c, 0.50)
    traufe_c = _col(roof_c, 0.80)

    def roof_col(seg, j, cen):
        if j in (0, 3):
            return traufe_c
        if j in (1, 2):
            return roof_c
        if j in (4, 9):
            return fascia_c
        return SOFFIT_C

    start = len(b.tris)
    b.loft(rings, roof_col, "roof", cap_start=False, cap_end=False)
    b.fix_component(start)
    # Ortgang verge boards close the shell ends along the profile
    verge_c = _col(roof_c, 0.55)
    for s in (1, -1):
        xe = s * roof_x
        for i in range(4):
            (y0o, z0o), (y1o, z1o) = outer[i], outer[i + 1]
            (y0u, z0u), (y1u, z1u) = under[i], under[i + 1]
            _quad_hint(b, cache,
                       [(xe, y0o, z0o), (xe, y1o, z1o),
                        (xe, y1u, z1u), (xe, y0u, z0u)],
                       verge_c, "verge", (float(s), 0.0, 0.0))
    # chimney (top flush with overall height)
    b.box((chimney_x, 0, height - 0.55), (0.55, 0.55, 1.05),
          (0.55, 0.30, 0.22), "chimney")
    b.box((chimney_x, 0, height - 0.045), (0.66, 0.66, 0.09),
          HOUSE_FOUND_C, "chimney")
    # door step
    b.box((door_x, door_y + 0.28, 0.09), (1.20, 0.55, 0.18), HOUSE_FOUND_C,
          "step")
    if dormer:
        _dormer(b, cache, wall_c, roof_c, reveal_c, rh, yb, eave_z, ridge_z)
    return b


def _dormer(b, cache, wall_c, roof_c, reveal_c, rh, yb, eave, ridge):
    """Gabled dormer on the front slope (house A): front panel with a
    real recessed window, side cheeks, two roof planes."""
    dx = -1.6
    yf = rh * 0.69
    zf0 = _slope_z(yf, rh, yb, eave, ridge) - 0.02
    zt = zf0 + 0.74
    zr = zt + 0.17
    yback = yf - 1.05
    win = (dx - 0.35, dx + 0.35, zf0 + 0.10, zf0 + 0.66)
    _wall_panel(b, cache, "y", yf, dx - 0.48, dx + 0.48, zf0, zt, [win],
                wall_c, "dormer", vary=0.0)
    _opening_finish(b, cache, "y", yf, win, 0.10, reveal_c, FRAME_C,
                    WIN_GLASS, inset_m=0.05, inset_g=0.04, sill_rise_v=0.02)
    for s in (1, -1):
        _quad_hint(b, cache,
                   [(dx + s * 0.48, yf, zf0 + 0.02), (dx + s * 0.48, yf, zt),
                    (dx + s * 0.48, yback, zt - 0.16),
                    (dx + s * 0.48, yback, zf0 + 0.02)],
                   _col(wall_c, 0.97), "dormer", (float(s), 0.0, 0.0))
    roofdc = _col(roof_c, 0.85)
    for s in (1, -1):
        _quad_hint(b, cache,
                   [(dx, yf, zr), (dx + s * 0.57, yf, zt - 0.03),
                    (dx + s * 0.57, yback - 0.10, zt - 0.03),
                    (dx, yback - 0.10, zr)],
                   roofdc, "dormerroof", (float(s) * 0.7, 0.0, 0.7))
    front = [(dx - 0.48, yf, zt), (dx + 0.48, yf, zt),
             (dx + 0.57, yf, zt - 0.03), (dx, yf, zr),
             (dx - 0.57, yf, zt - 0.03)]
    _fan_hint(b, cache, front, _col(wall_c, 0.94), "dormer", (0.0, 1.0, 0.0))


def build_house_a():
    return _house(walls=(6.9, 5.2, 2.60), roof_half_y=2.92, roof_x=3.75,
                  eave_z=2.75, ridge_z=4.62, under_z=2.62, wall_c=WALL_A,
                  roof_c=ROOF_A,
                  front_wins=[(-2.4, 1.55), (-0.9, 1.55), (2.3, 1.55)],
                  back_wins=[(-1.8, 1.55), (1.4, 1.55)],
                  side_wins=[(1, 0.0, 1.55), (-1, 0.0, 1.55)],
                  door_x=0.85, door_y=2.60, chimney_x=2.2, height=4.81,
                  dormer=True, reveal_c=REVEAL_A)


def build_house_b():
    return _house(walls=(6.8, 4.1, 3.05), roof_half_y=2.285, roof_x=3.685,
                  eave_z=3.20, ridge_z=4.30, under_z=3.07, wall_c=WALL_B,
                  roof_c=ROOF_B,
                  front_wins=[(-2.2, 1.05), (-2.2, 2.35), (0.4, 2.35),
                              (2.2, 2.35), (0.4, 1.05)],
                  back_wins=[(-1.4, 1.35), (1.4, 1.35)],
                  side_wins=[(1, 0.0, 2.35), (-1, 0.0, 2.35)],
                  door_x=2.2, door_y=2.05, chimney_x=-2.4, height=4.51,
                  dormer=False, reveal_c=REVEAL_B)


# -------------------------------------------------------------- street props
LAMP_C = (0.16, 0.20, 0.18)
LAMP_GLASS = (0.95, 0.88, 0.62)


def build_street_lamp():
    """Centered post lantern (yaw-independent like the previous lamp):
    flared base, tapered pole, square glass lantern with cone cap."""
    b = Builder()
    _loft_z(b, [(0.0, 0.130, 0.130, 0.0), (0.18, 0.095, 0.095, 0.0),
                (0.42, 0.062, 0.062, 0.0)], 8, LAMP_C, "base")

    def pole_col(seg, j, cen):
        return _col(LAMP_C, 0.85) if seg == 0 else LAMP_C
    b.tube([((0.0, 0.0, 0.30), 0.050, 0.050), ((0.0, 0.0, 1.40), 0.042, 0.042),
            ((0.0, 0.0, 2.60), 0.036, 0.036), ((0.0, 0.0, 3.72), 0.032, 0.032)],
           8, pole_col, "pole")

    def lamp_col(seg, j, cen):
        if seg == 1:
            return LAMP_GLASS
        return LAMP_C
    _loft_z(b, [(3.66, 0.150, 0.150, 0.0), (3.78, 0.175, 0.175, 0.0),
                (4.02, 0.195, 0.195, 0.0), (4.10, 0.205, 0.205, 0.0),
                (4.30, 0.055, 0.055, 0.0)], 4, lamp_col, "lantern")
    b.box((0.0, 0.0, 4.325), (0.07, 0.07, 0.05), LAMP_C, "finial")
    return b


def build_bench():
    """Slatted bench, spans X 0.44 / Y 0.21 / Z 0.50 (placement scale 1.9)."""
    b = Builder()
    wood = (0.55, 0.38, 0.24)
    metal = (0.20, 0.21, 0.22)
    for s in (-1, 1):
        b.box((s * 0.17, 0.0, 0.15), (0.05, 0.19, 0.30), metal, "legs")
    for dy in (-0.065, 0.0, 0.065):
        b.box((0.0, dy, 0.315), (0.44, 0.055, 0.035), wood, "seat")
    ang = math.radians(-10.0)
    rot = np.array([[1, 0, 0], [0, math.cos(ang), -math.sin(ang)],
                    [0, math.sin(ang), math.cos(ang)]])
    for s in (-1, 1):
        b.box((s * 0.17, -0.105, 0.40), (0.05, 0.04, 0.26), metal, "back", rot=rot)
    for zz in (0.395, 0.475):
        b.box((0.0, -0.112, zz), (0.44, 0.035, 0.075), wood, "back", rot=rot)
    return b


def build_trash_bin():
    """Galvanized bin with rim band and lid handle, 0.65 m tall."""
    b = Builder()
    def bin_col(seg, j, cen):
        return (0.30, 0.36, 0.32) if seg == 3 else (0.44, 0.50, 0.45)
    _loft_z(b, [(0.0, 0.125, 0.125, 0.0), (0.04, 0.137, 0.137, 0.0),
                (0.50, 0.162, 0.162, 0.0), (0.575, 0.178, 0.178, 0.0),
                (0.615, 0.170, 0.170, 0.0)], 8, bin_col, "bin")
    b.box((0.0, 0.0, 0.635), (0.17, 0.045, 0.04), (0.25, 0.28, 0.26), "handle")
    return b


# ------------------------------------------------------------ fit + emit
def fit_builder(b, fit_axis=None, fit_target=None):
    """Uniform-scale (optional), center X/Y on bbox, base z=0. In place."""
    if not b.verts:
        return b
    v = np.array(b.verts, dtype=np.float64)
    if fit_axis is not None:
        ax = "xyz".index(fit_axis)
        span = float(v[:, ax].max() - v[:, ax].min())
        if span > 0:
            v = v * (fit_target / span)
    mn = v.min(axis=0)
    mx = v.max(axis=0)
    v[:, 0] -= (mn[0] + mx[0]) / 2.0
    v[:, 1] -= (mn[1] + mx[1]) / 2.0
    v[:, 2] -= mn[2]
    b.verts = [tuple(p) for p in v]
    return b


def subset_builder(src, groups, target_h):
    """Extract tris whose group is in groups, renormalized like the old
    pipeline subsets: bbox-centered X/Y, base z=0, height = target_h."""
    out = Builder()
    keep = [i for i, g in enumerate(src.groups) if g in groups]
    used = {}
    for ti in keep:
        local = []
        for idx in src.tris[ti]:
            if idx not in used:
                used[idx] = len(out.verts)
                out.verts.append(src.verts[idx])
            local.append(used[idx])
        out.tri(local[0], local[1], local[2], src.cols[ti], src.groups[ti])
    return fit_builder(out, "z", target_h)


def finalize(b, name):
    """Meters -> millimeter shorts, i8 normals, drop mm-degenerate tris."""
    v = np.array(b.verts, dtype=np.float64)
    t = np.array(b.tris, dtype=np.int64)
    c = np.array(b.cols, dtype=np.float64)
    nrm_f = np.zeros((len(t), 3))
    if len(t):
        a = v[t[:, 0]]; bb = v[t[:, 1]]; cc = v[t[:, 2]]
        n = np.cross(bb - a, cc - a)
        ln = np.linalg.norm(n, axis=1)
        ln[ln == 0] = 1.0
        nrm_f = n / ln[:, None]
    vmm = np.clip(np.rint(v * 1000.0), -32768, 32767).astype(np.int64)
    if len(t):
        p0 = vmm[t[:, 0]]; p1 = vmm[t[:, 1]]; p2 = vmm[t[:, 2]]
        cr = np.cross(p1 - p0, p2 - p0)
        keep = np.linalg.norm(cr, axis=1) > 0
        dropped = int((~keep).sum())
        if dropped:
            print(f"  warn {name}: dropped {dropped} mm-degenerate tris")
            t = t[keep]; c = c[keep]; nrm_f = nrm_f[keep]
        used = np.unique(t.ravel())
        remap = -np.ones(len(v), dtype=np.int64)
        remap[used] = np.arange(len(used))
        vmm = vmm[used]
        t = remap[t]
    nrm = np.clip(np.rint(nrm_f * 127.0), -127, 127).astype(np.int64)
    col = np.clip(np.rint(np.clip(c, 0.0, 1.0) * 255.0), 0, 255).astype(np.int64)
    return {"verts_mm": vmm, "tris": t, "normals": nrm, "colors": col}


def parse_header(path):
    """Parse an existing meshes_embedded.h into per-mesh slices."""
    txt = open(path, encoding="utf-8").read()
    out = {}
    vm = re.search(r"g_ps2MeshVerts\[\] = \{(.*?)\};", txt, re.S)
    verts = np.array([tuple(map(int, g)) for g in
                      re.findall(r"\{(-?\d+),\s*(-?\d+),\s*(-?\d+)\}", vm.group(1))],
                     dtype=np.int64)
    tm = re.search(r"g_ps2MeshTris\[\] = \{(.*?)\};", txt, re.S)
    tris = []
    for g in re.findall(r"\{(\d+),\s*(\d+),\s*(\d+),\s*(-?\d+),\s*(-?\d+),\s*(-?\d+),\s*(\d+),\s*(\d+),\s*(\d+)\}",
                        tm.group(1)):
        tris.append(tuple(map(int, g)))
    tris = np.array(tris, dtype=np.int64)
    dm = re.search(r"g_ps2Meshes\[MESH_COUNT\] = \{(.*?)\};", txt, re.S)
    defs = [(int(g[0]), int(g[1]), int(g[2]), int(g[3]), float(g[4]), float(g[5]))
            for g in re.findall(r"\{(\d+),\s*(\d+),\s*(\d+),\s*(\d+),\s*([\d.]+)f,\s*([\d.]+)f\}",
                                dm.group(1))]
    for i, name in enumerate(MESH_NAMES):
        vo, vc, to, tc, _r, _h = defs[i]
        out[name] = {
            "verts_mm": verts[vo:vo + vc].copy(),
            "tris": (tris[to:to + tc, 0:3] - vo).copy(),
            "normals": tris[to:to + tc, 3:6].copy(),
            "colors": tris[to:to + tc, 6:9].copy(),
        }
    return out


def clean_kept(m):
    """Carry-over cleanup: drop zero-area triangles (invisible slivers
    the old decimation left behind) and ground the base at z=0.
    Geometry, normals and colors of all visible triangles are kept."""
    v = m["verts_mm"].copy()
    t = m["tris"]
    if len(t):
        p0 = v[t[:, 0]]; p1 = v[t[:, 1]]; p2 = v[t[:, 2]]
        cr = np.cross(p1 - p0, p2 - p0)
        keep = np.linalg.norm(cr, axis=1) > 0
        if not bool(keep.all()):
            t = t[keep]
            m = dict(m)
            m["normals"] = m["normals"][keep]
            m["colors"] = m["colors"][keep]
            used = np.unique(t.ravel())
            remap = -np.ones(len(v), dtype=np.int64)
            remap[used] = np.arange(len(used))
            v = v[used]
            t = remap[t]
            m["verts_mm"] = v
            m["tris"] = t
    if len(m["verts_mm"]):
        m = dict(m)
        m["verts_mm"] = m["verts_mm"].copy()
        m["verts_mm"][:, 2] -= int(m["verts_mm"][:, 2].min())
    return m


def write_header(meshes, out_path):
    lines = []
    lines.append("/* meshes_embedded.h - compact PS2 mesh data (EE GCC 3.2.3 compatible).")
    lines.append("   Generated by tools/build_meshes_v3.py (hero meshes procedural,")
    lines.append("   furniture meshes carried over from the previous header).")
    lines.append("   Vertices: millimeter shorts, Z-up, X/Y centered, base at z=0.")
    lines.append("   Triangles: CCW outward winding, i8 face normal, RGB color. */")
    lines.append("#ifndef MESHES_EMBEDDED_H")
    lines.append("#define MESHES_EMBEDDED_H")
    lines.append("")
    lines.append("enum Ps2MeshId {")
    for i, n in enumerate(MESH_NAMES):
        lines.append(f"    {n} = {i},")
    lines.append(f"    MESH_COUNT = {len(MESH_NAMES)}")
    lines.append("};")
    lines.append("")
    lines.append("typedef struct { short x, y, z; } Ps2MeshVert;")
    lines.append("typedef struct { unsigned short a, b, c; signed char nx, ny, nz; unsigned char r, g, b_col; } Ps2MeshTri;")
    lines.append("typedef struct { int vOff, vCount, tOff, tCount; float radius; float halfZ; } Ps2MeshDef;")
    lines.append("")
    all_v, all_t, defs = [], [], []
    v_off = t_off = 0
    for name in MESH_NAMES:
        m = meshes[name]
        v, t = m["verts_mm"], m["tris"]
        nrm, col = m["normals"], m["colors"]
        comps = v.astype(np.float64)
        if len(v):
            mn = comps.min(axis=0); mx = comps.max(axis=0)
            center = (mn + mx) / 2.0
            radius = float(np.max(np.linalg.norm(comps - center, axis=1))) / 1000.0
            half_z = float(mx[2] - mn[2]) / 2000.0
        else:
            radius = half_z = 0.0
        defs.append((v_off, len(v), t_off, len(t), radius, half_z))
        all_v.extend(v.tolist())
        for i in range(len(t)):
            tri = t[i]
            all_t.append((v_off + int(tri[0]), v_off + int(tri[1]), v_off + int(tri[2]),
                          int(nrm[i, 0]), int(nrm[i, 1]), int(nrm[i, 2]),
                          int(col[i, 0]), int(col[i, 1]), int(col[i, 2])))
        v_off += len(v)
        t_off += len(t)

    def emit(arr_name, typ, rows, fmt):
        lines.append(f"static const {typ} {arr_name}[] = {{")
        for r in range(0, len(rows), 6):
            chunk = rows[r:r + 6]
            lines.append("    " + " ".join(fmt(row) + "," for row in chunk))
        lines.append("};")
        lines.append("")

    emit("g_ps2MeshVerts", "Ps2MeshVert", all_v, lambda r: "{%d, %d, %d}" % (r[0], r[1], r[2]))
    emit("g_ps2MeshTris", "Ps2MeshTri", all_t,
         lambda r: "{%d, %d, %d, %d, %d, %d, %d, %d, %d}" % r)
    lines.append("static const Ps2MeshDef g_ps2Meshes[MESH_COUNT] = {")
    for d in defs:
        lines.append("    {%d, %d, %d, %d, %.4ff, %.4ff}," % d)
    lines.append("};")
    lines.append("")
    lines.append("#endif")
    with open(out_path, "w", encoding="utf-8", newline="\n") as fh:
        fh.write("\n".join(lines) + "\n")
    return len(all_v), len(all_t)


def main(argv=None):
    ap = argparse.ArgumentParser()
    ap.add_argument("--src-header", required=True,
                    help="existing meshes_embedded.h (kept meshes source)")
    ap.add_argument("--out-header", required=True)
    args = ap.parse_args(argv)

    kept = parse_header(args.src_header)
    meshes = {}
    for name in MESH_NAMES:
        if name in KEPT:
            meshes[name] = clean_kept(kept[name])

    def add(name, builder, fit_axis=None, fit_target=None, hero=True):
        fit_builder(builder, fit_axis, fit_target)
        m = finalize(builder, name)
        nv, nt = len(m["verts_mm"]), len(m["tris"])
        zmin = int(m["verts_mm"][:, 2].min()) if nv else 0
        dims = ((m["verts_mm"].max(axis=0) - m["verts_mm"].min(axis=0)) / 1000.0).tolist() if nv else [0, 0, 0]
        print(f"{name}: {nv} verts, {nt} tris, dims={[round(x, 2) for x in dims]} zmin_mm={zmin}")
        assert nv <= MAX_VERTS, f"{name}: {nv} verts > {MAX_VERTS}"
        if hero:
            assert nt <= MAX_TRIS_HERO, f"{name}: {nt} tris > {MAX_TRIS_HERO}"
            assert zmin == 0, f"{name}: zmin_mm={zmin} != 0"
        meshes[name] = m
        return m

    add("MESH_CAR_SEDAN", build_sedan_like("sedan"), "y", 4.20)
    add("MESH_CAR_VAN", build_van(), "y", 4.20)
    add("MESH_CAR_POLICE", build_sedan_like("police"), "y", 4.20)
    add("MESH_CAR_HATCH", build_sedan_like("hatch"), "y", 3.90)
    add("MESH_TREE_OAK", build_oak(), "z", 5.5)
    add("MESH_TREE_PINE", build_pine(), "z", 6.0)
    add("MESH_BUSH", build_bush(), "z", 1.10)
    add("MESH_ROCK", build_rock(), "z", 0.90)
    human = build_human()
    add("MESH_CHAR_FULL", human, "z", 1.76)
    # subsets are renormalized from the unfitted human builder (same
    # convention as the old catalog subset targets)
    add("MESH_CHAR_TORSO_HEAD",
        subset_builder(human, {"torso", "head", "hair", "neck", "collar", "belt", "pelvis"}, 0.90))
    add("MESH_CHAR_ARM", subset_builder(human, {"arm-left", "hand-left"}, 0.80))
    add("MESH_CHAR_LEG", subset_builder(human, {"leg-left", "shoe-left"}, 1.00))
    add("MESH_BENCH", build_bench())
    add("MESH_TRASH_BIN", build_trash_bin(), "z", 0.65)
    add("MESH_STREET_LAMP", build_street_lamp(), "z", 4.35)
    add("MESH_HOUSE_A", build_house_a())
    add("MESH_HOUSE_B", build_house_b())

    assert set(meshes) == set(MESH_NAMES), f"missing {set(MESH_NAMES) - set(meshes)}"
    nv, nt = write_header(meshes, args.out_header)
    total_bin = sum(len(m["verts_mm"]) * 6 + len(m["tris"]) * 12 for m in meshes.values())
    print(f"header: {nv} verts, {nt} tris, binary payload {total_bin} bytes, "
          f"file {os.path.getsize(args.out_header)} bytes")
    return 0


if __name__ == "__main__":
    sys.exit(main())









