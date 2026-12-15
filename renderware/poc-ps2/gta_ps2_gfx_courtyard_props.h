// Liebevolle LAB-Hof- und Eingangs-Details fuer den allerersten
// Aussenblick beim Verlassen der Halle (Ursprung (0,0) =
// Hallenmittelpunkt, x Ost, y Nord; Haupttuer x = 0 an der
// Suedwand y = -8,15, Tor im Zaun y = -14,5, Hauptweg
// x [-1,8..1,8], Bulli-Start (-6,5,-15,5) Blick +X).
// Reines C++98 (ee-g++ 3.2.3), kein Heap, kein STL: nur eine
// const-Tabelle und Host-Rueckrufe wie bei den Nachtlaternen.
//
// Budget (50-FPS-Garantie): genau 59 statische Boxen (Deckel 64),
// null Wandkollisionen. Weil der Boot-Hook im Weltaufbau VOR dem
// Spieler-Block laeuft, landen alle Boxen im statischen Bereich
// (< playerCpuStart) und damit im gta_far_render-Grid: ab 450 m
// Sichtweite sauber gekegelt, gedistanziert und gecullt, null
// Laufzeit-CPU-Kosten pro Bild (kein Tick, keine Updates).
//
// Bestandteile (59 Boxen):
//   4 Beton-Pflanzkuebel mit Bueschen und bunten Blueten (16):
//     Sockel, Strauch, 2 Blueten-Akzente (Rot/Gelb/Violett).
//     P0 (-4,6,-12,6) und P1 (4,6,-12,6) flankieren die Tuer am
//     Vorplatz, P2 (-9,0,-12,6) und P3 (9,0,-12,6) am Hofrand:
//     eine Reihe von vier Kuebeln vor der suedlichen Hofkante.
//   3 Holz-Parkbaenke mit dunklen Stahlfuessen (12): Sitz warmes
//     Holz 148,96,52, Lehne, 2 Stahlbeine. B0 (-12,4,-9,0) am
//     Westweg-Rand, B1 (13,8,-9,6) oestlich der Synagoge,
//     B2 (-5,6,-20,4) an der Bushaltestelle HESEPE LAB
//     (Haltestelle (0,-16,2) am Torweg, Bank daneben am Wegrand).
//   2 Hof-Schaukasten / Info-Tafeln LAB HESEPE INFO (8): je
//     2 Pfosten, Rahmen (dunkelgruen bzw. gold), helles Blatt.
//     I0 (4,6,-15,9) am Eingangstor, I1 (-12,4,-17,6) beim
//     Bulli-Parkplatz westlich des Stellplatzes.
//   2 Fahrradstaender (8) und 6 rot-weisse Poller (6):
//     Staender S0 (-9,8,-18,4) und S1 (6,8,-19,6) als Rahmen
//     aus Boden- und Oberschiene mit 2 Pfosten; Poller paarweise
//     bei x = +-2,4 entlang des Hauptwegs (y = -16,4/-18,8/-21,2),
//     sauber zwischen Wegkante (1,8) und Torweg-Hecke (3,03).
//   3 dunkle Metall-Laternenmasten mit warmen Koepfen (9):
//     Sockel, Mast, Leuchtkopf (255,206,118, glow) passend zu
//     den Nachtlaternen. L0/L1 (+-13,5,-12,6) an den Hofecken,
//     L2 (2,4,-23,8) am Torweg suedlich des Tores.
//
// Freiraum-Garantien (der _test prueft sie exakt nach): keine
// Box betritt den Tuer-Korridor x [-2..2] (jede Box bleibt mit
// ihrer Kante mindestens 0,31 m ausserhalb, Mitten >= 2,0 m von
// der Tuerachse x = 0), kein Fussabdruck liegt im Bulli-Start-
// Rechteck (Van 4,8 x 2,0 m plus 1,0 m Rand um (-6,5,-15,5)),
// jede Boxenmitte ist mindestens 3,0 m vom Bulli-Spawn (kleinste
// Distanz 3,11 m, westliche Bluete an P0). Alle 59 Boxen liegen im
// Makro-Kern x [-58..58], y [-72..18] und kollidieren mit
// keinem Bestand (Zaun, Hecken, Wege, Parkplatz, Schilder,
// Leuchten, Buesche, Synagoge, LAB-Tor des Wahrzeichen-Baus).
//
// Host-Vertrag wie bei gta_hesepe_night_lamps.h: addBox meldet
// eine achsparallele Box (Mitte cx,cy,cz, Halbmase hx,hy,hz,
// reine Farbe r,g,b, Textur -1, glow 1 = Leuchtflaeche) und
// gibt den stabilen Box-Index zurueck oder -1. Empfohlener
// Adapter: appendCpuBox plus texTop/texSide/glow setzen.
#ifndef GTA_PS2_GFX_COURTYARD_PROPS_H
#define GTA_PS2_GFX_COURTYARD_PROPS_H

#include <stddef.h>

#define CP_TOTAL_BOXES 59
#define CP_MAX_BOXES 64
#define CP_PLANTERS 4
#define CP_BENCHES 3
#define CP_BOARDS 2
#define CP_BIKE_STANDS 2
#define CP_BOLLARDS 6
#define CP_LAMPS 3

// Arten der Tabelle (nur Doku, Zaehlung und Vorschau).
#define CP_KIND_PLANTER 0
#define CP_KIND_BENCH 1
#define CP_KIND_BOARD 2
#define CP_KIND_BIKE 3
#define CP_KIND_BOLLARD 4
#define CP_KIND_LAMP 5

// Teile je Art (part-Feld der Tabelle).
#define CP_PART_PLANTER_BASE 0   // Pflanzkuebel: Betonsockel
#define CP_PART_PLANTER_BUSH 1   // Pflanzkuebel: Strauch
#define CP_PART_PLANTER_BLOOM_A 2 // Pflanzkuebel: Bluete links
#define CP_PART_PLANTER_BLOOM_B 3 // Pflanzkuebel: Bluete rechts
#define CP_PART_BENCH_LEG_L 0    // Bank: Stahlbein links
#define CP_PART_BENCH_LEG_R 1    // Bank: Stahlbein rechts
#define CP_PART_BENCH_SEAT 2     // Bank: Sitzflaeche Holz
#define CP_PART_BENCH_BACK 3     // Bank: Rueckenlehne Holz
#define CP_PART_BOARD_POST_L 0   // Tafel: Pfosten links
#define CP_PART_BOARD_POST_R 1   // Tafel: Pfosten rechts
#define CP_PART_BOARD_FRAME 2    // Tafel: Rahmen
#define CP_PART_BOARD_SHEET 3    // Tafel: helles Aushangblatt
#define CP_PART_BIKE_BASE 0      // Staender: Bodenschiene
#define CP_PART_BIKE_POST_L 1    // Staender: Pfosten links
#define CP_PART_BIKE_POST_R 2    // Staender: Pfosten rechts
#define CP_PART_BIKE_TOP 3       // Staender: Oberschiene
#define CP_PART_BOLLARD 0        // Poller: einziger Koerper
#define CP_PART_LAMP_BASE 0      // Laterne: Sockel
#define CP_PART_LAMP_POLE 1      // Laterne: Mast
#define CP_PART_LAMP_HEAD 2      // Laterne: warmer Kopf glow

struct CpDef {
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

// Die 59 Hof-Props in Baufolge (Meter, Ursprung Hallenmitte).
// Jede Gruppe haelt ihre Bauart-Reihenfolge ein; der _test
// vergleicht diese Tabelle zeilengenau mit dem Kompilat.
static const CpDef kCpProps[CP_TOTAL_BOXES] = {
    // Pflanzkuebel P0 (-4,6,-12,6): Beton, Strauch, Rot+Gelb
    {CP_KIND_PLANTER, CP_PART_PLANTER_BASE, -4.6f, -12.6f, 0.28f, 0.95f, 0.45f, 0.28f, 172, 164, 146, 0},
    {CP_KIND_PLANTER, CP_PART_PLANTER_BUSH, -4.6f, -12.6f, 0.82f, 0.82f, 0.36f, 0.26f, 66, 100, 54, 0},
    {CP_KIND_PLANTER, CP_PART_PLANTER_BLOOM_A, -5.02f, -12.76f, 1.15f, 0.16f, 0.14f, 0.07f, 214, 64, 54, 0},
    {CP_KIND_PLANTER, CP_PART_PLANTER_BLOOM_B, -4.18f, -12.44f, 1.15f, 0.16f, 0.14f, 0.07f, 242, 198, 64, 0},
    // Pflanzkuebel P1 (4,6,-12,6): Beton, Strauch, Violett+Rot
    {CP_KIND_PLANTER, CP_PART_PLANTER_BASE, 4.6f, -12.6f, 0.28f, 0.95f, 0.45f, 0.28f, 172, 164, 146, 0},
    {CP_KIND_PLANTER, CP_PART_PLANTER_BUSH, 4.6f, -12.6f, 0.82f, 0.82f, 0.36f, 0.26f, 74, 108, 58, 0},
    {CP_KIND_PLANTER, CP_PART_PLANTER_BLOOM_A, 4.18f, -12.76f, 1.15f, 0.16f, 0.14f, 0.07f, 152, 98, 204, 0},
    {CP_KIND_PLANTER, CP_PART_PLANTER_BLOOM_B, 5.02f, -12.44f, 1.15f, 0.16f, 0.14f, 0.07f, 214, 64, 54, 0},
    // Pflanzkuebel P2 (-9,0,-12,6): Beton, Strauch, Gelb+Violett
    {CP_KIND_PLANTER, CP_PART_PLANTER_BASE, -9.0f, -12.6f, 0.28f, 0.95f, 0.45f, 0.28f, 172, 164, 146, 0},
    {CP_KIND_PLANTER, CP_PART_PLANTER_BUSH, -9.0f, -12.6f, 0.82f, 0.82f, 0.36f, 0.26f, 60, 94, 50, 0},
    {CP_KIND_PLANTER, CP_PART_PLANTER_BLOOM_A, -9.42f, -12.76f, 1.15f, 0.16f, 0.14f, 0.07f, 242, 198, 64, 0},
    {CP_KIND_PLANTER, CP_PART_PLANTER_BLOOM_B, -8.58f, -12.44f, 1.15f, 0.16f, 0.14f, 0.07f, 152, 98, 204, 0},
    // Pflanzkuebel P3 (9,0,-12,6): Beton, Strauch, Rot+Violett
    {CP_KIND_PLANTER, CP_PART_PLANTER_BASE, 9.0f, -12.6f, 0.28f, 0.95f, 0.45f, 0.28f, 172, 164, 146, 0},
    {CP_KIND_PLANTER, CP_PART_PLANTER_BUSH, 9.0f, -12.6f, 0.82f, 0.82f, 0.36f, 0.26f, 70, 104, 56, 0},
    {CP_KIND_PLANTER, CP_PART_PLANTER_BLOOM_A, 8.58f, -12.76f, 1.15f, 0.16f, 0.14f, 0.07f, 214, 64, 54, 0},
    {CP_KIND_PLANTER, CP_PART_PLANTER_BLOOM_B, 9.42f, -12.44f, 1.15f, 0.16f, 0.14f, 0.07f, 152, 98, 204, 0},
    // Bank B0 (-12,4,-9,0): Stahlbeine, Sitz 148,96,52, Lehne
    {CP_KIND_BENCH, CP_PART_BENCH_LEG_L, -13.25f, -9.0f, 0.22f, 0.07f, 0.26f, 0.22f, 52, 54, 58, 0},
    {CP_KIND_BENCH, CP_PART_BENCH_LEG_R, -11.55f, -9.0f, 0.22f, 0.07f, 0.26f, 0.22f, 52, 54, 58, 0},
    {CP_KIND_BENCH, CP_PART_BENCH_SEAT, -12.4f, -9.0f, 0.48f, 1.10f, 0.28f, 0.05f, 148, 96, 52, 0},
    {CP_KIND_BENCH, CP_PART_BENCH_BACK, -12.4f, -8.7f, 0.78f, 1.10f, 0.06f, 0.30f, 134, 86, 46, 0},
    // Bank B1 (13,8,-9,6): oestlich der Synagoge, gleiche Bauart
    {CP_KIND_BENCH, CP_PART_BENCH_LEG_L, 12.95f, -9.6f, 0.22f, 0.07f, 0.26f, 0.22f, 52, 54, 58, 0},
    {CP_KIND_BENCH, CP_PART_BENCH_LEG_R, 14.65f, -9.6f, 0.22f, 0.07f, 0.26f, 0.22f, 52, 54, 58, 0},
    {CP_KIND_BENCH, CP_PART_BENCH_SEAT, 13.8f, -9.6f, 0.48f, 1.10f, 0.28f, 0.05f, 148, 96, 52, 0},
    {CP_KIND_BENCH, CP_PART_BENCH_BACK, 13.8f, -9.3f, 0.78f, 1.10f, 0.06f, 0.30f, 134, 86, 46, 0},
    // Bank B2 (-5,6,-20,4): an der Haltestelle HESEPE LAB
    {CP_KIND_BENCH, CP_PART_BENCH_LEG_L, -6.45f, -20.4f, 0.22f, 0.07f, 0.26f, 0.22f, 52, 54, 58, 0},
    {CP_KIND_BENCH, CP_PART_BENCH_LEG_R, -4.75f, -20.4f, 0.22f, 0.07f, 0.26f, 0.22f, 52, 54, 58, 0},
    {CP_KIND_BENCH, CP_PART_BENCH_SEAT, -5.6f, -20.4f, 0.48f, 1.10f, 0.28f, 0.05f, 148, 96, 52, 0},
    {CP_KIND_BENCH, CP_PART_BENCH_BACK, -5.6f, -20.1f, 0.78f, 1.10f, 0.06f, 0.30f, 134, 86, 46, 0},
    // Info-Tafel I0 (4,6,-15,9): dunkelgruener Rahmen am Tor
    {CP_KIND_BOARD, CP_PART_BOARD_POST_L, 3.9f, -15.9f, 0.85f, 0.06f, 0.06f, 0.85f, 48, 52, 50, 0},
    {CP_KIND_BOARD, CP_PART_BOARD_POST_R, 5.3f, -15.9f, 0.85f, 0.06f, 0.06f, 0.85f, 48, 52, 50, 0},
    {CP_KIND_BOARD, CP_PART_BOARD_FRAME, 4.6f, -15.9f, 1.42f, 0.88f, 0.07f, 0.42f, 26, 72, 48, 0},
    {CP_KIND_BOARD, CP_PART_BOARD_SHEET, 4.6f, -15.96f, 1.42f, 0.74f, 0.03f, 0.34f, 240, 234, 216, 0},
    // Info-Tafel I1 (-12,4,-17,6): goldener Rahmen am Bulli-Platz
    {CP_KIND_BOARD, CP_PART_BOARD_POST_L, -13.1f, -17.6f, 0.85f, 0.06f, 0.06f, 0.85f, 48, 52, 50, 0},
    {CP_KIND_BOARD, CP_PART_BOARD_POST_R, -11.7f, -17.6f, 0.85f, 0.06f, 0.06f, 0.85f, 48, 52, 50, 0},
    {CP_KIND_BOARD, CP_PART_BOARD_FRAME, -12.4f, -17.6f, 1.42f, 0.88f, 0.07f, 0.42f, 156, 120, 54, 0},
    {CP_KIND_BOARD, CP_PART_BOARD_SHEET, -12.4f, -17.66f, 1.42f, 0.74f, 0.03f, 0.34f, 240, 234, 216, 0},
    // Fahrradstaender S0 (-9,8,-18,4): Rahmen aus Schienen
    {CP_KIND_BIKE, CP_PART_BIKE_BASE, -9.8f, -18.4f, 0.07f, 1.00f, 0.30f, 0.07f, 60, 66, 72, 0},
    {CP_KIND_BIKE, CP_PART_BIKE_POST_L, -10.65f, -18.4f, 0.45f, 0.05f, 0.05f, 0.38f, 60, 66, 72, 0},
    {CP_KIND_BIKE, CP_PART_BIKE_POST_R, -8.95f, -18.4f, 0.45f, 0.05f, 0.05f, 0.38f, 60, 66, 72, 0},
    {CP_KIND_BIKE, CP_PART_BIKE_TOP, -9.8f, -18.4f, 0.85f, 1.00f, 0.05f, 0.05f, 60, 66, 72, 0},
    // Fahrradstaender S1 (6,8,-19,6): Rahmen aus Schienen
    {CP_KIND_BIKE, CP_PART_BIKE_BASE, 6.8f, -19.6f, 0.07f, 1.00f, 0.30f, 0.07f, 60, 66, 72, 0},
    {CP_KIND_BIKE, CP_PART_BIKE_POST_L, 5.95f, -19.6f, 0.45f, 0.05f, 0.05f, 0.38f, 60, 66, 72, 0},
    {CP_KIND_BIKE, CP_PART_BIKE_POST_R, 7.65f, -19.6f, 0.45f, 0.05f, 0.05f, 0.38f, 60, 66, 72, 0},
    {CP_KIND_BIKE, CP_PART_BIKE_TOP, 6.8f, -19.6f, 0.85f, 1.00f, 0.05f, 0.05f, 60, 66, 72, 0},
    // Poller am Hauptweg-Rand bei x = +-2,4 (rot/weiss im Wechsel)
    {CP_KIND_BOLLARD, CP_PART_BOLLARD, -2.4f, -16.4f, 0.40f, 0.09f, 0.09f, 0.40f, 202, 44, 40, 0},
    {CP_KIND_BOLLARD, CP_PART_BOLLARD, 2.4f, -16.4f, 0.40f, 0.09f, 0.09f, 0.40f, 240, 238, 230, 0},
    {CP_KIND_BOLLARD, CP_PART_BOLLARD, -2.4f, -18.8f, 0.40f, 0.09f, 0.09f, 0.40f, 240, 238, 230, 0},
    {CP_KIND_BOLLARD, CP_PART_BOLLARD, 2.4f, -18.8f, 0.40f, 0.09f, 0.09f, 0.40f, 202, 44, 40, 0},
    {CP_KIND_BOLLARD, CP_PART_BOLLARD, -2.4f, -21.2f, 0.40f, 0.09f, 0.09f, 0.40f, 202, 44, 40, 0},
    {CP_KIND_BOLLARD, CP_PART_BOLLARD, 2.4f, -21.2f, 0.40f, 0.09f, 0.09f, 0.40f, 240, 238, 230, 0},
    // Laterne L0 (-13,5,-12,6): Sockel, Mast, warmer Kopf
    {CP_KIND_LAMP, CP_PART_LAMP_BASE, -13.5f, -12.6f, 0.25f, 0.22f, 0.22f, 0.25f, 44, 46, 48, 0},
    {CP_KIND_LAMP, CP_PART_LAMP_POLE, -13.5f, -12.6f, 1.65f, 0.07f, 0.07f, 1.40f, 44, 46, 48, 0},
    {CP_KIND_LAMP, CP_PART_LAMP_HEAD, -13.5f, -12.6f, 3.22f, 0.26f, 0.26f, 0.17f, 255, 206, 118, 1},
    // Laterne L1 (13,5,-12,6): Sockel, Mast, warmer Kopf
    {CP_KIND_LAMP, CP_PART_LAMP_BASE, 13.5f, -12.6f, 0.25f, 0.22f, 0.22f, 0.25f, 44, 46, 48, 0},
    {CP_KIND_LAMP, CP_PART_LAMP_POLE, 13.5f, -12.6f, 1.65f, 0.07f, 0.07f, 1.40f, 44, 46, 48, 0},
    {CP_KIND_LAMP, CP_PART_LAMP_HEAD, 13.5f, -12.6f, 3.22f, 0.26f, 0.26f, 0.17f, 255, 206, 118, 1},
    // Laterne L2 (2,4,-23,8): am Torweg suedlich des Tores
    {CP_KIND_LAMP, CP_PART_LAMP_BASE, 2.4f, -23.8f, 0.25f, 0.22f, 0.22f, 0.25f, 44, 46, 48, 0},
    {CP_KIND_LAMP, CP_PART_LAMP_POLE, 2.4f, -23.8f, 1.65f, 0.07f, 0.07f, 1.40f, 44, 46, 48, 0},
    {CP_KIND_LAMP, CP_PART_LAMP_HEAD, 2.4f, -23.8f, 3.22f, 0.26f, 0.26f, 0.17f, 255, 206, 118, 1}
};

// Host-Rueckruf (siehe Kopf). ctx wird unveraendert durchgereicht.
typedef int (*CpAddBoxFn)(void *ctx, float cx, float cy, float cz,
                          float hx, float hy, float hz,
                          int r, int g, int b, int glow);

struct CpHost {
    CpAddBoxFn addBox;
    void *ctx;
};

// Laufzustand: gebaute Box-Indizes je Tabelleneintrag (-1 = keine
// Box abgelehnt) plus ehrliche Zaehler fuer Test und Diagnose.
struct CpState {
    int built;
    int boxIdx[CP_TOTAL_BOXES];
    int builtBoxes;
};

static inline int cpBoxCount(void) {
    return CP_TOTAL_BOXES;
}

// Standort und Masse einer Tabellenbox lesen (1 = ok, 0 = falsch).
static inline int cpBoxDef(int idx, const CpDef **out) {
    if (idx < 0 || idx >= CP_TOTAL_BOXES) return 0;
    if (out == NULL) return 0;
    *out = &kCpProps[idx];
    return 1;
}

// Zustand nullen (Box-Indizes zuruecksetzen).
static void cpReset(CpState *st) {
    int i;
    if (st == NULL) return;
    st->built = 0;
    for (i = 0; i < CP_TOTAL_BOXES; i++) st->boxIdx[i] = -1;
    st->builtBoxes = 0;
}

// Alle 59 Hof-Props einmalig an den Host melden: genau ein
// addBox je Tabelleneintrag, keine Wandkollisionen, kein Tick.
// Rueckgabe ist die Zahl erfolgreich gebuchter Boxen (0 ohne
// Zustand oder Host). Der Host muss VOR dem Spieler-Block
// aufgerufen werden, damit die Boxen statisch im Grid landen.
static int cpBuild(CpState *st, CpHost *host) {
    int i;
    int built = 0;
    if (st == NULL) return 0;
    cpReset(st);
    if (host == NULL || host->addBox == NULL) return 0;
    for (i = 0; i < CP_TOTAL_BOXES; i++) {
        const CpDef *d = &kCpProps[i];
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

#endif // GTA_PS2_GFX_COURTYARD_PROPS_H

