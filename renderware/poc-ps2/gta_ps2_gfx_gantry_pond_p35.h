// Schilderbruecken, Ententeich und Orts-Pylone fuer Bramsche-Hesepe
// (PS2 AAA Grafik-Pfeiler 35, 1:1-Massstab; 1600 m x 1600 m,
// Ursprung (0,0) = LAB-Hallenmitte, x Ost, y Nord): zwei echte
// deutsche Bundesstrassen-Schilderbruecken ueber der B68 und der
// B218, ein Dorf-Ententeich mit Holzsteg und Bank auf gruener
// Wiese suedwestlich des Ortskerns und zwei leuchtende Orts- und
// Bus-Infopylone am Kirchplatz und am LAB.
//
//   Gruppe A (11 Boxen): Schilderbruecke B68 noerdlich des
//     Dorfkerns bei (897,250) ueber der B68-Achse (Typ 0 in
//     hesepe_real_data.h, Segment (905,320)-(888,170), Breite
//     11 m). Zwei massive Stahl-Pfeiler (TEX_METAL, 0,70 m x
//     0,70 m) stehen bei x = 890 und x = 904, also rund 7,0 m
//     beidseits der Fahrbahnmitte neben dem Asphalt - kein
//     Pfosten auf der Fahrbahn. Der Quertraeger (Untergurt
//     z 5,80..6,02, Obergurt z 6,13..6,35, Mittelsteg dazwischen)
//     spannt bei z >= 5,80 m ueber die Strasse. Zwei grosse
//     gelbe Bundesstrassen-Tafeln (248,205,36) mit schwarzem
//     Rahmen (32,34,38) haengen an der Bruecke (Gelbflaeche
//     z 5,685..7,065, Rahmen z 5,60..7,15) und tragen je einen
//     kleinen Nacht-Leuchtstreifen (glow = 1) an der
//     Tafelunterkante (z 5,66..5,84). Die Durchfahrtshoehe
//     unter dem niedrigsten Ueberhang (Rahmenunterkante
//     5,60 m) bleibt ueber der LKW-Forderung von 5,40 m; ein
//     2,15-m-Bulli und der 1,75-m-Spieler passen mit grossem
//     Abstand darunter durch.
//   Gruppe B (11 Boxen): gleiche Bauart ueber der B218
//     (Typ 1, Segment (600,-505)-(730,-540), Breite 11 m) bei
//     x = 665 westlich der B68/B218-Kreuzung (730,-540). Die
//     Pfeiler stehen bei y = -515,5 und y = -529,5, rund
//     6,7 m beidseits der Fahrbahnmitte; Quertraeger, Tafeln
//     und Leuchtstreifen wie Gruppe A, Tafeln dem
//     Ostverkehr zugewandt (Westseite).
//   Gruppe C (16 Boxen): Dorf-Ententeich bei (830,-420) auf
//     freier Wiese suedwestlich des Ortskerns (Zone 4), mehr
//     als 40 m von jeder Strassenmittellinie und jedem
//     Gebaeude entfernt. Abgesenkte dunkelblaue Wasserflaeche
//     (30,74,122) im Schilf-Gruenrand (TEX_GRASS): die
//     Wasseroberkante (0,06 m) liegt 4 cm unter der
//     Randoberkante (0,10 m). Vier Ufer-Findlinge (TEX_STONE)
//     an den Ecken, ein Holz-Aussichtssteg (TEX_WOOD) auf vier
//     Pfaehlen vom Suedufer ueber das Wasser, ein einseitiges
//     Holz-Gelaender (Oberholm plus zwei Pfosten) am Ostrand
//     des Stegs und eine Dorfbank (Sitzblock plus Rueckenlehne)
//     am Suedufer mit Blick aufs Wasser.
//   Gruppe D (8 Boxen = 2 Pylone x 4): 3,20 m hohe
//     anthrazitfarbene Stahl-Stelen (TEX_METAL) mit warm
//     leuchtender Ortsplan-Vitrine (glow = 1, z 1,25..2,35),
//     gelbem Kopfband (248,205,36) und dunkler Abdeckkappe.
//     Pylon 1 "HESEPE ZENTRUM" steht am Kirchplatz bei
//     (1045,-165), Vitrine nach Westen zum Platz und zum
//     Dorfbrunnen; Pylon 2 "LAB BRAMSCHE" steht am Westrand
//     des LAB-Gelaendes bei (-40,-25), Vitrine nach Osten zur
//     Halle. Beide stehen mehr als 35 m von jeder
//     Fahrbahnmitte entfernt und blockieren weder Tueren
//     noch Wege; die Vitrinenmitte liegt bei 1,80 m und ist
//     vom 1,75-m-Spieler gut lesbar.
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
// Die Boden-Pfosten der Schilderbruecken stehen mindestens
// 6,4 m (Ecke) von der Fahrbahnmitte entfernt, nur
// Quertraeger, Tafeln und Leuchtstreifen ueberspannen die
// Strasse und bleiben mit ihrer Unterkante bei oder ueber
// 5,60 m. Teich und Pylone halten mehr als 6 m (Teichrand)
// bzw. mehr als 35 m (Pylonen) Abstand zu allen 154
// Strassen-Mittellinien aus hesepe_real_data.h; kein
// Fussabdruck schneidet ein Gebaeude der 219er-Tabelle, die
// LAB-Halle, den Bulli-Start oder eine Bestands-Box der
// uebrigen Grafik-Module (3D-disjunkt geprueft).
//
// Host-Vertrag wie bei gta_ps2_gfx_village_charm.h: addBox
// meldet eine achsparallele Box (Mitte cx,cy,cz, Halbmase
// hx,hy,hz, reine Farbe r,g,b, Textur texId mit -1 = flach,
// 0 = TEX_STONE, 3 = TEX_WOOD, 6 = TEX_GRASS bzw. 9 =
// TEX_METAL wie in main_ps2.cpp, glow 1 = Leuchtflaeche)
// und gibt den stabilen Box-Index zurueck oder -1.
// Empfohlener Adapter: appendCpuBox mit Einheitsachsen plus
// texTop/texSide/glow setzen.
#ifndef GTA_PS2_GFX_GANTRY_POND_P35_H
#define GTA_PS2_GFX_GANTRY_POND_P35_H

#include <stddef.h>

#define GP35_BOX_COUNT 46
#define GP35_GANTRY_BOXES 11
#define GP35_POND_BOXES 16
#define GP35_PYLON_BOXES 4

// Gruppen der Tabelle (nur Doku, Zaehlung und Vorschau).
#define GP35_KIND_GANTRY_B68 0
#define GP35_KIND_GANTRY_B218 1
#define GP35_KIND_POND 2
#define GP35_KIND_PYLON 3

// Teile je Gruppe (part-Feld der Tabelle).
#define GP35_PART_POST_L 0     // Bruecke: Stahlpfeiler links
#define GP35_PART_POST_R 1     // Bruecke: Stahlpfeiler rechts
#define GP35_PART_CHORD_LO 2   // Bruecke: Untergurt
#define GP35_PART_CHORD_HI 3   // Bruecke: Obergurt
#define GP35_PART_WEB 4        // Bruecke: Mittelsteg
#define GP35_PART_BACK_L 5     // Bruecke: schwarzer Rahmen links
#define GP35_PART_FACE_L 6     // Bruecke: gelbe Tafel links
#define GP35_PART_GLOW_L 7     // Bruecke: Leuchtstreifen links
#define GP35_PART_BACK_R 8     // Bruecke: schwarzer Rahmen rechts
#define GP35_PART_FACE_R 9     // Bruecke: gelbe Tafel rechts
#define GP35_PART_GLOW_R 10    // Bruecke: Leuchtstreifen rechts
#define GP35_PART_POND_RIM 0   // Teich: Schilf-Gruenrand
#define GP35_PART_POND_WATER 1 // Teich: Wasserflaeche
#define GP35_PART_POND_STONE 2 // Teich: Ufer-Findling
#define GP35_PART_POND_DECK 3  // Teich: Stegdeck
#define GP35_PART_POND_PILE 4  // Teich: Stegpfahl
#define GP35_PART_POND_RAIL 5  // Teich: Gelaender-Oberholm
#define GP35_PART_POND_RPOST 6 // Teich: Gelaenderpfosten
#define GP35_PART_BENCH_SEAT 7 // Teich: Banksitz
#define GP35_PART_BENCH_BACK 8 // Teich: Bankrueckenlehne
#define GP35_PART_PYLON_BODY 0   // Pylon: Stelenkorpus
#define GP35_PART_PYLON_GLASS 1  // Pylon: leuchtende Vitrine
#define GP35_PART_PYLON_BAND 2   // Pylon: gelbes Kopfband
#define GP35_PART_PYLON_CAP 3    // Pylon: Abdeckkappe

// Texturen wie in main_ps2.cpp (-1 = reine Farbe).
#define GP35_TEX_FLAT (-1)
#define GP35_TEX_STONE 0
#define GP35_TEX_WOOD 3
#define GP35_TEX_GRASS 6
#define GP35_TEX_METAL 9

struct Gp35Def {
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
static const Gp35Def kGp35Props[GP35_BOX_COUNT] = {
    // Schilderbruecke B68 (897,250): Pfeiler, Gurte, Steg, Tafeln
    {GP35_KIND_GANTRY_B68, GP35_PART_POST_L, 890.00f, 250.00f, 3.175f, 0.35f, 0.35f, 3.175f, 120, 124, 128, GP35_TEX_METAL, 0},
    {GP35_KIND_GANTRY_B68, GP35_PART_POST_R, 904.00f, 250.00f, 3.175f, 0.35f, 0.35f, 3.175f, 120, 124, 128, GP35_TEX_METAL, 0},
    {GP35_KIND_GANTRY_B68, GP35_PART_CHORD_LO, 897.00f, 250.00f, 5.910f, 7.60f, 0.22f, 0.110f, 138, 142, 148, GP35_TEX_METAL, 0},
    {GP35_KIND_GANTRY_B68, GP35_PART_CHORD_HI, 897.00f, 250.00f, 6.240f, 7.60f, 0.22f, 0.110f, 138, 142, 148, GP35_TEX_METAL, 0},
    {GP35_KIND_GANTRY_B68, GP35_PART_WEB, 897.00f, 250.00f, 6.075f, 0.18f, 0.22f, 0.275f, 120, 124, 128, GP35_TEX_METAL, 0},
    {GP35_KIND_GANTRY_B68, GP35_PART_BACK_L, 894.25f, 250.00f, 6.375f, 2.42f, 0.09f, 0.775f, 32, 34, 38, GP35_TEX_FLAT, 0},
    {GP35_KIND_GANTRY_B68, GP35_PART_FACE_L, 894.25f, 249.82f, 6.375f, 2.30f, 0.05f, 0.690f, 248, 205, 36, GP35_TEX_FLAT, 0},
    {GP35_KIND_GANTRY_B68, GP35_PART_GLOW_L, 894.25f, 249.74f, 5.750f, 2.30f, 0.04f, 0.090f, 250, 220, 140, GP35_TEX_FLAT, 1},
    {GP35_KIND_GANTRY_B68, GP35_PART_BACK_R, 899.75f, 250.00f, 6.375f, 2.42f, 0.09f, 0.775f, 32, 34, 38, GP35_TEX_FLAT, 0},
    {GP35_KIND_GANTRY_B68, GP35_PART_FACE_R, 899.75f, 249.82f, 6.375f, 2.30f, 0.05f, 0.690f, 248, 205, 36, GP35_TEX_FLAT, 0},
    {GP35_KIND_GANTRY_B68, GP35_PART_GLOW_R, 899.75f, 249.74f, 5.750f, 2.30f, 0.04f, 0.090f, 250, 220, 140, GP35_TEX_FLAT, 1},
    // Schilderbruecke B218 (665,-522): gleiche Bauart, quer
    {GP35_KIND_GANTRY_B218, GP35_PART_POST_L, 665.00f, -515.50f, 3.175f, 0.35f, 0.35f, 3.175f, 120, 124, 128, GP35_TEX_METAL, 0},
    {GP35_KIND_GANTRY_B218, GP35_PART_POST_R, 665.00f, -529.50f, 3.175f, 0.35f, 0.35f, 3.175f, 120, 124, 128, GP35_TEX_METAL, 0},
    {GP35_KIND_GANTRY_B218, GP35_PART_CHORD_LO, 665.00f, -522.50f, 5.910f, 0.22f, 7.60f, 0.110f, 138, 142, 148, GP35_TEX_METAL, 0},
    {GP35_KIND_GANTRY_B218, GP35_PART_CHORD_HI, 665.00f, -522.50f, 6.240f, 0.22f, 7.60f, 0.110f, 138, 142, 148, GP35_TEX_METAL, 0},
    {GP35_KIND_GANTRY_B218, GP35_PART_WEB, 665.00f, -522.50f, 6.075f, 0.22f, 0.18f, 0.275f, 120, 124, 128, GP35_TEX_METAL, 0},
    {GP35_KIND_GANTRY_B218, GP35_PART_BACK_L, 665.00f, -519.75f, 6.375f, 0.09f, 2.42f, 0.775f, 32, 34, 38, GP35_TEX_FLAT, 0},
    {GP35_KIND_GANTRY_B218, GP35_PART_FACE_L, 664.82f, -519.75f, 6.375f, 0.05f, 2.30f, 0.690f, 248, 205, 36, GP35_TEX_FLAT, 0},
    {GP35_KIND_GANTRY_B218, GP35_PART_GLOW_L, 664.74f, -519.75f, 5.750f, 0.04f, 2.30f, 0.090f, 250, 220, 140, GP35_TEX_FLAT, 1},
    {GP35_KIND_GANTRY_B218, GP35_PART_BACK_R, 665.00f, -525.25f, 6.375f, 0.09f, 2.42f, 0.775f, 32, 34, 38, GP35_TEX_FLAT, 0},
    {GP35_KIND_GANTRY_B218, GP35_PART_FACE_R, 664.82f, -525.25f, 6.375f, 0.05f, 2.30f, 0.690f, 248, 205, 36, GP35_TEX_FLAT, 0},
    {GP35_KIND_GANTRY_B218, GP35_PART_GLOW_R, 664.74f, -525.25f, 5.750f, 0.04f, 2.30f, 0.090f, 250, 220, 140, GP35_TEX_FLAT, 1},
    // Ententeich (830,-420): Rand, Wasser, 4 Findlinge, Steg
    {GP35_KIND_POND, GP35_PART_POND_RIM, 830.00f, -420.00f, 0.025f, 8.50f, 6.00f, 0.075f, 64, 102, 52, GP35_TEX_GRASS, 0},
    {GP35_KIND_POND, GP35_PART_POND_WATER, 830.00f, -420.00f, 0.010f, 6.20f, 4.20f, 0.050f, 30, 74, 122, GP35_TEX_FLAT, 0},
    {GP35_KIND_POND, GP35_PART_POND_STONE, 822.40f, -425.30f, 0.350f, 0.85f, 0.60f, 0.350f, 150, 148, 142, GP35_TEX_STONE, 0},
    {GP35_KIND_POND, GP35_PART_POND_STONE, 837.60f, -425.30f, 0.350f, 0.85f, 0.60f, 0.350f, 150, 148, 142, GP35_TEX_STONE, 0},
    {GP35_KIND_POND, GP35_PART_POND_STONE, 822.40f, -414.70f, 0.350f, 0.85f, 0.60f, 0.350f, 150, 148, 142, GP35_TEX_STONE, 0},
    {GP35_KIND_POND, GP35_PART_POND_STONE, 837.60f, -414.70f, 0.350f, 0.85f, 0.60f, 0.350f, 150, 148, 142, GP35_TEX_STONE, 0},
    {GP35_KIND_POND, GP35_PART_POND_DECK, 830.00f, -421.00f, 0.625f, 1.10f, 3.50f, 0.075f, 146, 108, 66, GP35_TEX_WOOD, 0},
    {GP35_KIND_POND, GP35_PART_POND_PILE, 829.15f, -424.00f, 0.260f, 0.11f, 0.11f, 0.360f, 110, 80, 50, GP35_TEX_WOOD, 0},
    {GP35_KIND_POND, GP35_PART_POND_PILE, 830.85f, -424.00f, 0.260f, 0.11f, 0.11f, 0.360f, 110, 80, 50, GP35_TEX_WOOD, 0},
    {GP35_KIND_POND, GP35_PART_POND_PILE, 829.15f, -418.00f, 0.260f, 0.11f, 0.11f, 0.360f, 110, 80, 50, GP35_TEX_WOOD, 0},
    {GP35_KIND_POND, GP35_PART_POND_PILE, 830.85f, -418.00f, 0.260f, 0.11f, 0.11f, 0.360f, 110, 80, 50, GP35_TEX_WOOD, 0},
    {GP35_KIND_POND, GP35_PART_POND_RAIL, 831.02f, -421.00f, 1.400f, 0.055f, 3.30f, 0.055f, 146, 108, 66, GP35_TEX_WOOD, 0},
    {GP35_KIND_POND, GP35_PART_POND_RPOST, 831.02f, -423.90f, 1.025f, 0.06f, 0.06f, 0.325f, 110, 80, 50, GP35_TEX_WOOD, 0},
    {GP35_KIND_POND, GP35_PART_POND_RPOST, 831.02f, -418.10f, 1.025f, 0.06f, 0.06f, 0.325f, 110, 80, 50, GP35_TEX_WOOD, 0},
    {GP35_KIND_POND, GP35_PART_BENCH_SEAT, 826.50f, -429.30f, 0.225f, 1.20f, 0.28f, 0.225f, 146, 108, 66, GP35_TEX_WOOD, 0},
    {GP35_KIND_POND, GP35_PART_BENCH_BACK, 826.50f, -429.62f, 0.700f, 1.20f, 0.06f, 0.250f, 150, 112, 70, GP35_TEX_WOOD, 0},
    // Pylon HESEPE ZENTRUM (1045,-165): Korpus, Vitrine, Band, Kappe
    {GP35_KIND_PYLON, GP35_PART_PYLON_BODY, 1045.00f, -165.00f, 1.475f, 0.17f, 0.45f, 1.475f, 52, 54, 58, GP35_TEX_METAL, 0},
    {GP35_KIND_PYLON, GP35_PART_PYLON_GLASS, 1044.80f, -165.00f, 1.800f, 0.04f, 0.36f, 0.550f, 255, 196, 110, GP35_TEX_FLAT, 1},
    {GP35_KIND_PYLON, GP35_PART_PYLON_BAND, 1045.00f, -165.00f, 2.865f, 0.20f, 0.48f, 0.085f, 248, 205, 36, GP35_TEX_FLAT, 0},
    {GP35_KIND_PYLON, GP35_PART_PYLON_CAP, 1045.00f, -165.00f, 3.075f, 0.21f, 0.49f, 0.125f, 38, 40, 44, GP35_TEX_METAL, 0},
    // Pylon LAB BRAMSCHE (-40,-25): gleiche Bauart, Vitrine Ost
    {GP35_KIND_PYLON, GP35_PART_PYLON_BODY, -40.00f, -25.00f, 1.475f, 0.17f, 0.45f, 1.475f, 52, 54, 58, GP35_TEX_METAL, 0},
    {GP35_KIND_PYLON, GP35_PART_PYLON_GLASS, -39.80f, -25.00f, 1.800f, 0.04f, 0.36f, 0.550f, 255, 196, 110, GP35_TEX_FLAT, 1},
    {GP35_KIND_PYLON, GP35_PART_PYLON_BAND, -40.00f, -25.00f, 2.865f, 0.20f, 0.48f, 0.085f, 248, 205, 36, GP35_TEX_FLAT, 0},
    {GP35_KIND_PYLON, GP35_PART_PYLON_CAP, -40.00f, -25.00f, 3.075f, 0.21f, 0.49f, 0.125f, 38, 40, 44, GP35_TEX_METAL, 0}
};

// Host-Rueckruf (siehe Kopf). ctx wird unveraendert durchgereicht.
typedef int (*Gp35AddBoxFn)(void *ctx, float cx, float cy, float cz,
                            float hx, float hy, float hz,
                            int r, int g, int b, int texId, int glow);

struct Gp35Host {
    Gp35AddBoxFn addBox;
    void *ctx;
};

// Laufzustand: gebaute Box-Indizes je Tabelleneintrag (-1 = keine
// Box abgelehnt) plus ehrliche Zaehler fuer Test und Diagnose.
struct Gp35State {
    int built;
    int boxIdx[GP35_BOX_COUNT];
    int builtBoxes;
};

static inline int gp35BoxCount(void) {
    return GP35_BOX_COUNT;
}

// Standort und Masse einer Tabellenbox lesen (1 = ok, 0 = falsch).
static inline int gp35BoxDef(int idx, const Gp35Def **out) {
    if (idx < 0 || idx >= GP35_BOX_COUNT) return 0;
    if (out == NULL) return 0;
    *out = &kGp35Props[idx];
    return 1;
}

// Zustand nullen (Box-Indizes zuruecksetzen).
static inline void gp35Reset(Gp35State *st) {
    int i;
    if (st == NULL) return;
    st->built = 0;
    for (i = 0; i < GP35_BOX_COUNT; i++) st->boxIdx[i] = -1;
    st->builtBoxes = 0;
}

// Alle 46 Boxen einmalig an den Host melden: genau ein addBox je
// Tabelleneintrag, keine Wandkollisionen, kein Tick.
// Rueckgabe ist die Zahl erfolgreich gebuchter Boxen (0 ohne
// Zustand oder Host). Der Host muss VOR dem Spieler-Block
// aufgerufen werden, damit die Boxen statisch im Grid landen.
static inline int gp35Build(Gp35State *st, Gp35Host *host) {
    int i;
    int built = 0;
    if (st == NULL) return 0;
    gp35Reset(st);
    if (host == NULL || host->addBox == NULL) return 0;
    for (i = 0; i < GP35_BOX_COUNT; i++) {
        const Gp35Def *d = &kGp35Props[i];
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

#endif // GTA_PS2_GFX_GANTRY_POND_P35_H

