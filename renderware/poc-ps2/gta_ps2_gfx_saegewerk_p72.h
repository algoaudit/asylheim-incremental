// Saegewerk: offene Saegehalle (Waende 4,0 m, First
// 6,0 m) mit Traversenbalken, Holzplatz mit 3 gestapelten
// Stammstapeln (gestuft, helle Stirnflaechen), Bandsaege-
// schuppen-Anbau mit Schornstein bis 7,5 m, 2 Bretter-
// stapeln, Saegemehlhaufen (gestuft), boxy Stapler-
// fahrzeug mit Mast und Gabeln, Buerohuette mit Leucht-
// schild, Zaun mit Tor und 2 Leuchten (PS2-Grafik).
// Ursprung (0,0) = Hallenmittelpunkt, x Ost, y Nord. Alle
// Masse in Metern im echten 1:1-Massstab (Spieler 1,75 m).
// Reines C++98 (ee-g++ 3.2.3), kein Heap, kein STL, keine
// Laufzeit-Trig: nur eine const-Tabelle und Host-Rueckrufe.
//
// Budget (statisch, 0 Laufzeit-Kosten): genau 46 Boxen
// (P72_BOX_COUNT = 46), 0 neue Wandkollisionen, 0 neue
// Texturen. Der Boot-Hook laeuft im Weltaufbau VOR dem
// Spieler-Block, also landen alle Boxen im statischen
// Bereich (< playerCpuStart) im gta_far_render-Grid:
// kein Tick, keine Updates, keine neuen Texturen im VRAM.
//
// Lage (gegen hesepe_real_data.h und alle Bestands-
// Header geprueft): Das Saegewerk steht suedlich
// der Halle in der freien Flaeche x [16,54],
// y [-122,-98], Mitte (35,-110). Kleinster Abstand
// jeder Box-Kante zu allen Strassenachsen aus den
// Real-Daten: ueber 18 m (gefordert >= 4,5 m), zur
// Gleisachse (Typ 5) ueber 1000 m fern (gefordert
// >= 5,5 m). Alle Gebaeude bleiben 3D-disjunkt frei
// (kleinster Abstand ueber 13 m, gefordert >= 3 m).
// Der Footprint liegt ausserhalb der Hallen-
// Ausschlusszone x [-45,45], y [-45,45]. Zu den
// Mittelpunkten aller Bestands-Pfeiler bleiben ueber
// 34 m Abstand von der Box-Kante (gefordert >= 25 m),
// und zu allen Bestands-Boxen gibt es keine
// 3D-Ueberlappung.
//
// Bestandteile (46 Boxen):
//   Gruppe A Saegehalle (9): Bodenplatte, Rueckwand
//     und 2 Seitenwaende (z 0,00..4,00), offene
//     Front nach Sueden mit Traversenbalken
//     (z 3,25..3,85), Dach in 3 Stufen bis zum
//     First bei z 6,00 und Saegetisch im Inneren.
//   Gruppe B Stammstapel (12): 3 Stapel aus je
//     3 gestuften Stammreihen (z 0,00..1,75,
//     Querschnitt nach oben verjuengt) mit heller
//     Stirnplatte am Ostende (z 0,00..1,75).
//   Gruppe C Bandsaege-Anbau (3): Koerper
//     (z 0,00..3,00) und Dachplatte (z 3,00..3,30)
//     oestlich der Halle, Schornstein auf dem Dach
//     bis z 7,50.
//   Gruppe D Bretterstapel (4): 2 Stapel aus je
//     2 Lagen (z 0,00..0,70), Oberlage eingerueckt.
//   Gruppe E Saegemehl (2): 2 gestufte Kegel-
//     Stufen (z 0,00..1,20) in hellem Saegemehlton.
//   Gruppe F Stapler (5): boxy Koerper
//     (z 0,00..1,50), Kabine (z 1,50..2,50), Mast
//     (z 0,00..3,20) an der Ostseite und 2 Gabeln.
//   Gruppe G Buerohuette (3): Koerper
//     (z 0,00..2,60), Dachplatte (z 2,60..2,90)
//     und beleuchtetes Schild (glow = 1) an der
//     Suedwand.
//   Gruppe H Zaun und Tor (4): Zaunplatten an
//     der Sued- und Ostgrenze (z 0,00..1,70) und
//     blaues Eingangstor im Suedzaun.
//   Gruppe I Leuchten (4): 2 Stahlmasten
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
// konstruktiven Verbindungsflaechen (Schichten,
// Dachstufen, Mast/Gabel, Mast/Leuchtkopf).
#ifndef GTA_PS2_GFX_SAEGEWERK_P72_H
#define GTA_PS2_GFX_SAEGEWERK_P72_H

#include <stddef.h>

#define P72_BOX_COUNT 46
#define P72_HALL_BOXES 9
#define P72_LOG_BOXES 12
#define P72_ANNEX_BOXES 3
#define P72_PLANK_BOXES 4
#define P72_SAWDUST_BOXES 2
#define P72_LOADER_BOXES 5
#define P72_OFFICE_BOXES 3
#define P72_FENCE_BOXES 4
#define P72_LAMP_BOXES 4

// Gruppen der Tabelle (nur Doku, Zaehlung und Vorschau).
#define P72_KIND_HALL 0
#define P72_KIND_LOG 1
#define P72_KIND_ANNEX 2
#define P72_KIND_PLANK 3
#define P72_KIND_SAWDUST 4
#define P72_KIND_LOADER 5
#define P72_KIND_OFFICE 6
#define P72_KIND_FENCE 7
#define P72_KIND_LAMP 8

// Teile je Gruppe (part-Feld der Tabelle).
#define P72_PART_FLOOR 0        // Halle: Bodenplatte
#define P72_PART_WALL_BACK 1    // Halle: Rueckwand Nord
#define P72_PART_WALL_WEST 2    // Halle: Seitenwand West
#define P72_PART_WALL_EAST 3    // Halle: Seitenwand Ost
#define P72_PART_ROOF_1 4       // Halle: Dachstufe 1 (Traufe)
#define P72_PART_ROOF_2 5       // Halle: Dachstufe 2
#define P72_PART_ROOF_RIDGE 6   // Halle: Dachstufe First
#define P72_PART_GANTRY 7       // Halle: Traversenbalken
#define P72_PART_SAWBENCH 8     // Halle: Saegetisch
#define P72_PART_LOG_LOW 0      // Stapel: untere Stammreihe
#define P72_PART_LOG_MID 1      // Stapel: mittlere Stammreihe
#define P72_PART_LOG_TOP 2      // Stapel: obere Stammreihe
#define P72_PART_LOG_END 3      // Stapel: helle Stirnplatte
#define P72_PART_ANNEX_BODY 0   // Anbau: Koerper
#define P72_PART_ANNEX_ROOF 1   // Anbau: Dachplatte
#define P72_PART_CHIMNEY 2      // Anbau: Schornstein
#define P72_PART_PLANK_LOW 0    // Bretter: untere Lage
#define P72_PART_PLANK_TOP 1    // Bretter: obere Lage
#define P72_PART_HEAP_LOW 0     // Saegemehl: untere Stufe
#define P72_PART_HEAP_TOP 1     // Saegemehl: obere Stufe
#define P72_PART_LOADER_BODY 0  // Stapler: Koerper
#define P72_PART_LOADER_CAB 1   // Stapler: Kabine
#define P72_PART_LOADER_MAST 2  // Stapler: Mast
#define P72_PART_FORK_A 3       // Stapler: Gabel suedlich
#define P72_PART_FORK_B 4       // Stapler: Gabel noerdlich
#define P72_PART_OFFICE_BODY 0  // Buero: Koerper
#define P72_PART_OFFICE_ROOF 1  // Buero: Dachplatte
#define P72_PART_OFFICE_SIGN 2  // Buero: Leuchtschild
#define P72_PART_FENCE_SW 0     // Zaun: Suedfeld West
#define P72_PART_FENCE_GATE 1   // Zaun: Eingangstor
#define P72_PART_FENCE_SE 2     // Zaun: Suedfeld Ost
#define P72_PART_FENCE_E 3      // Zaun: Ostfeld
#define P72_PART_LAMP_POST 0    // Leuchte: Stahlmast
#define P72_PART_LAMP_HEAD 1    // Leuchte: Leuchtkopf

// Texturen wie TEX_* in main_ps2.cpp (0 Stein, 3 Holz, 9 Metall).
#define P72_TEX_STONE 0
#define P72_TEX_WOOD 3
#define P72_TEX_METAL 9
#define P72_TEX_FLAT (-1)

struct P72Def {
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

// Die 46 Saegewerk-Boxen in Baufolge (Meter, Ursprung
// Hallenmitte). Der _test vergleicht diese Tabelle
// zeilengenau mit dem Kompilat.
static const P72Def kP72Saegewerk[P72_BOX_COUNT] = {
    {P72_KIND_HALL, P72_PART_FLOOR, 27.0f, -102.2f, 0.075f, 7.6f, 3.8f, 0.075f, 150, 146, 138, P72_TEX_STONE, 0},
    {P72_KIND_HALL, P72_PART_WALL_BACK, 27.0f, -98.2f, 2.0f, 7.6f, 0.2f, 2.0f, 120, 92, 62, P72_TEX_WOOD, 0},
    {P72_KIND_HALL, P72_PART_WALL_WEST, 19.2f, -102.0f, 2.0f, 0.2f, 4.0f, 2.0f, 112, 86, 58, P72_TEX_WOOD, 0},
    {P72_KIND_HALL, P72_PART_WALL_EAST, 34.8f, -102.0f, 2.0f, 0.2f, 4.0f, 2.0f, 112, 86, 58, P72_TEX_WOOD, 0},
    {P72_KIND_HALL, P72_PART_ROOF_1, 27.0f, -102.0f, 4.3f, 8.4f, 4.4f, 0.3f, 84, 88, 96, P72_TEX_METAL, 0},
    {P72_KIND_HALL, P72_PART_ROOF_2, 27.0f, -102.0f, 4.95f, 8.2f, 2.8f, 0.35f, 76, 80, 88, P72_TEX_METAL, 0},
    {P72_KIND_HALL, P72_PART_ROOF_RIDGE, 27.0f, -102.0f, 5.65f, 8.0f, 1.2f, 0.35f, 68, 72, 80, P72_TEX_METAL, 0},
    {P72_KIND_HALL, P72_PART_GANTRY, 27.0f, -106.0f, 3.55f, 7.6f, 0.25f, 0.3f, 96, 76, 50, P72_TEX_WOOD, 0},
    {P72_KIND_HALL, P72_PART_SAWBENCH, 27.0f, -102.0f, 0.6f, 3.0f, 0.8f, 0.45f, 70, 74, 80, P72_TEX_METAL, 0},
    {P72_KIND_LOG, P72_PART_LOG_LOW, 22.0f, -110.0f, 0.35f, 3.0f, 1.1f, 0.35f, 104, 76, 48, P72_TEX_WOOD, 0},
    {P72_KIND_LOG, P72_PART_LOG_MID, 22.0f, -110.0f, 0.975f, 3.0f, 0.85f, 0.275f, 118, 88, 56, P72_TEX_WOOD, 0},
    {P72_KIND_LOG, P72_PART_LOG_TOP, 22.0f, -110.0f, 1.5f, 3.0f, 0.6f, 0.25f, 132, 100, 64, P72_TEX_WOOD, 0},
    {P72_KIND_LOG, P72_PART_LOG_END, 25.04f, -110.0f, 0.875f, 0.04f, 1.1f, 0.875f, 222, 196, 150, P72_TEX_WOOD, 0},
    {P72_KIND_LOG, P72_PART_LOG_LOW, 28.5f, -110.0f, 0.35f, 3.0f, 1.1f, 0.35f, 104, 76, 48, P72_TEX_WOOD, 0},
    {P72_KIND_LOG, P72_PART_LOG_MID, 28.5f, -110.0f, 0.975f, 3.0f, 0.85f, 0.275f, 118, 88, 56, P72_TEX_WOOD, 0},
    {P72_KIND_LOG, P72_PART_LOG_TOP, 28.5f, -110.0f, 1.5f, 3.0f, 0.6f, 0.25f, 132, 100, 64, P72_TEX_WOOD, 0},
    {P72_KIND_LOG, P72_PART_LOG_END, 31.54f, -110.0f, 0.875f, 0.04f, 1.1f, 0.875f, 222, 196, 150, P72_TEX_WOOD, 0},
    {P72_KIND_LOG, P72_PART_LOG_LOW, 35.0f, -110.0f, 0.35f, 3.0f, 1.1f, 0.35f, 104, 76, 48, P72_TEX_WOOD, 0},
    {P72_KIND_LOG, P72_PART_LOG_MID, 35.0f, -110.0f, 0.975f, 3.0f, 0.85f, 0.275f, 118, 88, 56, P72_TEX_WOOD, 0},
    {P72_KIND_LOG, P72_PART_LOG_TOP, 35.0f, -110.0f, 1.5f, 3.0f, 0.6f, 0.25f, 132, 100, 64, P72_TEX_WOOD, 0},
    {P72_KIND_LOG, P72_PART_LOG_END, 38.04f, -110.0f, 0.875f, 0.04f, 1.1f, 0.875f, 222, 196, 150, P72_TEX_WOOD, 0},
    {P72_KIND_ANNEX, P72_PART_ANNEX_BODY, 40.0f, -101.5f, 1.5f, 3.0f, 2.5f, 1.5f, 128, 98, 66, P72_TEX_WOOD, 0},
    {P72_KIND_ANNEX, P72_PART_ANNEX_ROOF, 40.0f, -101.5f, 3.15f, 3.2f, 2.7f, 0.15f, 84, 88, 96, P72_TEX_METAL, 0},
    {P72_KIND_ANNEX, P72_PART_CHIMNEY, 42.0f, -100.0f, 5.4f, 0.4f, 0.4f, 2.1f, 158, 84, 66, P72_TEX_STONE, 0},
    {P72_KIND_PLANK, P72_PART_PLANK_LOW, 48.0f, -109.0f, 0.175f, 3.0f, 2.0f, 0.175f, 196, 164, 112, P72_TEX_WOOD, 0},
    {P72_KIND_PLANK, P72_PART_PLANK_TOP, 48.0f, -109.0f, 0.525f, 2.8f, 1.8f, 0.175f, 212, 182, 128, P72_TEX_WOOD, 0},
    {P72_KIND_PLANK, P72_PART_PLANK_LOW, 48.0f, -115.0f, 0.175f, 3.0f, 2.0f, 0.175f, 186, 152, 104, P72_TEX_WOOD, 0},
    {P72_KIND_PLANK, P72_PART_PLANK_TOP, 48.0f, -115.0f, 0.525f, 2.8f, 1.8f, 0.175f, 204, 172, 118, P72_TEX_WOOD, 0},
    {P72_KIND_SAWDUST, P72_PART_HEAP_LOW, 48.0f, -119.5f, 0.3f, 2.0f, 2.0f, 0.3f, 228, 206, 156, P72_TEX_WOOD, 0},
    {P72_KIND_SAWDUST, P72_PART_HEAP_TOP, 48.0f, -119.5f, 0.9f, 1.1f, 1.1f, 0.3f, 238, 220, 176, P72_TEX_WOOD, 0},
    {P72_KIND_LOADER, P72_PART_LOADER_BODY, 40.5f, -114.0f, 0.75f, 2.0f, 1.1f, 0.75f, 222, 158, 38, P72_TEX_METAL, 0},
    {P72_KIND_LOADER, P72_PART_LOADER_CAB, 39.6f, -114.0f, 2.0f, 1.0f, 0.9f, 0.5f, 44, 62, 78, P72_TEX_FLAT, 0},
    {P72_KIND_LOADER, P72_PART_LOADER_MAST, 42.7f, -114.0f, 1.6f, 0.2f, 1.0f, 1.6f, 96, 100, 106, P72_TEX_METAL, 0},
    {P72_KIND_LOADER, P72_PART_FORK_A, 43.9f, -113.4f, 0.12f, 1.0f, 0.18f, 0.12f, 62, 64, 68, P72_TEX_METAL, 0},
    {P72_KIND_LOADER, P72_PART_FORK_B, 43.9f, -114.6f, 0.12f, 1.0f, 0.18f, 0.12f, 62, 64, 68, P72_TEX_METAL, 0},
    {P72_KIND_OFFICE, P72_PART_OFFICE_BODY, 18.5f, -119.5f, 1.3f, 2.5f, 2.0f, 1.3f, 232, 228, 214, P72_TEX_WOOD, 0},
    {P72_KIND_OFFICE, P72_PART_OFFICE_ROOF, 18.5f, -119.5f, 2.75f, 2.7f, 2.2f, 0.15f, 72, 76, 84, P72_TEX_METAL, 0},
    {P72_KIND_OFFICE, P72_PART_OFFICE_SIGN, 18.5f, -121.56f, 2.0f, 1.8f, 0.06f, 0.35f, 255, 238, 200, P72_TEX_FLAT, 1},
    {P72_KIND_FENCE, P72_PART_FENCE_SW, 21.5f, -122.0f, 0.85f, 5.5f, 0.05f, 0.85f, 96, 104, 110, P72_TEX_METAL, 0},
    {P72_KIND_FENCE, P72_PART_FENCE_GATE, 29.0f, -122.0f, 0.85f, 2.0f, 0.05f, 0.85f, 52, 96, 150, P72_TEX_METAL, 0},
    {P72_KIND_FENCE, P72_PART_FENCE_SE, 42.5f, -122.0f, 0.85f, 11.5f, 0.05f, 0.85f, 96, 104, 110, P72_TEX_METAL, 0},
    {P72_KIND_FENCE, P72_PART_FENCE_E, 54.0f, -115.975f, 0.85f, 0.05f, 5.975f, 0.85f, 96, 104, 110, P72_TEX_METAL, 0},
    {P72_KIND_LAMP, P72_PART_LAMP_POST, 25.0f, -120.5f, 1.6f, 0.07f, 0.07f, 1.6f, 96, 100, 106, P72_TEX_METAL, 0},
    {P72_KIND_LAMP, P72_PART_LAMP_HEAD, 25.0f, -120.5f, 3.31f, 0.22f, 0.22f, 0.11f, 255, 238, 200, P72_TEX_FLAT, 1},
    {P72_KIND_LAMP, P72_PART_LAMP_POST, 53.0f, -99.0f, 1.6f, 0.07f, 0.07f, 1.6f, 96, 100, 106, P72_TEX_METAL, 0},
    {P72_KIND_LAMP, P72_PART_LAMP_HEAD, 53.0f, -99.0f, 3.31f, 0.22f, 0.22f, 0.11f, 255, 238, 200, P72_TEX_FLAT, 1},
};

// Host-Rueckruf (siehe Kopf). ctx wird unveraendert durchgereicht.
typedef int (*P72AddBoxFn)(void *ctx, float cx, float cy, float cz,
                           float hx, float hy, float hz,
                           int texId, int r, int g, int b, int glow);

struct P72Host {
    P72AddBoxFn addBox;
    void *ctx;
};

// Laufzustand: gebaute Box-Indizes je Tabelleneintrag (-1 =
// keine Box abgelehnt) plus ehrliche Zaehler fuer Test und
// Diagnose.
struct P72State {
    int built;
    int boxIdx[P72_BOX_COUNT];
    int builtBoxes;
};

static inline int p72BoxCount(void) {
    return P72_BOX_COUNT;
}

// Standort und Masse einer Tabellenbox lesen (1 = ok, 0 = falsch).
static inline int p72BoxDef(int idx, const P72Def **out) {
    if (idx < 0 || idx >= P72_BOX_COUNT) return 0;
    if (out == NULL) return 0;
    *out = &kP72Saegewerk[idx];
    return 1;
}

// Zustand nullen (Box-Indizes zuruecksetzen).
static inline void p72Reset(P72State *st) {
    int i;
    if (st == NULL) return;
    st->built = 0;
    for (i = 0; i < P72_BOX_COUNT; i++) st->boxIdx[i] = -1;
    st->builtBoxes = 0;
}

// Alle 46 Saegewerk-Boxen einmalig an den Host melden:
// genau ein addBox je Tabelleneintrag, keine
// Wandkollisionen, kein Tick. Rueckgabe ist die Zahl
// erfolgreich gebuchter Boxen (0 ohne Zustand oder Host).
// Der Host muss VOR dem Spieler-Block aufgerufen werden,
// damit die Boxen statisch im Grid landen.
static inline int p72Build(P72State *st, P72Host *host) {
    int i;
    int built = 0;
    if (st == NULL) return 0;
    p72Reset(st);
    if (host == NULL || host->addBox == NULL) return 0;
    for (i = 0; i < P72_BOX_COUNT; i++) {
        const P72Def *d = &kP72Saegewerk[i];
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

#endif // GTA_PS2_GFX_SAEGEWERK_P72_H
