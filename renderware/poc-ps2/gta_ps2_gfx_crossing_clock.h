// Animierter Bahnuebergang Hesepe und Kirchturm-Uhr (Grafik-Pfeiler 16).
// Port auf die aktive Linie 3dc39e2 (Paket B, wt-145): Mechanik und
// Host-Vertrag wie in wt-136 (gta_ps2_gfx_crossing_clock.h), aber
// beide Standorte an der gebauten Geometrie von 3dc39e2 gemessen:
//   Teil A: Andreaskreuz-Pfosten, rote Wechselblinker und rot-weisse
//     Schrankenbaeume am Uebergang Bahnhofstrasse x RB18-Gleis im
//     OSM-Rahmen (1147,-457) aus hesepe_real_data.h - derselbe Rahmen
//     wie die 3dc39e2-Dressing-Module (Leitplanken (730,-540),
//     Bushaltestellen). Sobald der RB18-Zug hoechstens 95 m vom
//     Uebergang entfernt ist, blinken die Lampen im 0,45-s-Takt
//     grellrot und die Baeume fahren sanft von 80 Grad hochgeklappt
//     auf 0 Grad waagerecht herunter; nach der Vorbeifahrt klappen
//     sie wieder hoch.
//   Teil B: Helles Zifferblatt mit dunklem Rahmen an der Westseite
//     des St.-Martin-Kirchturms der AKTIVEN Linie: Turmschaft in
//     buildVillageBuilding (main_ps2.cpp, Kirche (40,-49,5), w 9,
//     d 11) bei (45,45,-43,05), Halbmass 0,85 m, Oberkante z = 6,0 m.
//     Das Blatt haengt an der Westwand (x = 44,6) bei y = -43,05,
//     z = 4,7 m und ist auf den 1,7-m-Schaft skaliert (Rahmen
//     1,44 m). Stunden- und Minutenzeiger zeigen die Spielzeit
//     (dayClock), abends und nachts leuchtet das Blatt warm.
//
// Reines C++98 (ee-g++ 3.2.3): kein Heap, keine Bibliotheksklassen,
// keine Laufzeit-Winkelfunktionen. Alle Winkel laufen ueber die
// 64er-Richtungstabelle unten; der Rest ist reine Arithmetik.
//
// HOST-VERTRAG (Adapter in main_ps2.cpp, Verdrahtung per tools/
// apply_ps2_active_village_interior.py): addBox meldet eine Box mit
// Mittelpunkt und Halbmassen in reiner Farbe (glow 1 = Leucht-
// flaeche) und liefert den stabilen Box-Index oder -1.
// updateBox setzt Mittelpunkt, Halbmase, die drei vollstaendigen
// Raumbachsen, Farbe und Leuchtflagge einer gemeldeten Box neu
// (1 = ok). Empfohlener Adapter: appendCpuBox plus volles
// Nachsetzen der Boxfelder und der Radien (wie beim Ampel-Modul,
// nur mit zusaetzlicher dritter Achse fuer Schranken und Zeiger).
// Eine Wand-Kollision meldet dieses Modul bewusst NIE (0 wallCols):
// Pfosten stehen abseits der Fahrbahnmitte, die Uhr sitzt auf der
// vorhandenen Turmwand.
//
// BOXBUDGET (hart): exakt 16 dynamische Boxen, feste Reihenfolge:
//   0,1 Pfosten Nord (Mast weiss + Warntafel rot)
//   2,3 Pfosten Sued (Mast weiss + Warntafel rot)
//   4   Wechselblinker Nord, 5 Wechselblinker Sued
//   6,7 Schranke Nord (innen rot, aussen weiss)
//   8,9 Schranke Sued (innen rot, aussen weiss)
//   10  Uhrrahmen dunkel, 11 Zifferblatt hell
//   12  Stundenzeiger vorn, 13 Minutenzeiger vorn
//   14  Stundenzeiger-Gegengewicht, 15 Minutenzeiger-Gegengewicht
//
// STANDORTE (gegen hesepe_real_data.h, die Strassen-/Gleisdaten
// und main_ps2.cpp auf 3dc39e2 geprueft, s. _test):
//   Uebergang exakt (1147,-457): POI "Bahnuebergang Ostland" in
//     hesepe_real_data.h; die Strasse Typ 3 (1120,-430)->(1147,-457)
//     mit Richtung 315 Grad kreuzt dort das RB18-Gleis (Typ 5,
//     Haltpunkt Bahnhof (1148,5,-440) nur rund 17 m entfernt).
//     Pfosten 4,6 m abseits der Fahrbahnmitte, senkrecht zur
//     Strasse versetzt (Nordost- und Suedwestseite), nie in der Spur.
//   Kirchturm der aktiven Linie: Kirche (40,-49,5) in
//     village_data.h; Turm an der Nordostecke AUSSERHALB des
//     Schiffs, Schaft-Mitte (45,45,-43,05), Halbmass 1,10 m,
//     Schaft bis 16,5 m, Glockenstuhl ab 16,8 m, Spitze 25,7 m
//     (buildVillageBuilding in main_ps2.cpp). Das Blatt liegt
//     in drei duennen Schichten vor der Westwand (x = 44,35):
//     Rahmenmitte x = 44,25, Blatt x = 44,15, Zeiger x = 44,02;
//     Mitte y = -43,05, z = 14,80. Die vorhandene
//     Sued-Glow-Tafel des Turms (45,45,-44,18,z 17,9) bleibt frei.
//
// TICK (je Bildfolge): ccTick mit dt in Sekunden (0..0,25 geklemmt),
// der RB18-Kopfposition (rb18X/rb18Y aus dem Alive-Stand der
// Waellen-Linie; die aktive Linie 3dc39e2 fuehrt keinen
// Zugzustand, der Adapter speist einen fernen Waechter-Wert,
// s. Hook-Kommentar in main_ps2.cpp), der Spielstunde dayClock
// (0..24) und dem Innenraum-Schutz. Drinnen wird nichts gesendet
// und nichts fortgeschaltet. Draussen gilt: Zug fern, Spielminute
// gleich und Tag/Nacht gleich ergibt exakt 0 Host-Aufrufe
// (ccNeedsRedraw meldet 0, jede Box steht im Dirty-Vergleich).
// Schranke und Blinker bewegen nur bei nahem Zug; die Zeiger nur
// bei Minutenwechsel; das Blatt nur bei Tag/Nacht-Wechsel (Nacht:
// gameHour >= 18 oder < 6).
#ifndef GTA_PS2_GFX_CROSSING_CLOCK_H
#define GTA_PS2_GFX_CROSSING_CLOCK_H

#include <stddef.h>

#define CC_BOX_COUNT 16
#define CC_LUT_SIZE 64

// Uebergang Bahnhofstrasse x RB18 (POI aus hesepe_real_data.h).
#define CC_CROSS_X 1147.0f
#define CC_CROSS_Y (-457.0f)
#define CC_TRAIN_NEAR_M 95.0f
#define CC_TRAIN_NEAR_M2 9025.0f

// Wechselblinker: 0,45 s je Lampe, Periode 0,9 s.
#define CC_FLASH_HALF 0.45f
#define CC_FLASH_PERIOD 0.9f
#define CC_LAMP_ON_R 255
#define CC_LAMP_ON_G 42
#define CC_LAMP_ON_B 32
#define CC_LAMP_OFF_R 70
#define CC_LAMP_OFF_G 22
#define CC_LAMP_OFF_B 22

// Schranke: 80 Grad hochgeklappt offen, 0 Grad waagerecht zu,
// sanft mit 26 Grad je Sekunde (rund 3,1 s fuer den vollen Weg).
#define CC_BARRIER_OPEN_DEG 80.0f
#define CC_BARRIER_CLOSED_DEG 0.0f
#define CC_BARRIER_SPEED 26.0f
#define CC_BARRIER_PIVOT_Z 1.15f
#define CC_BARRIER_SEG1_DIST 1.16f
#define CC_BARRIER_SEG2_DIST 3.44f
#define CC_BARRIER_SEG_HALF 1.14f
#define CC_BARRIER_IN_R 214
#define CC_BARRIER_IN_G 32
#define CC_BARRIER_IN_B 28
#define CC_BARRIER_OUT_R 238
#define CC_BARRIER_OUT_G 238
#define CC_BARRIER_OUT_B 230

// Pfosten und Warntafeln.
#define CC_POST_OFF 4.6f
#define CC_POST_NX 1150.2531f
#define CC_POST_NY (-453.7473f)
#define CC_POST_SX 1143.7469f
#define CC_POST_SY (-460.2527f)
#define CC_PERP_F 0.70710678f
#define CC_POST_R 220
#define CC_POST_G 220
#define CC_POST_B 214
#define CC_BOARD_R 196
#define CC_BOARD_G 30
#define CC_BOARD_B 26
#define CC_LAMP_Z 2.62f
#define CC_LAMP_OFF 0.24f

// Kirchturm-Uhr an der Westwand des aktiven Turmschafts
// (Mitte (45,45,-43,05), Halbmass 1,10 m, Westwand x = 44,35):
// Rahmen, Blatt und Zeiger liegen in drei duennen Schichten vor
// der Wand, Mitte bei y = -43,05, z = 14,80 (unter dem
// Glockenstuhl ab z = 16,8; Turmspitze 25,7 m, s. main_ps2.cpp).
// Blattmassen auf den 2,2-m-Schaft skaliert.
#define CC_DIAL_Y (-43.05f)
#define CC_DIAL_Z 14.80f
#define CC_FRAME_X 44.25f
#define CC_FACE_X 44.15f
#define CC_HAND_X 44.02f
#define CC_FRAME_R 38
#define CC_FRAME_G 40
#define CC_FRAME_B 48
#define CC_FACE_DAY_R 244
#define CC_FACE_DAY_G 238
#define CC_FACE_DAY_B 218
#define CC_FACE_NIGHT_R 255
#define CC_FACE_NIGHT_G 232
#define CC_FACE_NIGHT_B 170
#define CC_HAND_R 28
#define CC_HAND_G 30
#define CC_HAND_B 38
#define CC_NIGHT_FROM 18.0f
#define CC_NIGHT_TO 6.0f
#define CC_DT_MAX 0.25f

// 64er-Richtungstabelle: cos/sin bei k * 2*pi/64 (k = 0..63, Grad 0
// zeigt nach Ost +X). Kardinalwerte stehen exakt auf 1, 0 und -1.
static const float kCcCos[CC_LUT_SIZE] = {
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
    -0.38268343f, -0.29028468f, -0.19509032f, -0.09801714f,
    -0.00000000f, 0.09801714f, 0.19509032f, 0.29028468f,
    0.38268343f, 0.47139674f, 0.55557023f, 0.63439328f,
    0.70710678f, 0.77301045f, 0.83146961f, 0.88192126f,
    0.92387953f, 0.95694034f, 0.98078528f, 0.99518473f
};
static const float kCcSin[CC_LUT_SIZE] = {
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

// Host-Rueckrufe (siehe Kopf). ctx wird unveraendert durchgereicht.
typedef int (*CcAddBoxFn)(void *ctx, float cx, float cy, float cz,
                          float hx, float hy, float hz,
                          int r, int g, int b, int glow);
typedef int (*CcUpdateBoxFn)(void *ctx, int idx,
                             float cx, float cy, float cz,
                             float hx, float hy, float hz,
                             float ax0x, float ax0y, float ax0z,
                             float ax1x, float ax1y, float ax1z,
                             float ax2x, float ax2y, float ax2z,
                             int r, int g, int b, int glow);

struct CcHost {
    CcAddBoxFn addBox;
    CcUpdateBoxFn updateBox;
    void *ctx;
};

// Laufzustand: gebaute Box-Indizes, je Box das zuletzt gesendete
// Ziel als Dirty-Merker, Schrankenwinkel und Blinkphase plus die
// zuletzt gesendeten Lage- und Zeitmerker fuer ccNeedsRedraw.
struct CcState {
    int built;
    int boxIdx[CC_BOX_COUNT];
    float lastCx[CC_BOX_COUNT];
    float lastCy[CC_BOX_COUNT];
    float lastCz[CC_BOX_COUNT];
    float lastHx[CC_BOX_COUNT];
    float lastHy[CC_BOX_COUNT];
    float lastHz[CC_BOX_COUNT];
    float lastAx0x[CC_BOX_COUNT];
    float lastAx0y[CC_BOX_COUNT];
    float lastAx0z[CC_BOX_COUNT];
    float lastAx1x[CC_BOX_COUNT];
    float lastAx1y[CC_BOX_COUNT];
    float lastAx1z[CC_BOX_COUNT];
    float lastAx2x[CC_BOX_COUNT];
    float lastAx2y[CC_BOX_COUNT];
    float lastAx2z[CC_BOX_COUNT];
    int lastR[CC_BOX_COUNT];
    int lastG[CC_BOX_COUNT];
    int lastB[CC_BOX_COUNT];
    int lastGlow[CC_BOX_COUNT];
    int lastValid[CC_BOX_COUNT];
    float barrierDeg;
    float flashPhase;
    int lastNear;
    int lastMinute;
    int lastNight;
    int lastInterior;
    int synced;
    int builtBoxes;
    int updateCalls;
};

static inline float ccCleanFloat(float v, float fallback) {
    if (v != v) return fallback;
    if (v > 1.0e30f || v < -1.0e30f) return fallback;
    return v;
}

static inline float ccClampf(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

// Grad auf die naechste 64er-Stufe runden (0..63). Eingaben sind
// klein (Schranke 0..80, Uhr 0..360); Wicklung per Schleife sicher.
static inline int ccLutIndex(float deg) {
    float d = ccCleanFloat(deg, 0.0f);
    int idx;
    while (d < 0.0f) d += 360.0f;
    while (d >= 360.0f) d -= 360.0f;
    idx = (int)(d * 0.17777778f + 0.5f);
    if (idx < 0) idx = 0;
    if (idx > CC_LUT_SIZE - 1) idx = CC_LUT_SIZE - 1;
    return idx;
}

static inline void ccLutSinCosDeg(float deg, float *outSin,
                                  float *outCos) {
    int idx = ccLutIndex(deg);
    *outSin = kCcSin[idx];
    *outCos = kCcCos[idx];
}

// Vollstaendige Raumbachsen aus Gier (Z), Neigung (Y) und Rollen
// (X) als 64er-Stufen: R = Rz * Ry * Rx, Spalten sind die Bilder
// der lokalen Achsen. Nur Tabellenwerte und Arithmetik.
static inline void ccAxes(int yawIdx, int pitchIdx, int rollIdx,
                          float ax0[3], float ax1[3], float ax2[3]) {
    float cy = kCcCos[yawIdx & 63];
    float sy = kCcSin[yawIdx & 63];
    float cp = kCcCos[pitchIdx & 63];
    float sp = kCcSin[pitchIdx & 63];
    float cr = kCcCos[rollIdx & 63];
    float sr = kCcSin[rollIdx & 63];
    ax0[0] = cy * cp;
    ax0[1] = sy * cp;
    ax0[2] = -sp;
    ax1[0] = cy * sp * sr - sy * cr;
    ax1[1] = sy * sp * sr + cy * cr;
    ax1[2] = cp * sr;
    ax2[0] = cy * sp * cr + sy * sr;
    ax2[1] = sy * sp * cr - cy * sr;
    ax2[2] = cp * cr;
}

// Quadratische Entfernung des Zugkopfes zum Uebergang (1147,-457).
static inline float ccDist2ToCrossing(float rb18X, float rb18Y) {
    float dx = ccCleanFloat(rb18X, 0.0f) - CC_CROSS_X;
    float dy = ccCleanFloat(rb18Y, 0.0f) - CC_CROSS_Y;
    return dx * dx + dy * dy;
}

// 1, sobald der RB18-Zug hoechstens 95 m am Uebergang ist.
static inline int ccIsTrainNear(float rb18X, float rb18Y) {
    float d2 = ccDist2ToCrossing(rb18X, rb18Y);
    return (d2 <= CC_TRAIN_NEAR_M2) ? 1 : 0;
}

// Schranken-Zielwinkel: nah = 0 Grad waagerecht zu, fern = 80 Grad.
static inline float ccBarrierTargetAngle(int trainNear) {
    return trainNear ? CC_BARRIER_CLOSED_DEG : CC_BARRIER_OPEN_DEG;
}

// Schrankenwinkel einen Schritt zum Ziel fuehren (26 Grad/s,
// dt auf 0..0,25 geklemmt, kein Ueberschwingen). Rueckgabe neu.
static inline float ccBarrierAngle(float curDeg, float targetDeg,
                                   float dt) {
    float cur = ccCleanFloat(curDeg, CC_BARRIER_OPEN_DEG);
    float tgt = ccClampf(ccCleanFloat(targetDeg, CC_BARRIER_OPEN_DEG),
                         CC_BARRIER_CLOSED_DEG, CC_BARRIER_OPEN_DEG);
    float d = ccClampf(ccCleanFloat(dt, 0.0f), 0.0f, CC_DT_MAX);
    float step = CC_BARRIER_SPEED * d;
    if (cur < tgt) {
        cur += step;
        if (cur > tgt) cur = tgt;
    } else if (cur > tgt) {
        cur -= step;
        if (cur < tgt) cur = tgt;
    }
    return cur;
}

// Wechselblink-Zustand fuer Lampe A aus der Phase in Sekunden
// (Periode 0,9 s): erste Haelfte (0,45 s) = 1, zweite = 0.
// Lampe B ist stets das Gegenteil, solange der Zug nah ist.
static inline int ccFlashState(float phaseSec) {
    float p = ccCleanFloat(phaseSec, 0.0f);
    while (p >= CC_FLASH_PERIOD) p -= CC_FLASH_PERIOD;
    while (p < 0.0f) p += CC_FLASH_PERIOD;
    return (p < CC_FLASH_HALF) ? 1 : 0;
}

// Spielminute des Tages (0..1439) aus gameHour (0..24, NaN = 0).
static inline int ccMinuteOfDay(float gameHour) {
    float h = ccCleanFloat(gameHour, 0.0f);
    int m;
    while (h >= 24.0f) h -= 24.0f;
    while (h < 0.0f) h += 24.0f;
    m = (int)(h * 60.0f);
    if (m < 0) m = 0;
    if (m > 1439) m = 1439;
    return m;
}

// Nacht fuer das Zifferblatt: ab 18 Uhr abends bis 6 Uhr morgens.
static inline int ccIsNightHour(float gameHour) {
    float h = ccCleanFloat(gameHour, 0.0f);
    while (h >= 24.0f) h -= 24.0f;
    while (h < 0.0f) h += 24.0f;
    return (h >= CC_NIGHT_FROM || h < CC_NIGHT_TO) ? 1 : 0;
}

// Zeigerwinkel in Grad im Uhrzeigersinn ab 12 Uhr (0 = oben):
// Minutenzeiger 6 Grad je Minute, Stundenzeiger 30 Grad je
// Stunde plus 0,5 Grad je Minute. Beispiele: 03:00 = 90/0,
// 06:00 = 180/0, 09:00 = 270/0, 12:30 = 15/180.
static inline void ccClockAngles(float gameHour,
                                 float *outHourDeg,
                                 float *outMinDeg) {
    int totalMin = ccMinuteOfDay(gameHour);
    int withinHour = totalMin % 60;
    *outMinDeg = (float)withinHour * 6.0f;
    *outHourDeg = (float)(totalMin % 720) * 0.5f;
}

// Zustand nullen: Schranke offen (80 Grad), alle Boxen ungesendet.
static inline void ccReset(CcState *st) {
    int i;
    if (st == NULL) return;
    st->built = 0;
    for (i = 0; i < CC_BOX_COUNT; i++) {
        st->boxIdx[i] = -1;
        st->lastCx[i] = 0.0f;
        st->lastCy[i] = 0.0f;
        st->lastCz[i] = 0.0f;
        st->lastHx[i] = 0.0f;
        st->lastHy[i] = 0.0f;
        st->lastHz[i] = 0.0f;
        st->lastAx0x[i] = 1.0f;
        st->lastAx0y[i] = 0.0f;
        st->lastAx0z[i] = 0.0f;
        st->lastAx1x[i] = 0.0f;
        st->lastAx1y[i] = 1.0f;
        st->lastAx1z[i] = 0.0f;
        st->lastAx2x[i] = 0.0f;
        st->lastAx2y[i] = 0.0f;
        st->lastAx2z[i] = 1.0f;
        st->lastR[i] = 0;
        st->lastG[i] = 0;
        st->lastB[i] = 0;
        st->lastGlow[i] = 0;
        st->lastValid[i] = 0;
    }
    st->barrierDeg = CC_BARRIER_OPEN_DEG;
    st->flashPhase = 0.0f;
    st->lastNear = 0;
    st->lastMinute = 0;
    st->lastNight = 0;
    st->lastInterior = 0;
    st->synced = 0;
    st->builtBoxes = 0;
    st->updateCalls = 0;
}

static inline void ccRememberBox(CcState *st, int box,
                                 float cx, float cy, float cz,
                                 float hx, float hy, float hz,
                                 const float ax0[3],
                                 const float ax1[3],
                                 const float ax2[3],
                                 int r, int g, int b, int glow) {
    st->lastCx[box] = cx;
    st->lastCy[box] = cy;
    st->lastCz[box] = cz;
    st->lastHx[box] = hx;
    st->lastHy[box] = hy;
    st->lastHz[box] = hz;
    st->lastAx0x[box] = ax0[0];
    st->lastAx0y[box] = ax0[1];
    st->lastAx0z[box] = ax0[2];
    st->lastAx1x[box] = ax1[0];
    st->lastAx1y[box] = ax1[1];
    st->lastAx1z[box] = ax1[2];
    st->lastAx2x[box] = ax2[0];
    st->lastAx2y[box] = ax2[1];
    st->lastAx2z[box] = ax2[2];
    st->lastR[box] = r;
    st->lastG[box] = g;
    st->lastB[box] = b;
    st->lastGlow[box] = glow;
    st->lastValid[box] = 1;
}

static inline int ccSameBox(const CcState *st, int box,
                            float cx, float cy, float cz,
                            float hx, float hy, float hz,
                            const float ax0[3], const float ax1[3],
                            const float ax2[3],
                            int r, int g, int b, int glow) {
    if (st->lastValid[box] == 0) return 0;
    if (st->lastCx[box] != cx || st->lastCy[box] != cy
        || st->lastCz[box] != cz) return 0;
    if (st->lastHx[box] != hx || st->lastHy[box] != hy
        || st->lastHz[box] != hz) return 0;
    if (st->lastAx0x[box] != ax0[0] || st->lastAx0y[box] != ax0[1]
        || st->lastAx0z[box] != ax0[2]) return 0;
    if (st->lastAx1x[box] != ax1[0] || st->lastAx1y[box] != ax1[1]
        || st->lastAx1z[box] != ax1[2]) return 0;
    if (st->lastAx2x[box] != ax2[0] || st->lastAx2y[box] != ax2[1]
        || st->lastAx2z[box] != ax2[2]) return 0;
    if (st->lastR[box] != r || st->lastG[box] != g
        || st->lastB[box] != b || st->lastGlow[box] != glow) return 0;
    return 1;
}

// Zielpose einer Box aus Lage und Zeit: near (Zug <= 95 m), night
// (Blatt beleuchtet), minute (0..1439, Zeiger), barrierDeg (0..80;
// Geometrie gerundet auf die 64er-Stufe, 80 Grad = Stufe 14) und
// flashA (1 = Lampe Nord an, Lampe Sued aus). Strassen-Gier ist
// Stufe 56 (= -45 Grad entlang der Strasse), Nord-Schranke Stufe
// 24 (Arm zeigt nach Suedwest), Sued-Schranke Stufe 56 (Nordost).
static inline void ccBoxPose(int box, int near, int night,
                             int minute, float barrierDeg, int flashA,
                             float cen[3], float half[3],
                             float ax0[3], float ax1[3], float ax2[3],
                             int col[3], int *glow) {
    int roadYaw = 56;
    *glow = 0;
    if (box == 0 || box == 2) {
        float px = (box == 0) ? CC_POST_NX : CC_POST_SX;
        float py = (box == 0) ? CC_POST_NY : CC_POST_SY;
        cen[0] = px;
        cen[1] = py;
        cen[2] = 1.5f;
        half[0] = 0.09f;
        half[1] = 0.09f;
        half[2] = 1.5f;
        ccAxes(roadYaw, 0, 0, ax0, ax1, ax2);
        col[0] = CC_POST_R;
        col[1] = CC_POST_G;
        col[2] = CC_POST_B;
    } else if (box == 1 || box == 3) {
        float px = (box == 1) ? CC_POST_NX : CC_POST_SX;
        float py = (box == 1) ? CC_POST_NY : CC_POST_SY;
        cen[0] = px;
        cen[1] = py;
        cen[2] = 2.25f;
        half[0] = 0.04f;
        half[1] = 0.45f;
        half[2] = 0.28f;
        ccAxes(roadYaw, 0, 0, ax0, ax1, ax2);
        col[0] = CC_BOARD_R;
        col[1] = CC_BOARD_G;
        col[2] = CC_BOARD_B;
    } else if (box == 4 || box == 5) {
        float lx, ly;
        int on = 0;
        if (box == 4) {
            lx = CC_POST_NX - CC_PERP_F * CC_LAMP_OFF;
            ly = CC_POST_NY - CC_PERP_F * CC_LAMP_OFF;
            on = (near && flashA) ? 1 : 0;
        } else {
            lx = CC_POST_SX + CC_PERP_F * CC_LAMP_OFF;
            ly = CC_POST_SY + CC_PERP_F * CC_LAMP_OFF;
            on = (near && !flashA) ? 1 : 0;
        }
        cen[0] = lx;
        cen[1] = ly;
        cen[2] = CC_LAMP_Z;
        half[0] = 0.08f;
        half[1] = 0.16f;
        half[2] = 0.16f;
        ccAxes(roadYaw, 0, 0, ax0, ax1, ax2);
        if (on) {
            col[0] = CC_LAMP_ON_R;
            col[1] = CC_LAMP_ON_G;
            col[2] = CC_LAMP_ON_B;
            *glow = 1;
        } else {
            col[0] = CC_LAMP_OFF_R;
            col[1] = CC_LAMP_OFF_G;
            col[2] = CC_LAMP_OFF_B;
        }
    } else if (box >= 6 && box <= 9) {
        int north = (box <= 7);
        int inner = (box == 6 || box == 8);
        float px = north ? CC_POST_NX : CC_POST_SX;
        float py = north ? CC_POST_NY : CC_POST_SY;
        float dist = inner ? CC_BARRIER_SEG1_DIST
                             : CC_BARRIER_SEG2_DIST;
        int yaw = north ? 24 : 56;
        int roll = ccLutIndex(barrierDeg);
        ccAxes(yaw, 0, roll, ax0, ax1, ax2);
        cen[0] = px + ax1[0] * dist;
        cen[1] = py + ax1[1] * dist;
        cen[2] = CC_BARRIER_PIVOT_Z + ax1[2] * dist;
        half[0] = 0.07f;
        half[1] = CC_BARRIER_SEG_HALF;
        half[2] = 0.11f;
        if (inner) {
            col[0] = CC_BARRIER_IN_R;
            col[1] = CC_BARRIER_IN_G;
            col[2] = CC_BARRIER_IN_B;
        } else {
            col[0] = CC_BARRIER_OUT_R;
            col[1] = CC_BARRIER_OUT_G;
            col[2] = CC_BARRIER_OUT_B;
        }
    } else if (box == 10) {
        cen[0] = CC_FRAME_X;
        cen[1] = CC_DIAL_Y;
        cen[2] = CC_DIAL_Z;
        half[0] = 0.08f;
        half[1] = 0.95f;
        half[2] = 0.95f;
        ccAxes(0, 0, 0, ax0, ax1, ax2);
        col[0] = CC_FRAME_R;
        col[1] = CC_FRAME_G;
        col[2] = CC_FRAME_B;
    } else if (box == 11) {
        cen[0] = CC_FACE_X;
        cen[1] = CC_DIAL_Y;
        cen[2] = CC_DIAL_Z;
        half[0] = 0.06f;
        half[1] = 0.80f;
        half[2] = 0.80f;
        ccAxes(0, 0, 0, ax0, ax1, ax2);
        if (night) {
            col[0] = CC_FACE_NIGHT_R;
            col[1] = CC_FACE_NIGHT_G;
            col[2] = CC_FACE_NIGHT_B;
            *glow = 1;
        } else {
            col[0] = CC_FACE_DAY_R;
            col[1] = CC_FACE_DAY_G;
            col[2] = CC_FACE_DAY_B;
        }
    } else {
        float hourDeg = (float)(minute % 720) * 0.5f;
        float minDeg = (float)(minute % 60) * 6.0f;
        float deg = (box == 12 || box == 14) ? hourDeg : minDeg;
        int roll = (16 + ccLutIndex(deg)) & 63;
        float dirY, dirZ, dist, halfY, halfZ;
        ccAxes(0, 0, roll, ax0, ax1, ax2);
        dirY = ax1[1];
        dirZ = ax1[2];
        if (box == 12) {
            dist = 0.34f;
            halfY = 0.32f;
            halfZ = 0.07f;
        } else if (box == 13) {
            dist = 0.48f;
            halfY = 0.43f;
            halfZ = 0.05f;
        } else if (box == 14) {
            dist = -0.22f;
            halfY = 0.20f;
            halfZ = 0.07f;
        } else {
            dist = -0.25f;
            halfY = 0.24f;
            halfZ = 0.05f;
        }
        cen[0] = CC_HAND_X;
        cen[1] = CC_DIAL_Y + dirY * dist;
        cen[2] = CC_DIAL_Z + dirZ * dist;
        half[0] = 0.05f;
        half[1] = halfY;
        half[2] = halfZ;
        col[0] = CC_HAND_R;
        col[1] = CC_HAND_G;
        col[2] = CC_HAND_B;
    }
}

// Alle 16 Boxen in der Bau-Pose (Zug fern, Schranken offen, Lampen
// dunkel, Blatt Tag, Zeiger 00:00) an den Host melden. Rueckgabe
// = Zahl erfolgreich gebuchter Boxen (0 ohne Zustand oder Host).
// Der erste ccTick synchronisiert Blatt und Zeiger auf die echte
// Spielzeit; danach greift der Dirty-Vergleich voll.
static inline int ccBootReserve(CcState *st, CcHost *host) {
    int box;
    int built = 0;
    if (st == NULL) return 0;
    ccReset(st);
    if (host == NULL || host->addBox == NULL) return 0;
    for (box = 0; box < CC_BOX_COUNT; box++) {
        float cen[3], half[3], ax0[3], ax1[3], ax2[3];
        int col[3], glow = 0;
        int idx;
        ccBoxPose(box, 0, 0, 0, CC_BARRIER_OPEN_DEG, 1,
                  cen, half, ax0, ax1, ax2, col, &glow);
        idx = host->addBox(host->ctx, cen[0], cen[1], cen[2],
                           half[0], half[1], half[2],
                           col[0], col[1], col[2], glow);
        st->boxIdx[box] = idx;
        if (idx >= 0) {
            built++;
            ccRememberBox(st, box, cen[0], cen[1], cen[2],
                          half[0], half[1], half[2], ax0, ax1, ax2,
                          col[0], col[1], col[2], glow);
        }
    }
    st->builtBoxes = built;
    st->built = 1;
    st->synced = 1;
    st->lastNear = 0;
    st->lastMinute = 0;
    st->lastNight = 0;
    st->lastInterior = 0;
    return built;
}

// Dirty-Wache fuer den Host: 1, sobald ein Tick Boxen senden
// muss, sonst 0. Drinnen ist nichts zu senden (0). Draussen bei
// nahem Zug oder laufender Schranke immer 1 (Blinkerwechsel und
// Senkung laufen); Zug fern, Schranke am Ziel und Spielminute
// plus Tag/Nacht unveraendert ergibt exakt 0.
static inline int ccNeedsRedraw(CcState *st, float rb18X,
                                float rb18Y, float gameHour,
                                int inInterior) {
    int near;
    if (st == NULL || st->built == 0) return 0;
    if (inInterior) return 0;
    if (st->synced == 0) return 1;
    near = ccIsTrainNear(rb18X, rb18Y);
    if (near != st->lastNear) return 1;
    if (ccMinuteOfDay(gameHour) != st->lastMinute) return 1;
    if (ccIsNightHour(gameHour) != st->lastNight) return 1;
    if (st->barrierDeg != ccBarrierTargetAngle(near)) return 1;
    if (near) return 1;
    return 0;
}

// Bild-Schritt: Blinkphase (nur bei nahem Zug) und Schranken-
// winkel fortschalten, dann nur geaenderte Boxen senden.
// Rueckgabe = Host-Aufrufe in diesem Tick. Innenraum: 0 Aufrufe,
// kein Fortschalten (die Pose bleibt beim Austritt korrekt).
static inline int ccTick(CcState *st, CcHost *host, float dt,
                         float rb18X, float rb18Y, float gameHour,
                         int inInterior) {
    float d;
    int near, night, minute, flashA, box, calls = 0;
    float target;
    if (st == NULL || st->built == 0) return 0;
    if (host == NULL || host->updateBox == NULL) return 0;
    if (inInterior) {
        st->lastInterior = 1;
        return 0;
    }
    d = ccClampf(ccCleanFloat(dt, 0.0f), 0.0f, CC_DT_MAX);
    near = ccIsTrainNear(rb18X, rb18Y);
    night = ccIsNightHour(gameHour);
    minute = ccMinuteOfDay(gameHour);
    if (near) {
        st->flashPhase += d;
        while (st->flashPhase >= CC_FLASH_PERIOD) {
            st->flashPhase -= CC_FLASH_PERIOD;
        }
    }
    flashA = ccFlashState(st->flashPhase);
    target = ccBarrierTargetAngle(near);
    st->barrierDeg = ccBarrierAngle(st->barrierDeg, target, d);
    for (box = 0; box < CC_BOX_COUNT; box++) {
        float cen[3], half[3], ax0[3], ax1[3], ax2[3];
        int col[3], glow = 0;
        int idx = st->boxIdx[box];
        if (idx < 0) continue;
        ccBoxPose(box, near, night, minute, st->barrierDeg, flashA,
                  cen, half, ax0, ax1, ax2, col, &glow);
        if (ccSameBox(st, box, cen[0], cen[1], cen[2],
                      half[0], half[1], half[2], ax0, ax1, ax2,
                      col[0], col[1], col[2], glow)) {
            continue;
        }
        if (host->updateBox(host->ctx, idx, cen[0], cen[1], cen[2],
                            half[0], half[1], half[2],
                            ax0[0], ax0[1], ax0[2],
                            ax1[0], ax1[1], ax1[2],
                            ax2[0], ax2[1], ax2[2],
                            col[0], col[1], col[2], glow)) {
            calls++;
            ccRememberBox(st, box, cen[0], cen[1], cen[2],
                          half[0], half[1], half[2], ax0, ax1, ax2,
                          col[0], col[1], col[2], glow);
        }
    }
    st->lastNear = near;
    st->lastMinute = minute;
    st->lastNight = night;
    st->lastInterior = 0;
    st->synced = 1;
    st->updateCalls += calls;
    return calls;
}

#endif // GTA_PS2_GFX_CROSSING_CLOCK_H


