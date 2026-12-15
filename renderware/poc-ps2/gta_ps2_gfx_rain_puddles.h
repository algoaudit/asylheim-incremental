// Glaenzende Regen-Pfuetzen auf dem Asphalt und animierte
// Regentropfen-Ringe fuer die PS2 (Grafik-Pfeiler 7). Reines
// C++98 (ee-g++ 3.2.3), ohne Heap und ohne STL: nur eine
// const-Tabelle, ein kleiner Zustand und Host-Rueckrufe.
//
// Budget (hart): exakt 20 dynamische Boxen ab dem Spieler-Block
// (Index >= playerCpuStart im Host), keine Wandkollisionen.
// Slots 0..11 sind 12 fest verankerte Asphalt-Pfuetzen, Slots
// 12..19 sind 8 umherwandernde Tropfenringe. Geparkte Boxen
// liegen sauber auf z = -50 m und sind unsichtbar.
//
// Pfuetzen (Slots 0..11, Mitte z = 0,058 m, hz = 0,012 m):
// Je 4 auf dem LAB-Hof und der Hauptstrasse der aktiven Linie
// (Torweg, Hauptstrasse y = -32, Schulweg aus buildVillage),
// entlang Im Rehhagen (OSM-Ring) und an der B68 (Typ 0).
// Die nahen Mittelpunkte liegen auf den Fahrbahnen der aktiven
// Linie, die fernen auf den Mittellinien aus
// hesepe_real_data.h; die Halbmassen bleiben innerhalb der
// Fahrbahnhaelften. (Anpassung wt-144 gegen 3dc39e2.) Bei Regen (weatherState == 2) erscheinen
// sie als kuehle Himmelsspiegelung: tags helles Silberblau
// (140,175,210), abends/nachts silberner Laternen-Reflex
// (170,182,205), jeweils mit glow = 1. Die Farbe folgt der
// quantisierten Nachtstimmung (16 Stufen), geaendert wird nur
// bei echtem Farbwechsel. Nach Regenende bleiben sie noch
// 12 Sekunden feucht sichtbar (Abtrocken-Zeit), erst dann
// parken alle 12 auf z = -50 m. Bei Trockenheit ohne Restfeuchte
// gehen im Beharrungszustand exakt 0 Host-Aufrufe raus.
//
// Tropfenringe (Slots 12..19, Mitte z = 0,065 m, hz = 0,006 m):
// Nur draussen bei aktivem Regen. Jeder Ring waechst in
// 0,35 Sekunden von 0,06 m auf 0,24 m Halbausdehnung und
// spawnt dann deterministisch (LCG) im 12-m-Umkreis um den
// Fokus neu; verlaesst der Fokus den 12-m-Radius, spawnt er
// ebenfalls neu. Die 8 Alter sind gestaffelt, darum pulsieren
// die Ringe versetzt. Im Innenraum oder bei Trockenheit sind
// alle 8 geparkt (z = -50 m) und es gibt 0 Host-Aufrufe.
//
// dt wird auf [0, 0,1] Sekunden geklemmt, NaN/Inf-Eingaben
// fallen auf 0 bzw. den letzten gueltigen Fokus zurueck.
// Zur Laufzeit laufen keine Winkelfunktionen: die Streuung
// kommt aus einem LCG, die Nachtmischung aus 16 Stufen.
//
// Host-Vertrag (Adapter in main_ps2.cpp, Verdrahtung per
// tools/apply_ps2_gfx_rain_puddles.py): addBox meldet eine
// achsparallele Box mit Mittelpunkt und Halbmassen in reiner
// Farbe (glow 1 = Leuchtflaeche) und liefert den stabilen
// Box-Index oder -1. updateBox setzt Mittelpunkt, Halbmassen,
// Farbe und Leuchtflagge einer gemeldeten Box neu (1 = ok).
// Empfohlener Adapter: appendCpuBox plus volles Nachsetzen
// der Boxfelder. Diese Datei kennt keinen Renderer.
#ifndef GTA_PS2_GFX_RAIN_PUDDLES_H
#define GTA_PS2_GFX_RAIN_PUDDLES_H

#include <stddef.h>
#include <math.h>

#define RP_PUDDLE_COUNT 12
#define RP_RING_COUNT 8
#define RP_BOX_COUNT 20
#define RP_PUDDLE_Z 0.058f
#define RP_PUDDLE_HZ 0.012f
#define RP_RING_Z 0.065f
#define RP_RING_HZ 0.006f
#define RP_RING_GROW_TIME 0.35f
#define RP_RING_MIN_HALF 0.06f
#define RP_RING_MAX_HALF 0.24f
#define RP_RING_RADIUS 12.0f
#define RP_RING_RADIUS_SQ 144.0f
#define RP_DRY_TIME 12.0f
#define RP_PARK_Z (-50.0f)
#define RP_NIGHT_STEPS 16
#define RP_WEATHER_RAIN 2

// Gebiete der Pfuetzen-Tabelle (nur Doku und Vorschau).
#define RP_AREA_LAB 0
#define RP_AREA_REHHAGEN 1
#define RP_AREA_B68 2

// Pfuetzen-Farben: Tag-Silberblau und Nacht-Laternenreflex.
#define RP_PUDDLE_DAY_R 140
#define RP_PUDDLE_DAY_G 175
#define RP_PUDDLE_DAY_B 210
#define RP_PUDDLE_NIGHT_R 170
#define RP_PUDDLE_NIGHT_G 182
#define RP_PUDDLE_NIGHT_B 205

// Tropfenring-Farben: heller als die Pfuetzen (Spritzlicht).
#define RP_RING_DAY_R 195
#define RP_RING_DAY_G 220
#define RP_RING_DAY_B 245
#define RP_RING_NIGHT_R 210
#define RP_RING_NIGHT_G 214
#define RP_RING_NIGHT_B 228

struct RpPuddleDef {
    float x;
    float y;
    float hx;
    float hy;
    int area;
};

// 12 echte Puetzenstandorte auf Asphalt (Meter, Ursprung
// Hallenmittelpunkt; nahe auf den Strassen der aktiven Linie
// (buildVillage), ferne auf den OSM-Mittellinien aus
// hesepe_real_data.h). Anpassung wt-144 gegen 3dc39e2.
static const RpPuddleDef kRpPuddles[RP_PUDDLE_COUNT] = {
    // LAB-Hof + Hauptstrasse nah, aktive Linie (4)
    {0.0f, -25.5f, 1.6f, 1.2f, RP_AREA_LAB},
    {-40.0f, -32.0f, 2.2f, 1.3f, RP_AREA_LAB},
    {40.0f, -32.0f, 2.2f, 1.3f, RP_AREA_LAB},
    {-47.0f, -27.5f, 0.9f, 1.0f, RP_AREA_LAB},
    // Hauptstrasse fern + Im Rehhagen, OSM-Ring (4)
    {-140.0f, -32.0f, 2.2f, 1.3f, RP_AREA_REHHAGEN},
    {140.0f, -32.0f, 2.2f, 1.3f, RP_AREA_REHHAGEN},
    {188.0f, -1.0f, 1.8f, 1.1f, RP_AREA_REHHAGEN},
    {314.0f, 43.0f, 2.4f, 1.4f, RP_AREA_REHHAGEN},
    // B68, Strassentyp 0 (4)
    {884.1f, 144.5f, 2.6f, 1.6f, RP_AREA_B68},
    {877.6f, 102.0f, 2.2f, 1.4f, RP_AREA_B68},
    {900.75f, 282.5f, 2.8f, 1.7f, RP_AREA_B68},
    {893.1f, 215.0f, 2.4f, 1.5f, RP_AREA_B68}
};

// Host-Rueckrufe (siehe Kopf). ctx wird unveraendert durchgereicht.
typedef int (*RpAddBoxFn)(void *ctx, float cx, float cy, float cz,
                          float hx, float hy, float hz,
                          int r, int g, int b, int glow);
typedef int (*RpUpdateBoxFn)(void *ctx, int idx,
                             float cx, float cy, float cz,
                             float hx, float hy, float hz,
                             int r, int g, int b, int glow);

struct RpHost {
    RpAddBoxFn addBox;
    RpUpdateBoxFn updateBox;
    void *ctx;
};

// Laufzustand: gebaute Box-Indizes (0..11 Pfuetzen, 12..19
// Ringe), Abtrocken-Restzeit, zuletzt gesendete Sichtbarkeiten
// und quantisierte Nachtstufe (Dirty-Merker fuer den
// Beharrungszustand) plus ehrliche Zaehler fuer Test/Diagnose.
struct RpState {
    int built;
    int boxIdx[RP_BOX_COUNT];
    float wetTimer;
    int puddleVis;
    int ringVis;
    int lastPuddleVis;
    int lastRingVis;
    int lastNightQ;
    float ringX[RP_RING_COUNT];
    float ringY[RP_RING_COUNT];
    float ringAge[RP_RING_COUNT];
    float focusX;
    float focusY;
    unsigned int rng;
    int builtBoxes;
    int updateCalls;
};

static inline float rpCleanFloat(float v, float fallback) {
    if (v != v) return fallback;
    if (v > 1.0e30f || v < -1.0e30f) return fallback;
    return v;
}

static inline float rpClampf(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

static inline int rpClampi(int v, int lo, int hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

static inline int rpMixColor(int a, int b, float t) {
    return rpClampi((int)((float)a + ((float)b - (float)a) * t + 0.5f),
                    0, 255);
}

// Deterministischer LCG wie in den Schwester-Modulen.
static inline float rpRand01(RpState *st) {
    st->rng = st->rng * 1103515245u + 12345u;
    return (float)(((st->rng >> 16) & 0x7fffu)) / 32767.0f;
}

// Nachtstimmung auf 16 Stufen quantisieren (NaN = Tag).
static inline int rpNightQ(float nightGlow) {
    float ng = rpClampf(rpCleanFloat(nightGlow, 0.0f), 0.0f, 1.0f);
    return rpClampi((int)(ng * (float)RP_NIGHT_STEPS + 0.5f),
                    0, RP_NIGHT_STEPS);
}

static inline float rpNightT(int nightQ) {
    return (float)rpClampi(nightQ, 0, RP_NIGHT_STEPS)
        / (float)RP_NIGHT_STEPS;
}

// Trockenheitsgrad 0..1: 1 solange es regnet, danach linear
// fallend waehrend der 12-s-Abtrockenzeit, sonst 0.
static inline float rpWetness(const RpState *st) {
    if (st == NULL) return 0.0f;
    if (st->wetTimer <= 0.0f) return 0.0f;
    return rpClampf(st->wetTimer / RP_DRY_TIME, 0.0f, 1.0f);
}

static inline int rpPuddleVisible(const RpState *st) {
    if (st == NULL) return 0;
    return st->puddleVis ? 1 : 0;
}

static inline int rpRingVisible(const RpState *st) {
    if (st == NULL) return 0;
    return st->ringVis ? 1 : 0;
}

static inline int rpPuddlePos(int idx, float *x, float *y) {
    if (idx < 0 || idx >= RP_PUDDLE_COUNT) return 0;
    if (x == NULL || y == NULL) return 0;
    *x = kRpPuddles[idx].x;
    *y = kRpPuddles[idx].y;
    return 1;
}

// Einen Ring deterministisch um den Fokus neu spawnen.
static inline void rpRespawnRing(RpState *st, int idx, float focusX,
                          float focusY) {
    float dx = 0.0f;
    float dy = 0.0f;
    int tries;
    if (st == NULL || idx < 0 || idx >= RP_RING_COUNT) return;
    for (tries = 0; tries < 4; tries++) {
        dx = (rpRand01(st) * 2.0f - 1.0f) * RP_RING_RADIUS;
        dy = (rpRand01(st) * 2.0f - 1.0f) * RP_RING_RADIUS;
        if (dx * dx + dy * dy <= RP_RING_RADIUS_SQ) break;
    }
    if (dx * dx + dy * dy > RP_RING_RADIUS_SQ) {
        float len2 = dx * dx + dy * dy;
        if (len2 > 0.0001f) {
            float f = RP_RING_RADIUS / sqrtf(len2);
            if (f < 1.0f) {
                dx *= f;
                dy *= f;
            }
        }
    }
    st->ringX[idx] = focusX + dx;
    st->ringY[idx] = focusY + dy;
    st->ringAge[idx] = 0.0f;
}

// Halbausdehnung eines Ringes aus seinem Alter (0,06..0,24 m).
static inline float rpRingHalf(const RpState *st, int idx) {
    float t;
    if (st == NULL || idx < 0 || idx >= RP_RING_COUNT) return RP_RING_MIN_HALF;
    t = rpClampf(st->ringAge[idx] / RP_RING_GROW_TIME, 0.0f, 1.0f);
    return RP_RING_MIN_HALF
        + (RP_RING_MAX_HALF - RP_RING_MIN_HALF) * t;
}

// Zustand nullen: alle 20 Boxen gelten als geparkt gemeldet,
// die 8 Ring-Alter sind gestaffelt, der LCG startet fest.
static inline void rpReset(RpState *st) {
    int i;
    if (st == NULL) return;
    st->built = 0;
    for (i = 0; i < RP_BOX_COUNT; i++) st->boxIdx[i] = -1;
    st->wetTimer = 0.0f;
    st->puddleVis = 0;
    st->ringVis = 0;
    st->lastPuddleVis = 0;
    st->lastRingVis = 0;
    st->lastNightQ = 0;
    st->focusX = 0.0f;
    st->focusY = 0.0f;
    st->rng = 20261215u;
    for (i = 0; i < RP_RING_COUNT; i++) {
        rpRespawnRing(st, i, 0.0f, 0.0f);
        st->ringAge[i] = (float)i * (RP_RING_GROW_TIME
                                     / (float)RP_RING_COUNT);
    }
    st->builtBoxes = 0;
    st->updateCalls = 0;
}

// Alle 20 Boxen geparkt an den Host melden: je eine addBox,
// Pfuetzen an ihren Heimatpunkten unter Asphalt (z = -50 m),
// Ringe um den Ursprung geparkt. Rueckgabe = gebuchte Boxen.
static inline int rpBuild(RpState *st, RpHost *host) {
    int i;
    int built = 0;
    if (st == NULL) return 0;
    rpReset(st);
    if (host == NULL || host->addBox == NULL) return 0;
    for (i = 0; i < RP_PUDDLE_COUNT; i++) {
        int idx = host->addBox(host->ctx,
                               kRpPuddles[i].x, kRpPuddles[i].y,
                               RP_PARK_Z,
                               kRpPuddles[i].hx, kRpPuddles[i].hy,
                               RP_PUDDLE_HZ,
                               RP_PUDDLE_DAY_R, RP_PUDDLE_DAY_G,
                               RP_PUDDLE_DAY_B, 0);
        st->boxIdx[i] = idx;
        if (idx >= 0) built++;
    }
    for (i = 0; i < RP_RING_COUNT; i++) {
        int slot = RP_PUDDLE_COUNT + i;
        int idx = host->addBox(host->ctx,
                               st->ringX[i], st->ringY[i], RP_PARK_Z,
                               RP_RING_MIN_HALF, RP_RING_MIN_HALF,
                               RP_RING_HZ,
                               RP_RING_DAY_R, RP_RING_DAY_G,
                               RP_RING_DAY_B, 0);
        st->boxIdx[slot] = idx;
        if (idx >= 0) built++;
    }
    st->builtBoxes = built;
    st->built = 1;
    return built;
}

// Bild-Schritt. dt Sekunden (Festklemmung [0, 0,1]),
// weatherState 2 = Regen, inInterior != 0 = drinnen,
// nightGlow 0..1, Fokus = Spieler- oder Bulli-Position.
// Rueckgabe = Host-Aufrufe in diesem Tick. Bei Trockenheit
// ohne Restfeuchte (alle Boxen geparkt) ist die Rueckgabe
// im Beharrungszustand exakt 0, ebenso drinnen ohne Regen.
static inline int rpTick(RpState *st, RpHost *host, float dt,
                  int weatherState, int inInterior,
                  float nightGlow, float focusX, float focusY) {
    float step;
    float nightT;
    int raining;
    int indoor;
    int nightQ;
    int calls = 0;
    int i;
    if (st == NULL || st->built == 0) return 0;
    if (host == NULL || host->updateBox == NULL) return 0;
    step = rpClampf(rpCleanFloat(dt, 0.0f), 0.0f, 0.1f);
    raining = (weatherState == RP_WEATHER_RAIN) ? 1 : 0;
    indoor = inInterior ? 1 : 0;
    st->focusX = rpCleanFloat(focusX, st->focusX);
    st->focusY = rpCleanFloat(focusY, st->focusY);
    if (raining) {
        st->wetTimer = RP_DRY_TIME;
    } else if (st->wetTimer > 0.0f) {
        st->wetTimer -= step;
        if (st->wetTimer < 0.0f) st->wetTimer = 0.0f;
    }
    st->puddleVis = (raining || st->wetTimer > 0.0f) ? 1 : 0;
    st->ringVis = (raining && !indoor) ? 1 : 0;
    nightQ = rpNightQ(nightGlow);
    nightT = rpNightT(nightQ);
    // Pfuetzen: senden nur bei Sichtbarkeitswechsel oder
    // geaenderter Nachtstufe (sonst 0 Aufrufe im Beharrung).
    if (st->puddleVis != st->lastPuddleVis
        || (st->puddleVis && nightQ != st->lastNightQ)) {
        int r = rpMixColor(RP_PUDDLE_DAY_R, RP_PUDDLE_NIGHT_R, nightT);
        int g = rpMixColor(RP_PUDDLE_DAY_G, RP_PUDDLE_NIGHT_G, nightT);
        int b = rpMixColor(RP_PUDDLE_DAY_B, RP_PUDDLE_NIGHT_B, nightT);
        for (i = 0; i < RP_PUDDLE_COUNT; i++) {
            int idx = st->boxIdx[i];
            float cz = st->puddleVis ? RP_PUDDLE_Z : RP_PARK_Z;
            int glow = st->puddleVis ? 1 : 0;
            if (idx < 0) continue;
            if (host->updateBox(host->ctx, idx,
                                kRpPuddles[i].x, kRpPuddles[i].y, cz,
                                kRpPuddles[i].hx, kRpPuddles[i].hy,
                                RP_PUDDLE_HZ, r, g, b, glow)) {
                calls++;
            }
        }
        st->lastPuddleVis = st->puddleVis;
        st->lastNightQ = nightQ;
    }
    // Tropfenringe: bei Regen draussen jeden Tick fortpflanzen
    // und senden; beim Wegfall einmal parken, dann Ruhe.
    if (st->ringVis) {
        int r = rpMixColor(RP_RING_DAY_R, RP_RING_NIGHT_R, nightT);
        int g = rpMixColor(RP_RING_DAY_G, RP_RING_NIGHT_G, nightT);
        int b = rpMixColor(RP_RING_DAY_B, RP_RING_NIGHT_B, nightT);
        for (i = 0; i < RP_RING_COUNT; i++) {
            int slot = RP_PUDDLE_COUNT + i;
            int idx = st->boxIdx[slot];
            float dx;
            float dy;
            float half;
            st->ringAge[i] += step;
            dx = st->ringX[i] - st->focusX;
            dy = st->ringY[i] - st->focusY;
            if (st->ringAge[i] >= RP_RING_GROW_TIME
                || dx * dx + dy * dy > RP_RING_RADIUS_SQ) {
                rpRespawnRing(st, i, st->focusX, st->focusY);
            }
            if (!(st->ringX[i] == st->ringX[i])
                || !(st->ringY[i] == st->ringY[i])) {
                rpRespawnRing(st, i, st->focusX, st->focusY);
            }
            half = rpRingHalf(st, i);
            if (idx < 0) continue;
            if (host->updateBox(host->ctx, idx,
                                st->ringX[i], st->ringY[i], RP_RING_Z,
                                half, half, RP_RING_HZ,
                                r, g, b, 1)) {
                calls++;
            }
        }
        st->lastRingVis = 1;
    } else if (st->lastRingVis) {
        for (i = 0; i < RP_RING_COUNT; i++) {
            int slot = RP_PUDDLE_COUNT + i;
            int idx = st->boxIdx[slot];
            float half = rpRingHalf(st, i);
            if (idx < 0) continue;
            if (host->updateBox(host->ctx, idx,
                                st->ringX[i], st->ringY[i], RP_PARK_Z,
                                half, half, RP_RING_HZ,
                                RP_RING_DAY_R, RP_RING_DAY_G,
                                RP_RING_DAY_B, 0)) {
                calls++;
            }
        }
        st->lastRingVis = 0;
    }
    st->updateCalls += calls;
    return calls;
}

#endif // GTA_PS2_GFX_RAIN_PUDDLES_H
