// Stichkanal-Holzanleger, Dorf-Biergarten mit Lichterketten,
// Parkpavillon mit Spielplatz und drei Litfasssaeulen
// (PS2 AAA Grafik-Pfeiler 40) fuer die 1:1-Welt
// Bramsche-Hesepe (1600 m x 1600 m, Ursprung (0,0) =
// Hallenmittelpunkt, x Ost, y Nord).
// Reines C++98 (ee-g++ 3.2.3), kein Heap, kein STL: nur eine
// feste Tabelle und ein Host-Rueckruf. Alle Winkel sind
// Literale; das Modul braucht zur Bauzeit keine
// Laufzeit-Trigonometrie.
//
// Budget (50-FPS-Garantie): exakt 48 statische Boxen.
// Der Boot-Hook laeuft beim Weltaufbau VOR dem
// Spieler-Block, also landen alle Boxen im statischen
// Bereich (< playerCpuStart) im gta_far_render-Grid: 0
// Laufzeit-CPU-Kosten pro Bild, kein Tick, keine Updates,
// 0 neue Wandkollisionen.
//
// Gruppe A (11 Boxen): Stichkanal-Holzanleger am freien
// Westufer bei y = -500 (Kanalmitte x = 1295 aus
// hesepe_real_data.h, Strassentyp 6, 18 m breit, Westkante
// x = 1286). Das 12 m lange Holzsteg-Deck (TEX_WOOD,
// Oberkante 0,62 m) reicht 4 m in das Wasser und liegt auf
// zwei Pfahlreihen; Uferbalken an der Landseite, vier
// anthrazite Festmacherpoller auf dem Deck (Oberkante
// 1,08 m), roter Rettungsring an einem Pfosten (Ringmitte
// 1,42 m) und ein blau-weisses Wasserstrassen-
// Kilometerschild (0..1,60 m) an der Landseite. Die
// Schleusenstelle im Sueden (y = -925) ist 425 m entfernt,
// die naechste Kanalbruecke ueber 490 m.
// Gruppe B (15 Boxen): Dorf-Biergarten auf freiem
// Gartengrundstueck suedlich des LAB-/Dorfkerns (100,-140):
// vier Holzpfosten (0..3,01 m), zwei Pergola-Traeger mit
// Mitte z = 3,10 m (Oberkante 3,19 m) und drei warme
// Lichterketten-Segmente (glow = 1, Mitte z = 2,95 m)
// darunter. Zwei Biertisch-Garnituren mit Tischblock
// (Oberkante 0,74 m) und je zwei Bankbloecken (Oberkante
// 0,46 m) stehen unter der Pergola.
// Gruppe C (13 Boxen): Park auf ruhiger Dorfwiese (350,100):
// Pavillon mit vier Stuetzen (0..2,60 m) und zweistufigem
// Spitzdach bis z = 3,20 m, 2,75 m hohes Holz-
// Schaukelgeruest (zwei Pfosten, Querbalken 2,61..2,75 m,
// zwei Ketten, Sitz bei 0,63..0,70 m) und rote Kinder-
// Rutsche (Neigung -28 Grad, Oberende am Schaukelpfosten,
// Unterende 0,11 m ueber dem Boden).
// Gruppe D (9 Boxen = 3 x 3): drei klassische deutsche
// Litfasssaeulen (3,30 m hoch) an freien Platz- und
// Gehwegraendern im Dorf: Steinsockel (0..0,40 m), bunt
// beklebte Plakatsaeule (0,40..2,85 m, je Saeule eine
// andere Plakatfarbe) und gruenes Kupfer-Kuppeldach
// (2,85..3,30 m). Saeule 1 an der B68 im Ortskern-West
// (842,-48), Saeule 2 im Ortskern-Ost (1070,-66), Saeule 3
// am Rehhagenweg (186,92).
//
// Freiraum-Garantien (die Pruefung belegt sie exakt nach):
// alle Mitten und Ecken der Gruppen B, C und D bleiben
// mindestens 4,5 m von jeder Fahrbahn-Mittellinie der 154
// echten Segmente aus hesepe_real_data.h entfernt (Gruppe
// A darf die Kanalachse Typ 6 im Wasser beruehren, alle
// anderen Segmente bleiben ueber 120 m entfernt); alle
// Boxen sind 3D-disjunkt zu allen 219 Gebaeuden der
// 1:1-Daten, zur LAB-Halle und zum Bulli-Start sowie zu
// allen Bestandsboxen der uebrigen Grafik-Module. Die
// Litfasssaeulen halten ihre Tuerachsen und alle
// Zebrastreifen der Hauptstrasse frei.
//
// Host-Vertrag wie bei den Schwester-Modulen: addBox
// meldet eine Box mit Mittelpunkt (cx, cy, cz), Halbmassen
// (hx, hy, hz), Gierwinkel yawDeg und Neigung pitchDeg in
// Grad (0 = achsparallel; die Rutsche traegt -28), Textur
// texId wie TEX_* in main_ps2.cpp (-1 = reine Farbe),
// reine Farbe r,g,b und glow 1 = Leuchtflaeche. Rueckgabe
// ist der stabile Box-Index oder -1. Empfohlener Adapter:
// appendCpuBox mit den aus yawDeg/pitchDeg gebildeten
// Einheitsachsen plus texTop/texSide/glow setzen.
#ifndef GTA_PS2_GFX_BIERGARTEN_PARK_P40_H
#define GTA_PS2_GFX_BIERGARTEN_PARK_P40_H

#include <stddef.h>

#define P40_BOX_COUNT 48
#define P40_ANLEGER_BOXES 11
#define P40_BIERGARTEN_BOXES 15
#define P40_PARK_BOXES 13
#define P40_LITFASS_BOXES 9

// Gruppen der Tabelle (nur Doku, Zaehlung und Vorschau).
#define P40_KIND_ANLEGER 0
#define P40_KIND_BIERGARTEN 1
#define P40_KIND_PARK 2
#define P40_KIND_LITFASS 3

// Teile je Gruppe (part-Feld der Tabelle).
#define P40_PART_DECK 0      // Anleger: Holzsteg-Deck
#define P40_PART_PILE 1      // Anleger: Pfahlreihe unter dem Deck
#define P40_PART_BEAM 2      // Anleger: Uferbalken an der Landseite
#define P40_PART_BOLLARD 3   // Anleger: Festmacherpoller (anthrazit)
#define P40_PART_POST 4      // Anleger: Rettungsring-Pfosten
#define P40_PART_RING 5      // Anleger: roter Rettungsring
#define P40_PART_SIGN 6      // Anleger: Kilometerschild blau-weiss
#define P40_PART_GPOST 0     // Biergarten: Holzpfosten der Pergola
#define P40_PART_GBEAM 1     // Biergarten: Pergola-Traeger (Mitte 3,10 m)
#define P40_PART_GLIGHT 2    // Biergarten: Lichterkette (Mitte 2,95 m, glow)
#define P40_PART_GTABLE 3    // Biergarten: Biertisch-Block
#define P40_PART_GBENCH 4    // Biergarten: Bank-Block
#define P40_PART_COL 0       // Park: Pavillon-Stuetze
#define P40_PART_ROOF 1      // Park: Pavillon-Dachstufe (Spitze 3,20 m)
#define P40_PART_SWPOST 2    // Park: Schaukelpfosten (2,75 m)
#define P40_PART_SWBEAM 3    // Park: Schaukel-Querbalken
#define P40_PART_CHAIN 4     // Park: Schaukelkette
#define P40_PART_SEAT 5      // Park: Schaukelsitz
#define P40_PART_SLIDE 6     // Park: Kinder-Rutsche (Neigung -28 Grad)
#define P40_PART_BASE 0      // Litfasssaeule: Steinsockel
#define P40_PART_COLUMN 1    // Litfasssaeule: Plakatsaeule (0,40..2,85 m)
#define P40_PART_DOME 2      // Litfasssaeule: Kupfer-Kuppeldach (bis 3,30 m)

// Texturen wie TEX_* in main_ps2.cpp (-1 = reine Farbe).
#define P40_TEX_FLAT (-1)
#define P40_TEX_STONE 0
#define P40_TEX_WOOD 3
#define P40_TEX_ROOF 4
#define P40_TEX_METAL 9

// Bauhoehen der Tabelle (nur Doku; die Pruefung liest die
// Tabelle selbst, nicht diese Makros).
#define P40_PERGOLA_BEAM_Z 3.10f
#define P40_PERGOLA_TOP_Z 3.19f
#define P40_PAVILLON_TOP_Z 3.20f
#define P40_SWING_TOP_Z 2.75f
#define P40_LITFASS_TOP_Z 3.30f
#define P40_SLIDE_PITCH_DEG (-28.0f)

struct P40Def {
    int kind;
    int part;
    float x;
    float y;
    float cz;
    float hx;
    float hy;
    float hz;
    float yawDeg;
    float pitchDeg;
    int r;
    int g;
    int b;
    int texId;
    int glow;
};

// Die 48 Boxen in Baufolge (Meter, Ursprung Hallenmitte).
// Jede Gruppe haelt ihre Bauart-Reihenfolge ein; die
// Pruefung vergleicht diese Tabelle zeilengenau mit dem
// Kompilat.
static const P40Def kP40Props[P40_BOX_COUNT] = {
    // Gruppe A: Stichkanal-Holzanleger, Westufer (y = -500)
    {P40_KIND_ANLEGER, P40_PART_DECK, 1284.00f, -500.00f, 0.550f, 6.00f, 1.40f, 0.070f, 0.0f, 0.0f, 138, 104, 66, P40_TEX_WOOD, 0},
    {P40_KIND_ANLEGER, P40_PART_PILE, 1289.00f, -500.00f, 0.240f, 0.14f, 1.30f, 0.240f, 0.0f, 0.0f, 92, 68, 44, P40_TEX_WOOD, 0},
    {P40_KIND_ANLEGER, P40_PART_PILE, 1279.00f, -500.00f, 0.240f, 0.14f, 1.30f, 0.240f, 0.0f, 0.0f, 92, 68, 44, P40_TEX_WOOD, 0},
    {P40_KIND_ANLEGER, P40_PART_BEAM, 1277.60f, -500.00f, 0.380f, 0.35f, 3.40f, 0.160f, 0.0f, 0.0f, 110, 82, 52, P40_TEX_WOOD, 0},
    {P40_KIND_ANLEGER, P40_PART_BOLLARD, 1278.60f, -501.10f, 0.850f, 0.14f, 0.14f, 0.230f, 0.0f, 0.0f, 52, 56, 62, P40_TEX_METAL, 0},
    {P40_KIND_ANLEGER, P40_PART_BOLLARD, 1278.60f, -498.90f, 0.850f, 0.14f, 0.14f, 0.230f, 0.0f, 0.0f, 52, 56, 62, P40_TEX_METAL, 0},
    {P40_KIND_ANLEGER, P40_PART_BOLLARD, 1289.40f, -501.10f, 0.850f, 0.14f, 0.14f, 0.230f, 0.0f, 0.0f, 52, 56, 62, P40_TEX_METAL, 0},
    {P40_KIND_ANLEGER, P40_PART_BOLLARD, 1289.40f, -498.90f, 0.850f, 0.14f, 0.14f, 0.230f, 0.0f, 0.0f, 52, 56, 62, P40_TEX_METAL, 0},
    {P40_KIND_ANLEGER, P40_PART_POST, 1277.40f, -496.40f, 0.850f, 0.07f, 0.07f, 0.850f, 0.0f, 0.0f, 90, 94, 100, P40_TEX_METAL, 0},
    {P40_KIND_ANLEGER, P40_PART_RING, 1277.80f, -496.40f, 1.420f, 0.30f, 0.06f, 0.300f, 0.0f, 0.0f, 214, 44, 40, P40_TEX_FLAT, 0},
    {P40_KIND_ANLEGER, P40_PART_SIGN, 1277.30f, -503.60f, 0.800f, 0.38f, 0.05f, 0.800f, 0.0f, 0.0f, 168, 205, 240, P40_TEX_FLAT, 0},
    // Gruppe B: Dorf-Biergarten (100,-140), Pergola und Garnituren
    {P40_KIND_BIERGARTEN, P40_PART_GPOST, 97.30f, -141.70f, 1.505f, 0.09f, 0.09f, 1.505f, 0.0f, 0.0f, 122, 92, 58, P40_TEX_WOOD, 0},
    {P40_KIND_BIERGARTEN, P40_PART_GPOST, 97.30f, -138.30f, 1.505f, 0.09f, 0.09f, 1.505f, 0.0f, 0.0f, 122, 92, 58, P40_TEX_WOOD, 0},
    {P40_KIND_BIERGARTEN, P40_PART_GPOST, 102.70f, -141.70f, 1.505f, 0.09f, 0.09f, 1.505f, 0.0f, 0.0f, 122, 92, 58, P40_TEX_WOOD, 0},
    {P40_KIND_BIERGARTEN, P40_PART_GPOST, 102.70f, -138.30f, 1.505f, 0.09f, 0.09f, 1.505f, 0.0f, 0.0f, 122, 92, 58, P40_TEX_WOOD, 0},
    {P40_KIND_BIERGARTEN, P40_PART_GBEAM, 100.00f, -141.70f, 3.100f, 3.00f, 0.09f, 0.090f, 0.0f, 0.0f, 122, 92, 58, P40_TEX_WOOD, 0},
    {P40_KIND_BIERGARTEN, P40_PART_GBEAM, 100.00f, -138.30f, 3.100f, 3.00f, 0.09f, 0.090f, 0.0f, 0.0f, 122, 92, 58, P40_TEX_WOOD, 0},
    {P40_KIND_BIERGARTEN, P40_PART_GLIGHT, 100.00f, -141.70f, 2.950f, 2.50f, 0.03f, 0.030f, 0.0f, 0.0f, 255, 196, 118, P40_TEX_FLAT, 1},
    {P40_KIND_BIERGARTEN, P40_PART_GLIGHT, 100.00f, -140.00f, 2.950f, 2.50f, 0.03f, 0.030f, 0.0f, 0.0f, 255, 196, 118, P40_TEX_FLAT, 1},
    {P40_KIND_BIERGARTEN, P40_PART_GLIGHT, 100.00f, -138.30f, 2.950f, 2.50f, 0.03f, 0.030f, 0.0f, 0.0f, 255, 196, 118, P40_TEX_FLAT, 1},
    {P40_KIND_BIERGARTEN, P40_PART_GTABLE, 98.65f, -140.00f, 0.370f, 1.05f, 0.32f, 0.370f, 0.0f, 0.0f, 150, 116, 72, P40_TEX_WOOD, 0},
    {P40_KIND_BIERGARTEN, P40_PART_GBENCH, 98.65f, -140.62f, 0.230f, 1.05f, 0.13f, 0.230f, 0.0f, 0.0f, 125, 96, 60, P40_TEX_WOOD, 0},
    {P40_KIND_BIERGARTEN, P40_PART_GBENCH, 98.65f, -139.38f, 0.230f, 1.05f, 0.13f, 0.230f, 0.0f, 0.0f, 125, 96, 60, P40_TEX_WOOD, 0},
    {P40_KIND_BIERGARTEN, P40_PART_GTABLE, 101.35f, -140.00f, 0.370f, 1.05f, 0.32f, 0.370f, 0.0f, 0.0f, 150, 116, 72, P40_TEX_WOOD, 0},
    {P40_KIND_BIERGARTEN, P40_PART_GBENCH, 101.35f, -140.62f, 0.230f, 1.05f, 0.13f, 0.230f, 0.0f, 0.0f, 125, 96, 60, P40_TEX_WOOD, 0},
    {P40_KIND_BIERGARTEN, P40_PART_GBENCH, 101.35f, -139.38f, 0.230f, 1.05f, 0.13f, 0.230f, 0.0f, 0.0f, 125, 96, 60, P40_TEX_WOOD, 0},
    // Gruppe C: Parkpavillon, Schaukel und Rutsche (350,100)
    {P40_KIND_PARK, P40_PART_COL, 345.00f, 98.40f, 1.300f, 0.09f, 0.09f, 1.300f, 0.0f, 0.0f, 122, 92, 58, P40_TEX_WOOD, 0},
    {P40_KIND_PARK, P40_PART_COL, 345.00f, 101.60f, 1.300f, 0.09f, 0.09f, 1.300f, 0.0f, 0.0f, 122, 92, 58, P40_TEX_WOOD, 0},
    {P40_KIND_PARK, P40_PART_COL, 348.20f, 98.40f, 1.300f, 0.09f, 0.09f, 1.300f, 0.0f, 0.0f, 122, 92, 58, P40_TEX_WOOD, 0},
    {P40_KIND_PARK, P40_PART_COL, 348.20f, 101.60f, 1.300f, 0.09f, 0.09f, 1.300f, 0.0f, 0.0f, 122, 92, 58, P40_TEX_WOOD, 0},
    {P40_KIND_PARK, P40_PART_ROOF, 346.60f, 100.00f, 2.750f, 2.05f, 2.05f, 0.150f, 0.0f, 0.0f, 128, 58, 48, P40_TEX_ROOF, 0},
    {P40_KIND_PARK, P40_PART_ROOF, 346.60f, 100.00f, 3.050f, 1.15f, 1.15f, 0.150f, 0.0f, 0.0f, 110, 48, 42, P40_TEX_ROOF, 0},
    {P40_KIND_PARK, P40_PART_SWPOST, 349.80f, 100.90f, 1.305f, 0.08f, 0.08f, 1.305f, 0.0f, 0.0f, 122, 92, 58, P40_TEX_WOOD, 0},
    {P40_KIND_PARK, P40_PART_SWPOST, 353.40f, 100.90f, 1.305f, 0.08f, 0.08f, 1.305f, 0.0f, 0.0f, 122, 92, 58, P40_TEX_WOOD, 0},
    {P40_KIND_PARK, P40_PART_SWBEAM, 351.60f, 100.90f, 2.680f, 1.95f, 0.07f, 0.070f, 0.0f, 0.0f, 122, 92, 58, P40_TEX_WOOD, 0},
    {P40_KIND_PARK, P40_PART_CHAIN, 351.15f, 100.90f, 1.650f, 0.02f, 0.02f, 0.950f, 0.0f, 0.0f, 60, 62, 66, P40_TEX_METAL, 0},
    {P40_KIND_PARK, P40_PART_CHAIN, 352.05f, 100.90f, 1.650f, 0.02f, 0.02f, 0.950f, 0.0f, 0.0f, 60, 62, 66, P40_TEX_METAL, 0},
    {P40_KIND_PARK, P40_PART_SEAT, 351.60f, 100.90f, 0.665f, 0.55f, 0.17f, 0.035f, 0.0f, 0.0f, 150, 116, 72, P40_TEX_WOOD, 0},
    {P40_KIND_PARK, P40_PART_SLIDE, 355.15f, 100.90f, 0.950f, 1.70f, 0.28f, 0.050f, 0.0f, -28.0f, 206, 64, 52, P40_TEX_FLAT, 0},
    // Gruppe D: Litfasssaeulen B68-West, Ortskern-Ost, Rehhagen
    {P40_KIND_LITFASS, P40_PART_BASE, 842.00f, -48.00f, 0.200f, 0.55f, 0.55f, 0.200f, 0.0f, 0.0f, 168, 162, 150, P40_TEX_STONE, 0},
    {P40_KIND_LITFASS, P40_PART_COLUMN, 842.00f, -48.00f, 1.625f, 0.42f, 0.42f, 1.225f, 0.0f, 0.0f, 196, 84, 110, P40_TEX_FLAT, 0},
    {P40_KIND_LITFASS, P40_PART_DOME, 842.00f, -48.00f, 3.075f, 0.58f, 0.58f, 0.225f, 0.0f, 0.0f, 52, 128, 104, P40_TEX_METAL, 0},
    {P40_KIND_LITFASS, P40_PART_BASE, 1070.00f, -66.00f, 0.200f, 0.55f, 0.55f, 0.200f, 0.0f, 0.0f, 168, 162, 150, P40_TEX_STONE, 0},
    {P40_KIND_LITFASS, P40_PART_COLUMN, 1070.00f, -66.00f, 1.625f, 0.42f, 0.42f, 1.225f, 0.0f, 0.0f, 66, 140, 205, P40_TEX_FLAT, 0},
    {P40_KIND_LITFASS, P40_PART_DOME, 1070.00f, -66.00f, 3.075f, 0.58f, 0.58f, 0.225f, 0.0f, 0.0f, 52, 128, 104, P40_TEX_METAL, 0},
    {P40_KIND_LITFASS, P40_PART_BASE, 186.00f, 92.00f, 0.200f, 0.55f, 0.55f, 0.200f, 0.0f, 0.0f, 168, 162, 150, P40_TEX_STONE, 0},
    {P40_KIND_LITFASS, P40_PART_COLUMN, 186.00f, 92.00f, 1.625f, 0.42f, 0.42f, 1.225f, 0.0f, 0.0f, 232, 176, 52, P40_TEX_FLAT, 0},
    {P40_KIND_LITFASS, P40_PART_DOME, 186.00f, 92.00f, 3.075f, 0.58f, 0.58f, 0.225f, 0.0f, 0.0f, 52, 128, 104, P40_TEX_METAL, 0},
};

// Host-Rueckruf (siehe Kopf). ctx wird unveraendert durchgereicht.
typedef int (*P40AddBoxFn)(void *ctx, float cx, float cy, float cz,
                           float hx, float hy, float hz,
                           float yawDeg, float pitchDeg,
                           int texId, int r, int g, int b, int glow);

struct P40Host {
    P40AddBoxFn addBox;
    void *ctx;
};

// Laufzustand: gebaute Box-Indizes je Tabelleneintrag (-1 =
// keine Box abgelehnt) plus ehrliche Zaehler fuer Test und
// Diagnose.
struct P40State {
    int built;
    int boxIdx[P40_BOX_COUNT];
    int builtBoxes;
};

static inline int p40BoxCount(void) {
    return P40_BOX_COUNT;
}

// Standort und Masse einer Tabellenbox lesen (1 = ok, 0 = falsch).
static inline int p40BoxDef(int idx, const P40Def **out) {
    if (idx < 0 || idx >= P40_BOX_COUNT) return 0;
    if (out == NULL) return 0;
    *out = &kP40Props[idx];
    return 1;
}

// Zustand nullen (Box-Indizes zuruecksetzen).
static inline void p40Reset(P40State *st) {
    int i;
    if (st == NULL) return;
    st->built = 0;
    for (i = 0; i < P40_BOX_COUNT; i++) st->boxIdx[i] = -1;
    st->builtBoxes = 0;
}

// Alle 48 Boxen einmalig an den Host melden: genau ein
// addBox je Tabelleneintrag, keine Wandkollisionen, kein
// Tick. Rueckgabe ist die Zahl erfolgreich gebuchter Boxen
// (0 ohne Zustand oder Host). Der Host muss VOR dem
// Spieler-Block aufgerufen werden, damit die Boxen
// statisch im Grid landen.
static inline int p40Build(P40State *st, P40Host *host) {
    int i;
    int built = 0;
    if (st == NULL) return 0;
    p40Reset(st);
    if (host == NULL || host->addBox == NULL) return 0;
    for (i = 0; i < P40_BOX_COUNT; i++) {
        const P40Def *d = &kP40Props[i];
        int idx = host->addBox(host->ctx, d->x, d->y, d->cz,
                               d->hx, d->hy, d->hz,
                               d->yawDeg, d->pitchDeg, d->texId,
                               d->r, d->g, d->b, d->glow);
        st->boxIdx[i] = idx;
        if (idx >= 0) built++;
    }
    st->built = built;
    st->builtBoxes = built;
    return built;
}

#endif // GTA_PS2_GFX_BIERGARTEN_PARK_P40_H
