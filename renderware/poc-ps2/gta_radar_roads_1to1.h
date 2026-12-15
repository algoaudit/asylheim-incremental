// Rotierendes 1:1-Bramsche-Hesepe-Strassenradar fuer das GTA-Minimap-
// Panel unten rechts (Rahmen 536..632 x 344..440 aus gta_radar_hud.h,
// Zentrum 584/392). Zeichnet die echten Strassen, die Bahnlinie RB18
// und den Stichkanal aus hesepe_real_data.h blick-orientiert um den
// Spieler: zu Fuss 130 m Reichweite, im Bulli 260 m. Reines C++98,
// 0 Heap, 0 STL, keine Laufzeit-Winkelfunktionen (64er-LUT mit
// linearer Interpolation), hart gedeckelt auf 48 Quads pro Frame
// (41 Linien-Quads + bis zu 7 Wahrzeichen-Blips als Reserve).
//
// Projektion exakt wie radarProjRaw im Host und gtaNorthPipPos im
// HUD: right/up sind die gedrehten Welt-Achsen des Blickwinkels,
// screen = Zentrum plus/minus right/up mal scale, scale = 43/range.
// Damit landet Welt-Nord (0,+1) auf demselben Offset wie der
// Nord-Pip aus gta_radar_hud.h. Jedes Segment wird per Liang-Barsky
// an das innere Rechteck 541..627 x 349..435 geclippt (um die halbe
// Linienbreite eingezogen, damit auch die Quad-Ecken im Panel bleiben)
// und in 1..4 Stuecke von max. 32 px zerlegt. Letzte Sicherheit: jede
// emittierte Ecke wird auf 540..628 x 348..436 geklemmt geprueft.
//
// Typen (hesepe_real_data.h): 0 B68, 1 B218, 2 Anschluss-Rampe,
// 3 Ortsstrasse, 4 Wohn-/Hauptstrasse, 5 Bahn RB18, 6 Stichkanal,
// 7 Im Rehhagen (Ring/Sued), 8 Feldweg (wird nicht gezeichnet).
// Farben: B68/B218 gold (205,172,76), Dorf/Im Rehhagen hellgrau
// (142,148,158), RB18 silber-anthrazit (115,120,132), Stichkanal
// kanalblau (46,112,168). Prioritaet je Frame: Bundesstrassen,
// Rampe, Kanal, Bahn, Dorf - die 41 Quads gehen nie fuer Dorfkleinkram
// auf Kosten der Bundesstrassen verloren; Blips kommen zuletzt obenauf.
//
// Wahrzeichen-Blips (3x3 px, feste Weltpunkte):
//   LAB (0,0) gold, Sonderposten B68 (1020,260) rot,
//   Kirche Hesepe (1044,-175) weiss-hellblau, Bahnhof Hesepe
//   (1080,-440, benannter POI aus hesepe_real_data.h) cyan,
//   B68/B218-Anschluss (730,-540, Knoten der Typen 0/1) amber,
//   plus die naechste Bus-Haltestelle (Groen) aus den benannten
//   Halten (kind 1) in kHesepeNamedPois.
#ifndef GTA_RADAR_ROADS_1TO1_H
#define GTA_RADAR_ROADS_1TO1_H

#include <math.h>

#include "hesepe_real_data.h"

// Quad-Sink des Hosts: vier Ecken (p0,p1,p2,p3 um den Umfang) plus
// Farbe. Konvention wie Wm1TriFn/LwQuadFn im Repo: ctx zuerst.
typedef void (*Rr1QuadFn)(void *ctx, float x0, float y0, float x1,
                           float y1, float x2, float y2, float x3,
                           float y3, int r, int g, int b);

static const float kRr1CX = 584.0f;
static const float kRr1CY = 392.0f;
static const float kRr1InnerX0 = 541.0f;
static const float kRr1InnerX1 = 627.0f;
static const float kRr1InnerY0 = 349.0f;
static const float kRr1InnerY1 = 435.0f;
static const float kRr1OuterX0 = 540.0f;
static const float kRr1OuterX1 = 628.0f;
static const float kRr1OuterY0 = 348.0f;
static const float kRr1OuterY1 = 436.0f;
static const float kRr1InnerHalf = 43.0f;
static const int kRr1RangeFootM = 130;
static const int kRr1RangeBulliM = 260;
static const int kRr1MaxQuads = 48;
static const int kRr1BlipReserve = 7;
static const int kRr1SegBudget = 41;
static const float kRr1ChunkPx = 32.0f;

// 64 Werte: Sinus auf dem vollen Kreis (Schritt 2*pi/64).
static const float kRr1SinLut[64] = {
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

// Sinus und Cosinus aus der 64er-LUT (linear interpoliert). Der
// Interpolationsfehler bleibt unter 0,002 und damit unter 0,1 px am
// Radar-Rand; an den 64 Stuetzstellen ist er exakt.
static void rr1YawVec(float yaw, float *sinOut, float *cosOut) {
    const float kTwoPi = 6.283185307f;
    float a = yaw;
    int turns = (int)(a * 0.159154943f);
    a -= (float)turns * kTwoPi;
    while (a < 0.0f) a += kTwoPi;
    while (a >= kTwoPi) a -= kTwoPi;
    float pos = a * 10.18591636f; // 64 / (2*pi)
    int i0 = (int)pos;
    if (i0 < 0) i0 = 0;
    if (i0 > 63) i0 = 63;
    float frac = pos - (float)i0;
    if (frac < 0.0f) frac = 0.0f;
    if (frac > 1.0f) frac = 1.0f;
    int i1 = (i0 + 1) & 63;
    int j0 = (i0 + 16) & 63;
    int j1 = (i0 + 17) & 63;
    *sinOut = kRr1SinLut[i0] + (kRr1SinLut[i1] - kRr1SinLut[i0]) * frac;
    *cosOut = kRr1SinLut[j0] + (kRr1SinLut[j1] - kRr1SinLut[j0]) * frac;
}

// Nord-Offset wie gtaNorthPipPos in gta_radar_hud.h: Welt-Nord (+y)
// als Radius-Multiplikator der gedrehten Achsen (Screen-y abwaerts).
static inline void rr1NorthOffset(float yaw, float radius, float *ox, float *oy) { // EE-Hygiene Welle 7: Test-API, inline = kein -Wunused in ee-g++ 3.2.3
    float s = 0.0f;
    float c = 0.0f;
    rr1YawVec(yaw, &s, &c);
    *ox = -c * radius;
    *oy = -s * radius;
}

static int rr1RangeMeters(int drivingBulli) {
    return drivingBulli ? kRr1RangeBulliM : kRr1RangeFootM;
}

static float rr1ClampF(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

static int rr1Finite(float v) {
    return v == v && v > -1.0e7f && v < 1.0e7f;
}

struct Rr1EmitState {
    Rr1QuadFn fn;
    void *ctx;
    int count;
    int limit;
};

// Eine Ecke nach Ultima-Ratio auf das garantierte Rechteck klemmen;
// NaN oder Budget-Ueberlauf unterdrueckt das Quad komplett.
static int rr1EmitQuad(Rr1EmitState *st, float x0, float y0, float x1,
                       float y1, float x2, float y2, float x3, float y3,
                       int r, int g, int b) {
    if (st == 0 || st->fn == 0 || st->count >= st->limit) return 0;
    if (!rr1Finite(x0) || !rr1Finite(y0) || !rr1Finite(x1) ||
        !rr1Finite(y1) || !rr1Finite(x2) || !rr1Finite(y2) ||
        !rr1Finite(x3) || !rr1Finite(y3))
        return 0;
    x0 = rr1ClampF(x0, kRr1OuterX0, kRr1OuterX1);
    x1 = rr1ClampF(x1, kRr1OuterX0, kRr1OuterX1);
    x2 = rr1ClampF(x2, kRr1OuterX0, kRr1OuterX1);
    x3 = rr1ClampF(x3, kRr1OuterX0, kRr1OuterX1);
    y0 = rr1ClampF(y0, kRr1OuterY0, kRr1OuterY1);
    y1 = rr1ClampF(y1, kRr1OuterY0, kRr1OuterY1);
    y2 = rr1ClampF(y2, kRr1OuterY0, kRr1OuterY1);
    y3 = rr1ClampF(y3, kRr1OuterY0, kRr1OuterY1);
    st->fn(st->ctx, x0, y0, x1, y1, x2, y2, x3, y3, r, g, b);
    st->count++;
    return 1;
}

static void rr1Project(float px, float py, float s, float c, float scale,
                       float wx, float wy, float *sx, float *sy) {
    float dx = wx - px;
    float dy = wy - py;
    float right = dx * s - dy * c;
    float up = dx * c + dy * s;
    *sx = kRr1CX + right * scale;
    *sy = kRr1CY - up * scale;
}

// Liang-Barsky: Segment an das Rechteck klemmen. 1 = Treffer.
static int rr1ClipSeg(float x0, float y0, float x1, float y1, float rx0,
                      float ry0, float rx1, float ry1, float *ox0,
                      float *oy0, float *ox1, float *oy1) {
    float dx = x1 - x0;
    float dy = y1 - y0;
    float t0 = 0.0f;
    float t1 = 1.0f;
    float p[4];
    float q[4];
    p[0] = -dx; q[0] = x0 - rx0;
    p[1] = dx;  q[1] = rx1 - x0;
    p[2] = -dy; q[2] = y0 - ry0;
    p[3] = dy;  q[3] = ry1 - y0;
    for (int i = 0; i < 4; i++) {
        if (p[i] == 0.0f) {
            if (q[i] < 0.0f) return 0;
        } else {
            float t = q[i] / p[i];
            if (p[i] < 0.0f) {
                if (t > t1) return 0;
                if (t > t0) t0 = t;
            } else {
                if (t < t0) return 0;
                if (t < t1) t1 = t;
            }
        }
    }
    if (t0 > t1) return 0;
    *ox0 = x0 + dx * t0;
    *oy0 = y0 + dy * t0;
    *ox1 = x0 + dx * t1;
    *oy1 = y0 + dy * t1;
    return 1;
}

// Stil je Strassen-Typ; 0 heisst: nicht zeichnen (Feldweg typ 8).
static int rr1SegStyle(int typ, int *r, int *g, int *b, float *hw) {
    if (typ == 0 || typ == 1) { *r = 205; *g = 172; *b = 76; *hw = 1.5f; return 1; }
    if (typ == 2) { *r = 205; *g = 172; *b = 76; *hw = 1.25f; return 1; }
    if (typ == 6) { *r = 46; *g = 112; *b = 168; *hw = 1.5f; return 1; }
    if (typ == 5) { *r = 115; *g = 120; *b = 132; *hw = 1.0f; return 1; }
    if (typ == 4) { *r = 142; *g = 148; *b = 158; *hw = 1.25f; return 1; }
    if (typ == 3 || typ == 7) { *r = 142; *g = 148; *b = 158; *hw = 1.0f; return 1; }
    return 0;
}

// Ein projiziertes Segment als 1..4 Teil-Quads hintereinander zeichnen.
static void rr1DrawSeg(Rr1EmitState *st, float ax, float ay, float bx,
                       float by, int r, int g, int b, float hw) {
    float cx0 = 0.0f;
    float cy0 = 0.0f;
    float cx1 = 0.0f;
    float cy1 = 0.0f;
    if (!rr1ClipSeg(ax, ay, bx, by, kRr1InnerX0 + hw, kRr1InnerY0 + hw,
                    kRr1InnerX1 - hw, kRr1InnerY1 - hw, &cx0, &cy0, &cx1,
                    &cy1))
        return;
    float dx = cx1 - cx0;
    float dy = cy1 - cy0;
    float len = sqrtf(dx * dx + dy * dy);
    if (len < 1.0f) return;
    float px = -dy / len * hw;
    float py = dx / len * hw;
    int chunks = (int)(len * (1.0f / kRr1ChunkPx)) + 1;
    if (chunks < 1) chunks = 1;
    if (chunks > 4) chunks = 4;
    for (int i = 0; i < chunks; i++) {
        if (st->count >= st->limit) return;
        float t0 = (float)i / (float)chunks;
        float t1 = (float)(i + 1) / (float)chunks;
        float sx = cx0 + dx * t0;
        float sy = cy0 + dy * t0;
        float ex = cx0 + dx * t1;
        float ey = cy0 + dy * t1;
        rr1EmitQuad(st, sx + px, sy + py, ex + px, ey + py, ex - px,
                    ey - py, sx - px, sy - py, r, g, b);
    }
}

struct Rr1BlipDef {
    float x;
    float y;
    int r;
    int g;
    int b;
};

static const Rr1BlipDef kRr1Blips[] = {
    {0.0f, 0.0f, 255, 205, 64},        // LAB Halle: Gold
    {1020.0f, 260.0f, 235, 70, 60},    // Sonderposten B68: Rot
    {1044.0f, -175.0f, 220, 240, 255}, // Kirche Hesepe: Weiss-Hellblau
    {1080.0f, -440.0f, 60, 225, 255},  // Bahnhof Hesepe: Cyan
    {730.0f, -540.0f, 255, 170, 40}    // B68/B218-Anschluss: Amber
};
static const int kNumRr1Blips = 5;

static void rr1DrawBlip(Rr1EmitState *st, float px, float py, float s,
                        float c, float scale, float wx, float wy, int r,
                        int g, int b) {
    float sx = 0.0f;
    float sy = 0.0f;
    rr1Project(px, py, s, c, scale, wx, wy, &sx, &sy);
    if (sx < kRr1InnerX0 || sx > kRr1InnerX1 || sy < kRr1InnerY0 ||
        sy > kRr1InnerY1)
        return;
    rr1EmitQuad(st, sx - 1.5f, sy - 1.5f, sx + 1.5f, sy - 1.5f, sx + 1.5f,
                sy + 1.5f, sx - 1.5f, sy + 1.5f, r, g, b);
}

// Haupt-Eintritt: Strassen/Bahn/Kanal plus Wahrzeichen-Blips ins
// Radar-Panel zeichnen. Rueckgabe: Zahl emittierter Quads (0..48).
// inInterior != 0 oder quadFn == 0: sofort 0 (keine Aussenkarte
// drinnen). NaN/Inf oder Werte ausserhalb der Welt: 0.
static int rr1Draw(float playerX, float playerY, float camYaw,
                   int drivingBulli, int inInterior, Rr1QuadFn quadFn,
                   void *ctx) {
    if (inInterior != 0 || quadFn == 0) return 0;
    if (!rr1Finite(playerX) || !rr1Finite(playerY) || !rr1Finite(camYaw))
        return 0;
    if (playerX > 10000.0f || playerX < -10000.0f || playerY > 10000.0f ||
        playerY < -10000.0f || camYaw > 10000.0f || camYaw < -10000.0f)
        return 0;
    float s = 0.0f;
    float c = 0.0f;
    rr1YawVec(camYaw, &s, &c);
    float range = (float)rr1RangeMeters(drivingBulli);
    float scale = kRr1InnerHalf / range;
    Rr1EmitState st;
    st.fn = quadFn;
    st.ctx = ctx;
    st.count = 0;
    st.limit = kRr1SegBudget;
    // Prioritaet: B68, B218, Rampe, Stichkanal, Bahn, Dorf. Feldweg (8) nie.
    static const int kOrder[8] = {0, 1, 2, 6, 5, 4, 3, 7};
    for (int pass = 0; pass < 8; pass++) {
        if (st.count >= st.limit) break;
        for (int i = 0; i < kNumHesepeRoads; i++) {
            if (st.count >= st.limit) break;
            const HesepeRoadSeg *seg = &kHesepeRoads[i];
            if (seg->typ != kOrder[pass]) continue;
            int r = 0;
            int g = 0;
            int b = 0;
            float hw = 1.0f;
            if (!rr1SegStyle(seg->typ, &r, &g, &b, &hw)) continue;
            float ax = 0.0f;
            float ay = 0.0f;
            float bx = 0.0f;
            float by = 0.0f;
            rr1Project(playerX, playerY, s, c, scale, (float)seg->x1,
                       (float)seg->y1, &ax, &ay);
            rr1Project(playerX, playerY, s, c, scale, (float)seg->x2,
                       (float)seg->y2, &bx, &by);
            // billige Vorab-Ablehnung: beide Enden jenseits derselben Kante
            if ((ax < kRr1InnerX0 - 2.0f && bx < kRr1InnerX0 - 2.0f) ||
                (ax > kRr1InnerX1 + 2.0f && bx > kRr1InnerX1 + 2.0f) ||
                (ay < kRr1InnerY0 - 2.0f && by < kRr1InnerY0 - 2.0f) ||
                (ay > kRr1InnerY1 + 2.0f && by > kRr1InnerY1 + 2.0f))
                continue;
            rr1DrawSeg(&st, ax, ay, bx, by, r, g, b, hw);
        }
    }
    st.limit = kRr1SegBudget + kRr1BlipReserve; // 41 + 7 = 48 = kRr1MaxQuads (EE-Hygiene Welle 7: Reserve-Konstante genutzt)
    for (int i = 0; i < kNumRr1Blips; i++) {
        rr1DrawBlip(&st, playerX, playerY, s, c, scale, kRr1Blips[i].x,
                    kRr1Blips[i].y, kRr1Blips[i].r, kRr1Blips[i].g,
                    kRr1Blips[i].b);
    }
    // Naechste Bus-Haltestelle (benannte Halte, kind 1) in Gruen.
    float bestD2 = -1.0f;
    float bestX = 0.0f;
    float bestY = 0.0f;
    for (int i = 0; i < kNumHesepeNamedPois; i++) {
        const HesepeNamedPoi *poi = &kHesepeNamedPois[i];
        if (poi->kind != 1) continue;
        float dx = (float)poi->x - playerX;
        float dy = (float)poi->y - playerY;
        float d2 = dx * dx + dy * dy;
        if (bestD2 < 0.0f || d2 < bestD2) {
            bestD2 = d2;
            bestX = (float)poi->x;
            bestY = (float)poi->y;
        }
    }
    if (bestD2 >= 0.0f)
        rr1DrawBlip(&st, playerX, playerY, s, c, scale, bestX, bestY, 80,
                    235, 110);
    return st.count;
}

// Alias mit dem Radar-Karten-Namen aus der Aufgabenstellung.
static inline int rr1DrawRadarMap(float playerX, float playerY, float camYaw, // EE-Hygiene Welle 7: Alias-API, inline
                           int drivingBulli, int inInterior,
                           Rr1QuadFn quadFn, void *ctx) {
    return rr1Draw(playerX, playerY, camYaw, drivingBulli, inInterior,
                   quadFn, ctx);
}

#endif // GTA_RADAR_ROADS_1TO1_H
