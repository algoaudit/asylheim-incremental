// Kommunaler Bauhof Hesepe: offene Lagerhalle mit
// Stuetzenfront und Dach bis 4,20 m, helles Salz-Silo
// mit gestufter Kuppel bis 4,50 m, geparkter Streu-
// fahrzeug-Silhouette (Fahrerhaus, Aufbau, Heck-
// streuer, 4 Raeder als Boxen), 3 Materialbuchten
// mit gestuften Kies-/Sand-/Salzhaufen, 2 gestapelte
// Container, Zaun mit Hoftor und 4 Hofleuchten mit
// Leuchtkopf (PS2-Grafik, Pfeiler 66).
// Ursprung (0,0) = Hallenmittelpunkt, x Ost, y Nord.
// Alle Masse in Metern im echten 1:1-Massstab
// (Spieler 1,75 m).
// Reines C++98 (ee-g++ 3.2.3), kein Heap, kein STL,
// keine Laufzeit-Trig: nur eine const-Tabelle und
// Host-Rueckrufe.
//
// Budget (statisch, 0 Laufzeit-Kosten): genau 46
// Boxen (P66_BOX_COUNT = 46), 0 neue Wandkollisionen,
// 0 neue Texturen. Der Boot-Hook laeuft im Weltaufbau
// VOR dem Spieler-Block, also landen alle Boxen im
// statischen Bereich (< playerCpuStart) im
// gta_far_render-Grid: kein Tick, keine Updates, keine
// neuen Texturen im VRAM.
//
// Lage (gegen village_data.h mit kOsmRoadSegs und
// allen Dorfgebaeuden, gegen hesepe_real_data.h mit
// Strassen, Gleisachse Typ 5 und allen Gebaeuden
// sowie gegen alle Bestands-Header P1 bis P64
// geprueft): Die Anlage steht suedwestlich der Halle
// in freier Flaeche mit Schwerpunkt (-280,65;
// -300,04), Fussabdruck x [-297,58..-263,72],
// y [-312,48..-287,60]. Kleinster Abstand einer
// Box-Kante zu einer OSM-Strassenachse (kOsmRoadSegs):
// 31,22 m (Service-Segment Klasse 3 bei
// (-335,82..-328,62, -346,71..-290,76)); zur Real-
// Strassenachse Typ 1 bei (-250,-310): 13,74 m
// (gefordert >= 4,50 m). Kleinster Abstand zur
// Gleisachse Typ 5: 1417,32 m (gefordert >= 5,50 m).
// Kein Dorf- oder Real-Gebaeude wird beruehrt
// (2D-Abstand zum naechsten Dorfhaus 17,10 m, zum
// naechsten Real-Gebaeude 151,10 m), alle Gebaeude
// bleiben 3D-disjunkt frei. Zum Mittelpunkt der
// naechsten Bestands-Anlage (P59 Dorfgasthof-Hof)
// sind es 304,03 m (gefordert >= 25 m zu jeder
// Pfeiler-Mitte P1 bis P64); zu allen Bestands-
// Boxen gibt es keine 3D-Ueberlappung (kleinster
// 2D-Abstand 61,41 m). Der Bauplatz liegt ausser-
// halb der Hallen-Ausschlussflaeche
// x [-45..45], y [-45..45].
//
// Bestandteile (46 Boxen):
//   Gruppe A Offene Halle (10): Bodenplatte
//     (z 0,00..0,20), Rueck- und Seitenwaende
//     (z 0,20..3,70), 3 Frontstuetzen mit Front-
//     traeger (offene Front nach Sueden, Stuetzen
//     z 0,20..3,50, Traeger z 3,50..3,70) und
//     auskragendes Dach in 2 Stufen bis z 4,20.
//   Gruppe B Salz-Silo (6): Plinthe (z 0,00..0,50),
//     heller Zylinder-Koerper als Box (z 0,50..3,50),
//     Kragen (z 3,50..3,70), gestufte Kuppel in
//     3 Stufen bis z 4,50.
//   Gruppe C Streufahrzeug (9): Fahrgestell
//     (z 0,55..1,25), orange Fahrerhaus und
//     Streugut-Aufbau mit Rand (beide
//     z 1,25..2,75, Rand bis 2,95), Heck-Streuer
//     (z 0,00..1,45) und 4 Raeder als Boxen
//     (z 0,00..1,10).
//   Gruppe D Materialbuchten (7): lange Rueckwand
//     (z 0,00..1,80) und je Bucht ein gestufter
//     Haufen (unten z 0,00..1,00, oben
//     z 1,00..1,50): Kies grau, Sand gelb, Salz
//     weiss.
//   Gruppe E Container (2): 2 gestapelte ISO-
//     Container (unten z 0,00..2,40 blau, oben
//     z 2,40..4,80 rot, leicht versetzt).
//   Gruppe F Zaun und Tor (4): Zaunfelder Sued-
//     West und Sued-Ost (z 0,00..1,80), oranges
//     Hoftor-Feld (z 0,00..2,00) mit Einfahrts-
//     luecken und Zaunfeld West (z 0,00..1,80).
//   Gruppe G Hofleuchten (8): 4 Stahlmasten
//     (z 0,00..4,40) mit warm-weissem Leuchtkopf
//     (glow = 1, z 4,40..4,60).
//
// Host-Vertrag wie bei gta_ps2_gfx_stellwerk_p64.h:
// addBox meldet eine achsparallele Box (Mitte cx,cy,
// cz, Halbmase hx,hy,hz, Textur texId wie TEX_* in
// main_ps2.cpp, reine Farbe r,g,b, glow 1 =
// Leuchtflaeche) und gibt den stabilen Box-Index
// zurueck oder -1. Empfohlener Adapter:
// appendCpuBox plus texTop/texSide/glow setzen.
// Alle 46 Boxen sind achsparallele Literale
// (0 Laufzeit-Trig). Innerhalb der Tabelle beruehren
// sich die Boxen nur an den konstruktiven
// Verbindungsflaechen (Schichten, Dachstufen,
// Stuetzen/Traeger, Mast/Kopf, Rad/Fahrgestell).
#ifndef GTA_PS2_GFX_BAUHOF_P66_H
#define GTA_PS2_GFX_BAUHOF_P66_H

#include <stddef.h>

#define P66_BOX_COUNT 46
#define P66_HALL_BOXES 10
#define P66_SILO_BOXES 6
#define P66_TRUCK_BOXES 9
#define P66_BAY_BOXES 7
#define P66_CONTAINER_BOXES 2
#define P66_FENCE_BOXES 4
#define P66_LAMP_BOXES 8

// Gruppen der Tabelle (nur Doku, Zaehlung und Vorschau).
#define P66_KIND_HALL 0
#define P66_KIND_SILO 1
#define P66_KIND_TRUCK 2
#define P66_KIND_BAY 3
#define P66_KIND_CONTAINER 4
#define P66_KIND_FENCE 5
#define P66_KIND_LAMP 6

// Teile je Gruppe (part-Feld der Tabelle).
#define P66_PART_SLAB 0          // Halle: Bodenplatte
#define P66_PART_BACK 1          // Halle: Rueckwand Nord
#define P66_PART_SIDE_W 2        // Halle: Seitenwand West
#define P66_PART_SIDE_E 3        // Halle: Seitenwand Ost
#define P66_PART_POST_0 4        // Halle: Frontstuetze West
#define P66_PART_POST_1 5        // Halle: Frontstuetze Mitte
#define P66_PART_POST_2 6        // Halle: Frontstuetze Ost
#define P66_PART_BEAM 7          // Halle: Fronttraeger
#define P66_PART_ROOF 8          // Halle: Hallendach
#define P66_PART_RIDGE 9         // Halle: Dachstufe First
#define P66_PART_PLINTH 0        // Silo: Plinthe
#define P66_PART_BODY 1          // Silo: Koerper
#define P66_PART_COLLAR 2        // Silo: Kragen
#define P66_PART_DOME1 3         // Silo: Kuppelstufe 1
#define P66_PART_DOME2 4         // Silo: Kuppelstufe 2
#define P66_PART_CAP 5           // Silo: Kuppelkappe
#define P66_PART_CHASSIS 0       // Fahrzeug: Fahrgestell
#define P66_PART_CAB 1           // Fahrzeug: Fahrerhaus
#define P66_PART_HOPPER 2        // Fahrzeug: Streugut-Aufbau
#define P66_PART_RIM 3           // Fahrzeug: Aufbau-Rand
#define P66_PART_SPREADER 4      // Fahrzeug: Heck-Streuer
#define P66_PART_WHEEL_0 5       // Fahrzeug: Rad vorn Sued
#define P66_PART_WHEEL_1 6       // Fahrzeug: Rad vorn Nord
#define P66_PART_WHEEL_2 7       // Fahrzeug: Rad hinten Sued
#define P66_PART_WHEEL_3 8       // Fahrzeug: Rad hinten Nord
#define P66_PART_BAY_BACK 0      // Buchten: Rueckwand lang
#define P66_PART_PILE_LOW_0 1    // Buchten: Haufen 0 unten (Kies)
#define P66_PART_PILE_TOP_0 2    // Buchten: Haufen 0 oben
#define P66_PART_PILE_LOW_1 3    // Buchten: Haufen 1 unten (Sand)
#define P66_PART_PILE_TOP_1 4    // Buchten: Haufen 1 oben
#define P66_PART_PILE_LOW_2 5    // Buchten: Haufen 2 unten (Salz)
#define P66_PART_PILE_TOP_2 6    // Buchten: Haufen 2 oben
#define P66_PART_CONT_0 0        // Container: unten
#define P66_PART_CONT_1 1        // Container: oben
#define P66_PART_FENCE_SW 0      // Zaun: Sued-West
#define P66_PART_GATE 1          // Zaun: Hoftor
#define P66_PART_FENCE_SE 2      // Zaun: Sued-Ost
#define P66_PART_FENCE_W 3       // Zaun: West
#define P66_PART_LAMP_POST 0     // Leuchte: Stahlmast
#define P66_PART_LAMP_HEAD 1     // Leuchte: Leuchtkopf

// Texturen wie TEX_* in main_ps2.cpp (0 Stein, 3 Holz, 9 Metall).
#define P66_TEX_STONE 0
#define P66_TEX_WOOD 3
#define P66_TEX_METAL 9
#define P66_TEX_FLAT (-1)

struct P66Def {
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

// Die 46 Bauhof-Boxen in Baufolge (Meter, Ursprung
// Hallenmitte, Bauplatz-Schwerpunkt (-280,-300)).
// Der _test vergleicht diese Tabelle zeilengenau mit
// dem Kompilat.
static const P66Def kP66Bauhof[P66_BOX_COUNT] = {
    {P66_KIND_HALL, P66_PART_SLAB, -290.00f, -291.50f, 0.10f, 7.00f, 3.50f, 0.10f, 150, 148, 142, P66_TEX_STONE, 0}, // Hallenplatte z 0,00..0,20
    {P66_KIND_HALL, P66_PART_BACK, -290.00f, -288.15f, 1.95f, 7.00f, 0.15f, 1.75f, 168, 150, 128, P66_TEX_STONE, 0}, // Rueckwand Nord z 0,20..3,70
    {P66_KIND_HALL, P66_PART_SIDE_W, -296.85f, -291.50f, 1.95f, 0.15f, 3.20f, 1.75f, 168, 150, 128, P66_TEX_STONE, 0}, // Seitenwand West z 0,20..3,70
    {P66_KIND_HALL, P66_PART_SIDE_E, -283.15f, -291.50f, 1.95f, 0.15f, 3.20f, 1.75f, 168, 150, 128, P66_TEX_STONE, 0}, // Seitenwand Ost z 0,20..3,70
    {P66_KIND_HALL, P66_PART_POST_0, -296.20f, -294.70f, 1.85f, 0.18f, 0.18f, 1.65f, 96, 100, 106, P66_TEX_METAL, 0}, // Frontstuetze 0 z 0,20..3,50 (offene Front)
    {P66_KIND_HALL, P66_PART_POST_1, -290.00f, -294.70f, 1.85f, 0.18f, 0.18f, 1.65f, 96, 100, 106, P66_TEX_METAL, 0}, // Frontstuetze 1 z 0,20..3,50 (offene Front)
    {P66_KIND_HALL, P66_PART_POST_2, -283.80f, -294.70f, 1.85f, 0.18f, 0.18f, 1.65f, 96, 100, 106, P66_TEX_METAL, 0}, // Frontstuetze 2 z 0,20..3,50 (offene Front)
    {P66_KIND_HALL, P66_PART_BEAM, -290.00f, -294.70f, 3.60f, 6.70f, 0.20f, 0.10f, 84, 88, 94, P66_TEX_METAL, 0}, // Fronttraeger z 3,50..3,70
    {P66_KIND_HALL, P66_PART_ROOF, -290.00f, -291.50f, 3.85f, 7.40f, 3.90f, 0.15f, 72, 76, 84, P66_TEX_METAL, 0}, // Hallendach z 3,70..4,00
    {P66_KIND_HALL, P66_PART_RIDGE, -290.00f, -291.50f, 4.10f, 5.00f, 2.60f, 0.10f, 80, 84, 92, P66_TEX_METAL, 0}, // Dachstufe/First z 4,00..4,20
    {P66_KIND_SILO, P66_PART_PLINTH, -268.00f, -291.50f, 0.25f, 1.90f, 1.90f, 0.25f, 150, 148, 142, P66_TEX_STONE, 0}, // Silo-Plinthe z 0,00..0,50
    {P66_KIND_SILO, P66_PART_BODY, -268.00f, -291.50f, 2.00f, 1.60f, 1.60f, 1.50f, 196, 198, 202, P66_TEX_METAL, 0}, // Salzsilo-Koerper z 0,50..3,50
    {P66_KIND_SILO, P66_PART_COLLAR, -268.00f, -291.50f, 3.60f, 1.75f, 1.75f, 0.10f, 150, 154, 160, P66_TEX_METAL, 0}, // Silo-Kragen z 3,50..3,70
    {P66_KIND_SILO, P66_PART_DOME1, -268.00f, -291.50f, 3.85f, 1.35f, 1.35f, 0.15f, 188, 190, 196, P66_TEX_METAL, 0}, // Kuppelstufe 1 z 3,70..4,00
    {P66_KIND_SILO, P66_PART_DOME2, -268.00f, -291.50f, 4.15f, 0.85f, 0.85f, 0.15f, 180, 182, 188, P66_TEX_METAL, 0}, // Kuppelstufe 2 z 4,00..4,30
    {P66_KIND_SILO, P66_PART_CAP, -268.00f, -291.50f, 4.40f, 0.35f, 0.35f, 0.10f, 150, 154, 160, P66_TEX_METAL, 0}, // Kuppelkappe z 4,30..4,50
    {P66_KIND_TRUCK, P66_PART_CHASSIS, -286.00f, -301.00f, 0.90f, 4.50f, 1.10f, 0.35f, 52, 54, 58, P66_TEX_METAL, 0}, // Fahrgestell z 0,55..1,25
    {P66_KIND_TRUCK, P66_PART_CAB, -282.20f, -301.00f, 2.00f, 1.30f, 1.25f, 0.75f, 214, 150, 36, P66_TEX_METAL, 0}, // Fahrerhaus Ost z 1,25..2,75
    {P66_KIND_TRUCK, P66_PART_HOPPER, -288.20f, -301.00f, 2.00f, 2.60f, 1.30f, 0.75f, 196, 120, 40, P66_TEX_METAL, 0}, // Streugut-Aufbau z 1,25..2,75
    {P66_KIND_TRUCK, P66_PART_RIM, -288.20f, -301.00f, 2.85f, 2.70f, 1.40f, 0.10f, 140, 86, 32, P66_TEX_METAL, 0}, // Aufbau-Rand z 2,75..2,95
    {P66_KIND_TRUCK, P66_PART_SPREADER, -291.60f, -301.00f, 0.725f, 0.70f, 1.20f, 0.725f, 70, 74, 80, P66_TEX_METAL, 0}, // Heck-Streuer z 0,00..1,45
    {P66_KIND_TRUCK, P66_PART_WHEEL_0, -283.20f, -302.35f, 0.55f, 0.55f, 0.25f, 0.55f, 24, 24, 26, P66_TEX_FLAT, 0}, // Rad 0 z 0,00..1,10
    {P66_KIND_TRUCK, P66_PART_WHEEL_1, -283.20f, -299.65f, 0.55f, 0.55f, 0.25f, 0.55f, 24, 24, 26, P66_TEX_FLAT, 0}, // Rad 1 z 0,00..1,10
    {P66_KIND_TRUCK, P66_PART_WHEEL_2, -289.20f, -302.35f, 0.55f, 0.55f, 0.25f, 0.55f, 24, 24, 26, P66_TEX_FLAT, 0}, // Rad 2 z 0,00..1,10
    {P66_KIND_TRUCK, P66_PART_WHEEL_3, -289.20f, -299.65f, 0.55f, 0.55f, 0.25f, 0.55f, 24, 24, 26, P66_TEX_FLAT, 0}, // Rad 3 z 0,00..1,10
    {P66_KIND_BAY, P66_PART_BAY_BACK, -288.00f, -304.60f, 0.90f, 8.50f, 0.20f, 0.90f, 150, 148, 142, P66_TEX_STONE, 0}, // Buchten-Rueckwand z 0,00..1,80
    {P66_KIND_BAY, P66_PART_PILE_LOW_0, -293.50f, -307.00f, 0.50f, 2.20f, 1.70f, 0.50f, 122, 116, 104, P66_TEX_STONE, 0}, // Buchte 0 Haufen unten z 0,00..1,00
    {P66_KIND_BAY, P66_PART_PILE_TOP_0, -293.50f, -307.40f, 1.25f, 1.40f, 1.00f, 0.25f, 144, 136, 120, P66_TEX_STONE, 0}, // Buchte 0 Haufen oben z 1,00..1,50
    {P66_KIND_BAY, P66_PART_PILE_LOW_1, -288.00f, -307.00f, 0.50f, 2.20f, 1.70f, 0.50f, 192, 166, 112, P66_TEX_STONE, 0}, // Buchte 1 Haufen unten z 0,00..1,00
    {P66_KIND_BAY, P66_PART_PILE_TOP_1, -288.00f, -307.40f, 1.25f, 1.40f, 1.00f, 0.25f, 214, 186, 128, P66_TEX_STONE, 0}, // Buchte 1 Haufen oben z 1,00..1,50
    {P66_KIND_BAY, P66_PART_PILE_LOW_2, -282.50f, -307.00f, 0.50f, 2.20f, 1.70f, 0.50f, 236, 236, 230, P66_TEX_STONE, 0}, // Buchte 2 Haufen unten z 0,00..1,00
    {P66_KIND_BAY, P66_PART_PILE_TOP_2, -282.50f, -307.40f, 1.25f, 1.40f, 1.00f, 0.25f, 255, 255, 246, P66_TEX_STONE, 0}, // Buchte 2 Haufen oben z 1,00..1,50
    {P66_KIND_CONTAINER, P66_PART_CONT_0, -268.00f, -308.00f, 1.20f, 3.00f, 1.30f, 1.20f, 52, 96, 140, P66_TEX_METAL, 0}, // Container unten z 0,00..2,40
    {P66_KIND_CONTAINER, P66_PART_CONT_1, -267.40f, -308.00f, 3.60f, 3.00f, 1.30f, 1.20f, 168, 72, 44, P66_TEX_METAL, 0}, // Container oben z 2,40..4,80
    {P66_KIND_FENCE, P66_PART_FENCE_SW, -291.50f, -312.40f, 0.90f, 5.50f, 0.08f, 0.90f, 96, 100, 106, P66_TEX_METAL, 0}, // Zaun Sued-West z 0,00..1,80
    {P66_KIND_FENCE, P66_PART_GATE, -281.50f, -312.40f, 1.00f, 2.00f, 0.08f, 1.00f, 196, 120, 40, P66_TEX_METAL, 0}, // Hoflager-Tor z 0,00..2,00
    {P66_KIND_FENCE, P66_PART_FENCE_SE, -270.50f, -312.40f, 0.90f, 6.50f, 0.08f, 0.90f, 96, 100, 106, P66_TEX_METAL, 0}, // Zaun Sued-Ost z 0,00..1,80
    {P66_KIND_FENCE, P66_PART_FENCE_W, -297.50f, -304.00f, 0.90f, 0.08f, 8.00f, 0.90f, 96, 100, 106, P66_TEX_METAL, 0}, // Zaun West z 0,00..1,80
    {P66_KIND_LAMP, P66_PART_LAMP_POST, -296.00f, -311.00f, 2.20f, 0.09f, 0.09f, 2.20f, 96, 100, 106, P66_TEX_METAL, 0}, // Hofleuchte 0 Mast z 0,00..4,40
    {P66_KIND_LAMP, P66_PART_LAMP_HEAD, -296.00f, -311.00f, 4.50f, 0.28f, 0.28f, 0.10f, 255, 238, 200, P66_TEX_FLAT, 1}, // Hofleuchte 0 Kopf z 4,40..4,60 glow
    {P66_KIND_LAMP, P66_PART_LAMP_POST, -264.00f, -311.00f, 2.20f, 0.09f, 0.09f, 2.20f, 96, 100, 106, P66_TEX_METAL, 0}, // Hofleuchte 1 Mast z 0,00..4,40
    {P66_KIND_LAMP, P66_PART_LAMP_HEAD, -264.00f, -311.00f, 4.50f, 0.28f, 0.28f, 0.10f, 255, 238, 200, P66_TEX_FLAT, 1}, // Hofleuchte 1 Kopf z 4,40..4,60 glow
    {P66_KIND_LAMP, P66_PART_LAMP_POST, -278.00f, -288.50f, 2.20f, 0.09f, 0.09f, 2.20f, 96, 100, 106, P66_TEX_METAL, 0}, // Hofleuchte 2 Mast z 0,00..4,40
    {P66_KIND_LAMP, P66_PART_LAMP_HEAD, -278.00f, -288.50f, 4.50f, 0.28f, 0.28f, 0.10f, 255, 238, 200, P66_TEX_FLAT, 1}, // Hofleuchte 2 Kopf z 4,40..4,60 glow
    {P66_KIND_LAMP, P66_PART_LAMP_POST, -264.00f, -289.00f, 2.20f, 0.09f, 0.09f, 2.20f, 96, 100, 106, P66_TEX_METAL, 0}, // Hofleuchte 3 Mast z 0,00..4,40
    {P66_KIND_LAMP, P66_PART_LAMP_HEAD, -264.00f, -289.00f, 4.50f, 0.28f, 0.28f, 0.10f, 255, 238, 200, P66_TEX_FLAT, 1}, // Hofleuchte 3 Kopf z 4,40..4,60 glow
};

// Host-Rueckruf (siehe Kopf). ctx wird unveraendert durchgereicht.
typedef int (*P66AddBoxFn)(void *ctx, float cx, float cy, float cz,
                           float hx, float hy, float hz,
                           int texId, int r, int g, int b, int glow);

struct P66Host {
    P66AddBoxFn addBox;
    void *ctx;
};

// Laufzustand: gebaute Box-Indizes je Tabelleneintrag (-1 =
// keine Box abgelehnt) plus ehrliche Zaehler fuer Test und
// Diagnose.
struct P66State {
    int built;
    int boxIdx[P66_BOX_COUNT];
    int builtBoxes;
};

static inline int p66BoxCount(void) {
    return P66_BOX_COUNT;
}

// Standort und Masse einer Tabellenbox lesen (1 = ok, 0 = falsch).
static inline int p66BoxDef(int idx, const P66Def **out) {
    if (idx < 0 || idx >= P66_BOX_COUNT) return 0;
    if (out == NULL) return 0;
    *out = &kP66Bauhof[idx];
    return 1;
}

// Zustand nullen (Box-Indizes zuruecksetzen).
static inline void p66Reset(P66State *st) {
    int i;
    if (st == NULL) return;
    st->built = 0;
    for (i = 0; i < P66_BOX_COUNT; i++) st->boxIdx[i] = -1;
    st->builtBoxes = 0;
}

// Alle 46 Bauhof-Boxen einmalig an den Host melden:
// genau ein addBox je Tabelleneintrag, keine
// Wandkollisionen, kein Tick. Rueckgabe ist die Zahl
// erfolgreich gebuchter Boxen (0 ohne Zustand oder
// Host). Der Host muss VOR dem Spieler-Block
// aufgerufen werden, damit die Boxen statisch im
// Grid landen.
static inline int p66Build(P66State *st, P66Host *host) {
    int i;
    int built = 0;
    if (st == NULL) return 0;
    p66Reset(st);
    if (host == NULL || host->addBox == NULL) return 0;
    for (i = 0; i < P66_BOX_COUNT; i++) {
        const P66Def *d = &kP66Bauhof[i];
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

#endif // GTA_PS2_GFX_BAUHOF_P66_H
