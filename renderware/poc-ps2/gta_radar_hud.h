// GTA-style PS2 HUD polish module: dark-gold radar bezel, rotating
// north pip, off-radar objective arrow, floating cash/ruf popups and
// the compact stamina bar under the radar. Self-contained C++98:
// pure layout/pool logic plus lean 2D draws through the host emit
// helpers (emitScreenQuad, emitScreenQuadA, emitPacketTri, drawUiText)
// and qword_t, which the host declares before including this header.
// Frame 640x448; radar panel 538..630 x 346..438, centre 584/392,
// radius 42 px (1 px je Meter, Blick-orientiert wie drawRadar).
#ifndef GTA_RADAR_HUD_H
#define GTA_RADAR_HUD_H

#include <math.h>
#include <stdio.h>
#include <string.h>

// ---- Festlegungen (alle HUD-Rechtecke bleiben ueberlappungsfrei) -------
static const float kGtaRadarCX = 584.0f;
static const float kGtaRadarCY = 392.0f;
static const float kGtaRadarR = 42.0f;      // Blip-Reichweite in px
static const float kGtaRimR = 38.0f;        // Pip-/Pfeil-Radius am Rand
static const float kGtaStamX = 541.0f;      // Ausdauerbalken unter dem Radar
static const float kGtaStamY = 441.0f;
static const float kGtaStamW = 86.0f;       // 541..627 wie Radar-Innenbreite
static const float kGtaStamH = 4.0f;
static const float kGtaPopX = 18.0f;        // Popups unter der Tageskarte links
static const float kGtaPopLane0Y = 184.0f;  // Karte endet bei y=170 (max.)
static const float kGtaPopLanePitch = 16.0f;
static const float kGtaPopLife = 1.3f;      // s Lebensdauer je Popup
static const float kGtaPopRise = 12.0f;     // px Aufstieg ueber die Lebensdauer
static const int kGtaPopMax = 8;

// ---- Popup-Pool (fixe 8 Slots, Ring bei Ueberlauf) ---------------------
// kind: 0 = EUR plus, 1 = EUR minus, 2 = RUF plus, 3 = RUF minus.
struct GtaFloatPop {
    int active;
    int kind;
    int lane;        // 0..7, kleinste freie Spur bei Spawn
    float age;       // s seit Spawn, 0..GtaPopLife
    float laneY;     // Anker-y dieser Spur
    char text[24];   // z. B. "+25 EUR", "-30 EUR", "BULLI +45 EUR"
};
static GtaFloatPop gtaPops[8];
static int gtaHudGeldBase = 0;   // zuletzt gesehener Geldstand (Poll)
static int gtaHudRufBase = 0;    // zuletzt gesehener Rufstand (Poll)
static int gtaHudSeen = 0;       // 1, sobald Basis einmal gesetzt ist

static float gtaClampf(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

// ---- Reine Geometrie (testbar ohne GS) ----------------------------------
// Nord-Pip: Offset vom Radarzentrum. Welt-Norden (+y) in Radar-Koordinaten
// ist (-cos(yaw), -sin(yaw)) in (right, up); Screen-y waechst nach unten.
static void gtaNorthPipPos(float yaw, float radius, float *ox, float *oy) {
    *ox = -cosf(yaw) * radius;
    *oy = -sinf(yaw) * radius;
}

// Ziel-Offset (px vom Zentrum) auf den Rand klemmen. Rueckgabe 1, wenn das
// Ziel ausserhalb der Reichweite liegt (Off-Radar-Pfeil noetig), sonst 0
// und (*ox,*oy) bleiben unveraendert (In-Radar-Blip zeichnet der Host).
static int gtaWaypointRim(float odx, float ody, float rimR, float *ox, float *oy) {
    float len2 = odx * odx + ody * ody;
    if (len2 <= kGtaRadarR * kGtaRadarR) {
        *ox = odx;
        *oy = ody;
        return 0;
    }
    float len = sqrtf(len2);
    if (len < 0.001f) { // Zentrum: kein Pfeil moeglich
        *ox = odx;
        *oy = ody;
        return 0;
    }
    *ox = odx / len * rimR;
    *oy = ody / len * rimR;
    return 1;
}

// ---- Popup-Farben: Gewinne knackig gruen, Ausgaben Amber/Sofrot --------
static void gtaPopBaseColor(int kind, int *r, int *g, int *b) {
    if (kind == 0) { *r = 95; *g = 255; *b = 140; }       // EUR plus
    else if (kind == 1) { *r = 255; *g = 190; *b = 90; }  // EUR minus (Amber)
    else if (kind == 2) { *r = 150; *g = 255; *b = 120; } // RUF plus
    else { *r = 255; *g = 130; *b = 105; }                // RUF minus (Sofrot)
}

// Letzte 35 % der Lebensdauer blenden die Farbe zur Dunkelbasis aus
// (drawUiText kennt kein Alpha).
static void gtaPopFadeColor(int kind, float age01, int *r, int *g, int *b) {
    gtaPopBaseColor(kind, r, g, b);
    float t = age01 < 0.65f ? 0.0f : (age01 - 0.65f) / 0.35f;
    if (t > 1.0f) t = 1.0f;
    *r = (int)((float)(*r) * (1.0f - t) + 30.0f * t + 0.5f);
    *g = (int)((float)(*g) * (1.0f - t) + 38.0f * t + 0.5f);
    *b = (int)((float)(*b) * (1.0f - t) + 48.0f * t + 0.5f);
}

static float gtaPopY(float laneY, float age) {
    float t = kGtaPopLife > 0.0f ? age / kGtaPopLife : 1.0f;
    return laneY - kGtaPopRise * gtaClampf(t, 0.0f, 1.0f);
}

// Popup-Text formen: mit Praefix "BULLI +45 EUR", sonst "+25 EUR"/"-3 RUF".
static void gtaFormatPop(char *dst, int cap, const char *prefix, int delta, int isRuf) {
    const char *unit = isRuf ? "RUF" : "EUR";
    char num[16];
    if (delta >= 0) snprintf(num, sizeof(num), "+%d %s", delta, unit);
    else snprintf(num, sizeof(num), "-%d %s", -delta, unit);
    if (prefix != NULL && prefix[0] != 0) snprintf(dst, cap, "%s %s", prefix, num);
    else snprintf(dst, cap, "%s", num);
}

static int gtaHudActiveCount(void) {
    int n = 0;
    for (int i = 0; i < 8; i++) if (gtaPops[i].active) n++;
    return n;
}

// Kleinste freie Spur (0 = oberste) unter den aktiven Popups.
static int gtaPickLane(void) {
    int used[8];
    for (int i = 0; i < 8; i++) used[i] = 0;
    for (int i = 0; i < 8; i++) {
        if (gtaPops[i].active && gtaPops[i].lane >= 0 && gtaPops[i].lane < 8)
            used[gtaPops[i].lane] = 1;
    }
    for (int i = 0; i < 8; i++) if (!used[i]) return i;
    return 0;
}

// Popup spawnen. Pool voll: aeltester Slot wird ueberschrieben (Ring).
// Rueckgabe: Slot-Index oder -1 bei delta == 0.
static int gtaSpawnPop(const char *prefix, int delta, int isRuf) {
    if (delta == 0) return -1;
    int slot = -1;
    for (int i = 0; i < 8; i++) {
        if (!gtaPops[i].active) { slot = i; break; }
    }
    if (slot < 0) {
        float oldest = -1.0f;
        for (int i = 0; i < 8; i++) {
            if (gtaPops[i].age > oldest) { oldest = gtaPops[i].age; slot = i; }
        }
    }
    if (slot < 0) return -1;
    int lane = gtaPickLane();
    gtaPops[slot].active = 1;
    gtaPops[slot].kind = isRuf ? (delta > 0 ? 2 : 3) : (delta > 0 ? 0 : 1);
    gtaPops[slot].lane = lane;
    gtaPops[slot].age = 0.0f;
    gtaPops[slot].laneY = kGtaPopLane0Y + (float)lane * kGtaPopLanePitch;
    gtaFormatPop(gtaPops[slot].text, (int)sizeof(gtaPops[slot].text),
                 prefix, delta, isRuf);
    return slot;
}

// Basis auf aktuellen Stand setzen, ohne Popup (Start/Checkpoint-Laden).
static void gtaHudSnap(int geldNow, int rufNow) {
    gtaHudGeldBase = geldNow;
    gtaHudRufBase = rufNow;
    gtaHudSeen = 1;
}

// Beschrifteter Spawn (z. B. "BULLI +45 EUR"). delta == 0 heisst:
// Delta aus der Poll-Basis zum aktuellen Stand berechnen. Die Basis
// der betroffenen Groesse wird auf den aktuellen Stand gezogen, damit
// der Poll dasselbe Ereignis nicht doppelt meldet.
static void gtaHudSpawnLabeled(const char *prefix, int delta, int isRuf,
                               int geldNow, int rufNow) {
    if (!gtaHudSeen) gtaHudSnap(geldNow, rufNow);
    int d = delta;
    if (d == 0) d = isRuf ? (rufNow - gtaHudRufBase) : (geldNow - gtaHudGeldBase);
    gtaSpawnPop(prefix, d, isRuf);
    if (isRuf) gtaHudRufBase = rufNow;
    else gtaHudGeldBase = geldNow;
}

// Je Bildfolge: Popups altern lassen und Geld-/Ruf-Deltas als Popups
// spawnen (faengt addGeld, Ausgaben und jede direkte ruf-Zuweisung).
static void gtaHudUpdate(float dt, int geldNow, int rufNow) {
    float step = gtaClampf(dt, 0.0f, 0.5f);
    for (int i = 0; i < 8; i++) {
        if (!gtaPops[i].active) continue;
        gtaPops[i].age += step;
        if (gtaPops[i].age >= kGtaPopLife) gtaPops[i].active = 0;
    }
    if (!gtaHudSeen) {
        gtaHudSnap(geldNow, rufNow);
        return;
    }
    int dGeld = geldNow - gtaHudGeldBase;
    int dRuf = rufNow - gtaHudRufBase;
    if (dGeld != 0) {
        gtaSpawnPop(NULL, dGeld, 0);
        gtaHudGeldBase = geldNow;
    }
    if (dRuf != 0) {
        gtaSpawnPop(NULL, dRuf, 1);
        gtaHudRufBase = rufNow;
    }
}

// ---- Ausdauerbalken: Fuellbreite + Farbe -------------------------------
static float gtaStaminaFillW(float stamina01) {
    return kGtaStamW * gtaClampf(stamina01, 0.0f, 1.0f);
}

// Kaffee-Sprint-Boost (coffeeT > 0): gold pulsierend, sonst ruhig cyan.
static void gtaStaminaColor(float coffeeT, float phase, int *r, int *g, int *b) {
    if (coffeeT > 0.0f) {
        float pulse = 0.5f + 0.5f * sinf(phase * 9.424778f);
        *r = 255;
        *g = (int)(170.0f + 60.0f * pulse + 0.5f);
        *b = (int)(40.0f + 50.0f * pulse + 0.5f);
    } else {
        *r = 80; *g = 220; *b = 255;
    }
}

// ---- Zeichnen (Host-Helfer: emitScreenQuad/A, emitPacketTri, drawUiText)
static void gtaHudDrawRadarFrame(qword_t **q) {
    // Dunkelgoldener 2-px-Rahmen um die Radar-Glaskarte (538..630 x 346..438).
    emitScreenQuad(q, 536.0f, 344.0f, 96.0f, 2.0f, 150, 118, 50);
    emitScreenQuad(q, 536.0f, 438.0f, 96.0f, 2.0f, 150, 118, 50);
    emitScreenQuad(q, 536.0f, 344.0f, 2.0f, 96.0f, 150, 118, 50);
    emitScreenQuad(q, 630.0f, 344.0f, 2.0f, 96.0f, 150, 118, 50);
    // Helle Gold-Ecken als Stealth-Akzent.
    emitScreenQuad(q, 536.0f, 344.0f, 9.0f, 3.0f, 215, 180, 90);
    emitScreenQuad(q, 623.0f, 344.0f, 9.0f, 3.0f, 215, 180, 90);
    emitScreenQuad(q, 536.0f, 437.0f, 9.0f, 3.0f, 215, 180, 90);
    emitScreenQuad(q, 623.0f, 437.0f, 9.0f, 3.0f, 215, 180, 90);
}

// Rotierender N-Kompass-Pip am Radar-Rand: Goldraute + dunkles N.
static void gtaHudDrawNorthPip(qword_t **q, float yaw, float cx, float cy) {
    float ox, oy;
    gtaNorthPipPos(yaw, kGtaRimR, &ox, &oy);
    float px = cx + ox, py = cy + oy;
    float s = 6.0f;
    emitPacketTri(q, px, py - s, px + s * 0.7f, py, px, py + s, 215, 180, 90);
    emitPacketTri(q, px, py - s, px, py + s, px - s * 0.7f, py, 215, 180, 90);
    drawUiText(q, px - 3.5f, py - 5.5f, "N", 30, 24, 10, 0.7f);
}

// Pulsierender Goldpfeil am Rand, wenn das Ziel ausserhalb liegt.
static void gtaHudDrawWaypoint(qword_t **q, float odx, float ody, float phase) {
    float ox, oy;
    if (!gtaWaypointRim(odx, ody, kGtaRimR, &ox, &oy)) return;
    float len = sqrtf(ox * ox + oy * oy);
    if (len < 0.001f) return;
    float dx = ox / len, dy = oy / len;
    float px = -dy, py = dx;
    float pulse = 0.5f + 0.5f * sinf(phase * 9.424778f);
    float tipR = 44.0f;
    float baseR = 33.0f + pulse * 3.0f;
    float halfW = 6.0f + pulse * 2.0f;
    float tipX = kGtaRadarCX + dx * tipR, tipY = kGtaRadarCY + dy * tipR;
    float bmx = kGtaRadarCX + dx * baseR, bmy = kGtaRadarCY + dy * baseR;
    float lX = bmx + px * halfW, lY = bmy + py * halfW;
    float rX = bmx - px * halfW, rY = bmy - py * halfW;
    emitPacketTri(q, tipX, tipY, lX, lY, rX, rY, 255, 200, 60);
    float cX = kGtaRadarCX + dx * baseR, cY = kGtaRadarCY + dy * baseR;
    emitScreenQuad(q, cX - 2.0f, cY - 2.0f, 4.0f, 4.0f, 255, 240, 170);
}

// Duenner Ausdauerbalken direkt unter dem Radar (541..627, 4 px hoch).
static void gtaHudDrawStaminaBar(qword_t **q, float stamina01, float coffeeT, float phase) {
    emitScreenQuadA(q, kGtaStamX, kGtaStamY, kGtaStamW, kGtaStamH, 13, 17, 26, 150);
    float w = gtaStaminaFillW(stamina01);
    if (w > 0.5f) {
        int r, g, b;
        gtaStaminaColor(coffeeT, phase, &r, &g, &b);
        emitScreenQuad(q, kGtaStamX, kGtaStamY, w, kGtaStamH, r, g, b);
    }
}

// Schwebende Geld-/Ruf-Popups links unter der Tageskarte (Spuren ab y=184,
// Aufstieg 12 px: oberste Spur endet bei y=172, Karte max. y=170).
static void gtaHudDrawPopups(qword_t **q) {
    if (gtaHudActiveCount() == 0) return;
    for (int i = 0; i < 8; i++) {
        if (!gtaPops[i].active) continue;
        float age01 = kGtaPopLife > 0.0f ? gtaPops[i].age / kGtaPopLife : 1.0f;
        float y = gtaPopY(gtaPops[i].laneY, gtaPops[i].age);
        int r, g, b;
        gtaPopFadeColor(gtaPops[i].kind, age01, &r, &g, &b);
        drawUiText(q, kGtaPopX + 1.0f, y + 1.0f, gtaPops[i].text, 24, 28, 36, 0.95f);
        drawUiText(q, kGtaPopX, y, gtaPops[i].text, r, g, b, 0.95f);
    }
}

#endif // GTA_RADAR_HUD_H
