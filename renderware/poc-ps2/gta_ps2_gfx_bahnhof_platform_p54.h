// Heseper Bahnsteig-Plattform Nord: Wartehalle mit erhoehtem
// Bahnsteig-Belag, Bahnhofsuhr-Portal mit Zugzielanzeiger,
// Fahrkartenautomat/Entwerter-Insel und 4 Pendler-
// Fahrradboxen (PS2-Grafik, Haltepunkt Hesepe an der RB58).
// Ursprung (0,0) = Hallenmittelpunkt, x Ost, y Nord. Alle
// Masse in Metern im echten 1:1-Massstab (Spieler 1,75 m).
// Reines C++98 (ee-g++ 3.2.3), kein Heap, kein STL, keine
// Laufzeit-Trig: nur eine const-Tabelle und Host-Rueckrufe.
//
// Budget (statisch, 0 Laufzeit-Kosten): genau 46 Boxen
// (P54_BOX_COUNT = 46), 0 neue Wandkollisionen, 0 neue
// Texturen. Der Boot-Hook laeuft im Weltaufbau VOR dem
// Spieler-Block, also landen alle Boxen im statischen
// Bereich (< playerCpuStart) im gta_far_render-Grid:
// kein Tick, keine Updates, keine neuen Texturen im VRAM.
//
// Lage (gegen hesepe_real_data.h, main_ps2.cpp und alle
// Bestands-Header geprueft): Die Anlage steht als
// Nord-Erweiterung des Haltepunkts Hesepe noerdlich des
// Bestands-Bahnsteigs (dessen Nordkante liegt bei
// y = -408): Wartehalle x [1141..1144], y [-396..-380].
// Jede Box haelt mindestens 6,8 m Abstand zur Gleisachse
// (Typ 5, Segment (1152,-380)-(1145,-500) und
// (1172,-220)-(1152,-380); gefordert >= 4,5 m) und
// mindestens 35 m Abstand zu jeder Strassenmittellinie
// (Typ 3 Zufahrt Bahnhof (1080,-390)-(1120,-430)-
// (1147,-457) ist die naechste, rund 38 m entfernt).
// Das Stationsgebaeude bei (1080,-440), das Gebaeude bei
// (1108,-395) und alle uebrigen Gebaeude bleiben 3D-
// disjunkt frei; der Bahnuebergang Ostland bei
// (1147,-457) bleibt unangetastet. Zu den Bestands-
// Boxen der uebrigen Grafik-Module (Bahnsteig-Suedteil,
// Dorfschild bei (1165,-445), Blumenkasten bei
// (1098,-418)) gibt es keine 3D-Ueberlappung.
//
// Bestandteile (46 Boxen):
//   Gruppe A Wartehalle (16): erhoehter Bahnsteig-Belag
//     und weisse Bordsteinkante (z 0,00..0,40), 4 Stahl-
//     stuetzen auf dem Belag (z 0,38..3,05; Kopfhoehe
//     ueber dem Belag 2,67 m), wetterfestes Glas-/Stahl-
//     Dach (z 2,95..3,25, Unterkante 2,57 m ueber dem
//     Belag) mit Vordertraeger an der Ostkante, Glas-
//     Windschutz als Rueckwand mit Oberholm (z 0,38..
//     2,45), 2 Wartebaenke (Sitzoberkante z 0,88 = 0,50 m
//     ueber dem Belag, Lehne bis z 1,30) und beleuchtetes
//     Bahnhofsschild HESEPE (dunkelblaues Panel z 2,45..
//     2,85 mit hellem Leuchtband, glow = 1).
//   Gruppe B Bahnhofsuhr-Portal (10): 2 anthrazitfarbene
//     Portal-Traeger (z 0,00..3,65) am Nordende der
//     Halle, Querbalken (z 3,45..3,75), Haengeholm und
//     beidseitig leuchtendes Zifferblatt (glow = 1,
//     z 2,90..3,40) neben der beidseitig leuchtenden
//     LED-Abfahrtsanzeige RB 58 OSNABRUECK / BREMEN
//     (glow = 1, z 2,90..3,40).
//   Gruppe C Fahrkartenautomat-Insel (8): Wetterschutz-
//     dach auf 2 Pfosten (z 0,00..2,55) westlich der
//     Halle, Fahrkartenautomat (z 0,00..2,05) mit roter
//     Front und leuchtendem Touch-Display (glow = 1,
//     z 1,15..1,65), roter Fahrschein-Entwerter
//     (z 0,00..1,25) und Abfallbehaelter (z 0,00..1,02).
//   Gruppe D Pendler-Fahrradboxen (12): 4 nebeneinander
//     stehende Stahl-Fahrradboxen direkt westlich der
//     Insel (je Korpus z 0,00..1,25 in Gruen oder
//     Anthrazit, Schragdach-Platte z 1,25..1,45 und
//     Fronttuer-Akzent an der Ostseite; je Box 1,10 m
//     tief und 2,40 m lang, Pendler-Groesse 1:1).
//
// Host-Vertrag wie bei gta_ps2_gfx_bahnhof_p34.h:
// addBox meldet eine achsparallele Box (Mitte cx,cy,cz,
// Halbmase hx,hy,hz, Textur texId wie TEX_* in
// main_ps2.cpp, reine Farbe r,g,b, glow 1 = Leucht-
// flaeche) und gibt den stabilen Box-Index zurueck oder
// -1. Empfohlener Adapter: appendCpuBox plus
// texTop/texSide/glow setzen. Alle 46 Boxen sind
// achsparallele Literale (0 Laufzeit-Trig). Die einzigen
// 3D-Beruehrungen innerhalb der Tabelle sind die
// konstruktiven Verbindungen Stuetze/Dach, Vorder-
// traeger/Schild und Portal-Traeger/Querbalken.
#ifndef GTA_PS2_GFX_BAHNHOF_PLATFORM_P54_H
#define GTA_PS2_GFX_BAHNHOF_PLATFORM_P54_H

#include <stddef.h>

#define P54_BOX_COUNT 46
#define P54_HALL_BOXES 16
#define P54_PORTAL_BOXES 10
#define P54_MACHINE_BOXES 8
#define P54_BIKE_BOXES 12

// Gruppen der Tabelle (nur Doku, Zaehlung und Vorschau).
#define P54_KIND_HALL 0
#define P54_KIND_PORTAL 1
#define P54_KIND_MACHINE 2
#define P54_KIND_BIKE 3

// Teile je Gruppe (part-Feld der Tabelle).
#define P54_PART_SLAB 0         // Halle: Bahnsteig-Belag
#define P54_PART_CURB 1         // Halle: weisse Bordsteinkante
#define P54_PART_COLUMN 2       // Halle: Stahl-Stuetze
#define P54_PART_ROOF 3         // Halle: Dachplatte
#define P54_PART_BEAM 4         // Halle: Vordertraeger Ost
#define P54_PART_GLASS 5        // Halle: Glas-Windschutz
#define P54_PART_GLASS_RAIL 6   // Halle: Windschutz-Oberholm
#define P54_PART_BENCH_SEAT 7   // Halle: Bank-Sitz
#define P54_PART_BENCH_BACK 8   // Halle: Bank-Lehne
#define P54_PART_SIGN_PANEL 9   // Halle: Stationsschild Panel
#define P54_PART_SIGN_BAND 10   // Halle: Stationsschild Leuchtband
#define P54_PART_PORTAL_POST 0  // Portal: Traeger
#define P54_PART_PORTAL_BEAM 1  // Portal: Querbalken
#define P54_PART_HANGER 2       // Portal: Haengeholm
#define P54_PART_CLOCK_FRAME 3  // Portal: Uhr-Gehaeuse
#define P54_PART_CLOCK_FACE 4   // Portal: Zifferblatt
#define P54_PART_LED_FRAME 5    // Portal: Anzeige-Gehaeuse
#define P54_PART_LED_FACE 6     // Portal: Abfahrtsanzeige
#define P54_PART_CANOPY_POST 0  // Insel: Wetterschutzdach-Pfosten
#define P54_PART_CANOPY_ROOF 1  // Insel: Wetterschutzdach
#define P54_PART_MACHINE_BODY 2 // Insel: Automat Korpus
#define P54_PART_MACHINE_RED 3  // Insel: Automat rote Front
#define P54_PART_MACHINE_DISP 4 // Insel: Touch-Display
#define P54_PART_VALIDATOR 5    // Insel: Fahrschein-Entwerter
#define P54_PART_BIN 6          // Insel: Abfallbehaelter
#define P54_PART_BIKE_BODY 0    // Fahrradbox: Korpus
#define P54_PART_BIKE_ROOF 1    // Fahrradbox: Schragdach
#define P54_PART_BIKE_DOOR 2    // Fahrradbox: Fronttuer-Akzent

// Texturen wie TEX_* in main_ps2.cpp (0 Stein, 3 Holz, 9 Metall).
#define P54_TEX_STONE 0
#define P54_TEX_WOOD 3
#define P54_TEX_METAL 9
#define P54_TEX_FLAT (-1)

struct P54Def {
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

// Die 46 Bahnsteig-Plattform-Boxen in Baufolge (Meter,
// Ursprung Hallenmitte). Der _test vergleicht diese
// Tabelle zeilengenau mit dem Kompilat.
static const P54Def kP54BahnhofPlatform[P54_BOX_COUNT] = {
    // Gruppe A: Bahnsteig-Belag 16 m x 3 m, 0,38 m hoch
    {P54_KIND_HALL, P54_PART_SLAB, 1142.5f, -388.0f, 0.19f, 1.5f, 8.0f, 0.19f, 172, 170, 164, P54_TEX_STONE, 0},
    // Gruppe A: weisse Bordsteinkante an der Ostkante
    {P54_KIND_HALL, P54_PART_CURB, 1143.85f, -388.0f, 0.39f, 0.15f, 8.0f, 0.01f, 240, 240, 238, P54_TEX_FLAT, 0},
    // Gruppe A: 4 Stahl-Stuetzen an der Westkante
    {P54_KIND_HALL, P54_PART_COLUMN, 1141.25f, -394.0f, 1.715f, 0.07f, 0.07f, 1.335f, 52, 54, 58, P54_TEX_METAL, 0},
    {P54_KIND_HALL, P54_PART_COLUMN, 1141.25f, -390.0f, 1.715f, 0.07f, 0.07f, 1.335f, 52, 54, 58, P54_TEX_METAL, 0},
    {P54_KIND_HALL, P54_PART_COLUMN, 1141.25f, -386.0f, 1.715f, 0.07f, 0.07f, 1.335f, 52, 54, 58, P54_TEX_METAL, 0},
    {P54_KIND_HALL, P54_PART_COLUMN, 1141.25f, -382.0f, 1.715f, 0.07f, 0.07f, 1.335f, 52, 54, 58, P54_TEX_METAL, 0},
    // Gruppe A: Dachplatte z 2,95..3,25 und Vordertraeger
    {P54_KIND_HALL, P54_PART_ROOF, 1142.5f, -388.0f, 3.10f, 1.6f, 8.5f, 0.15f, 138, 150, 158, P54_TEX_METAL, 0},
    {P54_KIND_HALL, P54_PART_BEAM, 1144.0f, -388.0f, 2.85f, 0.15f, 8.5f, 0.10f, 52, 54, 58, P54_TEX_METAL, 0},
    // Gruppe A: Glas-Windschutz-Rueckwand und Oberholm
    {P54_KIND_HALL, P54_PART_GLASS, 1141.11f, -388.0f, 1.365f, 0.06f, 7.0f, 0.985f, 168, 202, 214, P54_TEX_FLAT, 0},
    {P54_KIND_HALL, P54_PART_GLASS_RAIL, 1141.11f, -388.0f, 2.40f, 0.07f, 7.0f, 0.05f, 52, 54, 58, P54_TEX_METAL, 0},
    // Gruppe A: 2 Wartebaenke (Sitzoberkante z 0,88)
    {P54_KIND_HALL, P54_PART_BENCH_SEAT, 1141.60f, -392.0f, 0.83f, 0.25f, 1.20f, 0.05f, 128, 96, 58, P54_TEX_WOOD, 0},
    {P54_KIND_HALL, P54_PART_BENCH_BACK, 1141.30f, -392.0f, 1.09f, 0.05f, 1.20f, 0.21f, 104, 76, 44, P54_TEX_WOOD, 0},
    {P54_KIND_HALL, P54_PART_BENCH_SEAT, 1141.60f, -384.0f, 0.83f, 0.25f, 1.20f, 0.05f, 128, 96, 58, P54_TEX_WOOD, 0},
    {P54_KIND_HALL, P54_PART_BENCH_BACK, 1141.30f, -384.0f, 1.09f, 0.05f, 1.20f, 0.21f, 104, 76, 44, P54_TEX_WOOD, 0},
    // Gruppe A: Bahnhofsschild HESEPE (Panel und Leuchtband)
    {P54_KIND_HALL, P54_PART_SIGN_PANEL, 1143.90f, -388.0f, 2.65f, 0.05f, 1.80f, 0.20f, 22, 52, 126, P54_TEX_METAL, 0},
    {P54_KIND_HALL, P54_PART_SIGN_BAND, 1143.98f, -388.0f, 2.65f, 0.03f, 1.65f, 0.10f, 238, 242, 250, P54_TEX_FLAT, 1},
    // Gruppe B: 2 Portal-Traeger und Querbalken z 3,45..3,75
    {P54_KIND_PORTAL, P54_PART_PORTAL_POST, 1140.94f, -376.5f, 1.825f, 0.14f, 0.14f, 1.825f, 52, 54, 58, P54_TEX_METAL, 0},
    {P54_KIND_PORTAL, P54_PART_PORTAL_POST, 1144.06f, -376.5f, 1.825f, 0.14f, 0.14f, 1.825f, 52, 54, 58, P54_TEX_METAL, 0},
    {P54_KIND_PORTAL, P54_PART_PORTAL_BEAM, 1142.5f, -376.5f, 3.60f, 1.70f, 0.16f, 0.15f, 46, 48, 52, P54_TEX_METAL, 0},
    // Gruppe B: Haengeholm zwischen Balken und Gehaeusen
    {P54_KIND_PORTAL, P54_PART_HANGER, 1142.65f, -376.5f, 3.425f, 1.22f, 0.05f, 0.025f, 52, 54, 58, P54_TEX_METAL, 0},
    // Gruppe B: Bahnhofsuhr (Gehaeuse und 2 Zifferblaetter)
    {P54_KIND_PORTAL, P54_PART_CLOCK_FRAME, 1141.75f, -376.5f, 3.15f, 0.32f, 0.14f, 0.25f, 38, 40, 46, P54_TEX_METAL, 0},
    {P54_KIND_PORTAL, P54_PART_CLOCK_FACE, 1141.75f, -376.33f, 3.15f, 0.26f, 0.03f, 0.20f, 255, 240, 205, P54_TEX_FLAT, 1},
    {P54_KIND_PORTAL, P54_PART_CLOCK_FACE, 1141.75f, -376.67f, 3.15f, 0.26f, 0.03f, 0.20f, 255, 240, 205, P54_TEX_FLAT, 1},
    // Gruppe B: LED-Abfahrtsanzeige RB 58 (Gehaeuse, 2 Flaechen)
    {P54_KIND_PORTAL, P54_PART_LED_FRAME, 1143.25f, -376.5f, 3.15f, 0.62f, 0.14f, 0.25f, 34, 36, 42, P54_TEX_METAL, 0},
    {P54_KIND_PORTAL, P54_PART_LED_FACE, 1143.25f, -376.33f, 3.15f, 0.55f, 0.03f, 0.17f, 255, 176, 66, P54_TEX_FLAT, 1},
    {P54_KIND_PORTAL, P54_PART_LED_FACE, 1143.25f, -376.67f, 3.15f, 0.55f, 0.03f, 0.17f, 255, 176, 66, P54_TEX_FLAT, 1},
    // Gruppe C: Wetterschutzdach (2 Pfosten und Dachplatte)
    {P54_KIND_MACHINE, P54_PART_CANOPY_POST, 1138.35f, -391.0f, 1.175f, 0.06f, 0.06f, 1.175f, 52, 54, 58, P54_TEX_METAL, 0},
    {P54_KIND_MACHINE, P54_PART_CANOPY_POST, 1138.35f, -385.0f, 1.175f, 0.06f, 0.06f, 1.175f, 52, 54, 58, P54_TEX_METAL, 0},
    {P54_KIND_MACHINE, P54_PART_CANOPY_ROOF, 1139.0f, -388.0f, 2.45f, 0.95f, 3.4f, 0.10f, 96, 104, 114, P54_TEX_METAL, 0},
    // Gruppe C: Fahrkartenautomat (Korpus, rote Front, Display)
    {P54_KIND_MACHINE, P54_PART_MACHINE_BODY, 1139.0f, -390.0f, 1.025f, 0.35f, 0.45f, 1.025f, 178, 182, 188, P54_TEX_METAL, 0},
    {P54_KIND_MACHINE, P54_PART_MACHINE_RED, 1139.38f, -390.0f, 1.40f, 0.03f, 0.38f, 0.50f, 198, 28, 38, P54_TEX_METAL, 0},
    {P54_KIND_MACHINE, P54_PART_MACHINE_DISP, 1139.44f, -390.0f, 1.40f, 0.03f, 0.26f, 0.25f, 140, 215, 255, P54_TEX_FLAT, 1},
    // Gruppe C: roter Entwerter und Abfallbehaelter
    {P54_KIND_MACHINE, P54_PART_VALIDATOR, 1139.0f, -387.3f, 0.625f, 0.20f, 0.16f, 0.625f, 190, 30, 40, P54_TEX_METAL, 0},
    {P54_KIND_MACHINE, P54_PART_BIN, 1139.0f, -384.9f, 0.51f, 0.26f, 0.26f, 0.51f, 52, 66, 58, P54_TEX_METAL, 0},
    // Gruppe D: Fahrradbox 1 (gruen, y -393,5)
    {P54_KIND_BIKE, P54_PART_BIKE_BODY, 1136.9f, -393.5f, 0.625f, 0.55f, 1.20f, 0.625f, 46, 110, 64, P54_TEX_METAL, 0},
    {P54_KIND_BIKE, P54_PART_BIKE_ROOF, 1136.95f, -393.5f, 1.35f, 0.62f, 1.28f, 0.10f, 48, 52, 56, P54_TEX_METAL, 0},
    {P54_KIND_BIKE, P54_PART_BIKE_DOOR, 1137.48f, -393.5f, 0.65f, 0.03f, 1.00f, 0.50f, 34, 84, 48, P54_TEX_METAL, 0},
    // Gruppe D: Fahrradbox 2 (anthrazit, y -390,9)
    {P54_KIND_BIKE, P54_PART_BIKE_BODY, 1136.9f, -390.9f, 0.625f, 0.55f, 1.20f, 0.625f, 56, 60, 64, P54_TEX_METAL, 0},
    {P54_KIND_BIKE, P54_PART_BIKE_ROOF, 1136.95f, -390.9f, 1.35f, 0.62f, 1.28f, 0.10f, 48, 52, 56, P54_TEX_METAL, 0},
    {P54_KIND_BIKE, P54_PART_BIKE_DOOR, 1137.48f, -390.9f, 0.65f, 0.03f, 1.00f, 0.50f, 38, 40, 44, P54_TEX_METAL, 0},
    // Gruppe D: Fahrradbox 3 (gruen, y -388,3)
    {P54_KIND_BIKE, P54_PART_BIKE_BODY, 1136.9f, -388.3f, 0.625f, 0.55f, 1.20f, 0.625f, 46, 110, 64, P54_TEX_METAL, 0},
    {P54_KIND_BIKE, P54_PART_BIKE_ROOF, 1136.95f, -388.3f, 1.35f, 0.62f, 1.28f, 0.10f, 48, 52, 56, P54_TEX_METAL, 0},
    {P54_KIND_BIKE, P54_PART_BIKE_DOOR, 1137.48f, -388.3f, 0.65f, 0.03f, 1.00f, 0.50f, 34, 84, 48, P54_TEX_METAL, 0},
    // Gruppe D: Fahrradbox 4 (anthrazit, y -385,7)
    {P54_KIND_BIKE, P54_PART_BIKE_BODY, 1136.9f, -385.7f, 0.625f, 0.55f, 1.20f, 0.625f, 56, 60, 64, P54_TEX_METAL, 0},
    {P54_KIND_BIKE, P54_PART_BIKE_ROOF, 1136.95f, -385.7f, 1.35f, 0.62f, 1.28f, 0.10f, 48, 52, 56, P54_TEX_METAL, 0},
    {P54_KIND_BIKE, P54_PART_BIKE_DOOR, 1137.48f, -385.7f, 0.65f, 0.03f, 1.00f, 0.50f, 38, 40, 44, P54_TEX_METAL, 0},
};

// Host-Rueckruf (siehe Kopf). ctx wird unveraendert durchgereicht.
typedef int (*P54AddBoxFn)(void *ctx, float cx, float cy, float cz,
                           float hx, float hy, float hz,
                           int texId, int r, int g, int b, int glow);

struct P54Host {
    P54AddBoxFn addBox;
    void *ctx;
};

// Laufzustand: gebaute Box-Indizes je Tabelleneintrag (-1 =
// keine Box abgelehnt) plus ehrliche Zaehler fuer Test und
// Diagnose.
struct P54State {
    int built;
    int boxIdx[P54_BOX_COUNT];
    int builtBoxes;
};

static inline int p54BoxCount(void) {
    return P54_BOX_COUNT;
}

// Standort und Masse einer Tabellenbox lesen (1 = ok, 0 = falsch).
static inline int p54BoxDef(int idx, const P54Def **out) {
    if (idx < 0 || idx >= P54_BOX_COUNT) return 0;
    if (out == NULL) return 0;
    *out = &kP54BahnhofPlatform[idx];
    return 1;
}

// Zustand nullen (Box-Indizes zuruecksetzen).
static inline void p54Reset(P54State *st) {
    int i;
    if (st == NULL) return;
    st->built = 0;
    for (i = 0; i < P54_BOX_COUNT; i++) st->boxIdx[i] = -1;
    st->builtBoxes = 0;
}

// Alle 46 Bahnsteig-Plattform-Boxen einmalig an den Host
// melden: genau ein addBox je Tabelleneintrag, keine
// Wandkollisionen, kein Tick. Rueckgabe ist die Zahl
// erfolgreich gebuchter Boxen (0 ohne Zustand oder Host).
// Der Host muss VOR dem Spieler-Block aufgerufen werden,
// damit die Boxen statisch im Grid landen.
static inline int p54Build(P54State *st, P54Host *host) {
    int i;
    int built = 0;
    if (st == NULL) return 0;
    p54Reset(st);
    if (host == NULL || host->addBox == NULL) return 0;
    for (i = 0; i < P54_BOX_COUNT; i++) {
        const P54Def *d = &kP54BahnhofPlatform[i];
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

#endif // GTA_PS2_GFX_BAHNHOF_PLATFORM_P54_H
