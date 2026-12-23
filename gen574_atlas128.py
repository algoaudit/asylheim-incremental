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
# 574b-v3: Atlas-Groesse per argv[8]/argv[9] (Default alt 128x256); v3-Stand
# ist 256x256 mit globaler Luminanz-Rampe (s. Palette unten).
AW = int(sys.argv[8]) if len(sys.argv) > 8 else 128
AH = int(sys.argv[9]) if len(sys.argv) > 9 else 256
HH = AH // 2

texdir = pathlib.Path(sys.argv[1])
figd = json.loads(pathlib.Path(sys.argv[4]).read_text(encoding="utf-8"))
t0 = time.time()
bw, bh, brows = read_tga(texdir / sys.argv[2])
hw, hh, hrows = read_tga(texdir / sys.argv[3])
all_px = box_blender(bw, bh, brows, AW, HH) + box_blender(hw, hh, hrows, AW, HH)
W = AW

# Klassen je Texel aus Dreiecks-Abdeckung
votes = [Counter() for _ in range(AW * AH)]
for mesh in figd["lod0"] + figd["lod1"]:  # 565
    mats = mesh["mat_of_vert"]
    head_slots = {i for i, n in enumerate(mats) if "head" in str(n).lower() or "opacity" in str(n).lower()}
    slots = mesh["slot_of_vert"]
    pts = []
    for (u, vv), slot, bone in zip(mesh["uvs"], slots, mesh["bones"]):
        v_atlas = vv * 0.5 + (0.5 if slot in head_slots else 0.0)
        pts.append((u * (AW - 1), v_atlas * (AH - 1), CLASS.get(bone, "skin")))
    for a, b, c in mesh["tris"]:
        (x0, y0, k0), (x1, y1, k1), (x2, y2, k2) = pts[a], pts[b], pts[c]
        den = (y1 - y2) * (x0 - x2) + (x2 - x1) * (y0 - y2)
        if abs(den) < 1e-9:
            continue
        xa, xb = int(min(x0, x1, x2)), int(max(x0, x1, x2))
        ya, yb = int(min(y0, y1, y2)), int(max(y0, y1, y2))
        for yy in range(max(0, ya), min(AH - 1, yb) + 1):
            for xx in range(max(0, xa), min(AW - 1, xb) + 1):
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
        vpts[half].append((u * (AW - 1), va * (AH - 1), CLASS.get(bone, "skin")))
tex_class = []
for ti in range(AW * AH):
    yy, xx = divmod(ti, AW)
    half = 1 if yy >= HH else 0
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

# 574b-v3 Farb-Override (Koerper-Haelfte): Die Knochen-Stimmen luegen an
# UV-Ueberlappungen der Quell-TGA (Hals-/Hand-Inseln ueber Torso-Texeln,
# nackte Unterarme unter Hemd-Knochen). Gemessen A: clav/chest-Texel zu
# 100 % blau, werden aber als Haut gestimmt -> Uniform-Texel landen auf
# Haut-Eintraege (beige Flecken an Schulter/Aermel); Unterarme 40 % haut-
# farben, als Hemd gestimmt -> Hautfarben-Eintraege in der Hemd-Palette.
# Wahrheit ist die Quellfarbe: hautfarben -> skin, blau -> shirt/pants.
_ov_means = {}
for _nm in ("shirt", "pants"):
    _cpx = [all_px[i] for i in range(AW * AH) if tex_class[i] == _nm and votes[i] and (i // AW) < HH]
    if _cpx:
        _ov_means[_nm] = tuple(sum(p[ch] for p in _cpx) / len(_cpx) for ch in range(3))
def _is_tan(c):
    r, g, bb = c
    return r > 95 and r > g + 12 and g > bb + 4 and bb < 170 and (r - bb) > 25
_ov_n = 0
for i in range(AW * HH):
    if not votes[i]:
        continue
    r, g, bb = all_px[i]
    if _is_tan(all_px[i]) and tex_class[i] != "skin":
        tex_class[i] = "skin"; _ov_n += 1
    elif tex_class[i] == "skin" and bb > r + 15 and len(_ov_means) == 2:
        ds = sum((all_px[i][ch] - _ov_means["shirt"][ch]) ** 2 for ch in range(3))
        dp = sum((all_px[i][ch] - _ov_means["pants"][ch]) ** 2 for ch in range(3))
        tex_class[i] = "shirt" if ds <= dp else "pants"; _ov_n += 1
print("Farb-Override Texel:", _ov_n, round(time.time() - t0, 1), "s")

idx = [-1] * (AW * AH)
# 574b-v3: GLOBALE Luminanz-Rampe aus REINEN Klassen-Eintr��gen. Grund
# (gemessen + Code-Kommentar 550b): GS TEX1 LINEAR mittelt Index-Werte
# numerisch - segmentierte Nummern-Bloecke erzeugen an Inselgrenzen
# Konfetti-Farben (schwarze/braune Flecken). Reine Eintr��ge je Klasse
# (Median-Cut je Klasse wie v2) + globale Luminanz-Sortierung danach:
# Bilinear-Nachbarn sind immer luminanz-��hnlich (plausible Farben),
# und die Entry-Klasse bleibt exakt (strikte CLUT-Umfaerbung ohne
# Haut-Flecken auf der Uniform - beides wie Basis-557c/565).
_seg_entries = []  # (farbe, klasse)
_seg_spal = {}
for _nm, _budget in SEGMENTS:
    _seg_px = [all_px[i] for i in range(AW * AH) if tex_class[i] == _nm and votes[i]]
    _sp = median_cut(list(_seg_px), _budget)
    _seg_spal[_nm] = _sp
    for _p in _sp:
        _seg_entries.append((tuple(_p), _nm))
# 574b-v3b: KLASSEN-BLOECKE statt globaler Rampe. Gemessen an K11
# (Polizist 4x-Crop): globale Luminanz-Rampe mischt die Klassen im
# Index-Raum - GS-Mipmap/Bilinear mittelt INDICES, der Mittelwert einer
# Hemd-Insel landet auf Haut-Eintraege gleicher Luminanz (beige/h braune
# Sprenkel auf Uniform UND Gesicht, abhaengig von der Distanz/Mipstufe).
# Mit reinen Klassen-Paletten (Farb-Override) bleiben Index-Mittelwerte
# innerhalb des contiguous Klassenblocks plausibel; Inselraender faengt
# das 2px-Padding ab. Innerhalb des Blocks Luminanz-Sortierung lassen.
_order = []
_off = 0
for _nm, _budget in SEGMENTS:
    _seg_idx = list(range(_off, _off + _budget))
    _seg_idx.sort(key=lambda i: 0.299 * _seg_entries[i][0][0] + 0.587 * _seg_entries[i][0][1] + 0.114 * _seg_entries[i][0][2])
    _order += _seg_idx
    _off += _budget
pal = [list(_seg_entries[i][0]) for i in _order]
entry_class = [_seg_entries[i][1] for i in _order]
assert len(pal) == 256
# Texel -> naechster Eintrag NUR in der eigenen Klasse (Reinheit), dann
# auf die globale Rampen-Nummer umrechnen.
_new_of_old = [0] * 256
for _newi, _oldi in enumerate(_order):
    _new_of_old[_oldi] = _newi
_cls_off = {}
_acc = 0
for _nm, _budget in SEGMENTS:
    _cls_off[_nm] = _acc
    _acc += _budget
cache = {}
for i in range(AW * AH):
    if not votes[i]:
        continue
    key = (tex_class[i], all_px[i])
    v = cache.get(key)
    if v is None:
        r, g, bb = all_px[i]
        spal = _seg_spal[tex_class[i]]
        best, bd = 0, 1 << 30
        for j, q in enumerate(spal):
            dd = (r - q[0]) ** 2 + (g - q[1]) ** 2 + (bb - q[2]) ** 2
            if dd < bd:
                bd = dd; best = j
        v = _new_of_old[_cls_off[tex_class[i]] + best]
        cache[key] = v
    idx[i] = v
class_mean = {}
for name, _b in SEGMENTS:
    cpx = [all_px[i] for i in range(AW * AH) if tex_class[i] == name and votes[i]]
    if cpx:
        class_mean[name] = [round(sum(p[ch] for p in cpx) / len(cpx), 1) for ch in range(3)]
    print(name, "Texel", len(cpx), "Mittel", class_mean.get(name))
segments = {"entry_class": entry_class, "class_mean": class_mean, "w": AW, "h": AH}

# 574b-v3 Insel-Padding: Seeds = FG-Texel ohne fremdklassige FG-Nachbarn
# (Insel um 1 Texel geschrumpft). Alle uebrigen Texel per Label-Dilatation
# (gleiche Haelfte) mit klassenreinen Eintraegen fuellen. GS TEX1 LINEAR
# mittelt Index-Werte numerisch: an der Inselgrenze bleibt die Mischung
# dann Insel<->Ring derselben Klasse; die Klassen-Mischzone faellt in den
# ungenutzten Puffer (keine beigen Fremd-Flecken auf Uniform/Hose mehr).
_seed = [False] * (AW * AH)
for yy in range(AH):
    for xx in range(AW):
        i = yy * W + xx
        if not votes[i]:
            continue
        ok = True
        for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            nx2, ny2 = xx + dx, yy + dy
            if 0 <= nx2 < AW and 0 <= ny2 < AH and (ny2 // HH) == (yy // HH):
                j = ny2 * W + nx2
                if votes[j] and tex_class[j] != tex_class[i]:
                    ok = False
                    break
        _seed[i] = ok
# 574b-v3b: weitere Schrumpf-Runden (Seed nur, wenn alle FG-Nachbarn Seeds
# sind) -> >=4 px Abstand zur fremdklassigen Insel. K12-Crop: 2 px reichten
# nicht - dunkle Saum-Flecken an Aermel/Schulter (Mip-Footprint frisst ueber
# den Puffer in die Nachbar-Insel Hose/Schuh). Dilatierte Texel sind immer
# noch klassenrein (gleiche Block-Farben), nur minimal verschmiert.
for _sr in range(3):
    _seed1 = _seed[:]
    for yy in range(AH):
        for xx in range(AW):
            i = yy * W + xx
            if not _seed1[i]:
                continue
            for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                nx2, ny2 = xx + dx, yy + dy
                if 0 <= nx2 < AW and 0 <= ny2 < AH and (ny2 // HH) == (yy // HH):
                    j = ny2 * W + nx2
                    if votes[j] and not _seed1[j]:
                        _seed[i] = False
                        break
_label = [tex_class[i] if _seed[i] else None for i in range(AW * AH)]
for _ in range(400):
    changed = 0
    nxt = _label[:]
    for yy in range(AH):
        for xx in range(AW):
            i = yy * W + xx
            if _label[i] is not None:
                continue
            for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                nx2, ny2 = xx + dx, yy + dy
                if 0 <= nx2 < AW and 0 <= ny2 < AH and (ny2 // HH) == (yy // HH) and _label[ny2 * W + nx2] is not None:
                    nxt[i] = _label[ny2 * W + nx2]
                    changed += 1
                    break
    _label = nxt
    if not changed:
        break
_idx2 = [idx[i] if _seed[i] else -1 for i in range(AW * AH)]
for _ in range(400):
    changed = 0
    nxt = _idx2[:]
    for yy in range(AH):
        for xx in range(AW):
            i = yy * W + xx
            if _idx2[i] >= 0:
                continue
            for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                nx2, ny2 = xx + dx, yy + dy
                if 0 <= nx2 < AW and 0 <= ny2 < AH and (ny2 // HH) == (yy // HH):
                    j = ny2 * W + nx2
                    if _idx2[j] >= 0 and _label[j] == _label[i]:
                        nxt[i] = _idx2[j]
                        changed += 1
                        break
    _idx2 = nxt
    if not changed:
        break
idx = _idx2
idx = [0 if v < 0 else v for v in idx]
print("Bleed fertig", round(time.time() - t0, 1), "s")

out = pathlib.Path(sys.argv[5])
out.write_text(json.dumps({"pal": pal, "idx_blender_rows": idx, "w": AW, "h": AH,
                           "entry_class": entry_class, "class_mean": class_mean}), encoding="utf-8")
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
for r in range(AH - 1, -1, -1):
    for c in range(AW):
        rgb += bytes(pal[idx[r * AW + c]])
write_png(pathlib.Path(sys.argv[6]), AW, AH, bytes(rgb))
print("PNG", sys.argv[6])
