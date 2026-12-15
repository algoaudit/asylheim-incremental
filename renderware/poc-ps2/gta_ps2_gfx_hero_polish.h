// Nahbereichs-Veredelung fuer LAB-Campus und Hesepe-Ortskern
// (PS2 AAA Grafik-Pfeiler 18): Parkplatz-Markierungen auf dem
// LAB-Hof, 3 deutsche Wertstoff-/Glascontainer am Hof-Rand,
// 4 Strassennamens-Schilder an den markanten Kreuzungen,
// Kaminholz-Stapel, ein Geraeteschuppen und Dach-Lueftungs-
// hauben samt Antenne auf der LAB-Halle (Ursprung (0,0) =
// Hallenmittelpunkt, x Ost, y Nord; Haupttuer x = 0 an der
// Suedwand y = -8,15, Bulli-Start (-6,5,-15,5) Blick +X).
// Reines C++98 (ee-g++ 3.2.3), kein Heap, kein STL: nur eine
// const-Tabelle und Host-Rueckrufe wie bei den Hof-Props.
//
// Budget (50-FPS-Garantie): genau 36 statische Boxen
// (HP_BOX_COUNT = 36), null Wandkollisionen. Weil der
// Boot-Hook im Weltaufbau VOR dem Spieler-Block laeuft,
// landen alle Boxen im statischen Bereich
// (< playerCpuStart) und damit im gta_far_render-Grid:
// gedistanziert und gecullt, null Laufzeit-CPU-Kosten pro
// Bild (kein Tick, keine Updates, keine Laufzeit-Trig).
//
// Bestandteile (36 Boxen):
//   Gruppe A (10): weisse Parkbucht-Streifen (232,234,238),
//     flach bei cz = 0,035 (hz = 0,018), ganz ausserhalb der
//     Hallen-Innenflaeche (x [-14,2..14,2], y [-8,2..8,2]).
//     A0..A3 fassen den Bulli-Stellplatz
//     (Fahrzeug x [-8,9..-4,1], y [-16,5..-14,5]) mit 0,54 m
//     und mehr Abstand zu allen Fahrzeugkanten: Langstriche
//     bei y = -17,15 und y = -13,85, Endstriche bei
//     x = -9,55 und x = -3,45. A4..A9 sind 3 Besucherbuchten
//     auf dem Ost-Hof (Teilstriche x = 16,8/19,6/22,4/25,2,
//     y [-17,5..-12,5]) mit Rueck- und Ladezonen-Linie bei
//     y = -12,35 und y = -17,85.
//   Gruppe B (9 = 3x3): Braun-, Gruen- und Weissglas-
//     container am suedlichen Ost-Rand des Hofes bei
//     y = -20,8 (x = 27,0/29,6/32,2): je Korpus, dunklere
//     Dachschraege und Einwurf-Akzent an der Suedfront.
//     Ruhig abseits von Bulli-Zone, Tuerkorridor und Hofweg.
//   Gruppe C (8 = 4x2): weisse Strassennamens-Schilder auf
//     Pfosten (Pfosten 92,96,100, Tafel 240,240,238) an den
//     Kreuzungen Im Rehhagen / LAB-Zufahrt (0,-68), Im
//     Rehhagen / B68 (896,168), Bahnhofstrasse / Ortskern
//     (880,-608) und Kirchplatz (1053,-27). Jede Schildmitte
//     bleibt mindestens 6,6 m und jede Tafelecke mindestens
//     5,5 m von jeder Strassen-Fahrbahnmitte entfernt; die
//     Forderung ist 4,2 m.
//   Gruppe D (9): 2 Kaminholz-Stapel westlich und noerdlich
//     der Halle (je Korpus + Abdeckplane, 4), 1 Garten-
//     geraeteschuppen nordwestlich der Halle (Korpus +
//     Dach, 2) sowie auf dem Hallendach 2 silberne
//     Lueftungshauben auf der Nordseite (x = 11,5 und
//     x = -12,0) und 1 Antennenmast am Ostrand des Firstes
//     (x = 12,8, 3). Die Dachboxen liegen alle weit ausser-
//     halb der Solardach-Module (x [-8,2..8,2],
//     y [-4,4..4,4] aus gta_ps2_gfx_heim_expansions_3d.h,
//     z um 3,9..4,1) und der First-/Schornsteinboxen aus
//     gta_ps2_gfx_details.h (First x [-9,372..9,372],
//     Schornsteine bei x = +-7,952).
//
// Freiraum-Garantien (der _test prueft sie exakt nach):
// keine Box betritt den Tuerkorridor x [-2..2] in der
// Achse von der Halle bis zum Tor, keine Boxenmitte liegt
// in der Bulli-Fahrzeugflaeche, keine erhoehte Box steht
// in der Bulli-Flaeche plus 1,0 m Rand, und jede Box der
// Gruppen B, C und D haelt mindestens 4,2 m Abstand zur
// Fahrbahnmitte aller 154 Strassensegmente.
//
// Host-Vertrag wie bei gta_ps2_gfx_courtyard_props.h:
// addBox meldet eine achsparallele Box (Mitte cx,cy,cz,
// Halbmase hx,hy,hz, reine Farbe r,g,b, Textur -1,
// glow 1 = Leuchtflaeche) und gibt den stabilen Box-Index
// zurueck oder -1. Empfohlener Adapter: appendCpuBox plus
// texTop/texSide/glow setzen.
#ifndef GTA_PS2_GFX_HERO_POLISH_H
#define GTA_PS2_GFX_HERO_POLISH_H

#include <stddef.h>

#define HP_BOX_COUNT 36
#define HP_PARK_BOXES 10
#define HP_CONTAINER_BOXES 9
#define HP_SIGN_BOXES 8
#define HP_YARD_BOXES 9

// Arten der Tabelle (nur Doku, Zaehlung und Vorschau).
#define HP_KIND_PARK 0
#define HP_KIND_CONTAINER 1
#define HP_KIND_SIGN 2
#define HP_KIND_WOOD 3
#define HP_KIND_SHED 4
#define HP_KIND_ROOF 5

// Teile je Art (part-Feld der Tabelle).
#define HP_PART_PARK_STRIPE 0     // Parkstrich: einzige Bauart
#define HP_PART_CONT_BODY 0       // Container: Korpus
#define HP_PART_CONT_ROOF 1       // Container: Dachschraege
#define HP_PART_CONT_INLET 2      // Container: Einwurf-Akzent
#define HP_PART_SIGN_POST 0       // Schild: Pfosten
#define HP_PART_SIGN_PLATE 1      // Schild: Tafel weiss
#define HP_PART_WOOD_STACK 0      // Holzstapel: Korpus
#define HP_PART_WOOD_COVER 1      // Holzstapel: Abdeckung
#define HP_PART_SHED_BODY 0       // Schuppen: Korpus
#define HP_PART_SHED_ROOF 1       // Schuppen: Dach
#define HP_PART_ROOF_VENT 0       // Dach: Lueftungshaube
#define HP_PART_ROOF_ANTENNA 1    // Dach: Antennenmast

struct HpDef {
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

// Die 36 Veredelungs-Boxen in Baufolge (Meter, Ursprung
// Hallenmitte). Jede Gruppe haelt ihre Bauart-Reihenfolge
// ein; der _test vergleicht diese Tabelle zeilengenau mit
// dem Kompilat.
static const HpDef kHpProps[HP_BOX_COUNT] = {
    // Gruppe A: Bulli-Stellplatz (A0..A3), flach cz = 0,035
    {HP_KIND_PARK, HP_PART_PARK_STRIPE, -6.5f, -17.15f, 0.035f, 2.90f, 0.09f, 0.018f, 232, 234, 238, 0},
    {HP_KIND_PARK, HP_PART_PARK_STRIPE, -6.5f, -13.85f, 0.035f, 2.90f, 0.09f, 0.018f, 232, 234, 238, 0},
    {HP_KIND_PARK, HP_PART_PARK_STRIPE, -9.55f, -15.5f, 0.035f, 0.09f, 1.65f, 0.018f, 232, 234, 238, 0},
    {HP_KIND_PARK, HP_PART_PARK_STRIPE, -3.45f, -15.5f, 0.035f, 0.09f, 1.65f, 0.018f, 232, 234, 238, 0},
    // Gruppe A: Besucherbuchten Ost-Hof (A4..A9), flach
    {HP_KIND_PARK, HP_PART_PARK_STRIPE, 16.8f, -15.0f, 0.035f, 0.09f, 2.50f, 0.018f, 232, 234, 238, 0},
    {HP_KIND_PARK, HP_PART_PARK_STRIPE, 19.6f, -15.0f, 0.035f, 0.09f, 2.50f, 0.018f, 232, 234, 238, 0},
    {HP_KIND_PARK, HP_PART_PARK_STRIPE, 22.4f, -15.0f, 0.035f, 0.09f, 2.50f, 0.018f, 232, 234, 238, 0},
    {HP_KIND_PARK, HP_PART_PARK_STRIPE, 25.2f, -15.0f, 0.035f, 0.09f, 2.50f, 0.018f, 232, 234, 238, 0},
    {HP_KIND_PARK, HP_PART_PARK_STRIPE, 21.0f, -12.35f, 0.035f, 4.29f, 0.09f, 0.018f, 232, 234, 238, 0},
    {HP_KIND_PARK, HP_PART_PARK_STRIPE, 21.0f, -17.85f, 0.035f, 4.29f, 0.09f, 0.018f, 232, 234, 238, 0},
    // Gruppe B: Braunglas (27,0,-20,8), Korpus/Dach/Einwurf
    {HP_KIND_CONTAINER, HP_PART_CONT_BODY, 27.0f, -20.8f, 0.65f, 1.10f, 0.60f, 0.65f, 122, 84, 48, 0},
    {HP_KIND_CONTAINER, HP_PART_CONT_ROOF, 27.0f, -20.8f, 1.36f, 1.16f, 0.66f, 0.07f, 94, 64, 36, 0},
    {HP_KIND_CONTAINER, HP_PART_CONT_INLET, 27.0f, -21.42f, 0.92f, 0.30f, 0.04f, 0.26f, 214, 188, 150, 0},
    // Gruppe B: Gruenglas (29,6,-20,8), Korpus/Dach/Einwurf
    {HP_KIND_CONTAINER, HP_PART_CONT_BODY, 29.6f, -20.8f, 0.65f, 1.10f, 0.60f, 0.65f, 44, 106, 62, 0},
    {HP_KIND_CONTAINER, HP_PART_CONT_ROOF, 29.6f, -20.8f, 1.36f, 1.16f, 0.66f, 0.07f, 32, 84, 48, 0},
    {HP_KIND_CONTAINER, HP_PART_CONT_INLET, 29.6f, -21.42f, 0.92f, 0.30f, 0.04f, 0.26f, 28, 32, 30, 0},
    // Gruppe B: Weissglas (32,2,-20,8), Korpus/Dach/Einwurf
    {HP_KIND_CONTAINER, HP_PART_CONT_BODY, 32.2f, -20.8f, 0.65f, 1.10f, 0.60f, 0.65f, 230, 230, 226, 0},
    {HP_KIND_CONTAINER, HP_PART_CONT_ROOF, 32.2f, -20.8f, 1.36f, 1.16f, 0.66f, 0.07f, 192, 192, 188, 0},
    {HP_KIND_CONTAINER, HP_PART_CONT_INLET, 32.2f, -21.42f, 0.92f, 0.30f, 0.04f, 0.26f, 96, 96, 96, 0},
    // Gruppe C: Im Rehhagen / LAB-Zufahrt (0,-68)
    {HP_KIND_SIGN, HP_PART_SIGN_POST, 0.0f, -68.0f, 1.15f, 0.06f, 0.06f, 1.15f, 92, 96, 100, 0},
    {HP_KIND_SIGN, HP_PART_SIGN_PLATE, 0.0f, -68.0f, 2.05f, 1.10f, 0.05f, 0.28f, 240, 240, 238, 0},
    // Gruppe C: Im Rehhagen / B68 (896,168)
    {HP_KIND_SIGN, HP_PART_SIGN_POST, 896.0f, 168.0f, 1.15f, 0.06f, 0.06f, 1.15f, 92, 96, 100, 0},
    {HP_KIND_SIGN, HP_PART_SIGN_PLATE, 896.0f, 168.0f, 2.05f, 1.10f, 0.05f, 0.28f, 240, 240, 238, 0},
    // Gruppe C: Bahnhofstrasse / Ortskern (880,-608)
    {HP_KIND_SIGN, HP_PART_SIGN_POST, 880.0f, -608.0f, 1.15f, 0.06f, 0.06f, 1.15f, 92, 96, 100, 0},
    {HP_KIND_SIGN, HP_PART_SIGN_PLATE, 880.0f, -608.0f, 2.05f, 1.10f, 0.05f, 0.28f, 240, 240, 238, 0},
    // Gruppe C: Kirchplatz (1053,-27)
    {HP_KIND_SIGN, HP_PART_SIGN_POST, 1053.0f, -27.0f, 1.15f, 0.06f, 0.06f, 1.15f, 92, 96, 100, 0},
    {HP_KIND_SIGN, HP_PART_SIGN_PLATE, 1053.0f, -27.0f, 2.05f, 1.10f, 0.05f, 0.28f, 240, 240, 238, 0},
    // Gruppe D: Kaminholz Westhof (-18,5,-4,0), Stapel+Decke
    {HP_KIND_WOOD, HP_PART_WOOD_STACK, -18.5f, -4.0f, 0.45f, 1.05f, 0.48f, 0.45f, 132, 94, 54, 0},
    {HP_KIND_WOOD, HP_PART_WOOD_COVER, -18.5f, -4.0f, 0.96f, 1.12f, 0.54f, 0.07f, 96, 68, 40, 0},
    // Gruppe D: Kaminholz Nordhof (-10,13,5), Stapel+Decke
    {HP_KIND_WOOD, HP_PART_WOOD_STACK, -10.0f, 13.5f, 0.45f, 1.05f, 0.48f, 0.45f, 124, 88, 50, 0},
    {HP_KIND_WOOD, HP_PART_WOOD_COVER, -10.0f, 13.5f, 0.96f, 1.12f, 0.54f, 0.07f, 96, 68, 40, 0},
    // Gruppe D: Geraeteschuppen Nordwest (-17,5,9,5), Korpus+Dach
    {HP_KIND_SHED, HP_PART_SHED_BODY, -17.5f, 9.5f, 1.0f, 1.45f, 1.05f, 1.0f, 88, 102, 76, 0},
    {HP_KIND_SHED, HP_PART_SHED_ROOF, -17.5f, 9.5f, 2.07f, 1.60f, 1.20f, 0.08f, 60, 68, 56, 0},
    // Gruppe D: Lueftungshaube Ost-Nord (11,5,5,5) auf dem Dach
    {HP_KIND_ROOF, HP_PART_ROOF_VENT, 11.5f, 5.5f, 7.63f, 0.45f, 0.45f, 0.30f, 168, 172, 176, 0},
    // Gruppe D: Lueftungshaube West-Nord (-12,6,0) auf dem Dach
    {HP_KIND_ROOF, HP_PART_ROOF_VENT, -12.0f, 6.0f, 7.57f, 0.45f, 0.45f, 0.30f, 158, 162, 166, 0},
    // Gruppe D: Antennenmast am Ostrand des Firstes (12,8,0)
    {HP_KIND_ROOF, HP_PART_ROOF_ANTENNA, 12.8f, 0.0f, 8.55f, 0.05f, 0.05f, 1.10f, 120, 124, 128, 0}
};

// Host-Rueckruf (siehe Kopf). ctx wird unveraendert durchgereicht.
typedef int (*HpAddBoxFn)(void *ctx, float cx, float cy, float cz,
                          float hx, float hy, float hz,
                          int r, int g, int b, int glow);

struct HpHost {
    HpAddBoxFn addBox;
    void *ctx;
};

// Laufzustand: gebaute Box-Indizes je Tabelleneintrag (-1 =
// keine Box abgelehnt) plus ehrliche Zaehler fuer Test und
// Diagnose.
struct HpState {
    int built;
    int boxIdx[HP_BOX_COUNT];
    int builtBoxes;
};

static inline int hpBoxCount(void) {
    return HP_BOX_COUNT;
}

// Standort und Masse einer Tabellenbox lesen (1 = ok, 0 = falsch).
static inline int hpBoxDef(int idx, const HpDef **out) {
    if (idx < 0 || idx >= HP_BOX_COUNT) return 0;
    if (out == NULL) return 0;
    *out = &kHpProps[idx];
    return 1;
}

// Zustand nullen (Box-Indizes zuruecksetzen).
static inline void hpReset(HpState *st) {
    int i;
    if (st == NULL) return;
    st->built = 0;
    for (i = 0; i < HP_BOX_COUNT; i++) st->boxIdx[i] = -1;
    st->builtBoxes = 0;
}

// Alle 36 Veredelungs-Boxen einmalig an den Host melden:
// genau ein addBox je Tabelleneintrag, keine Wand-
// kollisionen, kein Tick. Rueckgabe ist die Zahl
// erfolgreich gebuchter Boxen (0 ohne Zustand oder Host).
// Der Host muss VOR dem Spieler-Block aufgerufen werden,
// damit die Boxen statisch im Grid landen.
static inline int hpBuild(HpState *st, HpHost *host) {
    int i;
    int built = 0;
    if (st == NULL) return 0;
    hpReset(st);
    if (host == NULL || host->addBox == NULL) return 0;
    for (i = 0; i < HP_BOX_COUNT; i++) {
        const HpDef *d = &kHpProps[i];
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

#endif // GTA_PS2_GFX_HERO_POLISH_H
