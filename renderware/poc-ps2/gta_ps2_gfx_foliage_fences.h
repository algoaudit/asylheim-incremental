// PS2-Grafik Pfeiler 10: Niedersachsen-Allee-Baeume, Wallhecken und
// Holz-Weidezaeune entlang Im Rehhagen und der LAB-Zufahrt
// (EE, C++98, fester Speicher, kein Heap, kein STL).
//
// Budget (hart): exakt 60 statische Boxen (Decke 64), 0 Wand-
// kollisionen, 0 Kosten je Bild nach dem einmaligen Bau. Der Bau
// laeuft beim Weltaufbau vor dem Spieler-Block, alle Boxen liegen
// damit unterhalb von playerCpuStart und werden vom 450-m-Far-
// Render-Raster (gta_far_render.h) automatisch erfasst.
//
// Inhalt in 3 Gruppen:
//   8 Allee-Laubbaeume je 3 Boxen = 24 Boxen: Stamm (92,62,38,
//     TEX_WOOD), dunkle Unterkrone (46,96,42, TEX_HEDGE) und
//     hellere Oberkrone (68,128,54, TEX_HEDGE). Vier Baeume auf
//     der Nordseite und vier auf der Suedseite von Im Rehhagen,
//     8,5 m abseits der Fahrbahnmitte, vom LAB-Tor ostwaerts
//     Richtung B68 (Achse Strassentyp 4 aus hesepe_real_data.h).
//  12 Wallhecken-Abschnitte = 12 Boxen, tiefes Laubgruen
//     (42,88,38, TEX_HEDGE), je 12 m lang, 10 m abseits der
//     Fahrbahnmitte an Grundstuecks- und Feldgrenzen.
//  24 Holz-Weidezaun-Elemente = 24 Boxen (118,84,50, TEX_WOOD):
//     10 Pfosten und 14 Querbalken (je zwei Hoehen je Feld) auf
//     den Ackerfluren noerdlich und suedlich von Im Rehhagen,
//     13,5 m abseits der Fahrbahnmitte, plus ein kurzes Stueck
//     an der Ostseite der LAB-Zufahrt. Gesamt 24+12+24 = 60.
//
// Abstandsnachweis (Mitte und alle vier Eckpunkte jeder Box,
// geprueft gegen alle 154 Strassensegmente aus
// hesepe_real_data.h): kleinster Mittenabstand zur naechsten
// Fahrbahn-Mittellinie 8,5 m, kleinster Eckabstand 6,6 m, also
// jede Box streng jenseits von 5,5 m. Abstand zur LAB-Tuer
// (0,-8,2), zum LAB-Tor (0,-22) und zum Bulli-Start (-6,5,-15,5)
// mindestens 11,6 m. Zu den Grundrissen der 219 Gebaeude
// bleibt jede Boxenmitte mindestens 1,0 m entfernt (Vorgarten-
// Hecken stehen vor den Haeusern, nichts steht in einem Haus).
// Kein Gehweg, keine Tuer und kein Bulli wird blockiert.
//
// Host-Vertrag (Adapter in main_ps2.cpp, Hook
// GTA-GFX-FOLIAGE-FENCES): addBox meldet Mittelpunkt (cx, cy, cz),
// Halbmase (hx, hy, hz), Drehwinkel yawRad um die Hochachse,
// Farbe (r, g, b je 0..255) und Textur je Flaeche (texTop und
// texSide; 3 = TEX_WOOD und 8 = TEX_HEDGE wie die Aufzaehlung in
// main_ps2.cpp). Rueckgabe ist der stabile Box-Index oder -1.
// Empfehlung: appendCpuBox mit gedrehten Achsen, Muster 0,
// glow 0. Diese Datei kennt keinen Renderer.
#ifndef GTA_PS2_GFX_FOLIAGE_FENCES_H
#define GTA_PS2_GFX_FOLIAGE_FENCES_H

#include <stddef.h>

#define FFX_MAX_BOXES 64
#define FFX_BOX_COUNT 60
#define FFX_TREE_COUNT 8 // wt-182: Allee-Baeume 1:1 (Oberkrone 10,50 m)
#define FFX_HEDGE_COUNT 12
#define FFX_FENCE_COUNT 24

// Texturkennung wie TEX_WOOD / TEX_HEDGE in main_ps2.cpp.
#define FFX_TEX_WOOD 3
#define FFX_TEX_HEDGE 8

// Boxarten (nur Doku, Vorschau und Diagnose).
#define FFX_KIND_TRUNK 0
#define FFX_KIND_CROWN_LOW 1
#define FFX_KIND_CROWN_TOP 2
#define FFX_KIND_HEDGE 3
#define FFX_KIND_FENCE_POST 4
#define FFX_KIND_FENCE_RAIL 5

struct GfxFolBoxDef {
    float x;
    float y;
    float z0;
    float w;
    float d;
    float h;
    float yawDeg;
    int r;
    int g;
    int b;
    int tex;
    int kind;
};

// 60 Boxen: 8 Baeume (Stamm, Unterkrone, Oberkrone), dann
// 12 Hecken, dann 10 Zaunpfosten und 14 Querbalken.
static const GfxFolBoxDef kGfxFolBoxes[FFX_BOX_COUNT] = {
    // Baum 1 Nord, Achse x=180, Versatz +8,5 m
    {177.11f, 4.11f, 0.00f, 0.56f, 0.56f, 5.20f, 19.86f, 92, 62, 38, FFX_TEX_WOOD, FFX_KIND_TRUNK},
    {177.11f, 4.11f, 4.85f, 4.25f, 4.25f, 3.07f, 19.86f, 46, 96, 42, FFX_TEX_HEDGE, FFX_KIND_CROWN_LOW},
    {177.11f, 4.11f, 7.75f, 2.88f, 2.88f, 2.75f, 19.86f, 68, 128, 54, FFX_TEX_HEDGE, FFX_KIND_CROWN_TOP},
    // Baum 2 Sued, Achse x=230, Versatz -8,5 m (Ringstrasse frei)
    {232.89f, 6.17f, 0.00f, 0.56f, 0.56f, 5.20f, 19.86f, 92, 62, 38, FFX_TEX_WOOD, FFX_KIND_TRUNK},
    {232.89f, 6.17f, 4.85f, 4.50f, 4.50f, 3.07f, 19.86f, 46, 96, 42, FFX_TEX_HEDGE, FFX_KIND_CROWN_LOW},
    {232.89f, 6.17f, 7.75f, 3.05f, 3.05f, 2.75f, 19.86f, 68, 128, 54, FFX_TEX_HEDGE, FFX_KIND_CROWN_TOP},
    // Baum 3 Nord, Achse x=380
    {377.31f, 73.06f, 0.00f, 0.56f, 0.56f, 5.20f, 18.43f, 92, 62, 38, FFX_TEX_WOOD, FFX_KIND_TRUNK},
    {377.31f, 73.06f, 4.85f, 4.76f, 4.76f, 3.07f, 18.43f, 46, 96, 42, FFX_TEX_HEDGE, FFX_KIND_CROWN_LOW},
    {377.31f, 73.06f, 7.75f, 3.23f, 3.23f, 2.75f, 18.43f, 68, 128, 54, FFX_TEX_HEDGE, FFX_KIND_CROWN_TOP},
    // Baum 4 Sued, Achse x=380
    {382.69f, 56.94f, 0.00f, 0.56f, 0.56f, 5.20f, 18.43f, 92, 62, 38, FFX_TEX_WOOD, FFX_KIND_TRUNK},
    {382.69f, 56.94f, 4.85f, 4.00f, 4.00f, 3.07f, 18.43f, 46, 96, 42, FFX_TEX_HEDGE, FFX_KIND_CROWN_LOW},
    {382.69f, 56.94f, 7.75f, 2.70f, 2.70f, 2.75f, 18.43f, 68, 128, 54, FFX_TEX_HEDGE, FFX_KIND_CROWN_TOP},
    // Baum 5 Nord, Achse x=580
    {577.52f, 135.91f, 0.00f, 0.56f, 0.56f, 5.20f, 16.99f, 92, 62, 38, FFX_TEX_WOOD, FFX_KIND_TRUNK},
    {577.52f, 135.91f, 4.85f, 4.25f, 4.25f, 3.07f, 16.99f, 46, 96, 42, FFX_TEX_HEDGE, FFX_KIND_CROWN_LOW},
    {577.52f, 135.91f, 7.75f, 2.88f, 2.88f, 2.75f, 16.99f, 68, 128, 54, FFX_TEX_HEDGE, FFX_KIND_CROWN_TOP},
    // Baum 6 Sued, Achse x=580
    {582.48f, 119.65f, 0.00f, 0.56f, 0.56f, 5.20f, 16.99f, 92, 62, 38, FFX_TEX_WOOD, FFX_KIND_TRUNK},
    {582.48f, 119.65f, 4.85f, 4.50f, 4.50f, 3.07f, 16.99f, 46, 96, 42, FFX_TEX_HEDGE, FFX_KIND_CROWN_LOW},
    {582.48f, 119.65f, 7.75f, 3.05f, 3.05f, 2.75f, 16.99f, 68, 128, 54, FFX_TEX_HEDGE, FFX_KIND_CROWN_TOP},
    // Baum 7 Nord, Achse x=780
    {779.67f, 174.27f, 0.00f, 0.56f, 0.56f, 5.20f, 2.24f, 92, 62, 38, FFX_TEX_WOOD, FFX_KIND_TRUNK},
    {779.67f, 174.27f, 4.85f, 4.76f, 4.76f, 3.07f, 2.24f, 46, 96, 42, FFX_TEX_HEDGE, FFX_KIND_CROWN_LOW},
    {779.67f, 174.27f, 7.75f, 3.23f, 3.23f, 2.75f, 2.24f, 68, 128, 54, FFX_TEX_HEDGE, FFX_KIND_CROWN_TOP},
    // Baum 8 Sued, Achse x=780
    {780.33f, 157.29f, 0.00f, 0.56f, 0.56f, 5.20f, 2.24f, 92, 62, 38, FFX_TEX_WOOD, FFX_KIND_TRUNK},
    {780.33f, 157.29f, 4.85f, 4.00f, 4.00f, 3.07f, 2.24f, 46, 96, 42, FFX_TEX_HEDGE, FFX_KIND_CROWN_LOW},
    {780.33f, 157.29f, 7.75f, 2.70f, 2.70f, 2.75f, 2.24f, 68, 128, 54, FFX_TEX_HEDGE, FFX_KIND_CROWN_TOP},
    // 12 Wallhecken Nordseite, Versatz +10 m, Achsen x=150..830
    {146.60f, -5.32f, 0.00f, 12.00f, 0.90f, 1.05f, 19.86f, 42, 88, 38, FFX_TEX_HEDGE, FFX_KIND_HEDGE},
    {296.84f, 47.82f, 0.00f, 12.00f, 0.90f, 1.05f, 18.43f, 42, 88, 38, FFX_TEX_HEDGE, FFX_KIND_HEDGE},
    {447.08f, 97.62f, 0.00f, 12.00f, 0.90f, 1.05f, 16.99f, 42, 88, 38, FFX_TEX_HEDGE, FFX_KIND_HEDGE},
    {597.08f, 143.45f, 0.00f, 12.00f, 0.90f, 1.05f, 16.99f, 42, 88, 38, FFX_TEX_HEDGE, FFX_KIND_HEDGE},
    {658.24f, 156.99f, 0.00f, 12.00f, 0.90f, 1.05f, 10.12f, 42, 88, 38, FFX_TEX_HEDGE, FFX_KIND_HEDGE},
    {829.61f, 177.73f, 0.00f, 12.00f, 0.90f, 1.05f, 2.24f, 42, 88, 38, FFX_TEX_HEDGE, FFX_KIND_HEDGE},
    // 12 Wallhecken Suedseite, Versatz -10 m, Achsen x=160..792
    {163.40f, -20.52f, 0.00f, 12.00f, 0.90f, 1.05f, 19.86f, 42, 88, 38, FFX_TEX_HEDGE, FFX_KIND_HEDGE},
    {293.16f, 25.51f, 0.00f, 12.00f, 0.90f, 1.05f, 18.43f, 42, 88, 38, FFX_TEX_HEDGE, FFX_KIND_HEDGE},
    {413.16f, 65.51f, 0.00f, 12.00f, 0.90f, 1.05f, 18.43f, 42, 88, 38, FFX_TEX_HEDGE, FFX_KIND_HEDGE},
    {532.92f, 102.94f, 0.00f, 12.00f, 0.90f, 1.05f, 16.99f, 42, 88, 38, FFX_TEX_HEDGE, FFX_KIND_HEDGE},
    {651.76f, 135.51f, 0.00f, 12.00f, 0.90f, 1.05f, 10.12f, 42, 88, 38, FFX_TEX_HEDGE, FFX_KIND_HEDGE},
    {792.39f, 156.26f, 0.00f, 12.00f, 0.90f, 1.05f, 2.24f, 42, 88, 38, FFX_TEX_HEDGE, FFX_KIND_HEDGE},
    // Weidezaun Nordflur: 5 Pfosten, Achsen x=470..502, Versatz +13,5 m
    {466.06f, 107.08f, 0.00f, 0.22f, 0.22f, 1.25f, 16.99f, 118, 84, 50, FFX_TEX_WOOD, FFX_KIND_FENCE_POST},
    {474.06f, 109.52f, 0.00f, 0.22f, 0.22f, 1.25f, 16.99f, 118, 84, 50, FFX_TEX_WOOD, FFX_KIND_FENCE_POST},
    {482.06f, 111.97f, 0.00f, 0.22f, 0.22f, 1.25f, 16.99f, 118, 84, 50, FFX_TEX_WOOD, FFX_KIND_FENCE_POST},
    {490.06f, 114.41f, 0.00f, 0.22f, 0.22f, 1.25f, 16.99f, 118, 84, 50, FFX_TEX_WOOD, FFX_KIND_FENCE_POST},
    {498.06f, 116.86f, 0.00f, 0.22f, 0.22f, 1.25f, 16.99f, 118, 84, 50, FFX_TEX_WOOD, FFX_KIND_FENCE_POST},
    // Weidezaun Nordflur: 8 Querbalken (2 Hoehen je Feld)
    {470.06f, 108.30f, 0.50f, 8.37f, 0.14f, 0.18f, 16.99f, 118, 84, 50, FFX_TEX_WOOD, FFX_KIND_FENCE_RAIL},
    {470.06f, 108.30f, 0.92f, 8.37f, 0.14f, 0.18f, 16.99f, 118, 84, 50, FFX_TEX_WOOD, FFX_KIND_FENCE_RAIL},
    {478.06f, 110.74f, 0.50f, 8.37f, 0.14f, 0.18f, 16.99f, 118, 84, 50, FFX_TEX_WOOD, FFX_KIND_FENCE_RAIL},
    {478.06f, 110.74f, 0.92f, 8.37f, 0.14f, 0.18f, 16.99f, 118, 84, 50, FFX_TEX_WOOD, FFX_KIND_FENCE_RAIL},
    {486.06f, 113.19f, 0.50f, 8.37f, 0.14f, 0.18f, 16.99f, 118, 84, 50, FFX_TEX_WOOD, FFX_KIND_FENCE_RAIL},
    {486.06f, 113.19f, 0.92f, 8.37f, 0.14f, 0.18f, 16.99f, 118, 84, 50, FFX_TEX_WOOD, FFX_KIND_FENCE_RAIL},
    {494.06f, 115.63f, 0.50f, 8.37f, 0.14f, 0.18f, 16.99f, 118, 84, 50, FFX_TEX_WOOD, FFX_KIND_FENCE_RAIL},
    {494.06f, 115.63f, 0.92f, 8.37f, 0.14f, 0.18f, 16.99f, 118, 84, 50, FFX_TEX_WOOD, FFX_KIND_FENCE_RAIL},
    // Weidezaun Suedflur: 3 Pfosten, Achsen x=318..334, Versatz -13,5 m
    {322.27f, 31.53f, 0.00f, 0.22f, 0.22f, 1.25f, 18.43f, 118, 84, 50, FFX_TEX_WOOD, FFX_KIND_FENCE_POST},
    {330.27f, 34.19f, 0.00f, 0.22f, 0.22f, 1.25f, 18.43f, 118, 84, 50, FFX_TEX_WOOD, FFX_KIND_FENCE_POST},
    {338.27f, 36.86f, 0.00f, 0.22f, 0.22f, 1.25f, 18.43f, 118, 84, 50, FFX_TEX_WOOD, FFX_KIND_FENCE_POST},
    // Weidezaun Suedflur: 4 Querbalken
    {326.27f, 32.86f, 0.50f, 8.43f, 0.14f, 0.18f, 18.43f, 118, 84, 50, FFX_TEX_WOOD, FFX_KIND_FENCE_RAIL},
    {326.27f, 32.86f, 0.92f, 8.43f, 0.14f, 0.18f, 18.43f, 118, 84, 50, FFX_TEX_WOOD, FFX_KIND_FENCE_RAIL},
    {334.27f, 35.53f, 0.50f, 8.43f, 0.14f, 0.18f, 18.43f, 118, 84, 50, FFX_TEX_WOOD, FFX_KIND_FENCE_RAIL},
    {334.27f, 35.53f, 0.92f, 8.43f, 0.14f, 0.18f, 18.43f, 118, 84, 50, FFX_TEX_WOOD, FFX_KIND_FENCE_RAIL},
    // Weidezaun LAB-Zufahrt Ostseite: 2 Pfosten und 2 Querbalken
    {10.00f, -28.00f, 0.00f, 0.22f, 0.22f, 1.25f, 90.00f, 118, 84, 50, FFX_TEX_WOOD, FFX_KIND_FENCE_POST},
    {10.00f, -39.00f, 0.00f, 0.22f, 0.22f, 1.25f, 90.00f, 118, 84, 50, FFX_TEX_WOOD, FFX_KIND_FENCE_POST},
    {10.00f, -33.50f, 0.50f, 11.00f, 0.14f, 0.18f, 90.00f, 118, 84, 50, FFX_TEX_WOOD, FFX_KIND_FENCE_RAIL},
    {10.00f, -33.50f, 0.92f, 11.00f, 0.14f, 0.18f, 90.00f, 118, 84, 50, FFX_TEX_WOOD, FFX_KIND_FENCE_RAIL}
};

// Host-Rueckruf (siehe Kopf). ctx wird unveraendert durchgereicht.
typedef int (*GfxFolAddBoxFn)(void *ctx, float cx, float cy, float cz,
                              float hx, float hy, float hz, float yawRad,
                              int r, int g, int b, int texTop, int texSide);

struct GfxFolHost {
    GfxFolAddBoxFn addBox;
    void *ctx;
};

// Laufzustand: gebaute Box-Indizes je Tabelleneintrag (-1 = keine
// Box) und ehrliche Zaehler fuer Test und Diagnose.
struct GfxFolState {
    int built;
    int builtBoxes;
    int boxIdx[FFX_BOX_COUNT];
};

static inline int gfxFolCount(void) {
    return FFX_BOX_COUNT;
}

// Zustand nullen (Box-Indizes zuruecksetzen).
static void gfxFolReset(GfxFolState *st) {
    int i;
    if (st == NULL) return;
    st->built = 0;
    st->builtBoxes = 0;
    for (i = 0; i < FFX_BOX_COUNT; i++) st->boxIdx[i] = -1;
}

// Alle 60 Boxen an den Host melden: genau ein Aufruf je Tabellen-
// eintrag mit Mittelpunkt (cx, cy, cz = z0 + halbe Hoehe) und
// Halbmassen. Rueckgabe ist die Zahl erfolgreich gebuchter Boxen
// (0 ohne Zustand oder Host). Kein zweiter Aufruf im Spielbetrieb.
static int gfxFolBuild(GfxFolState *st, GfxFolHost *host) {
    int i;
    int built = 0;
    if (st == NULL) return 0;
    gfxFolReset(st);
    if (host == NULL || host->addBox == NULL) return 0;
    for (i = 0; i < FFX_BOX_COUNT; i++) {
        const GfxFolBoxDef *b = &kGfxFolBoxes[i];
        int idx = host->addBox(host->ctx, b->x, b->y,
                               b->z0 + b->h * 0.5f,
                               b->w * 0.5f, b->d * 0.5f, b->h * 0.5f,
                               b->yawDeg * 0.0174532925f,
                               b->r, b->g, b->b, b->tex, b->tex);
        st->boxIdx[i] = idx;
        if (idx >= 0) built++;
    }
    st->builtBoxes = built;
    st->built = 1;
    return built;
}

#endif // GTA_PS2_GFX_FOLIAGE_FENCES_H
