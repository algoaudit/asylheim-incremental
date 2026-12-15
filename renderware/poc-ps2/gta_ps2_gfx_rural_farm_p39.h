// Niedersaechsische Hof- und Feldlandschaft im Nordost- und
// Suedost-Umland (PS2 AAA Grafik-Pfeiler 39, echter 1:1-Massstab;
// Spieler 1,75 m, Traktor und Bulli 2,15 m hoch; Ursprung
// (0,0) = Hallenmittelpunkt, x Ost, y Nord).
// Reines C++98 (ee-g++ 3.2.3), kein Heap, kein STL, keine
// Laufzeit-Trig: nur eine const-Tabelle und Host-Rueckrufe.
//
// Budget (50-FPS-Garantie): genau 48 statische Boxen
// (P39_BOX_COUNT = 48), 0 neue Wandkollisionen. Der Boot-
// Hook laeuft im Weltaufbau VOR dem Spieler-Block, also
// landen alle Boxen im statischen Bereich (< playerCpuStart)
// im gta_far_render-Grid: 0 Laufzeit-CPU-Kosten pro Bild,
// kein Tick, keine Updates, keine neuen Texturen im VRAM.
//
// Bestandteile (48 Boxen, 4 Gruppen):
//   Gruppe A (14 = 2x7): zwei grosse niedersaechsische
//     Klinker-Feldscheunen, Wand 4,80 m hoch, Dachfirst
//     exakt 6,80 m. Je Scheune: Betonsockel (0..0,40 m),
//     Klinker-Koerper (TEX_BRICK 146,72,58, 18,0 x 10,0 m,
//     0..4,80 m), 3,60 m hohes Holz-Scheunentor an der
//     Suedwand (TEX_WOOD, 5,0 m breit, 0..3,60 m), gestuftes
//     rotes Ziegeldach (TEX_ROOF, Unterstufe 4,80..5,80 m,
//     Oberstufe 5,80..6,45 m), Holz-Firstbalken
//     (6,45..6,80 m) und ein warmes Hoflampen-Leuchtband
//     (glow = 1) ueber dem Tor (3,75..3,95 m). Standorte:
//     Nordost-Hof (620,300) und Suedost-Hof (640,-920),
//     beide > 90 m von jeder der 154 echten Strassen-
//     mittellinien (kHesepeRoads) und > 130 m von jedem
//     der 219 echten Gebaeude (kHesepeBuildings) entfernt,
//     also >= 10 m abseits aller Strassen, Gebaeude und
//     der LAB-/Pfeiler-Zonen.
//   Gruppe B (10 = 2x5): zwei hohe silberne Metall-
//     Getreidesilos (8,60 m hoch) direkt oestlich neben
//     den Scheunen (636,300) und (656,-920): Betonsockel
//     (0..0,40 m), schlanker silberner Turm (TEX_METAL,
//     3,2 x 3,2 m, 0,40..7,40 m), gestufter Kegel-Deckel
//     (Unterstufe 7,40..8,05 m, Oberstufe 8,05..8,60 m)
//     und ein Foerderrohr als senkrechte Strebe an der
//     Ostseite des Turms (0,40..7,40 m).
//   Gruppe C (10 = 2x5): zwei offene Holz-Weide-
//     unterstaende, 3,20 m hoch, auf freien Wiesen
//     (562,244) und (700,-975): je zwei Seitenrahmen aus
//     Holzpfosten (West 0..2,85 m, Ost 0..3,02 m, TEX_WOOD),
//     schraeg gestuftes Dach (Weststufe 2,85..3,02 m,
//     Oststufe 3,02..3,20 m; Einfahrt von Sueden mit
//     2,85 m freier Stehhoehe) und eine Futterraufe
//     (0..0,70 m) am suedlichen Eingang.
//   Gruppe D (14): goldgelbe Strohballen (218,182,78),
//     je 1,50 m hoch und 1,56 x 1,16 m gross: eine
//     gestapelte Reihe vor der Nordost-Scheune (3 am
//     Boden, 2 darauf gestapelt), eine gestapelte Reihe
//     vor der Suedost-Scheune (3 + 2) und 4 verstreute
//     Ballen auf den Wiesen nahe den Unterstaenden.
//
// Host-Vertrag wie bei gta_ps2_gfx_streetlife_p19.h:
// addBox meldet eine achsparallele Box (Mitte cx,cy,cz,
// Halbmase hx,hy,hz, Textur texId wie TEX_* in main_ps2.cpp,
// reine Farbe r,g,b, glow 1 = Leuchtflaeche) und gibt den
// stabilen Box-Index zurueck oder -1. Empfohlener Adapter:
// appendCpuBox plus texTop/texSide/glow setzen. Alle
// 48 Boxen sind achsparallele Literale (0 Laufzeit-Trig).
#ifndef GTA_PS2_GFX_RURAL_FARM_P39_H
#define GTA_PS2_GFX_RURAL_FARM_P39_H

#include <stddef.h>

#define P39_BOX_COUNT 48
#define P39_BARN_BOXES 14
#define P39_SILO_BOXES 10
#define P39_SHELTER_BOXES 10
#define P39_HAY_BOXES 14

// Arten der Tabelle (nur Doku, Zaehlung und Vorschau).
#define P39_KIND_BARN 0
#define P39_KIND_SILO 1
#define P39_KIND_SHELTER 2
#define P39_KIND_HAY 3

// Teile je Art (part-Feld der Tabelle).
#define P39_PART_PLINTH 0     // Scheune/Silo: Betonsockel
#define P39_PART_BODY 1       // Scheune: Klinker-Koerper
#define P39_PART_GATE 2       // Scheune: Holz-Scheunentor
#define P39_PART_ROOF_LO 3    // Scheune: Dach-Unterstufe
#define P39_PART_ROOF_HI 4    // Scheune: Dach-Oberstufe
#define P39_PART_RIDGE 5      // Scheune: Firstbalken
#define P39_PART_LAMP 6       // Scheune: Hoflampen-Leuchtband
#define P39_PART_TOWER 1      // Silo: Metall-Turm
#define P39_PART_CONE_LO 2    // Silo: Kegel-Unterstufe
#define P39_PART_CONE_HI 3    // Silo: Kegel-Oberstufe
#define P39_PART_PIPE 4       // Silo: Foerderrohr-Strebe
#define P39_PART_FRAME_W 0    // Unterstand: Holzrahmen West
#define P39_PART_FRAME_E 1    // Unterstand: Holzrahmen Ost
#define P39_PART_SHELTER_ROOF_LO 2 // Unterstand: Dach Weststufe
#define P39_PART_SHELTER_ROOF_HI 3 // Unterstand: Dach Oststufe
#define P39_PART_TROUGH 4     // Unterstand: Futterraufe
#define P39_PART_BALE 0       // Strohballen: einzige Bauart

// Texturen wie TEX_* in main_ps2.cpp (0 Stein, 3 Holz,
// 4 Dachziegel, 5 Klinker, 9 Metall).
#define P39_TEX_STONE 0
#define P39_TEX_WOOD 3
#define P39_TEX_ROOF 4
#define P39_TEX_BRICK 5
#define P39_TEX_METAL 9
#define P39_TEX_FLAT (-1)

struct P39Def {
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

// Die 48 Hof- und Feld-Boxen in Baufolge (Meter, Ursprung
// Hallenmitte). Der _test vergleicht diese Tabelle
// zeilengenau mit dem Kompilat.
static const P39Def kP39RuralFarm[P39_BOX_COUNT] = {
    // Gruppe A: Nordost-Scheune (620,300), 7 Teile, First 6,80 m
    {P39_KIND_BARN, P39_PART_PLINTH, 620.0f, 300.0f, 0.20f, 9.20f, 5.20f, 0.20f, 158, 154, 144, 0, 0},
    {P39_KIND_BARN, P39_PART_BODY, 620.0f, 300.0f, 2.40f, 9.00f, 5.00f, 2.40f, 146, 72, 58, 5, 0},
    {P39_KIND_BARN, P39_PART_GATE, 620.0f, 294.94f, 1.80f, 2.50f, 0.08f, 1.80f, 112, 78, 46, 3, 0},
    {P39_KIND_BARN, P39_PART_ROOF_LO, 620.0f, 300.0f, 5.30f, 9.45f, 5.45f, 0.50f, 150, 66, 50, 4, 0},
    {P39_KIND_BARN, P39_PART_ROOF_HI, 620.0f, 300.0f, 6.125f, 9.25f, 3.70f, 0.325f, 150, 66, 50, 4, 0},
    {P39_KIND_BARN, P39_PART_RIDGE, 620.0f, 300.0f, 6.625f, 9.45f, 0.40f, 0.175f, 96, 68, 44, 3, 0},
    {P39_KIND_BARN, P39_PART_LAMP, 620.0f, 294.90f, 3.85f, 1.60f, 0.08f, 0.10f, 255, 200, 110, -1, 1},
    // Gruppe B: Nordost-Silo (636,300), 5 Teile, Spitze 8,60 m
    {P39_KIND_SILO, P39_PART_PLINTH, 636.0f, 300.0f, 0.20f, 1.90f, 1.90f, 0.20f, 165, 163, 156, 0, 0},
    {P39_KIND_SILO, P39_PART_TOWER, 636.0f, 300.0f, 3.90f, 1.60f, 1.60f, 3.50f, 186, 191, 196, 9, 0},
    {P39_KIND_SILO, P39_PART_CONE_LO, 636.0f, 300.0f, 7.725f, 1.75f, 1.75f, 0.325f, 150, 156, 162, 9, 0},
    {P39_KIND_SILO, P39_PART_CONE_HI, 636.0f, 300.0f, 8.325f, 0.95f, 0.95f, 0.275f, 150, 156, 162, 9, 0},
    {P39_KIND_SILO, P39_PART_PIPE, 637.80f, 300.0f, 3.90f, 0.20f, 0.20f, 3.50f, 118, 124, 130, 9, 0},
    // Gruppe C: Weideunterstand Nordost (562,244), 5 Teile, Dach 3,20 m
    {P39_KIND_SHELTER, P39_PART_FRAME_W, 559.05f, 244.0f, 1.425f, 0.11f, 2.00f, 1.425f, 122, 90, 56, 3, 0},
    {P39_KIND_SHELTER, P39_PART_FRAME_E, 564.95f, 244.0f, 1.51f, 0.11f, 2.00f, 1.51f, 122, 90, 56, 3, 0},
    {P39_KIND_SHELTER, P39_PART_SHELTER_ROOF_LO, 560.45f, 244.0f, 2.935f, 1.65f, 2.20f, 0.085f, 132, 68, 54, 4, 0},
    {P39_KIND_SHELTER, P39_PART_SHELTER_ROOF_HI, 563.55f, 244.0f, 3.11f, 1.65f, 2.20f, 0.09f, 132, 68, 54, 4, 0},
    {P39_KIND_SHELTER, P39_PART_TROUGH, 562.0f, 242.65f, 0.35f, 2.20f, 0.30f, 0.35f, 110, 82, 52, 3, 0},
    // Gruppe D: 5 Strohballen vor der Nordost-Scheune (3+2 gestapelt)
    {P39_KIND_HAY, P39_PART_BALE, 600.0f, 284.0f, 0.75f, 0.78f, 0.58f, 0.75f, 218, 182, 78, -1, 0},
    {P39_KIND_HAY, P39_PART_BALE, 603.2f, 284.0f, 0.75f, 0.78f, 0.58f, 0.75f, 218, 182, 78, -1, 0},
    {P39_KIND_HAY, P39_PART_BALE, 606.4f, 284.0f, 0.75f, 0.78f, 0.58f, 0.75f, 218, 182, 78, -1, 0},
    {P39_KIND_HAY, P39_PART_BALE, 601.6f, 284.0f, 2.25f, 0.78f, 0.58f, 0.75f, 218, 182, 78, -1, 0},
    {P39_KIND_HAY, P39_PART_BALE, 604.8f, 284.0f, 2.25f, 0.78f, 0.58f, 0.75f, 218, 182, 78, -1, 0},
    // Gruppe A: Suedost-Scheune (640,-920), 7 Teile, First 6,80 m
    {P39_KIND_BARN, P39_PART_PLINTH, 640.0f, -920.0f, 0.20f, 9.20f, 5.20f, 0.20f, 158, 154, 144, 0, 0},
    {P39_KIND_BARN, P39_PART_BODY, 640.0f, -920.0f, 2.40f, 9.00f, 5.00f, 2.40f, 146, 72, 58, 5, 0},
    {P39_KIND_BARN, P39_PART_GATE, 640.0f, -925.06f, 1.80f, 2.50f, 0.08f, 1.80f, 112, 78, 46, 3, 0},
    {P39_KIND_BARN, P39_PART_ROOF_LO, 640.0f, -920.0f, 5.30f, 9.45f, 5.45f, 0.50f, 150, 66, 50, 4, 0},
    {P39_KIND_BARN, P39_PART_ROOF_HI, 640.0f, -920.0f, 6.125f, 9.25f, 3.70f, 0.325f, 150, 66, 50, 4, 0},
    {P39_KIND_BARN, P39_PART_RIDGE, 640.0f, -920.0f, 6.625f, 9.45f, 0.40f, 0.175f, 96, 68, 44, 3, 0},
    {P39_KIND_BARN, P39_PART_LAMP, 640.0f, -925.10f, 3.85f, 1.60f, 0.08f, 0.10f, 255, 200, 110, -1, 1},
    // Gruppe B: Suedost-Silo (656,-920), 5 Teile, Spitze 8,60 m
    {P39_KIND_SILO, P39_PART_PLINTH, 656.0f, -920.0f, 0.20f, 1.90f, 1.90f, 0.20f, 165, 163, 156, 0, 0},
    {P39_KIND_SILO, P39_PART_TOWER, 656.0f, -920.0f, 3.90f, 1.60f, 1.60f, 3.50f, 186, 191, 196, 9, 0},
    {P39_KIND_SILO, P39_PART_CONE_LO, 656.0f, -920.0f, 7.725f, 1.75f, 1.75f, 0.325f, 150, 156, 162, 9, 0},
    {P39_KIND_SILO, P39_PART_CONE_HI, 656.0f, -920.0f, 8.325f, 0.95f, 0.95f, 0.275f, 150, 156, 162, 9, 0},
    {P39_KIND_SILO, P39_PART_PIPE, 657.80f, -920.0f, 3.90f, 0.20f, 0.20f, 3.50f, 118, 124, 130, 9, 0},
    // Gruppe C: Weideunterstand Suedost (700,-975), 5 Teile, Dach 3,20 m
    {P39_KIND_SHELTER, P39_PART_FRAME_W, 697.05f, -975.0f, 1.425f, 0.11f, 2.00f, 1.425f, 122, 90, 56, 3, 0},
    {P39_KIND_SHELTER, P39_PART_FRAME_E, 702.95f, -975.0f, 1.51f, 0.11f, 2.00f, 1.51f, 122, 90, 56, 3, 0},
    {P39_KIND_SHELTER, P39_PART_SHELTER_ROOF_LO, 698.45f, -975.0f, 2.935f, 1.65f, 2.20f, 0.085f, 132, 68, 54, 4, 0},
    {P39_KIND_SHELTER, P39_PART_SHELTER_ROOF_HI, 701.55f, -975.0f, 3.11f, 1.65f, 2.20f, 0.09f, 132, 68, 54, 4, 0},
    {P39_KIND_SHELTER, P39_PART_TROUGH, 700.0f, -976.35f, 0.35f, 2.20f, 0.30f, 0.35f, 110, 82, 52, 3, 0},
    // Gruppe D: 5 Strohballen vor der Suedost-Scheune (3+2 gestapelt)
    {P39_KIND_HAY, P39_PART_BALE, 624.0f, -938.0f, 0.75f, 0.78f, 0.58f, 0.75f, 218, 182, 78, -1, 0},
    {P39_KIND_HAY, P39_PART_BALE, 627.2f, -938.0f, 0.75f, 0.78f, 0.58f, 0.75f, 218, 182, 78, -1, 0},
    {P39_KIND_HAY, P39_PART_BALE, 630.4f, -938.0f, 0.75f, 0.78f, 0.58f, 0.75f, 218, 182, 78, -1, 0},
    {P39_KIND_HAY, P39_PART_BALE, 625.6f, -938.0f, 2.25f, 0.78f, 0.58f, 0.75f, 218, 182, 78, -1, 0},
    {P39_KIND_HAY, P39_PART_BALE, 628.8f, -938.0f, 2.25f, 0.78f, 0.58f, 0.75f, 218, 182, 78, -1, 0},
    // Gruppe D: 4 verstreute Strohballen auf den Wiesen
    {P39_KIND_HAY, P39_PART_BALE, 548.0f, 232.0f, 0.75f, 0.78f, 0.58f, 0.75f, 218, 182, 78, -1, 0},
    {P39_KIND_HAY, P39_PART_BALE, 552.0f, 230.5f, 0.75f, 0.78f, 0.58f, 0.75f, 218, 182, 78, -1, 0},
    {P39_KIND_HAY, P39_PART_BALE, 688.0f, -963.0f, 0.75f, 0.78f, 0.58f, 0.75f, 218, 182, 78, -1, 0},
    {P39_KIND_HAY, P39_PART_BALE, 692.5f, -960.5f, 0.75f, 0.78f, 0.58f, 0.75f, 218, 182, 78, -1, 0},
};

// Host-Rueckruf (siehe Kopf). ctx wird unveraendert durchgereicht.
typedef int (*P39AddBoxFn)(void *ctx, float cx, float cy, float cz,
                           float hx, float hy, float hz,
                           int texId, int r, int g, int b, int glow);

struct P39Host {
    P39AddBoxFn addBox;
    void *ctx;
};

// Laufzustand: gebaute Box-Indizes je Tabelleneintrag (-1 =
// keine Box abgelehnt) plus ehrliche Zaehler fuer Test und
// Diagnose.
struct P39State {
    int built;
    int boxIdx[P39_BOX_COUNT];
    int builtBoxes;
};

static inline int p39BoxCount(void) {
    return P39_BOX_COUNT;
}

// Standort und Masse einer Tabellenbox lesen (1 = ok, 0 = falsch).
static inline int p39BoxDef(int idx, const P39Def **out) {
    if (idx < 0 || idx >= P39_BOX_COUNT) return 0;
    if (out == NULL) return 0;
    *out = &kP39RuralFarm[idx];
    return 1;
}

// Zustand nullen (Box-Indizes zuruecksetzen).
static inline void p39Reset(P39State *st) {
    int i;
    if (st == NULL) return;
    st->built = 0;
    for (i = 0; i < P39_BOX_COUNT; i++) st->boxIdx[i] = -1;
    st->builtBoxes = 0;
}

// Alle 48 Hof- und Feld-Boxen einmalig an den Host melden:
// genau ein addBox je Tabelleneintrag, keine Wand-
// kollisionen, kein Tick. Rueckgabe ist die Zahl
// erfolgreich gebuchter Boxen (0 ohne Zustand oder Host).
// Der Host muss VOR dem Spieler-Block aufgerufen werden,
// damit die Boxen statisch im Grid landen.
static inline int p39Build(P39State *st, P39Host *host) {
    int i;
    int built = 0;
    if (st == NULL) return 0;
    p39Reset(st);
    if (host == NULL || host->addBox == NULL) return 0;
    for (i = 0; i < P39_BOX_COUNT; i++) {
        const P39Def *d = &kP39RuralFarm[i];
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

#endif // GTA_PS2_GFX_RURAL_FARM_P39_H
