#!/usr/bin/env python3
"""Append the tennis ball mesh to play469_meshes_embedded.h (529c).

Ball: ITF real size, diameter 68 mm (radius 34 mm, verts in mm, base z=0
so z spans 0..68). Sphere 28x16 segments with per-triangle felt tint
jitter (optic yellow-green) plus a raised white seam ribbon following
the classic wavy tennis seam curve z = 0.62*R*sin(2*longitude) sampled
on the sphere surface. Normals are radial (i8, /127).

The mesh is APPENDED to the existing vertex/triangle arrays and defs;
earlier entries keep their offsets. Offsets are computed from the
defs table. Running twice is refused. Geometry identical to the
parallel-line generator (Ronnie, 17.12.2026).
"""
import math
import re
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
TARGET = HERE / "play469_meshes_embedded.h"

R = 34.0            # mm
LON = 28
LAT = 16            # rings between poles
SEAM_SEG = 72
SEAM_HALF_W = 3.4   # mm ribbon half width
SEAM_LIFT = 0.9     # mm above felt surface

BASE = (186, 208, 54)      # optic yellow felt
SEAM_COL = (243, 241, 231)


def jitter(i, salt):
    h = (i * 2654435761 + salt * 40503) & 0xFFFFFFFF
    h ^= h >> 13
    return (h & 0xFF) / 255.0


def felt_color(tri_idx):
    f = 0.90 + 0.16 * jitter(tri_idx, 7)
    if jitter(tri_idx, 19) < 0.10:      # worn darker felt patch
        f *= 0.82
    return tuple(max(0, min(255, int(round(c * f)))) for c in BASE)


def main():
    text = TARGET.read_bytes().decode("utf-8")
    if "MESH_TENNIS_BALL" in text:
        print("ALREADY_PRESENT play469_meshes_embedded.h has MESH_TENNIS_BALL, refusing double append")
        return 1

    verts = []
    tris = []

    def add_vert(p):
        verts.append(tuple(int(round(v)) for v in p))
        return len(verts) - 1

    def add_tri(a, b, c, col):
        pa, pb, pc = verts[a], verts[b], verts[c]
        ux, uy, uz = pb[0] - pa[0], pb[1] - pa[1], pb[2] - pa[2]
        vx, vy, vz = pc[0] - pa[0], pc[1] - pa[1], pc[2] - pa[2]
        nx, ny, nz = uy * vz - uz * vy, uz * vx - ux * vz, ux * vy - uy * vx
        ln = math.sqrt(nx * nx + ny * ny + nz * nz)
        if ln < 1e-9:
            return
        cx = (pa[0] + pb[0] + pc[0]) / 3.0
        cy = (pa[1] + pb[1] + pc[1]) / 3.0
        cz = (pa[2] + pb[2] + pc[2]) / 3.0 - R
        if nx * cx + ny * cy + nz * cz < 0:   # enforce outward winding
            b, c = c, b
            nx, ny, nz = -nx, -ny, -nz
        mx, my, mz = (pa[0] + pb[0] + pc[0]) / 3.0, (pa[1] + pb[1] + pc[1]) / 3.0, (pa[2] + pb[2] + pc[2]) / 3.0 - R
        ml = max(1e-6, math.sqrt(mx * mx + my * my + mz * mz))
        tris.append((a, b, c,
                     int(round(127 * mx / ml)), int(round(127 * my / ml)), int(round(127 * mz / ml)),
                     col[0], col[1], col[2]))

    # sphere grid, poles duplicated per longitude (simple, closed)
    grid = []
    for li in range(LAT + 1):
        theta = -math.pi / 2.0 + math.pi * li / LAT
        row = []
        for lo in range(LON):
            phi = 2.0 * math.pi * lo / LON
            ct = math.cos(theta)
            p = (R * ct * math.cos(phi), R * ct * math.sin(phi), R + R * math.sin(theta))
            row.append(add_vert(p))
        grid.append(row)
    for li in range(LAT):
        for lo in range(LON):
            lo2 = (lo + 1) % LON
            a, b = grid[li][lo], grid[li][lo2]
            c, d = grid[li + 1][lo2], grid[li + 1][lo]
            ti = len(tris)
            add_tri(a, b, c, felt_color(ti * 2))
            add_tri(a, c, d, felt_color(ti * 2 + 1))

    # seam ribbon: curve point for longitude phi
    def seam_point(phi):
        zr = 0.62 * math.sin(2.0 * phi)
        rr = math.sqrt(max(0.0, 1.0 - zr * zr))
        return (R * rr * math.cos(phi), R * rr * math.sin(phi), R * zr)

    ribbon = []
    for si in range(SEAM_SEG):
        phi = 2.0 * math.pi * si / SEAM_SEG
        p = seam_point(phi)
        pn = seam_point(phi + 0.01)
        n = (p[0] / R, p[1] / R, p[2] / R)
        t = (pn[0] - p[0], pn[1] - p[1], pn[2] - p[2])
        tl = max(1e-9, math.sqrt(t[0] ** 2 + t[1] ** 2 + t[2] ** 2))
        t = (t[0] / tl, t[1] / tl, t[2] / tl)
        s = (t[1] * n[2] - t[2] * n[1], t[2] * n[0] - t[0] * n[2], t[0] * n[1] - t[1] * n[0])
        sl = max(1e-9, math.sqrt(s[0] ** 2 + s[1] ** 2 + s[2] ** 2))
        s = (s[0] / sl, s[1] / sl, s[2] / sl)
        left = add_vert((p[0] + s[0] * SEAM_HALF_W + n[0] * SEAM_LIFT,
                         p[1] + s[1] * SEAM_HALF_W + n[1] * SEAM_LIFT,
                         R + p[2] + s[2] * SEAM_HALF_W + n[2] * SEAM_LIFT))
        right = add_vert((p[0] - s[0] * SEAM_HALF_W + n[0] * SEAM_LIFT,
                          p[1] - s[1] * SEAM_HALF_W + n[1] * SEAM_LIFT,
                          R + p[2] - s[2] * SEAM_HALF_W + n[2] * SEAM_LIFT))
        ribbon.append((left, right))
    for si in range(SEAM_SEG):
        l0, r0 = ribbon[si]
        l1, r1 = ribbon[(si + 1) % SEAM_SEG]
        ti = len(tris)
        add_tri(l0, l1, r1, SEAM_COL if jitter(ti, 31) > 0.15 else (232, 230, 218))
        add_tri(l0, r1, r0, SEAM_COL if jitter(ti, 37) > 0.15 else (232, 230, 218))

    # offsets = actual array lengths (defs are not contiguous in this file)
    def array_len(start_pat, end_pat):
        m = re.search(start_pat, text, re.S)
        if not m:
            return -1
        rest = text[m.start():]
        e = re.search(end_pat, rest, re.S)
        if not e:
            return -1
        return len(re.findall(r"\{[^{}]*\}", rest[:e.start()]))
    v_off = array_len(r"g_ps2MeshVerts\[\] = \{", r"\n\};\nstatic const Ps2MeshTri")
    t_off = array_len(r"g_ps2MeshTris\[\] = \{", r"\n\};\nstatic const Ps2MeshDef")
    if v_off <= 0 or t_off <= 0:
        print("FAIL array lengths v=%d t=%d" % (v_off, t_off))
        return 1
    radius_m = round(R * math.sqrt(3.0) / 1000.0, 4)
    half_z = round(R / 1000.0, 4)

    def fmt_verts():
        out = []
        for i in range(0, len(verts), 6):
            chunk = verts[i:i + 6]
            out.append("    " + ", ".join("{%d, %d, %d}" % v for v in chunk) + ",")
        return "\n".join(out)

    def fmt_tris():
        out = []
        for i in range(0, len(tris), 4):
            chunk = tris[i:i + 4]
            parts = []
            for (a, b, c, nx, ny, nz, r, g, bl) in chunk:
                parts.append("{%d, %d, %d, %d, %d, %d, %d, %d, %d}" % (
                    a + v_off, b + v_off, c + v_off, nx, ny, nz, r, g, bl))
            out.append("    " + ", ".join(parts) + ",")
        return "\n".join(out)

    # 1) enum + count (last mesh id + count from the file)
    em = re.search(r"(    MESH_\w+ = (\d+),\n)(    MESH_COUNT = (\d+))", text)
    if not em or int(em.group(2)) + 1 != int(em.group(4)):
        print("FAIL enum tail not found")
        return 1
    new_id = int(em.group(2)) + 1
    text = text[:em.start()] + em.group(1) + \
        "    MESH_TENNIS_BALL = %d, // gen_tennis_ball_mesh.py: Filz+Naht, 68 mm\n" % new_id + \
        "    MESH_COUNT = %d" % (new_id + 1) + text[em.end():]
    # 2) append verts before end of g_ps2MeshVerts array
    anchor_v = re.search(r"\n\};\nstatic const Ps2MeshTri g_ps2MeshTris", text)
    if not anchor_v:
        print("FAIL verts array end anchor not found")
        return 1
    text = text[:anchor_v.start()] + "\n    /* MESH_TENNIS_BALL verts (appended by gen_tennis_ball_mesh.py) */\n" + fmt_verts() + text[anchor_v.start():]
    # 3) append tris before end of g_ps2MeshTris array
    anchor_t = re.search(r"\n\};\nstatic const Ps2MeshDef g_ps2Meshes", text)
    if not anchor_t:
        print("FAIL tris array end anchor not found")
        return 1
    text = text[:anchor_t.start()] + "\n    /* MESH_TENNIS_BALL tris */\n" + fmt_tris() + text[anchor_t.start():]
    # 4) append def before the closing brace of the defs table
    anchor_d = re.search(r"\n\};\n\n#endif", text)
    if not anchor_d:
        print("FAIL defs end anchor not found")
        return 1
    text = text[:anchor_d.start()] + "\n    {%d, %d, %d, %d, %.4ff, %.4ff}, // MESH_TENNIS_BALL" % (
        v_off, len(verts), t_off, len(tris), radius_m, half_z) + text[anchor_d.start():]
    if "MESH_TENNIS_BALL = %d" % new_id not in text or "MESH_TENNIS_BALL\n" not in text:
        print("FAIL replacement incomplete, file NOT written")
        return 1
    TARGET.write_bytes(text.encode("utf-8"))
    print("TENNIS_MESH_OK verts=%d tris=%d vOff=%d tOff=%d radius=%.4f halfZ=%.4f file=%s" % (
        len(verts), len(tris), v_off, t_off, radius_m, half_z, TARGET))
    return 0


if __name__ == "__main__":
    sys.exit(main())

