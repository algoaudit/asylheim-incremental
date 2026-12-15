// LAB-Campus Pfoertnerhaus, Eingangspylon, Fahrrad-Unterstand
// und Pflasterplatten (PS2 AAA Grafik-Pfeiler 29): 42 statische
// Boxen in echten 1:1-Proportionen zum 1,75-m-Spieler und zur
// 6,2 m LAB-Halle (Ursprung (0,0) = Hallenmittelpunkt, x Ost,
// y Nord; Haupttuer x = 0 an der Suedwand y = -8,15, Hofzaun
// y = -14,5 mit Torluecke x [-2..2], Bulli-Start (-6,5,-15,5)
// Blick +X, LAB-Zufahrt entlang x = 0 ab y = -14 nach Sueden).
// Reines C++98 (ee-g++ 3.2.3), kein Heap, kein STL: nur eine
// const-Tabelle und Host-Rueckrufe wie bei den Hof-Props.
//
// Budget (50-FPS-Garantie): genau 42 statische Boxen
// (P29_BOX_COUNT = 42), null Wandkollisionen. Der Boot-Hook
// laeuft im Weltaufbau VOR dem Spieler-Block, also landen alle
// Boxen im statischen Bereich (< playerCpuStart) und damit im
// gta_far_render-Grid: gedistanziert und gecullt, null
// Laufzeit-CPU-Kosten pro Bild (kein Tick, keine Updates,
// keine Laufzeit-Trig).
//
// Bestandteile (42 Boxen):
//   Gruppe A (16): Pfoertnerhaus oestlich der Tor-Einfahrt,
//     Mitte (8,-18,5), Grundriss 4,4 x 3,2 m, OK Dach 3,65 m
//     (Flachdach z = 3,45..3,65, ueberstehend): Klinker-
//     sockel (0..0,5), 4 Waende Putz (0,5..3,45), Dachfaszie
//     suedlich, 6 warme Fenster (glow = 1, rundum), Tuer an
//     der Westwand 2,45 m hoch (z = 0,5..2,45, auf dem
//     Sockelabsatz) mit Vordach und Eingangsleuchte (glow).
//     Westkante x = 5,2 (Vordach): oestlich des Torwegs,
//     frei von Tor-Achse x [-2..2], Hofzaun (y = -14,5),
//     Heckenreihe (y = -13,95) und Bulli-Zone.
//   Gruppe B (8): Eingangs-Pylon "LAB BRAMSCHE-HESEPE",
//     Mitte (5,6,-15,8) oestlich der Zufahrt: Sockel, schlan-
//     ker Anthrazit-Mast (0,24..4,50 m), beidseitige blau-
//     weisse Leucht-Tafeln (glow = 1, z = 2,4..4,1), gelbe
//     Hinweisstreifen und Rahmen/Spitze. Tafel-Westkante
//     4,5 m von der Fahrbahnmitte x = 0, Bulli-Zone frei,
//     noerdlich des Pfoertnerhauses mit 0,3 m Abstand.
//   Gruppe C (12): ueberdachter Fahrrad-Unterstand am
//     Nordwestrand des Vorhofs, Mitte (-17,5,13,0): Boden-
//     platte, Dach OK 2,70 m (z = 2,58..2,70), 4 Pfosten,
//     4 Fahrrad-Buegel und 2 Rueckwand-Lamellen. Frei von
//     Tuerkorridor, Bulli, Wallbox, Gartenbeeten (-19,4),
//     Geraeteschuppen (-17,5,9,5) und Kaminholz (-10,13,5).
//   Gruppe D (6): helle Naturstein-Trittplatten flach bei
//     cz = 0,03 (z = 0..0,06) als visuelle Fuehrung vom
//     LAB-Ausgang ueber die Torluecke zur Pfoertnerhaus-
//     tuer: (0,-12,3), (0,6,-14), (1,8,-15,8), (3,4,-17),
//     (4,7,-18,2), (5,-19,2). Frei von Parkstrichen,
//     Heckenfuss und Pylon-/Haus-Sockeln.
//
// Freiraum-Garantien (der _test prueft sie exakt nach):
// keine erhoehte Box der Gruppen A/B/C betritt den
// Tuerkorridor x [-2..2], keine Boxenmitte liegt in der
// Bulli-Fahrzeugflaeche, keine erhoehte Box steht in der
// Bulli-Flaeche plus 1,0 m Rand, jede Box der Gruppen A/B/C
// haelt mindestens 4,2 m Abstand zur Fahrbahnmitte aller
// 154 Strassensegmente (Pylon-Tafelwestkante 4,5 m), keine
// Box beruehrt Hofzaun-Linie y = -14,5 ausserhalb der
// Torluecke. Alle 42 Boxen sind untereinander und zu den
// Hero-Details (Pfeiler 18) sowie den Heim-Ausbauten
// (Pfeiler 15) dreidimensional disjunkt (beruehrende
// Bauteilfugen sind erlaubt, Ueberlappungen nicht).
//
// Host-Vertrag wie bei gta_ps2_gfx_hero_polish.h:
// addBox meldet eine achsparallele Box (Mitte cx,cy,cz,
// Halbmase hx,hy,hz, reine Farbe r,g,b, Textur -1,
// glow 1 = Leuchtflaeche) und gibt den stabilen Box-Index
// zurueck oder -1. Empfohlener Adapter: appendCpuBox plus
// texTop/texSide auf -1 und glow setzen.
#ifndef GTA_PS2_GFX_CAMPUS_GATE_P29_H
#define GTA_PS2_GFX_CAMPUS_GATE_P29_H

#include <stddef.h>

#define P29_BOX_COUNT 42
#define P29_GATEHOUSE_BOXES 16
#define P29_PYLON_BOXES 8
#define P29_BIKE_BOXES 12
#define P29_SLAB_BOXES 6

// Arten der Tabelle (nur Doku, Zaehlung und Vorschau).
#define P29_KIND_GATEHOUSE 0
#define P29_KIND_PYLON 1
#define P29_KIND_BIKE 2
#define P29_KIND_SLAB 3

// Teile je Art (part-Feld der Tabelle).
#define P29_PART_GH_SOCKEL 0       // Pfoertnerhaus: Klinker-Sockel
#define P29_PART_GH_WALL_S 1       // Pfoertnerhaus: Wand suedlich
#define P29_PART_GH_WALL_N 2       // Pfoertnerhaus: Wand noerdlich
#define P29_PART_GH_WALL_W 3       // Pfoertnerhaus: Wand westlich
#define P29_PART_GH_WALL_O 4       // Pfoertnerhaus: Wand oestlich
#define P29_PART_GH_ROOF 5         // Pfoertnerhaus: Flachdach (3,45..3,65)
#define P29_PART_GH_FASCIA 6       // Pfoertnerhaus: Dachfaszie suedlich
#define P29_PART_GH_WIN_S_L 7      // Pfoertnerhaus: Fenster suedlich links (glow)
#define P29_PART_GH_WIN_S_R 8      // Pfoertnerhaus: Fenster suedlich rechts (glow)
#define P29_PART_GH_WIN_N_L 9      // Pfoertnerhaus: Fenster noerdlich links (glow)
#define P29_PART_GH_WIN_N_R 10     // Pfoertnerhaus: Fenster noerdlich rechts (glow)
#define P29_PART_GH_WIN_W 11       // Pfoertnerhaus: Fenster westlich (glow)
#define P29_PART_GH_WIN_O 12       // Pfoertnerhaus: Fenster oestlich (glow)
#define P29_PART_GH_DOOR 13        // Pfoertnerhaus: Tuer 2,45 m (Westwand)
#define P29_PART_GH_DOOR_ROOF 14   // Pfoertnerhaus: Tuervordach
#define P29_PART_GH_LAMP 15        // Pfoertnerhaus: Eingangsleuchte (glow)
#define P29_PART_PY_BASE 0         // Pylon: Sockel
#define P29_PART_PY_MAST 1         // Pylon: Anthrazit-Mast (0,24..4,50)
#define P29_PART_PY_SIGN_S 2       // Pylon: Leuchttafel suedlich (glow)
#define P29_PART_PY_SIGN_N 3       // Pylon: Leuchttafel noerdlich (glow)
#define P29_PART_PY_STRIPE_S 4     // Pylon: gelber Hinweisstreifen suedlich
#define P29_PART_PY_STRIPE_N 5     // Pylon: gelber Hinweisstreifen noerdlich
#define P29_PART_PY_FRAME_S 6      // Pylon: Tafelrahmen suedlich
#define P29_PART_PY_TIP 7          // Pylon: Leuchtspitze suedlich (glow)
#define P29_PART_BIKE_SLAB 0       // Fahrradstand: Bodenplatte
#define P29_PART_BIKE_ROOF 1       // Fahrradstand: Dach (OK 2,70)
#define P29_PART_BIKE_POST 2       // Fahrradstand: Pfosten (4x)
#define P29_PART_BIKE_HOOP 3       // Fahrradstand: Fahrrad-Buegel (4x)
#define P29_PART_BIKE_LAM_LOW 4    // Fahrradstand: Rueckwand-Lamelle unten
#define P29_PART_BIKE_LAM_HIGH 5   // Fahrradstand: Rueckwand-Lamelle oben
#define P29_PART_SLAB_STEP 0       // Trittplatte: einzige Bauart (6x)

struct P29Def {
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
    int glow;
};

// Die 42 Campus-Gate-Boxen in Baufolge (Meter, Ursprung
// Hallenmitte). Jede Gruppe haelt ihre Bauart-Reihenfolge
// ein; der _test vergleicht diese Tabelle zeilengenau mit
// dem Kompilat.
static const P29Def kP29Props[P29_BOX_COUNT] = {
    // Gruppe A: Pfoertnerhaus (8,-18,5), 16 Teile, OK 3,65
    {P29_KIND_GATEHOUSE, P29_PART_GH_SOCKEL, 8.0f, -18.5f, 0.25f, 2.30f, 1.70f, 0.25f, 150, 95, 70, 0},
    {P29_KIND_GATEHOUSE, P29_PART_GH_WALL_S, 8.0f, -19.98f, 1.975f, 2.20f, 0.12f, 1.475f, 228, 220, 200, 0},
    {P29_KIND_GATEHOUSE, P29_PART_GH_WALL_N, 8.0f, -17.02f, 1.975f, 2.20f, 0.12f, 1.475f, 228, 220, 200, 0},
    {P29_KIND_GATEHOUSE, P29_PART_GH_WALL_W, 5.92f, -18.5f, 1.975f, 0.12f, 1.36f, 1.475f, 228, 220, 200, 0},
    {P29_KIND_GATEHOUSE, P29_PART_GH_WALL_O, 10.08f, -18.5f, 1.975f, 0.12f, 1.36f, 1.475f, 228, 220, 200, 0},
    {P29_KIND_GATEHOUSE, P29_PART_GH_ROOF, 8.0f, -18.5f, 3.55f, 2.45f, 1.85f, 0.10f, 55, 58, 64, 0},
    {P29_KIND_GATEHOUSE, P29_PART_GH_FASCIA, 8.0f, -20.30f, 3.38f, 2.45f, 0.05f, 0.07f, 38, 40, 46, 0},
    {P29_KIND_GATEHOUSE, P29_PART_GH_WIN_S_L, 6.9f, -20.13f, 2.0f, 0.65f, 0.03f, 0.55f, 255, 196, 110, 1},
    {P29_KIND_GATEHOUSE, P29_PART_GH_WIN_S_R, 9.1f, -20.13f, 2.0f, 0.65f, 0.03f, 0.55f, 255, 196, 110, 1},
    {P29_KIND_GATEHOUSE, P29_PART_GH_WIN_N_L, 6.9f, -16.87f, 2.0f, 0.65f, 0.03f, 0.55f, 255, 196, 110, 1},
    {P29_KIND_GATEHOUSE, P29_PART_GH_WIN_N_R, 9.1f, -16.87f, 2.0f, 0.65f, 0.03f, 0.55f, 255, 196, 110, 1},
    {P29_KIND_GATEHOUSE, P29_PART_GH_WIN_W, 5.77f, -17.6f, 2.0f, 0.03f, 0.45f, 0.55f, 255, 196, 110, 1},
    {P29_KIND_GATEHOUSE, P29_PART_GH_WIN_O, 10.23f, -18.5f, 2.0f, 0.03f, 0.55f, 0.55f, 255, 196, 110, 1},
    {P29_KIND_GATEHOUSE, P29_PART_GH_DOOR, 5.75f, -19.0f, 1.475f, 0.05f, 0.55f, 0.975f, 70, 60, 50, 0},
    {P29_KIND_GATEHOUSE, P29_PART_GH_DOOR_ROOF, 5.50f, -19.0f, 2.60f, 0.30f, 0.75f, 0.06f, 55, 58, 64, 0},
    {P29_KIND_GATEHOUSE, P29_PART_GH_LAMP, 5.76f, -19.0f, 2.75f, 0.04f, 0.20f, 0.08f, 255, 214, 140, 1},
    // Gruppe B: Eingangspylon (5,6,-15,8), 8 Teile, OK 4,50
    {P29_KIND_PYLON, P29_PART_PY_BASE, 5.6f, -15.8f, 0.12f, 0.55f, 0.55f, 0.12f, 80, 84, 90, 0},
    {P29_KIND_PYLON, P29_PART_PY_MAST, 5.6f, -15.8f, 2.37f, 0.28f, 0.28f, 2.13f, 38, 40, 46, 0},
    {P29_KIND_PYLON, P29_PART_PY_SIGN_S, 5.6f, -16.11f, 3.25f, 1.10f, 0.03f, 0.85f, 235, 242, 255, 1},
    {P29_KIND_PYLON, P29_PART_PY_SIGN_N, 5.6f, -15.49f, 3.25f, 1.10f, 0.03f, 0.85f, 205, 218, 240, 1},
    {P29_KIND_PYLON, P29_PART_PY_STRIPE_S, 5.6f, -16.11f, 2.18f, 1.10f, 0.03f, 0.07f, 240, 200, 60, 0},
    {P29_KIND_PYLON, P29_PART_PY_STRIPE_N, 5.6f, -15.49f, 2.18f, 1.10f, 0.03f, 0.07f, 240, 200, 60, 0},
    {P29_KIND_PYLON, P29_PART_PY_FRAME_S, 5.6f, -16.11f, 2.32f, 1.10f, 0.03f, 0.05f, 38, 40, 46, 0},
    {P29_KIND_PYLON, P29_PART_PY_TIP, 5.6f, -16.11f, 4.30f, 0.30f, 0.03f, 0.20f, 255, 240, 200, 1},
    // Gruppe C: Fahrrad-Unterstand (-17,5,13), 12 Teile, OK 2,70
    {P29_KIND_BIKE, P29_PART_BIKE_SLAB, -17.5f, 13.0f, 0.03f, 2.60f, 1.35f, 0.03f, 150, 148, 140, 0},
    {P29_KIND_BIKE, P29_PART_BIKE_ROOF, -17.5f, 13.0f, 2.64f, 2.60f, 1.30f, 0.06f, 70, 76, 84, 0},
    {P29_KIND_BIKE, P29_PART_BIKE_POST, -19.8f, 11.95f, 1.32f, 0.07f, 0.07f, 1.26f, 60, 64, 70, 0},
    {P29_KIND_BIKE, P29_PART_BIKE_POST, -15.2f, 11.95f, 1.32f, 0.07f, 0.07f, 1.26f, 60, 64, 70, 0},
    {P29_KIND_BIKE, P29_PART_BIKE_POST, -19.8f, 14.05f, 1.32f, 0.07f, 0.07f, 1.26f, 60, 64, 70, 0},
    {P29_KIND_BIKE, P29_PART_BIKE_POST, -15.2f, 14.05f, 1.32f, 0.07f, 0.07f, 1.26f, 60, 64, 70, 0},
    {P29_KIND_BIKE, P29_PART_BIKE_HOOP, -19.3f, 13.0f, 0.58f, 0.03f, 0.40f, 0.52f, 120, 124, 130, 0},
    {P29_KIND_BIKE, P29_PART_BIKE_HOOP, -18.3f, 13.0f, 0.58f, 0.03f, 0.40f, 0.52f, 120, 124, 130, 0},
    {P29_KIND_BIKE, P29_PART_BIKE_HOOP, -17.3f, 13.0f, 0.58f, 0.03f, 0.40f, 0.52f, 120, 124, 130, 0},
    {P29_KIND_BIKE, P29_PART_BIKE_HOOP, -16.3f, 13.0f, 0.58f, 0.03f, 0.40f, 0.52f, 120, 124, 130, 0},
    {P29_KIND_BIKE, P29_PART_BIKE_LAM_LOW, -17.5f, 14.25f, 0.90f, 2.30f, 0.03f, 0.25f, 90, 96, 104, 0},
    {P29_KIND_BIKE, P29_PART_BIKE_LAM_HIGH, -17.5f, 14.25f, 1.80f, 2.30f, 0.03f, 0.25f, 90, 96, 104, 0},
    // Gruppe D: Trittplatten (6), flach cz = 0,03
    {P29_KIND_SLAB, P29_PART_SLAB_STEP, 0.0f, -12.3f, 0.03f, 0.75f, 0.50f, 0.03f, 205, 200, 190, 0},
    {P29_KIND_SLAB, P29_PART_SLAB_STEP, 0.6f, -14.0f, 0.03f, 0.75f, 0.50f, 0.03f, 205, 200, 190, 0},
    {P29_KIND_SLAB, P29_PART_SLAB_STEP, 1.8f, -15.8f, 0.03f, 0.75f, 0.50f, 0.03f, 205, 200, 190, 0},
    {P29_KIND_SLAB, P29_PART_SLAB_STEP, 3.4f, -17.0f, 0.03f, 0.75f, 0.50f, 0.03f, 205, 200, 190, 0},
    {P29_KIND_SLAB, P29_PART_SLAB_STEP, 4.7f, -18.2f, 0.03f, 0.65f, 0.50f, 0.03f, 205, 200, 190, 0},
    {P29_KIND_SLAB, P29_PART_SLAB_STEP, 5.0f, -19.2f, 0.03f, 0.65f, 0.50f, 0.03f, 205, 200, 190, 0},
};

// Host-Rueckruf (siehe Kopf). ctx wird unveraendert durchgereicht.
typedef int (*P29AddBoxFn)(void *ctx, float cx, float cy, float cz,
                           float hx, float hy, float hz,
                           int r, int g, int b, int glow);

struct P29Host {
    P29AddBoxFn addBox;
    void *ctx;
};

// Laufzustand: gebaute Box-Indizes je Tabelleneintrag (-1 =
// keine Box abgelehnt) plus ehrliche Zaehler fuer Test und
// Diagnose.
struct P29State {
    int built;
    int boxIdx[P29_BOX_COUNT];
    int builtBoxes;
};

static inline int p29BoxCount(void) {
    return P29_BOX_COUNT;
}

// Standort und Masse einer Tabellenbox lesen (1 = ok, 0 = falsch).
static inline int p29BoxDef(int idx, const P29Def **out) {
    if (idx < 0 || idx >= P29_BOX_COUNT) return 0;
    if (out == NULL) return 0;
    *out = &kP29Props[idx];
    return 1;
}

// Zustand nullen (Box-Indizes zuruecksetzen).
static inline void p29Reset(P29State *st) {
    int i;
    if (st == NULL) return;
    st->built = 0;
    for (i = 0; i < P29_BOX_COUNT; i++) st->boxIdx[i] = -1;
    st->builtBoxes = 0;
}

// Alle 42 Campus-Gate-Boxen einmalig an den Host melden:
// genau ein addBox je Tabelleneintrag, keine Wand-
// kollisionen, kein Tick. Rueckgabe ist die Zahl
// erfolgreich gebuchter Boxen (0 ohne Zustand oder Host).
// Der Host muss VOR dem Spieler-Block aufgerufen werden,
// damit die Boxen statisch im Grid landen.
static inline int p29Build(P29State *st, P29Host *host) {
    int i;
    int built = 0;
    if (st == NULL) return 0;
    p29Reset(st);
    if (host == NULL || host->addBox == NULL) return 0;
    for (i = 0; i < P29_BOX_COUNT; i++) {
        const P29Def *d = &kP29Props[i];
        int idx = host->addBox(host->ctx, d->x, d->y, d->cz,
                               d->hx, d->hy, d->hz,
                               d->r, d->g, d->b, d->glow);
        st->boxIdx[i] = idx;
        if (idx >= 0) built++;
    }
    st->builtBoxes = built;
    st->built = 1;
    return built;
}

#endif // GTA_PS2_GFX_CAMPUS_GATE_P29_H
