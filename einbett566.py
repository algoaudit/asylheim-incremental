# -*- coding: utf-8 -*-
"""566 Pipeline-Stufe 3: Haus-JSONs (gen_haeuser566.py) als Mesh-IDs 111..114
ans Ende von play469_meshes_embedded.h haengen (wie einbett568).
CRLF bytegenau. Aufruf: <venv-python> -X utf8 -I einbett566.py [--jsondir <dir>]
JSON-Standard: %TEMP%\\asylheim-patches\\566-haeuser\\HOUSE566_*.json
"""
import json, math, os, re, sys

WT = os.path.dirname(os.path.abspath(__file__))
JSONDIR = r"C:\Users\arnje\AppData\Local\Temp\asylheim-patches\566-haeuser"
for a in sys.argv[1:]:
    if a.startswith("--jsondir="):
        JSONDIR = a[10:]
PFAD = os.path.join(WT, "play469_meshes_embedded.h")
raw = open(PFAD, "rb").read()
txt = raw.decode("utf-8", "surrogateescape")
assert "MESH_HOUSE566" not in txt, "schon eingebettet"

def segment(name):
    i = txt.index(name)
    j = txt.index("};", i)
    return i, j

vi, vj = segment("static const Ps2MeshVert g_ps2MeshVerts[]")
n_verts_alt = len(re.findall(r"\{-?\d+,\s*-?\d+,\s*-?\d+\}", txt[vi:vj]))
ti, tj = segment("static const Ps2MeshTri g_ps2MeshTris[]")
n_tris_alt = len(re.findall(r"\{-?\d+,\s*-?\d+,\s*-?\d+,\s*-?\d+,\s*-?\d+,\s*-?\d+,\s*-?\d+,\s*-?\d+,\s*-?\d+\}", txt[ti:tj]))
di, dj = segment("static const Ps2MeshDef g_ps2Meshes[MESH_COUNT]")
defs_alt = re.findall(r"\{(\d+),\s*(\d+),\s*(\d+),\s*(\d+),", txt[di:dj])
assert len(defs_alt) == 111, len(defs_alt)
print("alt: verts=%d tris=%d defs=%d" % (n_verts_alt, n_tris_alt, len(defs_alt)))

neu = []
for name in ("HOUSE566_A", "HOUSE566_A_mid", "HOUSE566_B", "HOUSE566_B_mid"):
    mesh = json.load(open(os.path.join(JSONDIR, name + ".json"), encoding="utf-8"))
    neu.append(("MESH_" + name.upper(), mesh))

v_lines, t_lines, d_lines = [], [], []
v_off, t_off = n_verts_alt, n_tris_alt
for name, mesh in neu:
    verts, tris = mesh["verts"], mesh["tris"]
    assert all(-32768 <= c <= 32767 for v in verts for c in v), name
    for v in verts:
        v_lines.append("    {%d, %d, %d}," % (v[0], v[1], v[2]))
    for t in tris:
        t_lines.append("    {%d, %d, %d, %d, %d, %d, %d, %d, %d}," % (
            t[0] + v_off, t[1] + v_off, t[2] + v_off, t[3], t[4], t[5], t[6], t[7], t[8]))
    rad = max(math.hypot(v[0], v[1]) for v in verts) / 1000.0
    zs = [v[2] for v in verts]
    halfz = (max(zs) - min(zs)) / 2000.0
    d_lines.append("    {%d, %d, %d, %d, %.4ff, %.4ff}," % (v_off, len(verts), t_off, len(tris), rad, halfz))
    print(name, "vOff=%d v=%d tOff=%d t=%d r=%.3f hz=%.3f" % (v_off, len(verts), t_off, len(tris), rad, halfz))
    v_off += len(verts); t_off += len(tris)

def sep_von(segtext):
    return "\r\n" if "\r\n" in segtext else "\n"

def haenge_an(txt, array_start_muster, neue_zeilen):
    i = txt.index(array_start_muster)
    j = txt.index("},};", i)
    sep = sep_von(txt[i:j])
    block = sep.join(neue_zeilen)
    return txt[:j] + "}," + sep + block + txt[j + 2:]

def haenge_an_defs(txt, neue_zeilen):
    # Defs endet auf "}};" ohne Komma am letzten Eintrag (Stand 568k)
    i = txt.index("static const Ps2MeshDef g_ps2Meshes[MESH_COUNT]")
    j = txt.index("}};", i)
    sep = sep_von(txt[i:j])
    return txt[:j] + "}," + sep + ("," + sep).join(neue_zeilen) + "};" + txt[j + 3:]

txt = haenge_an(txt, "static const Ps2MeshVert g_ps2MeshVerts[]", v_lines)
txt = haenge_an(txt, "static const Ps2MeshTri g_ps2MeshTris[]", t_lines)
txt = haenge_an_defs(txt, d_lines)

alt_enum = "    MESH_COUNT = 111"
assert txt.count(alt_enum) == 1
ei = txt.index(alt_enum)
sepE = "\r\n" if "\r\n" in txt[max(0, ei-2000):ei] else "\n"
neu_enum = sepE.join([
    "MESH_HOUSE566_A = 111, // 566 modelliert (gen_haeuser566.py, CC0-Farbbake)",
    "MESH_HOUSE566_A_MID = 112,",
    "MESH_HOUSE566_B = 113,",
    "MESH_HOUSE566_B_MID = 114,",
    "    MESH_COUNT = 115"])
txt = txt.replace(alt_enum, neu_enum, 1)

i = txt.index("g_ps2MeshVertOff539[MESH_COUNT]")
j = txt.index("};", i)
sep539 = sep_von(txt[i:j])
praefix = txt[:j].rstrip()
assert praefix.endswith(","), praefix[-40:]
txt = praefix + sep539 + "    0, 0, 0, 0," + sep539 + txt[j:]

i = txt.index("g_ps2MeshVertFactors539[]")
j = txt.index("};", i)
sepF = sep_von(txt[i:j])
n_neu_verts = sum(len(m["verts"]) for _, m in neu)
chunk = []
rest = n_neu_verts
while rest > 0:
    n = min(rest, 16)
    chunk.append("    " + ", ".join(["128"] * n) + ",")
    rest -= n
txt = txt[:j] + sepF.join(chunk) + sepF + txt[j:]

di2, dj2 = segment("static const Ps2MeshDef g_ps2Meshes[MESH_COUNT]")
defs_neu = re.findall(r"\{(\d+),\s*(\d+),\s*(\d+),\s*(\d+),", txt[di2:dj2])
assert len(defs_neu) == 115, len(defs_neu)
back = txt.encode("utf-8", "surrogateescape")
open(PFAD, "wb").write(back)
print("OK eingebettet: verts +%d (gesamt %d), tris +%d (gesamt %d), defs 115, bytes %d->%d" % (
    n_neu_verts, v_off, t_off - n_tris_alt, t_off, len(raw), len(back)))
