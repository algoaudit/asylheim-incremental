// Schulhof, Sportplatz und Altglas-Insel fuer Hesepe
// (PS2 AAA Grafik-Pfeiler 38): Basketballfeld mit echten
// 3,05-m-Koerben neben der 7,2-m-Schule, 7,80-m-Fahnenmast
// mit Niedersachsen-Banner, ueberdachter Fahrrad-Unterstand
// und Pausenbaenke am Schulvorplatz, ueberdachte Tribuehne
// (Dach 2,95..3,15 m) mit Spielstand-Tafel am Sportplatz
// beim Sportheim sowie drei 1,85-m-Altglas-Iglus, ein
// Altpapier-Container und ein gelber Postbriefkasten am
// LAB-Parkrand (Ursprung (0,0) = Hallenmittelpunkt, x Ost,
// y Nord; Schule (Grundschule Hesepe) Mitte (-47,-22,5),
// 11,0 x 8,0 m, Wandhoehe 7,2 m, Tuerwand Sued y = -26,5,
// Sportheim Mitte (83,-24,5)). Spielerhoehe 1,75 m.
// Reines C++98 (ee-g++ 3.2.3), kein Heap, kein STL, keine
// Laufzeit-Trig: nur eine const-Tabelle und Host-Rueckrufe.
//
// Budget (50-FPS-Garantie): genau 46 statische Boxen
// (P38_BOX_COUNT = 46), 0 neue Wandkollisionen. Der Boot-
// Hook laeuft im Weltaufbau VOR dem Spieler-Block, also
// landen alle Boxen im statischen Bereich (< playerCpuStart)
// im gta_far_render-Grid: 0 Laufzeit-CPU-Kosten pro Bild,
// kein Tick, keine Updates, keine neuen Texturen im VRAM.
//
// Bestandteile (46 Boxen):
//   Gruppe A (10): Basketballfeld auf der freien Gruen-
//     flaeche noerdlich der Ringstrasse gegenueber der
//     Schule (Asphaltplatte 16,0 x 9,0 m, Mittellinie) mit
//     zwei Stahl-Korbmasten: weisses Brett (z 2,90..3,95 m,
//     Oberkante 3,95 m ueber Fussboden), oranger Ring
//     (Mitte z = 3,05 m, echte Korbhoehe) und weisser
//     Netz-Block darunter. Feldmitte (-52,-2); die
//     Ringstrasse (Hand-Achse y = -16,5) bleibt mit der
//     Feld-Suedkante y = -6,5 um 10,0 m frei, die Schul-
//     tuer (-47,-26,5) um rund 20 m.
//   Gruppe B (12): Schulvorplatz suedlich der Schule
//     (zwischen Tuerwand y = -26,5 und Hecke y = -28,75):
//     weisser Fahnenmast 0..7,80 m mit Banner (Mitte
//     z = 6,80 m, z 6,20..7,40 m) auf Betonfuss westlich
//     der Tuerachse (Tuerkorridor x [-48..-46] bleibt
//     frei); ueberdachter Fahrrad-Unterstand (Metall-
//     Glasdach Oberkante 2,55 m) im West-Schlitz
//     zwischen Schule (Westwand x = -52,5) und Haus an
//     (-60,-24,5) (Ostwand x = -56): Dach, 2 Stahl-
//     pfosten, Rueckwand, 3 Fahrradbuegel; dazu zwei
//     Holz-Pausenbaenke im Vorhof westlich und
//     oestlich der Tuerachse.
//   Gruppe C (14): ueberdachte Zuschauertribuehne auf
//     der freien Sport-Gruenflaeche nordostseits des
//     Sportheims (Mitte der Anlage (83,-3,1)): drei
//     gestufte Sitzreihen (Holz/Beton, bis 1,40 m),
//     Rueckwand, 4 Stahl-Stuetzen, schraeges Dach als
//     flache Platte (z 2,95..3,15 m, Dachhoehe 3,10 m)
//     mit Unterzug, Ost-Seitenwindschutz und kleine
//     leuchtende Spielstand-Tafel (glow = 1, Anzeige
//     HESEPE 2 : 1) auf zwei Pfosten oestlich der
//     Tribuehne. Die Ringstrasse (y = -16,5) und das
//     Sportheim bleiben mindestens 11 m entfernt.
//   Gruppe D (10): deutsche Altglas- und Altpapier-
//     Insel am Westrand des LAB-Parkplatzes (x -26..-14
//     bleibt als Parkflaeche markiert, die Insel steht
//     auf dessen Nordrand bei y = -10,8): drei 1,85 m
//     hohe Recycling-Iglus (Weissglas westlich,
//     Gruenglas Mitte, Braunglas oestlich, je mit
//     dunklem Einwurf-Block an der Suedseite), ein
//     blauer Altpapier-Container (Korpus + Deckel) und
//     ein klassischer gelber Postbriefkasten auf
//     Stahlfuss (Gesamthoehe 1,45 m). Die Hand-Ring-
//     strasse y = -16,5 bleibt mit jeder Ecke
//     mindestens 4,68 m entfernt, die Hauptstrasse
//     (y = -32) mehr als 20 m.
//
// Freiraum-Garantien (der _test prueft sie exakt nach):
// alle 46 Mitten und Ecken halten mindestens 4,5 m zu
// allen 154 echten Wegsegmenten aus hesepe_real_data.h,
// die Tribuehne (Gruppe C) mindestens 6,0 m; keine Box
// steht in der LAB-Halle, in der Bulli-Flaeche, in der
// Schul-Tuerachse oder in einem der 219 echten
// Gebaeude-Grundrisse; der Schulhof-Zaun, die Hecken
// und die Bestands-Baenke am Vorplatz bleiben frei.
//
// Host-Vertrag wie bei gta_ps2_gfx_streetlife_p19.h:
// addBox meldet eine achsparallele Box (Mitte cx,cy,cz,
// Halbmase hx,hy,hz, Textur texId wie TEX_* in
// main_ps2.cpp, reine Farbe r,g,b, glow 1 = Leucht-
// flaeche) und gibt den stabilen Box-Index zurueck oder
// -1. Empfohlener Adapter: appendCpuBox plus
// texTop/texSide/glow setzen. Alle 46 Boxen sind
// achsparallele Literale (0 Laufzeit-Trig).
#ifndef GTA_PS2_GFX_SCHOOLYARD_P38_H
#define GTA_PS2_GFX_SCHOOLYARD_P38_H

#include <stddef.h>

#define P38_BOX_COUNT 46
#define P38_COURT_BOXES 10
#define P38_YARD_BOXES 12
#define P38_STAND_BOXES 14
#define P38_RECYCLE_BOXES 10

// Arten der Tabelle (nur Doku, Zaehlung und Vorschau).
#define P38_KIND_COURT 0
#define P38_KIND_YARD 1
#define P38_KIND_STAND 2
#define P38_KIND_RECYCLE 3

// Teile je Art (part-Feld der Tabelle).
#define P38_PART_SLAB 0        // Feld: Asphaltplatte
#define P38_PART_CENTER 1      // Feld: Mittellinie
#define P38_PART_HOOP_POST 2   // Korb: Stahlmast
#define P38_PART_HOOP_BOARD 3  // Korb: weisses Brett
#define P38_PART_HOOP_RING 4   // Korb: oranger Ring
#define P38_PART_HOOP_NET 5    // Korb: weisser Netz-Block
#define P38_PART_FLAG_POLE 0   // Fahne: Mast
#define P38_PART_FLAG_BANNER 1 // Fahne: Banner
#define P38_PART_FLAG_BASE 2   // Fahne: Betonfuss
#define P38_PART_SHEL_ROOF 3   // Unterstand: Dach
#define P38_PART_SHEL_POST 4   // Unterstand: Stahlpfosten
#define P38_PART_SHEL_BACK 5   // Unterstand: Rueckwand
#define P38_PART_BIKE_RACK 6   // Unterstand: Fahrradbuegel
#define P38_PART_BENCH 7       // Pausenbank: Holzblock
#define P38_PART_ROW 0         // Tribuehne: Sitzreihe
#define P38_PART_SUPPORT 1     // Tribuehne: Stahl-Stuetze
#define P38_PART_ROOF 2        // Tribuehne: Dachplatte
#define P38_PART_BEAM 3        // Tribuehne: Dachunterzug
#define P38_PART_BACKWALL 4    // Tribuehne: Rueckwand
#define P38_PART_WINDBREAK 5   // Tribuehne: Seitenwindschutz
#define P38_PART_SCORE_PANEL 6 // Anzeigetafel: leuchtende Tafel
#define P38_PART_SCORE_POST 7  // Anzeigetafel: Pfosten
#define P38_PART_IGLOO 0       // Insel: Glas-Iglu-Korpus
#define P38_PART_IGLOO_SLOT 1  // Insel: Einwurf-Block
#define P38_PART_PAPER_BODY 2  // Insel: Altpapier-Korpus
#define P38_PART_PAPER_LID 3   // Insel: Altpapier-Deckel
#define P38_PART_MAIL_POST 4   // Insel: Briefkasten-Fuss
#define P38_PART_MAIL_BODY 5   // Insel: gelber Briefkasten

// Texturen wie TEX_* in main_ps2.cpp (0 Stein, 2 Asphalt,
// 3 Holz, 9 Metall, -1 flach).
#define P38_TEX_STONE 0
#define P38_TEX_ASPHALT 2
#define P38_TEX_WOOD 3
#define P38_TEX_METAL 9
#define P38_TEX_FLAT (-1)

struct P38Def {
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

// Die 46 Schulhof-/Sportplatz-Boxen in Baufolge (Meter,
// Ursprung Hallenmitte). Der _test vergleicht diese
// Tabelle zeilengenau mit dem Kompilat.
static const P38Def kP38Schoolyard[P38_BOX_COUNT] = {
    // Gruppe A: Basketballfeld Nordhof (-52,-2), Platte
    {P38_KIND_COURT, P38_PART_SLAB, -52.0f, -2.0f, 0.03f, 8.0f, 4.5f, 0.03f, 72, 74, 78, P38_TEX_ASPHALT, 0},
    {P38_KIND_COURT, P38_PART_CENTER, -52.0f, -2.0f, 0.08f, 0.07f, 4.5f, 0.02f, 235, 235, 230, P38_TEX_FLAT, 0},
    // Gruppe A: Westkorb (Mast x=-59, Brett 2,90..3,95,
    // Ring Mitte z=3,05, Netz darunter)
    {P38_KIND_COURT, P38_PART_HOOP_POST, -59.0f, -2.0f, 1.45f, 0.09f, 0.09f, 1.45f, 92, 96, 100, P38_TEX_METAL, 0},
    {P38_KIND_COURT, P38_PART_HOOP_BOARD, -58.9f, -2.0f, 3.425f, 0.25f, 0.9f, 0.525f, 238, 240, 236, P38_TEX_FLAT, 0},
    {P38_KIND_COURT, P38_PART_HOOP_RING, -58.45f, -2.0f, 3.05f, 0.24f, 0.24f, 0.035f, 230, 110, 30, P38_TEX_FLAT, 0},
    {P38_KIND_COURT, P38_PART_HOOP_NET, -58.45f, -2.0f, 2.79f, 0.17f, 0.17f, 0.23f, 220, 220, 215, P38_TEX_FLAT, 0},
    // Gruppe A: Ostkorb (Mast x=-45, gespiegelt)
    {P38_KIND_COURT, P38_PART_HOOP_POST, -45.0f, -2.0f, 1.45f, 0.09f, 0.09f, 1.45f, 92, 96, 100, P38_TEX_METAL, 0},
    {P38_KIND_COURT, P38_PART_HOOP_BOARD, -45.1f, -2.0f, 3.425f, 0.25f, 0.9f, 0.525f, 238, 240, 236, P38_TEX_FLAT, 0},
    {P38_KIND_COURT, P38_PART_HOOP_RING, -45.55f, -2.0f, 3.05f, 0.24f, 0.24f, 0.035f, 230, 110, 30, P38_TEX_FLAT, 0},
    {P38_KIND_COURT, P38_PART_HOOP_NET, -45.55f, -2.0f, 2.79f, 0.17f, 0.17f, 0.23f, 220, 220, 215, P38_TEX_FLAT, 0},
    // Gruppe B: Fahnenmast Schulvorplatz (-51,8,-27,35),
    // Mast 0..7,80 m, Banner z 6,20..7,40 m nach Sued
    {P38_KIND_YARD, P38_PART_FLAG_POLE, -51.8f, -27.35f, 3.9f, 0.07f, 0.07f, 3.9f, 225, 228, 230, P38_TEX_METAL, 0},
    {P38_KIND_YARD, P38_PART_FLAG_BANNER, -51.8f, -28.15f, 6.8f, 0.05f, 0.8f, 0.6f, 228, 230, 232, P38_TEX_FLAT, 0},
    {P38_KIND_YARD, P38_PART_FLAG_BASE, -51.8f, -27.35f, 0.15f, 0.28f, 0.28f, 0.15f, 150, 152, 148, P38_TEX_STONE, 0},
    // Gruppe B: Fahrrad-Unterstand West-Schlitz
    // (-54,2,-22), Dach Oberkante 2,55 m, Laengsachse y
    {P38_KIND_YARD, P38_PART_SHEL_ROOF, -54.2f, -22.0f, 2.475f, 0.95f, 2.3f, 0.075f, 150, 180, 195, P38_TEX_METAL, 0},
    {P38_KIND_YARD, P38_PART_SHEL_POST, -54.2f, -23.9f, 1.2f, 0.07f, 0.07f, 1.2f, 92, 96, 100, P38_TEX_METAL, 0},
    {P38_KIND_YARD, P38_PART_SHEL_POST, -54.2f, -20.1f, 1.2f, 0.07f, 0.07f, 1.2f, 92, 96, 100, P38_TEX_METAL, 0},
    {P38_KIND_YARD, P38_PART_SHEL_BACK, -55.05f, -22.0f, 1.45f, 0.05f, 2.3f, 0.85f, 170, 200, 210, P38_TEX_METAL, 0},
    {P38_KIND_YARD, P38_PART_BIKE_RACK, -54.2f, -23.2f, 0.4f, 0.55f, 0.06f, 0.4f, 120, 124, 128, P38_TEX_METAL, 0},
    {P38_KIND_YARD, P38_PART_BIKE_RACK, -54.2f, -22.0f, 0.4f, 0.55f, 0.06f, 0.4f, 120, 124, 128, P38_TEX_METAL, 0},
    {P38_KIND_YARD, P38_PART_BIKE_RACK, -54.2f, -20.8f, 0.4f, 0.55f, 0.06f, 0.4f, 120, 124, 128, P38_TEX_METAL, 0},
    // Gruppe B: Pausenbaenke Vorhof West und Ost
    {P38_KIND_YARD, P38_PART_BENCH, -53.2f, -27.6f, 0.22f, 0.95f, 0.28f, 0.22f, 140, 110, 70, P38_TEX_WOOD, 0},
    {P38_KIND_YARD, P38_PART_BENCH, -41.9f, -27.6f, 0.22f, 0.95f, 0.28f, 0.22f, 140, 110, 70, P38_TEX_WOOD, 0},
    // Gruppe C: Tribuehne Sportplatz (83,-3,1), Reihen
    // von Sued (niedrig) nach Nord (hoch), Dach
    // z 2,95..3,15 m auf 4 Stahl-Stuetzen
    {P38_KIND_STAND, P38_PART_ROW, 83.0f, -4.6f, 0.25f, 6.0f, 0.5f, 0.25f, 150, 152, 148, P38_TEX_STONE, 0},
    {P38_KIND_STAND, P38_PART_ROW, 83.0f, -3.6f, 0.475f, 6.0f, 0.5f, 0.475f, 140, 118, 84, P38_TEX_WOOD, 0},
    {P38_KIND_STAND, P38_PART_ROW, 83.0f, -2.6f, 0.7f, 6.0f, 0.5f, 0.7f, 150, 152, 148, P38_TEX_STONE, 0},
    {P38_KIND_STAND, P38_PART_SUPPORT, 77.5f, -4.9f, 1.475f, 0.09f, 0.09f, 1.475f, 92, 96, 100, P38_TEX_METAL, 0},
    {P38_KIND_STAND, P38_PART_SUPPORT, 88.5f, -4.9f, 1.475f, 0.09f, 0.09f, 1.475f, 92, 96, 100, P38_TEX_METAL, 0},
    {P38_KIND_STAND, P38_PART_SUPPORT, 77.5f, -1.6f, 1.475f, 0.09f, 0.09f, 1.475f, 92, 96, 100, P38_TEX_METAL, 0},
    {P38_KIND_STAND, P38_PART_SUPPORT, 88.5f, -1.6f, 1.475f, 0.09f, 0.09f, 1.475f, 92, 96, 100, P38_TEX_METAL, 0},
    {P38_KIND_STAND, P38_PART_ROOF, 83.0f, -3.1f, 3.05f, 6.2f, 2.2f, 0.1f, 70, 76, 88, P38_TEX_METAL, 0},
    {P38_KIND_STAND, P38_PART_BEAM, 83.0f, -1.6f, 2.85f, 6.1f, 0.12f, 0.1f, 92, 96, 100, P38_TEX_METAL, 0},
    {P38_KIND_STAND, P38_PART_BACKWALL, 83.0f, -2.0f, 1.95f, 6.0f, 0.08f, 0.95f, 120, 124, 118, P38_TEX_STONE, 0},
    {P38_KIND_STAND, P38_PART_WINDBREAK, 89.0f, -3.6f, 1.35f, 0.08f, 1.7f, 0.85f, 140, 160, 170, P38_TEX_METAL, 0},
    // Gruppe C: Spielstand-Tafel (glow) ostseits,
    // Anzeige HESEPE 2 : 1, Tafel z 1,50..2,90 m
    {P38_KIND_STAND, P38_PART_SCORE_PANEL, 92.5f, -4.5f, 2.2f, 0.15f, 1.6f, 0.7f, 30, 36, 48, P38_TEX_FLAT, 1},
    {P38_KIND_STAND, P38_PART_SCORE_POST, 92.5f, -5.2f, 0.75f, 0.09f, 0.09f, 0.75f, 92, 96, 100, P38_TEX_METAL, 0},
    {P38_KIND_STAND, P38_PART_SCORE_POST, 92.5f, -3.8f, 0.75f, 0.09f, 0.09f, 0.75f, 92, 96, 100, P38_TEX_METAL, 0},
    // Gruppe D: Altglas-Iglus LAB-West (Weiss, Gruen,
    // Braun von West nach Ost, je 1,85 m hoch) mit
    // Einwurf-Bloecken an der Suedseite
    {P38_KIND_RECYCLE, P38_PART_IGLOO, -24.0f, -10.8f, 0.925f, 0.95f, 0.75f, 0.925f, 235, 235, 230, P38_TEX_METAL, 0},
    {P38_KIND_RECYCLE, P38_PART_IGLOO_SLOT, -24.0f, -11.65f, 1.25f, 0.35f, 0.1f, 0.3f, 25, 28, 26, P38_TEX_FLAT, 0},
    {P38_KIND_RECYCLE, P38_PART_IGLOO, -21.8f, -10.8f, 0.925f, 0.95f, 0.75f, 0.925f, 44, 106, 62, P38_TEX_METAL, 0},
    {P38_KIND_RECYCLE, P38_PART_IGLOO_SLOT, -21.8f, -11.65f, 1.25f, 0.35f, 0.1f, 0.3f, 25, 28, 26, P38_TEX_FLAT, 0},
    {P38_KIND_RECYCLE, P38_PART_IGLOO, -19.6f, -10.8f, 0.925f, 0.95f, 0.75f, 0.925f, 122, 84, 48, P38_TEX_METAL, 0},
    {P38_KIND_RECYCLE, P38_PART_IGLOO_SLOT, -19.6f, -11.65f, 1.25f, 0.35f, 0.1f, 0.3f, 25, 28, 26, P38_TEX_FLAT, 0},
    // Gruppe D: Altpapier-Container blau und gelber
    // Postbriefkasten auf Stahlfuss (gesamt 1,45 m)
    {P38_KIND_RECYCLE, P38_PART_PAPER_BODY, -17.0f, -11.1f, 0.55f, 0.75f, 0.65f, 0.55f, 30, 80, 180, P38_TEX_METAL, 0},
    {P38_KIND_RECYCLE, P38_PART_PAPER_LID, -17.0f, -11.1f, 1.16f, 0.82f, 0.72f, 0.06f, 22, 60, 140, P38_TEX_METAL, 0},
    {P38_KIND_RECYCLE, P38_PART_MAIL_POST, -15.9f, -10.8f, 0.45f, 0.07f, 0.07f, 0.45f, 92, 96, 100, P38_TEX_METAL, 0},
    {P38_KIND_RECYCLE, P38_PART_MAIL_BODY, -15.9f, -10.8f, 1.175f, 0.32f, 0.26f, 0.275f, 246, 204, 24, P38_TEX_METAL, 0},
};

// Host-Rueckruf (siehe Kopf). ctx wird unveraendert durchgereicht.
typedef int (*P38AddBoxFn)(void *ctx, float cx, float cy, float cz,
                           float hx, float hy, float hz,
                           int texId, int r, int g, int b, int glow);

struct P38Host {
    P38AddBoxFn addBox;
    void *ctx;
};

// Laufzustand: gebaute Box-Indizes je Tabelleneintrag (-1 =
// keine Box abgelehnt) plus ehrliche Zaehler fuer Test und
// Diagnose.
struct P38State {
    int built;
    int boxIdx[P38_BOX_COUNT];
    int builtBoxes;
};

static inline int p38BoxCount(void) {
    return P38_BOX_COUNT;
}

// Standort und Masse einer Tabellenbox lesen (1 = ok, 0 = falsch).
static inline int p38BoxDef(int idx, const P38Def **out) {
    if (idx < 0 || idx >= P38_BOX_COUNT) return 0;
    if (out == NULL) return 0;
    *out = &kP38Schoolyard[idx];
    return 1;
}

// Zustand nullen (Box-Indizes zuruecksetzen).
static inline void p38Reset(P38State *st) {
    int i;
    if (st == NULL) return;
    st->built = 0;
    for (i = 0; i < P38_BOX_COUNT; i++) st->boxIdx[i] = -1;
    st->builtBoxes = 0;
}

// Alle 46 Schulhof-/Sportplatz-Boxen einmalig an den Host
// melden: genau ein addBox je Tabelleneintrag, keine Wand-
// kollisionen, kein Tick. Rueckgabe ist die Zahl
// erfolgreich gebuchter Boxen (0 ohne Zustand oder Host).
// Der Host muss VOR dem Spieler-Block aufgerufen werden,
// damit die Boxen statisch im Grid landen.
static inline int p38Build(P38State *st, P38Host *host) {
    int i;
    int built = 0;
    if (st == NULL) return 0;
    p38Reset(st);
    if (host == NULL || host->addBox == NULL) return 0;
    for (i = 0; i < P38_BOX_COUNT; i++) {
        const P38Def *d = &kP38Schoolyard[i];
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

#endif // GTA_PS2_GFX_SCHOOLYARD_P38_H
