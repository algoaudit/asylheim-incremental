// PS2-Grafik-Pfeiler 13: Sichtbare 3D-Upgrade-Anbauteile am
// Heim-Bulli (PS2, EE, C++98, Zero Heap, kein STL, 0 wallCols).
// Beim Aufruegen waechst der eigene Heim-Bulli optisch mit: exakt
// 8 dynamische Boxen im Pool ab playerCpuStart (Pool-Wache:
// mindestens 12 freie Plaetze in cpuBoxes[3800], sonst bleibt das
// Modul aus). Alle Boxen bewegen sich O(1) in Bulli-Lokal-
// Koordinaten mit (bulliX, bulliY, bulliYaw); Vorwaerts/Kurs aus
// einer 64er-LUT (linear interpoliert), 0 Laufzeit-Winkelfunktionen.
//
// SLOT-TABELLE (Lokal: lf = vorwaerts ab Bulli-Mitte, lr = Seite
// mit rx=-sin(yaw), ry=cos(yaw) wie bulliSyncMesh in main_ps2.cpp;
// Bulli-Halbmassen 1:1-Skala echte 1:1-Masse: laengs 2,45 m,
// quer 1,00 m, Dach z 2,15; Frontlichter lf +2,35, lr +/-0,62, z 0,72):
//   [0] Dachgepaecktraeger (Stahl-Plattform, z 2,21, Unterkante buendig auf Dach 2,15):
//       sichtbar ab Cargo-Upgrade (bulliCargoLv) >= 1
//   [1] Vorratskiste A auf dem Dach (z 2,43, Unterkante auf Traeger 2,27):
//       sichtbar ab bulliCargoLv >= 1 ODER geladenen Vorraeten
//       (bulliCargo > 0)
//   [2] Vorratskiste B auf dem Dach (z 2,43, Unterkante auf Traeger 2,27):
//       sichtbar ab bulliCargoLv >= 2 ODER bulliCargo > 3
//   [3] Chrom-Frontrammschutz/Bullbar (lf +2,49 vor Front 2,45, z 0,62):
//       sichtbar ab Motor-Upgrade (bulliMotorLv) >= 1
//   [4] Twin-Auspuff-Endrohr quer am Heck (lf -2,49 am Heck -2,45, z 0,36):
//       sichtbar ab bulliMotorLv >= 1
//   [5] Dach-Warnbalken links (Amber 255,176,34, glow 1, lf +1,50,
//       lr -0,44, z 2,22, Unterkante buendig auf Dach 2,15): sichtbar ab bulliMotorLv >= 2 ODER
//       Tank-Upgrade (bulliTankLv) >= 2 ODER aktivem Bulli-Auftrag
//       (Host liefert hcIsActive()). Beim Fahren sanft
//       abwechselnd blinkend (0,9-s-Zyklus, Dreieck-Phase), im
//       Stand beide Seiten hell.
//   [6] Dach-Warnbalken rechts (wie [5], lr +0,44)
//   [7] Zusatz-Reservetank seitlich (lr +1,15, Innenseite buendig an Seite 1,00, z 0,70):
//       sichtbar ab bulliTankLv >= 1
// Noch nicht freigeschaltete Slots parken auf z = -50 (BU_PARK_Z).
// Der Tick vergleicht jede Soll-Pose mit der zuletzt gesendeten
// (Dirty-Flag je Slot im Zustand): ohne Bewegung/Aenderung 0
// Host-Aufrufe - im Beharrungszustand (kein Upgrade verbaut,
// Bulli steht) sind es exakt 0 Calls je Bild.
//
// HOST-VERTRAG wie in den Schwester-Modulen (gta_ps2_gfx_details.h):
//   addBox(cx, cy, cz, yaw, pitch, roll, hx, hy, hz, texId,
//          r, g, b, glow) legt eine Box an -> Handle >= 0 oder -1
//   updateRotBox(handle, cx, cy, cz, yaw, pitch, roll, r, g, b,
//          glow) setzt Mittelpunkt/Drehung/Farbe neu (Halbmasse
//          bleiben vom addBox; pitch/roll hier immer 0).
// Eine Wand-Kollision meldet dieses Modul NIE (0 wallCols): alle
// Teile sitzen am Bulli bzw. auf seinem Dach.
#ifndef GTA_PS2_GFX_BULLI_UPGRADES_H
#define GTA_PS2_GFX_BULLI_UPGRADES_H

#include <stddef.h>

#define BU_BOX_COUNT 8
#define BU_PARK_Z (-50.0f)
#define BU_POOL_MIN_FREE 12
#define BU_BEACON_R 255
#define BU_BEACON_G 176
#define BU_BEACON_B 34
#define BU_BEACON_DIM_R 110
#define BU_BEACON_DIM_G 76
#define BU_BEACON_DIM_B 20
#define BU_ROOF_Z_MIN 2.21f
#define BU_ROOF_Z_MAX 2.43f

// Slot-Arten (nur Doku/Tests; die Sichtbarkeit haengt am Slot).
#define BU_KIND_RACK 0
#define BU_KIND_CRATE 1
#define BU_KIND_BULLBAR 2
#define BU_KIND_EXHAUST 3
#define BU_KIND_BEACON 4
#define BU_KIND_TANK 5

// Kurs-LUT (Vorwaerts = (cos yaw, sin yaw) der Engine), x1000,
// 64 Schritte je Vollkreis. Ersetzt die Winkelfunktionen beim
// Poseieren der 8 Anbauteile je Bild.
static const int kBulliUpCos[64] = {
    1000, 995, 981, 957, 924, 882, 831, 773,
     707, 634, 556, 471, 383, 290, 195,  98,
       0, -98,-195,-290,-383,-471,-556,-634,
    -707,-773,-831,-882,-924,-957,-981,-995,
   -1000,-995,-981,-957,-924,-882,-831,-773,
    -707,-634,-556,-471,-383,-290,-195, -98,
       0,  98, 195, 290, 383, 471, 556, 634,
     707, 773, 831, 882, 924, 957, 981, 995
};
static const int kBulliUpSin[64] = {
       0,  98, 195, 290, 383, 471, 556, 634,
     707, 773, 831, 882, 924, 957, 981, 995,
    1000, 995, 981, 957, 924, 882, 831, 773,
     707, 634, 556, 471, 383, 290, 195,  98,
       0, -98,-195,-290,-383,-471,-556,-634,
    -707,-773,-831,-882,-924,-957,-981,-995,
   -1000,-995,-981,-957,-924,-882,-831,-773,
    -707,-634,-556,-471,-383,-290,-195, -98
};

// Ein Anbauteil: Bulli-Lokalversatz (lf vorwaerts, lr seitlich),
// Hoehe z (Welt), Halbmassen wie CpuBox/poseWeaponBox, Grundfarbe.
struct BulliUpSlotDef {
    float lf; float lr; float z;
    float hx; float hy; float hz;
    int r; int g; int b; int glow; int kind;
};

// Feste Layout-Tabelle aller 8 Slots (siehe Kopfkommentar).
// Dach-Slots [0..2] liegen mit ihren Mittelpunkten im Band 1:1-Skala Dach 2,15:
// z 2,21..2,43. Traeger-Unterkante 2,15 gleich Dach, Kisten-Unterkante 2,27 gleich Traeger-Oberkante.
static const BulliUpSlotDef kBulliUpSlot[BU_BOX_COUNT] = {
    /* [0] Dachgepaecktraeger */ {-0.20f,  0.00f, 2.21f, 1.15f, 0.82f, 0.06f,  72,  76,  84, 0, BU_KIND_RACK},
    /* [1] Vorratskiste A     */ { 0.40f, -0.38f, 2.43f, 0.40f, 0.32f, 0.16f, 158, 118,  72, 0, BU_KIND_CRATE},
    /* [2] Vorratskiste B     */ { 0.40f,  0.38f, 2.43f, 0.40f, 0.32f, 0.16f, 104, 112,  70, 0, BU_KIND_CRATE},
    /* [3] Chrom-Bullbar      */ { 2.49f,  0.00f, 0.62f, 0.08f, 0.90f, 0.32f, 198, 206, 216, 0, BU_KIND_BULLBAR},
    /* [4] Twin-Auspuff       */ {-2.49f,  0.00f, 0.36f, 0.10f, 0.60f, 0.08f, 126, 130, 136, 0, BU_KIND_EXHAUST},
    /* [5] Warnbalken links   */ { 1.50f, -0.44f, 2.22f, 0.15f, 0.36f, 0.07f, BU_BEACON_R, BU_BEACON_G, BU_BEACON_B, 1, BU_KIND_BEACON},
    /* [6] Warnbalken rechts  */ { 1.50f,  0.44f, 2.22f, 0.15f, 0.36f, 0.07f, BU_BEACON_R, BU_BEACON_G, BU_BEACON_B, 1, BU_KIND_BEACON},
    /* [7] Zusatz-Reservetank */ {-0.25f,  1.15f, 0.70f, 0.80f, 0.15f, 0.27f, 166,  60,  40, 0, BU_KIND_TANK}
};

struct BulliUpHost {
    virtual ~BulliUpHost() {}
    virtual int addBox(float cx, float cy, float cz,
                       float yaw, float pitch, float roll,
                       float hx, float hy, float hz,
                       int texId, int r, int g, int b, int glow) = 0;
    virtual void updateRotBox(int handle,
                              float cx, float cy, float cz,
                              float yaw, float pitch, float roll,
                              int r, int g, int b, int glow) = 0;
protected:
    BulliUpHost() {}
private:
    BulliUpHost(const BulliUpHost &);
    BulliUpHost &operator=(const BulliUpHost &);
};

// Eingaben eines Bilds (Host fuellt aus den Bulli-Globalen).
struct BulliUpInput {
    float bulliX; float bulliY; float bulliYaw;
    float bulliSpeed;      // vorzeichenbehaftet (Engine), Betrag zaehlt
    int driving;           // 1 = Spieler faehrt den Bulli
    int cargoLv;           // bulliCargoLv 0..3 (wird geklemmt)
    int tankLv;            // bulliTankLv 0..3
    int motorLv;           // bulliMotorLv 0..3
    int bulliCargo;        // geladene Vorratskisten (>= 0)
    int contractActive;    // 1 = aktiver Bulli-Auftrag (hcIsActive)
};

// Eine Soll-Pose in Welt-Koordinaten (Host kopiert 1:1 in seine
// CpuBox). Unsichtbare Posen sind auf z BU_PARK_Z geparkt.
struct BulliUpPose {
    float x; float y; float z; float yaw;
    float hx; float hy; float hz;
    int visible;
    int r; int g; int b;
    int glow;
};

// Kleiner Zustandsblock (kein Heap): Box-Handles, zuletzt
// gesendete Posen (Dirty-Vergleich) und die Blinkphase.
struct BulliUpState {
    int handle[BU_BOX_COUNT];
    int built;
    int hasPose;
    BulliUpPose last[BU_BOX_COUNT];
    float beaconPhase;     // 0..1, Dreieck-Blinken beim Fahren
};

static inline int bulliUpClampLv(int v) {
    return v < 0 ? 0 : (v > 3 ? 3 : v);
}
static inline float bulliUpClampf(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}
static inline float bulliUpFinite(float v, float fallback) {
    return (v == v) ? v : fallback; // NaN-Wache (v != v nur bei NaN)
}

// Kurs-LUT: Vorwaerts (cos, sin) zu einem Yaw (Engine-Konvention
// fx = cos yaw, fy = sin yaw). Linear zwischen den 64 Stuetz-
// stellen interpoliert; NaN-Yaw faellt auf 0 (Ost) zurueck.
static inline void bulliUpHeadingCosSin(float yaw, float *outC, float *outS) {
    float t = bulliUpFinite(yaw, 0.0f) * 10.18591636f; // 64 / (2*pi)
    int i = (int)t;
    float frac;
    if ((float)i > t) i -= 1; // floor fuer negative Yaws
    frac = t - (float)i;
    i = i & 63;
    int j = (i + 1) & 63;
    int c0 = kBulliUpCos[i], c1 = kBulliUpCos[j];
    int s0 = kBulliUpSin[i], s1 = kBulliUpSin[j];
    int ci = c0 + (int)((float)(c1 - c0) * frac + 0.5f);
    int si = s0 + (int)((float)(s1 - s0) * frac + 0.5f);
    if (outC != NULL) *outC = (float)ci * 0.001f;
    if (outS != NULL) *outS = (float)si * 0.001f;
}

// Sichtbarkeit je Slot aus den Eingaben (Regeln im Kopf dieses
// Headers). Ungueltiger Slot oder NULL-Eingabe: nicht sichtbar.
static inline int bulliUpSlotVisible(int slot, const BulliUpInput *in) {
    int cargoLv, tankLv, motorLv, cargo;
    if (in == NULL) return 0;
    cargoLv = bulliUpClampLv(in->cargoLv);
    tankLv = bulliUpClampLv(in->tankLv);
    motorLv = bulliUpClampLv(in->motorLv);
    cargo = in->bulliCargo < 0 ? 0 : in->bulliCargo;
    switch (slot) {
        case 0: return cargoLv >= 1 ? 1 : 0;
        case 1: return (cargoLv >= 1 || cargo > 0) ? 1 : 0;
        case 2: return (cargoLv >= 2 || cargo > 3) ? 1 : 0;
        case 3: return motorLv >= 1 ? 1 : 0;
        case 4: return motorLv >= 1 ? 1 : 0;
        case 5: return (motorLv >= 2 || tankLv >= 2
                        || in->contractActive != 0) ? 1 : 0;
        case 6: return (motorLv >= 2 || tankLv >= 2
                        || in->contractActive != 0) ? 1 : 0;
        case 7: return tankLv >= 1 ? 1 : 0;
        default: return 0;
    }
}

// Kanonische Park-Pose eines Slots (x/y 0, z BU_PARK_Z, Slot-
// Halbmassen und Grundfarbe): der Dirty-Vergleich im Tick sieht
// zwei Park-Zustaende als identisch, also 0 Host-Calls steady.
static inline void bulliUpParkPose(int slot, BulliUpPose *p) {
    const BulliUpSlotDef *d = &kBulliUpSlot[slot];
    p->x = 0.0f; p->y = 0.0f; p->z = BU_PARK_Z; p->yaw = 0.0f;
    p->hx = d->hx; p->hy = d->hy; p->hz = d->hz;
    p->visible = 0;
    p->r = d->r; p->g = d->g; p->b = d->b; p->glow = d->glow;
}

// Amber-Mischung fuer eine Helligkeit 0..1 (dim -> hell, je Kanal
// gerundet-geklemmt auf 0..255).
static inline void bulliUpBeaconRgb(float bright01, int *outR, int *outG,
                             int *outB) {
    float t = bulliUpClampf(bulliUpFinite(bright01, 1.0f), 0.0f, 1.0f);
    int r = BU_BEACON_DIM_R + (int)((float)(BU_BEACON_R - BU_BEACON_DIM_R) * t + 0.5f);
    int g = BU_BEACON_DIM_G + (int)((float)(BU_BEACON_G - BU_BEACON_DIM_G) * t + 0.5f);
    int b = BU_BEACON_DIM_B + (int)((float)(BU_BEACON_B - BU_BEACON_DIM_B) * t + 0.5f);
    if (outR != NULL) *outR = r < 0 ? 0 : (r > 255 ? 255 : r);
    if (outG != NULL) *outG = g < 0 ? 0 : (g > 255 ? 255 : g);
    if (outB != NULL) *outB = b < 0 ? 0 : (b > 255 ? 255 : b);
}

// Alle 8 Soll-Posen eines Bilds in fester Slot-Reihenfolge.
// Reine Wert-Arithmetik (kein Zeichnen, kein Host): der Host
// kopiert die Posen 1:1 in seine CpuBoxen. Unsichtbare Slots
// sind auf BU_PARK_Z geparkt. beaconPhase 0..1 (Werte ausser-
// halb fallen auf 0 zurueck): beim Fahren Dreieck-Blinken
// (links = Dreieck, rechts = Gegenphase), im Stand beide hell.
// NULL-Eingabe oder NULL-Puffer: alle Slots geparkt bzw. No-Op.
static inline void bulliUpComputePoses(const BulliUpInput *in,
                                float beaconPhase,
                                BulliUpPose poses[BU_BOX_COUNT]) {
    int i;
    float bx, by, yaw, c, s, rx, ry, phase, leftT, rightT;
    if (poses == NULL) return;
    for (i = 0; i < BU_BOX_COUNT; i++)
        bulliUpParkPose(i, &poses[i]);
    if (in == NULL) return;
    bx = bulliUpFinite(in->bulliX, 0.0f);
    by = bulliUpFinite(in->bulliY, 0.0f);
    yaw = bulliUpFinite(in->bulliYaw, 0.0f);
    bulliUpHeadingCosSin(yaw, &c, &s);
    rx = -s; ry = c; // Seitenbasis wie bulliSyncMesh
    phase = bulliUpFinite(beaconPhase, 0.0f);
    if (phase < 0.0f || phase >= 1.0f) phase = 0.0f;
    if (in->driving != 0) {
        leftT = phase < 0.5f ? phase * 2.0f : 2.0f - phase * 2.0f;
        rightT = 1.0f - leftT;
    } else {
        leftT = 1.0f; rightT = 1.0f; // Stand: durchgehend hell
    }
    for (i = 0; i < BU_BOX_COUNT; i++) {
        const BulliUpSlotDef *d;
        BulliUpPose *p;
        if (!bulliUpSlotVisible(i, in)) continue;
        d = &kBulliUpSlot[i];
        p = &poses[i];
        p->x = bx + c * d->lf + rx * d->lr;
        p->y = by + s * d->lf + ry * d->lr;
        p->z = d->z;
        p->yaw = yaw;
        p->hx = d->hx; p->hy = d->hy; p->hz = d->hz;
        p->visible = 1;
        p->r = d->r; p->g = d->g; p->b = d->b; p->glow = d->glow;
        if (i == 5) {
            bulliUpBeaconRgb(leftT, &p->r, &p->g, &p->b);
            p->glow = 1;
        } else if (i == 6) {
            bulliUpBeaconRgb(rightT, &p->r, &p->g, &p->b);
            p->glow = 1;
        }
    }
}

// Zustand auf Anfangswerte zuruecksetzen (Handles auf -1,
// keine Pose gesendet, Blinkphase 0).
static inline void bulliUpReset(BulliUpState *st) {
    int i;
    if (st == NULL) return;
    for (i = 0; i < BU_BOX_COUNT; i++) {
        st->handle[i] = -1;
        bulliUpParkPose(i, &st->last[i]);
    }
    st->built = 0;
    st->hasPose = 1; // Park-Posen gelten als bereits gesendet
    st->beaconPhase = 0.0f;
}

// Die 8 Anbauteile beim Weltaufbau im dynamischen Pool anlegen
// (nach dem Spieler-Block aufrufen, Index >= playerCpuStart),
// zunaechst alle geparkt auf BU_PARK_Z. Rueckgabe ist die Zahl
// der angelegten Boxen (8, oder weniger bei vollem Host-Pool).
static inline int bulliUpBuild(BulliUpState *st, BulliUpHost *host) {
    int i;
    int made = 0;
    if (st == NULL || host == NULL) return 0;
    bulliUpReset(st);
    for (i = 0; i < BU_BOX_COUNT; i++) {
        const BulliUpSlotDef *d = &kBulliUpSlot[i];
        st->handle[i] = host->addBox(0.0f, 0.0f, BU_PARK_Z, 0.0f, 0.0f,
                                     0.0f, d->hx, d->hy, d->hz, -1,
                                     d->r, d->g, d->b, d->glow);
        if (st->handle[i] >= 0) made++;
    }
    st->built = made > 0 ? 1 : 0;
    return made;
}

// Zwei Posen gleich? (Position/Gier mit Epsilon, Rest exakt.)
static inline int bulliUpPoseEqual(const BulliUpPose *a, const BulliUpPose *b) {
    float dx, dy, dz, dyaw;
    if (a->visible != b->visible) return 0;
    if (a->r != b->r || a->g != b->g || a->b != b->b) return 0;
    if (a->glow != b->glow) return 0;
    dx = a->x - b->x; if (dx < 0.0f) dx = -dx;
    dy = a->y - b->y; if (dy < 0.0f) dy = -dy;
    dz = a->z - b->z; if (dz < 0.0f) dz = -dz;
    dyaw = a->yaw - b->yaw; if (dyaw < 0.0f) dyaw = -dyaw;
    if (dx > 0.0001f || dy > 0.0001f || dz > 0.0001f) return 0;
    if (dyaw > 0.000001f) return 0;
    return 1;
}

// Tick je Bild: Blinkphase fortschreiben (nur wenn der Balken
// sichtbar ist, gefahren wird und der Bulli rollt; Zyklus 0,9 s),
// Soll-Posen rechnen und nur geaenderte Slots an den Host melden
// (Dirty-Flag). Rueckgabe ist die Zahl der updateRotBox-Aufrufe:
// 0 im Beharrungszustand (kein Upgrade verbaut und Bulli steht,
// oder alle Upgrades verbaut und nichts bewegt sich).
// NULL-Zustand/Host oder nicht gebaut: stumme No-Op (0).
static inline int bulliUpTick(BulliUpState *st, BulliUpHost *host,
                       const BulliUpInput *in, float dt) {
    BulliUpPose want[BU_BOX_COUNT];
    float step, ph;
    int i;
    int calls = 0;
    if (st == NULL || host == NULL || st->built == 0) return 0;
    step = bulliUpFinite(dt, 0.0f);
    if (step < 0.0f) step = 0.0f;
    if (step > 0.1f) step = 0.1f;
    if (in != NULL && in->driving != 0
        && (bulliUpSlotVisible(5, in) || bulliUpSlotVisible(6, in))) {
        float sp = bulliUpFinite(in->bulliSpeed, 0.0f);
        if (sp < 0.0f) sp = -sp;
        if (sp > 0.05f) {
            ph = st->beaconPhase + step * 1.1111112f; // 1 / 0,9 s
            while (ph >= 1.0f) ph -= 1.0f;
            if (ph < 0.0f) ph = 0.0f;
            st->beaconPhase = ph;
        }
    }
    bulliUpComputePoses(in, st->beaconPhase, want);
    for (i = 0; i < BU_BOX_COUNT; i++) {
        if (st->handle[i] < 0) continue;
        if (st->hasPose && bulliUpPoseEqual(&st->last[i], &want[i]))
            continue;
        host->updateRotBox(st->handle[i], want[i].x, want[i].y,
                           want[i].z, want[i].yaw, 0.0f, 0.0f,
                           want[i].r, want[i].g, want[i].b,
                           want[i].glow);
        st->last[i] = want[i];
        calls++;
    }
    st->hasPose = 1;
    return calls;
}

#endif // GTA_PS2_GFX_BULLI_UPGRADES_H
