# -*- coding: utf-8 -*-
"""579: In-Engine Boden-Aufwertung (beide Mains).

- texTileWorld: TEX_GRASS 5.0 -> 4.0 m, TEX_ROAD478 9.0 -> 5.0 m
  (feineres Korn / weniger Laengsstreckung; 0 neue Uploads, 0 Tris:
  Unterteilungs-Schwelle originalTile478 bleibt 4.0/2.5).
- Deckflaechen-Toenung im emitCpuBoxBody-Topzweig (f==0, texTop>=0):
  Asphalt/ROAD478 x0.90 (klarer gegen Verge), Gras (0.96/1.03/0.92).
Aufruf: patch579_ground.py <verzeichnis>
"""
import glob, pathlib, sys

TILE1_OLD = "2.0f, 2.4f, 5.0f, 1.8f, // 390-gras: 5 m teilt 30 m und 250 m ganzzahlig"
TILE1_NEW = "2.0f, 2.4f, 4.0f, 1.8f, // 579: Gras-Kachel 4 m (390: 5 m) feineres Korn, Weltphase bleibt"
TILE2_OLD = "1.2f, 1.2f, 1.2f, 9.0f, 4.0f, 1.0f, 1.6f,"
TILE2_NEW = "1.2f, 1.2f, 1.2f, 5.0f, 4.0f, 1.0f, 1.6f, // 579: ROAD478-Kachel 9->5 m (Laengsstreckung)"
TOP_ANCHOR = "        if (f == 0 && b->texTop >= 0) {\r\n            float tile = texTileWorld[b->texTop];"
TOP_NEW = ("        if (f == 0 && b->texTop >= 0) {\r\n"
           "            if (b->texTop == TEX_ASPHALT || b->texTop == TEX_ROAD478) { r=(int)(r*0.90f); g=(int)(g*0.90f); bl=(int)(bl*0.90f); } // 579: Asphalt dunkler gegen Verge\r\n"
           "            else if (b->texTop == TEX_GRASS) { r=(int)(r*0.96f); g=(int)(g*1.03f); bl=(int)(bl*0.92f); if(g>255)g=255; } // 579: Wiese frischer\r\n"
           "            float tile = texTileWorld[b->texTop];")

def patch_file(p):
    t = p.read_bytes().decode("utf-8", "surrogateescape")
    assert "579: Gras-Kachel" not in t, p
    assert t.count(TILE1_OLD) == 1, (p, "tile1", t.count(TILE1_OLD))
    t = t.replace(TILE1_OLD, TILE1_NEW, 1)
    assert t.count(TILE2_OLD) == 1, (p, "tile2", t.count(TILE2_OLD))
    t = t.replace(TILE2_OLD, TILE2_NEW, 1)
    assert t.count(TOP_ANCHOR) == 1, (p, "top", t.count(TOP_ANCHOR))
    t = t.replace(TOP_ANCHOR, TOP_NEW, 1)
    t = t.replace("\r\n", "\n").replace("\n", "\r\n")
    p.write_bytes(t.encode("utf-8", "surrogateescape"))
    print("patched", p.name)

def main():
    d = pathlib.Path(sys.argv[1])
    mains = sorted(glob.glob(str(d / "*_main.cpp")))
    assert mains, d
    for mp in mains:
        patch_file(pathlib.Path(mp))
    print("PATCH579GROUND FERTIG", len(mains))

if __name__ == "__main__":
    main()
