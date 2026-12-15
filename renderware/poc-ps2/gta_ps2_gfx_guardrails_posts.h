// PS2-Grafik-Pfeiler 14 fuer Bramsche-Hesepe (1600 m x 1600 m,
// Ursprung (0,0) = LAB-Halle): Deutsche Stahl-Leitplanken,
// Leitpfosten mit Reflektoren und Kurven-Richtungstafeln entlang
// Im Rehhagen und an der B68-Bruecke / B68-B218-Anschlussstelle.
//
//   - 20 verzinkte Stahl-Leitplanken-Segmente (182,190,198,
//     TEX_METAL) beidseitig entlang der B68-Bruecke / B68-B218-
//     Anschlussstelle (730,-540): Bandmitte z = 0,78 m (Oberkante 0,90 m), je
//     10 Segmente Ost und West, 6,2 m neben der Fahrbahnmitte
//     (Fahrbahnrand: halbe Breite 5,5 m) - die Westseite laesst
//     die Rampenschleife frei, die Ostseite den B218-Knoten.
//   - 20 klassische deutsche Leitpfosten entlang Im Rehhagen
//     (Typ-4-Achse (0,-60)..(888,170)) vom LAB-Tor ostwaerts
//     Richtung B68: je 10 links (Nord) und rechts (Sued) im
//     80-m-Raster, 4,3 m neben der Fahrbahnmitte (Fahrbahnrand
//     3,0 m). Weiss-schwarzer Pfostenkoerper mit reflektierender
//     Kappe (248,248,240), glow = 1: leuchtet nachts im
//     Bulli-Scheinwerfer auf. Als je eine Box je Pfosten
//     gebaut (Kappe und Koerper in einem Klotz, PS2-Budget).
//   - 6 gelb-schwarze Kurven-Richtungstafeln (244,200,40) an der
//     Einmuendung Im Rehhagen / B68 (888,170) und an den Rampen
//     der B68/B218-Anschlussstelle (730,-540).
//
// Tabellen aus renderware/poc-ps2/hesepe_real_data.h abgeleitet
// (Designzeit): alle 46 Boxen liegen sauber abseits aller
// Fahrbahnen (Mittelpunkte >= 4,3 m, Planken-Ecken >= 4,7 m von
// jeder Strassen-Mittellinie) und >= 69 m vom LAB-Tor (0,-22)
// und vom Bulli-Spawn (-6,5,-15,5) entfernt. Alle Winkel sind
// Literale; das Modul ruft kein sin/cos/atan zur Laufzeit.
//
// Reines C++98 (ee-g++ 3.2.3): kein Heap, kein STL, nur feste
// Arrays im kleinen Zustandsblock. Host-Vertrag wie in den
// Schwester-Modulen (gta_ps2_gfx_details.h):
//   addBox(cx, cy, cz, yaw, hx, hy, hz, texId, r, g, b, glow)
// legt eine Box an und gibt ihren Handle (>= 0) zurueck oder
// -1 bei vollem Host-Pool. Eine Wand-Kollision meldet dieses
// Modul NIE (0 Kollisionen): alle Boxen stehen am Fahrbahnrand.
//
// BOXBUDGET (50-FPS-Garantie): 20 Planken + 20 Pfosten + 6
// Tafeln = 46 statische Boxen (Deckel 48), beim Weltaufbau VOR
// dem Spieler-Block gebaut, damit sie im gta_far_render-
// Spatial-Grid landen und bis 450 m sauber gecullt werden.
// 0 Kollisionen, 0 librw-Atomics, 0 Laufzeit-CPU-Kosten.
//
// 1:1-Proportionen (wt-176, Referenz Spieler 1,75 m,
// PKW-Dach ~1,5 m): Planken-Oberkante 0,90 m, Leit-
// pfosten 1,05 m, Kurventafeln 2,15..2,55 m.
#ifndef GTA_PS2_GFX_GUARDRAILS_POSTS_H
#define GTA_PS2_GFX_GUARDRAILS_POSTS_H

#include <stddef.h>

#define GFXG_RAIL_COUNT 20
#define GFXG_POST_COUNT 20
#define GFXG_SIGN_COUNT 6
#define GFXG_TOTAL_BOXES 46
#define GFXG_MAX_BOXES 48

#define GFXG_TEX_FLAT (-1)
#define GFXG_TEX_METAL 9 // identisch TEX_METAL in main_ps2.cpp

#define GFXG_RAIL_R 182
#define GFXG_RAIL_G 190
#define GFXG_RAIL_B 198
#define GFXG_POST_R 248
#define GFXG_POST_G 248
#define GFXG_POST_B 240
#define GFXG_SIGN_R 244
#define GFXG_SIGN_G 200
#define GFXG_SIGN_B 40

// Leitplanke: Bandmitte z = 0,78 m, 30 m lang, 0,24 m hoch
// (0,66..0,90 m; deutsche Normhoehe, Oberkante ~0,90 m).
#define GFXG_RAIL_Z 0.780f
#define GFXG_RAIL_HX 15.000f
#define GFXG_RAIL_HY 0.150f
#define GFXG_RAIL_HZ 0.120f
// Leitpfosten: 0,18 m x 0,18 m, 1,05 m hoch (Mitte z = 0,525 m).
#define GFXG_POST_Z 0.525f
#define GFXG_POST_HX 0.090f
#define GFXG_POST_HY 0.090f
#define GFXG_POST_HZ 0.525f
// Richtungstafel: 1,60 m x 0,40 m Tafel, Mitte z = 2,35 m
// (2,15..2,55 m: klar ueber Autodach-Hoehe).
#define GFXG_SIGN_Z 2.350f
#define GFXG_SIGN_HX 0.800f
#define GFXG_SIGN_HY 0.060f
#define GFXG_SIGN_HZ 0.200f

// Eine Leitplanke / ein Pfosten / eine Tafel: Mittelpunkt
// (x Ost, y Nord, z Hoehe), Gierwinkel (Rad, 0 = Ost), Halbmasse,
// Farbe, Textur (-1 = flach, 9 = TEX_METAL), glow (1 = Reflektor),
// Art (0 = Planke, 1 = Pfosten, 2 = Tafel).
struct GfxGuardBox {
    float x; float y; float z; float yaw;
    float hx; float hy; float hz;
    int r; int g; int b; int texId; int glow; int kind;
};

// 20 Leitplanken (10 Ost, 10 West entlang der B68-Bruecke,
// je 30 m Segment, 6,2 m neben der B68-Mittellinie).
static const GfxGuardBox kGfxGuard[GFXG_TOTAL_BOXES] = {
    {784.634f, -355.385f, 0.780f, -1.841f, 15.000f, 0.150f, 0.120f, 182, 190, 198, 9, 0, 0},  // Planke Ost 1
    {773.959f, -393.934f, 0.780f, -1.841f, 15.000f, 0.150f, 0.120f, 182, 190, 198, 9, 0, 0},  // Planke Ost 2
    {763.284f, -432.484f, 0.780f, -1.841f, 15.000f, 0.150f, 0.120f, 182, 190, 198, 9, 0, 0},  // Planke Ost 3
    {753.248f, -471.005f, 0.780f, -1.811f, 15.000f, 0.150f, 0.120f, 182, 190, 198, 9, 0, 0},  // Planke Ost 4
    {743.750f, -509.861f, 0.780f, -1.811f, 15.000f, 0.150f, 0.120f, 182, 190, 198, 9, 0, 0},  // Planke Ost 5
    {740.349f, -576.530f, 0.780f, -1.459f, 15.000f, 0.150f, 0.120f, 182, 190, 198, 9, 0, 0},  // Planke Ost 6
    {744.820f, -616.279f, 0.780f, -1.459f, 15.000f, 0.150f, 0.120f, 182, 190, 198, 9, 0, 0},  // Planke Ost 7
    {749.292f, -656.028f, 0.780f, -1.459f, 15.000f, 0.150f, 0.120f, 182, 190, 198, 9, 0, 0},  // Planke Ost 8
    {753.764f, -695.777f, 0.780f, -1.459f, 15.000f, 0.150f, 0.120f, 182, 190, 198, 9, 0, 0},  // Planke Ost 9
    {757.442f, -735.746f, 0.780f, -1.481f, 15.000f, 0.150f, 0.120f, 182, 190, 198, 9, 0, 0},  // Planke Ost 10
    {776.687f, -337.620f, 0.780f, -1.841f, 15.000f, 0.150f, 0.120f, 182, 190, 198, 9, 0, 0},  // Planke West 1
    {766.813f, -373.278f, 0.780f, -1.841f, 15.000f, 0.150f, 0.120f, 182, 190, 198, 9, 0, 0},  // Planke West 2
    {756.938f, -408.936f, 0.780f, -1.841f, 15.000f, 0.150f, 0.120f, 182, 190, 198, 9, 0, 0},  // Planke West 3
    {747.064f, -444.594f, 0.780f, -1.841f, 15.000f, 0.150f, 0.120f, 182, 190, 198, 9, 0, 0},  // Planke West 4
    {738.116f, -480.688f, 0.780f, -1.811f, 15.000f, 0.150f, 0.120f, 182, 190, 198, 9, 0, 0},  // Planke West 5
    {729.330f, -516.630f, 0.780f, -1.811f, 15.000f, 0.150f, 0.120f, 182, 190, 198, 9, 0, 0},  // Planke West 6
    {735.852f, -647.477f, 0.780f, -1.459f, 15.000f, 0.150f, 0.120f, 182, 190, 198, 9, 0, 0},  // Planke West 7
    {738.871f, -674.308f, 0.780f, -1.459f, 15.000f, 0.150f, 0.120f, 182, 190, 198, 9, 0, 0},  // Planke West 8
    {741.865f, -701.002f, 0.780f, -1.481f, 15.000f, 0.150f, 0.120f, 182, 190, 198, 9, 0, 0},  // Planke West 9
    {744.285f, -727.894f, 0.780f, -1.481f, 15.000f, 0.150f, 0.120f, 182, 190, 198, 9, 0, 0},  // Planke West 10
// 20 Leitpfosten Im Rehhagen (10 Nord, 10 Sued, 80-m-Raster,
// 4,3 m neben der Mittellinie, Kappe glow = 1).
    {66.740f, -39.489f, 0.525f, 0.291f, 0.090f, 0.090f, 0.525f, 248, 248, 240, -1, 1, 1},  // Pfosten Nord 1
    {141.977f, -13.048f, 0.525f, 0.347f, 0.090f, 0.090f, 0.525f, 248, 248, 240, -1, 1, 1},  // Pfosten Nord 2
    {217.221f, 14.124f, 0.525f, 0.347f, 0.090f, 0.090f, 0.525f, 248, 248, 240, -1, 1, 1},  // Pfosten Nord 3
    {292.859f, 40.486f, 0.525f, 0.322f, 0.090f, 0.090f, 0.525f, 248, 248, 240, -1, 1, 1},  // Pfosten Nord 4
    {368.754f, 65.784f, 0.525f, 0.322f, 0.090f, 0.090f, 0.525f, 248, 248, 240, -1, 1, 1},  // Pfosten Nord 5
    {444.800f, 90.963f, 0.525f, 0.297f, 0.090f, 0.090f, 0.525f, 248, 248, 240, -1, 1, 1},  // Pfosten Nord 6
    {521.309f, 114.341f, 0.525f, 0.297f, 0.090f, 0.090f, 0.525f, 248, 248, 240, -1, 1, 1},  // Pfosten Nord 7
    {597.817f, 137.718f, 0.525f, 0.297f, 0.090f, 0.090f, 0.525f, 248, 248, 240, -1, 1, 1},  // Pfosten Nord 8
    {676.457f, 154.450f, 0.525f, 0.177f, 0.090f, 0.090f, 0.525f, 248, 248, 240, -1, 1, 1},  // Pfosten Nord 9
    {755.211f, 168.513f, 0.525f, 0.177f, 0.090f, 0.090f, 0.525f, 248, 248, 240, -1, 1, 1},  // Pfosten Nord 10
    {69.212f, -47.726f, 0.525f, 0.291f, 0.090f, 0.090f, 0.525f, 248, 248, 240, -1, 1, 1},  // Pfosten Sued 1
    {144.898f, -21.137f, 0.525f, 0.347f, 0.090f, 0.090f, 0.525f, 248, 248, 240, -1, 1, 1},  // Pfosten Sued 2
    {220.142f, 6.035f, 0.525f, 0.347f, 0.090f, 0.090f, 0.525f, 248, 248, 240, -1, 1, 1},  // Pfosten Sued 3
    {295.579f, 32.327f, 0.525f, 0.322f, 0.090f, 0.090f, 0.525f, 248, 248, 240, -1, 1, 1},  // Pfosten Sued 4
    {371.473f, 57.625f, 0.525f, 0.322f, 0.090f, 0.090f, 0.525f, 248, 248, 240, -1, 1, 1},  // Pfosten Sued 5
    {447.313f, 82.738f, 0.525f, 0.297f, 0.090f, 0.090f, 0.525f, 248, 248, 240, -1, 1, 1},  // Pfosten Sued 6
    {523.822f, 106.116f, 0.525f, 0.297f, 0.090f, 0.090f, 0.525f, 248, 248, 240, -1, 1, 1},  // Pfosten Sued 7
    {600.330f, 129.493f, 0.525f, 0.297f, 0.090f, 0.090f, 0.525f, 248, 248, 240, -1, 1, 1},  // Pfosten Sued 8
    {677.969f, 145.984f, 0.525f, 0.177f, 0.090f, 0.090f, 0.525f, 248, 248, 240, -1, 1, 1},  // Pfosten Sued 9
    {756.723f, 160.047f, 0.525f, 0.177f, 0.090f, 0.090f, 0.525f, 248, 248, 240, -1, 1, 1},  // Pfosten Sued 10
// 6 Kurven-Richtungstafeln: S1/S2 an der Einmuendung
// Im Rehhagen/B68 (888,170), S3-S6 an den Rampen der
// B68/B218-Anschlussstelle (730,-540).
    {853.222f, 163.638f, 2.350f, 1.610f, 0.800f, 0.060f, 0.200f, 244, 200, 40, -1, 0, 2},  // Tafel S1 Rehhagen/J1
    {899.460f, 208.957f, 2.350f, -0.113f, 0.800f, 0.060f, 0.200f, 244, 200, 40, -1, 0, 2},  // Tafel S2 B68/J1
    {694.384f, -537.660f, 2.350f, 1.308f, 0.800f, 0.060f, 0.200f, 244, 200, 40, -1, 0, 2},  // Tafel S3 B218/J2
    {745.111f, -507.663f, 2.350f, 2.902f, 0.800f, 0.060f, 0.200f, 244, 200, 40, -1, 0, 2},  // Tafel S4 B68/J2
    {671.638f, -691.122f, 2.350f, 1.503f, 0.800f, 0.060f, 0.200f, 244, 200, 40, -1, 0, 2},  // Tafel S5 Rampe
    {760.607f, -558.364f, 2.350f, 1.228f, 0.800f, 0.060f, 0.200f, 244, 200, 40, -1, 0, 2},  // Tafel S6 B218-ost
};

struct GtaGfxGuardHost {
    virtual ~GtaGfxGuardHost() {}
    virtual int addBox(float cx, float cy, float cz,
                       float yaw,
                       float hx, float hy, float hz,
                       int texId, int r, int g, int b, int glow) = 0;
protected:
    GtaGfxGuardHost() {}
private:
    GtaGfxGuardHost(const GtaGfxGuardHost &);
    GtaGfxGuardHost &operator=(const GtaGfxGuardHost &);
};

// Kleiner Zustandsblock (kein Heap): Bauzaehler je Art.
struct GtaGfxGuardState {
    int railCount;
    int postCount;
    int signCount;
    int staticCount;
    int built;
};

// Zustand auf Anfangswerte zuruecksetzen.
static inline void gfxGuardReset(GtaGfxGuardState *st) {
    if (st == NULL) return;
    st->railCount = 0;
    st->postCount = 0;
    st->signCount = 0;
    st->staticCount = 0;
    st->built = 0;
}

// Alle 46 Boxen statisch bauen (20 Planken + 20 Pfosten +
// 6 Tafeln). Beim Weltaufbau VOR dem Spieler-Block aufrufen,
// damit die Boxen im statischen Spatial-Grid landen.
// Rueckgabe ist die gebaute Boxzahl (0 bei NULL-Host).
static inline int gfxGuardBuildStatic(GtaGfxGuardState *st, GtaGfxGuardHost *host) {
    int i = 0;
    int made = 0;
    if (st == NULL || host == NULL) return 0;
    st->railCount = 0;
    st->postCount = 0;
    st->signCount = 0;
    for (i = 0; i < GFXG_TOTAL_BOXES; i++) {
        const GfxGuardBox *b = &kGfxGuard[i];
        host->addBox(b->x, b->y, b->z, b->yaw,
                     b->hx, b->hy, b->hz,
                     b->texId, b->r, b->g, b->b, b->glow);
        made++;
        if (b->kind == 0) st->railCount++;
        else if (b->kind == 1) st->postCount++;
        else if (b->kind == 2) st->signCount++;
    }
    st->staticCount = made;
    st->built = 1;
    return made;
}

#endif // GTA_PS2_GFX_GUARDRAILS_POSTS_H
