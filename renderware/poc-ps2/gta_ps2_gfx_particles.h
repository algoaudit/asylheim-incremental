// PS2-Grafik-Pfeiler 4: dynamische Bulli-Auspuff-/Reifenstaub-
// Partikel und warme Abend-Gluehwuermchen fuer die PS2-Engine.
// Reines C++98 (ee-g++ 3.2.3), kein Heap, kein STL, keine
// Laufzeit-Trigonometrie: alle Richtungen und Bahnen kommen
// aus einer festen 64er-Sinus-LUT (der Kosinus ist der um 16
// Schritte versetzte Sinus). Deterministisch, NaN-sicher,
// dt wird auf [0, 0.1] geklemmt.
//
// Budget (50-FPS-Garantie): exakt 16 dynamische CpuBox-Slots,
// 0 wallCols (Partikel sind keine Weltgeometrie), unter
// 0,10 ms je Bild. Pro Slot ein Dirty-Vergleich in O(1):
// unveraenderte geparkte Boxen kosten 0 Host-Aufrufe.
//
// Slots 0..7 (Bulli): weiche helle Auspuff-Woelkchen
// (185,190,198), spawned alle 0,14 s direkt hinter dem Heck,
// wenn gefahren wird und |Speed| > 1,2 m/s. Halbmaass waechst
// von 0,10 m auf 0,28 m, z steigt mit 0,9 m/s, Leben 0,75 s.
// Bei |Speed| > 7,0 m/s kommen alle 0,28 s zusaetzlich dezente
// Staub-Woelkchen (160,152,138) hinter den Hinterraedern dazu.
// Abgelaufene oder nie gestartete Slots parken bei z = -50.
//
// Slots 8..15 (Gluehwuermchen): draussen (!inInterior) und bei
// Daemmerung/Nacht (glowAmt > 0,25) schweben 8 winzige
// warmgoldene Funken (255,226,120, glow = 1, Halbmass 0,07 m)
// in sanften Achterbahnen um den Spieler bzw. LAB-Hof,
// z immer im Band 1,2..2,8 m. Tagsueber oder drin geparkt
// alle auf z = -50 (0 Host-Aufrufe im Beharrungszustand).
//
// Host-Vertrag (Adapter in main_ps2.cpp): addBox meldet eine
// achsparallele Box mit Mittelpunkt und Halbmassen in reiner
// Farbe und gibt den stabilen Box-Index zurueck;
// updateBox setzt Mittelpunkt, Halbmass, Farbe und glow
// einer gemeldeten Box neu (1 = ok). Empfohlener Adapter:
// appendCpuBox plus direkte cpuBoxes-Felder.
#ifndef GTA_PS2_GFX_PARTICLES_H
#define GTA_PS2_GFX_PARTICLES_H

#include <stddef.h>

#define GP_PARTICLE_COUNT 16
#define GP_BULLI_COUNT 8
#define GP_FIREFLY_COUNT 8
#define GP_PARK_Z (-50.0f)
#define GP_SPAWN_INTERVAL 0.14f
#define GP_DUST_INTERVAL 0.28f
#define GP_PARTICLE_LIFE 0.75f
#define GP_EXHAUST_RISE 0.9f
#define GP_DUST_RISE 0.5f
#define GP_EXHAUST_START_HALF 0.10f
#define GP_EXHAUST_MAX_HALF 0.28f
#define GP_DUST_START_HALF 0.12f
#define GP_DUST_MAX_HALF 0.22f
#define GP_EXHAUST_R 185
#define GP_EXHAUST_G 190
#define GP_EXHAUST_B 198
#define GP_DUST_R 160
#define GP_DUST_G 152
#define GP_DUST_B 138
#define GP_FIREFLY_R 255
#define GP_FIREFLY_G 226
#define GP_FIREFLY_B 120
#define GP_FIREFLY_HALF 0.07f
#define GP_FIREFLY_GLOW_MIN 0.25f
#define GP_FIREFLY_Z_MID 2.0f
#define GP_FIREFLY_Z_AMP 0.8f
#define GP_KIND_EXHAUST 0
#define GP_KIND_DUST 1

// 64er-Sinus-LUT (sin(2*pi*i/64)); Kosinus = Eintrag i+16.
static const float kGpSinLut[64] = {
    0.000000f, 0.098017f, 0.195090f, 0.290285f, 0.382683f, 0.471397f,
    0.555570f, 0.634393f, 0.707107f, 0.773010f, 0.831470f, 0.881921f,
    0.923880f, 0.956940f, 0.980785f, 0.995185f, 1.000000f, 0.995185f,
    0.980785f, 0.956940f, 0.923880f, 0.881921f, 0.831470f, 0.773010f,
    0.707107f, 0.634393f, 0.555570f, 0.471397f, 0.382683f, 0.290285f,
    0.195090f, 0.098017f, 0.000000f, -0.098017f, -0.195090f, -0.290285f,
    -0.382683f, -0.471397f, -0.555570f, -0.634393f, -0.707107f, -0.773010f,
    -0.831470f, -0.881921f, -0.923880f, -0.956940f, -0.980785f, -0.995185f,
    -1.000000f, -0.995185f, -0.980785f, -0.956940f, -0.923880f, -0.881921f,
    -0.831470f, -0.773010f, -0.707107f, -0.634393f, -0.555570f, -0.471397f,
    -0.382683f, -0.290285f, -0.195090f, -0.098017f
};

// Gluehwuermchen-Offsets und Radien um die Hofmitte (Meter).
static const float kGpFireflyOffX[GP_FIREFLY_COUNT] = {
    -2.5f, -1.2f, 0.0f, 1.4f, 2.6f, -0.7f, 0.8f, -1.9f
};
static const float kGpFireflyOffY[GP_FIREFLY_COUNT] = {
    -1.5f, 1.8f, -2.2f, 0.6f, 1.2f, -2.6f, -1.0f, 2.2f
};
static const float kGpFireflyRadX[GP_FIREFLY_COUNT] = {
    2.2f, 1.6f, 2.8f, 1.9f, 2.5f, 1.4f, 2.0f, 1.7f
};
static const float kGpFireflyRadY[GP_FIREFLY_COUNT] = {
    1.6f, 2.0f, 1.5f, 2.4f, 1.8f, 2.2f, 1.3f, 2.1f
};
static const float kGpFireflySpeed[GP_FIREFLY_COUNT] = {
    1.00f, 0.85f, 1.15f, 0.90f, 1.25f, 0.80f, 1.05f, 0.95f
};

// Host-Rueckrufe (siehe Kopf). ctx wird unveraendert durchgereicht.
typedef int (*GpAddBoxFn)(void *ctx, float cx, float cy, float cz,
                          float hx, float hy, float hz,
                          int r, int g, int b, int glow);
typedef int (*GpUpdateBoxFn)(void *ctx, int idx, float cx, float cy,
                             float cz, float hx, float hy, float hz,
                             int r, int g, int b, int glow);

struct GpHost {
    GpAddBoxFn addBox;
    GpUpdateBoxFn updateBox;
    void *ctx;
};

// Laufzustand: gebaute Box-Indizes, Bulli-Partikel (Leben,
// Art, Wachstum), Gluehwuermchen-Phasen (LUT-Schritte 0..64),
// zuletzt gesendete Werte je Slot (Dirty-Vergleich) und
// ehrliche Zaehler fuer Test und Diagnose.
struct GpState {
    int built;
    int boxIdx[GP_PARTICLE_COUNT];
    float px[GP_BULLI_COUNT];
    float py[GP_BULLI_COUNT];
    float pz[GP_BULLI_COUNT];
    float pHalf[GP_BULLI_COUNT];
    float pLife[GP_BULLI_COUNT];
    float pMaxLife[GP_BULLI_COUNT];
    int pActive[GP_BULLI_COUNT];
    int pKind[GP_BULLI_COUNT];
    float spawnTimer;
    float dustTimer;
    int nextSlot;
    int dustSide;
    float flyPhase[GP_FIREFLY_COUNT];
    float lastX[GP_PARTICLE_COUNT];
    float lastY[GP_PARTICLE_COUNT];
    float lastZ[GP_PARTICLE_COUNT];
    float lastH[GP_PARTICLE_COUNT];
    int lastR[GP_PARTICLE_COUNT];
    int lastG[GP_PARTICLE_COUNT];
    int lastB[GP_PARTICLE_COUNT];
    int lastGlow[GP_PARTICLE_COUNT];
    int lastValid[GP_PARTICLE_COUNT];
    int builtBoxes;
    int addCalls;
    int updateCalls;
};

static inline float gpCleanDt(float dt) {
    if (dt != dt) return 0.0f; // NaN
    if (dt < 0.0f) return 0.0f;
    if (dt > 0.1f) return 0.1f;
    return dt;
}

static inline float gpClean01(float v) {
    if (v != v) return 0.0f; // NaN
    if (v < 0.0f) return 0.0f;
    if (v > 1.0f) return 1.0f;
    return v;
}

static inline float gpCleanPos(float v) {
    if (v != v) return 0.0f; // NaN
    return v;
}

static inline float gpAbsF(float v) {
    return v < 0.0f ? -v : v;
}

// Yaw (Host-Konvention: vorwaerts = (cos, sin)) auf einen
// LUT-Index 0..63 bringen; NaN zaehlt als 0.
static inline int gpYawToIdx(float yaw) {
    float y = gpCleanPos(yaw);
    int guard = 0;
    while (y >= 6.2831853f && guard < 128) {
        y -= 6.2831853f;
        guard++;
    }
    while (y < 0.0f && guard < 256) {
        y += 6.2831853f;
        guard++;
    }
    if (y < 0.0f) y = 0.0f;
    if (y >= 6.2831853f) y = 0.0f;
    return ((int)(y * 10.1859164f + 0.5f)) & 63;
}

// Einen Slot nur dann an den Host melden, wenn sich ein
// gesendeter Wert seit dem letzten Senden wirklich geaendert
// hat (Dirty-Flag je Slot). Rueckgabe 1 = gesendet.
static inline int gpSendSlot(GpState *st, GpHost *host, int slot,
                      float cx, float cy, float cz, float half,
                      int r, int g, int b, int glow) {
    int idx;
    if (st == NULL || host == NULL || host->updateBox == NULL) return 0;
    if (slot < 0 || slot >= GP_PARTICLE_COUNT) return 0;
    idx = st->boxIdx[slot];
    if (idx < 0) return 0;
    if (st->lastValid[slot]
        && st->lastX[slot] == cx && st->lastY[slot] == cy
        && st->lastZ[slot] == cz && st->lastH[slot] == half
        && st->lastR[slot] == r && st->lastG[slot] == g
        && st->lastB[slot] == b && st->lastGlow[slot] == glow) {
        return 0;
    }
    if (!host->updateBox(host->ctx, idx, cx, cy, cz,
                         half, half, half, r, g, b, glow)) {
        return 0;
    }
    st->lastX[slot] = cx;
    st->lastY[slot] = cy;
    st->lastZ[slot] = cz;
    st->lastH[slot] = half;
    st->lastR[slot] = r;
    st->lastG[slot] = g;
    st->lastB[slot] = b;
    st->lastGlow[slot] = glow;
    st->lastValid[slot] = 1;
    st->updateCalls++;
    return 1;
}

static inline int gpParkBulliSlot(GpState *st, GpHost *host, int slot) {
    return gpSendSlot(st, host, slot, 0.0f, 0.0f, GP_PARK_Z,
               GP_EXHAUST_START_HALF,
               GP_EXHAUST_R, GP_EXHAUST_G, GP_EXHAUST_B, 0);
}

static inline int gpParkFlySlot(GpState *st, GpHost *host, int fly) {
    return gpSendSlot(st, host, GP_BULLI_COUNT + fly, 0.0f, 0.0f, GP_PARK_Z,
               GP_FIREFLY_HALF,
               GP_FIREFLY_R, GP_FIREFLY_G, GP_FIREFLY_B, 0);
}

// Zustand nullen: alle Partikel inaktiv, Phasen gestaffelt.
static inline void gpReset(GpState *st) {
    int i;
    if (st == NULL) return;
    st->built = 0;
    for (i = 0; i < GP_PARTICLE_COUNT; i++) {
        st->boxIdx[i] = -1;
        st->lastX[i] = 0.0f;
        st->lastY[i] = 0.0f;
        st->lastZ[i] = GP_PARK_Z;
        st->lastH[i] = 0.0f;
        st->lastR[i] = 0;
        st->lastG[i] = 0;
        st->lastB[i] = 0;
        st->lastGlow[i] = 0;
        st->lastValid[i] = 0;
    }
    for (i = 0; i < GP_BULLI_COUNT; i++) {
        st->px[i] = 0.0f;
        st->py[i] = 0.0f;
        st->pz[i] = GP_PARK_Z;
        st->pHalf[i] = GP_EXHAUST_START_HALF;
        st->pLife[i] = 0.0f;
        st->pMaxLife[i] = GP_PARTICLE_LIFE;
        st->pActive[i] = 0;
        st->pKind[i] = GP_KIND_EXHAUST;
    }
    for (i = 0; i < GP_FIREFLY_COUNT; i++) {
        st->flyPhase[i] = (float)(i * 8);
    }
    st->spawnTimer = 0.0f;
    st->dustTimer = 0.0f;
    st->nextSlot = 0;
    st->dustSide = 0;
    st->builtBoxes = 0;
    st->addCalls = 0;
    st->updateCalls = 0;
}

// Alle 16 Slots geparkt (z = -50) an den Host melden: genau
// eine addBox je Slot, keine Wandkollisionen. Der Park-Stand
// wird als letztes Gesendetes festgehalten, damit der erste
// inaktive Tick garantiert 0 updateBox-Aufrufe kostet.
// Rueckgabe = Zahl erfolgreich gebuchter Boxen.
static inline int gpBuild(GpState *st, GpHost *host) {
    int i;
    int built = 0;
    if (st == NULL) return 0;
    gpReset(st);
    if (host == NULL || host->addBox == NULL) return 0;
    for (i = 0; i < GP_BULLI_COUNT; i++) {
        int idx = host->addBox(host->ctx, 0.0f, 0.0f, GP_PARK_Z,
                               GP_EXHAUST_START_HALF, GP_EXHAUST_START_HALF,
                               GP_EXHAUST_START_HALF,
                               GP_EXHAUST_R, GP_EXHAUST_G, GP_EXHAUST_B, 0);
        st->addCalls++;
        st->boxIdx[i] = idx;
        if (idx >= 0) {
            built++;
            st->lastX[i] = 0.0f;
            st->lastY[i] = 0.0f;
            st->lastZ[i] = GP_PARK_Z;
            st->lastH[i] = GP_EXHAUST_START_HALF;
            st->lastR[i] = GP_EXHAUST_R;
            st->lastG[i] = GP_EXHAUST_G;
            st->lastB[i] = GP_EXHAUST_B;
            st->lastGlow[i] = 0;
            st->lastValid[i] = 1;
        }
    }
    for (i = 0; i < GP_FIREFLY_COUNT; i++) {
        int slot = GP_BULLI_COUNT + i;
        int idx = host->addBox(host->ctx, 0.0f, 0.0f, GP_PARK_Z,
                               GP_FIREFLY_HALF, GP_FIREFLY_HALF,
                               GP_FIREFLY_HALF,
                               GP_FIREFLY_R, GP_FIREFLY_G, GP_FIREFLY_B, 0);
        st->addCalls++;
        st->boxIdx[slot] = idx;
        if (idx >= 0) {
            built++;
            st->lastX[slot] = 0.0f;
            st->lastY[slot] = 0.0f;
            st->lastZ[slot] = GP_PARK_Z;
            st->lastH[slot] = GP_FIREFLY_HALF;
            st->lastR[slot] = GP_FIREFLY_R;
            st->lastG[slot] = GP_FIREFLY_G;
            st->lastB[slot] = GP_FIREFLY_B;
            st->lastGlow[slot] = 0;
            st->lastValid[slot] = 1;
        }
    }
    st->builtBoxes = built;
    st->built = 1;
    return built;
}

static inline int gpBulliActiveCount(const GpState *st) {
    int i;
    int n = 0;
    if (st == NULL) return 0;
    for (i = 0; i < GP_BULLI_COUNT; i++) {
        if (st->pActive[i]) n++;
    }
    return n;
}

// Gluehwuermchen-Zeit? Draussen und glowAmt ueber der Schwelle.
static inline int gpFireflyTime(float glowAmt, int inInterior) {
    if (inInterior) return 0;
    return gpClean01(glowAmt) > GP_FIREFLY_GLOW_MIN ? 1 : 0;
}

static inline void gpSpawnParticle(GpState *st, int kind,
                            float x, float y, float z) {
    int slot = st->nextSlot;
    st->nextSlot = (st->nextSlot + 1) & (GP_BULLI_COUNT - 1);
    st->px[slot] = x;
    st->py[slot] = y;
    st->pz[slot] = z;
    st->pKind[slot] = kind;
    st->pLife[slot] = GP_PARTICLE_LIFE;
    st->pMaxLife[slot] = GP_PARTICLE_LIFE;
    st->pHalf[slot] = (kind == GP_KIND_DUST)
        ? GP_DUST_START_HALF : GP_EXHAUST_START_HALF;
    st->pActive[slot] = 1;
}

// Bild-Schritt. bulliX/Y/Yaw/Speed und die Hofmitte
// (centerX/Y = Spieler- bzw. Bulli-Stand in der Welt) liefert
// der Host; inInterior = 1 im Innenraum. Liefert die Zahl der
// updateBox-Aufrufe dieses Ticks (0 im Stillstand).
static inline int gpTick(GpState *st, GpHost *host, float dt,
                  int drivingBulli, float bulliX, float bulliY,
                  float bulliYaw, float bulliSpeed,
                  float centerX, float centerY,
                  float glowAmt, int inInterior) {
    float step = gpCleanDt(dt);
    float bx = gpCleanPos(bulliX);
    float by = gpCleanPos(bulliY);
    float speed = gpCleanPos(bulliSpeed);
    float absSpeed = gpAbsF(speed);
    float cx = gpCleanPos(centerX);
    float cy = gpCleanPos(centerY);
    int sent = 0;
    int i;

    if (st == NULL || st->built == 0) return 0;
    if (host == NULL || host->updateBox == NULL) return 0;

    // --- Bulli-Auspuff und Brems-/Speed-Staub ---
    if (drivingBulli && absSpeed > 1.2f) {
        int yawIdx = gpYawToIdx(bulliYaw);
        float fx = kGpSinLut[(yawIdx + 16) & 63]; // cos(yaw)
        float fy = kGpSinLut[yawIdx];             // sin(yaw)
        float rx = fy;                            // rechts: (sin, -cos)
        float ry = -fx;
        st->spawnTimer += step;
        while (st->spawnTimer >= GP_SPAWN_INTERVAL) {
            st->spawnTimer -= GP_SPAWN_INTERVAL;
            // Direkt hinter dem Heck (1,95 m zurueck, zum
            // Auspuff hin 0,62 m versetzt), Hoehe 0,32 m.
            gpSpawnParticle(st, GP_KIND_EXHAUST,
                            bx - fx * 1.95f + rx * 0.62f,
                            by - fy * 1.95f + ry * 0.62f,
                            0.32f);
        }
        if (absSpeed > 7.0f) {
            st->dustTimer += step;
            while (st->dustTimer >= GP_DUST_INTERVAL) {
                float side = st->dustSide ? 0.78f : -0.78f;
                st->dustSide = st->dustSide ? 0 : 1;
                st->dustTimer -= GP_DUST_INTERVAL;
                // Hinter der Hinterachse (1,35 m zurueck),
                // abwechselnd hinter linkem/rechtem Rad.
                gpSpawnParticle(st, GP_KIND_DUST,
                                bx - fx * 1.35f + rx * side,
                                by - fy * 1.35f + ry * side,
                                0.22f);
            }
        } else {
            st->dustTimer = 0.0f;
        }
    } else {
        st->spawnTimer = 0.0f;
        st->dustTimer = 0.0f;
    }

    for (i = 0; i < GP_BULLI_COUNT; i++) {
        if (!st->pActive[i]) {
            if (gpParkBulliSlot(st, host, i)) sent++;
            continue;
        }
        st->pLife[i] -= step;
        if (st->pLife[i] <= 0.0f) {
            st->pActive[i] = 0;
            st->pLife[i] = 0.0f;
            st->pz[i] = GP_PARK_Z;
            if (gpParkBulliSlot(st, host, i)) sent++;
            continue;
        }
        {
            float rise = (st->pKind[i] == GP_KIND_DUST)
                ? GP_DUST_RISE : GP_EXHAUST_RISE;
            float hStart = (st->pKind[i] == GP_KIND_DUST)
                ? GP_DUST_START_HALF : GP_EXHAUST_START_HALF;
            float hMax = (st->pKind[i] == GP_KIND_DUST)
                ? GP_DUST_MAX_HALF : GP_EXHAUST_MAX_HALF;
            float t = 1.0f - st->pLife[i] / st->pMaxLife[i];
            int r = (st->pKind[i] == GP_KIND_DUST)
                ? GP_DUST_R : GP_EXHAUST_R;
            int g = (st->pKind[i] == GP_KIND_DUST)
                ? GP_DUST_G : GP_EXHAUST_G;
            int b = (st->pKind[i] == GP_KIND_DUST)
                ? GP_DUST_B : GP_EXHAUST_B;
            st->pz[i] += rise * step;
            st->pHalf[i] = hStart + (hMax - hStart) * t;
            if (gpSendSlot(st, host, i, st->px[i], st->py[i],
                           st->pz[i], st->pHalf[i],
                           r, g, b, 0)) {
                sent++;
            }
        }
    }

    // --- Abend-Gluehwuermchen ---
    if (gpFireflyTime(glowAmt, inInterior)) {
        for (i = 0; i < GP_FIREFLY_COUNT; i++) {
            int idx;
            int idxC;
            int idxZ;
            float s;
            float c;
            float x;
            float y;
            float z;
            st->flyPhase[i] += step * 10.6667f * kGpFireflySpeed[i];
            while (st->flyPhase[i] >= 64.0f) st->flyPhase[i] -= 64.0f;
            idx = ((int)st->flyPhase[i]) & 63;
            idxC = (idx + 16) & 63;
            idxZ = (idx + i * 9) & 63;
            s = kGpSinLut[idx];
            c = kGpSinLut[idxC];
            // Achterbahn: x = sin(t), y = sin(t)*cos(t) (lemniskatisch)
            x = cx + kGpFireflyOffX[i] + s * kGpFireflyRadX[i];
            y = cy + kGpFireflyOffY[i] + s * c * 2.0f * kGpFireflyRadY[i];
            z = GP_FIREFLY_Z_MID + kGpSinLut[idxZ] * GP_FIREFLY_Z_AMP;
            if (gpSendSlot(st, host, GP_BULLI_COUNT + i, x, y, z,
                           GP_FIREFLY_HALF,
                           GP_FIREFLY_R, GP_FIREFLY_G, GP_FIREFLY_B, 1)) {
                sent++;
            }
        }
    } else {
        for (i = 0; i < GP_FIREFLY_COUNT; i++) {
            if (gpParkFlySlot(st, host, i)) sent++;
        }
    }
    return sent;
}

#endif // GTA_PS2_GFX_PARTICLES_H
