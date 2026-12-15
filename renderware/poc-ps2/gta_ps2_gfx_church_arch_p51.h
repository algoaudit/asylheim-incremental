// St.-Martin-Kirchhof-Steinbogen mit Turm-Bodenstrahlern,
// Gasthof-Laternenbogen, historischer Heuwagen-Unterstand
// und vier beleuchtete blaue P-Parkschilder
// (PS2 AAA Grafik-Pfeiler 51, 1:1-Massstab; 1600 m x 1600 m,
// Ursprung (0,0) = LAB-Hallenmitte, x Ost, y Nord,
// Spieler 1,75 m): ein steinerner Kirchhof-Bogen an der
// Ostseite der 25,7-m-St.-Martin-Kirche, ein geschwungener
// Laternenbogen am freien Ost-Dorfeingang, ein offener
// Schau-Unterstand mit klassischem Heuwagen auf freier
// Wiese und vier blaue deutsche P-Parkplatzschilder an
// den Vorplatzraendern von Markt, Dorf-Bahnhof, LAB-Hof
// und Sportheim.
//
//   Gruppe A (12 Boxen): Kirchhof-Steinbogen (Gesamt-
//     hoehe 3,15 m, Schlussstein und schmiedeeisernes
//     Kreuz bis 3,60 m) sauber oestlich und noerdlich
//     des Kirchturms bei y = -43,30, Pfeilerachsen
//     x = 47,20 und x = 49,60: je ein Naturstein-Sockel
//     (0..0,25 m) und Naturstein-Pfeiler (0,25..2,65 m,
//     TEX_STONE), der Torbogen-Sturz (z 2,65..3,15 m)
//     spannt mit 1,80 m lichter Weite zwischen den
//     Pfeilern, ein Schlussstein sitzt an der Suedseite
//     des Sturzes und das schmiedeeiserne Kreuz
//     (TEX_METAL, senkrecht 3,15..3,60 m, quer
//     3,36..3,48 m) steht auf dem Sturz. Vier kleine
//     Bodenstrahler-Sockel (0..0,18 m, warmes Uplight,
//     glow = 1) stehen an den Pfeilerecken. Die
//     Kirchen-Tuerachse (x = 40, Nordwand y = -44) und
//     der gesamte Kirchen-Vorplatz mit Stufen, Pollern,
//     Ketten und Kandelabern bleiben 100 % frei: die
//     naechste Bogenbox haelt ueber 5 m Abstand zur
//     Tuerachse, der Turm (x ab 44,35) bleibt mit
//     mindestens 0,27 m Plattenspiel frei und alle
//     Ecken halten mindestens 4,5 m Abstand zu jeder
//     Strassenmittellinie (kleinster Wert an der
//     Ost-Sockel-Suedecke, Segment (40,-52)-(80,-40)).
//   Gruppe B (10 Boxen): Gasthof-Laternenbogen am freien
//     Ost-Dorfeingang (170,-25) auf der Wiese neben der
//     Rehhagen-Achse: zwei dunkle Holzpfosten
//     (TEX_WOOD, Sockelplatte 0..0,20 m, Pfosten
//     0,20..3,20 m) im Abstand von 4,0 m, ein in drei
//     Stufen geschwungener Querbalken (Unterkante
//     3,20 m, Seitenstufen bis 3,30 m, Mittelstufe
//     3,20..3,40 m) und drei warm leuchtende
//     Kugellaternen (glow = 1) an der Suedseite des
//     Balkens (z 3,00..3,26 m, ausserhalb der
//     Durchgangslinie unter dem Balken). Jede Boxecke
//     haelt mindestens 5,0 m Abstand zur Fahrbahnmitte
//     (Segment (200,10)-(160,-55)).
//   Gruppe C (12 Boxen): historischer Heuwagen-Schau-
//     Unterstand (450,-120) auf freier Hof-/Wiesenrand-
//     flaeche im Umland, ueber 90 m von jeder
//     Strassenmittellinie und ueber 60 m von jedem
//     Gebaeude entfernt (gefordert: ueber 10 m): vier
//     Holzpfosten (0..2,70 m, TEX_WOOD), gestuftes
//     rotes Ziegeldach (TEX_ROOF, Unterstufe
//     2,70..2,95 m, Oberstufe 2,95..3,20 m), darunter
//     ein klassischer Holz-Heuwagen mit Wagenbett
//     (0,55..0,70 m), goldgelber Heuladung
//     (0,70..1,55 m, 218,182,78) und vier Raedern
//     (0..0,70 m) an den Bettseiten.
//   Gruppe D (12 Boxen = 4 x 3): vier beleuchtete blaue
//     deutsche P-Parkschilder (Gesamthoehe 2,85 m): je
//     ein schlanker Stahlmast (TEX_METAL, 0..2,85 m)
//     hinter dem Schild, ein tiefblaues Schild
//     (22,74,178, z 2,15..2,85 m) und ein weisses
//     P-Leuchtfeld (glow = 1, z 2,30..2,70 m) an der
//     Schauseite. Standorte: Markt-Vorplatz Ost
//     (16,-35, Schildseite Nord zur Hauptstrasse),
//     Dorf-Bahnhof-Vorplatz (57,-63,50, suedlich des
//     Stationshauses, Schildseite Sued), LAB-Besucherhof
//     (18,-18, oestlich der Halle, Schildseite Sued)
//     und Sportplatz am Sportheim (92,50,-26, im
//     Ostschlitz neben dem Sportheim, Schildseite
//     Sued). Alle Masten halten mindestens 4,5 m
//     Abstand zu jeder Strassenmittellinie (kleinster
//     Wert am Dorf-Bahnhof, Segment (0,-60)-(200,-95));
//     alle Tueren, Tuerkorridore und Zebrastreifen
//     bleiben frei.
//
// Alle Winkel und Lagen sind Literale; das Modul braucht
// zur Bauzeit keine Trigonometrie und enthaelt nirgends
// eine Laufzeit-Winkelfunktion. Reines C++98 (ee-g++
// 3.2.3), kein Heap, kein STL: nur eine feste Tabelle
// und ein Host-Rueckruf wie bei
// gta_ps2_gfx_kleingaerten_p41.h. Eine Wand-Kollision
// meldet dieses Modul nie (0 Kollisionen): alle Boxen
// sind reine Sicht-Props. Beruehrende Bauteilfugen
// (Sturz auf Pfeilern, Mast am Schild, Rad am Wagen-
// bett, Kreuzbalken am Kreuzschaft) sind stirnseitig
// aneinander gesetzt und ueberlappen nie.
//
// BOXBUDGET (50-FPS-Garantie): genau 46 statische Boxen
// (Deckel 46), beim Weltaufbau VOR dem Spieler-Block
// gebaut, damit sie im gta_far_render-Spatial-Grid
// landen und bis 450 m sauber gecullt werden. Danach
// 0 Aufwand je Bild (kein Tick).
//
// Freiraum-Garantien (der _test prueft sie exakt nach):
// jede Boxenecke haelt mindestens 4,5 m Abstand zu allen
// 154 Strassen-Mittellinien aus hesepe_real_data.h
// (Laternenbogen mindestens 5,0 m, Heuwagen-Unterstand
// ueber 90 m); kein Fussabdruck schneidet ein Gebaeude
// der 219er-Tabelle, ein Dorfgebaeude, die LAB-Halle,
// den Bulli-Start, die Kirchen-Tuerachse oder eine
// Bestands-Box der uebrigen Grafik-Module
// (3D-disjunkt geprueft, Beruehrung ausgenommen).
//
// Host-Vertrag wie bei gta_ps2_gfx_kleingaerten_p41.h:
// addBox meldet eine achsparallele Box (Mitte cx,cy,cz,
// Halbmase hx,hy,hz, reine Farbe r,g,b, Textur texId
// mit -1 = flach, 0 = TEX_STONE, 3 = TEX_WOOD,
// 4 = TEX_ROOF bzw. 9 = TEX_METAL wie in main_ps2.cpp,
// glow 1 = Leuchtflaeche) und gibt den stabilen Box-Index
// zurueck oder -1. Empfohlener Adapter:
// appendCpuBox mit Einheitsachsen plus
// texTop/texSide/glow setzen.
#ifndef GTA_PS2_GFX_CHURCH_ARCH_P51_H
#define GTA_PS2_GFX_CHURCH_ARCH_P51_H

#include <stddef.h>

#define P51_BOX_COUNT 46
#define P51_CHURCH_BOXES 12
#define P51_LANTERN_BOXES 10
#define P51_HAY_BOXES 12
#define P51_PSIGN_BOXES 12

// Gruppen der Tabelle (nur Doku, Zaehlung und Vorschau).
#define P51_KIND_CHURCH 0
#define P51_KIND_LANTERN 1
#define P51_KIND_HAY 2
#define P51_KIND_PSIGN 3

// Teile je Gruppe (part-Feld der Tabelle).
#define P51_PART_PLINTH 0      // Bogen: Naturstein-Sockel (2x)
#define P51_PART_PILLAR 1      // Bogen: Naturstein-Pfeiler (2x)
#define P51_PART_LINTEL 2      // Bogen: Torbogen-Sturz (2,65..3,15)
#define P51_PART_KEYSTONE 3    // Bogen: Schlussstein (Suedseite)
#define P51_PART_CROSS_V 4     // Bogen: Kreuz senkrecht (3,15..3,60)
#define P51_PART_CROSS_H 5     // Bogen: Kreuz quer (3,36..3,48)
#define P51_PART_SPOT 6        // Bogen: Bodenstrahler (4x, glow)
#define P51_PART_BASE 0        // Laternenbogen: Sockelplatte (2x)
#define P51_PART_POST 1        // Laternenbogen: Holzpfosten (2x)
#define P51_PART_BEAM_L 2      // Laternenbogen: Querbalken links
#define P51_PART_BEAM_C 3      // Laternenbogen: Querbalken Mitte (bis 3,40)
#define P51_PART_BEAM_R 4      // Laternenbogen: Querbalken rechts
#define P51_PART_GLOBE 5       // Laternenbogen: Kugellaterne (3x, glow)
#define P51_PART_HPOST 0       // Unterstand: Holzpfosten (4x)
#define P51_PART_ROOF_LO 1     // Unterstand: Dach-Unterstufe (2,70..2,95)
#define P51_PART_ROOF_HI 2     // Unterstand: Dach-Oberstufe (2,95..3,20)
#define P51_PART_BED 3         // Heuwagen: Wagenbett
#define P51_PART_HAY 4         // Heuwagen: goldgelbe Heuladung
#define P51_PART_WHEEL 5       // Heuwagen: Rad (4x)
#define P51_PART_MAST 0        // P-Schild: Stahlmast (0..2,85)
#define P51_PART_SHIELD 1      // P-Schild: blaues Schild (2,15..2,85)
#define P51_PART_PFIELD 2      // P-Schild: weisses P-Feld (glow)

// Texturen wie in main_ps2.cpp (-1 = reine Farbe).
#define P51_TEX_FLAT (-1)
#define P51_TEX_STONE 0
#define P51_TEX_WOOD 3
#define P51_TEX_ROOF 4
#define P51_TEX_METAL 9

struct P51Def {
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
static const P51Def kP51Props[P51_BOX_COUNT] = {
    // Kirchhof-Steinbogen Ost (48,40,-43,30): Sockel, Pfeiler, Sturz, Schlussstein, Kreuz, 4 Strahler
    {P51_KIND_CHURCH, P51_PART_PLINTH, 47.20f, -43.30f, 0.125f, 0.38f, 0.38f, 0.125f, 168, 162, 148, P51_TEX_STONE, 0},
    {P51_KIND_CHURCH, P51_PART_PLINTH, 49.60f, -43.30f, 0.125f, 0.38f, 0.38f, 0.125f, 168, 162, 148, P51_TEX_STONE, 0},
    {P51_KIND_CHURCH, P51_PART_PILLAR, 47.20f, -43.30f, 1.450f, 0.30f, 0.30f, 1.200f, 176, 170, 156, P51_TEX_STONE, 0},
    {P51_KIND_CHURCH, P51_PART_PILLAR, 49.60f, -43.30f, 1.450f, 0.30f, 0.30f, 1.200f, 176, 170, 156, P51_TEX_STONE, 0},
    {P51_KIND_CHURCH, P51_PART_LINTEL, 48.40f, -43.30f, 2.900f, 1.50f, 0.22f, 0.250f, 160, 154, 140, P51_TEX_STONE, 0},
    {P51_KIND_CHURCH, P51_PART_KEYSTONE, 48.40f, -43.58f, 2.900f, 0.24f, 0.06f, 0.250f, 186, 180, 164, P51_TEX_STONE, 0},
    {P51_KIND_CHURCH, P51_PART_CROSS_V, 48.40f, -43.30f, 3.375f, 0.045f, 0.045f, 0.225f, 40, 40, 44, P51_TEX_METAL, 0},
    {P51_KIND_CHURCH, P51_PART_CROSS_H, 48.40f, -43.30f, 3.420f, 0.240f, 0.045f, 0.060f, 40, 40, 44, P51_TEX_METAL, 0},
    {P51_KIND_CHURCH, P51_PART_SPOT, 47.20f, -42.75f, 0.090f, 0.14f, 0.14f, 0.090f, 255, 196, 110, P51_TEX_FLAT, 1},
    {P51_KIND_CHURCH, P51_PART_SPOT, 47.20f, -43.85f, 0.090f, 0.14f, 0.14f, 0.090f, 255, 196, 110, P51_TEX_FLAT, 1},
    {P51_KIND_CHURCH, P51_PART_SPOT, 49.60f, -42.75f, 0.090f, 0.14f, 0.14f, 0.090f, 255, 196, 110, P51_TEX_FLAT, 1},
    {P51_KIND_CHURCH, P51_PART_SPOT, 49.60f, -43.85f, 0.090f, 0.14f, 0.14f, 0.090f, 255, 196, 110, P51_TEX_FLAT, 1},
    // Gasthof-Laternenbogen Ost-Dorfeingang (170,-25): Sockel, Pfosten, 3 Balkenstufen, 3 Kugeln
    {P51_KIND_LANTERN, P51_PART_BASE, 168.00f, -25.00f, 0.100f, 0.26f, 0.26f, 0.100f, 168, 162, 148, P51_TEX_STONE, 0},
    {P51_KIND_LANTERN, P51_PART_BASE, 172.00f, -25.00f, 0.100f, 0.26f, 0.26f, 0.100f, 168, 162, 148, P51_TEX_STONE, 0},
    {P51_KIND_LANTERN, P51_PART_POST, 168.00f, -25.00f, 1.700f, 0.11f, 0.11f, 1.500f, 74, 54, 36, P51_TEX_WOOD, 0},
    {P51_KIND_LANTERN, P51_PART_POST, 172.00f, -25.00f, 1.700f, 0.11f, 0.11f, 1.500f, 74, 54, 36, P51_TEX_WOOD, 0},
    {P51_KIND_LANTERN, P51_PART_BEAM_L, 168.65f, -25.00f, 3.250f, 0.65f, 0.16f, 0.050f, 84, 62, 40, P51_TEX_WOOD, 0},
    {P51_KIND_LANTERN, P51_PART_BEAM_C, 170.00f, -25.00f, 3.300f, 0.70f, 0.16f, 0.100f, 92, 68, 44, P51_TEX_WOOD, 0},
    {P51_KIND_LANTERN, P51_PART_BEAM_R, 171.35f, -25.00f, 3.250f, 0.65f, 0.16f, 0.050f, 84, 62, 40, P51_TEX_WOOD, 0},
    {P51_KIND_LANTERN, P51_PART_GLOBE, 168.60f, -25.30f, 3.130f, 0.14f, 0.14f, 0.130f, 255, 214, 140, P51_TEX_FLAT, 1},
    {P51_KIND_LANTERN, P51_PART_GLOBE, 170.00f, -25.30f, 3.130f, 0.14f, 0.14f, 0.130f, 255, 214, 140, P51_TEX_FLAT, 1},
    {P51_KIND_LANTERN, P51_PART_GLOBE, 171.40f, -25.30f, 3.130f, 0.14f, 0.14f, 0.130f, 255, 214, 140, P51_TEX_FLAT, 1},
    // Heuwagen-Unterstand (450,-120): 4 Pfosten, 2 Dachstufen, Wagenbett, Heuladung, 4 Raeder
    {P51_KIND_HAY, P51_PART_HPOST, 447.80f, -121.60f, 1.350f, 0.09f, 0.09f, 1.350f, 112, 82, 48, P51_TEX_WOOD, 0},
    {P51_KIND_HAY, P51_PART_HPOST, 452.20f, -121.60f, 1.350f, 0.09f, 0.09f, 1.350f, 112, 82, 48, P51_TEX_WOOD, 0},
    {P51_KIND_HAY, P51_PART_HPOST, 447.80f, -118.40f, 1.350f, 0.09f, 0.09f, 1.350f, 112, 82, 48, P51_TEX_WOOD, 0},
    {P51_KIND_HAY, P51_PART_HPOST, 452.20f, -118.40f, 1.350f, 0.09f, 0.09f, 1.350f, 112, 82, 48, P51_TEX_WOOD, 0},
    {P51_KIND_HAY, P51_PART_ROOF_LO, 450.00f, -120.00f, 2.825f, 2.60f, 1.95f, 0.125f, 168, 52, 40, P51_TEX_ROOF, 0},
    {P51_KIND_HAY, P51_PART_ROOF_HI, 450.00f, -120.00f, 3.075f, 2.60f, 1.00f, 0.125f, 178, 58, 44, P51_TEX_ROOF, 0},
    {P51_KIND_HAY, P51_PART_BED, 450.00f, -120.00f, 0.625f, 1.90f, 0.75f, 0.075f, 128, 94, 56, P51_TEX_WOOD, 0},
    {P51_KIND_HAY, P51_PART_HAY, 450.00f, -120.00f, 1.125f, 1.60f, 0.60f, 0.425f, 218, 182, 78, P51_TEX_FLAT, 0},
    {P51_KIND_HAY, P51_PART_WHEEL, 448.50f, -120.81f, 0.350f, 0.35f, 0.06f, 0.350f, 84, 60, 36, P51_TEX_WOOD, 0},
    {P51_KIND_HAY, P51_PART_WHEEL, 451.50f, -120.81f, 0.350f, 0.35f, 0.06f, 0.350f, 84, 60, 36, P51_TEX_WOOD, 0},
    {P51_KIND_HAY, P51_PART_WHEEL, 448.50f, -119.19f, 0.350f, 0.35f, 0.06f, 0.350f, 84, 60, 36, P51_TEX_WOOD, 0},
    {P51_KIND_HAY, P51_PART_WHEEL, 451.50f, -119.19f, 0.350f, 0.35f, 0.06f, 0.350f, 84, 60, 36, P51_TEX_WOOD, 0},
    // P-Schild Markt (16,-35): Mast suedlich hinter dem Schild, P-Feld Nordseite
    {P51_KIND_PSIGN, P51_PART_MAST, 16.00f, -35.09f, 1.425f, 0.055f, 0.055f, 1.425f, 92, 96, 100, P51_TEX_METAL, 0},
    {P51_KIND_PSIGN, P51_PART_SHIELD, 16.00f, -35.00f, 2.500f, 0.45f, 0.035f, 0.350f, 22, 74, 178, P51_TEX_FLAT, 0},
    {P51_KIND_PSIGN, P51_PART_PFIELD, 16.00f, -34.94f, 2.500f, 0.28f, 0.025f, 0.200f, 240, 244, 248, P51_TEX_FLAT, 1},
    // P-Schild Dorf-Bahnhof (57,-63,5): Mast noerdlich hinter dem Schild, P-Feld Suedseite
    {P51_KIND_PSIGN, P51_PART_MAST, 57.00f, -63.41f, 1.425f, 0.055f, 0.055f, 1.425f, 92, 96, 100, P51_TEX_METAL, 0},
    {P51_KIND_PSIGN, P51_PART_SHIELD, 57.00f, -63.50f, 2.500f, 0.45f, 0.035f, 0.350f, 22, 74, 178, P51_TEX_FLAT, 0},
    {P51_KIND_PSIGN, P51_PART_PFIELD, 57.00f, -63.56f, 2.500f, 0.28f, 0.025f, 0.200f, 240, 244, 248, P51_TEX_FLAT, 1},
    // P-Schild LAB-Besucherhof (18,-18): Mast noerdlich hinter dem Schild, P-Feld Suedseite
    {P51_KIND_PSIGN, P51_PART_MAST, 18.00f, -17.91f, 1.425f, 0.055f, 0.055f, 1.425f, 92, 96, 100, P51_TEX_METAL, 0},
    {P51_KIND_PSIGN, P51_PART_SHIELD, 18.00f, -18.00f, 2.500f, 0.45f, 0.035f, 0.350f, 22, 74, 178, P51_TEX_FLAT, 0},
    {P51_KIND_PSIGN, P51_PART_PFIELD, 18.00f, -18.06f, 2.500f, 0.28f, 0.025f, 0.200f, 240, 244, 248, P51_TEX_FLAT, 1},
    // P-Schild Sportplatz (92,5,-26): Mast noerdlich hinter dem Schild, P-Feld Suedseite
    {P51_KIND_PSIGN, P51_PART_MAST, 92.50f, -25.91f, 1.425f, 0.055f, 0.055f, 1.425f, 92, 96, 100, P51_TEX_METAL, 0},
    {P51_KIND_PSIGN, P51_PART_SHIELD, 92.50f, -26.00f, 2.500f, 0.45f, 0.035f, 0.350f, 22, 74, 178, P51_TEX_FLAT, 0},
    {P51_KIND_PSIGN, P51_PART_PFIELD, 92.50f, -26.06f, 2.500f, 0.28f, 0.025f, 0.200f, 240, 244, 248, P51_TEX_FLAT, 1}
};

// Host-Rueckruf (siehe Kopf). ctx wird unveraendert durchgereicht.
typedef int (*P51AddBoxFn)(void *ctx, float cx, float cy, float cz,
                           float hx, float hy, float hz,
                           int r, int g, int b, int texId, int glow);

struct P51Host {
    P51AddBoxFn addBox;
    void *ctx;
};

// Laufzustand: gebaute Box-Indizes je Tabelleneintrag (-1 = keine
// Box abgelehnt) plus ehrliche Zaehler fuer Test und Diagnose.
struct P51State {
    int built;
    int boxIdx[P51_BOX_COUNT];
    int builtBoxes;
};

static inline int p51BoxCount(void) {
    return P51_BOX_COUNT;
}

// Standort und Masse einer Tabellenbox lesen (1 = ok, 0 = falsch).
static inline int p51BoxDef(int idx, const P51Def **out) {
    if (idx < 0 || idx >= P51_BOX_COUNT) return 0;
    if (out == NULL) return 0;
    *out = &kP51Props[idx];
    return 1;
}

// Zustand nullen (Box-Indizes zuruecksetzen).
static inline void p51Reset(P51State *st) {
    int i;
    if (st == NULL) return;
    st->built = 0;
    for (i = 0; i < P51_BOX_COUNT; i++) st->boxIdx[i] = -1;
    st->builtBoxes = 0;
}

// Alle 46 Boxen einmalig an den Host melden: genau ein addBox je
// Tabelleneintrag, keine Wandkollisionen, kein Tick.
// Rueckgabe ist die Zahl erfolgreich gebuchter Boxen (0 ohne
// Zustand oder Host). Der Host muss VOR dem Spieler-Block
// aufgerufen werden, damit die Boxen statisch im Grid landen.
static inline int p51Build(P51State *st, P51Host *host) {
    int i;
    int built = 0;
    if (st == NULL) return 0;
    p51Reset(st);
    if (host == NULL || host->addBox == NULL) return 0;
    for (i = 0; i < P51_BOX_COUNT; i++) {
        const P51Def *d = &kP51Props[i];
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

#endif // GTA_PS2_GFX_CHURCH_ARCH_P51_H
