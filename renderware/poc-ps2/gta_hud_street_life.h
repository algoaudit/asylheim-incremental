// GTA-Strassennamen- & Bulli-Tacho-HUD (PS2, 640x448, C++98, kein Heap,
// keine STL). Zeigt auf der 1600-m-Bramsche-Hesepe-Karte immer die echte
// Strasse oder den echten Ort unter dem Spieler (LAB CAMPUS, IM REHHAGEN,
// B68 BRAMSCHE, B218 ANSCHLUSS, HAUPTSTRASSE, BAHNHOFSTRASSE,
// GEWERBE B68, ORTSKERN HESEPE, STICHKANAL-WEG, FELDER HESEPE) plus
// Innenraum-Namen im Portal. Beim Strassenwechsel blendet die Zeile
// 3,2 s als goldenes Highlight ein und faellt danach auf eine dezente
// Dauerzeile zurueck. Im Bulli kommt ein kompakter Tacho-Streifen dazu:
// Geschwindigkeit 0..95 KMH, Virtual-Gang [R/N/1-4] und eine Tempo-
// Leiste (gruen 0-50, gold 50-75, orange 75-95; die Hoechststufen
// sind nur auf B68/B218 erreichbar, Dorf-Tempo endet bei 40..60).
//
// Layout (Null Ueberlappung, pixelgenau gegen gta_radar_hud.h / Host):
//   Strassenzeile   432..630 x 258..276  (ueber dem Radar-Block)
//   Tacho-Streifen  432..630 x 280..302  (nur wenn drivingBulli=1)
//   Bezirskbanner   328..632 x 304..338  (gta_living_world.h, 2 px frei)
//   Waffenleiste    x..630    x 318..338  (Host, bleibt frei)
//   Radar-Rahmen    536..632  x 344..440  (gta_radar_hud.h, bleibt frei)
// Rechte Kante 630 wie Waffenleiste und Radar. Alle Namen reines ASCII.
// Koordatenbasis ist hesepe_real_data.h (Pass-3 Bramsche-Hesepe,
// Ursprung (0,0) = Hallenmittelpunkt, x Ost, y Nord).
#ifndef ASYLHEIM_GTA_HUD_STREET_LIFE_H
#define ASYLHEIM_GTA_HUD_STREET_LIFE_H

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "hesepe_real_data.h"

// ---- Bildschirm- und Sperr-Rechtecke (640x448, Ursprung links oben) -----
static const float kHslScrW = 640.0f;
static const float kHslScrH = 448.0f;
static const float kHslRadarX = 536.0f;   // Radar-Rahmen: 536..632 x 344..440
static const float kHslRadarY = 344.0f;
static const float kHslRadarW = 96.0f;
static const float kHslRadarH = 96.0f;
static const float kHslWeaponY = 318.0f;  // Waffenleiste: y 318..338, rechts 630
static const float kHslWeaponH = 20.0f;
static const float kHslRightX = 630.0f;   // gemeinsame rechte Kante
// Eigene Flaechen: Strassenzeile 432..630 x 258..276, Tacho 432..630 x 280..302.
static const float kHslStreetX = 432.0f;
static const float kHslStreetY = 258.0f;
static const float kHslStreetW = 198.0f;
static const float kHslStreetH = 18.0f;
static const float kHslTachoX = 432.0f;
static const float kHslTachoY = 280.0f;
static const float kHslTachoW = 198.0f;
static const float kHslTachoH = 22.0f;
// Uebergang: Fade-in 0,4 s, Highlight 3,2 s, Fade-out 0,6 s auf dauerhaft.
static const float kHslFadeIn = 0.4f;
static const float kHslHighlightDur = 3.2f;
static const float kHslFadeOut = 0.6f;
static const float kHslPermAlpha = 0.45f; // Dauerzeile nach dem Highlight
static const int kHslMaxKmh = 95;         // Bulli-Hoechststufen nur B68/B218

// ---- Zustand (dateistatisch wie gta_radar_hud.h, kein Heap) -------------
static const char *hslCurStreet = 0;
static float hslChangeT = 99.0f;          // s seit letztem Strassenwechsel
static int hslInit = 0;

static float hslClampf(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

// Abstand Punkt zu Strecke (qx,qy)-(rx,ry), Parameter t in [0,1] optional.
static float hslSegDist(float px, float py, float qx, float qy,
                        float rx, float ry) {
    float dx = rx - qx;
    float dy = ry - qy;
    float len2 = dx * dx + dy * dy;
    float t = 0.0f;
    if (len2 > 0.0001f) t = ((px - qx) * dx + (py - qy) * dy) / len2;
    t = hslClampf(t, 0.0f, 1.0f);
    float cx = qx + dx * t;
    float cy = qy + dy * t;
    float ex = px - cx;
    float ey = py - cy;
    return sqrtf(ex * ex + ey * ey);
}

// ---- Innenraum-Namen (portalInterior = Gebaeudeindex 0..4) --------------
// 0 Bank, 1 Baumarkt, 2 Markt, 3 Tankstelle, 4 Privathaus (Zuhause).
static const char *hslInteriorName(int portalInterior) {
    if (portalInterior == 0) return "BANK";
    if (portalInterior == 1) return "BAUMARKT";
    if (portalInterior == 2) return "NAHVERSORGER MARKT";
    if (portalInterior == 3) return "TANKSTELLE";
    if (portalInterior == 4) return "ZUHAUSE PRIVATHAUS";
    return "HAUSFLUR";
}

// ---- Name je Strassen-Typ (typ aus kHesepeRoads) ------------------------
// 0 B68, 1 B218, 2 Rampe (Anschluss), 3 Ortsstrasse, 4 Wohnstrasse,
// 5 Bahn-Schotterbett, 6 Stichkanal, 7 Ring/Suedstrasse, 8 Feldweg.
static const char *hslSegName(int typ, float mx, float my) {
    if (typ == 0) return "B68 BRAMSCHE";
    if (typ == 1 || typ == 2) return "B218 ANSCHLUSS";
    if (typ == 3) {
        if (my >= 10.0f) return "GEWERBE B68";
        if (mx >= 960.0f && my <= -250.0f) return "BAHNHOFSTRASSE";
        return "ORTSKERN HESEPE";
    }
    if (typ == 4) return "HAUPTSTRASSE";
    if (typ == 5) {
        if (my < -800.0f) return "STICHKANAL-WEG";
        return "BAHNHOFSTRASSE";
    }
    if (typ == 6) return "STICHKANAL-WEG";
    if (typ == 7) {
        if (mx > 210.0f) return "HAUPTSTRASSE";
        if (mx >= -70.0f && mx <= 210.0f && my >= -90.0f) return "LAB CAMPUS";
        return "IM REHHAGEN";
    }
    return "FELDER HESEPE"; // typ 8 Feldweg und alles Unbekannte
}

// ---- Gelande-Fallback, wenn kein Fahrbahn-Segment nahe ist ---------------
static const char *hslAreaName(float x, float y) {
    if (x >= 1240.0f) return "STICHKANAL-WEG";
    if (x >= 590.0f && x <= 960.0f && y >= -720.0f && y <= -440.0f)
        return "B218 ANSCHLUSS";                       // Anschluss-Knoten
    if (x >= 1020.0f && y < -60.0f)
        return y >= -750.0f ? "BAHNHOFSTRASSE" : "FELDER HESEPE";
    if (x >= 880.0f && y >= 0.0f) return "GEWERBE B68";
    if (x >= 820.0f && x <= 1180.0f && y >= -620.0f && y < 70.0f)
        return "ORTSKERN HESEPE";
    if (x >= 690.0f && x <= 990.0f) return "B68 BRAMSCHE"; // B68-Korridor
    if (y <= -300.0f && y >= -760.0f && x <= 690.0f)
        return "B218 ANSCHLUSS";                       // B218-Band West
    if (hslSegDist(x, y, 0.0f, -60.0f, 888.0f, 170.0f) < 55.0f)
        return "HAUPTSTRASSE";                         // Hauptstrasse-Band
    if (x >= -70.0f && x <= 210.0f && y >= -90.0f && y <= 210.0f)
        return "LAB CAMPUS";                           // Hallengelaende
    if (x < 320.0f && y >= -200.0f && y <= 340.0f)
        return "IM REHHAGEN";                          // Wohngebiet West
    return "FELDER HESEPE";
}

// ---- Aktuelle Strasse am Punkt (reines ASCII, NIE 0) ---------------------
// portalInterior >= 0: Innenraum-Name (Koordinaten werden ignoriert).
// Sonst naechstes Fahrbahn-Segment aus hesepe_real_data.h; auf der
// Fahrbahn (Abstand <= halbe Breite + 8 m) gilt der Segment-Name,
// daneben der Gelande-Fallback. Die Halle (0,0) erreicht der Aufrufer
// mit portalInterior = -1 und Hallen-Koordinaten (LAB CAMPUS).
static const char *hslStreetAt(float x, float y, int portalInterior) {
    if (portalInterior >= 0) return hslInteriorName(portalInterior);
    float bestD = 1.0e9f;
    float bestW = 0.0f;
    float bestMx = 0.0f;
    float bestMy = 0.0f;
    int bestTyp = 8;
    int i;
    for (i = 0; i < kNumHesepeRoads; i++) {
        const HesepeRoadSeg *s = &kHesepeRoads[i];
        float d = hslSegDist(x, y, (float)s->x1, (float)s->y1,
                             (float)s->x2, (float)s->y2);
        if (d < bestD) {
            bestD = d;
            bestW = (float)s->width;
            bestMx = ((float)s->x1 + (float)s->x2) * 0.5f;
            bestMy = ((float)s->y1 + (float)s->y2) * 0.5f;
            bestTyp = s->typ;
        }
    }
    if (bestD <= bestW * 0.5f + 8.0f) return hslSegName(bestTyp, bestMx, bestMy);
    return hslAreaName(x, y);
}

// ---- Wechsel-Uebergang: je Bildfolge aufrufen ----------------------------
static void hslReset(void) {
    hslCurStreet = 0;
    hslChangeT = 99.0f;
    hslInit = 0;
}

// Rueckgabe: aktuelle Strasse. Wechsel setzt die Highlight-Uhr auf 0.
static const char *hslTick(float dt, float x, float y, int portalInterior) {
    const char *now = hslStreetAt(x, y, portalInterior);
    if (!hslInit || now != hslCurStreet) {
        hslCurStreet = now;
        hslChangeT = 0.0f;
        hslInit = 1;
    }
    hslChangeT += hslClampf(dt, 0.0f, 0.5f);
    return hslCurStreet;
}

static const char *hslCurrentStreet(void) { return hslCurStreet; }
static int hslIsHighlight(void) { return hslInit && hslChangeT < kHslHighlightDur; }

// Einblend-Kurve 0 (Aus) .. 1 (volles Highlight); waechst in 0,4 s ein,
// haelt bis 3,2 s, faellt in 0,6 s auf die Dauerzeilen-Stufe 0,45 ab.
static float hslAlpha01(void) {
    float t;
    if (!hslInit) return 0.0f;
    t = hslChangeT;
    if (t < kHslFadeIn) return t / kHslFadeIn;
    if (t < kHslHighlightDur) return 1.0f;
    if (t < kHslHighlightDur + kHslFadeOut) {
        float u = (t - kHslHighlightDur) / kHslFadeOut;
        return 1.0f + (kHslPermAlpha - 1.0f) * u;
    }
    return kHslPermAlpha;
}

// ---- Bulli-Tacho: Tempo, Gang, Leiste ------------------------------------
// Geschwindigkeit anzeigen: |m/s| in km/h, auf 0..95 geklemmt.
static int hslKmh(float speedMps) {
    float s = speedMps < 0.0f ? -speedMps : speedMps;
    int kmh = (int)(s * 3.6f + 0.5f);
    if (kmh < 0) kmh = 0;
    if (kmh > kHslMaxKmh) kmh = kHslMaxKmh;
    return kmh;
}

// Virtual-Gang wie gta_bulli_feel.h (Baender in m/s, Hysterese):
// -1 = R, 0 = N, 1..4 = Vorwaertsgaenge.
static int hslGearUpdate(int gear, float speed, float throttle) {
    float s;
    if (speed < -0.35f) return -1;
    s = speed < 0.0f ? -speed : speed;
    if (s < 0.35f && throttle < 0.5f) return 0;
    if (gear < 1) return 1;
    if (gear == 1 && s > 5.2f) return 2;
    if (gear == 2 && s > 9.6f) return 3;
    if (gear == 3 && s > 12.6f) return 4;
    if (gear == 4 && s < 11.6f) return 3;
    if (gear == 3 && s < 8.6f) return 2;
    if (gear == 2 && s < 4.2f) return 1;
    return gear;
}

static const char *hslGearName(int gear) {
    static const char *const kNames[6] = {"R", "N", "1", "2", "3", "4"};
    int idx = gear + 1;
    if (idx < 0) idx = 0;
    if (idx > 5) idx = 5;
    return kNames[idx];
}

// Tempo-Farbe: gruen 0..50, gold 51..75, orange 76..95 (km/h, geklemmt).
static void hslSpeedColor(int kmh, int *r, int *g, int *b) {
    int k = kmh;
    if (k < 0) k = 0;
    if (k > kHslMaxKmh) k = kHslMaxKmh;
    if (k <= 50) { *r = 60; *g = 230; *b = 120; }
    else if (k <= 75) { *r = 255; *g = 210; *b = 90; }
    else { *r = 255; *g = 130; *b = 40; }
}

// Fuellbreite der Tempo-Leiste linear zu 0..95 km/h.
static float hslBarFillW(int kmh, float maxW) {
    float k = hslClampf((float)kmh, 0.0f, (float)kHslMaxKmh);
    return maxW * k / (float)kHslMaxKmh;
}

// ---- Zeichnen ueber Wirts-Callbacks (wie gta_world_map.h) ----------------
typedef void (*HslQuadFn)(void *ctx, float x, float y, float w, float h,
                          int r, int g, int b, int a);
typedef float (*HslTextFn)(void *ctx, float x, float y, const char *text,
                           int r, int g, int b, float scale);

struct HslDraw {
    void *ctx;
    HslQuadFn quad; // alpha-verschmelzendes Rechteck (Host: emitScreenQuadA)
    HslTextFn text; // Atlas-Schrift links oben, Rueckgabe Breite (drawUiText)
};

static int hslDrawReady(const HslDraw *d) {
    return d != 0 && d->quad != 0 && d->text != 0;
}

static void hslPanel(const HslDraw *d, float x, float y, float w, float h,
                     int bgA, int br, int bg, int bb) {
    d->quad(d->ctx, x, y, w, h, 13, 17, 26, bgA);
    d->quad(d->ctx, x, y, w, 1.0f, br, bg, bb, 200);
    d->quad(d->ctx, x, y + h - 1.0f, w, 1.0f, br, bg, bb, 200);
    d->quad(d->ctx, x, y, 1.0f, h, br, bg, bb, 200);
    d->quad(d->ctx, x + w - 1.0f, y, 1.0f, h, br, bg, bb, 200);
}

// HUD zeichnen. hslTick muss vorher gelaufen sein (sonst bleibt es leer).
// drivingBulli=1 blendet den Tacho ein (0..95 KMH, [Gang], Tempo-Leiste);
// die Strassenzeile steht immer (Highlight oder Dauerzeile).
static void hslDrawHud(const HslDraw *d, int drivingBulli,
                       float speedMps, int gear) {
    float a;
    int hl;
    int bgA;
    if (!hslDrawReady(d) || !hslInit || hslCurStreet == 0) return;
    a = hslAlpha01();
    hl = hslIsHighlight();
    bgA = (int)(60.0f + 120.0f * a + 0.5f);
    if (bgA > 200) bgA = 200;
    // Strassenzeile: Highlight gold gross, Dauerzeile dezent klein.
    hslPanel(d, kHslStreetX, kHslStreetY, kHslStreetW, kHslStreetH, bgA,
             hl ? 255 : 120, hl ? 210 : 110, hl ? 90 : 80);
    if (hl) {
        d->text(d->ctx, kHslStreetX + 8.0f, kHslStreetY + 1.0f,
                hslCurStreet, 255, 210, 90, 1.0f);
    } else {
        d->text(d->ctx, kHslStreetX + 8.0f, kHslStreetY + 2.0f,
                hslCurStreet, 200, 205, 215, 0.8f);
    }
    if (drivingBulli) {
        int kmh = hslKmh(speedMps);
        int sr, sg, sb;
        char buf[24];
        float trackX = kHslTachoX + 8.0f;
        float trackW = kHslTachoW - 16.0f;
        float trackY = kHslTachoY + 16.0f;
        hslSpeedColor(kmh, &sr, &sg, &sb);
        hslPanel(d, kHslTachoX, kHslTachoY, kHslTachoW, kHslTachoH, 170,
                 150, 118, 50);
        snprintf(buf, sizeof(buf), "%d KMH [%s]", kmh, hslGearName(gear));
        d->text(d->ctx, kHslTachoX + 8.0f, kHslTachoY + 2.0f, buf, sr, sg, sb, 0.9f);
        d->quad(d->ctx, trackX, trackY, trackW, 4.0f, 45, 50, 62, 200);
        if (kmh > 0) {
            d->quad(d->ctx, trackX, trackY, hslBarFillW(kmh, trackW), 4.0f,
                    sr, sg, sb, 255);
        }
        // Schwellen-Marken bei 50 und 75 km/h.
        d->quad(d->ctx, trackX + hslBarFillW(50, trackW), trackY, 1.0f, 4.0f,
                200, 200, 200, 160);
        d->quad(d->ctx, trackX + hslBarFillW(75, trackW), trackY, 1.0f, 4.0f,
                200, 200, 200, 160);
    }
}

#endif // ASYLHEIM_GTA_HUD_STREET_LIFE_H
