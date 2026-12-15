// Weltkarte 1:1 Bramsche-Hesepe (1600 m x 1600 m) mit zwei Zoom-Stufen
// und interaktivem GPS-Wegpunkt-Cursor (San-Andreas-Stil).
// Reines C++98 (ee-g++ 3.2.3): keine C++11-Tokens, kein Heap.
// Datenbasis ist hesepe_real_data.h (1600-m-Tabellen); diese Datei
// zeichnet sie nur. Die Zeichnung laeuft ueber dieselben
// Rueckruf-Signaturen (Wm1Draw) wie gta_world_map.h, damit beide
// Karten denselben
// Wirt (main_ps2.cpp) nutzen koennen. main_ps2.cpp bleibt hiervon
// unberuehrt; das Merge bindet die Datei spaeter ein.
//
// Rahmen: x = 40..600, y = 44..408 (640x448). Plotfeld quadratisch
// 166..474 x 70..378 (308 px), damit die quadratische Welt ohne
// Verzerrung (Norden oben, gleiche Skala fuer x und y) hineinpasst.
// Links die Legende, rechts Zoom-/Cursor-/GPS-Stand, unten die
// Statuszeile mit Zone und naechstem POI am Cursor.
//
// Welt: x Ost, y Nord (Meter), Ursprung (0,0) = LAB-Halle.
// Zoom 0 = GESAMT (volle 1600 m x 1600 m, LAB bis Bahnhof/Kanal).
// Zoom 1 = NAH (360 m x 360 m um den Karten-Cursor). Umschalten
// mit R1 (wm1ToggleZoom). Der Cursor laeuft mit D-Pad/L-Stick
// (wm1MoveCursor, dy > 0 heisst Norden). KREUZ setzt einen eigenen
// GPS-Wegpunkt (wm1ToggleWaypoint: Rueckgabe 1 mit Zielwerten fuer
// gpsSetCustomTarget); erneutes KREUZ in der Naehe loescht ihn.
#ifndef ASYLHEIM_GTA_WORLD_MAP_1TO1_H
#define ASYLHEIM_GTA_WORLD_MAP_1TO1_H

#include <cmath>
#include <cstring>
#include "hesepe_real_data.h"

// Rahmen und (quadratisches) Plotfeld in Bildschirm-Pixeln.
static const float kWm1FrameX0 = 40.0f;
static const float kWm1FrameX1 = 600.0f;
static const float kWm1FrameY0 = 44.0f;
static const float kWm1FrameY1 = 408.0f;
static const float kWm1PlotX0 = 166.0f;
static const float kWm1PlotX1 = 474.0f;
static const float kWm1PlotY0 = 70.0f;
static const float kWm1PlotY1 = 378.0f;
// Ansichtsgroessen in Metern (beide Zoom-Stufen sind Quadrate).
static const float kWm1ZoomFarM = 1600.0f;
static const float kWm1ZoomNearM = 360.0f;
// Cursor-Geschwindigkeit bei Vollanschlag (Meter pro Sekunde).
static const float kWm1CursorSpeedFar = 550.0f;
static const float kWm1CursorSpeedNear = 150.0f;
// KREUZ loescht den Wegpunkt, wenn der Cursor so nah dran ist.
static const float kWm1WpClearRadiusM = 30.0f;
// Bis zu dieser Distanz traegt der Wegpunkt den POI-Namen als Label.
static const float kWm1WpLabelPoiM = 450.0f;

// Karten-Zustand. Statisch mit Null initialisiert steht der Cursor
// auf der LAB-Halle (0,0) in Zoom 0 ohne eigenen Wegpunkt.
struct Wm1State {
    int zoom;
    float cursorX;
    float cursorY;
    int hasWaypoint;
    float wpX;
    float wpY;
    char wpLabel[24];
};

static float wm1ClampF(float v, float lo, float hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static float wm1WorldMinX(void) { return (float)kHesepeMapWest; }
static float wm1WorldMaxX(void) { return (float)kHesepeMapEast; }
static float wm1WorldMinY(void) { return (float)kHesepeMapSouth; }
static float wm1WorldMaxY(void) { return (float)kHesepeMapNorth; }

static float wm1ClampWorldX(float x) {
    return wm1ClampF(x, wm1WorldMinX(), wm1WorldMaxX());
}

static float wm1ClampWorldY(float y) {
    return wm1ClampF(y, wm1WorldMinY(), wm1WorldMaxY());
}

// Zustand initsieren: Cursor auf dem Spieler (in die Welt geklemmt),
// Zoom 0 (Gesamtkarte), kein eigener Wegpunkt.
static void wm1Init(Wm1State *st, float playerX, float playerY) {
    if (!st) return;
    st->zoom = 0;
    st->cursorX = wm1ClampWorldX(playerX);
    st->cursorY = wm1ClampWorldY(playerY);
    st->hasWaypoint = 0;
    st->wpX = 0.0f;
    st->wpY = 0.0f;
    st->wpLabel[0] = '\0';
}

static int wm1Zoom(const Wm1State *st) {
    return st ? st->zoom : 0;
}

// Zoom-Stufe setzen (0 = Gesamt 1600 m, 1 = Nah 360 m).
static int wm1SetZoom(Wm1State *st, int zoom) {
    if (!st) return 0;
    st->zoom = zoom ? 1 : 0;
    st->cursorX = wm1ClampWorldX(st->cursorX);
    st->cursorY = wm1ClampWorldY(st->cursorY);
    return st->zoom;
}

// Zoom umschalten (Taste R1 in der Weltkarte). Rueckgabe: neue Stufe.
static int wm1ToggleZoom(Wm1State *st) {
    if (!st) return 0;
    return wm1SetZoom(st, st->zoom ? 0 : 1);
}

// Cursor direkt setzen (in die Welt geklemmt).
static void wm1SetCursor(Wm1State *st, float x, float y) {
    if (!st) return;
    st->cursorX = wm1ClampWorldX(x);
    st->cursorY = wm1ClampWorldY(y);
}

// Cursor auf den Spieler holen (z. B. beim Oeffnen der Karte).
static void wm1CenterCursorOnPlayer(Wm1State *st, float playerX,
                                    float playerY) {
    wm1SetCursor(st, playerX, playerY);
}

// Cursor bewegen: dx > 0 = Ost, dy > 0 = Nord (D-Pad oben). dx/dy
// werden auf [-1, 1] geklemmt, dt ist die Schrittweite in Sekunden.
// Der Cursor bleibt immer in der 1600-m-Welt.
static void wm1MoveCursor(Wm1State *st, float dx, float dy, float dt) {
    if (!st || dt <= 0.0f) return;
    float speed = st->zoom ? kWm1CursorSpeedNear : kWm1CursorSpeedFar;
    float mx = wm1ClampF(dx, -1.0f, 1.0f) * speed * dt;
    float my = wm1ClampF(dy, -1.0f, 1.0f) * speed * dt;
    st->cursorX = wm1ClampWorldX(st->cursorX + mx);
    st->cursorY = wm1ClampWorldY(st->cursorY + my);
}

// Ansichtsrechteck in Weltmetern. Zoom 0 zeigt die volle Welt;
// Zoom 1 zeigt 360 m x 360 m um den Cursor, ans Karteninnere
// geklemmt, damit nie Land ausserhalb der Welt erscheint.
static void wm1ViewRect(const Wm1State *st, float *vx0, float *vy0,
                        float *vx1, float *vy1) {
    if (!st || !st->zoom) {
        *vx0 = wm1WorldMinX();
        *vy0 = wm1WorldMinY();
        *vx1 = wm1WorldMaxX();
        *vy1 = wm1WorldMaxY();
        return;
    }
    float half = kWm1ZoomNearM * 0.5f;
    float cx = wm1ClampF(st->cursorX, wm1WorldMinX() + half,
                         wm1WorldMaxX() - half);
    float cy = wm1ClampF(st->cursorY, wm1WorldMinY() + half,
                         wm1WorldMaxY() - half);
    *vx0 = cx - half;
    *vy0 = cy - half;
    *vx1 = cx + half;
    *vy1 = cy + half;
}

// Ansichtskantenlaenge in Metern (1600 oder 360).
static float wm1ViewSizeM(const Wm1State *st) {
    return (st && st->zoom) ? kWm1ZoomNearM : kWm1ZoomFarM;
}

// Skala in Pixeln pro Meter (Plotfeld ist quadratisch).
static float wm1Scale(const Wm1State *st) {
    float side = kWm1PlotX1 - kWm1PlotX0;
    return side / wm1ViewSizeM(st);
}

// Weltmeter -> Bildschirm. Punkte ausserhalb der Ansicht landen
// ausserhalb des Plotfeldes (fuer geclampte Varianten unten).
static void wm1WorldToScreen(const Wm1State *st, float wx, float wy,
                             float *sx, float *sy) {
    float vx0, vy0, vx1, vy1;
    wm1ViewRect(st, &vx0, &vy0, &vx1, &vy1);
    float s = wm1Scale(st);
    *sx = kWm1PlotX0 + (wx - vx0) * s;
    *sy = kWm1PlotY1 - (wy - vy0) * s;
}

// Wie oben, aber ins Plotfeld geklemmt (fuer wandernde Marker).
static void wm1WorldToScreenClamped(const Wm1State *st, float wx, float wy,
                                    float *sx, float *sy) {
    wm1WorldToScreen(st, wx, wy, sx, sy);
    *sx = wm1ClampF(*sx, kWm1PlotX0, kWm1PlotX1);
    *sy = wm1ClampF(*sy, kWm1PlotY0, kWm1PlotY1);
}

// Zonenname am Weltpunkt. Die Zonen ueberlappen sich an der B68;
// spaetere (spezifischere) Zonen gewinnen. Leerer String, wenn der
// Punkt in keiner Zone liegt (offene Flur im Suedwesten).
static int wm1ZoneAtIndex(float wx, float wy) {
    for (int i = kNumHesepeZones - 1; i >= 0; i--) {
        const HesepeZoneDef *z = &kHesepeZones[i];
        if (wx >= (float)z->minX && wx <= (float)z->maxX &&
            wy >= (float)z->minY && wy <= (float)z->maxY) {
            return i;
        }
    }
    return -1;
}

static const char *wm1ZoneAt(float wx, float wy) {
    int idx = wm1ZoneAtIndex(wx, wy);
    return idx >= 0 ? kHesepeZones[idx].name : "";
}

// POI-Rollen der Datentabelle (1 LAB, 2 Bank, 3 Fachmarkt, 4 Markt,
// 5 Tankstelle, 6 Sonderposten, 8 Bahnhof, 9 Kirche, 10 Schule,
// 11 Haltestelle, 12 Verwaltung). Nur sie tragen Namen auf der Karte
// und zaehlen fuer den naechsten POI in der Statuszeile.
static int wm1IsPoiRole(int roleId) {
    return (roleId >= 1 && roleId <= 6) ||
           (roleId >= 8 && roleId <= 12);
}

static const char *wm1PoiLabel(int roleId) {
    switch (roleId) {
        case 1: return "LAB";
        case 2: return "BANK";
        case 3: return "BAUMARKT";
        case 4: return "MARKT";
        case 5: return "TANKSTELLE";
        case 6: return "SONDERPOSTEN";
        case 8: return "BAHNHOF";
        case 9: return "KIRCHE";
        case 10: return "SCHULE";
        case 11: return "HALTESTELLE";
        case 12: return "VERWALTUNG";
        default: return "";
    }
}

// Kurzes Kartenschild fuer ein Gebaeude (nur POI-Rollen).
static const char *wm1PoiTag(int roleId) {
    switch (roleId) {
        case 1: return "LAB";
        case 2: return "BANK";
        case 3: return "BAU";
        case 4: return "MARKT";
        case 5: return "TANKE";
        case 6: return "SONDER";
        case 8: return "BAHNHOF";
        case 9: return "KIRCHE";
        case 10: return "SCHULE";
        case 11: return "HALT";
        case 12: return "VERW.";
        default: return "";
    }
}

// Naechster benannter POI am Weltpunkt. Rueckgabe: Label (oder
// leerer String, wenn die Tabelle keine POIs haette); die Distanz
// in Metern geht optional ueber distM heraus.
static const char *wm1NearestPoi(float wx, float wy, float *distM) {
    float bestSq = -1.0f;
    const char *best = "";
    for (int i = 0; i < kNumHesepeBuildings; i++) {
        const HesepeBuilding *b = &kHesepeBuildings[i];
        if (!wm1IsPoiRole(b->roleId)) continue;
        float dx = b->x - wx;
        float dy = b->y - wy;
        float dSq = dx * dx + dy * dy;
        if (bestSq < 0.0f || dSq < bestSq) {
            bestSq = dSq;
            best = wm1PoiLabel(b->roleId);
        }
    }
    if (distM) *distM = bestSq >= 0.0f ? sqrtf(bestSq) : 0.0f;
    return best;
}

// Zeichen in den Puffer haengen (sicher gekuerzt, immer 0-terminiert).
static void wm1AppendStr(char *buf, int bufSize, int *pos,
                         const char *text) {
    if (!text) return;
    while (*text && *pos < bufSize - 1) {
        buf[*pos] = *text;
        (*pos)++;
        text++;
    }
    if (bufSize > 0) buf[*pos] = '\0';
}

static void wm1AppendInt(char *buf, int bufSize, int *pos, int value) {
    char tmp[12];
    int n = 0;
    int neg = value < 0 ? 1 : 0;
    unsigned int u = neg ? (unsigned int)(-(value + 1)) + 1u
                         : (unsigned int)value;
    if (u == 0u) tmp[n++] = '0';
    while (u > 0u && n < 11) {
        tmp[n++] = (char)('0' + (int)(u % 10u));
        u /= 10u;
    }
    if (neg && *pos < bufSize - 1) {
        buf[*pos] = '-';
        (*pos)++;
    }
    while (n > 0 && *pos < bufSize - 1) {
        n--;
        buf[*pos] = tmp[n];
        (*pos)++;
    }
    if (bufSize > 0) buf[*pos] = '\0';
}

// "X <meter> Y <meter>" in den Puffer schreiben (fuer Seitenzeilen).
static void wm1FormatXY(char *buf, int bufSize, float wx, float wy) {
    if (!buf || bufSize <= 0) return;
    int pos = 0;
    buf[0] = '\0';
    wm1AppendStr(buf, bufSize, &pos, "X ");
    wm1AppendInt(buf, bufSize, &pos, (int)(wx >= 0.0f ? wx + 0.5f
                                                       : wx - 0.5f));
    wm1AppendStr(buf, bufSize, &pos, " Y ");
    wm1AppendInt(buf, bufSize, &pos, (int)(wy >= 0.0f ? wy + 0.5f
                                                       : wy - 0.5f));
}

// Statuszeile unten in der Karte: Zone unter dem Cursor, naechster
// POI mit Entfernung und (falls gesetzt) der eigene GPS-Wegpunkt.
// Beispiel: "CURSOR: GEWERBE B68 . NAH: TANKSTELLE (620M)".
static void wm1CursorStatus(const Wm1State *st, char *buf, int bufSize) {
    if (!buf || bufSize <= 0) return;
    buf[0] = '\0';
    if (!st) return;
    int pos = 0;
    const char *zone = wm1ZoneAt(st->cursorX, st->cursorY);
    float distM = 0.0f;
    const char *poi = wm1NearestPoi(st->cursorX, st->cursorY, &distM);
    wm1AppendStr(buf, bufSize, &pos, "CURSOR: ");
    wm1AppendStr(buf, bufSize, &pos, zone[0] ? zone : "KEINE ZONE");
    wm1AppendStr(buf, bufSize, &pos, " . NAH: ");
    wm1AppendStr(buf, bufSize, &pos, poi[0] ? poi : "KEINER");
    wm1AppendStr(buf, bufSize, &pos, " (");
    wm1AppendInt(buf, bufSize, &pos, (int)(distM + 0.5f));
    wm1AppendStr(buf, bufSize, &pos, "M)");
    if (st->hasWaypoint) {
        wm1AppendStr(buf, bufSize, &pos, " . GPS: ");
        wm1AppendStr(buf, bufSize, &pos,
                     st->wpLabel[0] ? st->wpLabel : "ZIEL");
    }
}

// Eigenen GPS-Wegpunkt umschalten (Taste KREUZ auf der Karte):
// - Kein Wegpunkt: Ziel auf die Cursor-Position setzen, Rueckgabe 1.
//   outX/outY (* falls angegeben) erhalten die Zielposition fuer
//   gpsSetCustomTarget, outLabel (falls angegeben) das Label aus dem
//   Zustand (naechster POI in der Naehe, sonst Zone, sonst "GPS-ZIEL").
// - Wegpunkt gesetzt und Cursor in der Naehe (<= 30 m): loeschen,
//   Rueckgabe 0.
// - Wegpunkt gesetzt, Cursor weiter weg: Ziel auf den Cursor
//   verschieben, Rueckgabe 1.
static int wm1ToggleWaypoint(Wm1State *st, float *outX, float *outY,
                             const char **outLabel) {
    if (!st) return 0;
    if (st->hasWaypoint) {
        float dx = st->cursorX - st->wpX;
        float dy = st->cursorY - st->wpY;
        if (sqrtf(dx * dx + dy * dy) <= kWm1WpClearRadiusM) {
            st->hasWaypoint = 0;
            st->wpLabel[0] = '\0';
            return 0;
        }
    }
    st->hasWaypoint = 1;
    st->wpX = st->cursorX;
    st->wpY = st->cursorY;
    float distM = 0.0f;
    const char *poi = wm1NearestPoi(st->wpX, st->wpY, &distM);
    const char *zone = wm1ZoneAt(st->wpX, st->wpY);
    const char *label = "GPS-ZIEL";
    if (poi[0] && distM <= kWm1WpLabelPoiM) label = poi;
    else if (zone[0]) label = zone;
    int pos = 0;
    st->wpLabel[0] = '\0';
    wm1AppendStr(st->wpLabel, (int)sizeof(st->wpLabel), &pos, label);
    if (outX) *outX = st->wpX;
    if (outY) *outY = st->wpY;
    if (outLabel) *outLabel = st->wpLabel;
    return 1;
}

// Eigenen GPS-Wegpunkt loeschen (ohne Umschalt-Logik).
static void wm1ClearWaypoint(Wm1State *st) {
    if (!st) return;
    st->hasWaypoint = 0;
    st->wpLabel[0] = '\0';
}

static int wm1HasWaypoint(const Wm1State *st) {
    return (st && st->hasWaypoint) ? 1 : 0;
}

// Kartenfarbe einer Landflaeche: 0 Acker gruen, 1 Acker braun,
// 2 Wiese, 3 Gewerbe, 4 Wald, 5 Wasser, 6 Platz, 7 Parkplatz,
// 8 Sportplatz.
static void wm1LandColor(int kind, int *r, int *g, int *b) {
    *r = 92; *g = 92; *b = 96;
    if (kind == 0) { *r = 74; *g = 104; *b = 58; }
    else if (kind == 1) { *r = 126; *g = 100; *b = 68; }
    else if (kind == 2) { *r = 86; *g = 116; *b = 66; }
    else if (kind == 3) { *r = 98; *g = 98; *b = 102; }
    else if (kind == 4) { *r = 44; *g = 78; *b = 46; }
    else if (kind == 5) { *r = 48; *g = 102; *b = 142; }
    else if (kind == 6) { *r = 160; *g = 150; *b = 128; }
    else if (kind == 7) { *r = 106; *g = 106; *b = 110; }
    else if (kind == 8) { *r = 80; *g = 132; *b = 78; }
}

// Kartenfarbe einer Strasse: 0 B68 und 1 B218 leuchtend Goldgelb,
// 2 Rampen Orange-Gelb, 3 Dorf- und 4 Wohnstrassen Hellgrau,
// 5 Bahn (Bett dunkel, Striche weiss), 6 Kanal Blau,
// 7 LAB-Zufahrt hellgrau, 8 Feldweg gedeckt.
static void wm1RoadColor(int typ, int *r, int *g, int *b) {
    *r = 180; *g = 180; *b = 176;
    if (typ == 0 || typ == 1) { *r = 255; *g = 204; *b = 64; }
    else if (typ == 2) { *r = 255; *g = 172; *b = 62; }
    else if (typ == 3) { *r = 208; *g = 208; *b = 202; }
    else if (typ == 4) { *r = 186; *g = 186; *b = 182; }
    else if (typ == 5) { *r = 42; *g = 42; *b = 46; }
    else if (typ == 6) { *r = 58; *g = 122; *b = 184; }
    else if (typ == 7) { *r = 192; *g = 192; *b = 186; }
    else if (typ == 8) { *r = 140; *g = 134; *b = 112; }
}

// Kartenfarbe eines Gebaeudes nach Rolle: 1 LAB-Halle, 2 Bank gold,
// 3 Baumarkt (Fachmarkt) orange, 4 Markt gruen, 5 Tankstelle
// bernstein, 6 Sonderposten rot, 8 Bahnhof cyan, 9 Kirche weiss,
// alles andere warmgrau (Wohnhaeuser); Gewerbehallenzwischenstufe
// (Rolle 14) etwas kuehler, Bauernhof (Rolle 15) erdig.
static void wm1BuildingColor(const HesepeBuilding *b, int *r, int *g,
                             int *ba) {
    *r = 154; *g = 148; *ba = 136;
    if (!b) return;
    if (b->roleId == 1) { *r = 228; *g = 140; *ba = 62; }
    else if (b->roleId == 2) { *r = 214; *g = 164; *ba = 44; }
    else if (b->roleId == 3) { *r = 240; *g = 128; *ba = 34; }
    else if (b->roleId == 4) { *r = 72; *g = 202; *ba = 110; }
    else if (b->roleId == 5) { *r = 252; *g = 206; *ba = 66; }
    else if (b->roleId == 6) { *r = 210; *g = 52; *ba = 52; }
    else if (b->roleId == 8) { *r = 70; *g = 216; *ba = 228; }
    else if (b->roleId == 9) { *r = 240; *g = 240; *ba = 234; }
    else if (b->roleId == 14) { *r = 134; *g = 136; *ba = 142; }
    else if (b->roleId == 15) { *r = 166; *g = 154; *ba = 128; }
}

// Zeichen-Rueckrufe des Wirtes mit denselben Signaturen wie
// GtaMapDraw in gta_world_map.h (rectA = Flaeche mit Alpha,
// rect = Flaeche ohne Alpha, text = Atlas-Schrift mit
// Breiten-Rueckgabe, tri = ein flaches Dreieck). Das Merge kann
// ein Wm1Draw aus denselben Host-Funktionen fuellen.
typedef void (*Wm1RectFn)(void *ctx, float x, float y, float w, float h,
                          int r, int g, int b, int a);
typedef void (*Wm1RectRgbFn)(void *ctx, float x, float y, float w,
                             float h, int r, int g, int b);
typedef float (*Wm1TextFn)(void *ctx, float x, float y, const char *text,
                           int r, int g, int b, float scale);
typedef void (*Wm1TriFn)(void *ctx, float x0, float y0, float x1,
                         float y1, float x2, float y2, int r, int g, int b);

struct Wm1Draw {
    void *ctx;
    Wm1RectFn rectA;
    Wm1RectRgbFn rect;
    Wm1TextFn text;
    Wm1TriFn tri;
};

static int wm1DrawOk(const Wm1Draw *d) {
    return (d && d->rectA && d->rect && d->text && d->tri) ? 1 : 0;
}


// Bildschirm-Polygon am Plotfeld beschneiden (Sutherland-Hodgman,
// vier Kanten). Puffer fix; ein Viereck waechst auf hoechstens
// acht Ecken. Rueckgabe: Eckenanzahl nach dem Beschneiden.
static int wm1ClipPlot(float *px, float *py, int count) {
    float bx[16];
    float by[16];
    int n = count;
    for (int edge = 0; edge < 4 && n > 0; edge++) {
        float loX = kWm1PlotX0;
        float hiX = kWm1PlotX1;
        float loY = kWm1PlotY0;
        float hiY = kWm1PlotY1;
        int m = 0;
        for (int i = 0; i < n; i++) {
            float cx = px[i];
            float cy = py[i];
            float qx = px[(i + n - 1) % n];
            float qy = py[(i + n - 1) % n];
            int cin;
            int qin;
            if (edge == 0) {
                cin = cx >= loX ? 1 : 0;
                qin = qx >= loX ? 1 : 0;
            } else if (edge == 1) {
                cin = cx <= hiX ? 1 : 0;
                qin = qx <= hiX ? 1 : 0;
            } else if (edge == 2) {
                cin = cy >= loY ? 1 : 0;
                qin = qy >= loY ? 1 : 0;
            } else {
                cin = cy <= hiY ? 1 : 0;
                qin = qy <= hiY ? 1 : 0;
            }
            if (cin != qin) {
                float t;
                if (edge == 0 || edge == 1) {
                    float bound = edge == 0 ? loX : hiX;
                    t = (cx - qx) != 0.0f ? (bound - qx) / (cx - qx) : 0.0f;
                } else {
                    float bound = edge == 2 ? loY : hiY;
                    t = (cy - qy) != 0.0f ? (bound - qy) / (cy - qy) : 0.0f;
                }
                if (m < 16) {
                    bx[m] = qx + (cx - qx) * t;
                    by[m] = qy + (cy - qy) * t;
                    m++;
                }
            }
            if (cin && m < 16) {
                bx[m] = cx;
                by[m] = cy;
                m++;
            }
        }
        n = m;
        for (int i = 0; i < n; i++) {
            px[i] = bx[i];
            py[i] = by[i];
        }
    }
    return n;
}

// Gefuelltes Bildschirm-Vieleck zeichnen, ans Plotfeld beschnitten
// (als Dreiecks-Faecher). So bleiben alle Kartenflaechen sicher
// im Plotfeld, auch lange Strassen am Anschnittsrand. Die Ecken
// werden in feste 16er-Puffer kopiert, weil das Beschneiden aus
// einem Viereck bis zu acht Ecken machen kann.
static void wm1FillPoly(const Wm1Draw *d, const float *qx,
                        const float *qy, int count, int r, int g, int b) {
    if (count < 3 || count > 16) return;
    float cx[16];
    float cy[16];
    for (int i = 0; i < count; i++) {
        cx[i] = qx[i];
        cy[i] = qy[i];
    }
    int n = wm1ClipPlot(cx, cy, count);
    for (int i = 1; i + 1 < n; i++) {
        d->tri(d->ctx, cx[0], cy[0], cx[i], cy[i], cx[i + 1], cy[i + 1],
               r, g, b);
    }
}

// Welt-Viereck (Mitte, Breite, Tiefe, Drehung in Grad) gefuellt
// zeichnen. minHalfM haelt kleine Gebaeude in der Gesamtkarte als
// sichtbare Punkte, statt sie auf Bruchteile eines Pixels schrumpfen
// zu lassen.
static void wm1FillWorldQuad(const Wm1Draw *d, const Wm1State *st,
                             float cx, float cy, float w, float dep,
                             float yawDeg, float minHalfM,
                             int r, int g, int b) {
    float hw = w * 0.5f;
    float hd = dep * 0.5f;
    if (hw < minHalfM) hw = minHalfM;
    if (hd < minHalfM) hd = minHalfM;
    float a = yawDeg * 0.01745329f;
    float ca = cosf(a);
    float sa = sinf(a);
    float lx[4];
    float ly[4];
    lx[0] = -hw; ly[0] = -hd;
    lx[1] = hw;  ly[1] = -hd;
    lx[2] = hw;  ly[2] = hd;
    lx[3] = -hw; ly[3] = hd;
    float qx[4];
    float qy[4];
    for (int i = 0; i < 4; i++) {
        float wx = cx + lx[i] * ca - ly[i] * sa;
        float wy = cy + lx[i] * sa + ly[i] * ca;
        wm1WorldToScreen(st, wx, wy, &qx[i], &qy[i]);
    }
    wm1FillPoly(d, qx, qy, 4, r, g, b);
}

// Strassenstueck als gefuelltes Welt-Viereck zeichnen. halfWMeter
// ist die halbe Fahrbahnbreite; minHalfPx haelt duenne Wege in der
// Gesamtkarte sichtbar.
static void wm1FillRoadSeg(const Wm1Draw *d, const Wm1State *st,
                           float x1, float y1, float x2, float y2,
                           float halfWMeter, float minHalfPx,
                           int r, int g, int b) {
    float dx = x2 - x1;
    float dy = y2 - y1;
    float len = sqrtf(dx * dx + dy * dy);
    if (len < 0.001f) return;
    float halfM = halfWMeter;
    float minM = minHalfPx / wm1Scale(st);
    if (halfM < minM) halfM = minM;
    float pxn = -dy / len * halfM;
    float pyn = dx / len * halfM;
    float qx[4];
    float qy[4];
    wm1WorldToScreen(st, x1 + pxn, y1 + pyn, &qx[0], &qy[0]);
    wm1WorldToScreen(st, x2 + pxn, y2 + pyn, &qx[1], &qy[1]);
    wm1WorldToScreen(st, x2 - pxn, y2 - pyn, &qx[2], &qy[2]);
    wm1WorldToScreen(st, x1 - pxn, y1 - pyn, &qx[3], &qy[3]);
    wm1FillPoly(d, qx, qy, 4, r, g, b);
}

// Text mit Ursprung sicher im Rahmen: der Ursprung wird geklemmt,
// die Schaetzbreite (7 px je Zeichen und Skalenfaktor) bleibt im
// Rahmen. Die Host-Schrift bleibt der einzige Massstab.
static void wm1Text(const Wm1Draw *d, float x, float y,
                    const char *text, int r, int g, int b, float scale) {
    if (!text || !text[0]) return;
    int len = 0;
    while (text[len]) len++;
    float estW = (float)len * 7.0f * scale;
    float maxX = kWm1FrameX1 - 2.0f - estW;
    if (maxX < kWm1FrameX0 + 2.0f) maxX = kWm1FrameX0 + 2.0f;
    float cx = wm1ClampF(x, kWm1FrameX0 + 2.0f, maxX);
    float cy = wm1ClampF(y, kWm1FrameY0 + 2.0f, kWm1FrameY1 - 10.0f);
    d->text(d->ctx, cx, cy, text, r, g, b, scale);
}

// 1-px-Rahmen um ein Bildschirm-Rechteck (Alpha-Flaechen).
static void wm1Border(const Wm1Draw *d, float x, float y, float w,
                      float h, int r, int g, int b, int a) {
    d->rectA(d->ctx, x, y, w, 1.0f, r, g, b, a);
    d->rectA(d->ctx, x, y + h - 1.0f, w, 1.0f, r, g, b, a);
    d->rectA(d->ctx, x, y, 1.0f, h, r, g, b, a);
    d->rectA(d->ctx, x + w - 1.0f, y, 1.0f, h, r, g, b, a);
}

// Raute als zwei Dreiecke (Randmarke fuer den Spieler ausserhalb).
static void wm1Diamond(const Wm1Draw *d, float cx, float cy, float s,
                       int r, int g, int b) {
    d->tri(d->ctx, cx, cy - s, cx + s, cy, cx, cy + s, r, g, b);
    d->tri(d->ctx, cx, cy - s, cx, cy + s, cx - s, cy, r, g, b);
}

// Ring als 12 Teilstuecke aus Dreiecken (Ziel- und Fadenkreuze).
static void wm1Ring(const Wm1Draw *d, float cx, float cy, float rad,
                    int r, int g, int b) {
    const float kStep = 0.5235988f; // 2 pi / 12
    float inner = rad - 3.0f;
    if (inner < 1.0f) inner = 1.0f;
    for (int k = 0; k < 12; k++) {
        float a0 = (float)k * kStep;
        float a1 = (float)(k + 1) * kStep;
        float c0 = cosf(a0), s0 = sinf(a0);
        float c1 = cosf(a1), s1 = sinf(a1);
        d->tri(d->ctx, cx + c0 * inner, cy + s0 * inner,
               cx + c0 * rad, cy + s0 * rad, cx + c1 * rad, cy + s1 * rad,
               r, g, b);
        d->tri(d->ctx, cx + c0 * inner, cy + s0 * inner,
               cx + c1 * rad, cy + s1 * rad, cx + c1 * inner,
               cy + s1 * inner, r, g, b);
    }
}

// Pulsphase 0..1 (1,5 Hz wie der Radar-Zielpunkt).
static float wm1Pulse(float timeSec) {
    return 0.5f + 0.5f * sinf(timeSec * 9.424778f);
}

// Feste Beschriftungspunkte je Zone (Weltmeter, Index = Zonen-ID).
// Sie liegen in ruhigen Flaechen abseits der Strassen und Gebaeude.
static const int kWm1ZoneLabelXY[][2] = {
    {-80, 210},
    {250, 300},
    {695, 430},
    {1030, 385},
    {1100, -500},
    {1020, -605}
};

// Legende links im Rahmen: 12 Zeilen in fester Reihenfolge mit den
// Farben der Karte (Gebaeude-Rollen, Bulli, Mission, GPS-Ziel).
static int wm1LegendCount(void) { return 12; }

static const char *wm1LegendLabel(int idx) {
    switch (idx) {
        case 0: return "LAB-HALLE";
        case 1: return "BANK";
        case 2: return "BAUMARKT";
        case 3: return "MARKT";
        case 4: return "TANKE";
        case 5: return "SONDERPOSTEN";
        case 6: return "BAHNHOF";
        case 7: return "KIRCHE";
        case 8: return "HAUS";
        case 9: return "BULLI";
        case 10: return "MISSION";
        case 11: return "GPS-ZIEL";
        default: return "";
    }
}

static void wm1LegendColor(int idx, int *r, int *g, int *b) {
    *r = 235; *g = 240; *b = 245;
    if (idx == 0) { *r = 228; *g = 140; *b = 62; }
    else if (idx == 1) { *r = 214; *g = 164; *b = 44; }
    else if (idx == 2) { *r = 240; *g = 128; *b = 34; }
    else if (idx == 3) { *r = 72; *g = 202; *b = 110; }
    else if (idx == 4) { *r = 252; *g = 206; *b = 66; }
    else if (idx == 5) { *r = 210; *g = 52; *b = 52; }
    else if (idx == 6) { *r = 70; *g = 216; *b = 228; }
    else if (idx == 7) { *r = 240; *g = 240; *b = 234; }
    else if (idx == 8) { *r = 154; *g = 148; *b = 136; }
    else if (idx == 9) { *r = 70; *g = 140; *b = 255; }
    else if (idx == 10) { *r = 255; *g = 210; *b = 90; }
    else if (idx == 11) { *r = 60; *g = 230; *b = 110; }
}

// Fadenkreuz: duenner Ring plus vier Striche und Kernpunkt.
// Mittelpunkt muss so geklemmt sein, dass Ring und Striche sicher
// im Rahmen bleiben (Plotfeldabstand zum Rahmen genuegt dafuer).
static void wm1Crosshair(const Wm1Draw *d, float sx, float sy,
                         float rad, float tickLen, float tickW,
                         int r, int g, int b) {
    wm1Ring(d, sx, sy, rad, r, g, b);
    float off = rad + 2.0f;
    d->rect(d->ctx, sx - tickW * 0.5f, sy - off - tickLen, tickW, tickLen,
            r, g, b);
    d->rect(d->ctx, sx - tickW * 0.5f, sy + off, tickW, tickLen, r, g, b);
    d->rect(d->ctx, sx - off - tickLen, sy - tickW * 0.5f, tickLen, tickW,
            r, g, b);
    d->rect(d->ctx, sx + off, sy - tickW * 0.5f, tickLen, tickW, r, g, b);
    d->rect(d->ctx, sx - 1.5f, sy - 1.5f, 3.0f, 3.0f, r, g, b);
}

// Volle 1:1-Weltkarte zeichnen. timeSec treibt die Pulse (Missions-
// ring). bulliX/bulliY ist der Heim-Bulli, objX/objY das aktive
// Missionsziel (hasObj). Der Cursor und der eigene GPS-Wegpunkt
// kommen aus dem Zustand. Alle Kartenflaechen werden ans Plotfeld
// beschnitten, alle Marker bleiben im Rahmen.
static void wm1Draw(const Wm1Draw *d, const Wm1State *st,
                    float timeSec, float playerX, float playerY,
                    float playerYaw, float bulliX, float bulliY,
                    float objX, float objY, int hasObj) {
    if (!wm1DrawOk(d) || !st) return;
    float pulse = wm1Pulse(timeSec);
    float scale = wm1Scale(st);
    float vx0, vy0, vx1, vy1;
    wm1ViewRect(st, &vx0, &vy0, &vx1, &vy1);
    // Rahmen: dunkle Tafel, Goldrand, Plotfeld mit Landgrund.
    float fw = kWm1FrameX1 - kWm1FrameX0;
    float fh = kWm1FrameY1 - kWm1FrameY0;
    d->rectA(d->ctx, kWm1FrameX0, kWm1FrameY0, fw, fh, 16, 20, 30, 242);
    wm1Border(d, kWm1FrameX0, kWm1FrameY0, fw, fh, 255, 210, 90, 230);
    d->rect(d->ctx, kWm1PlotX0, kWm1PlotY0, kWm1PlotX1 - kWm1PlotX0,
            kWm1PlotY1 - kWm1PlotY0, 22, 27, 24);
    wm1Border(d, kWm1PlotX0 - 3.0f, kWm1PlotY0 - 3.0f,
                 (kWm1PlotX1 - kWm1PlotX0) + 6.0f,
                 (kWm1PlotY1 - kWm1PlotY0) + 6.0f, 90, 100, 118, 200);
    // Kopfzeile links oben und Nordmarkierung rechts oben.
    wm1Text(d, 56.0f, 52.0f, "HESEPE 1:1", 255, 210, 90, 1.15f);
    wm1Text(d, 56.0f, 70.0f, "WELTKARTE 1600M", 150, 165, 185, 0.6f);
    d->tri(d->ctx, 582.0f, 50.0f, 590.0f, 64.0f, 574.0f, 64.0f, 255, 210, 90);
    wm1Text(d, 578.0f, 66.0f, "N", 255, 210, 90, 0.8f);
    // Landflaechen (alle Patches der Tabelle) als Vierecke.
    for (int i = 0; i < kNumHesepeLandPatches; i++) {
        const HesepeLandPatch *p = &kHesepeLandPatches[i];
        int r, g, b;
        wm1LandColor(p->kind, &r, &g, &b);
        wm1FillWorldQuad(d, st, p->x, p->y, p->w, p->d,
                         (float)p->yawDeg, 0.0f, r, g, b);
    }
    // Raster alle 250 m (Gesamt) bzw. 50 m (Nahansicht).
    {
        float step = st->zoom ? 50.0f : 250.0f;
        float ph = kWm1PlotY1 - kWm1PlotY0;
        float pw = kWm1PlotX1 - kWm1PlotX0;
        float gx = ceilf(vx0 / step) * step;
        for (; gx <= vx1 + 0.5f; gx += step) {
            float sx, sy;
            wm1WorldToScreen(st, gx, vy0, &sx, &sy);
            if (sx >= kWm1PlotX0 && sx <= kWm1PlotX1)
                d->rectA(d->ctx, sx, kWm1PlotY0, 1.0f, ph, 120, 130, 120, 46);
        }
        float gy = ceilf(vy0 / step) * step;
        for (; gy <= vy1 + 0.5f; gy += step) {
            float sx, sy;
            wm1WorldToScreen(st, vx0, gy, &sx, &sy);
            if (sy >= kWm1PlotY0 && sy <= kWm1PlotY1)
                d->rectA(d->ctx, kWm1PlotX0, sy, pw, 1.0f, 120, 130, 120, 46);
        }
    }
    // Strassen nach Typenreihenfolge: Feldwege und LAB-Zufahrt
    // unten, Wohn-/Dorfstrassen, Kanal, Rampen, zuletzt die beiden
    // Bundesstrassen. Bruecken (flag) bekommen eine helle Mitte.
    {
        static const int kOrder[8] = {8, 7, 4, 3, 6, 2, 0, 1};
        for (int oi = 0; oi < 8; oi++) {
            int typ = kOrder[oi];
            int r, g, b;
            wm1RoadColor(typ, &r, &g, &b);
            for (int i = 0; i < kNumHesepeRoads; i++) {
                const HesepeRoadSeg *s = &kHesepeRoads[i];
                if (s->typ != typ) continue;
                wm1FillRoadSeg(d, st, (float)s->x1, (float)s->y1,
                               (float)s->x2, (float)s->y2,
                               (float)s->width * 0.5f, 0.9f, r, g, b);
                if (s->flag) {
                    wm1FillRoadSeg(d, st, (float)s->x1, (float)s->y1,
                                   (float)s->x2, (float)s->y2, 0.4f, 0.5f,
                                   245, 245, 240);
                }
            }
        }
    }
    // Bahnlinie: dunkles Gleisbett und weiss-schwarz gestrichelte
    // Schienen (12 m Strich, 8 m Luecke), ueber den Strassen.
    for (int i = 0; i < kNumHesepeRoads; i++) {
        const HesepeRoadSeg *s = &kHesepeRoads[i];
        if (s->typ != 5) continue;
        wm1FillRoadSeg(d, st, (float)s->x1, (float)s->y1, (float)s->x2,
                       (float)s->y2, (float)s->width * 0.5f + 1.5f, 1.7f,
                       42, 42, 46);
        float dx = (float)s->x2 - (float)s->x1;
        float dy = (float)s->y2 - (float)s->y1;
        float len = sqrtf(dx * dx + dy * dy);
        if (len < 1.0f) continue;
        for (float along = 0.0f; along < len; along += 20.0f) {
            float a2 = along + 12.0f;
            if (a2 > len) a2 = len;
            float t1 = along / len;
            float t2 = a2 / len;
            wm1FillRoadSeg(d, st, (float)s->x1 + dx * t1,
                           (float)s->y1 + dy * t1, (float)s->x1 + dx * t2,
                           (float)s->y1 + dy * t2, 1.1f, 0.9f, 238, 238, 238);
        }
    }
    // Alle Gebaeude der Tabelle farbcodiert nach Rolle, gedreht wie in
    // der Tabelle; kleine Haeuser bleiben als Punkte lesbar.
    {
        float minHalfM = 0.85f / scale;
        for (int i = 0; i < kNumHesepeBuildings; i++) {
            const HesepeBuilding *b = &kHesepeBuildings[i];
            int r, g, ba;
            wm1BuildingColor(b, &r, &g, &ba);
            wm1FillWorldQuad(d, st, b->x, b->y, b->w, b->d,
                             (float)b->yawDeg, minHalfM, r, g, ba);
        }
        // Kirchenkreuz auf der Kirche (Rolle 9), wenn sie im Bild ist.
        float half = st->zoom ? 7.0f : 4.0f;
        for (int i = 0; i < kNumHesepeBuildings; i++) {
            const HesepeBuilding *b = &kHesepeBuildings[i];
            if (b->roleId != 9) continue;
            float sx, sy;
            wm1WorldToScreen(st, b->x, b->y, &sx, &sy);
            if (sx < kWm1PlotX0 + half || sx > kWm1PlotX1 - half ||
                sy < kWm1PlotY0 + half || sy > kWm1PlotY1 - half) {
                continue;
            }
            d->rect(d->ctx, sx - half, sy - 1.0f, half * 2.0f, 2.0f,
                    150, 60, 60);
            d->rect(d->ctx, sx - 1.0f, sy - half, 2.0f, half * 2.0f,
                    150, 60, 60);
        }
    }
    // Massstabsbalken unten links im Plotfeld (250 m bzw. 50 m).
    {
        float lenM = st->zoom ? 50.0f : 250.0f;
        float lenPx = lenM * scale;
        float bx = kWm1PlotX0 + 8.0f;
        float by = kWm1PlotY1 - 18.0f;
        d->rectA(d->ctx, bx - 3.0f, by - 13.0f, lenPx + 6.0f, 22.0f,
                 10, 12, 14, 190);
        d->rect(d->ctx, bx, by, lenPx, 3.0f, 240, 240, 235);
        d->rect(d->ctx, bx, by - 3.0f, 2.0f, 7.0f, 240, 240, 235);
        d->rect(d->ctx, bx + lenPx - 2.0f, by - 3.0f, 2.0f, 7.0f,
                240, 240, 235);
        wm1Text(d, bx, by - 12.0f, st->zoom ? "50M" : "250M",
                215, 220, 215, 0.55f);
    }
    // Zonen-Namen dezent an festen Punkten, nur wenn im Bild.
    for (int i = 0; i < kNumHesepeZones; i++) {
        const HesepeZoneDef *z = &kHesepeZones[i];
        int zid = z->id;
        if (zid < 0 || zid > 5) continue;
        float sx, sy;
        wm1WorldToScreen(st, (float)kWm1ZoneLabelXY[zid][0],
                         (float)kWm1ZoneLabelXY[zid][1], &sx, &sy);
        if (sx < kWm1PlotX0 + 2.0f || sx > kWm1PlotX1 - 2.0f ||
            sy < kWm1PlotY0 + 2.0f || sy > kWm1PlotY1 - 2.0f) {
            continue;
        }
        wm1Text(d, sx + 3.0f, sy, z->name, 172, 182, 172,
                st->zoom ? 0.62f : 0.5f);
    }
    // POI-Schilder: in der Gesamtkarte die Orientierungs-POIs,
    // in der Nahansicht alle benannten Orte.
    for (int i = 0; i < kNumHesepeBuildings; i++) {
        const HesepeBuilding *b = &kHesepeBuildings[i];
        if (!wm1IsPoiRole(b->roleId)) continue;
        if (!st->zoom && b->roleId >= 10) continue;
        float sx, sy;
        wm1WorldToScreen(st, b->x, b->y, &sx, &sy);
        if (sx < kWm1PlotX0 + 2.0f || sx > kWm1PlotX1 - 2.0f ||
            sy < kWm1PlotY0 + 2.0f || sy > kWm1PlotY1 - 2.0f) {
            continue;
        }
        int r, g, ba;
        wm1BuildingColor(b, &r, &g, &ba);
        int tr = r < 120 ? r + 90 : r;
        int tg = g < 120 ? g + 90 : g;
        int tb = ba < 120 ? ba + 90 : ba;
        wm1Text(d, sx + 4.0f, sy - 11.0f, wm1PoiTag(b->roleId),
                tr, tg, tb, 0.55f);
    }
    // Aktives Missionsziel: pulsierender Goldring mit Kernpunkt,
    // ans Plotfeld geklemmt wie in der Dorfkarte.
    if (hasObj) {
        float sx, sy;
        float rad = 11.0f + 5.0f * pulse;
        wm1WorldToScreenClamped(st, objX, objY, &sx, &sy);
        wm1Ring(d, sx, sy, rad, 255, 210, 90);
        d->rect(d->ctx, sx - 2.0f, sy - 2.0f, 4.0f, 4.0f, 255, 240, 170);
    }
    // Eigener GPS-Wegpunkt: gruener Ring mit Fadenkreuz.
    if (st->hasWaypoint) {
        float sx, sy;
        wm1WorldToScreenClamped(st, st->wpX, st->wpY, &sx, &sy);
        wm1Crosshair(d, sx, sy, 10.0f, 7.0f, 2.0f, 60, 235, 115);
    }
    // Heim-Bulli: blauer Punkt mit hellem Kern, ans Feld geklemmt.
    {
        float sx, sy;
        wm1WorldToScreenClamped(st, bulliX, bulliY, &sx, &sy);
        d->rect(d->ctx, sx - 6.0f, sy - 4.0f, 12.0f, 8.0f, 70, 140, 255);
        d->rect(d->ctx, sx - 2.5f, sy - 1.5f, 5.0f, 3.0f, 200, 225, 255);
    }
    // Spieler: weisser Chevron in Blickrichtung. Ausserhalb der
    // Nahansicht nur eine kleine Raute am Rand (kein falscher Ort).
    {
        float sx, sy;
        wm1WorldToScreen(st, playerX, playerY, &sx, &sy);
        if (sx >= kWm1PlotX0 - 14.0f && sx <= kWm1PlotX1 + 14.0f &&
            sy >= kWm1PlotY0 - 14.0f && sy <= kWm1PlotY1 + 14.0f) {
            float dirX = cosf(playerYaw);
            float dirY = -sinf(playerYaw);
            float perpX = -dirY;
            float perpY = dirX;
            d->tri(d->ctx, sx + dirX * 13.0f, sy + dirY * 13.0f,
                   sx - dirX * 8.0f + perpX * 8.5f,
                   sy - dirY * 8.0f + perpY * 8.5f,
                   sx - dirX * 8.0f - perpX * 8.5f,
                   sy - dirY * 8.0f - perpY * 8.5f, 16, 20, 30);
            d->tri(d->ctx, sx + dirX * 11.0f, sy + dirY * 11.0f,
                   sx - dirX * 7.0f + perpX * 7.0f,
                   sy - dirY * 7.0f + perpY * 7.0f,
                   sx - dirX * 7.0f - perpX * 7.0f,
                   sy - dirY * 7.0f - perpY * 7.0f, 245, 245, 245);
        } else {
            float csx, csy;
            wm1WorldToScreenClamped(st, playerX, playerY, &csx, &csy);
            wm1Diamond(d, csx, csy, 5.0f, 245, 245, 245);
        }
    }
    // Karten-Cursor: feines goldenes Fadenkreuz (D-Pad-Ziel).
    {
        float sx, sy;
        wm1WorldToScreen(st, st->cursorX, st->cursorY, &sx, &sy);
        sx = wm1ClampF(sx, kWm1PlotX0 + 20.0f, kWm1PlotX1 - 20.0f);
        sy = wm1ClampF(sy, kWm1PlotY0 + 20.0f, kWm1PlotY1 - 20.0f);
        wm1Crosshair(d, sx, sy, 10.0f, 7.0f, 2.0f, 255, 205, 80);
    }
    // Legende links: Farbfeld plus Text je Zeile.
    wm1Text(d, 56.0f, 84.0f, "LEGENDE", 255, 210, 90, 0.85f);
    for (int i = 0; i < wm1LegendCount(); i++) {
        int r, g, b;
        float ry = 104.0f + (float)i * 16.0f;
        wm1LegendColor(i, &r, &g, &b);
        d->rect(d->ctx, 56.0f, ry, 12.0f, 9.0f, r, g, b);
        wm1Text(d, 72.0f, ry - 1.0f, wm1LegendLabel(i), 235, 240, 245, 0.62f);
    }
    // Seitenfeld rechts: Zoom, Tasten, GPS-Stand, Cursorstand.
    {
        char xyBuf[32];
        wm1Text(d, 482.0f, 84.0f, "ZOOM", 255, 210, 90, 0.85f);
        wm1Text(d, 482.0f, 102.0f, st->zoom ? "NAH 360M" : "GESAMT 1600M",
                235, 240, 245, 0.62f);
        wm1Text(d, 482.0f, 122.0f, "R1: ZOOM", 170, 230, 255, 0.62f);
        wm1Text(d, 482.0f, 137.0f, "D-PAD: CURSOR", 170, 230, 255, 0.62f);
        wm1Text(d, 482.0f, 152.0f, "KREUZ: GPS", 170, 230, 255, 0.62f);
        wm1Text(d, 482.0f, 182.0f, "GPS-ZIEL", 255, 210, 90, 0.85f);
        if (st->hasWaypoint) {
            wm1Text(d, 482.0f, 200.0f,
                    st->wpLabel[0] ? st->wpLabel : "ZIEL",
                    110, 240, 160, 0.62f);
            wm1FormatXY(xyBuf, (int)sizeof(xyBuf), st->wpX, st->wpY);
            wm1Text(d, 482.0f, 215.0f, xyBuf, 170, 230, 255, 0.62f);
        } else {
            wm1Text(d, 482.0f, 200.0f, "AUS", 170, 180, 190, 0.62f);
            wm1Text(d, 482.0f, 215.0f, "KREUZ SETZT", 170, 180, 190, 0.62f);
        }
        wm1Text(d, 482.0f, 245.0f, "CURSOR", 255, 210, 90, 0.85f);
        wm1FormatXY(xyBuf, (int)sizeof(xyBuf), st->cursorX, st->cursorY);
        wm1Text(d, 482.0f, 263.0f, xyBuf, 235, 240, 245, 0.62f);
        wm1Text(d, 482.0f, 293.0f, "SELECT: KARTE AUS", 170, 180, 190, 0.6f);
    }
    // Statuszeile unten: Zone und naechster POI am Cursor.
    {
        char status[128];
        wm1CursorStatus(st, status, (int)sizeof(status));
        wm1Text(d, 56.0f, 388.0f, status, 240, 244, 248, 0.8f);
    }
}

#endif // ASYLHEIM_GTA_WORLD_MAP_1TO1_H
