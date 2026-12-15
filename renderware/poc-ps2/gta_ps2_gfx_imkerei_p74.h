// Imkerei: Schleuderhaeuschchen mit offener Front
// (Waende 3,0 m, First 4,3 m) und Leuchtschild, 4 farbige
// Bienenstoecke (blau/weiss/gruen/gelb) auf eigenen Staen-
// dern mit Deckeln und Flugbrettern, Wabenregal mit 2 bern-
// steinernen Wabenplatten an der Ostgrenze, lange Bienen-Tranke mit blauer Wasserflaeche vor dem Suedzaun,
// boxy Honigschleuder mit Deckel und Kurbel vor dem Haus-
// eingang, Zaun mit blauem Tor und 2 Hofleuchten
// (glow = 1) (PS2-Grafik).
// Ursprung (0,0) = Hallenmittelpunkt, x Ost, y Nord. Alle
// Masse in Metern im echten 1:1-Massstab (Spieler 1,75 m).
// Reines C++98 (ee-g++ 3.2.3), kein Heap, kein STL, keine
// Laufzeit-Trig: nur eine const-Tabelle und Host-Rueckrufe.
//
// Budget (statisch, 0 Laufzeit-Kosten): genau 46 Boxen
// (P74_BOX_COUNT = 46), 0 neue Wandkollisionen, 0 neue
// Texturen. Der Boot-Hook laeuft im Weltaufbau VOR dem
// Spieler-Block, also landen alle Boxen im statischen
// Bereich (< playerCpuStart) im gta_far_render-Grid:
// kein Tick, keine Updates, keine neuen Texturen im VRAM.
//
// Lage (gegen hesepe_real_data.h, village_data.h mit
// kOsmRoadSegs/kVillageBuildings und alle Bestands-
// Header geprueft): Die Imkerei steht nordostlich der
// Halle auf freier Wiese, Mitte (420,250), Fussabdruck
// x [402,00..438,00], y [238,95..259,22]: Schleuder-
// haeuschchen im Nordwesten, 4 farbige Stoecke in einer
// Reihe suedlich davon, Schleuder vor dem Hauseingang,
// Wabenregal an der Ostgrenze, Tranke vor dem Suedzaun,
// Leuchten am Tor und an der Nordostecke. Kleinster
// Abstand jeder Box-Kante zu allen Strassenachsen:
// ueber 20 m zu den OSM-Achsen und ueber 146 m zu den
// Real-Achsen (gefordert >= 4,5 m), zur Gleisachse
// (Typ 5) ueber 700 m fern (gefordert >= 5,5 m). Zu
// allen Gebaeuden beider Tabellen bleiben ueber 28 m
// Abstand (gefordert >= 3 m, 3D-disjunkt). Der
// Footprint liegt ausserhalb der Hallen-Ausschluss-
// zone x [-45,45], y [-45,45]. Zu den Mittelpunkten
// aller Bestands-Pfeiler bleiben ueber 130 m Abstand
// von der Box-Kante (gefordert >= 25 m), und zu allen
// Bestands-Boxen gibt es keine 3D-Ueberlappung.
// Boden: Alle Boxen stehen mit z-Unterkante 0,00 m auf
// der ebenen PS2-Bodenflaeche; die Web-Fassung setzt
// jede Untergruppe exakt auf heightAt(x, z).
//
// Bestandteile (46 Boxen):
//   Gruppe A Schleuderhaus (7): Bodenplatte, Rueck-
//     wand und 2 Seitenwaende (z 0,00..3,00), offene
//     Front nach Sueden, Dach in 2 Stufen bis zum
//     First bei z 4,30 und Leuchtschild (glow = 1).
//   Gruppe B Bienenstoecke (20): 4 Stoecke in fari-
//     gen Farben (blau, weiss, gruen, gelb), je Stand
//     (z 0,00..0,50), 2 gestuften Koerpern
//     (z 0,50..1,46), Deckel (z 1,46..1,66) und Flug-
//     brett an der Suedfront (z 0,50..0,62).
//   Gruppe C Wabenregal (6): 2 Seitenwaende
//     (z 0,00..2,00), 2 Regalbretter (z 0,40..0,60 und
//     1,20..1,40) mit bernsteinernen Wabenplatten
//     (z 0,60..1,20 und 1,40..2,00).
//   Gruppe D Tranke (3): langer Trogkoerper auf einer
//     Stuetze (z 0,00..0,65) mit blauer Wasserflaeche
//     (z 0,62..0,74) fuer die Bienen.
//   Gruppe E Schleuder (3): Trommel (z 0,00..1,20),
//     Deckel (z 1,20..1,36) und Kurbel (z 1,36..1,50)
//     vor dem Hauseingang.
//   Gruppe F Zaun und Tor (3): Platten an der Sued-
//     grenze (z 0,00..1,60) mit blauem Eingangstor.
//   Gruppe G Leuchten (4): 2 Stahlmasten (Schaft
//     z 0,00..3,20) mit warm-weissen Leuchtkopfen
//     (glow = 1, z 3,20..3,42).
//
// Host-Vertrag wie bei gta_ps2_gfx_stellwerk_p64.h:
// addBox meldet eine achsparallele Box (Mitte cx,cy,cz,
// Halbmase hx,hy,hz, Textur texId wie TEX_* in
// main_ps2.cpp, reine Farbe r,g,b, glow 1 = Leucht-
// flaeche) und gibt den stabilen Box-Index zurueck oder
// -1. Empfohlener Adapter: appendCpuBox plus
// texTop/texSide/glow setzen. Alle 46 Boxen sind
// achsparallele Literale (0 Laufzeit-Trig). Innerhalb
// der Tabelle beruehren sich die Boxen nur an den
// konstruktiven Verbindungsflaechen (Schichten,
// Dachstufen, Stand/Koerper, Deckel, Regalplatten,
// Mast/Leuchtkopf).
#ifndef GTA_PS2_GFX_IMKEREI_P74_H
#define GTA_PS2_GFX_IMKEREI_P74_H

#include <stddef.h>

#define P74_BOX_COUNT 46
#define P74_HOUSE_BOXES 7
#define P74_HIVE_BOXES 20
#define P74_SHELF_BOXES 6
#define P74_TROUGH_BOXES 3
#define P74_EXTRACTOR_BOXES 3
#define P74_FENCE_BOXES 3
#define P74_LAMP_BOXES 4

// Gruppen der Tabelle (nur Doku, Zaehlung und Vorschau).
#define P74_KIND_HOUSE 0
#define P74_KIND_HIVE 1
#define P74_KIND_SHELF 2
#define P74_KIND_TROUGH 3
#define P74_KIND_EXTRACTOR 4
#define P74_KIND_FENCE 5
#define P74_KIND_LAMP 6

// Teile je Gruppe (part-Feld der Tabelle).
#define P74_PART_FLOOR 0        // Haus: Bodenplatte
#define P74_PART_WALL_BACK 1    // Haus: Rueckwand Nord
#define P74_PART_WALL_WEST 2    // Haus: Seitenwand West
#define P74_PART_WALL_EAST 3    // Haus: Seitenwand Ost
#define P74_PART_ROOF_1 4       // Haus: Dachstufe 1
#define P74_PART_ROOF_RIDGE 5   // Haus: Dachstufe First
#define P74_PART_SIGN 6         // Haus: Leuchtschild
#define P74_PART_STAND 0        // Stock: Stand
#define P74_PART_BOX_LOW 1      // Stock: Koerper unten
#define P74_PART_BOX_HIGH 2     // Stock: Koerper oben
#define P74_PART_LID 3          // Stock: Deckel
#define P74_PART_BOARD 4        // Stock: Flugbrett
#define P74_PART_PANEL_S 0      // Regal: Seitenwand suedlich
#define P74_PART_PANEL_N 1      // Regal: Seitenwand noerdlich
#define P74_PART_PLANK_LOW 2    // Regal: Brett unten
#define P74_PART_PLANK_HIGH 3   // Regal: Brett oben
#define P74_PART_COMB_LOW 4     // Regal: Wabenplatte unten
#define P74_PART_COMB_HIGH 5    // Regal: Wabenplatte oben
#define P74_PART_BODY 0         // Tranke: Trogkoerper
#define P74_PART_WATER 1        // Tranke: Wasserflaeche
#define P74_PART_SUPPORT 2      // Tranke: Stuetze
#define P74_PART_DRUM 0         // Schleuder: Trommel
#define P74_PART_LID_TOP 1      // Schleuder: Deckel
#define P74_PART_CRANK 2        // Schleuder: Kurbel
#define P74_PART_FENCE_SW 0     // Zaun: Suedfeld West
#define P74_PART_GATE 1         // Zaun: Eingangstor
#define P74_PART_FENCE_SE 2     // Zaun: Suedfeld Ost
#define P74_PART_POST 0         // Leuchte: Stahlmast
#define P74_PART_HEAD 1         // Leuchte: Leuchtkopf

// Texturen wie TEX_* in main_ps2.cpp (0 Stein, 3 Holz, 9 Metall).
#define P74_TEX_STONE 0
#define P74_TEX_WOOD 3
#define P74_TEX_METAL 9
#define P74_TEX_FLAT (-1)

struct P74Def {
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

// Die 46 Imkerei-Boxen in Baufolge (Meter, Ursprung
// Hallenmitte). Der _test vergleicht diese Tabelle
// zeilengenau mit dem Kompilat.
static const P74Def kP74Imkerei[P74_BOX_COUNT] = {
    {P74_KIND_HOUSE, P74_PART_FLOOR, 411.0f, 255.0f, 0.075f, 5.0f, 3.0f, 0.075f, 150, 146, 138, P74_TEX_STONE, 0},
    {P74_KIND_HOUSE, P74_PART_WALL_BACK, 411.0f, 257.8f, 1.575f, 4.6f, 0.2f, 1.425f, 214, 182, 120, P74_TEX_WOOD, 0},
    {P74_KIND_HOUSE, P74_PART_WALL_WEST, 406.2f, 255.0f, 1.575f, 0.2f, 3.0f, 1.425f, 204, 172, 110, P74_TEX_WOOD, 0},
    {P74_KIND_HOUSE, P74_PART_WALL_EAST, 415.8f, 255.0f, 1.575f, 0.2f, 3.0f, 1.425f, 204, 172, 110, P74_TEX_WOOD, 0},
    {P74_KIND_HOUSE, P74_PART_ROOF_1, 411.0f, 255.0f, 3.3f, 5.6f, 3.4f, 0.3f, 78, 84, 94, P74_TEX_METAL, 0},
    {P74_KIND_HOUSE, P74_PART_ROOF_RIDGE, 411.0f, 255.0f, 3.95f, 5.4f, 1.6f, 0.35f, 68, 74, 84, P74_TEX_METAL, 0},
    {P74_KIND_HOUSE, P74_PART_SIGN, 411.0f, 251.55f, 2.7f, 2.4f, 0.05f, 0.35f, 255, 238, 200, P74_TEX_FLAT, 1},
    {P74_KIND_HIVE, P74_PART_STAND, 405.5f, 245.0f, 0.25f, 0.85f, 0.65f, 0.25f, 110, 82, 52, P74_TEX_WOOD, 0},
    {P74_KIND_HIVE, P74_PART_BOX_LOW, 405.5f, 245.0f, 0.76f, 0.8f, 0.6f, 0.26f, 62, 108, 182, P74_TEX_WOOD, 0},
    {P74_KIND_HIVE, P74_PART_BOX_HIGH, 405.5f, 245.0f, 1.24f, 0.74f, 0.55f, 0.22f, 80, 128, 200, P74_TEX_WOOD, 0},
    {P74_KIND_HIVE, P74_PART_LID, 405.5f, 245.0f, 1.56f, 0.88f, 0.66f, 0.1f, 196, 204, 210, P74_TEX_METAL, 0},
    {P74_KIND_HIVE, P74_PART_BOARD, 405.5f, 244.05f, 0.56f, 0.7f, 0.35f, 0.06f, 196, 164, 112, P74_TEX_WOOD, 0},
    {P74_KIND_HIVE, P74_PART_STAND, 414.0f, 245.0f, 0.25f, 0.85f, 0.65f, 0.25f, 110, 82, 52, P74_TEX_WOOD, 0},
    {P74_KIND_HIVE, P74_PART_BOX_LOW, 414.0f, 245.0f, 0.76f, 0.8f, 0.6f, 0.26f, 238, 236, 228, P74_TEX_WOOD, 0},
    {P74_KIND_HIVE, P74_PART_BOX_HIGH, 414.0f, 245.0f, 1.24f, 0.74f, 0.55f, 0.22f, 246, 244, 238, P74_TEX_WOOD, 0},
    {P74_KIND_HIVE, P74_PART_LID, 414.0f, 245.0f, 1.56f, 0.88f, 0.66f, 0.1f, 150, 156, 162, P74_TEX_METAL, 0},
    {P74_KIND_HIVE, P74_PART_BOARD, 414.0f, 244.05f, 0.56f, 0.7f, 0.35f, 0.06f, 196, 164, 112, P74_TEX_WOOD, 0},
    {P74_KIND_HIVE, P74_PART_STAND, 422.5f, 245.0f, 0.25f, 0.85f, 0.65f, 0.25f, 110, 82, 52, P74_TEX_WOOD, 0},
    {P74_KIND_HIVE, P74_PART_BOX_LOW, 422.5f, 245.0f, 0.76f, 0.8f, 0.6f, 0.26f, 78, 146, 82, P74_TEX_WOOD, 0},
    {P74_KIND_HIVE, P74_PART_BOX_HIGH, 422.5f, 245.0f, 1.24f, 0.74f, 0.55f, 0.22f, 94, 162, 96, P74_TEX_WOOD, 0},
    {P74_KIND_HIVE, P74_PART_LID, 422.5f, 245.0f, 1.56f, 0.88f, 0.66f, 0.1f, 196, 204, 210, P74_TEX_METAL, 0},
    {P74_KIND_HIVE, P74_PART_BOARD, 422.5f, 244.05f, 0.56f, 0.7f, 0.35f, 0.06f, 196, 164, 112, P74_TEX_WOOD, 0},
    {P74_KIND_HIVE, P74_PART_STAND, 431.0f, 245.0f, 0.25f, 0.85f, 0.65f, 0.25f, 110, 82, 52, P74_TEX_WOOD, 0},
    {P74_KIND_HIVE, P74_PART_BOX_LOW, 431.0f, 245.0f, 0.76f, 0.8f, 0.6f, 0.26f, 230, 184, 52, P74_TEX_WOOD, 0},
    {P74_KIND_HIVE, P74_PART_BOX_HIGH, 431.0f, 245.0f, 1.24f, 0.74f, 0.55f, 0.22f, 242, 200, 72, P74_TEX_WOOD, 0},
    {P74_KIND_HIVE, P74_PART_LID, 431.0f, 245.0f, 1.56f, 0.88f, 0.66f, 0.1f, 190, 150, 44, P74_TEX_METAL, 0},
    {P74_KIND_HIVE, P74_PART_BOARD, 431.0f, 244.05f, 0.56f, 0.7f, 0.35f, 0.06f, 196, 164, 112, P74_TEX_WOOD, 0},
    {P74_KIND_SHELF, P74_PART_PANEL_S, 434.5f, 252.6f, 1.0f, 0.4f, 0.08f, 1.0f, 110, 82, 52, P74_TEX_WOOD, 0},
    {P74_KIND_SHELF, P74_PART_PANEL_N, 434.5f, 257.4f, 1.0f, 0.4f, 0.08f, 1.0f, 110, 82, 52, P74_TEX_WOOD, 0},
    {P74_KIND_SHELF, P74_PART_PLANK_LOW, 434.5f, 255.0f, 0.5f, 0.45f, 2.32f, 0.1f, 196, 164, 112, P74_TEX_WOOD, 0},
    {P74_KIND_SHELF, P74_PART_PLANK_HIGH, 434.5f, 255.0f, 1.3f, 0.45f, 2.32f, 0.1f, 196, 164, 112, P74_TEX_WOOD, 0},
    {P74_KIND_SHELF, P74_PART_COMB_LOW, 434.5f, 255.0f, 0.9f, 0.28f, 2.3f, 0.3f, 240, 180, 60, P74_TEX_WOOD, 0},
    {P74_KIND_SHELF, P74_PART_COMB_HIGH, 434.5f, 255.0f, 1.7f, 0.28f, 2.3f, 0.3f, 248, 196, 84, P74_TEX_WOOD, 0},
    {P74_KIND_TROUGH, P74_PART_BODY, 420.0f, 240.5f, 0.435f, 3.0f, 0.45f, 0.185f, 120, 104, 78, P74_TEX_WOOD, 0},
    {P74_KIND_TROUGH, P74_PART_WATER, 420.0f, 240.5f, 0.68f, 2.8f, 0.32f, 0.06f, 120, 190, 230, P74_TEX_FLAT, 0},
    {P74_KIND_TROUGH, P74_PART_SUPPORT, 420.0f, 240.5f, 0.125f, 0.25f, 0.5f, 0.125f, 110, 82, 52, P74_TEX_WOOD, 0},
    {P74_KIND_EXTRACTOR, P74_PART_DRUM, 411.0f, 248.5f, 0.6f, 0.55f, 0.55f, 0.6f, 176, 182, 188, P74_TEX_METAL, 0},
    {P74_KIND_EXTRACTOR, P74_PART_LID_TOP, 411.0f, 248.5f, 1.28f, 0.62f, 0.62f, 0.08f, 96, 100, 106, P74_TEX_METAL, 0},
    {P74_KIND_EXTRACTOR, P74_PART_CRANK, 411.45f, 248.5f, 1.43f, 0.5f, 0.07f, 0.07f, 62, 64, 68, P74_TEX_METAL, 0},
    {P74_KIND_FENCE, P74_PART_FENCE_SW, 408.0f, 239.0f, 0.8f, 6.0f, 0.05f, 0.8f, 96, 104, 110, P74_TEX_METAL, 0},
    {P74_KIND_FENCE, P74_PART_GATE, 416.0f, 239.0f, 0.8f, 2.0f, 0.05f, 0.8f, 52, 96, 150, P74_TEX_METAL, 0},
    {P74_KIND_FENCE, P74_PART_FENCE_SE, 428.0f, 239.0f, 0.8f, 10.0f, 0.05f, 0.8f, 96, 104, 110, P74_TEX_METAL, 0},
    {P74_KIND_LAMP, P74_PART_POST, 404.0f, 241.0f, 1.6f, 0.07f, 0.07f, 1.6f, 96, 100, 106, P74_TEX_METAL, 0},
    {P74_KIND_LAMP, P74_PART_HEAD, 404.0f, 241.0f, 3.31f, 0.22f, 0.22f, 0.11f, 255, 238, 200, P74_TEX_FLAT, 1},
    {P74_KIND_LAMP, P74_PART_POST, 436.0f, 259.0f, 1.6f, 0.07f, 0.07f, 1.6f, 96, 100, 106, P74_TEX_METAL, 0},
    {P74_KIND_LAMP, P74_PART_HEAD, 436.0f, 259.0f, 3.31f, 0.22f, 0.22f, 0.11f, 255, 238, 200, P74_TEX_FLAT, 1},
};

// Host-Rueckruf (siehe Kopf). ctx wird unveraendert durchgereicht.
typedef int (*P74AddBoxFn)(void *ctx, float cx, float cy, float cz,
                           float hx, float hy, float hz,
                           int texId, int r, int g, int b, int glow);

struct P74Host {
    P74AddBoxFn addBox;
    void *ctx;
};

// Laufzustand: gebaute Box-Indizes je Tabelleneintrag (-1 =
// keine Box abgelehnt) plus ehrliche Zaehler fuer Test und
// Diagnose.
struct P74State {
    int built;
    int boxIdx[P74_BOX_COUNT];
    int builtBoxes;
};

static inline int p74BoxCount(void) {
    return P74_BOX_COUNT;
}

// Standort und Masse einer Tabellenbox lesen (1 = ok, 0 = falsch).
static inline int p74BoxDef(int idx, const P74Def **out) {
    if (idx < 0 || idx >= P74_BOX_COUNT) return 0;
    if (out == NULL) return 0;
    *out = &kP74Imkerei[idx];
    return 1;
}

// Zustand nullen (Box-Indizes zuruecksetzen).
static inline void p74Reset(P74State *st) {
    int i;
    if (st == NULL) return;
    st->built = 0;
    for (i = 0; i < P74_BOX_COUNT; i++) st->boxIdx[i] = -1;
    st->builtBoxes = 0;
}

// Alle 46 Imkerei-Boxen einmalig an den Host melden:
// genau ein addBox je Tabelleneintrag, keine
// Wandkollisionen, kein Tick. Rueckgabe ist die Zahl
// erfolgreich gebuchter Boxen (0 ohne Zustand oder Host).
// Der Host muss VOR dem Spieler-Block aufgerufen werden,
// damit die Boxen statisch im Grid landen.
static inline int p74Build(P74State *st, P74Host *host) {
    int i;
    int built = 0;
    if (st == NULL) return 0;
    p74Reset(st);
    if (host == NULL || host->addBox == NULL) return 0;
    for (i = 0; i < P74_BOX_COUNT; i++) {
        const P74Def *d = &kP74Imkerei[i];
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

#endif // GTA_PS2_GFX_IMKEREI_P74_H
