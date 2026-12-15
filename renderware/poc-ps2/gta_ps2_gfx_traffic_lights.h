// Leuchtende Abend- und Nacht-Scheinwerfer plus rote Ruecklichter
// fuer die fahrenden Hesepe-Fahrzeuge (Grafik-Pfeiler 9).
// Reines C++98 (ee-g++ 3.2.3), ohne Heap und ohne STL: nur eine
// 64er-Winkelwertetabelle, ein kleiner Zustand und Host-Rueckrufe
// wie bei den Nachtlaternen und den Regen-Pfuetzen.
//
// Budget (hart): exakt 28 dynamische Boxen ab dem Spieler-Block
// (Index >= playerCpuStart im Host), keine Wandkollisionen. Je
// Slot genau ein warmweisser Front-Scheinwerfer-Balken
// (255,244,200, glow = 1) und ein tiefroter Ruecklicht-Balken
// (245,42,36, glow = 1): 14 Slots mal 2 = 28 Boxen. Box-Reihenfolge
// fest: Box 2*slot = Front, Box 2*slot+1 = Heck des Slots.
//
// Die Fahrzeugposen kommen vom Host (aktive Linie 3dc39e2,
// Anpassung wt-144): Slots 0..3 = trafficCars[0..3] der
// Hauptstrasse (x/y, Kurs aus dir), Slot 4 = Heim-Bulli
// (bulliX/Y/Yaw, nur wenn sein Mesh sichtbar ist), Slots
// 5..13 bleiben geparkt (keine weiteren Fahrzeuge in der
// aktiven Linie). Die 28 Boxen (14 Slots mal 2) bleiben das
// feste Budget wie in der Vorgaenger-Linie (dort: Alive-
// Slots 0..9 Autos, 10 Linienbus, 11..13 RB18-Waggons). Kurs-Konvention wie im Routenmodul: yaw = 0
// zeigt nach Ost (+X), yaw = pi/2 nach Nord (+Y); die Vorwaerts-
// richtung ist (cos yaw, sin yaw) aus der 64er-Tabelle unten.
// Der Front-Balken sitzt Frontmitte plus Vorwaertsoffset entlang
// yaw vor der Fahrzeugfront, der Heck-Balken hinter dem Heck.
// Der Versatz kommt aus der halben Fahrzeuglaenge plus 0,12 m
// Ueberstand; fehlt die halbe Laenge, greifen feste Vorgaben
// (Auto 2,0 m, Bus 5,2 m, Zugwagen 5,5 m, Wagenabstand 11,5 m).
//
// Balkenmasse (Halbmase entlang Quer-, L/h- und Hoehenachse):
// Auto Front 0,75/0,09/0,13 m bei Mitte z = 0,72 m, Heck bei
// z = 0,78 m; Bus breiter und hoeher (1,05/0,12/0,18 m, z = 0,95
// bzw. 1,02 m); RB18-Waggon am groessten (1,30/0,15/0,22 m,
// z = 1,05 bzw. 1,12 m). Die Querachse zeigt um 90 Grad gedreht
// zur Fahrtrichtung, die L/h-Achse entlang yaw; der Host setzt
// beide Achsen aus den vom Modul gelieferten Richtungskomponenten.
//
// Tagsueber (glowAmt bis einschliesslich 0,25, NaN zaehlt als Tag)
// parken alle 28 Boxen sauber auf z = -50 m unter dem Asphalt.
// Abends und nachts (glowAmt ueber 0,25) fahren alle Balken in
// einem Schritt exakt an Front und Heck der 14 Fahrzeuge. Jede
// Box merkt sich ihr zuletzt gesendetes Ziel (Mitte, Halbmase,
// Achsen, Farbe, glow): geht im Beharrungszustand kein Wert auf,
// gibt es exakt 0 Host-Aufrufe; tagsueber bleibt das dauerhaft
// so. Laufzeit ohne Winkelfunktionen: die 64er-Tabelle liefert
// cos und sin je Kurs, der Rest ist reine Arithmetik.
//
// Host-Vertrag (Adapter in main_ps2.cpp, Verdrahtung per tools/
// apply_ps2_gfx_traffic_lights.py): addBox meldet eine Box mit
// Mittelpunkt und Halbmassen in reiner Farbe (glow 1 = Leucht-
// flaeche) und liefert den stabilen Box-Index oder -1.
// updateBox setzt Mittelpunkt, Halbmase, Quer- und Laengsachse,
// Farbe und Leuchtflagge einer gemeldeten Box neu (1 = ok).
// Empfohlener Adapter: appendCpuBox plus volles Nachsetzen der
// Boxfelder und der Radien. Diese Datei kennt keinen Renderer.
#ifndef GTA_PS2_GFX_TRAFFIC_LIGHTS_H
#define GTA_PS2_GFX_TRAFFIC_LIGHTS_H

#include <stddef.h>

#define TL_VEHICLE_COUNT 14
#define TL_BOX_COUNT 28
#define TL_PARK_Z (-50.0f)
#define TL_ON_THRESHOLD 0.25f
#define TL_LUT_SIZE 64
#define TL_TWO_PI 6.28318530718f
#define TL_PROTRUDE 0.12f

// Fahrzeugarten der Posen-Tabelle (nur Anzeige in Tests/Vorschau;
// die Logik waehlt danach Balkenmasse, Hoehe und Laeengen-Vorgabe).
#define TL_VEH_CAR 0
#define TL_VEH_BUS 1
#define TL_VEH_TRAIN 2

// Front-Scheinwerfer warmweiss und Ruecklicht tiefrot.
#define TL_FRONT_R 255
#define TL_FRONT_G 244
#define TL_FRONT_B 200
#define TL_REAR_R 245
#define TL_REAR_G 42
#define TL_REAR_B 36

// Balkenmitten in Metern: Auto z ~ 0,72 / 0,78, Bus und Zug hoeher.
#define TL_FRONT_Z_CAR 0.72f
#define TL_REAR_Z_CAR 0.78f
#define TL_FRONT_Z_BUS 0.95f
#define TL_REAR_Z_BUS 1.02f
#define TL_FRONT_Z_TRAIN 1.05f
#define TL_REAR_Z_TRAIN 1.12f

// Halbmase der Balken: Quer-, Laengs- und Hoehenachse. Gegen
// die klobigen Nacht-Kisten massiv kompakter (ca. 0,65x der
// alten Masse), bleiben nachts aber gut sichtbar.
#define TL_HX_CAR 0.49f
#define TL_HY_CAR 0.06f
#define TL_HZ_CAR 0.08f
#define TL_HX_BUS 0.68f
#define TL_HY_BUS 0.08f
#define TL_HZ_BUS 0.12f
#define TL_HX_TRAIN 0.85f
#define TL_HY_TRAIN 0.10f
#define TL_HZ_TRAIN 0.14f

// Vorgaben fuer die halbe Fahrzeuglaenge ohne Posen-Wert.
#define TL_HALFLEN_CAR 2.0f
#define TL_HALFLEN_BUS 5.2f
#define TL_HALFLEN_TRAIN 5.5f

// Eine Fahrzeugpose je Slot (der Host fuellt, das Modul
// rechnet nie selbst). active = 0 heisst fern oder ohne Fahrzeug:
// seine beiden Balken bleiben geparkt. kind waehlt die Balken-
// masse; halfLen <= 0 oder NaN faellt auf die Vorgabe der Art.
struct TlPose {
    float x;
    float y;
    float yaw;
    float halfLen;
    int active;
    int kind;
};

// 64er-Richtungstabelle:cos/sin bei k * 2*pi/64 (k = 0..63, yaw = 0
// ist Ost). Kardinalkurse 0, pi/2, pi, -pi/2 stehen exakt auf den
// Tabellenwerten 1, 0, -1 (gerundet auf 8 Nachkommastellen).
static const float kTlCos[TL_LUT_SIZE] = {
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
static const float kTlSin[TL_LUT_SIZE] = {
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
typedef int (*TlAddBoxFn)(void *ctx, float cx, float cy, float cz,
                          float hx, float hy, float hz,
                          int r, int g, int b, int glow);
typedef int (*TlUpdateBoxFn)(void *ctx, int idx,
                             float cx, float cy, float cz,
                             float hx, float hy, float hz,
                             float ax0x, float ax0y,
                             float ax1x, float ax1y,
                             int r, int g, int b, int glow);

struct TlHost {
    TlAddBoxFn addBox;
    TlUpdateBoxFn updateBox;
    void *ctx;
};

// Laufzustand: gebaute Box-Indizes (2*slot Front, 2*slot+1 Heck),
// je Box das zuletzt an den Host gesendete Ziel als Dirty-Merker
// (Mitte, Halbmase, Achsen, Farbe, glow) plus ehrliche Zaehler
// fuer Test und Diagnose. lastNight merkt die Nachtschwelle.
struct TlState {
    int built;
    int boxIdx[TL_BOX_COUNT];
    float lastCx[TL_BOX_COUNT];
    float lastCy[TL_BOX_COUNT];
    float lastCz[TL_BOX_COUNT];
    float lastHx[TL_BOX_COUNT];
    float lastHy[TL_BOX_COUNT];
    float lastHz[TL_BOX_COUNT];
    float lastAx0x[TL_BOX_COUNT];
    float lastAx0y[TL_BOX_COUNT];
    float lastAx1x[TL_BOX_COUNT];
    float lastAx1y[TL_BOX_COUNT];
    int lastR[TL_BOX_COUNT];
    int lastG[TL_BOX_COUNT];
    int lastB[TL_BOX_COUNT];
    int lastGlow[TL_BOX_COUNT];
    int lastValid[TL_BOX_COUNT];
    float lastGlowAmt;
    int lastNight;
    int builtBoxes;
    int updateCalls;
};

static inline float tlCleanFloat(float v, float fallback) {
    if (v != v) return fallback;
    if (v > 1.0e30f || v < -1.0e30f) return fallback;
    return v;
}

static inline float tlClampf(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

static inline int tlCleanKind(int kind) {
    if (kind == TL_VEH_BUS) return TL_VEH_BUS;
    if (kind == TL_VEH_TRAIN) return TL_VEH_TRAIN;
    return TL_VEH_CAR;
}

// Art je Slot (Spiegel der festen Belegung der Vorgaenger-
// Linie: 0..9 Auto, 10 Bus, 11..13 RB18-Waggons; die aktive
// Linie belegt nur 0..4 als Auto). Dient nur der Bau-Vorgabe;
// der Bild-Schritt nimmt immer die Art aus der Pose selbst.
static inline int tlSlotDefaultKind(int slot) {
    if (slot == 10) return TL_VEH_BUS;
    if (slot >= 11 && slot < TL_VEHICLE_COUNT) return TL_VEH_TRAIN;
    return TL_VEH_CAR;
}

// Halbmase und Hoehen einer Art ausgeben (reine Tabelle).
static inline void tlSizesForKind(int kind, float *hx, float *hy, float *hz,
                           float *frontZ, float *rearZ) {
    int k = tlCleanKind(kind);
    if (k == TL_VEH_BUS) {
        *hx = TL_HX_BUS; *hy = TL_HY_BUS; *hz = TL_HZ_BUS;
        *frontZ = TL_FRONT_Z_BUS; *rearZ = TL_REAR_Z_BUS;
    } else if (k == TL_VEH_TRAIN) {
        *hx = TL_HX_TRAIN; *hy = TL_HY_TRAIN; *hz = TL_HZ_TRAIN;
        *frontZ = TL_FRONT_Z_TRAIN; *rearZ = TL_REAR_Z_TRAIN;
    } else {
        *hx = TL_HX_CAR; *hy = TL_HY_CAR; *hz = TL_HZ_CAR;
        *frontZ = TL_FRONT_Z_CAR; *rearZ = TL_REAR_Z_CAR;
    }
}

// Mittels Kurs zu cos/sin aus der 64er-Tabelle (NaN = 0, Winkel
// werden auf [0, 2*pi) gewickelt und auf 5,625-Grad-Stufen
// gerundet). Kardinalkurse treffen die Tabelle exakt.
static inline void tlLutFromYaw(float yaw, float *cosY, float *sinY) {
    float a = tlCleanFloat(yaw, 0.0f);
    int idx;
    if (cosY == NULL || sinY == NULL) return;
    while (a >= TL_TWO_PI) a -= TL_TWO_PI;
    while (a < 0.0f) a += TL_TWO_PI;
    idx = (int)(a * ((float)TL_LUT_SIZE / TL_TWO_PI) + 0.5f);
    idx %= TL_LUT_SIZE;
    if (idx < 0) idx += TL_LUT_SIZE;
    *cosY = kTlCos[idx];
    *sinY = kTlSin[idx];
}

// Wirksame halbe Fahrzeuglaenge einer Pose: Posen-Wert geklemmt
// (Auto 1,5..4,5 m deckt PKW und LKW ab, Bus 4,0..6,0 m, Zug
// 4,0..6,5 m), sonst die feste Vorgabe der Art.
static inline float tlEffectiveHalfLen(int kind, float halfLen) {
    int k = tlCleanKind(kind);
    float h = tlCleanFloat(halfLen, 0.0f);
    if (k == TL_VEH_BUS) {
        if (h <= 0.0f) h = TL_HALFLEN_BUS;
        return tlClampf(h, 4.0f, 6.0f);
    }
    if (k == TL_VEH_TRAIN) {
        if (h <= 0.0f) h = TL_HALFLEN_TRAIN;
        return tlClampf(h, 4.0f, 6.5f);
    }
    if (h <= 0.0f) h = TL_HALFLEN_CAR;
    return tlClampf(h, 1.5f, 4.5f);
}

// Front- und Heckversatz einer Pose (halbe Laenge plus Ueberstand).
static inline float tlPoseFrontOff(int kind, float halfLen) {
    return tlEffectiveHalfLen(kind, halfLen) + TL_PROTRUDE;
}

static inline int tlVehicleCount(void) {
    return TL_VEHICLE_COUNT;
}

static inline int tlBoxCount(void) {
    return TL_BOX_COUNT;
}

// Ziel einer Box im Dirty-Merker ablegen (nach erfolgreichem Bau
// oder Host-Aufruf; nur dann gilt die Box als gesendet).
static inline void tlRemember(TlState *st, int box,
                       float cx, float cy, float cz,
                       float hx, float hy, float hz,
                       float ax0x, float ax0y,
                       float ax1x, float ax1y,
                       int r, int g, int b, int glow) {
    if (st == NULL || box < 0 || box >= TL_BOX_COUNT) return;
    st->lastCx[box] = cx;
    st->lastCy[box] = cy;
    st->lastCz[box] = cz;
    st->lastHx[box] = hx;
    st->lastHy[box] = hy;
    st->lastHz[box] = hz;
    st->lastAx0x[box] = ax0x;
    st->lastAx0y[box] = ax0y;
    st->lastAx1x[box] = ax1x;
    st->lastAx1y[box] = ax1y;
    st->lastR[box] = r;
    st->lastG[box] = g;
    st->lastB[box] = b;
    st->lastGlow[box] = glow;
    st->lastValid[box] = 1;
}

// 1 wenn das Ziel exakt dem zuletzt gesendeten entspricht.
static inline int tlSameAsLast(const TlState *st, int box,
                        float cx, float cy, float cz,
                        float hx, float hy, float hz,
                        float ax0x, float ax0y,
                        float ax1x, float ax1y,
                        int r, int g, int b, int glow) {
    if (st == NULL || box < 0 || box >= TL_BOX_COUNT) return 0;
    if (!st->lastValid[box]) return 0;
    if (st->lastCx[box] != cx || st->lastCy[box] != cy
        || st->lastCz[box] != cz) return 0;
    if (st->lastHx[box] != hx || st->lastHy[box] != hy
        || st->lastHz[box] != hz) return 0;
    if (st->lastAx0x[box] != ax0x || st->lastAx0y[box] != ax0y
        || st->lastAx1x[box] != ax1x
        || st->lastAx1y[box] != ax1y) return 0;
    if (st->lastR[box] != r || st->lastG[box] != g
        || st->lastB[box] != b || st->lastGlow[box] != glow) return 0;
    return 1;
}

// Zustand nullen: alle 28 Boxen gelten als noch nicht gesendet.
static inline void tlReset(TlState *st) {
    int i;
    if (st == NULL) return;
    st->built = 0;
    for (i = 0; i < TL_BOX_COUNT; i++) {
        st->boxIdx[i] = -1;
        st->lastCx[i] = 0.0f;
        st->lastCy[i] = 0.0f;
        st->lastCz[i] = TL_PARK_Z;
        st->lastHx[i] = TL_HX_CAR;
        st->lastHy[i] = TL_HY_CAR;
        st->lastHz[i] = TL_HZ_CAR;
        st->lastAx0x[i] = 1.0f;
        st->lastAx0y[i] = 0.0f;
        st->lastAx1x[i] = 0.0f;
        st->lastAx1y[i] = 1.0f;
        st->lastR[i] = TL_FRONT_R;
        st->lastG[i] = TL_FRONT_G;
        st->lastB[i] = TL_FRONT_B;
        st->lastGlow[i] = 0;
        st->lastValid[i] = 0;
    }
    st->lastGlowAmt = 0.0f;
    st->lastNight = 0;
    st->builtBoxes = 0;
    st->updateCalls = 0;
}

// Alle 28 Balken geparkt an den Host melden: je Slot ein Front-
// und ein Heckbalken am Ursprung unter Asphalt (z = -50 m) in
// den Massen seiner Slot-Art, Front warmweiss, Heck rot, glow 0.
// Rueckgabe = Zahl erfolgreich gebuchter Boxen (0 ohne Zustand
// oder Host). Die Bau-Ziele stehen danach im Dirty-Merker, ein
// erster Tag-Tick kostet deshalb exakt 0 Host-Aufrufe.
static inline int tlBuild(TlState *st, TlHost *host) {
    int slot;
    int built = 0;
    if (st == NULL) return 0;
    tlReset(st);
    if (host == NULL || host->addBox == NULL) return 0;
    for (slot = 0; slot < TL_VEHICLE_COUNT; slot++) {
        float hx, hy, hz, frontZ, rearZ;
        int frontBox = slot * 2;
        int rearBox = slot * 2 + 1;
        int fIdx, rIdx;
        tlSizesForKind(tlSlotDefaultKind(slot),
                       &hx, &hy, &hz, &frontZ, &rearZ);
        fIdx = host->addBox(host->ctx, 0.0f, 0.0f, TL_PARK_Z,
                            hx, hy, hz,
                            TL_FRONT_R, TL_FRONT_G, TL_FRONT_B, 0);
        rIdx = host->addBox(host->ctx, 0.0f, 0.0f, TL_PARK_Z,
                            hx, hy, hz,
                            TL_REAR_R, TL_REAR_G, TL_REAR_B, 0);
        st->boxIdx[frontBox] = fIdx;
        st->boxIdx[rearBox] = rIdx;
        if (fIdx >= 0) {
            built++;
            tlRemember(st, frontBox, 0.0f, 0.0f, TL_PARK_Z,
                       hx, hy, hz, 1.0f, 0.0f, 0.0f, 1.0f,
                       TL_FRONT_R, TL_FRONT_G, TL_FRONT_B, 0);
        }
        if (rIdx >= 0) {
            built++;
            tlRemember(st, rearBox, 0.0f, 0.0f, TL_PARK_Z,
                       hx, hy, hz, 1.0f, 0.0f, 0.0f, 1.0f,
                       TL_REAR_R, TL_REAR_G, TL_REAR_B, 0);
        }
    }
    st->builtBoxes = built;
    st->built = 1;
    return built;
}

// Bild-Schritt: je Alive-Slot Front- und Heckbalken aus der Pose
// fahren. poses darf NULL sein oder weniger als 14 Eintraege
// haben (fehlende Slots gelten als inaktiv). glowAmt 0..1 (NaN
// zaehlt als Tag). Rueckgabe = Host-Aufrufe in diesem Tick: nur
// Boxen, deren Ziel sich gegenueber dem Dirty-Merker geaendert
// hat, gehen raus; tagsueber im Beharrungszustand exakt 0.
static inline int tlTick(TlState *st, TlHost *host, const TlPose *poses,
                  int poseCount, float glowAmt) {
    float ga;
    int night;
    int slot;
    int calls = 0;
    if (st == NULL || st->built == 0) return 0;
    if (host == NULL || host->updateBox == NULL) return 0;
    ga = tlClampf(tlCleanFloat(glowAmt, 0.0f), 0.0f, 1.0f);
    night = (ga > TL_ON_THRESHOLD) ? 1 : 0;
    for (slot = 0; slot < TL_VEHICLE_COUNT; slot++) {
        TlPose pose;
        int kind;
        int active;
        float px, py;
        float hx, hy, hz, frontZ, rearZ;
        float cosY = 1.0f, sinY = 0.0f;
        float off;
        int part;
        pose.x = 0.0f;
        pose.y = 0.0f;
        pose.yaw = 0.0f;
        pose.halfLen = 0.0f;
        pose.active = 0;
        pose.kind = tlSlotDefaultKind(slot);
        if (poses != NULL && slot < poseCount) pose = poses[slot];
        kind = tlCleanKind(pose.kind);
        px = tlCleanFloat(pose.x, 0.0f);
        py = tlCleanFloat(pose.y, 0.0f);
        active = (night && pose.active) ? 1 : 0;
        tlSizesForKind(kind, &hx, &hy, &hz, &frontZ, &rearZ);
        if (active) {
            tlLutFromYaw(pose.yaw, &cosY, &sinY);
            off = tlPoseFrontOff(kind, pose.halfLen);
        } else {
            off = 0.0f;
        }
        for (part = 0; part < 2; part++) {
            int box = slot * 2 + part;
            int idx = st->boxIdx[box];
            float cx, cy, cz;
            float ax0x, ax0y, ax1x, ax1y;
            int r, g, b, glow;
            if (part == 0) {
                r = TL_FRONT_R; g = TL_FRONT_G; b = TL_FRONT_B;
            } else {
                r = TL_REAR_R; g = TL_REAR_G; b = TL_REAR_B;
            }
            if (active) {
                float dir = (part == 0) ? 1.0f : -1.0f;
                cx = px + dir * cosY * off;
                cy = py + dir * sinY * off;
                cz = (part == 0) ? frontZ : rearZ;
                ax0x = -sinY; ax0y = cosY;
                ax1x = cosY; ax1y = sinY;
                glow = 1;
            } else {
                cx = 0.0f;
                cy = 0.0f;
                cz = TL_PARK_Z;
                ax0x = 1.0f; ax0y = 0.0f;
                ax1x = 0.0f; ax1y = 1.0f;
                glow = 0;
            }
            if (idx < 0) continue;
            if (tlSameAsLast(st, box, cx, cy, cz, hx, hy, hz,
                             ax0x, ax0y, ax1x, ax1y, r, g, b, glow)) {
                continue;
            }
            if (host->updateBox(host->ctx, idx, cx, cy, cz,
                                hx, hy, hz, ax0x, ax0y, ax1x, ax1y,
                                r, g, b, glow)) {
                calls++;
                tlRemember(st, box, cx, cy, cz, hx, hy, hz,
                           ax0x, ax0y, ax1x, ax1y, r, g, b, glow);
            }
        }
    }
    st->lastGlowAmt = ga;
    st->lastNight = night;
    st->updateCalls += calls;
    return calls;
}

#endif // GTA_PS2_GFX_TRAFFIC_LIGHTS_H
