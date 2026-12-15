// Niedersaechsischer Dorf-Maibaum, Dorffest-Pavillon, rote
// Ueberflur-Hydranten und Wanderkarte fuer Bramsche-Hesepe
// (PS2 AAA Grafik-Pfeiler 43, 1:1-Massstab; 1600 m x 1600 m,
// Ursprung (0,0) = LAB-Hallenmitte, x Ost, y Nord): ein
// 7,80 m hoher Maibaum mit Steinsockel, weiss-blau geringeltem
// Stamm, Maikranz mit warmem Kranzlicht, vier bunten
// Zunft-Auslegern und goldener Spitze auf dem Kirchplatz
// westlich des Dorfbrunnens, ein 3,40 m hoher
// Dorffest-Holzpavillon mit Grilltresen, zwei warmen
// Lichtergirlanden und Festbaenken auf freier Festwiese
// suedwestlich des Ortskerns, sechs klassische rote
// Ueberflur-Hydranten entlang freier Strassenraender im
// Dorf und am LAB-Vorplatz sowie eine 2,45 m hohe
// ueberdachte Wanderkarten-Tafel am Ostrand des Dorfes
// Richtung Kanal und Felder.
//
//   Gruppe A (14 Boxen): Maibaum bei (1032,-196) auf dem
//     Kirchplatz, rund 13 m westlich des Dorfbrunnens
//     (1045,-196) und frei von Kirche, Ortsschildern und
//     Kiosk. Gestufter Steinsockel bis z = 0,65 m (untere
//     Stufe 2,20 m x 2,20 m, obere Stufe 1,50 m x 1,50 m),
//     hoher Stamm aus drei weiss-blau geringelten
//     Holzsegmenten (z 0,65..7,50 m: weiss, blau, weiss),
//     gruener Maikranz als Rahmenbox bei z = 6,20 m
//     (z 5,95..6,45 m) mit warmem Kranzlicht (glow = 1)
//     direkt darunter (z 5,75..5,89 m), vier Zunft-Ausleger
//     nach Nord, Ost, Sued und West (Baecker goldbraun,
//     Bauer goldgelb, Schmied stahlgrau, Zimmermann braun,
//     z = 4,60 m, Auslegerkopf je 1,60 m ab Stammmitte),
//     gruene Wipfelkrone am Stammkopf (z 7,06..7,50 m) und
//     zweistufige goldene Spitze bis z = 7,80 m. Der
//     Maibaum ist 4,5-mal hoechste Spieler (1,75 m) und
//     gut sichtbar ueber dem ganzen Kirchplatz.
//   Gruppe B (16 Boxen): Dorffest-Holzpavillon bei
//     (758,-320) auf freier Festwiese suedwestlich des
//     Ortskerns. Sechs Holzpfosten (110,80,50; TEX_WOOD)
//     an den Laengsseiten, rotes Satteldach in drei
//     gestaffelten Platten (168,44,40): Traufplatte
//     z 2,65..2,90 m mit 8,60 m x 6,40 m Grundriss,
//     Mittelplatte z 2,90..3,15 m und Firstbalken
//     z 3,15..3,40 m laengs der Ost-West-Achse. Darunter
//     ein gemauerter Grill- und Ausschank-Tresen
//     (Steinkorpus bis z = 1,00 m, Holzthekenplatte
//     z 1,00..1,10 m, stahlerne Grillhaube
//     z 1,10..1,50 m), zwei warme Lichtergirlanden
//     (glow = 1, z = 2,55 m) an Nord- und Suedseite
//     zwischen den Pfosten sowie zwei lange Festbaenke
//     (je 4,80 m) vor dem Tresen. Die lichte Hoehe unter
//     der Traufplatte (2,65 m) bleibt ueber dem
//     1,75-m-Spieler; der Pavillon ist fast doppelt so
//     hoch wie ein Spieler.
//   Gruppe C (12 Boxen = 6 Hydranten x 2): klassische
//     rote Ueberflur-Hydranten (198,32,32; TEX_METAL)
//     mit silberner Haube: Gusskoerper z 0..0,78 m,
//     Haube und Anschluss z 0,78..0,95 m, Gesamthoehe
//     0,95 m. Sie stehen am freien Strassenrand bei
//     (825,-212) und (820,-167) an der B68 im Dorfvorfeld,
//     bei (820,-557) an der B218, bei (1018,-196) am
//     Kirchplatz westlich des Maibaums, bei (-20,-28) am
//     LAB-Vorplatz suedwestlich der Halle und bei
//     (-120,184) am Nordrand des LAB-Gelaendes. Jeder
//     Hydrant haelt mindestens 6 m Abstand zur
//     Fahrbahnmitte der naechsten Strasse und blockiert
//     weder Tueren noch Zebrastreifen.
//   Gruppe D (4 Boxen): 2,45 m hohe ueberdachte
//     Wanderkarten-Tafel bei (1134,-120) am Ostrand des
//     Dorfes Richtung Kanal und Felder. Holztafelkorpus
//     (z 0..2,10 m) ueber Steinfuss (z 0..0,50 m), warmer
//     Info-Streifen (glow = 1, z 0,90..2,00 m) an der
//     Westseite zum Dorf und zurueck, ueberstehendes
//     Schutzdach (z 2,10..2,45 m) mit 2,30 m Breite. Die
//     Infoflaeche beginnt bei 0,90 m und ist vom
//     1,75-m-Spieler gut lesbar.
//
// Alle Winkel und Lagen sind Literale; das Modul braucht
// zur Bauzeit keine Trigonometrie und enthaelt nirgends
// eine Laufzeit-Winkelfunktion. Reines C++98 (ee-g++ 3.2.3),
// kein Heap, kein STL: nur eine feste Tabelle und ein
// Host-Rueckruf wie bei gta_ps2_gfx_gantry_pond_p35.h.
// Eine Wand-Kollision meldet dieses Modul nie (0
// Kollisionen): alle Boxen sind reine Sicht-Props.
//
// BOXBUDGET (50-FPS-Garantie): genau 46 statische Boxen
// (Deckel 46), beim Weltaufbau VOR dem Spieler-Block
// gebaut, damit sie im gta_far_render-Spatial-Grid landen
// und bis 450 m sauber gecullt werden. Danach 0 Aufwand
// je Bild (kein Tick).
//
// Freiraum-Garantien (der _test prueft sie exakt nach):
// Maibaum, Pavillon und Wanderkarte halten mehr als 18 m
// (Ecke) Abstand zu allen 154 Strassen-Mittellinien aus
// hesepe_real_data.h; die Hydranten halten mindestens
// 6 m Abstand zur naechsten Fahrbahnmitte. Kein
// Fussabdruck schneidet ein Gebaeude der 219er-Tabelle,
// die LAB-Halle, den Bulli-Start, den Dorfbrunnen oder
// eine Bestands-Box der uebrigen Grafik-Module
// (3D-disjunkt geprueft).
//
// Host-Vertrag wie bei gta_ps2_gfx_gantry_pond_p35.h:
// addBox meldet eine achsparallele Box (Mitte cx,cy,cz,
// Halbmase hx,hy,hz, reine Farbe r,g,b, Textur texId mit
// -1 = flach, 0 = TEX_STONE, 3 = TEX_WOOD bzw. 9 =
// TEX_METAL wie in main_ps2.cpp, glow 1 = Leuchtflaeche)
// und gibt den stabilen Box-Index zurueck oder -1.
// Empfohlener Adapter: appendCpuBox mit Einheitsachsen
// plus texTop/texSide/glow setzen.
#ifndef GTA_PS2_GFX_MAIBAUM_P43_H
#define GTA_PS2_GFX_MAIBAUM_P43_H

#include <stddef.h>

#define GP43_BOX_COUNT 46
#define GP43_MAIBAUM_BOXES 14
#define GP43_PAVILLON_BOXES 16
#define GP43_HYDRANT_BOXES 2
#define GP43_SIGNBOARD_BOXES 4

// Gruppen der Tabelle (nur Doku, Zaehlung und Vorschau).
#define GP43_KIND_MAIBAUM 0
#define GP43_KIND_PAVILLON 1
#define GP43_KIND_HYDRANT 2
#define GP43_KIND_SIGNBOARD 3

// Teile je Gruppe (part-Feld der Tabelle).
#define GP43_PART_BASE_LO 0    // Maibaum: untere Sockelstufe
#define GP43_PART_BASE_HI 1    // Maibaum: obere Sockelstufe
#define GP43_PART_TRUNK_LO 2   // Maibaum: Stammsegment unten (weiss)
#define GP43_PART_TRUNK_MID 3  // Maibaum: Stammsegment mitte (blau)
#define GP43_PART_TRUNK_HI 4   // Maibaum: Stammsegment oben (weiss)
#define GP43_PART_WREATH 5     // Maibaum: Maikranz
#define GP43_PART_ARM 6        // Maibaum: Zunft-Ausleger
#define GP43_PART_WREATH_LIGHT 7 // Maibaum: warmes Kranzlicht
#define GP43_PART_CROWN 8      // Maibaum: gruene Wipfelkrone
#define GP43_PART_TIP_LO 9     // Maibaum: goldene Spitze unten
#define GP43_PART_TIP_HI 10    // Maibaum: goldene Spitze oben
#define GP43_PART_POST 0       // Pavillon: Holzpfosten
#define GP43_PART_ROOF_LO 1    // Pavillon: Traufplatte
#define GP43_PART_ROOF_MID 2   // Pavillon: Mittelplatte
#define GP43_PART_ROOF_RIDGE 3 // Pavillon: Firstbalken
#define GP43_PART_COUNTER_BODY 4 // Pavillon: Tresenkorpus
#define GP43_PART_COUNTER_TOP 5  // Pavillon: Thekenplatte
#define GP43_PART_GRILL_HOOD 6   // Pavillon: Grillhaube
#define GP43_PART_GARLAND 7    // Pavillon: Lichtergirlande
#define GP43_PART_BENCH 8      // Pavillon: Festbank
#define GP43_PART_HYD_BODY 0   // Hydrant: roter Gusskoerper
#define GP43_PART_HYD_CAP 1    // Hydrant: silberne Haube
#define GP43_PART_BOARD_BODY 0 // Wanderkarte: Tafelkorpus
#define GP43_PART_BOARD_INFO 1 // Wanderkarte: warmer Info-Streifen
#define GP43_PART_BOARD_ROOF 2 // Wanderkarte: Schutzdach
#define GP43_PART_BOARD_FOOT 3 // Wanderkarte: Steinfuss

// Texturen wie in main_ps2.cpp (-1 = reine Farbe).
#define GP43_TEX_FLAT (-1)
#define GP43_TEX_STONE 0
#define GP43_TEX_WOOD 3
#define GP43_TEX_METAL 9

struct Gp43Def {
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
static const Gp43Def kGp43Props[GP43_BOX_COUNT] = {
    // Maibaum (1032,-196): Sockel, Stammringe, Kranz, Ausleger
    {GP43_KIND_MAIBAUM, GP43_PART_BASE_LO, 1032.00f, -196.00f, 0.160f, 1.100f, 1.100f, 0.160f, 150, 148, 142, GP43_TEX_STONE, 0},
    {GP43_KIND_MAIBAUM, GP43_PART_BASE_HI, 1032.00f, -196.00f, 0.485f, 0.750f, 0.750f, 0.165f, 138, 136, 130, GP43_TEX_STONE, 0},
    {GP43_KIND_MAIBAUM, GP43_PART_TRUNK_LO, 1032.00f, -196.00f, 1.775f, 0.210f, 0.210f, 1.125f, 240, 240, 238, GP43_TEX_WOOD, 0},
    {GP43_KIND_MAIBAUM, GP43_PART_TRUNK_MID, 1032.00f, -196.00f, 4.000f, 0.210f, 0.210f, 1.100f, 36, 80, 150, GP43_TEX_WOOD, 0},
    {GP43_KIND_MAIBAUM, GP43_PART_TRUNK_HI, 1032.00f, -196.00f, 6.300f, 0.210f, 0.210f, 1.200f, 240, 240, 238, GP43_TEX_WOOD, 0},
    {GP43_KIND_MAIBAUM, GP43_PART_WREATH, 1032.00f, -196.00f, 6.200f, 0.850f, 0.850f, 0.250f, 46, 96, 48, GP43_TEX_FLAT, 0},
    {GP43_KIND_MAIBAUM, GP43_PART_ARM, 1032.00f, -195.05f, 4.600f, 0.140f, 0.650f, 0.140f, 196, 150, 80, GP43_TEX_WOOD, 0},
    {GP43_KIND_MAIBAUM, GP43_PART_ARM, 1032.00f, -196.95f, 4.600f, 0.140f, 0.650f, 0.140f, 72, 74, 80, GP43_TEX_WOOD, 0},
    {GP43_KIND_MAIBAUM, GP43_PART_ARM, 1032.95f, -196.00f, 4.600f, 0.650f, 0.140f, 0.140f, 214, 178, 84, GP43_TEX_WOOD, 0},
    {GP43_KIND_MAIBAUM, GP43_PART_ARM, 1031.05f, -196.00f, 4.600f, 0.650f, 0.140f, 0.140f, 130, 90, 50, GP43_TEX_WOOD, 0},
    {GP43_KIND_MAIBAUM, GP43_PART_WREATH_LIGHT, 1032.00f, -196.00f, 5.820f, 0.620f, 0.620f, 0.070f, 255, 196, 110, GP43_TEX_FLAT, 1},
    {GP43_KIND_MAIBAUM, GP43_PART_CROWN, 1032.00f, -196.00f, 7.280f, 0.340f, 0.340f, 0.220f, 52, 110, 52, GP43_TEX_FLAT, 0},
    {GP43_KIND_MAIBAUM, GP43_PART_TIP_LO, 1032.00f, -196.00f, 7.565f, 0.130f, 0.130f, 0.065f, 232, 180, 60, GP43_TEX_METAL, 0},
    {GP43_KIND_MAIBAUM, GP43_PART_TIP_HI, 1032.00f, -196.00f, 7.715f, 0.070f, 0.070f, 0.085f, 232, 180, 60, GP43_TEX_METAL, 0},
    // Dorffest-Pavillon (758,-320): 6 Pfosten, Dach, Tresen
    {GP43_KIND_PAVILLON, GP43_PART_POST, 754.40f, -317.50f, 1.325f, 0.110f, 0.110f, 1.325f, 110, 80, 50, GP43_TEX_WOOD, 0},
    {GP43_KIND_PAVILLON, GP43_PART_POST, 758.00f, -317.50f, 1.325f, 0.110f, 0.110f, 1.325f, 110, 80, 50, GP43_TEX_WOOD, 0},
    {GP43_KIND_PAVILLON, GP43_PART_POST, 761.60f, -317.50f, 1.325f, 0.110f, 0.110f, 1.325f, 110, 80, 50, GP43_TEX_WOOD, 0},
    {GP43_KIND_PAVILLON, GP43_PART_POST, 754.40f, -322.50f, 1.325f, 0.110f, 0.110f, 1.325f, 110, 80, 50, GP43_TEX_WOOD, 0},
    {GP43_KIND_PAVILLON, GP43_PART_POST, 758.00f, -322.50f, 1.325f, 0.110f, 0.110f, 1.325f, 110, 80, 50, GP43_TEX_WOOD, 0},
    {GP43_KIND_PAVILLON, GP43_PART_POST, 761.60f, -322.50f, 1.325f, 0.110f, 0.110f, 1.325f, 110, 80, 50, GP43_TEX_WOOD, 0},
    {GP43_KIND_PAVILLON, GP43_PART_ROOF_LO, 758.00f, -320.00f, 2.775f, 4.300f, 3.200f, 0.125f, 168, 44, 40, GP43_TEX_FLAT, 0},
    {GP43_KIND_PAVILLON, GP43_PART_ROOF_MID, 758.00f, -320.00f, 3.025f, 3.700f, 2.450f, 0.125f, 168, 44, 40, GP43_TEX_FLAT, 0},
    {GP43_KIND_PAVILLON, GP43_PART_ROOF_RIDGE, 758.00f, -320.00f, 3.275f, 3.700f, 0.850f, 0.125f, 168, 44, 40, GP43_TEX_FLAT, 0},
    {GP43_KIND_PAVILLON, GP43_PART_COUNTER_BODY, 758.00f, -318.35f, 0.500f, 2.700f, 0.350f, 0.500f, 150, 148, 142, GP43_TEX_STONE, 0},
    {GP43_KIND_PAVILLON, GP43_PART_COUNTER_TOP, 758.00f, -318.35f, 1.050f, 2.850f, 0.450f, 0.050f, 146, 108, 66, GP43_TEX_WOOD, 0},
    {GP43_KIND_PAVILLON, GP43_PART_GRILL_HOOD, 760.80f, -318.35f, 1.300f, 0.450f, 0.320f, 0.200f, 96, 98, 104, GP43_TEX_METAL, 0},
    {GP43_KIND_PAVILLON, GP43_PART_GARLAND, 758.00f, -322.50f, 2.550f, 3.600f, 0.060f, 0.090f, 255, 205, 120, GP43_TEX_FLAT, 1},
    {GP43_KIND_PAVILLON, GP43_PART_GARLAND, 758.00f, -317.50f, 2.550f, 3.600f, 0.060f, 0.090f, 255, 205, 120, GP43_TEX_FLAT, 1},
    {GP43_KIND_PAVILLON, GP43_PART_BENCH, 758.00f, -320.70f, 0.240f, 2.400f, 0.240f, 0.240f, 146, 108, 66, GP43_TEX_WOOD, 0},
    {GP43_KIND_PAVILLON, GP43_PART_BENCH, 758.00f, -319.75f, 0.240f, 2.400f, 0.240f, 0.240f, 146, 108, 66, GP43_TEX_WOOD, 0},
    // Hydranten: Koerper rot, Haube silbern (je 0,95 m hoch)
    {GP43_KIND_HYDRANT, GP43_PART_HYD_BODY, 825.00f, -212.00f, 0.390f, 0.170f, 0.170f, 0.390f, 198, 32, 32, GP43_TEX_METAL, 0},
    {GP43_KIND_HYDRANT, GP43_PART_HYD_CAP, 825.00f, -212.00f, 0.865f, 0.210f, 0.210f, 0.085f, 178, 182, 188, GP43_TEX_METAL, 0},
    {GP43_KIND_HYDRANT, GP43_PART_HYD_BODY, 820.00f, -167.00f, 0.390f, 0.170f, 0.170f, 0.390f, 198, 32, 32, GP43_TEX_METAL, 0},
    {GP43_KIND_HYDRANT, GP43_PART_HYD_CAP, 820.00f, -167.00f, 0.865f, 0.210f, 0.210f, 0.085f, 178, 182, 188, GP43_TEX_METAL, 0},
    {GP43_KIND_HYDRANT, GP43_PART_HYD_BODY, 820.00f, -557.00f, 0.390f, 0.170f, 0.170f, 0.390f, 198, 32, 32, GP43_TEX_METAL, 0},
    {GP43_KIND_HYDRANT, GP43_PART_HYD_CAP, 820.00f, -557.00f, 0.865f, 0.210f, 0.210f, 0.085f, 178, 182, 188, GP43_TEX_METAL, 0},
    {GP43_KIND_HYDRANT, GP43_PART_HYD_BODY, 1018.00f, -196.00f, 0.390f, 0.170f, 0.170f, 0.390f, 198, 32, 32, GP43_TEX_METAL, 0},
    {GP43_KIND_HYDRANT, GP43_PART_HYD_CAP, 1018.00f, -196.00f, 0.865f, 0.210f, 0.210f, 0.085f, 178, 182, 188, GP43_TEX_METAL, 0},
    {GP43_KIND_HYDRANT, GP43_PART_HYD_BODY, -20.00f, -28.00f, 0.390f, 0.170f, 0.170f, 0.390f, 198, 32, 32, GP43_TEX_METAL, 0},
    {GP43_KIND_HYDRANT, GP43_PART_HYD_CAP, -20.00f, -28.00f, 0.865f, 0.210f, 0.210f, 0.085f, 178, 182, 188, GP43_TEX_METAL, 0},
    {GP43_KIND_HYDRANT, GP43_PART_HYD_BODY, -120.00f, 184.00f, 0.390f, 0.170f, 0.170f, 0.390f, 198, 32, 32, GP43_TEX_METAL, 0},
    {GP43_KIND_HYDRANT, GP43_PART_HYD_CAP, -120.00f, 184.00f, 0.865f, 0.210f, 0.210f, 0.085f, 178, 182, 188, GP43_TEX_METAL, 0},
    // Wanderkarte (1134,-120): Korpus, Info, Dach, Fuss
    {GP43_KIND_SIGNBOARD, GP43_PART_BOARD_BODY, 1134.00f, -120.00f, 1.050f, 0.100f, 0.950f, 1.050f, 110, 80, 50, GP43_TEX_WOOD, 0},
    {GP43_KIND_SIGNBOARD, GP43_PART_BOARD_INFO, 1133.87f, -120.00f, 1.450f, 0.030f, 0.820f, 0.550f, 255, 214, 150, GP43_TEX_FLAT, 1},
    {GP43_KIND_SIGNBOARD, GP43_PART_BOARD_ROOF, 1134.00f, -120.00f, 2.275f, 0.420f, 1.150f, 0.175f, 84, 58, 36, GP43_TEX_WOOD, 0},
    {GP43_KIND_SIGNBOARD, GP43_PART_BOARD_FOOT, 1134.00f, -120.00f, 0.250f, 0.280f, 1.050f, 0.250f, 138, 136, 130, GP43_TEX_STONE, 0}
};

// Host-Rueckruf (siehe Kopf). ctx wird unveraendert durchgereicht.
typedef int (*Gp43AddBoxFn)(void *ctx, float cx, float cy, float cz,
                            float hx, float hy, float hz,
                            int r, int g, int b, int texId, int glow);

struct Gp43Host {
    Gp43AddBoxFn addBox;
    void *ctx;
};

// Laufzustand: gebaute Box-Indizes je Tabelleneintrag (-1 = keine
// Box abgelehnt) plus ehrliche Zaehler fuer Test und Diagnose.
struct Gp43State {
    int built;
    int boxIdx[GP43_BOX_COUNT];
    int builtBoxes;
};

static inline int gp43BoxCount(void) {
    return GP43_BOX_COUNT;
}

// Standort und Masse einer Tabellenbox lesen (1 = ok, 0 = falsch).
static inline int gp43BoxDef(int idx, const Gp43Def **out) {
    if (idx < 0 || idx >= GP43_BOX_COUNT) return 0;
    if (out == NULL) return 0;
    *out = &kGp43Props[idx];
    return 1;
}

// Zustand nullen (Box-Indizes zuruecksetzen).
static inline void gp43Reset(Gp43State *st) {
    int i;
    if (st == NULL) return;
    st->built = 0;
    for (i = 0; i < GP43_BOX_COUNT; i++) st->boxIdx[i] = -1;
    st->builtBoxes = 0;
}

// Alle 46 Boxen einmalig an den Host melden: genau ein addBox je
// Tabelleneintrag, keine Wandkollisionen, kein Tick.
// Rueckgabe ist die Zahl erfolgreich gebuchter Boxen (0 ohne
// Zustand oder Host). Der Host muss VOR dem Spieler-Block
// aufgerufen werden, damit die Boxen statisch im Grid landen.
static inline int gp43Build(Gp43State *st, Gp43Host *host) {
    int i;
    int built = 0;
    if (st == NULL) return 0;
    gp43Reset(st);
    if (host == NULL || host->addBox == NULL) return 0;
    for (i = 0; i < GP43_BOX_COUNT; i++) {
        const Gp43Def *d = &kGp43Props[i];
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

#endif // GTA_PS2_GFX_MAIBAUM_P43_H
