// GTA-Weltkarte Bramsche-Hesepe: volle Pause-Karte ueber dem Spielbild.
// Wird nur gezeichnet, wenn die Pause offen ist und die Karte mit
// SELECT umgeschaltet wurde; im laufenden Spiel kostet sie nichts.
// Rahmen: x = 40..600, y = 44..408 (640x448). Die Weltkarte zeigt die
// Halle (HEIM) im Norden, die Hauptstrasse mit Gehwegen, alle 38
// Gebaeude aus village_data.h farbcodiert (Gold = Bank,
// Orange = Baumarkt, Gruen = Nahversorger, Amber = Tankstelle,
// Cyan = Privathaus haus1, warmes Grau = Wohnhaeuser und Platanzen),
// Spieler mit Blickrichtung, den Heim-Bulli als blauen Punkt, die
// offenen Item-Pickups als leuchtende Rauten und das aktive Ziel als
// pulsierenden Goldring. Rechts die Legende HEIM / BANK / BAUMARKT /
// MARKT / TANKE / PRIVATHAUS / BULLI / ZIEL.
// Welt: x Ost, y Nord (Meter). Norden ist oben. Die Zeichnung laeuft
// ueber Rueckrufe des Wirtes (main_ps2.cpp), damit diese Datei auch
// ohne Spielgeruest eigenstaendig pruefbar bleibt.
#ifndef ASYLHEIM_GTA_WORLD_MAP_H
#define ASYLHEIM_GTA_WORLD_MAP_H

#include <cmath>
#include <cstring>
#include "village_data.h"

// Rahmen und Plotfeld (Bildschirm, Pixel).
static const float kGtaMapX0 = 40.0f;
static const float kGtaMapX1 = 600.0f;
static const float kGtaMapY0 = 44.0f;
static const float kGtaMapY1 = 408.0f;
static const float kGtaMapPlotX0 = 54.0f;
static const float kGtaMapPlotX1 = 462.0f;
static const float kGtaMapPlotY0 = 80.0f;
static const float kGtaMapPlotY1 = 388.0f;
// Weltgrenzen in Metern: deckt alle 38 Gebaeude und die Halle ab.
static const float kGtaMapWorldMinX = -56.0f;
static const float kGtaMapWorldMaxX = 64.0f;
static const float kGtaMapWorldMinY = -64.0f;
static const float kGtaMapWorldMaxY = 12.0f;
// Legende rechts im Rahmen: Feld-X, Text-X, erste Zeile, Abstand.
static const float kGtaMapLegendX = 476.0f;
static const float kGtaMapLegendTextX = 498.0f;
static const float kGtaMapLegendY0 = 96.0f;
static const float kGtaMapLegendStep = 23.0f;

// Karten-Zustand: 0 = Pause-Panel, 1 = Weltkarte. Null initialisiert
// (statische Variable in main_ps2.cpp) heisst Panel.
struct GtaWorldMapState {
    int open;
};

static void gtaMapToggleState(GtaWorldMapState *st) {
    if (st) st->open = st->open ? 0 : 1;
}

static void gtaMapCloseState(GtaWorldMapState *st) {
    if (st) st->open = 0;
}

static int gtaMapIsOpen(const GtaWorldMapState *st) {
    return (st && st->open) ? 1 : 0;
}

// Gleiche Skala fuer x und y (echte Draufsicht), kleinerer Wert gewinnt.
static float gtaMapScale(void) {
    float sx = (kGtaMapPlotX1 - kGtaMapPlotX0)
             / (kGtaMapWorldMaxX - kGtaMapWorldMinX);
    float sy = (kGtaMapPlotY1 - kGtaMapPlotY0)
             / (kGtaMapWorldMaxY - kGtaMapWorldMinY);
    return sx < sy ? sx : sy;
}

// Weltmeter -> Bildschirm. Genutzt wird die mittig im Plotfeld
// liegende Karte; Norden (+y) geht nach oben (kleines y).
static void gtaMapWorldToScreen(float wx, float wy, float *sx, float *sy) {
    float s = gtaMapScale();
    float usedW = s * (kGtaMapWorldMaxX - kGtaMapWorldMinX);
    float usedH = s * (kGtaMapWorldMaxY - kGtaMapWorldMinY);
    float ox = kGtaMapPlotX0 + ((kGtaMapPlotX1 - kGtaMapPlotX0) - usedW) * 0.5f;
    float oy = kGtaMapPlotY0 + ((kGtaMapPlotY1 - kGtaMapPlotY0) - usedH) * 0.5f;
    *sx = ox + (wx - kGtaMapWorldMinX) * s;
    *sy = oy + (kGtaMapWorldMaxY - wy) * s;
}

static float gtaMapClampFrame(float v, float lo, float hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

// Wie oben, aber ins Plotfeld geklemmt (fuer wandernde Marker).
static void gtaMapWorldToScreenClamped(float wx, float wy,
                                       float *sx, float *sy) {
    gtaMapWorldToScreen(wx, wy, sx, sy);
    *sx = gtaMapClampFrame(*sx, kGtaMapPlotX0, kGtaMapPlotX1);
    *sy = gtaMapClampFrame(*sy, kGtaMapPlotY0, kGtaMapPlotY1);
}

// haus1 ist das kaufbare Privathaus und bekommt die Cyan-Farbe.
static int gtaMapIsPrivathaus(const VillageBuilding *b) {
    if (!b || !b->id) return 0;
    return strcmp(b->id, "haus1") == 0 ? 1 : 0;
}

// Kartenfarbe je Gebaeudetyp (0 Bank, 1 Baumarkt, 2 Nahversorger,
// 3 Tankstelle, 4 Wohnhaus/Landmarke).
static void gtaMapBuildingColor(const VillageBuilding *b,
                                int *r, int *g, int *ba) {
    *r = 150; *g = 144; *ba = 134; // warmes Grau
    if (!b) return;
    if (b->typ == 0) { *r = 214; *g = 164; *ba = 44; }       // Gold
    else if (b->typ == 1) { *r = 236; *g = 124; *ba = 32; }  // Orange
    else if (b->typ == 2) { *r = 70; *g = 196; *ba = 106; }  // Gruen
    else if (b->typ == 3) { *r = 250; *g = 204; *ba = 64; }  // Amber
    else if (gtaMapIsPrivathaus(b)) { *r = 64; *g = 214; *ba = 224; } // Cyan
}

// Legende: 8 Zeilen, feste Reihenfolge und Farben wie auf der Karte.
static int gtaMapLegendCount(void) { return 8; }

static const char *gtaMapLegendLabel(int idx) {
    switch (idx) {
        case 0: return "HEIM";
        case 1: return "BANK";
        case 2: return "BAUMARKT";
        case 3: return "MARKT";
        case 4: return "TANKE";
        case 5: return "PRIVATHAUS";
        case 6: return "BULLI";
        case 7: return "ZIEL";
        default: return "";
    }
}

static void gtaMapLegendColor(int idx, int *r, int *g, int *ba) {
    *r = 235; *g = 240; *ba = 245;
    if (idx == 0) { *r = 84; *g = 98; *ba = 122; }        // Halle
    else if (idx == 1) { *r = 214; *g = 164; *ba = 44; }  // Bank gold
    else if (idx == 2) { *r = 236; *g = 124; *ba = 32; }  // Baumarkt
    else if (idx == 3) { *r = 70; *g = 196; *ba = 106; }  // Markt
    else if (idx == 4) { *r = 250; *g = 204; *ba = 64; }  // Tankstelle
    else if (idx == 5) { *r = 64; *g = 214; *ba = 224; }  // Privathaus
    else if (idx == 6) { *r = 70; *g = 140; *ba = 255; }  // Bulli blau
    else if (idx == 7) { *r = 255; *g = 210; *ba = 90; }  // Ziel gold
}

static float gtaMapLegendRowY(int idx) {
    return kGtaMapLegendY0 + (float)idx * kGtaMapLegendStep;
}

// Pulsphase 0..1 (1,5 Hz wie der Radar-Zielpunkt).
static float gtaMapPulse(float timeSec) {
    return 0.5f + 0.5f * sinf(timeSec * 9.424778f);
}

// Bildschirm-Rechteck der Grundflaeche eines Gebaeudes aus der Tabelle.
static void gtaMapBuildingScreenRect(int idx, float *sx, float *sy,
                                     float *sw, float *sh) {
    *sx = 0.0f; *sy = 0.0f; *sw = 0.0f; *sh = 0.0f;
    if (idx < 0 || idx >= kNumVillageBuildings) return;
    const VillageBuilding *b = &kVillageBuildings[idx];
    float ax, ay, bx, by;
    gtaMapWorldToScreen(b->x - b->w * 0.5f, b->y - b->d * 0.5f, &ax, &ay);
    gtaMapWorldToScreen(b->x + b->w * 0.5f, b->y + b->d * 0.5f, &bx, &by);
    *sx = ax < bx ? ax : bx;
    *sy = ay < by ? ay : by;
    *sw = (ax < bx ? bx - ax : ax - bx);
    *sh = (ay < by ? by - ay : ay - by);
}

// Bildschirm-Rechteck fuer ein Welt-Rechteck (Strassen, Halle).
static void gtaMapWorldRectScreen(float wx0, float wy0, float wx1, float wy1,
                                  float *sx, float *sy,
                                  float *sw, float *sh) {
    float ax, ay, bx, by;
    gtaMapWorldToScreen(wx0, wy1, &ax, &ay);
    gtaMapWorldToScreen(wx1, wy0, &bx, &by);
    *sx = ax < bx ? ax : bx;
    *sy = ay < by ? ay : by;
    *sw = (ax < bx ? bx - ax : ax - bx);
    *sh = (ay < by ? by - ay : ay - by);
}

// Zeichen-Rueckrufe des Wirtes. rectA = Flaeche mit Alpha, rect =
// Flaeche ohne Alpha, text = Atlas-Schrift (Rueckgabe Breite in px),
// tri = ein flaches Dreieck. ctx zeigt auf die Paketkette des Wirtes.
typedef void (*GtaMapRectFn)(void *ctx, float x, float y, float w, float h,
                             int r, int g, int b, int a);
typedef void (*GtaMapRectRgbFn)(void *ctx, float x, float y, float w, float h,
                                int r, int g, int b);
typedef float (*GtaMapTextFn)(void *ctx, float x, float y, const char *text,
                              int r, int g, int b, float scale);
typedef void (*GtaMapTriFn)(void *ctx, float x0, float y0, float x1, float y1,
                            float x2, float y2, int r, int g, int b);

struct GtaMapDraw {
    void *ctx;
    GtaMapRectFn rectA;
    GtaMapRectRgbFn rect;
    GtaMapTextFn text;
    GtaMapTriFn tri;
};

static int gtaMapDrawOk(const GtaMapDraw *d) {
    return (d && d->rectA && d->rect && d->text && d->tri) ? 1 : 0;
}

// Welt-Rechteck gefuellt zeichnen (Strassen, Halle).
static void gtaMapRectWorld(const GtaMapDraw *d,
                            float wx0, float wy0, float wx1, float wy1,
                            int r, int g, int b) {
    float sx, sy, sw, sh;
    gtaMapWorldRectScreen(wx0, wy0, wx1, wy1, &sx, &sy, &sw, &sh);
    if (sw > 0.5f && sh > 0.5f) d->rect(d->ctx, sx, sy, sw, sh, r, g, b);
}

// 1-px-Rahmen um ein Bildschirm-Rechteck (Alpha-Flaechen).
static void gtaMapBorder(const GtaMapDraw *d, float x, float y,
                         float w, float h, int r, int g, int b, int a) {
    d->rectA(d->ctx, x, y, w, 1.0f, r, g, b, a);
    d->rectA(d->ctx, x, y + h - 1.0f, w, 1.0f, r, g, b, a);
    d->rectA(d->ctx, x, y, 1.0f, h, r, g, b, a);
    d->rectA(d->ctx, x + w - 1.0f, y, 1.0f, h, r, g, b, a);
}

// Raute als zwei Dreiecke (Item-Pickups).
static void gtaMapDiamond(const GtaMapDraw *d, float cx, float cy, float s,
                          int r, int g, int b) {
    d->tri(d->ctx, cx, cy - s, cx + s, cy, cx, cy + s, r, g, b);
    d->tri(d->ctx, cx, cy - s, cx, cy + s, cx - s, cy, r, g, b);
}

// Goldring als 12 Teilstuecke aus Dreiecken (aktives Ziel).
static void gtaMapRing(const GtaMapDraw *d, float cx, float cy, float rad,
                       int r, int g, int b) {
    const float kStep = 0.5235988f; // 2 pi / 12
    float inner = rad - 3.0f;
    for (int k = 0; k < 12; k++) {
        float a0 = (float)k * kStep;
        float a1 = (float)(k + 1) * kStep;
        float c0 = cosf(a0), s0 = sinf(a0);
        float c1 = cosf(a1), s1 = sinf(a1);
        d->tri(d->ctx, cx + c0 * inner, cy + s0 * inner,
               cx + c0 * rad, cy + s0 * rad,
               cx + c1 * rad, cy + s1 * rad, r, g, b);
        d->tri(d->ctx, cx + c0 * inner, cy + s0 * inner,
               cx + c1 * rad, cy + s1 * rad,
               cx + c1 * inner, cy + s1 * inner, r, g, b);
    }
}

// Volle Weltkarte zeichnen. timeSec treibt die Pulse (Ring, Rauten).
// pickupTaken[i] != 0 heisst eingesammelt (kein Zeichen). Rueckgabe:
// Zahl der noch offenen Pickups.
static int gtaMapDraw(const GtaMapDraw *d, float timeSec,
                      float playerX, float playerY, float playerYaw,
                      float bulliX, float bulliY,
                      float objX, float objY, int hasObj,
                      const float *pickupX, const float *pickupY,
                      const int *pickupTaken, int pickupCount) {
    if (!gtaMapDrawOk(d)) return 0;
    float pulse = gtaMapPulse(timeSec);
    int remaining = 0;
    if (pickupX && pickupY && pickupTaken && pickupCount > 0) {
        for (int i = 0; i < pickupCount; i++)
            if (!pickupTaken[i]) remaining++;
    }
    // Rahmen: dunkle Tafel, Goldrand, Plotfeld-Rand.
    float fw = kGtaMapX1 - kGtaMapX0;
    float fh = kGtaMapY1 - kGtaMapY0;
    d->rectA(d->ctx, kGtaMapX0, kGtaMapY0, fw, fh, 16, 20, 30, 242);
    gtaMapBorder(d, kGtaMapX0, kGtaMapY0, fw, fh, 255, 210, 90, 230);
    gtaMapBorder(d, kGtaMapPlotX0 - 3.0f, kGtaMapPlotY0 - 3.0f,
                 (kGtaMapPlotX1 - kGtaMapPlotX0) + 6.0f,
                 (kGtaMapPlotY1 - kGtaMapPlotY0) + 6.0f, 90, 100, 118, 200);
    // Raster alle 10 m im Plotfeld (Orientierung auf der leeren Flaeche).
    {
        float ph = kGtaMapPlotY1 - kGtaMapPlotY0;
        float pw = kGtaMapPlotX1 - kGtaMapPlotX0;
        for (float wx = -50.0f; wx <= 60.0f; wx += 10.0f) {
            float sx, sy;
            gtaMapWorldToScreen(wx, 0.0f, &sx, &sy);
            d->rectA(d->ctx, sx, kGtaMapPlotY0, 1.0f, ph, 36, 44, 58, 110);
        }
        for (float wy = -60.0f; wy <= 10.0f; wy += 10.0f) {
            float sx, sy;
            gtaMapWorldToScreen(0.0f, wy, &sx, &sy);
            d->rectA(d->ctx, kGtaMapPlotX0, sy, pw, 1.0f, 36, 44, 58, 110);
        }
    }
    // Kopfzeile und Nordmarkierung.
    d->text(d->ctx, 56.0f, 54.0f, "BRAMSCHE-HESEPE", 255, 210, 90, 1.3f);
    d->text(d->ctx, 56.0f, 74.0f, "WELTKARTE", 150, 165, 185, 0.7f);
    d->tri(d->ctx, 456.0f, 52.0f, 462.0f, 64.0f, 450.0f, 64.0f,
           255, 210, 90);
    d->text(d->ctx, 452.0f, 64.0f, "N", 255, 210, 90, 0.9f);
    // Strassen nach village.json: Hauptstrasse, Gehwege, Torweg.
    gtaMapRectWorld(d, -38.0f, -34.5f, 38.0f, -29.5f, 66, 70, 78);
    gtaMapRectWorld(d, -38.0f, -29.8f, 38.0f, -28.6f, 112, 114, 110);
    gtaMapRectWorld(d, -38.0f, -35.4f, 38.0f, -34.2f, 112, 114, 110);
    gtaMapRectWorld(d, -1.8f, -32.0f, 1.8f, -22.0f, 82, 82, 76);
    // Halle (HEIM): Fuellung + heller Rand, Blickfang im Norden.
    float hx, hy, hw, hh;
    gtaMapWorldRectScreen(-14.2f, -8.2f, 14.2f, 8.2f, &hx, &hy, &hw, &hh);
    gtaMapRectWorld(d, -14.2f, -8.2f, 14.2f, 8.2f, 74, 86, 106);
    gtaMapBorder(d, hx, hy, hw, hh, 178, 186, 202, 255);
    d->text(d->ctx, hx + 5.0f, hy + 5.0f, "HEIM", 220, 230, 242, 0.8f);
    // Synagogen-Anbau suedlich der Halle (wie im Radar).
    gtaMapRectWorld(d, 7.1f, -11.7f, 11.9f, -8.2f, 150, 130, 170);
    // Alle 38 Gebaeude farbcodiert; Ladennamen als Kurzetikett darueber.
    for (int i = 0; i < kNumVillageBuildings; i++) {
        const VillageBuilding *b = &kVillageBuildings[i];
        float sx, sy, sw, sh;
        int r, g, ba;
        gtaMapBuildingScreenRect(i, &sx, &sy, &sw, &sh);
        gtaMapBuildingColor(b, &r, &g, &ba);
        if (sw > 0.5f && sh > 0.5f)
            d->rect(d->ctx, sx, sy, sw, sh, r, g, ba);
        const char *tag = 0;
        if (b->typ == 0) tag = "BANK";
        else if (b->typ == 1) tag = "BAU";
        else if (b->typ == 2) tag = "MARKT";
        else if (b->typ == 3) tag = "TANKE";
        if (tag) {
            int tr = r < 120 ? r + 90 : r;
            int tg = g < 120 ? g + 90 : g;
            int tb = ba < 120 ? ba + 90 : ba;
            d->text(d->ctx, sx, sy - 11.0f, tag, tr, tg, tb, 0.6f);
        }
    }
    // Offene Pickups: helle Cyan-Rauten, leicht pulsierend.
    if (pickupX && pickupY && pickupTaken && pickupCount > 0) {
        float ds = 5.0f + 2.0f * pulse;
        for (int i = 0; i < pickupCount; i++) {
            float sx, sy;
            if (pickupTaken[i]) continue;
            gtaMapWorldToScreenClamped(pickupX[i], pickupY[i], &sx, &sy);
            gtaMapDiamond(d, sx, sy, ds, 50, 230, 255);
        }
    }
    // Aktives Ziel: pulsierender Goldring mit Kernpunkt.
    if (hasObj) {
        float sx, sy;
        float rad = 11.0f + 5.0f * pulse;
        gtaMapWorldToScreenClamped(objX, objY, &sx, &sy);
        gtaMapRing(d, sx, sy, rad, 255, 210, 90);
        d->rect(d->ctx, sx - 2.0f, sy - 2.0f, 4.0f, 4.0f, 255, 240, 170);
    }
    // Heim-Bulli: blauer Punkt mit hellem Kern.
    {
        float sx, sy;
        gtaMapWorldToScreenClamped(bulliX, bulliY, &sx, &sy);
        d->rect(d->ctx, sx - 6.0f, sy - 4.0f, 12.0f, 8.0f, 70, 140, 255);
        d->rect(d->ctx, sx - 2.5f, sy - 1.5f, 5.0f, 3.0f, 200, 225, 255);
    }
    // Spieler: weisser Chevron in Blickrichtung, dunkler Saum.
    {
        float sx, sy;
        float dirX = cosf(playerYaw);
        float dirY = -sinf(playerYaw); // Norden zeigt nach oben
        float perpX = -dirY;
        float perpY = dirX;
        gtaMapWorldToScreenClamped(playerX, playerY, &sx, &sy);
        d->tri(d->ctx, sx + dirX * 13.0f, sy + dirY * 13.0f,
               sx - dirX * 8.0f + perpX * 8.5f, sy - dirY * 8.0f + perpY * 8.5f,
               sx - dirX * 8.0f - perpX * 8.5f, sy - dirY * 8.0f - perpY * 8.5f,
               16, 20, 30);
        d->tri(d->ctx, sx + dirX * 11.0f, sy + dirY * 11.0f,
               sx - dirX * 7.0f + perpX * 7.0f, sy - dirY * 7.0f + perpY * 7.0f,
               sx - dirX * 7.0f - perpX * 7.0f, sy - dirY * 7.0f - perpY * 7.0f,
               245, 245, 245);
    }
    // Legende rechts: Feld + Text je Zeile, gleiche X fuer alle Zeilen.
    d->text(d->ctx, kGtaMapLegendX, 66.0f, "LEGENDE", 255, 210, 90, 1.0f);
    for (int i = 0; i < gtaMapLegendCount(); i++) {
        int r, g, ba;
        float ry = gtaMapLegendRowY(i);
        gtaMapLegendColor(i, &r, &g, &ba);
        d->rect(d->ctx, kGtaMapLegendX, ry, 14.0f, 10.0f, r, g, ba);
        d->text(d->ctx, kGtaMapLegendTextX, ry - 1.0f,
                gtaMapLegendLabel(i), 235, 240, 245, 0.85f);
    }
    // Hinweis unter der Legende: Orts- und Tastenstand.
    {
        float ly = gtaMapLegendRowY(gtaMapLegendCount() - 1) + 26.0f;
        d->text(d->ctx, kGtaMapLegendX, ly, "SELECT: KARTE AUS",
                170, 230, 255, 0.7f);
        d->text(d->ctx, kGtaMapLegendX, ly + 15.0f, "START: PAUSE AUS",
                170, 230, 255, 0.7f);
    }
    // Fusszeile im Rahmen.
    d->text(d->ctx, 56.0f, 392.0f,
            "SELECT = KARTE AUS . START/KREIS = PAUSE AUS",
            170, 230, 255, 0.7f);
    return remaining;
}

#endif // ASYLHEIM_GTA_WORLD_MAP_H
