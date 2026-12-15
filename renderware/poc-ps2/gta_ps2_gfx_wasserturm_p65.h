// Historischer Wasserturm nordwestlich der Halle:
// Beton-Fundamente und 4 Beine mit Ringverband, acht-
// eckiger Stahlbehaelter aus Boxen, gestuftes Kegel-
// dach mit Flugwarnleuchte, Aufstiegsleiter, kleines
// Pumpenhaus am Fuss, Zaunlauf mit Tor und 2 Hof-
// leuchten im eingefriedeten Gelaende (PS2-Grafik).
// Ursprung (0,0) = Hallenmittelpunkt, x Ost, y Nord. Alle
// Masse in Metern im echten 1:1-Massstab (Spieler 1,75 m).
// Reines C++98 (ee-g++ 3.2.3), kein Heap, kein STL, keine
// Laufzeit-Trig: nur eine const-Tabelle und Host-Rueckrufe.
//
// Budget (statisch, 0 Laufzeit-Kosten): genau 46 Boxen
// (P65_BOX_COUNT = 46), 0 neue Wandkollisionen, 0 neue
// Texturen. Der Boot-Hook laeuft im Weltaufbau VOR dem
// Spieler-Block, also landen alle Boxen im statischen
// Bereich (< playerCpuStart) im gta_far_render-Grid:
// kein Tick, keine Updates, keine neuen Texturen im VRAM.
//
// Lage (gegen village_data.h mit kOsmRoadSegs und
// kVillageBuildings, hesepe_real_data.h mit Gleisachse
// Typ 5 und allen Gebaeuden sowie alle Bestands-Header
// P1 bis P64 geprueft): Turm-Mitte (-170, 210), nord-
// westlich ausserhalb der Hallen-Ausschlusszone
// x[-45..45] y[-45..45]. Die Zaunlinie liegt bei
// +-7,04 m um die Mitte. Kleinste Kantenabstaende
// (jeweils Boxkante zu Achse): OSM-Strassen 37,76 m
// (gefordert >= 4,5 m), Gleisachse Typ 5 rund
// 1374 m (gefordert >= 5,5 m), Gebaeude 47,17 m;
// die Turm-Mitte ist 56,36 m von der naechsten
// Bestands-Box-Mitte entfernt (Header-Schwerpunkt
// naechster Pfeiler 268,61 m; gefordert >= 25 m).
//
// Bestandteile (46 Boxen):
//   Gruppe A Tragwerk (13): 4 Fundamentplatten
//     (z 0,00..0,40), 4 Betonbeine (z 0,40..5,60) im
//     Quadrat +-2,20 m, 1 Ringverband aus 4 Stahl-
//     streben zwischen den Beinen (z 1,90..2,20) und
//     Deckplatte (z 5,60..6,35).
//   Gruppe B Behaelter (9): achteckiger Stahltank
//     (z 6,35..9,05) aus Mittelkern, 4 Mittelfeldern
//     (Ost/West/Nord/Sued bis +-3,00 m) und 4 Eck-
//     feldern; die Grundrisstafel ist lueckenlos und
//     beruehrt sich nur an den Feldgrenzen.
//   Gruppe C Dach (5): auskragende Traufe und 2
//     sinkende Stufen als Kegeldach-Naeherung bis
//     z 10,60, rote Flugwarnleuchte auf der Kappe
//     (glow = 1, z 10,60..10,90).
//   Gruppe D Leiter (6): 2 Holme vom Boden bis zur
//     Deckplatte (z 0,00..5,60), 2 Holme an der
//     Suedwand des Behaelters (z 6,35..9,05) und 2
//     Sprossen zwischen den unteren Holmen.
//   Gruppe E Pumpenhaus (3): Klinkerbau mit Flach-
//     dach (z 0,00..2,85) suedostlich am Turmfuss
//     und Tuer an der Suedseite.
//   Gruppe F Zaun und Tor (6): Zaunlaeufer an allen
//     4 Seiten (z 0,00..1,60) bei +-7,00 m, Suedseite
//     mit 1,80 m Torluecke und versetztem Torfluegel
//     innen an der Luecke.
//   Gruppe G Hofleuchten (4): 2 Stahlmasten an der
//     Nordkante des Gelaendes (Schaft z 0,00..3,40)
//     mit warmer Leuchte (glow = 1, z 3,40..3,65).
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
// konstruktiven Verbindungsflaechen (Schichten,
// Dachstufen, Bein/Verband, Zaunecken, Mast/Leuchte).
#ifndef GTA_PS2_GFX_WASSERTURM_P65_H
#define GTA_PS2_GFX_WASSERTURM_P65_H

#include <stddef.h>

#define P65_BOX_COUNT 46
#define P65_STRUCTURE_BOXES 13
#define P65_TANK_BOXES 9
#define P65_ROOF_BOXES 5
#define P65_LADDER_BOXES 6
#define P65_PUMPHOUSE_BOXES 3
#define P65_FENCE_BOXES 6
#define P65_LAMP_BOXES 4

// Gruppen der Tabelle (nur Doku, Zaehlung und Vorschau).
#define P65_KIND_STRUCTURE 0
#define P65_KIND_TANK 1
#define P65_KIND_ROOF 2
#define P65_KIND_LADDER 3
#define P65_KIND_PUMPHOUSE 4
#define P65_KIND_FENCE 5
#define P65_KIND_LAMP 6

// Teile je Gruppe (part-Feld der Tabelle).
#define P65_PART_FOOTING 0      // Tragwerk: Fundamentplatte
#define P65_PART_LEG 1          // Tragwerk: Betonbein
#define P65_PART_BRACE_N 2      // Tragwerk: Verband Nord
#define P65_PART_BRACE_S 3      // Tragwerk: Verband Sued
#define P65_PART_BRACE_E 4      // Tragwerk: Verband Ost
#define P65_PART_BRACE_W 5      // Tragwerk: Verband West
#define P65_PART_DECK 6         // Tragwerk: Deckplatte
#define P65_PART_TANK_CENTER 0  // Behaelter: Mittelkern
#define P65_PART_TANK_EAST 1    // Behaelter: Mittelfeld Ost
#define P65_PART_TANK_WEST 2    // Behaelter: Mittelfeld West
#define P65_PART_TANK_NORTH 3   // Behaelter: Mittelfeld Nord
#define P65_PART_TANK_SOUTH 4   // Behaelter: Mittelfeld Sued
#define P65_PART_TANK_NE 5      // Behaelter: Eckfeld Nordost
#define P65_PART_TANK_NW 6      // Behaelter: Eckfeld Nordwest
#define P65_PART_TANK_SE 7      // Behaelter: Eckfeld Suedost
#define P65_PART_TANK_SW 8      // Behaelter: Eckfeld Suedwest
#define P65_PART_ROOF_EAVE 0    // Dach: Traufe
#define P65_PART_ROOF_STEP1 1   // Dach: Stufe 1
#define P65_PART_ROOF_STEP2 2   // Dach: Stufe 2
#define P65_PART_ROOF_CAP 3     // Dach: Kappe
#define P65_PART_AVIATION_LAMP 4  // Dach: Flugwarnleuchte
#define P65_PART_RAIL_LOW_L 0   // Leiter: Holm unten links
#define P65_PART_RAIL_LOW_R 1   // Leiter: Holm unten rechts
#define P65_PART_RAIL_UP_L 2    // Leiter: Holm oben links
#define P65_PART_RAIL_UP_R 3    // Leiter: Holm oben rechts
#define P65_PART_RUNG_LOW 4     // Leiter: Sprosse unten
#define P65_PART_RUNG_HIGH 5    // Leiter: Sprosse oben
#define P65_PART_PUMP_WALL 0    // Pumpenhaus: Klinkerbau
#define P65_PART_PUMP_ROOF 1    // Pumpenhaus: Flachdach
#define P65_PART_PUMP_DOOR 2    // Pumpenhaus: Tuer Sued
#define P65_PART_FENCE_NORTH 0  // Zaun: Lauf Nord
#define P65_PART_FENCE_EAST 1   // Zaun: Lauf Ost
#define P65_PART_FENCE_WEST 2   // Zaun: Lauf West
#define P65_PART_FENCE_SOUTH_L 3  // Zaun: Lauf Sued links
#define P65_PART_FENCE_SOUTH_R 4  // Zaun: Lauf Sued rechts
#define P65_PART_GATE 5         // Zaun: Torfluegel
#define P65_PART_LAMP_POST 0    // Hofleuchte: Stahlmast
#define P65_PART_LAMP_HEAD 1    // Hofleuchte: Leuchte

// Texturen wie TEX_* in main_ps2.cpp (0 Stein, 3 Holz, 9 Metall).
#define P65_TEX_STONE 0
#define P65_TEX_WOOD 3
#define P65_TEX_METAL 9
#define P65_TEX_FLAT (-1)

struct P65Def {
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

// Die 46 Wasserturm-Boxen in Baufolge (Meter, Ursprung
// Hallenmitte, Turm-Mitte (-170, 210)). Der _test
// vergleicht diese Tabelle zeilengenau mit dem Kompilat.
static const P65Def kP65Wasserturm[P65_BOX_COUNT] = {
    // Gruppe A: Fundamente, Beine, Ringverband, Deckplatte
    {P65_KIND_STRUCTURE, P65_PART_FOOTING, -167.8f, 212.2f, 0.2f, 0.45f, 0.45f, 0.2f, 148, 146, 138, P65_TEX_STONE, 0},
    {P65_KIND_STRUCTURE, P65_PART_FOOTING, -172.2f, 212.2f, 0.2f, 0.45f, 0.45f, 0.2f, 148, 146, 138, P65_TEX_STONE, 0},
    {P65_KIND_STRUCTURE, P65_PART_FOOTING, -172.2f, 207.8f, 0.2f, 0.45f, 0.45f, 0.2f, 148, 146, 138, P65_TEX_STONE, 0},
    {P65_KIND_STRUCTURE, P65_PART_FOOTING, -167.8f, 207.8f, 0.2f, 0.45f, 0.45f, 0.2f, 148, 146, 138, P65_TEX_STONE, 0},
    {P65_KIND_STRUCTURE, P65_PART_LEG, -167.8f, 212.2f, 3.0f, 0.225f, 0.225f, 2.6f, 158, 154, 144, P65_TEX_STONE, 0},
    {P65_KIND_STRUCTURE, P65_PART_LEG, -172.2f, 212.2f, 3.0f, 0.225f, 0.225f, 2.6f, 158, 154, 144, P65_TEX_STONE, 0},
    {P65_KIND_STRUCTURE, P65_PART_LEG, -172.2f, 207.8f, 3.0f, 0.225f, 0.225f, 2.6f, 158, 154, 144, P65_TEX_STONE, 0},
    {P65_KIND_STRUCTURE, P65_PART_LEG, -167.8f, 207.8f, 3.0f, 0.225f, 0.225f, 2.6f, 158, 154, 144, P65_TEX_STONE, 0},
    {P65_KIND_STRUCTURE, P65_PART_BRACE_N, -170.0f, 212.2f, 2.05f, 1.975f, 0.09f, 0.15f, 96, 100, 106, P65_TEX_METAL, 0},
    {P65_KIND_STRUCTURE, P65_PART_BRACE_S, -170.0f, 207.8f, 2.05f, 1.975f, 0.09f, 0.15f, 96, 100, 106, P65_TEX_METAL, 0},
    {P65_KIND_STRUCTURE, P65_PART_BRACE_E, -167.8f, 210.0f, 2.05f, 0.09f, 1.975f, 0.15f, 96, 100, 106, P65_TEX_METAL, 0},
    {P65_KIND_STRUCTURE, P65_PART_BRACE_W, -172.2f, 210.0f, 2.05f, 0.09f, 1.975f, 0.15f, 96, 100, 106, P65_TEX_METAL, 0},
    {P65_KIND_STRUCTURE, P65_PART_DECK, -170.0f, 210.0f, 5.975f, 2.5f, 2.5f, 0.375f, 140, 138, 130, P65_TEX_STONE, 0},
    // Gruppe B: Achteck-Behaelter z 6,35..9,05 (9 Felder)
    {P65_KIND_TANK, P65_PART_TANK_CENTER, -170.0f, 210.0f, 7.7f, 1.2f, 1.2f, 1.35f, 112, 124, 132, P65_TEX_METAL, 0},
    {P65_KIND_TANK, P65_PART_TANK_EAST, -167.9f, 210.0f, 7.7f, 0.9f, 1.2f, 1.35f, 112, 124, 132, P65_TEX_METAL, 0},
    {P65_KIND_TANK, P65_PART_TANK_WEST, -172.1f, 210.0f, 7.7f, 0.9f, 1.2f, 1.35f, 112, 124, 132, P65_TEX_METAL, 0},
    {P65_KIND_TANK, P65_PART_TANK_NORTH, -170.0f, 212.1f, 7.7f, 1.2f, 0.9f, 1.35f, 112, 124, 132, P65_TEX_METAL, 0},
    {P65_KIND_TANK, P65_PART_TANK_SOUTH, -170.0f, 207.9f, 7.7f, 1.2f, 0.9f, 1.35f, 112, 124, 132, P65_TEX_METAL, 0},
    {P65_KIND_TANK, P65_PART_TANK_NE, -168.2f, 211.8f, 7.7f, 0.6f, 0.6f, 1.35f, 104, 116, 124, P65_TEX_METAL, 0},
    {P65_KIND_TANK, P65_PART_TANK_NW, -171.8f, 211.8f, 7.7f, 0.6f, 0.6f, 1.35f, 104, 116, 124, P65_TEX_METAL, 0},
    {P65_KIND_TANK, P65_PART_TANK_SE, -168.2f, 208.2f, 7.7f, 0.6f, 0.6f, 1.35f, 104, 116, 124, P65_TEX_METAL, 0},
    {P65_KIND_TANK, P65_PART_TANK_SW, -171.8f, 208.2f, 7.7f, 0.6f, 0.6f, 1.35f, 104, 116, 124, P65_TEX_METAL, 0},
    // Gruppe C: Kegeldach-Stufen und Flugwarnleuchte
    {P65_KIND_ROOF, P65_PART_ROOF_EAVE, -170.0f, 210.0f, 9.25f, 3.2f, 3.2f, 0.2f, 62, 66, 76, P65_TEX_METAL, 0},
    {P65_KIND_ROOF, P65_PART_ROOF_STEP1, -170.0f, 210.0f, 9.65f, 2.3f, 2.3f, 0.2f, 68, 72, 82, P65_TEX_METAL, 0},
    {P65_KIND_ROOF, P65_PART_ROOF_STEP2, -170.0f, 210.0f, 10.05f, 1.3f, 1.3f, 0.2f, 62, 66, 76, P65_TEX_METAL, 0},
    {P65_KIND_ROOF, P65_PART_ROOF_CAP, -170.0f, 210.0f, 10.425f, 0.5f, 0.5f, 0.175f, 74, 78, 88, P65_TEX_METAL, 0},
    {P65_KIND_ROOF, P65_PART_AVIATION_LAMP, -170.0f, 210.0f, 10.75f, 0.14f, 0.14f, 0.15f, 255, 44, 38, P65_TEX_FLAT, 1},
    // Gruppe D: Aufstiegsleiter an der Suedseite
    {P65_KIND_LADDER, P65_PART_RAIL_LOW_L, -170.28f, 207.38f, 2.8f, 0.045f, 0.045f, 2.8f, 70, 74, 80, P65_TEX_METAL, 0},
    {P65_KIND_LADDER, P65_PART_RAIL_LOW_R, -169.72f, 207.38f, 2.8f, 0.045f, 0.045f, 2.8f, 70, 74, 80, P65_TEX_METAL, 0},
    {P65_KIND_LADDER, P65_PART_RAIL_UP_L, -170.28f, 206.9f, 7.7f, 0.045f, 0.045f, 1.35f, 70, 74, 80, P65_TEX_METAL, 0},
    {P65_KIND_LADDER, P65_PART_RAIL_UP_R, -169.72f, 206.9f, 7.7f, 0.045f, 0.045f, 1.35f, 70, 74, 80, P65_TEX_METAL, 0},
    {P65_KIND_LADDER, P65_PART_RUNG_LOW, -170.0f, 207.38f, 1.875f, 0.235f, 0.04f, 0.075f, 70, 74, 80, P65_TEX_METAL, 0},
    {P65_KIND_LADDER, P65_PART_RUNG_HIGH, -170.0f, 207.38f, 3.675f, 0.235f, 0.04f, 0.075f, 70, 74, 80, P65_TEX_METAL, 0},
    // Gruppe E: Pumpenhaus am Turmfuss (Suedost)
    {P65_KIND_PUMPHOUSE, P65_PART_PUMP_WALL, -165.4f, 206.6f, 1.3f, 1.6f, 1.2f, 1.3f, 154, 84, 66, P65_TEX_STONE, 0},
    {P65_KIND_PUMPHOUSE, P65_PART_PUMP_ROOF, -165.4f, 206.6f, 2.725f, 1.8f, 1.4f, 0.125f, 62, 66, 76, P65_TEX_METAL, 0},
    {P65_KIND_PUMPHOUSE, P65_PART_PUMP_DOOR, -165.4f, 205.35f, 1.2f, 0.45f, 0.05f, 0.9f, 52, 74, 58, P65_TEX_WOOD, 0},
    // Gruppe F: Zaunlauf mit Torluecke und Torfluegel
    {P65_KIND_FENCE, P65_PART_FENCE_NORTH, -170.0f, 217.0f, 0.8f, 7.0f, 0.04f, 0.8f, 132, 136, 140, P65_TEX_METAL, 0},
    {P65_KIND_FENCE, P65_PART_FENCE_EAST, -163.0f, 210.0f, 0.8f, 0.04f, 6.96f, 0.8f, 132, 136, 140, P65_TEX_METAL, 0},
    {P65_KIND_FENCE, P65_PART_FENCE_WEST, -177.0f, 210.0f, 0.8f, 0.04f, 6.96f, 0.8f, 132, 136, 140, P65_TEX_METAL, 0},
    {P65_KIND_FENCE, P65_PART_FENCE_SOUTH_L, -173.95f, 203.0f, 0.8f, 3.05f, 0.04f, 0.8f, 132, 136, 140, P65_TEX_METAL, 0},
    {P65_KIND_FENCE, P65_PART_FENCE_SOUTH_R, -166.05f, 203.0f, 0.8f, 3.05f, 0.04f, 0.8f, 132, 136, 140, P65_TEX_METAL, 0},
    {P65_KIND_FENCE, P65_PART_GATE, -170.1f, 203.45f, 0.8f, 0.8f, 0.04f, 0.8f, 108, 112, 116, P65_TEX_METAL, 0},
    // Gruppe G: 2 Hofleuchten an der Nordkante
    {P65_KIND_LAMP, P65_PART_LAMP_POST, -175.8f, 215.8f, 1.7f, 0.06f, 0.06f, 1.7f, 96, 100, 106, P65_TEX_METAL, 0},
    {P65_KIND_LAMP, P65_PART_LAMP_HEAD, -175.8f, 215.8f, 3.525f, 0.16f, 0.16f, 0.125f, 255, 238, 200, P65_TEX_FLAT, 1},
    {P65_KIND_LAMP, P65_PART_LAMP_POST, -164.2f, 215.8f, 1.7f, 0.06f, 0.06f, 1.7f, 96, 100, 106, P65_TEX_METAL, 0},
    {P65_KIND_LAMP, P65_PART_LAMP_HEAD, -164.2f, 215.8f, 3.525f, 0.16f, 0.16f, 0.125f, 255, 238, 200, P65_TEX_FLAT, 1},
};

// Host-Rueckruf (siehe Kopf). ctx wird unveraendert durchgereicht.
typedef int (*P65AddBoxFn)(void *ctx, float cx, float cy, float cz,
                           float hx, float hy, float hz,
                           int texId, int r, int g, int b, int glow);

struct P65Host {
    P65AddBoxFn addBox;
    void *ctx;
};

// Laufzustand: gebaute Box-Indizes je Tabelleneintrag (-1 =
// keine Box abgelehnt) plus ehrliche Zaehler fuer Test und
// Diagnose.
struct P65State {
    int built;
    int boxIdx[P65_BOX_COUNT];
    int builtBoxes;
};

static inline int p65BoxCount(void) {
    return P65_BOX_COUNT;
}

// Standort und Masse einer Tabellenbox lesen (1 = ok, 0 = falsch).
static inline int p65BoxDef(int idx, const P65Def **out) {
    if (idx < 0 || idx >= P65_BOX_COUNT) return 0;
    if (out == NULL) return 0;
    *out = &kP65Wasserturm[idx];
    return 1;
}

// Zustand nullen (Box-Indizes zuruecksetzen).
static inline void p65Reset(P65State *st) {
    int i;
    if (st == NULL) return;
    st->built = 0;
    for (i = 0; i < P65_BOX_COUNT; i++) st->boxIdx[i] = -1;
    st->builtBoxes = 0;
}

// Alle 46 Wasserturm-Boxen einmalig an den Host melden:
// genau ein addBox je Tabelleneintrag, keine
// Wandkollisionen, kein Tick. Rueckgabe ist die Zahl
// erfolgreich gebuchter Boxen (0 ohne Zustand oder Host).
// Der Host muss VOR dem Spieler-Block aufgerufen werden,
// damit die Boxen statisch im Grid landen.
static inline int p65Build(P65State *st, P65Host *host) {
    int i;
    int built = 0;
    if (st == NULL) return 0;
    p65Reset(st);
    if (host == NULL || host->addBox == NULL) return 0;
    for (i = 0; i < P65_BOX_COUNT; i++) {
        const P65Def *d = &kP65Wasserturm[i];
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

#endif // GTA_PS2_GFX_WASSERTURM_P65_H
