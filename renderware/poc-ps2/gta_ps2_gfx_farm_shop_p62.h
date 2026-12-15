// Bio-Hofladen und Obstscheune, historische Traktor-
// Brueckenwaage mit Wiegehaeuschen, Selbstbedienungs-
// Honig- und Kartoffelhuette und vier Obstwiesen-
// Hofleuchten (PS2 AAA Grafik-Pfeiler 62, echter
// 1:1-Massstab; Spieler 1,75 m; Ursprung (0,0) =
// Hallenmittelpunkt, x Ost, y Nord).
// Reines C++98 (ee-g++ 3.2.3), kein Heap, kein STL, keine
// Laufzeit-Trig: nur eine const-Tabelle und ein Host-Rueckruf.
//
// Budget (50-FPS-Garantie): genau 46 statische Boxen
// (Deckel 46), beim Weltaufbau VOR dem Spieler-Block und
// VOR dem Raumgitter-Boot gebaut, damit sie im
// gta_far_render-Grid landen: 0 Laufzeit-CPU-Kosten pro
// Bild, kein Tick, keine Updates, 0 neue Wandkollisionen,
// 0 neue Texturen (nur Bestands-Texturen TEX_*).
//
// Gruppe A (18 Boxen): Heseper Bio-Hofladen und
// Obstscheune "BIO-HOF HESEPE" (652,419): Klinker-Sockel
// (TEX_BRICK, 0..0,50 m), Holz-Korpus (TEX_WOOD,
// 0,50..3,40 m), breites Holztor an der Suedwand
// (0..2,60 m), Nebentuer (0..2,10 m), gestuftes
// Satteldach (TEX_ROOF, 3,40..5,20 m) mit Firstbalken
// bis exakt 5,20 m, warm beleuchtetes Hofladen-Schild
// an der Suedwand (glow = 1, 2,85..3,25 m), auskragendes
// Holz-Vordach (Mitte 2,70 m) auf zwei Pfosten
// (0..2,62 m) ueber drei Obstkisten, zwei Fachwerk-
// Streben an der Suedfront, Kartoffelsack-Stapel und
// ein Fass an den Seitenwaenden.
// Gruppe B (12 Boxen): historische Traktor-
// Brueckenwaage (670,408): ebene Stahl-Waageplattform
// (TEX_METAL, 7,5 x 3,2 m, 0..0,12 m) mit vier gelben
// Randmarkierungen auf der Oberseite; daneben
// Klinker-Wiegehaeuschen (678,5,408): Sockel
// (0..0,30 m), Korpus (0,30..2,85 m), warm beleuchtetes
// Ablesefenster an der Suedseite (glow = 1,
// 1,10..1,95 m), Tuer an der Ostseite (0,30..2,05 m),
// Pultdach in zwei Stufen bis exakt 3,15 m und ein
// Entlueftungsrohr auf dem Dach.
// Gruppe C (8 Boxen): Selbstbedienungs-Honig- und
// Kartoffelhuette (642,406): kleiner Holz-Korpus
// (TEX_WOOD, 0..2,25 m), Satteldach in zwei Stufen
// bis exakt 2,65 m, Auslagebrett an der Suedseite
// (Mitte 0,92 m) mit drei Honig- und Kartoffelkisten
// und roter Kasse des Vertrauens.
// Gruppe D (8 Boxen = 4 x 2): vier klassische Hof-
// Laternen (0..3,35 m) an den Hofecken (640,398),
// (640,422), (682,398) und (682,422): dunkler
// Metallpfosten (0..3,10 m) und warmer Lampenschirm
// (glow = 1, 3,10..3,35 m).
//
// Freiraum-Garantien (die Pruefung belegt sie exakt nach):
// alle Boxen bleiben mindestens 4,5 m von jeder
// Fahrbahn-Mittellinie entfernt (154 Hesepe-Segmente
// plus OSM-Ring, an allen Boxecken gemessen; tatsaechlich
// ueber 30 m); alle Boxen sind 3D-disjunkt zu allen
// Gebaeuden der 1:1-Daten und des Dorf-Gebaeuderinges
// (gedrehte Grundrisse), zur LAB-Halle und zum Bulli-
// Start sowie zu allen Bestandsboxen der uebrigen
// Grafik-Pfeiler im Repo. Der Hof liegt rund 120 m
// noerdlich der Nordost-Scheune des Pfeilers 39.
//
// Host-Vertrag wie bei den Schwester-Modulen: addBox meldet
// eine achsparallele Box (Mitte cx,cy,cz, Halbmase
// hx,hy,hz, Textur texId wie TEX_* in main_ps2.cpp,
// -1 = reine Farbe, reine Farbe r,g,b, glow 1 =
// Leuchtflaeche) und gibt den stabilen Box-Index zurueck
// oder -1. Empfohlener Adapter: appendCpuBox plus
// texTop/texSide/glow setzen. Alle 46 Boxen sind
// achsparallele Literale (0 Laufzeit-Trig).
#ifndef GTA_PS2_GFX_FARM_SHOP_P62_H
#define GTA_PS2_GFX_FARM_SHOP_P62_H

#include <stddef.h>

#define P62_BOX_COUNT 46
#define P62_SHOP_BOXES 18
#define P62_WEIGH_BOXES 12
#define P62_SB_BOXES 8
#define P62_LAMP_BOXES 8

// Gruppen der Tabelle (nur Doku, Zaehlung und Vorschau).
#define P62_KIND_SHOP 0
#define P62_KIND_WEIGH 1
#define P62_KIND_SB 2
#define P62_KIND_LAMP 3

// Teile je Gruppe (part-Feld der Tabelle; gruppenuebergreifend
// einheitlich benannt, damit code und Pruefung dieselben
// Makros lesen).
#define P62_PART_PLINTH 0       // Sockel (Hofladen, Wiegehaeuschen)
#define P62_PART_BODY 1         // Korpus (Hofladen, Wiegehaeuschen, SB-Huette)
#define P62_PART_GATE 2         // Hofladen: breites Holztor (0..2,60 m)
#define P62_PART_DOOR 3         // Tuer (Hofladen suedlich, Wiegehaeuschen oestlich)
#define P62_PART_ROOF_LO 4      // Dach-Unterstufe (alle)
#define P62_PART_ROOF_HI 5      // Dach-Oberstufe (alle)
#define P62_PART_RIDGE 6        // Hofladen: Firstbalken (bis 5,20 m)
#define P62_PART_SIGN 7         // Hofladen: leuchtendes Schild (glow)
#define P62_PART_CANOPY 8       // Hofladen: Holz-Vordach (Mitte 2,70 m)
#define P62_PART_CANOPY_POST 9  // Hofladen: Vordach-Pfosten (0..2,62 m)
#define P62_PART_CRATE 10       // Obstkiste / Honig- und Kartoffelkiste
#define P62_PART_TIMBER 11      // Hofladen: Fachwerk-Strebe Suedfront
#define P62_PART_SACKS 12       // Hofladen: Kartoffelsack-Stapel
#define P62_PART_BARREL 13      // Hofladen: Fass an der Ostwand
#define P62_PART_PLATFORM 14    // Brueckenwaage: Stahlplattform (0..0,12 m)
#define P62_PART_MARK 15        // Brueckenwaage: gelbe Randmarkierung
#define P62_PART_WINDOW 16      // Wiegehaeuschen: leuchtendes Ablesefenster (glow)
#define P62_PART_VENT 17        // Wiegehaeuschen: Entlueftungsrohr (bis 3,15 m)
#define P62_PART_BOARD 18       // SB-Huette: Auslagebrett (Mitte 0,92 m)
#define P62_PART_CASH 19        // SB-Huette: rote Kasse des Vertrauens
#define P62_PART_POST 20        // Hofleuchte: Pfosten (0..3,10 m)
#define P62_PART_HEAD 21        // Hofleuchte: leuchtender Lampenschirm (glow)

// Texturen wie TEX_* in main_ps2.cpp (-1 = reine Farbe).
#define P62_TEX_FLAT (-1)
#define P62_TEX_WOOD 3
#define P62_TEX_ROOF 4
#define P62_TEX_BRICK 5
#define P62_TEX_METAL 9

// Bauhoehen der Tabelle (nur Doku; die Pruefung liest die
// Tabelle selbst, nicht diese Makros).
#define P62_SHOP_WALL_TOP_Z 3.40f
#define P62_SHOP_GATE_TOP_Z 2.60f
#define P62_SHOP_RIDGE_Z 5.20f
#define P62_WEIGH_TOP_Z 3.15f
#define P62_SB_TOP_Z 2.65f
#define P62_LAMP_TOP_Z 3.35f

struct P62Def {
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
// Jede Gruppe haelt ihre Bauart-Reihenfolge ein; die
// Pruefung vergleicht diese Tabelle zeilengenau mit dem
// Kompilat.
static const P62Def kP62Props[P62_BOX_COUNT] = {
    // Gruppe A: Bio-Hofladen (652,419), First 5,20 m, Suedfront -y
    {P62_KIND_SHOP, P62_PART_PLINTH, 652.00f, 419.00f, 0.250f, 4.60f, 3.10f, 0.250f, 146, 92, 68, P62_TEX_BRICK, 0},
    {P62_KIND_SHOP, P62_PART_BODY, 652.00f, 419.00f, 1.950f, 4.40f, 2.90f, 1.450f, 166, 124, 78, P62_TEX_WOOD, 0},
    {P62_KIND_SHOP, P62_PART_GATE, 652.00f, 416.04f, 1.300f, 1.70f, 0.06f, 1.300f, 104, 72, 44, P62_TEX_WOOD, 0},
    {P62_KIND_SHOP, P62_PART_DOOR, 648.90f, 416.04f, 1.050f, 0.55f, 0.06f, 1.050f, 96, 66, 40, P62_TEX_WOOD, 0},
    {P62_KIND_SHOP, P62_PART_ROOF_LO, 652.00f, 419.00f, 3.850f, 4.80f, 3.40f, 0.450f, 150, 66, 50, P62_TEX_ROOF, 0},
    {P62_KIND_SHOP, P62_PART_ROOF_HI, 652.00f, 419.00f, 4.600f, 4.60f, 2.00f, 0.300f, 144, 62, 46, P62_TEX_ROOF, 0},
    {P62_KIND_SHOP, P62_PART_RIDGE, 652.00f, 419.00f, 5.050f, 4.80f, 0.55f, 0.150f, 128, 54, 42, P62_TEX_ROOF, 0},
    {P62_KIND_SHOP, P62_PART_SIGN, 652.00f, 416.02f, 3.050f, 2.20f, 0.05f, 0.200f, 255, 214, 140, P62_TEX_FLAT, 1},
    {P62_KIND_SHOP, P62_PART_CANOPY, 652.00f, 415.65f, 2.700f, 3.20f, 1.15f, 0.080f, 122, 92, 58, P62_TEX_WOOD, 0},
    {P62_KIND_SHOP, P62_PART_CANOPY_POST, 649.10f, 414.95f, 1.310f, 0.09f, 0.09f, 1.310f, 122, 92, 58, P62_TEX_WOOD, 0},
    {P62_KIND_SHOP, P62_PART_CANOPY_POST, 654.90f, 414.95f, 1.310f, 0.09f, 0.09f, 1.310f, 122, 92, 58, P62_TEX_WOOD, 0},
    {P62_KIND_SHOP, P62_PART_CRATE, 650.00f, 415.20f, 0.160f, 0.55f, 0.40f, 0.160f, 176, 132, 66, P62_TEX_WOOD, 0},
    {P62_KIND_SHOP, P62_PART_CRATE, 651.30f, 415.20f, 0.160f, 0.55f, 0.40f, 0.160f, 184, 124, 58, P62_TEX_WOOD, 0},
    {P62_KIND_SHOP, P62_PART_CRATE, 652.60f, 415.20f, 0.160f, 0.55f, 0.40f, 0.160f, 176, 132, 66, P62_TEX_WOOD, 0},
    {P62_KIND_SHOP, P62_PART_TIMBER, 647.90f, 416.04f, 1.950f, 0.18f, 0.06f, 1.450f, 96, 66, 40, P62_TEX_WOOD, 0},
    {P62_KIND_SHOP, P62_PART_TIMBER, 656.10f, 416.04f, 1.950f, 0.18f, 0.06f, 1.450f, 96, 66, 40, P62_TEX_WOOD, 0},
    {P62_KIND_SHOP, P62_PART_SACKS, 646.90f, 418.00f, 0.450f, 0.45f, 0.40f, 0.450f, 150, 116, 72, P62_TEX_WOOD, 0},
    {P62_KIND_SHOP, P62_PART_BARREL, 657.10f, 418.00f, 0.480f, 0.45f, 0.45f, 0.480f, 168, 96, 52, P62_TEX_WOOD, 0},
    // Gruppe B: Brueckenwaage (670,408) und Wiegehaeuschen (678,5,408)
    {P62_KIND_WEIGH, P62_PART_PLATFORM, 670.00f, 408.00f, 0.060f, 3.75f, 1.60f, 0.060f, 92, 98, 104, P62_TEX_METAL, 0},
    {P62_KIND_WEIGH, P62_PART_MARK, 670.00f, 409.35f, 0.135f, 3.55f, 0.25f, 0.015f, 240, 200, 40, P62_TEX_FLAT, 0},
    {P62_KIND_WEIGH, P62_PART_MARK, 670.00f, 406.65f, 0.135f, 3.55f, 0.25f, 0.015f, 240, 200, 40, P62_TEX_FLAT, 0},
    {P62_KIND_WEIGH, P62_PART_MARK, 666.50f, 408.00f, 0.135f, 0.25f, 1.35f, 0.015f, 240, 200, 40, P62_TEX_FLAT, 0},
    {P62_KIND_WEIGH, P62_PART_MARK, 673.50f, 408.00f, 0.135f, 0.25f, 1.35f, 0.015f, 240, 200, 40, P62_TEX_FLAT, 0},
    {P62_KIND_WEIGH, P62_PART_PLINTH, 678.50f, 408.00f, 0.150f, 1.30f, 1.10f, 0.150f, 146, 92, 68, P62_TEX_BRICK, 0},
    {P62_KIND_WEIGH, P62_PART_BODY, 678.50f, 408.00f, 1.575f, 1.10f, 0.90f, 1.275f, 152, 96, 70, P62_TEX_BRICK, 0},
    {P62_KIND_WEIGH, P62_PART_WINDOW, 678.50f, 407.04f, 1.525f, 0.65f, 0.05f, 0.425f, 255, 210, 130, P62_TEX_FLAT, 1},
    {P62_KIND_WEIGH, P62_PART_DOOR, 679.66f, 408.00f, 1.175f, 0.05f, 0.40f, 0.875f, 104, 72, 44, P62_TEX_WOOD, 0},
    {P62_KIND_WEIGH, P62_PART_ROOF_LO, 678.50f, 408.15f, 2.950f, 1.35f, 1.15f, 0.100f, 150, 66, 50, P62_TEX_ROOF, 0},
    {P62_KIND_WEIGH, P62_PART_ROOF_HI, 678.50f, 408.40f, 3.100f, 1.15f, 0.75f, 0.050f, 144, 62, 46, P62_TEX_ROOF, 0},
    {P62_KIND_WEIGH, P62_PART_VENT, 677.90f, 408.55f, 3.025f, 0.09f, 0.09f, 0.125f, 120, 124, 128, P62_TEX_METAL, 0},
    // Gruppe C: Selbstbedienungs-Huette (642,406), Suedfront -y
    {P62_KIND_SB, P62_PART_BODY, 642.00f, 406.00f, 1.125f, 1.50f, 1.10f, 1.125f, 150, 112, 66, P62_TEX_WOOD, 0},
    {P62_KIND_SB, P62_PART_ROOF_LO, 642.00f, 406.00f, 2.365f, 1.75f, 1.35f, 0.115f, 150, 66, 50, P62_TEX_ROOF, 0},
    {P62_KIND_SB, P62_PART_ROOF_HI, 642.00f, 406.00f, 2.565f, 1.75f, 0.50f, 0.085f, 136, 58, 44, P62_TEX_ROOF, 0},
    {P62_KIND_SB, P62_PART_BOARD, 642.00f, 404.65f, 0.920f, 1.55f, 0.30f, 0.040f, 166, 128, 74, P62_TEX_WOOD, 0},
    {P62_KIND_SB, P62_PART_CRATE, 641.00f, 404.65f, 1.110f, 0.34f, 0.22f, 0.150f, 190, 140, 60, P62_TEX_WOOD, 0},
    {P62_KIND_SB, P62_PART_CRATE, 641.78f, 404.65f, 1.110f, 0.34f, 0.22f, 0.150f, 190, 140, 60, P62_TEX_WOOD, 0},
    {P62_KIND_SB, P62_PART_CRATE, 642.56f, 404.65f, 1.110f, 0.34f, 0.22f, 0.150f, 176, 138, 84, P62_TEX_WOOD, 0},
    {P62_KIND_SB, P62_PART_CASH, 643.24f, 404.60f, 1.080f, 0.17f, 0.15f, 0.120f, 196, 44, 40, P62_TEX_FLAT, 0},
    // Gruppe D: vier Hofleuchten (640,398), (640,422), (682,398), (682,422)
    {P62_KIND_LAMP, P62_PART_POST, 640.00f, 398.00f, 1.550f, 0.09f, 0.09f, 1.550f, 52, 56, 60, P62_TEX_METAL, 0},
    {P62_KIND_LAMP, P62_PART_HEAD, 640.00f, 398.00f, 3.225f, 0.17f, 0.17f, 0.125f, 255, 206, 120, P62_TEX_FLAT, 1},
    {P62_KIND_LAMP, P62_PART_POST, 640.00f, 422.00f, 1.550f, 0.09f, 0.09f, 1.550f, 52, 56, 60, P62_TEX_METAL, 0},
    {P62_KIND_LAMP, P62_PART_HEAD, 640.00f, 422.00f, 3.225f, 0.17f, 0.17f, 0.125f, 255, 206, 120, P62_TEX_FLAT, 1},
    {P62_KIND_LAMP, P62_PART_POST, 682.00f, 398.00f, 1.550f, 0.09f, 0.09f, 1.550f, 52, 56, 60, P62_TEX_METAL, 0},
    {P62_KIND_LAMP, P62_PART_HEAD, 682.00f, 398.00f, 3.225f, 0.17f, 0.17f, 0.125f, 255, 206, 120, P62_TEX_FLAT, 1},
    {P62_KIND_LAMP, P62_PART_POST, 682.00f, 422.00f, 1.550f, 0.09f, 0.09f, 1.550f, 52, 56, 60, P62_TEX_METAL, 0},
    {P62_KIND_LAMP, P62_PART_HEAD, 682.00f, 422.00f, 3.225f, 0.17f, 0.17f, 0.125f, 255, 206, 120, P62_TEX_FLAT, 1},
};

// Host-Rueckruf (siehe Kopf). ctx wird unveraendert durchgereicht.
typedef int (*P62AddBoxFn)(void *ctx, float cx, float cy, float cz,
                           float hx, float hy, float hz,
                           int r, int g, int b, int texId, int glow);

struct P62Host {
    P62AddBoxFn addBox;
    void *ctx;
};

// Laufzustand: gebaute Box-Indizes je Tabelleneintrag (-1 =
// keine Box abgelehnt) plus ehrliche Zaehler fuer Test und
// Diagnose.
struct P62State {
    int built;
    int boxIdx[P62_BOX_COUNT];
    int builtBoxes;
};

static inline int p62BoxCount(void) {
    return P62_BOX_COUNT;
}

// Standort und Masse einer Tabellenbox lesen (1 = ok, 0 = falsch).
static inline int p62BoxDef(int idx, const P62Def **out) {
    if (idx < 0 || idx >= P62_BOX_COUNT) return 0;
    if (out == NULL) return 0;
    *out = &kP62Props[idx];
    return 1;
}

// Zustand nullen (Box-Indizes zuruecksetzen).
static inline void p62Reset(P62State *st) {
    int i;
    if (st == NULL) return;
    st->built = 0;
    for (i = 0; i < P62_BOX_COUNT; i++) st->boxIdx[i] = -1;
    st->builtBoxes = 0;
}

// Alle 46 Boxen einmalig an den Host melden: genau ein
// addBox je Tabelleneintrag, keine Wandkollisionen, kein
// Tick. Rueckgabe ist die Zahl erfolgreich gebuchter Boxen
// (0 ohne Zustand oder Host). Der Host muss VOR dem
// Spieler-Block aufgerufen werden, damit die Boxen
// statisch im Grid landen.
static inline int p62Build(P62State *st, P62Host *host) {
    int i;
    int built = 0;
    if (st == NULL) return 0;
    p62Reset(st);
    if (host == NULL || host->addBox == NULL) return 0;
    for (i = 0; i < P62_BOX_COUNT; i++) {
        const P62Def *d = &kP62Props[i];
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

#endif // GTA_PS2_GFX_FARM_SHOP_P62_H
