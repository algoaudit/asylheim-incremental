# -*- coding: utf-8 -*-
"""584 Patch v2: beide Mains gespiegelt (CRLF bleibt erhalten).
A) LAB-Dach-Anker (He3d-Solar + Hero-Dach + p31-LAB-Fenster) in den
   LAB522-Frame holen statt Altort-Ursprung (schwebende Kaesten am Tor).
B) LAB-Behoerdeneingang: Tuer-Zusatzteile nur fuer heim-halle +
   Rahmenstufen, Vordach mit Regenleiste/Unterzug, Pfostenfuesse,
   Stufe+Matte, Klingel-/Namensschild, Fundamentstreifen.
C) Torbogen/Zaun: Fussplatten, Kragen, Konsolen, Kappen, Fussleiste.
D) Strassen-Mikro: Gullys mit Rahmen/Rost (Tabellen, lit4-neutral).
E) Aushangkasten am Pfoertnerhaus (p29) Suedwand.
Box-Tabellen als static const (in .rodata) statt Einzelliterale:
Float-Literale im Code landen im .lit4-Pool und schieben .sbss aus
dem GP-Fenster (Linker-GPREL16-Ueberlauf bei V79) - Tabellen vermeiden das.
0 neue Texturen, Kollision/Durchgang unveraendert.
"""
import pathlib

WT = pathlib.Path(r"G:\Arnold\VS-Code\Asylheim-PS2\worktrees\584-hof-architektur-hd")
RN = "\r\n"

def J(*lines):
    return RN.join(lines)

PAIRS = []

# ---------- A1: Helfer vor portHe3dAddBox ----------
PAIRS.append((
    "static int portHe3dAddBox(void *ctx, float cx, float cy, float cz,",
    J("// 584: LAB-Dach-Anker (He3d-Solar, Hero-Dachluefter/-antenne) vom",
      "// Altort-Ursprung (0,0) in den LAB522-Frame holen: Zentren drehen,",
      "// Achsen mitdrehen. Erkennung ueber die festen Tabellen-Hoehen",
      "// (Solar 6,60/6,73, Luefter 6,89, Antenne 8,14) im Hallenbereich;",
      "// geparkte Boxen (cz<0) und geerdete Hof-Boxen bleiben unveraendert.",
      "static int portLabRoof584(float cx, float cy, float cz, float *wx, float *wy) {",
      "    if (!(cz >= 6.5f && cz <= 8.5f)) return 0;",
      "    if (cx < -13.5f || cx > 13.5f || cy < -6.5f || cy > 6.5f) return 0;",
      "    *wx = kLab522HCx + kLab522C * cx - kLab522S * cy;",
      "    *wy = kLab522HCy + kLab522S * cx + kLab522C * cy;",
      "    return 1;",
      "}",
      "static int portHe3dAddBox(void *ctx, float cx, float cy, float cz,")
))

# ---------- A2: portHe3dAddBox Achsen/Zentrum ----------
PAIRS.append((
    J("    float cen[3];",
      "    float ax0[3] = {1.0f, 0.0f, 0.0f};",
      "    float ax1[3] = {0.0f, 1.0f, 0.0f};",
      "    float ax2[3] = {0.0f, 0.0f, 1.0f};",
      "    int ci;",
      "    (void)ctx;",
      "    cen[0] = cx; cen[1] = cy; cen[2] = cz;",
      "    ci = appendCpuBox(cen, ax0, ax1, ax2, hx, hy, hz, 0.0f,",
      "                      makeColor(r, g, b));",
      "    if (ci < 0) return -1;",
      "    cpuBoxes[ci].texTop = tex508ByForm(hx, hy, hz, r, g, b, glow); // 508",
      "    cpuBoxes[ci].texSide = cpuBoxes[ci].texTop; // 508",
      "    cpuBoxes[ci].glow = glow ? 1 : 0;"),
    J("    float cen[3];",
      "    float ax0[3] = {1.0f, 0.0f, 0.0f};",
      "    float ax1[3] = {0.0f, 1.0f, 0.0f};",
      "    float ax2[3] = {0.0f, 0.0f, 1.0f};",
      "    float wx584 = cx, wy584 = cy;",
      "    int ci;",
      "    (void)ctx;",
      "    if (portLabRoof584(cx, cy, cz, &wx584, &wy584)) {",
      "        ax0[0] = kLab522C; ax0[1] = kLab522S;",
      "        ax1[0] = -kLab522S; ax1[1] = kLab522C;",
      "    }",
      "    cen[0] = wx584; cen[1] = wy584; cen[2] = cz;",
      "    ci = appendCpuBox(cen, ax0, ax1, ax2, hx, hy, hz, 0.0f,",
      "                      makeColor(r, g, b));",
      "    if (ci < 0) return -1;",
      "    cpuBoxes[ci].texTop = tex508ByForm(hx, hy, hz, r, g, b, glow); // 508",
      "    cpuBoxes[ci].texSide = cpuBoxes[ci].texTop; // 508",
      "    cpuBoxes[ci].glow = glow ? 1 : 0;")
))

# ---------- A3: portHe3dUpdateBox Zentrum ----------
PAIRS.append((
    J("static int portHe3dUpdateBox(void *ctx, int idx,",
      "                             float cx, float cy, float cz,",
      "                             float hx, float hy, float hz,",
      "                             int r, int g, int b, int glow) {",
      "    CpuBox *box;",
      "    (void)ctx;",
      "    if (idx < 0 || idx >= numCpuBoxes) return 0;",
      "    box = &cpuBoxes[idx];",
      "    box->cen[0] = cx; box->cen[1] = cy; box->cen[2] = cz;"),
    J("static int portHe3dUpdateBox(void *ctx, int idx,",
      "                             float cx, float cy, float cz,",
      "                             float hx, float hy, float hz,",
      "                             int r, int g, int b, int glow) {",
      "    CpuBox *box;",
      "    (void)ctx;",
      "    if (idx < 0 || idx >= numCpuBoxes) return 0;",
      "    box = &cpuBoxes[idx];",
      "    { float wx584 = cx, wy584 = cy;",
      "      if (portLabRoof584(cx, cy, cz, &wx584, &wy584)) {",
      "          box->ax0[0] = kLab522C; box->ax0[1] = kLab522S; box->ax0[2] = 0.0f;",
      "          box->ax1[0] = -kLab522S; box->ax1[1] = kLab522C; box->ax1[2] = 0.0f;",
      "      }",
      "      cx = wx584; cy = wy584; }",
      "    box->cen[0] = cx; box->cen[1] = cy; box->cen[2] = cz;")
))

# ---------- A4: p31 LAB-Fenster ----------
PAIRS.append((
    J("static int p31HostAddBox(void *ctx, float cx, float cy, float cz,",
      "                         float hx, float hy, float hz,",
      "                         int r, int g, int b, int texId, int glow) {",
      "    float cen[3];",
      "    float ax0[3] = {1.0f, 0.0f, 0.0f};",
      "    float ax1[3] = {0.0f, 1.0f, 0.0f};",
      "    float ax2[3] = {0.0f, 0.0f, 1.0f};",
      "    int ci;",
      "    (void)ctx;",
      "    cen[0] = cx; cen[1] = cy; cen[2] = cz;",
      "    ci = appendCpuBox(cen, ax0, ax1, ax2, hx, hy, hz, 0.0f,",
      "                      makeColor(r, g, b));",
      "    if (ci < 0) return -1;",
      "    cpuBoxes[ci].texTop = (texId < 0) ? tex508ByForm(hx, hy, hz, r, g, b, glow) : texId; // 508"),
    J("static int p31HostAddBox(void *ctx, float cx, float cy, float cz,",
      "                         float hx, float hy, float hz,",
      "                         int r, int g, int b, int texId, int glow) {",
      "    float cen[3];",
      "    float ax0[3] = {1.0f, 0.0f, 0.0f};",
      "    float ax1[3] = {0.0f, 1.0f, 0.0f};",
      "    float ax2[3] = {0.0f, 0.0f, 1.0f};",
      "    int ci;",
      "    (void)ctx;",
      "    // 584: p31-LAB-Oberlichter (Gruppe A, z=4,65 an y=+/-8,15) in den",
      "    // LAB522-Frame holen statt schwebend am Altort; Rest unveraendert.",
      "    if (fabsf(cz - 4.65f) < 0.02f && cx >= -10.5f && cx <= 10.5f &&",
      "        (fabsf(cy + 8.15f) < 0.02f || fabsf(cy - 8.15f) < 0.02f)) {",
      "        float mwx = kLab522HCx + kLab522C * cx - kLab522S * cy;",
      "        float mwy = kLab522HCy + kLab522S * cx + kLab522C * cy;",
      "        cx = mwx; cy = mwy;",
      "        ax0[0] = kLab522C; ax0[1] = kLab522S;",
      "        ax1[0] = -kLab522S; ax1[1] = kLab522C;",
      "    }",
      "    cen[0] = cx; cen[1] = cy; cen[2] = cz;",
      "    ci = appendCpuBox(cen, ax0, ax1, ax2, hx, hy, hz, 0.0f,",
      "                      makeColor(r, g, b));",
      "    if (ci < 0) return -1;",
      "    cpuBoxes[ci].texTop = (texId < 0) ? tex508ByForm(hx, hy, hz, r, g, b, glow) : texId; // 508")
))

# ---------- B1: PhysDoor 6 -> 12 ----------
PAIRS.append(("int cpu[6];", "int cpu[12]; // 584: 6 Basis + 6 LAB-Tuer-Zusatzteile (heim-halle)"))
PAIRS.append(("float pu[6], pv[6], pcz[6];", "float pu[12], pv[12], pcz[12]; // 584"))
PAIRS.append((
    J("    for (int p = 0; p < 6; p++) {",
      "        int idx = d->cpu[p];"),
    J("    for (int p = 0; p < 12; p++) { // 584: Zusatzteile mitfuehren",
      "        int idx = d->cpu[p];")
))

# ---------- B2: registerDoor Zusatzteile (heim-halle) ----------
PAIRS.append((
    J("    float pu[6] = {w*.5f,w*.5f,w-.19f,w*.5f,w-.29f,w-.29f};",
      "    float pz[6] = {.04f,leafH*.53f,1.0f,.065f,1.01f,1.01f};",
      "    float ph[6] = {leafH-.04f,leafH*.34f,.08f,.20f,.052f,.052f};",
      "    float pw[6] = {w-.028f,w*.59f,.08f,w-.10f,.25f,.25f};",
      "    float pd[6] = {.09f,.112f,.255f,.103f,.052f,.052f};",
      "    for (int p = 0; p < 6; p++) {",
      "        d->pu[p] = pu[p]; d->pv[p] = p == 4 ? .12f : p == 5 ? -.12f : 0;",
      "        d->pcz[p] = pz[p] + ph[p] * .5f;",
      "        float cx = hx + dx * pu[p], cy = hy + dy * pu[p];",
      "        if (!p) addBoxTex(cx,cy,pz[p],pw[p],pd[p],ph[p],leafCol,-1,TEX_WOOD);",
      "        else if (p == 1) addBox(cx,cy,pz[p],pw[p],pd[p],ph[p],makeColor(78,112,123));",
      "        else addBox(cx,cy,pz[p],pw[p],pd[p],ph[p],",
      "                    p == 3 ? makeColor(77,84,86) : makeColor(222,181,99));",
      "        d->cpu[p] = lastCpuBoxIdx;",
      "    }"),
    J("    float pu[12] = {w*.5f,w*.5f,w-.19f,w*.5f,w-.29f,w-.29f, 0,0,0,0,0,0};",
      "    float pz[12] = {.04f,leafH*.53f,1.0f,.065f,1.01f,1.01f, 0,0,0,0,0,0};",
      "    float ph[12] = {leafH-.04f,leafH*.34f,.08f,.20f,.052f,.052f, 0,0,0,0,0,0};",
      "    float pw[12] = {w-.028f,w*.59f,.08f,w-.10f,.25f,.25f, 0,0,0,0,0,0};",
      "    float pd[12] = {.09f,.112f,.255f,.103f,.052f,.052f, 0,0,0,0,0,0};",
      "    // 584: nur die LAB-Haupttuer (heim-halle) bekommt Zusatzteile:",
      "    // vertikale Stossgriffstangen aussen/innen, Glas-Sprossen,",
      "    // Reflexstreifen auf dem Glas und Sockelblech aussen. Kollision",
      "    // (d->col) und Durchgang bleiben unveraendert.",
      "    int heim584 = (strcmp(id, \"heim-halle\") == 0);",
      "    float pvx584[12] = {0,0,0,0,.12f,-.12f, 0,0,0,0,0,0};",
      "    if (heim584) {",
      "        float ext584 = (dx * iy - dy * ix >= 0.0f) ? -1.0f : 1.0f;",
      "        float gw584 = w * .5f, gh584 = leafH * .53f, gH584 = leafH * .34f;",
      "        pd[1] = .10f; // Glas nur 5 mm vorstehend statt 11 mm",
      "        pu[6] = w - .30f; pu[7] = w - .30f;",
      "        pu[8] = gw584; pu[9] = gw584; pu[10] = w * .44f; pu[11] = gw584;",
      "        pz[6] = .55f; pz[7] = .55f;",
      "        pz[8] = gh584; pz[9] = gh584 + gH584 * .5f - .0225f;",
      "        pz[10] = gh584 + gH584 * .18f; pz[11] = .045f;",
      "        ph[6] = .85f; ph[7] = .85f; ph[8] = gH584; ph[9] = .045f;",
      "        ph[10] = .09f; ph[11] = .20f;",
      "        pw[6] = .055f; pw[7] = .055f; pw[8] = .045f; pw[9] = w * .59f;",
      "        pw[10] = w * .34f; pw[11] = w * .80f;",
      "        pd[6] = .05f; pd[7] = .05f; pd[8] = .028f; pd[9] = .028f;",
      "        pd[10] = .018f; pd[11] = .022f;",
      "        pvx584[6] = ext584 * .085f; pvx584[7] = -ext584 * .085f;",
      "        pvx584[8] = ext584 * .062f; pvx584[9] = ext584 * .062f;",
      "        pvx584[10] = ext584 * .058f; pvx584[11] = ext584 * .056f;",
      "    }",
      "    for (int p = 0; p < 12; p++) {",
      "        if (p >= 6 && !heim584) { d->cpu[p] = -1; continue; }",
      "        d->pu[p] = pu[p]; d->pv[p] = pvx584[p];",
      "        d->pcz[p] = pz[p] + ph[p] * .5f;",
      "        float cx = hx + dx * pu[p], cy = hy + dy * pu[p]; // pv setzt poseDoor",
      "        if (!p) addBoxTex(cx,cy,pz[p],pw[p],pd[p],ph[p],leafCol,-1,TEX_WOOD);",
      "        else if (p == 1) addBox(cx,cy,pz[p],pw[p],pd[p],ph[p],heim584 ? makeColor(96,132,148) : makeColor(78,112,123));",
      "        else if (p >= 6) addBox(cx,cy,pz[p],pw[p],pd[p],ph[p],",
      "                    p == 6 ? makeColor(172,177,182) : p == 7 ? makeColor(150,154,158) :",
      "                    p == 8 || p == 9 ? makeColor(58,50,38) : p == 10 ? makeColor(168,196,208) : makeColor(128,132,136));",
      "        else addBox(cx,cy,pz[p],pw[p],pd[p],ph[p],",
      "                    p == 3 ? makeColor(77,84,86) : makeColor(222,181,99));",
      "        d->cpu[p] = lastCpuBoxIdx;",
      "    }")
))
# ---------- B3: LAB-Eingang statisch (Tabelle, lit4-neutral) ----------
PAIRS.append((
    "        lab522.box(0, -8.7f, 2.70f, 4.6f, 1.3f, 0.14f, makeColor(150, 95, 70), -1, -1, 0, makeColor(150, 95, 70), 0);",
    J("        lab522.box(0, -8.7f, 2.70f, 4.6f, 1.3f, 0.14f, makeColor(150, 95, 70), -1, -1, 0, makeColor(150, 95, 70), 0);",
      "        // 584 Behoerdeneingang als Box-Tabelle (lit4-neutral):",
      "        // Regenleiste, Unterzuege, Wand-Aufhaenger, Pfosten-Fuss-",
      "        // platten/-sockel, Stufe+Matte, Aussenrahmen-Stufen,",
      "        // Klingel-/Namensschild. Spalten: u,v,z0,w,d,h | r,g,b,Pattern",
      "        {",
      "            static const float kLab584[20][6] = {",
      "                {0,-9.36f,2.62f, 4.7f,0.12f,0.22f},",
      "                {-2.0f,-8.7f,2.52f, 0.12f,1.25f,0.18f},",
      "                {2.0f,-8.7f,2.52f, 0.12f,1.25f,0.18f},",
      "                {-2.0f,-8.28f,2.20f, 0.10f,0.08f,0.50f},",
      "                {2.0f,-8.28f,2.20f, 0.10f,0.08f,0.50f},",
      "                {-2.0f,-8.9f,0.0f, 0.44f,0.44f,0.07f},",
      "                {2.0f,-8.9f,0.0f, 0.44f,0.44f,0.07f},",
      "                {-2.0f,-8.9f,0.07f, 0.30f,0.30f,0.18f},",
      "                {2.0f,-8.9f,0.07f, 0.30f,0.30f,0.18f},",
      "                {0,-9.15f,0.0f, 4.2f,0.85f,0.13f},",
      "                {0,-9.30f,0.13f, 2.8f,0.50f,0.025f},",
      "                {-1.86f,-8.38f,0.0f, 0.26f,0.14f,2.62f},",
      "                {1.86f,-8.38f,0.0f, 0.26f,0.14f,2.62f},",
      "                {-1.78f,-8.36f,0.0f, 0.12f,0.10f,2.55f},",
      "                {1.78f,-8.36f,0.0f, 0.12f,0.10f,2.55f},",
      "                {0,-8.38f,2.55f, 4.0f,0.12f,0.18f},",
      "                {2.32f,-8.35f,1.28f, 0.30f,0.05f,0.42f},",
      "                {2.32f,-8.39f,1.42f, 0.08f,0.04f,0.08f},",
      "                {2.32f,-8.385f,1.335f, 0.20f,0.015f,0.025f},",
      "                {2.32f,-8.385f,1.285f, 0.16f,0.015f,0.025f}};",
      "            static const int kLab584C[20][4] = {",
      "                {70,72,70,6},{96,68,44,0},{96,68,44,0},{70,72,70,6},{70,72,70,6},",
      "                {62,64,66,6},{62,64,66,6},{150,146,136,9},{150,146,136,9},{158,152,140,9},",
      "                {45,45,48,-1},{58,60,62,6},{58,60,62,6},{120,90,60,0},{120,90,60,0},",
      "                {58,60,62,6},{165,168,170,6},{40,42,44,-1},{50,52,54,-1},{50,52,54,-1}};",
      "            for (int i584 = 0; i584 < 20; i584++) {",
      "                RGBA c584 = makeColor(kLab584C[i584][0], kLab584C[i584][1], kLab584C[i584][2]);",
      "                lab522.box(kLab584[i584][0], kLab584[i584][1], kLab584[i584][2],",
      "                           kLab584[i584][3], kLab584[i584][4], kLab584[i584][5],",
      "                           c584, -1, -1, kLab584C[i584][3], c584, 0);",
      "            }",
      "        }")
))

# ---------- B4: Fundamentstreifen aussen ----------
PAIRS.append((
    "    lab522.box(7.9f, -8.15f, 0.0f, 12.5f, 0.42f, 0.14f, wallBaseCol, -1, -1, 0, wallBaseCol, 0);",
    J("    lab522.box(7.9f, -8.15f, 0.0f, 12.5f, 0.42f, 0.14f, wallBaseCol, -1, -1, 0, wallBaseCol, 0);",
      "    // 584: dunkler Fundament-Abschluss aussen (Tuerluecke frei).",
      "    lab522.box(-7.9f, -8.42f, 0.0f, 12.4f, 0.18f, 0.22f, makeColor(110, 104, 92), -1, -1, 9, makeColor(110, 104, 92), 0);",
      "    lab522.box(7.9f, -8.42f, 0.0f, 12.4f, 0.18f, 0.22f, makeColor(110, 104, 92), -1, -1, 9, makeColor(110, 104, 92), 0);")
))

# ---------- C1: Tor/Zaun-Boxen als Tabelle ----------
PAIRS.append((
    J("        addBox(-2.1f, -14.5f, -0.15f, 0.3f, 0.3f, 4.05f, makeColor(120, 90, 60));",
      "        addBox(2.1f, -14.5f, -0.15f, 0.3f, 0.3f, 4.05f, makeColor(120, 90, 60));",
      "        // Torbogen: Querbalken mit lesbarem TOR-HESEPE-Schild (beidseitig).",
      "        // Durchfahrtshoehe 3,90 m (Lampe unten 3,63 m), Bulli passt durch.",
      "        addBox(0, -14.5f, 3.90f, 5.0f, 0.34f, 0.85f, makeColor(96, 74, 48));"),
    J("        addBox(-2.1f, -14.5f, -0.15f, 0.3f, 0.3f, 4.05f, makeColor(120, 90, 60));",
      "        addBox(2.1f, -14.5f, -0.15f, 0.3f, 0.3f, 4.05f, makeColor(120, 90, 60));",
      "        // 584: Tor/Zaun-Details als Tabelle (lit4-neutral): Fuss-",
      "        // platten, Kragen, Konsolen, Balken-Endkappen, Fussleisten.",
      "        {",
      "            static const float kTor584[10][6] = {",
      "                {-2.1f,-14.5f,-0.15f, 0.58f,0.58f,0.07f},",
      "                {2.1f,-14.5f,-0.15f, 0.58f,0.58f,0.07f},",
      "                {-2.1f,-14.5f,3.86f, 0.40f,0.44f,0.20f},",
      "                {2.1f,-14.5f,3.86f, 0.40f,0.44f,0.20f},",
      "                {-1.92f,-14.5f,3.45f, 0.18f,0.26f,0.45f},",
      "                {1.92f,-14.5f,3.45f, 0.18f,0.26f,0.45f},",
      "                {-2.52f,-14.5f,3.86f, 0.12f,0.40f,0.93f},",
      "                {2.52f,-14.5f,3.86f, 0.12f,0.40f,0.93f},",
      "                {-15.0f,-14.68f,-0.15f, 26.0f,0.28f,0.16f},",
      "                {15.0f,-14.68f,-0.15f, 26.0f,0.28f,0.16f}};",
      "            static const int kTor584C[10][3] = {",
      "                {62,64,66},{62,64,66},{62,64,66},{62,64,66},{120,90,60},",
      "                {120,90,60},{62,64,66},{62,64,66},{140,134,122},{140,134,122}};",
      "            for (int i584 = 0; i584 < 10; i584++)",
      "                addBox(kTor584[i584][0], kTor584[i584][1], kTor584[i584][2],",
      "                       kTor584[i584][3], kTor584[i584][4], kTor584[i584][5],",
      "                       makeColor(kTor584C[i584][0], kTor584C[i584][1], kTor584C[i584][2]));",
      "        }",
      "        // Torbogen: Querbalken mit lesbarem TOR-HESEPE-Schild (beidseitig).",
      "        // Durchfahrtshoehe 3,90 m (Lampe unten 3,63 m), Bulli passt durch.",
      "        addBox(0, -14.5f, 3.90f, 5.0f, 0.34f, 0.85f, makeColor(96, 74, 48));")
))

# ---------- C2: Zaunpfosten-Kappen in der Schleife ----------
PAIRS.append((
    J("            for (int i = 0; i < 6; i++)",
      "                addBox(postX[i], -14.5f, -0.15f, 0.16f, 0.16f, 2.45f, makeColor(80, 88, 80));",
      "        }"),
    J("            for (int i = 0; i < 6; i++) {",
      "                addBox(postX[i], -14.5f, -0.15f, 0.16f, 0.16f, 2.45f, makeColor(80, 88, 80));",
      "                // 584: Pfostenkappe oben + Kragenband (Pfosten-OK z=2,30).",
      "                addBox(postX[i], -14.5f, 2.30f, 0.26f, 0.26f, 0.09f, makeColor(62, 64, 66));",
      "                addBox(postX[i], -14.5f, 2.02f, 0.22f, 0.22f, 0.10f, makeColor(62, 64, 66));",
      "            }",
      "        }")
))

# ---------- D: Gullys nach der Kanaldeckel-Schleife (Tabelle) ----------
PAIRS.append((
    J("            if (mx < 140.0f) addBoxTex(mx + 15.0f, -34.55f, -0.02f, 1.1f, 0.35f, 0.03f, makeColor(110, 113, 117), TEX_METAL, -1); // 508",
      "        }"),
    J("            if (mx < 140.0f) addBoxTex(mx + 15.0f, -34.55f, -0.02f, 1.1f, 0.35f, 0.03f, makeColor(110, 113, 117), TEX_METAL, -1); // 508",
      "        }",
      "        // 584: eingelassene Gullys mit Rahmen + Rost am Bordstein",
      "        // (Asphalt-OK -0,04; Platte 5 mm darueber). Tabelle statt",
      "        // Einzelliterale (lit4-neutral), einmalig statt je Schleife.",
      "        {",
      "            static const float kGul584[16][6] = {",
      "                {4.4f,-29.91f,-0.035f, 0.72f,0.48f,0.018f},",
      "                {4.4f,-30.12f,-0.017f, 0.72f,0.06f,0.012f},",
      "                {4.4f,-29.70f,-0.017f, 0.72f,0.06f,0.012f},",
      "                {4.07f,-29.91f,-0.017f, 0.06f,0.36f,0.012f},",
      "                {4.73f,-29.91f,-0.017f, 0.06f,0.36f,0.012f},",
      "                {4.4f,-30.03f,-0.017f, 0.60f,0.05f,0.010f},",
      "                {4.4f,-29.91f,-0.017f, 0.60f,0.05f,0.010f},",
      "                {4.4f,-29.79f,-0.017f, 0.60f,0.05f,0.010f},",
      "                {-3.8f,-34.09f,-0.035f, 0.72f,0.48f,0.018f},",
      "                {-3.8f,-34.30f,-0.017f, 0.72f,0.06f,0.012f},",
      "                {-3.8f,-33.88f,-0.017f, 0.72f,0.06f,0.012f},",
      "                {-4.13f,-34.09f,-0.017f, 0.06f,0.36f,0.012f},",
      "                {-3.47f,-34.09f,-0.017f, 0.06f,0.36f,0.012f},",
      "                {-3.8f,-34.21f,-0.017f, 0.60f,0.05f,0.010f},",
      "                {-3.8f,-34.09f,-0.017f, 0.60f,0.05f,0.010f},",
      "                {-3.8f,-33.97f,-0.017f, 0.60f,0.05f,0.010f}};",
      "            static const int kGul584C[16][3] = {",
      "                {52,54,58},{110,113,117},{110,113,117},{110,113,117},{110,113,117},",
      "                {86,89,93},{86,89,93},{86,89,93},{52,54,58},{110,113,117},",
      "                {110,113,117},{110,113,117},{110,113,117},{86,89,93},{86,89,93},{86,89,93}};",
      "            for (int i584 = 0; i584 < 16; i584++)",
      "                addBoxTex(kGul584[i584][0], kGul584[i584][1], kGul584[i584][2],",
      "                          kGul584[i584][3], kGul584[i584][4], kGul584[i584][5],",
      "                          makeColor(kGul584C[i584][0], kGul584C[i584][1], kGul584C[i584][2]), TEX_METAL, -1);",
      "        }")
))

# ---------- E: Aushangkasten am Pfoertnerhaus (Tabelle) ----------
PAIRS.append((
    "addBox(1.9f, -20.2f, 0.85f, 0.55f, 0.4f, 0.45f, makeColor(190, 40, 36));",
    J("addBox(1.9f, -20.2f, 0.85f, 0.55f, 0.4f, 0.45f, makeColor(190, 40, 36));",
      "// 584: verglaster Behoerden-Aushangkasten an der Suedwand des",
      "// Pfoertnerhauses (p29, Wandflaeche y=-20,10) als Box-Tabelle:",
      "// dunkler Metallrahmen, weisser Aushang mit Kopfzeile, Wappen-",
      "// Akzent und Textzeilen hinter Verglasungs-Leisten.",
      "{",
      "    static const float kAus584[14][6] = {",
      "        {8.0f,-20.13f,0.80f, 1.0f,0.12f,1.30f},",
      "        {8.0f,-20.185f,0.89f, 0.86f,0.03f,1.12f},",
      "        {8.0f,-20.2025f,1.915f, 0.86f,0.01f,0.095f},",
      "        {7.72f,-20.2075f,1.88f, 0.16f,0.012f,0.14f},",
      "        {8.08f,-20.2025f,1.775f, 0.54f,0.01f,0.035f},",
      "        {8.0f,-20.2025f,1.595f, 0.70f,0.01f,0.035f},",
      "        {7.96f,-20.2025f,1.415f, 0.62f,0.01f,0.035f},",
      "        {8.03f,-20.2025f,1.235f, 0.66f,0.01f,0.035f},",
      "        {7.84f,-20.2025f,1.055f, 0.34f,0.01f,0.035f},",
      "        {8.0f,-20.21f,0.83f, 0.94f,0.015f,0.05f},",
      "        {8.0f,-20.21f,2.02f, 0.94f,0.015f,0.05f},",
      "        {7.56f,-20.21f,0.89f, 0.05f,0.015f,1.12f},",
      "        {8.44f,-20.21f,0.89f, 0.05f,0.015f,1.12f},",
      "        {8.22f,-20.21f,1.83f, 0.40f,0.015f,0.045f}};",
      "    static const int kAus584C[14][3] = {",
      "        {52,55,60},{238,236,228},{60,64,70},{180,60,50},{70,74,80},",
      "        {70,74,80},{70,74,80},{70,74,80},{70,74,80},{170,200,215},",
      "        {170,200,215},{170,200,215},{170,200,215},{190,215,228}};",
      "    for (int i584 = 0; i584 < 14; i584++)",
      "        addBox(kAus584[i584][0], kAus584[i584][1], kAus584[i584][2],",
      "               kAus584[i584][3], kAus584[i584][4], kAus584[i584][5],",
      "               makeColor(kAus584C[i584][0], kAus584C[i584][1], kAus584C[i584][2]));",
      "}")
))

def patch_file(name):
    p = WT / name
    raw = p.read_bytes()
    assert not raw.startswith(b"\xef\xbb\xbf"), name + " BOM"
    t = raw.decode("utf-8", "surrogateescape")
    assert "\r\n" in t and t.count("\n") == t.count("\r\n"), name + " nicht durchgaengig CRLF"
    for i, (a, b) in enumerate(PAIRS):
        n = t.count(a)
        assert n == 1, f"{name} Paar {i} Anker {n}x: {a[:90]!r}"
        t = t.replace(a, b, 1)
    out = t.encode("utf-8", "surrogateescape")
    assert out.count(b"\n") == out.count(b"\r\n"), name + " CRLF nach Patch kaputt"
    assert not out.startswith(b"\xef\xbb\xbf")
    p.write_bytes(out)
    print("OK", name, "paare=", len(PAIRS), "bytes=", len(out))

if __name__ == "__main__":
    for fn in ("play469_main.cpp", "pV30r_main.cpp"):
        patch_file(fn)
    print("PATCH584 OK")
