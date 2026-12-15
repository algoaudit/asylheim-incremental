// Heseper Windschopfwerk (Pumpmuhle), Dorf-Uhr-Obelisk
// "60 JAHRE GEMEINDE HESEPE", Klinker-Buswendeschleifen-
// Unterstand "BRAMSCHE-HESEPE ZENTRUM" und vier historische
// Eichenallee-Kandelaber fuer Bramsche-Hesepe (PS2 AAA
// Grafik-Pfeiler 60, 60-Pfeiler-Meilenstein, 1:1-Massstab;
// 1600 m x 1600 m, Ursprung (0,0) = LAB-Hallenmitte, x Ost,
// y Nord; Spieler 1,75 m): ein historisches Windschopfwerk
// zur Wiesen-Entwaesserung auf freier Wiese im Suedwesten,
// ein Dorf-Uhr-Obelisk auf dem Dorfplatz westlich der
// Kirche, ein Klinker-Unterstand an der Buswendeschleife
// an der Dorfstrasse und vier dunkelgrune Gusseisen-
// Laternen entlang des Dorfeingangswegs.
//
//   Gruppe A (16 Boxen): Windschopfwerk bei (-360,-480)
//     auf freier Wiese, weit abseits jeder Strasse, jedes
//     Gebaeudes und jedes Bestands-Props. Feldstein-Sockel
//     (0..1,20 m, TEX_STONE), vierkantiger Holz-Gitterturm
//     (1,20..5,10 m) aus vier Eckpfosten, Mittelpfosten
//     (Pumpenstange) und einem Sued-Riegel bei 3,10 m,
//     hoelzerner Maschinenkopf (5,10..5,55 m), verzinktes
//     Windrad mit vier Fluegelblaettern in Kreuzform vor
//     der Suedseite (Nabenhoehe 4,55 m, Blattspitzen bis
//     z = 6,30 m) und Windfahne mit roter Fahne bis
//     z = 6,40 m. Oestlich des Sockels liegt der hoelzerne
//     Wasser-Auslaufgraben als blaue Wasserflaeche in
//     einer Holzrinne (Laenge 9,00 m, Nord-Sued).
//   Gruppe B (10 Boxen): Dorf-Uhr-Obelisk bei (950,-120)
//     auf dem Dorfplatz westlich der Kirche, mehr als
//     60 m von jeder Strassenmittellinie und mehr als
//     40 m von jedem Gebaeude entfernt. Abgestufter
//     Granit-Sockel (0..1,10 m, zwei Stufen, TEX_STONE),
//     schlanker Sandstein-Obelisk (1,10..4,35 m) aus
//     drei gestuften Schaftstuecken, vier warm
//     beleuchtete Zifferblaetter (glow = 1, z 3,20..
//     3,75 m, je eines nach Nord, Sued, Ost und West)
//     und goldene Kugelspitze (TEX_METAL) bis z = 4,60 m.
//     Der Obelisk ist 2,6-mal so hoch wie der Spieler.
//   Gruppe C (12 Boxen): Klinker-Unterstand bei
//     (792,154) in einer Gebaeudeluecke suedlich der
//     Dorfstrasse an der Buswendeschleife, Fahrbahn-
//     mittellinie mehr als 10 m entfernt (Fussabdruck-
//     Kante), mehr als 5 m zu jedem Gebaeude. Klinker-
//     Rueckwand an der Suedseite (0..2,55 m, TEX_BRICK),
//     zwei Klinker-Seitenwaende (0..2,85 m) mit je einem
//     Sichtfenster an der Aussenseite, zwei auskragende
//     Holzbalken unter einem gestuften, auskragenden
//     Holzdach (2,85..3,20 m, die vordere Traufe haengt
//     3,00 m ueber der Rueckwand aus; die Oeffnung zeigt
//     zur Strasse nach Norden), eine Holzbank (Sitz-
//     oberkante 0,48 m, Lehne bis 1,02 m) an der
//     Rueckwand und eine warm beleuchtete Fahrplan-
//     Vitrine (glow = 1, z 1,10..2,05 m) in der
//     Rueckwand. Die lichte Hoehe unter dem Dach
//     (2,85 m) bleibt ueber dem 1,75-m-Spieler.
//   Gruppe D (8 Boxen = 4 Laternen x 2): historische
//     dunkelgrune Gusseisen-Kandelaber (Mast TEX_METAL,
//     0..3,35 m) mit warm-gelbem Laternenkopf (glow = 1,
//     z 3,35..3,65 m) entlang der Suedseite des
//     Dorfeingangswegs (Dorfstrasse bei x 480, 600, 730
//     und 835): jede Laterne haelt mehr als 6 m Abstand
//     zur Fahrbahnmittellinie und steht frei von jedem
//     Gebaeude und jedem Bestands-Prop.
//
// Alle Winkel und Lagen sind Literale; das Modul braucht
// zur Bauzeit keine Trigonometrie und enthaelt nirgends
// eine Laufzeit-Winkelfunktion. Reines C++98 (ee-g++ 3.2.3),
// kein Heap, kein STL: nur eine feste Tabelle und ein
// Host-Rueckruf wie bei gta_ps2_gfx_gantry_pond_p35.h. Eine
// Wand-Kollision meldet dieses Modul nie (0 Kollisionen):
// alle Boxen sind reine Sicht-Props.
//
// BOXBUDGET (50-FPS-Garantie): genau 46 statische Boxen
// (Deckel 46), beim Weltaufbau VOR dem Spieler-Block und
// vor dem Raumgitter-Boot gebaut, damit sie im
// gta_far_render-Spatial-Grid landen und bis 450 m sauber
// gecullt werden. Danach 0 Aufwand je Bild (kein Tick).
//
// Freiraum-Garantien (der _test prueft sie exakt nach):
// jeder Fussabdruck haelt mindestens 4,50 m Abstand zu
// allen 154 Strassen-Mittellinien aus hesepe_real_data.h
// (Kante bis Mittellinie), schneidet kein Gebaeude der
// 219er-Tabelle, keine Tuer, die LAB-Halle oder eine
// Bestands-Box der uebrigen Grafik-Module (3D-disjunkt
// geprueft). Auch die 46 Boxen unter sich beruehren sich
// nur flaechenbuendig, ohne innere Ueberlappung.
//
// Host-Vertrag wie bei gta_ps2_gfx_gantry_pond_p35.h:
// addBox meldet eine achsparallele Box (Mitte cx,cy,cz,
// Halbmase hx,hy,hz, reine Farbe r,g,b, Textur texId mit
// -1 = flach, 0 = TEX_STONE, 3 = TEX_WOOD, 5 = TEX_BRICK
// bzw. 9 = TEX_METAL wie in main_ps2.cpp, glow 1 =
// Leuchtflaeche) und gibt den stabilen Box-Index zurueck
// oder -1. Empfohlener Adapter: appendCpuBox mit
// Einheitsachsen plus texTop/texSide/glow setzen.
#ifndef GTA_PS2_GFX_MILESTONE_P60_H
#define GTA_PS2_GFX_MILESTONE_P60_H

#include <stddef.h>

#define GP60_BOX_COUNT 46
#define GP60_MILL_BOXES 16
#define GP60_OBELISK_BOXES 10
#define GP60_SHELTER_BOXES 12
#define GP60_LAMP_BOXES 2

// Gruppen der Tabelle (nur Doku, Zaehlung und Vorschau).
#define GP60_KIND_MILL 0
#define GP60_KIND_OBELISK 1
#define GP60_KIND_SHELTER 2
#define GP60_KIND_LAMP 3

// Teile je Gruppe (part-Feld der Tabelle).
#define GP60_PART_MILL_BASE 0     // Muehle: Feldstein-Sockel (0..1,20 m)
#define GP60_PART_MILL_POST 1     // Muehle: Gitterturm-Eckpfosten (1,20..5,10 m)
#define GP60_PART_MILL_MAST 2     // Muehle: Mittelpfosten / Pumpenstange
#define GP60_PART_MILL_RING 3     // Muehle: Sued-Riegel des Gitterturms (3,10 m)
#define GP60_PART_MILL_HOUSE 4    // Muehle: Maschinenkopf (5,10..5,55 m)
#define GP60_PART_MILL_VANE_POLE 5 // Muehle: Windfahnen-Mast (bis 6,40 m)
#define GP60_PART_MILL_VANE_FLAG 6 // Muehle: rote Windfahne
#define GP60_PART_MILL_HUB 7      // Muehle: Windrad-Nabe mit Welle (4,55 m)
#define GP60_PART_MILL_BLADE 8    // Muehle: Fluegelblatt (4, Kreuzform)
#define GP60_PART_MILL_DITCH 9    // Muehle: Wasser-Auslaufgraben (Holzrinne)
#define GP60_PART_OB_STEP_LO 0    // Obelisk: Granit-Sockel unten (0..0,55 m)
#define GP60_PART_OB_STEP_HI 1    // Obelisk: Granit-Sockel oben (0,55..1,10 m)
#define GP60_PART_OB_SHAFT_LO 2   // Obelisk: Schaft unten (1,10..3,20 m)
#define GP60_PART_OB_DIAL_CORE 3  // Obelisk: Zifferblatt-Kern (3,20..3,75 m)
#define GP60_PART_OB_SHAFT_TOP 4  // Obelisk: Schaft oben (3,75..4,35 m)
#define GP60_PART_OB_BALL 5       // Obelisk: goldene Kugelspitze (bis 4,60 m)
#define GP60_PART_OB_DIAL 6       // Obelisk: Zifferblatt (4, warm, glow)
#define GP60_PART_SH_BACK 0       // Unterstand: Klinker-Rueckwand (0..2,55 m)
#define GP60_PART_SH_SIDE 1       // Unterstand: Seitenwand (0..2,85 m)
#define GP60_PART_SH_WINDOW 2     // Unterstand: Sichtfenster in der Seitenwand
#define GP60_PART_SH_ROOF_LO 3    // Unterstand: Holzdach Traufe (2,85..3,02 m)
#define GP60_PART_SH_ROOF_HI 4    // Unterstand: Holzdach Stufe (3,02..3,20 m)
#define GP60_PART_SH_BEAM 5       // Unterstand: auskragender Dachbalken
#define GP60_PART_SH_BENCH_SEAT 6 // Unterstand: Banksitz (Oberkante 0,48 m)
#define GP60_PART_SH_BENCH_BACK 7 // Unterstand: Banklehne (bis 1,02 m)
#define GP60_PART_SH_VITRINE 8    // Unterstand: Fahrplan-Vitrine (glow)
#define GP60_PART_LAMP_POST 0     // Kandelaber: Gusseisen-Mast (0..3,35 m)
#define GP60_PART_LAMP_HEAD 1     // Kandelaber: Laternenkopf (glow, bis 3,65 m)

// Texturen wie in main_ps2.cpp (-1 = reine Farbe).
#define GP60_TEX_FLAT (-1)
#define GP60_TEX_STONE 0
#define GP60_TEX_WOOD 3
#define GP60_TEX_BRICK 5
#define GP60_TEX_METAL 9

struct Gp60Def {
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
static const Gp60Def kGp60Props[GP60_BOX_COUNT] = {
    // Windschopfwerk (-360,-480): Feldstein-Sockel (0..1,20 m)
    {GP60_KIND_MILL, GP60_PART_MILL_BASE, -360.00f, -480.00f, 0.600f, 1.80f, 1.80f, 0.600f, 138, 130, 114, GP60_TEX_STONE, 0},
    // Gitterturm: 4 Eckpfosten (1,20..5,10 m)
    {GP60_KIND_MILL, GP60_PART_MILL_POST, -361.30f, -481.30f, 3.150f, 0.12f, 0.12f, 1.950f, 110, 80, 50, GP60_TEX_WOOD, 0},
    {GP60_KIND_MILL, GP60_PART_MILL_POST, -358.70f, -481.30f, 3.150f, 0.12f, 0.12f, 1.950f, 110, 80, 50, GP60_TEX_WOOD, 0},
    {GP60_KIND_MILL, GP60_PART_MILL_POST, -361.30f, -478.70f, 3.150f, 0.12f, 0.12f, 1.950f, 110, 80, 50, GP60_TEX_WOOD, 0},
    {GP60_KIND_MILL, GP60_PART_MILL_POST, -358.70f, -478.70f, 3.150f, 0.12f, 0.12f, 1.950f, 110, 80, 50, GP60_TEX_WOOD, 0},
    // Mittelpfosten (Pumpenstange), Sued-Riegel bei 3,10 m
    {GP60_KIND_MILL, GP60_PART_MILL_MAST, -360.00f, -480.00f, 3.150f, 0.14f, 0.14f, 1.950f, 110, 80, 50, GP60_TEX_WOOD, 0},
    {GP60_KIND_MILL, GP60_PART_MILL_RING, -360.00f, -481.30f, 3.100f, 1.18f, 0.09f, 0.100f, 110, 80, 50, GP60_TEX_WOOD, 0},
    // Maschinenkopf (5,10..5,55 m), Windfahnen-Mast und Fahne (bis 6,40 m)
    {GP60_KIND_MILL, GP60_PART_MILL_HOUSE, -360.00f, -480.00f, 5.325f, 1.05f, 1.05f, 0.225f, 96, 68, 44, GP60_TEX_WOOD, 0},
    {GP60_KIND_MILL, GP60_PART_MILL_VANE_POLE, -360.00f, -480.00f, 5.975f, 0.05f, 0.05f, 0.425f, 120, 124, 128, GP60_TEX_METAL, 0},
    {GP60_KIND_MILL, GP60_PART_MILL_VANE_FLAG, -359.40f, -480.00f, 6.230f, 0.55f, 0.03f, 0.150f, 178, 44, 40, GP60_TEX_METAL, 0},
    // Windrad: Nabe mit Welle zum Mittelpfosten (4,55 m), 4 Blaetter
    {GP60_KIND_MILL, GP60_PART_MILL_HUB, -360.00f, -480.92f, 4.550f, 0.22f, 0.78f, 0.220f, 96, 100, 106, GP60_TEX_METAL, 0},
    {GP60_KIND_MILL, GP60_PART_MILL_BLADE, -360.00f, -481.72f, 5.550f, 0.18f, 0.05f, 0.750f, 168, 172, 176, GP60_TEX_METAL, 0},
    {GP60_KIND_MILL, GP60_PART_MILL_BLADE, -360.00f, -481.72f, 3.550f, 0.18f, 0.05f, 0.750f, 168, 172, 176, GP60_TEX_METAL, 0},
    {GP60_KIND_MILL, GP60_PART_MILL_BLADE, -359.00f, -481.72f, 4.550f, 0.75f, 0.05f, 0.180f, 156, 160, 164, GP60_TEX_METAL, 0},
    {GP60_KIND_MILL, GP60_PART_MILL_BLADE, -361.00f, -481.72f, 4.550f, 0.75f, 0.05f, 0.180f, 156, 160, 164, GP60_TEX_METAL, 0},
    // Wasser-Auslaufgraben oestlich des Sockels (Holzrinne, 9,00 m)
    {GP60_KIND_MILL, GP60_PART_MILL_DITCH, -353.50f, -480.00f, 0.050f, 0.55f, 4.50f, 0.050f, 52, 104, 128, GP60_TEX_WOOD, 0},
    // Dorf-Uhr-Obelisk (950,-120): Granitstufen, Sandstein-Schaft,
    // Zifferblatt-Kern, Schaftkopf, goldene Kugelspitze (bis 4,60 m)
    {GP60_KIND_OBELISK, GP60_PART_OB_STEP_LO, 950.00f, -120.00f, 0.275f, 1.60f, 1.60f, 0.275f, 92, 92, 96, GP60_TEX_STONE, 0},
    {GP60_KIND_OBELISK, GP60_PART_OB_STEP_HI, 950.00f, -120.00f, 0.825f, 1.10f, 1.10f, 0.275f, 116, 114, 110, GP60_TEX_STONE, 0},
    {GP60_KIND_OBELISK, GP60_PART_OB_SHAFT_LO, 950.00f, -120.00f, 2.150f, 0.60f, 0.60f, 1.050f, 196, 168, 124, GP60_TEX_STONE, 0},
    {GP60_KIND_OBELISK, GP60_PART_OB_DIAL_CORE, 950.00f, -120.00f, 3.475f, 0.58f, 0.58f, 0.275f, 188, 158, 116, GP60_TEX_STONE, 0},
    {GP60_KIND_OBELISK, GP60_PART_OB_SHAFT_TOP, 950.00f, -120.00f, 4.050f, 0.46f, 0.46f, 0.300f, 196, 168, 124, GP60_TEX_STONE, 0},
    {GP60_KIND_OBELISK, GP60_PART_OB_BALL, 950.00f, -120.00f, 4.475f, 0.17f, 0.17f, 0.125f, 232, 180, 60, GP60_TEX_METAL, 0},
    // Vier Zifferblaetter (glow, z 3,20..3,75 m): Sued, Nord, Ost, West
    {GP60_KIND_OBELISK, GP60_PART_OB_DIAL, 950.00f, -120.62f, 3.475f, 0.46f, 0.04f, 0.275f, 255, 205, 120, GP60_TEX_FLAT, 1},
    {GP60_KIND_OBELISK, GP60_PART_OB_DIAL, 950.00f, -119.38f, 3.475f, 0.46f, 0.04f, 0.275f, 255, 205, 120, GP60_TEX_FLAT, 1},
    {GP60_KIND_OBELISK, GP60_PART_OB_DIAL, 950.62f, -120.00f, 3.475f, 0.04f, 0.46f, 0.275f, 255, 205, 120, GP60_TEX_FLAT, 1},
    {GP60_KIND_OBELISK, GP60_PART_OB_DIAL, 949.38f, -120.00f, 3.475f, 0.04f, 0.46f, 0.275f, 255, 205, 120, GP60_TEX_FLAT, 1},
    // Bus-Unterstand (792,154), Oeffnung nach Norden zur Strasse:
    // Klinker-Rueckwand sued (0..2,55 m), 2 Seitenwaende (0..2,85 m)
    {GP60_KIND_SHELTER, GP60_PART_SH_BACK, 792.00f, 152.94f, 1.275f, 3.60f, 0.12f, 1.275f, 150, 76, 58, GP60_TEX_BRICK, 0},
    {GP60_KIND_SHELTER, GP60_PART_SH_SIDE, 788.52f, 154.26f, 1.425f, 0.12f, 1.20f, 1.425f, 144, 72, 54, GP60_TEX_BRICK, 0},
    {GP60_KIND_SHELTER, GP60_PART_SH_SIDE, 795.48f, 154.26f, 1.425f, 0.12f, 1.20f, 1.425f, 144, 72, 54, GP60_TEX_BRICK, 0},
    // Sichtfenster an den Aussenseiten der Seitenwaende (z 1,30..2,20 m)
    {GP60_KIND_SHELTER, GP60_PART_SH_WINDOW, 788.37f, 154.55f, 1.750f, 0.03f, 0.70f, 0.450f, 170, 200, 215, GP60_TEX_FLAT, 0},
    {GP60_KIND_SHELTER, GP60_PART_SH_WINDOW, 795.63f, 154.55f, 1.750f, 0.03f, 0.70f, 0.450f, 170, 200, 215, GP60_TEX_FLAT, 0},
    // Auskragendes Holzdach: Stufen 2,85..3,02 m und 3,02..3,20 m,
    // zwei auskragende Balken darunter (2,55..2,85 m)
    {GP60_KIND_SHELTER, GP60_PART_SH_ROOF_LO, 792.00f, 154.10f, 2.935f, 3.95f, 1.65f, 0.085f, 110, 80, 50, GP60_TEX_WOOD, 0},
    {GP60_KIND_SHELTER, GP60_PART_SH_ROOF_HI, 792.00f, 154.02f, 3.110f, 3.65f, 1.35f, 0.090f, 96, 68, 44, GP60_TEX_WOOD, 0},
    {GP60_KIND_SHELTER, GP60_PART_SH_BEAM, 789.60f, 154.28f, 2.700f, 0.09f, 1.46f, 0.150f, 110, 80, 50, GP60_TEX_WOOD, 0},
    {GP60_KIND_SHELTER, GP60_PART_SH_BEAM, 794.40f, 154.28f, 2.700f, 0.09f, 1.46f, 0.150f, 110, 80, 50, GP60_TEX_WOOD, 0},
    // Holzbank an der Rueckwand: Sitz (Oberkante 0,48 m) und Lehne
    // (bis 1,02 m); beleuchtete Fahrplan-Vitrine (glow, 1,10..2,05 m)
    {GP60_KIND_SHELTER, GP60_PART_SH_BENCH_SEAT, 792.55f, 153.45f, 0.390f, 1.80f, 0.28f, 0.090f, 146, 108, 66, GP60_TEX_WOOD, 0},
    {GP60_KIND_SHELTER, GP60_PART_SH_BENCH_BACK, 792.55f, 153.20f, 0.750f, 1.80f, 0.06f, 0.270f, 138, 100, 60, GP60_TEX_WOOD, 0},
    {GP60_KIND_SHELTER, GP60_PART_SH_VITRINE, 790.45f, 153.10f, 1.575f, 0.85f, 0.04f, 0.475f, 255, 214, 140, GP60_TEX_FLAT, 1},
    // Kandelaber 1 (480,90): Gusseisen-Mast und warmer Laternenkopf
    {GP60_KIND_LAMP, GP60_PART_LAMP_POST, 480.00f, 90.00f, 1.675f, 0.09f, 0.09f, 1.675f, 30, 62, 42, GP60_TEX_METAL, 0},
    {GP60_KIND_LAMP, GP60_PART_LAMP_HEAD, 480.00f, 90.00f, 3.500f, 0.22f, 0.22f, 0.150f, 255, 196, 110, GP60_TEX_FLAT, 1},
    // Kandelaber 2 (600,125)
    {GP60_KIND_LAMP, GP60_PART_LAMP_POST, 600.00f, 125.00f, 1.675f, 0.09f, 0.09f, 1.675f, 30, 62, 42, GP60_TEX_METAL, 0},
    {GP60_KIND_LAMP, GP60_PART_LAMP_HEAD, 600.00f, 125.00f, 3.500f, 0.22f, 0.22f, 0.150f, 255, 196, 110, GP60_TEX_FLAT, 1},
    // Kandelaber 3 (730,150)
    {GP60_KIND_LAMP, GP60_PART_LAMP_POST, 730.00f, 150.00f, 1.675f, 0.09f, 0.09f, 1.675f, 30, 62, 42, GP60_TEX_METAL, 0},
    {GP60_KIND_LAMP, GP60_PART_LAMP_HEAD, 730.00f, 150.00f, 3.500f, 0.22f, 0.22f, 0.150f, 255, 196, 110, GP60_TEX_FLAT, 1},
    // Kandelaber 4 (835,158)
    {GP60_KIND_LAMP, GP60_PART_LAMP_POST, 835.00f, 158.00f, 1.675f, 0.09f, 0.09f, 1.675f, 30, 62, 42, GP60_TEX_METAL, 0},
    {GP60_KIND_LAMP, GP60_PART_LAMP_HEAD, 835.00f, 158.00f, 3.500f, 0.22f, 0.22f, 0.150f, 255, 196, 110, GP60_TEX_FLAT, 1}
};

// Host-Rueckruf (siehe Kopf). ctx wird unveraendert durchgereicht.
typedef int (*Gp60AddBoxFn)(void *ctx, float cx, float cy, float cz,
                            float hx, float hy, float hz,
                            int r, int g, int b, int texId, int glow);

struct Gp60Host {
    Gp60AddBoxFn addBox;
    void *ctx;
};

// Laufzustand: gebaute Box-Indizes je Tabelleneintrag (-1 = keine
// Box abgelehnt) plus ehrliche Zaehler fuer Test und Diagnose.
struct Gp60State {
    int built;
    int boxIdx[GP60_BOX_COUNT];
    int builtBoxes;
};

static inline int gp60BoxCount(void) {
    return GP60_BOX_COUNT;
}

// Standort und Masse einer Tabellenbox lesen (1 = ok, 0 = falsch).
static inline int gp60BoxDef(int idx, const Gp60Def **out) {
    if (idx < 0 || idx >= GP60_BOX_COUNT) return 0;
    if (out == NULL) return 0;
    *out = &kGp60Props[idx];
    return 1;
}

// Zustand nullen (Box-Indizes zuruecksetzen).
static inline void gp60Reset(Gp60State *st) {
    int i;
    if (st == NULL) return;
    st->built = 0;
    for (i = 0; i < GP60_BOX_COUNT; i++) st->boxIdx[i] = -1;
    st->builtBoxes = 0;
}

// Alle 46 Boxen einmalig an den Host melden: genau ein addBox je
// Tabelleneintrag, keine Wandkollisionen, kein Tick.
// Rueckgabe ist die Zahl erfolgreich gebuchter Boxen (0 ohne
// Zustand oder Host). Der Host muss VOR dem Spieler-Block
// aufgerufen werden, damit die Boxen statisch im Grid landen.
static inline int gp60Build(Gp60State *st, Gp60Host *host) {
    int i;
    int built = 0;
    if (st == NULL) return 0;
    gp60Reset(st);
    if (host == NULL || host->addBox == NULL) return 0;
    for (i = 0; i < GP60_BOX_COUNT; i++) {
        const Gp60Def *d = &kGp60Props[i];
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

#endif // GTA_PS2_GFX_MILESTONE_P60_H
