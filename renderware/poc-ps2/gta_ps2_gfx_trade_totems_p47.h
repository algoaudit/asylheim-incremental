// Schmiedeeiserne Dorfladen-Ausleger, historische
// Dorf-Schwengelpumpe, Streugut-/Holz-Depot und vier
// beleuchtete Wegweiser-Stelen
// (PS2 AAA Grafik-Pfeiler 47, 1:1-Massstab; 1600 m x 1600 m,
// Ursprung (0,0) = LAB-Hallenmitte, x Ost, y Nord,
// Spieler 1,75 m): drei beleuchtete Zunftschilder an
// Ladenfassaden der Hauptstrasse, eine Schwengelpumpe
// mit Naturstein-Trog am Dorfrand, ein kommunales
// Streugut-Depot im Gewerbe und Wegweiser-Stelen an
// vier Knoten.
//
//   Gruppe A (12 Boxen): je ein schmiedeeiserner
//     Ausleger (Montagehoehe 3,60 m) an drei zentralen
//     Laden-/Dorf-Fassaden der Hauptstrasse (Nordfront,
//     Schildband z 3,30..3,95 m, Kopffreiheit 3,30 m):
//     Montageplatte an der Wand (z 3,30..4,40 m), tragender
//     Auslegerarm (z 3,95..4,07 m), unteres Strebeband
//     (z 3,30..3,36 m) und gold-warm leuchtendes
//     Zunftschild (glow = 1, 0,85 m breit). GASTHOF an
//     Haus 17 (Mitte -39,-39,5; Nordwand y = -36,5,
//     Platte x = -42,50), BAECKEREI am Nahversorger
//     (Mitte 8,-40,5; Nordwand y = -36, Platte x = 6,00,
//     Westseite der 2,50-m-Tuer bei x = 8 - das
//     Apothekenkreuz der Dorfkern-Staffel an der
//     Ostseite x = 13,30 bleibt frei) und POST an
//     Haus 6 (Mitte 28,-39,5; Nordwand y = -36,5,
//     Platte x = 25,50). Alle Platten halten 0,03 m
//     Abstand zur Wandflaeche und liegen mindestens
//     1,1 m neben den Tuerblaettern; die Schilder
//     ragen 1,30 m ueber den Gehwegrand, ihre
//     Unterkante 3,30 m laesst 3,20 m Kopffreiheit
//     ueber der 1,75-m-Figur. Kleinster
//     Strassenabstand (Schildecke zur Mittellinie):
//     5,58 m (BAECKEREI, LAB-Zufahrt Segment 40).
//   Gruppe B (10 Boxen): historische Dorf-
//     Schwengelpumpe mit Naturstein-Trog auf gepflastertem
//     Sockel im freien Gruenstreifen am Nordrand des
//     Dorfes (56,12): Sockelplatte (Oberkante 0,12 m),
//     Steintrog (Oberkante 0,62 m) mit blauem Wasser
//     (0,62..0,68 m), gruene Gusseisen-Saeule mit
//     Schwengelarm (Oberkante 2,40 m), Griffstange,
//     Ausguss (Speier ueber dem Trog, z 1,48..1,62 m),
//     leuchtende Gedenktafel (glow = 1) an der
//     Trog-Suedseite und Laternenpfosten mit warmem
//     Kopf (glow = 1, Oberkante 1,62 m). Kleinster
//     Abstand zu einer Strassenmittellinie: 55,50 m,
//     zu einem Gebaeude: 19,90 m; fern der Dorfplatz-,
//     Baeckerei-, Biergarten- und Strassenleben-Zonen.
//   Gruppe C (10 Boxen): Kommunal-Streugut- und
//     Kaminholz-Depot (1100,260) auf freier
//     Gewerbe-Randflaeche: vier Holzpfosten
//     (0..2,55 m), Rueckwand, Pultdach-Platte
//     (2,55..2,85 m, Oberkante 2,85 m), zwei gelbe
//     Streugut-Kisten (Oberkante 1,10 m) und
//     gestapeltes Kaminholz in zwei Lagen
//     (0..0,55 m und 0,55..1,05 m). Kleinster
//     Strassenabstand: 67,22 m, kleinster
//     Gebaeudeabstand: 16,05 m (beide ueber 6 m).
//   Gruppe D (14 Boxen): vier schlanke anthrazitfarbene
//     Wegweiser-Stelen (0..2,95 m: Stahlpfosten,
//     Richtungs-Pfeiltafel an der Suedseite und warm
//     beleuchteter Kopf-Leuchtkasten, glow = 1,
//     z 2,40..2,95 m): LAB-Hofzufahrt (5,-68, mit
//     Steinsockel), Dorfmitte-Nordweg (30,-17),
//     Bahnhofszufahrt (1080,-450, mit Steinsockel)
//     und Kanalweg am Stichkanal-Westufer
//     (1261,-702). Kleinster Strassenabstand der
//     Ecken: 5,58 m (LAB-Zufahrt), alle ueber 4,50 m;
//     Tuerachsen und Zebrastreifen der Hauptstrasse
//     bleiben frei (die Dorf-Stele steht noerdlich
//     des Nordwegs, keine Tuer in ihrer Achse).
//
// Alle Winkel und Lagen sind Literale; das Modul braucht
// zur Bauzeit keine Trigonometrie und enthaelt nirgends
// eine Laufzeit-Winkelfunktion. Reines C++98 (ee-g++
// 3.2.3), kein Heap, kein STL: nur eine feste Tabelle
// und ein Host-Rueckruf wie bei
// gta_ps2_gfx_kleingaerten_p41.h. Eine Wand-Kollision
// meldet dieses Modul nie (0 Kollisionen): alle Boxen
// sind reine Sicht-Props.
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
// (Pumpe und Depot weit darueber); kein Fussabdruck
// schneidet ein Gebaeude der 219er-Tabelle, ein
// Dorfgebaeude, die LAB-Halle oder den Bulli-Start und
// keine Bestands-Box der uebrigen Grafik-Module
// (3D-disjunkt geprueft). Die Ausleger-Platten liegen
// 0,03 m vor den Fassade-Wandflaechen (Montagefuge),
// schneiden deren Volumen aber nicht.
//
// Host-Vertrag wie bei gta_ps2_gfx_kleingaerten_p41.h:
// addBox meldet eine achsparallele Box (Mitte cx,cy,cz,
// Halbmase hx,hy,hz, reine Farbe r,g,b, Textur texId
// mit -1 = flach, 0 = TEX_STONE, 3 = TEX_WOOD,
// 4 = TEX_ROOF bzw. 9 = TEX_METAL wie in main_ps2.cpp,
// glow 1 = Leuchtflaeche) und gibt den stabilen
// Box-Index zurueck oder -1. Empfohlener Adapter:
// appendCpuBox mit Einheitsachsen plus
// texTop/texSide/glow setzen.
#ifndef GTA_PS2_GFX_TRADE_TOTEMS_P47_H
#define GTA_PS2_GFX_TRADE_TOTEMS_P47_H

#include <stddef.h>

#define P47_BOX_COUNT 46
#define P47_SIGN_BOXES 12
#define P47_PUMP_BOXES 10
#define P47_DEPOT_BOXES 10
#define P47_STELE_BOXES 14

// Gruppen der Tabelle (nur Doku, Zaehlung und Vorschau).
#define P47_KIND_SIGN 0
#define P47_KIND_PUMP 1
#define P47_KIND_DEPOT 2
#define P47_KIND_STELE 3

// Teile je Gruppe (part-Feld der Tabelle).
#define P47_PART_PLATE 0      // Ausleger: Montageplatte an der Wand
#define P47_PART_ARM 1        // Ausleger: tragender Arm
#define P47_PART_BRACE 2      // Ausleger: unteres Strebeband
#define P47_PART_SHIELD 3     // Ausleger: leuchtendes Zunftschild
#define P47_PART_BASE 0       // Pumpe: gepflasterte Sockelplatte
#define P47_PART_TROUGH 1     // Pumpe: Naturstein-Trog
#define P47_PART_WATER 2      // Pumpe: Wasser im Trog
#define P47_PART_COLUMN 3     // Pumpe: Gusseisen-Saeule
#define P47_PART_SWINGARM 4   // Pumpe: Schwengelarm
#define P47_PART_HANDLE 5     // Pumpe: Griffstange
#define P47_PART_SPOUT 6      // Pumpe: Ausguss
#define P47_PART_PLAQUE 7     // Pumpe: leuchtende Gedenktafel
#define P47_PART_LAMPPOST 8   // Pumpe: Laternenpfosten
#define P47_PART_LAMPHEAD 9   // Pumpe: leuchtender Laternenkopf
#define P47_PART_POST 0       // Depot: Eckpfosten / Stele: Stahlpfosten
#define P47_PART_BACKWALL 1   // Depot: Rueckwand
#define P47_PART_ROOF 2       // Depot: Pultdach
#define P47_PART_GRIT 3       // Depot: gelbe Streugut-Kiste
#define P47_PART_WOOD_LOW 4   // Depot: Kaminholz untere Lage
#define P47_PART_WOOD_HIGH 5  // Depot: Kaminholz obere Lage
#define P47_PART_STELE_BASE 0 // Stele: Steinsockel (Hauptknoten)
#define P47_PART_STELE_POST 1 // Stele: Stahlpfosten (s. o. POST)
#define P47_PART_STELE_HEAD 2 // Stele: Kopf-Leuchtkasten
#define P47_PART_STELE_PLATE 3 // Stele: Richtungs-Pfeiltafel

// Texturen wie in main_ps2.cpp (-1 = reine Farbe).
#define P47_TEX_FLAT (-1)
#define P47_TEX_STONE 0
#define P47_TEX_WOOD 3
#define P47_TEX_ROOF 4
#define P47_TEX_METAL 9

struct P47Def {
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
static const P47Def kP47Props[P47_BOX_COUNT] = {
    // GASTHOF an Haus 17: Platte, Arm, Strebeband, Schild
    {P47_KIND_SIGN, P47_PART_PLATE, -42.50f, -36.43f, 3.850f, 0.300f, 0.040f, 0.550f, 28, 28, 30, P47_TEX_METAL, 0},
    {P47_KIND_SIGN, P47_PART_ARM, -42.50f, -35.72f, 4.010f, 0.045f, 0.665f, 0.060f, 28, 28, 30, P47_TEX_METAL, 0},
    {P47_KIND_SIGN, P47_PART_BRACE, -42.50f, -35.81f, 3.330f, 0.040f, 0.575f, 0.030f, 28, 28, 30, P47_TEX_METAL, 0},
    {P47_KIND_SIGN, P47_PART_SHIELD, -42.50f, -35.20f, 3.625f, 0.425f, 0.035f, 0.325f, 255, 194, 102, P47_TEX_FLAT, 1},
    // BAECKEREI am Nahversorger: gleiche Bauart
    {P47_KIND_SIGN, P47_PART_PLATE, 6.00f, -35.93f, 3.850f, 0.300f, 0.040f, 0.550f, 28, 28, 30, P47_TEX_METAL, 0},
    {P47_KIND_SIGN, P47_PART_ARM, 6.00f, -35.22f, 4.010f, 0.045f, 0.665f, 0.060f, 28, 28, 30, P47_TEX_METAL, 0},
    {P47_KIND_SIGN, P47_PART_BRACE, 6.00f, -35.31f, 3.330f, 0.040f, 0.575f, 0.030f, 28, 28, 30, P47_TEX_METAL, 0},
    {P47_KIND_SIGN, P47_PART_SHIELD, 6.00f, -34.70f, 3.625f, 0.425f, 0.035f, 0.325f, 255, 194, 102, P47_TEX_FLAT, 1},
    // POST an Haus 6: gleiche Bauart
    {P47_KIND_SIGN, P47_PART_PLATE, 25.50f, -36.43f, 3.850f, 0.300f, 0.040f, 0.550f, 28, 28, 30, P47_TEX_METAL, 0},
    {P47_KIND_SIGN, P47_PART_ARM, 25.50f, -35.72f, 4.010f, 0.045f, 0.665f, 0.060f, 28, 28, 30, P47_TEX_METAL, 0},
    {P47_KIND_SIGN, P47_PART_BRACE, 25.50f, -35.81f, 3.330f, 0.040f, 0.575f, 0.030f, 28, 28, 30, P47_TEX_METAL, 0},
    {P47_KIND_SIGN, P47_PART_SHIELD, 25.50f, -35.20f, 3.625f, 0.425f, 0.035f, 0.325f, 255, 194, 102, P47_TEX_FLAT, 1},
    // Schwengelpumpe (56,12): Sockel, Trog, Wasser, Saeule,
    // Schwengelarm, Griffstange, Ausguss, Tafel, Laterne
    {P47_KIND_PUMP, P47_PART_BASE, 56.00f, 12.00f, 0.060f, 1.200f, 0.900f, 0.060f, 150, 146, 136, P47_TEX_STONE, 0},
    {P47_KIND_PUMP, P47_PART_TROUGH, 56.00f, 12.00f, 0.370f, 0.900f, 0.350f, 0.250f, 138, 134, 124, P47_TEX_STONE, 0},
    {P47_KIND_PUMP, P47_PART_WATER, 56.00f, 12.00f, 0.650f, 0.780f, 0.240f, 0.030f, 44, 96, 168, P47_TEX_FLAT, 0},
    {P47_KIND_PUMP, P47_PART_COLUMN, 55.45f, 12.55f, 1.220f, 0.110f, 0.110f, 1.100f, 38, 96, 58, P47_TEX_METAL, 0},
    {P47_KIND_PUMP, P47_PART_SWINGARM, 55.90f, 12.55f, 2.360f, 0.450f, 0.050f, 0.040f, 38, 96, 58, P47_TEX_METAL, 0},
    {P47_KIND_PUMP, P47_PART_HANDLE, 56.30f, 12.55f, 2.135f, 0.045f, 0.045f, 0.185f, 38, 96, 58, P47_TEX_METAL, 0},
    {P47_KIND_PUMP, P47_PART_SPOUT, 55.45f, 12.24f, 1.550f, 0.050f, 0.195f, 0.070f, 38, 96, 58, P47_TEX_METAL, 0},
    {P47_KIND_PUMP, P47_PART_PLAQUE, 56.45f, 11.61f, 0.400f, 0.280f, 0.040f, 0.180f, 255, 205, 120, P47_TEX_FLAT, 1},
    {P47_KIND_PUMP, P47_PART_LAMPPOST, 56.98f, 12.68f, 0.770f, 0.035f, 0.035f, 0.650f, 30, 30, 32, P47_TEX_METAL, 0},
    {P47_KIND_PUMP, P47_PART_LAMPHEAD, 56.98f, 12.68f, 1.520f, 0.090f, 0.090f, 0.100f, 255, 210, 130, P47_TEX_FLAT, 1},
    // Streugut-/Kaminholz-Depot (1100,260): 4 Pfosten,
    // Rueckwand, Pultdach, 2 Streugut-Kisten, Kaminholz x2
    {P47_KIND_DEPOT, P47_PART_POST, 1098.00f, 258.90f, 1.275f, 0.070f, 0.070f, 1.275f, 96, 66, 40, P47_TEX_WOOD, 0},
    {P47_KIND_DEPOT, P47_PART_POST, 1102.00f, 258.90f, 1.275f, 0.070f, 0.070f, 1.275f, 96, 66, 40, P47_TEX_WOOD, 0},
    {P47_KIND_DEPOT, P47_PART_POST, 1098.00f, 261.10f, 1.275f, 0.070f, 0.070f, 1.275f, 96, 66, 40, P47_TEX_WOOD, 0},
    {P47_KIND_DEPOT, P47_PART_POST, 1102.00f, 261.10f, 1.275f, 0.070f, 0.070f, 1.275f, 96, 66, 40, P47_TEX_WOOD, 0},
    {P47_KIND_DEPOT, P47_PART_BACKWALL, 1100.00f, 261.17f, 1.150f, 1.930f, 0.070f, 1.150f, 116, 84, 50, P47_TEX_WOOD, 0},
    {P47_KIND_DEPOT, P47_PART_ROOF, 1100.00f, 260.00f, 2.700f, 2.300f, 1.450f, 0.150f, 120, 74, 58, P47_TEX_ROOF, 0},
    {P47_KIND_DEPOT, P47_PART_GRIT, 1098.95f, 260.55f, 0.550f, 0.850f, 0.450f, 0.550f, 232, 176, 32, P47_TEX_FLAT, 0},
    {P47_KIND_DEPOT, P47_PART_GRIT, 1101.05f, 260.55f, 0.550f, 0.850f, 0.450f, 0.550f, 232, 176, 32, P47_TEX_FLAT, 0},
    {P47_KIND_DEPOT, P47_PART_WOOD_LOW, 1100.00f, 259.45f, 0.275f, 1.700f, 0.400f, 0.275f, 128, 94, 56, P47_TEX_WOOD, 0},
    {P47_KIND_DEPOT, P47_PART_WOOD_HIGH, 1100.00f, 259.45f, 0.800f, 1.700f, 0.400f, 0.250f, 140, 104, 62, P47_TEX_WOOD, 0},
    // Wegweiser-Stele LAB-Hofzufahrt (5,-68): Sockel, Pfosten,
    // Kopf-Leuchtkasten, Pfeiltafel
    {P47_KIND_STELE, P47_PART_STELE_BASE, 5.00f, -68.00f, 0.090f, 0.450f, 0.450f, 0.090f, 70, 72, 76, P47_TEX_STONE, 0},
    {P47_KIND_STELE, P47_PART_STELE_POST, 5.00f, -68.00f, 1.290f, 0.140f, 0.140f, 1.110f, 46, 49, 53, P47_TEX_METAL, 0},
    {P47_KIND_STELE, P47_PART_STELE_HEAD, 5.00f, -68.00f, 2.675f, 0.340f, 0.200f, 0.275f, 255, 202, 122, P47_TEX_FLAT, 1},
    {P47_KIND_STELE, P47_PART_STELE_PLATE, 5.00f, -68.19f, 2.125f, 0.550f, 0.045f, 0.175f, 232, 234, 230, P47_TEX_FLAT, 0},
    // Wegweiser-Stele Dorfmitte-Nordweg (30,-17): Pfosten,
    // Kopf-Leuchtkasten, Pfeiltafel (ohne Sockel)
    {P47_KIND_STELE, P47_PART_STELE_POST, 30.00f, -17.00f, 1.200f, 0.140f, 0.140f, 1.200f, 46, 49, 53, P47_TEX_METAL, 0},
    {P47_KIND_STELE, P47_PART_STELE_HEAD, 30.00f, -17.00f, 2.675f, 0.340f, 0.200f, 0.275f, 255, 202, 122, P47_TEX_FLAT, 1},
    {P47_KIND_STELE, P47_PART_STELE_PLATE, 30.00f, -17.19f, 2.125f, 0.550f, 0.045f, 0.175f, 232, 234, 230, P47_TEX_FLAT, 0},
    // Wegweiser-Stele Bahnhofszufahrt (1080,-450): mit Sockel
    {P47_KIND_STELE, P47_PART_STELE_BASE, 1080.00f, -450.00f, 0.090f, 0.450f, 0.450f, 0.090f, 70, 72, 76, P47_TEX_STONE, 0},
    {P47_KIND_STELE, P47_PART_STELE_POST, 1080.00f, -450.00f, 1.290f, 0.140f, 0.140f, 1.110f, 46, 49, 53, P47_TEX_METAL, 0},
    {P47_KIND_STELE, P47_PART_STELE_HEAD, 1080.00f, -450.00f, 2.675f, 0.340f, 0.200f, 0.275f, 255, 202, 122, P47_TEX_FLAT, 1},
    {P47_KIND_STELE, P47_PART_STELE_PLATE, 1080.00f, -450.19f, 2.125f, 0.550f, 0.045f, 0.175f, 232, 234, 230, P47_TEX_FLAT, 0},
    // Wegweiser-Stele Kanalweg (1261,-702): ohne Sockel
    {P47_KIND_STELE, P47_PART_STELE_POST, 1261.00f, -702.00f, 1.200f, 0.140f, 0.140f, 1.200f, 46, 49, 53, P47_TEX_METAL, 0},
    {P47_KIND_STELE, P47_PART_STELE_HEAD, 1261.00f, -702.00f, 2.675f, 0.340f, 0.200f, 0.275f, 255, 202, 122, P47_TEX_FLAT, 1},
    {P47_KIND_STELE, P47_PART_STELE_PLATE, 1261.00f, -702.19f, 2.125f, 0.550f, 0.045f, 0.175f, 232, 234, 230, P47_TEX_FLAT, 0}
};

// Host-Rueckruf (siehe Kopf). ctx wird unveraendert durchgereicht.
typedef int (*P47AddBoxFn)(void *ctx, float cx, float cy, float cz,
                           float hx, float hy, float hz,
                           int r, int g, int b, int texId, int glow);

struct P47Host {
    P47AddBoxFn addBox;
    void *ctx;
};

// Laufzustand: gebaute Box-Indizes je Tabelleneintrag (-1 = keine
// Box abgelehnt) plus ehrliche Zaehler fuer Test und Diagnose.
struct P47State {
    int built;
    int boxIdx[P47_BOX_COUNT];
    int builtBoxes;
};

static inline int p47BoxCount(void) {
    return P47_BOX_COUNT;
}

// Standort und Masse einer Tabellenbox lesen (1 = ok, 0 = falsch).
static inline int p47BoxDef(int idx, const P47Def **out) {
    if (idx < 0 || idx >= P47_BOX_COUNT) return 0;
    if (out == NULL) return 0;
    *out = &kP47Props[idx];
    return 1;
}

// Zustand nullen (Box-Indizes zuruecksetzen).
static inline void p47Reset(P47State *st) {
    int i;
    if (st == NULL) return;
    st->built = 0;
    for (i = 0; i < P47_BOX_COUNT; i++) st->boxIdx[i] = -1;
    st->builtBoxes = 0;
}

// Alle 46 Boxen einmalig an den Host melden: genau ein addBox je
// Tabelleneintrag, keine Wandkollisionen, kein Tick.
// Rueckgabe ist die Zahl erfolgreich gebuchter Boxen (0 ohne
// Zustand oder Host). Der Host muss VOR dem Spieler-Block
// aufgerufen werden, damit die Boxen statisch im Grid landen.
static inline int p47Build(P47State *st, P47Host *host) {
    int i;
    int built = 0;
    if (st == NULL) return 0;
    p47Reset(st);
    if (host == NULL || host->addBox == NULL) return 0;
    for (i = 0; i < P47_BOX_COUNT; i++) {
        const P47Def *d = &kP47Props[i];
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

#endif // GTA_PS2_GFX_TRADE_TOTEMS_P47_H
