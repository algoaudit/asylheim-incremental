// Ziegelei: Ofenhalle mit offener Front und
// Ziegelmauern, verjuengter hoher Rundschornstein,
// drei gestufte Ziegelstapel im Freien, Tongrube mit
// niedrigen Erdwaellen und heller Tonflaeche,
// Trockengestelle, schmalspuriges Kipploren-Gleis
// mit Wagen, kleine Buerohuette, Zaun mit Tor und
// 2 Hofleuchten (PS2-Grafik).
// Ursprung (0,0) = Hallenmittelpunkt, x Ost, y Nord. Alle
// Masse in Metern im echten 1:1-Massstab (Spieler 1,75 m).
// Reines C++98 (ee-g++ 3.2.3), kein Heap, kein STL, keine
// Laufzeit-Trig: nur eine const-Tabelle und Host-Rueckrufe.
//
// Budget (statisch, 0 Laufzeit-Kosten): genau 46 Boxen
// (P69_BOX_COUNT = 46), 0 neue Wandkollisionen, 0 neue
// Texturen. Der Boot-Hook laeuft im Weltaufbau VOR dem
// Spieler-Block, also landen alle Boxen im statischen
// Bereich (< playerCpuStart) im gta_far_render-Grid:
// kein Tick, keine Updates, keine neuen Texturen im VRAM.
//
// Lage (gegen hesepe_real_data.h und alle Bestands-
// Header geprueft): Die Anlage steht auf freier
// Wiese suedostlich der Halle, Mitte (150,-250),
// Fussabdruck x [128,04..171,96], y [-264,96..-235,04]:
// Ofenhalle im Nordwesten, Schornstein oestlich der
// Halle, Ziegelstapel und Gleis in der Mitte, Tongrube
// im Suedosten, Trockengestelle und Buerohuette im
// Nordosten, Zaun auf der Grundgrenze und 2 Leuchten
// im Hof. Der Schornstein erreicht 12,00 m Hoehe.
// Kleinster Abstand jeder Box-Kante zu allen Strassen-
// und Gleisachsen aus den Real-Daten: ueber 72 m
// (Gleis Typ 5 ueber 900 m fern, gefordert >= 4,5 m
// zur Strasse und >= 5,5 m zum Gleis). Alle Gebaeude
// bleiben 3D-disjunkt frei (kleinster Abstand ueber
// 100 m). Der Footprint liegt ausserhalb der
// Hallen-Ausschlusszone x [-45,45], y [-45,45]. Zur
// Mitte (150,-250) bleiben zu den Mittelpunkten aller
// Bestands-Pfeiler ueber 60 m Abstand (gefordert
// >= 25 m), und zu allen Bestands-Boxen gibt es
// keine 3D-Ueberlappung.
//
// Bestandteile (46 Boxen):
//   Gruppe A Ofenhalle (7): Nord-, West- und Ostwand
//     aus Ziegel (z 0,00..4,20) mit offener Front im
//     Sueden (nur 2 Eckpfeiler, 10 m Oeffnung), Dachtraufe
//     (z 4,20..5,20) und oberer Giebelstufe bis z 6,50.
//   Gruppe B Schornstein (4): verjuengter Schaft in
//     3 Stufen (z 0,00..4,00, 4,00..8,00 und 8,00..11,40,
//     Halbmass von 1,50 auf 1,00 fallend) mit breiterem
//     Ring am Kopf (z 11,40..12,00).
//   Gruppe C Stapel und Tongrube (11): 3 gestufte
//     Ziegelstapel (Basis z 0,00..1,05, Oberstufe
//     z 1,05..1,65) und Tongrube (helle Tonflaeche
//     z 0,00..0,18, 4 niedrige Erdwaelle z 0,00..0,65).
//   Gruppe D Gestelle und Gleis (11): 2 Trocken-
//     gestelle (je 2 Holzpfosten z 0,00..2,30 mit
//     Lattenrost-Platte z 1,15..1,30), 2 Schienen
//     der Schmalspurbahn (z 0,12..0,24) und niedriger
//     Kippwagen (Wanne z 0,25..0,60 mit 2 Seitenwaenden
//     z 0,60..1,05) auf dem Gleis vor der Hallenfront.
//   Gruppe E Buerohuette (3): Koerper (z 0,00..2,60)
//     mit flachem Dach (z 2,60..3,05) und Tuer an der
//     Suedseite (z 0,25..2,05).
//   Gruppe F Zaun und Tor (6): Zaunplatten auf der
//     Grenze (Nord, Ost, West und Sued in 2 Feldern,
//     z 0,00..1,60) und das Tor in der Suedluecke.
//   Gruppe G Leuchten (4): 2 Hofleuchten (Schaft
//     z 0,00..3,40) mit warm-weissen Leuchtkopfen
//     (glow = 1, z 3,40..3,62).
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
// konstruktiven Verbindungsflaechen (Wand/Pfeiler,
// Schaftstufen, Gestellrost, Wagenwanne, Mast/Kopf).
#ifndef GTA_PS2_GFX_ZIEGELEI_P69_H
#define GTA_PS2_GFX_ZIEGELEI_P69_H

#include <stddef.h>

#define P69_BOX_COUNT 46
#define P69_KILN_BOXES 7
#define P69_CHIMNEY_BOXES 4
#define P69_STACKPIT_BOXES 11
#define P69_RACKTRACK_BOXES 11
#define P69_HUT_BOXES 3
#define P69_FENCE_BOXES 6
#define P69_LAMP_BOXES 4

// Gruppen der Tabelle (nur Doku, Zaehlung und Vorschau).
#define P69_KIND_KILN 0
#define P69_KIND_CHIMNEY 1
#define P69_KIND_STACKPIT 2
#define P69_KIND_RACKTRACK 3
#define P69_KIND_HUT 4
#define P69_KIND_FENCE 5
#define P69_KIND_LAMP 6

// Teile je Gruppe (part-Feld der Tabelle).
#define P69_PART_WALL_N 0        // Halle: Nordwand
#define P69_PART_WALL_W 1        // Halle: Westwand
#define P69_PART_WALL_E 2        // Halle: Ostwand
#define P69_PART_PIER_W 3        // Halle: Frontpfeiler West
#define P69_PART_PIER_E 4        // Halle: Frontpfeiler Ost
#define P69_PART_ROOF_EAVE 5     // Halle: Dachtraufe
#define P69_PART_ROOF_TOP 6      // Halle: Giebelstufe
#define P69_PART_SHAFT_A 0       // Schornstein: Stufe unten
#define P69_PART_SHAFT_B 1       // Schornstein: Stufe Mitte
#define P69_PART_SHAFT_C 2       // Schornstein: Stufe oben
#define P69_PART_RIM 3           // Schornstein: Kopfring
#define P69_PART_STACK_A_BASE 0  // Stapel A: Basis
#define P69_PART_STACK_A_TOP 1   // Stapel A: Oberstufe
#define P69_PART_STACK_B_BASE 2  // Stapel B: Basis
#define P69_PART_STACK_B_TOP 3   // Stapel B: Oberstufe
#define P69_PART_STACK_C_BASE 4  // Stapel C: Basis
#define P69_PART_STACK_C_TOP 5   // Stapel C: Oberstufe
#define P69_PART_PIT_SURFACE 6   // Tongrube: Tonflaeche
#define P69_PART_PIT_WALL_N 7    // Tongrube: Erdwall Nord
#define P69_PART_PIT_WALL_S 8    // Tongrube: Erdwall Sued
#define P69_PART_PIT_WALL_W 9    // Tongrube: Erdwall West
#define P69_PART_PIT_WALL_E 10   // Tongrube: Erdwall Ost
#define P69_PART_RACK_A_POST_W 0 // Gestell A: Pfosten West
#define P69_PART_RACK_A_POST_E 1 // Gestell A: Pfosten Ost
#define P69_PART_RACK_A_SLAT 2   // Gestell A: Lattenrost
#define P69_PART_RACK_B_POST_W 3 // Gestell B: Pfosten West
#define P69_PART_RACK_B_POST_E 4 // Gestell B: Pfosten Ost
#define P69_PART_RACK_B_SLAT 5   // Gestell B: Lattenrost
#define P69_PART_RAIL_N 6        // Gleis: Schiene Nord
#define P69_PART_RAIL_S 7        // Gleis: Schiene Sued
#define P69_PART_WAGON_BED 8     // Wagen: Wanne
#define P69_PART_WAGON_SIDE_N 9  // Wagen: Seitenwand Nord
#define P69_PART_WAGON_SIDE_S 10 // Wagen: Seitenwand Sued
#define P69_PART_HUT_BODY 0      // Huette: Koerper
#define P69_PART_HUT_ROOF 1      // Huette: Dach
#define P69_PART_HUT_DOOR 2      // Huette: Tuer Sued
#define P69_PART_FENCE_N 0       // Zaun: Nordfeld
#define P69_PART_FENCE_S_W 1     // Zaun: Suedfeld West
#define P69_PART_FENCE_S_E 2     // Zaun: Suedfeld Ost
#define P69_PART_FENCE_E 3       // Zaun: Ostfeld
#define P69_PART_FENCE_W 4       // Zaun: Westfeld
#define P69_PART_GATE 5          // Zaun: Tor
#define P69_PART_LAMP_POST 0     // Leuchte: Stahlmast
#define P69_PART_LAMP_HEAD 1     // Leuchte: Leuchtkopf

// Texturen wie TEX_* in main_ps2.cpp (0 Stein, 3 Holz, 9 Metall).
#define P69_TEX_STONE 0
#define P69_TEX_WOOD 3
#define P69_TEX_METAL 9
#define P69_TEX_FLAT (-1)

struct P69Def {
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

// Die 46 Ziegelei-Boxen in Baufolge (Meter, Ursprung
// Hallenmitte). Der _test vergleicht diese Tabelle
// zeilengenau mit dem Kompilat.
static const P69Def kP69Ziegelei[P69_BOX_COUNT] = {
    // Gruppe A: Ziegelwaende z 0,00..4,20, offene Front
    {P69_KIND_KILN, P69_PART_WALL_N, 138.0f, -237.2f, 2.10f, 8.0f, 0.2f, 2.10f, 158, 88, 68, P69_TEX_STONE, 0},
    {P69_KIND_KILN, P69_PART_WALL_W, 130.2f, -242.1f, 2.10f, 0.2f, 4.7f, 2.10f, 158, 88, 68, P69_TEX_STONE, 0},
    {P69_KIND_KILN, P69_PART_WALL_E, 145.8f, -242.1f, 2.10f, 0.2f, 4.7f, 2.10f, 162, 92, 70, P69_TEX_STONE, 0},
    {P69_KIND_KILN, P69_PART_PIER_W, 131.5f, -247.0f, 2.10f, 1.5f, 0.2f, 2.10f, 150, 82, 62, P69_TEX_STONE, 0},
    {P69_KIND_KILN, P69_PART_PIER_E, 144.5f, -247.0f, 2.10f, 1.5f, 0.2f, 2.10f, 150, 82, 62, P69_TEX_STONE, 0},
    // Gruppe A: Dachtraufe z 4,20..5,20 und Giebelstufe bis 6,50
    {P69_KIND_KILN, P69_PART_ROOF_EAVE, 138.0f, -242.0f, 4.70f, 8.6f, 5.6f, 0.50f, 72, 74, 82, P69_TEX_METAL, 0},
    {P69_KIND_KILN, P69_PART_ROOF_TOP, 138.0f, -242.0f, 5.85f, 4.0f, 2.8f, 0.65f, 82, 84, 92, P69_TEX_METAL, 0},
    // Gruppe B: Schornstein verjuengt bis 12,00 mit Kopfring
    {P69_KIND_CHIMNEY, P69_PART_SHAFT_A, 149.0f, -240.0f, 2.00f, 1.50f, 1.50f, 2.00f, 166, 94, 72, P69_TEX_STONE, 0},
    {P69_KIND_CHIMNEY, P69_PART_SHAFT_B, 149.0f, -240.0f, 6.00f, 1.25f, 1.25f, 2.00f, 160, 90, 70, P69_TEX_STONE, 0},
    {P69_KIND_CHIMNEY, P69_PART_SHAFT_C, 149.0f, -240.0f, 9.70f, 1.00f, 1.00f, 1.70f, 154, 86, 66, P69_TEX_STONE, 0},
    {P69_KIND_CHIMNEY, P69_PART_RIM, 149.0f, -240.0f, 11.70f, 1.18f, 1.18f, 0.30f, 120, 112, 104, P69_TEX_STONE, 0},
    // Gruppe C: 3 gestufte Ziegelstapel
    {P69_KIND_STACKPIT, P69_PART_STACK_A_BASE, 136.0f, -252.0f, 0.525f, 2.30f, 1.45f, 0.525f, 172, 96, 64, P69_TEX_STONE, 0},
    {P69_KIND_STACKPIT, P69_PART_STACK_A_TOP, 136.0f, -252.0f, 1.35f, 1.80f, 1.05f, 0.30f, 184, 106, 72, P69_TEX_STONE, 0},
    {P69_KIND_STACKPIT, P69_PART_STACK_B_BASE, 144.0f, -253.5f, 0.525f, 2.30f, 1.45f, 0.525f, 166, 90, 60, P69_TEX_STONE, 0},
    {P69_KIND_STACKPIT, P69_PART_STACK_B_TOP, 144.0f, -253.5f, 1.35f, 1.80f, 1.05f, 0.30f, 178, 100, 68, P69_TEX_STONE, 0},
    {P69_KIND_STACKPIT, P69_PART_STACK_C_BASE, 152.0f, -252.0f, 0.525f, 2.30f, 1.45f, 0.525f, 176, 102, 70, P69_TEX_STONE, 0},
    {P69_KIND_STACKPIT, P69_PART_STACK_C_TOP, 152.0f, -252.0f, 1.35f, 1.80f, 1.05f, 0.30f, 186, 110, 76, P69_TEX_STONE, 0},
    // Gruppe C: Tongrube, helle Tonflaeche und 4 Erdwaelle
    {P69_KIND_STACKPIT, P69_PART_PIT_SURFACE, 163.0f, -259.0f, 0.09f, 6.0f, 3.5f, 0.09f, 214, 198, 162, P69_TEX_STONE, 0},
    {P69_KIND_STACKPIT, P69_PART_PIT_WALL_N, 163.0f, -255.2f, 0.325f, 6.6f, 0.3f, 0.325f, 150, 124, 88, P69_TEX_STONE, 0},
    {P69_KIND_STACKPIT, P69_PART_PIT_WALL_S, 163.0f, -262.8f, 0.325f, 6.6f, 0.3f, 0.325f, 150, 124, 88, P69_TEX_STONE, 0},
    {P69_KIND_STACKPIT, P69_PART_PIT_WALL_W, 156.7f, -259.0f, 0.325f, 0.3f, 3.5f, 0.325f, 144, 118, 82, P69_TEX_STONE, 0},
    {P69_KIND_STACKPIT, P69_PART_PIT_WALL_E, 169.3f, -259.0f, 0.325f, 0.3f, 3.5f, 0.325f, 144, 118, 82, P69_TEX_STONE, 0},
    // Gruppe D: 2 Trockengestelle (Pfosten und Lattenrost)
    {P69_KIND_RACKTRACK, P69_PART_RACK_A_POST_W, 154.2f, -239.0f, 1.15f, 0.09f, 0.09f, 1.15f, 128, 102, 70, P69_TEX_WOOD, 0},
    {P69_KIND_RACKTRACK, P69_PART_RACK_A_POST_E, 159.8f, -239.0f, 1.15f, 0.09f, 0.09f, 1.15f, 128, 102, 70, P69_TEX_WOOD, 0},
    {P69_KIND_RACKTRACK, P69_PART_RACK_A_SLAT, 157.0f, -239.0f, 1.225f, 2.71f, 0.55f, 0.075f, 168, 138, 96, P69_TEX_WOOD, 0},
    {P69_KIND_RACKTRACK, P69_PART_RACK_B_POST_W, 154.2f, -243.5f, 1.15f, 0.09f, 0.09f, 1.15f, 128, 102, 70, P69_TEX_WOOD, 0},
    {P69_KIND_RACKTRACK, P69_PART_RACK_B_POST_E, 159.8f, -243.5f, 1.15f, 0.09f, 0.09f, 1.15f, 128, 102, 70, P69_TEX_WOOD, 0},
    {P69_KIND_RACKTRACK, P69_PART_RACK_B_SLAT, 157.0f, -243.5f, 1.225f, 2.71f, 0.55f, 0.075f, 168, 138, 96, P69_TEX_WOOD, 0},
    // Gruppe D: Schmalspur-Gleis und Kippwagen vor der Halle
    {P69_KIND_RACKTRACK, P69_PART_RAIL_N, 144.5f, -255.65f, 0.18f, 11.5f, 0.09f, 0.06f, 96, 98, 104, P69_TEX_METAL, 0},
    {P69_KIND_RACKTRACK, P69_PART_RAIL_S, 144.5f, -256.35f, 0.18f, 11.5f, 0.09f, 0.06f, 96, 98, 104, P69_TEX_METAL, 0},
    {P69_KIND_RACKTRACK, P69_PART_WAGON_BED, 139.0f, -256.0f, 0.425f, 1.60f, 0.85f, 0.175f, 88, 90, 96, P69_TEX_METAL, 0},
    {P69_KIND_RACKTRACK, P69_PART_WAGON_SIDE_N, 139.0f, -255.19f, 0.825f, 1.60f, 0.08f, 0.225f, 104, 62, 44, P69_TEX_METAL, 0},
    {P69_KIND_RACKTRACK, P69_PART_WAGON_SIDE_S, 139.0f, -256.81f, 0.825f, 1.60f, 0.08f, 0.225f, 104, 62, 44, P69_TEX_METAL, 0},
    // Gruppe E: Buerohuette mit Dach und Tuer an der Suedseite
    {P69_KIND_HUT, P69_PART_HUT_BODY, 166.0f, -241.0f, 1.30f, 2.60f, 1.90f, 1.30f, 176, 150, 112, P69_TEX_WOOD, 0},
    {P69_KIND_HUT, P69_PART_HUT_ROOF, 166.0f, -241.0f, 2.825f, 2.90f, 2.20f, 0.225f, 78, 80, 88, P69_TEX_METAL, 0},
    {P69_KIND_HUT, P69_PART_HUT_DOOR, 166.0f, -242.95f, 1.15f, 0.50f, 0.05f, 0.90f, 52, 74, 58, P69_TEX_METAL, 0},
    // Gruppe F: Zaunplatten auf der Grenze und Tor im Suedzaun
    {P69_KIND_FENCE, P69_PART_FENCE_N, 150.0f, -235.1f, 0.80f, 21.9f, 0.06f, 0.80f, 104, 112, 118, P69_TEX_METAL, 0},
    {P69_KIND_FENCE, P69_PART_FENCE_S_W, 141.05f, -264.9f, 0.80f, 12.95f, 0.06f, 0.80f, 104, 112, 118, P69_TEX_METAL, 0},
    {P69_KIND_FENCE, P69_PART_FENCE_S_E, 164.45f, -264.9f, 0.80f, 7.45f, 0.06f, 0.80f, 104, 112, 118, P69_TEX_METAL, 0},
    {P69_KIND_FENCE, P69_PART_FENCE_E, 171.9f, -250.0f, 0.80f, 0.06f, 14.84f, 0.80f, 104, 112, 118, P69_TEX_METAL, 0},
    {P69_KIND_FENCE, P69_PART_FENCE_W, 128.1f, -250.0f, 0.80f, 0.06f, 14.84f, 0.80f, 104, 112, 118, P69_TEX_METAL, 0},
    {P69_KIND_FENCE, P69_PART_GATE, 155.5f, -264.9f, 0.80f, 1.50f, 0.06f, 0.80f, 62, 96, 150, P69_TEX_METAL, 0},
    // Gruppe G: 2 Hofleuchten (Mast und Leuchtkopf)
    {P69_KIND_LAMP, P69_PART_LAMP_POST, 131.0f, -262.0f, 1.70f, 0.07f, 0.07f, 1.70f, 96, 100, 106, P69_TEX_METAL, 0},
    {P69_KIND_LAMP, P69_PART_LAMP_HEAD, 131.0f, -262.0f, 3.51f, 0.24f, 0.24f, 0.11f, 255, 238, 200, P69_TEX_FLAT, 1},
    {P69_KIND_LAMP, P69_PART_LAMP_POST, 155.0f, -263.5f, 1.70f, 0.07f, 0.07f, 1.70f, 96, 100, 106, P69_TEX_METAL, 0},
    {P69_KIND_LAMP, P69_PART_LAMP_HEAD, 155.0f, -263.5f, 3.51f, 0.24f, 0.24f, 0.11f, 255, 238, 200, P69_TEX_FLAT, 1},
};

// Host-Rueckruf (siehe Kopf). ctx wird unveraendert durchgereicht.
typedef int (*P69AddBoxFn)(void *ctx, float cx, float cy, float cz,
                           float hx, float hy, float hz,
                           int texId, int r, int g, int b, int glow);

struct P69Host {
    P69AddBoxFn addBox;
    void *ctx;
};

// Laufzustand: gebaute Box-Indizes je Tabelleneintrag (-1 =
// keine Box abgelehnt) plus ehrliche Zaehler fuer Test und
// Diagnose.
struct P69State {
    int built;
    int boxIdx[P69_BOX_COUNT];
    int builtBoxes;
};

static inline int p69BoxCount(void) {
    return P69_BOX_COUNT;
}

// Standort und Masse einer Tabellenbox lesen (1 = ok, 0 = falsch).
static inline int p69BoxDef(int idx, const P69Def **out) {
    if (idx < 0 || idx >= P69_BOX_COUNT) return 0;
    if (out == NULL) return 0;
    *out = &kP69Ziegelei[idx];
    return 1;
}

// Zustand nullen (Box-Indizes zuruecksetzen).
static inline void p69Reset(P69State *st) {
    int i;
    if (st == NULL) return;
    st->built = 0;
    for (i = 0; i < P69_BOX_COUNT; i++) st->boxIdx[i] = -1;
    st->builtBoxes = 0;
}

// Alle 46 Ziegelei-Boxen einmalig an den Host melden: genau
// ein addBox je Tabelleneintrag, keine Wandkollisionen,
// kein Tick. Rueckgabe ist die Zahl erfolgreich gebuchter
// Boxen (0 ohne Zustand oder Host). Der Host muss VOR dem
// Spieler-Block aufgerufen werden, damit die Boxen
// statisch im Grid landen.
static inline int p69Build(P69State *st, P69Host *host) {
    int i;
    int built = 0;
    if (st == NULL) return 0;
    p69Reset(st);
    if (host == NULL || host->addBox == NULL) return 0;
    for (i = 0; i < P69_BOX_COUNT; i++) {
        const P69Def *d = &kP69Ziegelei[i];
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

#endif // GTA_PS2_GFX_ZIEGELEI_P69_H
