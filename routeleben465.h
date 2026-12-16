// routeleben465.h - Zivil-Spaziergaengerin am Suedring-Aussenweg (PS2, C++98).
//
// FRIDA geht auf dem westlichen Grasstreifen des 387-Suedwest-Anschlusses
// (Segmente 1121/1122, Klasse 2, 5,5 m breit) hin und her: 3,40 m
// westlich der Fahrbahn-Mittellinie, also 0,65 m neben dem Asphalt
// (Halbbreite 2,75 m) und nie auf der Fahrspur. Der Bulli-Kreis
// (r=1,15 m, s. 387-ring) liegt nur mit Mittellinien-Versatz <= 1,60 m
// voll auf dem Asphalt; sein Abstand zu FRIDA ist dann >= 1,79 m,
// mehr als 1,15 m + 0,35 m Armreichweite. Keine Kollisionsbox.
//
// Route P0 -> P1 -> P2 -> P1 -> P0 (53,7 m). Die Punkte sind die
// 3,40-m-Versatzpunkte der echten Kettengelenke (-150.92,-156.15),
// (-143.78,-126.14), (-137.89,-104.26) aus village_data.h (387-ring).
// Alltagspausen: kurz an P1 (Verschnaufen, Blick zur Strasse), laenger
// am fernen P2 und am Heim-P0, Dauer je Gang deterministisch gestaffelt.
//
// Reine Logik ohne Renderer (wie gta_dorf_alltag.h). Der Adapter in
// main_ps2.cpp setzt nur die CPU-Figur (makeFigureCpuOnly+addCharMesh,
// 0 neue RW-Objekte) und ruft rlStep nur im Cull-Radius auf.
// Kein Heap, kein STL, O(1) je Bildfolge.
#ifndef ROUTELEBEN465_H
#define ROUTELEBEN465_H

#include <math.h>

#define RL_PI 3.14159265f
#define RL_NPTS 3
#define RL_CULL_DIST 70.0f
#define RL_SPEED 1.22f

// Phasen: Hinweg, Mittelpause, Fernpause, Rueckweg, Heimpause.
#define RL_PH_OUT0 0        // P0 -> P1
#define RL_PH_PAUSE_MID 1   // an P1 (hin und zurueck)
#define RL_PH_OUT1 2        // P1 -> P2
#define RL_PH_PAUSE_END 3   // an P2
#define RL_PH_BACK1 4       // P2 -> P1
#define RL_PH_BACK0 5       // P1 -> P0
#define RL_PH_PAUSE_HOME 6  // an P0

typedef struct RlState {
    float x, y;          // aktuelle Position (m, Weltmassstab)
    float yaw;           // Blick-/Gehrichtung (0 = +x/Ost)
    float walkPhase;     // Schrittphase fuer poseFigure-Schwung
    float speed;         // m/s
    int phase;           // RL_PH_*
    float pauseT;        // Restpause in PAUSE_*-Phasen (s, Echtzeit)
    int fromIdx, toIdx;  // laufender Abschnitt der festen Route
    int dir;             // +1 hinwaerts, -1 rueckwaerts
    float segFrac;       // Fortschritt im Abschnitt 0..1
    float segLen;        // Abschnittslaenge (m)
    float segYaw;        // Gehrichtung im Abschnitt
    int tripCount;       // abgeschlossene Rundgaenge (Pausen-Staffel)
    int inited;
} RlState;

// Wegpunkte: 3,40 m links (West) der Fahrtrichtung des 387-Anschlusses.
static const float kRlPts[RL_NPTS][2] = {
    {-154.239f, -155.413f},
    {-147.078f, -125.312f},
    {-141.156f, -103.314f}
};
// Pausenblick: zur Strassenmitte (naechster Kettengelenk-Punkt).
static const float kRlLookYaw[RL_NPTS] = {-0.21844f, -0.24602f, -0.28198f};

// Alltagspausen (s): Mitte kurz, Fern/Heim laenger, je Gang versetzt.
static float rlPauseFor(int phase, int trip) {
    if (phase == RL_PH_PAUSE_MID) return 6.0f + (float)((trip + phase) % 3); // 6..8
    int jitter = (int)((trip * 3 + phase * 2) % 5) - 2;                        // -2..+2
    if (phase == RL_PH_PAUSE_END) return 12.0f + (float)jitter;                // 10..14
    return 9.0f + (float)jitter;                                               // HOME 7..11
}

// Abschnitt vorbereiten: Laenge und Winkel einmalig rechnen.
static void rlBeginLeg(RlState *st, int fromIdx, int toIdx) {
    float dx = kRlPts[toIdx][0] - kRlPts[fromIdx][0];
    float dy = kRlPts[toIdx][1] - kRlPts[fromIdx][1];
    st->fromIdx = fromIdx;
    st->toIdx = toIdx;
    st->dir = (toIdx > fromIdx) ? 1 : -1;
    st->segFrac = 0.0f;
    st->segLen = sqrtf(dx * dx + dy * dy);
    st->segYaw = (st->segLen > 0.0001f) ? atan2f(dy, dx) : st->yaw;
    st->yaw = st->segYaw;
}

static void rlBeginPause(RlState *st, int phase, int ptIdx) {
    st->phase = phase;
    st->yaw = kRlLookYaw[ptIdx];
    st->pauseT = rlPauseFor(phase, st->tripCount);
}

static void rlInit(RlState *st) {
    st->x = kRlPts[0][0];
    st->y = kRlPts[0][1];
    st->yaw = 0.0f;
    st->walkPhase = 0.7f;
    st->speed = RL_SPEED;
    st->phase = RL_PH_OUT0;
    st->pauseT = 0.0f;
    st->tripCount = 0;
    st->inited = 1;
    rlBeginLeg(st, 0, 1);
}

// Schritt je Bildfolge: nur laufender Abschnitt, O(1). dt in Echtzeit-s.
static void rlStep(RlState *st, float dt) {
    if (!st->inited || dt <= 0.0f) return;
    if (st->phase == RL_PH_PAUSE_MID || st->phase == RL_PH_PAUSE_END ||
        st->phase == RL_PH_PAUSE_HOME) {
        st->pauseT -= dt;
        if (st->pauseT > 0.0f) return;
        if (st->phase == RL_PH_PAUSE_MID) {
            if (st->dir > 0) {
                st->phase = RL_PH_OUT1;
                rlBeginLeg(st, 1, 2);
            } else {
                st->phase = RL_PH_BACK0;
                rlBeginLeg(st, 1, 0);
            }
        } else if (st->phase == RL_PH_PAUSE_END) {
            st->phase = RL_PH_BACK1;
            rlBeginLeg(st, 2, 1);
        } else { // Heimpause vorbei: neuer Rundgang
            st->tripCount++;
            st->phase = RL_PH_OUT0;
            rlBeginLeg(st, 0, 1);
        }
        return;
    }
    st->yaw = st->segYaw;
    st->walkPhase += dt * st->speed * 3.4f;
    if (st->segLen > 0.0001f) st->segFrac += (st->speed * dt) / st->segLen;
    if (st->segFrac >= 1.0f) {
        st->x = kRlPts[st->toIdx][0];
        st->y = kRlPts[st->toIdx][1];
        if (st->phase == RL_PH_OUT0) rlBeginPause(st, RL_PH_PAUSE_MID, 1);
        else if (st->phase == RL_PH_OUT1) rlBeginPause(st, RL_PH_PAUSE_END, 2);
        else if (st->phase == RL_PH_BACK1) rlBeginPause(st, RL_PH_PAUSE_MID, 1);
        else rlBeginPause(st, RL_PH_PAUSE_HOME, 0);
        return;
    }
    float x0 = kRlPts[st->fromIdx][0], y0 = kRlPts[st->fromIdx][1];
    float x1 = kRlPts[st->toIdx][0], y1 = kRlPts[st->toIdx][1];
    st->x = x0 + (x1 - x0) * st->segFrac;
    st->y = y0 + (y1 - y0) * st->segFrac;
}

// Distanz-Cull: ausserhalb von RL_CULL_DIST kein Schritt, keine Pose.
static int rlInCullRange(const RlState *st, float px, float py) {
    float dx = px - st->x, dy = py - st->y;
    return (dx * dx + dy * dy) < RL_CULL_DIST * RL_CULL_DIST;
}

static int rlWalking(const RlState *st) {
    return st->phase == RL_PH_OUT0 || st->phase == RL_PH_OUT1 ||
           st->phase == RL_PH_BACK1 || st->phase == RL_PH_BACK0;
}

#endif // ROUTELEBEN465_H
