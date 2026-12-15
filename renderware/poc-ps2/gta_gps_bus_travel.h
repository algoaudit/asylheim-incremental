// GTA-GPS-BUS: Zielpfeil mit Entfernung oben mittig im HUD plus
// Linienbus-Haltestellen mit Fahrpreis und Schwarz-Fade. Reine Regeln
// plus 2D-Zeichnung ueber die Host-Helfer (emitScreenQuadA,
// emitPacketTri, emitGlassPanel, drawUiText, drawUiTextFit,
// uiTextWidth, qword_t), die der Host vor dem Include deklariert
// (wie in gta_radar_hud.h). C++98, kein STL, kein Heap.
// Frame 640x448. Die Haltestellen-Tabelle ist bewusst kompakt:
// fuer die grosse Karte genuegt ein Tabellenwechsel der kBusStops.
#ifndef GTA_GPS_BUS_TRAVEL_H
#define GTA_GPS_BUS_TRAVEL_H

#include <math.h>
#include <stdio.h>
#include <string.h>

static const float kGpsPi = 3.14159265f;
static const float kGpsTwoPi = 6.28318531f;
static const float kGpsArrowMinDist = 18.0f; // Pfeil erst ab dieser Distanz
static const float kGpsReachDist = 10.0f;    // Wegpunkt erreicht: loeschen
static const int kBusFareEUR = 2;            // Fahrpreis je Fahrt
static const float kBusNearDist = 2.8f;      // Haltestellen-Radius zu Fuss
static const float kBusFadeSec = 0.45f;      // Schwarz-Fade: hin + her
static const int kBusStopCount = 4;
static const int kBusMinGameMin = 5;         // Spielminuten je Fahrt

static const int GPS_BUS_OK = 0;
static const int GPS_BUS_ERR_SAME = 1;    // Ziel = aktuelle Haltestelle
static const int GPS_BUS_ERR_WANTED = 2;  // Fahndung ab 2 Sternen
static const int GPS_BUS_ERR_MONEY = 3;   // weniger als 2 EUR

static const int GPS_BUS_EV_NONE = 0;
static const int GPS_BUS_EV_OPEN = 1;      // Overlay geoeffnet
static const int GPS_BUS_EV_CLOSE = 2;     // Overlay geschlossen
static const int GPS_BUS_EV_NAV = 3;       // Auswahl bewegt
static const int GPS_BUS_EV_TRAVEL = 4;    // Fahrt bestaetigt (Fade laeuft)
static const int GPS_BUS_EV_ERR_MONEY = 5;
static const int GPS_BUS_EV_ERR_SAME = 6;
static const int GPS_BUS_EV_ERR_WANTED = 7;
static const int GPS_BUS_EV_GPSTARGET = 8; // VIERECK: GPS-Wegpunkt gesetzt

// ---- Haltestellen (aktuelle Karte: freie Gehweg-Punkte, keine Wand) --
// faceYaw: Blickrichtung nach der Ankunft (Mathe-Winkel wie playerYaw:
// Vorwaerts ist (cos, sin); Ost = 0, Nord = +PI/2, Sued = -PI/2).
struct GtaBusStop {
    const char *name;
    float x;
    float y;
    float faceYaw;
};
static const GtaBusStop kBusStops[4] = {
    {"HESEPE LAB",          0.0f, -16.2f, -1.5708f}, // Torweg am LAB-Tor
    {"HESEPE DORF / MARKT", -4.0f, -29.2f,  0.0f},   // Nord-Gehweg Dorfmitte
    {"TANKSTELLE / B68",    15.7f, -29.2f, 0.0f},    // Gehweg vor der Tankstelle
    {"PRIVATHAUS / WEST",  -33.5f, -34.8f,  0.0f}    // Sued-Gehweg am Privathaus
};

// ---- Zustand (fixe Felder, kein Heap) ----------------------------------
struct GtaGpsTarget {
    int active;
    float x;
    float y;
    char label[24];
};
struct GtaGpsBusState {
    int inited;
    GtaGpsTarget custom;
    int nearStop;     // -1 = keine Haltestelle in Reichweite, sonst 0..3
    int overlayOpen;  // 1 = Zielwahl-Overlay offen
    int selStop;      // gewaehlte Ziel-Haltestelle im Overlay
    int fadePhase;    // 1 = Schwarz-Fade laeuft
    float fadeT;      // 0..kBusFadeSec
    int fadeSwapped;  // Ankunfts-Teleport in der Schwarz-Phase geschehen
    int destStop;     // Ziel der laufenden Fahrt
};
static GtaGpsBusState g_gpsBus;

static void gpsBusInit(void) {
    memset(&g_gpsBus, 0, sizeof(g_gpsBus));
    g_gpsBus.inited = 1;
    g_gpsBus.nearStop = -1;
    g_gpsBus.selStop = 1;
    g_gpsBus.destStop = -1;
}
static void gpsBusEnsureInit(void) {
    if (!g_gpsBus.inited) gpsBusInit();
}

// ---- Reine Wegrechnung --------------------------------------------------
// Winkel auf [-PI, +PI] wickeln (wie wrapYaw im Host).
static float gpsWrapAngle(float a) {
    while (a > kGpsPi) a -= kGpsTwoPi;
    while (a < -kGpsPi) a += kGpsTwoPi;
    return a;
}

static float gpsDistM(float px, float py, float gx, float gy) {
    float dx = gx - px;
    float dy = gy - py;
    return sqrtf(dx * dx + dy * dy);
}

// 8-Wege-Himmelsrichtung aus dem Delta: 0=N 1=NO 2=O 3=SO 4=S 5=SW 6=W 7=NW.
// Norden ist +y, Osten ist +x; Winkel ab Nord im Uhrzeigersinn.
static int gpsCompassIdxFromDelta(float dx, float dy) {
    float deg = atan2f(dx, dy) * 180.0f / kGpsPi;
    int idx = (int)floorf(deg / 45.0f + 0.5f);
    idx %= 8;
    if (idx < 0) idx += 8;
    return idx;
}
static const char *gpsDirName(int idx) {
    static const char *kDirs[8] = {"N", "NO", "O", "SO", "S", "SW", "W", "NW"};
    idx %= 8;
    if (idx < 0) idx += 8;
    return kDirs[idx];
}

// Relativer Blickwinkel zum Ziel in [-PI, +PI]: 0 = voraus, negativ =
// rechts vom Blick, positiv = links vom Blick (Blickwinkel = playerYaw,
// Vorwaerts (cos(yaw), sin(yaw)) wie die Bewegung im Host).
static float gpsRelAngle(float px, float py, float yaw, float gx, float gy) {
    float goalA = atan2f(gy - py, gx - px);
    return gpsWrapAngle(goalA - yaw);
}

// Entfernungsformat: unter 1000 m als ganze Meter ("42M"), darueber in
// Zehntel-Kilometern ("1.2KM", gerundet aus Zehntel-Schritten).
static void gpsFormatDist(float dist, char *buf, int cap) {
    if (buf == NULL || cap < 2) return;
    if (dist < 0.0f) dist = 0.0f;
    int metres = (int)(dist + 0.5f);
    if (metres < 1000) {
        snprintf(buf, cap, "%dM", metres);
    } else {
        int tenths = (int)(dist / 100.0f + 0.5f);
        snprintf(buf, cap, "%d.%dKM", tenths / 10, tenths % 10);
    }
}

// HUD-Zeile: "ZIEL: TANKSTELLE 42M S" bzw. "ZIEL: B68 MARKT 680M O".
static void gpsFormatHud(char *buf, int cap, const char *label,
                         float dist, int dirIdx) {
    char dbuf[16];
    if (buf == NULL || cap < 2) return;
    gpsFormatDist(dist, dbuf, (int)sizeof(dbuf));
    snprintf(buf, cap, "ZIEL: %s %s %s",
             (label != NULL && label[0] != 0) ? label : "ZIEL",
             dbuf, gpsDirName(dirIdx));
}

// ---- Freier GPS-Wegpunkt -------------------------------------------------
static void gpsSetCustomTarget(float x, float y, const char *label) {
    gpsBusEnsureInit();
    g_gpsBus.custom.active = 1;
    g_gpsBus.custom.x = x;
    g_gpsBus.custom.y = y;
    g_gpsBus.custom.label[0] = 0;
    if (label != NULL) {
        strncpy(g_gpsBus.custom.label, label, sizeof(g_gpsBus.custom.label) - 1);
        g_gpsBus.custom.label[sizeof(g_gpsBus.custom.label) - 1] = 0;
    }
}
static void gpsClearCustomTarget(void) {
    gpsBusEnsureInit();
    g_gpsBus.custom.active = 0;
    g_gpsBus.custom.label[0] = 0;
}
static int gpsCustomActive(void) {
    gpsBusEnsureInit();
    return g_gpsBus.custom.active;
}
// Rueckgabe 1 (und Wegpunkt geloescht), wenn der Spieler unter 10 m am
// freien Wegpunkt ist; der Host spielt dann den Klick-Ton.
static int gpsCustomReached(float px, float py) {
    gpsBusEnsureInit();
    if (!g_gpsBus.custom.active) return 0;
    if (gpsDistM(px, py, g_gpsBus.custom.x, g_gpsBus.custom.y) < kGpsReachDist) {
        gpsClearCustomTarget();
        return 1;
    }
    return 0;
}
// Aktives Ziel aufloesen: freier Wegpunkt vor dem HUD-/Missionsziel.
// Rueckgabe 1 = freier Wegpunkt, 0 = Rueckfall-Ziel.
static int gpsActiveGoal(float px, float py, float fbX, float fbY,
                         const char *fbLabel, float *gx, float *gy,
                         char *label, int cap) {
    (void)px; (void)py;
    gpsBusEnsureInit();
    if (label != NULL && cap > 0) label[0] = 0;
    if (g_gpsBus.custom.active) {
        *gx = g_gpsBus.custom.x;
        *gy = g_gpsBus.custom.y;
        if (label != NULL && cap > 1) {
            strncpy(label, g_gpsBus.custom.label, cap - 1);
            label[cap - 1] = 0;
        }
        return 1;
    }
    *gx = fbX;
    *gy = fbY;
    if (label != NULL && cap > 1 && fbLabel != NULL) {
        strncpy(label, fbLabel, cap - 1);
        label[cap - 1] = 0;
    }
    return 0;
}

// ---- Pfeil-Geometrie (Bildschirm: x rechts, y nach unten) --------------
// Relativer Winkel 0 zeigt nach oben; Ziel rechts vom Blick (relativ
// negativ) dreht den Pfeil im Uhrzeigersinn nach rechts.
static void gpsArrowDir(float relAngle, float *dx, float *dy) {
    float a = -relAngle;
    *dx = sinf(a);
    *dy = -cosf(a);
}
// Drei Dreiecke in Pfeilrichtung: Spitze vorn, zwei kleinere Ringe
// dahinter gestaffelt. pts: 3 Dreiecke je (x,y) x 3 Punkte = 18 Werte.
static void gpsArrowPoints(float relAngle, float cx, float cy,
                           float len, float halfW, float *pts) {
    float dx, dy;
    float px, py;
    gpsArrowDir(relAngle, &dx, &dy);
    px = -dy;
    py = dx;
    // Dreieck 0: Spitze +0,62 len, Basis -0,30 len
    pts[0] = cx + dx * len * 0.62f;  pts[1] = cy + dy * len * 0.62f;
    pts[2] = cx - dx * len * 0.30f + px * halfW;        pts[3] = cy - dy * len * 0.30f + py * halfW;
    pts[4] = cx - dx * len * 0.30f - px * halfW;        pts[5] = cy - dy * len * 0.30f - py * halfW;
    // Dreieck 1: Spitze +0,08 len, Basis -0,58 len, schmaler
    pts[6] = cx + dx * len * 0.08f;  pts[7] = cy + dy * len * 0.08f;
    pts[8] = cx - dx * len * 0.58f + px * halfW * 0.78f; pts[9] = cy - dy * len * 0.58f + py * halfW * 0.78f;
    pts[10] = cx - dx * len * 0.58f - px * halfW * 0.78f; pts[11] = cy - dy * len * 0.58f - py * halfW * 0.78f;
    // Dreieck 2: Spitze -0,42 len, Basis -0,86 len, am schmalsten
    pts[12] = cx - dx * len * 0.42f; pts[13] = cy - dy * len * 0.42f;
    pts[14] = cx - dx * len * 0.86f + px * halfW * 0.55f; pts[15] = cy - dy * len * 0.86f + py * halfW * 0.55f;
    pts[16] = cx - dx * len * 0.86f - px * halfW * 0.55f; pts[17] = cy - dy * len * 0.86f - py * halfW * 0.55f;
}

// ---- Linienbus-Regeln ----------------------------------------------------
static int gpsBusNearestStop(float px, float py) {
    int best = -1;
    float bestD = kBusNearDist;
    for (int i = 0; i < kBusStopCount; i++) {
        float d = gpsDistM(px, py, kBusStops[i].x, kBusStops[i].y);
        if (d <= bestD) { bestD = d; best = i; }
    }
    return best;
}
// Pruefung in fester Reihenfolge: gleiche Haltestelle, Fahndung, Geld.
static int gpsBusCanTravel(int geld, int wantedStars, int fromIdx, int toIdx) {
    if (fromIdx < 0 || fromIdx >= kBusStopCount ||
        toIdx < 0 || toIdx >= kBusStopCount || fromIdx == toIdx)
        return GPS_BUS_ERR_SAME;
    if (wantedStars >= 2) return GPS_BUS_ERR_WANTED;
    if (geld < kBusFareEUR) return GPS_BUS_ERR_MONEY;
    return GPS_BUS_OK;
}

static int gpsBusFadeActive(void) {
    gpsBusEnsureInit();
    return g_gpsBus.fadePhase;
}
// Schwarz-Anteil 0..1: erste Haelfte einblenden, zweite ausblenden.
static float gpsBusFadeAlpha(void) {
    float half;
    if (!g_gpsBus.fadePhase) return 0.0f;
    half = kBusFadeSec * 0.5f;
    if (g_gpsBus.fadeT < half)
        return half > 0.0f ? g_gpsBus.fadeT / half : 1.0f;
    return half > 0.0f ? 1.0f - (g_gpsBus.fadeT - half) / half : 0.0f;
}
// Fade je Bildfolge weiterschalten. Rueckgabe 1 genau einmal beim
// Wechsel in die Schwarz-Phase (Host teleportiert dann zur Ziel-
// Haltestelle kBusStops[g_gpsBus.destStop], plus 5 Spielminuten).
static int gpsBusFadeStep(float dt) {
    int arrived = 0;
    gpsBusEnsureInit();
    if (!g_gpsBus.fadePhase) return 0;
    if (dt < 0.0f) dt = 0.0f;
    g_gpsBus.fadeT += dt;
    if (!g_gpsBus.fadeSwapped && g_gpsBus.fadeT >= kBusFadeSec * 0.5f) {
        g_gpsBus.fadeSwapped = 1;
        arrived = 1;
    }
    if (g_gpsBus.fadeT >= kBusFadeSec) {
        g_gpsBus.fadePhase = 0;
        g_gpsBus.fadeT = 0.0f;
        g_gpsBus.fadeSwapped = 0;
    }
    return arrived;
}

// Kern je Bildfolge: Naehe, Overlay-Eingaben, Fahrstart. Reine
// Regeln ohne Host-Zugriff; der Host fuehrt Taten aus (Geld, Ton,
// Meldung, Teleport). canUse fasst die Host-Sperren zusammen
// (zu Fuss, draussen, kein Modal/Kanal/Pause/Fade).
static int gpsBusThink(float dt, float px, float py, int geld,
                       int wantedStars, int canUse,
                       int keyUp, int keyDown, int keyCross,
                       int keyCircle, int keySquare) {
    int nearStop;
    int dir;
    int guard;
    (void)dt;
    gpsBusEnsureInit();
    if (g_gpsBus.fadePhase) { // waehrend der Fahrt keine Eingaben
        g_gpsBus.nearStop = -1;
        g_gpsBus.overlayOpen = 0;
        return GPS_BUS_EV_NONE;
    }
    nearStop = -1;
    if (canUse && wantedStars < 2) nearStop = gpsBusNearestStop(px, py);
    g_gpsBus.nearStop = nearStop;
    if (g_gpsBus.overlayOpen) {
        if (!canUse || nearStop < 0 || wantedStars >= 2) {
            g_gpsBus.overlayOpen = 0;
            return GPS_BUS_EV_CLOSE;
        }
        if (keyCircle) {
            g_gpsBus.overlayOpen = 0;
            return GPS_BUS_EV_CLOSE;
        }
        if (keySquare) { // Wegpunkt auf die gewaehlte Haltestelle
            g_gpsBus.overlayOpen = 0;
            gpsSetCustomTarget(kBusStops[g_gpsBus.selStop].x,
                               kBusStops[g_gpsBus.selStop].y,
                               kBusStops[g_gpsBus.selStop].name);
            return GPS_BUS_EV_GPSTARGET;
        }
        if (keyUp || keyDown) { // Auswahl, aktuelle Haltestelle ueberspringen
            dir = keyDown ? 1 : -1;
            guard = 0;
            do {
                g_gpsBus.selStop += dir;
                if (g_gpsBus.selStop < 0) g_gpsBus.selStop += kBusStopCount;
                if (g_gpsBus.selStop >= kBusStopCount) g_gpsBus.selStop -= kBusStopCount;
                guard++;
            } while (g_gpsBus.selStop == nearStop && guard < kBusStopCount);
            return GPS_BUS_EV_NAV;
        }
        if (keyCross) {
            int chk = gpsBusCanTravel(geld, wantedStars, nearStop, g_gpsBus.selStop);
            if (chk == GPS_BUS_ERR_SAME) return GPS_BUS_EV_ERR_SAME;
            if (chk == GPS_BUS_ERR_WANTED) return GPS_BUS_EV_ERR_WANTED;
            if (chk == GPS_BUS_ERR_MONEY) return GPS_BUS_EV_ERR_MONEY;
            g_gpsBus.overlayOpen = 0;
            g_gpsBus.destStop = g_gpsBus.selStop;
            g_gpsBus.fadePhase = 1;
            g_gpsBus.fadeT = 0.0f;
            g_gpsBus.fadeSwapped = 0;
            return GPS_BUS_EV_TRAVEL;
        }
        return GPS_BUS_EV_NONE;
    }
    if (canUse && nearStop >= 0 && keyCross) {
        g_gpsBus.overlayOpen = 1;
        g_gpsBus.selStop = (nearStop + 1) % kBusStopCount;
        return GPS_BUS_EV_OPEN;
    }
    return GPS_BUS_EV_NONE;
}

// ---- Zeichnen (Host-Helfer wie oben) --------------------------------------
// Kompakte Ziel-Pille oben mittig: Richtungspfeil (drei Dreiecke) plus
// Text "ZIEL: NAME ENTFERNUNG RICHTUNG". Nur ab 18 m Ziel-Distanz.
// topY waehlt der Host (unter Meldungs-/Fanfare-Karten); Sichtbarkeit
// (Pause/Modal/Innenraum) entscheidet ebenfalls der Host.
static const float kGpsPillH = 24.0f;
static const float kGpsPillMaxW = 208.0f; // freie Mitte x 216..424
static int gpsDrawHud(qword_t **q, float px, float py, float yaw,
                      float gx, float gy, const char *label,
                      float topY, float phase) {
    float dist = gpsDistM(px, py, gx, gy);
    char buf[48];
    float rel, pts[18], pulse, len, halfW, tw, pillW, x;
    int i;
    if (dist <= kGpsArrowMinDist) return 0;
    gpsFormatHud(buf, (int)sizeof(buf), label, dist,
                 gpsCompassIdxFromDelta(gx - px, gy - py));
    tw = uiTextWidth(buf, 0.9f);
    pillW = tw + 62.0f;
    if (pillW > kGpsPillMaxW) pillW = kGpsPillMaxW;
    if (pillW < 150.0f) pillW = 150.0f;
    x = 320.0f - pillW * 0.5f;
    emitGlassPanel(q, x, topY, pillW, kGpsPillH, 255, 200, 60);
    pulse = 0.5f + 0.5f * sinf(phase * 9.424778f);
    len = 15.0f * (1.0f + pulse * 0.10f);
    halfW = 6.0f + pulse * 1.5f;
    rel = gpsRelAngle(px, py, yaw, gx, gy);
    gpsArrowPoints(rel, x + 23.0f, topY + kGpsPillH * 0.5f, len, halfW, pts);
    for (i = 0; i < 3; i++) {
        // Dunkler Saum ein leicht groesseres Dreieck dahinter.
        float cx2 = x + 23.0f, cy2 = topY + kGpsPillH * 0.5f;
        float spx = pts[i * 6 + 0], spy = pts[i * 6 + 1];
        emitPacketTri(q, cx2 + (spx - cx2) * 1.22f, cy2 + (spy - cy2) * 1.22f,
                      cx2 + (pts[i * 6 + 2] - cx2) * 1.22f, cy2 + (pts[i * 6 + 3] - cy2) * 1.22f,
                      cx2 + (pts[i * 6 + 4] - cx2) * 1.22f, cy2 + (pts[i * 6 + 5] - cy2) * 1.22f,
                      20, 22, 30);
        emitPacketTri(q, pts[i * 6 + 0], pts[i * 6 + 1],
                      pts[i * 6 + 2], pts[i * 6 + 3],
                      pts[i * 6 + 4], pts[i * 6 + 5], 255, 200, 60);
    }
    drawUiTextFit(q, x + 44.0f, topY + 5.0f, buf, 255, 230, 160,
                  pillW - 52.0f, 0.9f);
    return 1;
}

// Zielwahl-Overlay der Haltestelle (nicht-blockierend, Welt laeuft
// weiter). Zeigt alle Ziele mit Entfernung; aktuelle Haltestelle
// steht auf "HIER" und ist nicht waehlbar (Nav ueberspringt sie).
static const float kBusPanelX = 170.0f;
static const float kBusPanelY = 132.0f;
static const float kBusPanelW = 300.0f;
static const float kBusPanelH = 172.0f;
static int gpsDrawBusOverlay(qword_t **q, float px, float py) {
    char buf[48];
    float tw;
    int i;
    gpsBusEnsureInit();
    if (!g_gpsBus.overlayOpen) return 0;
    emitGlassPanel(q, kBusPanelX, kBusPanelY, kBusPanelW, kBusPanelH,
                   255, 210, 90);
    emitScreenQuadA(q, kBusPanelX + 4.0f, kBusPanelY + 4.0f,
                    kBusPanelW - 8.0f, kBusPanelH - 8.0f, 10, 13, 22, 235);
    snprintf(buf, sizeof(buf), "BUS-HALTESTELLE (%d EUR)", kBusFareEUR);
    tw = uiTextWidth(buf, 1.1f);
    drawUiText(q, 320.0f - tw * 0.5f, kBusPanelY + 9.0f, buf, 255, 210, 90, 1.1f);
    if (g_gpsBus.nearStop >= 0) {
        snprintf(buf, sizeof(buf), "AB: %s", kBusStops[g_gpsBus.nearStop].name);
        tw = uiTextWidth(buf, 0.9f);
        drawUiText(q, 320.0f - tw * 0.5f, kBusPanelY + 30.0f, buf, 200, 220, 255, 0.9f);
    }
    for (i = 0; i < kBusStopCount; i++) {
        float ry = kBusPanelY + 54.0f + (float)i * 21.0f;
        float d = gpsDistM(px, py, kBusStops[i].x, kBusStops[i].y);
        int isHere = (i == g_gpsBus.nearStop);
        int isSel = (i == g_gpsBus.selStop && !isHere);
        char dbuf[16];
        gpsFormatDist(d, dbuf, (int)sizeof(dbuf));
        if (isHere)
            snprintf(buf, sizeof(buf), "  %s  (HIER)", kBusStops[i].name);
        else if (isSel)
            snprintf(buf, sizeof(buf), "> %s  %s", kBusStops[i].name, dbuf);
        else
            snprintf(buf, sizeof(buf), "  %s  %s", kBusStops[i].name, dbuf);
        if (isSel)
            emitScreenQuad(q, kBusPanelX + 10.0f, ry - 3.0f, kBusPanelW - 20.0f,
                           18.0f, 52, 44, 20);
        drawUiText(q, kBusPanelX + 18.0f, ry, buf,
                   isHere ? 130 : (isSel ? 255 : 210),
                   isHere ? 140 : (isSel ? 215 : 215),
                   isHere ? 150 : (isSel ? 110 : 190), 0.95f);
    }
    drawUiText(q, kBusPanelX + 18.0f, kBusPanelY + 144.0f,
               "HOCH/RUNTER=ZIEL KREUZ=FAHREN", 245, 240, 220, 0.85f);
    drawUiText(q, kBusPanelX + 18.0f, kBusPanelY + 158.0f,
               "VIERECK=GPS-ZIEL KREIS=ABBRECHEN", 170, 200, 230, 0.85f);
    return 1;
}

// Schwarz-Fade der Busfahrt ueber das ganze Bild (nach allen HUD-
// Elementen gezeichnet, damit die Fahrt sauber abdeckt).
static int gpsDrawBusFade(qword_t **q) {
    float a = gpsBusFadeAlpha();
    int alpha;
    if (a <= 0.0f) return 0;
    alpha = (int)(a * 255.0f + 0.5f);
    if (alpha > 255) alpha = 255;
    emitScreenQuadA(q, 0.0f, 0.0f, 640.0f, 448.0f, 4, 4, 8, alpha);
    return 1;
}

#endif // GTA_GPS_BUS_TRAVEL_H

