# -*- coding: utf-8 -*-
"""539d: Fahrzeug-Detailatlas (PSMT8 256x128, Graurampe) + UV/Klassen je
Dreieck fuer Nah-Karosserien (49-55) und Park-Tueren (92-105).

Erzeugt auto539d_embedded.h:
- kAuto539Pal[768]   Graurampe: Palette[k] = (k,k,k); Index = Helligkeit,
                     also ist Index-Bilinear = Helligkeits-Bilinear
                     (kein Farbbluten wie 539a gefordert).
- kAuto539Idx[32768] 256x128 Indizes (Luminanz-Muster je Kachel).
- g_auto539Off[MESH_COUNT] Tri-Offset je Mesh-Id (nur 49-55, 92-105).
- g_auto539Cls[]     Klasse je Dreieck: 0 aus, 1 Glas, 2 Scheinwerfer,
                     3 Ruecklicht, 4 Grill, 5 Kennzeichen, 6 Tuerpanel.
- g_auto539UV[]      6 Byte je Dreieck (3 Ecken, u/v; S=Byte/255).

Zusaetzlich Spiegel-Fix 49/51: Spiegelkoepfe/-streben schweben vor der
A-Saeule (Inventur 539d); ihre Vertices werden an die Saeule gesetzt
(nur exklusiv genutzte Vertices der Spiegel-Dreiecke). Danach zwingend
Nur-Bake laufen lassen: python build_meshes509w.py play469_meshes_embedded.h
Aufruf: python -X utf8 gen_auto539d.py   (im Worktree-Root)
"""
import math
import re
import sys

P = "play469_meshes_embedded.h"
txt = open(P, encoding="utf-8", newline="").read()
assert "\r" not in txt, "LF erwartet"
vi = txt.index("static const Ps2MeshVert g_ps2MeshVerts[]")
ti = txt.index("static const Ps2MeshTri g_ps2MeshTris[]")
di = txt.index("static const Ps2MeshDef g_ps2Meshes[MESH_COUNT]")
vend = txt.index("};", vi)
tend = txt.index("};", ti)
dend = txt.index("};", di)
vseg = txt[vi:vend]
verts = [[int(a), int(b), int(c)] for a, b, c in re.findall(r"\{(-?\d+),\s*(-?\d+),\s*(-?\d+)\}", vseg)]
tris = [tuple(int(x) for x in m) for m in re.findall(r"\{(-?\d+),\s*(-?\d+),\s*(-?\d+),\s*(-?\d+),\s*(-?\d+),\s*(-?\d+),\s*(-?\d+),\s*(-?\d+),\s*(-?\d+)\}", txt[ti:tend])]
defs = [[int(m[1]), int(m[2]), int(m[3]), int(m[4])] for m in re.finditer(r"\{(\d+),\s*(\d+),\s*(\d+),\s*(\d+),", txt[di:dend])]
assert len(defs) == 107, len(defs) # 555: Tennisball 106 mitzaehlen
print("verts=%d tris=%d defs=%d" % (len(verts), len(tris), len(defs)))


def cen_of(tr):
    p = [verts[tr[0]], verts[tr[1]], verts[tr[2]]]
    return tuple(sum(q[i] for q in p) / 3.0 for i in range(3))


def mesh_bounds(mid):
    vO, vC, tO, tC = defs[mid]
    pts = verts[vO:vO + vC]
    return (tuple(min(p[i] for p in pts) for i in range(3)),
            tuple(max(p[i] for p in pts) for i in range(3)))


# ---------------------------------------------------------------- Spiegel-Fix
# Zielzentren (mm, Mesh-Raum): Kopf |x|/y/z, Strebe |x|/y/z.
MIRROR_FIX = {
    49: {"head": (760, 1020, 1140), "stalk": (665, 1020, 1060)},
    51: {"head": (800, 1075, 1175), "stalk": (714, 1075, 1095)},
}
changed_verts = {}
for mid, cfg in MIRROR_FIX.items():
    vO, vC, tO, tC = defs[mid]
    cand = []
    for k in range(tC):
        tr = tris[tO + k]
        if (tr[6], tr[7], tr[8]) != (150, 150, 150):
            continue
        c = cen_of(tr)
        if abs(c[0]) > 600 and c[2] > 850 and c[1] > 500:
            cand.append(tO + k)
    # zusammenhaengenden 48er-Block finden (4 Boxen x 12 Tris)
    run = None
    s = 0
    while s < len(cand):
        e = s
        while e + 1 < len(cand) and cand[e + 1] == cand[e] + 1:
            e += 1
        if e - s + 1 == 48:
            run = cand[s:e + 1]
            break
        s = e + 1
    assert run is not None, ("Spiegel-Block nicht gefunden", mid)
    runset = set(run)
    mverts = set()
    for gi in run:
        mverts.update(tris[gi][:3])
    for k in range(tC):
        gi = tO + k
        if gi in runset:
            continue
        assert not any(v in mverts for v in tris[gi][:3]), ("Spiegel-Vertex geteilt", mid, gi)
    for b in range(4):
        box_tris = run[b * 12:(b + 1) * 12]
        bverts = set()
        for gi in box_tris:
            bverts.update(tris[gi][:3])
        pts = [verts[v] for v in bverts]
        bb = tuple((min(p[i] for p in pts), max(p[i] for p in pts)) for i in range(3))
        cen = tuple((bb[i][0] + bb[i][1]) / 2.0 for i in range(3))
        is_head = (bb[2][1] - bb[2][0]) <= 100
        tgt = cfg["head"] if is_head else cfg["stalk"]
        sign = 1 if cen[0] > 0 else -1
        dst = (sign * tgt[0], tgt[1], tgt[2])
        d = tuple(int(round(dst[i] - cen[i])) for i in range(3))
        for v in bverts:
            nv = [verts[v][i] + d[i] for i in range(3)]
            assert all(-32768 <= x <= 32767 for x in nv)
            changed_verts[v] = nv
        print("Spiegel %d box%d %s cen %s -> %s d=%s bbox Z %d..%d" % (
            mid, b, "Kopf" if is_head else "Strebe",
            tuple(int(x) for x in cen), dst, d, bb[2][0], bb[2][1]))

if changed_verts:
    spans = [(m.start(), m.end(), idx) for idx, m in enumerate(re.finditer(r"\{(-?\d+),\s*(-?\d+),\s*(-?\d+)\}", vseg))]
    assert len(spans) == len(verts)
    for start, end, idx in sorted((s for s in spans if s[2] in changed_verts), reverse=True):
        nv = changed_verts[idx]
        vseg = vseg[:start] + "{%d, %d, %d}" % (nv[0], nv[1], nv[2]) + vseg[end:]
        verts[idx] = nv
    txt = txt[:vi] + vseg + txt[vend:]
    open(P, "w", encoding="utf-8", newline="").write(txt)
    print("Spiegel-Vertices geschrieben: %d (danach Nur-Bake noetig)" % len(changed_verts))
else:
    print("keine Spiegel-Aenderungen")

# ---------------------------------------------------------------- Klassifikation
GLASS, HEAD, TAIL, GRILLE, PLATE, DOOR = 1, 2, 3, 4, 5, 6
TARGETS = list(range(49, 56)) + list(range(92, 106))


def classify_body(mid, tr, cen):
    col = (tr[6], tr[7], tr[8])
    r, g, b = col
    if col in ((52, 70, 92), (28, 38, 50), (238, 247, 255), (236, 246, 255)):
        return GLASS
    if b >= 235 and b > r + 8 and cen[2] > 850 and cen[1] < 1500:
        return GLASS  # KOMBI helles Glas (Polizei-Balken vorn cenY>1700 ausgenommen)
    if b > r + 40 and b >= 165 and cen[2] > 980:
        return GLASS  # BULLI blaues Glas
    if col == (232, 232, 226):
        return PLATE
    if r >= 200 and g >= 160 and b <= 125 and r - b > 75:
        return HEAD if cen[1] > 0 else TAIL
    if col == (204, 204, 204) and cen[2] < 1060:
        if cen[1] > 800:
            return HEAD
        if cen[1] < -1200:
            return TAIL
    if cen[1] > 2050 and abs(cen[0]) < 320 and cen[2] < 620 and b >= r and r > 180:
        return GRILLE  # KOMBI Front-Baender
    if cen[1] < -1900 and abs(cen[0]) < 320 and cen[2] < 620 and b >= r and r > 180:
        return GRILLE  # KOMBI Heck-Baender (Einlage)
    if col == (30, 30, 34) and abs(cen[1]) > 1700 and abs(cen[0]) < 300:
        return GRILLE
    if mid == 55 and col == (30, 35, 34) and abs(cen[0]) > 600:
        if cen[1] > 1800:
            return HEAD
        if cen[1] < -1800:
            return TAIL
    if mid == 52 and col == (112, 112, 112) and abs(cen[1]) > 2000:
        return HEAD if cen[1] > 0 else TAIL
    return 0


def classify_door(mid, tr, cen):
    col = (tr[6], tr[7], tr[8])
    r, g, b = col
    if col in ((150, 150, 150), (82, 82, 82), (92, 100, 68), (50, 55, 37)):
        return DOOR
    if col in ((52, 70, 92), (28, 38, 50)):
        return GLASS
    if b > r + 25 and cen[2] > 800:
        return GLASS  # BULLI/KOMBI Park-Tuer Glasfarben
    return 0


cls_of = {}
from collections import Counter
cnt_all = Counter()
for mid in TARGETS:
    vO, vC, tO, tC = defs[mid]
    fn = classify_body if mid < 56 else classify_door
    cc = Counter()
    for k in range(tC):
        tr = tris[tO + k]
        c = fn(mid, tr, cen_of(tr))
        cls_of[tO + k] = c
        cc[c] += 1
        cnt_all[c] += 1
    print("Klassen %d: %s" % (mid, dict(sorted(cc.items()))))
print("Klassen gesamt:", dict(sorted(cnt_all.items())))

# ---------------------------------------------------------------- UVs
AW, AH = 256, 128
TILE = {GLASS: (0, 0, 96, 48), HEAD: (96, 0, 32, 32), TAIL: (128, 0, 32, 16),
        GRILLE: (160, 0, 64, 16), PLATE: (0, 48, 64, 16), DOOR: (64, 48, 64, 64)}


def clamp01(x, lo=0.02, hi=0.98):
    return lo if x < lo else (hi if x > hi else x)


def uv_bytes(cls, fu, fv):
    tx, ty, tw, th = TILE[cls]
    px = tx + 0.5 + fu * (tw - 1)
    py = ty + (1.0 - fv) * (th - 1) + 0.5
    bu = int(round(px * 255.0 / AW))
    bv = int(round(py * 255.0 / AH))
    return (max(0, min(255, bu)), max(0, min(255, bv)))


# Leuchten-Anker je (Mesh, Klasse, Seite): Mittel der Dreiecks-Zentren
anchor = {}
for mid in range(49, 56):
    vO, vC, tO, tC = defs[mid]
    acc = {}
    for k in range(tC):
        c = cls_of[tO + k]
        if c in (HEAD, TAIL):
            cen = cen_of(tris[tO + k])
            key = (c, 1 if cen[0] >= 0 else -1)
            a = acc.setdefault(key, [0.0, 0.0, 0.0, 0])
            for i in range(3):
                a[i] += cen[i]
            a[3] += 1
    for key, a in acc.items():
        anchor[(mid,) + key] = tuple(a[i] / a[3] for i in range(3))
        print("Anker", (mid,) + key, tuple(int(x) for x in anchor[(mid,) + key]), "n=%d" % a[3])


def corner_uv(mid, tri_idx, vert):
    tr = tris[tri_idx]
    cls = cls_of[tri_idx]
    x, y, z = verts[vert]
    nx, ny = abs(tr[3]), abs(tr[4])
    bmin, bmax = mesh_bounds(mid)
    if cls == GLASS and mid < 56:
        if ny >= nx:
            fu = (x - bmin[0]) / float(bmax[0] - bmin[0])
        else:
            fu = (y - bmin[1]) / float(bmax[1] - bmin[1])
        fv = (z - bmin[2]) / float(bmax[2] - bmin[2])
        return clamp01(fu, 0.01, 0.99), clamp01(fv, 0.01, 0.99)
    if cls in (HEAD, TAIL):
        cen = cen_of(tr)
        anch = anchor.get((mid, cls, 1 if cen[0] >= 0 else -1), cen)
        if ny >= nx:
            cu, au, su = x, anch[0], 520.0
            sv = 340.0 if cls == HEAD else 240.0
        else:
            cu, au, su = y, anch[1], 360.0
            sv = 340.0 if cls == HEAD else 300.0
        fu = 0.5 + (cu - au) / su * 0.84
        fv = 0.5 + (z - anch[2]) / sv * 0.84
        return clamp01(fu, 0.03, 0.97), clamp01(fv, 0.03, 0.97)
    if cls == GRILLE:
        return clamp01((x + 380.0) / 760.0, 0.03, 0.97), clamp01((z - 280.0) / 440.0, 0.03, 0.97)
    if cls == PLATE:
        cen = cen_of(tr)
        if nx > ny:
            fu = 0.5
        elif cen[1] > 0:
            fu = 0.5 - x / 500.0  # Ansicht von vorn: Text nicht gespiegelt
        else:
            fu = 0.5 + x / 500.0
        return clamp01(fu, 0.02, 0.98), clamp01((z - 560.0) / 160.0, 0.02, 0.98)
    if cls == DOOR or (cls == GLASS and mid >= 92):
        fu = (bmax[1] - y) / float(bmax[1] - bmin[1])  # Tuer: 1 = Hinterkante (Griff)
        fv = (z - bmin[2]) / float(bmax[2] - bmin[2])
        return clamp01(fu, 0.01, 0.99), clamp01(fv, 0.01, 0.99)
    return 0.5, 0.5


# ---------------------------------------------------------------- Atlas zeichnen
# Nur Luminanz-Muster (Modulation); 255 = unveraendert. vt: 0 oben .. 1 unten.
idx = bytearray([255] * (AW * AH))


def setpx(x, y, v):
    if 0 <= x < AW and 0 <= y < AH:
        idx[y * AW + x] = max(0, min(255, int(round(v))))


def tile_loop(cls, fn):
    tx, ty, tw, th = TILE[cls]
    for py in range(th):
        for px in range(tw):
            setpx(tx + px, ty + py, fn(px / float(tw - 1), py / float(th - 1), px, py))


# GLASS: diagonales Spiegelungsband, unten dunkler
def glass_fn(u, vt, px, py):
    d = (u - 0.30 - 0.35 * vt) / 0.15
    return 165 + 80 * math.exp(-d * d) - 32 * vt


tile_loop(GLASS, glass_fn)


# HEAD: runder Reflektor, dunkler Randring (Gehäuse), aussen neutral
def head_fn(u, vt, px, py):
    r = math.sqrt(((u - 0.5) * 1.18) ** 2 + ((vt - 0.5) * 1.18) ** 2) * 2.0
    if r < 0.42:
        v = 252.0
    elif r < 0.62:
        v = 238.0
    elif r < 0.88:
        v = 85.0
    else:
        v = 255.0
    return v + 4.0 * math.sin(u * 40.0)


tile_loop(HEAD, head_fn)


# TAIL: horizontale Leuchte, dunkler Rand
def tail_fn(u, vt, px, py):
    q = ((u - 0.5) / 0.44) ** 2 + ((vt - 0.5) / 0.40) ** 2
    if q < 0.50:
        v = 248.0
    elif q < 0.78:
        v = 205.0
    elif q < 1.0:
        v = 85.0
    else:
        v = 255.0
    if 0.44 < vt < 0.56:
        v = min(v, 150.0)
    return v


tile_loop(TAIL, tail_fn)


# GRILLE: horizontale Stege
def grille_fn(u, vt, px, py):
    if py == 0 or py == 15:
        return 90.0
    return 75.0 if (py % 4 == 0) else 235.0 - 12.0 * vt


tile_loop(GRILLE, grille_fn)


# PLATE: weiss, EU-Streifen links, Text "OS-AH 477" (3x5-Minifont, eigen gezeichnet)
FONT35 = {
    "O": ("111", "101", "101", "101", "111"),
    "S": ("111", "100", "110", "001", "111"),
    "-": ("000", "000", "111", "000", "000"),
    "A": ("010", "101", "111", "101", "101"),
    "H": ("101", "101", "111", "101", "101"),
    "4": ("101", "101", "111", "001", "001"),
    "7": ("111", "001", "010", "010", "010"),
}
tx, ty, tw, th = TILE[PLATE]
for py in range(th):
    for px in range(tw):
        v = 255.0
        if px == 0 or py == 0 or px == tw - 1 or py == th - 1:
            v = 130.0
        if px < 8:
            v = 110.0
        setpx(tx + px, ty + py, v)
text = "OS-AH 477"
cx = 14
for ch in text:
    if ch != " ":
        glyph = FONT35[ch]
        for gy in range(5):
            for gx in range(3):
                if glyph[gy][gx] == "1":
                    setpx(tx + cx + gx, ty + 6 + gy, 42.0)
    cx += 4


# DOOR: Fugenrahmen + Griff hinten oben + Zierleiste unten
def door_fn(u, vt, px, py):
    v = 255.0 - 8.0 * vt
    if (3 <= px <= 60 and (py in (3, 4, 59, 60))) or (3 <= py <= 60 and (px in (3, 4, 59, 60))):
        v = 100.0  # Tuerfuge (Rahmen)
    if 46 <= px <= 59 and 9 <= py <= 14:
        v = 80.0  # Griff
    if 50 <= px <= 54 and 18 <= py <= 21:
        v = 80.0  # Schloss
    if py in (44, 45) and 5 <= px <= 58:
        v = 185.0  # Zierleiste
    return v


tile_loop(DOOR, door_fn)

pal = []
for k in range(256):
    pal += [k, k, k]
assert len(pal) == 768 and len(idx) == AW * AH

# ---------------------------------------------------------------- Arrays + Header
offs = [0] * 107 # 555: MESH_COUNT
cls_arr = []
uv_arr = []
for mid in TARGETS:
    offs[mid] = len(cls_arr)
    vO, vC, tO, tC = defs[mid]
    for k in range(tC):
        gi = tO + k
        c = cls_of[gi]
        cls_arr.append(c)
        tr = tris[gi]
        for vert in tr[:3]:
            if c:
                fu, fv = corner_uv(mid, gi, vert)
                bu, bv = uv_bytes(c, fu, fv)
            else:
                bu, bv = 0, 0
            uv_arr += [bu, bv]
assert len(uv_arr) == len(cls_arr) * 6


def fmt_bytes(name, data, per=16):
    lines = []
    for i in range(0, len(data), per):
        lines.append("    " + ", ".join(str(b) for b in data[i:i + per]) + ",")
    return "static const unsigned char %s[%d] = {\n%s\n};\n" % (name, len(data), "\n".join(lines))


out = []
out.append("/* auto539d_embedded.h - 539d Fahrzeug-Detailatlas (PSMT8 256x128,\n")
out.append("   Graurampe: Index = Helligkeit, Modulation ueber die Prelight-Vertexfarbe)\n")
out.append("   + UV/Klasse je Dreieck fuer Nah-Karosserien (49-55) und Park-Tueren (92-105).\n")
out.append("   Erzeugt von gen_auto539d.py (prozedural, keine Fremdassets). */\n")
out.append("#ifndef AUTO539D_EMBEDDED_H\n#define AUTO539D_EMBEDDED_H\n")
out.append(fmt_bytes("kAuto539Pal", pal))
out.append(fmt_bytes("kAuto539Idx", list(idx), 24))
off_lines = []
for i in range(0, 107, 16): # 555: MESH_COUNT
    off_lines.append("    " + ", ".join(str(o) for o in offs[i:i + 16]) + ",")
out.append("static const unsigned short g_auto539Off[MESH_COUNT] = {\n" + "\n".join(off_lines) + "\n};\n")
out.append(fmt_bytes("g_auto539Cls", cls_arr))
out.append(fmt_bytes("g_auto539UV", uv_arr, 24))
out.append("#endif // AUTO539D_EMBEDDED_H\n")
open("auto539d_embedded.h", "w", encoding="utf-8", newline="\n").write("".join(out))
pages = (256 * 128 + 2047) // 2048 + 1
print("Header geschrieben: cls=%d tris, uv=%d bytes, GS-Seiten=%d (<=24)" % (len(cls_arr), len(uv_arr), pages))
print("Detail-Dreiecke (Klasse>0): %d von %d" % (sum(1 for c in cls_arr if c), len(cls_arr)))



