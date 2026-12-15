// Animierter Stichkanal-Wasserglanz, wehende Fahnenmasten am LAB-Tor
// und Sonderposten sowie leuchtende Abend-Leuchtreklamen an den
// 5 Dorf-Laeden der 1:1-Welt Bramsche-Hesepe (1600 m x 1600 m,
// Ursprung (0,0) = Hallenmittelpunkt, x Ost, y Nord).
// Reines C++98 (ee-g++ 3.2.3), kein Heap, kein STL: nur feste
// Tabellen, ein kleiner Zustand und Host-Rueckrufe.
//
// Budget (50-FPS-Garantie): exakt 20 dynamische Boxen.
//   A) 6 schlanke Glanzstreifen auf der Stichkanal-Achse
//      (Mitte z = 0,06 m, hz = 0,015 m). Sie driften ruhig mit
//      1,3 m/s nach Sueden und flimmern sanft (64er-LUT,
//      Helligkeit 0,96..1,0 in 1/32-Schritten). Die x-Mitte folgt
//      dabei exakt der Kanalachse aus hesepe_real_data.h
//      (Strassentyp 6, Mitte bei x = 1310..1350), so bleibt jeder
//      Streifen immer im Kanalbett (18 m breit).
//   B) 3 Fahnenmasten (je 1 Box, 6 m hoch) mit je 2 wehenden
//      Fahnensegmenten = 9 Boxen: 2 Masten direkt vor dem
//      LAB-Hesepe-Haupteingang/Hof (0,0-Halle, Suedseite y = -16,
//      Niedersachsen-Rot-Weiss und Gold-Blau) und 1 roter
//      Werbemast am Tankstellen-Vorplatz der aktiven Linie
//      (Tankstelle (20,-25), Mast bei (13,-24)). Die Segment-
//      Mitten wiegen sich weich im Wind (64er-LUT, Segmente mit
//      Phasen-Nachlauf, Amplitude 0,16 m / 0,34 m in z).
//   C) 5 Leuchtreklame-Balken an den Westfassaden der aktiven
//      Linie (village_data.h): TANKSTELLE Rot (20,-25), BANK
//      Gold (-19,-40), BAUMARKT Orange (-5,-40), MARKT Gruen
//      (8,-40) und SCHULE Cyan (-47,-22). (Anpassung wt-144
//      gegen 3dc39e2: keine B68-Ladenbauten in der aktiven Linie.)
// Gesamt: 6 + 9 + 5 = 20 Boxen, 0 Wandkollisionen (alle Boxen
// stehen auf Wasser, im Hof oder 0,4 m vor Fassaden).
//
// Lichtlogik: nightGlow ist der Daemmerungs-/Nachtgrad des Hosts
// (0 = Tag, 1 = volle Nacht, wird hier geklemmt; NaN zaehlt als
// 0). Bis einschliesslich 0,25 bleiben Wasser und Reklame im
// Tagzustand (Wasser sonnenhell-silberblau (195,222,245) ohne
// Leuchtflagge; Reklame-Balken dezent gedaempft, Leuchtflagge 0).
// Ueber 0,25 schalten Wasser (warmgoldener Schimmer
// (210,198,165)) und alle 5 Balken (volle Farbe) sauber auf
// Leuchtflagge 1 um. Die Masten und Fahnen leuchten nie.
//
// Host-Vertrag (Adapter in main_ps2.cpp, Verdrahtung durch
// tools/apply_ps2_gfx_water_flags.py): addBox meldet eine
// achsparallele Box mit Mittelpunkt (cx, cy, cz) und Halbmassen
// (hx, hy, hz) in reiner Farbe (r, g, b je 0..255, Textur -1),
// glow 1 = Leuchtflaeche; Rueckgabe ist der stabile Box-Index
// oder -1 bei Ablehnung. updateBox setzt Mittelpunkt, Farbe und
// Leuchtflagge einer gemeldeten Box neu (1 = ok). Empfohlener
// Adapter: appendCpuBox plus Setzen von cen/col/colB/glow.
// Zeitaenderung: wfTick bekommt dt in Sekunden (0..0,25
// geklemmt) und nightGlow je Bild; es gibt keine Sinus- oder
// Cosinus-Aufrufe zur Laufzeit, nur die 64er-LUT unten.
#ifndef GTA_PS2_GFX_WATER_FLAGS_H
#define GTA_PS2_GFX_WATER_FLAGS_H

#include <stddef.h>

#define WF_TOTAL_BOXES 20
#define WF_WATER_COUNT 6
#define WF_POLE_COUNT 3
#define WF_FLAG_SEG_COUNT 6
#define WF_NEON_COUNT 5
#define WF_ON_THRESHOLD 0.25f
#define WF_WATER_Z 0.06f
#define WF_WATER_HX 1.4f
#define WF_WATER_HY 5.5f
#define WF_WATER_HZ 0.015f
#define WF_POLE_Z 3.0f
#define WF_POLE_HX 0.07f
#define WF_POLE_HY 0.07f
#define WF_POLE_HZ 3.0f
#define WF_SEG_Z 5.05f
#define WF_SEG_HX 0.55f
#define WF_SEG_HY 0.035f
#define WF_SEG_HZ 0.34f
#define WF_DRIFT_SPEED 1.3f
#define WF_Y_MIN (-800.0f)
#define WF_Y_MAX 340.0f
#define WF_FLAG_FREQ 0.45f
#define WF_FLICKER_FREQ 0.9f

// Tag- und Abendfarbe des Wasserglanzes.
#define WF_WATER_DAY_R 195
#define WF_WATER_DAY_G 222
#define WF_WATER_DAY_B 245
#define WF_WATER_EVE_R 210
#define WF_WATER_EVE_G 198
#define WF_WATER_EVE_B 165

// Mastgrau (leuchtet nie).
#define WF_MAST_R 158
#define WF_MAST_G 164
#define WF_MAST_B 170

// 64er-Sinus-LUT (sin(2*pi*i/64), linear interpoliert). Ersetzt
// jede Laufzeit-Trigonometrie: Wind und Flimmern lesen nur hier.
static const float kWfSinLut[64] = {
    0.000000f, 0.098017f, 0.195090f, 0.290285f,
    0.382683f, 0.471397f, 0.555570f, 0.634393f,
    0.707107f, 0.773010f, 0.831470f, 0.881921f,
    0.923880f, 0.956940f, 0.980785f, 0.995185f,
    1.000000f, 0.995185f, 0.980785f, 0.956940f,
    0.923880f, 0.881921f, 0.831470f, 0.773010f,
    0.707107f, 0.634393f, 0.555570f, 0.471397f,
    0.382683f, 0.290285f, 0.195090f, 0.098017f,
    0.000000f, -0.098017f, -0.195090f, -0.290285f,
    -0.382683f, -0.471397f, -0.555570f, -0.634393f,
    -0.707107f, -0.773010f, -0.831470f, -0.881921f,
    -0.923880f, -0.956940f, -0.980785f, -0.995185f,
    -1.000000f, -0.995185f, -0.980785f, -0.956940f,
    -0.923880f, -0.881921f, -0.831470f, -0.773010f,
    -0.707107f, -0.634393f, -0.555570f, -0.471397f,
    -0.382683f, -0.290285f, -0.195090f, -0.098017f
};

struct WfWaterDef {
    float y0;
    float phase;
};

struct WfPoleDef {
    float x;
    float y;
    int kind; // 0 LAB Rot-Weiss, 1 LAB Gold-Blau, 2 Tankstelle Rot
};

struct WfNeonDef {
    float x;
    float y;
    float z;
    float hy;
    float hz;
    int onR;
    int onG;
    int onB;
    int offR;
    int offG;
    int offB;
    int kind; // 0 Tankstelle, 1 Bank, 2 Baumarkt, 3 Markt, 4 Schule
};

// 6 Glanzstreifen: Start-mitten entlang des Kanals (190 m Raster
// im Driftband -800..340) plus Flimmer-Phase je Streifen.
static const WfWaterDef kWfWater[WF_WATER_COUNT] = {
    {320.0f, 0.00f},
    {133.0f, 0.17f},
    {-53.0f, 0.34f},
    {-240.0f, 0.51f},
    {-427.0f, 0.68f},
    {-613.0f, 0.85f}
};

// Stichkanal-Achse (Strassentyp 6 aus hesepe_real_data.h):
// Stuetzpunkte (y, x) der Kanalmitte, von Nord nach Sued.
static const float kWfCanalY[7] = {
    450.0f, 200.0f, -60.0f, -350.0f, -650.0f, -950.0f, -1150.0f
};
static const float kWfCanalX[7] = {
    1310.0f, 1300.0f, 1292.0f, 1290.0f, 1300.0f, 1320.0f, 1350.0f
};

// 2 Masten vor dem LAB-Haupteingang (Halle (0,0), Suedhof y=-16)
// und 1 Mast am Tankstellen-Vorplatz (Tankstelle (20,-25),
// Mast westlich davon bei (13,-24); aktive Linie, wt-144).
static const WfPoleDef kWfPoles[WF_POLE_COUNT] = {
    {-8.0f, -16.0f, 0},
    {8.0f, -16.0f, 1},
    {13.5f, -24.0f, 2}
};

// 5 Leuchtreklame-Balken, rund 0,4 m vor den Westfassaden der
// aktiven Linie (village_data.h, Wandhoehen 5,0-7,2 m; Balken-
// Mitten z 4,10-4,30 an den neuen Schildbaendern): Tankstelle
// (20,-25) Westkante x=15; Bank (-19,-40)
// x=-25; Baumarkt (-5,-40) x=-12; Markt (8,-40) x=2; Schule
// (-47,-22) x=-52. Abendfarbe voll, Tagfarbe gedaempft.
// (Anpassung wt-144 gegen 3dc39e2: keine B68-Ladenbauten dort.)
static const WfNeonDef kWfNeons[WF_NEON_COUNT] = {
    {14.4f, -25.1f, 4.10f, 2.6f, 0.45f, 232, 40, 44, 128, 72, 74, 0},
    {-25.6f, -40.0f, 4.30f, 3.0f, 0.45f, 238, 190, 62, 140, 122, 78, 1},
    {-12.6f, -40.5f, 4.25f, 3.5f, 0.50f, 240, 124, 32, 134, 96, 66, 2},
    {1.4f, -40.0f, 4.15f, 3.0f, 0.45f, 52, 184, 92, 76, 132, 88, 3},
    {-53.1f, -22.5f, 4.30f, 3.5f, 0.45f, 40, 196, 222, 70, 128, 140, 4}
};

// Host-Rueckrufe (siehe Kopf). ctx wird unveraendert durchgereicht.
typedef int (*WfAddBoxFn)(void *ctx, float cx, float cy, float cz,
                          float hx, float hy, float hz,
                          int r, int g, int b, int glow);
typedef int (*WfUpdateBoxFn)(void *ctx, int idx,
                             float cx, float cy, float cz,
                             int r, int g, int b, int glow);

struct WfHost {
    WfAddBoxFn addBox;
    WfUpdateBoxFn updateBox;
    void *ctx;
};

// Laufzustand: Box-Indizes in fester Reihenfolge (0..5 Wasser,
// 6..8 Masten, 9..14 Fahnensegmente, 15..19 Reklame), laufende
// Wasser-mitten (driften im Band), Uhrzeit, letzter Lichtmodus
// (-1 ohne Tick, 0 Tag, 1 Abend) plus Zaehler fuer Test/Diagnose.
struct WfState {
    int built;
    int boxIdx[WF_TOTAL_BOXES];
    float waterY[WF_WATER_COUNT];
    float timeSec;
    int mode;
    int builtBoxes;
    int updateCalls;
};

static inline float wfCleanGlow(float nightGlow) {
    if (nightGlow != nightGlow) return 0.0f; // NaN -> Tag
    if (nightGlow < 0.0f) return 0.0f;
    if (nightGlow > 1.0f) return 1.0f;
    return nightGlow;
}

static inline float wfCleanDt(float dt) {
    if (dt != dt) return 0.0f; // NaN -> kein Schritt
    if (dt < 0.0f) return 0.0f;
    if (dt > 0.25f) return 0.25f;
    return dt;
}

// Lichtmodus: 0 = Tag (bis einschliesslich 0,25), 1 = Abend.
static inline int wfModeOf(float nightGlow) {
    return wfCleanGlow(nightGlow) > WF_ON_THRESHOLD ? 1 : 0;
}

static inline int wfClampi(int v, int lo, int hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

// LUT-Auslese mit linearer Interpolation. phase in Zyklen
// (0,25 = Viertelumlauf); negative Werte werden umlaufen.
static inline float wfLut01(float phase) {
    float p = phase - (float)(int)phase;
    float x;
    float f;
    int i0;
    int i1;
    if (p < 0.0f) p += 1.0f;
    x = p * 64.0f;
    i0 = (int)x;
    f = x - (float)i0;
    i0 &= 63;
    i1 = (i0 + 1) & 63;
    return kWfSinLut[i0] + (kWfSinLut[i1] - kWfSinLut[i0]) * f;
}

// Kanalmitte x zu einer Nordlage y (Stuetzgerade).
static inline float wfCanalX(float y) {
    int i;
    if (y > kWfCanalY[0]) return kWfCanalX[0];
    if (y < kWfCanalY[6]) return kWfCanalX[6];
    for (i = 0; i < 6; i++) {
        float y0 = kWfCanalY[i];
        float y1 = kWfCanalY[i + 1];
        if (y <= y0 && y >= y1) {
            float t = (y0 - y) / (y0 - y1);
            return kWfCanalX[i]
                 + (kWfCanalX[i + 1] - kWfCanalX[i]) * t;
        }
    }
    return kWfCanalX[6];
}

// Sanftes Flimmern: Helligkeit 0,96..1,0, auf 1/32 gerundet.
static inline float wfWaterFlicker(int strip, float timeSec) {
    float s = wfLut01(timeSec * WF_FLICKER_FREQ
                      + kWfWater[strip].phase);
    float f = 0.96f + 0.04f * (s * 0.5f + 0.5f);
    int q = (int)(f * 32.0f + 0.5f);
    return (float)q / 32.0f;
}

// Wasserfarbe aus Modus und Flimmerfaktor (1,0 = exakte Basis).
static inline void wfWaterColor(int mode, float flicker,
                         int *r, int *g, int *b, int *glow) {
    int br = (mode == 1) ? WF_WATER_EVE_R : WF_WATER_DAY_R;
    int bg = (mode == 1) ? WF_WATER_EVE_G : WF_WATER_DAY_G;
    int bb = (mode == 1) ? WF_WATER_EVE_B : WF_WATER_DAY_B;
    *r = wfClampi((int)((float)br * flicker + 0.5f), 0, 255);
    *g = wfClampi((int)((float)bg * flicker + 0.5f), 0, 255);
    *b = wfClampi((int)((float)bb * flicker + 0.5f), 0, 255);
    *glow = (mode == 1) ? 1 : 0;
}

// Reklamefarbe aus Modus: Tag gedaempft ohne Leuchtflagge,
// Abend volle Farbe mit Leuchtflagge.
static inline void wfNeonColor(int idx, int mode,
                        int *r, int *g, int *b, int *glow) {
    if (mode == 1) {
        *r = kWfNeons[idx].onR;
        *g = kWfNeons[idx].onG;
        *b = kWfNeons[idx].onB;
        *glow = 1;
    } else {
        *r = kWfNeons[idx].offR;
        *g = kWfNeons[idx].offG;
        *b = kWfNeons[idx].offB;
        *glow = 0;
    }
}

// Fahnensegment-Farbe je Mast und Segment (nie leuchtend):
// Mast 0 Niedersachsen Rot-Weiss, Mast 1 Gold-Blau,
// Mast 2 Tankstelle-Rot (Stueck dunkler, Kante sichtbar).
static inline void wfFlagColor(int pole, int seg,
                        int *r, int *g, int *b, int *glow) {
    *glow = 0;
    if (pole == 0) {
        if (seg == 0) { *r = 200; *g = 32; *b = 42; }
        else          { *r = 242; *g = 240; *b = 232; }
    } else if (pole == 1) {
        if (seg == 0) { *r = 224; *g = 182; *b = 44; }
        else          { *r = 42;  *g = 84;  *b = 188; }
    } else {
        if (seg == 0) { *r = 214; *g = 36;  *b = 40; }
        else          { *r = 188; *g = 28;  *b = 34; }
    }
}

// Segment-Mitte zur Uhrzeit: Wind nach Ost (+x), Wiegen in z
// (Seg 0: 0,16 m, Seg 1: 0,34 m mit Phasen-Nachlauf) plus
// schwaches Mitgehen in y. Mast und Segment-Raster bleiben fest.
static inline void wfFlagSegPos(int pole, int seg, float timeSec,
                         float *x, float *y, float *z) {
    float phase = timeSec * WF_FLAG_FREQ
                + (float)pole * 0.37f
                - (seg == 1 ? 0.09f : 0.0f);
    float sw = wfLut01(phase);
    float sy = wfLut01(phase + 0.25f);
    *x = kWfPoles[pole].x + (seg == 1 ? 1.70f : 0.60f);
    *y = kWfPoles[pole].y + sy * (seg == 1 ? 0.12f : 0.05f);
    *z = WF_SEG_Z + sw * (seg == 1 ? 0.34f : 0.16f);
}

// Zustand nullen (Box-Indizes -1, Wasser auf Startmitten,
// Uhr und Modus zurueckgesetzt).
static inline void wfReset(WfState *st) {
    int i;
    if (st == NULL) return;
    st->built = 0;
    for (i = 0; i < WF_TOTAL_BOXES; i++) st->boxIdx[i] = -1;
    for (i = 0; i < WF_WATER_COUNT; i++) st->waterY[i] = kWfWater[i].y0;
    st->timeSec = 0.0f;
    st->mode = -1;
    st->builtBoxes = 0;
    st->updateCalls = 0;
}

// Alle 20 Boxen im Tagzustand (Wasser-Basisfarbe Faktor 1,0,
// Reklame gedaempft, Fahnen bei Uhrzeit 0) an den Host melden.
// Rueckgabe ist die Zahl erfolgreich gebuchter Boxen.
static inline int wfBuild(WfState *st, WfHost *host) {
    int built = 0;
    int i;
    int p;
    int s;
    int r = 0, g = 0, b = 0, glow = 0;
    if (st == NULL) return 0;
    wfReset(st);
    if (host == NULL || host->addBox == NULL) return 0;
    wfWaterColor(0, 1.0f, &r, &g, &b, &glow);
    for (i = 0; i < WF_WATER_COUNT; i++) {
        int idx = host->addBox(host->ctx,
                               wfCanalX(kWfWater[i].y0), kWfWater[i].y0,
                               WF_WATER_Z,
                               WF_WATER_HX, WF_WATER_HY, WF_WATER_HZ,
                               r, g, b, glow);
        st->boxIdx[i] = idx;
        if (idx >= 0) built++;
    }
    for (p = 0; p < WF_POLE_COUNT; p++) {
        int idx = host->addBox(host->ctx,
                               kWfPoles[p].x, kWfPoles[p].y, WF_POLE_Z,
                               WF_POLE_HX, WF_POLE_HY, WF_POLE_HZ,
                               WF_MAST_R, WF_MAST_G, WF_MAST_B, 0);
        st->boxIdx[WF_WATER_COUNT + p] = idx;
        if (idx >= 0) built++;
    }
    for (p = 0; p < WF_POLE_COUNT; p++) {
        for (s = 0; s < 2; s++) {
            float cx = 0.0f, cy = 0.0f, cz = 0.0f;
            int idx;
            wfFlagSegPos(p, s, 0.0f, &cx, &cy, &cz);
            wfFlagColor(p, s, &r, &g, &b, &glow);
            idx = host->addBox(host->ctx, cx, cy, cz,
                               WF_SEG_HX, WF_SEG_HY, WF_SEG_HZ,
                               r, g, b, glow);
            st->boxIdx[WF_WATER_COUNT + WF_POLE_COUNT + p * 2 + s] = idx;
            if (idx >= 0) built++;
        }
    }
    for (i = 0; i < WF_NEON_COUNT; i++) {
        int idx;
        wfNeonColor(i, 0, &r, &g, &b, &glow);
        idx = host->addBox(host->ctx,
                           kWfNeons[i].x, kWfNeons[i].y, kWfNeons[i].z,
                           0.10f, kWfNeons[i].hy, kWfNeons[i].hz,
                           r, g, b, glow);
        st->boxIdx[WF_WATER_COUNT + WF_POLE_COUNT + WF_FLAG_SEG_COUNT + i]
            = idx;
        if (idx >= 0) built++;
    }
    st->mode = 0;
    st->builtBoxes = built;
    st->built = 1;
    return built;
}

// Bild-Schritt: Uhr vorruecken, Wasser driften lassen (Band-
// umlauf -800..340 mit gleichem Abstand), Glanz und Fahnen mit
// der LUT bewegen und bei Moduswechsel Wasserfarbe plus alle
// Reklame-Balken umschalten. Ohne Zeitsprung und ohne
// Moduswechsel geht kein Aufruf raus (Rueckgabe 0). Sonst
// Rueckgabe = erfolgreiche updateBox-Aufrufe (hoechstens 17:
// 6 Wasser + 6 Fahnen + 5 Reklame; Masten ruhen immer).
static inline int wfTick(WfState *st, WfHost *host, float dt,
                  float nightGlow) {
    float step;
    int mode;
    int modeChanged;
    int n = 0;
    int i;
    int p;
    int s;
    if (st == NULL || st->built == 0) return 0;
    if (host == NULL || host->updateBox == NULL) return 0;
    step = wfCleanDt(dt);
    mode = wfModeOf(nightGlow);
    modeChanged = (mode != st->mode) ? 1 : 0;
    if (step <= 0.0f && modeChanged == 0) return 0;
    st->timeSec += step;
    for (i = 0; i < WF_WATER_COUNT; i++) {
        int idx = st->boxIdx[i];
        int r = 0, g = 0, b = 0, glow = 0;
        if (idx < 0) continue;
        st->waterY[i] -= WF_DRIFT_SPEED * step;
        if (st->waterY[i] < WF_Y_MIN) {
            st->waterY[i] += (WF_Y_MAX - WF_Y_MIN);
        }
        wfWaterColor(mode, wfWaterFlicker(i, st->timeSec),
                     &r, &g, &b, &glow);
        if (host->updateBox(host->ctx, idx,
                            wfCanalX(st->waterY[i]), st->waterY[i],
                            WF_WATER_Z, r, g, b, glow)) n++;
    }
    if (step > 0.0f) {
        for (p = 0; p < WF_POLE_COUNT; p++) {
            for (s = 0; s < 2; s++) {
                int idx = st->boxIdx[WF_WATER_COUNT + WF_POLE_COUNT
                                     + p * 2 + s];
                float cx = 0.0f, cy = 0.0f, cz = 0.0f;
                int r = 0, g = 0, b = 0, glow = 0;
                if (idx < 0) continue;
                wfFlagSegPos(p, s, st->timeSec, &cx, &cy, &cz);
                wfFlagColor(p, s, &r, &g, &b, &glow);
                if (host->updateBox(host->ctx, idx, cx, cy, cz,
                                    r, g, b, glow)) n++;
            }
        }
    }
    if (modeChanged) {
        for (i = 0; i < WF_NEON_COUNT; i++) {
            int idx = st->boxIdx[WF_WATER_COUNT + WF_POLE_COUNT
                                 + WF_FLAG_SEG_COUNT + i];
            int r = 0, g = 0, b = 0, glow = 0;
            if (idx < 0) continue;
            wfNeonColor(i, mode, &r, &g, &b, &glow);
            if (host->updateBox(host->ctx, idx,
                                kWfNeons[i].x, kWfNeons[i].y,
                                kWfNeons[i].z, r, g, b, glow)) n++;
        }
    }
    st->mode = mode;
    st->updateCalls += n;
    return n;
}

#endif // GTA_PS2_GFX_WATER_FLAGS_H
