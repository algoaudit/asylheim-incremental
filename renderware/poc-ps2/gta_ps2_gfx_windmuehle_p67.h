// Historische Turmwindmuehle (Turmwindmuehle) auf freier
// Anhoehe noerdlich des Dorfkerns: verjuengter Stein-
// turm (3 Stufen, ~8 m bis zur Kappe) mit drehbarer,
// statisch gestellter Kappe, 4 Gitterfluegeln in
// X-Haltung (statisch, kein Tick), Schwanzbalken mit
// Leiter, Buehnenring bei ~4 m, Anbau-Schuppen, Zaunlauf
// und 2 Wegleuchten (PS2-Grafik, Pfeiler 67).
// Ursprung (0,0) = Hallenmittelpunkt, x Ost, y Nord. Alle
// Masse in Metern im echten 1:1-Massstab (Spieler 1,75 m).
// Reines C++98 (ee-g++ 3.2.3), kein Heap, kein STL, keine
// Laufzeit-Trig: nur eine const-Tabelle und Host-Rueckrufe.
//
// Budget (statisch, 0 Laufzeit-Kosten): genau 46 Boxen
// (P67_BOX_COUNT = 46), 0 neue Wandkollisionen, 0 neue
// Texturen. Der Boot-Hook laeuft im Weltaufbau VOR dem
// Spieler-Block, also landen alle Boxen im statischen
// Bereich (< playerCpuStart) im gta_far_render-Grid:
// kein Tick, keine Updates, keine neuen Texturen im VRAM.
//
// Lage (gegen hesepe_real_data.h, main_ps2.cpp und alle
// Bestands-Header geprueft): Die Anlage steht auf freier
// Anhoehe im Norden bei Mitte (115.0, 225.0), abseits
// des Dorfkerns und der Gleisachse (Typ 5, ueber 1000 m
// fern, Binnenlage). Turm-Mitte (115.0, 225.0), Segel-
// ebene suedlich bei y = 225.0 - 3,79, Schwanzbalken nach
// Norden bis y = 225.0 + 6,28, Anbau oestlich, Zaun west-
// lich. Kleinster Abstand einer Box-Kante zu einer
// Strassenachse: rund 44 m (naechste Achse noerdlich);
// Segelspitzen (x 115.0 - 4,40 bis 115.0 + 4,40, oben
// z = 10,50) bleiben damit ebenfalls weit ueber 5,5 m von
// jeder Achse. Alle Gebaeude bleiben 3D-disjunkt frei;
// der kleinste Gebaeude-Abstand betraegt rund 46 m. Zu
// allen Bestands-Pfeilerboxen (P1-P64) gibt es keine
// 3D-Ueberlappung; der kleinste Abstand zu einer
// Bestands-Box betraegt ueber 130 m (damit auch >= 25 m
// zu allen bisherigen Pfeiler-Mitten). Die Hallen-
// Ausschlusszone x[-45..45], y[-45..45] wird nicht
// beruehrt (Anlage ab y = 225.0 - 4,82).
//
// Bestandteile (46 Boxen):
//   Gruppe A Turm und Kappe (17): Plinthe (z 0,00..0,30),
//     verjuengter Steinturm in 3 Stufen (z 0,30..6,20;
//     Halbmase 2,90 -> 2,55 -> 2,20), drehbare Kappe in
//     3 Stufen bis z 8,00 (statisch gestellt, kein Tick)
//     mit Wetterfahnen-Knauf (z 8,00..8,30), Segment-
//     tuer Sued, Fenstern Ost/West/Nord/Sued und Buehnen-
//     ring bei z ~4,02: 4 Platten (Sued/Nord/Ost/West)
//     aussen am Turm-Mittelteil (z 3,93..4,11).
//   Gruppe B Segel X-Haltung (13): Nabe an der Kappe-
//     Suedwand (z 6,48..7,32, Achse bis y = 225.0 - 3,70)
//     und 4 Gitterfluegel in X-Stellung, je 3 Boxen:
//     Innenholm (waagrecht), Steigstuetze (senkrecht) und
//     Aussenblatt (waagrecht) - die Treppenstaffelung
//     zeichnet die 45-nahe Diagonale aus achsparallelen
//     Boxen nach. Spitzen oben z = 10,50, unten z = 3,30,
//     seitlich x = 115.0 - 4,40 / 115.0 + 4,40. Segel-
//     ebene y = 225.0 - 3,79 (0,25 m vor der Buehne).
//   Gruppe C Schwanz/Gelaende (12): Schwanzbalken nach
//     Norden von der Kappe (z 5,22..5,78, bis
//     y = 225.0 + 6,20) mit kleiner Leiter (2 Boxen:
//     Leiterholm z 3,40..5,22 und Sprosse) am Balkenende,
//     tragender Stuetze bis zum Boden und kleinem
//     Wagenrad; Anbau-Schuppen Ost (Koerper z 0,00..2,60,
//     Dach bis 3,10, Tuer suedlich); Zaunlauf West mit
//     2 Pfosten und 2 Zwischenriegeln.
//   Gruppe D Wegleuchten (4): 2 Stahlleuchten (Mast
//     z 0,00..2,60, Leuchtkopf glow = 1, z 2,60..2,90) an
//     Tuerweg und Schuppenecke.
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
// konstruktiven Verbindungsflaechen (Schichten, Segel-
// staffelung, Buehnen-/Turmwand, Mast/Leuchtkopf).
#ifndef GTA_PS2_GFX_WINDMUEHLE_P67_H
#define GTA_PS2_GFX_WINDMUEHLE_P67_H

#include <stddef.h>

#define P67_BOX_COUNT 46
#define P67_TOWER_BOXES 17
#define P67_SAIL_BOXES 13
#define P67_TAIL_BOXES 12
#define P67_LAMP_BOXES 4

// Gruppen der Tabelle (nur Doku, Zaehlung und Vorschau).
#define P67_KIND_TOWER 0
#define P67_KIND_SAIL 1
#define P67_KIND_TAIL 2
#define P67_KIND_LAMP 3

// Teile je Gruppe (part-Feld der Tabelle).
#define P67_PART_PLINTH 0       // Turm: Plinthe
#define P67_PART_BASE 1         // Turm: Unterstufe
#define P67_PART_MID 2          // Turm: Mittelstufe
#define P67_PART_UPPER 3        // Turm: Oberstufe
#define P67_PART_CAP_LOW 4      // Kappe: Unterstufe
#define P67_PART_CAP_MID 5      // Kappe: Mittelstufe
#define P67_PART_CAP_TOP 6      // Kappe: Oberstufe
#define P67_PART_DOOR 7         // Turm: Tuer Sued
#define P67_PART_WIN_E 8        // Turm: Fenster Ost
#define P67_PART_WIN_W 9        // Turm: Fenster West
#define P67_PART_STAGE_S 10     // Buehne Sued
#define P67_PART_STAGE_N 11     // Buehne Nord
#define P67_PART_STAGE_E 12     // Buehne Ost
#define P67_PART_STAGE_W 13     // Buehne West
#define P67_PART_WIN_N 14       // Turm: Fenster Nord oben
#define P67_PART_WIN_S 15       // Turm: Fenster Sued oben
#define P67_PART_FINIAL 16      // Kappe: Wetterfahnen-Knauf
#define P67_PART_HUB 0          // Segel: Nabe
#define P67_PART_SAIL_NE_A 1    // Segel NO: Innenholm
#define P67_PART_SAIL_NE_B 2    // Segel NO: Steigstuetze
#define P67_PART_SAIL_NE_C 3    // Segel NO: Aussenblatt
#define P67_PART_SAIL_NW_A 4    // Segel NW: Innenholm
#define P67_PART_SAIL_NW_B 5    // Segel NW: Steigstuetze
#define P67_PART_SAIL_NW_C 6    // Segel NW: Aussenblatt
#define P67_PART_SAIL_SE_A 7    // Segel SO: Innenholm
#define P67_PART_SAIL_SE_B 8    // Segel SO: Steigstuetze
#define P67_PART_SAIL_SE_C 9    // Segel SO: Aussenblatt
#define P67_PART_SAIL_SW_A 10   // Segel SW: Innenholm
#define P67_PART_SAIL_SW_B 11   // Segel SW: Steigstuetze
#define P67_PART_SAIL_SW_C 12   // Segel SW: Aussenblatt
#define P67_PART_TAIL_BEAM 0    // Schwanz: Balken Nord
#define P67_PART_LADDER 1       // Schwanz: Leiterholm
#define P67_PART_RUNG 2         // Schwanz: Leitersprosse
#define P67_PART_STRUT 3        // Schwanz: Stuetze
#define P67_PART_WHEEL 4        // Schwanz: Wagenrad
#define P67_PART_ANNEX 5        // Anbau: Koerper
#define P67_PART_ANNEX_ROOF 6   // Anbau: Dach
#define P67_PART_ANNEX_DOOR 7   // Anbau: Tuer Sued
#define P67_PART_FENCE_POST 8   // Zaun: Pfosten (2x)
#define P67_PART_FENCE_RAIL 9   // Zaun: Riegel (2x)
#define P67_PART_LAMP_POST 0    // Leuchte: Stahlmast
#define P67_PART_LAMP_HEAD 1    // Leuchte: Leuchtkopf

// Texturen wie TEX_* in main_ps2.cpp (0 Stein, 3 Holz, 9 Metall).
#define P67_TEX_STONE 0
#define P67_TEX_WOOD 3
#define P67_TEX_METAL 9
#define P67_TEX_FLAT (-1)

struct P67Def {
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

// Die 46 Turmwindmuehlen-Boxen in Baufolge (Meter,
// Ursprung Hallenmitte). Der _test vergleicht diese
// Tabelle zeilengenau mit dem Kompilat.
static const P67Def kP67Windmuehle[P67_BOX_COUNT] = {
    // Gruppe A: Plinthe, Turm (3 Stufen), Kappe (3 Stufen), Tuer, Fenster, Buehnenring z 4,02
    {P67_KIND_TOWER, P67_PART_PLINTH, 115.0f, 225.0f, 0.15f, 3.4f, 3.4f, 0.15f, 96, 92, 86, P67_TEX_STONE, 0},
    {P67_KIND_TOWER, P67_PART_BASE, 115.0f, 225.0f, 1.4f, 2.9f, 2.9f, 1.1f, 168, 150, 128, P67_TEX_STONE, 0},
    {P67_KIND_TOWER, P67_PART_MID, 115.0f, 225.0f, 3.5f, 2.55f, 2.55f, 1.0f, 176, 158, 136, P67_TEX_STONE, 0},
    {P67_KIND_TOWER, P67_PART_UPPER, 115.0f, 225.0f, 5.35f, 2.2f, 2.2f, 0.85f, 170, 152, 130, P67_TEX_STONE, 0},
    {P67_KIND_TOWER, P67_PART_CAP_LOW, 115.0f, 225.0f, 6.6f, 2.6f, 2.6f, 0.4f, 88, 72, 58, P67_TEX_WOOD, 0},
    {P67_KIND_TOWER, P67_PART_CAP_MID, 115.0f, 225.0f, 7.3f, 2.2f, 2.2f, 0.3f, 96, 78, 62, P67_TEX_WOOD, 0},
    {P67_KIND_TOWER, P67_PART_CAP_TOP, 115.0f, 225.0f, 7.8f, 1.5f, 1.5f, 0.2f, 64, 66, 74, P67_TEX_METAL, 0},
    {P67_KIND_TOWER, P67_PART_DOOR, 115.6f, 222.04f, 1.2f, 0.55f, 0.06f, 0.9f, 70, 52, 38, P67_TEX_WOOD, 0},
    {P67_KIND_TOWER, P67_PART_WIN_E, 117.61f, 225.0f, 3.45f, 0.06f, 0.7f, 0.45f, 214, 196, 150, P67_TEX_FLAT, 0},
    {P67_KIND_TOWER, P67_PART_WIN_W, 112.39f, 225.0f, 3.45f, 0.06f, 0.7f, 0.45f, 214, 196, 150, P67_TEX_FLAT, 0},
    {P67_KIND_TOWER, P67_PART_STAGE_S, 115.0f, 222.0f, 4.02f, 2.55f, 0.45f, 0.09f, 110, 92, 70, P67_TEX_WOOD, 0},
    {P67_KIND_TOWER, P67_PART_STAGE_N, 115.0f, 228.0f, 4.02f, 2.55f, 0.45f, 0.09f, 110, 92, 70, P67_TEX_WOOD, 0},
    {P67_KIND_TOWER, P67_PART_STAGE_E, 118.0f, 225.0f, 4.02f, 0.45f, 2.55f, 0.09f, 110, 92, 70, P67_TEX_WOOD, 0},
    {P67_KIND_TOWER, P67_PART_STAGE_W, 112.0f, 225.0f, 4.02f, 0.45f, 2.55f, 0.09f, 110, 92, 70, P67_TEX_WOOD, 0},
    {P67_KIND_TOWER, P67_PART_WIN_N, 114.0f, 227.26f, 5.3f, 0.6f, 0.06f, 0.45f, 214, 196, 150, P67_TEX_FLAT, 0},
    {P67_KIND_TOWER, P67_PART_WIN_S, 115.8f, 222.74f, 5.3f, 0.6f, 0.06f, 0.45f, 214, 196, 150, P67_TEX_FLAT, 0},
    {P67_KIND_TOWER, P67_PART_FINIAL, 115.0f, 225.0f, 8.15f, 0.12f, 0.12f, 0.15f, 200, 170, 80, P67_TEX_METAL, 0},
    // Gruppe B: Nabe und 4 Segel in X-Haltung (gestuft: Innenholm, Steigstuetze, Aussenblatt)
    {P67_KIND_SAIL, P67_PART_HUB, 115.0f, 221.85f, 6.9f, 0.42f, 0.55f, 0.42f, 76, 78, 84, P67_TEX_METAL, 0},
    {P67_KIND_SAIL, P67_PART_SAIL_NE_A, 116.11f, 221.21f, 7.2f, 0.69f, 0.09f, 0.3f, 152, 132, 106, P67_TEX_WOOD, 0},
    {P67_KIND_SAIL, P67_PART_SAIL_NE_B, 117.02f, 221.21f, 8.7f, 0.22f, 0.09f, 1.2f, 140, 120, 96, P67_TEX_WOOD, 0},
    {P67_KIND_SAIL, P67_PART_SAIL_NE_C, 118.1f, 221.21f, 10.2f, 1.3f, 0.11f, 0.3f, 160, 140, 112, P67_TEX_WOOD, 0},
    {P67_KIND_SAIL, P67_PART_SAIL_NW_A, 113.89f, 221.21f, 7.2f, 0.69f, 0.09f, 0.3f, 152, 132, 106, P67_TEX_WOOD, 0},
    {P67_KIND_SAIL, P67_PART_SAIL_NW_B, 112.98f, 221.21f, 8.7f, 0.22f, 0.09f, 1.2f, 140, 120, 96, P67_TEX_WOOD, 0},
    {P67_KIND_SAIL, P67_PART_SAIL_NW_C, 111.9f, 221.21f, 10.2f, 1.3f, 0.11f, 0.3f, 160, 140, 112, P67_TEX_WOOD, 0},
    {P67_KIND_SAIL, P67_PART_SAIL_SE_A, 116.11f, 221.21f, 6.6f, 0.69f, 0.09f, 0.3f, 152, 132, 106, P67_TEX_WOOD, 0},
    {P67_KIND_SAIL, P67_PART_SAIL_SE_B, 117.02f, 221.21f, 5.1f, 0.22f, 0.09f, 1.2f, 140, 120, 96, P67_TEX_WOOD, 0},
    {P67_KIND_SAIL, P67_PART_SAIL_SE_C, 118.1f, 221.21f, 3.6f, 1.3f, 0.11f, 0.3f, 160, 140, 112, P67_TEX_WOOD, 0},
    {P67_KIND_SAIL, P67_PART_SAIL_SW_A, 113.89f, 221.21f, 6.6f, 0.69f, 0.09f, 0.3f, 152, 132, 106, P67_TEX_WOOD, 0},
    {P67_KIND_SAIL, P67_PART_SAIL_SW_B, 112.98f, 221.21f, 5.1f, 0.22f, 0.09f, 1.2f, 140, 120, 96, P67_TEX_WOOD, 0},
    {P67_KIND_SAIL, P67_PART_SAIL_SW_C, 111.9f, 221.21f, 3.6f, 1.3f, 0.11f, 0.3f, 160, 140, 112, P67_TEX_WOOD, 0},
    // Gruppe C: Schwanzbalken mit Leiter, Stuetze/Wagenrad, Anbau-Schuppen und Zaunlauf West
    {P67_KIND_TAIL, P67_PART_TAIL_BEAM, 115.0f, 229.2f, 5.5f, 0.28f, 2.0f, 0.28f, 96, 78, 60, P67_TEX_WOOD, 0},
    {P67_KIND_TAIL, P67_PART_LADDER, 115.0f, 231.0f, 4.31f, 0.5f, 0.08f, 0.91f, 110, 92, 70, P67_TEX_WOOD, 0},
    {P67_KIND_TAIL, P67_PART_RUNG, 115.0f, 231.14f, 4.4f, 0.55f, 0.06f, 0.12f, 124, 104, 80, P67_TEX_WOOD, 0},
    {P67_KIND_TAIL, P67_PART_STRUT, 115.0f, 231.0f, 1.7f, 0.18f, 0.18f, 1.7f, 88, 72, 56, P67_TEX_WOOD, 0},
    {P67_KIND_TAIL, P67_PART_WHEEL, 115.63f, 231.0f, 0.35f, 0.45f, 0.28f, 0.35f, 60, 58, 60, P67_TEX_METAL, 0},
    {P67_KIND_TAIL, P67_PART_ANNEX, 120.2f, 225.5f, 1.3f, 1.8f, 2.2f, 1.3f, 150, 128, 104, P67_TEX_WOOD, 0},
    {P67_KIND_TAIL, P67_PART_ANNEX_ROOF, 120.2f, 225.5f, 2.85f, 2.0f, 2.4f, 0.25f, 84, 66, 52, P67_TEX_WOOD, 0},
    {P67_KIND_TAIL, P67_PART_ANNEX_DOOR, 120.2f, 223.24f, 1.1f, 0.5f, 0.06f, 0.8f, 66, 50, 36, P67_TEX_WOOD, 0},
    {P67_KIND_TAIL, P67_PART_FENCE_POST, 109.5f, 221.0f, 0.55f, 0.09f, 0.09f, 0.55f, 96, 78, 60, P67_TEX_WOOD, 0},
    {P67_KIND_TAIL, P67_PART_FENCE_POST, 109.5f, 227.0f, 0.55f, 0.09f, 0.09f, 0.55f, 96, 78, 60, P67_TEX_WOOD, 0},
    {P67_KIND_TAIL, P67_PART_FENCE_RAIL, 109.5f, 224.0f, 1.05f, 0.06f, 2.91f, 0.08f, 108, 88, 66, P67_TEX_WOOD, 0},
    {P67_KIND_TAIL, P67_PART_FENCE_RAIL, 109.5f, 224.0f, 0.55f, 0.06f, 2.91f, 0.07f, 108, 88, 66, P67_TEX_WOOD, 0},
    // Gruppe D: 2 Wegleuchten (Mast + Leuchtkopf glow)
    {P67_KIND_LAMP, P67_PART_LAMP_POST, 111.2f, 220.4f, 1.3f, 0.09f, 0.09f, 1.3f, 70, 72, 76, P67_TEX_METAL, 0},
    {P67_KIND_LAMP, P67_PART_LAMP_HEAD, 111.2f, 220.4f, 2.75f, 0.22f, 0.22f, 0.15f, 255, 222, 170, P67_TEX_FLAT, 1},
    {P67_KIND_LAMP, P67_PART_LAMP_POST, 122.6f, 223.8f, 1.3f, 0.09f, 0.09f, 1.3f, 70, 72, 76, P67_TEX_METAL, 0},
    {P67_KIND_LAMP, P67_PART_LAMP_HEAD, 122.6f, 223.8f, 2.75f, 0.22f, 0.22f, 0.15f, 255, 222, 170, P67_TEX_FLAT, 1},
};

// Host-Rueckruf (siehe Kopf). ctx wird unveraendert durchgereicht.
typedef int (*P67AddBoxFn)(void *ctx, float cx, float cy, float cz,
                           float hx, float hy, float hz,
                           int texId, int r, int g, int b, int glow);

struct P67Host {
    P67AddBoxFn addBox;
    void *ctx;
};

// Laufzustand: gebaute Box-Indizes je Tabelleneintrag (-1 =
// keine Box abgelehnt) plus ehrliche Zaehler fuer Test und
// Diagnose.
struct P67State {
    int built;
    int boxIdx[P67_BOX_COUNT];
    int builtBoxes;
};

static inline int p67BoxCount(void) {
    return P67_BOX_COUNT;
}

// Standort und Masse einer Tabellenbox lesen (1 = ok, 0 = falsch).
static inline int p67BoxDef(int idx, const P67Def **out) {
    if (idx < 0 || idx >= P67_BOX_COUNT) return 0;
    if (out == NULL) return 0;
    *out = &kP67Windmuehle[idx];
    return 1;
}

// Zustand nullen (Box-Indizes zuruecksetzen).
static inline void p67Reset(P67State *st) {
    int i;
    if (st == NULL) return;
    st->built = 0;
    for (i = 0; i < P67_BOX_COUNT; i++) st->boxIdx[i] = -1;
    st->builtBoxes = 0;
}

// Alle 46 Turmwindmuehlen-Boxen einmalig an den Host
// melden: genau ein addBox je Tabelleneintrag, keine
// Wandkollisionen, kein Tick. Rueckgabe ist die Zahl
// erfolgreich gebuchter Boxen (0 ohne Zustand oder Host).
// Der Host muss VOR dem Spieler-Block aufgerufen werden,
// damit die Boxen statisch im Grid landen.
static inline int p67Build(P67State *st, P67Host *host) {
    int i;
    int built = 0;
    if (st == NULL) return 0;
    p67Reset(st);
    if (host == NULL || host->addBox == NULL) return 0;
    for (i = 0; i < P67_BOX_COUNT; i++) {
        const P67Def *d = &kP67Windmuehle[i];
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

#endif // GTA_PS2_GFX_WINDMUEHLE_P67_H

