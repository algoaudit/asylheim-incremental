// PS2 AAA Grafik-Pfeiler 31 fuer die neuen 1:1-Hochfassaden
// (neue 1:1-Hochfassaden): Obergeschoss-Fensterlaeden, Giebel-Balkone,
// Dachgauben und Fassaden-Gesimse an den neuen Wandhoehen
// (Bank 7,20 m, Schule 7,20 m, haus1 6,80 m, LAB-Halle 6,20 m;
// Ursprung (0,0) = LAB-Hallenmitte, x Ost, y Nord).
//
//   Gruppe A (12 Boxen = 6 Oberlicht-Fenster x 2): Fensterband
//     hoch oben an den 6,20-m-Waenden der LAB-Halle bei
//     z = 4,20..5,10 m. Je Fenster dunkler Metallrahmen
//     (38,40,44, TEX_METAL) plus warm leuchtende Scheibe
//     (255,196,105, glow 1). Die Rahmen stehen mittig in der
//     0,35-m-Wand (Dicke 0,46 bzw. 0,52 m) und sind daher von
//     aussen UND innen sichtbar: echte Turnhallen-/Industrie-
//     hallen-Architektur. Vier Fenster in der Suedwand
//     (y = -8,15; x = -10, -4, 4, 7 - alle innerhalb der
//     Wand-Segmente, Tuerluecke x = +-1,7 und Synagogen-Luecke
//     x = 8,7..10,3 bleiben frei) und zwei in der Nordwand
//     (y = 8,15; x = -9, 9).
//   Gruppe B (16 Boxen): OG-Fensterlaeden (TEX_WOOD) neben den
//     OG-Fenstern plus Sandstein-Stockwerkgesims bei z = 3,55 m
//     an Bank (7,20 m, Front Nord, doorY = -36,0), Schule
//     (7,20 m, Front Sued, doorY = -26,5) und haus1 (6,80 m,
//     Front Nord, doorY = -36,5). Je Gebaeude: 1 Gesimsband,
//     4 Laeden (2 je OG-Fenster, Fensterachsen wie in
//     buildEnterableShell bzw. Bank-OG-Reihe, Laeden 0,85 m
//     versetzt, Hoehe 1,10 m), Schule zusaetzlich 1
//     Gesims-Ruecksprung an der Westwand = 5 + 6 + 5 = 16.
//     Bank-Fensterlaeden gruen (46,74,52), Schule braun
//     (92,64,40), haus1 gruen (niedersaechsisches Holz).
//   Gruppe C (12 Boxen = 3 Balkone x 2 + 3 Gauben x 2):
//     Betonplatte (TEX_STONE) plus Anthrazit-Gelaender
//     (TEX_METAL) bei z = 3,52..4,58 m: Schule Front-West
//     (unter dem westlichen OG-Fenster, ueber dem Schulhof),
//     haus1 Front-West (unter dem westlichen OG-Fenster) und
//     Bank Rueckseite Mitte (Suedwand, freier Hinterhof).
//     Gauben-Koerper (TEX_PLASTER) plus Dachkappe (TEX_ROOF)
//     unter der Firstkante: Bank Front (z = 6,90..8,18 m),
//     Schule Front (z = 6,90..8,18 m), haus1 Front
//     (z = 6,65..7,83 m). Alle Balkone/Gauben liegen ueber
//     3,5 m und fern von Tueren und Fahrbahnen.
//   Gruppe D (8 Boxen = 4 Fallrohre + 4 Hausnummern-Leuchten):
//     Feine dunkle Fallrohre (TEX_METAL, 0,14 m stark, von
//     0 m bis Wandoberkante) an je einer Ecke der Haupt-
//     geschaefte Bank, Baumarkt, Markt und Tankstelle plus
//     warm leuchtende Hausnummern-Leuchten (glow 1) bei
//     z = 2,96..3,14 m, 1,65 m neben der Tuerachse ueber den
//     2,50-m-Tueren (Tuer-, Kern- und Vordachzone bleibt
//     frei, Innenseite der Leuchte 1,49 m von der Achse).
//
// Alle Winkel und Lagen sind Literale; das Modul braucht
// keine Trigonometrie und enthaelt nirgends eine Laufzeit-
// Winkelfunktion. Reines C++98 (ee-g++ 3.2.3), kein Heap,
// kein STL: nur eine feste Tabelle und ein Host-Rueckruf
// wie bei gta_ps2_gfx_village_charm.h. Eine Wand-Kollision
// meldet dieses Modul nie (0 Kollisionen, 0 neue
// Wandkollisionen): alle Boxen sind reine Sicht-Props.
//
// BOXBUDGET: genau 48 statische Boxen (P31_BOX_COUNT = 48,
// Deckel 48), beim Weltaufbau VOR playerCpuStart gebaut
// (Boot-Aufruf vor der Vergabe des Spieler-Blocks), damit
// sie statisch im Grid landen. Danach 0 Laufzeit-CPU-
// Kosten, 0 Tick, 0 extra VRAM (nur Flat-/Standard-
// Texturen des Kernpools).
//
// 1:1-Proportionen (Referenz Spieler 1,75 m):
// LAB-Oberlichter 2,10 x 0,90 m bei Unterkante 4,20 m an
// 6,20-m-Waenden; OG-Gesimse 0,18 m hoch bei 3,46..3,64 m;
// Fensterlaeden 0,52 x 1,10 m; Balkonplatten 2,20 x 1,10 m
// mit Gelaender bis 4,58 m; Gauben 1,40 m breit unter dem
// Dach; Fallrohre 0,14 m; Leuchten 0,32 x 0,18 m.
//
// Host-Vertrag wie bei gta_ps2_gfx_village_charm.h: addBox
// meldet eine achsparallele Box (Mitte cx,cy,cz, Halbmase
// hx,hy,hz, reine Farbe r,g,b, Textur texId mit -1 = flach
// bzw. 0 = TEX_STONE, 1 = TEX_PLASTER, 3 = TEX_WOOD,
// 4 = TEX_ROOF, 9 = TEX_METAL wie in main_ps2.cpp,
// glow 1 = Leuchtflaeche) und gibt den stabilen Box-Index
// zurueck oder -1. Empfohlener Adapter: appendCpuBox mit
// Einheitsachsen plus texTop/texSide/glow setzen.
#ifndef GTA_PS2_GFX_UPPER_FACADES_P31_H
#define GTA_PS2_GFX_UPPER_FACADES_P31_H

#include <stddef.h>

#define P31_BOX_COUNT 48
#define P31_MAX_BOXES 48
#define P31_LAB_COUNT 6
#define P31_OG_COUNT 3

// Gruppen der Tabelle (nur Doku, Zaehlung und Vorschau).
#define P31_KIND_LAB 0      // Gruppe A: LAB-Oberlichtband
#define P31_KIND_OG 1       // Gruppe B: OG-Laeden + Gesimse
#define P31_KIND_BALC 2     // Gruppe C: Balkone + Dachgauben
#define P31_KIND_DRAIN 3    // Gruppe D: Fallrohre + Leuchten

// Teile je Gruppe (part-Feld der Tabelle).
#define P31_PART_LAB_FRAME 0  // LAB: dunkler Fensterrahmen
#define P31_PART_LAB_PANE 1   // LAB: warme Oberlicht-Scheibe
#define P31_PART_OG_SHUTTER 0 // OG: Holz-Fensterladen
#define P31_PART_OG_CORNICE 1 // OG: Sandstein-Gesimsband
#define P31_PART_BALC_SLAB 0  // Balkon: Betonplatte
#define P31_PART_BALC_RAIL 1  // Balkon: Anthrazit-Gelaender
#define P31_PART_DORM_BODY 2  // Gaube: Koerper an der Dachkante
#define P31_PART_DORM_CAP 3   // Gaube: kleines Dach
#define P31_PART_DRAIN_PIPE 0 // Fallrohr an der Gebaeudeecke
#define P31_PART_DRAIN_LAMP 1 // Hausnummern-Leuchte (glow)

// Texturen wie in main_ps2.cpp (-1 = reine Farbe).
#define P31_TEX_FLAT (-1)
#define P31_TEX_STONE 0
#define P31_TEX_PLASTER 1
#define P31_TEX_WOOD 3
#define P31_TEX_ROOF 4
#define P31_TEX_METAL 9

struct P31Def {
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

// Die 48 Oberfassaden-Boxen in Baufolge (Meter, Ursprung
// Hallenmitte). Jede Gruppe haelt ihre Bauart-Reihenfolge
// ein; der _test vergleicht diese Tabelle zeilengenau mit
// dem Kompilat.
static const P31Def kP31Props[P31_BOX_COUNT] = {
    // Gruppe A: LAB-Oberlichter Suedwand (y = -8,15), z 4,20..5,10
    {P31_KIND_LAB, P31_PART_LAB_FRAME, -10.00f, -8.15f, 4.650f, 1.05f, 0.23f, 0.450f, 38, 40, 44, P31_TEX_METAL, 0},
    {P31_KIND_LAB, P31_PART_LAB_PANE, -10.00f, -8.15f, 4.650f, 0.90f, 0.26f, 0.350f, 255, 196, 105, P31_TEX_FLAT, 1},
    {P31_KIND_LAB, P31_PART_LAB_FRAME, -4.00f, -8.15f, 4.650f, 1.05f, 0.23f, 0.450f, 38, 40, 44, P31_TEX_METAL, 0},
    {P31_KIND_LAB, P31_PART_LAB_PANE, -4.00f, -8.15f, 4.650f, 0.90f, 0.26f, 0.350f, 255, 196, 105, P31_TEX_FLAT, 1},
    {P31_KIND_LAB, P31_PART_LAB_FRAME, 4.00f, -8.15f, 4.650f, 1.05f, 0.23f, 0.450f, 38, 40, 44, P31_TEX_METAL, 0},
    {P31_KIND_LAB, P31_PART_LAB_PANE, 4.00f, -8.15f, 4.650f, 0.90f, 0.26f, 0.350f, 255, 196, 105, P31_TEX_FLAT, 1},
    {P31_KIND_LAB, P31_PART_LAB_FRAME, 7.00f, -8.15f, 4.650f, 1.05f, 0.23f, 0.450f, 38, 40, 44, P31_TEX_METAL, 0},
    {P31_KIND_LAB, P31_PART_LAB_PANE, 7.00f, -8.15f, 4.650f, 0.90f, 0.26f, 0.350f, 255, 196, 105, P31_TEX_FLAT, 1},
    // Gruppe A: LAB-Oberlichter Nordwand (y = 8,15)
    {P31_KIND_LAB, P31_PART_LAB_FRAME, -9.00f, 8.15f, 4.650f, 1.05f, 0.23f, 0.450f, 38, 40, 44, P31_TEX_METAL, 0},
    {P31_KIND_LAB, P31_PART_LAB_PANE, -9.00f, 8.15f, 4.650f, 0.90f, 0.26f, 0.350f, 255, 196, 105, P31_TEX_FLAT, 1},
    {P31_KIND_LAB, P31_PART_LAB_FRAME, 9.00f, 8.15f, 4.650f, 1.05f, 0.23f, 0.450f, 38, 40, 44, P31_TEX_METAL, 0},
    {P31_KIND_LAB, P31_PART_LAB_PANE, 9.00f, 8.15f, 4.650f, 0.90f, 0.26f, 0.350f, 255, 196, 105, P31_TEX_FLAT, 1},
    // Gruppe B: Bank (7,20 m) Front Nord - Gesims + 4 Laeden
    {P31_KIND_OG, P31_PART_OG_CORNICE, -19.00f, -35.78f, 3.550f, 6.05f, 0.12f, 0.090f, 198, 182, 158, P31_TEX_STONE, 0},
    {P31_KIND_OG, P31_PART_OG_SHUTTER, -23.45f, -35.72f, 5.680f, 0.26f, 0.06f, 0.550f, 46, 74, 52, P31_TEX_WOOD, 0},
    {P31_KIND_OG, P31_PART_OG_SHUTTER, -21.75f, -35.72f, 5.680f, 0.26f, 0.06f, 0.550f, 46, 74, 52, P31_TEX_WOOD, 0},
    {P31_KIND_OG, P31_PART_OG_SHUTTER, -16.25f, -35.72f, 5.680f, 0.26f, 0.06f, 0.550f, 46, 74, 52, P31_TEX_WOOD, 0},
    {P31_KIND_OG, P31_PART_OG_SHUTTER, -14.55f, -35.72f, 5.680f, 0.26f, 0.06f, 0.550f, 46, 74, 52, P31_TEX_WOOD, 0},
    // Gruppe B: Schule (7,20 m) Front Sued - Gesims + 4 Laeden + West-Ruecksprung
    {P31_KIND_OG, P31_PART_OG_CORNICE, -47.00f, -26.72f, 3.550f, 5.55f, 0.12f, 0.090f, 198, 182, 158, P31_TEX_STONE, 0},
    {P31_KIND_OG, P31_PART_OG_SHUTTER, -50.93f, -26.78f, 5.070f, 0.26f, 0.06f, 0.550f, 92, 64, 40, P31_TEX_WOOD, 0},
    {P31_KIND_OG, P31_PART_OG_SHUTTER, -49.23f, -26.78f, 5.070f, 0.26f, 0.06f, 0.550f, 92, 64, 40, P31_TEX_WOOD, 0},
    {P31_KIND_OG, P31_PART_OG_SHUTTER, -44.77f, -26.78f, 5.070f, 0.26f, 0.06f, 0.550f, 92, 64, 40, P31_TEX_WOOD, 0},
    {P31_KIND_OG, P31_PART_OG_SHUTTER, -43.07f, -26.78f, 5.070f, 0.26f, 0.06f, 0.550f, 92, 64, 40, P31_TEX_WOOD, 0},
    {P31_KIND_OG, P31_PART_OG_CORNICE, -52.72f, -22.50f, 3.550f, 0.12f, 4.05f, 0.090f, 198, 182, 158, P31_TEX_STONE, 0},
    // Gruppe B: haus1 (6,80 m) Front Nord - Gesims + 4 Laeden
    {P31_KIND_OG, P31_PART_OG_CORNICE, -30.00f, -36.28f, 3.550f, 4.05f, 0.12f, 0.090f, 214, 196, 168, P31_TEX_STONE, 0},
    {P31_KIND_OG, P31_PART_OG_SHUTTER, -33.09f, -36.22f, 5.070f, 0.26f, 0.06f, 0.550f, 46, 74, 52, P31_TEX_WOOD, 0},
    {P31_KIND_OG, P31_PART_OG_SHUTTER, -31.39f, -36.22f, 5.070f, 0.26f, 0.06f, 0.550f, 46, 74, 52, P31_TEX_WOOD, 0},
    {P31_KIND_OG, P31_PART_OG_SHUTTER, -28.61f, -36.22f, 5.070f, 0.26f, 0.06f, 0.550f, 46, 74, 52, P31_TEX_WOOD, 0},
    {P31_KIND_OG, P31_PART_OG_SHUTTER, -26.91f, -36.22f, 5.070f, 0.26f, 0.06f, 0.550f, 46, 74, 52, P31_TEX_WOOD, 0},
    // Gruppe C: Balkon Schule Front-West (Platte + Gelaender)
    {P31_KIND_BALC, P31_PART_BALC_SLAB, -50.08f, -27.15f, 3.600f, 1.10f, 0.55f, 0.080f, 172, 168, 158, P31_TEX_STONE, 0},
    {P31_KIND_BALC, P31_PART_BALC_RAIL, -50.08f, -27.62f, 4.130f, 1.10f, 0.05f, 0.450f, 52, 54, 58, P31_TEX_METAL, 0},
    // Gruppe C: Balkon haus1 Front-West (Platte + Gelaender)
    {P31_KIND_BALC, P31_PART_BALC_SLAB, -32.24f, -35.85f, 3.600f, 1.10f, 0.55f, 0.080f, 172, 168, 158, P31_TEX_STONE, 0},
    {P31_KIND_BALC, P31_PART_BALC_RAIL, -32.24f, -35.38f, 4.130f, 1.10f, 0.05f, 0.450f, 52, 54, 58, P31_TEX_METAL, 0},
    // Gruppe C: Balkon Bank Rueckseite (Platte + Gelaender)
    {P31_KIND_BALC, P31_PART_BALC_SLAB, -19.00f, -45.65f, 3.600f, 1.10f, 0.55f, 0.080f, 172, 168, 158, P31_TEX_STONE, 0},
    {P31_KIND_BALC, P31_PART_BALC_RAIL, -19.00f, -46.12f, 4.130f, 1.10f, 0.05f, 0.450f, 52, 54, 58, P31_TEX_METAL, 0},
    // Gruppe C: Dachgaube Bank Front (Koerper + Dachkappe)
    {P31_KIND_BALC, P31_PART_DORM_BODY, -19.00f, -36.60f, 7.450f, 0.70f, 0.60f, 0.550f, 205, 198, 178, P31_TEX_PLASTER, 0},
    {P31_KIND_BALC, P31_PART_DORM_CAP, -19.00f, -36.60f, 8.060f, 0.85f, 0.75f, 0.120f, 146, 82, 64, P31_TEX_ROOF, 0},
    // Gruppe C: Dachgaube Schule Front (Koerper + Dachkappe)
    {P31_KIND_BALC, P31_PART_DORM_BODY, -47.00f, -26.10f, 7.450f, 0.70f, 0.60f, 0.550f, 226, 216, 192, P31_TEX_PLASTER, 0},
    {P31_KIND_BALC, P31_PART_DORM_CAP, -47.00f, -26.10f, 8.060f, 0.85f, 0.75f, 0.120f, 146, 82, 64, P31_TEX_ROOF, 0},
    // Gruppe C: Dachgaube haus1 Front (Koerper + Dachkappe)
    {P31_KIND_BALC, P31_PART_DORM_BODY, -30.00f, -36.55f, 7.150f, 0.70f, 0.60f, 0.500f, 214, 196, 168, P31_TEX_PLASTER, 0},
    {P31_KIND_BALC, P31_PART_DORM_CAP, -30.00f, -36.55f, 7.710f, 0.85f, 0.75f, 0.120f, 146, 82, 64, P31_TEX_ROOF, 0},
    // Gruppe D: Fallrohre an den Gebaeudeecken der Hauptgeschaefte
    {P31_KIND_DRAIN, P31_PART_DRAIN_PIPE, -12.82f, -35.72f, 3.400f, 0.07f, 0.07f, 3.400f, 58, 60, 64, P31_TEX_METAL, 0},
    {P31_KIND_DRAIN, P31_PART_DRAIN_PIPE, 1.30f, -35.72f, 2.600f, 0.07f, 0.07f, 2.600f, 58, 60, 64, P31_TEX_METAL, 0},
    {P31_KIND_DRAIN, P31_PART_DRAIN_PIPE, 14.30f, -35.72f, 2.500f, 0.07f, 0.07f, 2.500f, 58, 60, 64, P31_TEX_METAL, 0},
    {P31_KIND_DRAIN, P31_PART_DRAIN_PIPE, 14.70f, -28.63f, 2.400f, 0.07f, 0.07f, 2.400f, 58, 60, 64, P31_TEX_METAL, 0},
    // Gruppe D: Hausnummern-Leuchten ueber den 2,50-m-Tueren (glow)
    {P31_KIND_DRAIN, P31_PART_DRAIN_LAMP, -17.65f, -35.60f, 3.050f, 0.16f, 0.06f, 0.090f, 255, 214, 140, P31_TEX_FLAT, 1},
    {P31_KIND_DRAIN, P31_PART_DRAIN_LAMP, -4.15f, -35.60f, 3.050f, 0.16f, 0.06f, 0.090f, 255, 214, 140, P31_TEX_FLAT, 1},
    {P31_KIND_DRAIN, P31_PART_DRAIN_LAMP, 9.35f, -35.60f, 3.050f, 0.16f, 0.06f, 0.090f, 255, 214, 140, P31_TEX_FLAT, 1},
    {P31_KIND_DRAIN, P31_PART_DRAIN_LAMP, 21.35f, -28.75f, 3.050f, 0.16f, 0.06f, 0.090f, 255, 214, 140, P31_TEX_FLAT, 1}
};

// Host-Rueckruf (siehe Kopf). ctx wird unveraendert durchgereicht.
typedef int (*P31AddBoxFn)(void *ctx, float cx, float cy, float cz,
                           float hx, float hy, float hz,
                           int r, int g, int b, int texId, int glow);

struct P31Host {
    P31AddBoxFn addBox;
    void *ctx;
};

// Laufzustand: gebaute Box-Indizes je Tabelleneintrag (-1 = keine
// Box abgelehnt) plus ehrliche Zaehler fuer Test und Diagnose.
struct P31State {
    int built;
    int boxIdx[P31_BOX_COUNT];
    int builtBoxes;
};

static inline int p31BoxCount(void) {
    return P31_BOX_COUNT;
}

// Standort und Masse einer Tabellenbox lesen (1 = ok, 0 = falsch).
static inline int p31BoxDef(int idx, const P31Def **out) {
    if (idx < 0 || idx >= P31_BOX_COUNT) return 0;
    if (out == NULL) return 0;
    *out = &kP31Props[idx];
    return 1;
}

// Zustand nullen (Box-Indizes zuruecksetzen).
static inline void p31Reset(P31State *st) {
    int i;
    if (st == NULL) return;
    st->built = 0;
    for (i = 0; i < P31_BOX_COUNT; i++) st->boxIdx[i] = -1;
    st->builtBoxes = 0;
}

// Alle 48 Oberfassaden-Boxen einmalig an den Host melden: genau
// ein addBox je Tabelleneintrag, keine Wandkollisionen, kein
// Tick. Rueckgabe ist die Zahl erfolgreich gebuchter Boxen
// (0 ohne Zustand oder Host). Der Host muss VOR playerCpuStart
// aufgerufen werden, damit die Boxen statisch im Grid landen
// und danach 0 Laufzeit-CPU-Kosten verursachen.
static inline int p31Build(P31State *st, P31Host *host) {
    int i;
    int built = 0;
    if (st == NULL) return 0;
    p31Reset(st);
    if (host == NULL || host->addBox == NULL) return 0;
    for (i = 0; i < P31_BOX_COUNT; i++) {
        const P31Def *d = &kP31Props[i];
        int idx = host->addBox(host->ctx, d->x, d->y, d->cz,
                               d->hx, d->hy, d->hz,
                               d->r, d->g, d->b, d->texId, d->glow);
        st->boxIdx[i] = idx;
        if (idx >= 0) built++;
    }
    st->builtBoxes = built;
    st->built = 1;
    return built;
}

#endif // GTA_PS2_GFX_UPPER_FACADES_P31_H
