// Dorf-Baeckerei-Pergola, ueberdachte Grabenbruecke,
// HOFLADEN-Strassenstand und Kirchen-Vorplatz St. Martin
// (PS2 AAA Grafik-Pfeiler 33): 46 statische Boxen in echten
// 1:1-Proportionen zum 1,75-m-Spieler (Ursprung (0,0) =
// Hallenmittelpunkt, x Ost, y Nord; Haupttuer x = 0 an der
// Suedwand y = -8,15, Bulli (-6,5,-15,5), Hauptstrasse
// handgebaut bei y = -32, Dorfplatz "platz" (-5,-21,5),
// Kirche (40,-49,5, 9 x 11 m, tuerNord = 1, Nordwand
// y = -44, Kirchturm-Kreuzspitze 25,7 m).
// Reines C++98 (ee-g++ 3.2.3), kein Heap, kein STL: nur eine
// const-Tabelle und Host-Rueckrufe wie bei den Hof-Props.
//
// Budget (50-FPS-Garantie): genau 46 statische Boxen
// (P33_BOX_COUNT = 46), null Wandkollisionen. Der Boot-Hook
// laeuft im Weltaufbau VOR dem Spieler-Block, also landen
// alle Boxen im statischen Bereich (< playerCpuStart) und
// damit im gta_far_render-Grid: gedistanziert und gecullt,
// null Laufzeit-CPU-Kosten pro Bild (kein Tick, keine
// Updates, keine Laufzeit-Trig, keine neuen Texturen).
//
// Bestandteile (46 Boxen):
//   Gruppe A (11): Dorf-Baeckerei / Hofladen-Pergola auf
//     freiem Dorfplatz-Abschnitt westlich des Dorfplatzes,
//     Mitte (-18,-17,5), neben der Hauptstrasse: 4 Holz-
//     pfosten (0..3,05), Dachplatte (3,05..3,20, OK 3,20 m),
//     Tresen mit Brot- und Kuchen-Auslage (OK 1,22 m),
//     warmes Leuchtschild (glow = 1, Mitte z = 2,85) an der
//     Frontkante, Rueckpaneel und Holz-Kiste. Frei von
//     Haeusern der Reihen y = -24,5 / -11,8, Hofzaun
//     (y = -14,5), Tuerkorridor und Bulli-Zone.
//   Gruppe B (14): ueberdachte Holz-Fussgaengerbruecke ueber
//     Entwaesserungsgraben im noerdlichen Gruenstreifen
//     Richtung Osten, Mitte (320,195) im freien Feld
//     zwischen Im-Rehhagen-Bebauung und Feldscheune Nord:
//     2 Beton-Widerlager (OK 0,42), Bohlen-Steg
//     (0,42..0,58), 4 Eckpfosten bis 2,75, 2 Gelaender-
//     Holme (OK 1,05 m), gestuftes Satteldach: Traufen
//     (UK 2,75 = Kopffreiheit), Stufen und Firstbalken
//     (OK 3,45 m). Ueber 100 m frei von Strassenmitten,
//     Gebaeuden und allen Pfeiler-Zonen.
//   Gruppe C (9): Obst- und Eier-Strassenstand "HOFLADEN"
//     auf freier Wiesenflaeche Richtung B218 und Suedfeld-
//     Hof, Mitte (420,-330): Rueckwand und 2 Seitenwaende,
//     zweistufiges rotes Ziegeldach (OK 2,55 m), rote
//     Apfelkiste und beige Eier-/Kartoffel-Kiste an der
//     offenen Front (Sued), weisse Preistafel an der
//     Rueckwand und warmes Daemmerungslicht (glow = 1)
//     unter der Fronttraufe.
//   Gruppe D (12): Kirchen-Vorplatz St. Martin vor der
//     Nordtuer (x = 40, Wand y = -44): 2 breite Naturstein-
//     stufen zwischen den Portal-Saeulen (39,25..40,75),
//     4 Steinpoller (OK 0,85) mit 2 Seitenketten (OK 0,78)
//     beidseits des Kirchenwegs, 2 historische Kandelaber
//     (Schaft 0..3,42, warmer Laternenkopf glow = 1,
//     OK 3,85 m). Tuerachse und Kirchenweg-Platte
//     (x [39..41]) bleiben frei, Turm (x ab 44,35) und
//     Portal-Vordach (UK 2,85) unberuehrt.
//
// Freiraum-Garantien (der _test prueft sie exakt nach):
// jede Boxenmitte und jede Ecke haelt mindestens 4,5 m
// Abstand zu allen 154 Strassen-Mittellinien aus
// hesepe_real_data.h (gemessen kleinster Wert 7,26 m an
// den Kirchen-Stufen); alle 46 Boxen sind untereinander
// und zu allen 219 echten Gebaeuden, allen Dorfgebaeuden
// (inkl. LAB-Halle), Bulli-Start, Tuerkorridor, Hofzaun,
// Portal- und Turmboxen der Kirche, den Hero-Details
// (Pfeiler 18), Heim-Ausbauten (Pfeiler 15), LAB-Dach-
// boxen, Strassenleben (Pfeiler 19) und den Pfeiler-
// 20-bis-29-Zonen dreidimensional disjunkt (beruehrende
// Bauteilfugen sind erlaubt, Ueberlappungen nicht).
//
// Host-Vertrag wie bei gta_ps2_gfx_campus_gate_p29.h:
// addBox meldet eine achsparallele Box (Mitte cx,cy,cz,
// Halbmase hx,hy,hz, reine Farbe r,g,b, glow 1 = Leucht-
// flaeche) und gibt den stabilen Box-Index zurueck oder
// -1. Empfohlener Adapter: appendCpuBox plus texTop/
// texSide auf -1 und glow setzen. Alle 46 Boxen sind
// achsparallele Literale (0 Laufzeit-Trig).
#ifndef GTA_PS2_GFX_VILLAGE_CRAFTS_P33_H
#define GTA_PS2_GFX_VILLAGE_CRAFTS_P33_H

#include <stddef.h>

#define P33_BOX_COUNT 46
#define P33_BAKERY_BOXES 11
#define P33_BRIDGE_BOXES 14
#define P33_STALL_BOXES 9
#define P33_CHURCH_BOXES 12

// Arten der Tabelle (nur Doku, Zaehlung und Vorschau).
#define P33_KIND_BAKERY 0
#define P33_KIND_BRIDGE 1
#define P33_KIND_STALL 2
#define P33_KIND_CHURCH 3

// Teile je Art (part-Feld der Tabelle).
#define P33_PART_BK_POST 0     // Baeckerei: Pergola-Pfosten (4x)
#define P33_PART_BK_ROOF 1     // Baeckerei: Dachplatte (3,05..3,20)
#define P33_PART_BK_COUNTER 2  // Baeckerei: Tresen
#define P33_PART_BK_BREAD 3    // Baeckerei: Brot-Auslage
#define P33_PART_BK_CAKE 4     // Baeckerei: Kuchen-Auslage
#define P33_PART_BK_SIGN 5     // Baeckerei: Leuchtschild (glow, z=2,85)
#define P33_PART_BK_BACK 6     // Baeckerei: Rueckpaneel
#define P33_PART_BK_CRATE 7    // Baeckerei: Holz-Kiste
#define P33_PART_BR_ABUT 0     // Bruecke: Beton-Widerlager (2x)
#define P33_PART_BR_DECK 1     // Bruecke: Bohlen-Steg (0,42..0,58)
#define P33_PART_BR_POST 2     // Bruecke: Eckpfosten (4x, bis 2,75)
#define P33_PART_BR_RAIL 3     // Bruecke: Gelaender-Holm (2x, OK 1,05)
#define P33_PART_BR_EAVE 4     // Bruecke: Traufplatte (2x, UK 2,75)
#define P33_PART_BR_ESTEP 5    // Bruecke: Dachstufe (2x)
#define P33_PART_BR_RIDGE 6    // Bruecke: Firstbalken (OK 3,45)
#define P33_PART_ST_BACK 0     // Stand: Rueckwand (bis 2,28)
#define P33_PART_ST_SIDE 1     // Stand: Seitenwand (2x, bis 2,02)
#define P33_PART_ST_EAVES 2    // Stand: Front-Traufe (2,02..2,28)
#define P33_PART_ST_EAVEN 3    // Stand: Rueck-Traufe (2,28..2,55)
#define P33_PART_ST_APPLE 4    // Stand: Apfelkiste (rot)
#define P33_PART_ST_BEIGE 5    // Stand: Eier-/Kartoffel-Kiste (beige)
#define P33_PART_ST_BOARD 6    // Stand: Preistafel (Rueckwand)
#define P33_PART_ST_LAMP 7     // Stand: Daemmerungslicht (glow)
#define P33_PART_CH_STEP_UP 0  // Kirche: Oberstufe (0..0,36)
#define P33_PART_CH_STEP_LO 1  // Kirche: Unterstufe (0..0,18)
#define P33_PART_CH_POLLER 2   // Kirche: Steinpoller (4x, OK 0,85)
#define P33_PART_CH_CHAIN 3    // Kirche: Seitenkette (2x, OK 0,78)
#define P33_PART_CH_SHAFT 4    // Kirche: Kandelaber-Schaft (2x)
#define P33_PART_CH_HEAD 5     // Kirche: Laternenkopf (2x, glow, OK 3,85)

struct P33Def {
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

// Die 46 Dorf-Handwerk-Boxen in Baufolge (Meter, Ursprung
// Hallenmitte). Jede Gruppe haelt ihre Bauart-Reihenfolge
// ein; der _test vergleicht diese Tabelle zeilengenau mit
// dem Kompilat.
static const P33Def kP33Props[P33_BOX_COUNT] = {
    // Gruppe A: Dorf-Baeckerei-Pergola (-18,-17,5), 11 Teile, Dach-OK 3,20
    {P33_KIND_BAKERY, P33_PART_BK_POST, -19.9f, -18.75f, 1.525f, 0.16f, 0.16f, 1.525f, 106, 78, 46, 0},
    {P33_KIND_BAKERY, P33_PART_BK_POST, -16.1f, -18.75f, 1.525f, 0.16f, 0.16f, 1.525f, 106, 78, 46, 0},
    {P33_KIND_BAKERY, P33_PART_BK_POST, -19.9f, -16.25f, 1.525f, 0.16f, 0.16f, 1.525f, 106, 78, 46, 0},
    {P33_KIND_BAKERY, P33_PART_BK_POST, -16.1f, -16.25f, 1.525f, 0.16f, 0.16f, 1.525f, 106, 78, 46, 0},
    {P33_KIND_BAKERY, P33_PART_BK_ROOF, -18.0f, -17.5f, 3.125f, 2.30f, 1.60f, 0.075f, 138, 96, 54, 0},
    {P33_KIND_BAKERY, P33_PART_BK_COUNTER, -18.0f, -18.4f, 0.525f, 1.70f, 0.35f, 0.525f, 118, 86, 52, 0},
    {P33_KIND_BAKERY, P33_PART_BK_BREAD, -18.85f, -18.4f, 1.135f, 0.80f, 0.28f, 0.085f, 198, 152, 84, 0},
    {P33_KIND_BAKERY, P33_PART_BK_CAKE, -17.15f, -18.4f, 1.135f, 0.80f, 0.28f, 0.085f, 232, 186, 148, 0},
    {P33_KIND_BAKERY, P33_PART_BK_SIGN, -18.0f, -19.02f, 2.85f, 1.60f, 0.05f, 0.18f, 255, 214, 140, 1},
    {P33_KIND_BAKERY, P33_PART_BK_BACK, -18.0f, -16.25f, 1.30f, 1.70f, 0.06f, 0.70f, 110, 80, 50, 0},
    {P33_KIND_BAKERY, P33_PART_BK_CRATE, -16.45f, -16.95f, 0.225f, 0.25f, 0.25f, 0.225f, 140, 104, 62, 0},
    // Gruppe B: Ueberdachte Grabenbruecke (320,195), 14 Teile, First 3,45
    {P33_KIND_BRIDGE, P33_PART_BR_ABUT, 316.9f, 195.0f, 0.21f, 0.45f, 1.25f, 0.21f, 150, 150, 146, 0},
    {P33_KIND_BRIDGE, P33_PART_BR_ABUT, 323.1f, 195.0f, 0.21f, 0.45f, 1.25f, 0.21f, 150, 150, 146, 0},
    {P33_KIND_BRIDGE, P33_PART_BR_DECK, 320.0f, 195.0f, 0.50f, 3.70f, 1.10f, 0.08f, 122, 90, 56, 0},
    {P33_KIND_BRIDGE, P33_PART_BR_POST, 316.7f, 194.0f, 1.665f, 0.07f, 0.07f, 1.085f, 96, 68, 40, 0},
    {P33_KIND_BRIDGE, P33_PART_BR_POST, 323.3f, 194.0f, 1.665f, 0.07f, 0.07f, 1.085f, 96, 68, 40, 0},
    {P33_KIND_BRIDGE, P33_PART_BR_POST, 316.7f, 196.0f, 1.665f, 0.07f, 0.07f, 1.085f, 96, 68, 40, 0},
    {P33_KIND_BRIDGE, P33_PART_BR_POST, 323.3f, 196.0f, 1.665f, 0.07f, 0.07f, 1.085f, 96, 68, 40, 0},
    {P33_KIND_BRIDGE, P33_PART_BR_RAIL, 320.0f, 194.0f, 0.99f, 3.16f, 0.05f, 0.06f, 110, 80, 48, 0},
    {P33_KIND_BRIDGE, P33_PART_BR_RAIL, 320.0f, 196.0f, 0.99f, 3.16f, 0.05f, 0.06f, 110, 80, 48, 0},
    {P33_KIND_BRIDGE, P33_PART_BR_EAVE, 320.0f, 194.05f, 2.865f, 3.60f, 0.95f, 0.115f, 150, 70, 50, 0},
    {P33_KIND_BRIDGE, P33_PART_BR_EAVE, 320.0f, 195.95f, 2.865f, 3.60f, 0.95f, 0.115f, 150, 70, 50, 0},
    {P33_KIND_BRIDGE, P33_PART_BR_ESTEP, 320.0f, 194.5f, 3.10f, 3.60f, 0.50f, 0.12f, 158, 76, 54, 0},
    {P33_KIND_BRIDGE, P33_PART_BR_ESTEP, 320.0f, 195.5f, 3.10f, 3.60f, 0.50f, 0.12f, 158, 76, 54, 0},
    {P33_KIND_BRIDGE, P33_PART_BR_RIDGE, 320.0f, 195.0f, 3.335f, 3.70f, 0.28f, 0.115f, 166, 82, 58, 0},
    // Gruppe C: HOFLADEN-Stand (420,-330), 9 Teile, Dach-OK 2,55
    {P33_KIND_STALL, P33_PART_ST_BACK, 420.0f, -328.86f, 1.14f, 1.56f, 0.12f, 1.14f, 122, 88, 52, 0},
    {P33_KIND_STALL, P33_PART_ST_SIDE, 418.32f, -329.5f, 1.01f, 0.12f, 0.62f, 1.01f, 110, 78, 46, 0},
    {P33_KIND_STALL, P33_PART_ST_SIDE, 421.68f, -329.5f, 1.01f, 0.12f, 0.62f, 1.01f, 110, 78, 46, 0},
    {P33_KIND_STALL, P33_PART_ST_EAVES, 420.0f, -330.7f, 2.15f, 1.95f, 0.70f, 0.13f, 168, 72, 52, 0},
    {P33_KIND_STALL, P33_PART_ST_EAVEN, 420.0f, -329.15f, 2.415f, 1.95f, 0.85f, 0.135f, 178, 80, 56, 0},
    {P33_KIND_STALL, P33_PART_ST_APPLE, 419.1f, -330.75f, 0.425f, 0.75f, 0.40f, 0.425f, 178, 62, 44, 0},
    {P33_KIND_STALL, P33_PART_ST_BEIGE, 420.9f, -330.75f, 0.425f, 0.75f, 0.40f, 0.425f, 214, 196, 158, 0},
    {P33_KIND_STALL, P33_PART_ST_BOARD, 420.9f, -329.03f, 1.50f, 0.42f, 0.05f, 0.30f, 236, 232, 222, 0},
    {P33_KIND_STALL, P33_PART_ST_LAMP, 420.0f, -330.95f, 1.98f, 0.30f, 0.12f, 0.04f, 255, 214, 140, 1},
    // Gruppe D: Kirchen-Vorplatz St. Martin (40,-43..-44), 12 Teile, Kandelaber 3,85
    {P33_KIND_CHURCH, P33_PART_CH_STEP_UP, 40.0f, -43.79f, 0.18f, 0.75f, 0.21f, 0.18f, 186, 180, 164, 0},
    {P33_KIND_CHURCH, P33_PART_CH_STEP_LO, 40.0f, -43.44f, 0.09f, 0.85f, 0.14f, 0.09f, 196, 190, 174, 0},
    {P33_KIND_CHURCH, P33_PART_CH_POLLER, 38.75f, -43.7f, 0.425f, 0.18f, 0.18f, 0.425f, 172, 166, 152, 0},
    {P33_KIND_CHURCH, P33_PART_CH_POLLER, 38.75f, -42.5f, 0.425f, 0.18f, 0.18f, 0.425f, 172, 166, 152, 0},
    {P33_KIND_CHURCH, P33_PART_CH_POLLER, 41.7f, -43.7f, 0.425f, 0.18f, 0.18f, 0.425f, 172, 166, 152, 0},
    {P33_KIND_CHURCH, P33_PART_CH_POLLER, 41.7f, -42.5f, 0.425f, 0.18f, 0.18f, 0.425f, 172, 166, 152, 0},
    {P33_KIND_CHURCH, P33_PART_CH_CHAIN, 38.75f, -43.1f, 0.70f, 0.05f, 0.42f, 0.08f, 70, 72, 76, 0},
    {P33_KIND_CHURCH, P33_PART_CH_CHAIN, 41.7f, -43.1f, 0.70f, 0.05f, 0.42f, 0.08f, 70, 72, 76, 0},
    {P33_KIND_CHURCH, P33_PART_CH_SHAFT, 37.9f, -43.0f, 1.71f, 0.11f, 0.11f, 1.71f, 46, 58, 50, 0},
    {P33_KIND_CHURCH, P33_PART_CH_SHAFT, 42.1f, -43.0f, 1.71f, 0.11f, 0.11f, 1.71f, 46, 58, 50, 0},
    {P33_KIND_CHURCH, P33_PART_CH_HEAD, 37.9f, -43.0f, 3.635f, 0.17f, 0.17f, 0.215f, 255, 214, 140, 1},
    {P33_KIND_CHURCH, P33_PART_CH_HEAD, 42.1f, -43.0f, 3.635f, 0.17f, 0.17f, 0.215f, 255, 214, 140, 1},
};

// Host-Rueckruf (siehe Kopf). ctx wird unveraendert durchgereicht.
typedef int (*P33AddBoxFn)(void *ctx, float cx, float cy, float cz,
                           float hx, float hy, float hz,
                           int r, int g, int b, int glow);

struct P33Host {
    P33AddBoxFn addBox;
    void *ctx;
};

// Laufzustand: gebaute Box-Indizes je Tabelleneintrag (-1 =
// keine Box abgelehnt) plus ehrliche Zaehler fuer Test und
// Diagnose.
struct P33State {
    int built;
    int boxIdx[P33_BOX_COUNT];
    int builtBoxes;
};

static inline int p33BoxCount(void) {
    return P33_BOX_COUNT;
}

// Standort und Masse einer Tabellenbox lesen (1 = ok, 0 = falsch).
static inline int p33BoxDef(int idx, const P33Def **out) {
    if (idx < 0 || idx >= P33_BOX_COUNT) return 0;
    if (out == NULL) return 0;
    *out = &kP33Props[idx];
    return 1;
}

// Zustand nullen (Box-Indizes zuruecksetzen).
static inline void p33Reset(P33State *st) {
    int i;
    if (st == NULL) return;
    st->built = 0;
    for (i = 0; i < P33_BOX_COUNT; i++) st->boxIdx[i] = -1;
    st->builtBoxes = 0;
}

// Alle 46 Dorf-Handwerk-Boxen einmalig an den Host melden:
// genau ein addBox je Tabelleneintrag, keine Wand-
// kollisionen, kein Tick. Rueckgabe ist die Zahl
// erfolgreich gebuchter Boxen (0 ohne Zustand oder Host).
// Der Host muss VOR dem Spieler-Block aufgerufen werden,
// damit die Boxen statisch im Grid landen.
static inline int p33Build(P33State *st, P33Host *host) {
    int i;
    int built = 0;
    if (st == NULL) return 0;
    p33Reset(st);
    if (host == NULL || host->addBox == NULL) return 0;
    for (i = 0; i < P33_BOX_COUNT; i++) {
        const P33Def *d = &kP33Props[i];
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

#endif // GTA_PS2_GFX_VILLAGE_CRAFTS_P33_H
