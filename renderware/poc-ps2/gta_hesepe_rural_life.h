// Laendliches Niedersachsen auf der 1:1-Welt Bramsche-Hesepe
// (1600 m x 1600 m, Ursprung (0,0) = LAB-Halle): ein Binnenschiff
// auf dem Stichkanal (Mittellandkanal, Osten/Suedosten), ein
// gruener Niedersachsen-Traktor mit Kipper auf dem Wirtschaftsweg-
// Ring westlich/noerdlich der Halle und vier Storch-Silhouetten
// ueber den Hesepe-Aekkern und dem Kanal. Das Original-Satelliten-
// bild bleibt vollstaendig tragend; dieses Modul legt nur 14
// lebendige Detail-Boxen darueber, ohne einen zusaetzlichen Mesh-,
// Textur- oder Kollisionsaufwand.
//
// Reines C++98 (ee-g++ 3.2.3): kein Heap, kein STL, keine
// Laufzeit-Trigonometrie. Alle Winkelwerte kommen aus einer
// festen 64er-Sinus-Tabelle (lineare Interpolation) und als
// Literale vorberechnete Segmentrichtungen; es wird nicht einmal
// ein Mathe-Header eingebunden. Host-Vertrag wie in den
// Schwester-Modulen:
// das Modul meldet jede Box genau einmal und berechnet nur
// Mittelpunkte, Drehungen und Farben selbst.
//
// HOST-API (GtaRuralLifeHost, ctx wird unveraendert durchgereicht):
//   addBox(cx, cy, cz, hx, hy, hz, r, g, b, glow, ctx) legt eine
//          Box mit Mittelpunkt (cx, cy, cz) und Halbmassen
//          (hx, hy, hz) an und gibt ihren Index (>= 0) zurueck oder
//          -1 bei vollem Host-Pool (ab playerCpuStart). Lokale
//          Achsen: +X vorwaerts, +Y links, +Z oben; die Boxen
//          starten ungedreht, die Drehung setzt der erste Tick.
//   updateBox(idx, cx, cy, cz, yaw, r, g, b, glow, ctx) setzt
//          Mittelpunkt, Gierwinkel (0 = +X/Ost, gegen den
//          Uhrzeigersinn) und Farbe einer bestehenden Box neu;
//          die Halbmassen bleiben vom addBox. glow 1 = Leucht-
//          flaeche (Positionslicht bzw. Scheinwerfer am Abend).
// Eine Wand-Kollision meldet dieses Modul bewusst NIE (0
// wallCols): Schiff, Traktor und Voegel fahren bzw. fliegen auf
// Wasser, Weg und in Hoehe, die Host-Kollision bleibt unangetastet.
//
// BOXBUDGET (genau 14 dynamische Boxen, alle im dynamischen Pool):
//   Schiff   5: Rumpf (rostrot dunkelgrau, 16 m x 6,4 m), Deckladung
//              (warmes Ocker/Kies), weisses Steuerhaus achtern,
//              Kamin, warmes Positionslicht auf dem Steuerhausdach.
//   Traktor  5: gruene Karosserie (48,136,52), Kabine, dunkler
//              Raederblock, roter Kipper (2 Boxen: Kasten + Raeder).
//              Der Scheinwerfer ist die Glow-Flagge am Karosserie-
//              Kasten, damit der Anhaenger seine 2 Boxen behaelt.
//   Voegel   4: je eine schlanke Fluegel-Silhouette (hell/dunkel
//              im Wechsel).
//   Gesamt 14 Boxen, 0 wallCols, 0 Heap.
//
// FAHRWEGE (gegen hesepe_real_data.h geprueft, s. Test):
//   Stichkanal Typ 6, Breite 18 m, Hauptstamm Nord->Sued:
//     (1310,450) (1300,200) (1292,-60) (1290,-350) (1300,-650)
//     (1320,-950) (1350,-1150), Laenge 1603,4 m. Das Schiff pendelt
//     mit 2,4 m/s zwischen S = 16 m und S = Laenge-16 m (Bogenmass
//     ab (1310,450)), am Endpunkt mit 6 s sanfter 180-Grad-Wende
//     (Kosinus-geglattete Gierdrehung, Mittelpunkt fest). Der
//     Rumpf-Eckradius sqrt(8^2+3,2^2) = 8,6 m bleibt jederzeit
//     im 9-m-Halbband des Kanals, auch mitten in der Wende.
//   Wirtschaftsweg-Ring Typ 7, Breite 5 m, westlich/noerdlich der
//     Halle, geschlossene Schleife (13 Segmente, 1178,9 m):
//     (0,-60) (-90,-85) (-180,-80) (-215,-10) (-210,90) (-160,165)
//     (-60,195) (50,195) (140,160) (195,95) (200,10) (160,-55)
//     (80,-85) zurueck zu (0,-60). Der Traktor faehrt mit 4,2 m/s
//     in der Reihenfolge der Ringliste (Suedkante westwaerts,
//     Westseite nordwaerts), kollisionsfrei (naechstes Gebaeude
//     ueber 10 m entfernt) und ueber 500 m westlich der B68 (Typ 0).
//   Vogel-Ellipse ueber den Ost-Aekkern und dem Kanal: Mittelpunkt
//     (1160,-300), Halbachsen je Vogel 115..140 m in X und 97..118
//     m in Y (Basis 128x108 m, Skalen 1,00/0,90/1,09/0,96), Hoehe
//     27..35 m plus LUT-Nicken +-1,6 m (immer 24..40 m), Phasen
//     um 90 Grad versetzt, Flugrichtung aus der Tangente (LUT-
//     Richtungsuche). Der Kanal bei x ~1290..1320 wird am
//     Ostrand der Ellipse ueberflogen.
//
// RL-TICK (einmal je Bild): rlTick(&st, host, dt, glowAmt) mit dt
// in Sekunden (NaN-sicher auf 0..0,1 geklemmt) und glowAmt 0..1
// (0 = Tag, 1 = tiefe Nacht, NaN-sicher geklemmt). Positionslicht
// und Scheinwerfer-Glow schalten bei glowAmt > 0,25 ein. Pro
// Aufruf genau 14 updateBox-Aufrufe, keine Allokation,
// deterministisch (keine Zufallsquelle, kein Zeitgeber).
#ifndef GTA_HESEPE_RURAL_LIFE_H
#define GTA_HESEPE_RURAL_LIFE_H

#include <stddef.h>

#define RL_TEX_FLAT (-1)
#define RL_PI_F 3.14159265f
#define RL_TAU_F 6.2831853f
#define RL_BOX_COUNT 14
#define RL_BIRD_COUNT 4
#define RL_DT_MAX 0.1f
#define RL_GLOW_ON 0.25f
#define RL_SHIP_SPEED 2.4f
#define RL_SHIP_TURN_TIME 6.0f
#define RL_TRACTOR_SPEED 4.2f
#define RL_BIRD_OMEGA 0.055f
#define RL_FLAP_SPEED 2.2f

static const float kRlSin64[64] = {
    0.00000000f, 0.09801714f, 0.19509032f, 0.29028468f,
    0.38268343f, 0.47139674f, 0.55557023f, 0.63439328f,
    0.70710678f, 0.77301045f, 0.83146961f, 0.88192126f,
    0.92387953f, 0.95694034f, 0.98078528f, 0.99518473f,
    1.00000000f, 0.99518473f, 0.98078528f, 0.95694034f,
    0.92387953f, 0.88192126f, 0.83146961f, 0.77301045f,
    0.70710678f, 0.63439328f, 0.55557023f, 0.47139674f,
    0.38268343f, 0.29028468f, 0.19509032f, 0.09801714f,
    0.00000000f, -0.09801714f, -0.19509032f, -0.29028468f,
    -0.38268343f, -0.47139674f, -0.55557023f, -0.63439328f,
    -0.70710678f, -0.77301045f, -0.83146961f, -0.88192126f,
    -0.92387953f, -0.95694034f, -0.98078528f, -0.99518473f,
    -1.00000000f, -0.99518473f, -0.98078528f, -0.95694034f,
    -0.92387953f, -0.88192126f, -0.83146961f, -0.77301045f,
    -0.70710678f, -0.63439328f, -0.55557023f, -0.47139674f,
    -0.38268343f, -0.29028468f, -0.19509032f, -0.09801714f
};

// Stichkanal-Hauptstamm (Typ 6, Breite 18 m), Bogenmass-Knoten.
static const float kRlCanalX[7] = {1310.0f, 1300.0f, 1292.0f, 1290.0f,
                                   1300.0f, 1320.0f, 1350.0f};
static const float kRlCanalY[7] = {450.0f, 200.0f, -60.0f, -350.0f,
                                   -650.0f, -950.0f, -1150.0f};
static const float kRlCanalCum[7] = {0.0f, 250.1999f, 510.3230f,
                                     800.3299f, 1100.4965f, 1401.1624f,
                                     1603.3999f};
static const float kRlCanalYaw[6] = {-1.61077501f, -1.60155585f,
                                     -1.57769277f, -1.53747533f,
                                     -1.50422816f, -1.42190638f};
#define RL_CANAL_TOTAL 1603.3999f
#define RL_SHIP_S_MIN 16.0f
#define RL_SHIP_S_MAX (RL_CANAL_TOTAL - 16.0f)
#define RL_SHIP_S_START 400.0f

// Wirtschaftsweg-Ring Typ 7 (Breite 5 m), 13 Knoten, geschlossen.
static const float kRlLoopX[13] = {0.0f, -90.0f, -180.0f, -215.0f,
                                   -210.0f, -160.0f, -60.0f, 50.0f,
                                   140.0f, 195.0f, 200.0f, 160.0f,
                                   80.0f};
static const float kRlLoopY[13] = {-60.0f, -85.0f, -80.0f, -10.0f,
                                   90.0f, 165.0f, 195.0f, 195.0f,
                                   160.0f, 95.0f, 10.0f, -55.0f, -85.0f};
static const float kRlLoopCum[14] = {0.0f, 93.4077f, 183.5465f,
                                     261.8089f, 361.9338f, 452.0726f,
                                     556.4756f, 666.4756f, 763.0417f,
                                     848.1886f, 933.3355f, 1009.6572f,
                                     1095.0973f, 1178.9125f};
static const float kRlLoopYaw[13] = {-2.87064580f, 3.08609415f,
                                     2.03444394f, 1.52083793f,
                                     0.98279372f, 0.29145679f,
                                     0.0f, -0.37089129f, -0.86853940f,
                                     -1.51204050f, -2.12245131f,
                                     -2.78282198f, 2.83870779f};
#define RL_LOOP_TOTAL 1178.9125f

static const float kRlBirdScale[4] = {1.0f, 0.90f, 1.09f, 0.96f};
static const float kRlBirdBaseZ[4] = {27.0f, 30.0f, 33.0f, 35.0f};

struct GtaRuralLifeHost {
    virtual ~GtaRuralLifeHost() {}
    virtual int addBox(float cx, float cy, float cz,
                       float hx, float hy, float hz,
                       int r, int g, int b, int glow, void *ctx) = 0;
    virtual void updateBox(int idx,
                           float cx, float cy, float cz, float yaw,
                           int r, int g, int b, int glow, void *ctx) = 0;
protected:
    GtaRuralLifeHost() {}
private:
    GtaRuralLifeHost(const GtaRuralLifeHost &);
    GtaRuralLifeHost &operator=(const GtaRuralLifeHost &);
};

// Kleiner Zustandsblock auf dem Stapel des Hosts (kein Heap):
// Bogenmass-Positionen, Wendestand, Vogelphasen, die 14 Handles
// und die zuletzt gesetzten Mittelpunkte fuer Tests.
struct GtaRuralLifeState {
    int handle[RL_BOX_COUNT];
    float shipS;
    int shipDir;
    int shipTurning;
    float shipTurnT;
    float shipTurnFrom;
    float tractorS;
    float birdPhase;
    float flapPhase;
    float time;
    float shipX;
    float shipY;
    float shipYaw;
    float tractorX;
    float tractorY;
    float tractorYaw;
    float birdX[RL_BIRD_COUNT];
    float birdY[RL_BIRD_COUNT];
    float birdZ[RL_BIRD_COUNT];
    int shipLightOn;
    int tractorLightOn;
    int boxCount;
    int built;
    int failed;
};

// Test-Schnappschuss: alle beobachtbaren Groessen an einem Ort.
struct GtaRuralLifeSnapshot {
    float shipX;
    float shipY;
    float shipYaw;
    float shipS;
    int shipDir;
    int shipTurning;
    float tractorX;
    float tractorY;
    float tractorYaw;
    float tractorS;
    float birdX[RL_BIRD_COUNT];
    float birdY[RL_BIRD_COUNT];
    float birdZ[RL_BIRD_COUNT];
    int shipLightOn;
    int tractorLightOn;
    int boxCount;
    int built;
    int failed;
};

static float rlClamp01(float v) {
    if (!(v >= 0.0f)) return 0.0f;
    if (v > 1.0f) return 1.0f;
    return v;
}

static float rlClampDt(float dt) {
    if (!(dt > 0.0f)) return 0.0f;
    if (dt > RL_DT_MAX) return RL_DT_MAX;
    return dt;
}

static float rlWrapTau(float a) {
    while (a >= RL_TAU_F) a -= RL_TAU_F;
    while (a < 0.0f) a += RL_TAU_F;
    return a;
}

// Sinus aus der 64er-Tabelle mit linearer Interpolation.
// Aufrufer wickeln den Winkel vorher auf [0, 2pi).
static float rlSinTab(float a) {
    float f = a * (64.0f / RL_TAU_F);
    int i = (int)f;
    float frac = f - (float)i;
    int j = 0;
    if (i < 0) { i = 0; frac = 0.0f; }
    if (i > 63) { i = 63; frac = 0.0f; }
    j = (i + 1) & 63;
    return kRlSin64[i] + (kRlSin64[j] - kRlSin64[i]) * frac;
}

static float rlSin(float a) {
    return rlSinTab(rlWrapTau(a));
}

static float rlCos(float a) {
    return rlSinTab(rlWrapTau(a + RL_PI_F * 0.5f));
}

// Glattes 0..1 fuer die Schiffswende: (1 - cos(pi * t)) / 2.
static float rlSmooth01(float t) {
    float x = rlClamp01(t);
    return 0.5f - 0.5f * rlCos(RL_PI_F * x);
}

// Gierwinkel zur Richtung (dx, dy) per LUT-Suche: der Tabellen-
// eintrag mit dem groessten Skalarprodukt gewinnt. 64 Schritte
// je Vogel und Bild, rein deterministisch.
static float rlYawFromDir(float dx, float dy) {
    float len2 = dx * dx + dy * dy;
    float best = -2.0f;
    float bestYaw = 0.0f;
    int i = 0;
    if (!(len2 > 0.0f)) return 0.0f;
    for (i = 0; i < 64; i++) {
        float dot = (dx * kRlSin64[(i + 16) & 63] +
                     dy * kRlSin64[i]) / len2;
        if (dot > best) {
            best = dot;
            bestYaw = (float)i * (RL_TAU_F / 64.0f);
        }
    }
    return bestYaw;
}

// Punkt auf der Stichkanal-Achse zum Bogenmass s (0 = Nordende
// (1310,450)) samt Segmentrichtung der Fahrt (dir +1 = suedwaerts,
// -1 = nordwaerts). s wird auf [0, Gesamtlaenge] geklemmt.
static void rlCanalPoint(float s, int dir,
                         float *outX, float *outY, float *outYaw) {
    float x = s;
    int seg = 0;
    float rem = 0.0f;
    float segLen = 1.0f;
    float frac = 0.0f;
    if (!(x >= 0.0f)) x = 0.0f;
    if (x > RL_CANAL_TOTAL) x = RL_CANAL_TOTAL;
    while (seg < 5 && x > kRlCanalCum[seg + 1]) seg++;
    rem = x - kRlCanalCum[seg];
    segLen = kRlCanalCum[seg + 1] - kRlCanalCum[seg];
    if (!(segLen > 0.0f)) segLen = 1.0f;
    frac = rem / segLen;
    if (frac < 0.0f) frac = 0.0f;
    if (frac > 1.0f) frac = 1.0f;
    *outX = kRlCanalX[seg] + (kRlCanalX[seg + 1] - kRlCanalX[seg]) * frac;
    *outY = kRlCanalY[seg] + (kRlCanalY[seg + 1] - kRlCanalY[seg]) * frac;
    *outYaw = kRlCanalYaw[seg];
    if (dir < 0) *outYaw = *outYaw + RL_PI_F;
}

// Aktuelle Schiffspose: auf Fahrt die Kanalpose, in der Wende
// fester Mittelpunkt am Endpunkt mit geglaetteter Gierdrehung.
static void rlShipPose(const GtaRuralLifeState *st,
                       float *outX, float *outY, float *outYaw) {
    float px = 0.0f;
    float py = 0.0f;
    float pyaw = 0.0f;
    rlCanalPoint(st->shipS, st->shipDir, &px, &py, &pyaw);
    *outX = px;
    *outY = py;
    if (st->shipTurning != 0) {
        float t = rlSmooth01(st->shipTurnT);
        *outYaw = st->shipTurnFrom + RL_PI_F * t;
    } else {
        *outYaw = pyaw;
    }
}

// Punkt auf dem geschlossenen Wirtschaftsweg-Ring zum Bogenmass
// s (0 = (0,-60), Reihenfolge der Ringliste) samt Fahrtrichtung.
static void rlLoopPoint(float s, float *outX, float *outY,
                        float *outYaw) {
    float x = s;
    int seg = 0;
    int nxt = 0;
    float rem = 0.0f;
    float segLen = 1.0f;
    float frac = 0.0f;
    while (x >= RL_LOOP_TOTAL) x -= RL_LOOP_TOTAL;
    while (x < 0.0f) x += RL_LOOP_TOTAL;
    while (seg < 12 && x > kRlLoopCum[seg + 1]) seg++;
    nxt = (seg + 1) % 13;
    rem = x - kRlLoopCum[seg];
    segLen = kRlLoopCum[seg + 1] - kRlLoopCum[seg];
    if (!(segLen > 0.0f)) segLen = 1.0f;
    frac = rem / segLen;
    if (frac < 0.0f) frac = 0.0f;
    if (frac > 1.0f) frac = 1.0f;
    *outX = kRlLoopX[seg] + (kRlLoopX[nxt] - kRlLoopX[seg]) * frac;
    *outY = kRlLoopY[seg] + (kRlLoopY[nxt] - kRlLoopY[seg]) * frac;
    *outYaw = kRlLoopYaw[seg];
}

// Vogelpose: Ellipsenpunkt plus LUT-Nicken der Hoehe und der
// Gierfehlung. Die Tangente gibt die Flugrichtung.
static void rlBirdPose(int bird, float phase, float flap,
                       float *outX, float *outY, float *outZ,
                       float *outYaw) {
    float th = rlWrapTau(phase + (float)bird * (RL_PI_F * 0.5f));
    float rx = 128.0f * kRlBirdScale[bird];
    float ry = 108.0f * kRlBirdScale[bird];
    float cs = rlCos(th);
    float sn = rlSin(th);
    float tdx = -rx * sn;
    float tdy = ry * cs;
    float nod = rlSin(flap + (float)bird * 1.3f);
    *outX = 1160.0f + rx * cs;
    *outY = -300.0f + ry * sn;
    *outZ = kRlBirdBaseZ[bird] + nod * 1.6f;
    *outYaw = rlYawFromDir(tdx, tdy) + nod * 0.05f;
}

// Lokale Boxdefinitionen. lx vorwaerts, ly links, cz Hoehe;
// Halbmassen und Tagfarben je Kastenindex (Schiff 0..4,
// Traktor 5..9; die zwei Lichthaelligkeiten setzt der Tick).
static void rlBoxLocal(int k, float *lx, float *ly, float *cz,
                       float *hx, float *hy, float *hz,
                       int *r, int *g, int *b) {
    *lx = 0.0f; *ly = 0.0f; *cz = 0.0f;
    *hx = 1.0f; *hy = 1.0f; *hz = 1.0f;
    *r = 200; *g = 200; *b = 200;
    if (k == 0) {
        *cz = 1.05f; *hx = 8.0f; *hy = 3.2f; *hz = 1.0f;
        *r = 104; *g = 46; *b = 36;
    } else if (k == 1) {
        *lx = 1.6f; *cz = 2.35f; *hx = 5.2f; *hy = 2.5f; *hz = 0.55f;
        *r = 186; *g = 150; *b = 84;
    } else if (k == 2) {
        *lx = -5.6f; *cz = 2.9f; *hx = 2.1f; *hy = 2.3f; *hz = 0.95f;
        *r = 232; *g = 232; *b = 226;
    } else if (k == 3) {
        *lx = -6.9f; *cz = 4.15f; *hx = 0.65f; *hy = 0.65f; *hz = 0.85f;
        *r = 40; *g = 40; *b = 44;
    } else if (k == 4) {
        *lx = -5.6f; *cz = 4.12f; *hx = 0.3f; *hy = 0.3f; *hz = 0.3f;
        *r = 110; *g = 82; *b = 44;
    } else if (k == 5) {
        *lx = 0.4f; *cz = 0.95f; *hx = 1.9f; *hy = 0.92f; *hz = 0.6f;
        *r = 48; *g = 136; *b = 52;
    } else if (k == 6) {
        *lx = -1.0f; *cz = 1.85f; *hx = 1.05f; *hy = 0.88f; *hz = 0.72f;
        *r = 40; *g = 118; *b = 46;
    } else if (k == 7) {
        *lx = 0.1f; *cz = 0.5f; *hx = 1.85f; *hy = 1.02f; *hz = 0.5f;
        *r = 32; *g = 29; *b = 25;
    } else if (k == 8) {
        *lx = -4.2f; *cz = 1.05f; *hx = 1.5f; *hy = 1.0f; *hz = 0.5f;
        *r = 168; *g = 44; *b = 36;
    } else if (k == 9) {
        *lx = -4.2f; *cz = 0.45f; *hx = 1.25f; *hy = 1.12f; *hz = 0.45f;
        *r = 30; *g = 28; *b = 26;
    } else {
        int bird = k - 10;
        *cz = kRlBirdBaseZ[bird];
        *hx = 0.55f; *hy = 2.3f; *hz = 0.12f;
        if ((bird & 1) != 0) { *r = 48; *g = 48; *b = 54; }
        else { *r = 235; *g = 235; *b = 230; }
    }
}

// Zustand auf Anfangswerte zuruecksetzen: Schiff suedwaerts bei
// S = 400 m, Traktor am Ringstart (0,-60), Voegel gestaffelt.
static void rlReset(GtaRuralLifeState *st) {
    int k = 0;
    int i = 0;
    if (st == NULL) return;
    for (k = 0; k < RL_BOX_COUNT; k++) st->handle[k] = -1;
    for (i = 0; i < RL_BIRD_COUNT; i++) {
        st->birdX[i] = 0.0f;
        st->birdY[i] = 0.0f;
        st->birdZ[i] = kRlBirdBaseZ[i];
    }
    st->shipS = RL_SHIP_S_START;
    st->shipDir = 1;
    st->shipTurning = 0;
    st->shipTurnT = 0.0f;
    st->shipTurnFrom = 0.0f;
    st->tractorS = 0.0f;
    st->birdPhase = 0.6f;
    st->flapPhase = 0.0f;
    st->time = 0.0f;
    st->shipX = 0.0f;
    st->shipY = 0.0f;
    st->shipYaw = 0.0f;
    st->tractorX = 0.0f;
    st->tractorY = 0.0f;
    st->tractorYaw = 0.0f;
    st->shipLightOn = 0;
    st->tractorLightOn = 0;
    st->boxCount = 0;
    st->built = 0;
    st->failed = 0;
}

// Weltmittelpunkt eines Fahrzeug-Kastens aus Fahrzeugpose und
// lokalem Versatz (Drehung per 64er-LUT, keine Laufzeit-Winkel-
// funktionen).
static void rlLocalToWorld(float px, float py, float yaw,
                           float lx, float ly, float cz,
                           float *outX, float *outY, float *outZ) {
    float cs = rlCos(yaw);
    float sn = rlSin(yaw);
    *outX = px + lx * cs - ly * sn;
    *outY = py + lx * sn + ly * cs;
    *outZ = cz;
}

// Farb- und Glow-Wahl je Kastenindex fuer den Tick: nur das
// Positionslicht (4) und die Karosserie (5) schalten am Abend;
// alle anderen Kasten behalten ihre Tagfarbe und Glow 0.
static void rlTickColors(int k, int shipOn, int tractorOn,
                         int baseR, int baseG, int baseB,
                         int *r, int *g, int *b, int *glow) {
    *r = baseR; *g = baseG; *b = baseB; *glow = 0;
    if (k == 4) {
        if (shipOn != 0) { *r = 255; *g = 196; *b = 96; *glow = 1; }
    } else if (k == 5) {
        if (tractorOn != 0) {
            *r = 64; *g = 158; *b = 66; *glow = 1;
        }
    }
}

// Alle 14 Boxen an die aktuellen Posen schreiben (Tick-Pfad).
// Ueberspringt fehlende Handles (Pool-Guard aus dem Aufbau).
static void rlPlaceAll(GtaRuralLifeState *st, GtaRuralLifeHost *host) {
    float sx = 0.0f;
    float sy = 0.0f;
    float syaw = 0.0f;
    float tx = 0.0f;
    float ty = 0.0f;
    float tyaw = 0.0f;
    int k = 0;
    rlShipPose(st, &sx, &sy, &syaw);
    rlLoopPoint(st->tractorS, &tx, &ty, &tyaw);
    st->shipX = sx;
    st->shipY = sy;
    st->shipYaw = syaw;
    st->tractorX = tx;
    st->tractorY = ty;
    st->tractorYaw = tyaw;
    for (k = 0; k < RL_BOX_COUNT; k++) {
        float lx = 0.0f;
        float ly = 0.0f;
        float cz = 0.0f;
        float hx = 0.0f;
        float hy = 0.0f;
        float hz = 0.0f;
        int br = 0;
        int bg = 0;
        int bb = 0;
        float wx = 0.0f;
        float wy = 0.0f;
        float wz = 0.0f;
        float yaw = 0.0f;
        int r = 0;
        int g = 0;
        int b = 0;
        int glow = 0;
        if (st->handle[k] < 0) continue;
        rlBoxLocal(k, &lx, &ly, &cz, &hx, &hy, &hz, &br, &bg, &bb);
        rlTickColors(k, st->shipLightOn, st->tractorLightOn,
                     br, bg, bb, &r, &g, &b, &glow);
        if (k < 5) {
            rlLocalToWorld(sx, sy, syaw, lx, ly, cz, &wx, &wy, &wz);
            yaw = syaw;
        } else if (k < 10) {
            rlLocalToWorld(tx, ty, tyaw, lx, ly, cz, &wx, &wy, &wz);
            yaw = tyaw;
        } else {
            int bird = k - 10;
            float bz = 0.0f;
            float byaw = 0.0f;
            rlBirdPose(bird, st->birdPhase, st->flapPhase,
                       &wx, &wy, &bz, &byaw);
            wz = bz;
            yaw = byaw;
            st->birdX[bird] = wx;
            st->birdY[bird] = wy;
            st->birdZ[bird] = wz;
        }
        host->updateBox(st->handle[k], wx, wy, wz, yaw,
                        r, g, b, glow, NULL);
    }
}

// Gesamte Szene bauen: genau 14 Boxen ueber addBox (Schiff 0..4,
// Traktor 5..9, Voegel 10..13), Startfarben = Tag. Pool-Wache:
// liefert der Host bei einem Kasten -1 (Pool voll ab
// playerCpuStart), bricht der Aufbau sofort ab, markiert den
// Zustand als fehlgeschlagen und gibt die bis dahin gebaute
// Zahl zurueck; rlTick bleibt dann fuer immer wirkungslos statt
// zu crashen. Rueckgabe 14 nur bei vollem Erfolg, sonst die
// Teilzahl (0 bei NULL-Eingaben).
static int rlBuild(GtaRuralLifeState *st, const GtaRuralLifeHost *host) {
    GtaRuralLifeHost *h = (GtaRuralLifeHost *)host;
    float sx = 0.0f;
    float sy = 0.0f;
    float syaw = 0.0f;
    float tx = 0.0f;
    float ty = 0.0f;
    float tyaw = 0.0f;
    int k = 0;
    int made = 0;
    if (st == NULL || host == NULL) return 0;
    rlReset(st);
    rlShipPose(st, &sx, &sy, &syaw);
    rlLoopPoint(st->tractorS, &tx, &ty, &tyaw);
    st->shipX = sx;
    st->shipY = sy;
    st->shipYaw = syaw;
    st->tractorX = tx;
    st->tractorY = ty;
    st->tractorYaw = tyaw;
    for (k = 0; k < RL_BOX_COUNT; k++) {
        float lx = 0.0f;
        float ly = 0.0f;
        float cz = 0.0f;
        float hx = 0.0f;
        float hy = 0.0f;
        float hz = 0.0f;
        int br = 0;
        int bg = 0;
        int bb = 0;
        float wx = 0.0f;
        float wy = 0.0f;
        float wz = 0.0f;
        rlBoxLocal(k, &lx, &ly, &cz, &hx, &hy, &hz, &br, &bg, &bb);
        if (k < 5) {
            rlLocalToWorld(sx, sy, syaw, lx, ly, cz, &wx, &wy, &wz);
        } else if (k < 10) {
            rlLocalToWorld(tx, ty, tyaw, lx, ly, cz, &wx, &wy, &wz);
        } else {
            int bird = k - 10;
            float bz = 0.0f;
            float byaw = 0.0f;
            rlBirdPose(bird, st->birdPhase, st->flapPhase,
                       &wx, &wy, &bz, &byaw);
            wz = bz;
            st->birdX[bird] = wx;
            st->birdY[bird] = wy;
            st->birdZ[bird] = wz;
        }
        st->handle[k] = h->addBox(wx, wy, wz, hx, hy, hz,
                                  br, bg, bb, 0, NULL);
        if (st->handle[k] < 0) {
            st->failed = 1;
            st->built = 0;
            st->boxCount = made;
            return made;
        }
        made++;
    }
    st->boxCount = made;
    st->built = 1;
    st->failed = 0;
    return made;
}

// Ein Bild fortschalten: Schiff mit 2,4 m/s auf dem Stichkanal
// (Pendel mit 6-s-Wende an den Endpunkten), Traktor mit 4,2 m/s
// auf dem Wirtschaftsweg-Ring, Voegel auf der Ellipse mit
// LUT-Nickphase. dt wird NaN-sicher auf 0..0,1 s und glowAmt
// auf 0..1 geklemmt. Ohne erfolgreichen Aufbau (built == 0,
// auch nach Pool-Abbruch) bleibt der Tick wirkungslos.
static void rlTick(GtaRuralLifeState *st, const GtaRuralLifeHost *host,
                   float dt, float glowAmt) {
    GtaRuralLifeHost *h = (GtaRuralLifeHost *)host;
    float d = 0.0f;
    float ga = 0.0f;
    if (st == NULL || host == NULL || st->built == 0) return;
    d = rlClampDt(dt);
    ga = rlClamp01(glowAmt);
    st->shipLightOn = (ga > RL_GLOW_ON) ? 1 : 0;
    st->tractorLightOn = (ga > RL_GLOW_ON) ? 1 : 0;
    if (!(st->shipS >= 0.0f)) st->shipS = RL_SHIP_S_START;
    if (!(st->tractorS >= 0.0f)) st->tractorS = 0.0f;
    if (!(st->birdPhase >= 0.0f)) st->birdPhase = 0.6f;
    if (!(st->flapPhase >= 0.0f)) st->flapPhase = 0.0f;
    if (st->shipTurning != 0) {
        st->shipTurnT += d / RL_SHIP_TURN_TIME;
        if (st->shipTurnT >= 1.0f) {
            st->shipTurning = 0;
            st->shipTurnT = 0.0f;
            st->shipDir = -st->shipDir;
        }
    } else {
        st->shipS += (float)st->shipDir * RL_SHIP_SPEED * d;
        if (st->shipS >= RL_SHIP_S_MAX) {
            float pyaw = 0.0f;
            st->shipS = RL_SHIP_S_MAX;
            rlCanalPoint(st->shipS, st->shipDir,
                         &st->shipX, &st->shipY, &pyaw);
            st->shipTurnFrom = pyaw;
            st->shipTurning = 1;
            st->shipTurnT = 0.0f;
        } else if (st->shipS <= RL_SHIP_S_MIN) {
            float pyaw = 0.0f;
            st->shipS = RL_SHIP_S_MIN;
            rlCanalPoint(st->shipS, st->shipDir,
                         &st->shipX, &st->shipY, &pyaw);
            st->shipTurnFrom = pyaw;
            st->shipTurning = 1;
            st->shipTurnT = 0.0f;
        }
    }
    st->tractorS += RL_TRACTOR_SPEED * d;
    while (st->tractorS >= RL_LOOP_TOTAL) {
        st->tractorS -= RL_LOOP_TOTAL;
    }
    st->birdPhase = rlWrapTau(st->birdPhase + RL_BIRD_OMEGA * d);
    st->flapPhase = rlWrapTau(st->flapPhase + RL_FLAP_SPEED * d);
    st->time += d;
    rlPlaceAll(st, h);
}

// Feste Boxzahl des Moduls (Vertrag: immer 14).
static inline int rlBoxCount() { // EE-Hygiene Welle 7: Test-API, inline = kein -Wunused in ee-g++ 3.2.3
    return RL_BOX_COUNT;
}

// Schnappschuss fuer Tests und Vorschau: kopiert die zuletzt
// gesetzten Posen und Schalter; NULL-Ziele bleiben leer.
static inline void rlDebugSnapshot(const GtaRuralLifeState *st, // EE-Hygiene Welle 7: Test-API, inline
                            GtaRuralLifeSnapshot *out) {
    int i = 0;
    if (st == NULL || out == NULL) return;
    out->shipX = st->shipX;
    out->shipY = st->shipY;
    out->shipYaw = st->shipYaw;
    out->shipS = st->shipS;
    out->shipDir = st->shipDir;
    out->shipTurning = st->shipTurning;
    out->tractorX = st->tractorX;
    out->tractorY = st->tractorY;
    out->tractorYaw = st->tractorYaw;
    out->tractorS = st->tractorS;
    for (i = 0; i < RL_BIRD_COUNT; i++) {
        out->birdX[i] = st->birdX[i];
        out->birdY[i] = st->birdY[i];
        out->birdZ[i] = st->birdZ[i];
    }
    out->shipLightOn = st->shipLightOn;
    out->tractorLightOn = st->tractorLightOn;
    out->boxCount = st->boxCount;
    out->built = st->built;
    out->failed = st->failed;
}

#endif // GTA_HESEPE_RURAL_LIFE_H
