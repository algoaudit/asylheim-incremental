#!/usr/bin/env python3
"""548 Figur-Atlas (W2.2a): 128x128 PSMT8-Luminanz-Atlas + UVs fuer
MESH_CHAR_FULL (283 Verts, 470 Tris, Geometrie unveraendert).
Verlauf: 256x128 PSMT4 (1. Versuch) -> schwarze Silhouetten;
128x128 PSMT8 (2. Stand, 9 Seiten) -> 128x128 PSMT4 (jetzt):
gleiche Texelzahl wie PSMT8-Stand, 16 Grauwerte, 8192 B Indizes
= 4 Daten-Seiten + 1 CLUT-Seite = 5 Seiten gesamt.

Atlas ist reine Helligkeits-Detailkarte (weiss = unveraendert): Die
Dreiecksfarben/Tönung des Meshes bleiben die Materialfarbe, der Atlas
malt nur Gesicht (Augen/Brauen/Mund/Nase/Haaransatz), Kleidungsfalten,
Nähte, Kragen, Saum. Palette = Graurampe idx (affine Rampe ->
Index-Bilinear = Farb-Bilinear, wie 539a). Zonen:
  Kopfzylinder  U0..255   V0..63   (Front +Y bei U=128)
  Torsozylinder U0..191   V64..127 (Front bei U=96)
  Armstreifen   U192..223 / U224..255, V64..127 (Hand unten weiss)
  Beine/Schuhe samplen Torsozone U16..63 / U112..159, V96..127
                       (Faltenmuster + Saumreihen = Hosenfalte + Schuhsohle)
"""
import re, math, sys
import numpy as np
from PIL import Image, ImageDraw

WT = r"G:\Arnold\VS-Code\Asylheim-PS2\worktrees\548"
OUT_H = WT + r"\figur_atlas548_embedded.h"
PRE = r"C:\Users\arnje\AppData\Local\Temp\asylheim-patches\548-figur-textur"

W, H = 256, 128
src = open(WT + r"\play469_meshes_embedded.h", encoding="utf-8", errors="replace").read()

def grab(name):
    i = src.index(name); j = src.index("{", i); k = src.index("};", j)
    return src[j+1:k]

nums = [int(x) for x in re.findall(r"-?\d+", grab("g_ps2MeshVerts[]"))]
verts = [(nums[i], nums[i+1], nums[i+2]) for i in range(0, len(nums)-2, 3)]
hits = re.findall(r"\{\s*(-?\d+)\s*,\s*(-?\d+)\s*,\s*(-?\d+)\s*,\s*(-?\d+)\s*,\s*(-?\d+)\s*,\s*(-?\d+)\s*,\s*(-?\d+)\s*,\s*(-?\d+)\s*,\s*(-?\d+)\s*\}", grab("g_ps2MeshTris[]"))
tris = [tuple(int(x) for x in t) for t in hits]
defs = []
for m in re.finditer(r"\{\s*(-?\d+)\s*,\s*(-?\d+)\s*,\s*(-?\d+)\s*,\s*(-?\d+)\s*,\s*([0-9.]+)f?\s*,\s*([0-9.]+)f?\s*\}", grab("g_ps2Meshes[MESH_COUNT]")):
    defs.append(tuple(int(m.group(i)) for i in range(1, 5)))
voff, vcnt, toff, tcnt = defs[8]
assert vcnt == 283 and tcnt == 470, (vcnt, tcnt)
V = verts[voff:voff+vcnt]
T = tris[toff:toff+tcnt]
print(f"CHAR_FULL vOff={voff} vCnt={vcnt} tOff={toff} tCnt={tcnt}")

def clamp(v, a, b): return max(a, min(b, v))

def head_uv(x, y, z):
    a = math.atan2(x, y)
    u = 128 + a * 256 / (2 * math.pi)
    if abs(x) <= 1 and z > 1740: u = 128
    v = clamp((1760 - z) * 63 / 307, 0, 63)
    return u, v

def axis_med(i0, i1):
    xs = sorted(V[i][0] for i in range(i0, i1+1)); ys = sorted(V[i][1] for i in range(i0, i1+1))
    return xs[len(xs)//2], ys[len(ys)//2]

axL = axis_med(145, 180); axR = axis_med(181, 216)
print("arm axes L/R:", axL, axR)

UV = []
for i, (x, y, z) in enumerate(V):
    if i < 59 and z >= 1450:                      # Kopf + Halsring
        u, v = head_uv(x, y, z)
        if i >= 47: v = 62
    elif i < 145:                                  # Torso
        a = math.atan2(x, y)
        u = clamp(96 + a * 192 / (2 * math.pi), 0, 191)
        v = clamp(64 + (1453 - z) * 63 / 599, 64, 127)
    elif i < 181:                                  # linker Arm
        a = math.atan2(x - axL[0], y - axL[1])
        u = clamp(207.5 + a * 32 / (2 * math.pi), 192, 223)
        v = clamp(64 + (1453 - z) * 63 / 725, 64, 127)
    elif i < 217:                                  # rechter Arm
        a = math.atan2(x - axR[0], y - axR[1])
        u = clamp(239.5 + a * 32 / (2 * math.pi), 224, 255)
        v = clamp(64 + (1453 - z) * 63 / 725, 64, 127)
    elif i < 250:                                  # linkes Bein + Schuh
        a = math.atan2(x + 108, y - 2)
        u = clamp(40 + a * 48 / (2 * math.pi), 16, 63)
        v = clamp(127 - (z / 989) * 31, 96, 127)
    else:                                          # rechtes Bein + Schuh
        a = math.atan2(x - 108, y - 2)
        u = clamp(136 + a * 48 / (2 * math.pi), 112, 159)
        v = clamp(127 - (z / 989) * 31, 96, 127)
    UV.append((clamp(round(u), 0, 255), clamp(round(v), 0, 127)))
assert len(UV) == 283
print("UV sample head:", UV[0], UV[2], UV[10], UV[45], "torso:", UV[100], "armL:", UV[160], "legL:", UV[230], "shoeL:", UV[240])

# ---- Atlas malen (Luminanz 0..1, weiss = 1) ----
lum = np.ones((H, W), dtype=np.float64)
yy, xx = np.mgrid[0:H, 0:W]

def ell(cx, cy, rx, ry, f):
    m = ((xx - cx) / rx) ** 2 + ((yy - cy) / ry) ** 2 <= 1.0
    lum[m] *= f

def band(v0, v1, u0, u1, f):
    m = (yy >= v0) & (yy <= v1) & (xx >= u0) & (xx <= u1)
    lum[m] *= f

# Kopfzone V0..63 (V0 = oben/Haar, Front U=128)
lum[0:10, :] *= (0.90 + 0.07 * np.sin(xx[0:10, :] * 2 * math.pi / 7))
for r in range(6, 16):  # Haaransatz-Schatten vorn (weiche Kante)
    f = 1.0 - 0.42 * max(0.0, (15 - r) / 9) * np.clip(1 - np.abs(xx[r, :] - 128) / 52, 0, 1)
    lum[r, :] *= f
for sgn in (-1, 1):     # Augenbrauen (V~18) + Augen (V~24)
    ell(128 + sgn * 13, 18, 4.6, 1.4, 0.38)
    ell(128 + sgn * 13, 21, 5.4, 3.2, 0.93)   # Augenhoehle weich
    ell(128 + sgn * 13, 24, 3.1, 2.3, 0.22)   # Auge dunkel
ell(128, 40, 5.0, 1.5, 0.42)                  # Mund
band(24, 34, 120, 122, 0.90); band(24, 34, 134, 136, 0.90)  # Nasenrücken-Seiten
ell(124, 33, 1.4, 1.2, 0.55); ell(132, 33, 1.4, 1.2, 0.55)  # Nasenfluegel
ell(64, 30, 2.2, 3.2, 0.86); ell(192, 30, 2.2, 3.2, 0.86)   # Ohren
lum[48:56, 98:159] *= np.linspace(0.96, 0.90, 8)[:, None]    # Kinn/Hals weich
backm = ((xx < 40) | (xx > 216)) & (yy >= 10) & (yy < 64)
lum[backm] *= 0.94                                           # Haar hinten leicht dunkler

# Torsozone V64..127 (lokal r = V-64), U0..191 Front U=96
u = np.arange(192)
fold = 0.94 + 0.055 * np.cos(u * 2 * math.pi / 24) + 0.025 * np.cos(u * 2 * math.pi / 8 + 1.3)
lum[64:128, 0:192] *= fold[None, :]
lum[64:71, 70:123] *= np.linspace(0.80, 1.0, 7)[:, None]    # Kragen-Schatten
band(68, 121, 94, 97, 0.62)                                  # Reissverschluss vorn
band(68, 121, 0, 1, 0.88); band(68, 121, 190, 191, 0.88)    # Seitennaht (Rueckennah)
# Brusttasche (Umriss)
band(80, 81, 74, 88, 0.82); band(94, 95, 74, 88, 0.82)
band(80, 95, 74, 75, 0.82); band(80, 95, 87, 88, 0.82)
lum[120, 0:192] *= 0.72                                      # Saumlinie
lum[121:128, 0:192] *= np.linspace(0.92, 0.82, 7)[:, None]  # Saumschatten (auch Schuhe)

# Armstreifen: Ringfalten, Buendchen, Hand weiss
for (u0, u1) in ((192, 224), (224, 256)):
    r = np.arange(64)
    rings = 0.93 + 0.06 * np.cos(r * 2 * math.pi / 9)
    lum[64:128, u0:u1] *= rings[:, None]
    uu = np.arange(u0, u1)
    lum[64:128, u0:u1] *= (0.96 + 0.04 * np.cos((uu - u0) * 2 * math.pi / 11))[None, :]
    band(116, 120, u0, u1 - 1, 0.78)                         # Buendchen
    lum[121:128, u0:u1] = 1.0                                # Hand: Hautton rein
    lum[124, u0:u1] *= 0.90; lum[126, u0:u1] *= 0.90         # Fingerlinien-Andeutung

# Auf 128x128 PSMT4: horizontal halbiert (Box-Mittel), dann 16 Grauwerte.
lum128 = 0.5 * (lum[:, 0::2] + lum[:, 1::2])
idx = np.clip(np.rint(lum128 * 15), 0, 15).astype(np.uint8)
UVF = [(clamp(round(u / 2), 0, 127), v) for (u, v) in UV]
print("atlas idx min/max/mean:", idx.min(), idx.max(), round(float(idx.mean()), 2))
print("dunkle Texel (<4):", int((idx < 4).sum()), "von", idx.size)
packed = (idx[:, 0::2] | (idx[:, 1::2] << 4)).astype(np.uint8).tobytes()
assert len(packed) == 128 * 128 // 2

def emit_header(path):
    out = []
    out.append("/* figur_atlas548_embedded.h - 548 Figur-Atlas 128x128 PSMT4")
    out.append("   (Luminanz-Graurampe, Gen. gen_figur_atlas548.py).")
    out.append("   kFigur548Pal: 16 Grauwerte idx*17 (RGB). kFigur548Idx:")
    out.append("   gepackte 4-Bit-Indizes, Row-major, gerade x = Lo-Nibble.")
    out.append("   g_figUvF548: UV je Vertex von MESH_CHAR_FULL (283), Float 0..1. */")
    out.append("#ifndef FIGUR_ATLAS548_EMBEDDED_H")
    out.append("#define FIGUR_ATLAS548_EMBEDDED_H")
    out.append("static const unsigned char kFigur548Pal[48] = {")
    for i in range(16):
        g = i * 17
        out.append(f"    {g},{g},{g}," + ("" if i % 8 < 7 else ""))
    out.append("};")
    out.append("static const unsigned char kFigur548Idx[16384] = {")
    for r0 in range(0, len(packed), 24):
        out.append("    " + ",".join(str(b) for b in packed[r0:r0+24]) + ",")
    out.append("};")
    out.append("static const float g_figUvF548[283][2] = {")
    for i in range(283):
        out.append(f"    {{{UVF[i][0] / 128.0!r}f,{UVF[i][1] / 128.0!r}f}}" + ("," if i < 282 else ""))
    out.append("};")
    out.append("#endif")
    open(path, "w", newline="\n").write("\n".join(out) + "\n")
    print("header:", path)

emit_header(OUT_H)

# ---- Vorschau: Atlas + Figur-Ortho mit Textur (Zentroid-Sample) ----
gray = (idx * 17).astype(np.uint8)
img = Image.fromarray(np.repeat(gray[:, :, None], 3, 2), "RGB").resize((512, 512), Image.NEAREST)
img.save(PRE + r"\atlas548.png")

def tri_lum(t):
    cu = sum(UVF[t[k]-voff][0] for k in range(3)) / 3
    cv = sum(UVF[t[k]-voff][1] for k in range(3)) / 3
    return float(idx[int(round(cv)), int(round(cu))]) / 15

def render(name, proj, Wd=520, Hd=720):
    im = Image.new("RGB", (Wd, Hd), (24, 24, 28)); dr = ImageDraw.Draw(im)
    items = []
    for t in T:
        p3 = [V[t[k]-voff] for k in range(3)]
        px = [proj(p) for p in p3]
        dep = sum(q[2] for q in px) / 3
        items.append((dep, px, t))
    items.sort(key=lambda e: e[0])
    ax = [q[0] for _, px, _ in items for q in px]; ay = [q[1] for _, px, _ in items for q in px]
    minx, maxx, miny, maxy = min(ax), max(ax), min(ay), max(ay)
    s = min((Wd-20)/max(1, maxx-minx), (Hd-20)/max(1, maxy-miny))
    for _, px, t in items:
        pp = [(10+(q[0]-minx)*s, Hd-10-(q[1]-miny)*s) for q in px]
        L = tri_lum(t)
        col = tuple(max(0, min(255, int(t[6+j] * L))) for j in range(3))
        dr.polygon(pp, fill=col, outline=(0, 0, 0))
    im.save(PRE + r"\vorschau_" + name + ".png"); print("vorschau", name)

render("vorn", lambda p: (p[0], p[2], -p[1]))
render("hinten", lambda p: (-p[0], p[2], p[1]))
render("seite", lambda p: (p[1], p[2], -p[0]))

# Kopf-Ausschnitt vorn vergroessert
im = Image.open(PRE + r"\vorschau_vorn.png")
im.crop((190, 0, 330, 150)).resize((560, 600), Image.NEAREST).save(PRE + r"\vorschau_kopf.png")
print("fertig")

