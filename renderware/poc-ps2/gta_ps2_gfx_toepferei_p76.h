// Toepferei: gestufter Brennofen mit Kuppelkappe,
// kurzem Abzug (bis 4,95 m) und leuchtendem Feuerloch,
// Drehscheiben-Arbeitsplatz mit Topf auf der Scheibe,
// 2 Trockengestelle mit 2 Boeden und Topfreihen,
// kleiner Marktstand mit Vordach, Tonhaufen und
// Brennholzstapel, Werkhuette mit Leuchtfenster,
// Zaun mit Tor und 2 Hofleuchten (PS2-Grafik).
// Ursprung (0,0) = Hofmitte, x Ost, y Nord. Alle
// Masse in Metern im echten 1:1-Massstab (Spieler 1,75 m).
// Reines C++98 (ee-g++ 3.2.3), kein Heap, kein STL, keine
// Laufzeit-Trig: nur eine const-Tabelle und Host-Rueckrufe.
//
// Budget (statisch, 0 Laufzeit-Kosten): genau 46 Boxen
// (P76_BOX_COUNT = 46), 0 neue Wandkollisionen, 0 neue
// Texturen. Der Boot-Hook laeuft im Weltaufbau VOR dem
// Spieler-Block, also landen alle Boxen im statischen
// Bereich (< playerCpuStart) im gta_far_render-Grid:
// kein Tick, keine Updates, keine neuen Texturen im VRAM.
// Nur emissives Licht (5 glow-Flaechen), keine PointLights.
//
// Lage (gegen hesepe_real_data.h, village_data.h mit
// kOsmRoadSegs und kVillageBuildings sowie allen
// Bestands-Headern geprueft): Die Anlage steht
// suedostlich der Halle auf freier Flaeche mit Mitte
// (85,-215), Fussabdruck x [65,105], y [-229,-201]:
// Brennofen im Nordwesten, Drehscheibe daneben,
// Trockengestelle im Norden, Marktstand im Suedosten,
// Tonhaufen und Brennholz in der Mitte, Werkhuette im
// Suedwesten, Zaun auf der Sued- und Ostgrenze mit Tor
// im Suedzaun und 2 Leuchten in den Hofecken.
// Kleinster Abstand jeder Box-Kante zu allen Strassen-
// achsen aus beiden Datensaetzen: ueber 10 m (Real)
// und ueber 13 m (OSM), gefordert >= 4,5 m; zur
// Gleisachse (Typ 5) ueber 900 m fern (gefordert
// >= 5,5 m). Zu allen Gebaeuden beider Tabellen bleiben
// ueber 13 m Abstand (gefordert >= 3 m, 3D-disjunkt).
// Der Fussabdruck liegt ausserhalb der Hallen-
// Ausschlusszone x [-45,45], y [-45,45]. Zu allen
// Bestands-Boxen bleiben ueber 23 m Abstand, zu den
// Mittelpunkten aller Bestands-Pfeiler ueber 25 m
// (Kante), und es gibt keine 3D-Ueberlappung.
//
// Abgrenzung zu Bestandsmotiven (kein Doppel): Der
// Brennofen ist ein gestufter Kuppelofen am Boden
// (4,95 m mit Feuerloch), nicht die Ofenhalle mit
// 12,00-m-Schornstein der Ziegelei P69; die
// Drehscheibe mit Topf und die 2-boedigen
// Trockengestelle mit Topfreihen sind eigene
// Toepferei-Motive (P69 hat Lattenroste an Pfosten);
// der Marktstand ist der kleine Verkaufsstand am
// eigenen Hof (P53 ist der Dorf-Wochenmarkt am
// Brunnen); die Werkhuette ist kein Schmiede- oder
// Buero-Pavillon der Nachbar-Pfeiler (kein Amboss,
// keine Esse, kein Fensterband).
//
// Bestandteile (46 Boxen):
//   Gruppe A Brennofen (9): Plinthe, 3 gestufte
//     Koerperstufen (z 0,20..3,60), Eisenring-Band
//     (z 2,70..2,80), Kuppelkappe (z 3,60..4,05),
//     kurzer Abzug (z 4,05..4,95), leuchtendes
//     Feuerloch an der Suedseite (glow = 1) und
//     Vortritt vor dem Loch.
//   Gruppe B Drehscheibe (5): Arbeitstisch
//     (z 0,00..0,90), Scheibe (z 0,90..1,05), Topf
//     in 2 Stufen darauf (z 1,05..1,65), Hocker.
//   Gruppe C Trockengestelle (10): 2 Gestelle mit
//     je 2 Seitenwaenden (z 0,00..2,00), 2 Boeden
//     (z 0,55..0,70 und 1,45..1,60) und Topfreihe
//     auf dem Oberboden (z 1,60..1.95).
//   Gruppe D Marktstand (8): Theke (z 0,00..1,10)
//     mit Ware, Rueckwand, 2 Frontpfosten,
//     Vordach in 2 Stufen (z 2,50..2,85) und
//     leuchtendem Haengeschild (glow = 1).
//   Gruppe E Ton und Holz (3): gestufter Tonhaufen
//     (z 0,00..1,10) und Brennholzstapel am Ofen.
//   Gruppe F Werkhuette (3): Koerper (z 0,00..2,60),
//     Dachplatte (z 2,60..2,90) und leuchtendes
//     Fenster an der Suedwand (glow = 1).
//   Gruppe G Zaun und Tor (4): Zaunplatten an der
//     Sued- und Ostgrenze (z 0,00..1,60) und blaues
//     Eingangstor im Suedzaun.
//   Gruppe H Leuchten (4): 2 Stahlmasten
//     (Schaft z 0,00..3,20) mit warm-weissen
//     Leuchtkopfen (glow = 1, z 3,20..3,42).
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
// konstruktiven Verbindungsflaechen (Stufen,
// Scheibe/Topf, Bord/Seitenwand, Mast/Leuchtkopf).
#ifndef GTA_PS2_GFX_TOEPFEREI_P76_H
#define GTA_PS2_GFX_TOEPFEREI_P76_H

#include <stddef.h>

#define P76_BOX_COUNT 46
#define P76_KILN_BOXES 9
#define P76_WHEEL_BOXES 5
#define P76_RACK_BOXES 10
#define P76_STALL_BOXES 8
#define P76_YARD_BOXES 3
#define P76_HUT_BOXES 3
#define P76_FENCE_BOXES 4
#define P76_LAMP_BOXES 4

#define P76_KIND_KILN 0
#define P76_KIND_WHEEL 1
#define P76_KIND_RACK 2
#define P76_KIND_STALL 3
#define P76_KIND_YARD 4
#define P76_KIND_HUT 5
#define P76_KIND_FENCE 6
#define P76_KIND_LAMP 7

#define P76_PART_KILN_PLINTH 0
#define P76_PART_KILN_BODY_LOW 1
#define P76_PART_KILN_BODY_MID 2
#define P76_PART_KILN_RING 3
#define P76_PART_KILN_BODY_TOP 4
#define P76_PART_KILN_CAP 5
#define P76_PART_KILN_FLUE 6
#define P76_PART_KILN_MOUTH 7
#define P76_PART_KILN_STEP 8
#define P76_PART_WHEEL_TABLE 0
#define P76_PART_WHEEL_DISC 1
#define P76_PART_WHEEL_POT_LOW 2
#define P76_PART_WHEEL_POT_TOP 3
#define P76_PART_WHEEL_STOOL 4
#define P76_PART_RACK_SIDE_W 0
#define P76_PART_RACK_SIDE_E 1
#define P76_PART_RACK_SHELF_LOW 2
#define P76_PART_RACK_SHELF_HIGH 3
#define P76_PART_RACK_POTS 4
#define P76_PART_STALL_COUNTER 0
#define P76_PART_STALL_BACK 1
#define P76_PART_STALL_POST_W 2
#define P76_PART_STALL_POST_E 3
#define P76_PART_STALL_CANOPY_LOW 4
#define P76_PART_STALL_CANOPY_HIGH 5
#define P76_PART_STALL_POTS 6
#define P76_PART_STALL_SIGN 7
#define P76_PART_YARD_CLAY_LOW 0
#define P76_PART_YARD_CLAY_TOP 1
#define P76_PART_YARD_WOOD 2
#define P76_PART_HUT_BODY 0
#define P76_PART_HUT_ROOF 1
#define P76_PART_HUT_WINDOW 2
#define P76_PART_FENCE_SW 0
#define P76_PART_FENCE_GATE 1
#define P76_PART_FENCE_SE 2
#define P76_PART_FENCE_E 3
#define P76_PART_LAMP_POST 0
#define P76_PART_LAMP_HEAD 1

// Texturen wie TEX_* in main_ps2.cpp (0 Stein, 3 Holz, 9 Metall).
#define P76_TEX_STONE 0
#define P76_TEX_WOOD 3
#define P76_TEX_METAL 9
#define P76_TEX_FLAT (-1)

struct P76Def {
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

// Die 46 Toepferei-Boxen in Baufolge (Meter, Ursprung
// Hofmitte). Der _test vergleicht diese Tabelle
// zeilengenau mit dem Kompilat.
static const P76Def kP76Toepferei[P76_BOX_COUNT] = {
    {P76_KIND_KILN, P76_PART_KILN_PLINTH, 72.0f, -208.0f, 0.1f, 3.4f, 3.4f, 0.1f, 150, 146, 138, P76_TEX_STONE, 0},
    {P76_KIND_KILN, P76_PART_KILN_BODY_LOW, 72.0f, -208.0f, 0.95f, 2.6f, 2.6f, 0.75f, 168, 96, 72, P76_TEX_STONE, 0},
    {P76_KIND_KILN, P76_PART_KILN_BODY_MID, 72.0f, -208.0f, 2.2f, 2.1f, 2.1f, 0.5f, 186, 112, 84, P76_TEX_STONE, 0},
    {P76_KIND_KILN, P76_PART_KILN_RING, 72.0f, -208.0f, 2.75f, 2.16f, 2.16f, 0.05f, 62, 64, 68, P76_TEX_METAL, 0},
    {P76_KIND_KILN, P76_PART_KILN_BODY_TOP, 72.0f, -208.0f, 3.2f, 1.6f, 1.6f, 0.4f, 198, 124, 92, P76_TEX_STONE, 0},
    {P76_KIND_KILN, P76_PART_KILN_CAP, 72.0f, -208.0f, 3.825f, 1.2f, 1.2f, 0.225f, 96, 84, 76, P76_TEX_STONE, 0},
    {P76_KIND_KILN, P76_PART_KILN_FLUE, 72.6f, -207.4f, 4.5f, 0.35f, 0.35f, 0.45f, 158, 84, 66, P76_TEX_STONE, 0},
    {P76_KIND_KILN, P76_PART_KILN_MOUTH, 72.0f, -210.66f, 0.95f, 0.9f, 0.06f, 0.55f, 255, 140, 40, P76_TEX_FLAT, 1},
    {P76_KIND_KILN, P76_PART_KILN_STEP, 72.0f, -212.5f, 0.15f, 1.8f, 1.1f, 0.15f, 150, 146, 138, P76_TEX_STONE, 0},
    {P76_KIND_WHEEL, P76_PART_WHEEL_TABLE, 84.0f, -210.0f, 0.45f, 1.6f, 1.0f, 0.45f, 150, 116, 78, P76_TEX_WOOD, 0},
    {P76_KIND_WHEEL, P76_PART_WHEEL_DISC, 84.0f, -210.0f, 0.975f, 0.55f, 0.55f, 0.075f, 140, 144, 150, P76_TEX_METAL, 0},
    {P76_KIND_WHEEL, P76_PART_WHEEL_POT_LOW, 84.0f, -210.0f, 1.2f, 0.35f, 0.35f, 0.15f, 190, 104, 70, P76_TEX_STONE, 0},
    {P76_KIND_WHEEL, P76_PART_WHEEL_POT_TOP, 84.0f, -210.0f, 1.5f, 0.27f, 0.27f, 0.15f, 210, 128, 88, P76_TEX_STONE, 0},
    {P76_KIND_WHEEL, P76_PART_WHEEL_STOOL, 84.0f, -212.3f, 0.275f, 0.5f, 0.5f, 0.275f, 110, 82, 54, P76_TEX_WOOD, 0},
    {P76_KIND_RACK, P76_PART_RACK_SIDE_W, 90.1f, -203.0f, 1.0f, 0.08f, 0.9f, 1.0f, 120, 92, 62, P76_TEX_WOOD, 0},
    {P76_KIND_RACK, P76_PART_RACK_SIDE_E, 93.9f, -203.0f, 1.0f, 0.08f, 0.9f, 1.0f, 120, 92, 62, P76_TEX_WOOD, 0},
    {P76_KIND_RACK, P76_PART_RACK_SHELF_LOW, 92.0f, -203.0f, 0.625f, 1.74f, 0.85f, 0.075f, 196, 164, 112, P76_TEX_WOOD, 0},
    {P76_KIND_RACK, P76_PART_RACK_SHELF_HIGH, 92.0f, -203.0f, 1.525f, 1.74f, 0.85f, 0.075f, 208, 178, 126, P76_TEX_WOOD, 0},
    {P76_KIND_RACK, P76_PART_RACK_POTS, 92.0f, -203.0f, 1.775f, 1.7f, 0.6f, 0.175f, 196, 110, 76, P76_TEX_STONE, 0},
    {P76_KIND_RACK, P76_PART_RACK_SIDE_W, 100.1f, -203.0f, 1.0f, 0.08f, 0.9f, 1.0f, 120, 92, 62, P76_TEX_WOOD, 0},
    {P76_KIND_RACK, P76_PART_RACK_SIDE_E, 103.9f, -203.0f, 1.0f, 0.08f, 0.9f, 1.0f, 120, 92, 62, P76_TEX_WOOD, 0},
    {P76_KIND_RACK, P76_PART_RACK_SHELF_LOW, 102.0f, -203.0f, 0.625f, 1.74f, 0.85f, 0.075f, 196, 164, 112, P76_TEX_WOOD, 0},
    {P76_KIND_RACK, P76_PART_RACK_SHELF_HIGH, 102.0f, -203.0f, 1.525f, 1.74f, 0.85f, 0.075f, 208, 178, 126, P76_TEX_WOOD, 0},
    {P76_KIND_RACK, P76_PART_RACK_POTS, 102.0f, -203.0f, 1.775f, 1.7f, 0.6f, 0.175f, 196, 110, 76, P76_TEX_STONE, 0},
    {P76_KIND_STALL, P76_PART_STALL_COUNTER, 96.0f, -218.0f, 0.55f, 3.2f, 1.1f, 0.55f, 150, 116, 78, P76_TEX_WOOD, 0},
    {P76_KIND_STALL, P76_PART_STALL_BACK, 96.0f, -216.82f, 1.2f, 3.2f, 0.08f, 1.2f, 120, 92, 62, P76_TEX_WOOD, 0},
    {P76_KIND_STALL, P76_PART_STALL_POST_W, 92.9f, -219.25f, 1.25f, 0.09f, 0.09f, 1.25f, 96, 74, 50, P76_TEX_WOOD, 0},
    {P76_KIND_STALL, P76_PART_STALL_POST_E, 99.1f, -219.25f, 1.25f, 0.09f, 0.09f, 1.25f, 96, 74, 50, P76_TEX_WOOD, 0},
    {P76_KIND_STALL, P76_PART_STALL_CANOPY_LOW, 96.0f, -218.0f, 2.575f, 3.6f, 1.7f, 0.075f, 168, 64, 54, P76_TEX_WOOD, 0},
    {P76_KIND_STALL, P76_PART_STALL_CANOPY_HIGH, 96.0f, -218.0f, 2.75f, 3.2f, 1.3f, 0.1f, 188, 84, 70, P76_TEX_WOOD, 0},
    {P76_KIND_STALL, P76_PART_STALL_POTS, 96.0f, -218.0f, 1.3f, 2.8f, 0.7f, 0.2f, 202, 118, 82, P76_TEX_STONE, 0},
    {P76_KIND_STALL, P76_PART_STALL_SIGN, 96.0f, -219.2f, 1.95f, 1.8f, 0.05f, 0.2f, 255, 238, 200, P76_TEX_FLAT, 1},
    {P76_KIND_YARD, P76_PART_YARD_CLAY_LOW, 82.0f, -223.0f, 0.3f, 2.2f, 1.6f, 0.3f, 148, 128, 104, P76_TEX_STONE, 0},
    {P76_KIND_YARD, P76_PART_YARD_CLAY_TOP, 82.0f, -223.0f, 0.85f, 1.4f, 1.0f, 0.25f, 172, 152, 124, P76_TEX_STONE, 0},
    {P76_KIND_YARD, P76_PART_YARD_WOOD, 79.0f, -214.5f, 0.45f, 1.8f, 0.8f, 0.45f, 128, 94, 58, P76_TEX_WOOD, 0},
    {P76_KIND_HUT, P76_PART_HUT_BODY, 70.0f, -222.0f, 1.3f, 2.5f, 2.0f, 1.3f, 232, 220, 198, P76_TEX_STONE, 0},
    {P76_KIND_HUT, P76_PART_HUT_ROOF, 70.0f, -222.0f, 2.75f, 2.8f, 2.3f, 0.15f, 72, 76, 84, P76_TEX_METAL, 0},
    {P76_KIND_HUT, P76_PART_HUT_WINDOW, 70.0f, -224.06f, 1.7f, 0.8f, 0.06f, 0.45f, 255, 238, 200, P76_TEX_FLAT, 1},
    {P76_KIND_FENCE, P76_PART_FENCE_SW, 73.0f, -228.95f, 0.8f, 8.0f, 0.05f, 0.8f, 96, 104, 110, P76_TEX_METAL, 0},
    {P76_KIND_FENCE, P76_PART_FENCE_GATE, 83.0f, -228.95f, 0.8f, 2.0f, 0.05f, 0.8f, 52, 96, 150, P76_TEX_METAL, 0},
    {P76_KIND_FENCE, P76_PART_FENCE_SE, 95.0f, -228.95f, 0.8f, 10.0f, 0.05f, 0.8f, 96, 104, 110, P76_TEX_METAL, 0},
    {P76_KIND_FENCE, P76_PART_FENCE_E, 104.95f, -214.95f, 0.8f, 0.05f, 13.95f, 0.8f, 96, 104, 110, P76_TEX_METAL, 0},
    {P76_KIND_LAMP, P76_PART_LAMP_POST, 66.5f, -228.0f, 1.6f, 0.07f, 0.07f, 1.6f, 96, 100, 106, P76_TEX_METAL, 0},
    {P76_KIND_LAMP, P76_PART_LAMP_HEAD, 66.5f, -228.0f, 3.31f, 0.22f, 0.22f, 0.11f, 255, 238, 200, P76_TEX_FLAT, 1},
    {P76_KIND_LAMP, P76_PART_LAMP_POST, 104.0f, -202.0f, 1.6f, 0.07f, 0.07f, 1.6f, 96, 100, 106, P76_TEX_METAL, 0},
    {P76_KIND_LAMP, P76_PART_LAMP_HEAD, 104.0f, -202.0f, 3.31f, 0.22f, 0.22f, 0.11f, 255, 238, 200, P76_TEX_FLAT, 1},

};

// Host-Rueckruf (siehe Kopf). ctx wird unveraendert durchgereicht.
typedef int (*P76AddBoxFn)(void *ctx, float cx, float cy, float cz,
                           float hx, float hy, float hz,
                           int texId, int r, int g, int b, int glow);

struct P76Host {
    P76AddBoxFn addBox;
    void *ctx;
};

// Laufzustand: gebaute Box-Indizes je Tabelleneintrag (-1 =
// keine Box abgelehnt) plus ehrliche Zaehler fuer Test und
// Diagnose.
struct P76State {
    int built;
    int boxIdx[P76_BOX_COUNT];
    int builtBoxes;
};

static inline int p76BoxCount(void) {
    return P76_BOX_COUNT;
}

// Standort und Masse einer Tabellenbox lesen (1 = ok, 0 = falsch).
static inline int p76BoxDef(int idx, const P76Def **out) {
    if (idx < 0 || idx >= P76_BOX_COUNT) return 0;
    if (out == NULL) return 0;
    *out = &kP76Toepferei[idx];
    return 1;
}

// Zustand nullen (Box-Indizes zuruecksetzen).
static inline void p76Reset(P76State *st) {
    int i;
    if (st == NULL) return;
    st->built = 0;
    for (i = 0; i < P76_BOX_COUNT; i++) st->boxIdx[i] = -1;
    st->builtBoxes = 0;
}

// Alle 46 Toepferei-Boxen einmalig an den Host melden:
// genau ein addBox je Tabelleneintrag, keine
// Wandkollisionen, kein Tick. Rueckgabe ist die Zahl
// erfolgreich gebuchter Boxen (0 ohne Zustand oder Host).
// Der Host muss VOR dem Spieler-Block aufgerufen werden,
// damit die Boxen statisch im Grid landen.
static inline int p76Build(P76State *st, P76Host *host) {
    int i;
    int built = 0;
    if (st == NULL) return 0;
    p76Reset(st);
    if (host == NULL || host->addBox == NULL) return 0;
    for (i = 0; i < P76_BOX_COUNT; i++) {
        const P76Def *d = &kP76Toepferei[i];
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

#endif // GTA_PS2_GFX_TOEPFEREI_P76_H
