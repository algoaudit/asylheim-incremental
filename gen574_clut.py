# 557c Uniform-CLUTs fuer Male_Adult_08 (A): je Paletten-Eintrag Stimmen aus der
# UV-Abdeckung aller LOD1-Dreiecke im Atlas (128x256): Texel im Dreieck stimmen
# fuer die Klasse des naechsten Vertex (Knochen -> Hemd/Hose/Haut/Schuh).
# Eintraege mit Klassen-Mehrheit werden per Klassenmittel-Faktor auf Marineblau
# (Wache) bzw. Anthrazit (Security) umgefärbt (multiplikativ, Schattierung bleibt).
# Aufruf: python -I make_clut557c.py <fig_nohair.json> <atlas.json> <guard.json> <sec.json> <guard.png> <sec.png>
import json, pathlib, struct, zlib, sys
from collections import Counter, defaultdict

figp, atlp, outg, outs = sys.argv[1], sys.argv[2], sys.argv[3], sys.argv[4]
pngg, pngs = sys.argv[5], sys.argv[6]
d = json.loads(pathlib.Path(figp).read_text(encoding="utf-8"))
atlas = json.loads(pathlib.Path(atlp).read_text(encoding="utf-8"))
pal = [tuple(p) for p in atlas["pal"]]
idx = atlas["idx_blender_rows"]  # 128 breit, 256 hoch, Zeile 0 = unten (Koerper)
W = 128

CLASS = {0: "pants", 1: "shirt", 2: "shirt", 3: "skin", 4: "skin",
         5: "shirt", 6: "shirt", 7: "shirt", 8: "skin",
         9: "shirt", 10: "shirt", 11: "shirt", 12: "skin",
         13: "pants", 14: "pants", 15: "shoe", 16: "shoe",
         17: "pants", 18: "pants", 19: "shoe", 20: "shoe"}

votes = defaultdict(Counter)
for mesh in d["lod1"]:
    mats = mesh["mat_of_vert"]
    head_slots = {i for i, n in enumerate(mats) if "head" in str(n).lower() or "opacity" in str(n).lower()}
    slots = mesh["slot_of_vert"]
    # Atlas-Koordinaten je Vertex (x=Spalte 0..127, y=Blender-Zeile 0..255)
    pts = []
    for (u, vv), slot, bone in zip(mesh["uvs"], slots, mesh["bones"]):
        v_atlas = vv * 0.5 + (0.5 if slot in head_slots else 0.0)
        pts.append((u * 127.0, v_atlas * 255.0, CLASS.get(bone, "skin")))
    for a, b, c in mesh["tris"]:
        (x0, y0, k0), (x1, y1, k1), (x2, y2, k2) = pts[a], pts[b], pts[c]
        den = (y1 - y2) * (x0 - x2) + (x2 - x1) * (y0 - y2)
        if abs(den) < 1e-9:
            continue
        xa, xb = int(min(x0, x1, x2)), int(max(x0, x1, x2))
        ya, yb = int(min(y0, y1, y2)), int(max(y0, y1, y2))
        for yy in range(max(0, ya), min(255, yb) + 1):
            for xx in range(max(0, xa), min(127, xb) + 1):
                w0 = ((y1 - y2) * (xx - x2) + (x2 - x1) * (yy - y2)) / den
                w1 = ((y2 - y0) * (xx - x2) + (x0 - x2) * (yy - y2)) / den
                w2 = 1.0 - w0 - w1
                if w0 < -0.01 or w1 < -0.01 or w2 < -0.01:
                    continue
                k = k0 if (w0 >= w1 and w0 >= w2) else (k1 if w1 >= w2 else k2)
                votes[idx[yy * W + xx]][k] += 1

# 574b-v2: Klassen STRENGT nach Atlas-Segment (gen574_atlas128 baut die
# Palette segmentiert: pants 0-55, shoe 56-71, shirt 72-143, skin 144-255;
# jeder Texel traegt einen Eintrag seines Segments). Die fruehere Stimm-
# Mehrheits-Klasse liess gemischte Eintraege original hell -> helle Flecken
# auf dunkler Uniform. Segment-Umfaerbung ist exakt (Atlas-Design selbst).
SEG_RANGES = (("pants", 0, 56), ("shoe", 56, 16), ("shirt", 72, 72), ("skin", 144, 112))
cls_of = {}
for _nm, _st, _cnt in SEG_RANGES:
    for _pi in range(_st, _st + _cnt):
        cls_of[_pi] = _nm
print("Segment-Klassen:", Counter(cls_of.values()), "von", len(pal))
wmean = {}
for cl in ("shirt", "pants", "skin", "shoe"):
    ents = [pal[pi] for pi, k in cls_of.items() if k == cl]
    if ents:
        wmean[cl] = tuple(sum(p[ch] for p in ents) / len(ents) for ch in range(3))
        print(cl, "Segmentmittel", [round(x, 1) for x in wmean[cl]], "Eintraege", len(ents))

def recolor(targets, floors=None):
    # floors: {klasse: anteil} - Ergebnis je Kanal mindestens anteil*ziel, damit
    # quellen-schwarze Eintraege (Jackenpaneele) nicht als schwarze Flecken enden.
    k = {}
    for cl, tgt in targets.items():
        k[cl] = tuple(min(2.5, max(0.15, tgt[ch] / max(wmean[cl][ch], 1.0))) for ch in range(3))
        print(cl, "Ziel", tgt, "Faktor", [round(x, 3) for x in k[cl]])
    out = []
    for pi, p in enumerate(pal):
        cl = cls_of.get(pi)
        if cl in k:
            vals = [p[ch] * k[cl][ch] for ch in range(3)]
            if floors and cl in floors:
                vals = [max(vals[ch], floors[cl] * targets[cl][ch]) for ch in range(3)]
            out.append([min(255, max(0, int(round(v)))) for v in vals])
        else:
            out.append(list(p))
    return out

MODE574 = sys.argv[7] if len(sys.argv) > 7 else "A"  # 574b: A=Wache/Security (A-Atlas), B=Beamter/Arbeiter (B-Atlas)
if MODE574 == "B":
    guard = recolor({"shirt": (36, 42, 60), "pants": (26, 28, 36)}, {"shirt": 0.6, "pants": 0.55})  # Beamter: dunkler Anzug
    sec = recolor({"shirt": (214, 104, 12), "pants": (52, 44, 36)}, {"shirt": 0.35, "pants": 0.4})  # Arbeiter: Warnorange
else:
    guard = recolor({"shirt": (54, 76, 132), "pants": (28, 36, 64)}, {"shirt": 0.52, "pants": 0.55})
    sec = recolor({"shirt": (56, 58, 64), "pants": (36, 38, 44)}, {"shirt": 0.5, "pants": 0.5})
pathlib.Path(outg).write_text(json.dumps({"pal": guard}), encoding="utf-8")
pathlib.Path(outs).write_text(json.dumps({"pal": sec}), encoding="utf-8")
print("OK", outg, outs)

def write_png(path, w, h, rgb):
    raw = b"".join(b"\x00" + rgb[r * w * 3:(r + 1) * w * 3] for r in range(h))
    def chunk(tag, data):
        c = tag + data
        return struct.pack(">I", len(data)) + c + struct.pack(">I", zlib.crc32(c) & 0xFFFFFFFF)
    png = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0)) + chunk(b"IDAT", zlib.compress(raw)) + chunk(b"IEND", b"")
    pathlib.Path(path).write_bytes(png)

for path, p in ((pngg, guard), (pngs, sec)):
    rgb = bytearray()
    for r in range(255, -1, -1):
        for c in range(W):
            rgb += bytes(p[idx[r * W + c]])
    write_png(path, W, 256, bytes(rgb))
    print("PNG", path)
