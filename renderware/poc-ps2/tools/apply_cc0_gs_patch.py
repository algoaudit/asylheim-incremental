#!/usr/bin/env python3
"""CC0-GS-Patch fuer main_ps2.cpp (PS2-Fassung Asylheim-Incremental).

Setzt die Poly-Haven-CC0-Bilder (textures_embedded.h) auf den
vorhandenen GS-Direktweg (uploadTextures/pushTriViewTex): genTexture
liest die CC0-Texel, TEX_GRAS kommt neu dazu, Boeden/Waende/Wege/
Kulissen der Dorf- und Aussenwelt bekommen Bildtexturen, dazu
Sparkasse-Schriftzeichen, Gebaeudebeschriftung und LAB-Schild mit
vereinfachtem Wappen. Schreibt die Datei nur mit --write und nur,
wenn der Hash-Anker (Soll-Hash als Argument) noch stimmt.
Aufruf: apply_cc0_gs_patch.py main_ps2.cpp <soll-sha256> [--write]
"""
import hashlib
import sys
from pathlib import Path


def rep(src, anchor, repl, label, exact=True, count=1):
    n = src.count(anchor)
    if exact and n != count:
        raise SystemExit(f"ANKER FEHLT ({label}): gefunden {n}, erwartet {count}: {anchor[:90]!r}")
    if not exact and n < count:
        raise SystemExit(f"ANKER FEHLT ({label}): gefunden {n}: {anchor[:90]!r}")
    return src.replace(anchor, repl, count if exact else -1)


def main():
    path = Path(sys.argv[1])
    soll = sys.argv[2]
    write = "--write" in sys.argv
    raw = path.read_bytes()
    ist = hashlib.sha256(raw).hexdigest()
    if ist != soll:
        raise SystemExit(f"HASH ABWEICHUNG: ist {ist[:16]} soll {soll[:16]} - nicht schreiben")
    src = raw.decode("utf-8", errors="replace")
    orig = src

    src = rep(src, '#include "village_data.h" // Dorfwelt Hesepe: Gebaeudetabelle (village.json)',
              '#include "village_data.h" // Dorfwelt Hesepe: Gebaeudetabelle (village.json)\n'
              '#include "textures_embedded.h" // CC0-Bilder Poly Haven, 128x128/64 Farben (tools/gen_eingebettete_texturen.py)',
              "include")

    src = rep(src, "       TEX_ROOF = 4, TEX_SIGN = 5, TEX_WAND = 6, TEX_COUNT = 7 };",
              "       TEX_ROOF = 4, TEX_SIGN = 5, TEX_WAND = 6, TEX_GRAS = 7, TEX_COUNT = 8 };", "enum")
    src = rep(src, "static const float texTileWorld[TEX_COUNT] = {2.0f, 2.4f, 4.0f, 1.6f, 2.0f, 1.2f, 4.4f};",
              "static const float texTileWorld[TEX_COUNT] = {2.0f, 2.4f, 4.0f, 1.6f, 2.0f, 1.2f, 4.4f, 3.2f};", "tiles")

    for a, b, lab in [
        ("static CpuBox cpuBoxes[704];", "static CpuBox cpuBoxes[1240];", "capbox"),
        ("if (numCpuBoxes >= 704) return -1;", "if (numCpuBoxes >= 1240) return -1;", "capbox2"),
        ("static Atomic *allAtomics[704];", "static Atomic *allAtomics[1240];", "capatom"),
        ("if (numAtomics < 704) allAtomics[numAtomics++] = atomic;",
         "if (numAtomics < 1240) allAtomics[numAtomics++] = atomic;", "capatom2"),
    ]:
        src = rep(src, a, b, lab)

    src = rep(src, "static void makeCar(float cx, float cy, RGBA bodyCol) {",
              "static void glyphRows(char c, uint8 rows[5]); // 3x5-Font unten (HUD)\n\n"
              "// Lesbares Schriftzeichen auf einem Gebaeudeschild: Glyphen als\n"
              "// duenne Boxen vor der Schildflaeche, Zeilenlaufe zusammengefasst.\n"
              "// northFace=1: Schild an Nordwand, von Norden gelesen (x rueckwaerts).\n"
              "static void addSignTextRun(float cx, float cy, float cz, float pix,\n"
              "                           const char *text, RGBA col, int northFace) {\n"
              "    int len = 0;\n"
              "    while (text[len]) len++;\n"
              "    if (len == 0) return;\n"
              "    float totalW = (float)(len * 4 - 1) * pix;\n"
              "    float dir = northFace ? -1.0f : 1.0f;\n"
              "    for (int ci = 0; ci < len; ci++) {\n"
              "        uint8 rows[5];\n"
              "        glyphRows(text[ci], rows);\n"
              "        for (int row = 0; row < 5; row++) {\n"
              "            int gc = 0;\n"
              "            while (gc < 3) {\n"
              "                int bit = (rows[row] >> (2 - gc)) & 1;\n"
              "                if (!bit) { gc++; continue; }\n"
              "                int start = gc;\n"
              "                while (col < 3 && ((rows[row] >> (2 - gc)) & 1)) col++;\n"
              "                float off = (float)(ci * 4 + start + (gc - start) * 0.5f) * pix;\n"
              "                float px = cx + dir * (off - totalW * 0.5f);\n"
              "                float pz = cz + (2.0f - (float)row) * pix;\n"
              "                addBox(px, cy, pz - pix * 0.46f,\n"
              "                       (float)(gc - start) * pix * 0.92f, 0.05f, pix * 0.92f, col);\n"
              "            }\n"
              "        }\n"
              "    }\n"
              "}\n\n"
              "static void makeCar(float cx, float cy, RGBA bodyCol) {", "signtext")

    # CC0-Texel in genTexture (Reihenfolge wie enum TEX_*, Gras = Index 6)
    src = rep(src, "static void genTexture(int id, unsigned int *px) {\n",
              "static void genTexture(int id, unsigned int *px) {\n"
              "    if ((id >= 0 && id <= 5) || id == TEX_GRAS) {\n"
              "        // CC0-Bild (Poly Haven, siehe TEXTUREN_MANIFEST.md):\n"
              "        // 128x128 mit 64 Farben, 2x2 auf 256x256 hochgerechnet.\n"
              "        int ci = id == TEX_GRAS ? 6 : id;\n"
              "        for (int y = 0; y < 256; y++)\n"
              "            for (int x = 0; x < 256; x++) {\n"
              "                unsigned char idx = kCc0Idx[ci][(y >> 1) * 128 + (x >> 1)];\n"
              "                px[y * 256 + x] = texPack(kCc0Pal[ci][idx][0],\n"
              "                                          kCc0Pal[ci][idx][1],\n"
              "                                          kCc0Pal[ci][idx][2]);\n"
              "            }\n"
              "        return;\n"
              "    }\n", "gentex")

    src = rep(src, '    printf("wandbild ready tex=%d size=1024x256\\n", TEX_WAND);',
              '    printf("wandbild ready tex=%d size=1024x256\\n", TEX_WAND);\n'
              '    printf("cc0 textures ready n=%d gras=%d\\n", TEX_COUNT, TEX_GRAS);', "logtex")

    # Dorf-Boeden und -Waende mit Bildtextur
    src = rep(src, "    addBoxP(x, y, -0.06f, w, d, 0.08f, kFloorCols[b->typ], kFloorPat[b->typ], kFloorColsB[b->typ]);",
              "    static const int kFloorTex[4] = {TEX_STONE, TEX_WOOD, TEX_STONE, TEX_STONE};\n"
              "    addBoxPTex(x, y, -0.06f, w, d, 0.08f, kFloorCols[b->typ], kFloorPat[b->typ], kFloorColsB[b->typ], kFloorTex[b->typ], -1); // Boden: CC0-Bild",
              "floor")
    src = rep(src, "    addWallBoxP(x - gap * 0.5f - seg * 0.5f, doorY, seg, wt, wh, wall, 7, wallB);",
              "    addWallBoxPTex(x - gap * 0.5f - seg * 0.5f, doorY, seg, wt, wh, wall, 7, wallB, TEX_WALL); // Fassade: CC0-Putz", "wall1")
    src = rep(src, "    addWallBoxP(x + gap * 0.5f + seg * 0.5f, doorY, seg, wt, wh, wall, 7, wallB);",
              "    addWallBoxPTex(x + gap * 0.5f + seg * 0.5f, doorY, seg, wt, wh, wall, 7, wallB, TEX_WALL);", "wall2")
    src = rep(src, "    addWallBox(x, otherY, w, wt, wh, wall);",
              "    addWallBoxPTex(x, otherY, w, wt, wh, wall, 7, wallB, TEX_WALL);", "wall3")
    src = rep(src, "    addWallBox(x - w * 0.5f, y, wt, d, wh, wall);",
              "    addWallBoxPTex(x - w * 0.5f, y, wt, d, wh, wall, 7, wallB, TEX_WALL);", "wall4")
    src = rep(src, "    addWallBox(x + w * 0.5f, y, wt, d, wh, wall);",
              "    addWallBoxPTex(x + w * 0.5f, y, wt, d, wh, wall, 7, wallB, TEX_WALL);", "wall5")

    # Beschriftung hinter der Goldleiste (vor dem Wandbild-Block)
    src = rep(src, "    if (b->typ == 1) { // Wandbild: armenischer Spruch an der Baumarkt-Frontwand\n",
              "    // Beschriftung je Gebaeude (vereinfachte Schilder, keine Logo-Datei):\n"
              "    // Bank mit grossem hellem Schild und rotem Sparkasse-Schriftzug,\n"
              "    // uebrige begehbare Gebaeude mit Namen auf dem Schildband.\n"
              "    if (b->typ == 0) {\n"
              "        addBoxP(x, doorY + outOff, 1.42f, 4.8f, 0.12f, 0.98f, makeColor(238, 232, 214), 6, makeColor(210, 204, 186));\n"
              "        addSignTextRun(x, doorY + outOff + (b->tuerNord ? 0.09f : -0.09f), 2.02f, 0.115f,\n"
              "                       \"SPARKASSE\", makeColor(178, 34, 34), b->tuerNord ? 1 : 0);\n"
              "    } else {\n"
              "        const char *label = b->typ == 1 ? \"BAUMARKT\" : (b->typ == 2 ? \"MARKT\" : \"TANKSTELLE\");\n"
              "        addSignTextRun(x, doorY + outOff + (b->tuerNord ? 0.09f : -0.09f), wh + 0.55f, 0.06f,\n"
              "                       label, makeColor(238, 232, 214), b->tuerNord ? 1 : 0);\n"
              "    }\n"
              "    if (b->typ == 1) { // Wandbild: armenischer Spruch an der Baumarkt-Frontwand\n", "labels")

    # Tank-Vorplatz + Torweg
    src = rep(src, "        addBoxP(20, -29.0f, -0.04f, 13.0f, 3.2f, 0.06f, makeColor(150, 148, 142), 4, makeColor(124, 122, 116));",
              "        addBoxPTex(20, -29.0f, -0.04f, 13.0f, 3.2f, 0.06f, makeColor(150, 148, 142), 4, makeColor(124, 122, 116), TEX_STONE, -1); // Vorplatz: Kopfstein-CC0", "tankplatz")
    src = rep(src, "    addBox(0, -27.0f, -0.12f, 3.6f, 10.0f, 0.08f, makeColor(160, 152, 130));",
              "    addBoxTex(0, -27.0f, -0.12f, 3.6f, 10.0f, 0.08f, makeColor(160, 152, 130), TEX_STONE, -1); // Torweg: Kopfstein-CC0", "torweg")

    # Grasgrundflaeche 3x3
    src = rep(src, '    printf("village built buildings=%d enterable=4 houses=6\\n", kNumVillageBuildings);',
              "    // Grossflaeche in 3x3 Feldern (Gras/Fels-CC0): Oberkante -0.12 m,\n"
              "    // unter Wegen (-0.07) und Hallenboden (0).\n"
              "    for (int gy = 0; gy < 3; gy++) {\n"
              "        for (int gx = 0; gx < 3; gx++) {\n"
              "            float gcX = -26.7f + gx * 26.7f;\n"
              "            float gcY = -38.5f + gy * 21.0f;\n"
              "            bool fld = ((gx + gy) & 1) != 0;\n"
              "            addBoxPTex(gcX, gcY, -0.20f, 26.7f, 21.0f, 0.08f,\n"
              "                     fld ? makeColor(104, 124, 70) : makeColor(98, 130, 68), 11,\n"
              "                     fld ? makeColor(84, 108, 58) : makeColor(76, 106, 54), TEX_GRAS, -1);\n"
              "        }\n"
              "    }\n"
              '    printf("village built buildings=%d enterable=4 houses=6\\n", kNumVillageBuildings);', "gras")

    # Heim-Aussenwege + Zaun
    src = rep(src, "        addBoxP(0, -10.8f, -0.12f, 10, 5.2f, 0.08f, paveCol, 4, makeColor(140, 132, 114));",
              "        addBoxPTex(0, -10.8f, -0.12f, 10, 5.2f, 0.08f, paveCol, 4, makeColor(140, 132, 114), TEX_STONE, -1);", "vorplatz")
    src = rep(src, "        addBoxP(0, -17.8f, -0.12f, 3.6f, 8.5f, 0.08f, pathCol, 4, makeColor(134, 126, 106));",
              "        addBoxPTex(0, -17.8f, -0.12f, 3.6f, 8.5f, 0.08f, pathCol, 4, makeColor(134, 126, 106), TEX_STONE, -1);", "hauptweg")
    src = rep(src, "        addBoxP(-10, -10.8f, -0.12f, 10, 2.2f, 0.08f, pathCol, 4, makeColor(134, 126, 106));",
              "        addBoxPTex(-10, -10.8f, -0.12f, 10, 2.2f, 0.08f, pathCol, 4, makeColor(134, 126, 106), TEX_STONE, -1);", "westweg")
    src = rep(src, "fenceCol, 3, makeColor(76, 86, 76)", "fenceCol, 3, makeColor(76, 86, 76)", "zaunnoop", exact=False, count=2)
    src = rep(src, "addBoxP(-15, -14.5f, -0.15f, 26, 0.08f, 1.05f, fenceCol, 3, makeColor(76, 86, 76));",
              "addBoxPTex(-15, -14.5f, -0.15f, 26, 0.08f, 1.05f, fenceCol, 3, makeColor(76, 86, 76), -1, TEX_WOOD); // Zaun: Bretter-CC0", "zaun1")
    src = rep(src, "addBoxP(15, -14.5f, -0.15f, 26, 0.08f, 1.05f, fenceCol, 3, makeColor(76, 86, 76));",
              "addBoxPTex(15, -14.5f, -0.15f, 26, 0.08f, 1.05f, fenceCol, 3, makeColor(76, 86, 76), -1, TEX_WOOD);", "zaun2")

    # Kulissen: Waende Putz-CC0, Daecher Dachziegel-CC0
    for a, b, lab, cnt in [
        ("addBoxP(0, 17, -0.15f, 22, 6, 3.2f, blockCol, 7, makeColor(162, 156, 140));",
         "addBoxPTex(0, 17, -0.15f, 22, 6, 3.2f, blockCol, 7, makeColor(162, 156, 140), -1, TEX_WALL);", "k1", 1),
        ("addBoxP(-26, 4, -0.15f, 7, 20, 3.2f, blockCol, 7, makeColor(162, 156, 140));",
         "addBoxPTex(-26, 4, -0.15f, 7, 20, 3.2f, blockCol, 7, makeColor(162, 156, 140), -1, TEX_WALL);", "k2", 1),
        ("addBoxP(27, 14, -0.15f, 11, 5, 3.0f, blockCol, 7, makeColor(162, 156, 140));",
         "addBoxPTex(27, 14, -0.15f, 11, 5, 3.0f, blockCol, 7, makeColor(162, 156, 140), -1, TEX_WALL);", "k3", 1),
    ]:
        src = rep(src, a, b, lab)
    roof_pairs = [
        ("addBoxP(0, 17, 3.05f, 21, 5, 0.5f, makeColor(132, 108, 96), 7, makeColor(112, 90, 80));",
         "addBoxPTex(0, 17, 3.05f, 21, 5, 0.5f, makeColor(132, 108, 96), 7, makeColor(112, 90, 80), TEX_ROOF, TEX_ROOF);"),
        ("addBoxP(0, 17, 3.55f, 19, 3.2f, 0.4f, makeColor(120, 98, 88), 7, makeColor(102, 82, 74));",
         "addBoxPTex(0, 17, 3.55f, 19, 3.2f, 0.4f, makeColor(120, 98, 88), 7, makeColor(102, 82, 74), TEX_ROOF, TEX_ROOF);"),
        ("addBoxP(-26, 4, 3.05f, 6, 19, 0.5f, makeColor(132, 108, 96), 7, makeColor(112, 90, 80));",
         "addBoxPTex(-26, 4, 3.05f, 6, 19, 0.5f, makeColor(132, 108, 96), 7, makeColor(112, 90, 80), TEX_ROOF, TEX_ROOF);"),
        ("addBoxP(-26, 4, 3.55f, 4.2f, 17, 0.4f, makeColor(120, 98, 88), 7, makeColor(102, 82, 74));",
         "addBoxPTex(-26, 4, 3.55f, 4.2f, 17, 0.4f, makeColor(120, 98, 88), 7, makeColor(102, 82, 74), TEX_ROOF, TEX_ROOF);"),
        ("addBoxP(27, 14, 2.85f, 10, 4, 0.5f, makeColor(132, 108, 96), 7, makeColor(112, 90, 80));",
         "addBoxPTex(27, 14, 2.85f, 10, 4, 0.5f, makeColor(132, 108, 96), 7, makeColor(112, 90, 80), TEX_ROOF, TEX_ROOF);"),
        ("addBoxP(19, -19.5f, -0.15f, 5, 4, 2.4f, makeColor(205, 195, 180), 7, makeColor(172, 164, 150));",
         "addBoxPTex(19, -19.5f, -0.15f, 5, 4, 2.4f, makeColor(205, 195, 180), 7, makeColor(172, 164, 150), -1, TEX_WALL);"),
        ("addBoxP(19, -19.5f, 2.25f, 5.4f, 4.4f, 0.35f, makeColor(164, 102, 82), 7, makeColor(140, 86, 68));",
         "addBoxPTex(19, -19.5f, 2.25f, 5.4f, 4.4f, 0.35f, makeColor(164, 102, 82), 7, makeColor(140, 86, 68), TEX_ROOF, TEX_ROOF);"),
        ("addBoxP(26, -20, -0.15f, 5, 4, 2.4f, makeColor(205, 195, 180), 7, makeColor(172, 164, 150));",
         "addBoxPTex(26, -20, -0.15f, 5, 4, 2.4f, makeColor(205, 195, 180), 7, makeColor(172, 164, 150), -1, TEX_WALL);"),
        ("addBoxP(26, -20, 2.25f, 5.4f, 4.4f, 0.35f, makeColor(164, 102, 82), 7, makeColor(140, 86, 68));",
         "addBoxPTex(26, -20, 2.25f, 5.4f, 4.4f, 0.35f, makeColor(164, 102, 82), 7, makeColor(140, 86, 68), TEX_ROOF, TEX_ROOF);"),
    ]
    for i, (a, b) in enumerate(roof_pairs):
        src = rep(src, a, b, f"kulisse{i}")

    # LAB-Aussenschild mit vereinfachtem Wappen an der Suedwand
    src = rep(src, "    addBox(0, -7.9f, 1.68f, 3.8f, 0.16f, 0.07f, goldCol); // Goldleiste unter dem Eingangsschild\n",
              "    addBox(0, -7.9f, 1.68f, 3.8f, 0.16f, 0.07f, goldCol); // Goldleiste unter dem Eingangsschild\n"
              "    // LAB-Aussenschild an der Suedwand: helle Tafel, vereinfachtes\n"
              "    // niedersaechsisches Wappenzeichen (weisses Pferd auf Rot, aus\n"
              "    // kleinen Boxen) und Schriftzug LAB. Kein behördliches Siegel.\n"
              "    addBox(0, -8.42f, 1.55f, 4.4f, 0.12f, 1.15f, makeColor(238, 232, 214));\n"
              "    addBox(-1.55f, -8.52f, 1.78f, 0.66f, 0.06f, 0.78f, makeColor(178, 34, 34));\n"
              "    {\n"
              "        static const char *horse[8] = {\n"
              "            \".XX.....\", \"XXX.....\", \"XXXX....\", \".XXXXX..\",\n"
              "            \"..XXXXXX\", \"..XXXXXX\", \"..X..X..\", \"..X..X..\"}; green\n"
              "        for (int r = 0; r < 8; r++)\n"
              "            for (int c2 = 0; c2 < 8; c2++) {\n"
              "                if (horse[r][c2] != 'X') continue;\n"
              "                addBox(-1.55f + ((float)c2 - 3.5f) * 0.06f, -8.57f,\n"
              "                       2.44f - (float)r * 0.065f, 0.055f, 0.04f, 0.06f,\n"
              "                       makeColor(245, 242, 235));\n"
              "            }\n"
              "    }\n"
              "    addSignTextRun(0.55f, -8.55f, 2.12f, 0.10f, \"LAB\", makeColor(30, 50, 110), 0);\n".replace('"}; green', '"};'),
              "labschild")

    changed = src != orig
    print("changed=", changed, "before=", orig.count("\n") + 1, "after=", src.count("\n") + 1)
    if write and changed:
        path.write_text(src, encoding="utf-8", newline="\n")
        print("written", path, hashlib.sha256(path.read_bytes()).hexdigest())
    elif not write:
        print("dry-run only (kein --write)")


if __name__ == "__main__":
    main()
