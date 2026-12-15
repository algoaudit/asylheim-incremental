// Hesepe-Wahrzeichen im echten 1:1-Massstab (PS2 AAA Grafik-
// Pfeiler 37, Ursprung (0,0) = Hallenmittelpunkt, x Ost, y Nord;
// Referenz Spieler 1,75 m, Bulli 2,15 m): vier eigenstaendige
// Wahrzeichen auf freiem Grund, alle im Weltaufbau VOR dem
// Spieler-Block gebaut (statisch, 0 Laufzeit-Kosten, kein Tick):
//
//   Gruppe A (14 Boxen): historische niedersaechsische
//     Hollaendermuehle auf freiem Ackerwestfeld (-190,-260),
//     Gesamthoehe 17,80 m. Gestufter Klinker-Turm (TEX_BRICK,
//     z 0..12,50 m: unten 6,0 x 6,0 m bis 7,0 m, oben 5,1 x 5,1 m),
//     Holz-Galerie mit Unterbau und Deckplatte bei z = 5,20 m
//     (8,2 m Deckbreite), dunkle Kappe in zwei Stufen bis
//     z = 14,50 m, Nabe mit 4 langen Windmuehlen-Fluegeln in der
//     suedlichen Segelflaeche (y = -263,10; Spitze oben 17,80 m,
//     Fluegel unten ab 7,00 m, seitliche Spitzen x -195,85 und
//     -184,15 bei z = 12,40 m), 1 warmes Muehlenfenster (glow = 1)
//     und 1 Holztuer an der Suedseite.
//   Gruppe B (10 Boxen): 7,50 m hoher Tankstellen-LED-Preismast
//     auf dem freien Nordhof neben der bestehenden Tankstelle
//     (26,5,-18,5), Zufahrt und Vorplatz im Sueden bleiben frei.
//     Schlanker anthrazit-roter Stahlpylon (z 0..7,50 m) mit
//     Rueckplatte, 3 leuchtenden LED-Preistafeln (glow = 1,
//     z 3,2..6,2 m: DIESEL / SUPER / PREMIUM) und leuchtender
//     Marken-Krone (glow = 1, z 6,5..7,4 m) unter einer
//     Abschlusskappe bei genau 7,50 m.
//   Gruppe C (8 Boxen): Einkaufswagen-Unterstand auf dem freien
//     Markt-Vorplatz (8,0,-35,05) direkt vor der Nordfront des
//     Nahversorgers (Frontwand y = -36,0, Tuerluecke x 7,1..8,9).
//     2,65 m hohes Glas-/Metall-Dach (TEX_METAL, z 2,50..2,65 m)
//     auf 4 Pfosten, oestlicher Seitenbuegel und 2 silber-rote
//     Einkaufswagen-Reihen (silber West, rot Ost). Tuerachse
//     x 7,1..8,9 und der Gehweg bleiben frei: Pfosten, Buegel
//     und Wagenreihen stehen ausserhalb des Tuerkorridors.
//   Gruppe D (16 Boxen): Geraetehaus der Freiwilligen Feuerwehr
//     Hesepe auf freiem Grundstueck im Dorfost (Halle Mitte
//     (146,50)), 6,50 m hoch mit rotem Dach (z 5,60..6,50 m):
//     Klinker-/Putz-Halle (12,0 x 7,0 m), 2 grosse 3,80 m hohe
//     rote Feuerwehr-Rolltore (198,32,32; z 0..3,80 m), weisses
//     Schildband (glow = 1, z 4,25..4,95 m), leuchtendes
//     Blaulicht-Signal (36,120,255, glow = 1) ueber der Ausfahrt,
//     seitlicher 9,20 m hoher Schlauchturm mit Kappe, West-
//     Anbau mit Dach und Tuer, Hofplatte vor den Toren und
//     Schornstein auf dem Hallendach.
//
// Budget (50-FPS-Garantie): genau 48 statische Boxen
// (P37_BOX_COUNT = 48), 0 neue Wandkollisionen. Der Boot-
// Hook laeuft im Weltaufbau VOR dem Spieler-Block, also
// landen alle Boxen im statischen Bereich (< playerCpuStart)
// im far_render-Grid: 0 Laufzeit-CPU-Kosten pro Bild, kein
// Tick, keine Updates, keine neuen Texturen im VRAM.
//
// Freiraum-Garantien (der _test prueft sie exakt nach): jede
// Box haelt mit ihrer Grundrissflaeche >= 8 m (Muehle), >= 6 m
// (Feuerwehr), >= 4,5 m (Preismast und Wagen-Unterstand) zu
// jeder Mittellinie der 154 echten Segmente aus
// hesepe_real_data.h; alle Boxen sind 3D-disjunkt zu allen
// 219 OSM-Gebaeuden, zur LAB-Halle und zum Bulli-Start sowie
// zu den Bestandsboxen der uebrigen Grafik-Module; der
// Preismast blockiert weder Tankstellen-Zufahrt noch
// Vorplatz, der Wagen-Unterstand keine Tuer und keinen
// Gehweg.
//
// Host-Vertrag wie bei gta_ps2_gfx_streetlife_p19.h:
// addBox meldet eine achsparallele Box (Mitte cx,cy,cz,
// Halbmase hx,hy,hz, Textur texId wie TEX_* in main_ps2.cpp,
// reine Farbe r,g,b, glow 1 = Leuchtflaeche) und gibt den
// stabilen Box-Index zurueck oder -1. Empfohlener Adapter:
// appendCpuBox plus texTop/texSide/glow setzen. Reines C++98
// (ee-g++ 3.2.3), kein Heap, kein STL, keine Laufzeit-Trig:
// nur eine const-Tabelle und Host-Rueckrufe.
#ifndef GTA_PS2_GFX_LANDMARKS_P37_H
#define GTA_PS2_GFX_LANDMARKS_P37_H

#include <stddef.h>

#define P37_BOX_COUNT 48
#define P37_MILL_BOXES 14
#define P37_MAST_BOXES 10
#define P37_SHELTER_BOXES 8
#define P37_FIRE_BOXES 16

// Gruppen der Tabelle (nur Doku, Zaehlung und Vorschau).
#define P37_KIND_MILL 0
#define P37_KIND_MAST 1
#define P37_KIND_SHELTER 2
#define P37_KIND_FIRE 3

// Teile je Gruppe (part-Feld der Tabelle).
#define P37_PART_MILL_PLINTH 0      // Muehle: Sockelplatte
#define P37_PART_MILL_TOWER_LO 1    // Muehle: Klinkerturm unten
#define P37_PART_MILL_TOWER_HI 2    // Muehle: Klinkerturm oben
#define P37_PART_MILL_SKIRT 3       // Muehle: Galerie-Unterbau
#define P37_PART_MILL_DECK 4        // Muehle: Galerie-Deckplatte
#define P37_PART_MILL_CAP_LO 5      // Muehle: dunkle Kappe unten
#define P37_PART_MILL_CAP_HI 6      // Muehle: dunkle Kappe oben
#define P37_PART_MILL_HUB 7         // Muehle: Nabe
#define P37_PART_MILL_SAIL_UP 8     // Muehle: Fluegel oben
#define P37_PART_MILL_SAIL_DOWN 9   // Muehle: Fluegel unten
#define P37_PART_MILL_SAIL_WEST 10  // Muehle: Fluegel West
#define P37_PART_MILL_SAIL_EAST 11  // Muehle: Fluegel Ost
#define P37_PART_MILL_WINDOW 12     // Muehle: warmes Fenster
#define P37_PART_MILL_DOOR 13       // Muehle: Holztuer
#define P37_PART_MAST_BASE 0        // Preismast: Sockel
#define P37_PART_MAST_PYLON_LO 1    // Preismast: Pylon unten
#define P37_PART_MAST_PYLON_HI 2    // Preismast: Pylon oben
#define P37_PART_MAST_BACK 3        // Preismast: Rueckplatte
#define P37_PART_MAST_BOARD_1 4     // Preismast: LED-Tafel DIESEL
#define P37_PART_MAST_BOARD_2 5     // Preismast: LED-Tafel SUPER
#define P37_PART_MAST_BOARD_3 6     // Preismast: LED-Tafel PREMIUM
#define P37_PART_MAST_CROWN_BACK 7  // Preismast: Kronen-Rahmen
#define P37_PART_MAST_CROWN 8       // Preismast: leuchtende Krone
#define P37_PART_MAST_CAP 9         // Preismast: Abschlusskappe
#define P37_PART_SHELTER_ROOF 0     // Wagenstand: Dach
#define P37_PART_SHELTER_POST_SW 1  // Wagenstand: Pfosten Suedwest
#define P37_PART_SHELTER_POST_NW 2  // Wagenstand: Pfosten Nordwest
#define P37_PART_SHELTER_POST_SE 3  // Wagenstand: Pfosten Suedost
#define P37_PART_SHELTER_POST_NE 4  // Wagenstand: Pfosten Nordost
#define P37_PART_SHELTER_RAIL 5     // Wagenstand: oestlicher Seitenbuegel
#define P37_PART_SHELTER_CART_W 6   // Wagenstand: silberne Wagenreihe
#define P37_PART_SHELTER_CART_E 7   // Wagenstand: rote Wagenreihe
#define P37_PART_FIRE_HALL 0        // Feuerwehr: Hallenkorpus
#define P37_PART_FIRE_ROOF 1        // Feuerwehr: rotes Dach
#define P37_PART_FIRE_PLINTH 2      // Feuerwehr: Sockelplatte
#define P37_PART_FIRE_DOOR_W 3      // Feuerwehr: Rolltor West
#define P37_PART_FIRE_DOOR_E 4      // Feuerwehr: Rolltor Ost
#define P37_PART_FIRE_SIGN 5        // Feuerwehr: weisses Schildband
#define P37_PART_FIRE_BLUE_HOUSE 6  // Feuerwehr: Blaulicht-Gehause
#define P37_PART_FIRE_BLUE_LENS 7   // Feuerwehr: Blaulicht-Linse
#define P37_PART_FIRE_TOWER 8       // Feuerwehr: Schlauchturm
#define P37_PART_FIRE_TOWER_CAP 9   // Feuerwehr: Turmkappe
#define P37_PART_FIRE_TOWER_SLIT 10 // Feuerwehr: Turm-Schlitzfenster
#define P37_PART_FIRE_ANNEX 11      // Feuerwehr: West-Anbau
#define P37_PART_FIRE_ANNEX_ROOF 12 // Feuerwehr: Anbau-Dach
#define P37_PART_FIRE_FORECOURT 13  // Feuerwehr: Hofplatte
#define P37_PART_FIRE_ANNEX_DOOR 14 // Feuerwehr: Anbau-Tuer
#define P37_PART_FIRE_CHIMNEY 15    // Feuerwehr: Schornstein

// Texturen wie TEX_* in main_ps2.cpp.
#define P37_TEX_STONE 0
#define P37_TEX_WOOD 3
#define P37_TEX_ROOF 4
#define P37_TEX_BRICK 5
#define P37_TEX_METAL 9
#define P37_TEX_FLAT (-1)

struct P37Def {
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

// Die 48 Wahrzeichen-Boxen in Baufolge (Meter, Ursprung
// Hallenmitte). Der _test vergleicht diese Tabelle
// zeilengenau mit dem Kompilat.
static const P37Def kP37Landmarks[P37_BOX_COUNT] = {
    // Gruppe A: Hollaendermuehle (-190,-260), Segelflaeche y=-263,10
    {P37_KIND_MILL, P37_PART_MILL_PLINTH, -190.0f, -260.0f, 0.30f, 3.40f, 3.40f, 0.30f, 122, 98, 82, P37_TEX_STONE, 0},
    {P37_KIND_MILL, P37_PART_MILL_TOWER_LO, -190.0f, -260.0f, 3.50f, 3.00f, 3.00f, 3.50f, 168, 108, 86, P37_TEX_BRICK, 0},
    {P37_KIND_MILL, P37_PART_MILL_TOWER_HI, -190.0f, -260.0f, 9.75f, 2.55f, 2.55f, 2.75f, 176, 116, 94, P37_TEX_BRICK, 0},
    {P37_KIND_MILL, P37_PART_MILL_SKIRT, -190.0f, -260.0f, 4.80f, 3.60f, 3.60f, 0.25f, 110, 82, 54, P37_TEX_WOOD, 0},
    {P37_KIND_MILL, P37_PART_MILL_DECK, -190.0f, -260.0f, 5.20f, 4.10f, 4.10f, 0.15f, 128, 96, 62, P37_TEX_WOOD, 0},
    {P37_KIND_MILL, P37_PART_MILL_CAP_LO, -190.0f, -260.0f, 13.15f, 2.90f, 2.90f, 0.65f, 48, 45, 42, P37_TEX_FLAT, 0},
    {P37_KIND_MILL, P37_PART_MILL_CAP_HI, -190.0f, -260.0f, 14.15f, 2.20f, 2.20f, 0.35f, 42, 40, 38, P37_TEX_FLAT, 0},
    {P37_KIND_MILL, P37_PART_MILL_HUB, -190.0f, -263.10f, 12.40f, 0.45f, 0.35f, 0.45f, 55, 52, 48, P37_TEX_METAL, 0},
    {P37_KIND_MILL, P37_PART_MILL_SAIL_UP, -190.0f, -263.10f, 15.10f, 0.55f, 0.18f, 2.70f, 152, 132, 106, P37_TEX_WOOD, 0},
    {P37_KIND_MILL, P37_PART_MILL_SAIL_DOWN, -190.0f, -263.10f, 9.70f, 0.55f, 0.18f, 2.70f, 152, 132, 106, P37_TEX_WOOD, 0},
    {P37_KIND_MILL, P37_PART_MILL_SAIL_WEST, -193.15f, -263.10f, 12.40f, 2.70f, 0.18f, 0.55f, 152, 132, 106, P37_TEX_WOOD, 0},
    {P37_KIND_MILL, P37_PART_MILL_SAIL_EAST, -186.85f, -263.10f, 12.40f, 2.70f, 0.18f, 0.55f, 152, 132, 106, P37_TEX_WOOD, 0},
    {P37_KIND_MILL, P37_PART_MILL_WINDOW, -190.0f, -263.05f, 3.20f, 0.60f, 0.06f, 0.85f, 255, 190, 110, P37_TEX_FLAT, 1},
    {P37_KIND_MILL, P37_PART_MILL_DOOR, -188.8f, -263.03f, 1.05f, 0.55f, 0.06f, 1.05f, 85, 60, 40, P37_TEX_WOOD, 0},
    // Gruppe B: LED-Preismast (26,5,-18,5), Tafeln zur Suedseite
    {P37_KIND_MAST, P37_PART_MAST_BASE, 26.5f, -18.5f, 0.25f, 0.55f, 0.55f, 0.25f, 42, 44, 48, P37_TEX_METAL, 0},
    {P37_KIND_MAST, P37_PART_MAST_PYLON_LO, 26.5f, -18.5f, 1.75f, 0.28f, 0.28f, 1.25f, 45, 47, 52, P37_TEX_METAL, 0},
    {P37_KIND_MAST, P37_PART_MAST_PYLON_HI, 26.5f, -18.5f, 4.75f, 0.24f, 0.24f, 1.75f, 45, 47, 52, P37_TEX_METAL, 0},
    {P37_KIND_MAST, P37_PART_MAST_BACK, 26.5f, -18.30f, 5.30f, 0.32f, 0.10f, 2.10f, 38, 40, 44, P37_TEX_METAL, 0},
    {P37_KIND_MAST, P37_PART_MAST_BOARD_1, 26.5f, -18.5f, 3.70f, 1.35f, 0.10f, 0.50f, 255, 176, 60, P37_TEX_FLAT, 1},
    {P37_KIND_MAST, P37_PART_MAST_BOARD_2, 26.5f, -18.5f, 4.80f, 1.35f, 0.10f, 0.50f, 255, 176, 60, P37_TEX_FLAT, 1},
    {P37_KIND_MAST, P37_PART_MAST_BOARD_3, 26.5f, -18.5f, 5.775f, 1.35f, 0.10f, 0.425f, 255, 176, 60, P37_TEX_FLAT, 1},
    {P37_KIND_MAST, P37_PART_MAST_CROWN_BACK, 26.5f, -18.42f, 6.95f, 1.45f, 0.12f, 0.45f, 150, 30, 35, P37_TEX_METAL, 0},
    {P37_KIND_MAST, P37_PART_MAST_CROWN, 26.5f, -18.58f, 6.95f, 1.35f, 0.06f, 0.45f, 255, 84, 52, P37_TEX_FLAT, 1},
    {P37_KIND_MAST, P37_PART_MAST_CAP, 26.5f, -18.5f, 7.45f, 0.55f, 0.35f, 0.05f, 42, 44, 48, P37_TEX_METAL, 0},
    // Gruppe C: Wagen-Unterstand (8,0,-35,05) vor der Marktfront
    {P37_KIND_SHELTER, P37_PART_SHELTER_ROOF, 8.0f, -35.05f, 2.575f, 2.40f, 0.60f, 0.075f, 150, 156, 164, P37_TEX_METAL, 0},
    {P37_KIND_SHELTER, P37_PART_SHELTER_POST_SW, 5.85f, -35.45f, 1.25f, 0.07f, 0.07f, 1.25f, 60, 62, 66, P37_TEX_METAL, 0},
    {P37_KIND_SHELTER, P37_PART_SHELTER_POST_NW, 5.85f, -34.65f, 1.25f, 0.07f, 0.07f, 1.25f, 60, 62, 66, P37_TEX_METAL, 0},
    {P37_KIND_SHELTER, P37_PART_SHELTER_POST_SE, 10.15f, -35.45f, 1.25f, 0.07f, 0.07f, 1.25f, 60, 62, 66, P37_TEX_METAL, 0},
    {P37_KIND_SHELTER, P37_PART_SHELTER_POST_NE, 10.15f, -34.65f, 1.25f, 0.07f, 0.07f, 1.25f, 60, 62, 66, P37_TEX_METAL, 0},
    {P37_KIND_SHELTER, P37_PART_SHELTER_RAIL, 10.15f, -35.05f, 0.90f, 0.05f, 0.50f, 0.05f, 120, 124, 128, P37_TEX_METAL, 0},
    {P37_KIND_SHELTER, P37_PART_SHELTER_CART_W, 6.5f, -35.05f, 0.55f, 0.50f, 0.35f, 0.55f, 192, 196, 202, P37_TEX_METAL, 0},
    {P37_KIND_SHELTER, P37_PART_SHELTER_CART_E, 9.42f, -35.05f, 0.55f, 0.45f, 0.35f, 0.55f, 198, 48, 42, P37_TEX_METAL, 0},
    // Gruppe D: Feuerwehr-Haus (146,50), Tore und Schild suedlich
    {P37_KIND_FIRE, P37_PART_FIRE_HALL, 146.0f, 50.0f, 2.80f, 6.00f, 3.50f, 2.80f, 208, 192, 168, P37_TEX_BRICK, 0},
    {P37_KIND_FIRE, P37_PART_FIRE_ROOF, 146.0f, 50.0f, 6.05f, 6.40f, 3.90f, 0.45f, 152, 54, 44, P37_TEX_ROOF, 0},
    {P37_KIND_FIRE, P37_PART_FIRE_PLINTH, 146.0f, 50.0f, 0.06f, 6.60f, 4.10f, 0.06f, 150, 148, 142, P37_TEX_STONE, 0},
    {P37_KIND_FIRE, P37_PART_FIRE_DOOR_W, 143.5f, 46.44f, 1.90f, 1.70f, 0.06f, 1.90f, 198, 32, 32, P37_TEX_METAL, 0},
    {P37_KIND_FIRE, P37_PART_FIRE_DOOR_E, 148.5f, 46.44f, 1.90f, 1.70f, 0.06f, 1.90f, 198, 32, 32, P37_TEX_METAL, 0},
    {P37_KIND_FIRE, P37_PART_FIRE_SIGN, 146.0f, 46.44f, 4.60f, 5.50f, 0.06f, 0.35f, 245, 245, 240, P37_TEX_FLAT, 1},
    {P37_KIND_FIRE, P37_PART_FIRE_BLUE_HOUSE, 146.0f, 46.42f, 5.35f, 0.55f, 0.10f, 0.20f, 30, 30, 36, P37_TEX_METAL, 0},
    {P37_KIND_FIRE, P37_PART_FIRE_BLUE_LENS, 146.0f, 46.30f, 5.35f, 0.42f, 0.05f, 0.16f, 36, 120, 255, P37_TEX_FLAT, 1},
    {P37_KIND_FIRE, P37_PART_FIRE_TOWER, 154.5f, 50.0f, 4.60f, 1.60f, 1.60f, 4.60f, 200, 176, 152, P37_TEX_BRICK, 0},
    {P37_KIND_FIRE, P37_PART_FIRE_TOWER_CAP, 154.5f, 50.0f, 9.45f, 1.85f, 1.85f, 0.25f, 142, 46, 38, P37_TEX_ROOF, 0},
    {P37_KIND_FIRE, P37_PART_FIRE_TOWER_SLIT, 154.5f, 48.37f, 7.50f, 0.50f, 0.06f, 0.50f, 62, 64, 72, P37_TEX_FLAT, 0},
    {P37_KIND_FIRE, P37_PART_FIRE_ANNEX, 138.5f, 50.0f, 1.90f, 1.80f, 2.80f, 1.90f, 206, 188, 164, P37_TEX_BRICK, 0},
    {P37_KIND_FIRE, P37_PART_FIRE_ANNEX_ROOF, 138.5f, 50.0f, 4.00f, 2.00f, 3.00f, 0.20f, 152, 54, 44, P37_TEX_ROOF, 0},
    {P37_KIND_FIRE, P37_PART_FIRE_FORECOURT, 146.0f, 43.5f, 0.05f, 7.00f, 3.00f, 0.05f, 158, 156, 150, P37_TEX_STONE, 0},
    {P37_KIND_FIRE, P37_PART_FIRE_ANNEX_DOOR, 138.5f, 47.14f, 1.05f, 0.60f, 0.06f, 1.05f, 70, 60, 52, P37_TEX_WOOD, 0},
    {P37_KIND_FIRE, P37_PART_FIRE_CHIMNEY, 143.0f, 51.0f, 6.90f, 0.50f, 0.50f, 0.40f, 170, 110, 90, P37_TEX_BRICK, 0},
};

// Host-Rueckruf (siehe Kopf). ctx wird unveraendert durchgereicht.
typedef int (*P37AddBoxFn)(void *ctx, float cx, float cy, float cz,
                           float hx, float hy, float hz,
                           int texId, int r, int g, int b, int glow);

struct P37Host {
    P37AddBoxFn addBox;
    void *ctx;
};

// Laufzustand: gebaute Box-Indizes je Tabelleneintrag (-1 =
// keine Box abgelehnt) plus ehrliche Zaehler fuer Test und
// Diagnose.
struct P37State {
    int built;
    int boxIdx[P37_BOX_COUNT];
    int builtBoxes;
};

static inline int p37BoxCount(void) {
    return P37_BOX_COUNT;
}

// Standort und Masse einer Tabellenbox lesen (1 = ok, 0 = falsch).
static inline int p37BoxDef(int idx, const P37Def **out) {
    if (idx < 0 || idx >= P37_BOX_COUNT) return 0;
    if (out == NULL) return 0;
    *out = &kP37Landmarks[idx];
    return 1;
}

// Zustand nullen (Box-Indizes zuruecksetzen).
static inline void p37Reset(P37State *st) {
    int i;
    if (st == NULL) return;
    st->built = 0;
    for (i = 0; i < P37_BOX_COUNT; i++) st->boxIdx[i] = -1;
    st->builtBoxes = 0;
}

// Alle 48 Wahrzeichen-Boxen einmalig an den Host melden:
// genau ein addBox je Tabelleneintrag, keine Wand-
// kollisionen, kein Tick. Rueckgabe ist die Zahl
// erfolgreich gebuchter Boxen (0 ohne Zustand oder Host).
// Der Host muss VOR dem Spieler-Block aufgerufen werden,
// damit die Boxen statisch im Grid landen.
static inline int p37Build(P37State *st, P37Host *host) {
    int i;
    int built = 0;
    if (st == NULL) return 0;
    p37Reset(st);
    if (host == NULL || host->addBox == NULL) return 0;
    for (i = 0; i < P37_BOX_COUNT; i++) {
        const P37Def *d = &kP37Landmarks[i];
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

#endif // GTA_PS2_GFX_LANDMARKS_P37_H
