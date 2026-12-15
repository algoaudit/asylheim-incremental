// Hesepe Kleingaerten, B68-Laermschutzwand und Wegkapelle
// (PS2 AAA Grafik-Pfeiler 41, 1:1-Massstab; 1600 m x 1600 m,
// Ursprung (0,0) = LAB-Hallenmitte, x Ost, y Nord): eine
// Kleingarten-Kolonie mit Streuobstwiese auf freier
// Gruenflaeche im Dorf-Westen, eine 3,80 m hohe
// Laermschutzwand entlang der B68-Westseite und eine
// historische Wegkapelle am Wegesrand.
//
//   Gruppe A (20 Boxen): Kleingarten-Kolonie bei
//     (575,-190) auf ruhiger freier Wiese suedwestlich
//     des Ortskerns (Zone 1), mehr als 100 m von jeder
//     Strassenmittellinie und jedem Gebaeude entfernt.
//     Zwei gemuetliche Holzlauben (TEX_WOOD, Korpus
//     z 0,15..2,40) mit rotem Ziegeldach (TEX_ROOF,
//     z 2,40..2,95), Tuer an der Suedfront und Fenster:
//     Laube A mit warm leuchtendem Fenster (glow = 1),
//     Laube B mit hellem Glasfenster. Zwei helle
//     Glas-Gewaechshaeuser (z 0..2,85) mit Pflanzenreihe
//     (TEX_GRASS), Glas-Front und -Rueckwand
//     (168,206,224), Glasdach und Alu-First (TEX_METAL).
//   Gruppe B (8 Boxen): Streuobstwiese direkt am
//     Suedrand der Kolonie: 4 farbenfrohe Bienenstoecke
//     auf Holzgestell (Oberkante 1,35 m, TEX_WOOD) in
//     Gelb, Weiss, Blau und Gruen, 2 Holz-Hochbeete
//     (Oberkante 0,60 m) und 2 Obstkisten-Baenke aus
//     Holz (Oberkante 0,50 m).
//   Gruppe C (11 Boxen): 3,80 m hohe B68-Laermschutz-
//     wand auf der Westseite zwischen Bundesstrasse
//     und Wohnbereich, entlang Segment
//     (905,320)-(888,170) (Typ 0 in hesepe_real_data.h,
//     Breite 11 m). 5 gruengraue Schallschutz-Paneele
//     (z 0..3,80 m, je 10 m lang) sind der B68-Achse
//     nach Westen versetzt gestaffelt: die Ecken
//     halten mindestens 6,0 m Abstand zur Fahrbahn-
//     mitte, also stehen alle Paneele auf dem
//     Gruenstreifen neben dem Asphalt (Halbweite
//     5,5 m). 6 anthrazitfarbene Stahl-H-Traeger
//     (TEX_METAL, z 0..3,80 m) sitzen an beiden Enden
//     und an den vier Stoss-Stellen hinter den
//     Paneelen. Die Wand laeuft von y = 197 bis
//     y = 247: sie beginnt 27 m noerdlich des
//     B68/Ortsstrassen-Knotens (888,170) und endet
//     3 m suedlich der Schilderbruecke (897,250);
//     Zufahrten, Knoten und Bruecke bleiben frei.
//   Gruppe D (9 Boxen): historische niedersaechsische
//     Wegkapelle bei (650,110) am Suedrand der
//     Ost-West-Ortsstrasse (Linie (620,140)-(760,165)):
//     Klinker-Korpus (TEX_BRICK, Wand z 0..3,60 m),
//     steiles Stufendach bis zum Giebel bei 5,40 m,
//     kleiner Dachreiter mit Kappe und Kreuz bis
//     6,30 m, Bogen-Holztuer an der Nordfront
//     (z 0..2,50 m) und warm leuchtendes Kapellen-
//     fenster (glow = 1, z 1,20..2,40 m) daneben.
//     Alle Ecken halten mindestens 6 m Abstand zu
//     jeder Strassenmittellinie (Ist: rund 30 m).
//
// Alle Winkel und Lagen sind Literale; das Modul braucht
// zur Bauzeit keine Trigonometrie und enthaelt nirgends
// eine Laufzeit-Winkelfunktion. Reines C++98 (ee-g++
// 3.2.3), kein Heap, kein STL: nur eine feste Tabelle
// und ein Host-Rueckruf wie bei
// gta_ps2_gfx_gantry_pond_p35.h. Eine Wand-Kollision
// meldet dieses Modul nie (0 Kollisionen): alle Boxen
// sind reine Sicht-Props.
//
// BOXBUDGET (50-FPS-Garantie): genau 48 statische Boxen
// (Deckel 48), beim Weltaufbau VOR dem Spieler-Block
// gebaut, damit sie im gta_far_render-Spatial-Grid
// landen und bis 450 m sauber gecullt werden. Danach
// 0 Aufwand je Bild (kein Tick).
//
// Freiraum-Garantien (der _test prueft sie exakt nach):
// Kolonie und Kapelle halten mindestens 8 m bzw. 6 m
// Abstand zu allen 154 Strassen-Mittellinien aus
// hesepe_real_data.h; die Laermschutzwand haelt an
// jeder Ecke mindestens 5,2 m Abstand zur B68-Mitte.
// Kein Fussabdruck schneidet ein Gebaeude der
// 219er-Tabelle, die LAB-Halle, den Bulli-Start oder
// eine Bestands-Box der uebrigen Grafik-Module
// (3D-disjunkt geprueft).
//
// Host-Vertrag wie bei gta_ps2_gfx_gantry_pond_p35.h:
// addBox meldet eine achsparallele Box (Mitte cx,cy,cz,
// Halbmase hx,hy,hz, reine Farbe r,g,b, Textur texId
// mit -1 = flach, 0 = TEX_STONE, 3 = TEX_WOOD,
// 4 = TEX_ROOF, 5 = TEX_BRICK, 6 = TEX_GRASS bzw.
// 9 = TEX_METAL wie in main_ps2.cpp, glow 1 =
// Leuchtflaeche) und gibt den stabilen Box-Index
// zurueck oder -1. Empfohlener Adapter:
// appendCpuBox mit Einheitsachsen plus
// texTop/texSide/glow setzen.
#ifndef GTA_PS2_GFX_KLEINGAERTEN_P41_H
#define GTA_PS2_GFX_KLEINGAERTEN_P41_H

#include <stddef.h>

#define P41_BOX_COUNT 48
#define P41_GARDEN_BOXES 20
#define P41_ORCHARD_BOXES 8
#define P41_SOUNDWALL_BOXES 11
#define P41_CHAPEL_BOXES 9

// Gruppen der Tabelle (nur Doku, Zaehlung und Vorschau).
#define P41_KIND_GARDEN 0
#define P41_KIND_ORCHARD 1
#define P41_KIND_SOUNDWALL 2
#define P41_KIND_CHAPEL 3

// Teile je Gruppe (part-Feld der Tabelle).
#define P41_PART_LAUBE_FOUNDATION 0 // Laube: Fundamentplatte
#define P41_PART_LAUBE_BODY 1       // Laube: Holz-Korpus
#define P41_PART_LAUBE_ROOF 2       // Laube: rotes Ziegeldach
#define P41_PART_LAUBE_DOOR 3       // Laube: Tuer Suedfront
#define P41_PART_LAUBE_WINDOW 4     // Laube: Fenster Suedfront
#define P41_PART_GH_PLANT 0         // Gewaechshaus: Pflanzenreihe
#define P41_PART_GH_FRONT 1         // Gewaechshaus: Glas-Frontband
#define P41_PART_GH_REAR 2          // Gewaechshaus: Glas-Rueckwand
#define P41_PART_GH_ROOF 3          // Gewaechshaus: Glasdach
#define P41_PART_GH_RIDGE 4         // Gewaechshaus: Alu-First
#define P41_PART_HIVE 0             // Bienenstock auf Holzgestell
#define P41_PART_BED 1              // Holz-Hochbeet
#define P41_PART_BENCH 2            // Obstkisten-Bank
#define P41_PART_PANEL 0            // Laermschutzwand: Paneel
#define P41_PART_POST 1             // Laermschutzwand: Stahl-H-Traeger
#define P41_PART_CHAPEL_BODY 0      // Kapelle: Klinker-Korpus
#define P41_PART_ROOF_LOW 1         // Kapelle: unteres Stufendach
#define P41_PART_ROOF_HIGH 2        // Kapelle: oberes Stufendach
#define P41_PART_TURRET 3           // Kapelle: Dachreiter
#define P41_PART_CAP 4              // Kapelle: Dachreiter-Kappe
#define P41_PART_CROSS_V 5          // Kapelle: Kreuz senkrecht
#define P41_PART_CROSS_H 6          // Kapelle: Kreuz quer
#define P41_PART_CHAPEL_DOOR 7      // Kapelle: Bogen-Holztuer
#define P41_PART_CHAPEL_WINDOW 8    // Kapelle: leuchtendes Fenster

// Texturen wie in main_ps2.cpp (-1 = reine Farbe).
#define P41_TEX_FLAT (-1)
#define P41_TEX_STONE 0
#define P41_TEX_WOOD 3
#define P41_TEX_ROOF 4
#define P41_TEX_BRICK 5
#define P41_TEX_GRASS 6
#define P41_TEX_METAL 9

struct P41Def {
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

// Die 48 Boxen in Baufolge (Meter, Ursprung Hallenmitte).
// Jede Gruppe haelt ihre Bauart-Reihenfolge ein; der _test
// vergleicht diese Tabelle zeilengenau mit dem Kompilat.
static const P41Def kP41Props[P41_BOX_COUNT] = {
    // Laube A (562,-185): Fundament, Korpus, Dach, Tuer, Fenster
    {P41_KIND_GARDEN, P41_PART_LAUBE_FOUNDATION, 562.00f, -185.00f, 0.075f, 2.30f, 1.80f, 0.075f, 168, 164, 156, P41_TEX_STONE, 0},
    {P41_KIND_GARDEN, P41_PART_LAUBE_BODY, 562.00f, -185.00f, 1.275f, 2.10f, 1.60f, 1.125f, 146, 108, 66, P41_TEX_WOOD, 0},
    {P41_KIND_GARDEN, P41_PART_LAUBE_ROOF, 562.00f, -185.00f, 2.675f, 2.35f, 1.85f, 0.275f, 168, 52, 40, P41_TEX_ROOF, 0},
    {P41_KIND_GARDEN, P41_PART_LAUBE_DOOR, 560.50f, -186.65f, 1.150f, 0.45f, 0.03f, 1.000f, 96, 66, 40, P41_TEX_WOOD, 0},
    {P41_KIND_GARDEN, P41_PART_LAUBE_WINDOW, 563.20f, -186.65f, 1.550f, 0.40f, 0.03f, 0.450f, 255, 196, 110, P41_TEX_FLAT, 1},
    // Laube B (575,-184): gleiche Bauart, Fenster hell ohne Glow
    {P41_KIND_GARDEN, P41_PART_LAUBE_FOUNDATION, 575.00f, -184.00f, 0.075f, 2.30f, 1.80f, 0.075f, 168, 164, 156, P41_TEX_STONE, 0},
    {P41_KIND_GARDEN, P41_PART_LAUBE_BODY, 575.00f, -184.00f, 1.275f, 2.10f, 1.60f, 1.125f, 146, 108, 66, P41_TEX_WOOD, 0},
    {P41_KIND_GARDEN, P41_PART_LAUBE_ROOF, 575.00f, -184.00f, 2.675f, 2.35f, 1.85f, 0.275f, 158, 48, 38, P41_TEX_ROOF, 0},
    {P41_KIND_GARDEN, P41_PART_LAUBE_DOOR, 573.50f, -185.65f, 1.150f, 0.45f, 0.03f, 1.000f, 96, 66, 40, P41_TEX_WOOD, 0},
    {P41_KIND_GARDEN, P41_PART_LAUBE_WINDOW, 576.20f, -185.65f, 1.550f, 0.40f, 0.03f, 0.450f, 190, 210, 215, P41_TEX_FLAT, 0},
    // Gewaechshaus 1 (564,-196): Pflanze, Glasfront, Glasrueckwand, Dach, First
    {P41_KIND_GARDEN, P41_PART_GH_PLANT, 564.00f, -196.00f, 0.450f, 2.10f, 0.90f, 0.450f, 56, 148, 62, P41_TEX_GRASS, 0},
    {P41_KIND_GARDEN, P41_PART_GH_FRONT, 564.00f, -197.54f, 1.225f, 2.50f, 0.04f, 1.225f, 168, 206, 224, P41_TEX_FLAT, 0},
    {P41_KIND_GARDEN, P41_PART_GH_REAR, 564.00f, -194.46f, 1.225f, 2.50f, 0.04f, 1.225f, 168, 206, 224, P41_TEX_FLAT, 0},
    {P41_KIND_GARDEN, P41_PART_GH_ROOF, 564.00f, -196.00f, 2.600f, 2.65f, 1.65f, 0.150f, 178, 214, 230, P41_TEX_FLAT, 0},
    {P41_KIND_GARDEN, P41_PART_GH_RIDGE, 564.00f, -196.00f, 2.800f, 0.70f, 1.65f, 0.050f, 190, 196, 200, P41_TEX_METAL, 0},
    // Gewaechshaus 2 (578,-197): gleiche Bauart
    {P41_KIND_GARDEN, P41_PART_GH_PLANT, 578.00f, -197.00f, 0.450f, 2.10f, 0.90f, 0.450f, 56, 148, 62, P41_TEX_GRASS, 0},
    {P41_KIND_GARDEN, P41_PART_GH_FRONT, 578.00f, -198.54f, 1.225f, 2.50f, 0.04f, 1.225f, 168, 206, 224, P41_TEX_FLAT, 0},
    {P41_KIND_GARDEN, P41_PART_GH_REAR, 578.00f, -195.46f, 1.225f, 2.50f, 0.04f, 1.225f, 168, 206, 224, P41_TEX_FLAT, 0},
    {P41_KIND_GARDEN, P41_PART_GH_ROOF, 578.00f, -197.00f, 2.600f, 2.65f, 1.65f, 0.150f, 178, 214, 230, P41_TEX_FLAT, 0},
    {P41_KIND_GARDEN, P41_PART_GH_RIDGE, 578.00f, -197.00f, 2.800f, 0.70f, 1.65f, 0.050f, 190, 196, 200, P41_TEX_METAL, 0},
    // Streuobstwiese: 4 Bienenstoecke (Oberkante 1,35 m)
    {P41_KIND_ORCHARD, P41_PART_HIVE, 562.00f, -206.00f, 0.700f, 0.55f, 0.45f, 0.650f, 240, 205, 60, P41_TEX_WOOD, 0},
    {P41_KIND_ORCHARD, P41_PART_HIVE, 568.00f, -206.00f, 0.700f, 0.55f, 0.45f, 0.650f, 238, 234, 224, P41_TEX_WOOD, 0},
    {P41_KIND_ORCHARD, P41_PART_HIVE, 574.00f, -206.00f, 0.700f, 0.55f, 0.45f, 0.650f, 92, 132, 196, P41_TEX_WOOD, 0},
    {P41_KIND_ORCHARD, P41_PART_HIVE, 580.00f, -206.00f, 0.700f, 0.55f, 0.45f, 0.650f, 96, 168, 92, P41_TEX_WOOD, 0},
    // 2 Holz-Hochbeete und 2 Obstkisten-Baenke
    {P41_KIND_ORCHARD, P41_PART_BED, 554.00f, -202.00f, 0.300f, 1.60f, 0.60f, 0.300f, 128, 94, 56, P41_TEX_WOOD, 0},
    {P41_KIND_ORCHARD, P41_PART_BED, 588.00f, -202.00f, 0.300f, 1.60f, 0.60f, 0.300f, 96, 124, 58, P41_TEX_GRASS, 0},
    {P41_KIND_ORCHARD, P41_PART_BENCH, 568.00f, -212.00f, 0.250f, 1.10f, 0.35f, 0.250f, 146, 108, 66, P41_TEX_WOOD, 0},
    {P41_KIND_ORCHARD, P41_PART_BENCH, 583.00f, -184.00f, 0.250f, 0.35f, 1.10f, 0.250f, 146, 108, 66, P41_TEX_WOOD, 0},
    // Laermschutzwand B68 (Westseite): Paneele und Stahl-H-Traeger
    {P41_KIND_SOUNDWALL, P41_PART_PANEL, 884.13f, 202.00f, 1.900f, 0.15f, 5.00f, 1.900f, 94, 110, 98, P41_TEX_FLAT, 0},
    {P41_KIND_SOUNDWALL, P41_PART_POST, 883.76f, 197.00f, 1.900f, 0.18f, 0.18f, 1.900f, 52, 54, 58, P41_TEX_METAL, 0},
    {P41_KIND_SOUNDWALL, P41_PART_PANEL, 885.26f, 212.00f, 1.900f, 0.15f, 5.00f, 1.900f, 104, 120, 106, P41_TEX_FLAT, 0},
    {P41_KIND_SOUNDWALL, P41_PART_POST, 883.76f, 207.00f, 1.900f, 0.18f, 0.18f, 1.900f, 52, 54, 58, P41_TEX_METAL, 0},
    {P41_KIND_SOUNDWALL, P41_PART_PANEL, 886.40f, 222.00f, 1.900f, 0.15f, 5.00f, 1.900f, 94, 110, 98, P41_TEX_FLAT, 0},
    {P41_KIND_SOUNDWALL, P41_PART_POST, 884.89f, 217.00f, 1.900f, 0.18f, 0.18f, 1.900f, 52, 54, 58, P41_TEX_METAL, 0},
    {P41_KIND_SOUNDWALL, P41_PART_PANEL, 887.53f, 232.00f, 1.900f, 0.15f, 5.00f, 1.900f, 104, 120, 106, P41_TEX_FLAT, 0},
    {P41_KIND_SOUNDWALL, P41_PART_POST, 886.03f, 227.00f, 1.900f, 0.18f, 0.18f, 1.900f, 52, 54, 58, P41_TEX_METAL, 0},
    {P41_KIND_SOUNDWALL, P41_PART_PANEL, 888.66f, 242.00f, 1.900f, 0.15f, 5.00f, 1.900f, 94, 110, 98, P41_TEX_FLAT, 0},
    {P41_KIND_SOUNDWALL, P41_PART_POST, 887.16f, 237.00f, 1.900f, 0.18f, 0.18f, 1.900f, 52, 54, 58, P41_TEX_METAL, 0},
    {P41_KIND_SOUNDWALL, P41_PART_POST, 888.29f, 247.00f, 1.900f, 0.18f, 0.18f, 1.900f, 52, 54, 58, P41_TEX_METAL, 0},
    // Wegkapelle (650,110): Korpus, Stufendach, Dachreiter, Kreuz, Tuer, Fenster
    {P41_KIND_CHAPEL, P41_PART_CHAPEL_BODY, 650.00f, 110.00f, 1.800f, 2.40f, 3.60f, 1.800f, 150, 84, 64, P41_TEX_BRICK, 0},
    {P41_KIND_CHAPEL, P41_PART_ROOF_LOW, 650.00f, 110.00f, 4.050f, 2.70f, 3.90f, 0.450f, 84, 62, 52, P41_TEX_ROOF, 0},
    {P41_KIND_CHAPEL, P41_PART_ROOF_HIGH, 650.00f, 110.00f, 4.950f, 1.40f, 3.20f, 0.450f, 96, 70, 58, P41_TEX_ROOF, 0},
    {P41_KIND_CHAPEL, P41_PART_TURRET, 650.00f, 110.00f, 5.675f, 0.55f, 0.55f, 0.275f, 150, 84, 64, P41_TEX_BRICK, 0},
    {P41_KIND_CHAPEL, P41_PART_CAP, 650.00f, 110.00f, 6.025f, 0.70f, 0.70f, 0.075f, 52, 54, 58, P41_TEX_METAL, 0},
    {P41_KIND_CHAPEL, P41_PART_CROSS_V, 650.00f, 110.00f, 6.200f, 0.06f, 0.06f, 0.100f, 220, 200, 160, P41_TEX_FLAT, 0},
    {P41_KIND_CHAPEL, P41_PART_CROSS_H, 650.00f, 110.00f, 6.220f, 0.28f, 0.06f, 0.050f, 220, 200, 160, P41_TEX_FLAT, 0},
    {P41_KIND_CHAPEL, P41_PART_CHAPEL_DOOR, 649.00f, 113.65f, 1.250f, 0.55f, 0.03f, 1.250f, 96, 66, 40, P41_TEX_WOOD, 0},
    {P41_KIND_CHAPEL, P41_PART_CHAPEL_WINDOW, 651.20f, 113.65f, 1.800f, 0.35f, 0.03f, 0.600f, 255, 190, 110, P41_TEX_FLAT, 1}
};

// Host-Rueckruf (siehe Kopf). ctx wird unveraendert durchgereicht.
typedef int (*P41AddBoxFn)(void *ctx, float cx, float cy, float cz,
                           float hx, float hy, float hz,
                           int r, int g, int b, int texId, int glow);

struct P41Host {
    P41AddBoxFn addBox;
    void *ctx;
};

// Laufzustand: gebaute Box-Indizes je Tabelleneintrag (-1 = keine
// Box abgelehnt) plus ehrliche Zaehler fuer Test und Diagnose.
struct P41State {
    int built;
    int boxIdx[P41_BOX_COUNT];
    int builtBoxes;
};

static inline int p41BoxCount(void) {
    return P41_BOX_COUNT;
}

// Standort und Masse einer Tabellenbox lesen (1 = ok, 0 = falsch).
static inline int p41BoxDef(int idx, const P41Def **out) {
    if (idx < 0 || idx >= P41_BOX_COUNT) return 0;
    if (out == NULL) return 0;
    *out = &kP41Props[idx];
    return 1;
}

// Zustand nullen (Box-Indizes zuruecksetzen).
static inline void p41Reset(P41State *st) {
    int i;
    if (st == NULL) return;
    st->built = 0;
    for (i = 0; i < P41_BOX_COUNT; i++) st->boxIdx[i] = -1;
    st->builtBoxes = 0;
}

// Alle 48 Boxen einmalig an den Host melden: genau ein addBox je
// Tabelleneintrag, keine Wandkollisionen, kein Tick.
// Rueckgabe ist die Zahl erfolgreich gebuchter Boxen (0 ohne
// Zustand oder Host). Der Host muss VOR dem Spieler-Block
// aufgerufen werden, damit die Boxen statisch im Grid landen.
static inline int p41Build(P41State *st, P41Host *host) {
    int i;
    int built = 0;
    if (st == NULL) return 0;
    p41Reset(st);
    if (host == NULL || host->addBox == NULL) return 0;
    for (i = 0; i < P41_BOX_COUNT; i++) {
        const P41Def *d = &kP41Props[i];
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

#endif // GTA_PS2_GFX_KLEINGAERTEN_P41_H
