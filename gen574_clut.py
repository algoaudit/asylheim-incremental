# Uniform-CLUTs (574b): Umfaerbung je Paletten-Eintrag nach seiner
# Entry-Klasse aus dem Atlas (v3: globale Luminanz-Rampe 256x256,
# gen574_atlas128.py). Eintraege der Klassen shirt/pants werden per
# Klassenmittel-Faktor auf Marineblau/Anthrazit (A) bzw. Anzug/
# Warnorange (B) umgefärbt (multiplikativ, Schattierung bleibt).
# Aufruf: python -X utf8 -I gen574_clut.py <fig.json> <atlas.json> <guard.json> <sec.json> <guard.png> <sec.png> [A|B]
import json, pathlib, struct, zlib, sys
from collections import Counter, defaultdict

figp, atlp, outg, outs = sys.argv[1], sys.argv[2], sys.argv[3], sys.argv[4]
pngg, pngs = sys.argv[5], sys.argv[6]
d = json.loads(pathlib.Path(figp).read_text(encoding="utf-8"))
atlas = json.loads(pathlib.Path(atlp).read_text(encoding="utf-8"))
pal = [tuple(p) for p in atlas["pal"]]
idx = atlas["idx_blender_rows"]  # Zeile 0 = unten (Koerper)
W = int(atlas.get("w", 128))
H = int(atlas.get("h", 256))

CLASS = {0: "pants", 1: "shirt", 2: "shirt", 3: "skin", 4: "skin",
         5: "shirt", 6: "shirt", 7: "shirt", 8: "skin",
         9: "shirt", 10: "shirt", 11: "shirt", 12: "skin",
         13: "pants", 14: "pants", 15: "shoe", 16: "shoe",
         17: "pants", 18: "pants", 19: "shoe", 20: "shoe"}

# 574b-v3: Entry-Klassen aus dem Atlas (gen574_atlas128 v3: globale
# Luminanz-Rampe; entry_class = Mehrheit der Quelltexel je Eintrag,
# class_mean = Mittel der Quelltexel je Klasse). Umfaerbung je Eintrag
# nach seiner Klasse (multiplikativ, Schattierung bleibt) - gemischte
# Eintraege sind farblich koharent (Median-Cut), der Fehler bleibt klein
# und dunkle Eintraege bleiben dunkel (keine hellen Flecken).
entry_class = atlas.get("entry_class")
assert entry_class and len(entry_class) == 256, "Atlas ohne entry_class (v3-Rampe noetig)"
cls_of = {pi: entry_class[pi] for pi in range(256)}
print("Entry-Klassen:", Counter(cls_of.values()), "von", len(pal))
wmean = {}
for cl, mn in atlas.get("class_mean", {}).items():
    wmean[cl] = tuple(mn)
    print(cl, "Klassenmittel", [round(x, 1) for x in wmean[cl]], "Eintraege", sum(1 for k in cls_of.values() if k == cl))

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
    guard = recolor({"shirt": (36, 42, 61), "pants": (27, 29, 37)}, {"shirt": 0.52, "pants": 0.55})  # Beamter: dunkler Anzug (Phase-2-bewaehrt)
    sec = recolor({"shirt": (191, 104, 12), "pants": (53, 44, 36)}, {"shirt": 0.5, "pants": 0.5})  # Arbeiter: Warnorange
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
    for r in range(H - 1, -1, -1):
        for c in range(W):
            rgb += bytes(p[idx[r * W + c]])
    write_png(path, W, H, bytes(rgb))
    print("PNG", path)
