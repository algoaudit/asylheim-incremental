// Historisches Friedhofs-Sandsteintor mit Schmiedeeisen-
// Fluegeln, offener Holz-Glockenturm (Gedaechtnis-Kapelle),
// alte Friedhofs-Wasserstelle mit Giesskannen-Staender und
// 4 schlanke Friedhofs-Zypressen mit 2 Naturstein-Baenken
// fuer Bramsche-Hesepe (PS2 AAA Grafik-Pfeiler 57,
// 1:1-Massstab; 1600 m x 1600 m, Ursprung (0,0) =
// LAB-Hallenmitte, x Ost, y Nord; Spieler 1,75 m):
// Die Anlage steht auf freier Wiesen-/Kirchenrand-Flaeche
// beim St.-Martin-Kirchhof oestlich der Kirche
// (Kirche (40,-49,5), 9 x 11 m, Kirchturm-Schaftmitte
// (45,45;-43,05), Kirchenweg-Platte x [39..41],
// y [-44,4..-35,4]; der Kirchen-Vorplatz des Pfeilers 33
// bleibt unberuehrt). Zentrum der Anlage (76,-60);
// jede Box haelt mindestens 4,50 m Abstand zu allen 154
// Strassen-Mittellinien aus hesepe_real_data.h und ist zu
// allen 219 Gebaeuden, zur Dorfgebaude-Tabelle, zu den
// Kirchen-Handboxen (Schiff, Turmschaft, Strebepfeiler,
// Portal-Vordach) und zu allen Bestands-Pfeilern
// dreidimensional disjunkt (beruehrende Bauteilfugen sind
// erlaubt, Ueberlappungen nicht; der _test prueft es exakt
// nach).
//
//   Gruppe A (12 Boxen): Historisches Friedhofs-
//     Sandsteintor bei (68,-60), Durchgang
//     Ost-West: 2 massive Sandsteinpfeiler (0..3,05 m,
//     Kappen bis 3,35 m), lichte Weite zwischen den
//     Pfeiler-Innenflaechen 3,40 m, leicht geoeffnete
//     Schmiedeeisen-Fluegel (0,10..2,25 m; je Fluegel
//     2 Stiele und Oberholm, Fluegelebene 1,45 m ab
//     Torachse, lichte Durchgangsbreite der geoeffneten
//     Fluegel 2,83 m >= 2,80 m), Bogenaufsatz
//     (3,15..3,45 m) zwischen den Kappen und warm
//     leuchtende Torlaterne (glow = 1, 2,80..3,05 m)
//     mittig unter dem Bogen.
//   Gruppe B (16 Boxen): Offener Holz-Glockenturm /
//     Gedaechtnis-Kapelle bei (78.5,-57.5):
//     Naturstein-Sockel (0..0,65 m), 4 Eichenstaender
//     (0,65..4,20 m) mit 2 Querbalken (3,35..3,60 m),
//     Glockenstuhl mit 2 Tragebalken und Bronze-Glocke
//     (3,60..4,35 m), gestuftes Ziegel-Walmdach:
//     Traufplatte (4,35..4,60 m), Mittelstufe
//     (4,60..5,05 m) und Firststufe bis 5,80 m plus
//     Kreuzspitze bis 6,10 m (Schaft und Querbalken).
//     Das warm beleuchtete Gedenkfenster (glow = 1,
//     1,40..2,30 m) sitzt in der offenen Suedseite
//     zwischen den Staendern in Augenhoehe des
//     1,75-m-Spielers (Fenstermitte 1,85 m).
//   Gruppe C (8 Boxen): Alte Friedhofs-Wasserstelle bei
//     (80.5,-63.5): Steinbecken (0..0,75 m) mit
//     eingelassener Wasserflaeche (Unterkante 0,65 m,
//     Oberkante buendig am Beckenrand), gusseiserne
//     Handschwengelpumpe (Saeule 0..1,42 m mit
//     Schwengelarm), Metall-Giesskannen-Staender
//     (2 Pfosten bis 1,85 m) mit 2 gruenen
//     Giesskannen (0..0,55 m) am Becken.
//   Gruppe D (10 Boxen): 4 schlanke Friedhofs-Zypressen
//     an den Ecken der Anlage (Stamm 0..0,90 m,
//     schlanke dunkle Krone 0,90..4,80 m; je Baum
//     2 Boxen = 8) und 2 Naturstein-Baenke (0..0,48 m;
//     Sitzhoehe 0,48 m) vor dem Glockenturm und am
//     Torweg.
//
// Alle Winkel und Lagen sind Literale; das Modul braucht
// zur Bauzeit keine Trigonometrie und enthaelt nirgends
// eine Laufzeit-Winkelfunktion. Reines C++98 (ee-g++ 3.2.3),
// kein Heap, kein STL: nur eine feste Tabelle und ein
// Host-Rueckruf wie bei gta_ps2_gfx_buecherzelle_p46.h.
// Eine Wand-Kollision meldet dieses Modul nie
// (0 Kollisionen): alle Boxen sind reine Sicht-Props.
//
// BOXBUDGET (50-FPS-Garantie): genau 46 statische Boxen
// (Deckel 46), beim Weltaufbau VOR dem Spieler-Block und
// vor dem Raumgitter gebaut, damit sie im
// gta_far_render-Spatial-Grid landen und bis 450 m sauber
// gecullt werden. Danach 0 Aufwand je Bild (kein Tick).
//
// Host-Vertrag wie bei gta_ps2_gfx_buecherzelle_p46.h:
// addBox meldet eine achsparallele Box (Mitte cx,cy,cz,
// Halbmase hx,hy,hz, reine Farbe r,g,b, Textur texId mit
// -1 = flach, 0 = TEX_STONE, 3 = TEX_WOOD bzw. 9 =
// TEX_METAL wie in main_ps2.cpp, glow 1 = Leuchtflaeche)
// und gibt den stabilen Box-Index zurueck oder -1.
// Empfohlener Adapter: appendCpuBox mit Einheitsachsen
// plus texTop/texSide/glow setzen.
#ifndef GTA_PS2_GFX_CEMETERY_BELFRY_P57_H
#define GTA_PS2_GFX_CEMETERY_BELFRY_P57_H

#include <stddef.h>

#define P57_BOX_COUNT 46
#define P57_GATE_BOXES 12
#define P57_BELFRY_BOXES 16
#define P57_PUMP_BOXES 8
#define P57_GREEN_BOXES 10

// Gruppen der Tabelle (nur Doku, Zaehhlung und Vorschau).
#define P57_KIND_GATE 0
#define P57_KIND_BELFRY 1
#define P57_KIND_PUMP 2
#define P57_KIND_GREEN 3

// Teile je Gruppe (part-Feld der Tabelle).
#define P57_PART_GATE_PILLAR 0    // Tor: Sandsteinpfeiler (2x, bis 3,05 m)
#define P57_PART_GATE_CAP 1       // Tor: Pfeilerkappe (2x, bis 3,35 m)
#define P57_PART_GATE_WING_STILE 2 // Tor: Fluegelstiel (4x, 0,10..2,25 m)
#define P57_PART_GATE_WING_RAIL 3 // Tor: Fluegel-Oberholm (2x)
#define P57_PART_GATE_ARCH 4      // Tor: Bogenaufsatz (3,15..3,45 m)
#define P57_PART_GATE_LANTERN 5   // Tor: Torlaterne (warm, glow, 2,80..3,05 m)
#define P57_PART_BF_BASE 0        // Glockenturm: Naturstein-Sockel (0..0,65 m)
#define P57_PART_BF_POST 1        // Glockenturm: Eichenstaender (4x, 0,65..4,20 m)
#define P57_PART_BF_TIE 2         // Glockenturm: Querbalken (2x, 3,35..3,60 m)
#define P57_PART_BF_BELLBEAM 3    // Glockenturm: Tragebalken (2x, 3,60..3,85 m)
#define P57_PART_BF_BELL 4        // Glockenturm: Bronze-Glocke (3,60..4,35 m)
#define P57_PART_BF_EAVE 5        // Glockenturm: Traufplatte (4,35..4,60 m)
#define P57_PART_BF_ROOFSTEP 6    // Glockenturm: Dach-Mittelstufe (4,60..5,05 m)
#define P57_PART_BF_RIDGE 7       // Glockenturm: Firststufe (bis 5,80 m)
#define P57_PART_BF_CROSS_SHAFT 8 // Glockenturm: Kreuzschaft (bis 6,10 m)
#define P57_PART_BF_CROSS_BAR 9   // Glockenturm: Kreuzbalken
#define P57_PART_BF_WINDOW 10     // Glockenturm: Gedenkfenster (warm, glow)
#define P57_PART_PU_BASIN 0       // Wasserstelle: Steinbecken (0..0,75 m)
#define P57_PART_PU_WATER 1       // Wasserstelle: Wasserflaeche (ab 0,65 m)
#define P57_PART_PU_COLUMN 2      // Wasserstelle: Pumpen-Saeule (0..1,42 m)
#define P57_PART_PU_ARM 3         // Wasserstelle: Schwengelarm
#define P57_PART_PU_RACK_POST 4   // Wasserstelle: Giesskannen-Staender (2x, bis 1,85 m)
#define P57_PART_PU_CAN 5         // Wasserstelle: Giesskanne gruen (2x, bis 0,55 m)
#define P57_PART_GR_TRUNK 0       // Zypresse: Stamm (4x, 0..0,90 m)
#define P57_PART_GR_CROWN 1       // Zypresse: dunkle Krone (4x, 0,90..4,80 m)
#define P57_PART_GR_BENCH 2       // Naturstein-Bank (2x, 0..0,48 m)

// Texturen wie in main_ps2.cpp (-1 = reine Farbe).
#define P57_TEX_FLAT (-1)
#define P57_TEX_STONE 0
#define P57_TEX_WOOD 3
#define P57_TEX_METAL 9

struct P57Def {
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

// Die 46 Boxen in Baufolge (Meter, Ursprung Hallenmitte).
// Jede Gruppe haelt ihre Bauart-Reihenfolge ein; der _test
// vergleicht diese Tabelle zeilengenau mit dem Kompilat.
static const P57Def kP57Props[P57_BOX_COUNT] = {
    // Friedhofstor (68,-60): 2 Pfeiler, 2 Kappen,
    // 2 Fluegel (je 2 Stiele + Oberholm), Bogen, Laterne
    {P57_KIND_GATE, P57_PART_GATE_PILLAR, 68.0f, -57.85f, 1.525f, 0.45f, 0.45f, 1.525f, 196, 182, 150, P57_TEX_STONE, 0},
    {P57_KIND_GATE, P57_PART_GATE_PILLAR, 68.0f, -62.15f, 1.525f, 0.45f, 0.45f, 1.525f, 196, 182, 150, P57_TEX_STONE, 0},
    {P57_KIND_GATE, P57_PART_GATE_CAP, 68.0f, -57.85f, 3.2f, 0.62f, 0.62f, 0.15f, 210, 196, 166, P57_TEX_STONE, 0},
    {P57_KIND_GATE, P57_PART_GATE_CAP, 68.0f, -62.15f, 3.2f, 0.62f, 0.62f, 0.15f, 210, 196, 166, P57_TEX_STONE, 0},
    {P57_KIND_GATE, P57_PART_GATE_WING_STILE, 68.52f, -58.55f, 1.175f, 0.035f, 0.035f, 1.075f, 38, 40, 44, P57_TEX_METAL, 0},
    {P57_KIND_GATE, P57_PART_GATE_WING_STILE, 69.82f, -58.55f, 1.175f, 0.035f, 0.035f, 1.075f, 38, 40, 44, P57_TEX_METAL, 0},
    {P57_KIND_GATE, P57_PART_GATE_WING_RAIL, 69.17f, -58.55f, 2.15f, 0.65f, 0.03f, 0.1f, 38, 40, 44, P57_TEX_METAL, 0},
    {P57_KIND_GATE, P57_PART_GATE_WING_STILE, 68.52f, -61.45f, 1.175f, 0.035f, 0.035f, 1.075f, 38, 40, 44, P57_TEX_METAL, 0},
    {P57_KIND_GATE, P57_PART_GATE_WING_STILE, 69.82f, -61.45f, 1.175f, 0.035f, 0.035f, 1.075f, 38, 40, 44, P57_TEX_METAL, 0},
    {P57_KIND_GATE, P57_PART_GATE_WING_RAIL, 69.17f, -61.45f, 2.15f, 0.65f, 0.03f, 0.1f, 38, 40, 44, P57_TEX_METAL, 0},
    {P57_KIND_GATE, P57_PART_GATE_ARCH, 68.0f, -60.0f, 3.3f, 0.55f, 2.45f, 0.15f, 178, 164, 134, P57_TEX_STONE, 0},
    {P57_KIND_GATE, P57_PART_GATE_LANTERN, 68.0f, -60.0f, 2.925f, 0.16f, 0.16f, 0.125f, 255, 196, 110, P57_TEX_FLAT, 1},
    // Glockenturm (78.5,-57.5): Sockel, 4 Staender,
    // 2 Querbalken, 2 Tragebalken, Glocke, Walmdach in
    // 3 Stufen, Kreuzspitze, Gedenkfenster Sued (glow)
    {P57_KIND_BELFRY, P57_PART_BF_BASE, 78.5f, -57.5f, 0.325f, 1.8f, 1.8f, 0.325f, 168, 162, 148, P57_TEX_STONE, 0},
    {P57_KIND_BELFRY, P57_PART_BF_POST, 79.95f, -56.05f, 2.425f, 0.12f, 0.12f, 1.775f, 110, 80, 50, P57_TEX_WOOD, 0},
    {P57_KIND_BELFRY, P57_PART_BF_POST, 79.95f, -58.95f, 2.425f, 0.12f, 0.12f, 1.775f, 110, 80, 50, P57_TEX_WOOD, 0},
    {P57_KIND_BELFRY, P57_PART_BF_POST, 77.05f, -56.05f, 2.425f, 0.12f, 0.12f, 1.775f, 110, 80, 50, P57_TEX_WOOD, 0},
    {P57_KIND_BELFRY, P57_PART_BF_POST, 77.05f, -58.95f, 2.425f, 0.12f, 0.12f, 1.775f, 110, 80, 50, P57_TEX_WOOD, 0},
    {P57_KIND_BELFRY, P57_PART_BF_TIE, 78.5f, -56.05f, 3.475f, 1.45f, 0.12f, 0.125f, 96, 68, 40, P57_TEX_WOOD, 0},
    {P57_KIND_BELFRY, P57_PART_BF_TIE, 78.5f, -58.95f, 3.475f, 1.45f, 0.12f, 0.125f, 96, 68, 40, P57_TEX_WOOD, 0},
    {P57_KIND_BELFRY, P57_PART_BF_BELLBEAM, 79.2f, -57.5f, 3.725f, 0.12f, 1.45f, 0.125f, 96, 68, 40, P57_TEX_WOOD, 0},
    {P57_KIND_BELFRY, P57_PART_BF_BELLBEAM, 77.8f, -57.5f, 3.725f, 0.12f, 1.45f, 0.125f, 96, 68, 40, P57_TEX_WOOD, 0},
    {P57_KIND_BELFRY, P57_PART_BF_BELL, 78.5f, -57.5f, 3.975f, 0.55f, 0.55f, 0.375f, 146, 104, 52, P57_TEX_METAL, 0},
    {P57_KIND_BELFRY, P57_PART_BF_EAVE, 78.5f, -57.5f, 4.475f, 2.3f, 2.3f, 0.125f, 150, 70, 50, P57_TEX_FLAT, 0},
    {P57_KIND_BELFRY, P57_PART_BF_ROOFSTEP, 78.5f, -57.5f, 4.825f, 1.55f, 1.55f, 0.225f, 160, 78, 54, P57_TEX_FLAT, 0},
    {P57_KIND_BELFRY, P57_PART_BF_RIDGE, 78.5f, -57.5f, 5.425f, 0.75f, 0.75f, 0.375f, 168, 84, 58, P57_TEX_FLAT, 0},
    {P57_KIND_BELFRY, P57_PART_BF_CROSS_SHAFT, 78.5f, -57.5f, 5.95f, 0.06f, 0.06f, 0.15f, 190, 150, 80, P57_TEX_FLAT, 0},
    {P57_KIND_BELFRY, P57_PART_BF_CROSS_BAR, 78.5f, -57.5f, 5.98f, 0.3f, 0.05f, 0.05f, 190, 150, 80, P57_TEX_FLAT, 0},
    {P57_KIND_BELFRY, P57_PART_BF_WINDOW, 78.5f, -58.95f, 1.85f, 0.85f, 0.05f, 0.45f, 255, 190, 105, P57_TEX_FLAT, 1},
    // Wasserstelle (80.5,-63.5): Becken, Wasser,
    // Pumpen-Saeule mit Schwengelarm, Staender und Kannen
    {P57_KIND_PUMP, P57_PART_PU_BASIN, 80.5f, -63.5f, 0.375f, 1.1f, 0.7f, 0.375f, 160, 156, 146, P57_TEX_STONE, 0},
    {P57_KIND_PUMP, P57_PART_PU_WATER, 80.5f, -63.5f, 0.705f, 0.92f, 0.52f, 0.055f, 36, 84, 122, P57_TEX_FLAT, 0},
    {P57_KIND_PUMP, P57_PART_PU_COLUMN, 79.15f, -62.95f, 0.71f, 0.14f, 0.14f, 0.71f, 44, 48, 54, P57_TEX_METAL, 0},
    {P57_KIND_PUMP, P57_PART_PU_ARM, 79.45f, -62.95f, 1.285f, 0.45f, 0.07f, 0.075f, 44, 48, 54, P57_TEX_METAL, 0},
    {P57_KIND_PUMP, P57_PART_PU_RACK_POST, 82.2f, -62.7f, 0.925f, 0.05f, 0.05f, 0.925f, 52, 62, 54, P57_TEX_METAL, 0},
    {P57_KIND_PUMP, P57_PART_PU_RACK_POST, 82.2f, -64.3f, 0.925f, 0.05f, 0.05f, 0.925f, 52, 62, 54, P57_TEX_METAL, 0},
    {P57_KIND_PUMP, P57_PART_PU_CAN, 82.2f, -63.12f, 0.275f, 0.24f, 0.22f, 0.275f, 46, 110, 66, P57_TEX_METAL, 0},
    {P57_KIND_PUMP, P57_PART_PU_CAN, 82.2f, -63.88f, 0.275f, 0.24f, 0.22f, 0.275f, 46, 110, 66, P57_TEX_METAL, 0},
    // Zypressen (4 Baeume: Stamm + Krone) und 2 Baenke
    {P57_KIND_GREEN, P57_PART_GR_TRUNK, 67.0f, -55.4f, 0.45f, 0.11f, 0.11f, 0.45f, 92, 68, 44, P57_TEX_WOOD, 0},
    {P57_KIND_GREEN, P57_PART_GR_CROWN, 67.0f, -55.4f, 2.85f, 0.42f, 0.42f, 1.95f, 34, 66, 40, P57_TEX_FLAT, 0},
    {P57_KIND_GREEN, P57_PART_GR_TRUNK, 83.6f, -54.8f, 0.45f, 0.11f, 0.11f, 0.45f, 92, 68, 44, P57_TEX_WOOD, 0},
    {P57_KIND_GREEN, P57_PART_GR_CROWN, 83.6f, -54.8f, 2.85f, 0.42f, 0.42f, 1.95f, 34, 66, 40, P57_TEX_FLAT, 0},
    {P57_KIND_GREEN, P57_PART_GR_TRUNK, 83.8f, -64.8f, 0.45f, 0.11f, 0.11f, 0.45f, 92, 68, 44, P57_TEX_WOOD, 0},
    {P57_KIND_GREEN, P57_PART_GR_CROWN, 83.8f, -64.8f, 2.85f, 0.42f, 0.42f, 1.95f, 34, 66, 40, P57_TEX_FLAT, 0},
    {P57_KIND_GREEN, P57_PART_GR_TRUNK, 66.8f, -64.4f, 0.45f, 0.11f, 0.11f, 0.45f, 92, 68, 44, P57_TEX_WOOD, 0},
    {P57_KIND_GREEN, P57_PART_GR_CROWN, 66.8f, -64.4f, 2.85f, 0.42f, 0.42f, 1.95f, 34, 66, 40, P57_TEX_FLAT, 0},
    {P57_KIND_GREEN, P57_PART_GR_BENCH, 78.5f, -60.6f, 0.24f, 0.95f, 0.28f, 0.24f, 170, 166, 156, P57_TEX_STONE, 0},
    {P57_KIND_GREEN, P57_PART_GR_BENCH, 71.8f, -62.6f, 0.24f, 0.28f, 0.95f, 0.24f, 170, 166, 156, P57_TEX_STONE, 0},
};

// Host-Rueckruf (siehe Kopf). ctx wird unveraendert durchgereicht.
typedef int (*P57AddBoxFn)(void *ctx, float cx, float cy, float cz,
                           float hx, float hy, float hz,
                           int r, int g, int b, int texId, int glow);

struct P57Host {
    P57AddBoxFn addBox;
    void *ctx;
};

// Laufzustand: gebaute Box-Indizes je Tabelleneintrag (-1 = keine
// Box abgelehnt) plus ehrliche Zaehler fuer Test und Diagnose.
struct P57State {
    int built;
    int boxIdx[P57_BOX_COUNT];
    int builtBoxes;
};

static inline int p57BoxCount(void) {
    return P57_BOX_COUNT;
}

// Standort und Masse einer Tabellenbox lesen (1 = ok, 0 = falsch).
static inline int p57BoxDef(int idx, const P57Def **out) {
    if (idx < 0 || idx >= P57_BOX_COUNT) return 0;
    if (out == NULL) return 0;
    *out = &kP57Props[idx];
    return 1;
}

// Zustand nullen (Box-Indizes zuruecksetzen).
static inline void p57Reset(P57State *st) {
    int i;
    if (st == NULL) return;
    st->built = 0;
    for (i = 0; i < P57_BOX_COUNT; i++) st->boxIdx[i] = -1;
    st->builtBoxes = 0;
}

// Alle 46 Boxen einmalig an den Host melden: genau ein addBox je
// Tabelleneintrag, keine Wandkollisionen, kein Tick.
// Rueckgabe ist die Zahl erfolgreich gebuchter Boxen (0 ohne
// Zustand oder Host). Der Host muss VOR dem Spieler-Block
// aufgerufen werden, damit die Boxen statisch im Grid landen.
static inline int p57Build(P57State *st, P57Host *host) {
    int i;
    int built = 0;
    if (st == NULL) return 0;
    p57Reset(st);
    if (host == NULL || host->addBox == NULL) return 0;
    for (i = 0; i < P57_BOX_COUNT; i++) {
        const P57Def *d = &kP57Props[i];
        int idx = host->addBox(host->ctx, d->x, d->y, d->cz,
                               d->hx, d->hy, d->hz,
                               d->r, d->g, d->b, d->texId, d->glow);
        st->boxIdx[i] = idx;
        if (idx >= 0) built++;
    }
    st->builtBoxes = built;
    st->built = 1;
    return built;
}

#endif // GTA_PS2_GFX_CEMETERY_BELFRY_P57_H
