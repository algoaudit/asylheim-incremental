// Heseper Kanu-Bootshaus am Westufer des Hauptkanals mit
// schwimmendem Einstiegssteg, DLRG-Rettungsring-Saeule,
// Wasserstands-Pegelstab und zwei Anglersteigen fuer die
// 1:1-Welt Bramsche-Hesepe (PS2 AAA Grafik-Pfeiler 56;
// 1600 m x 1600 m, Ursprung (0,0) = LAB-Hallenmitte,
// x Ost, y Nord). Spieler 1,75 m ist der Massstab aller
// Hoehen; alle Hoehen liegen ueber Grund (z = 0).
// Reines C++98 (ee-g++ 3.2.3), kein Heap, kein STL: nur eine
// feste Tabelle und ein Host-Rueckruf wie bei den
// Schwester-Modulen. Alle Lagen sind Literale; das Modul
// braucht zur Bauzeit keine Trigonometrie. Eine
// Wand-Kollision meldet dieses Modul nie (0 neue
// wallCols): alle Boxen sind reine Sicht-Props.
//
// Anlage am freien Westufer des Hauptkanals
// (Strassentyp 6, Breite 18 m, Segment (1290,-350) bis
// (1300,-650) in hesepe_real_data.h; Kanalachse bei
// y = -530 im Punkt x = 1296,0, Wasserkante West x = 1287).
// Das naechste Gebaeude der 219er-Tabelle liegt ueber
// 150 m westlich; die Schleuse mit Steuerhaus folgt
// ueber 380 m suedlich (Pfeiler 30, y = -925), der
// Holzanleger 30 m noerdlich (Pfeiler 40, y = -500) und
// der suedlichste Kanal-Kilometerstein 30 m suedlich
// (Pfeiler 45, y = -560). Die B218-Bruecken ueber den
// Stichkanal (1251,-1000) und ueber den Hauptkanal
// (1345,-1114) liegen ueber 460 m entfernt. Ein
// Aussichtsturm-Modul liegt in dieser Basis nicht vor;
// geprueft wird gegen jede vorhandene Nachbarbox.
//
//   Gruppe A (18 Boxen): Holz-Bootshaus bei (1279,-530),
//     Grundriss 6,0 m x 9,0 m. Bodenplatte (0..0,12 m),
//     Waende Holz (0,12..3,10 m) mit breitem Doppeltor
//     3,0 m breit und 2,55 m hoch in der Ostwand zum
//     Wasser (zwei Tuerfluegel, zwei Pfosten, Sturz),
//     dreistufiges Satteldach mit First entlang der
//     Uferachse bis z = 3,95 m, Bootshaken-Wandregal mit
//     zwei Haken an der Westwand aussen und warm
//     leuchtende Bootslaterne (glow = 1) ueber dem Tor
//     (z = 2,70..2,95 m).
//   Gruppe B (12 Boxen): Kanu-Einstiegssteg und
//     Kanu-Ablage. Zweiteilige Bohlen-Rampe vom Tor zur
//     Wasserkante und 4,5 m in das Wasser (Deck-Oberkante
//     0,35 m) auf zwei Laengsstringern, vier Holzpoller
//     (0..0,95 m) beidseits der Rampe und zwei
//     Kanu-Lagerboecke noerdlich und suedlich des
//     Bootshauses mit rotem und gelbem Kanu-Rumpf
//     (je 4,2 m lang, Rumpfunterkante auf dem Bock bei
//     0,85 m, Oberkante 1,25 m).
//   Gruppe C (8 Boxen): DLRG-Rettungsring-Saeule
//     (weiss-roter Kasten 0..2,10 m mit roter Kappe) am
//     Einstieg mit orange-rotem Ring als Leuchtflaeche
//     (glow = 1, Ringmitte 1,55 m) und schwarz-weisser
//     Kanal-Pegelstab (5 Baender, 0..2,65 m) am Ufer
//     suedlich des Stegs.
//   Gruppe D (8 Boxen = 2 x 4): zwei Holz-Anglersteige
//     mit Abstand zum Bootshaus und zur Schleuse
//     (Nordsteig bei y = -510,5, Suedsteig bei
//     y = -546,5). Je Steig: Bohlen-Deck (Oberkante
//     0,32 m), zwei Uferpfaehle an der Landseite und
//     eine Holzbank (0,32..0,78 m) mit Rutenhalter-
//     Aussparung am wasserseitigen Deckrand; die Bank
//     traegt die Rutenhalter-Funktion des Steigs.
//
// BOXBUDGET (50-FPS-Garantie): genau 46 statische Boxen
// (P56_BOX_COUNT = 46), beim Weltaufbau VOR dem
// Spieler-Block und VOR dem Raumgitter-Aufbau gebaut,
// damit alle Boxen im statischen Bereich
// (< playerCpuStart) im gta_far_render-Grid landen und
// bis 450 m sauber gecullt werden. Danach 0 Aufwand je
// Bild (kein Tick, keine Updates), 0 neue Texturen im
// VRAM (nur vorhandene TEX_-Slots Holz/Dach/Metall bzw.
// flache Farben).
//
// Freiraum-Garantien (die Pruefung belegt sie exakt nach):
// jede Boxenmitte und jede Boxenecke haelt mindestens
// 4,5 m Abstand zu allen 154 Strassen-Mittellinien aus
// hesepe_real_data.h, einschliesslich der Kanalachsen
// (Typ 6); der kleinste Abstand liegt an den Rampen-
// ecken bei rund 7,6 m. Kein Fussabdruck schneidet ein
// Gebaeude der 219er-Tabelle, die LAB-Halle oder den
// Bulli-Start, und alle Boxen sind dreidimensional
// disjunkt zu den Bestandsboxen der uebrigen
// Grafik-Module (Bauteilfugen, die sich nur beruehren,
// gelten als disjunkt).
//
// Host-Vertrag wie bei den Schwester-Modulen: addBox
// meldet eine achsparallele Box (Mitte cx,cy,cz,
// Halbmase hx,hy,hz, reine Farbe r,g,b, Textur texId
// wie TEX_* in main_ps2.cpp mit -1 = flach, 3 = Holz,
// 4 = Dach bzw. 9 = Metall, glow 1 = Leuchtflaeche) und
// gibt den stabilen Box-Index zurueck oder -1.
// Empfohlener Adapter: appendCpuBox mit Einheitsachsen
// plus texTop/texSide/glow setzen.
#ifndef GTA_PS2_GFX_CANAL_BOATHOUSE_P56_H
#define GTA_PS2_GFX_CANAL_BOATHOUSE_P56_H

#include <stddef.h>

#define P56_BOX_COUNT 46
#define P56_BOATHOUSE_BOXES 18
#define P56_JETTY_BOXES 12
#define P56_RESCUE_BOXES 8
#define P56_ANGLER_BOXES 8

// Gruppen der Tabelle (nur Doku, Zaehlung und Vorschau).
#define P56_KIND_BOATHOUSE 0
#define P56_KIND_JETTY 1
#define P56_KIND_RESCUE 2
#define P56_KIND_ANGLER 3

// Teile je Gruppe (part-Feld der Tabelle).
#define P56_PART_BH_SLAB 0      // Bootshaus: Bodenplatte (0..0,12)
#define P56_PART_BH_WALL_W 1    // Bootshaus: Wand westlich
#define P56_PART_BH_WALL_N 2    // Bootshaus: Giebelwand noerdlich
#define P56_PART_BH_WALL_S 3    // Bootshaus: Giebelwand suedlich
#define P56_PART_BH_WALL_ES 4   // Bootshaus: Ostwand suedlich vom Tor
#define P56_PART_BH_WALL_EN 5   // Bootshaus: Ostwand noerdlich vom Tor
#define P56_PART_BH_LINTEL 6    // Bootshaus: Sturz ueber dem Tor (2,55..3,10)
#define P56_PART_BH_LEAF_S 7    // Bootshaus: Tuerfluegel suedlich (0,12..2,55)
#define P56_PART_BH_LEAF_N 8    // Bootshaus: Tuerfluegel noerdlich (0,12..2,55)
#define P56_PART_BH_POST_S 9    // Bootshaus: Torpfosten suedlich
#define P56_PART_BH_POST_N 10   // Bootshaus: Torpfosten noerdlich
#define P56_PART_BH_ROOF_TRAUF 11 // Bootshaus: Dach Traufe (3,10..3,30)
#define P56_PART_BH_ROOF_MID 12 // Bootshaus: Dach Mitte (3,30..3,65)
#define P56_PART_BH_ROOF_RIDGE 13 // Bootshaus: Dach First (3,65..3,95)
#define P56_PART_BH_RACK 14     // Bootshaus: Hakenregal-Brett (Westwand)
#define P56_PART_BH_HOOK 15     // Bootshaus: Bootshaken (2x)
#define P56_PART_BH_LANTERN 16  // Bootshaus: Bootslaterne ueber dem Tor (glow)
#define P56_PART_JT_DECK_W 0    // Steg: Bohlen-Deck Landseite (OK 0,35)
#define P56_PART_JT_DECK_E 1    // Steg: Bohlen-Deck Wasserseite (OK 0,35)
#define P56_PART_JT_STRINGER 2  // Steg: Laengsstringer unter dem Deck (2x)
#define P56_PART_JT_BOLLARD 3   // Steg: Holzpoller (0..0,95, 4x)
#define P56_PART_JT_TRESTLE 4   // Kanuablage: Lagerbock (OK 0,85)
#define P56_PART_JT_HULL_RED 5  // Kanuablage: Kanu-Rumpf rot (4,2 m)
#define P56_PART_JT_HULL_YEL 6  // Kanuablage: Kanu-Rumpf gelb (4,2 m)
#define P56_PART_RS_CABINET 0   // Rettung: Ring-Kasten weiss (0..1,98)
#define P56_PART_RS_CAP 1       // Rettung: Kastenkappe rot (1,98..2,10)
#define P56_PART_RS_RING 2      // Rettung: Rettungsring orange-rot (glow)
#define P56_PART_RS_GAUGE_W 3   // Pegel: Band weiss (5 Baender zu 0,53)
#define P56_PART_RS_GAUGE_B 4   // Pegel: Band schwarz
#define P56_PART_AN_DECK 0      // Anglersteig: Bohlen-Deck (OK 0,32)
#define P56_PART_AN_PILE 1      // Anglersteig: Uferpfahl (2x je Steig)
#define P56_PART_AN_BENCH 2     // Anglersteig: Holzbank (0,32..0,78)

// Texturen wie TEX_* in main_ps2.cpp (-1 = reine Farbe).
#define P56_TEX_FLAT (-1)
#define P56_TEX_WOOD 3
#define P56_TEX_ROOF 4
#define P56_TEX_METAL 9

struct P56Def {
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
// Jede Gruppe haelt ihre Bauart-Reihenfolge ein; der
// _test vergleicht diese Tabelle zeilengenau mit dem
// Kompilat.
static const P56Def kP56Props[P56_BOX_COUNT] = {
    // Gruppe A: Bootshaus (1279,-530), Waende bis 3,10, First 3,95 (18)
    {P56_KIND_BOATHOUSE, P56_PART_BH_SLAB, 1279.00f, -530.00f, 0.060f, 3.20f, 4.70f, 0.060f, 118, 110, 98, P56_TEX_WOOD, 0},
    {P56_KIND_BOATHOUSE, P56_PART_BH_WALL_W, 1276.12f, -530.00f, 1.610f, 0.12f, 4.26f, 1.490f, 138, 104, 66, P56_TEX_WOOD, 0},
    {P56_KIND_BOATHOUSE, P56_PART_BH_WALL_N, 1279.00f, -525.62f, 1.610f, 3.00f, 0.12f, 1.490f, 138, 104, 66, P56_TEX_WOOD, 0},
    {P56_KIND_BOATHOUSE, P56_PART_BH_WALL_S, 1279.00f, -534.38f, 1.610f, 3.00f, 0.12f, 1.490f, 138, 104, 66, P56_TEX_WOOD, 0},
    {P56_KIND_BOATHOUSE, P56_PART_BH_WALL_ES, 1281.88f, -532.88f, 1.610f, 0.12f, 1.38f, 1.490f, 138, 104, 66, P56_TEX_WOOD, 0},
    {P56_KIND_BOATHOUSE, P56_PART_BH_WALL_EN, 1281.88f, -527.12f, 1.610f, 0.12f, 1.38f, 1.490f, 138, 104, 66, P56_TEX_WOOD, 0},
    {P56_KIND_BOATHOUSE, P56_PART_BH_LINTEL, 1281.88f, -530.00f, 2.825f, 0.12f, 1.50f, 0.275f, 138, 104, 66, P56_TEX_WOOD, 0},
    {P56_KIND_BOATHOUSE, P56_PART_BH_LEAF_S, 1281.94f, -530.75f, 1.335f, 0.06f, 0.75f, 1.215f, 122, 92, 58, P56_TEX_WOOD, 0},
    {P56_KIND_BOATHOUSE, P56_PART_BH_LEAF_N, 1281.94f, -529.25f, 1.335f, 0.06f, 0.75f, 1.215f, 122, 92, 58, P56_TEX_WOOD, 0},
    {P56_KIND_BOATHOUSE, P56_PART_BH_POST_S, 1282.12f, -531.50f, 1.335f, 0.12f, 0.12f, 1.215f, 96, 68, 42, P56_TEX_WOOD, 0},
    {P56_KIND_BOATHOUSE, P56_PART_BH_POST_N, 1282.12f, -528.50f, 1.335f, 0.12f, 0.12f, 1.215f, 96, 68, 42, P56_TEX_WOOD, 0},
    {P56_KIND_BOATHOUSE, P56_PART_BH_ROOF_TRAUF, 1279.00f, -530.00f, 3.200f, 3.60f, 5.10f, 0.100f, 146, 64, 48, P56_TEX_ROOF, 0},
    {P56_KIND_BOATHOUSE, P56_PART_BH_ROOF_MID, 1279.00f, -530.00f, 3.475f, 1.90f, 5.10f, 0.175f, 134, 58, 44, P56_TEX_ROOF, 0},
    {P56_KIND_BOATHOUSE, P56_PART_BH_ROOF_RIDGE, 1279.00f, -530.00f, 3.800f, 0.90f, 5.10f, 0.150f, 146, 64, 48, P56_TEX_ROOF, 0},
    {P56_KIND_BOATHOUSE, P56_PART_BH_RACK, 1275.88f, -530.00f, 1.500f, 0.12f, 2.40f, 0.300f, 110, 82, 52, P56_TEX_WOOD, 0},
    {P56_KIND_BOATHOUSE, P56_PART_BH_HOOK, 1275.52f, -530.80f, 1.620f, 0.24f, 0.10f, 0.180f, 52, 56, 62, P56_TEX_METAL, 0},
    {P56_KIND_BOATHOUSE, P56_PART_BH_HOOK, 1275.52f, -529.20f, 1.620f, 0.24f, 0.10f, 0.180f, 52, 56, 62, P56_TEX_METAL, 0},
    {P56_KIND_BOATHOUSE, P56_PART_BH_LANTERN, 1282.18f, -530.00f, 2.825f, 0.18f, 0.30f, 0.125f, 255, 196, 110, P56_TEX_FLAT, 1},
    // Gruppe B: Steg, Poller und Kanuablage (12)
    {P56_KIND_JETTY, P56_PART_JT_DECK_W, 1283.85f, -530.00f, 0.275f, 1.55f, 1.10f, 0.075f, 150, 116, 72, P56_TEX_WOOD, 0},
    {P56_KIND_JETTY, P56_PART_JT_DECK_E, 1286.85f, -530.00f, 0.275f, 1.45f, 1.10f, 0.075f, 150, 116, 72, P56_TEX_WOOD, 0},
    {P56_KIND_JETTY, P56_PART_JT_STRINGER, 1285.30f, -530.95f, 0.100f, 3.00f, 0.15f, 0.100f, 110, 82, 52, P56_TEX_WOOD, 0},
    {P56_KIND_JETTY, P56_PART_JT_STRINGER, 1285.30f, -529.05f, 0.100f, 3.00f, 0.15f, 0.100f, 110, 82, 52, P56_TEX_WOOD, 0},
    {P56_KIND_JETTY, P56_PART_JT_BOLLARD, 1287.40f, -531.30f, 0.475f, 0.11f, 0.11f, 0.475f, 110, 82, 52, P56_TEX_WOOD, 0},
    {P56_KIND_JETTY, P56_PART_JT_BOLLARD, 1287.40f, -528.70f, 0.475f, 0.11f, 0.11f, 0.475f, 110, 82, 52, P56_TEX_WOOD, 0},
    {P56_KIND_JETTY, P56_PART_JT_BOLLARD, 1283.40f, -531.30f, 0.475f, 0.11f, 0.11f, 0.475f, 110, 82, 52, P56_TEX_WOOD, 0},
    {P56_KIND_JETTY, P56_PART_JT_BOLLARD, 1283.40f, -528.70f, 0.475f, 0.11f, 0.11f, 0.475f, 110, 82, 52, P56_TEX_WOOD, 0},
    {P56_KIND_JETTY, P56_PART_JT_TRESTLE, 1277.50f, -520.50f, 0.425f, 0.35f, 0.25f, 0.425f, 122, 92, 58, P56_TEX_WOOD, 0},
    {P56_KIND_JETTY, P56_PART_JT_HULL_RED, 1277.50f, -520.50f, 1.050f, 0.35f, 2.10f, 0.200f, 196, 44, 36, P56_TEX_WOOD, 0},
    {P56_KIND_JETTY, P56_PART_JT_TRESTLE, 1280.50f, -539.50f, 0.425f, 0.35f, 0.25f, 0.425f, 122, 92, 58, P56_TEX_WOOD, 0},
    {P56_KIND_JETTY, P56_PART_JT_HULL_YEL, 1280.50f, -539.50f, 1.050f, 0.35f, 2.10f, 0.200f, 240, 200, 60, P56_TEX_WOOD, 0},
    // Gruppe C: Rettungssaeule und Pegelstab (8)
    {P56_KIND_RESCUE, P56_PART_RS_CABINET, 1284.80f, -524.00f, 0.990f, 0.30f, 0.55f, 0.990f, 242, 242, 238, P56_TEX_METAL, 0},
    {P56_KIND_RESCUE, P56_PART_RS_CAP, 1284.80f, -524.00f, 2.040f, 0.38f, 0.63f, 0.060f, 214, 44, 40, P56_TEX_FLAT, 0},
    {P56_KIND_RESCUE, P56_PART_RS_RING, 1285.16f, -524.00f, 1.550f, 0.06f, 0.38f, 0.380f, 240, 84, 32, P56_TEX_FLAT, 1},
    {P56_KIND_RESCUE, P56_PART_RS_GAUGE_W, 1286.20f, -541.50f, 0.265f, 0.12f, 0.18f, 0.265f, 242, 242, 238, P56_TEX_FLAT, 0},
    {P56_KIND_RESCUE, P56_PART_RS_GAUGE_B, 1286.20f, -541.50f, 0.795f, 0.12f, 0.18f, 0.265f, 24, 24, 28, P56_TEX_FLAT, 0},
    {P56_KIND_RESCUE, P56_PART_RS_GAUGE_W, 1286.20f, -541.50f, 1.325f, 0.12f, 0.18f, 0.265f, 242, 242, 238, P56_TEX_FLAT, 0},
    {P56_KIND_RESCUE, P56_PART_RS_GAUGE_B, 1286.20f, -541.50f, 1.855f, 0.12f, 0.18f, 0.265f, 24, 24, 28, P56_TEX_FLAT, 0},
    {P56_KIND_RESCUE, P56_PART_RS_GAUGE_W, 1286.20f, -541.50f, 2.385f, 0.12f, 0.18f, 0.265f, 242, 242, 238, P56_TEX_FLAT, 0},
    // Gruppe D: Anglersteige Nord (y=-510,5) und Sued (y=-546,5) (8)
    {P56_KIND_ANGLER, P56_PART_AN_DECK, 1283.50f, -510.50f, 0.240f, 2.20f, 1.40f, 0.080f, 150, 116, 72, P56_TEX_WOOD, 0},
    {P56_KIND_ANGLER, P56_PART_AN_PILE, 1281.16f, -511.55f, 0.160f, 0.14f, 0.14f, 0.160f, 92, 68, 44, P56_TEX_WOOD, 0},
    {P56_KIND_ANGLER, P56_PART_AN_PILE, 1281.16f, -509.45f, 0.160f, 0.14f, 0.14f, 0.160f, 92, 68, 44, P56_TEX_WOOD, 0},
    {P56_KIND_ANGLER, P56_PART_AN_BENCH, 1285.20f, -510.50f, 0.550f, 0.25f, 0.90f, 0.230f, 138, 104, 66, P56_TEX_WOOD, 0},
    {P56_KIND_ANGLER, P56_PART_AN_DECK, 1283.50f, -546.50f, 0.240f, 2.20f, 1.40f, 0.080f, 150, 116, 72, P56_TEX_WOOD, 0},
    {P56_KIND_ANGLER, P56_PART_AN_PILE, 1281.16f, -547.55f, 0.160f, 0.14f, 0.14f, 0.160f, 92, 68, 44, P56_TEX_WOOD, 0},
    {P56_KIND_ANGLER, P56_PART_AN_PILE, 1281.16f, -545.45f, 0.160f, 0.14f, 0.14f, 0.160f, 92, 68, 44, P56_TEX_WOOD, 0},
    {P56_KIND_ANGLER, P56_PART_AN_BENCH, 1285.20f, -546.50f, 0.550f, 0.25f, 0.90f, 0.230f, 138, 104, 66, P56_TEX_WOOD, 0}
};

// Host-Rueckruf (siehe Kopf). ctx wird unveraendert durchgereicht.
typedef int (*P56AddBoxFn)(void *ctx, float cx, float cy, float cz,
                           float hx, float hy, float hz,
                           int r, int g, int b, int texId, int glow);

struct P56Host {
    P56AddBoxFn addBox;
    void *ctx;
};

// Laufzustand: gebaute Box-Indizes je Tabelleneintrag (-1 =
// keine Box abgelehnt) plus Zaehler je Gruppe fuer Test
// und Diagnose.
struct P56State {
    int built;
    int boxIdx[P56_BOX_COUNT];
    int builtBoxes;
    int boathouseCount;
    int jettyCount;
    int rescueCount;
    int anglerCount;
};

static inline int p56BoxCount(void) {
    return P56_BOX_COUNT;
}

// Standort und Masse einer Tabellenbox lesen (1 = ok, 0 = falsch).
static inline int p56BoxDef(int idx, const P56Def **out) {
    if (idx < 0 || idx >= P56_BOX_COUNT) return 0;
    if (out == NULL) return 0;
    *out = &kP56Props[idx];
    return 1;
}

// Zustand nullen (Box-Indizes und Gruppenzaehler zuruecksetzen).
static inline void p56Reset(P56State *st) {
    int i;
    if (st == NULL) return;
    st->built = 0;
    for (i = 0; i < P56_BOX_COUNT; i++) st->boxIdx[i] = -1;
    st->builtBoxes = 0;
    st->boathouseCount = 0;
    st->jettyCount = 0;
    st->rescueCount = 0;
    st->anglerCount = 0;
}

// Alle 46 Bootshaus-Boxen einmalig an den Host melden:
// genau ein addBox je Tabelleneintrag, keine
// Wandkollisionen, kein Tick. Rueckgabe ist die Zahl
// erfolgreich gebuchter Boxen (0 ohne Zustand oder Host).
// Der Host muss VOR dem Spieler-Block und VOR dem
// Raumgitter-Aufbau aufgerufen werden, damit die Boxen
// statisch im Grid landen.
static inline int p56Build(P56State *st, P56Host *host) {
    int i;
    int built = 0;
    if (st == NULL) return 0;
    p56Reset(st);
    if (host == NULL || host->addBox == NULL) return 0;
    for (i = 0; i < P56_BOX_COUNT; i++) {
        const P56Def *d = &kP56Props[i];
        int idx = host->addBox(host->ctx, d->x, d->y, d->cz,
                               d->hx, d->hy, d->hz,
                               d->r, d->g, d->b, d->texId, d->glow);
        st->boxIdx[i] = idx;
        if (idx >= 0) {
            built++;
            if (d->kind == P56_KIND_BOATHOUSE) st->boathouseCount++;
            else if (d->kind == P56_KIND_JETTY) st->jettyCount++;
            else if (d->kind == P56_KIND_RESCUE) st->rescueCount++;
            else if (d->kind == P56_KIND_ANGLER) st->anglerCount++;
        }
    }
    st->builtBoxes = built;
    st->built = 1;
    return built;
}

#endif // GTA_PS2_GFX_CANAL_BOATHOUSE_P56_H
