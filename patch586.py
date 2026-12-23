# -*- coding: utf-8 -*-
"""586 Patch: beide Mains gespiegelt (CRLF bleibt erhalten).
A) W7.17 Strassenfreiheit Ortskern: Tankmauern/Pumpenreihe/Laternen/
   Schuppen/Hecken an der 2. Reihe/Elektrokasten/Wagen an der Tankstelle.
B) Sparkasse (typ0) + Thomas Philipps (typ1): Tabellen-Applique an der
   Shop476-Front (Rahmen, Vordach, Stufe, ATM, Wagen-Unterstand).
C) Tankstelle: Dach auf Shop-Dachhoehe (kein Schildband-Durchstoss),
   Pumpenreihe frei von der Hauptstrasse, Faszie/Saeulenfuesse/
   Pumpenkurbs/Preismast-Rahmen als Tabelle.
D) Bahnhof Hesepe: Wartehaeuschen-Verglasung, Fahrkartenautomat,
   Bahnsteig-lampen, Warnstreifen, Stele-Schildrahmen (Tabellen).
   Gleisbett/Schienen sind PAK-Geometrie (R-Sichtung) - keine Dublette.
Neue Geometrie komplett als static-const-Tabellen (.rodata) statt
Einzelliterale (kein .lit4/GP-Ueberlauf, Lehre aus 584).
0 neue Texturen, keine neue Welt-PAK, Tuerwege/Kollision unveraendert
(ausser den W7.17-Ruecksetzungen selbst).
"""
import pathlib

WT = pathlib.Path(r"G:\Arnold\VS-Code\Asylheim-PS2\worktrees\586-hesepe-wahrzeichen")
RN = "\r\n"

def J(*lines):
    return RN.join(lines)

PAIRS = []

# ---------- A1: Pumpen-Dach auf Shop-Dachhoehe + schmalerer Sockel ----------
PAIRS.append((
    "float shift=full?0.f:.58f, base=full?4.45f:3.90f;",
    "float shift=full?0.f:.58f, base=full?4.45f:4.68f; // 586: Ortskern-Dach 0,02 ueber Shop-Dachplatte (4,66), kein Durchstoss des Schildbands (3,77..4,33)"
))
PAIRS.append((
    "part(u,0,.025f,1.22f,.92f,.14f,navy,TEX_METAL); // 508 A1 Sockel",
    "part(u,0,.025f,1.22f,.80f,.14f,navy,TEX_METAL); // 508 A1 Sockel // 586: schmaler (Pumpenreihe frei von der Fahrbahn)"
))

# ---------- A2: Pumpenreihe 0,60 m noerdlich ----------
PAIRS.append((
    "Shop476(20,-29.65f,0).pumps(12.4f,3.8f,false);",
    "Shop476(20,-29.05f,0).pumps(12.4f,3.0f,false); // 586/W7.17: Reihe noerdlich, Koerper/Sockel/Kollision frei von der Hauptstrasse (Kante -29,5)"
))
PAIRS.append((
    J("        pumpX488[0]=18.0f+gBuildOffX; pumpY488[0]=-29.65f+gBuildOffY;",
      "        pumpX488[1]=22.0f+gBuildOffX; pumpY488[1]=-29.65f+gBuildOffY;",
      "        pumpWall488[0]=addWallCol(18.0f,-29.65f,1.1f,.86f);",
      "        pumpWall488[1]=addWallCol(22.0f,-29.65f,1.1f,.86f);"),
    J("        pumpX488[0]=18.0f+gBuildOffX; pumpY488[0]=-29.05f+gBuildOffY;",
      "        pumpX488[1]=22.0f+gBuildOffX; pumpY488[1]=-29.05f+gBuildOffY;",
      "        pumpWall488[0]=addWallCol(18.0f,-29.05f,1.1f,.62f); // 586: Tiefe = Koerper (.62), Suedkante -29,36 frei",
      "        pumpWall488[1]=addWallCol(22.0f,-29.05f,1.1f,.62f);")
))

# ---------- C: Tankstellen-Applique als Tabelle (nach Pumpen-Tracking) ----------
PAIRS.append((
    "        } // 496: 488-Tracking an Shop476-Pumpen",
    J("        } // 496: 488-Tracking an Shop476-Pumpen",
      "        // 586: Tankstellen-Applique (Tabelle, achsgleich): Dach-",
      "        // Faszie/Lippe, Saeulen-Fussplatten/-kragen, Pumpenkurbs,",
      "        // Preismast-Fuss + Schildrahmen. Saeulen hier = Shop476-",
      "        // Saeulen (14,52/25,48, -28,37) aus pumps().",
      "        {",
      "            static const float kTan586[13][6] = {",
      "                {20.0f,-30.05f,4.86f, 12.5f,0.12f,0.28f},",
      "                {20.0f,-30.02f,4.60f, 12.4f,0.18f,0.10f},",
      "                {14.52f,-28.37f,0.0f, 0.52f,0.52f,0.12f},",
      "                {25.48f,-28.37f,0.0f, 0.52f,0.52f,0.12f},",
      "                {14.52f,-28.37f,4.32f, 0.46f,0.46f,0.16f},",
      "                {25.48f,-28.37f,4.32f, 0.46f,0.46f,0.16f},",
      "                {18.0f,-29.02f,0.0f, 1.5f,0.85f,0.10f},",
      "                {22.0f,-29.02f,0.0f, 1.5f,0.85f,0.10f},",
      "                {14.8f,-29.2f,0.0f, 0.52f,0.52f,0.16f},",
      "                {14.8f,-29.2f,3.28f, 1.74f,0.20f,0.09f},",
      "                {14.8f,-29.2f,2.80f, 1.74f,0.20f,0.09f},",
      "                {14.0f,-29.2f,3.05f, 0.10f,0.20f,0.57f},",
      "                {15.6f,-29.2f,3.05f, 0.10f,0.20f,0.57f}};",
      "            static const int kTan586C[13][3] = {",
      "                {48,180,185},{28,56,66},{120,124,124},{120,124,124},",
      "                {140,146,150},{140,146,150},{172,168,158},{172,168,158},",
      "                {150,146,136},{42,52,59},{42,52,59},{42,52,59},{42,52,59}};",
      "            for (int i586 = 0; i586 < 13; i586++)",
      "                addBox(kTan586[i586][0], kTan586[i586][1], kTan586[i586][2],",
      "                       kTan586[i586][3], kTan586[i586][4], kTan586[i586][5],",
      "                       makeColor(kTan586C[i586][0], kTan586C[i586][1], kTan586C[i586][2]));",
      "        }")
))

# ---------- A3: Tankwagen an die Hofgasse (gemeinsamer Blockanfang) ----------
PAIRS.append((
    J("        // R10: Wagen laengs am Ostende des Vorplatzes (frueher zwischen",
      "        // den Saeulen: Kollisionsbox lag ueber der physischen Tuerlinie",
      "        // und versperrte den einzigen Zugang zur Ladentuer).",
      "        int limo559 = addMeshInst(kCar559NearA[0], 23.9f, -29.0f, 0.0f, 1.5708f, 1.0f, 1.0f, 1.0f, // 559"),
    J("        // 586/W7.17: Wagen laengs an der Hofgasse parken statt am",
      "        // Vorplatz (nur 1,15 m tief: Laengswagen ragte 1,9 m in die",
      "        // Hauptstrasse). Tuerzugang am Vorplatz bleibt frei.",
      "        int limo559 = addMeshInst(kCar559NearA[0], 27.5f, -44.3f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, // 559")
))
PAIRS.append((
    "car574CreateFollowers(0, limo559, 23.9f, -29.0f, 1.5708f, 116, 121, 131, 0); // 574a: LIMO-Folgen (statisch)",
    "car574CreateFollowers(0, limo559, 27.5f, -44.3f, 0.0f, 116, 121, 131, 0); // 574a: LIMO-Folgen (statisch)"
))

# ---------- A4: Elektrokasten weg von der Tankstellen-Westwand ----------
PAIRS.append((
    J("addMeshInst(MESH_UTILITY_BOX, 15.2f, -24.3f, 0.0f, 0.3f, 1.4f, 1.4f, 1.0f, 155, 160, 155, 58.0f);",
      "        addCollisionBox(15.2f, -24.3f, 1.3f, 1.1f);"),
    J("addMeshInst(MESH_UTILITY_BOX, 14.1f, -24.3f, 0.0f, 0.3f, 1.4f, 1.4f, 1.0f, 155, 160, 155, 58.0f); // 586: westlich der Wand (frei statt Wanddurchdringung)",
      "        addCollisionBox(14.1f, -24.3f, 1.3f, 1.1f);")
))

# ---------- A5: Laternen aus der Fahrbahn (Ecke x=-30, Rueckgasse) ----------
PAIRS.append((
    "{-30, -29.05f, -1}, {-15, -29.05f, -1}, {15, -29.05f, -1}, {30, -29.05f, -1},",
    "{-27.5f, -28.85f, -1}, {-15, -29.05f, -1}, {15, -29.05f, -1}, {30, -29.05f, -1}, // 586/W7.17: Ecke aus der Verbindung x=-30 auf den Gehweg"
))
PAIRS.append((
    "{-20.0f, -55.2f, -1.0f}, {18.0f, -55.2f, -1.0f},",
    "{-20.0f, -55.8f, -1.0f}, {18.0f, -55.8f, -1.0f}, // 586/W7.17: suedlicher Verge statt Fahrbahn-Suedkante (-55,3)"
))

# ---------- A6: Hecken 2. Reihe buendig an der Hauswand ----------
PAIRS.append((
    "float hedgeY = gb->y + frontDir * (gb->d * 0.5f + 0.75f);",
    J("float hedgeOff = (gb->y < -47.0f) ? 0.12f : 0.75f; // 586/W7.17: 2. Reihe (Hofgasse) buendig statt 0,75 m vor der Wand auf der Gasse",
      "            float hedgeY = gb->y + frontDir * (gb->d * 0.5f + hedgeOff);")
))

# ---------- A7: Hofgassen-Schuppen entfallen (standen auf der Gasse) ----------
PAIRS.append((
    J("        // Schuppen: Mittelstreifen (4) + Hofgasse suedlich (2).",
      "        static const float shedXY2[6][2] = {{-25.5f, -15.9f}, {-10.5f, -15.9f},",
      "                                            {10.5f, -15.9f}, {25.5f, -15.9f},",
      "                                            {-48.0f, -43.4f}, {24.0f, -43.4f}};",
      "        for (int si3 = 0; si3 < 6; si3++) {"),
    J("        // Schuppen Mittelstreifen (4). 586/W7.17: die 2 Hofgassen-",
      "        // Schuppen entfallen (Gasse nur 3,5 m zwischen den Reihen:",
      "        // sie standen mitten auf der Fahrbahn, kein Platz daneben).",
      "        static const float shedXY2[4][2] = {{-25.5f, -15.9f}, {-10.5f, -15.9f},",
      "                                            {10.5f, -15.9f}, {25.5f, -15.9f}};",
      "        for (int si3 = 0; si3 < 4; si3++) {")
))

# ---------- A8: Tankmauern kuerzer/noerdlich ----------
PAIRS.append((
    J("        addBox(13.2f, -28.6f, 0.0f, 0.3f, 3.2f, 0.8f, makeColor(168, 160, 140));",
      "        addBox(26.8f, -28.6f, 0.0f, 0.3f, 3.2f, 0.8f, makeColor(168, 160, 140));",
      "        addCollisionBox(13.2f, -28.6f, 0.45f, 3.2f);",
      "        addCollisionBox(26.8f, -28.6f, 0.45f, 3.2f);"),
    J("        // 586/W7.17: Tankmauern kuerzer + noerdlich (Suedende -28,6",
      "        // statt -30,2 auf der Hauptstrasse).",
      "        addBox(13.2f, -27.9f, 0.0f, 0.3f, 1.4f, 0.8f, makeColor(168, 160, 140));",
      "        addBox(26.8f, -27.9f, 0.0f, 0.3f, 1.4f, 0.8f, makeColor(168, 160, 140));",
      "        addCollisionBox(13.2f, -27.9f, 0.45f, 1.4f);",
      "        addCollisionBox(26.8f, -27.9f, 0.45f, 1.4f);")
))

# ---------- B: Sparkasse (typ0) + Thomas Philipps (typ1) Front-Applique ----------
PAIRS.append((
    J("        core.front(b->typ,w,false);",
      "        addBoxTex(x,y,wh,w+.51f,d+.51f,.31f,makeColor(54,63,69),TEX_METAL,-1);"),
    J("        core.front(b->typ,w,false);",
      "        if(b->typ==0) { // 586: Sparkasse - Schildrahmen rot, Vordach-",
      "            // Unterleuchte, Eingangsstufen+Matte, Sockelstreifen,",
      "            // ATM-Nische mit Pfosten/Daechtchen/Tastatur, Eckfinnen.",
      "            // Spalten: u,v,z0,w,d,h | r,g,b,Tex(1=Metal,2=Stone),Glow",
      "            static const float kSpa586[16][6] = {",
      "                {0,-0.46f,5.24f, 5.9f,0.14f,0.16f},",
      "                {0,-0.46f,3.16f, 5.9f,0.14f,0.16f},",
      "                {-2.93f,-0.46f,4.27f, 0.16f,0.14f,2.0f},",
      "                {2.93f,-0.46f,4.27f, 0.16f,0.14f,2.0f},",
      "                {0,-1.30f,2.70f, 11.6f,0.30f,0.06f},",
      "                {0,-0.75f,-0.02f, 2.4f,0.90f,0.10f},",
      "                {0,-0.38f,0.04f, 2.0f,0.45f,0.08f},",
      "                {0,-1.05f,0.08f, 1.6f,0.50f,0.025f},",
      "                {-3.4f,-0.30f,0.0f, 4.6f,0.18f,0.30f},",
      "                {3.4f,-0.30f,0.0f, 4.6f,0.18f,0.30f},",
      "                {-1.95f,-0.52f,0.12f, 0.12f,0.30f,1.74f},",
      "                {-1.05f,-0.52f,0.12f, 0.12f,0.30f,1.74f},",
      "                {-1.5f,-0.62f,1.84f, 1.05f,0.55f,0.10f},",
      "                {-1.5f,-0.76f,0.78f, 0.30f,0.04f,0.12f},",
      "                {-5.85f,-0.35f,2.90f, 0.18f,0.30f,3.40f},",
      "                {5.85f,-0.35f,2.90f, 0.18f,0.30f,3.40f}};",
      "            static const int kSpa586C[16][5] = {",
      "                {199,25,38,0,0},{199,25,38,0,0},{199,25,38,0,0},{199,25,38,0,0},",
      "                {240,238,225,0,1},{150,146,136,2,0},{168,164,152,2,0},{45,45,48,0,0},",
      "                {88,82,74,2,0},{88,82,74,2,0},{199,25,38,0,0},{199,25,38,0,0},",
      "                {40,54,64,0,0},{183,195,201,1,0},{199,25,38,0,0},{199,25,38,0,0}};",
      "            for (int i586 = 0; i586 < 16; i586++)",
      "                core.part(kSpa586[i586][0], kSpa586[i586][1], kSpa586[i586][2],",
      "                          kSpa586[i586][3], kSpa586[i586][4], kSpa586[i586][5],",
      "                          makeColor(kSpa586C[i586][0], kSpa586C[i586][1], kSpa586C[i586][2]),",
      "                          kSpa586C[i586][3]==1?TEX_METAL:(kSpa586C[i586][3]==2?TEX_STONE:-1),",
      "                          kSpa586C[i586][4]!=0);",
      "        } else if(b->typ==1) { // 586: Thomas Philipps - Schildrahmen",
      "            // blau, Gelb-Linie, Eingangs-Vordach mit Pfosten/Fuessen,",
      "            // Einkaufswagen-Unterstand mit 3 Wagen (ostw. der Tuer).",
      "            static const float kTp586[25][6] = {",
      "                {0,-0.56f,5.72f, 6.3f,0.14f,0.18f},",
      "                {0,-0.56f,3.22f, 6.3f,0.14f,0.18f},",
      "                {-3.08f,-0.56f,4.52f, 0.16f,0.14f,2.52f},",
      "                {3.08f,-0.56f,4.52f, 0.16f,0.14f,2.52f},",
      "                {0,-0.40f,3.05f, 13.0f,0.10f,0.22f},",
      "                {0,-0.72f,2.78f, 3.4f,1.25f,0.12f},",
      "                {0,-1.37f,2.66f, 3.4f,0.08f,0.30f},",
      "                {-1.55f,-1.35f,0.0f, 0.12f,0.12f,2.78f},",
      "                {1.55f,-1.35f,0.0f, 0.12f,0.12f,2.78f},",
      "                {-1.55f,-1.35f,0.0f, 0.30f,0.30f,0.10f},",
      "                {1.55f,-1.35f,0.0f, 0.30f,0.30f,0.10f},",
      "                {-3.3f,-0.97f,2.30f, 2.2f,0.90f,0.08f},",
      "                {-4.3f,-0.62f,0.0f, 0.10f,0.10f,2.30f},",
      "                {-2.3f,-0.62f,0.0f, 0.10f,0.10f,2.30f},",
      "                {-4.3f,-1.32f,0.0f, 0.10f,0.10f,2.30f},",
      "                {-2.3f,-1.32f,0.0f, 0.10f,0.10f,2.30f},",
      "                {-3.3f,-0.62f,0.95f, 2.1f,0.06f,0.08f},",
      "                {-4.3f,-0.97f,0.95f, 0.06f,0.75f,0.08f},",
      "                {-2.3f,-0.97f,0.95f, 0.06f,0.75f,0.08f},",
      "                {-3.9f,-0.97f,0.02f, 0.42f,0.62f,0.78f},",
      "                {-3.9f,-1.30f,0.82f, 0.40f,0.06f,0.06f},",
      "                {-3.3f,-0.97f,0.02f, 0.42f,0.62f,0.78f},",
      "                {-3.3f,-1.30f,0.82f, 0.40f,0.06f,0.06f},",
      "                {-2.7f,-0.97f,0.02f, 0.42f,0.62f,0.78f},",
      "                {-2.7f,-1.30f,0.82f, 0.40f,0.06f,0.06f}};",
      "            static const int kTp586C[25][5] = {",
      "                {23,58,107,0,0},{23,58,107,0,0},{23,58,107,0,0},{23,58,107,0,0},",
      "                {214,178,92,0,0},{40,54,64,1,0},{23,58,107,0,0},{120,126,132,1,0},",
      "                {120,126,132,1,0},{150,146,136,2,0},{150,146,136,2,0},{40,54,64,1,0},",
      "                {120,126,132,1,0},{120,126,132,1,0},{120,126,132,1,0},{120,126,132,1,0},",
      "                {183,195,201,1,0},{183,195,201,1,0},{183,195,201,1,0},{150,165,175,1,0},",
      "                {199,25,38,0,0},{150,165,175,1,0},{199,25,38,0,0},{150,165,175,1,0},",
      "                {199,25,38,0,0}};",
      "            for (int i586 = 0; i586 < 25; i586++)",
      "                core.part(kTp586[i586][0], kTp586[i586][1], kTp586[i586][2],",
      "                          kTp586[i586][3], kTp586[i586][4], kTp586[i586][5],",
      "                          makeColor(kTp586C[i586][0], kTp586C[i586][1], kTp586C[i586][2]),",
      "                          kTp586C[i586][3]==1?TEX_METAL:(kTp586C[i586][3]==2?TEX_STONE:-1),",
      "                          kTp586C[i586][4]!=0);",
      "        }",
      "        addBoxTex(x,y,wh,w+.51f,d+.51f,.31f,makeColor(54,63,69),TEX_METAL,-1);")
))

# ---------- D: Bahnhof - Verglasung/Automat/Lampen/Warnstreifen/Stele ----------
PAIRS.append((
    J("    addSignQuad(20, 341.06f, -395.5f, 2.62f, 2.8f, 0.55f, 0.0f); // 522e: zur Tafel gedreht (Normalen +-x)",
      "    addSignQuad(20, 340.94f, -395.5f, 2.62f, 2.8f, 0.55f, 3.14159f); // 522e"),
    J("    addSignQuad(20, 341.06f, -395.5f, 2.97f, 2.8f, 0.55f, 0.0f); // 522e: zur Tafel gedreht (Normalen +-x) // 586: Quad-Mitte auf Tafelmitte (2,62..3,32)",
      "    addSignQuad(20, 340.94f, -395.5f, 2.97f, 2.8f, 0.55f, 3.14159f); // 522e",
      "    // 586: Wartehaeuschen-Verglasung (West+Enden, Ost offen zum",
      "    // Gleis), Fahrkartenautomat, 2 Bahnsteig-lampen, gelber",
      "    // Warnstreifen neben der weissen Kante, Stele-Schildrahmen.",
      "    // Gleisbett/Schienen/Schwellen liegen in der PAK-Welt",
      "    // (Sichtung R1: zwei Gleiskoeper sichtbar) - keine Dublette.",
      "    // Spalten: u,v,z0,w,d,h | r,g,b,Pattern,Glow, shape482-Marke",
      "    {",
      "        static const float kBah586[24][6] = {",
      "            {-3.0f,-0.95f,0.55f, 2.8f,0.06f,1.75f},",
      "            {0.0f,-0.95f,0.55f, 2.8f,0.06f,1.75f},",
      "            {3.0f,-0.95f,0.55f, 2.8f,0.06f,1.75f},",
      "            {-4.5f,0.0f,0.55f, 0.06f,1.84f,1.75f},",
      "            {4.5f,0.0f,0.55f, 0.06f,1.84f,1.75f},",
      "            {0.0f,-0.95f,0.25f, 9.1f,0.10f,0.16f},",
      "            {0.0f,-0.95f,2.32f, 9.1f,0.10f,0.14f},",
      "            {-4.5f,0.0f,0.25f, 0.10f,2.0f,0.16f},",
      "            {4.5f,0.0f,0.25f, 0.10f,2.0f,0.16f},",
      "            {-1.5f,-0.95f,0.55f, 0.12f,0.10f,1.75f},",
      "            {1.5f,-0.95f,0.55f, 0.12f,0.10f,1.75f},",
      "            {6.2f,-0.85f,0.25f, 0.85f,0.55f,0.08f},",
      "            {6.2f,-0.85f,0.25f, 0.75f,0.45f,1.55f},",
      "            {6.2f,-0.60f,1.12f, 0.50f,0.05f,0.45f},",
      "            {6.2f,-0.60f,0.82f, 0.34f,0.05f,0.10f},",
      "            {6.2f,-0.85f,1.84f, 0.82f,0.52f,0.16f},",
      "            {6.2f,-0.60f,1.60f, 0.62f,0.05f,0.14f},",
      "            {20.0f,-1.05f,0.25f, 0.12f,0.12f,3.40f},",
      "            {20.0f,-1.05f,3.65f, 0.34f,0.34f,0.22f},",
      "            {20.0f,-1.05f,3.87f, 0.44f,0.44f,0.08f},",
      "            {-20.0f,-1.05f,0.25f, 0.12f,0.12f,3.40f},",
      "            {-20.0f,-1.05f,3.65f, 0.34f,0.34f,0.22f},",
      "            {-20.0f,-1.05f,3.87f, 0.44f,0.44f,0.08f},",
      "            {0.0f,0.68f,0.25f, 67.7f,0.20f,0.035f}};",
      "        static const int kBah586C[24][6] = {",
      "            {150,190,205,0,1,1},{150,190,205,0,1,1},{150,190,205,0,1,1},",
      "            {150,190,205,0,1,1},{150,190,205,0,1,1},",
      "            {92,96,100,0,0,1},{92,96,100,0,0,1},",
      "            {92,96,100,0,0,1},{92,96,100,0,0,1},",
      "            {92,96,100,0,0,1},{92,96,100,0,0,1},",
      "            {150,146,138,0,0,1},",
      "            {58,78,110,0,0,1},",
      "            {176,226,232,0,1,0},",
      "            {40,44,48,0,0,0},",
      "            {238,240,236,0,0,1},",
      "            {23,58,107,0,1,0},",
      "            {52,56,60,0,0,1},{255,214,140,0,1,1},{52,56,60,0,0,1},",
      "            {52,56,60,0,0,1},{255,214,140,0,1,1},{52,56,60,0,0,1},",
      "            {198,172,84,0,0,0}};",
      "        for (int i586 = 0; i586 < 24; i586++) {",
      "            int n586 = st.box(kBah586[i586][0], kBah586[i586][1], kBah586[i586][2],",
      "                              kBah586[i586][3], kBah586[i586][4], kBah586[i586][5],",
      "                              makeColor(kBah586C[i586][0], kBah586C[i586][1], kBah586C[i586][2]),",
      "                              -1, -1, kBah586C[i586][3], kBah586C[i586][4]);",
      "            if (n586 >= 0 && kBah586C[i586][5]) d4Wall482[n586] = 1; // wie Wartehallen-Pfosten",
      "        }",
      "        { // Stele-Schildrahmen weiss um die blaue Tafel (achsgleich)",
      "            static const float kSte586[4][6] = {",
      "                {341.0f,-395.5f,3.30f, 0.16f,3.16f,0.12f},",
      "                {341.0f,-395.5f,2.56f, 0.16f,3.16f,0.10f},",
      "                {341.0f,-397.05f,2.57f, 0.16f,0.10f,0.90f},",
      "                {341.0f,-393.95f,2.57f, 0.16f,0.10f,0.90f}};",
      "            for (int i586 = 0; i586 < 4; i586++)",
      "                addBox(kSte586[i586][0], kSte586[i586][1], kSte586[i586][2],",
      "                       kSte586[i586][3], kSte586[i586][4], kSte586[i586][5],",
      "                       makeColor(238,240,236));",
      "        }",
      "    }")
))

# ---------- A9: keine Fronthecke an haus45/46 (Gartenstreifen < Breite) ----------
PAIRS.append((
    J("float hedgeOff = (gb->y < -47.0f) ? 0.12f : 0.75f; // 586/W7.17: 2. Reihe (Hofgasse) buendig statt 0,75 m vor der Wand auf der Gasse",
      "            float hedgeY = gb->y + frontDir * (gb->d * 0.5f + hedgeOff);"),
    J("float hedgeOff = (gb->y < -47.0f) ? 0.12f : 0.75f; // 586/W7.17: 2. Reihe (Hofgasse) buendig statt 0,75 m vor der Wand auf der Gasse",
      "            if (gb->y < -54.0f) continue; // 586/W7.17: haus45/46 Gartenstreifen zur Rueckgasse nur 0,2 m - keine Hecke auf der Gasse",
      "            float hedgeY = gb->y + frontDir * (gb->d * 0.5f + hedgeOff);")
))

# ---------- Zusatz je Datei (Tankwagen-Folgeparts unterscheiden sich) ----------
EXTRA = {
    "play469_main.cpp": [
        (J("          for (int wi509 = 0; wi509 < 4; wi509++)",
           "              tw509[wi509] = addMeshInst((wi509 % 2 == 0) ? kCar559WheelR[0] : kCar559WheelL[0], 23.9f, -29.0f, 0.0f, 1.5708f, 1.0f, 1.0f, 1.0f, 128, 128, 128, 100.0f); // 559",
           "          for (int wi509 = 0; wi509 < 2; wi509++)",
           "              td509[wi509] = addMeshInst(wi509 ? kCar559DoorR[0] : kCar559DoorL[0], 23.9f, -29.0f, 0.0f, 1.5708f, 1.0f, 1.0f, 1.0f, 116, 121, 131, 100.0f); // 559",
           "          float ta509[2] = {0.0f, 0.0f};",
           "          car509Extras(0, 23.9f, -29.0f, 1.5708f, 0.0f, 0.0f, tw509, td509, ta509, true, 0); } // 509u: statisch, keine Kopplung",
           "        addCollisionBox(23.9f, -29.0f, 1.95f, 4.85f); // 509r: Kasten an neue Masse"),
         J("          for (int wi509 = 0; wi509 < 4; wi509++)",
           "              tw509[wi509] = addMeshInst((wi509 % 2 == 0) ? kCar559WheelR[0] : kCar559WheelL[0], 27.5f, -44.3f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 128, 128, 128, 100.0f); // 559",
           "          for (int wi509 = 0; wi509 < 2; wi509++)",
           "              td509[wi509] = addMeshInst(wi509 ? kCar559DoorR[0] : kCar559DoorL[0], 27.5f, -44.3f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 116, 121, 131, 100.0f); // 559",
           "          float ta509[2] = {0.0f, 0.0f};",
           "          car509Extras(0, 27.5f, -44.3f, 0.0f, 0.0f, 0.0f, tw509, td509, ta509, true, 0); } // 509u: statisch, keine Kopplung",
           "        addCollisionBox(27.5f, -44.3f, 4.85f, 1.95f); // 509r: Kasten an neue Masse (586: Hofgasse, laengs X)")),
    ],
    "pV30r_main.cpp": [
        ("addCollisionBox(23.9f, -29.0f, 1.85f, 4.5f);",
         "addCollisionBox(27.5f, -44.3f, 4.5f, 1.85f); // 586: Hofgasse laengs X (W7.17)"),
    ],
}

def patch_file(name):
    p = WT / name
    raw = p.read_bytes()
    assert not raw.startswith(b"\xef\xbb\xbf"), name + " BOM"
    t = raw.decode("utf-8", "surrogateescape")
    assert "\r\n" in t and t.count("\n") == t.count("\r\n"), name + " nicht durchgaengig CRLF"
    pairs = PAIRS + EXTRA.get(name, [])
    for i, (a, b) in enumerate(pairs):
        n = t.count(a)
        assert n == 1, f"{name} Paar {i} Anker {n}x: {a[:90]!r}"
        t = t.replace(a, b, 1)
    out = t.encode("utf-8", "surrogateescape")
    assert out.count(b"\n") == out.count(b"\r\n"), name + " CRLF nach Patch kaputt"
    assert not out.startswith(b"\xef\xbb\xbf")
    p.write_bytes(out)
    print("OK", name, "paare=", len(pairs), "bytes=", len(out))

if __name__ == "__main__":
    for fn in ("play469_main.cpp", "pV30r_main.cpp"):
        patch_file(fn)
    print("PATCH586 OK")

