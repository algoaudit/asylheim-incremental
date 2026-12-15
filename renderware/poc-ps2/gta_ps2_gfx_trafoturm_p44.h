// Historischer Klinker-Trafoturm, Busdepot-Carport,
// Milch-/Regiomat-Haeuschen und Zebrastreifen-Warnmasten
// fuer Bramsche-Hesepe (PS2 AAA Grafik-Pfeiler 44,
// 1:1-Massstab; 1600 m x 1600 m, Ursprung (0,0) =
// LAB-Hallenmitte, x Ost, y Nord): ein 7,20 m hoher
// norddeutscher Klinker-Trafoturm am freien Dorfrand
// suedwestlich des Ortskerns, ein 3,60 m hohes offenes
// Busdepot- und Kommunal-Carport auf freier Randflaeche
// westlich der B68, zwei 2,55 m hohe niedersaechsische
// Regiomat-/Milchtankstellen-Unterstaende an Wegraendern
// und vier 3,35 m hohe beleuchtete deutsche
// Zebrastreifen-Warnmasten an Gehwegraendern. Spieler
// 1,75 m und Bus/Bulli 2,15 m bleiben der Massstab.
//
//   Gruppe A (11 Boxen): Trafoturm bei (750,-300) auf
//     freiem Feldgrundstueck suedwestlich des Ortskerns,
//     mehr als 20 m von jeder Strassenmittellinie und
//     mehr als 50 m von jedem Gebaeude entfernt.
//     Grauer Betonsockel (0..0,50 m, TEX_STONE), quadratischer
//     Klinker-Koerper (TEX_BRICK, 0,50..5,60 m, 3,20 m x
//     3,20 m), schwere Stahl-Tuer an der Suedseite
//     (TEX_METAL, 0..2,20 m), gestuftes rotes Walmdach
//     (TEX_ROOF) in drei Stufen bis z = 7,20 m, drei
//     weisse Keramik-Isolator-Stuetzen unter der suedlichen
//     Traufe (z 5,30..5,60 m), ein gelbes Blitz-Warnschild
//     ueber der Tuer und ein kleines warmes Betriebslaempchen
//     (glow = 1) daneben an der Suedfassade.
//   Gruppe B (11 Boxen): Busdepot-Carport bei (980,-100)
//     auf freier Flaeche westlich der B68, mehr als 30 m
//     von jeder Strassenmittellinie entfernt. Vier
//     Stahl-Stuetzen (0..3,35 m) tragen ein hohes gestuftes
//     Trapez-Metalldach (TEX_METAL, z 3,35..3,60 m, volle
//     Bus-Einfahrtshoehe; ein 2,15-m-Bus faehrt mit gut
//     1 m Abstand unter dem Dach hindurch). Die Nordseite
//     hat eine Rueckwand mit zwei horizontalen Streben,
//     die Suedseite bleibt fuer die Einfahrt offen. Zwei
//     warme Leuchtstoff-Balken haengen unter dem Dach
//     (glow = 1, z = 3,25 m).
//   Gruppe C (2 x 6 Boxen): Regiomat-Haeuschen. Haeuschen 1
//     bei (-2,-359) suedlich der B218 (Segment
//     (-100,-330)-(80,-365) in hesepe_real_data.h), der
//     silberne Automat vorne nach Norden zur Strasse;
//     Haeuschen 2 bei (152,-529) nordwestlich des Feldwegs
//     (Segment (60,-665)-(260,-405)), der Automat vorne
//     nach Osten zum Weg. Jedes Haeuschen: Holz-Unterstand
//     (TEX_WOOD, Waende 0..2,00 m) mit gestuftem Satteldach
//     (TEX_ROOF) bis z = 2,55 m in Firsthoehe, silberner
//     Automat (TEX_METAL, 0..1,90 m) an der Front, warm
//     beleuchtetes Schaufenster (glow = 1, z 0,90..1,90 m)
//     im Automaten und ein gruenes Schildband am
//     Dachvorsprung ueber dem Automaten. Beide stehen
//     rund 10 m von der Fahrbahnmitte entfernt auf freiem
//     Vorplatz am Wegrand.
//   Gruppe D (4 x 3 Boxen): Zebrastreifen-Warnmasten
//     "Fussgaenger-Ueberweg" (3,35 m hoch). Mast 1 am
//     LAB-Zebrastreifen bei (12,10,-51,40), Mast 2 am
//     Haltestellen-Zebrastreifen bei (27,-25,80), Mast 3
//     am Ost-Zebrastreifen bei (98,-26,50) und Mast 4 am
//     West-Zebrastreifen bei (-106,-37,50) (Zebrastreifen
//     in main_ps2.cpp (y = -32) und gta_ps2_gfx_details.h
//     am LAB). Anthrazitfarbener Stahlmast (TEX_METAL,
//     0..3,35 m), blaues Fussgaenger-Schild (22,86,184,
//     z 2,50..3,05 m) zur Strasse hin und leuchtend gelbe
//     Warnleuchte (255,204,24, glow = 1, z 3,10..3,35 m)
//     als Kappe. Alle Masten stehen am Gehwegrand neben
//     ihrem Zebrastreifen, mehr als 4 m von jeder
//     Fahrbahnmitte entfernt; Zebrastreifen, Tueren und
//     Wege bleiben 100 % frei.
//
// Alle Winkel und Lagen sind Literale; das Modul braucht
// zur Bauzeit keine Trigonometrie und enthaelt nirgends
// eine Laufzeit-Winkelfunktion. Reines C++98
// (ee-g++ 3.2.3), kein Heap, kein STL: nur eine feste
// Tabelle und ein Host-Rueckruf wie bei
// gta_ps2_gfx_gantry_pond_p35.h. Eine Wand-Kollision
// meldet dieses Modul nie (0 Kollisionen): alle Boxen
// sind reine Sicht-Props.
//
// BOXBUDGET (50-FPS-Garantie): genau 46 statische Boxen
// (Deckel 46), beim Weltaufbau VOR dem Spieler-Block
// gebaut, damit sie im gta_far_render-Spatial-Grid landen
// und bis 450 m sauber gecullt werden. Danach 0 Aufwand
// je Bild (kein Tick).
//
// Freiraum-Garantien (der _test prueft sie exakt nach):
// Turm und Carport halten mehr als 7 m Abstand zu allen
// 154 Strassen-Mittellinien aus hesepe_real_data.h (Turm
// mehr als 20 m, Carport mehr als 30 m, jeweils
// Fussabdruck-Kante bis Mittellinie), die Regiomat-
// Haeuschen mehr als 5 m und die Warnmasten mehr als 4 m.
// Kein Fussabdruck schneidet ein Gebaeude der
// 219er-Tabelle, die LAB-Halle, den Bulli-Start, einen
// Zebrastreifen oder eine Bestands-Box der uebrigen
// Grafik-Module (3D-disjunkt geprueft).
//
// Host-Vertrag wie bei gta_ps2_gfx_gantry_pond_p35.h:
// addBox meldet eine achsparallele Box (Mitte cx,cy,cz,
// Halbmase hx,hy,hz, reine Farbe r,g,b, Textur texId mit
// -1 = flach, 0 = TEX_STONE, 3 = TEX_WOOD, 4 = TEX_ROOF,
// 5 = TEX_BRICK bzw. 9 = TEX_METAL wie in main_ps2.cpp,
// glow 1 = Leuchtflaeche) und gibt den stabilen Box-Index
// zurueck oder -1. Empfohlener Adapter: appendCpuBox mit
// Einheitsachsen plus texTop/texSide/glow setzen.
#ifndef GTA_PS2_GFX_TRAFOTURM_P44_H
#define GTA_PS2_GFX_TRAFOTURM_P44_H

#include <stddef.h>

#define GP44_BOX_COUNT 46
#define GP44_TOWER_BOXES 11
#define GP44_CARPORT_BOXES 11
#define GP44_REGIO_BOXES 6
#define GP44_MAST_BOXES 3

// Gruppen der Tabelle (nur Doku, Zaehlung und Vorschau).
#define GP44_KIND_TOWER 0
#define GP44_KIND_CARPORT 1
#define GP44_KIND_REGIO 2
#define GP44_KIND_MAST 3

// Teile je Gruppe (part-Feld der Tabelle).
#define GP44_PART_TW_BASE 0      // Turm: Betonsockel
#define GP44_PART_TW_BODY 1      // Turm: Klinker-Koerper
#define GP44_PART_TW_DOOR 2      // Turm: Stahl-Tuer
#define GP44_PART_TW_ROOF_LO 3   // Turm: Walmdach Traufe
#define GP44_PART_TW_ROOF_MID 4  // Turm: Walmdach Mitte
#define GP44_PART_TW_ROOF_HI 5   // Turm: Walmdach Spitze
#define GP44_PART_TW_INSULATOR 6 // Turm: Keramik-Isolator
#define GP44_PART_TW_SIGN 7      // Turm: Blitz-Warnschild
#define GP44_PART_TW_LAMP 8      // Turm: Betriebslaempchen
#define GP44_PART_CP_POST 0      // Carport: Stahl-Stuetze
#define GP44_PART_CP_ROOF_LO 1   // Carport: Dach Traufe
#define GP44_PART_CP_ROOF_HI 2   // Carport: Dach Firststufe
#define GP44_PART_CP_BACK 3      // Carport: Rueckwand
#define GP44_PART_CP_RAIL 4      // Carport: Rueckwand-Strebe
#define GP44_PART_CP_LIGHT 5     // Carport: Leuchtstoff-Balken
#define GP44_PART_RG_HUT 0       // Regiomat: Holz-Unterstand
#define GP44_PART_RG_ROOF_LO 1   // Regiomat: Dach Traufe
#define GP44_PART_RG_ROOF_HI 2   // Regiomat: Dach First
#define GP44_PART_RG_AUTOMAT 3   // Regiomat: silberner Automat
#define GP44_PART_RG_GLASS 4     // Regiomat: Schaufenster
#define GP44_PART_RG_BAND 5      // Regiomat: gruenes Schildband
#define GP44_PART_MS_POST 0      // Warnmast: Stahlmast
#define GP44_PART_MS_SIGN 1      // Warnmast: Fussgaenger-Schild
#define GP44_PART_MS_LIGHT 2     // Warnmast: Warnleuchte

// Texturen wie in main_ps2.cpp (-1 = reine Farbe).
#define GP44_TEX_FLAT (-1)
#define GP44_TEX_STONE 0
#define GP44_TEX_WOOD 3
#define GP44_TEX_ROOF 4
#define GP44_TEX_BRICK 5
#define GP44_TEX_METAL 9

struct Gp44Def {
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
static const Gp44Def kGp44Props[GP44_BOX_COUNT] = {
    // Trafoturm (750,-300): Sockel, Klinker, Tuer, Dachstufen
    {GP44_KIND_TOWER, GP44_PART_TW_BASE, 750.00f, -300.00f, 0.250f, 1.90f, 1.90f, 0.250f, 158, 158, 152, GP44_TEX_STONE, 0},
    {GP44_KIND_TOWER, GP44_PART_TW_BODY, 750.00f, -300.00f, 3.050f, 1.60f, 1.60f, 2.550f, 150, 76, 58, GP44_TEX_BRICK, 0},
    {GP44_KIND_TOWER, GP44_PART_TW_DOOR, 750.00f, -301.95f, 1.100f, 0.55f, 0.05f, 1.100f, 66, 70, 76, GP44_TEX_METAL, 0},
    {GP44_KIND_TOWER, GP44_PART_TW_ROOF_LO, 750.00f, -300.00f, 5.800f, 2.00f, 2.00f, 0.200f, 146, 64, 48, GP44_TEX_ROOF, 0},
    {GP44_KIND_TOWER, GP44_PART_TW_ROOF_MID, 750.00f, -300.00f, 6.275f, 1.35f, 1.35f, 0.275f, 134, 58, 44, GP44_TEX_ROOF, 0},
    {GP44_KIND_TOWER, GP44_PART_TW_ROOF_HI, 750.00f, -300.00f, 6.875f, 0.70f, 0.70f, 0.325f, 146, 64, 48, GP44_TEX_ROOF, 0},
    {GP44_KIND_TOWER, GP44_PART_TW_INSULATOR, 748.80f, -301.80f, 5.450f, 0.09f, 0.14f, 0.150f, 232, 228, 218, GP44_TEX_STONE, 0},
    {GP44_KIND_TOWER, GP44_PART_TW_INSULATOR, 750.00f, -301.80f, 5.450f, 0.09f, 0.14f, 0.150f, 232, 228, 218, GP44_TEX_STONE, 0},
    {GP44_KIND_TOWER, GP44_PART_TW_INSULATOR, 751.20f, -301.80f, 5.450f, 0.09f, 0.14f, 0.150f, 232, 228, 218, GP44_TEX_STONE, 0},
    {GP44_KIND_TOWER, GP44_PART_TW_SIGN, 750.00f, -301.66f, 2.850f, 0.45f, 0.05f, 0.250f, 255, 204, 24, GP44_TEX_FLAT, 0},
    {GP44_KIND_TOWER, GP44_PART_TW_LAMP, 750.85f, -301.70f, 2.300f, 0.11f, 0.06f, 0.120f, 255, 190, 90, GP44_TEX_FLAT, 1},
    // Busdepot-Carport (980,-100): Stuetzen, Dach, Rueckwand, Licht
    {GP44_KIND_CARPORT, GP44_PART_CP_POST, 974.60f, -102.40f, 1.675f, 0.12f, 0.12f, 1.675f, 96, 100, 106, GP44_TEX_METAL, 0},
    {GP44_KIND_CARPORT, GP44_PART_CP_POST, 985.40f, -102.40f, 1.675f, 0.12f, 0.12f, 1.675f, 96, 100, 106, GP44_TEX_METAL, 0},
    {GP44_KIND_CARPORT, GP44_PART_CP_POST, 974.60f, -97.60f, 1.675f, 0.12f, 0.12f, 1.675f, 96, 100, 106, GP44_TEX_METAL, 0},
    {GP44_KIND_CARPORT, GP44_PART_CP_POST, 985.40f, -97.60f, 1.675f, 0.12f, 0.12f, 1.675f, 96, 100, 106, GP44_TEX_METAL, 0},
    {GP44_KIND_CARPORT, GP44_PART_CP_ROOF_LO, 980.00f, -100.00f, 3.400f, 6.30f, 3.30f, 0.050f, 118, 124, 130, GP44_TEX_METAL, 0},
    {GP44_KIND_CARPORT, GP44_PART_CP_ROOF_HI, 980.00f, -100.00f, 3.525f, 5.80f, 2.60f, 0.075f, 150, 156, 162, GP44_TEX_METAL, 0},
    {GP44_KIND_CARPORT, GP44_PART_CP_BACK, 980.00f, -97.55f, 1.675f, 6.30f, 0.08f, 1.675f, 104, 110, 116, GP44_TEX_METAL, 0},
    {GP44_KIND_CARPORT, GP44_PART_CP_RAIL, 980.00f, -97.75f, 1.100f, 5.40f, 0.07f, 0.090f, 88, 92, 98, GP44_TEX_METAL, 0},
    {GP44_KIND_CARPORT, GP44_PART_CP_RAIL, 980.00f, -97.75f, 2.200f, 5.40f, 0.07f, 0.090f, 88, 92, 98, GP44_TEX_METAL, 0},
    {GP44_KIND_CARPORT, GP44_PART_CP_LIGHT, 980.00f, -101.20f, 3.250f, 4.50f, 0.12f, 0.045f, 255, 222, 168, GP44_TEX_FLAT, 1},
    {GP44_KIND_CARPORT, GP44_PART_CP_LIGHT, 980.00f, -98.80f, 3.250f, 4.50f, 0.12f, 0.045f, 255, 222, 168, GP44_TEX_FLAT, 1},
    // Regiomat 1 (-2,-359), Front Norden zur B218
    {GP44_KIND_REGIO, GP44_PART_RG_HUT, -2.00f, -359.00f, 1.000f, 1.20f, 0.70f, 1.000f, 140, 102, 64, GP44_TEX_WOOD, 0},
    {GP44_KIND_REGIO, GP44_PART_RG_ROOF_LO, -2.00f, -359.00f, 2.140f, 1.45f, 0.95f, 0.140f, 146, 80, 52, GP44_TEX_ROOF, 0},
    {GP44_KIND_REGIO, GP44_PART_RG_ROOF_HI, -2.00f, -359.00f, 2.415f, 1.45f, 0.35f, 0.135f, 134, 72, 46, GP44_TEX_ROOF, 0},
    {GP44_KIND_REGIO, GP44_PART_RG_AUTOMAT, -2.00f, -358.15f, 0.950f, 0.85f, 0.30f, 0.950f, 196, 202, 208, GP44_TEX_METAL, 0},
    {GP44_KIND_REGIO, GP44_PART_RG_GLASS, -2.00f, -357.825f, 1.400f, 0.65f, 0.04f, 0.500f, 255, 214, 140, GP44_TEX_FLAT, 1},
    {GP44_KIND_REGIO, GP44_PART_RG_BAND, -2.00f, -358.10f, 2.140f, 1.10f, 0.05f, 0.140f, 36, 150, 74, GP44_TEX_FLAT, 0},
    // Regiomat 2 (152,-529), Front Osten zum Feldweg
    {GP44_KIND_REGIO, GP44_PART_RG_HUT, 152.00f, -529.00f, 1.000f, 0.70f, 1.20f, 1.000f, 140, 102, 64, GP44_TEX_WOOD, 0},
    {GP44_KIND_REGIO, GP44_PART_RG_ROOF_LO, 152.00f, -529.00f, 2.140f, 0.95f, 1.45f, 0.140f, 146, 80, 52, GP44_TEX_ROOF, 0},
    {GP44_KIND_REGIO, GP44_PART_RG_ROOF_HI, 152.00f, -529.00f, 2.415f, 0.35f, 1.45f, 0.135f, 134, 72, 46, GP44_TEX_ROOF, 0},
    {GP44_KIND_REGIO, GP44_PART_RG_AUTOMAT, 152.86f, -529.00f, 0.950f, 0.30f, 0.85f, 0.950f, 196, 202, 208, GP44_TEX_METAL, 0},
    {GP44_KIND_REGIO, GP44_PART_RG_GLASS, 153.185f, -529.00f, 1.400f, 0.04f, 0.65f, 0.500f, 255, 214, 140, GP44_TEX_FLAT, 1},
    {GP44_KIND_REGIO, GP44_PART_RG_BAND, 153.00f, -529.00f, 2.140f, 0.05f, 1.10f, 0.140f, 36, 150, 74, GP44_TEX_FLAT, 0},
    // Warnmast LAB-Zebrastreifen (12.10,-51.40), Schild sued
    {GP44_KIND_MAST, GP44_PART_MS_POST, 12.10f, -51.40f, 1.675f, 0.09f, 0.09f, 1.675f, 46, 48, 54, GP44_TEX_METAL, 0},
    {GP44_KIND_MAST, GP44_PART_MS_SIGN, 12.10f, -51.54f, 2.775f, 0.45f, 0.05f, 0.275f, 22, 86, 184, GP44_TEX_FLAT, 0},
    {GP44_KIND_MAST, GP44_PART_MS_LIGHT, 12.10f, -51.46f, 3.225f, 0.17f, 0.17f, 0.125f, 255, 204, 24, GP44_TEX_FLAT, 1},
    // Warnmast Haltestellen-Zebrastreifen (27,-25.80), Schild sued
    {GP44_KIND_MAST, GP44_PART_MS_POST, 27.00f, -25.80f, 1.675f, 0.09f, 0.09f, 1.675f, 46, 48, 54, GP44_TEX_METAL, 0},
    {GP44_KIND_MAST, GP44_PART_MS_SIGN, 27.00f, -25.94f, 2.775f, 0.45f, 0.05f, 0.275f, 22, 86, 184, GP44_TEX_FLAT, 0},
    {GP44_KIND_MAST, GP44_PART_MS_LIGHT, 27.00f, -25.86f, 3.225f, 0.17f, 0.17f, 0.125f, 255, 204, 24, GP44_TEX_FLAT, 1},
    // Warnmast Ost-Zebrastreifen (98,-26.50), Schild sued
    {GP44_KIND_MAST, GP44_PART_MS_POST, 98.00f, -26.50f, 1.675f, 0.09f, 0.09f, 1.675f, 46, 48, 54, GP44_TEX_METAL, 0},
    {GP44_KIND_MAST, GP44_PART_MS_SIGN, 98.00f, -26.64f, 2.775f, 0.45f, 0.05f, 0.275f, 22, 86, 184, GP44_TEX_FLAT, 0},
    {GP44_KIND_MAST, GP44_PART_MS_LIGHT, 98.00f, -26.56f, 3.225f, 0.17f, 0.17f, 0.125f, 255, 204, 24, GP44_TEX_FLAT, 1},
    // Warnmast West-Zebrastreifen (-106,-37.50), Schild nord
    {GP44_KIND_MAST, GP44_PART_MS_POST, -106.00f, -37.50f, 1.675f, 0.09f, 0.09f, 1.675f, 46, 48, 54, GP44_TEX_METAL, 0},
    {GP44_KIND_MAST, GP44_PART_MS_SIGN, -106.00f, -37.36f, 2.775f, 0.45f, 0.05f, 0.275f, 22, 86, 184, GP44_TEX_FLAT, 0},
    {GP44_KIND_MAST, GP44_PART_MS_LIGHT, -106.00f, -37.44f, 3.225f, 0.17f, 0.17f, 0.125f, 255, 204, 24, GP44_TEX_FLAT, 1}
};

// Host-Rueckruf (siehe Kopf). ctx wird unveraendert durchgereicht.
typedef int (*Gp44AddBoxFn)(void *ctx, float cx, float cy, float cz,
                            float hx, float hy, float hz,
                            int r, int g, int b, int texId, int glow);

struct Gp44Host {
    Gp44AddBoxFn addBox;
    void *ctx;
};

// Laufzustand: gebaute Box-Indizes je Tabelleneintrag (-1 = keine
// Box abgelehnt) plus ehrliche Zaehler fuer Test und Diagnose.
struct Gp44State {
    int built;
    int boxIdx[GP44_BOX_COUNT];
    int builtBoxes;
};

static inline int gp44BoxCount(void) {
    return GP44_BOX_COUNT;
}

// Standort und Masse einer Tabellenbox lesen (1 = ok, 0 = falsch).
static inline int gp44BoxDef(int idx, const Gp44Def **out) {
    if (idx < 0 || idx >= GP44_BOX_COUNT) return 0;
    if (out == NULL) return 0;
    *out = &kGp44Props[idx];
    return 1;
}

// Zustand nullen (Box-Indizes zuruecksetzen).
static inline void gp44Reset(Gp44State *st) {
    int i;
    if (st == NULL) return;
    st->built = 0;
    for (i = 0; i < GP44_BOX_COUNT; i++) st->boxIdx[i] = -1;
    st->builtBoxes = 0;
}

// Alle 46 Boxen einmalig an den Host melden: genau ein addBox je
// Tabelleneintrag, keine Wandkollisionen, kein Tick.
// Rueckgabe ist die Zahl erfolgreich gebuchter Boxen (0 ohne
// Zustand oder Host). Der Host muss VOR dem Spieler-Block
// aufgerufen werden, damit die Boxen statisch im Grid landen.
static inline int gp44Build(Gp44State *st, Gp44Host *host) {
    int i;
    int built = 0;
    if (st == NULL) return 0;
    gp44Reset(st);
    if (host == NULL || host->addBox == NULL) return 0;
    for (i = 0; i < GP44_BOX_COUNT; i++) {
        const Gp44Def *d = &kGp44Props[i];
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

#endif // GTA_PS2_GFX_TRAFOTURM_P44_H
