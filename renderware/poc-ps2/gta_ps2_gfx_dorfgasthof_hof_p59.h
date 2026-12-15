// Dorfgasthof-Grillpavillon ZUM EICHENKRUG, ueberdachte
// Boule-/Kegelbahn-Laube, Dorf-Backhaus und Hofbereich
// mit Fass-Stehtischen und Hof-Laternen fuer die
// 1:1-Welt Bramsche-Hesepe (PS2 AAA Grafik-Pfeiler 59;
// 1600 m x 1600 m, Ursprung (0,0) = LAB-Hallenmitte,
// x Ost, y Nord). Spieler 1,75 m ist der Massstab aller
// Hoehen; alle Hoehen liegen ueber Grund (z = 0).
// Reines C++98 (ee-g++ 3.2.3), kein Heap, kein STL: nur
// eine feste Tabelle und ein Host-Rueckruf wie bei den
// Schwester-Modulen. Alle Lagen sind Literale; das Modul
// braucht zur Bauzeit keine Trigonometrie. Eine
// Wand-Kollision meldet dieses Modul nie (0 neue
// wallCols): alle Boxen sind reine Sicht-Props.
//
// Anlage als freier Hof auf einer Wiesenflaeche am
// Dorfrand im Suedwesten (Anlagenrechteck
// x -357,3..-331,1, y -609,9..-584,8). Die naechste
// Strassenmittellinie liegt ueber 100 m entfernt
// (Pflicht >= 4,5 m), das naechste Gebaeude ueber
// 150 m und die naechste Bestandsbox (Landmaschinen-
// Unterstand des Schwester-Moduls) ueber 140 m; alle
// Boxen sind dreidimensional disjunkt zu Strassen,
// Gebaeuden, Tueren und allen anderen Modulen.
//
//   Gruppe A (16 Boxen): Niedersaechsischer Dorfgasthof-
//     Grillpavillon ZUM EICHENKRUG bei (-340,-589),
//     Grundriss 11,0 m x 7,0 m. Terrasse suedlich vorm
//     Tresen (0..0,18 m), Klinker-Sockelwaende Sued,
//     Nord und West (0..0,95 m, Ostseite offen), Holz-
//     tresen innen mit Oberkante 0,95 m, vier Eichen-
//     staender (0..2,75 m) mit Suedbalken, gestuftes
//     Satteldach (Suedplatte bis 3,35 m, Nordplatte bis
//     3,65 m), warm leuchtendes Namensschild (glow = 1,
//     2,55..2,75 m), gemauerter Holzkohle-Grillkamin im
//     Nordosten (Korpus 0..2,75 m) mit Schornstein auf
//     der Nordplatte bis 4,40 m und warmer Grillglut im
//     Kaminmund (glow = 1, 0,35..0,75 m).
//   Gruppe B (12 Boxen): Ueberdachte Dorf-Boule-/
//     Kegelbahn-Laube, Bahnmitte (-340,-605), Bahn
//     laeuft 12,0 m Ost-West. Feinkies-Bahn (0..0,06 m)
//     mit Holz-Banden beidseits (0..0,24 m), je ein
//     kleiner Spielerschutz an den Bahnenden (je zwei
//     Pfosten 0..2,45 m und Dachplatte 2,45..2,65 m)
//     und eine Punktetafel noerdlich der Bahnmitte
//     (zwei Pfosten bis 1,20 m, Tafel 1,20..2,10 m).
//   Gruppe C (10 Boxen): Altes Dorf-Backhaus bei
//     (-355,-590), Grundriss 4,0 m x 3,4 m. Terrasse
//     suedlich (0..0,15 m), Klinkerwaende (0..2,45 m),
//     steiles Ziegeldach in zwei Stufen (Suedplatte bis
//     3,05 m, Nordplatte bis 3,35 m), kleiner
//     Schornstein auf der Nordplatte bis 3,95 m, warm
//     leuchtende Ofenklappe an der Ostwand (glow = 1,
//     0,85..1,35 m) und Brennholzstapel auf der
//     Terrasse daneben (0,15..0,85 m).
//   Gruppe D (8 Boxen): Vier Eichenfass-Stehtische
//     (0..1,06 m) im Hof und zwei schmiedeeiserne
//     Hof-Laternen am Nordrand (Pfosten 0..3,05 m,
//     warmer Leuchtkopf glow = 1, 3,05..3,30 m).
//
// BOXBUDGET (50-FPS-Garantie): genau 46 statische Boxen
// (P59_BOX_COUNT = 46: 16 + 12 + 10 + 8), beim Weltbau
// VOR dem Spieler-Block und VOR boxSpatialBootHook
// gebaut, damit alle Boxen im statischen Bereich
// (< playerCpuStart) im gta_far_render-Grid landen und
// bis 450 m sauber gecullt werden. Danach 0 Aufwand je
// Bild (kein Tick, keine Updates), 0 neue Texturen im
// VRAM (nur vorhandene TEX_-Slots Stein/Holz/Dach/
// Klinker/Metall bzw. flache Farben).
//
// Freiraum-Garantien (der _test prueft sie exakt nach):
// jede Boxenmitte und jede Boxenecke haelt mindestens
// 4,5 m Abstand zu allen 154 Strassen-Mittellinien aus
// hesepe_real_data.h, einschliesslich der Kanalachsen
// (Typ 6); kein Fussabdruck schneidet ein Gebaeude der
// echten Tabelle, der Dorf-Tabelle, die LAB-Halle oder
// eine literal registrierte Tuerposition, und alle
// Boxen sind dreidimensional disjunkt zu den
// Bestandsboxen der uebrigen Grafik-Module
// (Bauteilfugen, die sich nur beruehren, gelten als
// disjunkt).
//
// Host-Vertrag wie bei den Schwester-Modulen: addBox
// meldet eine achsparallele Box (Mitte cx,cy,cz,
// Halbmase hx,hy,hz, reine Farbe r,g,b, Textur texId
// wie TEX_* in main_ps2.cpp mit -1 = flach, 0 = Stein,
// 3 = Holz, 4 = Dach, 5 = Klinker bzw. 9 = Metall,
// glow 1 = Leuchtflaeche) und gibt den stabilen
// Box-Index zurueck oder -1. Empfohlener Adapter:
// appendCpuBox mit Einheitsachsen plus texTop/texSide/
// glow setzen.
#ifndef GTA_PS2_GFX_DORFGASTHOF_HOF_P59_H
#define GTA_PS2_GFX_DORFGASTHOF_HOF_P59_H

#include <stddef.h>

#define P59_BOX_COUNT 46
#define P59_GASTHOF_BOXES 16
#define P59_BOULE_BOXES 12
#define P59_BACKHAUS_BOXES 10
#define P59_HOF_BOXES 8

// Gruppen der Tabelle (nur Doku, Zaehlung und Vorschau).
#define P59_KIND_GASTHOF 0
#define P59_KIND_BOULE 1
#define P59_KIND_BACKHAUS 2
#define P59_KIND_HOF 3

// Teile je Gruppe (part-Feld der Tabelle).
#define P59_PART_GASTHOF_PLINTH_TERRACE 0 // Gasthof: Terrasse suedlich (0..0,18)
#define P59_PART_GASTHOF_SOCKEL_S 1       // Gasthof: Klinker-Sockel Sued (0..0,95)
#define P59_PART_GASTHOF_SOCKEL_N 2       // Gasthof: Klinker-Sockel Nord (0..0,95)
#define P59_PART_GASTHOF_SOCKEL_W 3       // Gasthof: Klinker-Sockel West (0..0,95)
#define P59_PART_GASTHOF_COUNTER 4        // Gasthof: Holztresen (Oberkante 0,95)
#define P59_PART_GASTHOF_POST 5           // Gasthof: Eichenstaender (0..2,75)
#define P59_PART_GASTHOF_BEAM_S 6         // Gasthof: Suedbalken (2,55..2,75)
#define P59_PART_GASTHOF_ROOF_S 7         // Gasthof: Satteldach Suedplatte (bis 3,35)
#define P59_PART_GASTHOF_ROOF_N 8         // Gasthof: Satteldach Nordplatte (bis 3,65)
#define P59_PART_GASTHOF_SIGN 9           // Gasthof: Leuchtschild (glow)
#define P59_PART_GASTHOF_GRILL_BODY 10    // Gasthof: Grillkamin-Korpus (0..2,75)
#define P59_PART_GASTHOF_CHIMNEY 11       // Gasthof: Schornstein (bis 4,40)
#define P59_PART_GASTHOF_EMBER 12         // Gasthof: Grillglut (glow)
#define P59_PART_BOULE_LANE 0             // Boule: Feinkies-Bahn (0..0,06)
#define P59_PART_BOULE_BAND_N 1           // Boule: Holz-Bande Nord (0..0,24)
#define P59_PART_BOULE_BAND_S 2           // Boule: Holz-Bande Sued (0..0,24)
#define P59_PART_BOULE_SHELTER_POST 3     // Boule: Spielerschutz-Pfosten (0..2,45)
#define P59_PART_BOULE_SHELTER_ROOF 4     // Boule: Spielerschutz-Dach (bis 2,65)
#define P59_PART_BOULE_SCORE_POST 5       // Boule: Punktetafel-Pfosten (bis 1,20)
#define P59_PART_BOULE_SCORE_PANEL 6      // Boule: Punktetafel (1,20..2,10)
#define P59_PART_BACKHAUS_PLINTH_TERRACE 0 // Backhaus: Terrasse suedlich (0..0,15)
#define P59_PART_BACKHAUS_WALL_N 1        // Backhaus: Wand Nord (0..2,45)
#define P59_PART_BACKHAUS_WALL_S 2        // Backhaus: Wand Sued (0..2,45)
#define P59_PART_BACKHAUS_WALL_W 3        // Backhaus: Wand West (0..2,45)
#define P59_PART_BACKHAUS_WALL_E 4        // Backhaus: Wand Ost (0..2,45)
#define P59_PART_BACKHAUS_OVEN_DOOR 5     // Backhaus: Ofenklappe (glow)
#define P59_PART_BACKHAUS_ROOF_S 6        // Backhaus: Ziegeldach Suedplatte (bis 3,05)
#define P59_PART_BACKHAUS_ROOF_N 7        // Backhaus: Ziegeldach Nordplatte (bis 3,35)
#define P59_PART_BACKHAUS_CHIMNEY 8       // Backhaus: Schornstein (bis 3,95)
#define P59_PART_BACKHAUS_WOODPILE 9      // Backhaus: Brennholzstapel (0,15..0,85)
#define P59_PART_HOF_TABLE 0              // Hof: Eichenfass-Stehtisch (0..1,06)
#define P59_PART_HOF_LANTERN_POST 1       // Hof: Laternenpfosten (0..3,05)
#define P59_PART_HOF_LANTERN_HEAD 2       // Hof: Laternen-Leuchtkopf (glow)

// Texturen wie TEX_* in main_ps2.cpp (Bestand, keine neuen).
#define P59_TEX_FLAT (-1)
#define P59_TEX_STONE 0
#define P59_TEX_WOOD 3
#define P59_TEX_ROOF 4
#define P59_TEX_BRICK 5
#define P59_TEX_METAL 9

struct P59Def {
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

// Die 46 Hof-Boxen in Baufolge (Meter, Ursprung Hallenmitte).
// Jede Gruppe haelt ihre Bauart-Reihenfolge ein; der _test
// vergleicht diese Tabelle zeilengenau mit dem Kompilat.
static const P59Def kP59Props[P59_BOX_COUNT] = {
    // Gruppe A: Gasthof-Grillpavillon ZUM EICHENKRUG (Mitte -340,-589),
    {P59_KIND_GASTHOF, P59_PART_GASTHOF_PLINTH_TERRACE, -340.00f, -594.00f, 0.090f, 5.500f, 1.500f, 0.090f, 152, 150, 144, P59_TEX_STONE, 0}, // Terrasse suedlich vorm Tresen (0..0,18)
    {P59_KIND_GASTHOF, P59_PART_GASTHOF_SOCKEL_S, -340.00f, -592.30f, 0.475f, 5.000f, 0.200f, 0.475f, 168, 84, 62, P59_TEX_BRICK, 0}, // Klinker-Sockelwand Sued (0..0,95)
    {P59_KIND_GASTHOF, P59_PART_GASTHOF_SOCKEL_N, -340.00f, -585.70f, 0.475f, 5.000f, 0.200f, 0.475f, 168, 84, 62, P59_TEX_BRICK, 0}, // Klinker-Sockelwand Nord (0..0,95)
    {P59_KIND_GASTHOF, P59_PART_GASTHOF_SOCKEL_W, -345.30f, -589.00f, 0.475f, 0.200f, 3.100f, 0.475f, 168, 84, 62, P59_TEX_BRICK, 0}, // Klinker-Sockelwand West (0..0,95)
    {P59_KIND_GASTHOF, P59_PART_GASTHOF_COUNTER, -340.00f, -591.65f, 0.475f, 4.600f, 0.450f, 0.475f, 128, 92, 54, P59_TEX_WOOD, 0}, // Holztresen innen (Oberkante 0,95)
    {P59_KIND_GASTHOF, P59_PART_GASTHOF_POST, -344.90f, -591.90f, 1.375f, 0.140f, 0.140f, 1.375f, 110, 80, 50, P59_TEX_WOOD, 0}, // Eichenstander Suedwest (0..2,75)
    {P59_KIND_GASTHOF, P59_PART_GASTHOF_POST, -335.10f, -591.90f, 1.375f, 0.140f, 0.140f, 1.375f, 110, 80, 50, P59_TEX_WOOD, 0}, // Eichenstander Suedost (0..2,75)
    {P59_KIND_GASTHOF, P59_PART_GASTHOF_POST, -344.90f, -586.10f, 1.375f, 0.140f, 0.140f, 1.375f, 110, 80, 50, P59_TEX_WOOD, 0}, // Eichenstander Nordwest (0..2,75)
    {P59_KIND_GASTHOF, P59_PART_GASTHOF_POST, -335.10f, -586.10f, 1.375f, 0.140f, 0.140f, 1.375f, 110, 80, 50, P59_TEX_WOOD, 0}, // Eichenstander Nordost (0..2,75)
    {P59_KIND_GASTHOF, P59_PART_GASTHOF_BEAM_S, -340.00f, -591.90f, 2.650f, 4.760f, 0.140f, 0.100f, 110, 80, 50, P59_TEX_WOOD, 0}, // Suedbalken zwischen Staendern (2,55..2,75)
    {P59_KIND_GASTHOF, P59_PART_GASTHOF_ROOF_S, -340.00f, -590.75f, 3.050f, 5.700f, 1.750f, 0.300f, 96, 62, 52, P59_TEX_ROOF, 0}, // Satteldach Suedplatte (2,75..3,35)
    {P59_KIND_GASTHOF, P59_PART_GASTHOF_ROOF_N, -340.00f, -587.25f, 3.200f, 5.700f, 1.750f, 0.450f, 96, 62, 52, P59_TEX_ROOF, 0}, // Satteldach Nordplatte (2,75..3,65)
    {P59_KIND_GASTHOF, P59_PART_GASTHOF_SIGN, -340.00f, -592.08f, 2.650f, 1.800f, 0.030f, 0.100f, 255, 214, 150, P59_TEX_FLAT, 1}, // Leuchtschild ZUM EICHENKRUG (glow, 2,55..2,75)
    {P59_KIND_GASTHOF, P59_PART_GASTHOF_GRILL_BODY, -336.05f, -587.40f, 1.375f, 0.850f, 0.850f, 1.375f, 150, 76, 58, P59_TEX_BRICK, 0}, // Gemauerter Grillkamin-Korpus (0..2,75)
    {P59_KIND_GASTHOF, P59_PART_GASTHOF_CHIMNEY, -336.05f, -587.40f, 4.025f, 0.450f, 0.450f, 0.375f, 140, 72, 56, P59_TEX_BRICK, 0}, // Schornstein auf Nordplatte (3,65..4,40)
    {P59_KIND_GASTHOF, P59_PART_GASTHOF_EMBER, -336.05f, -588.28f, 0.550f, 0.550f, 0.030f, 0.200f, 255, 140, 40, P59_TEX_FLAT, 1}, // Warme Grillglut im Kaminmund (glow, 0,35..0,75)
    // Gruppe B: Boule-/Kegelbahn-Laube (Bahnmitte -340,-605),
    {P59_KIND_BOULE, P59_PART_BOULE_LANE, -340.00f, -605.00f, 0.030f, 6.000f, 1.100f, 0.030f, 196, 182, 150, P59_TEX_STONE, 0}, // Feinkies-Bahn 12 m (0..0,06)
    {P59_KIND_BOULE, P59_PART_BOULE_BAND_N, -340.00f, -603.81f, 0.120f, 6.000f, 0.090f, 0.120f, 146, 108, 66, P59_TEX_WOOD, 0}, // Holz-Bande Nord (0..0,24)
    {P59_KIND_BOULE, P59_PART_BOULE_BAND_S, -340.00f, -606.19f, 0.120f, 6.000f, 0.090f, 0.120f, 146, 108, 66, P59_TEX_WOOD, 0}, // Holz-Bande Sued (0..0,24)
    {P59_KIND_BOULE, P59_PART_BOULE_SHELTER_POST, -347.40f, -603.60f, 1.225f, 0.070f, 0.070f, 1.225f, 110, 80, 50, P59_TEX_WOOD, 0}, // Spielerschutz-Pfosten West-Nord (0..2,45)
    {P59_KIND_BOULE, P59_PART_BOULE_SHELTER_POST, -347.40f, -606.40f, 1.225f, 0.070f, 0.070f, 1.225f, 110, 80, 50, P59_TEX_WOOD, 0}, // Spielerschutz-Pfosten West-Sued (0..2,45)
    {P59_KIND_BOULE, P59_PART_BOULE_SHELTER_POST, -332.60f, -603.60f, 1.225f, 0.070f, 0.070f, 1.225f, 110, 80, 50, P59_TEX_WOOD, 0}, // Spielerschutz-Pfosten Ost-Nord (0..2,45)
    {P59_KIND_BOULE, P59_PART_BOULE_SHELTER_POST, -332.60f, -606.40f, 1.225f, 0.070f, 0.070f, 1.225f, 110, 80, 50, P59_TEX_WOOD, 0}, // Spielerschutz-Pfosten Ost-Sued (0..2,45)
    {P59_KIND_BOULE, P59_PART_BOULE_SHELTER_ROOF, -347.40f, -605.00f, 2.550f, 1.350f, 1.550f, 0.100f, 110, 74, 52, P59_TEX_ROOF, 0}, // Spielerschutz-Dach West (2,45..2,65)
    {P59_KIND_BOULE, P59_PART_BOULE_SHELTER_ROOF, -332.60f, -605.00f, 2.550f, 1.350f, 1.550f, 0.100f, 110, 74, 52, P59_TEX_ROOF, 0}, // Spielerschutz-Dach Ost (2,45..2,65)
    {P59_KIND_BOULE, P59_PART_BOULE_SCORE_POST, -341.10f, -602.90f, 0.600f, 0.060f, 0.060f, 0.600f, 110, 80, 50, P59_TEX_WOOD, 0}, // Punktetafel-Pfosten West (0..1,20)
    {P59_KIND_BOULE, P59_PART_BOULE_SCORE_POST, -338.90f, -602.90f, 0.600f, 0.060f, 0.060f, 0.600f, 110, 80, 50, P59_TEX_WOOD, 0}, // Punktetafel-Pfosten Ost (0..1,20)
    {P59_KIND_BOULE, P59_PART_BOULE_SCORE_PANEL, -340.00f, -602.90f, 1.650f, 1.300f, 0.050f, 0.450f, 84, 64, 44, P59_TEX_WOOD, 0}, // Punktetafel (1,20..2,10)
    // Gruppe C: Dorf-Backhaus (Mitte -355,-590), Ofenklappe Ost,
    {P59_KIND_BACKHAUS, P59_PART_BACKHAUS_PLINTH_TERRACE, -355.00f, -592.70f, 0.075f, 2.200f, 1.000f, 0.075f, 152, 150, 144, P59_TEX_STONE, 0}, // Terrasse suedlich vorm Backhaus (0..0,15)
    {P59_KIND_BACKHAUS, P59_PART_BACKHAUS_WALL_N, -355.00f, -588.36f, 1.225f, 2.000f, 0.060f, 1.225f, 196, 120, 88, P59_TEX_BRICK, 0}, // Backhaus-Wand Nord (0..2,45)
    {P59_KIND_BACKHAUS, P59_PART_BACKHAUS_WALL_S, -355.00f, -591.64f, 1.225f, 2.000f, 0.060f, 1.225f, 196, 120, 88, P59_TEX_BRICK, 0}, // Backhaus-Wand Sued (0..2,45)
    {P59_KIND_BACKHAUS, P59_PART_BACKHAUS_WALL_W, -356.94f, -590.00f, 1.225f, 0.060f, 1.580f, 1.225f, 196, 120, 88, P59_TEX_BRICK, 0}, // Backhaus-Wand West (0..2,45)
    {P59_KIND_BACKHAUS, P59_PART_BACKHAUS_WALL_E, -353.06f, -590.00f, 1.225f, 0.060f, 1.580f, 1.225f, 196, 120, 88, P59_TEX_BRICK, 0}, // Backhaus-Wand Ost (0..2,45)
    {P59_KIND_BACKHAUS, P59_PART_BACKHAUS_OVEN_DOOR, -352.97f, -590.00f, 1.100f, 0.030f, 0.450f, 0.250f, 255, 150, 50, P59_TEX_FLAT, 1}, // Warm leuchtende Ofenklappe Ost (glow, 0,85..1,35)
    {P59_KIND_BACKHAUS, P59_PART_BACKHAUS_ROOF_S, -355.00f, -590.85f, 2.750f, 2.250f, 0.850f, 0.300f, 140, 66, 50, P59_TEX_ROOF, 0}, // Steiles Ziegeldach Suedplatte (2,45..3,05)
    {P59_KIND_BACKHAUS, P59_PART_BACKHAUS_ROOF_N, -355.00f, -589.15f, 2.900f, 2.250f, 0.850f, 0.450f, 140, 66, 50, P59_TEX_ROOF, 0}, // Steiles Ziegeldach Nordplatte (2,45..3,35)
    {P59_KIND_BACKHAUS, P59_PART_BACKHAUS_CHIMNEY, -356.20f, -588.85f, 3.650f, 0.300f, 0.300f, 0.300f, 150, 76, 58, P59_TEX_BRICK, 0}, // Kleiner Schornstein (3,35..3,95)
    {P59_KIND_BACKHAUS, P59_PART_BACKHAUS_WOODPILE, -351.95f, -591.45f, 0.500f, 0.850f, 0.350f, 0.350f, 150, 110, 64, P59_TEX_WOOD, 0}, // Brennholzstapel auf Terrasse (0,15..0,85)
    // Gruppe D: Fass-Stehtische und Hof-Laternen (Mitte -340,-600),
    {P59_KIND_HOF, P59_PART_HOF_TABLE, -347.50f, -597.00f, 0.530f, 0.340f, 0.340f, 0.530f, 140, 102, 60, P59_TEX_WOOD, 0}, // Eichenfass-Stehtisch (0..1,06)
    {P59_KIND_HOF, P59_PART_HOF_TABLE, -332.50f, -597.00f, 0.530f, 0.340f, 0.340f, 0.530f, 140, 102, 60, P59_TEX_WOOD, 0}, // Eichenfass-Stehtisch (0..1,06)
    {P59_KIND_HOF, P59_PART_HOF_TABLE, -344.50f, -609.50f, 0.530f, 0.340f, 0.340f, 0.530f, 140, 102, 60, P59_TEX_WOOD, 0}, // Eichenfass-Stehtisch (0..1,06)
    {P59_KIND_HOF, P59_PART_HOF_TABLE, -335.50f, -609.50f, 0.530f, 0.340f, 0.340f, 0.530f, 140, 102, 60, P59_TEX_WOOD, 0}, // Eichenfass-Stehtisch (0..1,06)
    {P59_KIND_HOF, P59_PART_HOF_LANTERN_POST, -348.50f, -585.00f, 1.525f, 0.060f, 0.060f, 1.525f, 44, 46, 50, P59_TEX_METAL, 0}, // Hof-Laterne West Pfosten (0..3,05)
    {P59_KIND_HOF, P59_PART_HOF_LANTERN_HEAD, -348.50f, -585.00f, 3.175f, 0.160f, 0.160f, 0.125f, 255, 214, 150, P59_TEX_FLAT, 1}, // Hof-Laterne West Leuchtkopf (glow, 3,05..3,30)
    {P59_KIND_HOF, P59_PART_HOF_LANTERN_POST, -331.50f, -585.00f, 1.525f, 0.060f, 0.060f, 1.525f, 44, 46, 50, P59_TEX_METAL, 0}, // Hof-Laterne Ost Pfosten (0..3,05)
    {P59_KIND_HOF, P59_PART_HOF_LANTERN_HEAD, -331.50f, -585.00f, 3.175f, 0.160f, 0.160f, 0.125f, 255, 214, 150, P59_TEX_FLAT, 1}, // Hof-Laterne Ost Leuchtkopf (glow, 3,05..3,30)
};

// Host-Rueckruf (siehe Kopf). ctx wird unveraendert durchgereicht.
typedef int (*P59AddBoxFn)(void *ctx, float cx, float cy, float cz,
                           float hx, float hy, float hz,
                           int r, int g, int b, int texId, int glow);

struct P59Host {
    P59AddBoxFn addBox;
    void *ctx;
};

// Laufzustand: gebaute Box-Indizes je Tabelleneintrag (-1 =
// keine Box abgelehnt) plus ehrliche Zaehler fuer Test und
// Diagnose.
struct P59State {
    int built;
    int boxIdx[P59_BOX_COUNT];
    int builtBoxes;
    int gasthofCount;
    int bouleCount;
    int backhausCount;
    int hofCount;
};

static inline int p59BoxCount(void) {
    return P59_BOX_COUNT;
}

// Standort und Masse einer Tabellenbox lesen (1 = ok, 0 = falsch).
static inline int p59BoxDef(int idx, const P59Def **out) {
    if (idx < 0 || idx >= P59_BOX_COUNT) return 0;
    if (out == NULL) return 0;
    *out = &kP59Props[idx];
    return 1;
}

// Zustand nullen (Box-Indizes zuruecksetzen).
static inline void p59Reset(P59State *st) {
    int i;
    if (st == NULL) return;
    st->built = 0;
    for (i = 0; i < P59_BOX_COUNT; i++) st->boxIdx[i] = -1;
    st->builtBoxes = 0;
    st->gasthofCount = 0;
    st->bouleCount = 0;
    st->backhausCount = 0;
    st->hofCount = 0;
}

// Alle 46 Hof-Boxen einmalig an den Host melden: genau ein
// addBox je Tabelleneintrag, keine Wandkollisionen, kein
// Tick. Rueckgabe ist die Zahl erfolgreich gebuchter Boxen
// (0 ohne Zustand oder Host). Der Host muss VOR dem
// Spieler-Block aufgerufen werden, damit die Boxen
// statisch im Grid landen.
static inline int p59Build(P59State *st, P59Host *host) {
    int i;
    int built = 0;
    if (st == NULL) return 0;
    p59Reset(st);
    if (host == NULL || host->addBox == NULL) return 0;
    for (i = 0; i < P59_BOX_COUNT; i++) {
        const P59Def *d = &kP59Props[i];
        int idx = host->addBox(host->ctx, d->x, d->y, d->cz,
                               d->hx, d->hy, d->hz,
                               d->r, d->g, d->b, d->texId, d->glow);
        st->boxIdx[i] = idx;
        if (idx >= 0) {
            built++;
            if (d->kind == P59_KIND_GASTHOF) st->gasthofCount++;
            else if (d->kind == P59_KIND_BOULE) st->bouleCount++;
            else if (d->kind == P59_KIND_BACKHAUS) st->backhausCount++;
            else if (d->kind == P59_KIND_HOF) st->hofCount++;
        }
    }
    st->builtBoxes = built;
    st->built = 1;
    return built;
}

#endif // GTA_PS2_GFX_DORFGASTHOF_HOF_P59_H
