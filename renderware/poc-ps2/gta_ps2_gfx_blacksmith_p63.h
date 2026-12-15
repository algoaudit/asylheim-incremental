// Historische Klinker-Dorfschmiede "ALTE SCHMIEDE HESEPE" am
// Suedrand des Kerndorfes: rote Klinker-Halle mit offenem
// Torbogen, gestuftem Satteldach und hohem Schornstein,
// ueberdachter Amboss-Vorplatz, schmiedeeisernes Einfahrtstor
// mit Kohlenbunker und vier Hof-Laternen (PS2 AAA Grafik-
// Pfeiler 63, strenger 1:1-Massstab, Spieler 1.75 m).
// Ursprung (0,0) = Hallenmittelpunkt, x Ost, y Nord. Alle
// Masse in Metern. Reines C++98 (ee-g++ 3.2.3), kein Heap,
// kein STL, keine Laufzeit-Trig: nur eine const-Tabelle und
// Host-Rueckrufe.
//
// Budget (statisch, 0 Laufzeit-Kosten): genau 46 Boxen
// (P63_BOX_COUNT = 46), 0 neue Wandkollisionen, 0 neue
// Texturen (nur Bestands-Textur-Nummern aus main_ps2.cpp).
// Der Boot-Hook laeuft im Weltaufbau VOR dem Spieler-Block
// und VOR boxSpatialBootHook, also landen alle Boxen im
// statischen Bereich (< playerCpuStart) im
// gta_far_render-Grid: kein Tick, keine Updates.
//
// Lage (gegen main_ps2.cpp, hesepe_real_data.h,
// village_data.h und alle Bestands-Header geprueft): Die
// Anlage steht als Feuer-Handwerk bewusst am Suedrand des
// Kerndorfes auf freier Wiese, Mitte (20.0,-162.0),
// Gesamtgrundriss x [13.65..26.80], y [-171.75..-151.25].
// Jede Box haelt mindestens 33 m Abstand zur Mittellinie
// jeder Strasse aus hesepe_real_data.h (naechste: Pfad
// Typ 8 (80,-180)-(-60,-260), 33.6 m zur suedlichen
// Ost-Laterne) und mindestens 13 m Abstand zu jeder
// Strassenachse aus village_data.h (naechste: Achse
// Klasse 2 (23.38,-185.0)-(12.71,-231.18), 13.6 m zur
// suedlichen Ost-Laterne); gefordert sind >= 4.5 m.
// Das naechste Gebaeude (Hesepe-Bau bei (17.4,-78.3) bzw.
// Kernbebauung bei y >= -58 und OSM-Bau bei (40.7,-263.6))
// bleibt mindestens 67 m von jeder Boxenkante entfernt
// (konservativ mit aufgeblaehten Grundrissen geprueft).
// Die naechste Bestands-Box der uebrigen Grafik-Module
// (Biergarten-Park bei (100.0,-141.7)) bleibt mindestens
// 70 m entfernt. Tuerkorridor der LAB-Halle, Dorf-Tueren
// und Bulli-Start bleiben frei. Zu allen 46 Boxen gibt
// es keine 3D-Ueberlappung mit Strassen, Gebaeuden,
// Tueren oder Bestands-Boxen; die einzigen Beruehrungen
// innerhalb der Tabelle sind konstruktive Flaechen-
// Kontakte (Wand/Dach, Pfosten/Dach, Amboss/Klotz,
// Saeule/Kopf, Torpfeiler/Fluegel, Schild/Vordach).
//
// Bestandteile (46 Boxen):
//   Gruppe A Schmiede-Halle (18): rote Klinker-Waende
//     (z 0.00..3.25), offener Torbogen in der Suedwand
//     (Lichtung 2.80 m breit, 2.55 m hoch, Sturzboden bei
//     z = 2.55), gestuftes Satteldach bis z = 4.40 (fuenf
//     Stufen ueber den Waenden), gemauerter Schornstein
//     am Ostgiebel bis z = 5.60 mit Kappe, warm
//     gluthendes Schmiedefeuer an der Feuerstelle hinter
//     dem Torbogen (glow = 1, z 0.85..1.45) und dunkles
//     Schmiedeschild mit warmem Leuchtband an der
//     Vordach-Kante (glow = 1, z 2.65..3.05).
//   Gruppe B Amboss-Vorplatz (12): Holz-Vordach vor der
//     Suedwand auf vier Pfosten (z 0.00..2.85, Dachplatte
//     z 2.85..3.05), massiver Eichen-Ambossklotz mit
//     Stahl-Amboss (z 0.00..0.95), hoelzerner Loesch-
//     trog mit Wasserflaeche (z 0.00..0.72) und Werk-
//     zeug-Staender mit Querholm (bis z = 1.55).
//   Gruppe C Einfahrtstor und Kohlenbunker (8): zwei
//     Klinker-Torpfeiler (z 0.00..2.35) mit Durchfahrt
//     3.30 m, nach innen geoeffneter Schmiedeeisen-
//     Fluegel (bis z = 1.85) am Westpfeiler und
//     ueberdachter Kohlenbunker (z 0.00..1.45) mit
//     geschichteter Kohlenhalde oestlich der Einfahrt.
//   Gruppe D Hof-Laternen (8): vier dunkle Stahl-
//     Laternen an den Grundstuecks-Ecken (Pfosten
//     z 0.00..2.95) mit warmem Laternenkopf (glow = 1,
//     z 2.95..3.20).
//
// Host-Vertrag wie bei gta_ps2_gfx_bahnhof_platform_p54.h:
// addBox meldet eine achsparallele Box (Mitte cx,cy,cz,
// Halbmase hx,hy,hz, Textur texId wie TEX_* in
// main_ps2.cpp, reine Farbe r,g,b, glow 1 = Leucht-
// flaeche) und gibt den stabilen Box-Index zurueck oder
// -1. Empfohlener Adapter: appendCpuBox plus
// texTop/texSide/glow setzen. Alle 46 Boxen sind
// achsparallele Literale (0 Laufzeit-Trig).
#ifndef GTA_PS2_GFX_BLACKSMITH_P63_H
#define GTA_PS2_GFX_BLACKSMITH_P63_H

#include <stddef.h>

#define P63_BOX_COUNT 46
#define P63_FORGE_BOXES 18
#define P63_FORECOURT_BOXES 12
#define P63_GATE_BOXES 8
#define P63_LANTERN_BOXES 8
#define P63_LANTERN_COUNT 4

// Gruppen der Tabelle (nur Doku, Zaehlung und Vorschau).
#define P63_KIND_FORGE 0
#define P63_KIND_FORECOURT 1
#define P63_KIND_GATE 2
#define P63_KIND_LANTERN 3

// Teile je Gruppe (part-Feld der Tabelle).
#define P63_PART_WALL_SOUTH_W 0   // Halle: Suedwand westlich vom Tor
#define P63_PART_WALL_SOUTH_E 1   // Halle: Suedwand oestlich vom Tor
#define P63_PART_WALL_LINTEL 2    // Halle: Sturz ueber dem Torbogen
#define P63_PART_WALL_NORTH 3     // Halle: Nordwand
#define P63_PART_WALL_WEST 4      // Halle: Westwand
#define P63_PART_WALL_EAST 5      // Halle: Ostwand
#define P63_PART_ROOF_STEP1_W 6   // Halle: Dachstufe 1 west
#define P63_PART_ROOF_STEP1_E 7   // Halle: Dachstufe 1 ost
#define P63_PART_ROOF_STEP2_W 8   // Halle: Dachstufe 2 west
#define P63_PART_ROOF_STEP2_E 9   // Halle: Dachstufe 2 ost
#define P63_PART_ROOF_RIDGE 10    // Halle: Firststufe (bis 4.40)
#define P63_PART_CHIMNEY 11       // Halle: Schornstein-Schaft
#define P63_PART_CHIMNEY_CAP 12   // Halle: Schornstein-Kappe (bis 5.60)
#define P63_PART_HEARTH 13        // Halle: Feuerstelle
#define P63_PART_FIRE_GLOW 14     // Halle: Schmiedefeuer (glow)
#define P63_PART_SIGN_BACK 15     // Halle: Schild-Rueckplatte
#define P63_PART_SIGN_GLOW 16     // Halle: Schild-Leuchtband (glow)
#define P63_PART_THRESHOLD 17     // Halle: Tor-Schwelle
#define P63_PART_POST 0           // Vorplatz: Vordach-Pfosten (4x)
#define P63_PART_CANOPY_ROOF 1    // Vorplatz: Vordach-Platte
#define P63_PART_ANVIL_BLOCK 2    // Vorplatz: Ambossklotz Eiche
#define P63_PART_ANVIL_STEEL 3    // Vorplatz: Stahl-Amboss
#define P63_PART_TROUGH_BODY 4    // Vorplatz: Loeschtrog Korpus
#define P63_PART_TROUGH_WATER 5   // Vorplatz: Loeschtrog Wasser
#define P63_PART_WERK_POST 6      // Vorplatz: Werkzeug-Staender Pfosten (2x)
#define P63_PART_WERK_BAR 7       // Vorplatz: Werkzeug-Staender Querholm
#define P63_PART_PILLAR 0         // Tor: Klinker-Pfeiler (2x)
#define P63_PART_WING_PANEL 1     // Tor: Schmiedeeisen-Fluegel Blatt
#define P63_PART_WING_RAIL 2      // Tor: Schmiedeeisen-Fluegel Holm
#define P63_PART_BUNKER_BACK 3    // Bunker: Rueckwand
#define P63_PART_BUNKER_SIDE 4    // Bunker: Seitenwand
#define P63_PART_COAL_HEAP 5      // Bunker: Kohlenhalde
#define P63_PART_BUNKER_ROOF 6    // Bunker: Dach (bis 1.45)
#define P63_PART_LAMP_POST 0      // Laterne: Stahl-Pfosten (4x)
#define P63_PART_LAMP_HEAD 1      // Laterne: Leuchtkopf (glow, 4x)

// Texturen wie TEX_* in main_ps2.cpp (0 Stein, 3 Holz,
// 4 Dach, 5 Klinker, 9 Metall, -1 = reine Farbe).
#define P63_TEX_STONE 0
#define P63_TEX_WOOD 3
#define P63_TEX_ROOF 4
#define P63_TEX_BRICK 5
#define P63_TEX_METAL 9
#define P63_TEX_FLAT (-1)

struct P63Def {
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

// Die 46 Schmiede-Boxen in Baufolge (Meter, Ursprung
// Hallenmitte). Der _test vergleicht diese Tabelle
// zeilengenau mit dem Kompilat.
static const P63Def kP63Blacksmith[P63_BOX_COUNT] = {
    // Gruppe A: Suedwand mit Torbogen-Lichtung
    // x [18.6..21.4], Sturz-Unterkante z = 2.55
    {P63_KIND_FORGE, P63_PART_WALL_SOUTH_W, 16.8f, -157.85f, 1.625f, 1.8f, 0.15f, 1.625f, 172, 78, 56, P63_TEX_BRICK, 0},
    {P63_KIND_FORGE, P63_PART_WALL_SOUTH_E, 23.2f, -157.85f, 1.625f, 1.8f, 0.15f, 1.625f, 172, 78, 56, P63_TEX_BRICK, 0},
    {P63_KIND_FORGE, P63_PART_WALL_LINTEL, 20.0f, -157.85f, 2.9f, 1.4f, 0.15f, 0.35f, 172, 78, 56, P63_TEX_BRICK, 0},
    // Gruppe A: Nord-, West- und Ostwand (z 0.00..3.25)
    {P63_KIND_FORGE, P63_PART_WALL_NORTH, 20.0f, -152.15f, 1.625f, 5.0f, 0.15f, 1.625f, 172, 78, 56, P63_TEX_BRICK, 0},
    {P63_KIND_FORGE, P63_PART_WALL_WEST, 15.15f, -155.0f, 1.625f, 0.15f, 2.7f, 1.625f, 172, 78, 56, P63_TEX_BRICK, 0},
    {P63_KIND_FORGE, P63_PART_WALL_EAST, 24.85f, -155.0f, 1.625f, 0.15f, 2.7f, 1.625f, 172, 78, 56, P63_TEX_BRICK, 0},
    // Gruppe A: gestuftes Satteldach (Stufe 1 z 3.25..3.62,
    // Stufe 2 z 3.62..4.02, First z 4.02..4.40)
    {P63_KIND_FORGE, P63_PART_ROOF_STEP1_W, 17.2f, -155.0f, 3.435f, 2.4f, 3.2f, 0.185f, 82, 76, 72, P63_TEX_ROOF, 0},
    {P63_KIND_FORGE, P63_PART_ROOF_STEP1_E, 22.7f, -155.0f, 3.435f, 2.3f, 3.2f, 0.185f, 82, 76, 72, P63_TEX_ROOF, 0},
    {P63_KIND_FORGE, P63_PART_ROOF_STEP2_W, 18.0f, -155.0f, 3.82f, 1.8f, 2.8f, 0.2f, 90, 84, 80, P63_TEX_ROOF, 0},
    {P63_KIND_FORGE, P63_PART_ROOF_STEP2_E, 22.0f, -155.0f, 3.82f, 1.8f, 2.8f, 0.2f, 90, 84, 80, P63_TEX_ROOF, 0},
    {P63_KIND_FORGE, P63_PART_ROOF_RIDGE, 20.0f, -155.0f, 4.21f, 0.8f, 2.8f, 0.19f, 98, 92, 86, P63_TEX_ROOF, 0},
    // Gruppe A: Schornstein am Ostgiebel (bis z = 5.60)
    {P63_KIND_FORGE, P63_PART_CHIMNEY, 25.4f, -154.0f, 2.74f, 0.4f, 0.4f, 2.74f, 150, 66, 48, P63_TEX_BRICK, 0},
    {P63_KIND_FORGE, P63_PART_CHIMNEY_CAP, 25.4f, -154.0f, 5.54f, 0.5f, 0.5f, 0.06f, 176, 170, 160, P63_TEX_STONE, 0},
    // Gruppe A: Feuerstelle mit gluthendem Feuer
    // (glow = 1, z 0.85..1.45) hinter dem Torbogen
    {P63_KIND_FORGE, P63_PART_HEARTH, 20.0f, -153.55f, 0.725f, 1.0f, 1.25f, 0.725f, 96, 90, 84, P63_TEX_STONE, 0},
    {P63_KIND_FORGE, P63_PART_FIRE_GLOW, 20.0f, -154.9f, 1.15f, 0.6f, 0.1f, 0.3f, 255, 150, 44, P63_TEX_FLAT, 1},
    // Gruppe A: Schmiedeschild an der Vordach-Kante
    // (Leuchtband glow = 1, z 2.65..3.05) und Tor-Schwelle
    {P63_KIND_FORGE, P63_PART_SIGN_BACK, 20.0f, -164.325f, 2.85f, 1.8f, 0.125f, 0.25f, 36, 34, 36, P63_TEX_METAL, 0},
    {P63_KIND_FORGE, P63_PART_SIGN_GLOW, 20.0f, -164.55f, 2.85f, 1.5f, 0.1f, 0.2f, 255, 196, 96, P63_TEX_FLAT, 1},
    {P63_KIND_FORGE, P63_PART_THRESHOLD, 20.0f, -157.85f, 0.06f, 1.4f, 0.15f, 0.06f, 150, 144, 134, P63_TEX_STONE, 0},
    // Gruppe B: vier Vordach-Pfosten (z 0.00..2.85)
    {P63_KIND_FORECOURT, P63_PART_POST, 15.5f, -163.5f, 1.425f, 0.08f, 0.08f, 1.425f, 106, 78, 48, P63_TEX_WOOD, 0},
    {P63_KIND_FORECOURT, P63_PART_POST, 24.5f, -163.5f, 1.425f, 0.08f, 0.08f, 1.425f, 106, 78, 48, P63_TEX_WOOD, 0},
    {P63_KIND_FORECOURT, P63_PART_POST, 15.5f, -158.5f, 1.425f, 0.08f, 0.08f, 1.425f, 106, 78, 48, P63_TEX_WOOD, 0},
    {P63_KIND_FORECOURT, P63_PART_POST, 24.5f, -158.5f, 1.425f, 0.08f, 0.08f, 1.425f, 106, 78, 48, P63_TEX_WOOD, 0},
    // Gruppe B: Vordach-Platte (z 2.85..3.05)
    {P63_KIND_FORECOURT, P63_PART_CANOPY_ROOF, 20.0f, -161.1f, 2.95f, 5.3f, 3.1f, 0.1f, 110, 88, 60, P63_TEX_WOOD, 0},
    // Gruppe B: Eichen-Ambossklotz und Stahl-Amboss (bis 0.95)
    {P63_KIND_FORECOURT, P63_PART_ANVIL_BLOCK, 17.5f, -160.5f, 0.325f, 0.45f, 0.45f, 0.325f, 128, 96, 58, P63_TEX_WOOD, 0},
    {P63_KIND_FORECOURT, P63_PART_ANVIL_STEEL, 17.5f, -160.5f, 0.8f, 0.4f, 0.35f, 0.15f, 96, 100, 108, P63_TEX_METAL, 0},
    // Gruppe B: Loeschtrog mit Wasserflaeche (bis 0.72)
    {P63_KIND_FORECOURT, P63_PART_TROUGH_BODY, 22.8f, -160.5f, 0.33f, 1.0f, 0.6f, 0.33f, 118, 90, 56, P63_TEX_WOOD, 0},
    {P63_KIND_FORECOURT, P63_PART_TROUGH_WATER, 22.8f, -160.5f, 0.69f, 0.9f, 0.5f, 0.03f, 86, 140, 160, P63_TEX_FLAT, 0},
    // Gruppe B: Werkzeug-Staender westlich vom Tor (bis 1.55)
    {P63_KIND_FORECOURT, P63_PART_WERK_POST, 16.1f, -159.0f, 0.71f, 0.05f, 0.05f, 0.71f, 110, 82, 50, P63_TEX_WOOD, 0},
    {P63_KIND_FORECOURT, P63_PART_WERK_POST, 17.3f, -159.0f, 0.71f, 0.05f, 0.05f, 0.71f, 110, 82, 50, P63_TEX_WOOD, 0},
    {P63_KIND_FORECOURT, P63_PART_WERK_BAR, 16.7f, -159.0f, 1.485f, 0.65f, 0.07f, 0.065f, 110, 82, 50, P63_TEX_WOOD, 0},
    // Gruppe C: Klinker-Torpfeiler (z 0.00..2.35),
    // Durchfahrt x [18.4..21.7] = 3.30 m
    {P63_KIND_GATE, P63_PART_PILLAR, 18.1f, -168.0f, 1.175f, 0.3f, 0.4f, 1.175f, 172, 78, 56, P63_TEX_BRICK, 0},
    {P63_KIND_GATE, P63_PART_PILLAR, 22.0f, -168.0f, 1.175f, 0.3f, 0.4f, 1.175f, 172, 78, 56, P63_TEX_BRICK, 0},
    // Gruppe C: Schmiedeeisen-Fluegel, nach innen
    // geoeffnet am Westpfeiler (bis z = 1.85)
    {P63_KIND_GATE, P63_PART_WING_PANEL, 18.46f, -167.2f, 1.0f, 0.06f, 0.8f, 0.7f, 40, 42, 48, P63_TEX_METAL, 0},
    {P63_KIND_GATE, P63_PART_WING_RAIL, 18.46f, -167.2f, 1.775f, 0.06f, 0.8f, 0.075f, 40, 42, 48, P63_TEX_METAL, 0},
    // Gruppe C: Kohlenbunker oestlich der Einfahrt
    // (Waende bis 1.25, Dach z 1.25..1.45)
    {P63_KIND_GATE, P63_PART_BUNKER_BACK, 25.4f, -168.15f, 0.625f, 1.2f, 0.15f, 0.625f, 104, 84, 58, P63_TEX_WOOD, 0},
    {P63_KIND_GATE, P63_PART_BUNKER_SIDE, 24.35f, -169.35f, 0.625f, 0.15f, 1.05f, 0.625f, 104, 84, 58, P63_TEX_WOOD, 0},
    {P63_KIND_GATE, P63_PART_COAL_HEAP, 25.4f, -169.2f, 0.45f, 0.9f, 0.9f, 0.45f, 28, 26, 28, P63_TEX_FLAT, 0},
    {P63_KIND_GATE, P63_PART_BUNKER_ROOF, 25.4f, -169.2f, 1.35f, 1.4f, 1.4f, 0.1f, 96, 82, 60, P63_TEX_WOOD, 0},
    // Gruppe D: vier Hof-Laternen NW/NO/SW/SO
    {P63_KIND_LANTERN, P63_PART_LAMP_POST, 13.8f, -151.4f, 1.475f, 0.06f, 0.06f, 1.475f, 36, 38, 44, P63_TEX_METAL, 0},
    {P63_KIND_LANTERN, P63_PART_LAMP_HEAD, 13.8f, -151.4f, 3.075f, 0.15f, 0.15f, 0.125f, 255, 192, 92, P63_TEX_FLAT, 1},
    {P63_KIND_LANTERN, P63_PART_LAMP_POST, 26.6f, -151.4f, 1.475f, 0.06f, 0.06f, 1.475f, 36, 38, 44, P63_TEX_METAL, 0},
    {P63_KIND_LANTERN, P63_PART_LAMP_HEAD, 26.6f, -151.4f, 3.075f, 0.15f, 0.15f, 0.125f, 255, 192, 92, P63_TEX_FLAT, 1},
    {P63_KIND_LANTERN, P63_PART_LAMP_POST, 13.8f, -171.6f, 1.475f, 0.06f, 0.06f, 1.475f, 36, 38, 44, P63_TEX_METAL, 0},
    {P63_KIND_LANTERN, P63_PART_LAMP_HEAD, 13.8f, -171.6f, 3.075f, 0.15f, 0.15f, 0.125f, 255, 192, 92, P63_TEX_FLAT, 1},
    {P63_KIND_LANTERN, P63_PART_LAMP_POST, 26.6f, -171.6f, 1.475f, 0.06f, 0.06f, 1.475f, 36, 38, 44, P63_TEX_METAL, 0},
    {P63_KIND_LANTERN, P63_PART_LAMP_HEAD, 26.6f, -171.6f, 3.075f, 0.15f, 0.15f, 0.125f, 255, 192, 92, P63_TEX_FLAT, 1}
};

// Host-Rueckruf (siehe Kopf). ctx wird unveraendert durchgereicht.
typedef int (*P63AddBoxFn)(void *ctx, float cx, float cy, float cz,
                           float hx, float hy, float hz,
                           int texId, int r, int g, int b, int glow);

struct P63Host {
    P63AddBoxFn addBox;
    void *ctx;
};

// Laufzustand: gebaute Box-Indizes je Tabelleneintrag (-1 =
// keine Box abgelehnt) plus ehrliche Zaehler fuer Test und
// Diagnose.
struct P63State {
    int built;
    int boxIdx[P63_BOX_COUNT];
    int builtBoxes;
};

static inline int p63BoxCount(void) {
    return P63_BOX_COUNT;
}

// Standort und Masse einer Tabellenbox lesen (1 = ok, 0 = falsch).
static inline int p63BoxDef(int idx, const P63Def **out) {
    if (idx < 0 || idx >= P63_BOX_COUNT) return 0;
    if (out == NULL) return 0;
    *out = &kP63Blacksmith[idx];
    return 1;
}

// Zustand nullen (Box-Indizes zuruecksetzen).
static inline void p63Reset(P63State *st) {
    int i;
    if (st == NULL) return;
    st->built = 0;
    for (i = 0; i < P63_BOX_COUNT; i++) st->boxIdx[i] = -1;
    st->builtBoxes = 0;
}

// Alle 46 Schmiede-Boxen einmalig an den Host melden: genau
// ein addBox je Tabelleneintrag, keine Wandkollisionen, kein
// Tick. Rueckgabe ist die Zahl erfolgreich gebuchter Boxen
// (0 ohne Zustand oder Host). Der Host muss VOR dem Spieler-
// Block und VOR boxSpatialBootHook aufgerufen werden, damit
// die Boxen statisch im Grid landen.
static inline int p63Build(P63State *st, P63Host *host) {
    int i;
    int built = 0;
    if (st == NULL) return 0;
    p63Reset(st);
    if (host == NULL || host->addBox == NULL) return 0;
    for (i = 0; i < P63_BOX_COUNT; i++) {
        const P63Def *d = &kP63Blacksmith[i];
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

#endif // GTA_PS2_GFX_BLACKSMITH_P63_H
