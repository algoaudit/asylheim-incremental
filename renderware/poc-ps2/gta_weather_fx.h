// GTA Wetter- & Regen-Effekte fuer die PS2 (EE, C++98, Zero Heap).
// Ultraleichtes Bildschirmraum-Modul: 24 deterministische Regen-
// streifen in zwei Tiefenebenen (nah/fern) plus ein weicher,
// gelegentlicher Wetterleuchten-Blitz. Zeichnen ausschliesslich als
// achsparallele Screen-Quads (640x448) ueber einen Sink-Callback mit
// Konstantenkontext, wie in gta_sky_fx.h / gta_roadside_details.h.
//
// Budget (hart): hoechstens 25 Quads je Bild (24 Streifen + 1 Blitz-
// Himmelquad), gar keines drinnen oder bei Nicht-Regenwetter. Das
// liegt unter der 28er-Decke und kostet geschaetzt ~0,02 ms je Bild.
// Auf der PS2-GS ist Alpha 128 = 100 % deckend; Regen-Alphas bleiben
// deshalb zart im Bereich 12..44, der Blitz bei hoechstens 28.
//
// Wetterkonvention (wie main_ps2.cpp / gta_lua_bridge.h):
//   weatherState 0 = klar, 1 = bewoelkt, 2 = Regen. Regenstreifen
//   und Blitz gibt es nur bei weatherState == 2 und draussen.
// Innenraum: inIndoor != 0 ODER portalInterior >= 0 (Portal-
// Innenraeume 0..4 wie in main_ps2.cpp) ergibt exakt 0 Quads und
// einen eingefrorenen, stummen Zustand (kein Regen im Haus).
//
// Fahrtwind: Die Bulli-Geschwindigkeit (speedMs, m/s, Betrag) dreht
// die Fallrichtung sanft schraeg (slant 0.05..0.50) und beschleunigt
// den seitlichen Drift der Streifen rueckwaerts. Die Schraegung wird
// weich nachgefuehrt und ist als st->slant (quer je laengs) und je
// Streifen ueber wfxStreakVx() abfragbar. nightGlow (0 Tag .. 1
// Nacht/Daemmerung) faerbt die Streifen dunkler blaugrau und hebt
// ihren Alpha leicht an (Scheinwerfer-Fanglicht).
#ifndef GTA_WEATHER_FX_H
#define GTA_WEATHER_FX_H

#include <stddef.h>
#include <math.h>

#define WFX_STREAK_COUNT 24
#define WFX_NEAR_COUNT 12
#define WFX_MAX_QUADS 28
#define WFX_SCREEN_W 640.0f
#define WFX_SCREEN_H 448.0f
#define WFX_ALPHA_MAX 48
#define WFX_ALPHA_RAIN_MAX 44
#define WFX_ALPHA_FLASH_MAX 28
#define WFX_FLASH_MIN_GAP 28.0f
#define WFX_FLASH_MAX_GAP 45.0f
#define WFX_FLASH_DURATION 0.9f
#define WFX_WEATHER_CLEAR 0
#define WFX_WEATHER_CLOUDY 1
#define WFX_WEATHER_RAIN 2

// Achsenparalleler Screen-Quad-Sink (Konvention wie LwQuadFn):
// x, y = linke/obere Ecke in Pixeln (640x448), w, h = Ausdehnung,
// r, g, b = 0..255, a = GS-Alpha 0..128 (hier immer <= 48).
typedef void (*WfxQuadFn)(void *ctx, float x, float y, float w, float h,
                          int r, int g, int b, int a);

struct GtaWeatherFxState {
    float x[WFX_STREAK_COUNT];   // Streifenposition, Bildschirm-x (px)
    float y[WFX_STREAK_COUNT];   // Streifenposition, Bildschirm-y (px)
    float vy[WFX_STREAK_COUNT];  // Fallgeschwindigkeit (px/s, positiv abwarts)
    float len[WFX_STREAK_COUNT]; // Streifenlaenge (px)
    float slant;      // Fahrtwind-Schraegung 0..0.50 (quer je laengs)
    float speedSmooth; // geglaettete Bulli-Geschwindigkeit (m/s, Betrag)
    float rainGain;    // weiche Regenstaerke 0..1 (Ein-/Ausblendung ~1,2 s)
    float elapsed;     // Sekunden seit wfxInit (Spielzeit des Moduls)
    float nextFlashAt; // elapsed-Zeitpunkt des naechsten Blitzes
    float lastFlashAt; // elapsed-Zeitpunkt des letzten Blitzbeginns (-1: keiner)
    float flashAge;    // Sekunden seit Blitzbeginn, -1 = inaktiv
    float flashDur;    // Blitzdauer in Sekunden (weich, ohne Flackern)
    unsigned int rng;  // deterministischer LCG (Respawn + Blitzabstand)
    int thunderTrigger; // 1 genau im Tick des Blitzbeginns (Audio-Puls)
    int flashCount;     // Anzahl der Blitzbeginne seit wfxInit
    int weatherState;   // zuletzt gemeldetes Wetter (0/1/2)
    int inIndoor;       // zuletzt gemeldeter Innenraum-Flag (0/1)
    int portalInterior; // -1 = Aussenwelt, >= 0 = Portalraum (Host setzt dies)
    int started;        // 1 nach wfxInit
};

static float wfxClampf(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}
static int wfxClampi(int v, int lo, int hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}
static int wfxMixI(int a, int b, float t) {
    return wfxClampi((int)((float)a + ((float)b - (float)a) * t + 0.5f), 0, 255);
}
// Nicht-endliche Eingaben (NaN/Inf) fallen auf den Ersatzwert zurueck.
static float wfxSanitize(float v, float fallback) {
    if (v != v) return fallback;
    if (v > 1.0e30f || v < -1.0e30f) return fallback;
    return v;
}
// Deterministischer Hash 0..1 aus einem Index-Seed (wie Sterne in
// gta_sky_fx.h), unabhaengig von Aufrufreihenfolge und Tickfolge.
static float wfxHash01(unsigned int seed) {
    seed = seed * 1664525u + 1013904223u;
    return (float)((seed >> 8) & 0xffffffu) / 16777216.0f;
}
static unsigned int wfxNextRand(GtaWeatherFxState *st) {
    st->rng = st->rng * 1103515245u + 12345u;
    return st->rng;
}
static float wfxRand01(GtaWeatherFxState *st) {
    unsigned int r = wfxNextRand(st);
    return (float)((r >> 16) & 0x7fffu) / 32767.0f;
}
// Seitlicher Drift eines Streifens (px/s): Fallhoehe mal Schraegung,
// negativ = rueckwaerts (nach links), wie ein fahrendes Sichtfenster.
static float wfxStreakVx(const GtaWeatherFxState *st, int idx) {
    if (st == NULL || idx < 0 || idx >= WFX_STREAK_COUNT) return 0.0f;
    return -st->slant * st->vy[idx];
}
// Weicher Blitz-Umriss 0..1: ein sanfter Sinusbuckel ueber die ganze
// Dauer (Anstieg zur Mitte, weicher Abfall), niemals strobe/flackernd.
static float wfxFlashIntensity(const GtaWeatherFxState *st) {
    float t;
    if (st == NULL) return 0.0f;
    if (st->flashAge < 0.0f || st->flashDur <= 0.0f) return 0.0f;
    t = st->flashAge / st->flashDur;
    if (!(t >= 0.0f && t < 1.0f)) return 0.0f;
    return wfxClampf(sinf(3.14159265f * t), 0.0f, 1.0f);
}

// Deterministischer Start: 24 Streifen ueber das Bild verteilt,
// Ebene nah (Index 0..11, laenger/schneller) und fern (12..23).
static void wfxInit(GtaWeatherFxState *st) {
    int i;
    if (st == NULL) return;
    st->rng = 987654321u;
    for (i = 0; i < WFX_STREAK_COUNT; i++) {
        unsigned int seed = 424243u + (unsigned int)i * 7919u;
        int nearPlane = (i < WFX_NEAR_COUNT) ? 1 : 0;
        st->x[i] = wfxHash01(seed) * WFX_SCREEN_W;
        st->y[i] = wfxHash01(seed + 101u) * WFX_SCREEN_H;
        if (nearPlane) {
            st->vy[i] = 480.0f + wfxHash01(seed + 202u) * 140.0f;
            st->len[i] = 16.0f + wfxHash01(seed + 303u) * 8.0f;
        } else {
            st->vy[i] = 340.0f + wfxHash01(seed + 202u) * 100.0f;
            st->len[i] = 10.0f + wfxHash01(seed + 303u) * 6.0f;
        }
    }
    st->slant = 0.05f;
    st->speedSmooth = 0.0f;
    st->rainGain = 0.0f;
    st->elapsed = 0.0f;
    st->nextFlashAt = WFX_FLASH_MIN_GAP
        + (float)((wfxNextRand(st) >> 16) % 18u);
    st->lastFlashAt = -1.0f;
    st->flashAge = -1.0f;
    st->flashDur = WFX_FLASH_DURATION;
    st->thunderTrigger = 0;
    st->flashCount = 0;
    st->weatherState = WFX_WEATHER_CLEAR;
    st->inIndoor = 0;
    st->portalInterior = -1;
    st->started = 1;
}

// Bild-Schritt. dt in Sekunden (wird auf 0..0,05 geklemmt),
// weatherState 0/1/2, speedMs = Bulli-Fahrtgeschwindigkeit in m/s
// (Betrag, wird auf 0..20 geklemmt), inIndoor != 0 = drinnen.
// Setzt thunderTrigger genau in dem Tick auf 1, in dem ein Blitz
// beginnt; der Host liest ihn im Anschluss (z.B. Donner-Audio) und
// der naechste Tick loescht ihn wieder. Draw-Guards pruefen zusaetz-
// lich st->portalInterior, damit ein direkt gesetzter Portalwert
// (kein Tick noetig) ebenfalls auf 0 Quads erzwingt.
static void wfxTick(GtaWeatherFxState *st, float dt, int weatherState,
                    float speedMs, int inIndoor) {
    float speedAbs;
    float slantTarget;
    float kSpeed;
    float kSlant;
    float targetGain;
    int indoor;
    int raining;
    int i;
    if (st == NULL) return;
    if (!st->started) wfxInit(st);
    dt = wfxClampf(wfxSanitize(dt, 0.0f), 0.0f, 0.05f);
    speedMs = wfxSanitize(speedMs, 0.0f);
    speedAbs = speedMs < 0.0f ? -speedMs : speedMs;
    speedAbs = wfxClampf(speedAbs, 0.0f, 20.0f);
    st->thunderTrigger = 0;
    st->weatherState = weatherState;
    st->inIndoor = inIndoor ? 1 : 0;
    indoor = (st->inIndoor != 0 || st->portalInterior >= 0) ? 1 : 0;
    raining = (weatherState == WFX_WEATHER_RAIN && !indoor) ? 1 : 0;
    st->elapsed += dt;
    // Fahrtwind weich nachfuehren: Tempo doppelt geglaettet, damit
    // die Schraegung beim Anfahren/Bremsen sanft mitzieht.
    kSpeed = wfxClampf(dt * 3.0f, 0.0f, 1.0f);
    st->speedSmooth += (speedAbs - st->speedSmooth) * kSpeed;
    slantTarget = wfxClampf(0.05f + st->speedSmooth * 0.026f, 0.05f, 0.50f);
    kSlant = wfxClampf(dt * 2.5f, 0.0f, 1.0f);
    st->slant += (slantTarget - st->slant) * kSlant;
    st->slant = wfxClampf(wfxSanitize(st->slant, 0.05f), 0.0f, 0.50f);
    st->speedSmooth = wfxClampf(wfxSanitize(st->speedSmooth, 0.0f), 0.0f, 20.0f);
    // Regenstaerke weich ein-/ausblenden (~1,2 s), innen immer aus.
    targetGain = raining ? 1.0f : 0.0f;
    st->rainGain += wfxClampf(targetGain - st->rainGain,
                              -dt / 1.2f, dt / 1.2f);
    st->rainGain = wfxClampf(wfxSanitize(st->rainGain, 0.0f), 0.0f, 1.0f);
    // Streifen fallen und driften mit dem Fahrtwind; der Austritt
    // unten oder seitlich startet deterministisch oben neu.
    if (st->rainGain > 0.0f && !indoor) {
        for (i = 0; i < WFX_STREAK_COUNT; i++) {
            st->x[i] += wfxStreakVx(st, i) * dt;
            st->y[i] += st->vy[i] * dt;
            if (st->y[i] - st->len[i] > WFX_SCREEN_H
                || st->x[i] < -48.0f || st->x[i] > WFX_SCREEN_W + 48.0f) {
                st->y[i] = -st->len[i] - wfxRand01(st) * 30.0f;
                st->x[i] = wfxRand01(st) * WFX_SCREEN_W;
            }
            if (!(st->x[i] == st->x[i]) || !(st->y[i] == st->y[i])) {
                st->x[i] = (float)i * 27.0f;
                st->y[i] = 0.0f;
            }
        }
    }
    // Laufender Blitz klingt weich aus; Wetterwechsel nach draussen
    // beendet ihn sofort (kein Aufhellen in der Stube).
    if (st->flashAge >= 0.0f) {
        st->flashAge += dt;
        if (st->flashAge >= st->flashDur || !raining) st->flashAge = -1.0f;
    }
    // Wetterleuchten nur bei Regen draussen, alle 28..45 s.
    if (raining && st->flashAge < 0.0f && st->elapsed >= st->nextFlashAt) {
        unsigned int r = wfxNextRand(st);
        st->flashAge = 0.0f;
        st->lastFlashAt = st->elapsed;
        st->flashCount++;
        st->thunderTrigger = 1;
        st->nextFlashAt = st->elapsed + WFX_FLASH_MIN_GAP
            + (float)((r >> 16) % 18u);
    }
}

// Zeichnen ueber den Sink. nightGlow 0..1 (1 = Nacht/Daemmerung).
// Rueckgabe = gezeichnete Quads (hart <= 28; real <= 25: Blitz-
// Himmelquad zuerst, dann ferne, dann nahe Streifen). Bei NULL-
// Zeigern, Nicht-Regenwetter, Innenraum (inIndoor oder
// portalInterior >= 0) oder Regenstaerke ~0 kommen exakt 0 Quads.
static int wfxDraw(const GtaWeatherFxState *st, float nightGlow,
                   WfxQuadFn quadFn, void *ctx) {
    float ng;
    float flash;
    int n = 0;
    int pass;
    int i;
    if (st == NULL || quadFn == NULL) return 0;
    if (st->inIndoor != 0 || st->portalInterior >= 0) return 0;
    if (st->weatherState != WFX_WEATHER_RAIN) return 0;
    if (!(st->rainGain > 0.01f)) return 0;
    ng = wfxClampf(wfxSanitize(nightGlow, 0.0f), 0.0f, 1.0f);
    // Himmel-Aufhellung des Blitzes: ein Vollbild-Quad, Alpha <= 28.
    flash = wfxFlashIntensity(st);
    if (flash > 0.01f && n < WFX_MAX_QUADS) {
        int fa = wfxClampi((int)(28.0f * flash + 0.5f), 0, WFX_ALPHA_FLASH_MAX);
        if (fa > 0) {
            quadFn(ctx, 0.0f, 0.0f, WFX_SCREEN_W, WFX_SCREEN_H,
                   185, 200, 230, fa);
            n++;
        }
    }
    for (pass = 0; pass < 2; pass++) {
        for (i = 0; i < WFX_STREAK_COUNT; i++) {
            int nearPlane = (i < WFX_NEAR_COUNT) ? 1 : 0;
            float baseAlpha;
            int a;
            int r;
            int g;
            int b;
            float w;
            float h;
            float x;
            float y;
            if (nearPlane && pass == 0) continue;
            if (!nearPlane && pass == 1) continue;
            if (n >= WFX_MAX_QUADS) return n;
            baseAlpha = nearPlane ? 34.0f : 20.0f;
            a = (int)(baseAlpha * st->rainGain * (0.85f + 0.30f * ng) + 0.5f);
            a = wfxClampi(a, 0, WFX_ALPHA_RAIN_MAX);
            if (a < 3) continue;
            if (nearPlane) {
                r = wfxMixI(178, 118, ng);
                g = wfxMixI(193, 134, ng);
                b = wfxMixI(208, 162, ng);
            } else {
                r = wfxMixI(162, 104, ng);
                g = wfxMixI(178, 120, ng);
                b = wfxMixI(192, 148, ng);
            }
            w = nearPlane ? 2.0f : 1.0f;
            h = st->len[i];
            x = st->x[i];
            y = st->y[i];
            if (!(x == x) || !(y == y) || !(h == h)) continue;
            if (x + w < 0.0f || x > WFX_SCREEN_W) continue;
            if (y + h < 0.0f || y > WFX_SCREEN_H) continue;
            quadFn(ctx, x, y, w, h, r, g, b, a);
            n++;
        }
    }
    return n;
}

#endif // GTA_WEATHER_FX_H

