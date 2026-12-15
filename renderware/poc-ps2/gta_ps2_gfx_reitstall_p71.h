// Reitstall: Stallgebauede mit 3 offenen
// Boxentueren an der Hofseite, Firstdach bis
// 5,20 m und Heubodenklappe am Westgiebel,
// Paddock-Zaun aus Holzpfosten und 2-lagigen
// Schienen (offene Nordseite zum Stall),
// quadratischer Laufstall-Gehege-Rahmen
// (Corral) daneben, Sand-Reitplatz mit weissen
// Randbrettern, Sprungstaendern mit 2 Stangen,
// Aufstiegshilfe, 2 Traenken, Sattelkammer-
// Schuppen, gestuftem Misthaufen und 2 Leuchten
// (PS2-Grafik).
// Ursprung (0,0) = Hallenmittelpunkt, x Ost,
// y Nord. Alle Masse in Metern im echten
// 1:1-Massstab (Spieler 1,75 m). Reines C++98
// (ee-g++ 3.2.3), kein Heap, kein STL, keine
// Laufzeit-Trig: nur eine const-Tabelle und
// Host-Rueckrufe.
//
// Budget (statisch, 0 Laufzeit-Kosten): genau
// 46 Boxen (P71_BOX_COUNT = 46), 0 neue
// Wandkollisionen, 0 neue Texturen. Der
// Boot-Hook laeuft im Weltaufbau VOR dem
// Spieler-Block, also landen alle Boxen im
// statischen Bereich (< playerCpuStart) im
// gta_far_render-Grid: kein Tick, keine
// Updates, keine neuen Texturen im VRAM.
//
// Lage (gegen hesepe_real_data.h,
// village_data.h und alle Bestands-Header
// geprueft): Die Anlage steht suedwestlich
// der Halle auf freier Flaeche, Mitte
// (-140,-180): Stallgebauede
// x [-147,4,-132,6], y [-172,-165,6] (Dach),
// Paddock x [-147,1,-132,9], y [-180,2,-172],
// Corral x [-129,-122,9], y [-178,1,-171,9],
// Reitplatz x [-159,-149], y [-191,-183],
// Sattelkammer-Schuppen am Ostrand,
// Misthaufen westlich des Stalls und
// 2 Leuchten (Paddock-Suedwestecke und
// Reitplatz-Nordostecke). Kleinster Abstand
// jeder Box-Kante zu allen Strassenachsen
// aus den Real-Daten: ueber 80 m, zur
// Gleisachse Typ 5 ueber 1000 m (gefordert
// >= 5,5 m). Alle Gebaeude der Real-Daten
// und der Dorfwelt bleiben 3D-disjunkt frei
// (kleinster Abstand ueber 40 m, gefordert
// >= 3 m). Der Footprint liegt ausserhalb
// der Hallen-Ausschlusszone
// x [-45,45], y [-45,45]. Zu den
// Mittelpunkten aller Bestands-Pfeiler
// bleiben ueber 140 m Abstand von der
// Box-Kante (gefordert >= 25 m; Mitte zu
// Mitte ueber 160 m), und zu allen
// Bestands-Boxen gibt es keine
// 3D-Ueberlappung.
//
// Bestandteile (46 Boxen):
//   Gruppe A Stallgebaeude (12): Rueckwand
//     Nord, 2 Giebelwaende West/Ost und
//     4 Frontsegmente Sued (Waende
//     z 0,00..3,40) mit 3 offenen Boxtoren
//     dazwischen (Oeffnungen je 2,20 m
//     breit), Haupt-Dachplatte
//     (z 3,40..4,40) und Firstplatte
//     (z 4,40..5,20), Heubodenklappe am
//     Westgiebel (z 2,20..3,20), geoeffnete
//     Boxtuer flach vor dem Westsegment
//     (z 0,10..2,00) und ein Heuballen im
//     Stall (z 0,00..0,90).
//   Gruppe B Paddock und Corral (12):
//     Paddock-Zaun West/Sued/Ost mit je
//     2 Holzschienen (oberste Schiene
//     z 1,15..1,29, untere z 0,55..0,69),
//     Nordseite offen zum Stall, dazu
//     3 Eck-/Mittelpfosten an der
//     Suedseite (z 0,00..1,36) und der
//     quadratische Corral-Rahmen oestlich
//     des Paddocks (Sued/Ost/Nord-Schiene
//     z 1,00..1,14, Westseite offen).
//   Gruppe C Reitplatz (9): Sandplatte
//     (z 0,00..0,12) mit 4 weissen
//     Randbrettern (z 0,12..0,32), 2 rote
//     Sprungstaender auf der Platte
//     (z 0,12..1,52) mit oberer Stange
//     (z 1,18..1,30) und unterer Stange
//     (z 0,62..0,74) zwischen den
//     Staendern.
//   Gruppe D Hof und Leuchten (13):
//     2-stufige Aufstiegshilfe
//     (z 0,00..0,44 und 0,44..0,78),
//     2 Traenken (je z 0,00..0,50, eine im
//     Paddock, eine im Corral),
//     Sattelkammer-Schuppen (Koerper
//     z 0,00..2,20, Dachplatte
//     z 2,20..2,40, Tuerplatte suedlich
//     z 0,15..1,85), 2-stufiger Misthaufen
//     (z 0,00..0,50 und 0,50..0,96) und
//     2 Leuchten (Mast z 0,00..3,00 mit
//     warm-weissem Leuchtkopf glow = 1,
//     z 3,00..3,22).
//
// Host-Vertrag wie bei
// gta_ps2_gfx_stellwerk_p64.h: addBox meldet
// eine achsparallele Box (Mitte cx,cy,cz,
// Halbmase hx,hy,hz, Textur texId wie TEX_*
// in main_ps2.cpp, reine Farbe r,g,b,
// glow 1 = Leuchtflaeche) und gibt den
// stabilen Box-Index zurueck oder -1.
// Empfohlener Adapter: appendCpuBox plus
// texTop/texSide/glow setzen. Alle 46 Boxen
// sind achsparallele Literale (0
// Laufzeit-Trig). Innerhalb der Tabelle
// beruehren sich die Boxen nur an den
// konstruktiven Verbindungsflaechen
// (Wand/Dach, Schiene/Pfosten,
// Stange/Staender, Mast/Kopf).
#ifndef GTA_PS2_GFX_REITSTALL_P71_H
#define GTA_PS2_GFX_REITSTALL_P71_H

#include <stddef.h>

#define P71_BOX_COUNT 46
#define P71_STABLE_BOXES 12
#define P71_FENCE_BOXES 12
#define P71_ARENA_BOXES 9
#define P71_YARD_BOXES 13

// Gruppen der Tabelle (nur Doku, Zaehlung und Vorschau).
#define P71_KIND_STABLE 0
#define P71_KIND_FENCE 1
#define P71_KIND_ARENA 2
#define P71_KIND_YARD 3

// Teile je Gruppe (part-Feld der Tabelle).
#define P71_PART_WALL_N 0       // Stall: Rueckwand Nord
#define P71_PART_WALL_W 1       // Stall: Giebelwand West
#define P71_PART_WALL_E 2       // Stall: Giebelwand Ost
#define P71_PART_FRONT_W 3      // Stall: Frontsegment West
#define P71_PART_FRONT_M1 4     // Stall: Frontpfeiler West-Mitte
#define P71_PART_FRONT_M2 5     // Stall: Frontpfeiler Ost-Mitte
#define P71_PART_FRONT_E 6      // Stall: Frontsegment Ost
#define P71_PART_ROOF_MAIN 7    // Stall: Haupt-Dachplatte
#define P71_PART_ROOF_RIDGE 8   // Stall: Firstplatte
#define P71_PART_LOFT_DOOR 9    // Stall: Heubodenklappe Westgiebel
#define P71_PART_STALL_DOOR 10  // Stall: geoeffnete Boxtuer
#define P71_PART_HAY_BALE 11    // Stall: Heuballen innen
#define P71_PART_RAIL_W_UP 0    // Paddock: Schiene West oben
#define P71_PART_RAIL_W_LO 1    // Paddock: Schiene West unten
#define P71_PART_RAIL_S_UP 2    // Paddock: Schiene Sued oben
#define P71_PART_RAIL_S_LO 3    // Paddock: Schiene Sued unten
#define P71_PART_RAIL_E_UP 4    // Paddock: Schiene Ost oben
#define P71_PART_RAIL_E_LO 5    // Paddock: Schiene Ost unten
#define P71_PART_POST_SW 6      // Paddock: Pfosten Suedwest
#define P71_PART_POST_SM 7      // Paddock: Pfosten Suedmitte
#define P71_PART_POST_SE 8      // Paddock: Pfosten Suedost
#define P71_PART_CORRAL_S 9     // Corral: Schiene Sued
#define P71_PART_CORRAL_E 10    // Corral: Schiene Ost
#define P71_PART_CORRAL_N 11    // Corral: Schiene Nord
#define P71_PART_SLAB 0         // Reitplatz: Sandplatte
#define P71_PART_BORDER_N 1     // Reitplatz: Randbrett Nord
#define P71_PART_BORDER_S 2     // Reitplatz: Randbrett Sued
#define P71_PART_BORDER_W 3     // Reitplatz: Randbrett West
#define P71_PART_BORDER_E 4     // Reitplatz: Randbrett Ost
#define P71_PART_STD_A 5        // Sprung: Staender suedlich
#define P71_PART_STD_B 6        // Sprung: Staender noerdlich
#define P71_PART_POLE_UP 7      // Sprung: Stange oben
#define P71_PART_POLE_LO 8      // Sprung: Stange unten
#define P71_PART_MOUNT_LO 0     // Hof: Aufstiegshilfe Stufe unten
#define P71_PART_MOUNT_HI 1     // Hof: Aufstiegshilfe Stufe oben
#define P71_PART_TROUGH_1 2     // Hof: Traenke im Paddock
#define P71_PART_TROUGH_2 3     // Hof: Traenke im Corral
#define P71_PART_SHED_BODY 4    // Schuppen: Koerper
#define P71_PART_SHED_ROOF 5    // Schuppen: Dachplatte
#define P71_PART_SHED_DOOR 6    // Schuppen: Tuerplatte
#define P71_PART_MANURE_LO 7    // Misthaufen: Stufe unten
#define P71_PART_MANURE_HI 8    // Misthaufen: Stufe oben
#define P71_PART_LAMP_POST 9    // Leuchte: Stahlmast
#define P71_PART_LAMP_HEAD 10   // Leuchte: Leuchtkopf

// Texturen wie TEX_* in main_ps2.cpp (0 Stein, 3 Holz, 9 Metall).
#define P71_TEX_STONE 0
#define P71_TEX_WOOD 3
#define P71_TEX_METAL 9
#define P71_TEX_FLAT (-1)

struct P71Def {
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

// Die 46 Reitstall-Boxen in Baufolge (Meter, Ursprung
// Hallenmitte). Der _test vergleicht diese Tabelle
// zeilengenau mit dem Kompilat.
static const P71Def kP71Reitstall[P71_BOX_COUNT] = {
    {P71_KIND_STABLE, P71_PART_WALL_N, -140.00f, -166.15f, 1.70f, 7.00f, 0.15f, 1.70f, 150, 108, 68, P71_TEX_WOOD, 0},
    {P71_KIND_STABLE, P71_PART_WALL_W, -146.85f, -169.15f, 1.70f, 0.15f, 2.85f, 1.70f, 142, 100, 62, P71_TEX_WOOD, 0},
    {P71_KIND_STABLE, P71_PART_WALL_E, -133.15f, -169.15f, 1.70f, 0.15f, 2.85f, 1.70f, 142, 100, 62, P71_TEX_WOOD, 0},
    {P71_KIND_STABLE, P71_PART_FRONT_W, -145.70f, -171.85f, 1.70f, 1.00f, 0.15f, 1.70f, 158, 116, 74, P71_TEX_WOOD, 0},
    {P71_KIND_STABLE, P71_PART_FRONT_M1, -141.80f, -171.85f, 1.70f, 0.70f, 0.15f, 1.70f, 158, 116, 74, P71_TEX_WOOD, 0},
    {P71_KIND_STABLE, P71_PART_FRONT_M2, -138.20f, -171.85f, 1.70f, 0.70f, 0.15f, 1.70f, 158, 116, 74, P71_TEX_WOOD, 0},
    {P71_KIND_STABLE, P71_PART_FRONT_E, -134.30f, -171.85f, 1.70f, 1.00f, 0.15f, 1.70f, 158, 116, 74, P71_TEX_WOOD, 0},
    {P71_KIND_STABLE, P71_PART_ROOF_MAIN, -140.00f, -169.00f, 3.90f, 7.40f, 3.40f, 0.50f, 96, 84, 72, P71_TEX_METAL, 0},
    {P71_KIND_STABLE, P71_PART_ROOF_RIDGE, -140.00f, -169.00f, 4.80f, 7.00f, 2.20f, 0.40f, 84, 74, 64, P71_TEX_METAL, 0},
    {P71_KIND_STABLE, P71_PART_LOFT_DOOR, -147.06f, -169.00f, 2.70f, 0.06f, 0.90f, 0.50f, 46, 36, 26, P71_TEX_FLAT, 0},
    {P71_KIND_STABLE, P71_PART_STALL_DOOR, -145.70f, -172.23f, 1.05f, 1.00f, 0.05f, 0.95f, 120, 84, 50, P71_TEX_WOOD, 0},
    {P71_KIND_STABLE, P71_PART_HAY_BALE, -143.60f, -168.50f, 0.45f, 0.90f, 0.60f, 0.45f, 204, 172, 92, P71_TEX_WOOD, 0},
    {P71_KIND_FENCE, P71_PART_RAIL_W_UP, -147.00f, -176.00f, 1.22f, 0.06f, 4.00f, 0.07f, 150, 110, 72, P71_TEX_WOOD, 0},
    {P71_KIND_FENCE, P71_PART_RAIL_W_LO, -147.00f, -176.00f, 0.62f, 0.06f, 4.00f, 0.07f, 150, 110, 72, P71_TEX_WOOD, 0},
    {P71_KIND_FENCE, P71_PART_RAIL_S_UP, -140.00f, -180.00f, 1.22f, 6.94f, 0.06f, 0.07f, 150, 110, 72, P71_TEX_WOOD, 0},
    {P71_KIND_FENCE, P71_PART_RAIL_S_LO, -140.00f, -180.00f, 0.62f, 6.94f, 0.06f, 0.07f, 150, 110, 72, P71_TEX_WOOD, 0},
    {P71_KIND_FENCE, P71_PART_RAIL_E_UP, -133.00f, -176.00f, 1.22f, 0.06f, 4.00f, 0.07f, 150, 110, 72, P71_TEX_WOOD, 0},
    {P71_KIND_FENCE, P71_PART_RAIL_E_LO, -133.00f, -176.00f, 0.62f, 0.06f, 4.00f, 0.07f, 150, 110, 72, P71_TEX_WOOD, 0},
    {P71_KIND_FENCE, P71_PART_POST_SW, -147.15f, -180.15f, 0.68f, 0.09f, 0.09f, 0.68f, 130, 94, 60, P71_TEX_WOOD, 0},
    {P71_KIND_FENCE, P71_PART_POST_SM, -140.00f, -180.15f, 0.68f, 0.09f, 0.09f, 0.68f, 130, 94, 60, P71_TEX_WOOD, 0},
    {P71_KIND_FENCE, P71_PART_POST_SE, -132.85f, -180.15f, 0.68f, 0.09f, 0.09f, 0.68f, 130, 94, 60, P71_TEX_WOOD, 0},
    {P71_KIND_FENCE, P71_PART_CORRAL_S, -126.00f, -178.00f, 1.07f, 2.97f, 0.06f, 0.07f, 150, 110, 72, P71_TEX_WOOD, 0},
    {P71_KIND_FENCE, P71_PART_CORRAL_E, -123.00f, -174.97f, 1.07f, 0.06f, 2.97f, 0.07f, 150, 110, 72, P71_TEX_WOOD, 0},
    {P71_KIND_FENCE, P71_PART_CORRAL_N, -126.03f, -172.00f, 1.07f, 2.97f, 0.06f, 0.07f, 150, 110, 72, P71_TEX_WOOD, 0},
    {P71_KIND_ARENA, P71_PART_SLAB, -154.00f, -187.00f, 0.06f, 5.00f, 4.00f, 0.06f, 216, 200, 160, P71_TEX_STONE, 0},
    {P71_KIND_ARENA, P71_PART_BORDER_N, -154.00f, -183.08f, 0.22f, 5.00f, 0.08f, 0.10f, 240, 240, 238, P71_TEX_WOOD, 0},
    {P71_KIND_ARENA, P71_PART_BORDER_S, -154.00f, -190.92f, 0.22f, 5.00f, 0.08f, 0.10f, 240, 240, 238, P71_TEX_WOOD, 0},
    {P71_KIND_ARENA, P71_PART_BORDER_W, -158.92f, -187.00f, 0.22f, 0.08f, 3.84f, 0.10f, 240, 240, 238, P71_TEX_WOOD, 0},
    {P71_KIND_ARENA, P71_PART_BORDER_E, -149.08f, -187.00f, 0.22f, 0.08f, 3.84f, 0.10f, 240, 240, 238, P71_TEX_WOOD, 0},
    {P71_KIND_ARENA, P71_PART_STD_A, -154.00f, -188.50f, 0.82f, 0.15f, 0.15f, 0.70f, 184, 62, 42, P71_TEX_WOOD, 0},
    {P71_KIND_ARENA, P71_PART_STD_B, -154.00f, -185.50f, 0.82f, 0.15f, 0.15f, 0.70f, 184, 62, 42, P71_TEX_WOOD, 0},
    {P71_KIND_ARENA, P71_PART_POLE_UP, -154.00f, -187.00f, 1.24f, 0.07f, 1.35f, 0.06f, 204, 84, 56, P71_TEX_WOOD, 0},
    {P71_KIND_ARENA, P71_PART_POLE_LO, -154.00f, -187.00f, 0.68f, 0.07f, 1.35f, 0.06f, 238, 238, 234, P71_TEX_WOOD, 0},
    {P71_KIND_YARD, P71_PART_MOUNT_LO, -130.50f, -182.00f, 0.22f, 0.90f, 0.60f, 0.22f, 188, 188, 184, P71_TEX_STONE, 0},
    {P71_KIND_YARD, P71_PART_MOUNT_HI, -130.50f, -182.00f, 0.61f, 0.60f, 0.45f, 0.17f, 196, 196, 192, P71_TEX_STONE, 0},
    {P71_KIND_YARD, P71_PART_TROUGH_1, -145.50f, -178.80f, 0.25f, 1.10f, 0.35f, 0.25f, 102, 112, 106, P71_TEX_METAL, 0},
    {P71_KIND_YARD, P71_PART_TROUGH_2, -126.00f, -176.80f, 0.25f, 1.10f, 0.35f, 0.25f, 102, 112, 106, P71_TEX_METAL, 0},
    {P71_KIND_YARD, P71_PART_SHED_BODY, -126.00f, -182.50f, 1.10f, 2.00f, 1.50f, 1.10f, 152, 112, 72, P71_TEX_WOOD, 0},
    {P71_KIND_YARD, P71_PART_SHED_ROOF, -126.00f, -182.50f, 2.30f, 2.30f, 1.80f, 0.10f, 92, 80, 68, P71_TEX_METAL, 0},
    {P71_KIND_YARD, P71_PART_SHED_DOOR, -126.00f, -184.06f, 1.00f, 0.50f, 0.05f, 0.85f, 110, 78, 48, P71_TEX_WOOD, 0},
    {P71_KIND_YARD, P71_PART_MANURE_LO, -150.50f, -170.00f, 0.25f, 1.80f, 1.40f, 0.25f, 92, 72, 46, P71_TEX_FLAT, 0},
    {P71_KIND_YARD, P71_PART_MANURE_HI, -150.50f, -170.00f, 0.73f, 1.10f, 0.90f, 0.23f, 104, 84, 54, P71_TEX_FLAT, 0},
    {P71_KIND_YARD, P71_PART_LAMP_POST, -146.40f, -180.60f, 1.50f, 0.07f, 0.07f, 1.50f, 96, 100, 106, P71_TEX_METAL, 0},
    {P71_KIND_YARD, P71_PART_LAMP_HEAD, -146.40f, -180.60f, 3.11f, 0.22f, 0.22f, 0.11f, 255, 238, 200, P71_TEX_FLAT, 1},
    {P71_KIND_YARD, P71_PART_LAMP_POST, -148.40f, -182.20f, 1.50f, 0.07f, 0.07f, 1.50f, 96, 100, 106, P71_TEX_METAL, 0},
    {P71_KIND_YARD, P71_PART_LAMP_HEAD, -148.40f, -182.20f, 3.11f, 0.22f, 0.22f, 0.11f, 255, 238, 200, P71_TEX_FLAT, 1},
};

// Host-Rueckruf (siehe Kopf). ctx wird unveraendert durchgereicht.
typedef int (*P71AddBoxFn)(void *ctx, float cx, float cy, float cz,
                           float hx, float hy, float hz,
                           int texId, int r, int g, int b, int glow);

struct P71Host {
    P71AddBoxFn addBox;
    void *ctx;
};

// Laufzustand: gebaute Box-Indizes je Tabelleneintrag (-1 =
// keine Box abgelehnt) plus ehrliche Zaehler fuer Test und
// Diagnose.
struct P71State {
    int built;
    int boxIdx[P71_BOX_COUNT];
    int builtBoxes;
};

static inline int p71BoxCount(void) {
    return P71_BOX_COUNT;
}

// Standort und Masse einer Tabellenbox lesen (1 = ok, 0 = falsch).
static inline int p71BoxDef(int idx, const P71Def **out) {
    if (idx < 0 || idx >= P71_BOX_COUNT) return 0;
    if (out == NULL) return 0;
    *out = &kP71Reitstall[idx];
    return 1;
}

// Zustand nullen (Box-Indizes zuruecksetzen).
static inline void p71Reset(P71State *st) {
    int i;
    if (st == NULL) return;
    st->built = 0;
    for (i = 0; i < P71_BOX_COUNT; i++) st->boxIdx[i] = -1;
    st->builtBoxes = 0;
}

// Alle 46 Reitstall-Boxen einmalig an den Host melden:
// genau ein addBox je Tabelleneintrag, keine
// Wandkollisionen, kein Tick. Rueckgabe ist die Zahl
// erfolgreich gebuchter Boxen (0 ohne Zustand oder
// Host). Der Host muss VOR dem Spieler-Block
// aufgerufen werden, damit die Boxen statisch im
// Grid landen.
static inline int p71Build(P71State *st, P71Host *host) {
    int i;
    int built = 0;
    if (st == NULL) return 0;
    p71Reset(st);
    if (host == NULL || host->addBox == NULL) return 0;
    for (i = 0; i < P71_BOX_COUNT; i++) {
        const P71Def *d = &kP71Reitstall[i];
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

#endif // GTA_PS2_GFX_REITSTALL_P71_H
