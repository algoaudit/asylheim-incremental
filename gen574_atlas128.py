# Atlas 557d: segmentierte Palette je Koerperteil (Hose/Schuh/Hemd/Haut).
# Innerhalb eines Segments luminanz-sortiert -> Index-Bilinear bleibt in der
# Klasse (auch nach spaeterer CLUT-Umfaerbung je Segment). Dazu Farb-Bleed
# (Dilation) fuer ungenutzte Texel an den Inseln.
# Aufruf: python -I build_atlas557d.py <texdir> <body.tga> <head.tga> <fig_nohair.json> <out.json> <out.png> <seg.json>
import json, pathlib, struct, sys, time, zlib
from collections import Counter, defaultdict

def read_tga(path):
    b = pathlib.Path(path).read_bytes()
    imgtype = b[2]; w = struct.unpack("<H", b[12:14])[0]; h = struct.unpack("<H", b[14:16])[0]
    bpp = b[16]; desc = b[17]; off = 18 + b[0]; step = bpp // 8
    px = []
    if imgtype == 2:
        for i in range(w * h):
            ch = b[off + i * step: off + (i + 1) * step]
            px.append((ch[2], ch[1], ch[0]))
    elif imgtype == 10:
        i = off
        while len(px) < w * h:
            hdr = b[i]; i += 1; cnt = (hdr & 0x7F) + 1
            if hdr & 0x80:
                ch = b[i:i + step]; i += step
                px += [(ch[2], ch[1], ch[0])] * cnt
            else:
                for _ in range(cnt):
                    ch = b[i:i + step]; i += step
                    px.append((ch[2], ch[1], ch[0]))
    else:
        raise SystemExit("TGA-Typ %d" % imgtype)
    rows = [px[r * w:(r + 1) * w] for r in range(h)]
    if not (desc & 0x20):
        rows.reverse()
    return w, h, rows

def box_blender(w, h, rows_top, ow, oh):
    rows = list(reversed(rows_top))
    out = []
    for oy in range(oh):
        y0 = oy * h // oh; y1 = max(y0 + 1, (oy + 1) * h // oh)
        for ox in range(ow):
            x0 = ox * w // ow; x1 = max(x0 + 1, (ox + 1) * w // ow)
            r = g = bb = n = 0
            for yy in range(y0, y1, 2):
                row = rows[yy]
                for xx in range(x0, x1, 2):
                    p = row[xx]
                    r += p[0]; g += p[1]; bb += p[2]; n += 1
            out.append((r // n, g // n, bb // n))
    return out

def median_cut(pixels, colors):
    boxes = [pixels]
    while len(boxes) < colors:
        bi = max(range(len(boxes)), key=lambda i: (len(boxes[i]),
                  max(max(c[ch] for c in boxes[i]) - min(c[ch] for c in boxes[i]) for ch in range(3))))
        box = boxes.pop(bi)
        if not box:
            boxes.append(box); break
        ch = max(range(3), key=lambda c: max(p[c] for p in box) - min(p[c] for p in box))
        box.sort(key=lambda c: c[ch])
        boxes.append(box[:len(box) // 2]); boxes.append(box[len(box) // 2:])
    pal = []
    for b in boxes:
        if b:
            pal.append(tuple(int(sum(c[ch] for c in b) / len(b) + 0.5) for ch in range(3)))
    while len(pal) < colors:
        pal.append(pal[-1] if pal else (128, 128, 128))
    return pal[:colors]

CLASS = {0: "pants", 1: "shirt", 2: "shirt", 3: "skin", 4: "skin",
         5: "shirt", 6: "shirt", 7: "shirt", 8: "skin",
         9: "shirt", 10: "shirt", 11: "shirt", 12: "skin",
         13: "pants", 14: "pants", 15: "shoe", 16: "shoe",
         17: "pants", 18: "pants", 19: "shoe", 20: "shoe"}
SEGMENTS = [("pants", 56), ("shoe", 16), ("shirt", 72), ("skin", 112)]

texdir = pathlib.Path(sys.argv[1])
figd = json.loads(pathlib.Path(sys.argv[4]).read_text(encoding="utf-8"))
t0 = time.time()
bw, bh, brows = read_tga(texdir / sys.argv[2])
hw, hh, hrows = read_tga(texdir / sys.argv[3])
all_px = box_blender(bw, bh, brows, 128, 128) + box_blender(hw, hh, hrows, 128, 128)
W = 128

# Klassen je Texel aus Dreiecks-Abdeckung
votes = [Counter() for _ in range(128 * 256)]
for mesh in figd["lod0"] + figd["lod1"]:  # 565
    mats = mesh["mat_of_vert"]
    head_slots = {i for i, n in enumerate(mats) if "head" in str(n).lower() or "opacity" in str(n).lower()}
    slots = mesh["slot_of_vert"]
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
                votes[yy * W + xx][k] += 1
# Klasse je Texel: naechster Vertex (UV-Raum, je Haelfte) statt Dreiecks-Abdeckung.
# Insel-rein: ein Texel erbt die Klasse der ihm naechsten Vertex-UV.
vpts = {0: [], 1: []}
for mesh in figd["lod0"] + figd["lod1"]:  # 565
    mats = mesh["mat_of_vert"]
    hsl = {i for i, n in enumerate(mats) if "head" in str(n).lower() or "opacity" in str(n).lower()}
    for (u, vv), slot, bone in zip(mesh["uvs"], mesh["slot_of_vert"], mesh["bones"]):
        half = 1 if slot in hsl else 0
        va = vv * 0.5 + (0.5 if half else 0.0)
        vpts[half].append((u * 127.0, va * 255.0, CLASS.get(bone, "skin")))
tex_class = []
for ti in range(128 * 256):
    yy, xx = divmod(ti, 128)
    half = 1 if yy >= 128 else 0
    if votes[ti]:
        # 574b-v2: Klasse aus der Dreiecks-Abdeckung (der Texel gehoert zur
        # Insel, die ihn bedeckt). Der fruehere Naechster-Vertex (UV-Raum)
        # faerbte Hemd-Texel an Inselgrenzen als Hose/Haut (dunkle Flecken
        # auf der Uniform, z. B. Aermel). Kopf-Haelfte bleibt Haut.
        bestk = votes[ti].most_common(1)[0][0] if half == 0 else "skin"
        tex_class.append(bestk)
        continue
    bestd, bestk = 1 << 30, "skin"
    for (vx, vy, k) in vpts[half]:
        dd = (vx - xx) ** 2 + (vy - yy) ** 2
        if dd < bestd:
            bestd, bestk = dd, k
    if half == 1:
        bestk = "skin"  # Kopf-Haelfte nie Hemd/Hose
    tex_class.append(bestk)
print("Texel-Klassen:", Counter(tex_class), round(time.time() - t0, 1), "s")

pal = []
idx = [-1] * (128 * 256)
segments = {}
start = 0
for name, budget in SEGMENTS:
    seg_px = [all_px[i] for i in range(128 * 256) if tex_class[i] == name and votes[i]]
    spal = median_cut(list(seg_px), budget)
    order = sorted(range(budget), key=lambda i: 0.299 * spal[i][0] + 0.587 * spal[i][1] + 0.114 * spal[i][2])
    remap = [0] * budget
    for newi, oldi in enumerate(order):
        remap[oldi] = newi
    spal = [spal[o] for o in order]
    cache = {}
    for i in range(128 * 256):
        if tex_class[i] != name or not votes[i]:
            continue
        key = all_px[i]
        v = cache.get(key)
        if v is None:
            r, g, bb = key
            best, bd = 0, 1 << 30
            for j, q in enumerate(spal):
                dd = (r - q[0]) ** 2 + (g - q[1]) ** 2 + (bb - q[2]) ** 2
                if dd < bd:
                    bd = dd; best = j
            cache[key] = best
            v = best
        idx[i] = start + v
    mean = [sum(p[ch] for p in spal) / len(spal) for ch in range(3)]
    segments[name] = {"start": start, "count": budget, "mean": [round(x, 1) for x in mean]}
    pal.extend([list(p) for p in spal])
    print(name, "Texel", len(seg_px), "Mittel", [round(x, 1) for x in mean])
    start += budget
assert len(pal) == 256 and start == 256

# Farb-Bleed: bg-Texel schrittweise vom Nachbarn (gleiche Haelfte, gleiche
# Voronoi-Klasse) fuellen - keine Fremdinsel-Farben in Naehten.
_seg_ranges = [(s2["start"], s2["start"] + s2["count"], n2) for n2, s2 in segments.items()]
def _segname(pi):
    for a2, b2, n2 in _seg_ranges:
        if a2 <= pi < b2:
            return n2
    return "?"
for _ in range(300):  # volle Bleed-Fuellung bis keine Luecke bleibt
    changed = 0
    nxt = idx[:]
    for yy in range(256):
        for xx in range(128):
            i = yy * W + xx
            if idx[i] >= 0:
                continue
            for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                nx2, ny2 = xx + dx, yy + dy
                if 0 <= nx2 < 128 and 0 <= ny2 < 256 and (ny2 // 128) == (yy // 128) and idx[ny2 * W + nx2] >= 0 and _segname(idx[ny2 * W + nx2]) == tex_class[i]:
                    nxt[i] = idx[ny2 * W + nx2]
                    changed += 1
                    break
    idx = nxt
    if not changed:
        break
idx = [0 if v < 0 else v for v in idx]
print("Bleed fertig", round(time.time() - t0, 1), "s")

out = pathlib.Path(sys.argv[5])
out.write_text(json.dumps({"pal": pal, "idx_blender_rows": idx}), encoding="utf-8")
pathlib.Path(sys.argv[7]).write_text(json.dumps({"segments": segments}), encoding="utf-8")
print("OK", out, segments)

def write_png(path, w, h, rgb):
    raw = b"".join(b"\x00" + rgb[r * w * 3:(r + 1) * w * 3] for r in range(h))
    def chunk(tag, data):
        c = tag + data
        return struct.pack(">I", len(data)) + c + struct.pack(">I", zlib.crc32(c) & 0xFFFFFFFF)
    png = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0)) + chunk(b"IDAT", zlib.compress(raw)) + chunk(b"IEND", b"")
    pathlib.Path(path).write_bytes(png)

rgb = bytearray()
for r in range(255, -1, -1):
    for c in range(128):
        rgb += bytes(pal[idx[r * 128 + c]])
write_png(pathlib.Path(sys.argv[6]), 128, 256, bytes(rgb))
print("PNG", sys.argv[6])
