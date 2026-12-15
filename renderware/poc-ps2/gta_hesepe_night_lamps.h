// Abend-/Nacht-Strassenlaternen fuer die 1:1-Welt Bramsche-Hesepe
// (1600 m x 1600 m, Ursprung (0,0) = Hallenmittelpunkt, x Ost,
// y Nord). Reines C++98 (ee-g++ 3.2.3), kein Heap, kein STL: nur
// eine const-Tabelle, ein kleiner Zustand und Host-Rueckrufe.
//
// Budget (50-FPS-Garantie): jede Laterne ist genau EINE ultraleichte
// Leuchtkopf-Box (Mitte z = 5,6 m, Halbmase hx = hy = 0,38 m,
// hz = 0,22 m, also 5,38..5,82 m hoch). Die Masten stehen bereits
// als Bestand und sind in der Ferne nicht noetig, darum gilt:
// 28 Laternen = 28 Boxen gesamt, 0 Wandkollisionen (wallCols).
// nlTick im Beharrungszustand kostet nur Farbvergleiche und null
// Host-Aufrufe (rund 0,0001 ms je Bild); nur wenn sich die
// quantisierte Lampenfarbe wirklich aendert, geht genau ein
// updateGlowBox je Laterne an den Host.
//
// Platzierung (aus hesepe_real_data.h abgeleitet): 8 Laternen an
// Im Rehhagen (Strassentyp 4, 6 m breit, 4,8 m versetzt), 8 im
// Gewerbe B68 (Typ 3, 7 m breit, 5,0 m versetzt), 6 am B68/B218-
// Anschluss (Typ 0/1, 11 m breit, 7,0 m versetzt) und 6 in
// Hesepe Ortskern / Bahnhof (Typ 3, 8 m breit bzw. 5 m breit,
// 5,5 m / 4,5 m versetzt). Jede Laterne steht mindestens 1,5 m
// jenseits des Fahrbahnrandes (Mitte = halbe Strassenbreite plus
// Versatz plus 1,5 m Reserve zur naechsten Fahrbahnkante aller
// 154 Segmente) und mindestens 5,3 m ausserhalb jeder der 219
// Gebaeude-Grundrisse (gedrehte Rechtecke aus kHesepeBuildings).
// Der _test/verify_night_lamps.py prueft beides exakt nach.
//
// Leuchtlogik (nlTick): nightGlow ist der Daemmerungs-/Nachtgrad
// des Hosts (0 = Tag, 1 = volle Nacht, wird hier geklemmt;
// NaN zaehlt als 0). Bis einschliesslich 0,25 bleiben alle Koepfe
// mattgrau (122,122,116) und dunkel (glow = 0). Darüber blenden
// sie weich linear nach Warmgold (255,206,118) auf und leuchten
// (glow = 1); bei nightGlow = 1 ist das volle Nachtgold erreicht.
//
// Host-Vertrag (Adapter in main_ps2.cpp, spaeterer Merge-Schritt):
// addBox meldet eine achsparallele Box mit Mittelpunkt (cx, cy,
// cz) und Halbmassen (hx, hy, hz) in reiner Farbe (r, g, b je
// 0..255, Textur -1), glow 1 = Leuchtflaeche. Der Rueckgabewert
// ist der stabile Box-Index (0,1,2,...) oder -1 bei Ablehnung;
// genau dieser Index geht spaeter an updateGlowBox, das Farbe
// und Leuchtflagge einer gemeldeten Box neu setzt (1 = ok).
// Empfohlener Adapter: appendCpuBox plus cpuBoxes[idx].glow.
// Diese Datei kennt keinen Renderer und aendert keine fremde Datei.
#ifndef GTA_HESEPE_NIGHT_LAMPS_H
#define GTA_HESEPE_NIGHT_LAMPS_H

#include <stddef.h>

#define NL_LAMP_COUNT 28
#define NL_HEAD_Z 6.74f // Leuchtkopf-Mitte, Oberkante 6,96 m (1:1-Skala-Laternen)
#define NL_HEAD_HX 0.38f
#define NL_HEAD_HY 0.38f
#define NL_HEAD_HZ 0.22f
#define NL_ON_THRESHOLD 0.25f

// Aus-Zustand (Tag, mattgraues Glas) und Nacht-Warmgold.
#define NL_OFF_R 122
#define NL_OFF_G 122
#define NL_OFF_B 116
#define NL_ON_R 255
#define NL_ON_G 206
#define NL_ON_B 118

// Gebiete der Tabelle (nur Doku und Vorschau, keine Logik).
#define NL_AREA_REHHAGEN 0
#define NL_AREA_GEWERBE 1
#define NL_AREA_ANSCHLUSS 2
#define NL_AREA_ORTSKERN_BAHNHOF 3

struct NlLampDef {
    float x;
    float y;
    int area;
};

// 28 echte Laternenstandorte entlang der vier beleuchteten Achsen
// der 1:1-Karte (Meter, Ursprung Hallenmittelpunkt). Versatz zur
// Fahrbahnmitte siehe Kopf-Kommentar; alle Werte gegen die
// Pass-3-Daten geprueft (kein Asphalt, kein Gebaeude).
static const NlLampDef kNlLamps[NL_LAMP_COUNT] = {
    // Im Rehhagen, Nordseite (8)
    {57.02f, -41.88f, NL_AREA_REHHAGEN},
    {165.32f, -4.09f, NL_AREA_REHHAGEN},
    {273.73f, 34.64f, NL_AREA_REHHAGEN},
    {382.83f, 71.00f, NL_AREA_REHHAGEN},
    {492.47f, 106.05f, NL_AREA_REHHAGEN},
    {602.45f, 139.66f, NL_AREA_REHHAGEN},
    {715.75f, 161.97f, NL_AREA_REHHAGEN},
    {825.67f, 172.37f, NL_AREA_REHHAGEN},
    // Gewerbe B68: Westseite Nord-Sued, Suedseite Ost-West,
    // Ostseite der Ostachse (8)
    {934.33f, 340.07f, NL_AREA_GEWERBE},
    {933.13f, 250.08f, NL_AREA_GEWERBE},
    {930.69f, 140.16f, NL_AREA_GEWERBE},
    {930.00f, 60.05f, NL_AREA_GEWERBE},
    {1000.14f, 387.14f, NL_AREA_GEWERBE},
    {1139.04f, 383.65f, NL_AREA_GEWERBE},
    {1183.45f, 344.30f, NL_AREA_GEWERBE},
    {1171.28f, 165.22f, NL_AREA_GEWERBE},
    // B68/B218 Anschluss: B68 nord und sued, B218 west und ost (6)
    {782.74f, -365.24f, NL_AREA_ANSCHLUSS},
    {758.77f, -451.77f, NL_AREA_ANSCHLUSS},
    {731.99f, -620.28f, NL_AREA_ANSCHLUSS},
    {524.74f, -491.11f, NL_AREA_ANSCHLUSS},
    {630.81f, -520.54f, NL_AREA_ANSCHLUSS},
    {798.28f, -556.95f, NL_AREA_ANSCHLUSS},
    // Hesepe Ortskern (Hauptstrasse, Westseite) und Bahnhof (6)
    {888.79f, -586.66f, NL_AREA_ORTSKERN_BAHNHOF},
    {892.97f, -520.87f, NL_AREA_ORTSKERN_BAHNHOF},
    {941.32f, -337.06f, NL_AREA_ORTSKERN_BAHNHOF},
    {1001.83f, -145.98f, NL_AREA_ORTSKERN_BAHNHOF},
    {1108.08f, -50.10f, NL_AREA_ORTSKERN_BAHNHOF},
    {1130.25f, -446.62f, NL_AREA_ORTSKERN_BAHNHOF}
};

// Host-Rueckrufe (siehe Kopf). ctx wird unveraendert durchgereicht.
typedef int (*NlAddBoxFn)(void *ctx, float cx, float cy, float cz,
                          float hx, float hy, float hz,
                          int r, int g, int b, int glow);
typedef int (*NlUpdateGlowBoxFn)(void *ctx, int idx,
                                 int r, int g, int b, int glow);

struct NlHost {
    NlAddBoxFn addBox;
    NlUpdateGlowBoxFn updateGlowBox;
    void *ctx;
};

// Laufzustand: gebaute Box-Indizes je Laterne (-1 = keine Box),
// zuletzt an den Host gesendete Farbe und nightGlow-Eingabe
// (-1 = noch kein Tick, erster Farbumschlag sendet immer) plus
// ehrliche Zaehler fuer Test und Diagnose.
struct NlState {
    int built;
    int boxIdx[NL_LAMP_COUNT];
    float lastInput;
    int lastR;
    int lastG;
    int lastB;
    int lastGlow;
    int builtBoxes;
    int updateCalls;
};

static float nlCleanGlow(float nightGlow) {
    if (nightGlow != nightGlow) return 0.0f; // NaN -> Tag
    if (nightGlow < 0.0f) return 0.0f;
    if (nightGlow > 1.0f) return 1.0f;
    return nightGlow;
}

static int nlClampi(int v, int lo, int hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

static int nlMixColor(int a, int b, float t) {
    return nlClampi((int)((float)a + ((float)b - (float)a) * t + 0.5f),
                    0, 255);
}

// Reine Farbregel fuer einen nightGlow-Wert: bis 0,25 mattgrau
// und dunkel, darueber weiche Rampe zu Warmgold mit glow = 1.
static void nlLampColor(float nightGlow, int *r, int *g, int *b,
                        int *glow) {
    float ng = nlCleanGlow(nightGlow);
    float t;
    if (ng <= NL_ON_THRESHOLD) {
        *r = NL_OFF_R;
        *g = NL_OFF_G;
        *b = NL_OFF_B;
        *glow = 0;
        return;
    }
    t = (ng - NL_ON_THRESHOLD) / (1.0f - NL_ON_THRESHOLD);
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;
    *r = nlMixColor(NL_OFF_R, NL_ON_R, t);
    *g = nlMixColor(NL_OFF_G, NL_ON_G, t);
    *b = nlMixColor(NL_OFF_B, NL_ON_B, t);
    *glow = 1;
}

static int nlLampCount(void) {
    return NL_LAMP_COUNT;
}

// Standort einer Laterne lesen (1 = ok, 0 = ungueltig).
static int nlLampPos(int idx, float *x, float *y) {
    if (idx < 0 || idx >= NL_LAMP_COUNT) return 0;
    if (x == NULL || y == NULL) return 0;
    *x = kNlLamps[idx].x;
    *y = kNlLamps[idx].y;
    return 1;
}

// Zustand nullen (Box-Indizes und sende-Farbe zuruecksetzen).
static void nlReset(NlState *st) {
    int i;
    if (st == NULL) return;
    st->built = 0;
    for (i = 0; i < NL_LAMP_COUNT; i++) st->boxIdx[i] = -1;
    st->lastInput = -1.0f;
    st->lastR = NL_OFF_R;
    st->lastG = NL_OFF_G;
    st->lastB = NL_OFF_B;
    st->lastGlow = 0;
    st->builtBoxes = 0;
    st->updateCalls = 0;
}

// Alle 28 Leuchtkoepfe im Aus-Zustand an den Host melden: genau
// eine addBox je Laterne, keine Wandkollisionen. Rueckgabe ist
// die Zahl erfolgreich gebuchter Boxen (0 ohne Zustand/Host).
static int nlBuild(NlState *st, NlHost *host) {
    int i;
    int built = 0;
    if (st == NULL) return 0;
    nlReset(st);
    if (host == NULL || host->addBox == NULL) return 0;
    for (i = 0; i < NL_LAMP_COUNT; i++) {
        int idx = host->addBox(host->ctx,
                               kNlLamps[i].x, kNlLamps[i].y, NL_HEAD_Z,
                               NL_HEAD_HX, NL_HEAD_HY, NL_HEAD_HZ,
                               NL_OFF_R, NL_OFF_G, NL_OFF_B, 0);
        st->boxIdx[i] = idx;
        if (idx >= 0) built++;
    }
    st->builtBoxes = built;
    st->built = 1;
    return built;
}

// Bild-Schritt: Lampenfarbe aus nightGlow setzen. Solange die
// quantisierte Farbe gleich bleibt (Beharrung bei Tag oder Nacht
// oder winzige nightGlow-Aenderung), geht kein Host-Aufruf raus
// und die Rueckgabe ist 0; sonst genau ein updateGlowBox je
// gebuchter Laterne (Rueckgabe = erfolgreiche Aufrufe).
static int nlTick(NlState *st, NlHost *host, float nightGlow) {
    float ng;
    int r = 0, g = 0, b = 0, glow = 0;
    int i;
    int n = 0;
    if (st == NULL || st->built == 0) return 0;
    if (host == NULL || host->updateGlowBox == NULL) return 0;
    ng = nlCleanGlow(nightGlow);
    nlLampColor(ng, &r, &g, &b, &glow);
    if (r == st->lastR && g == st->lastG && b == st->lastB
        && glow == st->lastGlow) {
        st->lastInput = ng;
        return 0;
    }
    for (i = 0; i < NL_LAMP_COUNT; i++) {
        int idx = st->boxIdx[i];
        if (idx < 0) continue;
        if (host->updateGlowBox(host->ctx, idx, r, g, b, glow)) n++;
    }
    st->lastR = r;
    st->lastG = g;
    st->lastB = b;
    st->lastGlow = glow;
    st->lastInput = ng;
    st->updateCalls += n;
    return n;
}

#endif // GTA_HESEPE_NIGHT_LAMPS_H
