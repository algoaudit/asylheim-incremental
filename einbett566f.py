# -*- coding: utf-8 -*-
"""566f: Meshes 115-117 (C_HD=Fernkoerper aus C_mid flach, C Nah, C_mid) an den
V68-Header (111-114 vorhanden) anhaengen + Seitentabellen auf 7 Slots erweitern.
CRLF bytegenau. Aufruf: python -X utf8 einbett566f.py (JSONs in %TEMP%\\566f-haeuser\\genout)"""
import json, math, os, re

WT = r"G:\Arnold\VS-Code\Asylheim-PS2\worktrees\566f"
JSONDIR = r"C:\Users\arnje\AppData\Local\Temp\asylheim-patches\566f-haeuser\genout"
PFAD = os.path.join(WT, "play469_meshes_embedded.h")

raw = open(PFAD, "rb").read()
txt = raw.decode("utf-8", "surrogateescape")
assert "MESH_HOUSE566_C" not in txt and "MESH_COUNT = 115" in txt, "Basis unerwartet"
assert "MESH_HOUSE566_A = 111" in txt

def segment(name):
    i = txt.index(name); j = txt.index("};", i); return i, j

vi, vj = segment("static const Ps2MeshVert g_ps2MeshVerts[]")
n_verts_alt = len(re.findall(r"\{-?\d+,\s*-?\d+,\s*-?\d+\}", txt[vi:vj]))
ti, tj = segment("static const Ps2MeshTri g_ps2MeshTris[]")
n_tris_alt = len(re.findall(r"\{-?\d+,\s*-?\d+,\s*-?\d+,\s*-?\d+,\s*-?\d+,\s*-?\d+,\s*-?\d+,\s*-?\d+,\s*-?\d+\}", txt[ti:tj]))
di, dj = segment("static const Ps2MeshDef g_ps2Meshes[MESH_COUNT]")
defs_alt = re.findall(r"\{(\d+),\s*(\d+),\s*(\d+),\s*(\d+),", txt[di:dj])
assert len(defs_alt) == 115, len(defs_alt)
print("alt: verts=%d tris=%d defs=%d" % (n_verts_alt, n_tris_alt, len(defs_alt)))

# Seitentabellen (566v5) parsen: TriOff[4], Tex[], Uv[]
oi = txt.index("static const int g_house566TriOff[4]")
oj = txt.index("};", oi)
tri_off_alt = [int(x) for x in re.findall(r"-?\d+", txt[oi:oj].split("=", 1)[1])]
xi = txt.index("static const unsigned char g_house566Tex[")
xj = txt.index("};", xi)
tex_alt = [int(x) for x in re.findall(r"\d+", txt[xi:xj].split("{", 1)[1])]
ui = txt.index("static const short g_house566Uv[")
uj = txt.index("};", ui)
uv_alt = [int(x) for x in re.findall(r"-?\d+", txt[ui:uj].split("{", 1)[1])]
assert len(tri_off_alt) == 4 and len(tex_alt) == len(uv_alt) // 6, (len(tri_off_alt), len(tex_alt), len(uv_alt))
print("tabs alt: off=%s tex=%d uv=%d" % (tri_off_alt, len(tex_alt), len(uv_alt)))

neu = []
c_mid = json.load(open(os.path.join(JSONDIR, "HOUSE566_C_mid.json"), encoding="utf-8"))
c_nah = json.load(open(os.path.join(JSONDIR, "HOUSE566_C.json"), encoding="utf-8"))
neu.append(("MESH_HOUSE_C_HD", c_mid, True))    # 115: Fernkoerper = Mittelgeometrie flach
neu.append(("MESH_HOUSE566_C", c_nah, False))   # 116: Nah texturiert
neu.append(("MESH_HOUSE566_C_MID", c_mid, False))  # 117: Mittel flach

v_lines, t_lines, d_lines = [], [], []
tex_all = list(tex_alt); uv_all = list(uv_alt); tri_off = list(tri_off_alt)
v_off, t_off = n_verts_alt, n_tris_alt
for name, mesh, fern in neu:
    verts, tris = mesh["verts"], mesh["tris"]
    assert all(-32768 <= c <= 32767 for v in verts for c in v), name
    tri_off.append(len(tex_all))
    for v in verts:
        v_lines.append("    {%d, %d, %d}," % (v[0], v[1], v[2]))
    for t in tris:
        assert len(t) == 16, (name, len(t))
        t_lines.append("    {%d, %d, %d, %d, %d, %d, %d, %d, %d}," % (
            t[0] + v_off, t[1] + v_off, t[2] + v_off, t[3], t[4], t[5], t[6], t[7], t[8]))
        if fern:
            tex_all.append(255); uv_all.extend([0] * 6)
        else:
            tex_all.append(t[9]); uv_all.extend(t[10:16])
    rad = max(math.hypot(v[0], v[1]) for v in verts) / 1000.0
    zs = [v[2] for v in verts]
    halfz = (max(zs) - min(zs)) / 2000.0
    d_lines.append("    {%d, %d, %d, %d, %.4ff, %.4ff}," % (v_off, len(verts), t_off, len(tris), rad, halfz))
    print(name, "vOff=%d v=%d tOff=%d t=%d r=%.3f hz=%.3f" % (v_off, len(verts), t_off, len(tris), rad, halfz))
    v_off += len(verts); t_off += len(tris)

def sep_von(segtext):
    return "\r\n" if "\r\n" in segtext else "\n"

def haenge_an(txt, array_start_muster, neue_zeilen):
    i = txt.index(array_start_muster); j = txt.index("},};", i)
    sep = sep_von(txt[i:j]); block = sep.join(neue_zeilen)
    return txt[:j] + "}," + sep + block + txt[j + 2:]

def haenge_an_defs(txt, neue_zeilen):
    # V68-Header: letzter Def endet mit "},};" auf gleicher Zeile (wie Verts/Tris)
    return haenge_an(txt, "static const Ps2MeshDef g_ps2Meshes[MESH_COUNT]", neue_zeilen)

txt = haenge_an(txt, "static const Ps2MeshVert g_ps2MeshVerts[]", v_lines)
txt = haenge_an(txt, "static const Ps2MeshTri g_ps2MeshTris[]", t_lines)
txt = haenge_an_defs(txt, d_lines)

alt_enum = "    MESH_COUNT = 115"
assert txt.count(alt_enum) == 1
ei = txt.index(alt_enum)
sepE = "\r\n" if "\r\n" in txt[max(0, ei-2000):ei] else "\n"
neu_enum = sepE.join([
    "MESH_HOUSE_C_HD = 115, // 566f Typ C Fernkoerper (= C-Mittel flach, gen_haeuser566.py)",
    "MESH_HOUSE566_C = 116,",
    "MESH_HOUSE566_C_MID = 117,",
    "    MESH_COUNT = 118"])
txt = txt.replace(alt_enum, neu_enum, 1)

i = txt.index("g_ps2MeshVertOff539[MESH_COUNT]"); j = txt.index("};", i)
sep539 = sep_von(txt[i:j]); praefix = txt[:j].rstrip()
assert praefix.endswith(","), praefix[-40:]
txt = praefix + sep539 + "    0, 0, 0," + sep539 + txt[j:]

i = txt.index("g_ps2MeshVertFactors539[]"); j = txt.index("};", i)
sepF = sep_von(txt[i:j])
n_neu_verts = sum(len(m["verts"]) for _, m, _ in neu)
chunk = []; rest = n_neu_verts
while rest > 0:
    n = min(rest, 16); chunk.append("    " + ", ".join(["128"] * n) + ","); rest -= n
txt = txt[:j] + sepF.join(chunk) + sepF + txt[j:]

# Seitentabellen: alten Block (Kommentar..Uv-}}) durch 7-Slot-Fassung ersetzen
sep = "\r\n" if "\r\n" in txt else "\n"
def wrap(vals, per=24):
    out = []
    for k in range(0, len(vals), per):
        out.append("    " + ", ".join(str(x) for x in vals[k:k+per]) + ",")
    return sep.join(out)
bc = txt.index("/* 566v5:")
be = txt.index("};", txt.index("static const short g_house566Uv[")) + 2
tab = []
tab.append("/* 566 566f: Material je Dreieck (255 = flach, sonst TEX_* wie Kit:"
           " 1 Putz, 4 Dach, 5 Ziegel, 10 Schild/Glas) + UV je Ecke x256. Slots 0..6 = Meshes 111..117"
           " (Slot 4 = 115 C_HD Fernkoerper, alle 255). */")
tab.append("static const int g_house566TriOff[7] = {%s};" % ", ".join(str(x) for x in tri_off))
tab.append("static const unsigned char g_house566Tex[%d] = {" % len(tex_all))
tab.append(wrap(tex_all))
tab.append("};")
tab.append("static const short g_house566Uv[%d] = {" % len(uv_all))
tab.append(wrap(uv_all))
tab.append("};")
txt = txt[:bc] + sep.join(tab) + txt[be:]

di2, dj2 = segment("static const Ps2MeshDef g_ps2Meshes[MESH_COUNT]")
defs_neu = re.findall(r"\{(\d+),\s*(\d+),\s*(\d+),\s*(\d+),", txt[di2:dj2])
assert len(defs_neu) == 118, len(defs_neu)
back = txt.encode("utf-8", "surrogateescape")
open(PFAD, "wb").write(back)
print("OK eingebettet 566f: verts +%d (gesamt %d), tris +%d (gesamt %d), tex %d, uv %d, bytes %d->%d" % (
    n_neu_verts, v_off, t_off - n_tris_alt, t_off, len(tex_all), len(uv_all), len(raw), len(back)))
