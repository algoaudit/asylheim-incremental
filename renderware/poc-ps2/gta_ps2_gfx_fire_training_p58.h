// Feuerwehr-Uebungshof Hesepe: Steigerturm, Sirenenmast,
// Hydranten-Insel und Geraeteschuppen (PS2 AAA Grafik-Pfeiler 58,
// strenger 1:1-Menschen-Massstab, Ursprung (0,0) = Hallenmitte,
// x Ost, y Nord; Spieler 1,75 m):
// ein eigenstaendiger Uebungshof auf freier Flaeche nordwestlich
// des Feuerwehrhauses aus Pfeiler 37 (Halle Mitte (146,50),
// Schlauchturm Ostseite). Alle 46 Boxen stehen im Weltaufbau
// VOR dem Spieler-Block (statisch, 0 Laufzeit-Kosten, kein Tick):
//
//   Gruppe A (18 Boxen): Feuerwehr-Steigerturm / Holz-
//     Uebungsturm (3 Etagen) bei (117,74), Pultdach-Oberkante
//     8,80 m. Beton-Sockel (0,00..0,45 m, 5,20 x 5,20 m),
//     rot-grau gebrannter Uebungs-Korpus (4,40 x 4,40 m) in
//     drei Stufen bis 7,60 m mit je einem dunklen Uebungs-
//     fenster an der Suedseite (Fenster-Mitte 1,60 m, 4,10 m
//     und 6,70 m, Unterkante gut ueber Spieler-Hoehe) und
//     offenen Sued-Balkonen: Platte und Bruestung bei 2,60 m,
//     5,20 m und 7,60 m (Bruestung 1,05 m hoch). Zweistufiges
//     Pultdach in zwei Platten bis 8,80 m, aussen angelehnte
//     zweigeteilte Aluminium-Steckleiter an der Ostseite
//     (0,00..6,50 m) und warmes Hof-Flutlicht an der obersten
//     Bruestung (glow = 1, 7,80..8,10 m).
//   Gruppe B (8 Boxen): Katastrophenschutz-Sirenenmast mit
//     Pilz-Sirene (E57-Bauart) bei (132,82). Verzinkter
//     Stahlmast (0,00..7,00 m) auf Beton-Fundament mit
//     Kopf-Kragen, graue Schutzhutze in zwei Stufen als
//     Pilzkappe (7,00..7,45 m), roter Schaltkasten am Fuss
//     (0,40..1,65 m) mit leuchtender Status-LED (glow = 1).
//   Gruppe C (10 Boxen): Schlauch-Waschbecken und Uebungs-
//     Hydranten-Insel bei (115,61). Beton-Auffangrinne
//     (0,00..0,35 m, 6,20 x 2,40 m) mit zwei roten Ueberflur-
//     Hydranten (Gesamthoehe 1,15 m ab Grund, Koerper und
//     Haube) und einem Schlauch-Trockengestell (Oberkante
//     2,25 m) mit Querrohr und zwei gelben C-Schlauch-Rollen.
//   Gruppe D (10 Boxen): Ruestmaterial-Geraeteschuppen bei
//     (131,63) mit beleuchtetem Schild. Rot-weisser Metall-
//     Schuppen (5,20 x 3,20 m, Waende 0,00..2,85 m), breite
//     Tuer (2,35 m breit, 2,10 m hoch) an der Suedseite,
//     zweistufiges Pultdach bis 3,15 m, leuchtendes Schild
//     (glow = 1, 2,40..2,75 m) ueber der Tuer und zwei rote
//     Absperr-Pylonen (0,75 m) vor der Tuer.
//
// Budget (50-FPS-Garantie): genau 46 statische Boxen
// (P58_BOX_COUNT = 46: 18 + 8 + 10 + 10), 0 neue Wand-
// kollisionen. Der Boot-Hook laeuft im Weltaufbau VOR dem
// Spieler-Block und VOR boxSpatialBootHook, also landen
// alle Boxen im statischen Bereich (< playerCpuStart) im
// far_render-Grid: 0 Laufzeit-CPU-Kosten pro Bild, kein
// Tick, keine Updates, keine neuen Texturen im VRAM (nur
// Bestands-Textur-Nummern).
//
// Freiraum-Garantien (der _test prueft sie exakt nach):
// jede Box haelt mit ihrer Grundrissflaeche mehr als 55 m
// Abstand zu jeder Mittellinie der 154 echten Segmente aus
// hesepe_real_data.h (Pflicht >= 4,5 m), mehr als 14 m zu
// jedem der 219 OSM-Gebaeude und mindestens 8 m zu jeder
// Bestandsbox der uebrigen Grafik-Module einschliesslich
// des P37-Feuerwehrhauses; alle Boxen sind 3D-disjunkt zu
// Strassen, Gebaeuden, Tueren (Feuerwehr-Rolltore und
// LAB-Tuer bleiben frei) und allen anderen Pfeilern.
//
// Host-Vertrag wie bei gta_ps2_gfx_buecherzelle_p46.h:
// addBox meldet eine achsparallele Box (Mitte cx,cy,cz,
// Halbmase hx,hy,hz, reine Farbe r,g,b, Textur texId wie
// TEX_* in main_ps2.cpp, glow 1 = Leuchtflaeche) und gibt
// den stabilen Box-Index zurueck oder -1. Empfohlener
// Adapter: appendCpuBox plus texTop/texSide/glow setzen.
// Reines C++98 (ee-g++ 3.2.3), kein Heap, kein STL, keine
// Laufzeit-Trig: nur eine const-Tabelle und Host-Rueckrufe.
#ifndef GTA_PS2_GFX_FIRE_TRAINING_P58_H
#define GTA_PS2_GFX_FIRE_TRAINING_P58_H

#include <stddef.h>

#define P58_BOX_COUNT 46
#define P58_TOWER_BOXES 18
#define P58_SIREN_BOXES 8
#define P58_ISLAND_BOXES 10
#define P58_SHED_BOXES 10

// Gruppen der Tabelle (nur Doku, Zaehlung und Vorschau).
#define P58_KIND_TOWER 0
#define P58_KIND_SIREN 1
#define P58_KIND_ISLAND 2
#define P58_KIND_SHED 3

// Teile je Gruppe (part-Feld der Tabelle).
#define P58_PART_TOWER_PLINTH 0   // Turm: Beton-Sockel (0..0,45 m)
#define P58_PART_TOWER_BODY_LO 1  // Turm: Korpus Erdgeschoss
#define P58_PART_TOWER_BODY_MID 2 // Turm: Korpus 1. Obergeschoss
#define P58_PART_TOWER_BODY_HI 3  // Turm: Korpus 2. Obergeschoss
#define P58_PART_TOWER_DECK 4     // Turm: Balkonplatte (3 Ebenen)
#define P58_PART_TOWER_RAIL 5     // Turm: Balkon-Bruestung (3 Ebenen)
#define P58_PART_TOWER_WINDOW 6   // Turm: Uebungsfenster Sued (3)
#define P58_PART_TOWER_ROOF 7     // Turm: Pultdach-Platte (2 Stufen)
#define P58_PART_TOWER_LADDER 8   // Turm: Steckleiter Ost (2 Teile)
#define P58_PART_TOWER_FLOOD 9    // Turm: Hof-Flutlicht (glow)
#define P58_PART_SIREN_BASE 0     // Sirene: Beton-Fundament
#define P58_PART_SIREN_MAST_LO 1  // Sirene: Mast unten
#define P58_PART_SIREN_MAST_HI 2  // Sirene: Mast oben
#define P58_PART_SIREN_COLLAR 3   // Sirene: Kopf-Kragen
#define P58_PART_SIREN_CAP_LO 4   // Sirene: Pilzkappe unten
#define P58_PART_SIREN_CAP_HI 5   // Sirene: Pilzkappe oben
#define P58_PART_SIREN_BOX 6      // Sirene: roter Schaltkasten
#define P58_PART_SIREN_LED 7      // Sirene: Status-LED (glow)
#define P58_PART_ISLAND_TROUGH 0  // Insel: Auffangrinne (0..0,35 m)
#define P58_PART_ISLAND_HYD_BODY 1 // Insel: Hydrant-Koerper (2)
#define P58_PART_ISLAND_HYD_CAP 2 // Insel: Hydrant-Haube (2)
#define P58_PART_ISLAND_POST 3    // Insel: Trockengestell-Pfosten (2)
#define P58_PART_ISLAND_RAIL 4    // Insel: Gestell-Querrohr
#define P58_PART_ISLAND_HOSE 5    // Insel: C-Schlauch-Rolle gelb (2)
#define P58_PART_SHED_WALL_N 0    // Schuppen: Nordwand (weiss)
#define P58_PART_SHED_WALL_S 1    // Schuppen: Suedwand (rot)
#define P58_PART_SHED_WALL_W 2    // Schuppen: Westwand (weiss)
#define P58_PART_SHED_WALL_E 3    // Schuppen: Ostwand (rot)
#define P58_PART_SHED_DOOR 4      // Schuppen: breite Tuer (2,35 m)
#define P58_PART_SHED_ROOF_S 5    // Schuppen: Pultdach Suedplatte
#define P58_PART_SHED_ROOF_N 6    // Schuppen: Pultdach Nordplatte
#define P58_PART_SHED_SIGN 7      // Schuppen: Schild (glow)
#define P58_PART_SHED_CONE 8      // Schuppen: Absperr-Pylone (2)

// Texturen wie TEX_* in main_ps2.cpp (Bestand, keine neuen).
#define P58_TEX_STONE 0
#define P58_TEX_WOOD 3
#define P58_TEX_BRICK 5
#define P58_TEX_METAL 9
#define P58_TEX_FLAT (-1)

struct P58Def {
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

// Die 46 Uebungshof-Boxen in Baufolge (Meter, Ursprung
// Hallenmitte). Der _test vergleicht diese Tabelle
// zeilengenau mit dem Kompilat.
static const P58Def kP58FireYard[P58_BOX_COUNT] = {
    // Gruppe A: Steigerturm (117,74), Fenster und Balkone suedlich,
    // Pultdach zweistufig bis 8,80 m, Leiter und Flutlicht
    {P58_KIND_TOWER, P58_PART_TOWER_PLINTH, 117.00f, 74.00f, 0.225f, 2.60f, 2.60f, 0.225f, 148, 146, 140, P58_TEX_STONE, 0},
    {P58_KIND_TOWER, P58_PART_TOWER_BODY_LO, 117.00f, 74.00f, 1.525f, 2.20f, 2.20f, 1.075f, 176, 92, 74, P58_TEX_BRICK, 0},
    {P58_KIND_TOWER, P58_PART_TOWER_BODY_MID, 117.00f, 74.00f, 3.900f, 2.20f, 2.20f, 1.300f, 176, 92, 74, P58_TEX_BRICK, 0},
    {P58_KIND_TOWER, P58_PART_TOWER_BODY_HI, 117.00f, 74.00f, 6.400f, 2.20f, 2.20f, 1.200f, 184, 100, 80, P58_TEX_BRICK, 0},
    {P58_KIND_TOWER, P58_PART_TOWER_DECK, 117.00f, 71.20f, 2.525f, 2.30f, 0.60f, 0.075f, 120, 120, 124, P58_TEX_STONE, 0},
    {P58_KIND_TOWER, P58_PART_TOWER_RAIL, 117.00f, 70.675f, 3.125f, 2.30f, 0.075f, 0.525f, 176, 92, 74, P58_TEX_BRICK, 0},
    {P58_KIND_TOWER, P58_PART_TOWER_DECK, 117.00f, 71.20f, 5.125f, 2.30f, 0.60f, 0.075f, 120, 120, 124, P58_TEX_STONE, 0},
    {P58_KIND_TOWER, P58_PART_TOWER_RAIL, 117.00f, 70.675f, 5.725f, 2.30f, 0.075f, 0.525f, 176, 92, 74, P58_TEX_BRICK, 0},
    {P58_KIND_TOWER, P58_PART_TOWER_DECK, 117.00f, 71.20f, 7.525f, 2.30f, 0.60f, 0.075f, 120, 120, 124, P58_TEX_STONE, 0},
    {P58_KIND_TOWER, P58_PART_TOWER_RAIL, 117.00f, 70.675f, 8.125f, 2.30f, 0.075f, 0.525f, 184, 100, 80, P58_TEX_BRICK, 0},
    {P58_KIND_TOWER, P58_PART_TOWER_WINDOW, 117.00f, 71.77f, 1.600f, 0.55f, 0.03f, 0.450f, 38, 44, 54, P58_TEX_FLAT, 0},
    {P58_KIND_TOWER, P58_PART_TOWER_WINDOW, 117.00f, 71.77f, 4.100f, 0.55f, 0.03f, 0.450f, 38, 44, 54, P58_TEX_FLAT, 0},
    {P58_KIND_TOWER, P58_PART_TOWER_WINDOW, 117.00f, 71.77f, 6.700f, 0.55f, 0.03f, 0.450f, 38, 44, 54, P58_TEX_FLAT, 0},
    {P58_KIND_TOWER, P58_PART_TOWER_ROOF, 117.00f, 72.70f, 7.900f, 2.45f, 1.15f, 0.300f, 96, 98, 104, P58_TEX_METAL, 0},
    {P58_KIND_TOWER, P58_PART_TOWER_ROOF, 117.00f, 75.15f, 8.500f, 2.45f, 1.30f, 0.300f, 96, 98, 104, P58_TEX_METAL, 0},
    {P58_KIND_TOWER, P58_PART_TOWER_LADDER, 120.29f, 74.00f, 1.625f, 0.07f, 0.45f, 1.625f, 178, 182, 188, P58_TEX_METAL, 0},
    {P58_KIND_TOWER, P58_PART_TOWER_LADDER, 119.30f, 74.00f, 4.875f, 0.07f, 0.45f, 1.625f, 178, 182, 188, P58_TEX_METAL, 0},
    {P58_KIND_TOWER, P58_PART_TOWER_FLOOD, 117.00f, 70.55f, 7.950f, 0.55f, 0.05f, 0.150f, 255, 214, 150, P58_TEX_FLAT, 1},
    // Gruppe B: Sirenenmast (132,82), Schaltkasten Ost, LED suedlich
    {P58_KIND_SIREN, P58_PART_SIREN_BASE, 132.00f, 82.00f, 0.200f, 0.60f, 0.60f, 0.200f, 150, 148, 142, P58_TEX_STONE, 0},
    {P58_KIND_SIREN, P58_PART_SIREN_MAST_LO, 132.00f, 82.00f, 2.050f, 0.17f, 0.17f, 1.650f, 168, 172, 178, P58_TEX_METAL, 0},
    {P58_KIND_SIREN, P58_PART_SIREN_MAST_HI, 132.00f, 82.00f, 5.200f, 0.13f, 0.13f, 1.500f, 168, 172, 178, P58_TEX_METAL, 0},
    {P58_KIND_SIREN, P58_PART_SIREN_COLLAR, 132.00f, 82.00f, 6.850f, 0.22f, 0.22f, 0.150f, 140, 144, 150, P58_TEX_METAL, 0},
    {P58_KIND_SIREN, P58_PART_SIREN_CAP_LO, 132.00f, 82.00f, 7.125f, 0.75f, 0.75f, 0.125f, 196, 198, 202, P58_TEX_METAL, 0},
    {P58_KIND_SIREN, P58_PART_SIREN_CAP_HI, 132.00f, 82.00f, 7.350f, 0.55f, 0.55f, 0.100f, 196, 198, 202, P58_TEX_METAL, 0},
    {P58_KIND_SIREN, P58_PART_SIREN_BOX, 132.345f, 82.00f, 1.025f, 0.175f, 0.40f, 0.625f, 198, 32, 32, P58_TEX_METAL, 0},
    {P58_KIND_SIREN, P58_PART_SIREN_LED, 132.35f, 81.58f, 1.300f, 0.15f, 0.02f, 0.060f, 90, 255, 140, P58_TEX_FLAT, 1},
    // Gruppe C: Hydranten-Insel (115,61), Hydranten westlich,
    // Trockengestell mit gelben Rollen oestlich
    {P58_KIND_ISLAND, P58_PART_ISLAND_TROUGH, 115.00f, 61.00f, 0.175f, 3.10f, 1.20f, 0.175f, 152, 150, 144, P58_TEX_STONE, 0},
    {P58_KIND_ISLAND, P58_PART_ISLAND_HYD_BODY, 113.20f, 61.00f, 0.685f, 0.20f, 0.20f, 0.335f, 198, 32, 32, P58_TEX_METAL, 0},
    {P58_KIND_ISLAND, P58_PART_ISLAND_HYD_CAP, 113.20f, 61.00f, 1.085f, 0.24f, 0.24f, 0.065f, 160, 26, 26, P58_TEX_METAL, 0},
    {P58_KIND_ISLAND, P58_PART_ISLAND_HYD_BODY, 114.60f, 61.00f, 0.685f, 0.20f, 0.20f, 0.335f, 198, 32, 32, P58_TEX_METAL, 0},
    {P58_KIND_ISLAND, P58_PART_ISLAND_HYD_CAP, 114.60f, 61.00f, 1.085f, 0.24f, 0.24f, 0.065f, 160, 26, 26, P58_TEX_METAL, 0},
    {P58_KIND_ISLAND, P58_PART_ISLAND_POST, 116.60f, 61.00f, 1.300f, 0.06f, 0.06f, 0.950f, 110, 112, 118, P58_TEX_METAL, 0},
    {P58_KIND_ISLAND, P58_PART_ISLAND_POST, 117.80f, 61.00f, 1.300f, 0.06f, 0.06f, 0.950f, 110, 112, 118, P58_TEX_METAL, 0},
    {P58_KIND_ISLAND, P58_PART_ISLAND_RAIL, 117.20f, 61.00f, 2.175f, 0.54f, 0.06f, 0.075f, 110, 112, 118, P58_TEX_METAL, 0},
    {P58_KIND_ISLAND, P58_PART_ISLAND_HOSE, 116.95f, 61.00f, 1.825f, 0.23f, 0.18f, 0.275f, 232, 183, 32, P58_TEX_FLAT, 0},
    {P58_KIND_ISLAND, P58_PART_ISLAND_HOSE, 117.45f, 61.00f, 1.825f, 0.23f, 0.18f, 0.275f, 232, 183, 32, P58_TEX_FLAT, 0},
    // Gruppe D: Geraeteschuppen (131,63), Tuer und Schild suedlich,
    // Pultdach zweistufig bis 3,15 m, Pylonen vor der Tuer
    {P58_KIND_SHED, P58_PART_SHED_WALL_N, 131.00f, 64.54f, 1.425f, 2.60f, 0.06f, 1.425f, 228, 226, 218, P58_TEX_METAL, 0},
    {P58_KIND_SHED, P58_PART_SHED_WALL_S, 131.00f, 61.46f, 1.425f, 2.60f, 0.06f, 1.425f, 198, 32, 32, P58_TEX_METAL, 0},
    {P58_KIND_SHED, P58_PART_SHED_WALL_W, 128.46f, 63.00f, 1.425f, 0.06f, 1.48f, 1.425f, 228, 226, 218, P58_TEX_METAL, 0},
    {P58_KIND_SHED, P58_PART_SHED_WALL_E, 133.54f, 63.00f, 1.425f, 0.06f, 1.48f, 1.425f, 198, 32, 32, P58_TEX_METAL, 0},
    {P58_KIND_SHED, P58_PART_SHED_DOOR, 131.00f, 61.34f, 1.050f, 1.175f, 0.06f, 1.050f, 214, 212, 206, P58_TEX_METAL, 0},
    {P58_KIND_SHED, P58_PART_SHED_ROOF_S, 131.00f, 62.10f, 2.925f, 2.85f, 0.85f, 0.075f, 70, 72, 78, P58_TEX_METAL, 0},
    {P58_KIND_SHED, P58_PART_SHED_ROOF_N, 131.00f, 63.85f, 3.075f, 2.85f, 0.90f, 0.075f, 70, 72, 78, P58_TEX_METAL, 0},
    {P58_KIND_SHED, P58_PART_SHED_SIGN, 131.00f, 61.35f, 2.575f, 1.30f, 0.05f, 0.175f, 245, 245, 240, P58_TEX_FLAT, 1},
    {P58_KIND_SHED, P58_PART_SHED_CONE, 129.30f, 60.55f, 0.375f, 0.18f, 0.18f, 0.375f, 215, 64, 32, P58_TEX_FLAT, 0},
    {P58_KIND_SHED, P58_PART_SHED_CONE, 132.70f, 60.55f, 0.375f, 0.18f, 0.18f, 0.375f, 215, 64, 32, P58_TEX_FLAT, 0}
};

// Host-Rueckruf (siehe Kopf). ctx wird unveraendert durchgereicht.
typedef int (*P58AddBoxFn)(void *ctx, float cx, float cy, float cz,
                           float hx, float hy, float hz,
                           int r, int g, int b, int texId, int glow);

struct P58Host {
    P58AddBoxFn addBox;
    void *ctx;
};

// Laufzustand: gebaute Box-Indizes je Tabelleneintrag (-1 =
// keine Box abgelehnt) plus ehrliche Zaehler fuer Test und
// Diagnose.
struct P58State {
    int built;
    int boxIdx[P58_BOX_COUNT];
    int builtBoxes;
};

static inline int p58BoxCount(void) {
    return P58_BOX_COUNT;
}

// Standort und Masse einer Tabellenbox lesen (1 = ok, 0 = falsch).
static inline int p58BoxDef(int idx, const P58Def **out) {
    if (idx < 0 || idx >= P58_BOX_COUNT) return 0;
    if (out == NULL) return 0;
    *out = &kP58FireYard[idx];
    return 1;
}

// Zustand nullen (Box-Indizes zuruecksetzen).
static inline void p58Reset(P58State *st) {
    int i;
    if (st == NULL) return;
    st->built = 0;
    for (i = 0; i < P58_BOX_COUNT; i++) st->boxIdx[i] = -1;
    st->builtBoxes = 0;
}

// Alle 46 Uebungshof-Boxen einmalig an den Host melden: genau
// ein addBox je Tabelleneintrag, keine Wandkollisionen, kein
// Tick. Rueckgabe ist die Zahl erfolgreich gebuchter Boxen
// (0 ohne Zustand oder Host). Der Host muss VOR dem Spieler-
// Block aufgerufen werden, damit die Boxen statisch im Grid
// landen.
static inline int p58Build(P58State *st, P58Host *host) {
    int i;
    int built = 0;
    if (st == NULL) return 0;
    p58Reset(st);
    if (host == NULL || host->addBox == NULL) return 0;
    for (i = 0; i < P58_BOX_COUNT; i++) {
        const P58Def *d = &kP58FireYard[i];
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

#endif // GTA_PS2_GFX_FIRE_TRAINING_P58_H
