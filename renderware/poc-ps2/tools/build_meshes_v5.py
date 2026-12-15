#!/usr/bin/env python3
"""Build meshes_embedded.h v5: keep all 44 v4 meshes 1:1 and append
5 farm meshes (ids 44..48): tractor, barn, silo, flatbed trailer
and round hay bale for disc-streamed farmyards/fields (R16).
Same ABI as build_meshes_v3.py / build_meshes_v4.py.

Usage:
  python build_meshes_v5.py --src-header ../meshes_embedded.h \
      --out-header ../meshes_embedded.h
"""
import argparse
import importlib.util
import math
import os
import sys

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))


def _load(name, path):
    spec = importlib.util.spec_from_file_location(name, path)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


v4 = _load("build_meshes_v4", os.path.join(HERE, "build_meshes_v4.py"))
v3 = v4.v3
Builder = v4.Builder
_col = v4._col
GLASS, TIRE, TRIM = v4.GLASS, v4.TIRE, v4.TRIM
HEADLIGHT, TAILLIGHT = v4.HEADLIGHT, v4.TAILLIGHT

V4_NAMES = list(v3.MESH_NAMES) + list(v4.NEW_NAMES)
NEW_NAMES = ["MESH_TRACTOR", "MESH_BARN", "MESH_SILO", "MESH_TRAILER",
             "MESH_HAY_BALE"]
MAX_VERTS = 2000
MAX_TRIS = 3200


def rot_y(a):
    """Rotation about +Y axis (columns are images of the local axes)."""
    c, s = math.cos(a), math.sin(a)
    return np.array([[c, 0.0, s], [0.0, 1.0, 0.0], [-s, 0.0, c]])


def build_tractor():
    """Farm tractor: tall rear wheels, hood loft, glass cab, fender
    lips, exhaust stack, steps, front hitch. Fit 4.6 m long."""
    b = Builder()
    paint = (0.10, 0.40, 0.16)
    stations = [(-1.90, 0.72, 1.02), (-1.20, 0.78, 1.12), (0.20, 0.82, 1.26),
                (1.35, 0.80, 1.20), (2.00, 0.74, 1.00), (2.25, 0.68, 0.80)]
    rings = [v3._body_ring(y, ws, zt, zb=0.42) for (y, ws, zt) in stations]
    b.loft(rings, v3._body_color(paint), "body")
    cabin = [(-1.85, 0.78, 1.04), (-1.70, 0.80, 1.90), (-1.55, 0.80, 2.52),
             (0.30, 0.80, 2.56), (0.48, 0.78, 1.92), (0.58, 0.76, 1.34)]
    crings = [v3._cabin_ring(y, ws, zt, 1.00, 1.55) for (y, ws, zt) in cabin]
    b.loft(crings, v3._cabin_color(paint, {1, 3}, {2}), "cab")
    # chassis + steps
    b.box((0, -0.1, 0.55), (0.9, 3.4, 0.30), (0.16, 0.17, 0.18), "chassis")
    for s in (-1, 1):
        b.box((s * 0.92, -0.55, 0.42), (0.34, 0.70, 0.07), TRIM, "step")
        b.box((s * 0.92, -0.55, 0.72), (0.34, 0.70, 0.07), TRIM, "step")
        # rear fender lip: tube arc over the big wheel
        path = []
        for k in range(7):
            a = math.pi * k / 6.0
            path.append(((s * 1.02, -1.32 + 0.92 * math.cos(a),
                          0.78 + 0.92 * math.sin(a)), 0.085, 0.085))
        b.tube(path, 7, paint, "fender", up_hint=(1.0, 0.0, 0.0))
    # wheels: big rears, small fronts (HD wheel builder)
    for s in (-1, 1):
        v4.wheel_hd(b, s, s * 1.08, -1.32, 0.78, 0.48)
        v4.wheel_hd(b, s, s * 0.88, 1.48, 0.44, 0.32)
        v3._arch(b, s, s * 0.86, -1.32, 0.84)
    # exhaust stack with rain cap, air intake beside cab
    b.tube([((0.48, 1.52, 1.15), 0.055, 0.050),
            ((0.48, 1.52, 2.25), 0.050, 0.046)], 8, (0.20, 0.20, 0.22),
           "stack", up_hint=(0.0, 1.0, 0.0))
    b.box((0.48, 1.58, 2.32), (0.16, 0.16, 0.04), (0.20, 0.20, 0.22), "raincap")
    b.box((-0.52, 0.75, 1.55), (0.20, 0.24, 0.55), _col(paint, 0.85), "intake")
    # grille + headlights + front weight block + hitch
    b.flat_quad((-0.52, 2.27, 0.55), (0.52, 2.27, 0.55), (0.52, 2.27, 1.05),
                (-0.52, 2.27, 1.05), (0.12, 0.13, 0.14), "grille",
                hint=(0, 1, 0))
    for s in (-1, 1):
        b.disc((s * 0.58, 2.20, 1.02), 0.11, (0, 1, 0), HEADLIGHT, "headlamp",
               sides=12)
        b.disc((s * 0.58, -1.98, 0.85), 0.09, (0, -1, 0), TAILLIGHT, "rearlight",
               sides=10)
    b.box((0, 2.32, 0.42), (0.95, 0.22, 0.30), (0.25, 0.26, 0.28), "weight")
    b.tube([((0, -1.95, 0.62), 0.045, 0.045),
            ((0, -2.45, 0.38), 0.040, 0.036)], 7, TRIM, "drawbar",
           up_hint=(0.0, 0.0, 1.0))
    # beacon on cab roof + mirrors
    b.box((0.30, -1.45, 2.63), (0.16, 0.16, 0.12), (0.95, 0.55, 0.10), "beacon")
    for s in (-1, 1):
        b.tube([((s * 0.78, 0.42, 2.05), 0.020, 0.018),
                ((s * 1.02, 0.48, 2.12), 0.018, 0.016)], 6, TRIM, "mirrorstalk",
               up_hint=(0.0, 0.0, 1.0))
        b.box((s * 1.06, 0.48, 2.12), (0.06, 0.18, 0.14), paint, "mirror")
    return b


def build_barn():
    """Barn 12 x 7.2 m: brick-red walls, metal gable roof, big sliding
    door with diagonal brace, side windows, hay-loft door with fork
    beam above the gable door. Native size, instanced at scale 1."""
    b = Builder()
    wall_c = (0.56, 0.30, 0.22)
    roof_c = (0.36, 0.43, 0.39)
    frame_c = (0.30, 0.24, 0.18)
    wx, wy, wz = 11.0, 6.4, 3.4
    roof_half_y, roof_x, eave_z, ridge_z, under_z = 3.62, 5.95, 3.30, 5.60, 3.15
    b.box((0, 0, wz * 0.5 + 0.15), (wx + 0.3, wy + 0.3, 0.3), v3.FOUND_C,
          "foundation")
    b.box((0, 0, wz * 0.5 + 0.3), (wx, wy, wz), wall_c, "walls")
    # pitched roof prism lofted along X (pattern from _house)
    sec = [(-roof_half_y, eave_z), (0.0, ridge_z), (roof_half_y, eave_z),
           (roof_half_y - 0.32, under_z), (0.0, under_z),
           (-(roof_half_y - 0.32), under_z)]
    rings = [[(x, yy, zz) for (yy, zz) in sec] for x in (-roof_x, roof_x)]

    def roof_col(seg, j, cen):
        if seg < 0:
            return wall_c
        return roof_c if j in (0, 1) else _col(roof_c, 0.68)

    b.loft(rings, roof_col, "roof")
    # ridge cap + eave gutters
    dark = (0.22, 0.23, 0.24)
    b.tube([((-roof_x + 0.08, 0.0, ridge_z + 0.03), 0.07, 0.07),
            ((roof_x - 0.08, 0.0, ridge_z + 0.03), 0.07, 0.07)], 7,
           _col(roof_c, 0.8), "ridge", up_hint=(0.0, 0.0, 1.0))
    for s in (1, -1):
        b.tube([((-roof_x + 0.05, s * (roof_half_y + 0.06), eave_z - 0.05), 0.05, 0.05),
                ((roof_x - 0.05, s * (roof_half_y + 0.06), eave_z - 0.05), 0.05, 0.05)],
               7, dark, "gutter", up_hint=(0.0, 0.0, 1.0))
    # big sliding door on the front (+Y) with rails and diagonal brace
    door_y = wy * 0.5
    door_c = (0.42, 0.30, 0.19)
    b.box((-1.1, door_y + 0.07, 1.75), (3.0, 0.10, 2.9), door_c, "bigdoor")
    for rx in (-3.2, 3.2):
        b.box((rx, door_y + 0.10, 3.28), (0.10, 0.08, 0.10), TRIM, "doorroller")
    b.tube([((-2.9, door_y + 0.12, 3.28), 0.035, 0.035),
            ((1.2, door_y + 0.12, 3.28), 0.035, 0.035)], 6, TRIM, "doorrail",
           up_hint=(0.0, 0.0, 1.0))
    b.box((-1.1, door_y + 0.14, 1.75), (3.3, 0.05, 0.28), frame_c, "doorbrace",
          rot=rot_y(0.72))
    b.box((-1.1, door_y + 0.14, 1.75), (3.3, 0.05, 0.28), frame_c, "doorbrace",
          rot=rot_y(-0.72))
    # personnel door + step beside the big door
    b.box((2.3, door_y + 0.05, 1.25), (1.0, 0.09, 2.1), (0.20, 0.32, 0.24),
          "side door")
    b.box((2.3, door_y + 0.35, 0.10), (1.2, 0.6, 0.2), v3.FOUND_C, "step")
    # hay loft door on +X gable with fork beam sticking out
    b.box((wx * 0.5 + 0.06, 0.0, 4.35), (0.10, 1.5, 1.4), door_c, "loftdoor")
    b.tube([((wx * 0.5 - 0.4, 0.0, 5.15), 0.07, 0.07),
            ((wx * 0.5 + 1.25, 0.0, 5.30), 0.06, 0.05)], 7, frame_c, "forkbeam",
           up_hint=(0.0, 0.0, 1.0))
    b.box((wx * 0.5 + 1.28, 0.0, 5.05), (0.12, 0.12, 0.30), TRIM, "pulley")
    # windows: front pair, back pair, sides
    for (x, z) in ((-4.2, 2.2), (4.2, 2.2)):
        b.box((x, door_y + 0.03, z), (0.95, 0.06, 0.95), v3.WIN_GLASS,
              "frontwin")
        b.box((x, door_y + 0.05, z + 0.53), (1.05, 0.08, 0.08), frame_c,
              "winframe")
    for (x, z) in ((-3.4, 2.2), (0.0, 2.2), (3.4, 2.2)):
        b.box((x, -door_y - 0.03, z), (0.95, 0.06, 0.95), v3.WIN_GLASS,
              "backwin")
        b.box((x, -door_y - 0.05, z + 0.53), (1.05, 0.08, 0.08), frame_c,
              "winframe")
    for s in (-1, 1):
        for yy in (-1.6, 1.6):
            b.box((s * (wx * 0.5 + 0.03), yy, 2.2), (0.06, 0.95, 0.95),
                  v3.WIN_GLASS, "sidewin")
    return b


def build_silo():
    """Concrete stave silo: banded cylinder shaft, metal dome,
    ladder with rungs, top hatch and side unloading chute."""
    b = Builder()
    conc = (0.79, 0.79, 0.76)
    metal = (0.46, 0.51, 0.53)

    def shaft_color(seg, j, cen):
        if seg < 0:
            return conc
        band = int(cen[2] / 1.35) % 2
        return _col(conc, 0.92) if band else conc

    rings = [v3.ring_z(0.0, 0.0, 0.0, 1.65, 1.65, 18),
             v3.ring_z(0.0, 0.0, 0.35, 1.66, 1.66, 18),
             v3.ring_z(0.0, 0.0, 6.0, 1.60, 1.60, 18),
             v3.ring_z(0.0, 0.0, 8.0, 1.55, 1.55, 18),
             v3.ring_z(0.0, 0.0, 8.45, 1.40, 1.40, 18)]
    b.loft(rings, shaft_color, "shaft", cap_start=True, cap_end=False)
    dome = [v3.ring_z(0.0, 0.0, 8.45, 1.42, 1.42, 18),
            v3.ring_z(0.0, 0.0, 9.05, 1.05, 1.05, 18),
            v3.ring_z(0.0, 0.0, 9.50, 0.45, 0.45, 18),
            v3.ring_z(0.0, 0.0, 9.68, 0.07, 0.07, 18)]
    b.loft(dome, metal, "dome", cap_start=False, cap_end=True)
    # base plinth + top hatch
    b.box((0, 0, 0.22), (3.9, 3.9, 0.44), (0.62, 0.62, 0.60), "plinth")
    b.box((0.0, 0.0, 9.62), (0.55, 0.55, 0.22), metal, "hatch")
    # ladder on +Y face: rails + rungs
    for s in (-1, 1):
        b.tube([((s * 0.22, 1.72, 0.3), 0.035, 0.035),
                ((s * 0.22, 1.60, 8.2), 0.035, 0.035)], 6, TRIM, "ladderrail",
               up_hint=(1.0, 0.0, 0.0))
    for i in range(14):
        z = 0.8 + i * 0.52
        b.box((0.0, 1.70 - (z - 0.3) * 0.015, z), (0.44, 0.05, 0.05), TRIM,
              "rung")
    # unloading chute: angled tube from shaft side to a small hopper
    b.tube([((1.35, 0.65, 3.4), 0.17, 0.17),
            ((2.45, 1.05, 1.15), 0.15, 0.15)], 9, metal, "chute",
           up_hint=(0.0, 0.0, 1.0))
    b.box((2.5, 1.1, 1.0), (0.62, 0.62, 0.65), (0.40, 0.44, 0.46), "hopper")
    return b


def build_trailer():
    """Flatbed farm trailer: plank bed, slatted sides, wheels with
    HD builder, drawbar with jack leg, rear lights. Fit 5.0 m."""
    b = Builder()
    wood = (0.52, 0.38, 0.24)
    wood_d = (0.40, 0.29, 0.18)
    metal = (0.30, 0.42, 0.30)
    # bed planks (7 boards along Y)
    for i in range(7):
        x = -0.90 + i * 0.30
        b.box((x, -0.2, 0.92), (0.27, 4.3, 0.09), wood if i % 2 else wood_d,
              "bedplank")
    b.box((0, -0.2, 0.80), (1.9, 4.3, 0.16), metal, "frame")
    # side walls: lower board + slats + top rail, slight outward tilt
    for s in (-1, 1):
        b.box((s * 1.02, -0.2, 1.18), (0.06, 4.3, 0.42), wood, "sideboard",
              rot=v4.rot_x(s * 0.16))
        for i in range(6):
            yy = -2.05 + i * 0.72
            b.box((s * 1.06, yy, 1.52), (0.06, 0.16, 0.55), wood_d, "slat",
                  rot=v4.rot_x(s * 0.16))
        b.box((s * 1.10, -0.2, 1.82), (0.07, 4.3, 0.09), wood_d, "toprail",
              rot=v4.rot_x(s * 0.16))
    # front board (closed), rear open with tailgate dropped look
    b.box((0, 1.98, 1.35), (2.05, 0.06, 0.85), wood, "frontboard")
    b.box((0, -2.38, 1.05), (2.05, 0.06, 0.55), wood_d, "tailgate",
          rot=v4.rot_x(0.5))
    # wheels + mudguards + lights
    for s in (-1, 1):
        v4.wheel_hd(b, s, s * 1.02, -1.15, 0.38, 0.24)
        b.box((s * 1.03, -1.15, 0.86), (0.30, 1.05, 0.07), metal, "mudguard")
        b.box((s * 0.80, -2.42, 0.95), (0.28, 0.05, 0.16), TAILLIGHT, "rearlight")
    # drawbar: two converging tubes to the hitch point + jack leg
    for s in (-1, 1):
        b.tube([((s * 0.75, 1.9, 0.78), 0.045, 0.045),
                ((0.0, 3.15, 0.62), 0.040, 0.036)], 7, metal, "drawbar",
               up_hint=(0.0, 0.0, 1.0))
    b.tube([((0.25, 2.75, 0.70), 0.035, 0.035),
            ((0.25, 2.75, 0.05), 0.030, 0.028)], 6, TRIM, "jackleg",
           up_hint=(1.0, 0.0, 0.0))
    b.disc((0.0, 3.28, 0.62), 0.09, (0, 1, 0), TRIM, "hitch", sides=10)
    return b


def build_hay_bale():
    """Round bale: horizontal straw cylinder (axis X), banded tint
    along its length, radius 0.75 m, base at z=0."""
    b = Builder()
    straw = (0.82, 0.70, 0.38)
    straw_d = (0.68, 0.56, 0.29)

    def bale_color(seg, j, cen):
        if seg < 0:
            return straw
        return straw_d if seg % 2 else straw

    path = [((x, 0.0, 0.75), 0.75, 0.75)
            for x in (-0.62, -0.31, 0.0, 0.31, 0.62)]
    b.tube(path, 14, bale_color, "bale", up_hint=(0.0, 0.0, 1.0))
    return b


def main(argv=None):
    ap = argparse.ArgumentParser()
    ap.add_argument("--src-header", required=True)
    ap.add_argument("--out-header", required=True)
    args = ap.parse_args(argv)
    v3.MESH_NAMES = list(V4_NAMES)
    kept = v3.parse_header(args.src_header)
    meshes = {}
    for name in V4_NAMES:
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
        assert nv <= MAX_VERTS, f"{name}: {nv} verts > {MAX_VERTS}"
        assert nt <= MAX_TRIS, f"{name}: {nt} tris > {MAX_TRIS}"
        assert zmin == 0, f"{name}: zmin_mm={zmin} != 0"
        meshes[name] = m
        return m

    add("MESH_TRACTOR", build_tractor(), "y", 4.60)
    add("MESH_BARN", build_barn())
    add("MESH_SILO", build_silo())
    add("MESH_TRAILER", build_trailer(), "y", 5.00)
    add("MESH_HAY_BALE", build_hay_bale())
    v3.MESH_NAMES = list(V4_NAMES) + NEW_NAMES
    assert set(meshes) == set(v3.MESH_NAMES)
    nv, nt = v3.write_header(meshes, args.out_header)
    txt = open(args.out_header, encoding="utf-8").read()
    txt = txt.replace(
        "Generated by tools/build_meshes_v4.py (36 v3 meshes kept 1:1\n"
        "   plus 8 HD hero meshes ids 36..43: cars, trees, houses).",
        "Generated by tools/build_meshes_v5.py (44 v4 meshes kept 1:1\n"
        "   plus 5 farm meshes ids 44..48: tractor, barn, silo,\n"
        "   trailer, hay bale).")
    open(args.out_header, "w", encoding="utf-8", newline="\n").write(txt)
    total_bin = sum(len(m["verts_mm"]) * 6 + len(m["tris"]) * 12
                    for m in meshes.values())
    print(f"header: {nv} verts, {nt} tris, binary payload {total_bin} "
          f"bytes, file {os.path.getsize(args.out_header)} bytes")
    return 0


if __name__ == "__main__":
    sys.exit(main())
