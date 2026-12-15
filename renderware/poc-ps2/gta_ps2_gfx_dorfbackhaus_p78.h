// Dorfbackhaus (offen): rechteckiger gestufter
// Steinofen mit breitem leuchtendem Ofenmaul an der
// Suedseite, eiserner Sturz ueber dem Maul und
// kurzem Schornstein (bis 3,80 m) unter offenem
// Pfostendach (4 Pfosten, 2 Dachplatten, keine
// Waende) ueber dem Backplatz mit langem
// Brotschieber (Blatt, Griff, Laib darauf),
// Backtisch mit Teigmulde und Hocker,
// Verkaufstisch mit Brotware, Haengeschild,
// Kistenkorb und 2-stufigem Vordach, Holzlager
// mit Hackklotz, Mehlplatz mit Saecken und
// Teigmulde, Zaun mit Tor und 2 Hofleuchten
// (PS2-Grafik).
// Ursprung (0,0) = Hallenmitte, x Ost, y Nord. Alle
// Masse in Metern im echten 1:1-Massstab (Spieler 1,75 m).
// Reines C++98 (ee-g++ 3.2.3), kein Heap, kein STL, keine
// Laufzeit-Trig: nur eine const-Tabelle und Host-Rueckrufe.
//
// Budget (statisch, 0 Laufzeit-Kosten): genau 46 Boxen
// (P78_BOX_COUNT = 46), 0 neue Wandkollisionen, 0 neue
// Texturen. Der Boot-Hook laeuft im Weltaufbau VOR dem
// Spieler-Block, also landen alle Boxen im statischen
// Bereich (< playerCpuStart) im gta_far_render-Grid:
// kein Tick, keine Updates, keine neuen Texturen im VRAM.
// Nur emissives Licht (4 glow-Flaechen), keine PointLights.
//
// Lage (gegen hesepe_real_data.h, village_data.h mit
// kOsmRoadSegs und kVillageBuildings sowie allen
// Bestands-Headern geprueft): Die Anlage steht
// nordostlich der Halle auf freier Flaeche mit Mitte
// (420,180), Fussabdruck x [399,441], y [165,193]:
// Steinofen im Nordwesten, offenes Pfostendach mit
// Backplatz und Brotschieber davor im Westen,
// Verkaufstisch im Osten, Holzlager im Nordosten,
// Mehlplatz im Suedosten, Zaun auf der Suedgrenze
// mit Tor und auf der Ostgrenze, 2 Leuchten in den
// Hofecken. Nordost-Lage: der Fussabdruck haelt zu
// beiden Achsen ueber 30 m Abstand (x ab 399 m,
// y ab 165 m). Kleinster Abstand jeder Box-Kante zu
// allen Strassenachsen aus beiden Datensaetzen:
// ueber 34 m (OSM) und ueber 75 m (Real), gefordert
// >= 4,5 m; zur Gleisachse (Typ 5) ueber 760 m fern
// (gefordert >= 5,5 m). Zu allen Gebaeuden beider
// Tabellen bleiben ueber 48 m Abstand (gefordert
// >= 3 m, 3D-disjunkt). Der Fussabdruck liegt
// ausserhalb der Hallen-Ausschlusszone x [-45,45],
// y [-45,45]. Zu den Mittelpunkten aller Bestands-
// Pfeiler bleiben ueber 54 m Abstand (Kante, naechste
// Imkerei P74), und es gibt keine 3D-Ueberlappung
// mit Bestands-Boxen.
//
// Abgrenzung zu Bestandsmotiven (kein Doppel): Das
// offene Dorfbackhaus ist ein waendeloses
// Pfostendach ueber einem rechteckigen Steinofen
// (7,2 m breit, Ofenmaul suedlich, Schornstein bis
// 3,80 m) - nicht das geschlossene Altdorf-
// Backhaus P59 (Haeuschen mit Waenden ringsum,
// steilem Ziegelgiebel 3,35 m, Ofenklappe an der
// Ostwand) und nicht der gestufte Kuppel-Brennofen
// der Toepferei P76 (rund gestaffelt, Abzug 4,95 m,
// Feuerloch klein an der Suedseite) sowie nicht
// die Ofenhalle der Ziegelei P69 (12-m-Schornstein).
// Der lange Brotschieber mit Laib, der Backtisch
// mit Teigmulde unter dem Dach und der Mehlplatz
// sind eigene Back-Motive (P59 hat nur Holzstapel
// auf der Terrasse, P76 Drehscheibe und Gestelle);
// der Verkaufstisch ist der Brot-Verkaufstisch am
// eigenen Hof ohne Rueckwand-Verkaufsbude (P76-
// Marktstand mit Topfware und rotem Vordach, P53
// ist der Dorf-Wochenmarkt am Brunnen).
//
// Bestandteile (46 Boxen):
//   Gruppe A Steinofen (10): Plinthe, 2 Koerper-
//     stufen (z 0,20..2,40), Deckplatte (z 2,40..2,70),
//     warmer Aufsatz (z 2,70..3,00), kurzer
//     Schornstein mit Kappe (bis 3,80 m),
//     leuchtendes Ofenmaul an der Suedseite
//     (glow = 1), Eisensturz ueber dem Maul und
//     Vortritt vor dem Maul.
//   Gruppe B Offenes Dach (6): 4 Pfosten
//     (z 0,00..3,10) und 2 Dachplatten
//     (bis 3,55 m), keine Waende.
//   Gruppe C Brotschieber/Backplatz (6): langes
//     Schieberblatt (z 0,95..1,05) mit Griff und
//     Laib darauf (bis 1,35 m), Backtisch mit
//     Teigmulde (bis 1,25 m) und Hocker.
//   Gruppe D Verkaufstisch (9): Theke (z 0,00..1,10)
//     mit Brotware, Rueckbrett, 2 Frontpfosten,
//     Vordach in 2 Stufen (bis 3,20 m),
//     leuchtendem Haengeschild (glow = 1) und
//     Kistenkorb am Westende.
//   Gruppe E Holzlager (4): Stapel in 2 Lagen
//     (bis 1,20 m), Deckbohle (bis 1,44 m) und
//     Hackklotz.
//   Gruppe F Mehlplatz (3): Mehlsack in 2 Stufen
//     (bis 1,14 m) und Teigmulde.
//   Gruppe G Zaun und Tor (4): Zaunplatten an der
//     Sued- und Ostgrenze (z 0,00..1,60) und blaues
//     Eingangstor im Suedzaun.
//   Gruppe H Leuchten (4): 2 Stahlmasten
//     (Schaft z 0,00..3,20) mit warm-weissen
//     Leuchtkopfen (glow = 1, z 3,20..3,42).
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
// konstruktiven Verbindungsflaechen (Stufen,
// Schieber/Laib, Tisch/Mulde, Mast/Leuchtkopf).
#ifndef GTA_PS2_GFX_DORFBACKHAUS_P78_H
#define GTA_PS2_GFX_DORFBACKHAUS_P78_H

#include <stddef.h>

#define P78_BOX_COUNT 46
#define P78_OVEN_BOXES 10
#define P78_CANOPY_BOXES 6
#define P78_WORK_BOXES 6
#define P78_STALL_BOXES 9
#define P78_WOOD_BOXES 4
#define P78_FLOUR_BOXES 3
#define P78_FENCE_BOXES 4
#define P78_LAMP_BOXES 4

#define P78_KIND_OVEN 0
#define P78_KIND_CANOPY 1
#define P78_KIND_WORK 2
#define P78_KIND_STALL 3
#define P78_KIND_WOOD 4
#define P78_KIND_FLOUR 5
#define P78_KIND_FENCE 6
#define P78_KIND_LAMP 7

#define P78_PART_OVEN_PLINTH 0
#define P78_PART_OVEN_BODY_LOW 1
#define P78_PART_OVEN_BODY_HIGH 2
#define P78_PART_OVEN_TOP_SLAB 3
#define P78_PART_OVEN_CHIMNEY 4
#define P78_PART_OVEN_CHIMNEY_CAP 5
#define P78_PART_OVEN_MOUTH 6
#define P78_PART_OVEN_LINTEL 7
#define P78_PART_OVEN_HEARTH_STEP 8
#define P78_PART_OVEN_WARMING_STEP 9
#define P78_PART_CANOPY_POST_SW 0
#define P78_PART_CANOPY_POST_SE 1
#define P78_PART_CANOPY_POST_NW 2
#define P78_PART_CANOPY_POST_NE 3
#define P78_PART_CANOPY_ROOF_LOW 4
#define P78_PART_CANOPY_ROOF_TOP 5
#define P78_PART_WORK_PEEL_BLADE 0
#define P78_PART_WORK_PEEL_HANDLE 1
#define P78_PART_WORK_PEEL_LOAF 2
#define P78_PART_WORK_TABLE 3
#define P78_PART_WORK_TROUGH 4
#define P78_PART_WORK_STOOL 5
#define P78_PART_STALL_COUNTER 0
#define P78_PART_STALL_BACK 1
#define P78_PART_STALL_WARE 2
#define P78_PART_STALL_SIGN 3
#define P78_PART_STALL_POST_W 4
#define P78_PART_STALL_POST_E 5
#define P78_PART_STALL_CANOPY_LOW 6
#define P78_PART_STALL_CANOPY_HIGH 7
#define P78_PART_STALL_CRATE 8
#define P78_PART_WOOD_STACK_LOW 0
#define P78_PART_WOOD_STACK_TOP 1
#define P78_PART_WOOD_COVER 2
#define P78_PART_WOOD_BLOCK 3
#define P78_PART_FLOUR_SACK_LOW 0
#define P78_PART_FLOUR_SACK_TOP 1
#define P78_PART_FLOUR_TROUGH 2
#define P78_PART_FENCE_WEST 0
#define P78_PART_FENCE_GATE 1
#define P78_PART_FENCE_EAST 2
#define P78_PART_FENCE_SIDE_E 3
#define P78_PART_LAMP_POST 0
#define P78_PART_LAMP_HEAD 1

// Texturen wie TEX_* in main_ps2.cpp (0 Stein, 3 Holz, 9 Metall).
#define P78_TEX_STONE 0
#define P78_TEX_WOOD 3
#define P78_TEX_METAL 9
#define P78_TEX_FLAT (-1)

struct P78Def {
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

// Die 46 Backhaus-Boxen in Baufolge (Meter, Ursprung
// Anlagenmitte (420,180): Ofen (410,186), Dach
// (411,175.85), Backplatz (410,177.5), Verkaufs-
// tisch (431,176), Holzlager (433,190), Mehlplatz
// (433.5,168.5)). Der _test vergleicht diese Tabelle
// zeilengenau mit dem Kompilat.
static const P78Def kP78Backhaus[P78_BOX_COUNT] = {
    {P78_KIND_OVEN, P78_PART_OVEN_PLINTH, 410.0f, 186.0f, 0.1f, 3.9f, 2.9f, 0.1f, 150, 146, 138, P78_TEX_STONE, 0},
    {P78_KIND_OVEN, P78_PART_OVEN_BODY_LOW, 410.0f, 186.0f, 0.95f, 3.6f, 2.6f, 0.75f, 172, 102, 78, P78_TEX_STONE, 0},
    {P78_KIND_OVEN, P78_PART_OVEN_BODY_HIGH, 410.0f, 186.0f, 2.05f, 3.2f, 2.2f, 0.35f, 188, 118, 90, P78_TEX_STONE, 0},
    {P78_KIND_OVEN, P78_PART_OVEN_TOP_SLAB, 410.0f, 186.0f, 2.55f, 3.5f, 2.5f, 0.15f, 104, 96, 90, P78_TEX_STONE, 0},
    {P78_KIND_OVEN, P78_PART_OVEN_CHIMNEY, 412.8f, 188.2f, 3.15f, 0.45f, 0.45f, 0.45f, 150, 76, 58, P78_TEX_STONE, 0},
    {P78_KIND_OVEN, P78_PART_OVEN_CHIMNEY_CAP, 412.8f, 188.2f, 3.7f, 0.62f, 0.62f, 0.1f, 70, 72, 78, P78_TEX_METAL, 0},
    {P78_KIND_OVEN, P78_PART_OVEN_MOUTH, 410.0f, 183.34f, 1.0f, 1.1f, 0.06f, 0.55f, 255, 140, 40, P78_TEX_FLAT, 1},
    {P78_KIND_OVEN, P78_PART_OVEN_LINTEL, 410.0f, 183.33f, 1.725f, 1.35f, 0.07f, 0.175f, 62, 64, 68, P78_TEX_METAL, 0},
    {P78_KIND_OVEN, P78_PART_OVEN_HEARTH_STEP, 410.0f, 181.3f, 0.15f, 2.4f, 1.3f, 0.15f, 150, 146, 138, P78_TEX_STONE, 0},
    {P78_KIND_OVEN, P78_PART_OVEN_WARMING_STEP, 408.2f, 187.0f, 2.85f, 1.3f, 1.1f, 0.15f, 158, 84, 66, P78_TEX_STONE, 0},
    {P78_KIND_CANOPY, P78_PART_CANOPY_POST_SW, 402.2f, 171.2f, 1.55f, 0.12f, 0.12f, 1.55f, 96, 74, 50, P78_TEX_WOOD, 0},
    {P78_KIND_CANOPY, P78_PART_CANOPY_POST_SE, 419.8f, 171.2f, 1.55f, 0.12f, 0.12f, 1.55f, 96, 74, 50, P78_TEX_WOOD, 0},
    {P78_KIND_CANOPY, P78_PART_CANOPY_POST_NW, 402.2f, 180.5f, 1.55f, 0.12f, 0.12f, 1.55f, 96, 74, 50, P78_TEX_WOOD, 0},
    {P78_KIND_CANOPY, P78_PART_CANOPY_POST_NE, 419.8f, 180.5f, 1.55f, 0.12f, 0.12f, 1.55f, 96, 74, 50, P78_TEX_WOOD, 0},
    {P78_KIND_CANOPY, P78_PART_CANOPY_ROOF_LOW, 411.0f, 175.85f, 3.225f, 9.6f, 5.15f, 0.125f, 134, 98, 62, P78_TEX_WOOD, 0},
    {P78_KIND_CANOPY, P78_PART_CANOPY_ROOF_TOP, 411.0f, 175.85f, 3.45f, 8.6f, 4.15f, 0.1f, 110, 80, 50, P78_TEX_WOOD, 0},
    {P78_KIND_WORK, P78_PART_WORK_PEEL_BLADE, 410.0f, 181.2f, 1.0f, 0.55f, 1.9f, 0.05f, 196, 164, 112, P78_TEX_WOOD, 0},
    {P78_KIND_WORK, P78_PART_WORK_PEEL_HANDLE, 410.0f, 178.55f, 1.02f, 0.09f, 0.75f, 0.05f, 110, 82, 54, P78_TEX_WOOD, 0},
    {P78_KIND_WORK, P78_PART_WORK_PEEL_LOAF, 410.0f, 182.2f, 1.2f, 0.45f, 0.65f, 0.15f, 216, 164, 96, P78_TEX_FLAT, 0},
    {P78_KIND_WORK, P78_PART_WORK_TABLE, 410.0f, 174.5f, 0.475f, 2.8f, 1.2f, 0.475f, 150, 116, 78, P78_TEX_WOOD, 0},
    {P78_KIND_WORK, P78_PART_WORK_TROUGH, 410.0f, 174.5f, 1.1f, 2.2f, 0.85f, 0.15f, 232, 214, 178, P78_TEX_FLAT, 0},
    {P78_KIND_WORK, P78_PART_WORK_STOOL, 410.0f, 172.4f, 0.275f, 0.5f, 0.5f, 0.275f, 110, 82, 54, P78_TEX_WOOD, 0},
    {P78_KIND_STALL, P78_PART_STALL_COUNTER, 431.0f, 176.0f, 0.55f, 4.8f, 1.1f, 0.55f, 150, 116, 78, P78_TEX_WOOD, 0},
    {P78_KIND_STALL, P78_PART_STALL_BACK, 431.0f, 177.35f, 1.1f, 4.8f, 0.08f, 1.1f, 120, 92, 62, P78_TEX_WOOD, 0},
    {P78_KIND_STALL, P78_PART_STALL_WARE, 431.0f, 176.2f, 1.28f, 4.2f, 0.65f, 0.18f, 216, 164, 96, P78_TEX_FLAT, 0},
    {P78_KIND_STALL, P78_PART_STALL_SIGN, 431.0f, 177.21f, 1.85f, 1.8f, 0.06f, 0.2f, 255, 238, 200, P78_TEX_FLAT, 1},
    {P78_KIND_STALL, P78_PART_STALL_POST_W, 426.7f, 174.6f, 1.35f, 0.09f, 0.09f, 1.35f, 96, 74, 50, P78_TEX_WOOD, 0},
    {P78_KIND_STALL, P78_PART_STALL_POST_E, 435.3f, 174.6f, 1.35f, 0.09f, 0.09f, 1.35f, 96, 74, 50, P78_TEX_WOOD, 0},
    {P78_KIND_STALL, P78_PART_STALL_CANOPY_LOW, 431.0f, 176.0f, 2.825f, 5.4f, 1.9f, 0.125f, 226, 214, 182, P78_TEX_WOOD, 0},
    {P78_KIND_STALL, P78_PART_STALL_CANOPY_HIGH, 431.0f, 176.0f, 3.075f, 4.6f, 1.3f, 0.125f, 122, 142, 104, P78_TEX_WOOD, 0},
    {P78_KIND_STALL, P78_PART_STALL_CRATE, 425.4f, 176.0f, 0.35f, 0.7f, 0.9f, 0.35f, 148, 112, 70, P78_TEX_WOOD, 0},
    {P78_KIND_WOOD, P78_PART_WOOD_STACK_LOW, 433.0f, 190.0f, 0.35f, 3.4f, 1.5f, 0.35f, 128, 94, 58, P78_TEX_WOOD, 0},
    {P78_KIND_WOOD, P78_PART_WOOD_STACK_TOP, 433.0f, 190.0f, 0.95f, 3.0f, 1.25f, 0.25f, 148, 112, 70, P78_TEX_WOOD, 0},
    {P78_KIND_WOOD, P78_PART_WOOD_COVER, 433.0f, 190.0f, 1.32f, 3.3f, 1.4f, 0.12f, 96, 74, 50, P78_TEX_WOOD, 0},
    {P78_KIND_WOOD, P78_PART_WOOD_BLOCK, 428.2f, 190.0f, 0.3f, 0.8f, 0.8f, 0.3f, 196, 168, 124, P78_TEX_WOOD, 0},
    {P78_KIND_FLOUR, P78_PART_FLOUR_SACK_LOW, 430.0f, 168.5f, 0.35f, 1.1f, 0.9f, 0.35f, 216, 202, 168, P78_TEX_STONE, 0},
    {P78_KIND_FLOUR, P78_PART_FLOUR_SACK_TOP, 430.0f, 168.5f, 0.92f, 0.85f, 0.7f, 0.22f, 230, 218, 188, P78_TEX_STONE, 0},
    {P78_KIND_FLOUR, P78_PART_FLOUR_TROUGH, 436.5f, 168.5f, 0.45f, 1.6f, 0.95f, 0.45f, 110, 82, 54, P78_TEX_WOOD, 0},
    {P78_KIND_FENCE, P78_PART_FENCE_WEST, 407.0f, 165.6f, 0.8f, 8.0f, 0.05f, 0.8f, 96, 104, 110, P78_TEX_METAL, 0},
    {P78_KIND_FENCE, P78_PART_FENCE_GATE, 417.0f, 165.6f, 0.8f, 2.0f, 0.05f, 0.8f, 52, 96, 150, P78_TEX_METAL, 0},
    {P78_KIND_FENCE, P78_PART_FENCE_EAST, 430.0f, 165.6f, 0.8f, 11.0f, 0.05f, 0.8f, 96, 104, 110, P78_TEX_METAL, 0},
    {P78_KIND_FENCE, P78_PART_FENCE_SIDE_E, 441.4f, 178.0f, 0.8f, 0.05f, 12.4f, 0.8f, 96, 104, 110, P78_TEX_METAL, 0},
    {P78_KIND_LAMP, P78_PART_LAMP_POST, 400.5f, 167.5f, 1.6f, 0.07f, 0.07f, 1.6f, 96, 100, 106, P78_TEX_METAL, 0},
    {P78_KIND_LAMP, P78_PART_LAMP_HEAD, 400.5f, 167.5f, 3.31f, 0.22f, 0.22f, 0.11f, 255, 238, 200, P78_TEX_FLAT, 1},
    {P78_KIND_LAMP, P78_PART_LAMP_POST, 439.5f, 193.0f, 1.6f, 0.07f, 0.07f, 1.6f, 96, 100, 106, P78_TEX_METAL, 0},
    {P78_KIND_LAMP, P78_PART_LAMP_HEAD, 439.5f, 193.0f, 3.31f, 0.22f, 0.22f, 0.11f, 255, 238, 200, P78_TEX_FLAT, 1},
};

// Host-Rueckruf (siehe Kopf). ctx wird unveraendert durchgereicht.
typedef int (*P78AddBoxFn)(void *ctx, float cx, float cy, float cz,
                           float hx, float hy, float hz,
                           int texId, int r, int g, int b, int glow);

struct P78Host {
    P78AddBoxFn addBox;
    void *ctx;
};

// Laufzustand: gebaute Box-Indizes je Tabelleneintrag (-1 =
// keine Box abgelehnt) plus ehrliche Zaehler fuer Test und
// Diagnose.
struct P78State {
    int built;
    int boxIdx[P78_BOX_COUNT];
    int builtBoxes;
};

static inline int p78BoxCount(void) {
    return P78_BOX_COUNT;
}

// Standort und Masse einer Tabellenbox lesen (1 = ok, 0 = falsch).
static inline int p78BoxDef(int idx, const P78Def **out) {
    if (idx < 0 || idx >= P78_BOX_COUNT) return 0;
    if (out == NULL) return 0;
    *out = &kP78Backhaus[idx];
    return 1;
}

// Zustand nullen (Box-Indizes zuruecksetzen).
static inline void p78Reset(P78State *st) {
    int i;
    if (st == NULL) return;
    st->built = 0;
    for (i = 0; i < P78_BOX_COUNT; i++) st->boxIdx[i] = -1;
    st->builtBoxes = 0;
}

// Alle 46 Backhaus-Boxen einmalig an den Host melden:
// genau ein addBox je Tabelleneintrag, keine
// Wandkollisionen, kein Tick. Rueckgabe ist die Zahl
// erfolgreich gebuchter Boxen (0 ohne Zustand oder Host).
// Der Host muss VOR dem Spieler-Block aufgerufen werden,
// damit die Boxen statisch im Grid landen.
static inline int p78Build(P78State *st, P78Host *host) {
    int i;
    int built = 0;
    if (st == NULL) return 0;
    p78Reset(st);
    if (host == NULL || host->addBox == NULL) return 0;
    for (i = 0; i < P78_BOX_COUNT; i++) {
        const P78Def *d = &kP78Backhaus[i];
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

#endif // GTA_PS2_GFX_DORFBACKHAUS_P78_H
