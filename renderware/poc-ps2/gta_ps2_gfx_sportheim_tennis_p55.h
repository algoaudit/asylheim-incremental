// Vereins-Verkaufsbude, Tennisplatz-Anlage, Fitness-Geruest
// und Wegleuchten am Sportheim (PS2 AAA Grafik-Pfeiler 55,
// echter 1:1-Massstab; Spieler 1,75 m, Bulli 2,15 m;
// Ursprung (0,0) = Hallenmittelpunkt, x Ost, y Nord).
// Reines C++98 (ee-g++ 3.2.3), kein Heap, kein STL, keine
// Laufzeit-Trig: nur eine const-Tabelle und Host-Rueckrufe.
//
// Budget (50-FPS-Garantie): genau 46 statische Boxen
// (P55_BOX_COUNT = 46), 0 neue Wandkollisionen. Der Boot-
// Hook laeuft im Weltaufbau VOR dem Spieler-Block und vor
// dem Spatial-Grid (boxSpatialBootHook), also landen alle
// Boxen im statischen Bereich (< playerCpuStart) im
// gta_far_render-Grid: 0 Laufzeit-CPU-Kosten pro Bild,
// kein Tick, keine Updates, keine neuen Texturen im VRAM.
//
// Bestandteile (46 Boxen, 4 Gruppen):
//   Gruppe A (14): Holz-Verkaufsbude "BRATWURST &
//     GETRAENKE" noerdlich hinter der Sportplatz-Tribuehne
//     (Anlage Mitte (83,5), Verkaufsluke nach Sueden zum
//     Spielfeld): Bodenplatte, Rueck- und Seitenwaende bis
//     2,65 m, Tresen mit Platte bei 0,95..1,00 m, warm
//     beleuchtete Tresen-Rueckwand (glow = 1, z 1,05..2,10 m)
//     im Innenraum, hochgeklappte Holz-Klappe als Vordach
//     (z 2,20..2,45 m) ueber der Luke, weisses Schildband
//     (z 2,45..2,65 m) und gestuftes Satteldach aus zwei
//     Platten mit Firstkappe bis 3,05 m. Zwei 1,08-m-
//     Stehtische stehen vor der Bude an der Klappe.
//   Gruppe B (14): Aschen-Tennisplatz westlich der
//     Tribuehne (Mitte (42,14), Laengsachse Ost-West):
//     roetlicher Ziegelmehl-Belag (z 0,00..0,04 m, 28 x 14 m
//     mit Auslauf), 2 Netzpfosten (Oberkante 1,07 m) mit
//     gespanntem Netzband (z 0,05..0,98 m) auf der
//     Mittelachse x = 42, dunkelgruene Windschutz-Blenden
//     am Nord- und Sued-Zaun (z 0,20..2,15 m) und ein
//     erhoehter Schiedsrichterstuhl ostseits des Netzes
//     (4 Beine auf dem Belag, Sitzdeck bei 1,75 m, Lehne
//     bis 2,25 m, Fussrost und Schutzholm an den Westbeinen).
//   Gruppe C (10): Outdoor-Fitness-Geruest zwischen
//     Tennisplatz und Tribuehne (Mitte (60,-1)): dunkle
//     Fallschutz-Matte (z 0,00..0,04 m), 4 verzinkte
//     Stahlpfosten (Oberkante 2,45 m) als verschweisster
//     Rahmen, ueberstehende Klimmzug-Stange (Oberkante
//     2,25 m) an den Nordpfosten, 2 Parallel-Barren
//     (Oberkante 1,28 m) auf den Pfostenachsen und eine
//     Uebungs-Infotafel (z 0,90..1,85 m) auf Mittelpfosten
//     am Suedrand der Matte.
//   Gruppe D (8 = 4x2): 4 anthrazitfarbene Wegleuchten
//     (Koerper 0,00..3,20 m) mit warm-weissem LED-Kopf
//     (glow = 1, z 3,20..3,40 m) entlang der Ostkante des
//     Sportplatzes auf x = 96,5 (y = -16, -5, 6 und 17).
//
// Lage und Freiraum: Die Anlage liegt auf der freien
// Sport-Gruenflaeche noerdlich und westlich der Tribuehne
// (P38, Dach y -5,3..-0,9) und des Sportheims (83,-24,5).
// Das Spielfeld suedlich der Tribuehne, die Spielstand-
// Tafel (92,5,-4,5), die Tuerachsen und alle Zufahrten
// bleiben frei; zur Pergola-Fläche (70,16) bleiben
// mindestens 5 m Abstand. Alle Box-Ecken halten ueber
// 15 m Abstand zu jeder Strassenmittellinie der 154
// echten Segmente aus hesepe_real_data.h (Pflichtmass
// 4,5 m ist damit weit uebererfuellt) und stehen 3D-
// disjunkt zu allen 219 Gebaeuden der echten Tabelle, zu
// allen Kern-Gebaeuden der Dorf-Tabelle (Sportheim
// eingeschlossen), zur LAB-Halle, zum Bulli-Start und zu
// allen Bestands-Boxen der uebrigen Grafik-Module.
//
// Host-Vertrag wie bei gta_ps2_gfx_streetlife_p19.h:
// addBox meldet eine achsparallele Box (Mitte cx,cy,cz,
// Halbmase hx,hy,hz, Textur texId wie TEX_* in
// main_ps2.cpp, reine Farbe r,g,b, glow 1 = Leucht-
// flaeche) und gibt den stabilen Box-Index zurueck oder
// -1. Empfohlener Adapter: appendCpuBox plus
// texTop/texSide/glow setzen. Alle 46 Boxen sind
// achsparallele Literale (0 Laufzeit-Trig).
#ifndef GTA_PS2_GFX_SPORTHEIM_TENNIS_P55_H
#define GTA_PS2_GFX_SPORTHEIM_TENNIS_P55_H

#include <stddef.h>

#define P55_BOX_COUNT 46
#define P55_KIOSK_BOXES 14
#define P55_TENNIS_BOXES 14
#define P55_FITNESS_BOXES 10
#define P55_LAMP_BOXES 8

// Arten der Tabelle (nur Doku, Zaehlung und Vorschau).
#define P55_KIND_KIOSK 0
#define P55_KIND_TENNIS 1
#define P55_KIND_FITNESS 2
#define P55_KIND_LAMP 3

// Teile je Gruppe (part-Feld der Tabelle).
#define P55_PART_K_DECK 0        // Bude: Bodenplatte (0,00..0,12 m)
#define P55_PART_K_BACK 1        // Bude: Rueckwand Nord (bis 2,65 m)
#define P55_PART_K_WALL_W 2      // Bude: Seitenwand West
#define P55_PART_K_WALL_E 3      // Bude: Seitenwand Ost
#define P55_PART_K_COUNTER 4     // Bude: Tresen-Korpus (bis 0,95 m)
#define P55_PART_K_TOP 5         // Bude: Tresenplatte (0,95..1,00 m)
#define P55_PART_K_GLOW 6        // Bude: beleuchtete Rueckwand (glow)
#define P55_PART_K_HATCH 7       // Bude: Klappe als Vordach (2,20..2,45)
#define P55_PART_K_SIGN 8        // Bude: Schildband (2,45..2,65 m)
#define P55_PART_K_ROOF_S 9      // Bude: Satteldach-Suedplatte
#define P55_PART_K_ROOF_N 10     // Bude: Satteldach Nordplatte
#define P55_PART_K_RIDGE 11      // Bude: Firstkappe (bis 3,05 m)
#define P55_PART_K_TABLE 12      // Bude: Stehtisch (1,08 m, 2 Stueck)
#define P55_PART_T_SURFACE 0     // Tennis: Ziegelmehl-Belag (0,00..0,04)
#define P55_PART_T_POST 1        // Tennis: Netzpfosten (bis 1,07 m, 2)
#define P55_PART_T_NET 2         // Tennis: Netzband (0,05..0,98 m)
#define P55_PART_T_BLIND 3       // Tennis: Windschutz (0,20..2,15 m, 2)
#define P55_PART_T_LEG 4         // Stuhl: Bein (4 Stueck, auf Belag)
#define P55_PART_T_DECK 5        // Stuhl: Sitzdeck (Oberkante 1,75 m)
#define P55_PART_T_BACKREST 6    // Stuhl: Lehne (bis 2,25 m)
#define P55_PART_T_FOOT 7        // Stuhl: Fussrost an den Westbeinen
#define P55_PART_T_RAIL 8        // Stuhl: Schutzholm an den Westbeinen
#define P55_PART_C_MAT 0         // Fitness: Fallschutz-Matte (0,00..0,04)
#define P55_PART_C_POST 1        // Fitness: Stahlpfosten (bis 2,45 m, 4)
#define P55_PART_C_PULLUP 2      // Fitness: Klimmzug-Stange (bis 2,25 m)
#define P55_PART_C_PARALLEL 3    // Fitness: Parallel-Barren (bis 1,28 m, 2)
#define P55_PART_C_BOARD 4       // Fitness: Info-Tafel (0,90..1,85 m)
#define P55_PART_C_BOARDPOST 5   // Fitness: Tafel-Mittelpfosten
#define P55_PART_L_BODY 0        // Leuchte: anthrazit-Koerper (bis 3,20 m)
#define P55_PART_L_HEAD 1        // Leuchte: LED-Kopf (glow, 3,20..3,40 m)

// Texturen wie TEX_* in main_ps2.cpp (0 Stein, 3 Holz,
// 9 Metall, -1 flach); es kommen keine neuen Texturen dazu.
#define P55_TEX_STONE 0
#define P55_TEX_WOOD 3
#define P55_TEX_METAL 9
#define P55_TEX_FLAT (-1)

struct P55Def {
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

// Die 46 Boxen in Baufolge (Meter, Ursprung Hallenmitte).
// Der _test vergleicht diese Tabelle zeilengenau mit dem
// Kompilat. Beruehrungen sind Flaechen-Kontakt (Volumen
// disjunkt); einzige Ausnahmen sind die verschweissten
// Fitness-Stangen, die ihre Pfosten kreuzen.
static const P55Def kP55Sportheim[P55_BOX_COUNT] = {
    // Gruppe A: Verkaufsbude (83,5), Luke nach Sueden,
    // Waende bis 2,65 m, Dach-First 3,05 m, Luke 0,95 m
    {P55_KIND_KIOSK, P55_PART_K_DECK, 83.0f, 5.0f, 0.06f, 3.5f, 2.5f, 0.06f, 130, 100, 64, P55_TEX_WOOD, 0},
    {P55_KIND_KIOSK, P55_PART_K_BACK, 83.0f, 7.35f, 1.385f, 3.3f, 0.15f, 1.265f, 146, 108, 66, P55_TEX_WOOD, 0},
    {P55_KIND_KIOSK, P55_PART_K_WALL_W, 79.65f, 4.925f, 1.385f, 0.15f, 2.275f, 1.265f, 146, 108, 66, P55_TEX_WOOD, 0},
    {P55_KIND_KIOSK, P55_PART_K_WALL_E, 86.35f, 4.925f, 1.385f, 0.15f, 2.275f, 1.265f, 146, 108, 66, P55_TEX_WOOD, 0},
    {P55_KIND_KIOSK, P55_PART_K_COUNTER, 83.0f, 2.85f, 0.535f, 3.2f, 0.35f, 0.415f, 110, 80, 50, P55_TEX_WOOD, 0},
    {P55_KIND_KIOSK, P55_PART_K_TOP, 83.0f, 2.7f, 0.975f, 3.2f, 0.5f, 0.025f, 172, 138, 92, P55_TEX_WOOD, 0},
    {P55_KIND_KIOSK, P55_PART_K_GLOW, 83.0f, 7.05f, 1.575f, 3.0f, 0.1f, 0.525f, 255, 196, 110, P55_TEX_FLAT, 1},
    {P55_KIND_KIOSK, P55_PART_K_HATCH, 83.0f, 2.3f, 2.325f, 3.2f, 0.9f, 0.125f, 146, 108, 66, P55_TEX_WOOD, 0},
    {P55_KIND_KIOSK, P55_PART_K_SIGN, 83.0f, 2.55f, 2.55f, 3.5f, 0.1f, 0.1f, 238, 232, 220, P55_TEX_FLAT, 0},
    {P55_KIND_KIOSK, P55_PART_K_ROOF_S, 83.0f, 3.85f, 2.8f, 3.7f, 1.15f, 0.15f, 110, 60, 48, P55_TEX_FLAT, 0},
    {P55_KIND_KIOSK, P55_PART_K_ROOF_N, 83.0f, 6.15f, 2.8f, 3.7f, 1.15f, 0.15f, 110, 60, 48, P55_TEX_FLAT, 0},
    {P55_KIND_KIOSK, P55_PART_K_RIDGE, 83.0f, 5.0f, 3.0f, 3.7f, 0.35f, 0.05f, 96, 52, 42, P55_TEX_FLAT, 0},
    {P55_KIND_KIOSK, P55_PART_K_TABLE, 81.2f, 1.2f, 0.54f, 0.45f, 0.45f, 0.54f, 150, 152, 148, P55_TEX_METAL, 0},
    {P55_KIND_KIOSK, P55_PART_K_TABLE, 84.8f, 1.2f, 0.54f, 0.45f, 0.45f, 0.54f, 150, 152, 148, P55_TEX_METAL, 0},
    // Gruppe B: Tennisplatz (42,14), Belag 28 x 14 m,
    // Netz auf x = 42 von y 7,59 bis 20,41, Blenden auf
    // y = 6 und y = 22, Stuhl ostseits auf (44,3; 14)
    {P55_KIND_TENNIS, P55_PART_T_SURFACE, 42.0f, 14.0f, 0.02f, 14.0f, 7.0f, 0.02f, 168, 96, 72, P55_TEX_FLAT, 0},
    {P55_KIND_TENNIS, P55_PART_T_POST, 42.0f, 7.5f, 0.555f, 0.09f, 0.09f, 0.515f, 30, 70, 44, P55_TEX_METAL, 0},
    {P55_KIND_TENNIS, P55_PART_T_POST, 42.0f, 20.5f, 0.555f, 0.09f, 0.09f, 0.515f, 30, 70, 44, P55_TEX_METAL, 0},
    {P55_KIND_TENNIS, P55_PART_T_NET, 42.0f, 14.0f, 0.515f, 0.05f, 6.41f, 0.465f, 235, 235, 230, P55_TEX_FLAT, 0},
    {P55_KIND_TENNIS, P55_PART_T_BLIND, 42.0f, 6.0f, 1.175f, 14.0f, 0.06f, 0.975f, 24, 64, 40, P55_TEX_FLAT, 0},
    {P55_KIND_TENNIS, P55_PART_T_BLIND, 42.0f, 22.0f, 1.175f, 14.0f, 0.06f, 0.975f, 24, 64, 40, P55_TEX_FLAT, 0},
    {P55_KIND_TENNIS, P55_PART_T_LEG, 43.75f, 13.45f, 0.855f, 0.07f, 0.07f, 0.815f, 52, 54, 58, P55_TEX_METAL, 0},
    {P55_KIND_TENNIS, P55_PART_T_LEG, 44.85f, 13.45f, 0.855f, 0.07f, 0.07f, 0.815f, 52, 54, 58, P55_TEX_METAL, 0},
    {P55_KIND_TENNIS, P55_PART_T_LEG, 43.75f, 14.55f, 0.855f, 0.07f, 0.07f, 0.815f, 52, 54, 58, P55_TEX_METAL, 0},
    {P55_KIND_TENNIS, P55_PART_T_LEG, 44.85f, 14.55f, 0.855f, 0.07f, 0.07f, 0.815f, 52, 54, 58, P55_TEX_METAL, 0},
    {P55_KIND_TENNIS, P55_PART_T_DECK, 44.3f, 14.0f, 1.71f, 0.75f, 0.75f, 0.04f, 70, 76, 88, P55_TEX_METAL, 0},
    {P55_KIND_TENNIS, P55_PART_T_BACKREST, 44.92f, 14.0f, 2.0f, 0.06f, 0.75f, 0.25f, 52, 54, 58, P55_TEX_METAL, 0},
    {P55_KIND_TENNIS, P55_PART_T_FOOT, 43.61f, 14.0f, 0.85f, 0.07f, 0.62f, 0.05f, 52, 54, 58, P55_TEX_METAL, 0},
    {P55_KIND_TENNIS, P55_PART_T_RAIL, 43.61f, 14.0f, 1.3f, 0.07f, 0.62f, 0.05f, 52, 54, 58, P55_TEX_METAL, 0},
    // Gruppe C: Fitness-Geruest (60,-1), Matte 9 x 6 m,
    // Pfosten auf x 59,65/60,35, y -2,4/0,4, Tafel suedlich
    {P55_KIND_FITNESS, P55_PART_C_MAT, 60.0f, -1.0f, 0.02f, 4.5f, 3.0f, 0.02f, 52, 56, 62, P55_TEX_FLAT, 0},
    {P55_KIND_FITNESS, P55_PART_C_POST, 59.65f, -2.4f, 1.245f, 0.09f, 0.09f, 1.205f, 168, 172, 176, P55_TEX_METAL, 0},
    {P55_KIND_FITNESS, P55_PART_C_POST, 60.35f, -2.4f, 1.245f, 0.09f, 0.09f, 1.205f, 168, 172, 176, P55_TEX_METAL, 0},
    {P55_KIND_FITNESS, P55_PART_C_POST, 59.65f, 0.4f, 1.245f, 0.09f, 0.09f, 1.205f, 168, 172, 176, P55_TEX_METAL, 0},
    {P55_KIND_FITNESS, P55_PART_C_POST, 60.35f, 0.4f, 1.245f, 0.09f, 0.09f, 1.205f, 168, 172, 176, P55_TEX_METAL, 0},
    {P55_KIND_FITNESS, P55_PART_C_PULLUP, 60.0f, 0.4f, 2.2f, 1.9f, 0.06f, 0.05f, 168, 172, 176, P55_TEX_METAL, 0},
    {P55_KIND_FITNESS, P55_PART_C_PARALLEL, 59.65f, -1.0f, 1.22f, 0.06f, 1.4f, 0.06f, 168, 172, 176, P55_TEX_METAL, 0},
    {P55_KIND_FITNESS, P55_PART_C_PARALLEL, 60.35f, -1.0f, 1.22f, 0.06f, 1.4f, 0.06f, 168, 172, 176, P55_TEX_METAL, 0},
    {P55_KIND_FITNESS, P55_PART_C_BOARD, 60.0f, -3.4f, 1.375f, 1.4f, 0.08f, 0.475f, 238, 240, 236, P55_TEX_FLAT, 0},
    {P55_KIND_FITNESS, P55_PART_C_BOARDPOST, 60.0f, -3.4f, 0.47f, 0.09f, 0.09f, 0.43f, 92, 96, 100, P55_TEX_METAL, 0},
    // Gruppe D: Wegleuchten Ostkante x = 96,5, je Koerper
    // (0,00..3,20 m) mit LED-Kopf (glow, 3,20..3,40 m)
    {P55_KIND_LAMP, P55_PART_L_BODY, 96.5f, -16.0f, 1.6f, 0.18f, 0.18f, 1.6f, 44, 46, 52, P55_TEX_METAL, 0},
    {P55_KIND_LAMP, P55_PART_L_HEAD, 96.5f, -16.0f, 3.3f, 0.22f, 0.22f, 0.1f, 255, 228, 170, P55_TEX_FLAT, 1},
    {P55_KIND_LAMP, P55_PART_L_BODY, 96.5f, -5.0f, 1.6f, 0.18f, 0.18f, 1.6f, 44, 46, 52, P55_TEX_METAL, 0},
    {P55_KIND_LAMP, P55_PART_L_HEAD, 96.5f, -5.0f, 3.3f, 0.22f, 0.22f, 0.1f, 255, 228, 170, P55_TEX_FLAT, 1},
    {P55_KIND_LAMP, P55_PART_L_BODY, 96.5f, 6.0f, 1.6f, 0.18f, 0.18f, 1.6f, 44, 46, 52, P55_TEX_METAL, 0},
    {P55_KIND_LAMP, P55_PART_L_HEAD, 96.5f, 6.0f, 3.3f, 0.22f, 0.22f, 0.1f, 255, 228, 170, P55_TEX_FLAT, 1},
    {P55_KIND_LAMP, P55_PART_L_BODY, 96.5f, 17.0f, 1.6f, 0.18f, 0.18f, 1.6f, 44, 46, 52, P55_TEX_METAL, 0},
    {P55_KIND_LAMP, P55_PART_L_HEAD, 96.5f, 17.0f, 3.3f, 0.22f, 0.22f, 0.1f, 255, 228, 170, P55_TEX_FLAT, 1}
};

// Host-Rueckruf (siehe Kopf). ctx wird unveraendert durchgereicht.
typedef int (*P55AddBoxFn)(void *ctx, float cx, float cy, float cz,
                           float hx, float hy, float hz,
                           int texId, int r, int g, int b, int glow);

struct P55Host {
    P55AddBoxFn addBox;
    void *ctx;
};

// Laufzustand: gebaute Box-Indizes je Tabelleneintrag (-1 =
// keine Box abgelehnt) plus ehrliche Zaehler fuer Test und
// Diagnose.
struct P55State {
    int built;
    int boxIdx[P55_BOX_COUNT];
    int builtBoxes;
};

static inline int p55BoxCount(void) {
    return P55_BOX_COUNT;
}

// Standort und Masse einer Tabellenbox lesen (1 = ok, 0 = falsch).
static inline int p55BoxDef(int idx, const P55Def **out) {
    if (idx < 0 || idx >= P55_BOX_COUNT) return 0;
    if (out == NULL) return 0;
    *out = &kP55Sportheim[idx];
    return 1;
}

// Zustand nullen (Box-Indizes zuruecksetzen).
static inline void p55Reset(P55State *st) {
    int i;
    if (st == NULL) return;
    st->built = 0;
    for (i = 0; i < P55_BOX_COUNT; i++) st->boxIdx[i] = -1;
    st->builtBoxes = 0;
}

// Alle 46 Boxen einmalig an den Host melden: genau ein
// addBox je Tabelleneintrag, keine Wandkollisionen, kein
// Tick. Rueckgabe ist die Zahl erfolgreich gebuchter
// Boxen (0 ohne Zustand oder Host). Der Host muss VOR dem
// Spieler-Block aufgerufen werden, damit die Boxen
// statisch im Grid landen.
static inline int p55Build(P55State *st, P55Host *host) {
    int i;
    int built = 0;
    if (st == NULL) return 0;
    p55Reset(st);
    if (host == NULL || host->addBox == NULL) return 0;
    for (i = 0; i < P55_BOX_COUNT; i++) {
        const P55Def *d = &kP55Sportheim[i];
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

#endif // GTA_PS2_GFX_SPORTHEIM_TENNIS_P55_H
