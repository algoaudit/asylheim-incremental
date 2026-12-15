// Fahrradwerkstatt: Werkhuette (5 x 4 m, Koerper bis
// 2,60 m, Dach bis 2,90 m) mit Tuer, Leuchtfenster und
// Leuchtschild an der Suedseite sowie Ersatzrad an der
// Ostwand, Montagestaender (Basis, Pfosten, Klemme) mit
// rotationsfest eingespanntem Fahrrad (2 Raeder 0,68 m,
// Oberrohr, Unterrohr, Sattel, Lenker, Kurbel; Rad
// schwebt 0,54 m ueber dem Boden, Oberkante 1,36 m),
// angelehntes Zweitrad (Raeder, Rahmenrohr, Sattel,
// Lenker, Oberkante 0,82 m), Werkbank (Platte 0,95 m),
// Ersatzteilregal (3 Boeden bis 1,73 m, Teilekisten bis
// 1,98 m, Seitenwaende 2,00 m), Luftpumpe (Fuss,
// Zylinder, T-Griff bis 0,82 m), Reifenstapel und
// Werkzeugkiste, Zaun (1,60 m) mit blauem Tor und
// 2 Hofleuchten (Koepfe 3,20..3,42 m) (PS2-Grafik).
// Ursprung (0,0) = Hallenmittelpunkt, x Ost, y Nord. Alle
// Masse in Metern im echten 1:1-Massstab (Spieler 1,75 m).
// Reines C++98 (ee-g++ 3.2.3), kein Heap, kein STL, keine
// Laufzeit-Trig: nur eine const-Tabelle und Host-Rueckrufe.
//
// Budget (statisch, 0 Laufzeit-Kosten): genau 44 Boxen
// (P77_BOX_COUNT = 44), 0 neue Wandkollisionen, 0 neue
// Texturen. Der Boot-Hook laeuft im Weltaufbau VOR dem
// Spieler-Block, also landen alle Boxen im statischen
// Bereich (< playerCpuStart) im gta_far_render-Grid:
// kein Tick, keine Updates, keine neuen Texturen im VRAM.
// Nur emissives Licht (4 glow-Flaechen), keine PointLights.
//
// Lage (gegen hesepe_real_data.h, village_data.h mit
// kOsmRoadSegs und kVillageBuildings sowie allen
// Bestands-Headern geprueft): Die Anlage steht
// nordwestlich der Halle auf freier Flaeche mit Mitte
// (-150,310), Fussabdruck x [-170,-130], y [296,324]:
// Werkhuette im Nordwesten, Montagestaender mit Rad
// im Norden daneben, Zweitrad daneben, Werkbank im
// Suedwesten der Huette, Ersatzteilregal im Nordosten,
// Luftpumpe in der Hofmitte, Reifenstapel und
// Werkzeugkiste im Suedosten, Zaun auf der Sued- und
// Ostgrenze mit Tor im Suedzaun und 2 Leuchten in den
// Hofecken. Nordwest-Lage: Fussabdruck-Kante 130 m
// westlich der y-Achse (x = 0) und 296 m noerdlich der
// x-Achse (y = 0), also zu beiden Achsen > 30 m.
// Kleinste Abstaende jeder Box-Kante: zu Strassenachsen
// ueber 40 m (Real und OSM, gefordert >= 4,5 m), zur
// Gleisachse (Typ 5) ueber 1200 m fern (gefordert
// >= 5,5 m), zu allen Gebaeuden beider Tabellen ueber
// 40 m (gefordert >= 3 m, 3D-disjunkt). Der Fussabdruck
// liegt ausserhalb der Hallen-Ausschlusszone
// x [-45,45], y [-45,45]. Zu allen Bestands-Boxen gibt
// es keine 3D-Ueberlappung, zu den Mittelpunkten aller
// Bestands-Pfeiler bleiben ueber 25 m Abstand (Kante).
//
// Abgrenzung zu Bestandsmotiven (kein Doppel): Die
// Anlage ist eine Reparatur-Werkstatt mit eingespanntem
// Rad auf dem Montagestaender, angelehntem Zweitrad,
// Werkbank, Ersatzteilregal und Luftpumpe - nicht die
// Fahrrad-Abstellmotive (Anlehnbuegel P34, Fahrradboxen
// P54, Campus-Unterstand P29, Schulhof-Unterstand P38,
// Hof-Staender und E-Bike-Ladestationen P49): kein
// Parkbuegel, keine Ladebox, kein Unterstandsdach,
// keine Ladesaeule. Die Werkhuette ist kein Schmiede-
// oder Buero-Pavillon der Nachbar-Pfeiler (kein Amboss,
// keine Esse, kein Fensterband).
//
// Bestandteile (44 Boxen):
//   Gruppe A Werkhuette (6): Koerper (z 0,00..2,60),
//     Dachplatte (z 2,60..2,90), Tuer (z 0,10..2,00),
//     leuchtendes Fenster (glow = 1, z 1,25..2,15) und
//     leuchtendes Schild (glow = 1, z 2,18..2,52) an der
//     Suedseite, Ersatzrad an der Ostwand (z 0,00..0,70).
//   Gruppe B Montagestaender mit Rad (10): Basis
//     (z 0,00..0,12), Pfosten (z 0,12..0,58), Klemme
//     (z 0,62..0,70), Hinterrad und Vorderrad
//     (z 0,54..1,24), Oberrohr (z 1,12..1,24),
//     Unterrohr (z 0,78..1,12), Sattel (z 1,24..1,36),
//     Lenker (z 1,24..1,36) und Kurbel (z 0,58..0,78).
//   Gruppe C Angelehntes Rad (5): Hinterrad und
//     Vorderrad (z 0,00..0,70), Rahmenrohr
//     (z 0,58..0,70), Sattel und Lenker (z 0,70..0,82).
//   Gruppe D Werkbank (3): 2 Bein-Paneele
//     (z 0,00..0,80) und Platte (z 0,80..0,95).
//   Gruppe E Ersatzteilregal (6): 2 Seitenwaende
//     (z 0,00..2,00), 3 Boeden (z 0,375..0,525,
//     0,975..1,125 und 1,575..1,725) und Teilekisten
//     auf dem Oberboden (z 1,725..1,975).
//   Gruppe F Luftpumpe (3): Fuss (z 0,00..0,10),
//     Zylinder (z 0,10..0,74) und T-Griff
//     (z 0,74..0,82).
//   Gruppe G Reifen und Kiste (3): 2 gestapelte
//     Reifen (z 0,00..0,24 und 0,24..0,48) und
//     Werkzeugkiste (z 0,00..0,50).
//   Gruppe H Zaun und Tor (4): Zaunplatten an der
//     Sued- und Ostgrenze (z 0,00..1,60) und blaues
//     Eingangstor im Suedzaun.
//   Gruppe I Leuchten (4): 2 Stahlmasten
//     (Schaft z 0,00..3,20) mit warm-weissen
//     Leuchtkopfen (glow = 1, z 3,20..3,42).
//
// Host-Vertrag wie bei gta_ps2_gfx_stellwerk_p64.h:
// addBox meldet eine achsparallele Box (Mitte cx,cy,cz,
// Halbmase hx,hy,hz, Textur texId wie TEX_* in
// main_ps2.cpp, reine Farbe r,g,b, glow 1 = Leucht-
// flaeche) und gibt den stabilen Box-Index zurueck oder
// -1. Empfohlener Adapter: appendCpuBox plus
// texTop/texSide/glow setzen. Alle 44 Boxen sind
// achsparallele Literale (0 Laufzeit-Trig). Innerhalb
// der Tabelle beruehren sich die Boxen nur an den
// konstruktiven Verbindungsflaechen (Pfosten/Kurbel,
// Rohr/Rohr, Rad/Hubkante, Bord/Seitenwand,
// Mast/Leuchtkopf).
#ifndef GTA_PS2_GFX_FAHRRADWERKSTATT_P77_H
#define GTA_PS2_GFX_FAHRRADWERKSTATT_P77_H

#include <stddef.h>

#define P77_BOX_COUNT 44
#define P77_HUT_BOXES 6
#define P77_STAND_BOXES 10
#define P77_BIKE_BOXES 5
#define P77_BENCH_BOXES 3
#define P77_SHELF_BOXES 6
#define P77_PUMP_BOXES 3
#define P77_YARD_BOXES 3
#define P77_FENCE_BOXES 4
#define P77_LAMP_BOXES 4
#define P77_KIND_HUT 0
#define P77_KIND_STAND 1
#define P77_KIND_BIKE 2
#define P77_KIND_BENCH 3
#define P77_KIND_SHELF 4
#define P77_KIND_PUMP 5
#define P77_KIND_YARD 6
#define P77_KIND_FENCE 7
#define P77_KIND_LAMP 8

#define P77_PART_HUT_BODY 0
#define P77_PART_HUT_ROOF 1
#define P77_PART_HUT_DOOR 2
#define P77_PART_HUT_WINDOW 3
#define P77_PART_HUT_SIGN 4
#define P77_PART_HUT_SPARE_WHEEL 5
#define P77_PART_STAND_BASE 0
#define P77_PART_STAND_POST 1
#define P77_PART_STAND_CLAMP 2
#define P77_PART_STAND_WHEEL_R 3
#define P77_PART_STAND_WHEEL_F 4
#define P77_PART_STAND_FRAME_TOP 5
#define P77_PART_STAND_FRAME_DOWN 6
#define P77_PART_STAND_SEAT 7
#define P77_PART_STAND_HANDLEBAR 8
#define P77_PART_STAND_CRANK 9
#define P77_PART_BIKE_WHEEL_R 0
#define P77_PART_BIKE_WHEEL_F 1
#define P77_PART_BIKE_FRAME 2
#define P77_PART_BIKE_SEAT 3
#define P77_PART_BIKE_HANDLEBAR 4
#define P77_PART_BENCH_LEG_W 0
#define P77_PART_BENCH_LEG_E 1
#define P77_PART_BENCH_TOP 2
#define P77_PART_SHELF_SIDE_W 0
#define P77_PART_SHELF_SIDE_E 1
#define P77_PART_SHELF_SHELF_LOW 2
#define P77_PART_SHELF_SHELF_MID 3
#define P77_PART_SHELF_SHELF_HIGH 4
#define P77_PART_SHELF_PARTS 5
#define P77_PART_PUMP_BASE 0
#define P77_PART_PUMP_BODY 1
#define P77_PART_PUMP_HANDLE 2
#define P77_PART_YARD_TIRE_LOW 0
#define P77_PART_YARD_TIRE_HIGH 1
#define P77_PART_YARD_TOOLBOX 2
#define P77_PART_FENCE_SW 0
#define P77_PART_FENCE_GATE 1
#define P77_PART_FENCE_SE 2
#define P77_PART_FENCE_E 3
#define P77_PART_LAMP_POST 0
#define P77_PART_LAMP_HEAD 1

// Texturen wie TEX_* in main_ps2.cpp (0 Stein, 3 Holz, 9 Metall).
#define P77_TEX_STONE 0
#define P77_TEX_WOOD 3
#define P77_TEX_METAL 9
#define P77_TEX_FLAT (-1)

struct P77Def {
    int kind;
    int part;
    float x;
    float y;
    float cz;
    float hx;
    float hy;
    float hz;
    int r;
    int g;
    int b;
    int texId;
    int glow;
};

// Die 44 Werkstatt-Boxen in Baufolge (Meter, Ursprung
// Hallenmitte). Der _test vergleicht diese Tabelle
// zeilengenau mit dem Kompilat.
static const P77Def kP77Werkstatt[P77_BOX_COUNT] = {
    {P77_KIND_HUT, P77_PART_HUT_BODY, -163.0f, 317.0f, 1.3f, 2.5f, 2.0f, 1.3f, 232, 220, 198, P77_TEX_STONE, 0},
    {P77_KIND_HUT, P77_PART_HUT_ROOF, -163.0f, 317.0f, 2.75f, 2.8f, 2.3f, 0.15f, 72, 76, 84, P77_TEX_METAL, 0},
    {P77_KIND_HUT, P77_PART_HUT_DOOR, -163.0f, 314.94f, 1.05f, 0.55f, 0.06f, 0.95f, 96, 72, 46, P77_TEX_WOOD, 0},
    {P77_KIND_HUT, P77_PART_HUT_WINDOW, -164.5f, 314.94f, 1.7f, 0.7f, 0.06f, 0.45f, 255, 238, 200, P77_TEX_FLAT, 1},
    {P77_KIND_HUT, P77_PART_HUT_SIGN, -163.0f, 314.95f, 2.35f, 1.4f, 0.05f, 0.17f, 255, 238, 200, P77_TEX_FLAT, 1},
    {P77_KIND_HUT, P77_PART_HUT_SPARE_WHEEL, -160.46f, 317.0f, 0.35f, 0.035f, 0.34f, 0.35f, 38, 38, 42, P77_TEX_METAL, 0},
    {P77_KIND_STAND, P77_PART_STAND_BASE, -153.0f, 318.0f, 0.06f, 0.9f, 0.5f, 0.06f, 70, 74, 80, P77_TEX_METAL, 0},
    {P77_KIND_STAND, P77_PART_STAND_POST, -153.0f, 318.0f, 0.35f, 0.07f, 0.07f, 0.23f, 96, 100, 106, P77_TEX_METAL, 0},
    {P77_KIND_STAND, P77_PART_STAND_CLAMP, -153.0f, 318.12f, 0.66f, 0.22f, 0.06f, 0.04f, 62, 64, 68, P77_TEX_METAL, 0},
    {P77_KIND_STAND, P77_PART_STAND_WHEEL_R, -153.55f, 318.0f, 0.89f, 0.34f, 0.035f, 0.35f, 38, 38, 42, P77_TEX_METAL, 0},
    {P77_KIND_STAND, P77_PART_STAND_WHEEL_F, -152.45f, 318.0f, 0.89f, 0.34f, 0.035f, 0.35f, 38, 38, 42, P77_TEX_METAL, 0},
    {P77_KIND_STAND, P77_PART_STAND_FRAME_TOP, -153.0f, 318.0f, 1.18f, 0.21f, 0.05f, 0.06f, 178, 52, 44, P77_TEX_METAL, 0},
    {P77_KIND_STAND, P77_PART_STAND_FRAME_DOWN, -152.95f, 318.0f, 0.95f, 0.06f, 0.05f, 0.17f, 178, 52, 44, P77_TEX_METAL, 0},
    {P77_KIND_STAND, P77_PART_STAND_SEAT, -153.15f, 318.0f, 1.3f, 0.16f, 0.09f, 0.06f, 70, 50, 36, P77_TEX_FLAT, 0},
    {P77_KIND_STAND, P77_PART_STAND_HANDLEBAR, -152.79f, 318.0f, 1.3f, 0.06f, 0.28f, 0.06f, 150, 154, 160, P77_TEX_METAL, 0},
    {P77_KIND_STAND, P77_PART_STAND_CRANK, -153.0f, 318.0f, 0.68f, 0.12f, 0.04f, 0.1f, 62, 64, 68, P77_TEX_METAL, 0},
    {P77_KIND_BIKE, P77_PART_BIKE_WHEEL_R, -145.55f, 318.0f, 0.35f, 0.34f, 0.035f, 0.35f, 38, 38, 42, P77_TEX_METAL, 0},
    {P77_KIND_BIKE, P77_PART_BIKE_WHEEL_F, -144.45f, 318.0f, 0.35f, 0.34f, 0.035f, 0.35f, 38, 38, 42, P77_TEX_METAL, 0},
    {P77_KIND_BIKE, P77_PART_BIKE_FRAME, -145.0f, 318.0f, 0.64f, 0.21f, 0.05f, 0.06f, 44, 84, 150, P77_TEX_METAL, 0},
    {P77_KIND_BIKE, P77_PART_BIKE_SEAT, -145.15f, 318.0f, 0.76f, 0.16f, 0.09f, 0.06f, 70, 50, 36, P77_TEX_FLAT, 0},
    {P77_KIND_BIKE, P77_PART_BIKE_HANDLEBAR, -144.79f, 318.0f, 0.76f, 0.06f, 0.28f, 0.06f, 150, 154, 160, P77_TEX_METAL, 0},
    {P77_KIND_BENCH, P77_PART_BENCH_LEG_W, -162.4f, 308.0f, 0.4f, 0.08f, 0.7f, 0.4f, 110, 82, 54, P77_TEX_WOOD, 0},
    {P77_KIND_BENCH, P77_PART_BENCH_LEG_E, -159.6f, 308.0f, 0.4f, 0.08f, 0.7f, 0.4f, 110, 82, 54, P77_TEX_WOOD, 0},
    {P77_KIND_BENCH, P77_PART_BENCH_TOP, -161.0f, 308.0f, 0.875f, 1.6f, 0.85f, 0.075f, 150, 116, 78, P77_TEX_WOOD, 0},
    {P77_KIND_SHELF, P77_PART_SHELF_SIDE_W, -141.0f, 317.0f, 1.0f, 0.08f, 0.45f, 1.0f, 120, 92, 62, P77_TEX_WOOD, 0},
    {P77_KIND_SHELF, P77_PART_SHELF_SIDE_E, -137.0f, 317.0f, 1.0f, 0.08f, 0.45f, 1.0f, 120, 92, 62, P77_TEX_WOOD, 0},
    {P77_KIND_SHELF, P77_PART_SHELF_SHELF_LOW, -139.0f, 317.0f, 0.45f, 1.92f, 0.45f, 0.075f, 196, 164, 112, P77_TEX_WOOD, 0},
    {P77_KIND_SHELF, P77_PART_SHELF_SHELF_MID, -139.0f, 317.0f, 1.05f, 1.92f, 0.45f, 0.075f, 202, 170, 118, P77_TEX_WOOD, 0},
    {P77_KIND_SHELF, P77_PART_SHELF_SHELF_HIGH, -139.0f, 317.0f, 1.65f, 1.92f, 0.45f, 0.075f, 208, 178, 126, P77_TEX_WOOD, 0},
    {P77_KIND_SHELF, P77_PART_SHELF_PARTS, -139.0f, 317.0f, 1.85f, 1.8f, 0.38f, 0.125f, 140, 144, 150, P77_TEX_METAL, 0},
    {P77_KIND_PUMP, P77_PART_PUMP_BASE, -156.0f, 311.0f, 0.05f, 0.35f, 0.25f, 0.05f, 62, 64, 68, P77_TEX_METAL, 0},
    {P77_KIND_PUMP, P77_PART_PUMP_BODY, -156.0f, 311.0f, 0.42f, 0.07f, 0.07f, 0.32f, 190, 60, 48, P77_TEX_METAL, 0},
    {P77_KIND_PUMP, P77_PART_PUMP_HANDLE, -156.0f, 311.0f, 0.78f, 0.28f, 0.05f, 0.04f, 96, 74, 50, P77_TEX_WOOD, 0},
    {P77_KIND_YARD, P77_PART_YARD_TIRE_LOW, -140.2f, 307.0f, 0.12f, 0.35f, 0.35f, 0.12f, 40, 40, 44, P77_TEX_FLAT, 0},
    {P77_KIND_YARD, P77_PART_YARD_TIRE_HIGH, -140.2f, 307.0f, 0.36f, 0.35f, 0.35f, 0.12f, 48, 48, 52, P77_TEX_FLAT, 0},
    {P77_KIND_YARD, P77_PART_YARD_TOOLBOX, -137.8f, 307.0f, 0.25f, 0.55f, 0.3f, 0.25f, 170, 50, 44, P77_TEX_METAL, 0},
    {P77_KIND_FENCE, P77_PART_FENCE_SW, -162.0f, 296.05f, 0.8f, 8.0f, 0.05f, 0.8f, 96, 104, 110, P77_TEX_METAL, 0},
    {P77_KIND_FENCE, P77_PART_FENCE_GATE, -152.0f, 296.05f, 0.8f, 2.0f, 0.05f, 0.8f, 52, 96, 150, P77_TEX_METAL, 0},
    {P77_KIND_FENCE, P77_PART_FENCE_SE, -140.0f, 296.05f, 0.8f, 10.0f, 0.05f, 0.8f, 96, 104, 110, P77_TEX_METAL, 0},
    {P77_KIND_FENCE, P77_PART_FENCE_E, -130.05f, 310.05f, 0.8f, 0.05f, 13.95f, 0.8f, 96, 104, 110, P77_TEX_METAL, 0},
    {P77_KIND_LAMP, P77_PART_LAMP_POST, -168.5f, 298.0f, 1.6f, 0.07f, 0.07f, 1.6f, 96, 100, 106, P77_TEX_METAL, 0},
    {P77_KIND_LAMP, P77_PART_LAMP_HEAD, -168.5f, 298.0f, 3.31f, 0.22f, 0.22f, 0.11f, 255, 238, 200, P77_TEX_FLAT, 1},
    {P77_KIND_LAMP, P77_PART_LAMP_POST, -131.0f, 322.0f, 1.6f, 0.07f, 0.07f, 1.6f, 96, 100, 106, P77_TEX_METAL, 0},
    {P77_KIND_LAMP, P77_PART_LAMP_HEAD, -131.0f, 322.0f, 3.31f, 0.22f, 0.22f, 0.11f, 255, 238, 200, P77_TEX_FLAT, 1},

};

// Host-Rueckruf (siehe Kopf). ctx wird unveraendert durchgereicht.
typedef int (*P77AddBoxFn)(void *ctx, float cx, float cy, float cz,
                           float hx, float hy, float hz,
                           int texId, int r, int g, int b, int glow);

struct P77Host {
    P77AddBoxFn addBox;
    void *ctx;
};

// Laufzustand: gebaute Box-Indizes je Tabelleneintrag (-1 =
// keine Box abgelehnt) plus ehrliche Zaehler fuer Test und
// Diagnose.
struct P77State {
    int built;
    int boxIdx[P77_BOX_COUNT];
    int builtBoxes;
};

static inline int p77BoxCount(void) {
    return P77_BOX_COUNT;
}

// Standort und Masse einer Tabellenbox lesen (1 = ok, 0 = falsch).
static inline int p77BoxDef(int idx, const P77Def **out) {
    if (idx < 0 || idx >= P77_BOX_COUNT) return 0;
    if (out == NULL) return 0;
    *out = &kP77Werkstatt[idx];
    return 1;
}

// Zustand nullen (Box-Indizes zuruecksetzen).
static inline void p77Reset(P77State *st) {
    int i;
    if (st == NULL) return;
    st->built = 0;
    for (i = 0; i < P77_BOX_COUNT; i++) st->boxIdx[i] = -1;
    st->builtBoxes = 0;
}

// Alle 44 Werkstatt-Boxen einmalig an den Host melden:
// genau ein addBox je Tabelleneintrag, keine
// Wandkollisionen, kein Tick. Rueckgabe ist die Zahl
// erfolgreich gebuchter Boxen (0 ohne Zustand oder Host).
// Der Host muss VOR dem Spieler-Block aufgerufen werden,
// damit die Boxen statisch im Grid landen.
static inline int p77Build(P77State *st, P77Host *host) {
    int i;
    int built = 0;
    if (st == NULL) return 0;
    p77Reset(st);
    if (host == NULL || host->addBox == NULL) return 0;
    for (i = 0; i < P77_BOX_COUNT; i++) {
        const P77Def *d = &kP77Werkstatt[i];
        int idx = host->addBox(host->ctx, d->x, d->y, d->cz,
                               d->hx, d->hy, d->hz, d->texId,
                               d->r, d->g, d->b, d->glow);
        st->boxIdx[i] = idx;
        if (idx >= 0) built++;
    }
    st->built = built;
    st->builtBoxes = built;
    return built;
}

#endif // GTA_PS2_GFX_FAHRRADWERKSTATT_P77_H
