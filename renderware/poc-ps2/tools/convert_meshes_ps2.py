#!/usr/bin/env python3
"""Convert CC0 OBJ models into a compact PS2 mesh header (meshes_embedded.h).

Pipeline per model: parse OBJ+MTL (fan triangulation, Kd / exact texture
texel colors, optional group filter), rotate Y-up -> Z-up right-handed,
center X/Y, base at z=0, scale to real-world meters, quadric edge-collapse
decimation to a PS2 triangle/vertex budget. Edge collapse never moves
vertices on material/group boundaries, strong color boundaries or sharp
creases, so panels, wheels, roofs and windows keep their clean shape and
colors never bleed across parts. Hard limit: at most 512 vertices per mesh
(the CPU emitter uses a fixed float vView[512][3] stack buffer).
Optional per-mesh yaw correction and flat palette recoloring for hero
models (cars, houses, trees). Output: mm-quantized vertices (short),
per-triangle normal (i8) + RGB. Also renders a contact sheet (Pillow).
The PS2 pedestrian (MESH_CHAR_*) is generated procedurally by
generate_ps2_human() below into models-cc0/human-ps2/human-full.obj
(realistic 1.76 m proportions, arms hanging naturally at the sides).
"""
import argparse
import json
import math
import os
import struct
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFont

# (enum name, source path under models dir, scale mode, target meters,
#  triangle budget, group filter or None)
CATALOG = [
    ("MESH_CAR_SEDAN", "car-kit/sedan.obj", "length", 4.2, 900, None),
    ("MESH_CAR_VAN", "car-kit/van.obj", "length", 4.2, 900, None),
    ("MESH_CAR_POLICE", "car-kit/police.obj", "length", 4.2, 950, None),
    ("MESH_CAR_HATCH", "car-kit/hatchback-sports.obj", "length", 3.9, 900, None),
    ("MESH_TREE_OAK", "nature-kit/tree_oak.obj", "height", 5.5, 280, None),
    ("MESH_TREE_PINE", "nature-kit/tree_pineTallA.obj", "height", 6.0, 280, None),
    ("MESH_BUSH", "nature-kit/plant_bushDetailed.obj", "height", 1.1, 200, None),
    ("MESH_ROCK", "nature-kit/rock_smallA.obj", "height", 0.9, 160, None),
    # Procedural PS2 pedestrian (see generate_ps2_human). Subset targets are
    # the subset heights in meters at 1:1 scale, so limbs keep true size.
    ("MESH_CHAR_FULL", "human-ps2/human-full.obj", "height", 1.76, 950, None),
    ("MESH_CHAR_TORSO_HEAD", "human-ps2/human-full.obj", "height", 0.90, 450,
     ("torso", "head", "hair", "neck", "collar", "belt", "pelvis")),
    ("MESH_CHAR_ARM", "human-ps2/human-full.obj", "height", 0.80, 150, ("arm-left", "hand-left")),
    ("MESH_CHAR_LEG", "human-ps2/human-full.obj", "height", 1.00, 170, ("leg-left", "shoe-left")),
    ("MESH_BED", "furniture-kit/bedSingle.obj", "length", 2.1, 220, None),
    ("MESH_DESK", "furniture-kit/desk.obj", "height", 0.76, 200, None),
    ("MESH_CHAIR", "furniture-kit/chair.obj", "height", 0.85, 200, None),
    ("MESH_COMPUTER", "furniture-kit/computerScreen.obj", "height", 0.42, 120, None),
    ("MESH_STOVE", "furniture-kit/kitchenStove.obj", "height", 0.9, 220, None),
    ("MESH_FRIDGE", "furniture-kit/kitchenFridge.obj", "height", 1.8, 200, None),
    ("MESH_SINK", "furniture-kit/kitchenSink.obj", "height", 0.9, 200, None),
    ("MESH_SHOWER", "furniture-kit/shower.obj", "height", 2.0, 240, None),
    ("MESH_TOILET", "furniture-kit/toilet.obj", "height", 0.8, 200, None),
    ("MESH_SHELF", "furniture-kit/bookcaseOpen.obj", "height", 1.8, 240, None),
    ("MESH_BENCH", "furniture-kit/bench.obj", "height", 0.5, 160, None),
    ("MESH_TABLE", "furniture-kit/table.obj", "height", 0.75, 180, None),
    ("MESH_CRATE", "furniture-kit/cardboardBoxClosed.obj", "height", 0.55, 80, None),
    ("MESH_POT", "furniture-kit/pottedPlant.obj", "height", 0.55, 160, None),
    ("MESH_TRASH_BIN", "furniture-kit/trashcan.obj", "height", 0.65, 160, None),
    ("MESH_LAMP_FLOOR", "furniture-kit/lampRoundFloor.obj", "height", 1.6, 160, None),
    ("MESH_STREET_LAMP", "polyhaven/street_lamp_01.obj", "height", 4.5, 280, None),
    ("MESH_HYDRANT", "polyhaven/fire_hydrant.obj", "height", 0.75, 280, "keep-neg-x"),
    ("MESH_STREET_SIGN", "city-kit-roads/road-sign-street.obj", "height", 2.4, 160, None),
    ("MESH_CONE", "car-kit/cone.obj", "height", 0.7, 120, None),
    ("MESH_HOUSE_A", "city-kit-suburban/building-type-a.obj", "width", 7.5, 750, None),
    ("MESH_HOUSE_B", "city-kit-suburban/building-type-b.obj", "width", 7.5, 850, None),
    ("MESH_BARRIER", "city-kit-roads/construction-barrier.obj", "length", 2.0, 120, None),
    ("MESH_UTILITY_BOX", "polyhaven/power_box_01.obj", "height", 1.1, 200, None),
]

# Hard vertex limit per mesh: the CPU emitter transforms into a fixed
# float vView[512][3] stack buffer. Decimation targets a little below it
# and convert_one() fails loudly if a mesh still exceeds the hard limit.
MAX_VERTS_HARD = 512
VERT_BUDGET = 500

# Yaw correction around Z (degrees, applied after normalization) so the
# driving/forward direction is exactly +Y. The CC0 car kit faces -Y after
# the Y-up -> Z-up rotation (headlights verified in the preview renders).
YAW_DEGREES = {
    "MESH_CAR_SEDAN": 180.0,
    "MESH_CAR_VAN": 180.0,
    "MESH_CAR_POLICE": 180.0,
    "MESH_CAR_HATCH": 180.0,
}

# Flat material recolor by (mesh enum, MTL material name): replaces garish
# teal foliage / salmon bark of the source kit with natural colors.
MATERIAL_RECOLOR = {
    ("MESH_TREE_OAK", "leafsGreen"): (0.13, 0.35, 0.15),
    ("MESH_TREE_OAK", "woodBark"): (0.33, 0.20, 0.11),
    ("MESH_TREE_PINE", "leafsDark"): (0.08, 0.25, 0.12),
    ("MESH_TREE_PINE", "woodBarkDark"): (0.26, 0.16, 0.09),
    ("MESH_BUSH", "grass"): (0.14, 0.37, 0.15),
}

# Hero car paint: (source palette prototype, target paint). Recoloring
# scales each paint triangle by (target / prototype) per channel, which
# keeps the subtle per-face variation of the source texture.
CAR_PAINT = {
    "MESH_CAR_SEDAN": ((1.00, 0.49, 0.27), (0.52, 0.09, 0.11)),   # deep red
    "MESH_CAR_VAN": ((0.40, 0.58, 0.85), (0.13, 0.28, 0.68)),     # municipal blue
    "MESH_CAR_POLICE": ((0.40, 0.58, 0.85), (0.06, 0.20, 0.78)),  # police blue
    "MESH_CAR_HATCH": ((0.38, 0.80, 0.55), (0.07, 0.45, 0.22)),   # rich green
}
CAR_IDS = ("MESH_CAR_SEDAN", "MESH_CAR_VAN", "MESH_CAR_POLICE", "MESH_CAR_HATCH")

# Single-material scanned props where edge collapse erodes flush panels
# (door fronts coplanar with their frames carry no crease/boundary lock).
# For these two, position-cell clustering keeps the gross shape better.
CLUSTER_MESHES = ("MESH_HYDRANT", "MESH_UTILITY_BOX")


def parse_mtl(path):
    mats = {}
    if not path or not os.path.exists(path):
        return mats
    cur = None
    with open(path, "r", encoding="utf-8", errors="replace") as fh:
        for line in fh:
            parts = line.split()
            if not parts:
                continue
            if parts[0] == "newmtl":
                cur = parts[1]
                mats[cur] = {"kd": (0.8, 0.8, 0.8), "map": None}
            elif cur and parts[0] == "Kd" and len(parts) >= 4:
                mats[cur]["kd"] = (float(parts[1]), float(parts[2]), float(parts[3]))
            elif cur and parts[0] == "map_Kd" and len(parts) >= 2:
                mats[cur]["map"] = parts[-1]
    return mats


def parse_obj(path, group_filter=None):
    """Returns (verts Nx3 float64 Y-up, tris Mx3 int, colors Mx3 float,
    groups per tri, material names per tri)."""
    obj_dir = os.path.dirname(path)
    verts, uvs = [], []
    tris, tri_colors, tri_groups, tri_mats = [], [], [], []
    mats = {}
    cur_mat = None
    cur_group = ""
    tex_cache = {}

    def face_color(mat_name, uv_tri):
        m = mats.get(mat_name)
        if m is None:
            return (0.8, 0.8, 0.8)
        if m["map"] and uv_tri is not None:
            tex_path = os.path.join(obj_dir, m["map"])
            if tex_path not in tex_cache:
                tex_cache[tex_path] = None
                if os.path.exists(tex_path):
                    im = Image.open(tex_path).convert("RGB")
                    tex_cache[tex_path] = np.asarray(im).astype(np.float64) / 255.0
            tex = tex_cache[tex_path]
            if tex is not None:
                # Exact texel at the face UV centroid. The CC0 kits use flat
                # palette cells (plus a small gradient strip for glass), so
                # averaging a window across cell borders only washes colors
                # out and lifts true black tires to grey. Sampling the exact
                # texel keeps palette colors (and black) intact.
                u = float(np.clip(np.mean([p[0] for p in uv_tri]), 0.0, 1.0))
                v = float(np.clip(np.mean([p[1] for p in uv_tri]), 0.0, 1.0))
                h, w = tex.shape[0], tex.shape[1]
                cy = min(h - 1, max(0, int((1.0 - v) * h)))
                cx = min(w - 1, max(0, int(u * w)))
                px = tex[cy, cx]
                return (float(px[0]), float(px[1]), float(px[2]))
        return m["kd"]

    with open(path, "r", encoding="utf-8", errors="replace") as fh:
        for line in fh:
            parts = line.split()
            if not parts:
                continue
            tag = parts[0]
            if tag == "mtllib":
                mats.update(parse_mtl(os.path.join(obj_dir, parts[1])))
            elif tag == "v" and len(parts) >= 4:
                verts.append((float(parts[1]), float(parts[2]), float(parts[3])))
            elif tag == "vt" and len(parts) >= 3:
                uvs.append((float(parts[1]), float(parts[2])))
            elif tag == "g":
                cur_group = parts[1] if len(parts) > 1 else ""
            elif tag == "usemtl":
                cur_mat = parts[1] if len(parts) > 1 else None
            elif tag == "f" and len(parts) >= 4:
                if group_filter is not None and cur_group not in group_filter:
                    continue
                idx, uv_idx = [], []
                ok = True
                for tok in parts[1:]:
                    seg = tok.split("/")
                    try:
                        idx.append(int(seg[0]) - 1)
                    except ValueError:
                        ok = False
                        break
                    if len(seg) > 1 and seg[1] and uvs:
                        try:
                            uv_idx.append(uvs[int(seg[1]) - 1])
                        except (ValueError, IndexError):
                            uv_idx.append(None)
                    else:
                        uv_idx.append(None)
                if not ok or len(idx) < 3:
                    continue
                uv_tri = uv_idx if all(u is not None for u in uv_idx) else None
                col = face_color(cur_mat, uv_tri[:3] if uv_tri else None)
                for i in range(1, len(idx) - 1):
                    tris.append((idx[0], idx[i], idx[i + 1]))
                    tri_colors.append(col)
                    tri_groups.append(cur_group)
                    tri_mats.append(cur_mat or "")
    v = np.array(verts, dtype=np.float64) if verts else np.zeros((0, 3))
    t = np.array(tris, dtype=np.int64) if tris else np.zeros((0, 3), dtype=np.int64)
    c = np.array(tri_colors, dtype=np.float64) if tri_colors else np.zeros((0, 3))
    return v, t, c, tri_groups, tri_mats


def y_up_to_z_up(v):
    """Proper rotation (det=+1): (x, y, z) -> (x, -z, y)."""
    out = np.empty_like(v)
    out[:, 0] = v[:, 0]
    out[:, 1] = -v[:, 2]
    out[:, 2] = v[:, 1]
    return out


def normalize_mesh(v, t, scale_mode, target):
    """Center X/Y, base z=0, scale so chosen dimension equals target meters."""
    if len(v) == 0:
        return v, 0.0
    mn = v.min(axis=0)
    mx = v.max(axis=0)
    size = mx - mn
    v = v.copy()
    v[:, 0] -= (mn[0] + mx[0]) / 2.0
    v[:, 1] -= (mn[1] + mx[1]) / 2.0
    v[:, 2] -= mn[2]
    dim = {"height": size[2], "length": max(size[0], size[1]), "width": max(size[0], size[1])}[scale_mode]
    if dim <= 0:
        dim = max(size.max(), 1e-9)
    s = target / dim
    return v * s, s


def weld_vertices(v, t):
    """Merge vertices at (nearly) identical positions.

    The CC0 kit OBJs are face soups: adjacent faces carry duplicate vertex
    indices at the same position. Edge-collapse decimation needs real
    shared connectivity, otherwise collapsing one copy tears the surface
    open along every seam. Welding by position (0.1 mm grid) restores the
    shared topology; decimation locks then still protect the seams that
    matter (part boundaries, color edges, creases)."""
    if len(v) == 0 or len(t) == 0:
        return v, t
    keys = np.rint(v * 10000.0).astype(np.int64)
    _uniq, inverse = np.unique(keys, axis=0, return_inverse=True)
    inverse = np.asarray(inverse).ravel()
    if len(_uniq) == len(v):
        return v, t
    counts = np.bincount(inverse).astype(np.float64)
    sums = np.zeros((len(_uniq), 3))
    np.add.at(sums, inverse, v)
    nv = sums / counts[:, None]
    return nv, inverse[t]


def cluster_simplify(v, t, c, segs, budget):
    """Vertex clustering to a triangle budget (fallback for the two
    single-material scanned props listed in CLUSTER_MESHES). Binary-search
    the cell size; duplicate triangles merge, first segment wins."""
    if len(t) <= budget or len(v) == 0:
        return v, t, c, segs
    ext = v.max(axis=0) - v.min(axis=0)
    diag = float(np.linalg.norm(ext)) or 1.0

    def apply(cell):
        keys = np.floor((v - v.min(axis=0)) / cell).astype(np.int64)
        cell_id = {}
        remap = np.empty(len(v), dtype=np.int64)
        sums, counts = [], []
        for i in range(len(v)):
            k = (int(keys[i, 0]), int(keys[i, 1]), int(keys[i, 2]))
            j = cell_id.get(k)
            if j is None:
                j = len(sums)
                cell_id[k] = j
                sums.append(v[i].copy())
                counts.append(1)
            else:
                sums[j] += v[i]
                counts[j] += 1
            remap[i] = j
        nv = np.array([sums[i] / counts[i] for i in range(len(sums))])
        nt = remap[t]
        keep = (nt[:, 0] != nt[:, 1]) & (nt[:, 1] != nt[:, 2]) & (nt[:, 0] != nt[:, 2])
        agg = {}
        for tri, col, seg in zip(nt[keep], c[keep], [s for s, k in zip(segs, keep) if k]):
            key = tuple(sorted((int(tri[0]), int(tri[1]), int(tri[2]))))
            if key in agg:
                agg[key][0] += col
                agg[key][1] += 1
            else:
                agg[key] = [col.copy(), 1, tuple(int(x) for x in tri), seg]
        mt = np.array([val[2] for val in agg.values()], dtype=np.int64)
        mc = np.array([val[0] / val[1] for val in agg.values()], dtype=np.float64)
        ms = [val[3] for val in agg.values()]
        return nv, mt, mc, ms

    lo, hi = diag / 512.0, diag / 4.0
    best = apply(hi)
    for _ in range(28):
        mid = (lo + hi) / 2.0
        cand = apply(mid)
        if len(cand[1]) <= budget:
            best = cand
            hi = mid
        else:
            lo = mid
        if hi - lo < diag * 1e-5:
            break
    return best


def _tri_unit_normal(p0, p1, p2):
    n = np.cross(p1 - p0, p2 - p0)
    ln = float(np.linalg.norm(n))
    if ln <= 0.0:
        return None
    return n / ln


def decimate_edge_collapse(v, t, c, segs, tri_budget, vert_budget):
    """Greedy quadric edge-collapse decimation (Garland-Heckbert style).

    Unlike the old vertex clustering this never welds vertices across part
    boundaries: vertices incident to more than one (group, material)
    segment, to triangles whose exact colors differ strongly, or to a
    sharp crease (face normals more than ~55 degrees apart) are locked and
    kept in place. Remaining triangles keep their own color and segment,
    so glass, paint, tires, rims, roofs and window frames stay crisp and
    wheels stay round. Collapses that would flip a triangle or create a
    duplicate triangle are rejected. If the locked set stalls progress,
    crease locks are relaxed first, then color locks; segment locks are
    relaxed only as a last resort to reach the vertex budget.

    Returns (verts, tris, colors, segs) with unreferenced verts removed.
    """
    import heapq

    v = np.array(v, dtype=np.float64, copy=True)
    tris = [tuple(int(x) for x in tri) for tri in t]
    if not tris or len(v) == 0:
        return v, np.array(t), c, segs
    alive_tri = [True] * len(tris)
    vert_alive = [True] * len(v)
    vert_tris = [set() for _ in range(len(v))]

    def edge_key(a, b):
        return (a, b) if a < b else (b, a)

    edge_tris = {}
    for ti, tri in enumerate(tris):
        for a in tri:
            vert_tris[a].add(ti)
        for x, y in ((tri[0], tri[1]), (tri[1], tri[2]), (tri[2], tri[0])):
            edge_tris.setdefault(edge_key(x, y), set()).add(ti)

    # Per-face planes and per-vertex quadrics (area weighted, then divided
    # by the incident area sum so collapse costs are mean squared plane
    # distances and comparable between large panels and small parts —
    # otherwise the greedy order eats small features like limbs first).
    quad = [np.zeros((4, 4)) for _ in range(len(v))]
    vert_area = np.zeros(len(v))
    face_n = []
    for tri in tris:
        p0, p1, p2 = v[tri[0]], v[tri[1]], v[tri[2]]
        n_raw = np.cross(p1 - p0, p2 - p0)
        area2 = float(np.linalg.norm(n_raw))
        if area2 <= 0.0:
            face_n.append(np.zeros(3))
            continue
        n = n_raw / area2
        face_n.append(n)
        d = -float(np.dot(n, p0))
        plane = np.array([n[0], n[1], n[2], d])
        q = np.outer(plane, plane) * (0.5 * area2)
        for a in tri:
            quad[a] += q
            vert_area[a] += 0.5 * area2
    for a in range(len(v)):
        if vert_area[a] > 0.0:
            quad[a] /= vert_area[a]
    face_n = np.array(face_n) if face_n else np.zeros((0, 3))

    # Lock sets: segment boundary / strong color boundary / sharp crease.
    seg_lock = [False] * len(v)
    color_lock = [False] * len(v)
    crease_lock = [False] * len(v)
    cos_crease = 0.57  # ~55 degrees
    for vi in range(len(v)):
        tis = vert_tris[vi]
        if not tis:
            continue
        if len({segs[ti] for ti in tis}) > 1:
            seg_lock[vi] = True
        cols = c[sorted(tis)]
        spread = cols.max(axis=0) - cols.min(axis=0)
        if float(np.linalg.norm(spread)) > 0.30:
            color_lock[vi] = True
        ns = [face_n[ti] for ti in tis if np.linalg.norm(face_n[ti]) > 0.0]
        for i in range(len(ns)):
            for j in range(i + 1, len(ns)):
                if float(np.dot(ns[i], ns[j])) < cos_crease:
                    crease_lock[vi] = True
                    break
            if crease_lock[vi]:
                break
    # Boundary lock: vertices on open edges (edges belonging to a single
    # triangle) and their direct neighbours stay fixed. Without this,
    # collapsing a boundary edge peels open tube ends and open bands
    # (belt, pelvis top, shoe tops, window rims) away triangle by
    # triangle until the whole part vanishes.
    boundary_lock = [False] * len(v)
    boundary_verts = set()
    for (a, b), tis in edge_tris.items():
        if len(tis) == 1:
            boundary_verts.add(a)
            boundary_verts.add(b)
    for a in boundary_verts:
        boundary_lock[a] = True
    # Neighbours of boundary verts via edges (one ring in from the rim).
    for (a, b) in edge_tris.keys():
        if a in boundary_verts:
            boundary_lock[b] = True
        if b in boundary_verts:
            boundary_lock[a] = True
    for i in range(len(v)):
        if boundary_lock[i]:
            seg_lock[i] = True
    locked = [seg_lock[i] or color_lock[i] or crease_lock[i] for i in range(len(v))]
    version = [0] * len(v)
    n_alive_v = sum(1 for a in vert_alive if a)
    n_alive_t = len(tris)

    def quad_cost(q, p):
        ph = np.array([p[0], p[1], p[2], 1.0])
        return float(ph @ q @ ph)

    def best_position(a, b):
        """Lowest-cost valid placement for collapsing edge (a, b), or None."""
        if locked[a] and locked[b]:
            return None, None
        q = quad[a] + quad[b]
        pa, pb = v[a], v[b]
        if locked[a]:
            cands = [pa]
        elif locked[b]:
            cands = [pb]
        else:
            cands = []
            try:
                opt = np.linalg.solve(q[:3, :3], -q[:3, 3])
                lo = np.minimum(pa, pb) - np.abs(pb - pa) * 1.5 - 1e-9
                hi = np.maximum(pa, pb) + np.abs(pb - pa) * 1.5 + 1e-9
                if np.all(opt >= lo) and np.all(opt <= hi):
                    cands.append(opt)
            except np.linalg.LinAlgError:
                pass
            cands.append((pa + pb) * 0.5)
            cands.append(pa)
            cands.append(pb)
        best_p, best_c = None, None
        for p in cands:
            cost = quad_cost(q, p)
            if best_c is None or cost < best_c:
                best_p, best_c = p, cost
        return best_p, best_c

    def collapse_is_valid(keep, drop, p):
        """Reject flips and duplicate triangles for removing drop into keep."""
        keep_tris = {tuple(sorted(tris[ti])) for ti in vert_tris[keep] if alive_tri[ti]}
        for ti in list(vert_tris[drop]):
            if not alive_tri[ti]:
                continue
            tri = tris[ti]
            if keep in tri:
                continue  # triangle on the collapsed edge dies
            replaced = tuple(keep if x == drop else x for x in tri)
            if tuple(sorted(replaced)) in keep_tris:
                return False
            old_n = face_n[ti]
            if float(np.linalg.norm(old_n)) <= 0.0:
                continue  # originally degenerate face: nothing to flip
            pts = [p if x == keep else v[x] for x in replaced]
            new_n = _tri_unit_normal(pts[0], pts[1], pts[2])
            if new_n is None:
                return False
            if float(np.dot(new_n, old_n)) < 0.10:
                return False
        return True

    def do_collapse(keep, drop, p):
        nonlocal n_alive_v, n_alive_t
        v[keep] = p
        quad[keep] = quad[keep] + quad[drop]
        version[keep] += 1
        affected = set()
        for ti in list(vert_tris[drop]):
            if not alive_tri[ti]:
                continue
            tri = tris[ti]
            if keep in tri:
                alive_tri[ti] = False
                n_alive_t -= 1
                for x in tri:
                    vert_tris[x].discard(ti)
                continue
            new_tri = tuple(keep if x == drop else x for x in tri)
            tris[ti] = new_tri
            vert_tris[drop].discard(ti)
            vert_tris[keep].add(ti)
            n = _tri_unit_normal(v[new_tri[0]], v[new_tri[1]], v[new_tri[2]])
            face_n[ti] = n if n is not None else face_n[ti]
            for x in new_tri:
                affected.add(x)
        # Refresh normals of triangles that already touched keep: keep moved
        # to p, so their stored normals are stale and later flip checks
        # would silently accept folded triangles.
        for ti in list(vert_tris[keep]):
            if alive_tri[ti]:
                tri = tris[ti]
                n = _tri_unit_normal(v[tri[0]], v[tri[1]], v[tri[2]])
                if n is not None:
                    face_n[ti] = n
        vert_alive[drop] = False
        n_alive_v -= 1
        return affected

    def rebuild_edge_map():
        edge_tris.clear()
        for ti, tri in enumerate(tris):
            if not alive_tri[ti]:
                continue
            for x, y in ((tri[0], tri[1]), (tri[1], tri[2]), (tri[2], tri[0])):
                edge_tris.setdefault(edge_key(x, y), set()).add(ti)

    # Relaxation phases: (use seg locks, use color locks, use crease locks,
    # pursue_triangle_budget). Phase 1 keeps every lock, phase 2 drops
    # crease locks, phase 3 drops color locks as well; phase 4 drops
    # segment/boundary locks too. Later phases only run while a budget is
    # still exceeded, and quadric cost still picks the cheapest, least
    # damaging collapses first — hero meshes reach their budgets in the
    # early phases, so their boundaries stay protected.
    phases = [(True, True, True, True), (True, True, False, True),
              (True, False, False, True), (False, False, False, True)]
    for phase in phases:
        use_seg, use_col, use_crease, pursue_tris = phase
        if n_alive_v <= vert_budget and (n_alive_t <= tri_budget or not pursue_tris):
            break
        locked = [((seg_lock[i] if use_seg else False) or (color_lock[i] if use_col else False)
                   or (crease_lock[i] if use_crease else False)) for i in range(len(v))]
        rebuild_edge_map()
        heap = []
        counter = 0
        for (a, b) in list(edge_tris.keys()):
            if not (vert_alive[a] and vert_alive[b]):
                continue
            p, cost = best_position(a, b)
            if p is None:
                continue
            heapq.heappush(heap, (cost, counter, a, b, version[a], version[b]))
            counter += 1
        while heap and (n_alive_v > vert_budget or (pursue_tris and n_alive_t > tri_budget)):
            _cost, _n, a, b, va, vb = heapq.heappop(heap)
            if not (vert_alive[a] and vert_alive[b]):
                continue
            if version[a] != va or version[b] != vb:
                continue
            if edge_key(a, b) not in edge_tris:
                continue
            p, _c = best_position(a, b)
            if p is None:
                continue
            if locked[a]:
                keep, drop = a, b
            elif locked[b]:
                keep, drop = b, a
            else:
                keep, drop = a, b
            if not collapse_is_valid(keep, drop, p):
                continue
            affected = do_collapse(keep, drop, p)
            rebuild_edge_map()
            # Push fresh entries for edges touching the survivor neighbourhood.
            touched = set()
            for x in affected:
                for ti in vert_tris[x]:
                    if alive_tri[ti]:
                        for y in tris[ti]:
                            touched.add(y)
            touched.add(keep)
            for x in touched:
                if not vert_alive[x] or x == keep:
                    continue
                if edge_key(x, keep) not in edge_tris:
                    continue
                p2, cost2 = best_position(x, keep)
                if p2 is None:
                    continue
                heapq.heappush(heap, (cost2, counter, x, keep, version[x], version[keep]))
                counter += 1
            # Also re-push other edges of affected verts (their costs changed
            # only via version bumps of keep, handled above).

    keep_tis = [ti for ti in range(len(tris)) if alive_tri[ti]]
    out_t = np.array([tris[ti] for ti in keep_tis], dtype=np.int64) if keep_tis else np.zeros((0, 3), dtype=np.int64)
    out_c = np.array(c, dtype=np.float64)[keep_tis] if keep_tis else np.zeros((0, 3))
    out_seg = [segs[ti] for ti in keep_tis]
    if len(out_t):
        used = np.unique(out_t.ravel())
        remap = -np.ones(len(v), dtype=np.int64)
        remap[used] = np.arange(len(used))
        return v[used], remap[out_t], out_c, out_seg
    return v[:0], out_t, out_c, out_seg


def fix_outward(v, t):
    """Flip winding if face normals mostly point toward the mesh center."""
    if len(t) == 0:
        return t
    a, b, cc = v[t[:, 0]], v[t[:, 1]], v[t[:, 2]]
    n = np.cross(b - a, cc - a)
    center = v.mean(axis=0)
    vote = float(np.sum(np.einsum("ij,ij->i", n, (a + b + cc) / 3.0 - center)))
    if vote < 0:
        t = t[:, [0, 2, 1]]
    return t


def face_normals_i8(v, t):
    if len(t) == 0:
        return np.zeros((0, 3), dtype=np.int64)
    a, b, cc = v[t[:, 0]], v[t[:, 1]], v[t[:, 2]]
    n = np.cross(b - a, cc - a)
    ln = np.linalg.norm(n, axis=1)
    ln[ln == 0] = 1.0
    n = n / ln[:, None]
    return np.clip(np.rint(n * 127.0), -127, 127).astype(np.int64)


def _ratio_map(col, proto, target):
    out = []
    for ch in range(3):
        scale = (target[ch] / proto[ch]) if proto[ch] > 1e-6 else 1.0
        out.append(min(1.0, max(0.0, float(col[ch]) * scale)))
    return tuple(out)


def recolor_car(enum, v, t, c, groups):
    """Flat PS2 palette pass for the hero cars.

    Wheels: near-black tires, silver rims. Body: target paint for the
    saturated paint color, near-white headlights, red taillights, dark
    glass, dark trim/bumpers/grille. The kit's bodywork and glass share a
    blue-grey gradient strip, so glass is identified geometrically: upper
    body triangles with a slanted windshield normal or a vertical cabin
    side normal. The police car keeps a white body (all gradient bodywork
    luminance-normalized to white), blue paint parts and a bright red/blue
    roof light bar.
    """
    out = np.array(c, dtype=np.float64, copy=True)
    if len(t) == 0:
        return out
    cent = v[t].mean(axis=1)
    height = float(v[:, 2].max() - v[:, 2].min()) or 1.0
    zmin = float(v[:, 2].min())
    fn = face_normals_i8(v, t).astype(np.float64) / 127.0
    proto, paint = CAR_PAINT[enum]
    tire = (0.05, 0.05, 0.055)
    dark_trim = (0.08, 0.08, 0.10)
    dark_glass = (0.07, 0.11, 0.17)
    for i in range(len(t)):
        r, g, b = (float(c[i, 0]), float(c[i, 1]), float(c[i, 2]))
        mx, mn = max(r, g, b), min(r, g, b)
        sat, val = mx - mn, mx
        grp = groups[i] if i < len(groups) else ""
        cz = (cent[i, 2] - zmin) / height
        nx, ny, nz = (float(fn[i, 0]), float(fn[i, 1]), float(fn[i, 2]))
        if grp.startswith("wheel"):
            # Silver rim faces are the light blue-grey gradient cells; the
            # rest of the wheel is the dark tire cell.
            if val > 0.45 and sat < 0.35 and b >= r:
                out[i] = (0.72, 0.74, 0.78)
            else:
                out[i] = tire
            continue
        # Headlights: warm saturated yellow in the source palette.
        if r > 0.8 and g > 0.5 and b < 0.5 and (r - b) > 0.4:
            out[i] = (0.97, 0.90, 0.68)
        elif grp == "grill":
            # Remaining grille cells (indicator lenses, slats): dark trim.
            out[i] = dark_trim
        # Taillights / police light bar red: strong red, green channel low
        # (paint reds of the kit have a much higher green share).
        elif r > 0.55 and (r - g) > 0.35 and (r - b) > 0.35 and g < 0.38:
            out[i] = (0.80, 0.07, 0.06)
        # Saturated paint (and the police light-bar blue up on the roof).
        # Colored cells inside the police grille group are indicator
        # lenses in the source; keep the grille dark and clean.
        elif sat > 0.28:
            if grp == "grill":
                out[i] = dark_trim
            elif enum == "MESH_CAR_POLICE" and cz > 0.78:
                out[i] = (0.08, 0.22, 0.95) if b > r else (0.85, 0.08, 0.08)
            else:
                out[i] = _ratio_map((r, g, b), proto, paint)
        # Blue-grey gradient family: glass, bodywork shading, silver trim.
        elif val >= 0.34 and sat < 0.30 and b >= r + 0.02:
            if grp == "grill":
                out[i] = dark_trim
            elif enum == "MESH_CAR_POLICE":
                is_glass = (0.45 < cz < 0.95 and abs(ny) > 0.45 and nz > 0.35) or \
                           (cz > 0.50 and abs(nx) > 0.75)
                if is_glass:
                    out[i] = dark_glass
                else:
                    lum = max(0.299 * r + 0.587 * g + 0.114 * b, 0.05)
                    s = 0.95 / lum
                    out[i] = (min(1.0, r * s), min(1.0, g * s), min(1.0, b * s))
            elif cz > 0.28:
                out[i] = dark_glass
            elif val > 0.62:
                out[i] = (0.62, 0.64, 0.68)
            else:
                out[i] = dark_trim
        # Remaining near-white areas (plates, mirrors): light silver,
        # white for the police car.
        elif val > 0.62 and sat < 0.25:
            out[i] = (0.93, 0.94, 0.97) if enum == "MESH_CAR_POLICE" else (0.62, 0.64, 0.68)
        else:
            out[i] = dark_trim
    return out


def recolor_house(enum, v, t, c):
    """Roof/wall/window palette pass for the two suburban houses.

    House A gets a brick-red roof, house B a slate roof; walls become warm
    off-white; the darker blue-grey window-glass cluster (distinct from
    the dominant wall cluster) becomes dark glass; shrubs in the planters
    below the windows stay a deep natural green.
    """
    out = np.array(c, dtype=np.float64, copy=True)
    if len(t) == 0:
        return out
    cent = v[t].mean(axis=1)
    height = float(v[:, 2].max() - v[:, 2].min()) or 1.0
    # Dominant wall color: most frequent low-saturation blue-grey texel.
    wall_proto = None
    best_n = -1
    counts = {}
    for i in range(len(t)):
        r, g, b = (float(c[i, 0]), float(c[i, 1]), float(c[i, 2]))
        mx, mn = max(r, g, b), min(r, g, b)
        if (mx - mn) < 0.25 and 0.30 < mx < 0.68 and b >= r:
            key = tuple(np.round(c[i], 2))
            counts[key] = counts.get(key, 0) + 1
            if counts[key] > best_n:
                best_n = counts[key]
                wall_proto = key
    roof_proto = (0.29, 0.71, 0.50)
    roof_target = (0.50, 0.19, 0.12) if enum == "MESH_HOUSE_A" else (0.38, 0.42, 0.52)
    wall_target = (0.90, 0.86, 0.78)
    for i in range(len(t)):
        r, g, b = (float(c[i, 0]), float(c[i, 1]), float(c[i, 2]))
        mx, mn = max(r, g, b), min(r, g, b)
        sat = mx - mn
        # Green family: roofs up high, planter shrubs down low. Flat
        # colors: the kit samples a gradient strip per face, and scaling
        # it per triangle makes walls look crumpled; flat PS2 colors with
        # face-normal shading read clean.
        if g > r + 0.12 and g > b + 0.05 and sat > 0.20:
            if cent[i, 2] > 0.42 * height:
                out[i] = roof_target
            else:
                out[i] = (0.13, 0.38, 0.16)
        elif wall_proto is not None and sat < 0.25 and 0.28 < mx < 0.68 and b >= r:
            dist = float(np.linalg.norm(np.array([r, g, b]) - np.array(wall_proto)))
            lum = 0.299 * r + 0.587 * g + 0.114 * b
            proto_lum = 0.299 * wall_proto[0] + 0.587 * wall_proto[1] + 0.114 * wall_proto[2]
            if dist > 0.07 and lum < proto_lum - 0.045:
                out[i] = (0.10, 0.14, 0.20)  # window glass
            else:
                out[i] = wall_target
        elif mx > 0.68 and sat < 0.25:
            out[i] = (0.92, 0.91, 0.88)
        else:
            out[i] = (0.13, 0.13, 0.14)
    return out


def recolor_mesh(enum, v, t, c, groups, mats):
    out = np.array(c, dtype=np.float64, copy=True)
    for i in range(len(t)):
        key = (enum, mats[i] if i < len(mats) else "")
        if key in MATERIAL_RECOLOR:
            out[i] = MATERIAL_RECOLOR[key]
    if enum in CAR_IDS:
        return recolor_car(enum, v, t, out, groups)
    if enum in ("MESH_HOUSE_A", "MESH_HOUSE_B"):
        return recolor_house(enum, v, t, out)
    return out


def convert_one(obj_path, scale_mode, target, budget, group_filter, enum_name=""):
    v, t, c, groups, mats = parse_obj(obj_path, None if group_filter == "keep-neg-x" else group_filter)
    if len(v) == 0 or len(t) == 0:
        raise RuntimeError(f"empty mesh: {obj_path} (verts={len(v)} tris={len(t)})")
    groups = list(groups)
    mats = list(mats)
    if group_filter == "keep-neg-x":
        # Source mesh contains two side-by-side instances; keep the x<0 half.
        cent_x = v[t].mean(axis=1)[:, 0]
        m = cent_x < 0.0
        t = t[m]
        c = c[m]
        groups = [g for g, keep in zip(groups, m) if keep]
        mats = [g for g, keep in zip(mats, m) if keep]
        used0 = np.unique(t.ravel())
        remap0 = -np.ones(len(v), dtype=np.int64)
        remap0[used0] = np.arange(len(used0))
        v = v[used0]
        t = remap0[t]
    elif group_filter is not None:
        used0 = np.unique(t.ravel())
        remap0 = -np.ones(len(v), dtype=np.int64)
        remap0[used0] = np.arange(len(used0))
        v = v[used0]
        t = remap0[t]
    # Drop unreferenced verts before decimation so isolated verts do not
    # count against the vertex budget.
    used_pre = np.unique(t.ravel())
    if len(used_pre) < len(v):
        remap_pre = -np.ones(len(v), dtype=np.int64)
        remap_pre[used_pre] = np.arange(len(used_pre))
        v = v[used_pre]
        t = remap_pre[t]
    v = y_up_to_z_up(v)
    v, _s = normalize_mesh(v, t, scale_mode, target)
    yaw = YAW_DEGREES.get(enum_name, 0.0)
    if yaw:
        th = math.radians(yaw)
        rot = np.array([[math.cos(th), -math.sin(th), 0.0],
                        [math.sin(th), math.cos(th), 0.0],
                        [0.0, 0.0, 1.0]])
        v = v @ rot.T
    v, t = weld_vertices(v, t)
    # Drop exact duplicate triangles (the suburban houses ship every
    # triangle twice with the same winding; keeping both only wastes the
    # triangle budget and z-fights).
    if len(t):
        seen_tris = set()
        keep_rows = []
        for i in range(len(t)):
            key = tuple(sorted((int(t[i, 0]), int(t[i, 1]), int(t[i, 2]))))
            if key not in seen_tris:
                seen_tris.add(key)
                keep_rows.append(i)
        if len(keep_rows) < len(t):
            keep_rows = np.array(keep_rows, dtype=np.int64)
            t = t[keep_rows]
            c = np.array(c, dtype=np.float64)[keep_rows]
            groups = [groups[i] for i in keep_rows]
            mats = [mats[i] for i in keep_rows]
    segs = [(groups[i] if i < len(groups) else "", mats[i] if i < len(mats) else "") for i in range(len(t))]
    if enum_name in CLUSTER_MESHES:
        v, t, c, segs = cluster_simplify(v, t, c, segs, budget)
    else:
        v, t, c, segs = decimate_edge_collapse(v, t, c, segs, budget, VERT_BUDGET)
    if len(t):
        degen = (t[:, 0] == t[:, 1]) | (t[:, 1] == t[:, 2]) | (t[:, 0] == t[:, 2])
        if bool(degen.any()):
            keep = ~degen
            t = t[keep]
            c = np.array(c, dtype=np.float64)[keep]
            segs = [s for s, k in zip(segs, keep) if k]
    groups = [s[0] for s in segs]
    mats = [s[1] for s in segs]
    c = recolor_mesh(enum_name, v, t, c, groups, mats)
    if len(v) > MAX_VERTS_HARD:
        raise RuntimeError(
            f"{enum_name}: {len(v)} verts exceeds hard limit {MAX_VERTS_HARD} "
            f"(source {obj_path}); decimation could not reach the budget")
    t = fix_outward(v, t)
    # drop unreferenced verts, remap
    used = np.unique(t.ravel())
    remap = -np.ones(len(v), dtype=np.int64)
    remap[used] = np.arange(len(used))
    v = v[used]
    t = remap[t]
    # quantize to millimeters
    vmm = np.clip(np.rint(v * 1000.0), -32768, 32767).astype(np.int64)
    nrm = face_normals_i8(v, t)
    col = np.clip(np.rint(np.clip(c, 0.0, 1.0) * 255.0), 0, 255).astype(np.int64)
    mn = vmm.min(axis=0)
    mx = vmm.max(axis=0)
    return {
        "verts_mm": vmm,
        "tris": t.astype(np.int64),
        "normals": nrm,
        "colors": col,
        "dims_m": ((mx - mn) / 1000.0).tolist(),
        "center_mm": ((mn + mx) / 2.0),
    }


def write_header(meshes, names, out_path):
    """meshes: list of convert_one() dicts in CATALOG order."""
    lines = []
    lines.append("/* meshes_embedded.h - compact PS2 mesh data (EE GCC 3.2.3 compatible).")
    lines.append("   Generated from CC0 OBJ sources by tools/convert_meshes_ps2.py.")
    lines.append("   Vertices: millimeter shorts, Z-up, X/Y centered, base at z=0.")
    lines.append("   Triangles: CCW outward winding, i8 face normal, RGB color. */")
    lines.append("#ifndef MESHES_EMBEDDED_H")
    lines.append("#define MESHES_EMBEDDED_H")
    lines.append("")
    lines.append("enum Ps2MeshId {")
    for i, n in enumerate(names):
        comma = "," if i < len(names) else ""
        lines.append(f"    {n} = {i}{comma}")
    lines.append(f"    MESH_COUNT = {len(names)}")
    lines.append("};")
    lines.append("")
    lines.append("typedef struct { short x, y, z; } Ps2MeshVert;")
    lines.append("typedef struct { unsigned short a, b, c; signed char nx, ny, nz; unsigned char r, g, b_col; } Ps2MeshTri;")
    lines.append("typedef struct { int vOff, vCount, tOff, tCount; float radius; float halfZ; } Ps2MeshDef;")
    lines.append("")
    all_v, all_t = [], []
    defs = []
    v_off = t_off = 0
    for m in meshes:
        v, t = m["verts_mm"], m["tris"]
        nrm, col = m["normals"], m["colors"]
        comps = v.astype(np.float64)
        radius = float(np.max(np.linalg.norm(comps - m["center_mm"], axis=1))) / 1000.0 if len(v) else 0.0
        half_z = float(m["dims_m"][2]) / 2.0
        defs.append((v_off, len(v), t_off, len(t), radius, half_z))
        all_v.extend(v.tolist())
        base = v_off
        for i in range(len(t)):
            tri = t[i]
            all_t.append((base + int(tri[0]), base + int(tri[1]), base + int(tri[2]),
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

    emit("g_ps2MeshVerts", "Ps2MeshVert", all_v,
         lambda r: "{%d, %d, %d}" % (r[0], r[1], r[2]))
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


def render_contact_sheet(items, out_path, cols=6):
    """items: list of (name, mesh_dict). Isometric painter render with shading."""
    cell_w, cell_h = 340, 300
    rows = (len(items) + cols - 1) // cols
    sheet = Image.new("RGB", (cols * cell_w, rows * cell_h), (38, 40, 46))
    draw = ImageDraw.Draw(sheet)
    try:
        font = ImageFont.truetype("DejaVuSans.ttf", 20)
        font_small = ImageFont.truetype("DejaVuSans.ttf", 17)
    except Exception:
        font = ImageFont.load_default()
        font_small = font
    az = math.radians(45.0)
    el = math.atan(1.0 / math.sqrt(2.0))
    # view rotation: world -> view (x right, y up on screen, z toward viewer)
    rz = np.array([[math.cos(az), -math.sin(az), 0], [math.sin(az), math.cos(az), 0], [0, 0, 1]])
    rx = np.array([[1, 0, 0], [0, math.cos(el), math.sin(el)], [0, -math.sin(el), math.cos(el)]])
    rot = rx @ rz
    light = np.array([-0.45, 0.75, 0.55])
    light = light / np.linalg.norm(light)
    for idx, (name, m) in enumerate(items):
        cx = (idx % cols) * cell_w
        cy = (idx // cols) * cell_h
        draw.rectangle([cx + 2, cy + 2, cx + cell_w - 3, cy + cell_h - 3], outline=(90, 95, 105))
        v = m["verts_mm"].astype(np.float64) / 1000.0
        vv = v @ rot.T
        mn, mx = vv.min(axis=0), vv.max(axis=0)
        span = np.maximum(mx - mn, 1e-9)
        avail_w, avail_h = cell_w - 60, cell_h - 95
        sc = min(avail_w / span[0], avail_h / span[1])
        # ground shadow ellipse at mesh base center
        base_c = np.array([0.0, 0.0, v[:, 2].min()]) @ rot.T
        bx = cx + cell_w / 2 + (base_c[0] - (mn[0] + mx[0]) / 2) * sc
        by = cy + 52 + avail_h / 2 - ((mn[1] + mx[1]) / 2 - base_c[1]) * sc + (base_c[1] - mn[1]) * 0
        by = cy + 52 + (mx[1] - base_c[1]) * sc
        rad = max(14.0, float(max(v[:, 0].max() - v[:, 0].min(), v[:, 1].max() - v[:, 1].min())) * 0.42 * sc)
        draw.ellipse([bx - rad, by - rad * 0.32, bx + rad, by + rad * 0.32], fill=(24, 24, 28))
        proj = np.empty_like(vv)
        proj[:, 0] = cx + cell_w / 2 + (vv[:, 0] - (mn[0] + mx[0]) / 2) * sc
        proj[:, 1] = cy + 52 + avail_h / 2 - (vv[:, 1] - (mn[1] + mx[1]) / 2) * sc
        tris = m["tris"]
        depth = vv[tris].mean(axis=1)[:, 2] if len(tris) else np.zeros(0)
        order = np.argsort(depth)
        for ti in order:
            a, b, c = tris[ti]
            n = rot @ (np.array(m["normals"][ti], dtype=np.float64) / 127.0)
            if n[2] < 0:
                continue
            shade = 0.45 + 0.55 * max(0.0, float(np.dot(n, light)))
            col = tuple(int(min(255, max(0, cc * shade))) for cc in m["colors"][ti])
            pts = [(float(proj[a, 0]), float(proj[a, 1])),
                   (float(proj[b, 0]), float(proj[b, 1])),
                   (float(proj[c, 0]), float(proj[c, 1]))]
            draw.polygon(pts, fill=col, outline=(20, 20, 24))
        dims = m["dims_m"]
        draw.text((cx + 12, cy + cell_h - 58), name, fill=(235, 238, 245), font=font)
        draw.text((cx + 12, cy + cell_h - 32),
                  "%d tris  %.2f x %.2f x %.2f m" % (len(tris), dims[0], dims[1], dims[2]),
                  fill=(170, 178, 195), font=font_small)
    sheet.save(out_path)
    return sheet.size


# ------------------------------------------------------- procedural PS2 human
HUMAN_MATERIALS = {
    "skin": (0.76, 0.55, 0.42),
    "hair": (0.15, 0.10, 0.07),
    "jacket": (0.16, 0.20, 0.32),
    "jacket_dark": (0.10, 0.13, 0.21),
    "shirt": (0.78, 0.76, 0.70),
    "belt": (0.24, 0.16, 0.09),
    "trousers": (0.22, 0.23, 0.30),
    "shoes": (0.16, 0.11, 0.08),
}


def _build_ps2_human():
    """Realistically proportioned low-poly pedestrian, built in final Z-up
    meters: facing +Y, up +Z, right side +X, feet at z=0, height 1.76 m.
    Head height 0.255 m gives roughly a 1:7 head-to-body ratio. Arms hang
    naturally at the sides with a slight elbow bend; no T-pose, no cubes.
    Returns (verts, tris, tri_groups, tri_materials)."""
    verts, tris, tgroups, tmats = [], [], [], []

    def add_vert(p):
        verts.append((float(p[0]), float(p[1]), float(p[2])))
        return len(verts) - 1

    def add_tri(a, b, c, group, mat):
        tris.append((a, b, c))
        tgroups.append(group)
        tmats.append(mat)

    def quad(a, b, c, d, group, mat):
        add_tri(a, b, c, group, mat)
        add_tri(a, c, d, group, mat)

    def ring_z(cx, cy, z, rx, ry, sides, zoff=None):
        idx = []
        for i in range(sides):
            th = 2.0 * math.pi * i / sides
            dz = zoff(th) if zoff else 0.0
            idx.append(add_vert((cx + rx * math.sin(th), cy + ry * math.cos(th), z + dz)))
        return idx

    def loft_z(rings, sides, group, mat, cap_top=None, cap_bottom=None, zoffs=None):
        # rings: (z, rx, ry, yoff) bottom to top, centered x=0 (cx param via ring tuple len 5 allowed)
        ring_idx = []
        for ri, ring in enumerate(rings):
            if len(ring) == 5:
                z, rx, ry, yoff, cx = ring
            else:
                z, rx, ry, yoff = ring
                cx = 0.0
            zoff = zoffs[ri] if zoffs else None
            ring_idx.append(ring_z(cx, yoff, z, rx, ry, sides, zoff))
        for ri in range(len(ring_idx) - 1):
            lo, hi = ring_idx[ri], ring_idx[ri + 1]
            for i in range(sides):
                j = (i + 1) % sides
                quad(lo[i], hi[i], hi[j], lo[j], group, mat)
        if cap_bottom is not None:
            ci = add_vert(cap_bottom)
            lo = ring_idx[0]
            for i in range(sides):
                j = (i + 1) % sides
                add_tri(ci, lo[j], lo[i], group, mat)
        if cap_top is not None:
            ci = add_vert(cap_top)
            hi = ring_idx[-1]
            for i in range(sides):
                j = (i + 1) % sides
                add_tri(ci, hi[j], hi[i], group, mat)
        return ring_idx

    def tube(path, sides, group, mat, cap_start=False, cap_end=True,
             up_hint=(0.0, 1.0, 0.0)):
        # path: list of (center xyz, radius_a, radius_b) along the limb.
        # Ring frame: u across (from up_hint), w = tangent x u.
        up_hint = np.array(up_hint, dtype=np.float64)
        centers = [np.array(p[0], dtype=np.float64) for p in path]
        ring_idx = []
        for i, c3 in enumerate(centers):
            if i == 0:
                tang = centers[1] - centers[0]
            elif i == len(centers) - 1:
                tang = centers[-1] - centers[-2]
            else:
                tang = centers[i + 1] - centers[i - 1]
            tang = tang / (np.linalg.norm(tang) or 1.0)
            u = np.cross(up_hint, tang)
            if np.linalg.norm(u) < 1e-6:
                u = np.cross(np.array([1.0, 0.0, 0.0]), tang)
            u = u / (np.linalg.norm(u) or 1.0)
            w = np.cross(tang, u)
            ra, rb = path[i][1], path[i][2]
            idx = []
            for k in range(sides):
                th = 2.0 * math.pi * k / sides
                p = c3 + u * (math.cos(th) * ra) + w * (math.sin(th) * rb)
                idx.append(add_vert(p))
            ring_idx.append(idx)
        for ri in range(len(ring_idx) - 1):
            lo, hi = ring_idx[ri], ring_idx[ri + 1]
            for i in range(sides):
                j = (i + 1) % sides
                quad(lo[i], lo[j], hi[j], hi[i], group, mat)
        if cap_start:
            ci = add_vert(centers[0])
            lo = ring_idx[0]
            for i in range(sides):
                j = (i + 1) % sides
                add_tri(ci, lo[j], lo[i], group, mat)
        if cap_end:
            ci = add_vert(centers[-1])
            hi = ring_idx[-1]
            for i in range(sides):
                j = (i + 1) % sides
                add_tri(ci, hi[i], hi[j], group, mat)
        return ring_idx

    # Head: 12-sided loft, tapered jaw/chin, round cranium.
    loft_z([
        (1.515, 0.052, 0.058, 0.012),
        (1.540, 0.074, 0.082, 0.007),
        (1.575, 0.088, 0.096, 0.001),
        (1.625, 0.095, 0.103, -0.002),
        (1.675, 0.095, 0.102, -0.006),
        (1.720, 0.078, 0.086, -0.008),
        (1.752, 0.038, 0.042, -0.010),
    ], 12, "head", "skin", cap_top=(0.0, -0.010, 1.760), cap_bottom=(0.0, 0.012, 1.504))

    # Hair cap: slightly larger shell, raised hairline at the front,
    # lower at the back.
    def hair_zoff(th, amt):
        front = max(0.0, math.cos(th))
        back = max(0.0, -math.cos(th))
        return amt[0] * front * front - amt[1] * back * back

    loft_z([
        (1.642, 0.101, 0.108, -0.004),
        (1.688, 0.100, 0.108, -0.007),
        (1.745, 0.061, 0.068, -0.009),
    ], 10, "hair", "hair", cap_top=(0.0, -0.010, 1.766),
        zoffs=[lambda th: hair_zoff(th, (0.034, 0.022)),
               lambda th: hair_zoff(th, (0.014, 0.007)),
               None])

    # Nose: small tapered tube on the front of the face.
    tube([((0.0, 0.092, 1.618), 0.014, 0.011),
          ((0.0, 0.112, 1.606), 0.015, 0.012),
          ((0.0, 0.118, 1.594), 0.013, 0.010),
          ((0.0, 0.104, 1.580), 0.009, 0.008)], 8, "head", "skin",
         up_hint=(0.0, 0.0, 1.0))

    # Neck and collar.
    tube([((0.0, 0.000, 1.440), 0.053, 0.059),
          ((0.0, 0.002, 1.500), 0.050, 0.056),
          ((0.0, 0.003, 1.556), 0.055, 0.061)], 8, "neck", "skin")
    loft_z([(1.452, 0.108, 0.096, 0.008), (1.500, 0.086, 0.081, 0.004)],
           8, "collar", "jacket_dark")

    # Torso in a jacket: hips -> waist -> chest -> sloped shoulders.
    loft_z([
        (0.940, 0.150, 0.108, 0.000),
        (1.100, 0.145, 0.102, 0.002),
        (1.280, 0.172, 0.118, 0.002),
        (1.410, 0.188, 0.121, 0.000),
        (1.485, 0.165, 0.108, -0.002),
        (1.525, 0.120, 0.088, -0.002),
    ], 10, "torso", "jacket", cap_top=(0.0, -0.002, 1.532), cap_bottom=(0.0, 0.0, 0.928))

    # Shirt front panel in the jacket opening (offset just proud of the
    # chest surface so it reads as a separate garment piece).
    shirt_rows = [(1.500, 0.032, 0.104), (1.380, 0.027, 0.126),
                  (1.240, 0.019, 0.118), (1.200, 0.014, 0.112)]
    shirt_idx = []
    for z, half_w, surf_y in shirt_rows:
        row = [add_vert((-half_w, surf_y + 0.005, z)), add_vert((half_w, surf_y + 0.005, z))]
        shirt_idx.append(row)
    for ri in range(len(shirt_idx) - 1):
        lo, hi = shirt_idx[ri], shirt_idx[ri + 1]
        quad(lo[0], lo[1], hi[1], hi[0], "torso", "shirt")

    # Belt and pelvis (trousers).
    loft_z([(0.925, 0.161, 0.117, 0.000), (0.985, 0.163, 0.119, 0.000),
            (1.025, 0.159, 0.115, 0.000)], 10, "belt", "belt")
    loft_z([(0.860, 0.145, 0.105, 0.000), (0.940, 0.156, 0.112, 0.000),
            (1.000, 0.152, 0.109, 0.000)], 10, "pelvis", "trousers",
           cap_bottom=(0.0, 0.0, 0.850))

    # Arms hanging naturally at the sides (jacket sleeves + skin hands),
    # close to the torso with a small gap at the hips.
    for side, sname in ((-1.0, "left"), (1.0, "right")):
        tube([((side * 0.185, 0.000, 1.425), 0.052, 0.049),
              ((side * 0.202, 0.004, 1.400), 0.056, 0.052),
              ((side * 0.230, 0.009, 1.260), 0.050, 0.047),
              ((side * 0.245, 0.013, 1.150), 0.045, 0.042)],
             8, f"arm-{sname}", "jacket")
        # Forearm and hand tubes start slightly inside the previous
        # segment so decimation shortening the tube ends cannot open a
        # gap at elbow/wrist.
        tube([((side * 0.240, 0.011, 1.210), 0.042, 0.039),
              ((side * 0.245, 0.013, 1.150), 0.044, 0.041),
              ((side * 0.252, 0.021, 1.000), 0.040, 0.037),
              ((side * 0.255, 0.029, 0.860), 0.034, 0.032)],
             8, f"arm-{sname}", "jacket")
        tube([((side * 0.254, 0.026, 0.910), 0.030, 0.018),
              ((side * 0.255, 0.029, 0.860), 0.034, 0.020),
              ((side * 0.256, 0.035, 0.780), 0.032, 0.018),
              ((side * 0.258, 0.039, 0.705), 0.026, 0.014)],
             8, f"hand-{sname}", "skin")

    # Legs (trousers) and shoes.
    for side, sname in ((-1.0, "left"), (1.0, "right")):
        tube([((side * 0.092, 0.000, 1.000), 0.082, 0.086),
              ((side * 0.100, 0.002, 0.780), 0.075, 0.079),
              ((side * 0.108, 0.006, 0.520), 0.064, 0.068),
              ((side * 0.114, 0.010, 0.115), 0.046, 0.050)],
             8, f"leg-{sname}", "trousers")
        loft_z([(0.100, 0.047, 0.064, 0.000, side * 0.114),
                (0.055, 0.049, 0.090, 0.016, side * 0.114),
                (0.028, 0.048, 0.104, 0.036, side * 0.114),
                (0.014, 0.045, 0.098, 0.040, side * 0.114)],
               8, f"shoe-{sname}", "shoes", cap_bottom=(side * 0.114, 0.025, 0.002))

    return (np.array(verts, dtype=np.float64),
            np.array(tris, dtype=np.int64), tgroups, tmats)


def generate_ps2_human(models_dir):
    """Write models-cc0/human-ps2/human-full.obj (+ .mtl) in OBJ Y-up
    space; the regular pipeline rotates it back to Z-up (+Y facing)."""
    v, t, groups, mats = _build_ps2_human()
    out_dir = os.path.join(models_dir, "human-ps2")
    os.makedirs(out_dir, exist_ok=True)
    obj_path = os.path.join(out_dir, "human-full.obj")
    mtl_path = os.path.join(out_dir, "human-full.mtl")
    with open(mtl_path, "w", encoding="utf-8", newline="\n") as fh:
        for name, rgb in HUMAN_MATERIALS.items():
            fh.write(f"newmtl {name}\nKd {rgb[0]:.4f} {rgb[1]:.4f} {rgb[2]:.4f}\n\n")
    # Z-up (x right, y front, z up) -> OBJ Y-up (x, z, -y), a proper rotation.
    ov = np.empty_like(v)
    ov[:, 0] = v[:, 0]
    ov[:, 1] = v[:, 2]
    ov[:, 2] = -v[:, 1]
    with open(obj_path, "w", encoding="utf-8", newline="\n") as fh:
        fh.write("mtllib human-full.mtl\n")
        for p in ov:
            fh.write(f"v {p[0]:.6f} {p[1]:.6f} {p[2]:.6f}\n")
        order = []
        seen = set()
        for g, m in zip(groups, mats):
            if (g, m) not in seen:
                seen.add((g, m))
                order.append((g, m))
        for g, m in order:
            fh.write(f"g {g}\n")
            fh.write(f"usemtl {m}\n")
            for tri, tg, tm in zip(t, groups, mats):
                if tg == g and tm == m:
                    fh.write("f %d %d %d\n" % (tri[0] + 1, tri[1] + 1, tri[2] + 1))
    print(f"human-ps2/human-full.obj: {len(v)} verts, {len(t)} tris generated")
    return obj_path


# ---------------------------------------------------------------- glTF -> OBJ
_COMP_SIZE = {5120: 1, 5121: 1, 5122: 2, 5123: 2, 5125: 4, 5126: 4}
_COMP_FMT = {5120: "b", 5121: "B", 5122: "h", 5123: "H", 5125: "I", 5126: "f"}
NCOMP = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4, "MAT4": 16}


def _trs_matrix(node):
    m = np.eye(4)
    if "matrix" in node:
        return np.array(node["matrix"], dtype=np.float64).reshape(4, 4).T
    t = np.array(node.get("translation", [0, 0, 0]), dtype=np.float64)
    q = node.get("rotation", [0, 0, 0, 1])
    x, y, z, w = [float(v) for v in q]
    r = np.array([
        [1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)],
        [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)],
        [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)],
    ])
    s = np.array(node.get("scale", [1, 1, 1]), dtype=np.float64)
    m[:3, :3] = r * s[None, :]
    m[:3, 3] = t
    return m


def gltf_to_obj(gltf_path, tex_avg_rgb, out_obj, out_mtl, mat_prefix):
    """Minimal glTF reader: POSITION + indices + material baseColor * texture average."""
    with open(gltf_path, "r", encoding="utf-8") as fh:
        gltf = json.load(fh)
    base_dir = os.path.dirname(gltf_path)
    buffers = []
    for buf in gltf.get("buffers", []):
        uri = buf.get("uri", "")
        if uri.startswith("data:"):
            raw = uri.split(",", 1)[1]
            import base64
            buffers.append(base64.b64decode(raw))
        else:
            with open(os.path.join(base_dir, uri), "rb") as bh:
                buffers.append(bh.read())

    def accessor(idx):
        acc = gltf["accessors"][idx]
        bv = gltf["bufferViews"][acc["bufferView"]]
        comp = acc["componentType"]
        ncomp = NCOMP[acc["type"]]
        count = acc["count"]
        stride = bv.get("byteStride") or (_COMP_SIZE[comp] * ncomp)
        off = bv.get("byteOffset", 0) + acc.get("byteOffset", 0)
        data = buffers[bv["buffer"]]
        fmt = "<" + _COMP_FMT[comp] * ncomp
        step = struct.calcsize(fmt)
        out = np.empty((count, ncomp), dtype=np.float64)
        for i in range(count):
            out[i] = struct.unpack_from(fmt, data, off + i * stride)
        return out

    mats = gltf.get("materials", [])
    mat_rgb = []
    for mi, mat in enumerate(mats):
        pbr = mat.get("pbrMetallicRoughness", {})
        factor = pbr.get("baseColorFactor", [1, 1, 1, 1])
        rgb = tuple(min(1.0, max(0.0, float(factor[c]) * tex_avg_rgb[c] * 1.5)) for c in range(3))
        mat_rgb.append((f"{mat_prefix}{mi}", rgb))
    if not mat_rgb:
        mat_rgb = [(f"{mat_prefix}0", tuple(tex_avg_rgb))]

    meshes_out = []  # (group, verts, tris, mat_index)
    nodes = gltf.get("nodes", [])

    def walk(idx, parent):
        node = nodes[idx]
        world = parent @ _trs_matrix(node)
        if "mesh" in node:
            mesh = gltf["meshes"][node["mesh"]]
            for prim in mesh.get("primitives", []):
                pos = accessor(prim["attributes"]["POSITION"])
                hom = np.hstack([pos, np.ones((len(pos), 1))])
                posw = (world @ hom.T).T[:, :3]
                if "indices" in prim:
                    idf = accessor(prim["indices"]).ravel().astype(np.int64)
                    tris = idf.reshape(-1, 3)
                else:
                    tris = np.arange(len(posw) // 3 * 3).reshape(-1, 3)
                mi = prim.get("material", 0)
                meshes_out.append((mesh.get("name", "mesh"), posw, tris, mi))
        for child in node.get("children", []):
            walk(child, world)

    for scene_node in gltf.get("scenes", [{}])[gltf.get("scene", 0)].get("nodes", []):
        walk(scene_node, np.eye(4))

    mtl_name = os.path.basename(out_mtl)
    with open(out_mtl, "w", encoding="utf-8", newline="\n") as fh:
        for name, rgb in mat_rgb:
            fh.write(f"newmtl {name}\nKd {rgb[0]:.4f} {rgb[1]:.4f} {rgb[2]:.4f}\n\n")
    voff = 0
    with open(out_obj, "w", encoding="utf-8", newline="\n") as fh:
        fh.write(f"mtllib {mtl_name}\n")
        for name, posw, tris, mi in meshes_out:
            fh.write(f"g {name}\n")
            for vtx in posw:
                fh.write(f"v {vtx[0]:.6f} {vtx[1]:.6f} {vtx[2]:.6f}\n")
            fh.write(f"usemtl {mat_rgb[mi][0]}\n")
            for tri in tris:
                fh.write("f %d %d %d\n" % (voff + tri[0] + 1, voff + tri[1] + 1, voff + tri[2] + 1))
            voff += len(posw)
    total = sum(len(t) for _n, _v, t, _m in meshes_out)
    return total


def texture_average_rgb(jpg_path):
    if jpg_path and os.path.exists(jpg_path):
        im = Image.open(jpg_path).convert("RGB").resize((64, 64))
        arr = np.asarray(im).astype(np.float64) / 255.0
        return tuple(float(x) for x in arr.reshape(-1, 3).mean(axis=0))
    return (0.8, 0.8, 0.8)


def sha256_file(path):
    h = __import__("hashlib").sha256()
    with open(path, "rb") as fh:
        for chunk in iter(lambda: fh.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def main(argv=None):
    ap = argparse.ArgumentParser()
    ap.add_argument("--models-dir", required=True)
    ap.add_argument("--out-header", required=True)
    ap.add_argument("--sheet", default="")
    ap.add_argument("--stats-out", default="")
    ap.add_argument("--gltf", action="append", default=[],
                    help="id=gltfPath:texJpgPath:outObjName for Poly Haven sources")
    ap.add_argument("--gen-human", action="store_true",
                    help="force regeneration of models-cc0/human-ps2/human-full.obj")
    args = ap.parse_args(argv)

    human_obj = os.path.join(args.models_dir, "human-ps2", "human-full.obj")
    if args.gen_human or not os.path.exists(human_obj):
        generate_ps2_human(args.models_dir)

    for spec in args.gltf:
        _id, gltf_path, tex_path, out_name = spec.split(":", 3)
        out_obj = os.path.join(args.models_dir, "polyhaven", out_name + ".obj")
        out_mtl = os.path.join(args.models_dir, "polyhaven", out_name + ".mtl")
        os.makedirs(os.path.dirname(out_obj), exist_ok=True)
        avg = texture_average_rgb(tex_path)
        n = gltf_to_obj(gltf_path, avg, out_obj, out_mtl, out_name + "_")
        print(f"gltf {out_name}: {n} tris, avg tex rgb={tuple(round(x,3) for x in avg)}")

    meshes, names, stats = [], [], []
    for enum_name, rel, mode, target, budget, groups in CATALOG:
        path = os.path.join(args.models_dir, rel)
        if not os.path.exists(path):
            print(f"MISSING {enum_name}: {path}", file=sys.stderr)
            return 2
        m = convert_one(path, mode, target, budget, groups, enum_name)
        meshes.append(m)
        names.append(enum_name)
        stats.append({
            "enum": enum_name, "source": rel,
            "verts": int(len(m["verts_mm"])), "tris": int(len(m["tris"])),
            "dims_m": [round(x, 3) for x in m["dims_m"]],
            "bin_bytes": int(len(m["verts_mm"]) * 6 + len(m["tris"]) * 12),
        })
        print(f"{enum_name}: {len(m['verts_mm'])} verts, {len(m['tris'])} tris, "
              f"dims={[round(x,2) for x in m['dims_m']]}")
    nv, nt = write_header(meshes, names, args.out_header)
    total_bin = sum(s["bin_bytes"] for s in stats)
    print(f"header: {nv} verts, {nt} tris, binary payload {total_bin} bytes, "
          f"file {os.path.getsize(args.out_header)} bytes")
    if args.sheet:
        size = render_contact_sheet(list(zip(names, meshes)), args.sheet, cols=6)
        print(f"contact sheet: {size[0]}x{size[1]} -> {args.sheet}")
    if args.stats_out:
        with open(args.stats_out, "w", encoding="utf-8") as fh:
            json.dump({"meshes": stats, "total_verts": nv, "total_tris": nt,
                       "total_bin_bytes": total_bin}, fh, indent=1)
    return 0


if __name__ == "__main__":
    sys.exit(main())
