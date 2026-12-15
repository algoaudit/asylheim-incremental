// Lebendiger Dorfkern Hesepe entlang Hauptstrasse, Markt und Bank
// (PS2 AAA Grafik-Pfeiler 36, 1:1-Massstab): leuchtendes deutsches
// Apothekenkreuz an der Markt-Fassade, Dorf-Cafe-Terrasse mit zwei
// Sonnenschirmen auf dem Dorfplatz, ueberdachter Dorf-Infokiosk und
// vier deutsche Strassennamenschilder mit zwei Blumen-Pyramiden
// (Ursprung (0,0) = Hallenmittelpunkt, x Ost, y Nord; Spieler 1,75 m).
// Reines C++98 (ee-g++ 3.2.3), kein Heap, kein STL, keine
// Laufzeit-Trig: nur eine const-Tabelle und Host-Rueckrufe.
//
// Budget (50-FPS-Garantie): genau 44 statische Boxen
// (P36_BOX_COUNT = 44), 0 neue Wandkollisionen. Der Boot-Hook
// laeuft im Weltaufbau VOR dem Spieler-Block, also landen alle
// Boxen im statischen Bereich (< playerCpuStart) im
// gta_far_render-Grid: 0 Laufzeit-CPU-Kosten pro Bild, kein Tick,
// keine Updates, keine neuen Texturen im VRAM.
//
// Bestandteile (44 Boxen):
//   Gruppe A (5): Apotheken-Ausleger an der Ostfront des
//     Nahversorgers (Gebaeude markt (8,-40,5), 12 x 9 m, Wandhoehe
//     5,2 m; Frontwand tuerNord y = -36, Nordflaeche y = -35,825,
//     Ostsegment x [8,9..14,0]). Das Schildband der Fassade
//     (x [4,7..11,3], z 3,95..4,35) und die Schaufenster bleiben
//     frei: Montageplatte (dunkelgruen, z 3,30..4,42) bei x = 13,30
//     fest an der Wand, Auslegerarm nach Norden zur Strasse,
//     strahlend gruenes Leucht-Kreuz (36,230,96, glow = 1) mit
//     senkrechtem Balken z 3,40..4,30 und Querbalken, darunter am
//     Plattenfuss ein kleines beleuchtetes Nacht-Notdienst-
//     Kaestchen (glow = 1). Niedrigster Punkt 3,30 m an der Wand,
//     Kreuzunterkante 3,40 m: Kopffreiheit ueber dem Gehwegrand
//     mindestens 3,2 m, die 2,50-m-Tuer bei x = 8 bleibt frei.
//   Gruppe B (18): Cafe-Terrasse auf den freien Raendern des
//     Dorfplatzes ("platz" (-5,-21,5), Platte x [-8..-2],
//     y [-24,75..-18,25]; Brunnenbecken x [-6,7..-3,3],
//     y [-23,2..-19,8] bleibt frei): zwei 2,85 m hohe
//     Sonnenschirme (Holzstiel bis 2,85 m, cremefarbener
//     Unterrand mit Unterkante 2,36 m als Kopffreiheit, warmes
//     Terrakotta-Dach), drei Bistrotische (Tischplatte 0,78 m,
//     Holzbein) und sechs Hocker. Schirm 1 auf der Suedrand-
//     Zeile (-5,6,-24,05) mit Tisch und Hockern westlich/oestlich,
//     Schirm 2 auf der Nordrand-Zeile (-4,8,-18,9) mit Tisch und
//     Hockern westlich/oestlich, dritter Tisch ohne Schirm auf
//     der Westrand-Zeile (-7,35,-21,5) mit Hockern noerdlich/
//     suedlich. Alle Bodenboxen liegen auf der Platzplatte oder
//     unmittelbar am Plattenrand, mindestens 3,8 m von der
//     Hauptstrassen-Mitte (y = -32) und ausserhalb von Gehweg,
//     Fahrbahn, Zebrastreifen, Torweg und allen Tuerkorridoren.
//   Gruppe C (9): Dorf-Infokiosk auf der Nordwest-Ecke des
//     Dorfplatzes (Mitte (-7,-19,1)): Steinsockel (0..0,18 m),
//     zwei Holzpfosten vorn (0,18..2,54 m), dunkle Rueckwand,
//     beleuchteter Schaukasten (glow = 1, z 1,15..2,10 m) ueber
//     einem Holzregal, Satteldach (2,54..2,70 m) mit Firstkappe
//     bis 2,85 m und hellem Schildbrett an der Front. Das
//     Brunnenbecken (y <= -19,8) bleibt 0,2 m frei.
//   Gruppe D (12): vier deutsche Strassennamenschilder an
//     markanten Dorfecken (je schlanker Stahlmast 0..3,10 m mit
//     blauem Schild z 2,65..2,95 m): HAUPTSTRASSE am Torweg-
//     Knoten Nordost (7,2,-28,15; oestlich des Haustuerwegs
//     der Nordreihe, auf dem Vorgartenstreifen noerdlich des
//     Gehwegs),
//     IM REHHAGEN an der Nordring-Zufahrt Ost (45,-19,9; hinter
//     den Haeusern der Nordreihe vor der Ringstrasse) und
//     KIRCHWEG (41,8,-28,2) sowie BAHNHOFSTRASSE (53,5,-28,1) auf
//     den Vorgartenstreifen noerdlich des Gehwegs beiderseits
//     des Kirchenwegs bzw. Bahnhofswegs. Dazu zwei gestufte
//     Blumen-Pyramiden (Gruenkorpus 0..0,75 m, Bluetenkrone
//     0,75..1,35 m, Rot und Gelb) an der Suedwest-Ecke des
//     Dorfplatzes (-7,45,-24,35) und noerdlich des Infokiosks
//     (-7,-17,9). Alle Masten stehen ausserhalb von Gehweg,
//     Fahrbahn und Tuerwegen; die Schilder bleiben 3D-disjunkt
//     zu allen Hausdetails (Tuerstufen, Beeten, Fenstern).
//
// Freiraum-Garantien (der _test prueft sie exakt nach): kein
// Bodenbox-Fussabdruck betritt Fahrbahn (y [-34,5..-29,5]),
// Gehwege (Nord y [-29,8..-28,6], Sued y [-35,4..-34,2]) oder
// die Zebrastreifen der Hauptstrasse; alle Boxenmitten halten
// mindestens 3,8 m zu allen 154 echten Strassen-Mittellinien
// (hesepe_real_data.h) und zur Hauptstrassen-Mitte, alle
// Box-Ecken mindestens 3,5 m, die Strassenschilder mit ihren
// Ecken mindestens 4,2 m; LAB-Tuerkorridor (x [-2..2],
// y [-24..-8,15]), Torweg (x [-1,8..1,8], y [-32..-22]) und
// alle Laden-/Haustuerkorridore bleiben fuer Bodenboxen frei
// (erhoehte Teile am Apotheken-Ausleger haengen mindestens
// 3,30 m hoch). Alle 44 Boxen sind 3D-disjunkt zu den Boxen
// des Strassenleben-, Dorfcharme-, Bushaltestellen-, Hero-,
// Hof-Props- und Dorfhandwerk-Moduls sowie zu allen
// Gebaeude-Grundrissen der Dorfwelt einschliesslich des
// Aussenrings.
//
// Host-Vertrag wie bei gta_ps2_gfx_streetlife_p19.h:
// addBox meldet eine achsparallele Box (Mitte cx,cy,cz,
// Halbmase hx,hy,hz, Textur texId wie TEX_* in main_ps2.cpp,
// reine Farbe r,g,b, glow 1 = Leuchtflaeche) und gibt den
// stabilen Box-Index zurueck oder -1. Empfohlener Adapter:
// appendCpuBox plus texTop/texSide/glow setzen. Alle 44 Boxen
// sind achsparallele Literale (0 Laufzeit-Trig).
#ifndef GTA_PS2_GFX_VILLAGE_CORE_P36_H
#define GTA_PS2_GFX_VILLAGE_CORE_P36_H

#include <stddef.h>

#define P36_BOX_COUNT 44
#define P36_PHARMACY_BOXES 5
#define P36_CAFE_BOXES 18
#define P36_KIOSK_BOXES 9
#define P36_SIGN_BOXES 12
#define P36_SIGN_COUNT 4
#define P36_PYRAMID_COUNT 2

// Arten der Tabelle (nur Doku, Zaehlung und Vorschau).
#define P36_KIND_PHARMACY 0
#define P36_KIND_CAFE 1
#define P36_KIND_KIOSK 2
#define P36_KIND_SIGN 3

// Teile je Art (part-Feld der Tabelle).
#define P36_PART_ARM_PLATE 0     // Apotheke: Wandmontageplatte
#define P36_PART_ARM_BAR 1       // Apotheke: Auslegerarm
#define P36_PART_CROSS_V 2       // Apotheke: Leucht-Kreuz senkrecht
#define P36_PART_CROSS_H 3       // Apotheke: Leucht-Kreuz quer
#define P36_PART_NIGHT_BOX 4     // Apotheke: Notdienst-Kaestchen
#define P36_PART_UMB_POLE 0      // Cafe: Sonnenschirm-Stiel
#define P36_PART_UMB_VALANCE 1   // Cafe: Schirm-Unterrand creme
#define P36_PART_UMB_CANOPY 2    // Cafe: Schirmdach Terrakotta
#define P36_PART_TABLE_TOP 3     // Cafe: Bistrotisch-Platte
#define P36_PART_TABLE_LEG 4     // Cafe: Bistrotisch-Bein
#define P36_PART_STOOL 5         // Cafe: Hocker
#define P36_PART_KIOSK_BASE 0    // Kiosk: Steinsockel
#define P36_PART_KIOSK_POST 1    // Kiosk: Holzpfosten vorn (2x)
#define P36_PART_KIOSK_BACK 2    // Kiosk: Rueckwand
#define P36_PART_KIOSK_GLASS 3   // Kiosk: Schaukasten-Glas (glow)
#define P36_PART_KIOSK_SHELF 4   // Kiosk: Regalbrett
#define P36_PART_KIOSK_ROOF 5    // Kiosk: Satteldach
#define P36_PART_KIOSK_RIDGE 6   // Kiosk: Firstkappe
#define P36_PART_KIOSK_PLANK 7   // Kiosk: Schildbrett vorn
#define P36_PART_SIGN_MAST 0     // Schild: Stahlmast
#define P36_PART_SIGN_PLATE 1    // Schild: blaue Tafel
#define P36_PART_PYR_BASE 2      // Pyramide: Gruenkorpus
#define P36_PART_PYR_BLOOM 3     // Pyramide: Bluetenkrone

// Texturen wie TEX_* in main_ps2.cpp (0 Stein, 3 Holz, 4 Dach,
// 8 Hecke, 9 Metall, -1 = reine Farbe).
#define P36_TEX_STONE 0
#define P36_TEX_WOOD 3
#define P36_TEX_ROOF 4
#define P36_TEX_HEDGE 8
#define P36_TEX_METAL 9
#define P36_TEX_FLAT (-1)

struct P36Def {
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

// Die 44 Dorfkern-Boxen in Baufolge (Meter, Ursprung Hallenmitte).
// Der _test vergleicht diese Tabelle zeilengenau mit dem Kompilat.
static const P36Def kP36VillageCore[P36_BOX_COUNT] = {
    // Gruppe A: Apotheken-Ausleger Markt-Ostfront (x=13,30)
    {P36_KIND_PHARMACY, P36_PART_ARM_PLATE, 13.30f, -35.77f, 3.86f, 0.24f, 0.05f, 0.56f, 18, 74, 42, 9, 0},
    {P36_KIND_PHARMACY, P36_PART_ARM_BAR, 13.30f, -35.27f, 4.36f, 0.06f, 0.55f, 0.06f, 18, 74, 42, 9, 0},
    {P36_KIND_PHARMACY, P36_PART_CROSS_V, 13.30f, -34.85f, 3.85f, 0.06f, 0.14f, 0.45f, 36, 230, 96, -1, 1},
    {P36_KIND_PHARMACY, P36_PART_CROSS_H, 13.30f, -34.85f, 3.85f, 0.06f, 0.46f, 0.14f, 36, 230, 96, -1, 1},
    {P36_KIND_PHARMACY, P36_PART_NIGHT_BOX, 13.30f, -35.68f, 3.62f, 0.17f, 0.04f, 0.16f, 205, 250, 220, -1, 1},
    // Gruppe B: Sonnenschirm 1 Suedrand (-5,6,-24,05), Stiel bis 2,85
    {P36_KIND_CAFE, P36_PART_UMB_POLE, -5.60f, -24.05f, 1.425f, 0.045f, 0.045f, 1.425f, 118, 90, 58, 3, 0},
    {P36_KIND_CAFE, P36_PART_UMB_VALANCE, -5.60f, -24.05f, 2.42f, 0.99f, 0.99f, 0.06f, 238, 228, 200, -1, 0},
    {P36_KIND_CAFE, P36_PART_UMB_CANOPY, -5.60f, -24.05f, 2.58f, 0.95f, 0.95f, 0.10f, 176, 96, 60, -1, 0},
    // Gruppe B: Sonnenschirm 2 Nordrand (-4,8,-18,9), Stiel bis 2,85
    {P36_KIND_CAFE, P36_PART_UMB_POLE, -4.80f, -18.90f, 1.425f, 0.045f, 0.045f, 1.425f, 118, 90, 58, 3, 0},
    {P36_KIND_CAFE, P36_PART_UMB_VALANCE, -4.80f, -18.90f, 2.42f, 0.99f, 0.99f, 0.06f, 238, 228, 200, -1, 0},
    {P36_KIND_CAFE, P36_PART_UMB_CANOPY, -4.80f, -18.90f, 2.58f, 0.95f, 0.95f, 0.10f, 176, 96, 60, -1, 0},
    // Gruppe B: Bistrotische (Platte OK 0,78 m) zu beiden Schirmen + Westrand
    {P36_KIND_CAFE, P36_PART_TABLE_TOP, -5.60f, -24.05f, 0.75f, 0.39f, 0.39f, 0.03f, 160, 124, 84, 3, 0},
    {P36_KIND_CAFE, P36_PART_TABLE_LEG, -5.60f, -24.05f, 0.36f, 0.05f, 0.05f, 0.36f, 96, 72, 46, 3, 0},
    {P36_KIND_CAFE, P36_PART_TABLE_TOP, -4.80f, -18.90f, 0.75f, 0.39f, 0.39f, 0.03f, 160, 124, 84, 3, 0},
    {P36_KIND_CAFE, P36_PART_TABLE_LEG, -4.80f, -18.90f, 0.36f, 0.05f, 0.05f, 0.36f, 96, 72, 46, 3, 0},
    {P36_KIND_CAFE, P36_PART_TABLE_TOP, -7.35f, -21.50f, 0.75f, 0.39f, 0.39f, 0.03f, 160, 124, 84, 3, 0},
    {P36_KIND_CAFE, P36_PART_TABLE_LEG, -7.35f, -21.50f, 0.36f, 0.05f, 0.05f, 0.36f, 96, 72, 46, 3, 0},
    // Gruppe B: sechs Hocker (0,48 m hoch) an den drei Tischen
    {P36_KIND_CAFE, P36_PART_STOOL, -6.55f, -24.05f, 0.24f, 0.19f, 0.19f, 0.24f, 140, 110, 70, 3, 0},
    {P36_KIND_CAFE, P36_PART_STOOL, -4.65f, -24.05f, 0.24f, 0.19f, 0.19f, 0.24f, 140, 110, 70, 3, 0},
    {P36_KIND_CAFE, P36_PART_STOOL, -5.75f, -18.90f, 0.24f, 0.19f, 0.19f, 0.24f, 140, 110, 70, 3, 0},
    {P36_KIND_CAFE, P36_PART_STOOL, -3.95f, -18.90f, 0.24f, 0.19f, 0.19f, 0.24f, 140, 110, 70, 3, 0},
    {P36_KIND_CAFE, P36_PART_STOOL, -7.35f, -20.40f, 0.24f, 0.19f, 0.19f, 0.24f, 140, 110, 70, 3, 0},
    {P36_KIND_CAFE, P36_PART_STOOL, -7.35f, -22.60f, 0.24f, 0.19f, 0.19f, 0.24f, 140, 110, 70, 3, 0},
    // Gruppe C: Dorf-Infokiosk Nordwest-Platz (-7,-19,1), OK 2,85 m
    {P36_KIND_KIOSK, P36_PART_KIOSK_BASE, -7.00f, -19.10f, 0.09f, 0.95f, 0.50f, 0.09f, 150, 146, 136, 0, 0},
    {P36_KIND_KIOSK, P36_PART_KIOSK_POST, -7.80f, -19.40f, 1.36f, 0.07f, 0.07f, 1.18f, 118, 90, 58, 3, 0},
    {P36_KIND_KIOSK, P36_PART_KIOSK_POST, -6.20f, -19.40f, 1.36f, 0.07f, 0.07f, 1.18f, 118, 90, 58, 3, 0},
    {P36_KIND_KIOSK, P36_PART_KIOSK_BACK, -7.00f, -18.72f, 1.40f, 0.80f, 0.05f, 0.90f, 96, 72, 46, 3, 0},
    {P36_KIND_KIOSK, P36_PART_KIOSK_GLASS, -7.00f, -19.50f, 1.625f, 0.75f, 0.04f, 0.475f, 240, 244, 230, -1, 1},
    {P36_KIND_KIOSK, P36_PART_KIOSK_SHELF, -7.00f, -19.28f, 1.05f, 0.85f, 0.28f, 0.05f, 140, 110, 70, 3, 0},
    {P36_KIND_KIOSK, P36_PART_KIOSK_ROOF, -7.00f, -19.10f, 2.62f, 1.05f, 0.65f, 0.08f, 110, 64, 52, 4, 0},
    {P36_KIND_KIOSK, P36_PART_KIOSK_RIDGE, -7.00f, -19.10f, 2.78f, 1.05f, 0.18f, 0.07f, 84, 60, 50, 4, 0},
    {P36_KIND_KIOSK, P36_PART_KIOSK_PLANK, -7.00f, -19.48f, 2.30f, 0.90f, 0.04f, 0.12f, 238, 228, 200, -1, 0},
    // Gruppe D: HAUPTSTRASSE (7,2,-28,15), Mast 3,10 m, Tafel 2,65..2,95
    {P36_KIND_SIGN, P36_PART_SIGN_MAST, 7.20f, -28.15f, 1.55f, 0.06f, 0.06f, 1.55f, 120, 124, 128, 9, 0},
    {P36_KIND_SIGN, P36_PART_SIGN_PLATE, 7.20f, -28.15f, 2.80f, 0.75f, 0.04f, 0.15f, 24, 64, 160, 9, 0},
    // Gruppe D: IM REHHAGEN (45,-19,9), Mast 3,10 m, Tafel 2,65..2,95
    {P36_KIND_SIGN, P36_PART_SIGN_MAST, 45.00f, -19.90f, 1.55f, 0.06f, 0.06f, 1.55f, 120, 124, 128, 9, 0},
    {P36_KIND_SIGN, P36_PART_SIGN_PLATE, 45.00f, -19.90f, 2.80f, 0.75f, 0.04f, 0.15f, 24, 64, 160, 9, 0},
    // Gruppe D: KIRCHWEG (41,8,-28,2), Mast 3,10 m, Tafel 2,65..2,95
    {P36_KIND_SIGN, P36_PART_SIGN_MAST, 41.80f, -28.20f, 1.55f, 0.06f, 0.06f, 1.55f, 120, 124, 128, 9, 0},
    {P36_KIND_SIGN, P36_PART_SIGN_PLATE, 41.80f, -28.20f, 2.80f, 0.75f, 0.04f, 0.15f, 24, 64, 160, 9, 0},
    // Gruppe D: BAHNHOFSTRASSE (53,5,-28,1), Mast 3,10 m, Tafel 2,65..2,95
    {P36_KIND_SIGN, P36_PART_SIGN_MAST, 53.50f, -28.10f, 1.55f, 0.06f, 0.06f, 1.55f, 120, 124, 128, 9, 0},
    {P36_KIND_SIGN, P36_PART_SIGN_PLATE, 53.50f, -28.10f, 2.80f, 0.75f, 0.04f, 0.15f, 24, 64, 160, 9, 0},
    // Gruppe D: Blumen-Pyramide Suedwest-Platz (-7,45,-24,35), Rot
    {P36_KIND_SIGN, P36_PART_PYR_BASE, -7.45f, -24.35f, 0.375f, 0.55f, 0.55f, 0.375f, 74, 116, 62, 8, 0},
    {P36_KIND_SIGN, P36_PART_PYR_BLOOM, -7.45f, -24.35f, 1.05f, 0.38f, 0.38f, 0.30f, 214, 64, 54, -1, 0},
    // Gruppe D: Blumen-Pyramide noerdlich Kiosk (-7,-17,9), Gelb
    {P36_KIND_SIGN, P36_PART_PYR_BASE, -7.00f, -17.90f, 0.375f, 0.55f, 0.55f, 0.375f, 74, 116, 62, 8, 0},
    {P36_KIND_SIGN, P36_PART_PYR_BLOOM, -7.00f, -17.90f, 1.05f, 0.38f, 0.38f, 0.30f, 242, 198, 64, -1, 0}
};

// Host-Rueckruf (siehe Kopf). ctx wird unveraendert durchgereicht.
typedef int (*P36AddBoxFn)(void *ctx, float cx, float cy, float cz,
                           float hx, float hy, float hz,
                           int texId, int r, int g, int b, int glow);

struct P36Host {
    P36AddBoxFn addBox;
    void *ctx;
};

// Laufzustand: gebaute Box-Indizes je Tabelleneintrag (-1 =
// keine Box abgelehnt) plus ehrliche Zaehler fuer Test und
// Diagnose.
struct P36State {
    int built;
    int boxIdx[P36_BOX_COUNT];
    int builtBoxes;
};

static inline int p36BoxCount(void) {
    return P36_BOX_COUNT;
}

// Standort und Masse einer Tabellenbox lesen (1 = ok, 0 = falsch).
static inline int p36BoxDef(int idx, const P36Def **out) {
    if (idx < 0 || idx >= P36_BOX_COUNT) return 0;
    if (out == NULL) return 0;
    *out = &kP36VillageCore[idx];
    return 1;
}

// Zustand nullen (Box-Indizes zuruecksetzen).
static inline void p36Reset(P36State *st) {
    int i;
    if (st == NULL) return;
    st->built = 0;
    for (i = 0; i < P36_BOX_COUNT; i++) st->boxIdx[i] = -1;
    st->builtBoxes = 0;
}

// Alle 44 Dorfkern-Boxen einmalig an den Host melden: genau ein
// addBox je Tabelleneintrag, keine Wandkollisionen, kein Tick.
// Rueckgabe ist die Zahl erfolgreich gebuchter Boxen (0 ohne
// Zustand oder Host). Der Host muss VOR dem Spieler-Block
// aufgerufen werden, damit die Boxen statisch im Grid landen.
static inline int p36Build(P36State *st, P36Host *host) {
    int i;
    int built = 0;
    if (st == NULL) return 0;
    p36Reset(st);
    if (host == NULL || host->addBox == NULL) return 0;
    for (i = 0; i < P36_BOX_COUNT; i++) {
        const P36Def *d = &kP36VillageCore[i];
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

#endif // GTA_PS2_GFX_VILLAGE_CORE_P36_H
