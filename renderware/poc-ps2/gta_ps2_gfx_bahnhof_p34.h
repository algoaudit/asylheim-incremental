// Bahnhof Hesepe an der RB18: erhoehter Bahnsteig mit
// Sicherheitslinie, modernes Wartedach, DB-Stationsschild,
// Leucht-Abfahrtstafel, Bahnhofsuhr, Fahrkartenautomat und
// Fahrradstaender (PS2-Grafik, Haltepunkt an der RB18).
// Ursprung (0,0) = Hallenmittelpunkt, x Ost, y Nord. Alle
// Masse in Metern im echten 1:1-Massstab (Spieler 1,75 m).
// Reines C++98 (ee-g++ 3.2.3), kein Heap, kein STL, keine
// Laufzeit-Trig: nur eine const-Tabelle und Host-Rueckrufe.
//
// Budget (statisch, 0 Laufzeit-Kosten): genau 46 Boxen
// (P34_BOX_COUNT = 46), 0 neue Wandkollisionen. Der Boot-
// Hook laeuft im Weltaufbau VOR dem Spieler-Block, also
// landen alle Boxen im statischen Bereich (< playerCpuStart)
// im gta_far_render-Grid: kein Tick, keine Updates, keine
// neuen Texturen im VRAM.
//
// Lage (gegen hesepe_real_data.h und main_ps2.cpp geprueft):
//   RB18-Gleisachse (Strassen-Typ 5) laeuft bei y = -420 auf
//   x = 1149,7 (Segment (1152,-380) nach (1145,-500)); der
//   Haltpunkt Bahnhof liegt bei (1148,5,-440), der POI
//   "Hesepe Bahnhof" bei (1080,-440) und der Bahnuebergang
//   Ostland bei (1147,-457). Der Bahnsteig liegt mit seiner
//   Ostkante (x = 1144) rund 5,0 m westlich der Gleismitte
//   (Lichtraum fuer den Zug: gefordert >= 3,2 m) und noerdlich
//   der Zufahrtsstrasse Typ 3 (Linie x+y = 690, (1080,-390)
//   ueber (1120,-430) nach (1147,-457)): jede Box haelt
//   mindestens 6,6 m Abstand zur Fahrbahnkante (gefordert
//   >= 4,5 m). Das Stationsgebaeude bei (1080,-440) und alle
//   uebrigen Gebaeude bleiben 3D-disjunkt frei; der hand-
//   gebaute Dorf-Bahnhof bei (50,-58) bleibt unangetastet.
//
// Bestandteile (46 Boxen):
//   Gruppe A Bahnsteig (7): 24 m langer, 0,55 m hoher
//     Beton-Bahnsteig (TEX_STONE) x [1141..1144],
//     y [-432..-408], weisse Sicherheitskante an der
//     Ostkante, 2 taktile Leitstreifen und eine Rampe in
//     zwei Stufen am Suedende mit flacher Vorplatz-Platte.
//   Gruppe B Wartedach (11): 4 Stahl-Stuetzen
//     (TEX_METAL, anthrazit) an der Westkante, Dachplatte
//     z 3,30..3,48 (Mitte 3,39, Kopfhoehe ueber dem
//     Bahnsteig 2,75 m unter der Dachkante), Vordertraeger
//     an der Ostkante, Glas-Windschutz als Rueckwand und
//     2 Holz-Baenke (Sitz + Lehne) unter dem Dach.
//   Gruppe C Schilder/Uhren/Licht (15): dunkelblaues
//     DB-Stationsschild HESEPE (22,52,126) mit hellem
//     Schriftband (glow = 1) auf z = 3,05 an zwei Pfosten,
//     ueberhaengende Abfahrtstafel mit warm-weisser
//     Leuchtflaeche (glow = 1) am Suedende des Daches,
//     doppelseitige Bahnhofsuhr (glow = 1) auf z = 3,65
//     an eigenem Mast und 2 schlanke Bahnsteig-Leucht-
//     masten (Kopf-Oberkante 5,20 m, glow = 1).
//   Gruppe D Service/Vorplatz (13): rot-silberner
//     Fahrkartenautomat (1,95 m hoch, leuchtendes Touch-
//     Display glow = 1), Entwerter, 2 Abfallbehaelter,
//     Fahrplan-Vitrine mit Leuchtflaeche (glow = 1) und
//     5 Fahrrad-Anlehnbuegel auf dem Vorplatz westlich
//     des Bahnsteigs.
//
// Host-Vertrag wie bei gta_ps2_gfx_guardrails_posts.h:
// addBox meldet eine achsparallele Box (Mitte cx,cy,cz,
// Halbmase hx,hy,hz, Textur texId wie TEX_* in main_ps2.cpp,
// reine Farbe r,g,b, glow 1 = Leuchtflaeche) und gibt den
// stabilen Box-Index zurueck oder -1. Empfohlener Adapter:
// appendCpuBox plus texTop/texSide/glow setzen. Alle
// 46 Boxen sind achsparallele Literale (0 Laufzeit-Trig).
#ifndef GTA_PS2_GFX_BAHNHOF_P34_H
#define GTA_PS2_GFX_BAHNHOF_P34_H

#include <stddef.h>

#define P34_BOX_COUNT 46
#define P34_PLATFORM_BOXES 7
#define P34_SHELTER_BOXES 11
#define P34_SIGN_BOXES 15
#define P34_SERVICE_BOXES 13

// Arten der Tabelle (nur Doku, Zaehlung und Vorschau).
#define P34_KIND_PLATFORM 0
#define P34_KIND_SHELTER 1
#define P34_KIND_SIGN 2
#define P34_KIND_SERVICE 3

// Teile je Art (part-Feld der Tabelle).
#define P34_PART_SLAB 0        // Bahnsteig: Betonplatte
#define P34_PART_EDGE_WHITE 1  // Bahnsteig: weisse Sicherheitskante
#define P34_PART_TACTILE 2     // Bahnsteig: taktiler Leitstreifen
#define P34_PART_RAMP_UP 3     // Bahnsteig: Rampe obere Stufe
#define P34_PART_RAMP_LO 4     // Bahnsteig: Rampe untere Stufe
#define P34_PART_APRON 5       // Bahnsteig: flache Vorplatz-Platte
#define P34_PART_COLUMN 0      // Wartedach: Stahl-Stuetze
#define P34_PART_ROOF 1        // Wartedach: Dachplatte
#define P34_PART_BEAM 2        // Wartedach: Vordertraeger
#define P34_PART_GLASS 3       // Wartedach: Glas-Rueckwand
#define P34_PART_BENCH_SEAT 4  // Wartedach: Bank-Sitz
#define P34_PART_BENCH_BACK 5  // Wartedach: Bank-Lehne
#define P34_PART_SIGN_POST 0   // Schild: Stationsschild-Pfosten
#define P34_PART_SIGN_PANEL 1  // Schild: blaues Stationsschild
#define P34_PART_SIGN_BAND 2   // Schild: helles Schriftband
#define P34_PART_BOARD_POST 3  // Abfahrtstafel: Pfosten
#define P34_PART_BOARD_HEAD 4  // Abfahrtstafel: Gehaeuse
#define P34_PART_BOARD_FACE 5  // Abfahrtstafel: Leuchtflaeche
#define P34_PART_CLOCK_MAST 6  // Bahnhofsuhr: Mast
#define P34_PART_CLOCK_FRAME 7 // Bahnhofsuhr: Gehaeuse
#define P34_PART_CLOCK_FACE 8  // Bahnhofsuhr: Zifferblatt
#define P34_PART_LAMP_POST 9   // Leuchtmast: Pfosten
#define P34_PART_LAMP_HEAD 10  // Leuchtmast: Leuchtkopf
#define P34_PART_MACHINE_BODY 0 // Automat: Korpus silber
#define P34_PART_MACHINE_RED 1  // Automat: rote Front
#define P34_PART_MACHINE_DISP 2 // Automat: Touch-Display
#define P34_PART_VALIDATOR 3    // Entwerter
#define P34_PART_BIN 4          // Abfallbehaelter
#define P34_PART_CASE_BODY 5    // Fahrplan-Vitrine: Stele
#define P34_PART_CASE_FACE 6    // Fahrplan-Vitrine: Leuchtflaeche
#define P34_PART_BIKE_RACK 7    // Fahrrad-Anlehnbuegel

// Texturen wie TEX_* in main_ps2.cpp (0 Stein, 3 Holz, 9 Metall).
#define P34_TEX_STONE 0
#define P34_TEX_WOOD 3
#define P34_TEX_METAL 9
#define P34_TEX_FLAT (-1)

struct P34Def {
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

// Die 46 Bahnhof-Boxen in Baufolge (Meter, Ursprung
// Hallenmitte). Der _test vergleicht diese Tabelle
// zeilengenau mit dem Kompilat.
static const P34Def kP34Bahnhof[P34_BOX_COUNT] = {
    // Gruppe A: Bahnsteig-Platte 24 m x 3 m, 0,55 m hoch
    {P34_KIND_PLATFORM, P34_PART_SLAB, 1142.5f, -420.0f, 0.275f, 1.5f, 12.0f, 0.275f, 172, 170, 164, 0, 0},
    // Gruppe A: weisse Sicherheitskante an der Ostkante
    {P34_KIND_PLATFORM, P34_PART_EDGE_WHITE, 1143.55f, -420.0f, 0.57f, 0.30f, 12.0f, 0.02f, 240, 240, 238, -1, 0},
    // Gruppe A: taktile Leitstreifen (ostnah und westnah)
    {P34_KIND_PLATFORM, P34_PART_TACTILE, 1142.9f, -420.0f, 0.57f, 0.20f, 12.0f, 0.02f, 198, 180, 122, -1, 0},
    {P34_KIND_PLATFORM, P34_PART_TACTILE, 1141.55f, -420.0f, 0.57f, 0.20f, 12.0f, 0.02f, 198, 180, 122, -1, 0},
    // Gruppe A: Rampe am Suedende, zwei Stufen
    {P34_KIND_PLATFORM, P34_PART_RAMP_UP, 1142.5f, -433.0f, 0.425f, 0.9f, 1.0f, 0.125f, 168, 166, 160, 0, 0},
    {P34_KIND_PLATFORM, P34_PART_RAMP_LO, 1142.5f, -435.0f, 0.20f, 0.9f, 1.0f, 0.10f, 168, 166, 160, 0, 0},
    // Gruppe A: flache Vorplatz-Platte am Rampenfuss
    {P34_KIND_PLATFORM, P34_PART_APRON, 1142.5f, -437.0f, 0.05f, 1.5f, 1.0f, 0.05f, 172, 170, 164, 0, 0},
    // Gruppe B: 4 Stahl-Stuetzen an der Westkante
    {P34_KIND_SHELTER, P34_PART_COLUMN, 1141.3f, -430.0f, 1.925f, 0.07f, 0.07f, 1.375f, 52, 54, 58, 9, 0},
    {P34_KIND_SHELTER, P34_PART_COLUMN, 1141.3f, -424.0f, 1.925f, 0.07f, 0.07f, 1.375f, 52, 54, 58, 9, 0},
    {P34_KIND_SHELTER, P34_PART_COLUMN, 1141.3f, -418.0f, 1.925f, 0.07f, 0.07f, 1.375f, 52, 54, 58, 9, 0},
    {P34_KIND_SHELTER, P34_PART_COLUMN, 1141.3f, -412.0f, 1.925f, 0.07f, 0.07f, 1.375f, 52, 54, 58, 9, 0},
    // Gruppe B: Dachplatte z 3,30..3,48 und Vordertraeger
    {P34_KIND_SHELTER, P34_PART_ROOF, 1142.6f, -420.0f, 3.39f, 1.6f, 11.0f, 0.09f, 138, 150, 158, 9, 0},
    {P34_KIND_SHELTER, P34_PART_BEAM, 1143.85f, -420.0f, 3.24f, 0.30f, 11.0f, 0.08f, 52, 54, 58, 9, 0},
    // Gruppe B: Glas-Windschutz als Rueckwand (Westseite)
    {P34_KIND_SHELTER, P34_PART_GLASS, 1141.12f, -420.0f, 1.90f, 0.06f, 8.0f, 1.05f, 168, 202, 214, -1, 0},
    // Gruppe B: 2 Wartebaenke (Sitz und Lehne je Bank)
    {P34_KIND_SHELTER, P34_PART_BENCH_SEAT, 1141.85f, -425.0f, 0.98f, 0.25f, 1.2f, 0.04f, 128, 96, 58, 3, 0},
    {P34_KIND_SHELTER, P34_PART_BENCH_BACK, 1141.62f, -425.0f, 1.42f, 0.05f, 1.2f, 0.42f, 104, 76, 44, 3, 0},
    {P34_KIND_SHELTER, P34_PART_BENCH_SEAT, 1141.85f, -415.0f, 0.98f, 0.25f, 1.2f, 0.04f, 128, 96, 58, 3, 0},
    {P34_KIND_SHELTER, P34_PART_BENCH_BACK, 1141.62f, -415.0f, 1.42f, 0.05f, 1.2f, 0.42f, 104, 76, 44, 3, 0},
    // Gruppe C: DB-Stationsschild HESEPE, blau mit hellem Band
    {P34_KIND_SIGN, P34_PART_SIGN_POST, 1143.2f, -417.4f, 1.65f, 0.06f, 0.06f, 1.10f, 52, 54, 58, 9, 0},
    {P34_KIND_SIGN, P34_PART_SIGN_POST, 1143.2f, -414.6f, 1.65f, 0.06f, 0.06f, 1.10f, 52, 54, 58, 9, 0},
    {P34_KIND_SIGN, P34_PART_SIGN_PANEL, 1143.2f, -416.0f, 3.05f, 0.05f, 1.8f, 0.30f, 22, 52, 126, 9, 0},
    {P34_KIND_SIGN, P34_PART_SIGN_BAND, 1143.27f, -416.0f, 3.05f, 0.025f, 1.65f, 0.11f, 238, 242, 250, -1, 1},
    // Gruppe C: Abfahrtstafel (Pfosten, Gehaeuse, Leuchtflaeche sued)
    {P34_KIND_SIGN, P34_PART_BOARD_POST, 1142.5f, -429.5f, 1.40f, 0.07f, 0.07f, 0.85f, 52, 54, 58, 9, 0},
    {P34_KIND_SIGN, P34_PART_BOARD_HEAD, 1142.5f, -429.5f, 2.55f, 1.1f, 0.12f, 0.38f, 34, 36, 42, 9, 0},
    {P34_KIND_SIGN, P34_PART_BOARD_FACE, 1142.5f, -429.635f, 2.55f, 0.95f, 0.025f, 0.28f, 255, 214, 150, -1, 1},
    // Gruppe C: doppelseitige Bahnhofsuhr auf eigenem Mast
    {P34_KIND_SIGN, P34_PART_CLOCK_MAST, 1143.3f, -409.8f, 2.0f, 0.07f, 0.07f, 1.45f, 52, 54, 58, 9, 0},
    {P34_KIND_SIGN, P34_PART_CLOCK_FRAME, 1143.3f, -409.8f, 3.65f, 0.30f, 0.30f, 0.30f, 38, 40, 46, 9, 0},
    {P34_KIND_SIGN, P34_PART_CLOCK_FACE, 1143.63f, -409.8f, 3.65f, 0.02f, 0.24f, 0.24f, 255, 240, 205, -1, 1},
    {P34_KIND_SIGN, P34_PART_CLOCK_FACE, 1142.99f, -409.8f, 3.65f, 0.02f, 0.24f, 0.24f, 255, 240, 205, -1, 1},
    // Gruppe C: 2 Bahnsteig-Leuchtmasten (Kopf-Oberkante 5,20 m)
    {P34_KIND_SIGN, P34_PART_LAMP_POST, 1143.7f, -431.2f, 2.80f, 0.07f, 0.07f, 2.25f, 52, 54, 58, 9, 0},
    {P34_KIND_SIGN, P34_PART_LAMP_HEAD, 1143.7f, -431.2f, 5.12f, 0.30f, 0.09f, 0.08f, 255, 224, 160, -1, 1},
    {P34_KIND_SIGN, P34_PART_LAMP_POST, 1141.5f, -409.0f, 2.80f, 0.07f, 0.07f, 2.25f, 52, 54, 58, 9, 0},
    {P34_KIND_SIGN, P34_PART_LAMP_HEAD, 1141.5f, -409.0f, 5.12f, 0.30f, 0.09f, 0.08f, 255, 224, 160, -1, 1},
    // Gruppe D: Fahrkartenautomat (Korpus, rote Front, Display)
    {P34_KIND_SERVICE, P34_PART_MACHINE_BODY, 1139.3f, -421.0f, 0.975f, 0.30f, 0.45f, 0.975f, 178, 182, 188, 9, 0},
    {P34_KIND_SERVICE, P34_PART_MACHINE_RED, 1139.63f, -421.0f, 1.35f, 0.035f, 0.38f, 0.42f, 198, 28, 38, 9, 0},
    {P34_KIND_SERVICE, P34_PART_MACHINE_DISP, 1139.68f, -421.0f, 1.45f, 0.02f, 0.26f, 0.22f, 140, 215, 255, -1, 1},
    // Gruppe D: Entwerter neben dem Automaten
    {P34_KIND_SERVICE, P34_PART_VALIDATOR, 1139.3f, -419.0f, 0.675f, 0.18f, 0.15f, 0.675f, 168, 32, 38, 9, 0},
    // Gruppe D: 2 Bahnsteig-Abfallbehaelter
    {P34_KIND_SERVICE, P34_PART_BIN, 1140.3f, -426.5f, 0.45f, 0.25f, 0.25f, 0.45f, 52, 66, 58, 9, 0},
    {P34_KIND_SERVICE, P34_PART_BIN, 1140.3f, -415.5f, 0.45f, 0.25f, 0.25f, 0.45f, 52, 66, 58, 9, 0},
    // Gruppe D: Fahrplan-Vitrine (Stele mit Leuchtflaeche ost)
    {P34_KIND_SERVICE, P34_PART_CASE_BODY, 1139.2f, -412.8f, 0.95f, 0.08f, 0.55f, 0.95f, 40, 42, 48, 9, 0},
    {P34_KIND_SERVICE, P34_PART_CASE_FACE, 1139.29f, -412.8f, 1.35f, 0.02f, 0.45f, 0.50f, 255, 236, 190, -1, 1},
    // Gruppe D: 5 Fahrrad-Anlehnbuegel auf dem Vorplatz
    {P34_KIND_SERVICE, P34_PART_BIKE_RACK, 1136.8f, -428.0f, 0.40f, 0.045f, 0.38f, 0.40f, 140, 146, 152, 9, 0},
    {P34_KIND_SERVICE, P34_PART_BIKE_RACK, 1136.8f, -425.0f, 0.40f, 0.045f, 0.38f, 0.40f, 140, 146, 152, 9, 0},
    {P34_KIND_SERVICE, P34_PART_BIKE_RACK, 1136.8f, -422.0f, 0.40f, 0.045f, 0.38f, 0.40f, 140, 146, 152, 9, 0},
    {P34_KIND_SERVICE, P34_PART_BIKE_RACK, 1136.8f, -419.0f, 0.40f, 0.045f, 0.38f, 0.40f, 140, 146, 152, 9, 0},
    {P34_KIND_SERVICE, P34_PART_BIKE_RACK, 1136.8f, -416.0f, 0.40f, 0.045f, 0.38f, 0.40f, 140, 146, 152, 9, 0},
};

// Host-Rueckruf (siehe Kopf). ctx wird unveraendert durchgereicht.
typedef int (*P34AddBoxFn)(void *ctx, float cx, float cy, float cz,
                           float hx, float hy, float hz,
                           int texId, int r, int g, int b, int glow);

struct P34Host {
    P34AddBoxFn addBox;
    void *ctx;
};

// Laufzustand: gebaute Box-Indizes je Tabelleneintrag (-1 =
// keine Box abgelehnt) plus ehrliche Zaehler fuer Test und
// Diagnose.
struct P34State {
    int built;
    int boxIdx[P34_BOX_COUNT];
    int builtBoxes;
};

static inline int p34BoxCount(void) {
    return P34_BOX_COUNT;
}

// Standort und Masse einer Tabellenbox lesen (1 = ok, 0 = falsch).
static inline int p34BoxDef(int idx, const P34Def **out) {
    if (idx < 0 || idx >= P34_BOX_COUNT) return 0;
    if (out == NULL) return 0;
    *out = &kP34Bahnhof[idx];
    return 1;
}

// Zustand nullen (Box-Indizes zuruecksetzen).
static inline void p34Reset(P34State *st) {
    int i;
    if (st == NULL) return;
    st->built = 0;
    for (i = 0; i < P34_BOX_COUNT; i++) st->boxIdx[i] = -1;
    st->builtBoxes = 0;
}

// Alle 46 Bahnhof-Boxen einmalig an den Host melden:
// genau ein addBox je Tabelleneintrag, keine Wand-
// kollisionen, kein Tick. Rueckgabe ist die Zahl
// erfolgreich gebuchter Boxen (0 ohne Zustand oder Host).
// Der Host muss VOR dem Spieler-Block aufgerufen werden,
// damit die Boxen statisch im Grid landen.
static inline int p34Build(P34State *st, P34Host *host) {
    int i;
    int built = 0;
    if (st == NULL) return 0;
    p34Reset(st);
    if (host == NULL || host->addBox == NULL) return 0;
    for (i = 0; i < P34_BOX_COUNT; i++) {
        const P34Def *d = &kP34Bahnhof[i];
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

#endif // GTA_PS2_GFX_BAHNHOF_P34_H
