#!/usr/bin/env python3
"""Tennis ball mesh in play469_meshes_embedded.h (529c, 529c2 billig).

Ball: ITF real size, diameter 68 mm (radius 34 mm, verts in mm, base z=0
so z spans 0..68). 529c2: icosahedron level 1 = 80 triangles / 42 verts
instead of the 984-tri sphere+ribbon (a visible ball must stay well
under ~0.3 ms of CPU transform). The seam is carried by per-triangle
colour: triangles whose centroid lies near the classic wavy seam curve
z = 0.62*R*sin(2*longitude) get the white seam colour, the rest optic
yellow felt with the same per-tri tint jitter as 529c. Normals are
radial (i8, /127), winding outward. Mesh id and offsets stay unchanged
(the ball is appended last; only its counts shrink).

Running the script replaces the existing MESH_TENNIS_BALL blocks
(idempotent). On a header without the ball it appends it (529c path).
"""
import math
import re
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
TARGET = HERE / "play469_meshes_embedded.h"

R = 34.0            # mm
BASE = (186, 208, 54)      # optic yellow felt
SEAM_COL = (243, 241, 231)
SEAM_BAND = 0.28    # rad around the seam curve, centroid distance


def jitter(i, salt):
    h = (i * 2654435761 + salt * 40503) & 0xFFFFFFFF
    h ^= h >> 13
    return (h & 0xFF) / 255.0


def felt_color(tri_idx):
    f = 0.90 + 0.16 * jitter(tri_idx, 7)
    if jitter(tri_idx, 19) < 0.10:      # worn darker felt patch
        f *= 0.82
    return tuple(max(0, min(255, int(round(c * f)))) for c in BASE)


def build_mesh():
    """Icosahedron, one subdivision level, projected to R. Returns
    (verts_mm_int_zshifted, tris[(a,b,c,nx,ny,nz,r,g,b)] local idx)."""
    t = (1.0 + math.sqrt(5.0)) / 2.0
    raw = [(-1, t, 0), (1, t, 0), (-1, -t, 0), (1, -t, 0),
           (0, -1, t), (0, 1, t), (0, -1, -t), (0, 1, -t),
           (t, 0, -1), (t, 0, 1), (-t, 0, -1), (-t, 0, 1)]
    verts = []
    for (x, y, z) in raw:
        ln = math.sqrt(x * x + y * y + z * z)
        verts.append((x / ln * R, y / ln * R, z / ln * R))
    faces = [(0, 11, 5), (0, 5, 1), (0, 1, 7), (0, 7, 10), (0, 10, 11),
             (1, 5, 9), (5, 11, 4), (11, 10, 2), (10, 7, 6), (7, 1, 8),
             (3, 9, 4), (3, 4, 2), (3, 2, 6), (3, 6, 8), (3, 8, 9),
             (4, 9, 5), (2, 4, 11), (6, 2, 10), (8, 6, 7), (9, 8, 1)]
    mid_cache = {}

    def midpoint(a, b):
        key = (a, b) if a < b else (b, a)
        if key in mid_cache:
            return mid_cache[key]
        pa, pb = verts[a], verts[b]
        mx, my, mz = (pa[0] + pb[0]) / 2.0, (pa[1] + pb[1]) / 2.0, (pa[2] + pb[2]) / 2.0
        ln = max(1e-9, math.sqrt(mx * mx + my * my + mz * mz))
        verts.append((mx / ln * R, my / ln * R, mz / ln * R))
        mid_cache[key] = len(verts) - 1
        return mid_cache[key]

    tris_idx = []
    for (a, b, c) in faces:
        ab, bc, ca = midpoint(a, b), midpoint(b, c), midpoint(c, a)
        tris_idx += [(a, ab, ca), (ab, b, bc), (ca, bc, c), (ab, bc, ca)]

    iverts = [(int(round(x)), int(round(y)), int(round(z + R))) for (x, y, z) in verts]
    tris = []
    for ti, (a, b, c) in enumerate(tris_idx):
        pa, pb, pc = verts[a], verts[b], verts[c]
        ux, uy, uz = pb[0] - pa[0], pb[1] - pa[1], pb[2] - pa[2]
        vx, vy, vz = pc[0] - pa[0], pc[1] - pa[1], pc[2] - pa[2]
        nx, ny, nz = uy * vz - uz * vy, uz * vx - ux * vz, ux * vy - uy * vx
        mx, my, mz = (pa[0] + pb[0] + pc[0]) / 3.0, (pa[1] + pb[1] + pc[1]) / 3.0, (pa[2] + pb[2] + pc[2]) / 3.0
        if nx * mx + ny * my + nz * mz < 0:   # enforce outward winding
            b, c = c, b
            nx, ny, nz = -nx, -ny, -nz
        ml = max(1e-6, math.sqrt(mx * mx + my * my + mz * mz))
        dx, dy, dz = mx / ml, my / ml, mz / ml
        # seam colour: centroid direction near z = 0.62*sin(2*phi) curve
        phi = math.atan2(dy, dx)
        zr = 0.62 * math.sin(2.0 * phi)
        rr = math.sqrt(max(0.0, 1.0 - zr * zr))
        dot = dx * rr * math.cos(phi) + dy * rr * math.sin(phi) + dz * zr
        ang = math.acos(max(-1.0, min(1.0, dot)))
        if ang < SEAM_BAND:
            col = SEAM_COL if jitter(ti, 31) > 0.15 else (232, 230, 218)
        else:
            col = felt_color(ti)
        tris.append((a, b, c,
                     int(round(127 * dx)), int(round(127 * dy)), int(round(127 * dz)),
                     col[0], col[1], col[2]))
    return iverts, tris


def fmt_verts(verts):
    out = []
    for i in range(0, len(verts), 6):
        chunk = verts[i:i + 6]
        out.append("    " + ", ".join("{%d, %d, %d}" % v for v in chunk) + ",")
    return "\n".join(out)


def fmt_tris(tris, v_off):
    out = []
    for i in range(0, len(tris), 4):
        chunk = tris[i:i + 4]
        parts = []
        for (a, b, c, nx, ny, nz, r, g, bl) in chunk:
            parts.append("{%d, %d, %d, %d, %d, %d, %d, %d, %d}" %
                         (a + v_off, b + v_off, c + v_off, nx, ny, nz, r, g, bl))
        out.append("    " + ", ".join(parts) + ",")
    return "\n".join(out)


def array_len(text, start_pat, end_pat):
    m = re.search(start_pat, text, re.S)
    if not m:
        return -1
    rest = text[m.start():]
    e = re.search(end_pat, rest, re.S)
    if not e:
        return -1
    return len(re.findall(r"\{[^{}]*\}", rest[:e.start()]))


def main():
    data = TARGET.read_bytes()
    nl = "\r\n" if b"\r\n" in data[:200000] else "\n"
    text = data.decode("utf-8").replace("\r\n", "\n")
    verts, tris = build_mesh()
    radius_m = round(R * math.sqrt(3.0) / 1000.0, 4)
    half_z = round(R / 1000.0, 4)
    v_comment = "    /* MESH_TENNIS_BALL verts (appended by gen_tennis_ball_mesh.py) */\n"
    t_comment = "    /* MESH_TENNIS_BALL tris */\n"

    if "MESH_TENNIS_BALL" in text:
        # replace mode: keep offsets from the existing def, swap blocks+counts
        dm = re.search(r"\{(\d+), (\d+), (\d+), (\d+), [0-9.]+f, [0-9.]+f\}, // MESH_TENNIS_BALL", text)
        if not dm:
            print("FAIL tennis def not found")
            return 1
        v_off, t_off = int(dm.group(1)), int(dm.group(3))
        vi = text.find("/* MESH_TENNIS_BALL verts")
        if vi < 0:
            print("FAIL tennis verts block not found")
            return 1
        v_end = text.find("\n};\nstatic const Ps2MeshTri", vi)
        if v_end < 0:
            print("FAIL verts array end anchor not found")
            return 1
        line_start = text.rfind("\n", 0, vi) + 1
        text = text[:line_start] + v_comment.rstrip("\n") + "\n" + fmt_verts(verts) + text[v_end:]
        ti = text.find("/* MESH_TENNIS_BALL tris */")
        if ti < 0:
            print("FAIL tennis tris block not found, file NOT written")
            return 1
        t_end = text.find("\n};\nstatic const Ps2MeshDef", ti)
        if t_end < 0:
            print("FAIL tris array end anchor not found, file NOT written")
            return 1
        line_start = text.rfind("\n", 0, ti) + 1
        text = text[:line_start] + t_comment.rstrip("\n") + "\n" + fmt_tris(tris, v_off) + text[t_end:]
        dm = re.search(r"\{(\d+), (\d+), (\d+), (\d+), [0-9.]+f, [0-9.]+f\}, // MESH_TENNIS_BALL", text)
        if not dm or int(dm.group(1)) != v_off or int(dm.group(3)) != t_off:
            print("FAIL tennis def moved unexpectedly, file NOT written")
            return 1
        new_def = "{%d, %d, %d, %d, %.4ff, %.4ff}, // MESH_TENNIS_BALL" % (
            v_off, len(verts), t_off, len(tris), radius_m, half_z)
        text = text[:dm.start()] + new_def + text[dm.end():]
        mode = "REPLACE"
    else:
        # append mode (529c path): offsets = actual array lengths
        v_off = array_len(text, r"g_ps2MeshVerts\[\] = \{", r"\n\};\nstatic const Ps2MeshTri")
        t_off = array_len(text, r"g_ps2MeshTris\[\] = \{", r"\n\};\nstatic const Ps2MeshDef")
        if v_off <= 0 or t_off <= 0:
            print("FAIL array lengths v=%d t=%d" % (v_off, t_off))
            return 1
        em = re.search(r"(    MESH_\w+ = (\d+),\n)(    MESH_COUNT = (\d+))", text)
        if not em or int(em.group(2)) + 1 != int(em.group(4)):
            print("FAIL enum tail not found")
            return 1
        new_id = int(em.group(2)) + 1
        text = text[:em.start()] + em.group(1) + \
            "    MESH_TENNIS_BALL = %d, // gen_tennis_ball_mesh.py: Filz+Naht, 68 mm\n" % new_id + \
            "    MESH_COUNT = %d" % (new_id + 1) + text[em.end():]
        anchor_v = re.search(r"\n\};\nstatic const Ps2MeshTri g_ps2MeshTris", text)
        if not anchor_v:
            print("FAIL verts array end anchor not found")
            return 1
        text = text[:anchor_v.start()] + "\n" + v_comment + fmt_verts(verts) + text[anchor_v.start():]
        anchor_t = re.search(r"\n\};\nstatic const Ps2MeshDef g_ps2Meshes", text)
        if not anchor_t:
            print("FAIL tris array end anchor not found")
            return 1
        text = text[:anchor_t.start()] + "\n" + t_comment + fmt_tris(tris, v_off) + text[anchor_t.start():]
        anchor_d = re.search(r"\n\};\n\n#endif", text)
        if not anchor_d:
            print("FAIL defs end anchor not found")
            return 1
        text = text[:anchor_d.start()] + "\n    {%d, %d, %d, %d, %.4ff, %.4ff}, // MESH_TENNIS_BALL" % (
            v_off, len(verts), t_off, len(tris), radius_m, half_z) + text[anchor_d.start():]
        mode = "APPEND"

    # verify: defs are not contiguous in this file (gaps exist), so check
    # the tennis offsets against the element counts before its blocks and
    # the array totals after it (the ball is the last block in each array).
    defs_m = re.search(r"g_ps2Meshes\[MESH_COUNT\] = \{(.*?)\n\};", text, re.S)
    defs = re.findall(r"\{(\d+), (\d+), (\d+), (\d+), ([0-9.]+)f, ([0-9.]+)f\}", defs_m.group(1)) if defs_m else []
    act_v = array_len(text, r"g_ps2MeshVerts\[\] = \{", r"\n\};\nstatic const Ps2MeshTri")
    act_t = array_len(text, r"g_ps2MeshTris\[\] = \{", r"\n\};\nstatic const Ps2MeshDef")
    vm = re.search(r"g_ps2MeshVerts\[\] = \{(.*?)/\* MESH_TENNIS_BALL verts", text, re.S)
    tm = re.search(r"g_ps2MeshTris\[\] = \{(.*?)/\* MESH_TENNIS_BALL tris", text, re.S)
    pre_v = len(re.findall(r"\{[^{}]*\}", vm.group(1))) if vm else -1
    pre_t = len(re.findall(r"\{[^{}]*\}", tm.group(1))) if tm else -1
    em = re.search(r"MESH_COUNT = (\d+)", text)
    if (pre_v != v_off or pre_t != t_off or act_v != v_off + len(verts)
            or act_t != t_off + len(tris) or int(em.group(1)) != len(defs)):
        print("FAIL verify preV=%d vOff=%d preT=%d tOff=%d actV=%d actT=%d defs=%d count=%s, file NOT written"
              % (pre_v, v_off, pre_t, t_off, act_v, act_t, len(defs), em.group(1) if em else "?"))
        return 1
    td = [d for d in defs if int(d[0]) == v_off and int(d[2]) == t_off]
    if len(tris) > 96 or not td or int(td[0][1]) != len(verts) or int(td[0][3]) != len(tris):
        print("FAIL tennis def mismatch, file NOT written")
        return 1
    out = text if nl == "\n" else text.replace("\n", nl)
    TARGET.write_bytes(out.encode("utf-8"))
    print("TENNIS_MESH_OK mode=%s verts=%d tris=%d vOff=%d tOff=%d totalV=%d totalT=%d defs=%d radius=%.4f halfZ=%.4f file=%s"
          % (mode, len(verts), len(tris), v_off, t_off, act_v, act_t, len(defs), radius_m, half_z, TARGET))
    return 0


if __name__ == "__main__":
    sys.exit(main())
