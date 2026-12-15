// Buecherzellen, Landmaschinen-Unterstand, Bachdurchlass und
// Busfahrplan-Stelen fuer Bramsche-Hesepe (PS2 AAA Grafik-Pfeiler 46,
// 1:1-Massstab; 1600 m x 1600 m, Ursprung (0,0) = LAB-Hallenmitte,
// x Ost, y Nord; Spieler 1,75 m, Bulli/Traktor rund 2,15 m):
// zwei beleuchtete deutsche Buecherzellen (ehemalige Telefonzellen),
// ein 4,60 m hoher offener Landmaschinen-Unterstand auf freier
// Wiese suedwestlich der Halle, ein Naturstein-Bachdurchlass mit
// Holzgelander und Wanderbank im Suedwesten und zwei beleuchtete
// Busfahrplan-Stelen an freien Gehwegraendern.
//
//   Gruppe A (14 Boxen = 2 Zellen x 7): 2,35 m hohe Kabinen
//     (0..2,35 m) aus einer magenta-grauen Rueckwand, einer
//     verglasten Westseite, einer gelben Ostwand, einer warmen
//     verglasten Tuerfront (je Glasflaeche glow = 1), einem
//     gelben Dach- und Kopfband (2,20..2,35 m) sowie zwei bunten
//     Buecherregal-Bloecken im Innenraum (blau und rot-orange).
//     Zelle 1 steht am Kirchplatz bei (1035,-145) mit Tuerfront
//     nach Sueden; Zelle 2 steht auf dem Vorplatz oestlich der
//     LAB-Halle bei (56,3), ebenfalls mit Tuerfront nach Sueden.
//     Beide Fussabdruecke halten mehr als 24 m Abstand zu jeder
//     Fahrbahnmittellinie der 154 Segmente und mehr als 20 m zu
//     jedem Gebaeude der 219er-Tabelle; Tueren und Zebrastreifen
//     bleiben frei.
//   Gruppe B (14 Boxen): offener Landmaschinen- und
//     Traktor-Unterstand bei (-180,-620) auf freier Wiese im
//     Suedwesten, mehr als 60 m von jeder Strassenmittellinie,
//     jedem Gebaeude und jedem Bestands-Prop entfernt. Sechs
//     massive Holzstuetzen (0,28 m x 0,28 m) tragen ein
//     gestuftes hohes Pultdach aus drei Stahlplatten
//     (Unterkante Suedplatte 3,85 m, Firstoberkante 4,60 m) mit
//     Front- und Rueckbalken; die Durchfahrtshoehe bleibt an
//     der suedlichen Traufkante bei 3,85 m und damit weit ueber
//     der 2,15-m-Hoehe von Traktor und Bulli. Die Rueckwand
//     (TEX_WOOD) schliesst die Nordseite bis 3,20 m; zwei
//     Holz-Palettenstapel stehen an der Rueckwand und lassen
//     beide vorderen Stuetzenfelder als volle Traktor-Durchfahrt
//     frei.
//   Gruppe C (10 Boxen): Naturstein-Bachdurchlass bei
//     (-200,-500) auf ruhiger Gruenflaeche, mehr als 70 m von
//     jeder Strassenmittellinie und jedem Gebaeude entfernt.
//     Der Weg laeuft Ost-West ueber eine Steinplatte (Decke
//     0,45 m); der Graben laeuft darunter Nord-Sued als blaue
//     Wasserflaeche (Oberkante 0,06 m) und bleibt beidseits der
//     Platte sichtbar. Zwei Naturstein-Brustmauern flankieren
//     den Wasserlauf an der Platte, zwei Holzgelander mit
//     Oberholm bei 1,05 m und Mittelpfosten stehen auf den
//     Mauern; eine Wanderbank (Sitz und Lehne) am Suedufer
//     blickt auf den Durchlass.
//   Gruppe D (8 Boxen = 2 Stelen x 4): 2,80 m hohe anthrazit-
//     farbene Stahlstelen mit breitem Fuss, warm beleuchtetem
//     Fahrplan-Kasten (glow = 1, z 1,10..2,15 m, Fahrplanmitte
//     bei 1,625 m in Augenhoehe des 1,75-m-Spielers) und gelbem
//     Kopf-Signet (z 2,40..2,80 m). Stele 1 steht am Gehwegrand
//     der Dorfstrasse (Typ 4) bei (546,40; 123,30), Fahrplan
//     nach Sueden zur Strasse; Stele 2 steht am Gehwegrand der
//     B68 (Typ 0) bei (872,50; 111,50), Fahrplan nach Osten zur
//     Strasse. Beide Fussabdruecke halten mehr als 5 m Abstand
//     zur Fahrbahnmitte und blockieren keine Fahrbahn.
//
// Alle Winkel und Lagen sind Literale; das Modul braucht zur
// Bauzeit keine Trigonometrie und enthaelt nirgends eine
// Laufzeit-Winkelfunktion. Reines C++98 (ee-g++ 3.2.3), kein
// Heap, kein STL: nur eine feste Tabelle und ein
// Host-Rueckruf wie bei gta_ps2_gfx_gantry_pond_p35.h. Eine
// Wand-Kollision meldet dieses Modul nie (0 Kollisionen):
// alle Boxen sind reine Sicht-Props.
//
// BOXBUDGET (50-FPS-Garantie): genau 46 statische Boxen
// (Deckel 46), beim Weltaufbau VOR dem Spieler-Block gebaut,
// damit sie im gta_far_render-Spatial-Grid landen und bis
// 450 m sauber gecullt werden. Danach 0 Aufwand je Bild
// (kein Tick).
//
// Host-Vertrag wie bei gta_ps2_gfx_gantry_pond_p35.h: addBox
// meldet eine achsparallele Box (Mitte cx,cy,cz, Halbmase
// hx,hy,hz, reine Farbe r,g,b, Textur texId mit -1 = flach,
// 0 = TEX_STONE, 3 = TEX_WOOD bzw. 9 = TEX_METAL wie in
// main_ps2.cpp, glow 1 = Leuchtflaeche) und gibt den stabilen
// Box-Index zurueck oder -1. Empfohlener Adapter:
// appendCpuBox mit Einheitsachsen plus texTop/texSide/glow
// setzen.
#ifndef GTA_PS2_GFX_BUECHERZELLE_P46_H
#define GTA_PS2_GFX_BUECHERZELLE_P46_H

#include <stddef.h>

#define GP46_BOX_COUNT 46
#define GP46_CELL_BOXES 7
#define GP46_SHED_BOXES 14
#define GP46_CULVERT_BOXES 10
#define GP46_STELE_BOXES 4

// Gruppen der Tabelle (nur Doku, Zaehlung und Vorschau).
#define GP46_KIND_CELL 0
#define GP46_KIND_SHED 1
#define GP46_KIND_CULVERT 2
#define GP46_KIND_STELE 3

// Teile je Gruppe (part-Feld der Tabelle).
#define GP46_PART_CELL_BACK 0    // Zelle: Rueckwand (magenta-grau)
#define GP46_PART_CELL_GLASS_W 1 // Zelle: Westverglasung (warm, glow)
#define GP46_PART_CELL_WALL_E 2  // Zelle: Ostwand (gelb)
#define GP46_PART_CELL_DOOR 3    // Zelle: Tuerfront (warm, glow)
#define GP46_PART_CELL_ROOF 4    // Zelle: Dach- und Kopfband (gelb)
#define GP46_PART_CELL_SHELF_A 5 // Zelle: Buecherregal hinten (blau)
#define GP46_PART_CELL_SHELF_B 6 // Zelle: Buecherregal seitlich (rot)
#define GP46_PART_SHED_POST_F 0  // Unterstand: Frontstuetze (3,85 m)
#define GP46_PART_SHED_POST_B 1  // Unterstand: Rueckstuetze (4,30 m)
#define GP46_PART_SHED_ROOF 2    // Unterstand: Pultdach-Platte (3 Stufen)
#define GP46_PART_SHED_BEAM_F 3  // Unterstand: Frontbalken
#define GP46_PART_SHED_BEAM_B 4  // Unterstand: Rueckbalken
#define GP46_PART_SHED_BACK 5    // Unterstand: Rueckwand (Holz)
#define GP46_PART_SHED_PALLET 6  // Unterstand: Palettenstapel (2)
#define GP46_PART_CUL_WATER 0    // Durchlass: Grabenwasser
#define GP46_PART_CUL_DECK 1     // Durchlass: Wegplatte (Naturstein)
#define GP46_PART_CUL_PARAPET 2  // Durchlass: Brustmauer (2)
#define GP46_PART_CUL_RAIL 3     // Durchlass: Gelaender-Oberholm (1,05 m)
#define GP46_PART_CUL_RPOST 4    // Durchlass: Gelaenderpfosten (2)
#define GP46_PART_CUL_BENCH_S 5  // Durchlass: Banksitz
#define GP46_PART_CUL_BENCH_B 6  // Durchlass: Banklehne
#define GP46_PART_STELE_BODY 0   // Stele: Stelenkorpus (anthrazit)
#define GP46_PART_STELE_GLASS 1  // Stele: Fahrplan-Kasten (warm, glow)
#define GP46_PART_STELE_HEAD 2   // Stele: gelbes Kopf-Signet
#define GP46_PART_STELE_BASE 3   // Stele: breiter Fuss

// Texturen wie in main_ps2.cpp (-1 = reine Farbe).
#define GP46_TEX_FLAT (-1)
#define GP46_TEX_STONE 0
#define GP46_TEX_WOOD 3
#define GP46_TEX_METAL 9

struct Gp46Def {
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
static const Gp46Def kGp46Props[GP46_BOX_COUNT] = {
    // Buecherzelle Kirchplatz (1035,-145): Rueckwand Nord,
    // Glas West, Wand Ost, Tuerfront Sued, Dachband, 2 Regale
    {GP46_KIND_CELL, GP46_PART_CELL_BACK, 1035.00f, -144.43f, 1.100f, 0.62f, 0.05f, 1.100f, 150, 72, 112, GP46_TEX_FLAT, 0},
    {GP46_KIND_CELL, GP46_PART_CELL_GLASS_W, 1034.42f, -145.00f, 1.100f, 0.04f, 0.52f, 1.100f, 255, 214, 150, GP46_TEX_FLAT, 1},
    {GP46_KIND_CELL, GP46_PART_CELL_WALL_E, 1035.58f, -145.00f, 1.100f, 0.04f, 0.52f, 1.100f, 232, 183, 32, GP46_TEX_FLAT, 0},
    {GP46_KIND_CELL, GP46_PART_CELL_DOOR, 1035.00f, -145.58f, 1.100f, 0.58f, 0.04f, 1.020f, 255, 214, 150, GP46_TEX_FLAT, 1},
    {GP46_KIND_CELL, GP46_PART_CELL_ROOF, 1035.00f, -145.00f, 2.275f, 0.68f, 0.68f, 0.075f, 214, 164, 24, GP46_TEX_FLAT, 0},
    {GP46_KIND_CELL, GP46_PART_CELL_SHELF_A, 1035.00f, -144.62f, 1.000f, 0.44f, 0.11f, 0.750f, 52, 104, 158, GP46_TEX_FLAT, 0},
    {GP46_KIND_CELL, GP46_PART_CELL_SHELF_B, 1034.60f, -145.00f, 1.000f, 0.11f, 0.36f, 0.750f, 184, 78, 52, GP46_TEX_FLAT, 0},
    // Buecherzelle LAB-Vorplatz (56,3): gleiche Bauart
    {GP46_KIND_CELL, GP46_PART_CELL_BACK, 56.00f, 3.57f, 1.100f, 0.62f, 0.05f, 1.100f, 150, 72, 112, GP46_TEX_FLAT, 0},
    {GP46_KIND_CELL, GP46_PART_CELL_GLASS_W, 55.42f, 3.00f, 1.100f, 0.04f, 0.52f, 1.100f, 255, 214, 150, GP46_TEX_FLAT, 1},
    {GP46_KIND_CELL, GP46_PART_CELL_WALL_E, 56.58f, 3.00f, 1.100f, 0.04f, 0.52f, 1.100f, 232, 183, 32, GP46_TEX_FLAT, 0},
    {GP46_KIND_CELL, GP46_PART_CELL_DOOR, 56.00f, 2.42f, 1.100f, 0.58f, 0.04f, 1.020f, 255, 214, 150, GP46_TEX_FLAT, 1},
    {GP46_KIND_CELL, GP46_PART_CELL_ROOF, 56.00f, 3.00f, 2.275f, 0.68f, 0.68f, 0.075f, 214, 164, 24, GP46_TEX_FLAT, 0},
    {GP46_KIND_CELL, GP46_PART_CELL_SHELF_A, 56.00f, 3.38f, 1.000f, 0.44f, 0.11f, 0.750f, 52, 104, 158, GP46_TEX_FLAT, 0},
    {GP46_KIND_CELL, GP46_PART_CELL_SHELF_B, 55.60f, 3.00f, 1.000f, 0.11f, 0.36f, 0.750f, 184, 78, 52, GP46_TEX_FLAT, 0},
    // Landmaschinen-Unterstand (-180,-620): 3 Front- und
    // 3 Rueckstuetzen, 3 Pultdach-Platten (3,85 / 4,13 / 4,42 m
    // Mitte), Front- und Rueckbalken, Rueckwand, 2 Paletten
    {GP46_KIND_SHED, GP46_PART_SHED_POST_F, -185.40f, -622.70f, 1.925f, 0.14f, 0.14f, 1.925f, 110, 80, 50, GP46_TEX_WOOD, 0},
    {GP46_KIND_SHED, GP46_PART_SHED_POST_F, -180.00f, -622.70f, 1.925f, 0.14f, 0.14f, 1.925f, 110, 80, 50, GP46_TEX_WOOD, 0},
    {GP46_KIND_SHED, GP46_PART_SHED_POST_F, -174.60f, -622.70f, 1.925f, 0.14f, 0.14f, 1.925f, 110, 80, 50, GP46_TEX_WOOD, 0},
    {GP46_KIND_SHED, GP46_PART_SHED_POST_B, -185.40f, -617.30f, 2.150f, 0.14f, 0.14f, 2.150f, 110, 80, 50, GP46_TEX_WOOD, 0},
    {GP46_KIND_SHED, GP46_PART_SHED_POST_B, -180.00f, -617.30f, 2.150f, 0.14f, 0.14f, 2.150f, 110, 80, 50, GP46_TEX_WOOD, 0},
    {GP46_KIND_SHED, GP46_PART_SHED_POST_B, -174.60f, -617.30f, 2.150f, 0.14f, 0.14f, 2.150f, 110, 80, 50, GP46_TEX_WOOD, 0},
    {GP46_KIND_SHED, GP46_PART_SHED_ROOF, -180.00f, -621.90f, 3.935f, 6.30f, 1.45f, 0.085f, 120, 124, 128, GP46_TEX_METAL, 0},
    {GP46_KIND_SHED, GP46_PART_SHED_ROOF, -180.00f, -620.15f, 4.130f, 6.30f, 0.85f, 0.110f, 128, 132, 136, GP46_TEX_METAL, 0},
    {GP46_KIND_SHED, GP46_PART_SHED_ROOF, -180.00f, -618.05f, 4.420f, 6.30f, 1.45f, 0.180f, 120, 124, 128, GP46_TEX_METAL, 0},
    {GP46_KIND_SHED, GP46_PART_SHED_BEAM_F, -180.00f, -622.70f, 3.700f, 5.85f, 0.14f, 0.150f, 110, 80, 50, GP46_TEX_WOOD, 0},
    {GP46_KIND_SHED, GP46_PART_SHED_BEAM_B, -180.00f, -617.30f, 4.150f, 5.85f, 0.14f, 0.150f, 110, 80, 50, GP46_TEX_WOOD, 0},
    {GP46_KIND_SHED, GP46_PART_SHED_BACK, -180.00f, -617.14f, 1.600f, 5.60f, 0.06f, 1.600f, 146, 108, 66, GP46_TEX_WOOD, 0},
    {GP46_KIND_SHED, GP46_PART_SHED_PALLET, -183.90f, -618.70f, 0.525f, 0.65f, 0.55f, 0.525f, 172, 138, 92, GP46_TEX_WOOD, 0},
    {GP46_KIND_SHED, GP46_PART_SHED_PALLET, -176.10f, -618.70f, 0.400f, 0.65f, 0.55f, 0.400f, 172, 138, 92, GP46_TEX_WOOD, 0},
    // Bachdurchlass (-200,-500): Wasser, Wegplatte, 2 Mauern,
    // 2 Oberholme, 2 Mittelpfosten, Wanderbank (Sitz + Lehne)
    {GP46_KIND_CULVERT, GP46_PART_CUL_WATER, -200.00f, -500.00f, 0.030f, 0.85f, 3.60f, 0.030f, 30, 74, 122, GP46_TEX_FLAT, 0},
    {GP46_KIND_CULVERT, GP46_PART_CUL_DECK, -200.00f, -500.00f, 0.225f, 4.20f, 1.15f, 0.225f, 150, 148, 142, GP46_TEX_STONE, 0},
    {GP46_KIND_CULVERT, GP46_PART_CUL_PARAPET, -200.00f, -498.98f, 0.585f, 1.35f, 0.15f, 0.135f, 168, 165, 156, GP46_TEX_STONE, 0},
    {GP46_KIND_CULVERT, GP46_PART_CUL_PARAPET, -200.00f, -501.02f, 0.585f, 1.35f, 0.15f, 0.135f, 168, 165, 156, GP46_TEX_STONE, 0},
    {GP46_KIND_CULVERT, GP46_PART_CUL_RAIL, -200.00f, -498.98f, 0.995f, 1.45f, 0.055f, 0.055f, 146, 108, 66, GP46_TEX_WOOD, 0},
    {GP46_KIND_CULVERT, GP46_PART_CUL_RAIL, -200.00f, -501.02f, 0.995f, 1.45f, 0.055f, 0.055f, 146, 108, 66, GP46_TEX_WOOD, 0},
    {GP46_KIND_CULVERT, GP46_PART_CUL_RPOST, -200.00f, -498.98f, 0.695f, 0.06f, 0.06f, 0.245f, 110, 80, 50, GP46_TEX_WOOD, 0},
    {GP46_KIND_CULVERT, GP46_PART_CUL_RPOST, -200.00f, -501.02f, 0.695f, 0.06f, 0.06f, 0.245f, 110, 80, 50, GP46_TEX_WOOD, 0},
    {GP46_KIND_CULVERT, GP46_PART_CUL_BENCH_S, -196.90f, -502.30f, 0.290f, 1.05f, 0.26f, 0.170f, 146, 108, 66, GP46_TEX_WOOD, 0},
    {GP46_KIND_CULVERT, GP46_PART_CUL_BENCH_B, -196.90f, -502.52f, 0.690f, 1.05f, 0.06f, 0.230f, 150, 112, 70, GP46_TEX_WOOD, 0},
    // Fahrplan-Stele Dorfstrasse (546,40;123,30): Korpus,
    // Kasten Sued (glow), Kopfband, Fuss
    {GP46_KIND_STELE, GP46_PART_STELE_BODY, 546.40f, 123.30f, 1.400f, 0.45f, 0.17f, 1.400f, 52, 54, 58, GP46_TEX_METAL, 0},
    {GP46_KIND_STELE, GP46_PART_STELE_GLASS, 546.40f, 123.10f, 1.625f, 0.36f, 0.035f, 0.525f, 255, 196, 110, GP46_TEX_FLAT, 1},
    {GP46_KIND_STELE, GP46_PART_STELE_HEAD, 546.40f, 123.30f, 2.600f, 0.48f, 0.20f, 0.200f, 248, 205, 36, GP46_TEX_FLAT, 0},
    {GP46_KIND_STELE, GP46_PART_STELE_BASE, 546.40f, 123.30f, 0.090f, 0.54f, 0.26f, 0.090f, 38, 40, 44, GP46_TEX_METAL, 0},
    // Fahrplan-Stele B68 (872,50;111,50): Korpus,
    // Kasten Ost (glow), Kopfband, Fuss
    {GP46_KIND_STELE, GP46_PART_STELE_BODY, 872.50f, 111.50f, 1.400f, 0.17f, 0.45f, 1.400f, 52, 54, 58, GP46_TEX_METAL, 0},
    {GP46_KIND_STELE, GP46_PART_STELE_GLASS, 872.70f, 111.50f, 1.625f, 0.035f, 0.36f, 0.525f, 255, 196, 110, GP46_TEX_FLAT, 1},
    {GP46_KIND_STELE, GP46_PART_STELE_HEAD, 872.50f, 111.50f, 2.600f, 0.20f, 0.48f, 0.200f, 248, 205, 36, GP46_TEX_FLAT, 0},
    {GP46_KIND_STELE, GP46_PART_STELE_BASE, 872.50f, 111.50f, 0.090f, 0.26f, 0.54f, 0.090f, 38, 40, 44, GP46_TEX_METAL, 0}
};

// Host-Rueckruf (siehe Kopf). ctx wird unveraendert durchgereicht.
typedef int (*Gp46AddBoxFn)(void *ctx, float cx, float cy, float cz,
                            float hx, float hy, float hz,
                            int r, int g, int b, int texId, int glow);

struct Gp46Host {
    Gp46AddBoxFn addBox;
    void *ctx;
};

// Laufzustand: gebaute Box-Indizes je Tabelleneintrag (-1 = keine
// Box abgelehnt) plus ehrliche Zaehler fuer Test und Diagnose.
struct Gp46State {
    int built;
    int boxIdx[GP46_BOX_COUNT];
    int builtBoxes;
};

static inline int gp46BoxCount(void) {
    return GP46_BOX_COUNT;
}

// Standort und Masse einer Tabellenbox lesen (1 = ok, 0 = falsch).
static inline int gp46BoxDef(int idx, const Gp46Def **out) {
    if (idx < 0 || idx >= GP46_BOX_COUNT) return 0;
    if (out == NULL) return 0;
    *out = &kGp46Props[idx];
    return 1;
}

// Zustand nullen (Box-Indizes zuruecksetzen).
static inline void gp46Reset(Gp46State *st) {
    int i;
    if (st == NULL) return;
    st->built = 0;
    for (i = 0; i < GP46_BOX_COUNT; i++) st->boxIdx[i] = -1;
    st->builtBoxes = 0;
}

// Alle 46 Boxen einmalig an den Host melden: genau ein addBox je
// Tabelleneintrag, keine Wandkollisionen, kein Tick.
// Rueckgabe ist die Zahl erfolgreich gebuchter Boxen (0 ohne
// Zustand oder Host). Der Host muss VOR dem Spieler-Block
// aufgerufen werden, damit die Boxen statisch im Grid landen.
static inline int gp46Build(Gp46State *st, Gp46Host *host) {
    int i;
    int built = 0;
    if (st == NULL) return 0;
    gp46Reset(st);
    if (host == NULL || host->addBox == NULL) return 0;
    for (i = 0; i < GP46_BOX_COUNT; i++) {
        const Gp46Def *d = &kGp46Props[i];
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

#endif // GTA_PS2_GFX_BUECHERZELLE_P46_H
