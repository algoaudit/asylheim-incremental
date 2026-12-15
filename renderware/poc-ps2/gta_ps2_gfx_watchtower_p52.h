// Hesepe Aussichtsturm, Vogelbeobachtungs-Huetten,
// Bluhtwiesen-Info-Pavillon und Solar-Wegpoller
// (PS2 AAA Grafik-Pfeiler 52, 1:1-Massstab; 1600 m x 1600 m,
// Ursprung (0,0) = LAB-Hallenmitte, x Ost, y Nord): ein
// 9,60 m hoher Holz-Aussichtsturm auf freier Wiese mit
// Blickrichtung Stichkanal und Felder, zwei kleine
// Vogelbeobachtungs-Huetten an ruhigen Ufer-/Wiesen-
// raendern, ein offener Info-Pavillon am Feldwegrand und
// vier beleuchtete Solar-Wegpoller entlang des ruhigen
// Zugangs zwischen Pavillon und Turm.
//
//   Gruppe A (16 Boxen): Holz-Aussichtsturm "KANALBLICK"
//     bei (1150,-1045) auf ruhiger freier Wiesenflaeche
//     suedwestlich des Stichkanals (Achse bei x = 1269,
//     Schleuse bei y = -925), Blick ueber die Felder nach
//     Nordosten zum Kanal. 4 massive Holz-Eckstuetzen
//     (TEX_WOOD, z 0..8,40 m) an den Ecken (+-1,80 m),
//     zwei Zwischenpodeste mit Oberkante 2,80 m und
//     5,60 m, obere Aussichts-Plattform mit Oberkante
//     6,80 m und umlaufendem Holz-Gelaender bis 7,85 m
//     zwischen den Stuetzen. Gestaffeltes Spitzdach aus
//     zwei Stufen und Spitze bis 9,60 m; das warme
//     Gipfellicht (glow = 1) sitzt als Leuchtband unter
//     der Spitze (z 9,30..9,45 m). Holzschild an der
//     Suedfront zwischen den Stuetzen (z 1,10..2,00 m).
//     Alle Ecken halten mindestens 12 m Abstand zu jeder
//     Strassenmittellinie, jedem Gebaeude und jeder
//     Bestands-Box (Ist: Strasse rund 90 m).
//   Gruppe B (12 Boxen): 2 Holz-Vogelbeobachtungs-
//     Huetten ("BEOBACHTUNGSHUETTE", Oberkante 2,65 m):
//     Huette A bei (1195,-1025) am suedlichen Wiesenrand
//     Richtung Stichkanal, Huette B bei (1205,-775) am
//     noerdlichen Wiesenrand. Je ein Holz-Schutzhaus
//     (TEX_WOOD, z 0,15..2,35 m) mit schmalem Sehschlitz
//     an der Ostfront (z 1,30..1,90 m), Pultdach
//     (TEX_ROOF, z 2,35..2,65 m), Holzbank vor der
//     Ostfront, hellem Fenster an der Suedfront und
//     Holztuer an der Westfront. Alle Ecken halten
//     mindestens 10 m Abstand zu jeder Strasse (Ist:
//     Huette A rund 43 m, Huette B rund 25 m).
//   Gruppe C (10 Boxen): Bluhtwiesen- und Naturschutz-
//     Info-Pavillon bei (1125,-1065) am Feldwegrand
//     westlich des Turms (Oberkante 2,95 m): 4 Holz-
//     pfosten (z 0..2,40 m), rotes Satteldach in zwei
//     Stufen (Traufe 2,40 m, First 2,95 m), beleuchtete
//     Natur-Schautafel an der Suedseite (glow = 1,
//     z 1,10..2,05 m), Holzbank darunter und 2
//     Insektenhotels aus Holz am Boden. Alle Ecken
//     halten mindestens 7,0 m Abstand zu jeder Strasse.
//   Gruppe D (8 Boxen): 4 beleuchtete Solar-Wegpoller
//     (Oberkante 1,15 m) entlang des Zugangs vom
//     Pavillon zum Aussichtsturm: anthrazitfarbener
//     Poller (TEX_METAL, z 0..0,95 m) mit warmem
//     LED-Ring (glow = 1, z 0,95..1,15 m). Alle Ecken
//     halten mindestens 5,0 m Abstand zu jeder
//     Fahrbahn (Ist: rund 99 m und mehr).
//
// Alle Winkel und Lagen sind Literale; das Modul braucht
// zur Bauzeit keine Trigonometrie und enthaelt nirgends
// eine Laufzeit-Winkelfunktion. Reines C++98 (ee-g++
// 3.2.3), kein Heap, kein STL: nur eine feste Tabelle und
// ein Host-Rueckruf wie bei gta_ps2_gfx_kleingaerten_p41.h.
// Eine Wand-Kollision meldet dieses Modul nie
// (0 Kollisionen): alle Boxen sind reine Sicht-Props.
//
// BOXBUDGET (50-FPS-Garantie): genau 46 statische Boxen
// (Deckel 46), beim Weltaufbau VOR dem Spieler-Block
// gebaut, damit sie im gta_far_render-Spatial-Grid landen
// und bis 450 m sauber gecullt werden. Danach 0 Aufwand
// je Bild (kein Tick).
//
// Freiraum-Garantien (der _test prueft sie exakt nach):
// Turm, Huetten, Pavillon und Poller halten die oben
// genannten Mindestabstaende zu allen 154 Strassen-
// Mittellinien aus hesepe_real_data.h. Kein Fussabdruck
// schneidet ein Gebaeude der 219er-Tabelle, die LAB-
// Halle, den Bulli-Start oder eine Bestands-Box der
// uebrigen Grafik-Module (3D-disjunkt geprueft).
//
// Host-Vertrag wie bei gta_ps2_gfx_kleingaerten_p41.h:
// addBox meldet eine achsparallele Box (Mitte cx,cy,cz,
// Halbmase hx,hy,hz, reine Farbe r,g,b, Textur texId mit
// -1 = flach, 3 = TEX_WOOD, 4 = TEX_ROOF bzw. 9 =
// TEX_METAL wie in main_ps2.cpp, glow 1 = Leuchtflaeche)
// und gibt den stabilen Box-Index zurueck oder -1.
// Empfohlener Adapter: appendCpuBox mit Einheitsachsen
// plus texTop/texSide/glow setzen.
#ifndef GTA_PS2_GFX_WATCHTOWER_P52_H
#define GTA_PS2_GFX_WATCHTOWER_P52_H

#include <stddef.h>

#define P52_BOX_COUNT 46
#define P52_TOWER_BOXES 16
#define P52_HUT_BOXES 12
#define P52_PAVILION_BOXES 10
#define P52_BOLLARD_BOXES 8

// Gruppen der Tabelle (nur Doku, Zaehlung und Vorschau).
#define P52_KIND_TOWER 0
#define P52_KIND_HUT 1
#define P52_KIND_PAVILION 2
#define P52_KIND_BOLLARD 3

// Teile je Gruppe (part-Feld der Tabelle).
#define P52_PART_TOWER_POST 0     // Turm: Holz-Eckstuetze
#define P52_PART_TOWER_DECK_LOW 1 // Turm: Zwischenpodest 2,80 m
#define P52_PART_TOWER_DECK_MID 2 // Turm: Zwischenpodest 5,60 m
#define P52_PART_TOWER_DECK_TOP 3 // Turm: Plattform 6,80 m
#define P52_PART_TOWER_RAIL 4     // Turm: Gelaender-Seite
#define P52_PART_TOWER_SIGN 5     // Turm: Holzschild Suedfront
#define P52_PART_TOWER_ROOF_LOW 6 // Turm: untere Dachstufe
#define P52_PART_TOWER_ROOF_MID 7 // Turm: obere Dachstufe
#define P52_PART_TOWER_LIGHT 8    // Turm: warmes Gipfellicht (glow)
#define P52_PART_TOWER_SPIKE 9    // Turm: Dachspitze bis 9,60 m
#define P52_PART_HUT_BODY 0       // Huette: Holz-Schutzhaus
#define P52_PART_HUT_ROOF 1       // Huette: Pultdach 2,35..2,65 m
#define P52_PART_HUT_SLIT 2       // Huette: Sehschlitz Ostfront
#define P52_PART_HUT_BENCH 3      // Huette: Holzbank Ostfront
#define P52_PART_HUT_WINDOW 4     // Huette: Fenster Suedfront
#define P52_PART_HUT_DOOR 5       // Huette: Tuer Westfront
#define P52_PART_PAV_POST 0       // Pavillon: Holzpfosten
#define P52_PART_PAV_ROOF_LOW 1   // Pavillon: Traufe 2,40..2,65 m
#define P52_PART_PAV_ROOF_RIDGE 2 // Pavillon: First bis 2,95 m
#define P52_PART_PAV_BOARD 3      // Pavillon: Schautafel (glow)
#define P52_PART_PAV_BENCH 4      // Pavillon: Holzbank
#define P52_PART_PAV_HOTEL 5      // Pavillon: Insektenhotel
#define P52_PART_BOLLARD_POST 0   // Poller: anthrazitfarbener Koerper
#define P52_PART_BOLLARD_RING 1   // Poller: LED-Ring (glow)

// Texturen wie in main_ps2.cpp (-1 = reine Farbe).
#define P52_TEX_FLAT (-1)
#define P52_TEX_WOOD 3
#define P52_TEX_ROOF 4
#define P52_TEX_METAL 9

struct P52Def {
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
// Jede Gruppe haelt ihre Bauart-Reihenfolge ein; der _test
// vergleicht diese Tabelle zeilengenau mit dem Kompilat.
static const P52Def kP52Props[P52_BOX_COUNT] = {
    // Aussichtsturm (1150,-1045): 4 Eckstuetzen z 0..8,40
    {P52_KIND_TOWER, P52_PART_TOWER_POST, 1148.20f, -1046.80f, 4.200f, 0.30f, 0.30f, 4.200f, 146, 108, 66, P52_TEX_WOOD, 0},
    {P52_KIND_TOWER, P52_PART_TOWER_POST, 1151.80f, -1046.80f, 4.200f, 0.30f, 0.30f, 4.200f, 146, 108, 66, P52_TEX_WOOD, 0},
    {P52_KIND_TOWER, P52_PART_TOWER_POST, 1148.20f, -1043.20f, 4.200f, 0.30f, 0.30f, 4.200f, 146, 108, 66, P52_TEX_WOOD, 0},
    {P52_KIND_TOWER, P52_PART_TOWER_POST, 1151.80f, -1043.20f, 4.200f, 0.30f, 0.30f, 4.200f, 146, 108, 66, P52_TEX_WOOD, 0},
    // Turm: Podeste 2,80 / 5,60 und Plattform 6,80 zwischen den Stuetzen
    {P52_KIND_TOWER, P52_PART_TOWER_DECK_LOW, 1150.00f, -1045.00f, 2.725f, 1.50f, 1.50f, 0.075f, 160, 122, 76, P52_TEX_WOOD, 0},
    {P52_KIND_TOWER, P52_PART_TOWER_DECK_MID, 1150.00f, -1045.00f, 5.525f, 1.50f, 1.50f, 0.075f, 160, 122, 76, P52_TEX_WOOD, 0},
    {P52_KIND_TOWER, P52_PART_TOWER_DECK_TOP, 1150.00f, -1045.00f, 6.725f, 1.50f, 1.50f, 0.075f, 160, 122, 76, P52_TEX_WOOD, 0},
    // Turm: Gelaender N/S/E/W z 6,80..7,85
    {P52_KIND_TOWER, P52_PART_TOWER_RAIL, 1150.00f, -1043.54f, 7.325f, 1.50f, 0.04f, 0.525f, 146, 108, 66, P52_TEX_WOOD, 0},
    {P52_KIND_TOWER, P52_PART_TOWER_RAIL, 1150.00f, -1046.46f, 7.325f, 1.50f, 0.04f, 0.525f, 146, 108, 66, P52_TEX_WOOD, 0},
    {P52_KIND_TOWER, P52_PART_TOWER_RAIL, 1151.46f, -1045.00f, 7.325f, 0.04f, 1.42f, 0.525f, 146, 108, 66, P52_TEX_WOOD, 0},
    {P52_KIND_TOWER, P52_PART_TOWER_RAIL, 1148.54f, -1045.00f, 7.325f, 0.04f, 1.42f, 0.525f, 146, 108, 66, P52_TEX_WOOD, 0},
    // Turm: Holzschild Suedfront z 1,10..2,00
    {P52_KIND_TOWER, P52_PART_TOWER_SIGN, 1150.00f, -1046.95f, 1.550f, 0.90f, 0.04f, 0.450f, 232, 214, 170, P52_TEX_WOOD, 0},
    // Turm: Spitzdach-Stufen, Gipfellicht und Spitze bis 9,60
    {P52_KIND_TOWER, P52_PART_TOWER_ROOF_LOW, 1150.00f, -1045.00f, 8.675f, 2.55f, 2.55f, 0.275f, 110, 76, 54, P52_TEX_ROOF, 0},
    {P52_KIND_TOWER, P52_PART_TOWER_ROOF_MID, 1150.00f, -1045.00f, 9.125f, 1.70f, 1.70f, 0.175f, 122, 84, 58, P52_TEX_ROOF, 0},
    {P52_KIND_TOWER, P52_PART_TOWER_LIGHT, 1150.00f, -1045.00f, 9.375f, 1.05f, 1.05f, 0.075f, 255, 196, 110, P52_TEX_FLAT, 1},
    {P52_KIND_TOWER, P52_PART_TOWER_SPIKE, 1150.00f, -1045.00f, 9.525f, 0.55f, 0.55f, 0.075f, 84, 62, 52, P52_TEX_ROOF, 0},
    // Vogelhuette A (1195,-1025): Korpus, Pultdach, Sehschlitz, Bank, Fenster, Tuer
    {P52_KIND_HUT, P52_PART_HUT_BODY, 1195.00f, -1025.00f, 1.250f, 1.90f, 1.60f, 1.100f, 146, 108, 66, P52_TEX_WOOD, 0},
    {P52_KIND_HUT, P52_PART_HUT_ROOF, 1195.00f, -1025.00f, 2.500f, 2.10f, 1.80f, 0.150f, 168, 52, 40, P52_TEX_ROOF, 0},
    {P52_KIND_HUT, P52_PART_HUT_SLIT, 1196.96f, -1025.00f, 1.600f, 0.04f, 0.90f, 0.300f, 38, 34, 30, P52_TEX_FLAT, 0},
    {P52_KIND_HUT, P52_PART_HUT_BENCH, 1197.30f, -1025.00f, 0.475f, 0.30f, 0.95f, 0.125f, 146, 108, 66, P52_TEX_WOOD, 0},
    {P52_KIND_HUT, P52_PART_HUT_WINDOW, 1195.60f, -1026.66f, 1.500f, 0.40f, 0.04f, 0.300f, 190, 210, 215, P52_TEX_FLAT, 0},
    {P52_KIND_HUT, P52_PART_HUT_DOOR, 1193.04f, -1025.50f, 1.150f, 0.04f, 0.45f, 1.000f, 96, 66, 40, P52_TEX_WOOD, 0},
    // Vogelhuette B (1205,-775): gleiche Bauart
    {P52_KIND_HUT, P52_PART_HUT_BODY, 1205.00f, -775.00f, 1.250f, 1.90f, 1.60f, 1.100f, 146, 108, 66, P52_TEX_WOOD, 0},
    {P52_KIND_HUT, P52_PART_HUT_ROOF, 1205.00f, -775.00f, 2.500f, 2.10f, 1.80f, 0.150f, 168, 52, 40, P52_TEX_ROOF, 0},
    {P52_KIND_HUT, P52_PART_HUT_SLIT, 1206.96f, -775.00f, 1.600f, 0.04f, 0.90f, 0.300f, 38, 34, 30, P52_TEX_FLAT, 0},
    {P52_KIND_HUT, P52_PART_HUT_BENCH, 1207.30f, -775.00f, 0.475f, 0.30f, 0.95f, 0.125f, 146, 108, 66, P52_TEX_WOOD, 0},
    {P52_KIND_HUT, P52_PART_HUT_WINDOW, 1205.60f, -776.66f, 1.500f, 0.40f, 0.04f, 0.300f, 190, 210, 215, P52_TEX_FLAT, 0},
    {P52_KIND_HUT, P52_PART_HUT_DOOR, 1203.04f, -775.50f, 1.150f, 0.04f, 0.45f, 1.000f, 96, 66, 40, P52_TEX_WOOD, 0},
    // Info-Pavillon (1125,-1065): 4 Pfosten, Satteldach, Schautafel, Bank, Hotels
    {P52_KIND_PAVILION, P52_PART_PAV_POST, 1123.00f, -1066.50f, 1.200f, 0.15f, 0.15f, 1.200f, 146, 108, 66, P52_TEX_WOOD, 0},
    {P52_KIND_PAVILION, P52_PART_PAV_POST, 1127.00f, -1066.50f, 1.200f, 0.15f, 0.15f, 1.200f, 146, 108, 66, P52_TEX_WOOD, 0},
    {P52_KIND_PAVILION, P52_PART_PAV_POST, 1123.00f, -1063.50f, 1.200f, 0.15f, 0.15f, 1.200f, 146, 108, 66, P52_TEX_WOOD, 0},
    {P52_KIND_PAVILION, P52_PART_PAV_POST, 1127.00f, -1063.50f, 1.200f, 0.15f, 0.15f, 1.200f, 146, 108, 66, P52_TEX_WOOD, 0},
    {P52_KIND_PAVILION, P52_PART_PAV_ROOF_LOW, 1125.00f, -1065.00f, 2.525f, 2.40f, 1.90f, 0.125f, 168, 52, 40, P52_TEX_ROOF, 0},
    {P52_KIND_PAVILION, P52_PART_PAV_ROOF_RIDGE, 1125.00f, -1065.00f, 2.800f, 0.70f, 1.90f, 0.150f, 186, 64, 48, P52_TEX_ROOF, 0},
    {P52_KIND_PAVILION, P52_PART_PAV_BOARD, 1125.00f, -1066.55f, 1.575f, 1.40f, 0.04f, 0.475f, 255, 214, 140, P52_TEX_FLAT, 1},
    {P52_KIND_PAVILION, P52_PART_PAV_BENCH, 1125.00f, -1066.10f, 0.450f, 1.20f, 0.30f, 0.100f, 146, 108, 66, P52_TEX_WOOD, 0},
    {P52_KIND_PAVILION, P52_PART_PAV_HOTEL, 1123.40f, -1066.95f, 0.700f, 0.45f, 0.30f, 0.400f, 200, 170, 110, P52_TEX_WOOD, 0},
    {P52_KIND_PAVILION, P52_PART_PAV_HOTEL, 1126.60f, -1066.95f, 0.700f, 0.45f, 0.30f, 0.400f, 160, 124, 84, P52_TEX_WOOD, 0},
    // Solar-Wegpoller am Zugang Pavillon -> Turm: Koerper + LED-Ring
    {P52_KIND_BOLLARD, P52_PART_BOLLARD_POST, 1129.00f, -1061.00f, 0.475f, 0.14f, 0.14f, 0.475f, 52, 54, 58, P52_TEX_METAL, 0},
    {P52_KIND_BOLLARD, P52_PART_BOLLARD_RING, 1129.00f, -1061.00f, 1.050f, 0.17f, 0.17f, 0.100f, 255, 196, 110, P52_TEX_FLAT, 1},
    {P52_KIND_BOLLARD, P52_PART_BOLLARD_POST, 1135.00f, -1056.00f, 0.475f, 0.14f, 0.14f, 0.475f, 52, 54, 58, P52_TEX_METAL, 0},
    {P52_KIND_BOLLARD, P52_PART_BOLLARD_RING, 1135.00f, -1056.00f, 1.050f, 0.17f, 0.17f, 0.100f, 255, 196, 110, P52_TEX_FLAT, 1},
    {P52_KIND_BOLLARD, P52_PART_BOLLARD_POST, 1141.00f, -1051.00f, 0.475f, 0.14f, 0.14f, 0.475f, 52, 54, 58, P52_TEX_METAL, 0},
    {P52_KIND_BOLLARD, P52_PART_BOLLARD_RING, 1141.00f, -1051.00f, 1.050f, 0.17f, 0.17f, 0.100f, 255, 196, 110, P52_TEX_FLAT, 1},
    {P52_KIND_BOLLARD, P52_PART_BOLLARD_POST, 1146.00f, -1047.00f, 0.475f, 0.14f, 0.14f, 0.475f, 52, 54, 58, P52_TEX_METAL, 0},
    {P52_KIND_BOLLARD, P52_PART_BOLLARD_RING, 1146.00f, -1047.00f, 1.050f, 0.17f, 0.17f, 0.100f, 255, 196, 110, P52_TEX_FLAT, 1}
};

// Host-Rueckruf (siehe Kopf). ctx wird unveraendert durchgereicht.
typedef int (*P52AddBoxFn)(void *ctx, float cx, float cy, float cz,
                           float hx, float hy, float hz,
                           int r, int g, int b, int texId, int glow);

struct P52Host {
    P52AddBoxFn addBox;
    void *ctx;
};

// Laufzustand: gebaute Box-Indizes je Tabelleneintrag (-1 = keine
// Box abgelehnt) plus ehrliche Zaehler fuer Test und Diagnose.
struct P52State {
    int built;
    int boxIdx[P52_BOX_COUNT];
    int builtBoxes;
};

static inline int p52BoxCount(void) {
    return P52_BOX_COUNT;
}

// Standort und Masse einer Tabellenbox lesen (1 = ok, 0 = falsch).
static inline int p52BoxDef(int idx, const P52Def **out) {
    if (idx < 0 || idx >= P52_BOX_COUNT) return 0;
    if (out == NULL) return 0;
    *out = &kP52Props[idx];
    return 1;
}

// Zustand nullen (Box-Indizes zuruecksetzen).
static inline void p52Reset(P52State *st) {
    int i;
    if (st == NULL) return;
    st->built = 0;
    for (i = 0; i < P52_BOX_COUNT; i++) st->boxIdx[i] = -1;
    st->builtBoxes = 0;
}

// Alle 46 Boxen einmalig an den Host melden: genau ein addBox je
// Tabelleneintrag, keine Wandkollisionen, kein Tick.
// Rueckgabe ist die Zahl erfolgreich gebuchter Boxen (0 ohne
// Zustand oder Host). Der Host muss VOR dem Spieler-Block
// aufgerufen werden, damit die Boxen statisch im Grid landen.
static inline int p52Build(P52State *st, P52Host *host) {
    int i;
    int built = 0;
    if (st == NULL) return 0;
    p52Reset(st);
    if (host == NULL || host->addBox == NULL) return 0;
    for (i = 0; i < P52_BOX_COUNT; i++) {
        const P52Def *d = &kP52Props[i];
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

#endif // GTA_PS2_GFX_WATCHTOWER_P52_H
