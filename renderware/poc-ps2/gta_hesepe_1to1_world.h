// gta_hesepe_1to1_world.h - PS2 1:1 Bramsche-Hesepe Welt-Streamer und
// Fern-Kulissen-Generator (1600 m x 1600 m, Ursprung (0,0) = LAB-Halle).
// Quelle: hesepe_real_data.h (Pass-3-Stand, liegt im selben
// Verzeichnis und wird unten per #include gebunden).
// Reines C++98 fuer ee-g++ 3.2.3: keine C++11-Schreibweise, kein Heap.
// Diese Datei ist eigenstaendig: Host-Adapter HesepeWorldHost liefert
// addRotBox/addWallCol/addTreeMesh plus maxBoxes/maxWalls/maxMeshes.
//
// GESCHUETZTER KERN (bleibt zu 100 % unveraendert, Bestand in
// main_ps2.cpp): [-58..+58] x [-72..+18]. LAB-Halle, Vorplatz und die
// 5 Portal-Tueren liegen darin. Der Builder ueberspringt jedes
// Gebaeude, jede Bodenflaeche und jede Wand, deren Grundriss den Kern
// beruehrt, Strassen deren Mittelpunkt im Kern liegt und jeden Baum
// mit Punkt im Kern. Mit Pass-3-Daten: 4 Gebaeude, 2 Strassen,
// 4 Bodenflaechen entfallen (coreSkipped=10, exakt gemessen).
//
// MAKRO-BUDGET (Pass-3-Daten exakt gemessen, Builder zaehlt dynamisch):
//   Bodenflaecken  98 Boxen (102 minus Kern-Treffer, 0 walls)
//   Strassen      152 Boxen (154 minus Kern-Treffer)
//   Randmarken     50 Boxen (25 x B68/B218-Segmente, je 2 gelb)
//   Gebaeude      430 Boxen (215 x Rumpf+Dach ausserhalb Kern)
//   Extras           3 Boxen (Kirchturm-Spitze 1, Bahnhof 2)
//   Baum-Kronen   141 Boxen (47 Cluster x 3 Fern-Silhouetten)
//   SUMME CLI      874 Boxen (Selbstgrenze 1024, s. u.)
//   Waende         215 AABB-Kollisionen (1 je Gebaeude, Grenze 280)
//   Baum-Meshes    130 (lodTier 0 je 4, lodTier 1 je 2, Grenze 140)
//   Kern-Schutz zaehlt coreSkipped=10, budgetSkipped bleibt 0.
// Prioritaet bei knappem Pool: Boden, Strassen, Gebaeude, Kronen,
// Meshes zuletzt. Ueberschuss zaehlt budgetSkipped, nie Ueberlauf.
//
// ENGINE-LIMITS (Ist-Stand main_ps2.cpp, geprueft):
//   cpuBoxes[3072], cpuMeshes[320], wallCols[384], allAtomics[3072],
//   Bulli-Klemme x[-56,+56] y[-70,+12], Bulli-Top 11 m/s x Motorstufe.
//   Bestand beim Weltbau (Kombi-Audit): cpuBoxes 1582, wallCols 180,
//   cpuMeshes 237. Plus Makro 874/215/130 = 2456/395/367 gesamt.
// EMPFOHLENE POOL-GROESSEN (Integrations-Diff, s. HOOK unten):
//   kMaxCpuBoxes 3600, kMaxWallCols 900, kMaxCpuMeshes 512.
//   RAM: CpuBox ~96 B x 3600 = 345600 B, WallCol 16 B x 900 = 14400 B,
//   CpuMeshInst ~48 B x 512 = 24576 B, Summe ~385 KB, locker unter 1 MB.
//   Makro-Anteil allein: 874 x 96 + 215 x 16 + 130 x 48 = 93584 B.
//   WICHTIG: Makro-Boxen nur per appendCpuBox (CPU-Liste), KEINE
//   librw-Geometry/Atomic je Box, sonst laeuft allAtomics[3072] voll.
//   Fern-Sicht 450 m und Grid-Culling stellt der Host; Baum-Meshes
//   melden maxDist 450, Boden-/Strassen-Boxen sind flache Weit-Sicht.
//
// GTA-HESEPE-1TO1 HOOK (main_ps2.cpp, spaeterer Integrations-Schritt):
//   1) #include "gta_hesepe_1to1_world.h" und "hesepe_real_data.h".
//   2) Adapter addRotBox: Achsen aus yawRad um Z, appendCpuBox, danach
//      pattern=0, colB=col, texTop/texSide aus den HESEPE_TEX_-Codes
//      setzen (Codes = TEX_-Enum in main_ps2.cpp, -1 = keine Textur).
//      Rueckgabe 0 wenn appendCpuBox -1 liefert (Pool voll).
//   3) Adapter addWallCol: WallCol{minX,maxX,minY,maxY} in wallCols[].
//   4) Adapter addTreeMesh: addMeshInst(kind==HESEPE_TREE_PINE ?
//      MESH_TREE_PINE : MESH_TREE_OAK, x, y, z, yaw, s, s, s, 128,128,
//      128, maxDist). OAK=4, PINE=5 in meshes_embedded.h.
//   5) Host vor Aufruf: maxBoxes=3600, numBoxes=numCpuBoxes,
//      maxWalls=900, numWalls=numWallCols, maxMeshes=512,
//      numMeshes=numCpuMeshes. Builder zaehlt die Host-Zaehler selbst
//      mit (Adapter-Rueckgaben nur 1/0), so ist Ueberlauf unmoeglich.
//   6) Klemmen ersetzen: bulliX=hesepeClampX(bulliX) und
//      bulliY=hesepeClampY(bulliY) statt clampf auf [-56,+56] bzw.
//      [-70,+12]; Spieler ebenso (nur ausserhalb Portal-Raeume).
//   7) Tempo: float topKmhLim=hesepeBulliTopMs(bulliMotorLv,
//      hesepeOnHighway(bulliX,bulliY)); bulliSpeed darin klemmen.
//      Dorf ~40..60 km/h wie bisher, B68/B218 78..95 km/h sanft.
//   8) Aufruf einmalig beim Weltbau nach Bestand und vor erstem Bild:
//      gtaHesepeBuildMacroWorld(&host, &stats);
//   9) Pool-Groessen im Diff anpassen (s. RAM oben), sonst greift die
//      Selbstgrenze des Builders und der Rest zaehlt budgetSkipped.
#ifndef ASYLHEIM_GTA_HESEPE_1TO1_WORLD_H
#define ASYLHEIM_GTA_HESEPE_1TO1_WORLD_H

#include <math.h>
#include "hesepe_real_data.h"

// Volle Weltgrenze in Metern: Karte [-250..+1350] x [-1150..+450] mit
// je 10 m Sicherheitsrand. Deckt LAB, B68/B218, Markt, Ortskern und
// Bahnhof Hesepe ab (allesamt mit Abstand innerhalb der Klemme).
static const float kHesepeWorldMinX = -240.0f;
static const float kHesepeWorldMaxX = 1340.0f;
static const float kHesepeWorldMinY = -1140.0f;
static const float kHesepeWorldMaxY = 440.0f;

// Geschuetzter Bestandskern um das LAB (s. Kopf-Kommentar).
static const float kHesepeCoreMinX = -58.0f;
static const float kHesepeCoreMaxX = 58.0f;
static const float kHesepeCoreMinY = -72.0f;
static const float kHesepeCoreMaxY = 18.0f;

// Selbstgrenzen des Makro-Builders (hart, unabhaengig vom Host-Pool).
// Liegen ueber den Pass-3-Ist-Werten 874/215/130 (219 Gebaeude,
// 154 Strassen, 102 Flaechen, 47 Baumanker) mit Reserve, sodass
// budgetSkipped gegen die echten Daten exakt 0 bleibt.
static const int kHesepeMacroMaxBoxes = 1024;
static const int kHesepeMacroMaxWalls = 280;
static const int kHesepeMacroMaxMeshes = 140;

// Empfohlene Gesamt-Pools der Engine nach der Integration (s. Kopf).
static const int kHesepeRecMaxBoxes = 3600;
static const int kHesepeRecMaxWalls = 900;
static const int kHesepeRecMaxMeshes = 512;

// Textur-Codes = TEX_-Enum in main_ps2.cpp (texTileWorld-Reihenfolge).
enum HesepeTexCode {
    HESEPE_TEX_NONE = -1,
    HESEPE_TEX_STONE = 0,
    HESEPE_TEX_PLASTER = 1,
    HESEPE_TEX_ASPHALT = 2,
    HESEPE_TEX_WOOD = 3,
    HESEPE_TEX_ROOF = 4,
    HESEPE_TEX_BRICK = 5,
    HESEPE_TEX_GRASS = 6,
    HESEPE_TEX_HEDGE = 8,
    HESEPE_TEX_METAL = 9
};

// Baum-Arten an den Host (Adapter bildet auf MESH_TREE_* ab).
enum HesepeTreeKindCode {
    HESEPE_TREE_OAK = 0,
    HESEPE_TREE_PINE = 1
};

// Rollen aus hesepe_real_data.h mit Extra-Bauwerk (s. Kopf).
enum HesepeRoleCode {
    HESEPE_ROLE_MARKT = 6,
    HESEPE_ROLE_KIRCHE = 9,
    HESEPE_ROLE_BAHNHOF = 10
};

// Buchungs-Gruppen fuer die Zaehler in HesepeWorldStats.
enum HesepeBoxCatCode {
    HESEPE_CAT_LAND = 0,
    HESEPE_CAT_ROAD = 1,
    HESEPE_CAT_MARK = 2,
    HESEPE_CAT_BUILD = 3,
    HESEPE_CAT_EXTRA = 4,
    HESEPE_CAT_TREEBOX = 5
};

// Host-Vertrag: Adapter speichern Geometrie und melden 1 (ok) oder 0
// (voll/abgelehnt). Der Builder zaehlt numBoxes/numWalls/numMeshes
// selbst mit und prueft vor jedem Aufruf gegen maxBoxes/maxWalls/
// maxMeshes plus die Makro-Selbstgrenzen oben. ctx wird unveraendert
// durchgereicht. addRotBox: Mitte (x,y), Unterkante z0, Masse w
// (lokal X entlang yawRad), d (lokal Y), h, Farbe 0..255 je Kanal,
// texTop/texSide als HESEPE_TEX_-Code oder -1. addWallCol meldet die
// achsparallele AABB (minX/maxX/minY/maxY), bei gedrehtem Grundriss
// die umschliessende Flaeche der echten Fussabdruck-Ecken.
// addTreeMesh: kind HESEPE_TREE_OAK/HESEPE_TREE_PINE, scale ~0.85,
// maxDist 450 (Fern-Sicht des Hosts). Zeiger 0 fuer nicht benoetigte
// Rueckrufe ist erlaubt; die Gruppe zaehlt dann budgetSkipped.
struct HesepeWorldHost {
    int (*addRotBox)(void *ctx, float x, float y, float z0,
                     float w, float d, float h, float yawRad,
                     int r, int g, int b, int texTop, int texSide);
    int (*addWallCol)(void *ctx, float minX, float maxX,
                      float minY, float maxY);
    int (*addTreeMesh)(void *ctx, float x, float y, float z,
                       float yawRad, float scale, int kind,
                       float maxDist);
    void *ctx;
    int maxBoxes;
    int numBoxes;
    int maxWalls;
    int numWalls;
    int maxMeshes;
    int numMeshes;
};

// Ehrliche Zaehler eines Laufs: je Gruppe gespeicherte Stuecke,
// plus coreSkipped (Kernschutz) und budgetSkipped (Pool/Selbstgrenze
// oder fehlender Rueckruf). Gesamt-Boxen s. hesepeWorldTotalBoxes.
struct HesepeWorldStats {
    int landBoxes;
    int roadBoxes;
    int markBoxes;
    int buildBoxes;
    int extraBoxes;
    int treeBoxes;
    int walls;
    int meshes;
    int coreSkipped;
    int budgetSkipped;
};

static void hesepeStatsClear(HesepeWorldStats *st) {
    if (st == 0) return;
    st->landBoxes = 0;
    st->roadBoxes = 0;
    st->markBoxes = 0;
    st->buildBoxes = 0;
    st->extraBoxes = 0;
    st->treeBoxes = 0;
    st->walls = 0;
    st->meshes = 0;
    st->coreSkipped = 0;
    st->budgetSkipped = 0;
}

static int hesepeWorldTotalBoxes(const HesepeWorldStats *st) {
    if (st == 0) return 0;
    return st->landBoxes + st->roadBoxes + st->markBoxes +
           st->buildBoxes + st->extraBoxes + st->treeBoxes;
}

// Klemmethode fuer Bulli und Spieler in der 1600-m-Welt (HOOK 6).
static float hesepeClampX(float x) {
    if (x < kHesepeWorldMinX) return kHesepeWorldMinX;
    if (x > kHesepeWorldMaxX) return kHesepeWorldMaxX;
    return x;
}

static float hesepeClampY(float y) {
    if (y < kHesepeWorldMinY) return kHesepeWorldMinY;
    if (y > kHesepeWorldMaxY) return kHesepeWorldMaxY;
    return y;
}

// Punkt im geschuetzten Kern (Baum-Punkte, Strassen-Mittelpunkte).
static int hesepeInCore(float x, float y) {
    if (x < kHesepeCoreMinX || x > kHesepeCoreMaxX) return 0;
    if (y < kHesepeCoreMinY || y > kHesepeCoreMaxY) return 0;
    return 1;
}

// Grundriss mit Halbmassen ex/ey um (x,y) beruehrt den Kern?
static int hesepeRectHitsCore(float x, float y, float ex, float ey) {
    if (x + ex < kHesepeCoreMinX || x - ex > kHesepeCoreMaxX) return 0;
    if (y + ey < kHesepeCoreMinY || y - ey > kHesepeCoreMaxY) return 0;
    return 1;
}

static float hesepeDegToRad(float deg) {
    return deg * 0.0174532925f;
}

static int hesepeClampIdx8(int v) {
    if (v < 0) return 0;
    if (v > 7) return 7;
    return v;
}

// Punkt-zu-Segment-Abstand (quadriert) fuer hesepeOnHighway.
static float hesepePointSegDist2(float px, float py,
                                 float x1, float y1,
                                 float x2, float y2) {
    float dx = x2 - x1;
    float dy = y2 - y1;
    float len2 = dx * dx + dy * dy;
    float t = 0.0f;
    float qx = px - x1;
    float qy = py - y1;
    float mx;
    float my;
    float ex;
    float ey;
    if (len2 > 0.000001f) {
        t = (qx * dx + qy * dy) / len2;
        if (t < 0.0f) t = 0.0f;
        if (t > 1.0f) t = 1.0f;
    }
    mx = x1 + t * dx;
    my = y1 + t * dy;
    ex = px - mx;
    ey = py - my;
    return ex * ex + ey * ey;
}

// 1 wenn (x,y) auf B68 (typ 0, x ~ 790) oder B218 (typ 1, y ~ -540)
// faehrt: Abstand zur Segment-Mittellinie hoechstens halbe Breite
// plus 3 m Seitenrand. Rampen, Bahn und Kanal zaehlen nicht mit.
static int hesepeOnHighway(float x, float y) {
    int i;
    for (i = 0; i < kNumHesepeRoads; i++) {
        const HesepeRoadSeg *s = &kHesepeRoads[i];
        float r;
        float r2;
        if (s->typ != 0 && s->typ != 1) continue;
        r = (float)s->width * 0.5f + 3.0f;
        r2 = r * r;
        if (hesepePointSegDist2(x, y, (float)s->x1, (float)s->y1,
                                (float)s->x2, (float)s->y2) <= r2) {
            return 1;
        }
    }
    return 0;
}

// Bulli-Hoechsttempo in km/h je Motorstufe (0..3, Klemme inklusive).
// Dorf: bisherige 11 m/s-Staffel gerundet (40/47/54/60). Landstrasse:
// 78 mit Stufe 0, mit Ausbau bis 95 (GTA-Cruising ueber 800 m Fahrt).
static int hesepeBulliTopKmh(int motorLv, int onHighway) {
    static const int kDorf[4] = {40, 47, 54, 60};
    static const int kLand[4] = {78, 84, 90, 95};
    int lv = motorLv;
    if (lv < 0) lv = 0;
    if (lv > 3) lv = 3;
    if (onHighway) return kLand[lv];
    return kDorf[lv];
}

static float hesepeBulliTopMs(int motorLv, int onHighway) {
    return (float)hesepeBulliTopKmh(motorLv, onHighway) / 3.6f;
}

// Budget-gepruefte Einzel-Aufrufe an den Host (s. Kopf-Vertrag).
// Jede Ablehnung zaehlt budgetSkipped genau einmal.
static int hesepeWAddBox(HesepeWorldHost *host, HesepeWorldStats *st,
                         int cat, float x, float y, float z0,
                         float w, float d, float h, float yawRad,
                         int r, int g, int b, int texTop, int texSide) {
    int ok;
    if (host == 0 || host->addRotBox == 0) {
        if (st) st->budgetSkipped++;
        return 0;
    }
    if (host->numBoxes >= host->maxBoxes) {
        if (st) st->budgetSkipped++;
        return 0;
    }
    if (st && hesepeWorldTotalBoxes(st) >= kHesepeMacroMaxBoxes) {
        st->budgetSkipped++;
        return 0;
    }
    ok = host->addRotBox(host->ctx, x, y, z0, w, d, h, yawRad,
                         r, g, b, texTop, texSide);
    if (!ok) {
        if (st) st->budgetSkipped++;
        return 0;
    }
    host->numBoxes++;
    if (st) {
        if (cat == HESEPE_CAT_LAND) st->landBoxes++;
        else if (cat == HESEPE_CAT_ROAD) st->roadBoxes++;
        else if (cat == HESEPE_CAT_MARK) st->markBoxes++;
        else if (cat == HESEPE_CAT_BUILD) st->buildBoxes++;
        else if (cat == HESEPE_CAT_EXTRA) st->extraBoxes++;
        else if (cat == HESEPE_CAT_TREEBOX) st->treeBoxes++;
    }
    return 1;
}

static int hesepeWAddWall(HesepeWorldHost *host, HesepeWorldStats *st,
                          float minX, float maxX, float minY, float maxY) {
    int ok;
    if (host == 0 || host->addWallCol == 0) {
        if (st) st->budgetSkipped++;
        return 0;
    }
    if (host->numWalls >= host->maxWalls) {
        if (st) st->budgetSkipped++;
        return 0;
    }
    if (st && st->walls >= kHesepeMacroMaxWalls) {
        st->budgetSkipped++;
        return 0;
    }
    ok = host->addWallCol(host->ctx, minX, maxX, minY, maxY);
    if (!ok) {
        if (st) st->budgetSkipped++;
        return 0;
    }
    host->numWalls++;
    if (st) st->walls++;
    return 1;
}

static int hesepeWAddMesh(HesepeWorldHost *host, HesepeWorldStats *st,
                          float x, float y, float z, float yawRad,
                          float scale, int kind, float maxDist) {
    int ok;
    if (host == 0 || host->addTreeMesh == 0) {
        if (st) st->budgetSkipped++;
        return 0;
    }
    if (host->numMeshes >= host->maxMeshes) {
        if (st) st->budgetSkipped++;
        return 0;
    }
    if (st && st->meshes >= kHesepeMacroMaxMeshes) {
        st->budgetSkipped++;
        return 0;
    }
    ok = host->addTreeMesh(host->ctx, x, y, z, yawRad, scale, kind,
                           maxDist);
    if (!ok) {
        if (st) st->budgetSkipped++;
        return 0;
    }
    host->numMeshes++;
    if (st) st->meshes++;
    return 1;
}

// Farben und Deck-Textur je Boden-Typ (kind aus kHesepeLandPatches):
// 0 Acker braun, 1 Wiese oliv, 2 Wald dunkel, 3 Gewerbe Asphalt,
// 4 Feldwiese, 6 Ortskern-Stein, 7 Hof-/Verkehrsflaeche, 8 Park.
static void hesepeLandColor(int kind, int *r, int *g, int *b) {
    int rr = 104;
    int gg = 122;
    int bb = 62;
    if (kind == 0) { rr = 120; gg = 92; bb = 58; }
    else if (kind == 2) { rr = 52; gg = 84; bb = 44; }
    else if (kind == 3) { rr = 96; gg = 96; bb = 100; }
    else if (kind == 4) { rr = 86; gg = 104; bb = 58; }
    else if (kind == 6) { rr = 140; gg = 132; bb = 118; }
    else if (kind == 7) { rr = 128; gg = 124; bb = 112; }
    else if (kind == 8) { rr = 70; gg = 96; bb = 52; }
    *r = rr;
    *g = gg;
    *b = bb;
}

static int hesepeLandTex(int kind) {
    if (kind == 3) return HESEPE_TEX_ASPHALT;
    if (kind == 6 || kind == 7) return HESEPE_TEX_STONE;
    if (kind == 8) return HESEPE_TEX_GRASS;
    return HESEPE_TEX_NONE;
}

// Farben und Deck-Textur je Strassen-Typ (typ aus kHesepeRoads):
// 0 B68, 1 B218, 2 Rampe, 3 Ortsstrasse, 4 Wohnstrasse (Asphalt mit
// TEX_ASPHALT), 5 Bahn-Schotterbett (Stein), 6 Kanalwasser (glatt),
// 7 Im Rehhagen, 8 Feldweg (glatt).
static void hesepeRoadColor(int typ, int *r, int *g, int *b) {
    int rr = 84;
    int gg = 82;
    int bb = 80;
    if (typ == 0 || typ == 1) { rr = 62; gg = 62; bb = 66; }
    else if (typ == 2) { rr = 70; gg = 70; bb = 74; }
    else if (typ == 3) { rr = 74; gg = 74; bb = 78; }
    else if (typ == 5) { rr = 110; gg = 104; bb = 96; }
    else if (typ == 6) { rr = 52; gg = 92; bb = 110; }
    else if (typ == 7) { rr = 78; gg = 76; bb = 72; }
    else if (typ == 8) { rr = 120; gg = 108; bb = 84; }
    *r = rr;
    *g = gg;
    *b = bb;
}

static int hesepeRoadTex(int typ) {
    if (typ == 5) return HESEPE_TEX_STONE;
    if (typ == 6 || typ == 8) return HESEPE_TEX_NONE;
    return HESEPE_TEX_ASPHALT;
}

// Baut die komplette Makro-Welt in den Host. Reihenfolge nach
// Prioritaet: Boden, Strassen samt Landstrassen-Marken, Gebaeude
// samt Extras und Waenden, Baum-Kronen, Baum-Meshes. Rueckgabe ist
// die Zahl gespeicherter Boxen (ohne Waende/Meshes). outStats darf
// 0 sein. Host 0 liefert 0 und fuellt Zaehler sauber mit 0.
int gtaHesepeBuildMacroWorld(HesepeWorldHost *host,
                             HesepeWorldStats *outStats) {
    HesepeWorldStats st;
    int i;
    int j;
    hesepeStatsClear(&st);
    if (host == 0) {
        if (outStats) *outStats = st;
        return 0;
    }
    // 1) Boden: Aecker, Wiesen, Wald, Gewerbe als flache 0,12-m-Boxen
    // mit Oberkante 0. Keine Waende, weit sichtbar. Kern-Treffer raus.
    for (i = 0; i < kNumHesepeLandPatches; i++) {
        const HesepeLandPatch *p = &kHesepeLandPatches[i];
        float yawRad = hesepeDegToRad((float)p->yawDeg);
        float cs = cosf(yawRad);
        float sn = sinf(yawRad);
        float acs = cs < 0.0f ? -cs : cs;
        float asn = sn < 0.0f ? -sn : sn;
        float ex = (p->w * acs + p->d * asn) * 0.5f;
        float ey = (p->w * asn + p->d * acs) * 0.5f;
        int r;
        int g;
        int b;
        if (hesepeRectHitsCore(p->x, p->y, ex, ey)) {
            st.coreSkipped++;
            continue;
        }
        hesepeLandColor(p->kind, &r, &g, &b);
        hesepeWAddBox(host, &st, HESEPE_CAT_LAND, p->x, p->y, -0.12f,
                      p->w, p->d, 0.12f, yawRad, r, g, b,
                      hesepeLandTex(p->kind), HESEPE_TEX_NONE);
    }
    // 2) Strassennetz: je Segment eine Fahrbahn-Box von Endpunkt zu
    // Endpunkt (Laenge plus Breite gegen Luecken an Knoten), Oberkante
    // 0,06 m ueber dem Boden. B68/B218 (typ 0/1) zusaetzlich je zwei
    // gelbe Randstreifen als eigene flache Boxen bei z0 0,06. Kanal
    // (typ 6) liegt 0,08 m tiefer als Wasserflaeche. Kein WallCol.
    for (i = 0; i < kNumHesepeRoads; i++) {
        const HesepeRoadSeg *s = &kHesepeRoads[i];
        float mx = ((float)s->x1 + (float)s->x2) * 0.5f;
        float my = ((float)s->y1 + (float)s->y2) * 0.5f;
        float dx = (float)s->x2 - (float)s->x1;
        float dy = (float)s->y2 - (float)s->y1;
        float len = sqrtf(dx * dx + dy * dy);
        float ang;
        float wdt;
        float z0 = -0.04f;
        float hh = 0.10f;
        int r;
        int g;
        int b;
        if (hesepeInCore(mx, my)) {
            st.coreSkipped++;
            continue;
        }
        if (len < 0.001f) continue;
        ang = atan2f(dy, dx);
        wdt = (float)s->width;
        if (s->typ == 6) {
            z0 = -0.16f;
            hh = 0.08f;
        }
        hesepeRoadColor(s->typ, &r, &g, &b);
        hesepeWAddBox(host, &st, HESEPE_CAT_ROAD, mx, my, z0,
                      len + wdt, wdt, hh, ang, r, g, b,
                      hesepeRoadTex(s->typ), HESEPE_TEX_NONE);
        if (s->typ == 0 || s->typ == 1) {
            float ln = len;
            float cs = cosf(ang);
            float sn = sinf(ang);
            for (j = -1; j <= 1; j += 2) {
                float off = (float)j * (wdt * 0.5f - 0.35f);
                float ox = mx - sn * off;
                float oy = my + cs * off;
                hesepeWAddBox(host, &st, HESEPE_CAT_MARK, ox, oy,
                              0.06f, ln, 0.22f, 0.03f, ang,
                              205, 175, 45, HESEPE_TEX_NONE,
                              HESEPE_TEX_NONE);
            }
        }
    }
    // 3) Gebaeude ausserhalb Kern: je 1 Rumpf (Wandfarbe aus der
    // Tabelle, Putz-Seite) plus 1 Dach-Platte (Dachfarbe, Ziegel-Decke;
    // Flachdach typ 2 flach, Kirchdach typ 3 hoch, Markt rot flach).
    // Dazu 1 AABB-Wand je Gebaeude. Extras: Kirche (Rolle 9) zusaetzlich
    // Turmspitze, Bahnhof Hesepe (Rolle 10) Bahnsteig plus Dach, die
    // Kasernen-Riegel (Rolle 13) sind normale Rumpf+Dach-Paare.
    for (i = 0; i < kNumHesepeBuildings; i++) {
        const HesepeBuilding *b = &kHesepeBuildings[i];
        float yawRad = hesepeDegToRad((float)b->yawDeg);
        float cs = cosf(yawRad);
        float sn = sinf(yawRad);
        float acs = cs < 0.0f ? -cs : cs;
        float asn = sn < 0.0f ? -sn : sn;
        float ex = (b->w * acs + b->d * asn) * 0.5f;
        float ey = (b->w * asn + b->d * acs) * 0.5f;
        float roofH = 0.9f;
        int wi = hesepeClampIdx8(b->wallColorIdx);
        int ri = hesepeClampIdx8(b->roofColorIdx);
        int rr = kHesepeWallRgb[wi][0];
        int gg = kHesepeWallRgb[wi][1];
        int bb = kHesepeWallRgb[wi][2];
        int dr = kHesepeRoofRgb[ri][0];
        int dg = kHesepeRoofRgb[ri][1];
        int db = kHesepeRoofRgb[ri][2];
        if (hesepeRectHitsCore(b->x, b->y, ex, ey)) {
            st.coreSkipped++;
            continue;
        }
        if (b->roofKind == 3) roofH = 1.4f;
        else if (b->roofKind == 2) roofH = 0.35f;
        if (b->roleId == HESEPE_ROLE_MARKT) {
            dr = 156;
            dg = 58;
            db = 44;
            roofH = 0.5f;
        }
        hesepeWAddBox(host, &st, HESEPE_CAT_BUILD, b->x, b->y, 0.0f,
                      b->w, b->d, b->h, yawRad, rr, gg, bb,
                      HESEPE_TEX_NONE, HESEPE_TEX_PLASTER);
        hesepeWAddBox(host, &st, HESEPE_CAT_BUILD, b->x, b->y, b->h,
                      b->w + 0.8f, b->d + 0.8f, roofH, yawRad,
                      dr, dg, db, HESEPE_TEX_ROOF, HESEPE_TEX_NONE);
        hesepeWAddWall(host, &st, b->x - ex, b->x + ex,
                       b->y - ey, b->y + ey);
        if (b->roleId == HESEPE_ROLE_KIRCHE) {
            hesepeWAddBox(host, &st, HESEPE_CAT_EXTRA, b->x, b->y,
                          b->h + roofH, 4.5f, 4.5f, 9.0f, yawRad,
                          96, 84, 76, HESEPE_TEX_NONE, HESEPE_TEX_NONE);
        } else if (b->roleId == HESEPE_ROLE_BAHNHOF) {
            float off = b->d * 0.5f + 3.0f;
            float px = b->x - sn * off;
            float py = b->y + cs * off;
            hesepeWAddBox(host, &st, HESEPE_CAT_EXTRA, px, py, 0.0f,
                          b->w * 0.92f, 4.0f, 0.9f, yawRad,
                          138, 130, 116, HESEPE_TEX_STONE,
                          HESEPE_TEX_NONE);
            hesepeWAddBox(host, &st, HESEPE_CAT_EXTRA, px, py, 3.4f,
                          b->w * 0.92f, 4.6f, 0.25f, yawRad,
                          118, 122, 126, HESEPE_TEX_METAL,
                          HESEPE_TEX_NONE);
        }
    }
    // 4) Baum-Kronen fuer die Ferne: je Cluster 3 kompakte gruene
    // Massen (feste Versaetze, Drehung je Cluster-Index, keine
    // Zufallszahl, kein Heap). Farbe nach Cluster-Art.
    // 5) Baum-Meshes fuer die Naehe: lodTier 0 (nah) je 4 Eichen oder
    // Kiefern, lodTier 1 (fern) je 2, maxDist 450 m. Punkte im Kern
    // (keine mit BT-33-Daten) entfallen einzeln.
    {
        static const float kCrownOff[3][2] = {
            {-15.0f, -4.0f}, {0.0f, 9.0f}, {15.0f, -5.0f}};
        static const float kMeshOff[8][2] = {
            {-18.0f, 6.0f}, {-9.0f, -10.0f}, {4.0f, 12.0f},
            {16.0f, 2.0f}, {-4.0f, 16.0f}, {10.0f, -12.0f},
            {20.0f, 10.0f}, {-20.0f, -8.0f}};
        for (i = 0; i < kNumHesepeTreeAnchors; i++) {
            const HesepeTreeAnchor *a = &kHesepeTreeAnchors[i];
            float rot = (float)i * 0.7f;
            float cr = cosf(rot);
            float sr = sinf(rot);
            int r = 48;
            int g = 96;
            int bcol = 52;
            float bw;
            float bd;
            if (a->kind == 0) { r = 56; g = 102; bcol = 48; }
            else if (a->kind == 2) { r = 36; g = 80; bcol = 44; }
            bw = 13.0f + (float)(i % 3) * 5.0f;
            bd = 11.0f + (float)(i % 2) * 3.0f;
            for (j = 0; j < 3; j++) {
                float ox = kCrownOff[j][0];
                float oy = kCrownOff[j][1];
                float px = (float)a->x + ox * cr - oy * sr;
                float py = (float)a->y + ox * sr + oy * cr;
                if (hesepeInCore(px, py)) {
                    st.coreSkipped++;
                    continue;
                }
                hesepeWAddBox(host, &st, HESEPE_CAT_TREEBOX, px, py,
                              0.0f, bw, bd, 4.2f, rot, r, g, bcol,
                              HESEPE_TEX_GRASS, HESEPE_TEX_NONE);
            }
        }
        for (i = 0; i < kNumHesepeTreeAnchors; i++) {
            const HesepeTreeAnchor *a = &kHesepeTreeAnchors[i];
            float rot = (float)i * 1.1f;
            float cr = cosf(rot);
            float sr = sinf(rot);
            int nMesh = (a->lodTier == 0) ? 4 : 2;
            int k;
            for (k = 0; k < nMesh; k++) {
                float ox = kMeshOff[k][0];
                float oy = kMeshOff[k][1];
                float px = (float)a->x + ox * cr - oy * sr;
                float py = (float)a->y + ox * sr + oy * cr;
                int kind = HESEPE_TREE_OAK;
                float scale;
                float myaw;
                if (hesepeInCore(px, py)) {
                    st.coreSkipped++;
                    continue;
                }
                if (a->kind == 2) kind = HESEPE_TREE_PINE;
                else if (a->kind == 1 && ((i + k) % 2) != 0) {
                    kind = HESEPE_TREE_PINE;
                }
                scale = 0.85f + (float)((i + k) % 3) * 0.08f;
                myaw = (float)k * 0.9f + (float)i * 0.3f;
                hesepeWAddMesh(host, &st, px, py, 0.0f, myaw, scale,
                               kind, 450.0f);
            }
        }
    }
    if (outStats) *outStats = st;
    return hesepeWorldTotalBoxes(&st);
}

// Kurzform mit reiner Host-Buchhaltung (keine Zaehler-Ausgabe).
int gtaHesepeBuildMacroWorld(HesepeWorldHost *host) {
    return gtaHesepeBuildMacroWorld(host, 0);
}

#endif // ASYLHEIM_GTA_HESEPE_1TO1_WORLD_H
