#!/usr/bin/env python3
"""WELT-1 Patch fuer main_ps2.cpp (PS2-Fassung Asylheim-Incremental).

Setzt Textur-Muster 8-12 in patternCell, hebt das Dreiecksbudget,
schaltet Muster-Unterteilung in der Ferne ab, mildert den Dunst
und weist Strassen-/Bodenmaterialien neu zu. Bricht laut ab,
wenn ein Anker fehlt (dann ist der Quellstand anders als erwartet
und haendisch zu pruefen). Ohne --write nur Pruefbericht.
"""
import sys
from pathlib import Path


def need(src, anchor, label):
    if anchor not in src:
        raise SystemExit(f"ANKER FEHLT: {label}: {anchor[:80]!r}")
    return src.replace(anchor, REPLC[label], 1)


REPLC = {}

def main():
    path = Path(sys.argv[1])
    write = "--write" in sys.argv
    src = path.read_text(encoding="utf-8", errors="replace")
    orig = src

    # --- Muster-Hash in patternCell einfuegen (nach *vary = 1.0f;) ---
    idx = src.find("static void patternCell")
    if idx < 0:
        raise SystemExit("ANKER FEHLT: patternCell nicht gefunden")
    anchor = "*vary = 1.0f;"
    pos = src.find(anchor, idx)
    if pos < 0:
        raise SystemExit("ANKER FEHLT: *vary = 1.0f; in patternCell")
    ins = anchor + """
    unsigned ph = (unsigned)(i * 73 + j * 179 + pattern * 31);
    ph = (ph * 1103515245u + 12345u) & 0xffffu;
    float ph1 = ((ph >> 8) & 0xff) / 255.0f;
    float ph2 = (ph & 0xff) / 255.0f;"""
    src = src[:pos] + ins + src[pos + len(anchor):]

    # --- Muster 8-12 vor dem ersten default in patternCell ---
    didx = src.find("default: break;", idx)
    if didx < 0:
        raise SystemExit("ANKER FEHLT: default in patternCell")
    cases = """case 8: *alt = ((ph >> 8) % 4) == 0;
                *vary = 0.93f + 0.11f * ph1; break; // Putz, wolkig
        case 9: *alt = ((i + j) & 1) != 0;
                *vary = 0.84f + 0.22f * ph1;
                if (((ph >> 4) % 7) == 0) *vary *= 0.82f; break; // Kopfstein
        case 10: *alt = ((ph >> 8) % 6) == 0;
                *vary = 0.90f + 0.16f * ph2;
                if (((ph >> 4) % 9) == 0) *vary *= 0.84f; break; // Asphalt
        case 11: *alt = ((ph >> 8) % 3) == 0;
                *vary = 0.86f + 0.22f * ph1; break; // Grasflecken
        case 12: *alt = ((i + j) & 1) != 0;
                *vary = ((j & 1) ? 0.92f : 1.03f) * (0.96f + 0.08f * ph2); break; // Dachziegel fein
        """
    src = src[:didx] + cases + src[didx:]

    # --- Dreiecksbudget und GIF-Puffer ---
    pairs = [
        ("static CpuTri cpuTris[1536];", "static CpuTri cpuTris[2560];"),
        ("static qword_t gifPkt[16384]", "static qword_t gifPkt[32768]"),
        ("float hz = (t->depth - 14.0f) * 0.012f;", "float hz = (t->depth - 22.0f) * 0.008f;"),
        ("if (hz > 0.35f) hz = 0.35f;", "if (hz > 0.22f) hz = 0.22f;"),
    ]
    for a, b in pairs:
        if a not in src:
            raise SystemExit(f"ANKER FEHLT: {a}")
        src = src.replace(a, b, 1)

    # --- Muster-Unterteilung in der Ferne abschalten ---
    a = "        if (f == 0 && b->pattern > 0) {"
    b = ("        float faceDepth = 0.25f * (vc[fq[0]][2] + vc[fq[1]][2] +\n"
         "                                     vc[fq[2]][2] + vc[fq[3]][2]);\n"
         "        if (f == 0 && b->pattern > 0 && faceDepth < 30.0f) {")
    if a not in src:
        raise SystemExit(f"ANKER FEHLT: {a}")
    src = src.replace(a, b, 1)
    a = "if (faceLen >= 1.4f && faceHgt >= 0.45f) {"
    b = "if (faceLen >= 1.4f && faceHgt >= 0.45f && faceDepth < 30.0f) {"
    if a not in src:
        raise SystemExit(f"ANKER FEHLT: {a}")
    src = src.replace(a, b, 1)

    # --- Spielflaeche: 3x3 Grasfelder unter allem (Top -0.12 m) ---
    a = '    printf("village built buildings=%d enterable=4 houses=6\\n", kNumVillageBuildings);'
    b = """    // Grossflaeche in 3x3 Feldern (Gras, leichte Feldvariation):
    // Oberkante -0.12 m, unter Wegen (-0.07) und Hallenboden (0).
    for (int gy = 0; gy < 3; gy++) {
        for (int gx = 0; gx < 3; gx++) {
            float gcX = -26.7f + gx * 26.7f;
            float gcY = -38.5f + gy * 21.0f;
            bool fld = ((gx + gy) & 1) != 0;
            addBoxP(gcX, gcY, -0.20f, 26.7f, 21.0f, 0.08f,
                    fld ? makeColor(104, 124, 70) : makeColor(98, 130, 68), 11,
                    fld ? makeColor(84, 108, 58) : makeColor(76, 106, 54));
        }
    }
""" + a
    if a not in src:
        raise SystemExit(f"ANKER FEHLT Spielflaeche: {a[:70]}")
    src = src.replace(a, b, 1)

    # --- Strassenmaterialien ---
    roads = [
        ("addBoxP(0, -27.0f, -0.12f, 3.6f, 10.0f, 0.08f, makeColor(160, 152, 130), 4, makeColor(134, 126, 106));",
         "addBoxP(0, -27.0f, -0.12f, 3.6f, 10.0f, 0.08f, makeColor(150, 144, 128), 9, makeColor(116, 110, 96));"),
        ("addBoxP(0, -32.0f, -0.10f, 76.0f, 5.0f, 0.06f, asphalt, 4, makeColor(78, 78, 82));",
         "addBoxP(0, -32.0f, -0.10f, 76.0f, 5.0f, 0.06f, asphalt, 10, makeColor(62, 62, 66));"),
    ]
    for a, b in roads:
        if a not in src:
            raise SystemExit(f"ANKER FEHLT Strasse: {a[:70]}")
        src = src.replace(a, b, 1)
    # Gehwege (zwei gleiche Zeilen mit pave, 4 -> 9)
    old = "addBoxP(0, -29.2f, -0.08f, 76.0f, 1.2f, 0.05f, pave, 4, makeColor(138, 130, 112));"
    new = "addBoxP(0, -29.2f, -0.08f, 76.0f, 1.2f, 0.05f, pave, 9, makeColor(138, 130, 112));"
    if old not in src:
        raise SystemExit("ANKER FEHLT Gehweg Nord")
    src = src.replace(old, new, 1)
    old = "addBoxP(0, -34.8f, -0.08f, 76.0f, 1.2f, 0.05f, pave, 4, makeColor(138, 130, 112));"
    new = "addBoxP(0, -34.8f, -0.08f, 76.0f, 1.2f, 0.05f, pave, 9, makeColor(138, 130, 112));"
    if old not in src:
        raise SystemExit("ANKER FEHLT Gehweg Sued")
    src = src.replace(old, new, 1)

    # --- Gebaeudeboeden: Nahversorger Fliesen statt Stein ---
    a = "static const int kFloorPat[4] = {1, 3, 4, 4};"
    b = "static const int kFloorPat[4] = {1, 3, 1, 4};"
    if a not in src:
        raise SystemExit(f"ANKER FEHLT: {a}")
    src = src.replace(a, b, 1)

    # --- Kulissen-Daecher auf feine Dachziegel (12) ---
    roofs = [
        ("addBoxP(x, y, 2.4f, w - 0.6f, d - 0.6f, 0.45f, makeColor(170, 98, 76), 7, makeColor(146, 82, 64));",
         "addBoxP(x, y, 2.4f, w - 0.6f, d - 0.6f, 0.45f, makeColor(170, 98, 76), 12, makeColor(146, 82, 64));"),
        ("addBoxP(x, y, 2.85f, w - 2.2f, d - 2.0f, 0.4f, makeColor(150, 86, 68), 7, makeColor(128, 72, 56));",
         "addBoxP(x, y, 2.85f, w - 2.2f, d - 2.0f, 0.4f, makeColor(150, 86, 68), 12, makeColor(128, 72, 56));"),
    ]
    for a, b in roofs:
        if a not in src:
            raise SystemExit(f"ANKER FEHLT Dach: {a[:70]}")
        src = src.replace(a, b, 1)

    changed = src != orig
    print("changed=", changed, "before_lines=", orig.count("\n") + 1,
          "after_lines=", src.count("\n") + 1)
    if write and changed:
        path.write_text(src, encoding="utf-8", newline="\n")
        print("written", path)
    elif not write:
        print("dry-run only (kein --write)")


if __name__ == "__main__":
    main()
