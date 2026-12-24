// gta_dorf_alltag.h - Dorfleben an vorhandenen Zielen (PS2, C++98).
//
// Ergaenzt die fuenf Strassen-Walker in main_ps2.cpp (ANNA..EMIL,
// reine Hin-und-her-Spaziergaenger an y=-29.15/-34.95 ohne Ziel und
// ohne Pause) um sechs Dorfleute mit festen, geprueften Wegen zu
// bestehenden Tueren und Plaetzen der Hand-Karte (village_data.h):
// Bank, Baumarkt, Nahversorger, Tankstelle, Schule, Kirche,
// Bahnhof, Dorfplatz und die Wohnhaus-Gartentore beider
// Hauptstrassen-Seiten. Jeder Gang endet mit einer Pause am Ziel;
// die Zielwahl folgt der Spielstunde (dayClock), nachts geht es
// ueberwiegend nach Hause. Reine Logik ohne Renderer: der Adapter
// in main_ps2.cpp setzt nur Figuren (makeFigure/poseFigure).
//
// Wege (jeder Punkt gegen kVillageBuildings + Hecken aus
// buildVillage geprueft, s. _test/test_396_alltag.py):
// - Laengsverkehr nur auf den Gehwegen (Nord y=-29.15, Sued
//   y=-34.95, je +/-0.28 versetzt), nie auf der Fahrbahn.
// - Tuergaerten der Suedhaeuser: kurze Stiche von der Suedspur
//   durch die Heckenluecke (Mitte = Haustuer-x) zum Gartentor
//   (0.45 m vor der Heckenlinie). Nordhaeuser analog.
// - Nord: Torweg-Achse x=Versatz zum Dorfplatz (-2.4,-21.5,
//   oestlich des Brunnens, vor der Torweg-Hecke).
// - Kirchenweg x=40.0 ist der in buildVillage als frei
//   gehaltene Korridor (gardenGap 38.8..41.2). Der Bahnhof
//   wird ueber den Kirchenweg, die Linie y=-43.5 und den
//   freien Streifen zwischen Kirche (Ostseite x=44.5) und
//   haus37 (Westseite x=48, Mitte x=46.25) erreicht; die
//   gardenGap 48.8..51.2 trifft dort auf haus37-Grundriss
//   und ist fuer den Suedlauf nicht gangbar (Hosttest B).
// Keine Strassenquerung, keine Wegsuche zur Laufzeit: die
// Polyline wird beim Gangbeginn einmal gebaut (max. 7 Punkte),
// je Bildfolge zaehlt nur der laufende Abschnitt (O(1) je
// Walker). Kein Heap, kein STL, keine Allokation.
//
// Kosten: 6 Walker, Zustand < 1 KB. Die Zielwahl laeuft nur bei
// Ankunft (alle paar Sekunden je Walker), nicht je Bildfolge.
#ifndef GTA_DORF_ALLTAG_H
#define GTA_DORF_ALLTAG_H

#include <math.h>

#define DA_PI 3.14159265f
#define DA_MAX_WALKERS 6
#define DA_MAX_PTS 7

#define DA_SIDE_NORD 0
#define DA_SIDE_SUED 1

// Phasen je Walker.
#define DA_PH_WALK_OUT 0
#define DA_PH_PAUSE_DEST 1
#define DA_PH_WALK_BACK 2
#define DA_PH_PAUSE_STREET 3

// Tagesbaender nach dayClock (0..24).
#define DA_BAND_MORGEN 0   // 06:00-10:30
#define DA_BAND_TAG 1      // 10:30-16:30
#define DA_BAND_ABEND 2    // 16:30-20:30
#define DA_BAND_NACHT 3    // sonst

// Ziele (Standpunkte an bestehenden Tueren/Plaetzen).
#define DA_DEST_BANK 0
#define DA_DEST_BAUMARKT 1
#define DA_DEST_MARKT 2
#define DA_DEST_TANK 3
#define DA_DEST_SCHULE 4
#define DA_DEST_KIRCHE 5
#define DA_DEST_BAHNHOF 6
#define DA_DEST_PLATZ 7
#define DA_DEST_S_HAUS1 8
#define DA_DEST_S_HAUS4 9
#define DA_DEST_S_HAUS6 10
#define DA_DEST_S_HAUS17 11
#define DA_DEST_S_HAUS18 12
#define DA_DEST_S_HAUS19 13
#define DA_DEST_S_HAUS12 14
#define DA_DEST_S_HAUS13 15
#define DA_DEST_N_HAUS20 16
#define DA_DEST_N_HAUS21 17
#define DA_DEST_N_HAUS22 18
#define DA_DEST_N_HAUS5 19
#define DA_DEST_N_HAUS16 20
#define DA_DEST_N_HAUS14 21
#define DA_DEST_N_HAUS15 22
#define DA_DEST_COUNT 23

// Wegarten je Ziel.
#define DA_KIND_S_STUB 0   // Suedspur -> Gartentor/Tuer (x fest)
#define DA_KIND_N_STUB 1   // Nordspur -> Gartentor/Tuer (x fest)
#define DA_KIND_PLATZ 2    // Torweg-Achse + Dorfplatz
#define DA_KIND_KIRCHE 3   // Kirchenweg x=40
#define DA_KIND_BAHNHOF 4  // Kirchenweg + y=-43.5 + Bahnhofsweg x=50

typedef struct DaWalker {
    float x, y;          // aktuelle Position (m, Weltmassstab)
    float yaw;           // Blick-/Gehrichtung (0 = +x/Ost)
    float walkPhase;     // Schrittphase fuer poseFigure-Schwung
    float speed;         // m/s
    float laneY;         // Gehspur-y des Walkers (konstant)
    int side;            // DA_SIDE_NORD / DA_SIDE_SUED
    int homeDest;        // DA_DEST_* des Zuhauses (Nachts-Ziel)
    int phase;           // DA_PH_*
    int dest;            // aktuelles/letztes Ziel
    int tripCount;       // abgeschlossene Gaenge (Rotation/Plan)
    float pauseT;        // Restpause in Phase PAUSE_* (s, Echtzeit)
    int nPts;            // Punkte der aktuellen Polyline
    int segIdx;          // laufender Abschnitt [segIdx, segIdx+1]
    float segFrac;       // Fortschritt im Abschnitt 0..1
    float pts[DA_MAX_PTS][2];
    float segLen[DA_MAX_PTS - 1];
    float segYaw[DA_MAX_PTS - 1];
} DaWalker;

typedef struct DaState {
    DaWalker w[DA_MAX_WALKERS];
    int inited;
} DaState;

// Ziel-Tabelle: Standpunkt, Wegart, Grundpause (s), Pausenblick.
static const float kDaDestX[DA_DEST_COUNT] = {
    -19.0f, -5.5f, 8.0f, 20.0f, -16.5f, // 596 127.63f, 326.0f, -2.4f, // 522d2+522d3+522d4: SCHULE HES-10, KIRCHE HES-01, BAHNHOF Westtuer HES-03
    -30.0f, 18.5f, 28.0f, -39.0f, -48.0f, 35.5f, 47.0f, 56.0f,
    -12.0f, 8.0f, 32.0f, -24.0f, -36.0f, 44.0f, 52.0f
};
static const float kDaDestY[DA_DEST_COUNT] = {
    -8.6f, -1.0f, 6.0f, 21.2f, // 596 -283.0f, -215.10f, -409.0f, -21.50f, // 522d2+522d3+522d4: s. DestX
    -35.30f, -35.30f, -35.30f, -35.30f, -35.30f, -35.30f, -35.30f, -35.30f,
    -28.70f, -28.70f, -28.70f, -28.70f, -28.70f, -28.70f, -28.70f
};
static const int kDaDestKind[DA_DEST_COUNT] = {
    DA_KIND_S_STUB, DA_KIND_S_STUB, DA_KIND_S_STUB, DA_KIND_N_STUB,
    DA_KIND_N_STUB, DA_KIND_KIRCHE, DA_KIND_BAHNHOF, DA_KIND_PLATZ,
    DA_KIND_S_STUB, DA_KIND_S_STUB, DA_KIND_S_STUB, DA_KIND_S_STUB,
    DA_KIND_S_STUB, DA_KIND_S_STUB, DA_KIND_S_STUB, DA_KIND_S_STUB,
    DA_KIND_N_STUB, DA_KIND_N_STUB, DA_KIND_N_STUB, DA_KIND_N_STUB,
    DA_KIND_N_STUB, DA_KIND_N_STUB, DA_KIND_N_STUB
};
static const float kDaDestPause[DA_DEST_COUNT] = {
    9.0f, 10.0f, 9.0f, 6.0f, 10.0f, 12.0f, 8.0f, 7.0f,
    8.0f, 8.0f, 8.0f, 8.0f, 8.0f, 8.0f, 8.0f, 8.0f,
    8.0f, 8.0f, 8.0f, 8.0f, 8.0f, 8.0f, 8.0f
};
// Pausenblick: Sued-Ziele schauen zur Tuer (Sued), Nord-Ziele zur
// Tuer (Nord), Platz schaut zum Brunnen (West).
static const float kDaDestYaw[DA_DEST_COUNT] = {
    -1.57079633f, -1.57079633f, -1.57079633f, 1.57079633f,
    1.57079633f, -1.946275f, -1.57079633f, DA_PI, // 522d2: KIRCHE Blick SW (HES-01)
    -1.57079633f, -1.57079633f, -1.57079633f, -1.57079633f,
    -1.57079633f, -1.57079633f, -1.57079633f, -1.57079633f,
    1.57079633f, 1.57079633f, 1.57079633f, 1.57079633f,
    1.57079633f, 1.57079633f, 1.57079633f
};

// ---- Zielwahl je Tagesband und Seite (deterministische Rotation) ----
// Nachts: jeder dritte Gang nach Hause, sonst kurze Runde zu den
// Nacht-Zielen der Seite. Tags ueber alle vier Gaenge einmal heim.
static const int kDaMorningN[3] = {DA_DEST_SCHULE, DA_DEST_PLATZ, DA_DEST_TANK};
static const int kDaDayN[4] = {DA_DEST_TANK, DA_DEST_PLATZ, DA_DEST_N_HAUS5, DA_DEST_N_HAUS16};
static const int kDaEveN[3] = {DA_DEST_PLATZ, DA_DEST_N_HAUS14, DA_DEST_N_HAUS15};
static const int kDaNightN[2] = {DA_DEST_PLATZ, DA_DEST_TANK};
static const int kDaMorningS[3] = {DA_DEST_MARKT, DA_DEST_BANK, DA_DEST_BAHNHOF};
static const int kDaDayS[4] = {DA_DEST_BAUMARKT, DA_DEST_MARKT, DA_DEST_BANK, DA_DEST_BAHNHOF}; // 522d2: KIRCHE->BAHNHOF (Kirche HES-01 bis D8 nicht zu Fuss erreichbar)
static const int kDaEveS[4] = {DA_DEST_BAHNHOF, DA_DEST_MARKT, DA_DEST_S_HAUS19, DA_DEST_S_HAUS13}; // 522d2: KIRCHE->BAHNHOF (s. Tag)
static const int kDaNightS[2] = {DA_DEST_PLATZ, DA_DEST_MARKT}; // 522d2: KIRCHE->DORFPLATZ (s. Tag)

static int daBandOfHour(float hour) {
    float h = hour;
    while (h < 0.0f) h += 24.0f;
    while (h >= 24.0f) h -= 24.0f;
    if (h >= 6.0f && h < 10.5f) return DA_BAND_MORGEN;
    if (h >= 10.5f && h < 16.5f) return DA_BAND_TAG;
    if (h >= 16.5f && h < 20.5f) return DA_BAND_ABEND;
    return DA_BAND_NACHT;
}

static int daPickDest(const DaWalker *w, int band) {
    int trip = w->tripCount;
    if (band == DA_BAND_NACHT) {
        if (trip % 3 == 0) return w->homeDest;
        if (w->side == DA_SIDE_NORD)
            return kDaNightN[(trip + w->homeDest) % 2];
        return kDaNightS[(trip + w->homeDest) % 2];
    }
    if (trip % 4 == 3) return w->homeDest;
    if (w->side == DA_SIDE_NORD) {
        if (band == DA_BAND_MORGEN) return kDaMorningN[(trip + w->homeDest) % 3];
        if (band == DA_BAND_TAG) return kDaDayN[(trip + w->homeDest) % 4];
        return kDaEveN[(trip + w->homeDest) % 3];
    }
    if (band == DA_BAND_MORGEN) return kDaMorningS[(trip + w->homeDest) % 3];
    if (band == DA_BAND_TAG) return kDaDayS[(trip + w->homeDest) % 4];
    return kDaEveS[(trip + w->homeDest) % 4];
}

// Pause am Ziel (Echtzeit-s): Grundwert + deterministischer
// Streuwert je Walker/Gang; nachts zu Hause deutlich laenger.
static float daPauseFor(const DaWalker *w, int dest, int band) {
    float p = kDaDestPause[dest];
    int jitter = (int)((w->tripCount * 5 + dest * 3 + w->homeDest) % 5) - 2;
    p += (float)jitter;
    if (band == DA_BAND_NACHT && dest == w->homeDest) p = p * 2.5f;
    if (p < 3.0f) p = 3.0f;
    return p;
}

// ---- Polyline je Ziel (auf dem Gehweg des Walkers beginnend) ----
// Schreibt die Punkte (inkl. Start auf der eigenen Spur) nach
// outPts und gibt die Anzahl zurueck (1..DA_MAX_PTS). Gleiche
// Folgepunkte werden verworfen (Null-Abschnitte).
static int daRoutePoints(int side, float startX, float laneOff, int dest,
                         float outPts[DA_MAX_PTS][2]) {
    float laneY = (side == DA_SIDE_NORD) ? (-29.15f + laneOff)
                                         : (-34.95f + laneOff);
    float sx = kDaDestX[dest], sy = kDaDestY[dest];
    float tmp[DA_MAX_PTS][2];
    int n = 0;
    tmp[n][0] = startX; tmp[n][1] = laneY; n++;
    if (dest == DA_DEST_SCHULE) {
        // 522d3/D8: Schulweg ueber Kirchenweg (x=40), Hauptstrassen-
        // Abzweig (11.8,-156) und Rudolf-Harbig-Str. (522e1 SOLL-147)
        // zum Gehweg-Abzweig (-59,-280) und zur HES-10-Tuer statt der
        // Stub-Geraden durch die Grundstuecke (Asphalt: Spur 503/522e1).
        tmp[n][0] = 40.0f; tmp[n][1] = laneY; n++;
        tmp[n][0] = 11.83f; tmp[n][1] = -156.14f; n++;
        tmp[n][0] = -37.31f; tmp[n][1] = -223.0f; n++;
        tmp[n][0] = -59.26f; tmp[n][1] = -280.23f; n++;
        tmp[n][0] = -30.0f; tmp[n][1] = -284.0f; n++;
        tmp[n][0] = sx; tmp[n][1] = sy; n++;
    } else if (kDaDestKind[dest] == DA_KIND_S_STUB || kDaDestKind[dest] == DA_KIND_N_STUB) {
        tmp[n][0] = sx; tmp[n][1] = laneY; n++;
        tmp[n][0] = sx; tmp[n][1] = sy; n++;
    } else if (kDaDestKind[dest] == DA_KIND_PLATZ) {
        tmp[n][0] = laneOff; tmp[n][1] = laneY; n++;
        tmp[n][0] = laneOff; tmp[n][1] = sy; n++;
        tmp[n][0] = sx; tmp[n][1] = sy; n++;
    } else if (kDaDestKind[dest] == DA_KIND_KIRCHE) {
        tmp[n][0] = sx; tmp[n][1] = laneY; n++; // 522d2: datengetrieben (Ziel HES-01); bis D8 nicht in Rotation
        tmp[n][0] = sx; tmp[n][1] = sy; n++;
    } else { // BAHNHOF: 522d4: Kernspur -> Kirchenweg x=40 ->
        // Hauptstrasse (STR-02: 131,4/-275,3, 243,6/-322,6) ->
        // Bahnhofszugang West -> Soll-Tuer HES-03 statt Stub x=46.25
        tmp[n][0] = 40.0f; tmp[n][1] = laneY; n++;
        tmp[n][0] = 131.4f; tmp[n][1] = -275.3f; n++;
        tmp[n][0] = 243.6f; tmp[n][1] = -322.6f; n++;
        tmp[n][0] = 292.0f; tmp[n][1] = -368.0f; n++;
        tmp[n][0] = 318.0f; tmp[n][1] = -402.0f; n++;
        tmp[n][0] = sx; tmp[n][1] = sy; n++;
    }
    int m = 0;
    for (int i = 0; i < n; i++) {
        if (m > 0) {
            float dx = tmp[i][0] - outPts[m - 1][0];
            float dy = tmp[i][1] - outPts[m - 1][1];
            if (dx * dx + dy * dy < 0.0001f) continue;
        }
        outPts[m][0] = tmp[i][0]; outPts[m][1] = tmp[i][1]; m++;
    }
    return m;
}

// Leg vorbereiten: Punkte kopieren (vorwaerts oder rueckwaerts),
// Abschnittslaengen und -winkel einmalig rechnen.
static void daBuildLeg(DaWalker *w, int dest, int reverse) {
    float pts[DA_MAX_PTS][2];
    int n = daRoutePoints(w->side, w->pts[0][0], w->laneY -
                          ((w->side == DA_SIDE_NORD) ? -29.15f : -34.95f),
                          dest, pts);
    // Startpunkt der Rueckroute ist das Ziel selbst: die
    // Vorwaerts-Punkte stehen schon im Walker (Startspur-x in
    // pts[0] bei Gangbeginn); fuer den Rueckweg einfach spiegeln.
    if (reverse) {
        for (int i = 0; i < n; i++) {
            w->pts[i][0] = pts[n - 1 - i][0];
            w->pts[i][1] = pts[n - 1 - i][1];
        }
    } else {
        for (int i = 0; i < n; i++) {
            w->pts[i][0] = pts[i][0];
            w->pts[i][1] = pts[i][1];
        }
    }
    w->nPts = n;
    w->segIdx = 0;
    w->segFrac = 0.0f;
    for (int i = 0; i + 1 < n; i++) {
        float dx = w->pts[i + 1][0] - w->pts[i][0];
        float dy = w->pts[i + 1][1] - w->pts[i][1];
        float len = sqrtf(dx * dx + dy * dy);
        w->segLen[i] = len;
        w->segYaw[i] = (len > 0.0001f) ? atan2f(dy, dx) : w->yaw;
    }
    if (n > 1) w->yaw = w->segYaw[0];
}

// ---- Aufbau: 3 Nord- und 3 Sued-Walker, gestaffelte Startpunkte ----
static const struct { int side; float startX, laneOff, speed; int homeDest; } kDaWalkerDef[DA_MAX_WALKERS] = {
    {DA_SIDE_NORD, -30.0f, -0.28f, 1.05f, DA_DEST_N_HAUS20},
    {DA_SIDE_NORD,   5.0f,  0.28f, 0.92f, DA_DEST_N_HAUS21},
    {DA_SIDE_NORD,  28.0f, -0.10f, 1.18f, DA_DEST_N_HAUS22},
    {DA_SIDE_SUED, -22.0f,  0.22f, 1.12f, DA_DEST_S_HAUS17},
    {DA_SIDE_SUED,  12.0f, -0.22f, 0.98f, DA_DEST_S_HAUS4},
    {DA_SIDE_SUED,  34.0f,  0.10f, 1.22f, DA_DEST_S_HAUS12}
};

static void daInit(DaState *st, float dayHour) {
    int band = daBandOfHour(dayHour);
    for (int i = 0; i < DA_MAX_WALKERS; i++) {
        DaWalker *w = &st->w[i];
        w->side = kDaWalkerDef[i].side;
        w->speed = kDaWalkerDef[i].speed;
        w->homeDest = kDaWalkerDef[i].homeDest;
        w->laneY = (w->side == DA_SIDE_NORD)
                       ? (-29.15f + kDaWalkerDef[i].laneOff)
                       : (-34.95f + kDaWalkerDef[i].laneOff);
        w->x = kDaWalkerDef[i].startX;
        w->y = w->laneY;
        w->yaw = 0.0f;
        w->walkPhase = (float)i * 1.37f;
        w->phase = DA_PH_WALK_OUT;
        w->tripCount = i; // versetzte Rotation von Anfang an
        w->pauseT = 0.0f;
        w->dest = daPickDest(w, band);
        w->pts[0][0] = w->x; w->pts[0][1] = w->y;
        daBuildLeg(w, w->dest, 0);
    }
    st->inited = 1;
}

// ---- Schritt je Bildfolge: nur laufender Abschnitt, O(1) ----
// dt in Echtzeit-Sekunden. dayHour nur fuer die Zielwahl bei
// Ankunft gelesen. Keine Suche, keine Schleife ueber die Welt.
static void daStep(DaState *st, float dt, float dayHour) {
    if (!st->inited || dt <= 0.0f) return;
    int band = daBandOfHour(dayHour);
    for (int i = 0; i < DA_MAX_WALKERS; i++) {
        DaWalker *w = &st->w[i];
        if (w->phase == DA_PH_PAUSE_DEST || w->phase == DA_PH_PAUSE_STREET) {
            w->pauseT -= dt;
            if (w->pauseT > 0.0f) continue;
            if (w->phase == DA_PH_PAUSE_DEST) {
                daBuildLeg(w, w->dest, 1);
                w->phase = DA_PH_WALK_BACK;
            } else {
                w->dest = daPickDest(w, band);
                w->pts[0][0] = w->x; w->pts[0][1] = w->y;
                daBuildLeg(w, w->dest, 0);
                w->phase = DA_PH_WALK_OUT;
            }
            continue;
        }
        // Laufen: Bruchteil des laufenden Abschnitts fortschreiben.
        if (w->segIdx + 1 >= w->nPts) { // defensiv: sofort ankommen
            w->segIdx = w->nPts - 1;
            w->phase = (w->phase == DA_PH_WALK_OUT) ? DA_PH_PAUSE_DEST
                                                    : DA_PH_PAUSE_STREET;
            continue;
        }
        float len = w->segLen[w->segIdx];
        w->yaw = w->segYaw[w->segIdx];
        w->walkPhase += dt * w->speed * 3.4f;
        if (len > 0.0001f) w->segFrac += (w->speed * dt) / len;
        if (w->segFrac >= 1.0f) {
            w->x = w->pts[w->segIdx + 1][0];
            w->y = w->pts[w->segIdx + 1][1];
            w->segIdx++;
            w->segFrac = 0.0f;
            if (w->segIdx + 1 >= w->nPts) {
                if (w->phase == DA_PH_WALK_OUT) {
                    w->yaw = kDaDestYaw[w->dest];
                    w->pauseT = daPauseFor(w, w->dest, band);
                    w->phase = DA_PH_PAUSE_DEST;
                } else {
                    w->tripCount++;
                    w->pauseT = 2.0f; // kurze Sammelpause auf dem Weg
                    w->phase = DA_PH_PAUSE_STREET;
                }
            }
        } else {
            float x0 = w->pts[w->segIdx][0], y0 = w->pts[w->segIdx][1];
            float x1 = w->pts[w->segIdx + 1][0], y1 = w->pts[w->segIdx + 1][1];
            w->x = x0 + (x1 - x0) * w->segFrac;
            w->y = y0 + (y1 - y0) * w->segFrac;
        }
    }
}

#endif // GTA_DORF_ALLTAG_H


