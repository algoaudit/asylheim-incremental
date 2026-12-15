// Outdoor-Freibad: offenes Schwimmbecken mit hellem
// Betonrand, zwei Wasserflaechen in Blautoenen knapp
// unter der Randoberkante, Startbloecken, Sprungturm
// mit 3-m-Brett und Leiter, Bademeisterstuhl, drei
// Umkleidekabinen in einer Reihe, Duschbogen,
// Beachvolleyball-Netz, Liegeflaechen-Platten, Zaun
// mit Eingangstor und 3 Leuchten (PS2-Grafik).
// Ursprung (0,0) = Hallenmittelpunkt, x Ost, y Nord. Alle
// Masse in Metern im echten 1:1-Massstab (Spieler 1,75 m).
// Reines C++98 (ee-g++ 3.2.3), kein Heap, kein STL, keine
// Laufzeit-Trig: nur eine const-Tabelle und Host-Rueckrufe.
//
// Budget (statisch, 0 Laufzeit-Kosten): genau 46 Boxen
// (P68_BOX_COUNT = 46), 0 neue Wandkollisionen, 0 neue
// Texturen. Der Boot-Hook laeuft im Weltaufbau VOR dem
// Spieler-Block, also landen alle Boxen im statischen
// Bereich (< playerCpuStart) im gta_far_render-Grid:
// kein Tick, keine Updates, keine neuen Texturen im VRAM.
//
// Lage (gegen hesepe_real_data.h und alle Bestands-
// Header geprueft): Die Anlage steht nordwestlich der
// Halle in der freien Flaeche x [-89,-51], y [24,48],
// Mitte (-70,36): Becken x [-84,5,-61,5], y [30,5,41,5],
// Kabinenreihe am suedlichen Liegeweg bei y = 27,5,
// Volleyball-Platte am Ostrand bei x = -56, Zaun auf
// der Grundstuecksgrenze und 3 Leuchten in den Ecken.
// Kleinster Abstand jeder Box-Kante zu allen Strassen-
// und Gleisachsen aus den Real-Daten: ueber 50 m (Gleis
// Typ 5 ueber 1000 m fern, gefordert >= 5,5 m). Alle
// Gebaeude bleiben 3D-disjunkt frei (kleinster Abstand
// ueber 1,5 m). Der Footprint liegt ausserhalb der
// Hallen-Ausschlusszone x [-45,45], y [-45,45]. Zu den
// Mittelpunkten aller Bestands-Pfeiler bleiben ueber
// 70 m Abstand (gefordert >= 25 m), und zu allen
// Bestands-Boxen gibt es keine 3D-Ueberlappung.
//
// Bestandteile (46 Boxen):
//   Gruppe A Becken (6): 4 helle Betonrand-Mauern
//     (z 0,00..0,50) um das Becken und 2 Wasserflaechen
//     in Hell- und Tiefblau (z 0,25..0,35), also 0,15 m
//     unter der Randoberkante.
//   Gruppe B Start und Turm (10): 3 Startbloecke am
//     Ostrand (z 0,00..0,70), Sprungturm-Pfeiler
//     (z 0,00..3,00) mit Plattform (z 3,00..3,15) und
//     3-m-Sprungbrett nach Osten ueber das Wasser
//     (z 3,15..3,25), Leiter an der Westseite mit
//     2 Holmen (z 0,00..3,00) und 2 Sprossen.
//   Gruppe C Kabinen und Dusche (9): 3 Umkleide-
//     kabinen in einer Reihe am Suedweg (Koerper
//     z 0,00..2,20, Tuerplatten z 0,25..1,95 an der
//     Nordseite) und Duschbogen am Westende des
//     Suedwegs (2 Pfosten ab Plattenoberkante
//     z 0,12..2,42 mit Querbalken z 2,42..2,62).
//   Gruppe D Aufsicht und Netz (7): Bademeisterstuhl
//     am Nordrand (Sitz z 1,80..1,95 auf 2 roten
//     Beinplatten z 0,00..1,80, Rueckenlehne
//     z 1,95..2,80) und Beachvolleyball-Netz am
//     Ostrand (2 Holzpfosten ab Platte z 0,12..2,36
//     mit weissem Netzbands z 1,95..2,25 dazwischen).
//   Gruppe E Platten und Zaun (8): 2 Liegeflaechen-
//     Platten (Ostsonnendeck und Suedweg, je
//     z 0,00..0,12), Zaunplatten auf der Grenze
//     (Nord, Ost, West und Sued in 2 Feldern,
//     z 0,00..1,70) und das Eingangstor im Suedzaun
//     bei x [-57,-54].
//   Gruppe F Leuchten (6): 3 Stahlmasten in den
//     Ecken (Schaft z 0,00..3,20) mit warm-weissen
//     Leuchtkopfen (glow = 1, z 3,20..3,42).
//
// Host-Vertrag wie bei gta_ps2_gfx_stellwerk_p64.h:
// addBox meldet eine achsparallele Box (Mitte cx,cy,cz,
// Halbmase hx,hy,hz, Textur texId wie TEX_* in
// main_ps2.cpp, reine Farbe r,g,b, glow 1 = Leucht-
// flaeche) und gibt den stabilen Box-Index zurueck oder
// -1. Empfohlener Adapter: appendCpuBox plus
// texTop/texSide/glow setzen. Alle 46 Boxen sind
// achsparallele Literale (0 Laufzeit-Trig). Innerhalb
// der Tabelle beruehren sich die Boxen nur an den
// konstruktiven Verbindungsflaechen (Rand/Wasser,
// Brett/Plattform, Pfosten/Platte, Mast/Kopf).
#ifndef GTA_PS2_GFX_FREIBAD_P68_H
#define GTA_PS2_GFX_FREIBAD_P68_H

#include <stddef.h>

#define P68_BOX_COUNT 46
#define P68_BASIN_BOXES 6
#define P68_STARTDIVE_BOXES 10
#define P68_CABIN_BOXES 9
#define P68_GUARDNET_BOXES 7
#define P68_DECKFENCE_BOXES 8
#define P68_LAMP_BOXES 6

// Gruppen der Tabelle (nur Doku, Zaehlung und Vorschau).
#define P68_KIND_BASIN 0
#define P68_KIND_STARTDIVE 1
#define P68_KIND_CABIN 2
#define P68_KIND_GUARDNET 3
#define P68_KIND_DECKFENCE 4
#define P68_KIND_LAMP 5

// Teile je Gruppe (part-Feld der Tabelle).
#define P68_PART_RIM_N 0        // Becken: Randmauer Nord
#define P68_PART_RIM_S 1        // Becken: Randmauer Sued
#define P68_PART_RIM_W 2        // Becken: Randmauer West
#define P68_PART_RIM_E 3        // Becken: Randmauer Ost
#define P68_PART_WATER_W 4      // Becken: Wasser West (hellblau)
#define P68_PART_WATER_E 5      // Becken: Wasser Ost (tiefblau)
#define P68_PART_BLOCK_A 0      // Start: Startblock suedlich
#define P68_PART_BLOCK_B 1      // Start: Startblock Mitte
#define P68_PART_BLOCK_C 2      // Start: Startblock noerdlich
#define P68_PART_TOWER 3        // Turm: Pfeiler
#define P68_PART_PLATFORM 4     // Turm: Plattform
#define P68_PART_BOARD 5        // Turm: Sprungbrett
#define P68_PART_RAIL_N 6       // Leiter: Holm Nord
#define P68_PART_RAIL_S 7       // Leiter: Holm Sued
#define P68_PART_RUNG_A 8       // Leiter: Sprosse unten
#define P68_PART_RUNG_B 9       // Leiter: Sprosse oben
#define P68_PART_CABIN_A 0      // Kabine: Koerper West
#define P68_PART_CABIN_B 1      // Kabine: Koerper Mitte
#define P68_PART_CABIN_C 2      // Kabine: Koerper Ost
#define P68_PART_DOOR_A 3       // Kabine: Tuer West
#define P68_PART_DOOR_B 4       // Kabine: Tuer Mitte
#define P68_PART_DOOR_C 5       // Kabine: Tuer Ost
#define P68_PART_SHOWER_POST_A 6 // Dusche: Pfosten suedlich
#define P68_PART_SHOWER_POST_B 7 // Dusche: Pfosten noerdlich
#define P68_PART_SHOWER_BAR 8   // Dusche: Querbalken
#define P68_PART_SEAT 0         // Bademeister: Sitz
#define P68_PART_LEG_W 1        // Bademeister: Beinplatte West
#define P68_PART_LEG_E 2        // Bademeister: Beinplatte Ost
#define P68_PART_BACK 3         // Bademeister: Rueckenlehne
#define P68_PART_NET_POST_A 4   // Volleyball: Pfosten suedlich
#define P68_PART_NET_POST_B 5   // Volleyball: Pfosten noerdlich
#define P68_PART_NET_BAND 6     // Volleyball: Netzband
#define P68_PART_DECK_EAST 0    // Platte: Ostsonnendeck
#define P68_PART_DECK_SOUTH 1   // Platte: Suedweg
#define P68_PART_FENCE_N 2      // Zaun: Nordfeld
#define P68_PART_FENCE_S_W 3    // Zaun: Suedfeld West
#define P68_PART_FENCE_S_E 4    // Zaun: Suedfeld Ost
#define P68_PART_FENCE_E 5      // Zaun: Ostfeld
#define P68_PART_FENCE_W 6      // Zaun: Westfeld
#define P68_PART_GATE 7         // Zaun: Eingangstor
#define P68_PART_LAMP_POST 0    // Leuchte: Stahlmast
#define P68_PART_LAMP_HEAD 1    // Leuchte: Leuchtkopf

// Texturen wie TEX_* in main_ps2.cpp (0 Stein, 3 Holz, 9 Metall).
#define P68_TEX_STONE 0
#define P68_TEX_WOOD 3
#define P68_TEX_METAL 9
#define P68_TEX_FLAT (-1)

struct P68Def {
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

// Die 46 Freibad-Boxen in Baufolge (Meter, Ursprung
// Hallenmitte). Der _test vergleicht diese Tabelle
// zeilengenau mit dem Kompilat.
static const P68Def kP68Freibad[P68_BOX_COUNT] = {
    // Gruppe A: 4 Betonrand-Mauern z 0,00..0,50
    {P68_KIND_BASIN, P68_PART_RIM_N, -73.0f, 41.25f, 0.25f, 11.25f, 0.25f, 0.25f, 196, 198, 192, P68_TEX_STONE, 0},
    {P68_KIND_BASIN, P68_PART_RIM_S, -73.0f, 30.75f, 0.25f, 11.25f, 0.25f, 0.25f, 196, 198, 192, P68_TEX_STONE, 0},
    {P68_KIND_BASIN, P68_PART_RIM_W, -84.25f, 36.0f, 0.25f, 0.25f, 5.0f, 0.25f, 188, 190, 184, P68_TEX_STONE, 0},
    {P68_KIND_BASIN, P68_PART_RIM_E, -61.75f, 36.0f, 0.25f, 0.25f, 5.0f, 0.25f, 188, 190, 184, P68_TEX_STONE, 0},
    // Gruppe A: 2 Wasserflaechen z 0,25..0,35 (0,15 unter Rand)
    {P68_KIND_BASIN, P68_PART_WATER_W, -78.5f, 36.0f, 0.30f, 5.5f, 5.0f, 0.05f, 92, 186, 232, P68_TEX_FLAT, 0},
    {P68_KIND_BASIN, P68_PART_WATER_E, -67.5f, 36.0f, 0.30f, 5.5f, 5.0f, 0.05f, 34, 132, 212, P68_TEX_FLAT, 0},
    // Gruppe B: 3 Startbloecke am Ostrand z 0,00..0,70
    {P68_KIND_STARTDIVE, P68_PART_BLOCK_A, -60.9f, 32.75f, 0.35f, 0.35f, 0.45f, 0.35f, 225, 232, 238, P68_TEX_STONE, 0},
    {P68_KIND_STARTDIVE, P68_PART_BLOCK_B, -60.9f, 36.0f, 0.35f, 0.35f, 0.45f, 0.35f, 225, 232, 238, P68_TEX_STONE, 0},
    {P68_KIND_STARTDIVE, P68_PART_BLOCK_C, -60.9f, 39.25f, 0.35f, 0.35f, 0.45f, 0.35f, 225, 232, 238, P68_TEX_STONE, 0},
    // Gruppe B: Sprungturm mit Plattform und 3-m-Brett
    {P68_KIND_STARTDIVE, P68_PART_TOWER, -86.5f, 36.0f, 1.50f, 0.60f, 0.60f, 1.50f, 170, 172, 168, P68_TEX_STONE, 0},
    {P68_KIND_STARTDIVE, P68_PART_PLATFORM, -86.5f, 36.0f, 3.075f, 1.10f, 0.90f, 0.075f, 128, 134, 140, P68_TEX_METAL, 0},
    {P68_KIND_STARTDIVE, P68_PART_BOARD, -85.2f, 36.0f, 3.20f, 2.30f, 0.30f, 0.05f, 150, 190, 220, P68_TEX_METAL, 0},
    // Gruppe B: Leiter an der Westseite (2 Holme, 2 Sprossen)
    {P68_KIND_STARTDIVE, P68_PART_RAIL_N, -87.2f, 35.6f, 1.50f, 0.07f, 0.08f, 1.50f, 110, 114, 120, P68_TEX_METAL, 0},
    {P68_KIND_STARTDIVE, P68_PART_RAIL_S, -87.2f, 36.4f, 1.50f, 0.07f, 0.08f, 1.50f, 110, 114, 120, P68_TEX_METAL, 0},
    {P68_KIND_STARTDIVE, P68_PART_RUNG_A, -87.2f, 36.0f, 1.00f, 0.07f, 0.32f, 0.04f, 110, 114, 120, P68_TEX_METAL, 0},
    {P68_KIND_STARTDIVE, P68_PART_RUNG_B, -87.2f, 36.0f, 2.00f, 0.07f, 0.32f, 0.04f, 110, 114, 120, P68_TEX_METAL, 0},
    // Gruppe C: 3 Umkleidekabinen am Suedweg (Koerper und Tueren)
    {P68_KIND_CABIN, P68_PART_CABIN_A, -78.5f, 27.5f, 1.10f, 1.70f, 0.70f, 1.10f, 190, 214, 222, P68_TEX_WOOD, 0},
    {P68_KIND_CABIN, P68_PART_CABIN_B, -74.9f, 27.5f, 1.10f, 1.70f, 0.70f, 1.10f, 232, 236, 238, P68_TEX_WOOD, 0},
    {P68_KIND_CABIN, P68_PART_CABIN_C, -71.3f, 27.5f, 1.10f, 1.70f, 0.70f, 1.10f, 170, 200, 218, P68_TEX_WOOD, 0},
    {P68_KIND_CABIN, P68_PART_DOOR_A, -78.5f, 28.25f, 1.10f, 0.45f, 0.05f, 0.85f, 44, 84, 140, P68_TEX_WOOD, 0},
    {P68_KIND_CABIN, P68_PART_DOOR_B, -74.9f, 28.25f, 1.10f, 0.45f, 0.05f, 0.85f, 44, 84, 140, P68_TEX_WOOD, 0},
    {P68_KIND_CABIN, P68_PART_DOOR_C, -71.3f, 28.25f, 1.10f, 0.45f, 0.05f, 0.85f, 44, 84, 140, P68_TEX_WOOD, 0},
    // Gruppe C: Duschbogen am Westende des Suedwegs (auf Platte)
    {P68_KIND_CABIN, P68_PART_SHOWER_POST_A, -86.0f, 29.05f, 1.27f, 0.07f, 0.09f, 1.15f, 140, 146, 152, P68_TEX_METAL, 0},
    {P68_KIND_CABIN, P68_PART_SHOWER_POST_B, -86.0f, 29.75f, 1.27f, 0.07f, 0.09f, 1.15f, 140, 146, 152, P68_TEX_METAL, 0},
    {P68_KIND_CABIN, P68_PART_SHOWER_BAR, -86.0f, 29.4f, 2.52f, 0.10f, 0.44f, 0.10f, 160, 166, 172, P68_TEX_METAL, 0},
    // Gruppe D: Bademeisterstuhl am Nordrand (Sitz, Beine, Lehne)
    {P68_KIND_GUARDNET, P68_PART_SEAT, -73.0f, 44.5f, 1.875f, 0.60f, 0.40f, 0.075f, 238, 240, 242, P68_TEX_METAL, 0},
    {P68_KIND_GUARDNET, P68_PART_LEG_W, -73.45f, 44.5f, 0.90f, 0.07f, 0.35f, 0.90f, 200, 60, 50, P68_TEX_METAL, 0},
    {P68_KIND_GUARDNET, P68_PART_LEG_E, -72.55f, 44.5f, 0.90f, 0.07f, 0.35f, 0.90f, 200, 60, 50, P68_TEX_METAL, 0},
    {P68_KIND_GUARDNET, P68_PART_BACK, -73.0f, 44.96f, 2.375f, 0.60f, 0.06f, 0.425f, 238, 240, 242, P68_TEX_METAL, 0},
    // Gruppe D: Beachvolleyball-Netz auf der Ostplatte
    {P68_KIND_GUARDNET, P68_PART_NET_POST_A, -56.0f, 30.5f, 1.24f, 0.07f, 0.07f, 1.12f, 150, 110, 70, P68_TEX_WOOD, 0},
    {P68_KIND_GUARDNET, P68_PART_NET_POST_B, -56.0f, 41.5f, 1.24f, 0.07f, 0.07f, 1.12f, 150, 110, 70, P68_TEX_WOOD, 0},
    {P68_KIND_GUARDNET, P68_PART_NET_BAND, -56.0f, 36.0f, 2.10f, 0.04f, 5.43f, 0.15f, 240, 240, 240, P68_TEX_METAL, 0},
    // Gruppe E: Liegeplatten (Ostsonnendeck und Suedweg)
    {P68_KIND_DECKFENCE, P68_PART_DECK_EAST, -56.0f, 36.0f, 0.06f, 4.0f, 8.0f, 0.06f, 206, 196, 168, P68_TEX_STONE, 0},
    {P68_KIND_DECKFENCE, P68_PART_DECK_SOUTH, -75.15f, 29.4f, 0.06f, 13.65f, 1.10f, 0.06f, 196, 198, 192, P68_TEX_STONE, 0},
    // Gruppe E: Zaunplatten auf der Grenze und Eingangstor
    {P68_KIND_DECKFENCE, P68_PART_FENCE_N, -70.0f, 47.9f, 0.85f, 18.9f, 0.04f, 0.85f, 96, 104, 110, P68_TEX_METAL, 0},
    {P68_KIND_DECKFENCE, P68_PART_FENCE_S_W, -72.95f, 24.1f, 0.85f, 15.95f, 0.04f, 0.85f, 96, 104, 110, P68_TEX_METAL, 0},
    {P68_KIND_DECKFENCE, P68_PART_FENCE_S_E, -52.55f, 24.1f, 0.85f, 1.45f, 0.04f, 0.85f, 96, 104, 110, P68_TEX_METAL, 0},
    {P68_KIND_DECKFENCE, P68_PART_FENCE_E, -51.1f, 36.0f, 0.85f, 0.04f, 11.86f, 0.85f, 96, 104, 110, P68_TEX_METAL, 0},
    {P68_KIND_DECKFENCE, P68_PART_FENCE_W, -88.9f, 36.0f, 0.85f, 0.04f, 11.86f, 0.85f, 96, 104, 110, P68_TEX_METAL, 0},
    {P68_KIND_DECKFENCE, P68_PART_GATE, -55.5f, 24.1f, 0.85f, 1.50f, 0.04f, 0.85f, 52, 96, 150, P68_TEX_METAL, 0},
    // Gruppe F: 3 Leuchten (Mast und Leuchtkopf je Ecke)
    {P68_KIND_LAMP, P68_PART_LAMP_POST, -87.5f, 46.5f, 1.60f, 0.07f, 0.07f, 1.60f, 96, 100, 106, P68_TEX_METAL, 0},
    {P68_KIND_LAMP, P68_PART_LAMP_HEAD, -87.5f, 46.5f, 3.31f, 0.22f, 0.22f, 0.11f, 255, 238, 200, P68_TEX_FLAT, 1},
    {P68_KIND_LAMP, P68_PART_LAMP_POST, -52.5f, 46.5f, 1.60f, 0.07f, 0.07f, 1.60f, 96, 100, 106, P68_TEX_METAL, 0},
    {P68_KIND_LAMP, P68_PART_LAMP_HEAD, -52.5f, 46.5f, 3.31f, 0.22f, 0.22f, 0.11f, 255, 238, 200, P68_TEX_FLAT, 1},
    {P68_KIND_LAMP, P68_PART_LAMP_POST, -52.5f, 25.5f, 1.60f, 0.07f, 0.07f, 1.60f, 96, 100, 106, P68_TEX_METAL, 0},
    {P68_KIND_LAMP, P68_PART_LAMP_HEAD, -52.5f, 25.5f, 3.31f, 0.22f, 0.22f, 0.11f, 255, 238, 200, P68_TEX_FLAT, 1},
};

// Host-Rueckruf (siehe Kopf). ctx wird unveraendert durchgereicht.
typedef int (*P68AddBoxFn)(void *ctx, float cx, float cy, float cz,
                           float hx, float hy, float hz,
                           int texId, int r, int g, int b, int glow);

struct P68Host {
    P68AddBoxFn addBox;
    void *ctx;
};

// Laufzustand: gebaute Box-Indizes je Tabelleneintrag (-1 =
// keine Box abgelehnt) plus ehrliche Zaehler fuer Test und
// Diagnose.
struct P68State {
    int built;
    int boxIdx[P68_BOX_COUNT];
    int builtBoxes;
};

static inline int p68BoxCount(void) {
    return P68_BOX_COUNT;
}

// Standort und Masse einer Tabellenbox lesen (1 = ok, 0 = falsch).
static inline int p68BoxDef(int idx, const P68Def **out) {
    if (idx < 0 || idx >= P68_BOX_COUNT) return 0;
    if (out == NULL) return 0;
    *out = &kP68Freibad[idx];
    return 1;
}

// Zustand nullen (Box-Indizes zuruecksetzen).
static inline void p68Reset(P68State *st) {
    int i;
    if (st == NULL) return;
    st->built = 0;
    for (i = 0; i < P68_BOX_COUNT; i++) st->boxIdx[i] = -1;
    st->builtBoxes = 0;
}

// Alle 46 Freibad-Boxen einmalig an den Host melden: genau
// ein addBox je Tabelleneintrag, keine Wandkollisionen,
// kein Tick. Rueckgabe ist die Zahl erfolgreich gebuchter
// Boxen (0 ohne Zustand oder Host). Der Host muss VOR dem
// Spieler-Block aufgerufen werden, damit die Boxen
// statisch im Grid landen.
static inline int p68Build(P68State *st, P68Host *host) {
    int i;
    int built = 0;
    if (st == NULL) return 0;
    p68Reset(st);
    if (host == NULL || host->addBox == NULL) return 0;
    for (i = 0; i < P68_BOX_COUNT; i++) {
        const P68Def *d = &kP68Freibad[i];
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

#endif // GTA_PS2_GFX_FREIBAD_P68_H
