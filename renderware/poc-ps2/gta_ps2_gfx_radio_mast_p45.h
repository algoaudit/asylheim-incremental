// Funkmast, Dorfportal, Wartehaeuschen und Kanalsteine fuer
// Bramsche-Hesepe (PS2 AAA Grafik-Pfeiler 45, 1:1-Massstab;
// 1600 m x 1600 m, Ursprung (0,0) = LAB-Hallenmitte, x Ost,
// y Nord): ein 14,50 m hoher Mobilfunkmast auf freiem Feld im
// Nordwesten, ein 4,60 m hohes Holz-Willkommensportal am
// Ortseingang, zwei niedersaechsische Holz-Wartehaeuschen an
// der B218 und vier Kilometersteine mit Ruhebaenken am
// Westufer des Stichkanals.
//
//   Gruppe A (14 Boxen): Funk- und Mobilfunkmast bei
//     (-420,380) auf freiem Feldrand nordwestlich des LAB
//     (ueber 330 m von jeder Strassenmittellinie und ueber
//     350 m von jedem Gebaeude entfernt). Grauer Technik-
//     Container (TEX_METAL, 5,20 m x 2,44 m, Hoehe 2,65 m,
//     Dachplatte bis 2,81 m) suedostlich des Mastes. Der
//     gestufte Stahl-Gittermast steht auf einem Beton-
//     Sockel (0..0,55 m) und steigt in drei Stufen bis
//     13,80 m auf (0..4,60 m mit 1,70 m Breite, 4,60..9,20 m
//     mit 1,24 m, 9,20..13,80 m mit 0,80 m), ein duenner
//     Aufsatz fuehrt bis 14,10 m. Zwei Antennen-Plattformen
//     (Oberkante 10,50 m und 12,80 m) tragen vier weisse
//     Richtfunk-Trommeln. Das tiefrote Flugsicherungslicht
//     (245,32,32, glow = 1) schliesst den Mast bei
//     z = 14,10..14,50 m ab; die Gesamtspitze liegt bei
//     14,50 m, weit ueber dem 2,15-m-Bulli und dem
//     1,75-m-Spieler.
//   Gruppe B (10 Boxen): Willkommensportal
//     "WILLKOMMEN IN HESEPE" ueber der Dorfstrasse (Typ 4,
//     Segment (620,140)-(760,165), Breite 6 m) bei x = 662,
//     Fahrbahnmitte y = 147,5. Zwei massive Holz-Pfeiler
//     (0,90 m x 0,90 m, 0..4,60 m) mit Kappen stehen bei
//     y = 141,1 und y = 153,9, also 6,3 m abseits der
//     Fahrbahnmitte neben dem Asphalt - kein Pfosten auf
//     der Fahrbahn. Querbalken (4,60..5,05 m), Satteldach-
//     Platte (5,05..5,35 m) und Firstbalken (5,35..5,49 m)
//     spannen bei z >= 4,60 m ueber den Weg; die lichte
//     Durchfahrtshoehe betraegt 4,60 m. Das warm beleuchtete
//     Willkommensschild (glow = 1, z = 4,70..5,15 m) haengt
//     auf der Westseite des Balkens und spiegelt sich als
//     Leuchtflaeche auf der Ostseite.
//   Gruppe C (7 Boxen je Haeuschen, 2 Haeuschen): offene
//     Holz-Wartehaeuschen an zwei freien Ausserorts-Buchten
//     der B218 (Typ 1, Breite 11 m) suedlich der Fahrbahn:
//     bei (-201,-325) am Westabschnitt (Segment
//     (-250,-310)-(-100,-330)) und bei (478,-479) am
//     Mittelabschnitt (Segment (440,-460)-(600,-505)).
//     Rueckwand und zwei Seitenwaende aus Holz, Bankblock,
//     rotes Ziegeldach (z = 2,75..3,15 m, Kopffreiheit
//     2,75 m unter der Dachunterkante) und ein gelbes
//     H-Schild (glow = 1, z = 2,25..2,85 m) an einem
//     Stahlpfosten an der offenen Wegseite. Jede Boxenecke
//     bleibt mindestens 6,3 m von der Fahrbahnmitte
//     entfernt; die Schilderbruecke ueber der B218 bei
//     (665,-522) und die B68-Kreuzung bei (730,-540) liegen
//     ueber 180 m entfernt.
//   Gruppe D (2 Boxen je Station, 4 Stationen): weisse
//     Kanal-Kilometersteine (1,35 m hoch) mit Holz-Ruhebank
//     am freien Westufer des Stichkanals (Typ 6, Mitte
//     x = 1290..1300, Breite 18 m) bei x = 1276 und
//     y = -140, -260, -380 und -560. Die Stationen halten
//     ueber 60 m Abstand zum Holzanleger bei (1284,-500),
//     ueber 360 m zur Schleuse bei (1269,-925) und ueber
//     400 m zur B218-Kanalbruecke bei (1251,-1000).
//
// Alle Winkel und Lagen sind Literale; das Modul braucht zur
// Bauzeit keine Trigonometrie und enthaelt nirgends eine
// Laufzeit-Winkelfunktion. Reines C++98 (ee-g++ 3.2.3), kein
// Heap, kein STL: nur eine feste Tabelle und ein
// Host-Rueckruf wie bei gta_ps2_gfx_village_charm.h. Eine
// Wand-Kollision meldet dieses Modul nie (0 Kollisionen):
// alle Boxen sind reine Sicht-Props.
//
// BOXBUDGET (50-FPS-Garantie): genau 46 statische Boxen
// (Deckel 46), beim Weltaufbau VOR dem Spieler-Block gebaut,
// damit sie im gta_far_render-Spatial-Grid landen und bis
// 450 m sauber gecullt werden. Danach 0 Aufwand je Bild
// (kein Tick).
//
// Freiraum-Garantien (der _test prueft sie exakt nach):
// Jede Boden-Box (Unterkante unter 4,55 m) haelt mit Mitte
// und Ecken mindestens 4,5 m Abstand zu allen 154
// Strassen-Mittellinien aus hesepe_real_data.h; einzige
// Ausnahme sind Portalbalken, Dach, First und Schilder mit
// Unterkante bei oder ueber 4,60 m, die den Dorfweg
// ueberspannen. Mast, Wartehaeuschen und Steine halten
// zusaetzlich die im Kopf genannten grossen Abstaende zu
// Strassen, Gebaeuden und Bestandsbauten; kein Fussabdruck
// schneidet ein Gebaeude der 219er-Tabelle, die LAB-Halle,
// den Bulli-Start oder eine Bestands-Box der uebrigen
// Grafik-Module (3D-disjunkt geprueft).
//
// Host-Vertrag wie bei gta_ps2_gfx_village_charm.h: addBox
// meldet eine achsparallele Box (Mitte cx,cy,cz, Halbmase
// hx,hy,hz, reine Farbe r,g,b, Textur texId mit -1 = flach,
// 0 = TEX_STONE, 3 = TEX_WOOD bzw. 9 = TEX_METAL wie in
// main_ps2.cpp, glow 1 = Leuchtflaeche) und gibt den
// stabilen Box-Index zurueck oder -1. Empfohlener Adapter:
// appendCpuBox mit Einheitsachsen plus texTop/texSide/glow
// setzen.
#ifndef GTA_PS2_GFX_RADIO_MAST_P45_H
#define GTA_PS2_GFX_RADIO_MAST_P45_H

#include <stddef.h>

#define RM45_BOX_COUNT 46
#define RM45_MAST_BOXES 14
#define RM45_PORTAL_BOXES 10
#define RM45_SHELTER_BOXES 7
#define RM45_STONE_STATION_BOXES 2

// Gruppen der Tabelle (nur Doku, Zaehlung und Vorschau).
#define RM45_KIND_MAST 0
#define RM45_KIND_PORTAL 1
#define RM45_KIND_SHELTER 2
#define RM45_KIND_STONE 3

// Teile je Gruppe (part-Feld der Tabelle).
#define RM45_PART_MAST_PLINTH 0   // Mast: Beton-Sockel
#define RM45_PART_MAST_SEG_LO 1   // Mast: Gitterstufe unten
#define RM45_PART_MAST_SEG_MID 2  // Mast: Gitterstufe Mitte
#define RM45_PART_MAST_SEG_HI 3   // Mast: Gitterstufe oben
#define RM45_PART_MAST_SPIKE 4    // Mast: Aufsatz zur Spitze
#define RM45_PART_MAST_PLAT_LO 5  // Mast: Plattform unten (OK 10,50)
#define RM45_PART_MAST_PLAT_HI 6  // Mast: Plattform oben (OK 12,80)
#define RM45_PART_MAST_DRUM 7     // Mast: Richtfunk-Trommel weiss
#define RM45_PART_MAST_CONTAINER 8  // Mast: Technik-Container
#define RM45_PART_MAST_CONT_ROOF 9  // Mast: Container-Dachplatte
#define RM45_PART_MAST_LIGHT 10   // Mast: Flugsicherungslicht rot
#define RM45_PART_PORT_PILLAR 0   // Portal: Holz-Pfeiler
#define RM45_PART_PORT_CAP 1      // Portal: Pfeilerkappe
#define RM45_PART_PORT_BEAM 2     // Portal: Querbalken (UK 4,60)
#define RM45_PART_PORT_ROOF 3     // Portal: Satteldach-Platte
#define RM45_PART_PORT_RIDGE 4    // Portal: Firstbalken
#define RM45_PART_PORT_SIGN_BACK 5  // Portal: Schild-Ruecktafel
#define RM45_PART_PORT_SIGN_FACE 6  // Portal: Schild-Leuchtflaeche
#define RM45_PART_SHEL_BACK 0     // Haeuschen: Rueckwand
#define RM45_PART_SHEL_SIDE 1     // Haeuschen: Seitenwand
#define RM45_PART_SHEL_ROOF 2     // Haeuschen: Ziegeldach (UK 2,75)
#define RM45_PART_SHEL_BENCH 3    // Haeuschen: Bankblock
#define RM45_PART_SHEL_HPOLE 4    // Haeuschen: H-Schild-Pfosten
#define RM45_PART_SHEL_HSIGN 5    // Haeuschen: H-Schild gelb
#define RM45_PART_STONE_BODY 0    // Station: Kilometerstein (1,35)
#define RM45_PART_STONE_BENCH 1   // Station: Uferbank

// Texturen wie in main_ps2.cpp (-1 = reine Farbe).
#define RM45_TEX_FLAT (-1)
#define RM45_TEX_STONE 0
#define RM45_TEX_WOOD 3
#define RM45_TEX_METAL 9

struct Rm45Def {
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
static const Rm45Def kRm45Props[RM45_BOX_COUNT] = {
    // Funkmast (-420,380): Sockel, Stufen, Aufsatz, Plattformen
    {RM45_KIND_MAST, RM45_PART_MAST_PLINTH, -420.00f, 380.00f, 0.275f, 1.60f, 1.60f, 0.275f, 150, 148, 142, RM45_TEX_STONE, 0},
    {RM45_KIND_MAST, RM45_PART_MAST_SEG_LO, -420.00f, 380.00f, 2.300f, 0.85f, 0.85f, 2.300f, 120, 124, 128, RM45_TEX_METAL, 0},
    {RM45_KIND_MAST, RM45_PART_MAST_SEG_MID, -420.00f, 380.00f, 6.900f, 0.62f, 0.62f, 2.300f, 120, 124, 128, RM45_TEX_METAL, 0},
    {RM45_KIND_MAST, RM45_PART_MAST_SEG_HI, -420.00f, 380.00f, 11.500f, 0.40f, 0.40f, 2.300f, 132, 136, 142, RM45_TEX_METAL, 0},
    {RM45_KIND_MAST, RM45_PART_MAST_SPIKE, -420.00f, 380.00f, 13.950f, 0.09f, 0.09f, 0.150f, 90, 94, 100, RM45_TEX_METAL, 0},
    {RM45_KIND_MAST, RM45_PART_MAST_PLAT_LO, -420.00f, 380.00f, 10.420f, 1.35f, 1.35f, 0.080f, 138, 142, 148, RM45_TEX_METAL, 0},
    {RM45_KIND_MAST, RM45_PART_MAST_PLAT_HI, -420.00f, 380.00f, 12.720f, 1.20f, 1.20f, 0.080f, 138, 142, 148, RM45_TEX_METAL, 0},
    {RM45_KIND_MAST, RM45_PART_MAST_DRUM, -418.98f, 380.00f, 10.880f, 0.24f, 0.52f, 0.380f, 240, 240, 238, RM45_TEX_METAL, 0},
    {RM45_KIND_MAST, RM45_PART_MAST_DRUM, -421.02f, 380.00f, 10.880f, 0.24f, 0.52f, 0.380f, 240, 240, 238, RM45_TEX_METAL, 0},
    {RM45_KIND_MAST, RM45_PART_MAST_DRUM, -419.10f, 380.00f, 13.180f, 0.22f, 0.46f, 0.380f, 240, 240, 238, RM45_TEX_METAL, 0},
    {RM45_KIND_MAST, RM45_PART_MAST_DRUM, -420.00f, 381.10f, 13.180f, 0.46f, 0.22f, 0.380f, 240, 240, 238, RM45_TEX_METAL, 0},
    {RM45_KIND_MAST, RM45_PART_MAST_CONTAINER, -415.40f, 378.20f, 1.325f, 2.60f, 1.22f, 1.325f, 196, 200, 204, RM45_TEX_METAL, 0},
    {RM45_KIND_MAST, RM45_PART_MAST_CONT_ROOF, -415.40f, 378.20f, 2.730f, 2.75f, 1.37f, 0.080f, 120, 124, 128, RM45_TEX_METAL, 0},
    {RM45_KIND_MAST, RM45_PART_MAST_LIGHT, -420.00f, 380.00f, 14.300f, 0.30f, 0.30f, 0.200f, 245, 32, 32, RM45_TEX_FLAT, 1},
    // Willkommensportal (662,147,5): Pfeiler, Kappen, Balken, Dach
    {RM45_KIND_PORTAL, RM45_PART_PORT_PILLAR, 662.00f, 141.10f, 2.300f, 0.45f, 0.45f, 2.300f, 110, 80, 50, RM45_TEX_WOOD, 0},
    {RM45_KIND_PORTAL, RM45_PART_PORT_PILLAR, 662.00f, 153.90f, 2.300f, 0.45f, 0.45f, 2.300f, 110, 80, 50, RM45_TEX_WOOD, 0},
    {RM45_KIND_PORTAL, RM45_PART_PORT_CAP, 662.00f, 141.10f, 4.750f, 0.62f, 0.62f, 0.150f, 96, 68, 42, RM45_TEX_WOOD, 0},
    {RM45_KIND_PORTAL, RM45_PART_PORT_CAP, 662.00f, 153.90f, 4.750f, 0.62f, 0.62f, 0.150f, 96, 68, 42, RM45_TEX_WOOD, 0},
    {RM45_KIND_PORTAL, RM45_PART_PORT_BEAM, 662.00f, 147.50f, 4.825f, 0.38f, 7.60f, 0.225f, 128, 92, 58, RM45_TEX_WOOD, 0},
    {RM45_KIND_PORTAL, RM45_PART_PORT_ROOF, 662.00f, 147.50f, 5.200f, 0.85f, 8.10f, 0.150f, 150, 74, 52, RM45_TEX_FLAT, 0},
    {RM45_KIND_PORTAL, RM45_PART_PORT_RIDGE, 662.00f, 147.50f, 5.420f, 0.30f, 8.30f, 0.070f, 96, 68, 42, RM45_TEX_WOOD, 0},
    {RM45_KIND_PORTAL, RM45_PART_PORT_SIGN_BACK, 661.53f, 147.50f, 4.925f, 0.05f, 2.95f, 0.260f, 52, 44, 34, RM45_TEX_FLAT, 0},
    {RM45_KIND_PORTAL, RM45_PART_PORT_SIGN_FACE, 661.45f, 147.50f, 4.925f, 0.04f, 2.80f, 0.220f, 255, 196, 110, RM45_TEX_FLAT, 1},
    {RM45_KIND_PORTAL, RM45_PART_PORT_SIGN_FACE, 662.44f, 147.50f, 4.925f, 0.04f, 2.80f, 0.220f, 255, 196, 110, RM45_TEX_FLAT, 1},
    // Wartehaeuschen B218 West (-201,-325): Waende, Dach, Bank, H
    {RM45_KIND_SHELTER, RM45_PART_SHEL_BACK, -201.10f, -325.32f, 1.375f, 2.20f, 0.06f, 1.375f, 146, 108, 66, RM45_TEX_WOOD, 0},
    {RM45_KIND_SHELTER, RM45_PART_SHEL_SIDE, -203.24f, -324.65f, 1.375f, 0.06f, 0.67f, 1.375f, 128, 94, 58, RM45_TEX_WOOD, 0},
    {RM45_KIND_SHELTER, RM45_PART_SHEL_SIDE, -198.96f, -324.65f, 1.375f, 0.06f, 0.67f, 1.375f, 128, 94, 58, RM45_TEX_WOOD, 0},
    {RM45_KIND_SHELTER, RM45_PART_SHEL_ROOF, -201.10f, -324.60f, 2.950f, 2.45f, 1.05f, 0.200f, 168, 72, 52, RM45_TEX_FLAT, 0},
    {RM45_KIND_SHELTER, RM45_PART_SHEL_BENCH, -201.10f, -324.98f, 0.270f, 1.90f, 0.30f, 0.270f, 146, 108, 66, RM45_TEX_WOOD, 0},
    {RM45_KIND_SHELTER, RM45_PART_SHEL_HPOLE, -198.55f, -324.05f, 1.450f, 0.05f, 0.05f, 1.450f, 120, 124, 128, RM45_TEX_METAL, 0},
    {RM45_KIND_SHELTER, RM45_PART_SHEL_HSIGN, -198.55f, -324.05f, 2.550f, 0.34f, 0.04f, 0.300f, 248, 205, 36, RM45_TEX_FLAT, 1},
    // Wartehaeuschen B218 Mitte (478,-479): gleiche Bauart
    {RM45_KIND_SHELTER, RM45_PART_SHEL_BACK, 477.80f, -479.72f, 1.375f, 2.20f, 0.06f, 1.375f, 146, 108, 66, RM45_TEX_WOOD, 0},
    {RM45_KIND_SHELTER, RM45_PART_SHEL_SIDE, 475.66f, -479.05f, 1.375f, 0.06f, 0.67f, 1.375f, 128, 94, 58, RM45_TEX_WOOD, 0},
    {RM45_KIND_SHELTER, RM45_PART_SHEL_SIDE, 479.94f, -479.05f, 1.375f, 0.06f, 0.67f, 1.375f, 128, 94, 58, RM45_TEX_WOOD, 0},
    {RM45_KIND_SHELTER, RM45_PART_SHEL_ROOF, 477.80f, -479.00f, 2.950f, 2.45f, 1.05f, 0.200f, 168, 72, 52, RM45_TEX_FLAT, 0},
    {RM45_KIND_SHELTER, RM45_PART_SHEL_BENCH, 477.80f, -479.38f, 0.270f, 1.90f, 0.30f, 0.270f, 146, 108, 66, RM45_TEX_WOOD, 0},
    {RM45_KIND_SHELTER, RM45_PART_SHEL_HPOLE, 480.35f, -478.45f, 1.450f, 0.05f, 0.05f, 1.450f, 120, 124, 128, RM45_TEX_METAL, 0},
    {RM45_KIND_SHELTER, RM45_PART_SHEL_HSIGN, 480.35f, -478.45f, 2.550f, 0.34f, 0.04f, 0.300f, 248, 205, 36, RM45_TEX_FLAT, 1},
    // Kanalstationen Westufer: Kilometerstein plus Uferbank
    {RM45_KIND_STONE, RM45_PART_STONE_BODY, 1276.00f, -140.00f, 0.675f, 0.35f, 0.35f, 0.675f, 238, 238, 234, RM45_TEX_STONE, 0},
    {RM45_KIND_STONE, RM45_PART_STONE_BENCH, 1276.90f, -136.60f, 0.225f, 0.32f, 1.10f, 0.225f, 146, 108, 66, RM45_TEX_WOOD, 0},
    {RM45_KIND_STONE, RM45_PART_STONE_BODY, 1276.00f, -260.00f, 0.675f, 0.35f, 0.35f, 0.675f, 238, 238, 234, RM45_TEX_STONE, 0},
    {RM45_KIND_STONE, RM45_PART_STONE_BENCH, 1276.90f, -256.60f, 0.225f, 0.32f, 1.10f, 0.225f, 146, 108, 66, RM45_TEX_WOOD, 0},
    {RM45_KIND_STONE, RM45_PART_STONE_BODY, 1276.00f, -380.00f, 0.675f, 0.35f, 0.35f, 0.675f, 238, 238, 234, RM45_TEX_STONE, 0},
    {RM45_KIND_STONE, RM45_PART_STONE_BENCH, 1276.90f, -376.60f, 0.225f, 0.32f, 1.10f, 0.225f, 146, 108, 66, RM45_TEX_WOOD, 0},
    {RM45_KIND_STONE, RM45_PART_STONE_BODY, 1276.00f, -560.00f, 0.675f, 0.35f, 0.35f, 0.675f, 238, 238, 234, RM45_TEX_STONE, 0},
    {RM45_KIND_STONE, RM45_PART_STONE_BENCH, 1276.90f, -556.60f, 0.225f, 0.32f, 1.10f, 0.225f, 146, 108, 66, RM45_TEX_WOOD, 0}
};

// Host-Rueckruf (siehe Kopf). ctx wird unveraendert durchgereicht.
typedef int (*Rm45AddBoxFn)(void *ctx, float cx, float cy, float cz,
                            float hx, float hy, float hz,
                            int r, int g, int b, int texId, int glow);

struct Rm45Host {
    Rm45AddBoxFn addBox;
    void *ctx;
};

// Laufzustand: gebaute Box-Indizes je Tabelleneintrag (-1 = keine
// Box abgelehnt) plus ehrliche Zaehler fuer Test und Diagnose.
struct Rm45State {
    int built;
    int boxIdx[RM45_BOX_COUNT];
    int builtBoxes;
};

static inline int rm45BoxCount(void) {
    return RM45_BOX_COUNT;
}

// Standort und Masse einer Tabellenbox lesen (1 = ok, 0 = falsch).
static inline int rm45BoxDef(int idx, const Rm45Def **out) {
    if (idx < 0 || idx >= RM45_BOX_COUNT) return 0;
    if (out == NULL) return 0;
    *out = &kRm45Props[idx];
    return 1;
}

// Zustand nullen (Box-Indizes zuruecksetzen).
static inline void rm45Reset(Rm45State *st) {
    int i;
    if (st == NULL) return;
    st->built = 0;
    for (i = 0; i < RM45_BOX_COUNT; i++) st->boxIdx[i] = -1;
    st->builtBoxes = 0;
}

// Alle 46 Boxen einmalig an den Host melden: genau ein addBox je
// Tabelleneintrag, keine Wandkollisionen, kein Tick.
// Rueckgabe ist die Zahl erfolgreich gebuchter Boxen (0 ohne
// Zustand oder Host). Der Host muss VOR dem Spieler-Block
// aufgerufen werden, damit die Boxen statisch im Grid landen.
static inline int rm45Build(Rm45State *st, Rm45Host *host) {
    int i;
    int built = 0;
    if (st == NULL) return 0;
    rm45Reset(st);
    if (host == NULL || host->addBox == NULL) return 0;
    for (i = 0; i < RM45_BOX_COUNT; i++) {
        const Rm45Def *d = &kRm45Props[i];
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

#endif // GTA_PS2_GFX_RADIO_MAST_P45_H
