// Historisches Dorf-Brunnenhaus mit Uhrtuermchen, niedersaechsische
// Obst-Mosterei-Scheune, zwei beleuchtete E-Bike-Ladestationen und
// vier Holz-Rankpergolen mit Blumen (PS2 AAA Grafik-Pfeiler 49,
// echter 1:1-Massstab; Spieler 1,75 m; Ursprung (0,0) =
// Hallenmittelpunkt, x Ost, y Nord).
// Reines C++98 (ee-g++ 3.2.3), kein Heap, kein STL, keine
// Laufzeit-Trig: nur eine const-Tabelle und ein Host-Rueckruf.
//
// Budget (50-FPS-Garantie): genau 46 statische Boxen
// (Deckel 46), beim Weltaufbau VOR dem Spieler-Block gebaut,
// damit sie im gta_far_render-Grid landen: 0 Laufzeit-CPU-
// Kosten pro Bild, kein Tick, keine Updates, 0 neue
// Wandkollisionen.
//
// Gruppe A (12 Boxen): Historisches Dorf-Brunnenhaus (4,20 m
// gesamt) auf ruhiger freier Parkflaeche suedwestlich der
// LAB-Halle (-110,-170): Naturstein-Brunnenbecken
// (0..0,85 m, TEX_STONE) mit blauem Wasser (0,70..0,80 m),
// vier Holz-Ecksaeulen (0..2,65 m, TEX_WOOD), spitzes
// gestuftes Ziegeldach (TEX_ROOF, 2,65..3,55 m), kleines
// Uhr-Tuermchen (3,55..4,00 m) mit warm beleuchtetem
// Zifferblatt an der Suedseite (glow = 1, 3,615..3,935 m),
// Tuermchen-Kappe und Spitze bis exakt 4,20 m.
// Gruppe B (12 Boxen): Niedersaechsische Obst-Mosterei-
// Scheune (First 5,60 m) auf freiem Obstwiesen-Rand im
// Nordosten (450,370): Klinker-Sockel (TEX_BRICK, 0..0,60 m),
// Holz-Fachwerk-Korpus (TEX_WOOD, 0,60..3,60 m), grosses
// Holz-Tor an der Suedwand (0..3,10 m), gestuftes rotes
// Ziegeldach (TEX_ROOF, 3,60..5,60 m) mit Firstbalken,
// warme Hofleuchte ueber dem Tor (glow = 1, 3,25..3,45 m),
// zwei dunkle Fachwerk-Streben an der Suedfront, zwei
// Apfel-Fass-Bloecke und ein Apfelkisten-Block vor der
// Suedwand.
// Gruppe C (10 Boxen = 2 x 5): zwei ueberdachte graugruene
// E-Bike- und Fahrrad-Ladestationen (2,35 m) am LAB-
// Vorplatzrand (50,25) und am Bahnhofsvorplatz westlich
// der Bahnhofsgebaude (905,95): Ladesaeule (TEX_METAL,
// 0..2,10 m), leuchtendes gruen-weisses Lade-Display an
// der Suedseite (glow = 1, z = 1,05..1,75 m), Schutzdach
// (2,10..2,35 m) und je zwei Ladebuegel-Aufstaender
// (0..0,75 m) vor der Saeule.
// Gruppe D (12 Boxen = 4 x 3): vier bepflanzte Holz-
// Rankpergolen (Kopffreiheit 2,70 m) an ruhigen Park- und
// Fusswegraendern: am Brunnenhaus-Park (-92,-162), am
// Obstwiesenrand vor der Mosterei (430,355), am Nordpark
// (280,190) und am suedlichen Dorfwegpark (510,-135).
// Je Pergola zwei Holzpfosten (TEX_WOOD, 0..2,70 m) und
// ein oberer Rankbalken mit gruener Laub- und Blueten-
// Auflage (TEX_GRASS, 2,70..2,88 m; Unterkante = 2,70 m
// Kopffreiheit).
//
// Freiraum-Garantien (die Pruefung belegt sie exakt nach):
// alle Boxen bleiben mindestens 4,5 m von jeder
// Fahrbahn-Mittellinie der 154 echten Segmente aus
// hesepe_real_data.h entfernt (Brunnenhaus ueber 6 m,
// Mosterei ueber 10 m, Pergolen ueber 5 m, jeweils an
// gerundeten Ecken gemessen); alle Boxen sind 3D-disjunkt
// zu allen 219 Gebaeuden der 1:1-Daten, zur LAB-Halle und
// zum Bulli-Start sowie zu allen Bestandsboxen der
// uebrigen Grafik-Pfeiler im Repo.
//
// Host-Vertrag wie bei den Schwester-Modulen: addBox meldet
// eine achsparallele Box (Mitte cx,cy,cz, Halbmase
// hx,hy,hz, Textur texId wie TEX_* in main_ps2.cpp,
// -1 = reine Farbe, reine Farbe r,g,b, glow 1 =
// Leuchtflaeche) und gibt den stabilen Box-Index zurueck
// oder -1. Empfohlener Adapter: appendCpuBox plus
// texTop/texSide/glow setzen. Alle 46 Boxen sind
// achsparallele Literale (0 Laufzeit-Trig).
#ifndef GTA_PS2_GFX_WELLHOUSE_P49_H
#define GTA_PS2_GFX_WELLHOUSE_P49_H

#include <stddef.h>

#define P49_BOX_COUNT 46
#define P49_WELL_BOXES 12
#define P49_BARN_BOXES 12
#define P49_EBIKE_BOXES 10
#define P49_PERGOLA_BOXES 12

// Gruppen der Tabelle (nur Doku, Zaehlung und Vorschau).
#define P49_KIND_WELL 0
#define P49_KIND_BARN 1
#define P49_KIND_EBIKE 2
#define P49_KIND_PERGOLA 3

// Teile je Gruppe (part-Feld der Tabelle).
#define P49_PART_BASIN 0      // Brunnenhaus: Naturstein-Brunnenbecken
#define P49_PART_WATER 1      // Brunnenhaus: blaues Wasser im Becken
#define P49_PART_POST 2       // Brunnenhaus: Holz-Ecksaeule (0..2,65 m)
#define P49_PART_ROOF_LO 3    // Brunnenhaus: Ziegeldach-Unterstufe
#define P49_PART_ROOF_HI 4    // Brunnenhaus: Ziegeldach-Oberstufe (bis 3,55 m)
#define P49_PART_TURRET 5     // Brunnenhaus: Uhr-Tuermchen (3,55..4,00 m)
#define P49_PART_CLOCK 6      // Brunnenhaus: leuchtendes Zifferblatt (glow)
#define P49_PART_CAP 7        // Brunnenhaus: Tuermchen-Kappe
#define P49_PART_TIP 8        // Brunnenhaus: Spitze (bis 4,20 m)
#define P49_PART_PLINTH 0     // Mosterei: Klinker-Sockel
#define P49_PART_BODY 1       // Mosterei: Holz-Fachwerk-Korpus
#define P49_PART_GATE 2       // Mosterei: grosses Holz-Tor (0..3,10 m)
#define P49_PART_BARN_ROOF_LO 3 // Mosterei: Ziegeldach-Unterstufe
#define P49_PART_BARN_ROOF_HI 4 // Mosterei: Ziegeldach-Oberstufe
#define P49_PART_RIDGE 5      // Mosterei: Firstbalken (bis 5,60 m)
#define P49_PART_LAMP 6       // Mosterei: warme Hofleuchte (glow)
#define P49_PART_TIMBER 7     // Mosterei: Fachwerk-Strebe Suedfront
#define P49_PART_BARREL 8     // Mosterei: Apfel-Fass-Block vor der Wand
#define P49_PART_CRATE 9      // Mosterei: Apfelkisten-Block
#define P49_PART_PILLAR 0     // E-Bike: graugruene Ladesaeule
#define P49_PART_DISPLAY 1    // E-Bike: leuchtendes Lade-Display (glow)
#define P49_PART_CANOPY 2     // E-Bike: Schutzdach (bis 2,35 m)
#define P49_PART_HOOP 3       // E-Bike: Ladebuegel-Aufstaender
#define P49_PART_GPOST 0      // Pergola: Holzpfosten (0..2,70 m)
#define P49_PART_RANKTOP 1    // Pergola: Rankbalken mit Laub und Blueten

// Texturen wie TEX_* in main_ps2.cpp (-1 = reine Farbe).
#define P49_TEX_FLAT (-1)
#define P49_TEX_STONE 0
#define P49_TEX_WOOD 3
#define P49_TEX_ROOF 4
#define P49_TEX_BRICK 5
#define P49_TEX_GRASS 6
#define P49_TEX_METAL 9

// Bauhoehen der Tabelle (nur Doku; die Pruefung liest die
// Tabelle selbst, nicht diese Makros).
#define P49_WELL_TOP_Z 4.20f
#define P49_BARN_RIDGE_Z 5.60f
#define P49_BARN_GATE_TOP_Z 3.10f
#define P49_EBIKE_TOP_Z 2.35f
#define P49_PERGOLA_CLEAR_Z 2.70f

struct P49Def {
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
static const P49Def kP49Props[P49_BOX_COUNT] = {
    // Gruppe A: Dorf-Brunnenhaus (-110,-170), Spitze 4,20 m
    {P49_KIND_WELL, P49_PART_BASIN, -110.00f, -170.00f, 0.425f, 1.70f, 1.70f, 0.425f, 168, 162, 150, P49_TEX_STONE, 0},
    {P49_KIND_WELL, P49_PART_WATER, -110.00f, -170.00f, 0.750f, 1.35f, 1.35f, 0.050f, 52, 130, 190, P49_TEX_FLAT, 0},
    {P49_KIND_WELL, P49_PART_POST, -111.45f, -171.45f, 1.325f, 0.09f, 0.09f, 1.325f, 122, 92, 58, P49_TEX_WOOD, 0},
    {P49_KIND_WELL, P49_PART_POST, -108.55f, -171.45f, 1.325f, 0.09f, 0.09f, 1.325f, 122, 92, 58, P49_TEX_WOOD, 0},
    {P49_KIND_WELL, P49_PART_POST, -111.45f, -168.55f, 1.325f, 0.09f, 0.09f, 1.325f, 122, 92, 58, P49_TEX_WOOD, 0},
    {P49_KIND_WELL, P49_PART_POST, -108.55f, -168.55f, 1.325f, 0.09f, 0.09f, 1.325f, 122, 92, 58, P49_TEX_WOOD, 0},
    {P49_KIND_WELL, P49_PART_ROOF_LO, -110.00f, -170.00f, 2.875f, 2.20f, 2.20f, 0.225f, 150, 66, 50, P49_TEX_ROOF, 0},
    {P49_KIND_WELL, P49_PART_ROOF_HI, -110.00f, -170.00f, 3.325f, 1.50f, 1.50f, 0.225f, 138, 58, 44, P49_TEX_ROOF, 0},
    {P49_KIND_WELL, P49_PART_TURRET, -110.00f, -170.00f, 3.775f, 0.55f, 0.55f, 0.225f, 110, 82, 52, P49_TEX_WOOD, 0},
    {P49_KIND_WELL, P49_PART_CLOCK, -110.00f, -170.58f, 3.775f, 0.42f, 0.03f, 0.160f, 255, 210, 130, P49_TEX_FLAT, 1},
    {P49_KIND_WELL, P49_PART_CAP, -110.00f, -170.00f, 4.060f, 0.75f, 0.75f, 0.060f, 120, 52, 42, P49_TEX_ROOF, 0},
    {P49_KIND_WELL, P49_PART_TIP, -110.00f, -170.00f, 4.160f, 0.30f, 0.30f, 0.040f, 52, 54, 58, P49_TEX_METAL, 0},
    // Gruppe B: Obst-Mosterei-Scheune (450,370), First 5,60 m
    {P49_KIND_BARN, P49_PART_PLINTH, 450.00f, 370.00f, 0.300f, 6.20f, 3.70f, 0.300f, 146, 88, 66, P49_TEX_BRICK, 0},
    {P49_KIND_BARN, P49_PART_BODY, 450.00f, 370.00f, 2.100f, 6.00f, 3.50f, 1.500f, 146, 108, 66, P49_TEX_WOOD, 0},
    {P49_KIND_BARN, P49_PART_GATE, 450.00f, 366.44f, 1.550f, 1.70f, 0.06f, 1.550f, 96, 66, 40, P49_TEX_WOOD, 0},
    {P49_KIND_BARN, P49_PART_BARN_ROOF_LO, 450.00f, 370.00f, 4.000f, 6.40f, 4.10f, 0.400f, 150, 66, 50, P49_TEX_ROOF, 0},
    {P49_KIND_BARN, P49_PART_BARN_ROOF_HI, 450.00f, 370.00f, 4.725f, 6.20f, 2.60f, 0.325f, 150, 66, 50, P49_TEX_ROOF, 0},
    {P49_KIND_BARN, P49_PART_RIDGE, 450.00f, 370.00f, 5.325f, 6.40f, 0.70f, 0.275f, 120, 52, 42, P49_TEX_ROOF, 0},
    {P49_KIND_BARN, P49_PART_LAMP, 450.00f, 366.34f, 3.350f, 0.80f, 0.04f, 0.100f, 255, 200, 110, P49_TEX_FLAT, 1},
    {P49_KIND_BARN, P49_PART_TIMBER, 445.50f, 366.44f, 2.100f, 0.18f, 0.06f, 1.500f, 96, 66, 40, P49_TEX_WOOD, 0},
    {P49_KIND_BARN, P49_PART_TIMBER, 454.50f, 366.44f, 2.100f, 0.18f, 0.06f, 1.500f, 96, 66, 40, P49_TEX_WOOD, 0},
    {P49_KIND_BARN, P49_PART_BARREL, 447.50f, 364.50f, 0.475f, 0.55f, 0.45f, 0.475f, 168, 84, 48, P49_TEX_WOOD, 0},
    {P49_KIND_BARN, P49_PART_BARREL, 452.50f, 364.50f, 0.475f, 0.55f, 0.45f, 0.475f, 168, 84, 48, P49_TEX_WOOD, 0},
    {P49_KIND_BARN, P49_PART_CRATE, 455.50f, 364.80f, 0.350f, 0.70f, 0.40f, 0.350f, 170, 130, 70, P49_TEX_WOOD, 0},
    // Gruppe C: E-Bike-Ladestation LAB-Vorplatz (50,25)
    {P49_KIND_EBIKE, P49_PART_PILLAR, 50.00f, 25.00f, 1.050f, 0.28f, 0.22f, 1.050f, 94, 116, 104, P49_TEX_METAL, 0},
    {P49_KIND_EBIKE, P49_PART_DISPLAY, 50.00f, 24.75f, 1.400f, 0.20f, 0.03f, 0.350f, 140, 255, 190, P49_TEX_FLAT, 1},
    {P49_KIND_EBIKE, P49_PART_CANOPY, 50.00f, 25.00f, 2.225f, 1.20f, 0.70f, 0.125f, 84, 104, 96, P49_TEX_METAL, 0},
    {P49_KIND_EBIKE, P49_PART_HOOP, 49.45f, 24.45f, 0.375f, 0.06f, 0.06f, 0.375f, 150, 156, 160, P49_TEX_METAL, 0},
    {P49_KIND_EBIKE, P49_PART_HOOP, 50.55f, 24.45f, 0.375f, 0.06f, 0.06f, 0.375f, 150, 156, 160, P49_TEX_METAL, 0},
    // Gruppe C: E-Bike-Ladestation Bahnhofsvorplatz (905,95)
    {P49_KIND_EBIKE, P49_PART_PILLAR, 905.00f, 95.00f, 1.050f, 0.28f, 0.22f, 1.050f, 94, 116, 104, P49_TEX_METAL, 0},
    {P49_KIND_EBIKE, P49_PART_DISPLAY, 905.00f, 94.75f, 1.400f, 0.20f, 0.03f, 0.350f, 140, 255, 190, P49_TEX_FLAT, 1},
    {P49_KIND_EBIKE, P49_PART_CANOPY, 905.00f, 95.00f, 2.225f, 1.20f, 0.70f, 0.125f, 84, 104, 96, P49_TEX_METAL, 0},
    {P49_KIND_EBIKE, P49_PART_HOOP, 904.45f, 94.45f, 0.375f, 0.06f, 0.06f, 0.375f, 150, 156, 160, P49_TEX_METAL, 0},
    {P49_KIND_EBIKE, P49_PART_HOOP, 905.55f, 94.45f, 0.375f, 0.06f, 0.06f, 0.375f, 150, 156, 160, P49_TEX_METAL, 0},
    // Gruppe D: Rankpergola am Brunnenhaus-Park (-92,-162)
    {P49_KIND_PERGOLA, P49_PART_GPOST, -93.40f, -162.00f, 1.350f, 0.09f, 0.09f, 1.350f, 122, 92, 58, P49_TEX_WOOD, 0},
    {P49_KIND_PERGOLA, P49_PART_GPOST, -90.60f, -162.00f, 1.350f, 0.09f, 0.09f, 1.350f, 122, 92, 58, P49_TEX_WOOD, 0},
    {P49_KIND_PERGOLA, P49_PART_RANKTOP, -92.00f, -162.00f, 2.790f, 1.70f, 0.28f, 0.090f, 104, 168, 78, P49_TEX_GRASS, 0},
    // Gruppe D: Rankpergola am Obstwiesenrand (430,355)
    {P49_KIND_PERGOLA, P49_PART_GPOST, 428.60f, 355.00f, 1.350f, 0.09f, 0.09f, 1.350f, 122, 92, 58, P49_TEX_WOOD, 0},
    {P49_KIND_PERGOLA, P49_PART_GPOST, 431.40f, 355.00f, 1.350f, 0.09f, 0.09f, 1.350f, 122, 92, 58, P49_TEX_WOOD, 0},
    {P49_KIND_PERGOLA, P49_PART_RANKTOP, 430.00f, 355.00f, 2.790f, 1.70f, 0.28f, 0.090f, 104, 168, 78, P49_TEX_GRASS, 0},
    // Gruppe D: Rankpergola am Nordpark (280,190)
    {P49_KIND_PERGOLA, P49_PART_GPOST, 278.60f, 190.00f, 1.350f, 0.09f, 0.09f, 1.350f, 122, 92, 58, P49_TEX_WOOD, 0},
    {P49_KIND_PERGOLA, P49_PART_GPOST, 281.40f, 190.00f, 1.350f, 0.09f, 0.09f, 1.350f, 122, 92, 58, P49_TEX_WOOD, 0},
    {P49_KIND_PERGOLA, P49_PART_RANKTOP, 280.00f, 190.00f, 2.790f, 1.70f, 0.28f, 0.090f, 104, 168, 78, P49_TEX_GRASS, 0},
    // Gruppe D: Rankpergola am suedlichen Dorfwegpark (510,-135)
    {P49_KIND_PERGOLA, P49_PART_GPOST, 508.60f, -135.00f, 1.350f, 0.09f, 0.09f, 1.350f, 122, 92, 58, P49_TEX_WOOD, 0},
    {P49_KIND_PERGOLA, P49_PART_GPOST, 511.40f, -135.00f, 1.350f, 0.09f, 0.09f, 1.350f, 122, 92, 58, P49_TEX_WOOD, 0},
    {P49_KIND_PERGOLA, P49_PART_RANKTOP, 510.00f, -135.00f, 2.790f, 1.70f, 0.28f, 0.090f, 104, 168, 78, P49_TEX_GRASS, 0},
};

// Host-Rueckruf (siehe Kopf). ctx wird unveraendert durchgereicht.
typedef int (*P49AddBoxFn)(void *ctx, float cx, float cy, float cz,
                           float hx, float hy, float hz,
                           int r, int g, int b, int texId, int glow);

struct P49Host {
    P49AddBoxFn addBox;
    void *ctx;
};

// Laufzustand: gebaute Box-Indizes je Tabelleneintrag (-1 =
// keine Box abgelehnt) plus ehrliche Zaehler fuer Test und
// Diagnose.
struct P49State {
    int built;
    int boxIdx[P49_BOX_COUNT];
    int builtBoxes;
};

static inline int p49BoxCount(void) {
    return P49_BOX_COUNT;
}

// Standort und Masse einer Tabellenbox lesen (1 = ok, 0 = falsch).
static inline int p49BoxDef(int idx, const P49Def **out) {
    if (idx < 0 || idx >= P49_BOX_COUNT) return 0;
    if (out == NULL) return 0;
    *out = &kP49Props[idx];
    return 1;
}

// Zustand nullen (Box-Indizes zuruecksetzen).
static inline void p49Reset(P49State *st) {
    int i;
    if (st == NULL) return;
    st->built = 0;
    for (i = 0; i < P49_BOX_COUNT; i++) st->boxIdx[i] = -1;
    st->builtBoxes = 0;
}

// Alle 46 Boxen einmalig an den Host melden: genau ein
// addBox je Tabelleneintrag, keine Wandkollisionen, kein
// Tick. Rueckgabe ist die Zahl erfolgreich gebuchter Boxen
// (0 ohne Zustand oder Host). Der Host muss VOR dem
// Spieler-Block aufgerufen werden, damit die Boxen
// statisch im Grid landen.
static inline int p49Build(P49State *st, P49Host *host) {
    int i;
    int built = 0;
    if (st == NULL) return 0;
    p49Reset(st);
    if (host == NULL || host->addBox == NULL) return 0;
    for (i = 0; i < P49_BOX_COUNT; i++) {
        const P49Def *d = &kP49Props[i];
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

#endif // GTA_PS2_GFX_WELLHOUSE_P49_H
