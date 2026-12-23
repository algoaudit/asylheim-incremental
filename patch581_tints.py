# -*- coding: utf-8 -*-
"""581: Instance-Tints der 9 umgebauten Moebel-Meshes neutralisieren.

Neues Prinzip: Vertexfarben im Mesh sind die echten Farben, Instance-Tint
muss neutral ~128 sein (Renderer: tint/128). Alte Tints (z.B. 165,140,110)
vervielfachten das alte Orange-Vertex (229,153,100) zu Neon. Neutralisierung:
128 + (alt-128)/4, auf 120..144 geklemmt (leichte Bestands-Variation bleibt).
Bett-Tint (Lab522): Formel 64+(c>>1) (dunkel/muett) -> 118+(c>>4) (~122..127);
bedMeshRgb speichert dieselben Werte fuer die Brand-Sync (bedArsonSyncVisuals).
Gilt fuer beide Mains. Positionen/Scales/Yaws unveraendert (Kollisionen/NPCs).
Aufruf: python -X utf8 patch581_tints.py
"""
import pathlib, re

WT = pathlib.Path(__file__).parent
TARGETS = ("BED", "DESK", "CHAIR", "COMPUTER", "SHELF", "BENCH", "TABLE", "POT", "LAMP_FLOOR", "CRATE")
PAT = re.compile(r"(MESH_(?:" + "|".join(TARGETS) + r")\b[^;]*?),\s*(\d+),\s*(\d+),\s*(\d+),\s*([\d.]+)f\)")
OLD_BED = "int btr = 64 + (blanket.red >> 1), btg = 64 + (blanket.green >> 1), btb = 64 + (blanket.blue >> 1);"
NEW_BED = "int btr = 118 + (blanket.red >> 4), btg = 118 + (blanket.green >> 4), btb = 118 + (blanket.blue >> 4); // 581: Tint neutral (Mesh-Vertexfarben echt), Decken-Variation subtil"

def neut(v):
    return max(120, min(144, 128 + (v - 128) // 4))

for name in ("play469_main.cpp", "pV30r_main.cpp"):
    p = WT / name
    raw = p.read_bytes()
    t = raw.decode("utf-8", errors="surrogateescape")
    assert t.count(OLD_BED) == 1, (name, t.count(OLD_BED))
    t = t.replace(OLD_BED, NEW_BED, 1)
    n = [0]
    def rep(m):
        n[0] += 1
        return "%s, %d, %d, %d, %sf)" % (m.group(1), neut(int(m.group(2))), neut(int(m.group(3))), neut(int(m.group(4))), m.group(5))
    t2 = PAT.sub(rep, t)
    assert n[0] == 42, (name, n[0])  # 37 Moebel + 5 Kisten je Main; Bett-Variablen-Tint separat, 4 Hallenpflanzen-Kuebel s. hall_interior.h
    out = t2.encode("utf-8", errors="surrogateescape")
    p.write_bytes(out)
    print("%s: bed-formel 1x, tint-neutralisiert %dx, bytes %d -> %d" % (name, n[0], len(raw), len(out)))
