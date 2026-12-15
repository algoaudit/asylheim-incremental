// Hesepe-Strassenbild und Himmelswolken (PS2 EE, C++98).
// Zwei Teile in einer Datei:
// 1) Reine Logik ohne Renderer-Abhaengigkeit: ziehende Wolken am
//    Horizont (Projektion wie Sonne/Mond in gta_sky_fx.h, 640x448,
//    Brennpunkt 415) und die Blinklogik des Bahnuebergangs. Diese
//    Funktionen kompilieren eigenstaendig mit einem Host-Compiler
//    (mit GTA_ROADSIDE_NO_WORLD) und laufen ohne jede Zeichnung,
//    wenn die Senke NULL ist; die Wolkendecke bleibt bei 24 Quads.
// 2) Welt-Boxen wie in gta_portal_decor.h: gelbes Ortsschild
//    HESEPE mit schwarzem Rand auf zwei Pfosten (Ost- und
//    West-Dorfeingang), Bundesstrassen-Tafel B68/B218 und
//    Wegweiser gruen/weiss an der Torweg-Kreuzung, Haltestellen-
//    Schild H mit Fahrplan-Kasten und Wartehaeuschen-Dach am
//    Gehweg vor dem LAB-Tor sowie Bahnuebergang mit rot-weissem
//    Andreaskreuz und zwei blinkenden Rotleuchten (glow) am
//    Gleisweg beim Bahnhof. 47 Boxen gesamt, null Wandkollisionen.
//    Schrift ist aus Budgetgruenden als dunkle Balken und beim
//    H-Schild als echtes H angedeutet. Die Lage folgt dem
//    bestehenden Hesepe (Hauptstrasse y=-32, Gehwegen y=-29,2 und
//    -34,8, Gleise y=-60,5); fuer die 1:1-Karte mit B68/B218 nur
//    die Tabellenwerte aendern, die Funktionen bleiben gleich.
//    Teil 2 haengt von makeColor, addBoxPTex, cpuBoxes,
//    numCpuBoxes und lastCpuBoxIdx der Hauptdatei ab und wird
//    erst nach deren Definition eingebunden.
#ifndef ASYLHEIM_GTA_ROADSIDE_DETAILS_H
#define ASYLHEIM_GTA_ROADSIDE_DETAILS_H

#include <stddef.h>
#include <math.h>

#define GTA_ROAD_CLOUD_COUNT 8
#define GTA_ROAD_MAX_QUADS 24
#define GTA_ROAD_BLINK_HZ 1.2f
#define GTA_ROAD_TRAIN_PERIOD 80.0f
#define GTA_ROAD_TRAIN_ACTIVE 16.0f
#define GTA_ROAD_PI 3.14159265f
#define GTA_ROAD_FOCAL 415.0f

// ---- reine Wolken- und Blinklogik ----
typedef void (*GtaRoadQuadFn)(float x, float y, float w, float h,
                              int r, int g, int b, int a);
static GtaRoadQuadFn gtaRoadQuadSink = NULL;

static void gtaRoadsideAttach(GtaRoadQuadFn fn) {
    gtaRoadQuadSink = fn;
}

static float gtaRoadClampf(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}
static int gtaRoadClampi(int v, int lo, int hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}
static int gtaRoadMixI(int a, int b, float t) {
    return gtaRoadClampi((int)((float)a + ((float)b - (float)a) * t + 0.5f), 0, 255);
}
static float gtaRoadDayWindow(float h, float r0, float r1, float f0, float f1) {
    if (h <= r0 || h >= f1) return 0.0f;
    if (h < r1) return (h - r0) / (r1 - r0);
    if (h <= f0) return 1.0f;
    return 1.0f - (h - f0) / (f1 - f0);
}

// Wolkenfarbe aus Stunde und Bedeckung: tagsueber hell-cremeweiss,
// in der goldenen Stunde warm-apricot, bewoelkt und Regen
// schiefergrau verdichtet, nachts dezent dunkelblau mit wenig Alpha.
static void gtaRoadsideCloudColor(float hour, float cloud,
                                  int *r, int *g, int *b, int *a) {
    float h = hour;
    float cl = gtaRoadClampf(cloud, 0.0f, 1.0f);
    if (h < 0.0f) h += 24.0f;
    if (h >= 24.0f) h -= 24.0f;
    float eve = gtaRoadDayWindow(h, 17.8f, 18.7f, 19.5f, 20.25f);
    float mor = gtaRoadDayWindow(h, 5.4f, 6.1f, 6.6f, 7.1f);
    float sunset = (eve > mor ? eve : mor) * (1.0f - cl * 0.70f);
    float hn = h >= 12.0f ? h : h + 24.0f;
    float night = gtaRoadDayWindow(hn, 20.0f, 21.0f, 28.6f, 29.5f);
    int cr = 250, cg = 246, cb = 235;
    cr = gtaRoadMixI(cr, 255, sunset * 0.85f);
    cg = gtaRoadMixI(cg, 178, sunset * 0.85f);
    cb = gtaRoadMixI(cb, 112, sunset * 0.85f);
    cr = gtaRoadMixI(cr, 112, cl * 0.75f);
    cg = gtaRoadMixI(cg, 120, cl * 0.75f);
    cb = gtaRoadMixI(cb, 130, cl * 0.75f);
    cr = gtaRoadMixI(cr, 30, night * 0.92f);
    cg = gtaRoadMixI(cg, 38, night * 0.92f);
    cb = gtaRoadMixI(cb, 62, night * 0.92f);
    int al = (int)(140.0f + cl * 70.0f);
    al = (int)((float)al * (1.0f - night * 0.60f));
    *r = cr; *g = cg; *b = cb;
    *a = gtaRoadClampi(al, 0, 220);
}

// Feste Wolken-Tabelle: Grund-Azimut, Hoehenwinkel, Windtempo,
// Breite und Hoehe der Hauptflaeche in Bildschirm-Pixeln.
struct GtaRoadCloudDef {
    float az0, elev, speed, w, h;
};
static const GtaRoadCloudDef kGtaRoadClouds[GTA_ROAD_CLOUD_COUNT] = {
    {0.30f, 0.38f, 0.0060f, 150.0f, 26.0f},
    {1.10f, 0.26f, 0.0042f, 110.0f, 20.0f},
    {1.90f, 0.46f, 0.0075f, 170.0f, 30.0f},
    {2.70f, 0.32f, 0.0050f, 125.0f, 22.0f},
    {3.50f, 0.55f, 0.0085f,  95.0f, 18.0f},
    {4.30f, 0.20f, 0.0038f, 140.0f, 24.0f},
    {5.10f, 0.42f, 0.0068f, 160.0f, 28.0f},
    {5.80f, 0.29f, 0.0046f, 115.0f, 21.0f}
};

// Azimut einer Wolke zur Zeit tsec (Winddrift, in 0..2pi gewickelt).
static float gtaRoadsideCloudAz(int idx, float tsec, float cloud) {
    float cl = gtaRoadClampf(cloud, 0.0f, 1.0f);
    float az = kGtaRoadClouds[idx].az0
             + tsec * kGtaRoadClouds[idx].speed * (0.7f + 0.6f * cl);
    float twoPi = 2.0f * GTA_ROAD_PI;
    az = az - floorf(az / twoPi) * twoPi;
    return az;
}

// Zugfenster im 80-s-Takt: 16 s annaehernder Zug je Runde.
static int gtaRoadsideTrainActive(float tsec) {
    float cyc = tsec - floorf(tsec / GTA_ROAD_TRAIN_PERIOD) * GTA_ROAD_TRAIN_PERIOD;
    return (cyc >= 0.0f && cyc < GTA_ROAD_TRAIN_ACTIVE) ? 1 : 0;
}

// Warnlicht-Takt 1,2 Hz: Phase 0 und 1 leuchten gegenphasig.
static int gtaRoadsideBlinkOn(float tsec, int phase) {
    float p = tsec * GTA_ROAD_BLINK_HZ + (phase ? 0.5f : 0.0f);
    float f = p - floorf(p);
    return (f < 0.5f) ? 1 : 0;
}

// Externer Bahnuebergang-Takt (Welle 2): Der Host (Alive-Fassade,
// l1rCrossingActive) setzt je Bild aktiv + Lampe (0 = A, 1 = B).
// -1 heisst "kein externer Takt": gtaRoadsideCrossUpdate faellt auf
// das eigene 80-s-Zugfenster zurueck (Altverhalten unveraendert).
static int gtaRoadCrossExtActive = -1;
static int gtaRoadCrossExtLamp = 0;
static void gtaRoadsideCrossSetExternal(int active, int lamp) {
    gtaRoadCrossExtActive = active ? 1 : 0;
    gtaRoadCrossExtLamp = lamp ? 1 : 0;
}
static int gtaRoadsideCrossExternalActive(void) {
    return gtaRoadCrossExtActive;
}

struct GtaRoadCloudIn {
    float hour;   // Spielstunde 0..24
    float cloud;  // 0 klar .. 1 bedeckt (Wetter-Schicht des Wirtes)
    float tsec;   // laufende Uhr fuer den Wind
    int indoor;   // 1 = Innenraum oder Portal: keine Wolken
};

// Projektion exakt wie Sonne und Mond der Himmel-Schicht:
// Welt-Richtung mal 180, vor der Kamera ab vz>=5 sichtbar.
static int gtaRoadProjectDir(const float dir[3], const float fwd[3],
                             const float right[3], const float up[3],
                             float *sx, float *sy) {
    float dx = dir[0] * 180.0f, dy = dir[1] * 180.0f, dz = dir[2] * 180.0f;
    float vx = dx * right[0] + dy * right[1] + dz * right[2];
    float vy = dx * up[0] + dy * up[1] + dz * up[2];
    float vz = dx * fwd[0] + dy * fwd[1] + dz * fwd[2];
    if (vz < 5.0f) return 0;
    *sx = 320.0f + GTA_ROAD_FOCAL * vx / vz;
    *sy = 224.0f - GTA_ROAD_FOCAL * vy / vz;
    return 1;
}

// Wolkenband ueber die Senke zeichnen: je Wolke Hauptflaeche plus
// zwei versetzte Ballen, hartes Limit 24 Quads je Bild. Gibt die
// Zahl gezeichneter Quads zurueck (0 ohne Senke oder innen).
static int gtaRoadsideCloudDraw(const GtaRoadCloudIn *in,
                                const float fwd[3], const float right[3],
                                const float up[3]) {
    if (in->indoor != 0) return 0;
    if (gtaRoadQuadSink == NULL) return 0;
    int r = 0, g = 0, b = 0, a = 0;
    gtaRoadsideCloudColor(in->hour, in->cloud, &r, &g, &b, &a);
    int n = 0;
    for (int i = 0; i < GTA_ROAD_CLOUD_COUNT; i++) {
        if (n >= GTA_ROAD_MAX_QUADS) break;
        float az = gtaRoadsideCloudAz(i, in->tsec, in->cloud);
        float el = kGtaRoadClouds[i].elev
                 + 0.02f * sinf(in->tsec * 0.05f + (float)i * 1.37f);
        float ch = cosf(el);
        float dir[3];
        dir[0] = cosf(az) * ch;
        dir[1] = sinf(az) * ch;
        dir[2] = sinf(el);
        float sx = 0.0f, sy = 0.0f;
        if (!gtaRoadProjectDir(dir, fwd, right, up, &sx, &sy)) continue;
        float w = kGtaRoadClouds[i].w;
        float hh = kGtaRoadClouds[i].h;
        if (sx < -w * 0.75f || sx > 640.0f + w * 0.75f) continue;
        if (sy < -hh * 2.0f || sy > 448.0f + hh) continue;
        gtaRoadQuadSink(sx - w * 0.5f, sy - hh * 0.5f, w, hh, r, g, b, a);
        n++;
        if (n < GTA_ROAD_MAX_QUADS) {
            int pa = gtaRoadClampi((int)((float)a * 0.72f), 0, 220);
            gtaRoadQuadSink(sx - w * 0.78f, sy - hh * 0.95f,
                            w * 0.55f, hh * 0.85f, r, g, b, pa);
            n++;
        }
        if (n < GTA_ROAD_MAX_QUADS) {
            int pa = gtaRoadClampi((int)((float)a * 0.55f), 0, 220);
            gtaRoadQuadSink(sx + w * 0.28f, sy - hh * 0.80f,
                            w * 0.45f, hh * 0.70f, r, g, b, pa);
            n++;
        }
    }
    return n > GTA_ROAD_MAX_QUADS ? GTA_ROAD_MAX_QUADS : n;
}

// ---- Welt-Boxen: Tabelle rein daten, Bau nur mit Helfern ----
struct GtaRoadsideBox {
    float x, y, z0, w, d, h;
    int r, g, b;
    int glow;   // 1 = Leuchtflaeche (Bahn-Warnleuchten)
    int lamp;   // -1 keine, 0 Lampe A, 1 Lampe B (Blinkregister)
};

// 47 Boxen: Ortsschilder Ost und West je 7, Kreuzung Torweg je 11,
// Haltestelle am LAB-Tor 11, Bahnuebergang am Bahnhofsweg 11.
static const GtaRoadsideBox kGtaRoadsideBoxes[] = {
    // Ortsschild HESEPE Ost-Dorfeingang (44,5 / -28,62): 7 Boxen
    { 43.35f, -28.62f, 0.00f, 0.12f, 0.12f, 2.20f,  95,  98, 102, 0, -1},
    { 45.65f, -28.62f, 0.00f, 0.12f, 0.12f, 2.20f,  95,  98, 102, 0, -1},
    { 44.50f, -28.62f, 1.06f, 3.10f, 0.10f, 1.22f,  24,  24,  26, 0, -1},
    { 44.50f, -28.63f, 1.14f, 2.88f, 0.12f, 1.06f, 245, 197,  24, 0, -1},
    { 44.50f, -28.70f, 1.78f, 2.10f, 0.04f, 0.16f,  24,  24,  26, 0, -1},
    { 44.50f, -28.70f, 1.52f, 1.70f, 0.04f, 0.14f,  24,  24,  26, 0, -1},
    { 44.50f, -28.70f, 1.28f, 1.85f, 0.04f, 0.14f,  24,  24,  26, 0, -1},
    // Ortsschild HESEPE West-Dorfeingang (-44,5 / -28,62): 7 Boxen
    {-45.65f, -28.62f, 0.00f, 0.12f, 0.12f, 2.20f,  95,  98, 102, 0, -1},
    {-43.35f, -28.62f, 0.00f, 0.12f, 0.12f, 2.20f,  95,  98, 102, 0, -1},
    {-44.50f, -28.62f, 1.06f, 3.10f, 0.10f, 1.22f,  24,  24,  26, 0, -1},
    {-44.50f, -28.63f, 1.14f, 2.88f, 0.12f, 1.06f, 245, 197,  24, 0, -1},
    {-44.50f, -28.70f, 1.78f, 2.10f, 0.04f, 0.16f,  24,  24,  26, 0, -1},
    {-44.50f, -28.70f, 1.52f, 1.70f, 0.04f, 0.14f,  24,  24,  26, 0, -1},
    {-44.50f, -28.70f, 1.28f, 1.85f, 0.04f, 0.14f,  24,  24,  26, 0, -1},
    // Bundesstrassen-Tafel B68/B218 an der Torweg-Kreuzung: 6 Boxen
    {  3.00f, -28.62f, 0.00f, 0.12f, 0.12f, 2.40f,  95,  98, 102, 0, -1},
    {  3.90f, -28.62f, 1.30f, 2.20f, 0.10f, 1.00f,  24,  24,  26, 0, -1},
    {  3.90f, -28.63f, 1.38f, 2.00f, 0.12f, 0.84f, 245, 197,  24, 0, -1},
    {  3.90f, -28.70f, 1.92f, 1.30f, 0.04f, 0.15f,  24,  24,  26, 0, -1},
    {  3.90f, -28.70f, 1.66f, 1.55f, 0.04f, 0.15f,  24,  24,  26, 0, -1},
    {  3.90f, -28.70f, 1.44f, 0.60f, 0.04f, 0.10f,  24,  24,  26, 0, -1},
    // Wegweiser gruen/weiss an derselben Kreuzung: 5 Boxen
    {  5.60f, -28.62f, 0.00f, 0.12f, 0.12f, 2.40f,  95,  98, 102, 0, -1},
    {  6.30f, -28.62f, 1.32f, 2.20f, 0.10f, 0.92f,  23,  92,  52, 0, -1},
    {  6.30f, -28.63f, 1.40f, 2.02f, 0.12f, 0.76f, 240, 240, 236, 0, -1},
    {  6.85f, -28.70f, 1.78f, 0.90f, 0.04f, 0.16f,  23,  92,  52, 0, -1},
    {  6.05f, -28.70f, 1.50f, 1.30f, 0.04f, 0.13f,  23,  92,  52, 0, -1},
    // Haltestelle vor dem LAB-Tor, Gehweg Westseite Torweg: 11 Boxen
    { -7.45f, -28.45f, 0.00f, 0.12f, 0.12f, 2.12f,  95,  98, 102, 0, -1},
    { -5.75f, -28.45f, 0.00f, 0.12f, 0.12f, 2.12f,  95,  98, 102, 0, -1},
    { -6.60f, -28.85f, 2.12f, 2.20f, 1.10f, 0.10f,  52, 110,  66, 0, -1},
    { -4.95f, -28.78f, 0.85f, 0.62f, 0.16f, 1.15f,  52,  54,  58, 0, -1},
    { -4.95f, -28.88f, 0.95f, 0.48f, 0.04f, 0.95f, 235, 238, 240, 0, -1},
    { -4.30f, -28.68f, 0.00f, 0.12f, 0.12f, 2.30f,  95,  98, 102, 0, -1},
    { -3.95f, -28.68f, 1.55f, 1.16f, 0.08f, 1.16f,  30, 120,  60, 0, -1},
    { -3.95f, -28.69f, 1.63f, 1.00f, 0.10f, 1.00f, 245, 197,  24, 0, -1},
    { -4.20f, -28.75f, 1.80f, 0.14f, 0.04f, 0.54f,  24,  24,  26, 0, -1},
    { -3.70f, -28.75f, 1.80f, 0.14f, 0.04f, 0.54f,  24,  24,  26, 0, -1},
    { -3.95f, -28.75f, 2.00f, 0.64f, 0.04f, 0.13f,  24,  24,  26, 0, -1},
    // Bahnuebergang am Gleisweg beim Bahnhof (51,8 / -58,2): 11 Boxen
    { 51.80f, -58.20f, 0.00f, 0.14f, 0.14f, 2.95f,  95,  98, 102, 0, -1},
    { 51.80f, -58.20f, 1.85f, 1.35f, 0.08f, 1.10f, 240, 240, 236, 0, -1},
    { 51.48f, -58.26f, 2.48f, 0.28f, 0.05f, 0.28f, 200,  32,  28, 0, -1},
    { 52.12f, -58.26f, 2.48f, 0.28f, 0.05f, 0.28f, 200,  32,  28, 0, -1},
    { 51.80f, -58.26f, 2.32f, 0.28f, 0.05f, 0.28f, 200,  32,  28, 0, -1},
    { 51.48f, -58.26f, 2.16f, 0.28f, 0.05f, 0.28f, 200,  32,  28, 0, -1},
    { 52.12f, -58.26f, 2.16f, 0.28f, 0.05f, 0.28f, 200,  32,  28, 0, -1},
    { 51.80f, -58.20f, 1.55f, 1.50f, 0.14f, 0.34f,  20,  20,  22, 0, -1},
    { 51.45f, -58.29f, 1.62f, 0.30f, 0.06f, 0.20f, 220,  40,  36, 1,  0},
    { 52.15f, -58.29f, 1.62f, 0.30f, 0.06f, 0.20f, 220,  40,  36, 1,  1},
    { 51.80f, -58.20f, 0.95f, 0.55f, 0.18f, 0.70f,  95,  98, 102, 0, -1},
};
static const int kGtaRoadsideBoxCount =
    (int)(sizeof(kGtaRoadsideBoxes) / sizeof(GtaRoadsideBox));

// Bau und Blink-Register brauchen die Helfer der Hauptdatei;
// mit GTA_ROADSIDE_NO_WORLD entfallen sie im Host-Test.
#ifndef GTA_ROADSIDE_NO_WORLD

// CpuBox-Register der zwei Warnleuchten fuer den Blink-Takt.
static int gtaRoadLampCpu[2];
static int gtaRoadLampNum = 0;

static void gtaRoadsideBuild(void) {
    int before = numCpuBoxes;
    gtaRoadLampCpu[0] = -1;
    gtaRoadLampCpu[1] = -1;
    gtaRoadLampNum = 0;
    for (int i = 0; i < kGtaRoadsideBoxCount; i++) {
        const GtaRoadsideBox *b = &kGtaRoadsideBoxes[i];
        if (numCpuBoxes >= 3000) return; // harte Decke wie Portal-Dekor
        addBoxPTex(b->x, b->y, b->z0, b->w, b->d, b->h,
                   makeColor(b->r, b->g, b->b), 0,
                   makeColor(b->r, b->g, b->b), -1, -1);
        if (lastCpuBoxIdx < 0 || lastCpuBoxIdx >= numCpuBoxes) continue;
        if (b->glow) cpuBoxes[lastCpuBoxIdx].glow = 1;
        if (b->lamp >= 0 && b->lamp < 2) {
            gtaRoadLampCpu[b->lamp] = lastCpuBoxIdx;
            gtaRoadLampNum++;
        }
    }
    printf("gta roadside built boxes=%d lamps=%d\n",
           numCpuBoxes - before, gtaRoadLampNum);
    fflush(stdout);
}

// Warnleuchten je Bildfolge schalten: im Zugfenster gegenphasig
// blinkend (1,2 Hz), sonst beide Leuchten aus (hidden).
static void gtaRoadsideCrossUpdate(float tsec) {
    int active = gtaRoadCrossExtActive >= 0 ? gtaRoadCrossExtActive
                                            : gtaRoadsideTrainActive(tsec);
    for (int i = 0; i < 2; i++) {
        int idx = gtaRoadLampCpu[i];
        int on;
        if (idx < 0 || idx >= numCpuBoxes) continue;
        if (!active) on = 0;
        else if (gtaRoadCrossExtActive >= 0) on = (i == gtaRoadCrossExtLamp);
        else on = gtaRoadsideBlinkOn(tsec, i) != 0;
        cpuBoxes[idx].hidden = on ? 0 : 1;
    }
}

#endif // GTA_ROADSIDE_NO_WORLD
#endif // ASYLHEIM_GTA_ROADSIDE_DETAILS_H
