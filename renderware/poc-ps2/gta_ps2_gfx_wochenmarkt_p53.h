// Heseper Wochenmarkt am Dorfplatz: zwei Holz-Marktstaende, ein
// Dorf-Brunnentrog mit Sandstein-Saeule, ein beleuchteter
// Gemeinde-Schaukasten und sechs Granit-Poller
// (PS2 AAA Grafik-Pfeiler 53, 1:1-Massstab): Stand A "OBST &
// GEMUESE" mit rot-weisser Markise auf der freien Wiesenflaeche
// noerdlich des Dorfplatzes, Stand B "BAECKER & KAESE" mit
// blau-weisser Markise spiegelbildlich versetzt am Ostteil
// desselben Marktplatz-Streifens, dazwischen der gefasste
// Naturstein-Brunnentrog am Nordrand des Dorfplatzes, der
// verglaste Schaukasten am suedlichen Marktplatz-Rand vor dem
// Gartenweg und die Poller-Reihe entlang eben dieses Randes
// (Ursprung (0,0) = Hallenmittelpunkt, x Ost, y Nord;
// Spieler 1,75 m).
// Reines C++98 (ee-g++ 3.2.3), kein Heap, kein STL, keine
// Laufzeit-Trig: nur eine const-Tabelle und Host-Rueckrufe.
//
// Budget (50-FPS-Garantie): genau 46 statische Boxen
// (P53_BOX_COUNT = 46), 0 neue Wandkollisionen. Der Boot-Hook
// laeuft im Weltaufbau VOR dem Spieler-Block, also landen alle
// Boxen im statischen Bereich (< playerCpuStart) im
// gta_far_render-Grid: 0 Laufzeit-CPU-Kosten pro Bild, kein Tick,
// keine Updates, keine neuen Texturen im VRAM.
//
// Bestandteile (46 Boxen):
//   Gruppe A (12): Holzstand A "OBST & GEMUESE" (Mitte
//     (-12,50,-16,80), Grundriss 3,60 m x 2,40 m, Front nach
//     Sueden zum Dorfplatz): Thekenkorpus (0..0,86 m) mit
//     Thekenplatte (OK exakt 0,92 m, huefthoch zum 1,75-m-
//     Spieler), Rueckwand bis 2,35 m, vier Eckpfosten bis
//     2,65 m, gestuftes Markisendach (Hauptplatte rot
//     2,65..2,80 m mit weissem Frontband, Oberstufe bis
//     2,95 m) und zwei Obstkisten auf der Theke (westlich
//     orange, oestlich gruen, Unterkante auf der Platte
//     bei 0,92 m).
//   Gruppe B (12): Holzstand B "BAECKER & KAESE" (Mitte
//     (8,00,-16,90), Grundriss 3,60 m x 2,40 m, Front nach
//     Sueden): exakt dieselbe Bauweise wie Stand A, zur
//     Marktplatz-Mitte bei x = -2,25 spiegelbildlich
//     versetzt (Kisten gespiegelt: westlich Brot, oestlich
//     Kaese) und um 0,10 m nach Norden versetzt. Theke OK
//     0,92 m, Rueckwand 2,35 m, Pfosten bis 2,65 m,
//     blau-weisses Markisendach 2,65..2,95 m.
//   Gruppe C (10): Dorf-Brunnentrog mit Sandstein-Saeule am
//     Nordrand des Dorfplatzes (Mitte (-5,20,-16,40)):
//     gefasster Naturstein-Trog (Aussenmass 2,60 m x 1,20 m,
//     Wande 0..0,78 m) mit schimmernder Wasserflaeche bei
//     z = 0,68 m, Sandstein-Saeule in der Trogmitte
//     (0..2,45 m) mit Saeulenkapitael, zwei Messing-
//     Auslaeufen nach Sued und Nord (z 1,30..1,42 m, ueber
//     dem Trog) und Bekroenungskugel-Aufsatz bis 2,62 m.
//   Gruppe D (6): Gemeinde-Aushangkasten an der Suedseite
//     des Marktplatz-Streifens (Mitte (14,00,-18,95), Front
//     nach Sueden zum Gartenweg): zwei anthrazitfarbene
//     Stahlpfosten (0..2,55 m), verglaster Schaukasten
//     (1,05..2,20 m) mit warm beleuchteter Info-Rueckwand
//     (glow = 1, fuer Nacht-Sichtbarkeit), Unterbau und
//     wetterfestes Pultdach darueber (2,42..2,65 m).
//   Gruppe E (6): sechs Heseper Granit-Poller mit hellem
//     Kopfband (je 1 Box, 0..1,05 m, huefthoch zum 1,75-m-
//     Spieler) entlang des Marktplatz-Suedrandes bei
//     y = -19,55 m: x = -15,50 / -13,00 / -10,50 / -8,50 /
//     -5,50 / -4,60. Die Luecke am Infokiosk (x -7,95..-6,05)
//     und das Ostende sind durch Bestand vorgegeben (Kiosk-
//     Sockel, Nordost-Bank und Torweg-Hecke am Beckenrand,
//     siehe Freiraum-Garantien).
//
// Freiraum-Garantien (die Pruefung belegt sie exakt nach):
// Der Marktplatz-Streifen liegt auf der freien Wiese noerdlich
// des Dorfplatzes ("platz" (-5,-21,5), Platte x [-8..-2],
// y [-24,75..-18,25]), zwischen dem Gartenweg der Nordreihe
// (y [-21,4..-19,8]) und der Ringstrassen-Bebauung (Suedkante
// y = -14,8). Alle Boxen halten mindestens 3,0 m Abstand zu
// jeder Fahrbahn-Mittellinie der echten Strassen (Hauptstrasse
// y = -32, Ringstrasse "Im Rehhagen" y = -16,5 mit den
// Segmentenden bei x = -28 und x = 28, Ring-Verbindungen
// x = -30 und x = 38, Torweg x [-1,8..1,8] und alle Segmente
// der 1:1-Karte); kleinster gemessener Wert liegt ueber 12 m
// (Hauptstrasse) bzw. ueber 13 m (Ringstrassen-Enden), die
// Poller-Reihe haelt ueber 12 m zur Hauptstrassen-Mitte.
// Kein Fussabdruck betritt Fahrbahn, Gehweg, Ringstrasse,
// Gartenweg oder Torweg; der LAB-Korridor (x [-2..2]) und die
// Torweg-Seitenhecken (x = +/-3,2, y [-27..-15]) bleiben frei
// (kleinster Abstand Trog-Ostende zur Westhecke 0,53 m, Poller
// zur Hecke 1,09 m, Ostpoller zur Nordost-Bank 0,31 m). Alle
// 46 Boxen sind 3D-disjunkt zu allen
// Dorfgebaeuden einschliesslich Aussenring, zum bestehenden
// Brunnenbecken des Dorfplatzes (x [-6,7..-3,3],
// y [-23,2..-19,8]), zur Cafe-Terrasse und zum Infokiosk des
// Dorfkern-Bausatzes (Kiosk-Sockel x [-7,95..-6,05],
// y [-19,6..-18,6]), zur Baeckerei-Pergola westlich des
// Platzes (Mitte (-18,-17,5), Ostkante x = -15,7), zum
// Nahversorger-Vorplatz mit Einkaufswagen-Unterstand, zum
// Tankstellen-LED-Preismast (26,5,-18,5), zu den geparkten
// Autos an den Ringstrassen und zu allen Tuerkorridoren.
// Kleinste Nachbarschafts-Abstaende: Stand A zur Pergola
// 1,25 m (Dachkante), Trog zur Blumen-Pyramide noerdlich des
// Kiosks 0,35 m in y, Schaukasten zu Stand B ueber 3,0 m,
// Poller zum Kiosk-Sockel und zum Brunnenbecken je ueber
// 0,4 m bzw. 0,11 m in y am Becken-Nordrand.
//
// Host-Vertrag wie bei gta_ps2_gfx_streetlife_p19.h:
// addBox meldet eine achsparallele Box (Mitte cx,cy,cz,
// Halbmase hx,hy,hz, reine Farbe r,g,b, Textur texId wie
// TEX_* in main_ps2.cpp, glow 1 = Leuchtflaeche) und gibt den
// stabilen Box-Index zurueck oder -1. Empfohlener Adapter:
// appendCpuBox plus texTop/texSide/glow setzen. Alle 46 Boxen
// sind achsparallele Literale (0 Laufzeit-Trig).
#ifndef GTA_PS2_GFX_WOCHENMARKT_P53_H
#define GTA_PS2_GFX_WOCHENMARKT_P53_H

#include <stddef.h>

#define P53_BOX_COUNT 46
#define P53_STAND_A_BOXES 12
#define P53_STAND_B_BOXES 12
#define P53_WELL_BOXES 10
#define P53_CASE_BOXES 6
#define P53_BOLLARD_BOXES 6
#define P53_STAND_COUNT 2
#define P53_BOLLARD_COUNT 6

// Arten der Tabelle (nur Doku, Zaehlung und Vorschau).
#define P53_KIND_STAND_A 0
#define P53_KIND_STAND_B 1
#define P53_KIND_WELL 2
#define P53_KIND_CASE 3
#define P53_KIND_BOLLARD 4

// Teile je Art (part-Feld der Tabelle).
#define P53_PART_COUNTER 0       // Stand: Thekenkorpus
#define P53_PART_COUNTER_TOP 1   // Stand: Thekenplatte (OK 0,92)
#define P53_PART_BACK_WALL 2     // Stand: Rueckwand (bis 2,35)
#define P53_PART_POST 3          // Stand: Eckpfosten (4x, bis 2,65)
#define P53_PART_AWNING 4        // Stand: Markisen-Hauptplatte
#define P53_PART_AWNING_FRONT 5  // Stand: Markisen-Frontband weiss
#define P53_PART_AWNING_TOP 6    // Stand: Markisen-Oberstufe
#define P53_PART_CRATE 7         // Stand: Kiste auf der Theke (2x)
#define P53_PART_TROUGH_WALL 0   // Brunnen: Trogwand (4x, bis 0,78)
#define P53_PART_WATER 1         // Brunnen: Wasserflaeche (z = 0,68)
#define P53_PART_COLUMN 2        // Brunnen: Sandstein-Saeule (bis 2,45)
#define P53_PART_SPOUT 3         // Brunnen: Messing-Auslauf (2x)
#define P53_PART_CAPITAL 4       // Brunnen: Saeulenkapitael
#define P53_PART_CROWN 5         // Brunnen: Bekroenung (bis 2,62)
#define P53_PART_CASE_POST 0     // Schaukasten: Stahlpfosten (2x)
#define P53_PART_CASE_GLASS 1    // Schaukasten: verglaste Front
#define P53_PART_CASE_BACK 2     // Schaukasten: Info-Rueckwand (glow)
#define P53_PART_CASE_BASE 3     // Schaukasten: Unterbau
#define P53_PART_CASE_ROOF 4     // Schaukasten: Pultdach (2,42..2,65)
#define P53_PART_BOLLARD 0       // Poller: Granitkoerper (1x je Poller)

// Texturen wie TEX_* in main_ps2.cpp (0 Stein, 3 Holz, 4 Dach,
// 9 Metall, -1 = reine Farbe).
#define P53_TEX_STONE 0
#define P53_TEX_WOOD 3
#define P53_TEX_ROOF 4
#define P53_TEX_METAL 9
#define P53_TEX_FLAT (-1)

struct P53Def {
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

// Die 46 Wochenmarkt-Boxen in Baufolge (Meter, Ursprung
// Hallenmitte). Die Pruefung vergleicht diese Tabelle
// zeilengenau mit dem Kompilat.
static const P53Def kP53Wochenmarkt[P53_BOX_COUNT] = {
    // Gruppe A: Stand A "OBST & GEMUESE" (-12,50,-16,80),
    // Theke OK 0,92, Rueckwand 2,35, Pfosten 2,65, Dach 2,95
    {P53_KIND_STAND_A, P53_PART_COUNTER, -12.50f, -17.65f, 0.43f, 1.80f, 0.35f, 0.43f, 150, 115, 75, P53_TEX_WOOD, 0},
    {P53_KIND_STAND_A, P53_PART_COUNTER_TOP, -12.50f, -17.65f, 0.89f, 1.86f, 0.41f, 0.03f, 178, 140, 95, P53_TEX_WOOD, 0},
    {P53_KIND_STAND_A, P53_PART_BACK_WALL, -12.50f, -15.66f, 1.175f, 1.80f, 0.06f, 1.175f, 140, 108, 68, P53_TEX_WOOD, 0},
    {P53_KIND_STAND_A, P53_PART_POST, -14.23f, -17.93f, 1.325f, 0.07f, 0.07f, 1.325f, 110, 82, 50, P53_TEX_WOOD, 0},
    {P53_KIND_STAND_A, P53_PART_POST, -10.77f, -17.93f, 1.325f, 0.07f, 0.07f, 1.325f, 110, 82, 50, P53_TEX_WOOD, 0},
    {P53_KIND_STAND_A, P53_PART_POST, -14.23f, -15.67f, 1.325f, 0.07f, 0.07f, 1.325f, 110, 82, 50, P53_TEX_WOOD, 0},
    {P53_KIND_STAND_A, P53_PART_POST, -10.77f, -15.67f, 1.325f, 0.07f, 0.07f, 1.325f, 110, 82, 50, P53_TEX_WOOD, 0},
    {P53_KIND_STAND_A, P53_PART_AWNING, -12.50f, -16.80f, 2.725f, 1.95f, 1.35f, 0.075f, 178, 44, 40, P53_TEX_FLAT, 0},
    {P53_KIND_STAND_A, P53_PART_AWNING_FRONT, -12.50f, -18.05f, 2.725f, 1.95f, 0.10f, 0.075f, 242, 240, 232, P53_TEX_FLAT, 0},
    {P53_KIND_STAND_A, P53_PART_AWNING_TOP, -12.50f, -16.80f, 2.875f, 1.55f, 1.05f, 0.075f, 196, 64, 54, P53_TEX_FLAT, 0},
    {P53_KIND_STAND_A, P53_PART_CRATE, -13.40f, -17.65f, 1.08f, 0.42f, 0.32f, 0.16f, 214, 120, 38, P53_TEX_WOOD, 0},
    {P53_KIND_STAND_A, P53_PART_CRATE, -11.60f, -17.65f, 1.08f, 0.42f, 0.32f, 0.16f, 122, 178, 72, P53_TEX_WOOD, 0},
    // Gruppe B: Stand B "BAECKER & KAESE" (8,00,-16,90),
    // Spiegelbild zu A an x = -2,25, blau-weisse Markise
    {P53_KIND_STAND_B, P53_PART_COUNTER, 8.00f, -17.75f, 0.43f, 1.80f, 0.35f, 0.43f, 150, 115, 75, P53_TEX_WOOD, 0},
    {P53_KIND_STAND_B, P53_PART_COUNTER_TOP, 8.00f, -17.75f, 0.89f, 1.86f, 0.41f, 0.03f, 178, 140, 95, P53_TEX_WOOD, 0},
    {P53_KIND_STAND_B, P53_PART_BACK_WALL, 8.00f, -15.76f, 1.175f, 1.80f, 0.06f, 1.175f, 140, 108, 68, P53_TEX_WOOD, 0},
    {P53_KIND_STAND_B, P53_PART_POST, 6.27f, -18.03f, 1.325f, 0.07f, 0.07f, 1.325f, 110, 82, 50, P53_TEX_WOOD, 0},
    {P53_KIND_STAND_B, P53_PART_POST, 9.73f, -18.03f, 1.325f, 0.07f, 0.07f, 1.325f, 110, 82, 50, P53_TEX_WOOD, 0},
    {P53_KIND_STAND_B, P53_PART_POST, 6.27f, -15.77f, 1.325f, 0.07f, 0.07f, 1.325f, 110, 82, 50, P53_TEX_WOOD, 0},
    {P53_KIND_STAND_B, P53_PART_POST, 9.73f, -15.77f, 1.325f, 0.07f, 0.07f, 1.325f, 110, 82, 50, P53_TEX_WOOD, 0},
    {P53_KIND_STAND_B, P53_PART_AWNING, 8.00f, -16.90f, 2.725f, 1.95f, 1.35f, 0.075f, 44, 92, 172, P53_TEX_FLAT, 0},
    {P53_KIND_STAND_B, P53_PART_AWNING_FRONT, 8.00f, -18.15f, 2.725f, 1.95f, 0.10f, 0.075f, 242, 240, 232, P53_TEX_FLAT, 0},
    {P53_KIND_STAND_B, P53_PART_AWNING_TOP, 8.00f, -16.90f, 2.875f, 1.55f, 1.05f, 0.075f, 70, 118, 196, P53_TEX_FLAT, 0},
    {P53_KIND_STAND_B, P53_PART_CRATE, 7.10f, -17.75f, 1.08f, 0.42f, 0.32f, 0.16f, 198, 150, 88, P53_TEX_WOOD, 0},
    {P53_KIND_STAND_B, P53_PART_CRATE, 8.90f, -17.75f, 1.08f, 0.42f, 0.32f, 0.16f, 242, 206, 96, P53_TEX_WOOD, 0},
    // Gruppe C: Brunnentrog mit Saeule (-5,20,-16,40),
    // Trog 0..0,78, Wasser z = 0,68, Saeule 2,45, Krone 2,62
    {P53_KIND_WELL, P53_PART_TROUGH_WALL, -5.20f, -13.11f, 0.39f, 1.30f, 0.09f, 0.39f, 158, 154, 142, P53_TEX_STONE, 0},
    {P53_KIND_WELL, P53_PART_TROUGH_WALL, -5.20f, -12.09f, 0.39f, 1.30f, 0.09f, 0.39f, 158, 154, 142, P53_TEX_STONE, 0},
    {P53_KIND_WELL, P53_PART_TROUGH_WALL, -6.41f, -12.60f, 0.39f, 0.09f, 0.42f, 0.39f, 158, 154, 142, P53_TEX_STONE, 0},
    {P53_KIND_WELL, P53_PART_TROUGH_WALL, -3.99f, -12.60f, 0.39f, 0.09f, 0.42f, 0.39f, 158, 154, 142, P53_TEX_STONE, 0},
    {P53_KIND_WELL, P53_PART_WATER, -5.20f, -12.60f, 0.68f, 1.12f, 0.42f, 0.02f, 92, 168, 204, P53_TEX_FLAT, 1},
    {P53_KIND_WELL, P53_PART_COLUMN, -5.20f, -12.60f, 1.225f, 0.16f, 0.16f, 1.225f, 172, 168, 156, P53_TEX_STONE, 0},
    {P53_KIND_WELL, P53_PART_SPOUT, -5.20f, -12.88f, 1.36f, 0.05f, 0.275f, 0.06f, 184, 142, 62, P53_TEX_METAL, 0},
    {P53_KIND_WELL, P53_PART_SPOUT, -5.20f, -12.32f, 1.36f, 0.05f, 0.275f, 0.06f, 184, 142, 62, P53_TEX_METAL, 0},
    {P53_KIND_WELL, P53_PART_CAPITAL, -5.20f, -12.60f, 2.365f, 0.23f, 0.23f, 0.085f, 140, 136, 126, P53_TEX_STONE, 0},
    {P53_KIND_WELL, P53_PART_CROWN, -5.20f, -12.60f, 2.535f, 0.20f, 0.20f, 0.085f, 186, 152, 96, P53_TEX_STONE, 0},
    // Gruppe D: Gemeinde-Schaukasten (14,00,-18,95),
    // Pfosten 2,55, Kasten 1,05..2,20 (glow), Pultdach 2,42..2,65
    {P53_KIND_CASE, P53_PART_CASE_POST, 13.17f, -18.95f, 1.275f, 0.07f, 0.07f, 1.275f, 48, 52, 58, P53_TEX_METAL, 0},
    {P53_KIND_CASE, P53_PART_CASE_POST, 14.83f, -18.95f, 1.275f, 0.07f, 0.07f, 1.275f, 48, 52, 58, P53_TEX_METAL, 0},
    {P53_KIND_CASE, P53_PART_CASE_BACK, 14.00f, -18.78f, 1.625f, 0.76f, 0.04f, 0.575f, 255, 232, 182, P53_TEX_FLAT, 1},
    {P53_KIND_CASE, P53_PART_CASE_GLASS, 14.00f, -19.17f, 1.625f, 0.76f, 0.03f, 0.575f, 168, 198, 214, P53_TEX_FLAT, 0},
    {P53_KIND_CASE, P53_PART_CASE_BASE, 14.00f, -18.95f, 0.80f, 0.83f, 0.21f, 0.25f, 58, 62, 68, P53_TEX_METAL, 0},
    {P53_KIND_CASE, P53_PART_CASE_ROOF, 14.00f, -18.95f, 2.535f, 0.98f, 0.34f, 0.115f, 66, 60, 56, P53_TEX_ROOF, 0},
    // Gruppe E: Granit-Poller am Marktplatz-Rand (y = -19,55),
    // je 0..1,05 m; Luecke am Infokiosk (x -7,95..-6,05)
    {P53_KIND_BOLLARD, P53_PART_BOLLARD, -15.50f, -19.55f, 0.525f, 0.14f, 0.14f, 0.525f, 132, 130, 124, P53_TEX_STONE, 0},
    {P53_KIND_BOLLARD, P53_PART_BOLLARD, -13.00f, -19.55f, 0.525f, 0.14f, 0.14f, 0.525f, 132, 130, 124, P53_TEX_STONE, 0},
    {P53_KIND_BOLLARD, P53_PART_BOLLARD, -10.50f, -19.55f, 0.525f, 0.14f, 0.14f, 0.525f, 132, 130, 124, P53_TEX_STONE, 0},
    {P53_KIND_BOLLARD, P53_PART_BOLLARD, -8.50f, -19.55f, 0.525f, 0.14f, 0.14f, 0.525f, 132, 130, 124, P53_TEX_STONE, 0},
    {P53_KIND_BOLLARD, P53_PART_BOLLARD, -5.50f, -19.55f, 0.525f, 0.14f, 0.14f, 0.525f, 132, 130, 124, P53_TEX_STONE, 0},
    {P53_KIND_BOLLARD, P53_PART_BOLLARD, -4.60f, -19.55f, 0.525f, 0.14f, 0.14f, 0.525f, 132, 130, 124, P53_TEX_STONE, 0}
};

// Host-Rueckruf (siehe Kopf). ctx wird unveraendert durchgereicht.
typedef int (*P53AddBoxFn)(void *ctx, float cx, float cy, float cz,
                           float hx, float hy, float hz,
                           int r, int g, int b, int texId, int glow);

struct P53Host {
    P53AddBoxFn addBox;
    void *ctx;
};

// Laufzustand: gebaute Box-Indizes je Tabelleneintrag (-1 =
// keine Box abgelehnt) plus ehrliche Zaehler fuer Test und
// Diagnose.
struct P53State {
    int built;
    int boxIdx[P53_BOX_COUNT];
    int builtBoxes;
};

static inline int p53BoxCount(void) {
    return P53_BOX_COUNT;
}

// Standort und Masse einer Tabellenbox lesen (1 = ok, 0 = falsch).
static inline int p53BoxDef(int idx, const P53Def **out) {
    if (idx < 0 || idx >= P53_BOX_COUNT) return 0;
    if (out == NULL) return 0;
    *out = &kP53Wochenmarkt[idx];
    return 1;
}

// Zustand nullen (Box-Indizes zuruecksetzen).
static inline void p53Reset(P53State *st) {
    int i;
    if (st == NULL) return;
    st->built = 0;
    for (i = 0; i < P53_BOX_COUNT; i++) st->boxIdx[i] = -1;
    st->builtBoxes = 0;
}

// Alle 46 Wochenmarkt-Boxen einmalig an den Host melden: genau
// ein addBox je Tabelleneintrag, keine Wandkollisionen, kein
// Tick. Rueckgabe ist die Zahl erfolgreich gebuchter Boxen
// (0 ohne Zustand oder Host). Der Host muss VOR dem Spieler-
// Block aufgerufen werden, damit die Boxen statisch im Grid
// landen.
static inline int p53Build(P53State *st, P53Host *host) {
    int i;
    int built = 0;
    if (st == NULL) return 0;
    p53Reset(st);
    if (host == NULL || host->addBox == NULL) return 0;
    for (i = 0; i < P53_BOX_COUNT; i++) {
        const P53Def *d = &kP53Wochenmarkt[i];
        int idx = host->addBox(host->ctx, d->x, d->y, d->cz,
                               d->hx, d->hy, d->hz,
                               d->r, d->g, d->b, d->texId, d->glow);
        st->boxIdx[i] = idx;
        if (idx >= 0) built++;
    }
    st->built = built;
    st->builtBoxes = built;
    return built;
}

#endif // GTA_PS2_GFX_WOCHENMARKT_P53_H
