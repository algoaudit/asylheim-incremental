# -*- coding: utf-8 -*-
"""586 W7.17: Ortskern-Strassenfreiheits-Check gegen V80 (play469_main/village_data).
Prueft Hindernis-AABBs (Gebaeude, Hecken/Zaeune, Pfosten, Schuppen, Pumpen,
Tankmauern, Preisposten, Bushaltestellen, Autos) gegen die handgebauten
Fahrbahnen des Ortskerns + OSM-Segmente im Kern-/Bahnhofbereich.
Aufruf: python -X utf8 strassen586.py [worktree]
"""
import math, pathlib, re, sys

WT = pathlib.Path(sys.argv[1]) if len(sys.argv) > 1 else pathlib.Path(
    r"G:\Arnold\VS-Code\Asylheim-PS2\worktrees\586-hesepe-wahrzeichen")
vd = (WT / "play469_village_data.h").read_text(encoding="utf-8", errors="replace")
main = (WT / "play469_main.cpp").read_text(encoding="utf-8", errors="replace")

# ---- Gebaeudetabelle parsen: {"id", typ, x, y, w, d, ... yawLetzte}
buildings = []
for m in re.finditer(r'\{"([a-z0-9_]+)",\s*(\d+),\s*(-?[\d.]+)f,\s*(-?[\d.]+)f,\s*(-?[\d.]+)f,\s*(-?[\d.]+)f,', vd):
    buildings.append((m.group(1), int(m.group(2)), float(m.group(3)), float(m.group(4)),
                      float(m.group(5)), float(m.group(6))))
yaw_of = {}
for line in vd.splitlines():
    m = re.search(r'\{"([a-z0-9_]+)"[^}]*?,\s*(-?[\d.]+)f,\s*(-?[\d.]+)f\}\s*,', line)
    if m and line.count(",") >= 18:
        yaw_of[m.group(1)] = float(m.group(2))

def aabb(cx, cy, hw, hd, yaw=0.0):
    if yaw == 0.0:
        return (cx - hw, cy - hd, cx + hw, cy + hd)
    c, s = abs(math.cos(yaw)), abs(math.sin(yaw))
    ex, ey = c * hw + s * hd, s * hw + c * hd
    return (cx - ex, cy - ey, cx + ex, cy + ey)

# ---- Fahrbahnen Ortskern (handgebaut, aus buildVillage/t349Rects) ----
ROADS = [  # name, xmin, xmax, ymin, ymax
    ("hauptstrasse", -150, 150, -34.5, -29.5),
    ("torweg", -1.8, 1.8, -32, -22),
    ("nordring_w", -56, -28, -18.3, -14.7),
    ("nordring_o", 28, 56, -18.3, -14.7),
    ("verb_w_x-30", -31.8, -28.2, -32, -16.8),
    ("verb_o_x38", 36.2, 39.8, -32, -16.8),
    ("hofgasse", -66, 34, -45.7, -42.9),
    ("rueckgasse", -56, 61, -55.3, -52.3),
    ("hauptweg_heim", -1.8, 1.8, -22.05, -13.55),
    ("gartenweg", -56, 56, -21.4, -19.8),
    ("bahnhof_zugang", 301, 329, -409.1, -406.9),
]
RAIL = ("gleisbett", 344.2, 347.8, -434, -366)

# ---- OSM-Segmente (Kern + Bahnhof) ----
segs = []
for m in re.finditer(r'\{(-?[\d.]+)f,\s*(-?[\d.]+)f,\s*(-?[\d.]+)f,\s*(-?[\d.]+)f,\s*(\d)\}', vd):
    x1, y1, x2, y2 = (float(m.group(i)) for i in (1, 2, 3, 4)); kl = int(m.group(5))
    segs.append((x1, y1, x2, y2, kl))
ROAD_W = [7.5, 6.0, 5.5, 3.5, 2.5, 1.8]

def in_seg(px, py, sg):
    x1, y1, x2, y2, kl = sg
    dx, dy = x2 - x1, y2 - y1
    L2 = dx * dx + dy * dy
    if L2 < 0.25: return False
    L = math.sqrt(L2); ux, uy = dx / L, dy / L
    u = (px - x1) * ux + (py - y1) * uy
    v = -(px - x1) * uy + (py - y1) * ux
    hw = ROAD_W[kl] * 0.5
    return -hw <= u <= L + hw and -hw <= v <= hw

# ---- Hindernisse ----
obs = []  # (name, aabb, kind)
for bid, typ, x, y, w, d in buildings:
    obs.append((f"geb_{bid}(t{typ})", aabb(x, y, w / 2, d / 2, yaw_of.get(bid, 0.0)), "geb"))

GAP = [(-2.1, 2.1), (38.8, 41.2), (48.8, 51.2), (-48.1, -45.9), (-31.9, -28.1), (36.1, 39.9)]
for bid, typ, x, y, w, d in buildings:
    if typ != 4 or bid in ("kirche", "schule", "bahnhof") or y > -20 or y < -54: continue  # 586: haus45/46 ohne Fronthecke
    tn = 1  # tuerNord aus Tabelle nicht im Regex; Frontseite nur fuer Kernreihen relevant
    # tuerNord-Flag aus Rohzeile:
    m = re.search(re.escape('"%s",' % bid) + r'[^}]*?,\s*(\d),\s*\d+,\s*\d+,\s*\d+,', vd)
    tn = int(m.group(1)) if m else 1
    fd = 1.0 if tn else -1.0
    hoff = 0.12 if y < -47 else 0.75  # 586: 2. Reihe buendig
    hy = y + fd * (d * 0.5 + hoff)
    for (a, b) in [(x - w * 0.5 - 0.4, x - 0.95), (x + 0.95, x + w * 0.5 + 0.4)]:
        cuts = sorted([a, b] + [g for lo, hi in GAP for g in (lo, hi) if a < g < b])
        for i in range(len(cuts) - 1):
            mid = (cuts[i] + cuts[i + 1]) / 2
            if any(lo < mid < hi for lo, hi in GAP): continue
            ln = cuts[i + 1] - cuts[i]
            if ln < 0.25: continue
            obs.append((f"hecke_{bid}", (cuts[i], hy - 0.175, cuts[i + 1], hy + 0.175), "zaun"))

def box(name, cx, cy, w, d, kind="post"):
    obs.append((name, (cx - w / 2, cy - d / 2, cx + w / 2, cy + d / 2), kind))

for cx, ln in [(-51.5, 9), (-42.5, 9), (-35, 6), (-23.25, 9.5), (-13.75, 9.5),
               (7.3, 8.2), (15.5, 8.2), (23.7, 8.2), (31.9, 8.2), (44, 8), (52, 8)]:
    box(f"gartenhecke@{cx}", cx, -19.6, ln, 0.35, "zaun")
box("torweg_hecke_w", -3.2, -21, 0.35, 12, "zaun"); box("torweg_hecke_o", 3.2, -21, 0.35, 12, "zaun")
for i, (sx, sy) in enumerate([(-25.5, -15.9), (-10.5, -15.9), (10.5, -15.9), (25.5, -15.9)]):  # 586: Hofgassen-Schuppen entfallen
    box(f"schuppen{i}", sx, sy, 2.4, 1.8, "geb")
LAMPS = [(-27.5, -28.85),  # 586: aus Ecke x=-30 auf Gehweg (-15, -29.05), (15, -29.05), (30, -29.05), (-22, -34.75), (22, -34.75),
         (45, -29.05), (-45, -29.05), (37, -34.75), (-37, -34.75), (-52, -29.05), (-8, -29.05),
         (8, -29.05), (52, -29.05), (-52, -34.75), (-38, -34.75), (8, -34.75), (52, -34.75),
         (-44, -19.05), (-52, -19.05), (36, -19.05), (52, -19.05), (-20, -55.8), (18, -55.8),  # 586: suedlicher Verge
         (42.3, -41.7), (-41.2, -27.2), (45.5, -52)]
for i, (lx, ly) in enumerate(LAMPS): box(f"laterne{i}", lx, ly, 0.35, 0.35)
box("bank_w", -9, -28.75, 1.9, 0.6); box("bank_o", 11, -28.75, 1.9, 0.6)
box("hydrant", 6.5, -28.85, 0.5, 0.5); box("hydrant2", -48, -19.05, 0.5, 0.5)
box("stromkasten", -24, -28.85, 0.55, 0.45); box("stromkasten_tank", 14.1, -24.3, 1.3, 1.1)  # 586
box("kegel1", -4.2, -13.6, 0.5, 0.5); box("kegel2", 3.9, -13.9, 0.5, 0.5); box("kegel3", -14.2, -8.6, 0.5, 0.5)
box("schranke", -14.6, -10.5, 0.5, 2.2)
for i, (bx, by) in enumerate([(-34, -28.75), (34, -35.15)]):
    box(f"bus{i}_w", bx - 1.3, by, 0.3, 0.3); box(f"bus{i}_o", bx + 1.3, by, 0.3, 0.3)
    box(f"bus{i}_dach", bx, by, 3.2, 1.2, "post")
for i, bx in enumerate([-36, 44]):
    box(f"schutz{i}_w", bx - 1.3, -19.05, 0.3, 0.3); box(f"schutz{i}_o", bx + 1.3, -19.05, 0.3, 0.3)
for nm, (nx, ny) in {"schild_ost": (41.5, -28.65), "schild_ueff": (-41.5, -28.65),
                     "schild_rehhagen": (2.7, -28.9), "schild_alfh": (52.8, -35.15),
                     "schild_bram": (58, -28.75)}.items():
    box(nm, nx, ny, 0.3, 0.3)
for i, (px, py) in enumerate([(13.2, -27.9), (26.8, -27.9)]):  # 586
    box(f"tankmauer{i}", px, py, 0.45, 1.4, "geb")
box("preis_posten", 14.8, -29.2, 0.3, 0.3)
box("pumpe_w_koerper", 18, -29.05, 0.93, 0.62, "geb"); box("pumpe_o_koerper", 22, -29.05, 0.93, 0.62, "geb")  # 586
box("pumpe_w_koll", 18, -29.05, 1.1, 0.62, "geb"); box("pumpe_o_koll", 22, -29.05, 1.1, 0.62, "geb")  # 586
box("saeule_w", 14.52, -28.37, 0.34, 0.36, "post"); box("saeule_o", 25.48, -28.37, 0.34, 0.36, "post")  # 586 (Pumpenursprung -29,05)
box("tank_auto", 27.5, -44.3, 4.85, 1.95, "auto")  # 586: Hofgasse
for i, (cx, cy) in enumerate([(-40, -17.3), (33, -17.15), (39.6, -17.15), (-30, -53.85), (8, -53.85),
                              (-44, -44.3), (16, -44.3), (-52, -16.2), (46.1, -17.15)]):
    box(f"park\\_auto{i}", cx, cy, 4.85, 2.0, "auto")
# Baeume rohe Tabellen (im Spiel 349-Relocate aktiv!)
TREES = [(-33, -30.5), (33, -30.5), (-3.2, -28.4), (27.5, -29), (-44, -30.5), (44, -30.5),
         (-52, -34.9), (52, -34.9), (-54, -28.3), (-18, -28.3), (13.5, -28.3), (37.5, -28.3),
         (-54, -36), (54, -45), (-54, -45), (48, -20.3), (-40, -35.95), (24, -35.95),
         (58, -35.95), (58, -24.5), (-20, -20.8), (20, -20.8)]
for i, (tx, ty) in enumerate(TREES): box(f"baum_roh{i}", tx, ty, 0.6, 0.6, "baum")

def overlap(a, b):
    ox = min(a[2], b[1]) - max(a[0], b[0]); oy = min(a[3], b[3]) - max(a[1], b[2])
    return (ox, oy) if ox > 0.005 and oy > 0.005 else None

hits = []
for name, bb, kind in obs:
    for rn, x0, x1, y0, y1 in ROADS + [RAIL]:
        ov = overlap(bb, (x0, x1, y0, y1))
        if ov:
            hits.append((name, kind, rn, round(ov[0], 2), round(ov[1], 2), bb))
kern = [h for h in hits if h[2] != "gleisbett" and h[0] != "baum_roh" and not h[0].startswith("baum")]
print(f"Gebaeude in Tabelle: {len(buildings)}, OSM-Segmente: {len(segs)}, Hindernisse: {len(obs)}")
print("== Treffer Fahrbahn (ohne Bäume/Gleis) ==")
for h in sorted(kern):
    print(f"  {h[0]:28s} [{h[1]}] auf {h[2]:16s} Ueberstand {h[3]} x {h[4]} m  AABB={tuple(round(v,2) for v in h[5])}")
print("== Treffer Gleisbett ==")
for h in hits:
    if h[2] == "gleisbett": print(f"  {h[0]:28s} [{h[1]}] {h[3]} x {h[4]}")
print("== Baum-Rohtabellen auf Fahrbahn (349-Relocate verlegt im Spiel) ==")
n = 0
for h in hits:
    if h[1] == "baum": print(f"  {h[0]:28s} auf {h[2]} {h[3]} x {h[4]}"); n += 1
print(f"  ({n} rohe Baumstellen)")
print("== OSM-Segmente im Kern/Bahnhof gegen Gebaeude (nur Kern-Typen 0-6 + Bahnhofs-Ensemble) ==")
n = 0
for bid, typ, x, y, w, d in buildings:
    if typ == 7: continue
    yaw = yaw_of.get(bid, 0.0)
    bb = aabb(x, y, w / 2, d / 2, yaw)
    corners = [(bb[0], bb[1]), (bb[0], bb[3]), (bb[2], bb[1]), (bb[2], bb[3]), (x, y)]
    for sg in segs:
        mx, my = (sg[0] + sg[2]) / 2, (sg[1] + sg[3]) / 2
        if abs(mx - x) > 90 or abs(my - y) > 90: continue
        if any(in_seg(px, py, sg) for px, py in corners):
            print(f"  geb_{bid} Seg {tuple(round(v,1) for v in sg)}"); n += 1
print(f"  ({n} Treffer)")
print("STRASSEN586 FERTIG")
