// Sportheim-Terrassenpergola mit Pokalvitrine, zwei
// beleuchtete E-Auto-Schnellladesaeulen im Gewerbegebiet,
// historisches Sandstein-Flurkreuz und drei beleuchtete
// Digital-Bus-Abfahrtsstelen (PS2 AAA Grafik-Pfeiler 50,
// echter 1:1-Massstab; Spieler 1,75 m, Bulli 2,15 m;
// Ursprung (0,0) = Hallenmittelpunkt, x Ost, y Nord).
// Reines C++98 (ee-g++ 3.2.3), kein Heap, kein STL, keine
// Laufzeit-Trig: nur eine const-Tabelle und Host-Rueckrufe.
//
// Budget (50-FPS-Garantie): genau 46 statische Boxen
// (P50_BOX_COUNT = 46), 0 neue Wandkollisionen. Der Boot-
// Hook laeuft im Weltaufbau VOR dem Spieler-Block, also
// landen alle Boxen im statischen Bereich (< playerCpuStart)
// im gta_far_render-Grid: 0 Laufzeit-CPU-Kosten pro Bild,
// kein Tick, keine Updates, keine neuen Texturen im VRAM.
//
// Bestandteile (46 Boxen, 4 Gruppen):
//   Gruppe A (14): 3,50-m-Sportheim-Terrassenpergola auf
//     freier Flaeche noerdlich der Sportplatz-Tribuehne
//     (Anlage Mitte (70,16)): Deckplatte aus Stein,
//     4 Stahl-Holz-Stuetzen (0,12..3,20 m), 2 Holz-Traeger
//     (z 2,96..3,20 m) und flaches Dach (z 3,20..3,50 m,
//     Oberkante 3,50 m). Darunter eine beleuchtete
//     Glas-Pokalvitrine (glow = 1, Glas z 0,85..2,15 m)
//     auf Holzsockel mit Metallkappe an der Suedseite,
//     2 Zuschauerbaenke an der Nordseite und eine
//     Stein-Eintrittsstufe im Sueden. Jede Ecke haelt
//     mindestens 7 m Abstand zu jeder Strassenmittellinie
//     der 154 echten Segmente aus hesepe_real_data.h
//     (Ist: ueber 45 m), die Anlage haelt rund 14 m Abstand
//     zur P38-Tribuehne (Dach-Nordkante y = -0,9) und zum
//     Sportheim (83,-24,5); alle Zufahrten bleiben frei.
//   Gruppe B (14): 2 beleuchtete E-Auto-Schnellladesaeulen
//     ("HPC 150 kW", 2,45 m) mit Schutzdach (3,30 m) auf
//     freiem Gewerbe-Parkplatzrand noerdlich der
//     Tankstelle (20,-24,6; Anlage Mitte (19,-15,2)): je
//     Saeule ein gruener Ladeplatz-Bodenstreifen, ein
//     anthrazit-gruener Ladesaeulen-Korpus (0,06..2,45 m,
//     TEX_METAL) mit leuchtendem Cyan-Statusband (glow = 1,
//     z 1,77..2,13 m) und hellem Anzeige-Panel an der
//     Suedfront. Vier Stahlpfosten (0..3,15 m) tragen den
//     schlanken Dachbalken und die Dachplatte
//     (z 3,15..3,30 m). Jede Ecke haelt mindestens 5 m
//     Abstand zu jeder Strassenmittellinie (Ist: ueber
//     14 m); der P37-LED-Preismast (26,5,-18,5), die
//     Tankstellen-Zufahrt im Sueden und der Markt-Vorplatz
//     mit Wagen-Unterstand bleiben frei.
//   Gruppe C (6): historisches niedersaechsisches
//     Sandstein-Flurkreuz (2,90 m) auf freiem Wegerand im
//     Nordfeld westlich der P39-Feldscheune (600,272):
//     2-stufiger Sandsteinsockel (0..0,60 m), Kreuzstamm
//     (0,60..2,90 m) mit Querbalken (z 2,34..2,56 m) und
//     2 kleine Schutzsteine zu beiden Seiten. Jede Ecke
//     haelt mindestens 7 m Abstand zu jeder Strassen-
//     mittellinie (Ist: ueber 130 m); die Feldscheune,
//     das Silo und die Strohballen bleiben frei.
//   Gruppe D (12 = 3x4): drei beleuchtete 3,10-m-
//     Digital-Abfahrtsstelen ("LINIE 610 / BRAMSCHE") an
//     freien Halte-Knotenpunkten: Stele 1 am LAB-Halt
//     (15,-34, Anzeige nach Sueden), Stele 2 am Halt
//     Rehhagen Mitte (293,-33, Anzeige nach Sueden) und
//     Stele 3 an der Hauptstrasse Nord (1006,-205,
//     Anzeige nach Westen). Je Stele: Stahlfuss
//     (0..0,20 m), schlanke Stahlstele (0,20..3,10 m),
//     bernstein-leuchtende LED-Abfahrtszeile (glow = 1,
//     z 2,35..2,85 m) und gruenes Kopf-Signet (glow = 1,
//     z 2,85..3,10 m) an der Strassenseite. Jede Ecke
//     haelt mindestens 4,5 m Abstand zur Fahrbahnmitte
//     (Ist: ueber 14 m); alle Bushaltestellen-Schutzhaeuser
//     und alle Tuerachsen bleiben frei.
//
// Freiraum-Garantien (die Pruefung belegt sie exakt nach):
// alle Mitten und Ecken halten die oben genannten
// Mindestabstaende zu allen 154 echten Wegsegmenten aus
// hesepe_real_data.h ein; keine Box steht in der LAB-
// Halle, in der Bulli-Flaeche, in einem der 219 echten
// Gebaeude-Grundrisse oder in einer Bestands-Box der
// uebrigen Grafik-Module (3D-disjunkt geprueft).
//
// Host-Vertrag wie bei gta_ps2_gfx_streetlife_p19.h:
// addBox meldet eine achsparallele Box (Mitte cx,cy,cz,
// Halbmase hx,hy,hz, Textur texId wie TEX_* in
// main_ps2.cpp, reine Farbe r,g,b, glow 1 = Leucht-
// flaeche) und gibt den stabilen Box-Index zurueck oder
// -1. Empfohlener Adapter: appendCpuBox plus
// texTop/texSide/glow setzen. Alle 46 Boxen sind
// achsparallele Literale (0 Laufzeit-Trig).
#ifndef GTA_PS2_GFX_MILESTONE_P50_H
#define GTA_PS2_GFX_MILESTONE_P50_H

#include <stddef.h>

#define P50_BOX_COUNT 46
#define P50_PERGOLA_BOXES 14
#define P50_EV_BOXES 14
#define P50_CROSS_BOXES 6
#define P50_STELE_BOXES 12

// Arten der Tabelle (nur Doku, Zaehlung und Vorschau).
#define P50_KIND_PERGOLA 0
#define P50_KIND_EV 1
#define P50_KIND_CROSS 2
#define P50_KIND_STELE 3

// Teile je Art (part-Feld der Tabelle).
#define P50_PART_SLAB 0      // Pergola: Stein-Deckplatte
#define P50_PART_POST 1      // Pergola: Stahl-Holz-Stuetze
#define P50_PART_BEAM 2      // Pergola: Holz-Traeger
#define P50_PART_ROOF 3      // Pergola: Dach (3,20..3,50 m)
#define P50_PART_CASE_BASE 4 // Vitrine: Holzsockel (0,12..0,85 m)
#define P50_PART_CASE_GLASS 5 // Vitrine: leuchtendes Glas (glow)
#define P50_PART_CASE_CAP 6  // Vitrine: Metallkappe
#define P50_PART_BENCH 7     // Pergola: Zuschauerbank
#define P50_PART_STEP 8      // Pergola: Eintrittsstufe
#define P50_PART_STRIP 0     // E-Lader: Ladeplatz-Bodenstreifen
#define P50_PART_BODY 1      // E-Lader: Saeulen-Korpus (2,45 m)
#define P50_PART_BAND 2      // E-Lader: Statusband (glow)
#define P50_PART_DISPLAY 3   // E-Lader: Anzeige-Panel
#define P50_PART_EV_POST 4   // E-Lader: Schutzdach-Pfosten
#define P50_PART_EV_BEAM 5   // E-Lader: Dach-Frontbalken
#define P50_PART_EV_ROOF 6   // E-Lader: Schutzdach (3,15..3,30 m)
#define P50_PART_BASE_LO 0   // Flurkreuz: Sockel Stufe 1
#define P50_PART_BASE_HI 1   // Flurkreuz: Sockel Stufe 2
#define P50_PART_STEM 2      // Flurkreuz: Kreuzstamm (bis 2,90 m)
#define P50_PART_CROSSBAR 3  // Flurkreuz: Querbalken
#define P50_PART_STONE 4     // Flurkreuz: Schutzstein
#define P50_PART_STELE_BASE 0 // Stele: Stahlfuss
#define P50_PART_STELE_BODY 1 // Stele: Stahlstele (bis 3,10 m)
#define P50_PART_LED 2       // Stele: LED-Abfahrtszeile (glow)
#define P50_PART_SIGN 3      // Stele: Kopf-Signet (glow)

// Texturen wie TEX_* in main_ps2.cpp (0 Stein, 3 Holz,
// 9 Metall, -1 flach).
#define P50_TEX_STONE 0
#define P50_TEX_WOOD 3
#define P50_TEX_METAL 9
#define P50_TEX_FLAT (-1)

struct P50Def {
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

// Die 46 Meilenstein-Boxen in Baufolge (Meter, Ursprung
// Hallenmitte). Der _test vergleicht diese Tabelle
// zeilengenau mit dem Kompilat.
static const P50Def kP50Milestone[P50_BOX_COUNT] = {
    // Gruppe A: Sportheim-Pergola (70,16), Dach
    // z 3,20..3,50 m, Vitrine Suedseite, Baenke Nordseite
    {P50_KIND_PERGOLA, P50_PART_SLAB, 70.0f, 16.0f, 0.06f, 3.4f, 2.6f, 0.06f, 166, 160, 148, P50_TEX_STONE, 0},
    {P50_KIND_PERGOLA, P50_PART_POST, 67.1f, 13.9f, 1.66f, 0.09f, 0.09f, 1.54f, 96, 88, 78, P50_TEX_METAL, 0},
    {P50_KIND_PERGOLA, P50_PART_POST, 72.9f, 13.9f, 1.66f, 0.09f, 0.09f, 1.54f, 96, 88, 78, P50_TEX_METAL, 0},
    {P50_KIND_PERGOLA, P50_PART_POST, 67.1f, 18.1f, 1.66f, 0.09f, 0.09f, 1.54f, 96, 88, 78, P50_TEX_METAL, 0},
    {P50_KIND_PERGOLA, P50_PART_POST, 72.9f, 18.1f, 1.66f, 0.09f, 0.09f, 1.54f, 96, 88, 78, P50_TEX_METAL, 0},
    {P50_KIND_PERGOLA, P50_PART_BEAM, 70.0f, 13.9f, 3.08f, 2.81f, 0.12f, 0.12f, 122, 92, 58, P50_TEX_WOOD, 0},
    {P50_KIND_PERGOLA, P50_PART_BEAM, 70.0f, 18.1f, 3.08f, 2.81f, 0.12f, 0.12f, 122, 92, 58, P50_TEX_WOOD, 0},
    {P50_KIND_PERGOLA, P50_PART_ROOF, 70.0f, 16.0f, 3.35f, 3.5f, 2.7f, 0.15f, 70, 76, 88, P50_TEX_METAL, 0},
    {P50_KIND_PERGOLA, P50_PART_CASE_BASE, 70.0f, 14.8f, 0.485f, 1.7f, 0.45f, 0.365f, 84, 60, 38, P50_TEX_WOOD, 0},
    {P50_KIND_PERGOLA, P50_PART_CASE_GLASS, 70.0f, 14.8f, 1.5f, 1.6f, 0.35f, 0.65f, 255, 226, 160, P50_TEX_FLAT, 1},
    {P50_KIND_PERGOLA, P50_PART_CASE_CAP, 70.0f, 14.8f, 2.22f, 1.7f, 0.45f, 0.07f, 52, 56, 62, P50_TEX_METAL, 0},
    {P50_KIND_PERGOLA, P50_PART_BENCH, 68.1f, 17.4f, 0.29f, 1.1f, 0.28f, 0.17f, 140, 110, 70, P50_TEX_WOOD, 0},
    {P50_KIND_PERGOLA, P50_PART_BENCH, 71.9f, 17.4f, 0.29f, 1.1f, 0.28f, 0.17f, 140, 110, 70, P50_TEX_WOOD, 0},
    {P50_KIND_PERGOLA, P50_PART_STEP, 70.0f, 12.9f, 0.09f, 1.4f, 0.4f, 0.09f, 166, 160, 148, P50_TEX_STONE, 0},
    // Gruppe B: E-Ladesaeulen (19,-15,2) noerdlich der
    // Tankstelle, Saeulen 2,45 m, Schutzdach 3,30 m
    {P50_KIND_EV, P50_PART_STRIP, 17.2f, -15.2f, 0.03f, 1.2f, 2.4f, 0.03f, 34, 140, 72, P50_TEX_FLAT, 0},
    {P50_KIND_EV, P50_PART_STRIP, 20.8f, -15.2f, 0.03f, 1.2f, 2.4f, 0.03f, 34, 140, 72, P50_TEX_FLAT, 0},
    {P50_KIND_EV, P50_PART_BODY, 17.2f, -16.8f, 1.255f, 0.35f, 0.28f, 1.195f, 36, 54, 48, P50_TEX_METAL, 0},
    {P50_KIND_EV, P50_PART_BODY, 20.8f, -16.8f, 1.255f, 0.35f, 0.28f, 1.195f, 36, 54, 48, P50_TEX_METAL, 0},
    {P50_KIND_EV, P50_PART_BAND, 17.2f, -17.11f, 1.95f, 0.36f, 0.03f, 0.18f, 60, 230, 190, P50_TEX_FLAT, 1},
    {P50_KIND_EV, P50_PART_BAND, 20.8f, -17.11f, 1.95f, 0.36f, 0.03f, 0.18f, 60, 230, 190, P50_TEX_FLAT, 1},
    {P50_KIND_EV, P50_PART_DISPLAY, 17.2f, -17.11f, 2.28f, 0.3f, 0.03f, 0.12f, 170, 220, 255, P50_TEX_FLAT, 0},
    {P50_KIND_EV, P50_PART_DISPLAY, 20.8f, -17.11f, 2.28f, 0.3f, 0.03f, 0.12f, 170, 220, 255, P50_TEX_FLAT, 0},
    {P50_KIND_EV, P50_PART_EV_POST, 15.8f, -17.1f, 1.575f, 0.08f, 0.08f, 1.575f, 52, 56, 62, P50_TEX_METAL, 0},
    {P50_KIND_EV, P50_PART_EV_POST, 22.2f, -17.1f, 1.575f, 0.08f, 0.08f, 1.575f, 52, 56, 62, P50_TEX_METAL, 0},
    {P50_KIND_EV, P50_PART_EV_POST, 15.8f, -13.3f, 1.575f, 0.08f, 0.08f, 1.575f, 52, 56, 62, P50_TEX_METAL, 0},
    {P50_KIND_EV, P50_PART_EV_POST, 22.2f, -13.3f, 1.575f, 0.08f, 0.08f, 1.575f, 52, 56, 62, P50_TEX_METAL, 0},
    {P50_KIND_EV, P50_PART_EV_BEAM, 19.0f, -17.1f, 3.07f, 3.12f, 0.08f, 0.08f, 52, 56, 62, P50_TEX_METAL, 0},
    {P50_KIND_EV, P50_PART_EV_ROOF, 19.0f, -15.2f, 3.225f, 3.4f, 2.3f, 0.075f, 64, 72, 84, P50_TEX_METAL, 0},
    // Gruppe C: Sandstein-Flurkreuz (600,272), Stamm
    // bis 2,90 m, Querbalken z 2,34..2,56 m
    {P50_KIND_CROSS, P50_PART_BASE_LO, 600.0f, 272.0f, 0.15f, 0.55f, 0.55f, 0.15f, 178, 162, 132, P50_TEX_STONE, 0},
    {P50_KIND_CROSS, P50_PART_BASE_HI, 600.0f, 272.0f, 0.45f, 0.38f, 0.38f, 0.15f, 186, 170, 140, P50_TEX_STONE, 0},
    {P50_KIND_CROSS, P50_PART_STEM, 600.0f, 272.0f, 1.75f, 0.11f, 0.11f, 1.15f, 172, 156, 126, P50_TEX_STONE, 0},
    {P50_KIND_CROSS, P50_PART_CROSSBAR, 600.0f, 272.0f, 2.45f, 0.55f, 0.09f, 0.11f, 172, 156, 126, P50_TEX_STONE, 0},
    {P50_KIND_CROSS, P50_PART_STONE, 599.05f, 272.0f, 0.25f, 0.22f, 0.22f, 0.25f, 160, 146, 118, P50_TEX_STONE, 0},
    {P50_KIND_CROSS, P50_PART_STONE, 600.95f, 272.0f, 0.25f, 0.22f, 0.22f, 0.25f, 160, 146, 118, P50_TEX_STONE, 0},
    // Gruppe D: Digital-Abfahrtsstelen, LED-Zeile
    // z 2,35..2,85 m, Kopf-Signet bis 3,10 m
    {P50_KIND_STELE, P50_PART_STELE_BASE, 15.0f, -34.0f, 0.1f, 0.28f, 0.28f, 0.1f, 52, 56, 62, P50_TEX_METAL, 0},
    {P50_KIND_STELE, P50_PART_STELE_BODY, 15.0f, -34.0f, 1.65f, 0.14f, 0.1f, 1.45f, 92, 96, 100, P50_TEX_METAL, 0},
    {P50_KIND_STELE, P50_PART_LED, 15.0f, -34.13f, 2.6f, 0.3f, 0.03f, 0.25f, 255, 176, 60, P50_TEX_FLAT, 1},
    {P50_KIND_STELE, P50_PART_SIGN, 15.0f, -34.13f, 2.975f, 0.3f, 0.03f, 0.125f, 30, 168, 84, P50_TEX_FLAT, 1},
    {P50_KIND_STELE, P50_PART_STELE_BASE, 293.0f, -33.0f, 0.1f, 0.28f, 0.28f, 0.1f, 52, 56, 62, P50_TEX_METAL, 0},
    {P50_KIND_STELE, P50_PART_STELE_BODY, 293.0f, -33.0f, 1.65f, 0.14f, 0.1f, 1.45f, 92, 96, 100, P50_TEX_METAL, 0},
    {P50_KIND_STELE, P50_PART_LED, 293.0f, -33.13f, 2.6f, 0.3f, 0.03f, 0.25f, 255, 176, 60, P50_TEX_FLAT, 1},
    {P50_KIND_STELE, P50_PART_SIGN, 293.0f, -33.13f, 2.975f, 0.3f, 0.03f, 0.125f, 30, 168, 84, P50_TEX_FLAT, 1},
    {P50_KIND_STELE, P50_PART_STELE_BASE, 1006.0f, -205.0f, 0.1f, 0.28f, 0.28f, 0.1f, 52, 56, 62, P50_TEX_METAL, 0},
    {P50_KIND_STELE, P50_PART_STELE_BODY, 1006.0f, -205.0f, 1.65f, 0.1f, 0.14f, 1.45f, 92, 96, 100, P50_TEX_METAL, 0},
    {P50_KIND_STELE, P50_PART_LED, 1005.87f, -205.0f, 2.6f, 0.03f, 0.3f, 0.25f, 255, 176, 60, P50_TEX_FLAT, 1},
    {P50_KIND_STELE, P50_PART_SIGN, 1005.87f, -205.0f, 2.975f, 0.03f, 0.3f, 0.125f, 30, 168, 84, P50_TEX_FLAT, 1},
};

// Host-Rueckruf (siehe Kopf). ctx wird unveraendert durchgereicht.
typedef int (*P50AddBoxFn)(void *ctx, float cx, float cy, float cz,
                           float hx, float hy, float hz,
                           int texId, int r, int g, int b, int glow);

struct P50Host {
    P50AddBoxFn addBox;
    void *ctx;
};

// Laufzustand: gebaute Box-Indizes je Tabelleneintrag (-1 =
// keine Box abgelehnt) plus ehrliche Zaehler fuer Test und
// Diagnose.
struct P50State {
    int built;
    int boxIdx[P50_BOX_COUNT];
    int builtBoxes;
};

static inline int p50BoxCount(void) {
    return P50_BOX_COUNT;
}

// Standort und Masse einer Tabellenbox lesen (1 = ok, 0 = falsch).
static inline int p50BoxDef(int idx, const P50Def **out) {
    if (idx < 0 || idx >= P50_BOX_COUNT) return 0;
    if (out == NULL) return 0;
    *out = &kP50Milestone[idx];
    return 1;
}

// Zustand nullen (Box-Indizes zuruecksetzen).
static inline void p50Reset(P50State *st) {
    int i;
    if (st == NULL) return;
    st->built = 0;
    for (i = 0; i < P50_BOX_COUNT; i++) st->boxIdx[i] = -1;
    st->builtBoxes = 0;
}

// Alle 46 Meilenstein-Boxen einmalig an den Host melden:
// genau ein addBox je Tabelleneintrag, keine Wand-
// kollisionen, kein Tick. Rueckgabe ist die Zahl
// erfolgreich gebuchter Boxen (0 ohne Zustand oder Host).
// Der Host muss VOR dem Spieler-Block aufgerufen werden,
// damit die Boxen statisch im Grid landen.
static inline int p50Build(P50State *st, P50Host *host) {
    int i;
    int built = 0;
    if (st == NULL) return 0;
    p50Reset(st);
    if (host == NULL || host->addBox == NULL) return 0;
    for (i = 0; i < P50_BOX_COUNT; i++) {
        const P50Def *d = &kP50Milestone[i];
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

#endif // GTA_PS2_GFX_MILESTONE_P50_H
