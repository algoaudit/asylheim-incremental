// Molkerei (Dairy): weiss getuente Haupthalle mit
// Verladerampe und Vordach, gestufte Milchkanne-
// Rampe mit 6 Kannen, Tankwagen-Bucht mit Platte
// und 2 Puffern, kleiner Kessel mit Schornstein,
// Buero-Anbau mit leuchtendem Fenster und Schild,
// Kistenstapel, Zaun mit Tor und 2 Leuchten
// (PS2-Grafik, Pfeiler 70).
// Ursprung (0,0) = Hallenmittelpunkt, x Ost, y Nord. Alle
// Masse in Metern im echten 1:1-Massstab (Spieler 1,75 m).
// Reines C++98 (ee-g++ 3.2.3), kein Heap, kein STL, keine
// Laufzeit-Trig: nur eine const-Tabelle und Host-Rueckrufe.
//
// Budget (statisch, 0 Laufzeit-Kosten): genau 46 Boxen
// (P70_BOX_COUNT = 46), 0 neue Wandkollisionen, 0 neue
// Texturen. Der Boot-Hook laeuft im Weltaufbau VOR dem
// Spieler-Block, also landen alle Boxen im statischen
// Bereich (< playerCpuStart) im gta_far_render-Grid:
// kein Tick, keine Updates, keine neuen Texturen im VRAM.
//
// Lage (gegen village_data.h mit kOsmRoadSegs und
// kVillageBuildings, hesepe_real_data.h mit Gleisachse
// Typ 5 und allen Gebaeude-Tabellen sowie allen
// Bestands-Headern geprueft): Die Anlage steht nord-
// westlich der Halle in freier Flaeche mit Mitte
// (-300,200), Fussabdruck x [-319,04,-280,96],
// y [185,96,214,04], Zaun auf der Grundstuecksgrenze.
// Kleinster Abstand jeder Box-Kante zu allen Strassen-
// achsen aus beiden Datensaetzen: OSM-Strasse Klasse
// ueber 45 m, Real-Strasse ueber 112 m (gefordert
// >= 4,5 m); zur Gleisachse Typ 5 rund 1488 m
// (gefordert >= 5,5 m). Zu allen Gebaeuden beider
// Tabellen bleiben ueber 11 m Abstand (gefordert
// >= 3 m, 3D-disjunkt). Der Fussabdruck liegt
// ausserhalb der Hallen-Ausschlusszone
// x [-45,45], y [-45,45]. Zur nachsten Pfeiler-
// Mitte (P65 Wasserturm) bleiben ueber 130 m
// (gefordert >= 25 m zu allen Pfeilern P1-P68),
// und zu allen Bestands-Boxen gibt es keine
// 3D-Ueberlappung.
//
// Bestandteile (46 Boxen):
//   Gruppe A Haupthalle (10): Sockel (z 0,00..0,30),
//     weiss getuenter Koerper (z 0,30..4,50), Dachplatte
//     mit Ueberstand (z 4,50..4,80), Laderampe suedlich
//     (z 0,00..1,00) mit Vordach bei 3,20 m (Platte
//     z 3,05..3,20 auf 2 Stuetzen ab Rampe), grosses
//     Schiebetor (z 1,00..2,50) mit Laufschiene und
//     hellem Fensterband an der Suedseite.
//   Gruppe B Milchkanne-Rampe (9): 3 Stufen abfallend
//     nach Sueden (Oberkanten 0,75 / 0,50 / 0,25 m)
//     und 6 Milchkanne als Metallboxen in der
//     Abstufung (2 auf der Rampe z 1,00..1,85, 2 auf
//     Stufe 1, 1 auf Stufe 2, 1 auf Stufe 3).
//   Gruppe C Tankbucht (3): Betonplatte
//     (z 0,00..0,12) und 2 gelbe Pufferpfosten
//     (z 0,12..1,12) am suedlichen Plattenrand.
//   Gruppe D Kessel (3): Kesselkoerper (z 0,00..2,60),
//     Schornstein (z 2,60..6,20) mit Kappe, Oberkante
//     genau 6,50 m.
//   Gruppe E Buero-Anbau (5): Koerper (z 0,00..2,80)
//     mit Dach (z 2,80..3,00), Tuer (z 0,20..2,00),
//     leuchtendem Fenster (z 1,40..2,40, glow = 1)
//     und leuchtendem Schild darueber (glow = 1).
//   Gruppe F Hof (16): 3 Kistenstapel zu je 2 Kisten
//     (Westsuedecke, Tankplatte, Westseite der Halle),
//     Zaunplatten auf der Grenze (Nord, Ost, West und
//     Sued in 2 Feldern, z 0,00..1,70) mit Tor im
//     Suedzaun und 2 Hofleuchten am Tor (Mast
//     z 0,00..3,20, Kopf glow = 1, z 3,20..3,42).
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
// konstruktiven Verbindungsflaechen (Sockel/Koerper,
// Dach/Koerper, Rampe/Stufen, Platte/Puffer,
// Leuchte/Torzaun nur als Nachbarschaft).
#ifndef GTA_PS2_GFX_MOLKEREI_P70_H
#define GTA_PS2_GFX_MOLKEREI_P70_H

#include <stddef.h>

#define P70_BOX_COUNT 46
#define P70_HALL_BOXES 10
#define P70_RAMP_BOXES 9
#define P70_TANKER_BOXES 3
#define P70_BOILER_BOXES 3
#define P70_OFFICE_BOXES 5
#define P70_YARD_BOXES 16

// Gruppen der Tabelle (nur Doku, Zaehlung und Vorschau).
#define P70_KIND_HALL 0
#define P70_KIND_RAMP 1
#define P70_KIND_TANKER 2
#define P70_KIND_BOILER 3
#define P70_KIND_OFFICE 4
#define P70_KIND_YARD 5

// Teile je Gruppe (part-Feld der Tabelle).
#define P70_PART_PLINTH 0
#define P70_PART_BODY 1
#define P70_PART_ROOF 2
#define P70_PART_DOCK 3
#define P70_PART_CANOPY 4
#define P70_PART_POST_A 5
#define P70_PART_POST_B 6
#define P70_PART_DOOR 7
#define P70_PART_RAIL 8
#define P70_PART_WINDOW 9
#define P70_PART_STEP_A 0
#define P70_PART_STEP_B 1
#define P70_PART_STEP_C 2
#define P70_PART_CAN_A 3
#define P70_PART_CAN_B 4
#define P70_PART_CAN_C 5
#define P70_PART_CAN_D 6
#define P70_PART_CAN_E 7
#define P70_PART_CAN_F 8
#define P70_PART_SLAB 0
#define P70_PART_TANKPOST_A 1
#define P70_PART_TANKPOST_B 2
#define P70_PART_BOILER_BODY 0
#define P70_PART_CHIMNEY 1
#define P70_PART_CAP 2
#define P70_PART_OFFICE_BODY 0
#define P70_PART_OFFICE_ROOF 1
#define P70_PART_OFFICE_DOOR 2
#define P70_PART_OFFICE_WINDOW 3
#define P70_PART_SIGN 4
#define P70_PART_CR_A_LO 0
#define P70_PART_CR_A_HI 1
#define P70_PART_CR_B_LO 2
#define P70_PART_CR_B_HI 3
#define P70_PART_CR_C_LO 4
#define P70_PART_CR_C_HI 5
#define P70_PART_FENCE_N 6
#define P70_PART_FENCE_S_W 7
#define P70_PART_FENCE_S_E 8
#define P70_PART_FENCE_E 9
#define P70_PART_FENCE_W 10
#define P70_PART_GATE 11
#define P70_PART_LAMP_A_POST 12
#define P70_PART_LAMP_A_HEAD 13
#define P70_PART_LAMP_B_POST 14
#define P70_PART_LAMP_B_HEAD 15

// Texturen wie TEX_* in main_ps2.cpp (0 Stein, 3 Holz, 9 Metall).
#define P70_TEX_STONE 0
#define P70_TEX_WOOD 3
#define P70_TEX_METAL 9
#define P70_TEX_FLAT (-1)

struct P70Def {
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

// Die 46 Molkerei-Boxen in Baufolge (Meter, Ursprung
// Hallenmitte). Der _test vergleicht diese Tabelle
// zeilengenau mit dem Kompilat.
static const P70Def kP70Molkerei[P70_BOX_COUNT] = {
    {P70_KIND_HALL, P70_PART_PLINTH, -308.000f, 206.000f, 0.150f, 7.300f, 5.300f, 0.150f, 168, 166, 158, P70_TEX_STONE, 0},
    {P70_KIND_HALL, P70_PART_BODY, -308.000f, 206.000f, 2.400f, 7.000f, 5.000f, 2.100f, 238, 236, 228, P70_TEX_STONE, 0},
    {P70_KIND_HALL, P70_PART_ROOF, -308.000f, 206.000f, 4.650f, 7.400f, 5.400f, 0.150f, 96, 104, 116, P70_TEX_METAL, 0},
    {P70_KIND_HALL, P70_PART_DOCK, -308.000f, 199.850f, 0.500f, 5.000f, 0.850f, 0.500f, 196, 198, 192, P70_TEX_STONE, 0},
    {P70_KIND_HALL, P70_PART_CANOPY, -308.000f, 199.600f, 3.125f, 5.400f, 1.400f, 0.075f, 150, 168, 150, P70_TEX_METAL, 0},
    {P70_KIND_HALL, P70_PART_POST_A, -312.600f, 199.400f, 2.025f, 0.090f, 0.090f, 1.025f, 90, 96, 102, P70_TEX_METAL, 0},
    {P70_KIND_HALL, P70_PART_POST_B, -303.400f, 199.400f, 2.025f, 0.090f, 0.090f, 1.025f, 90, 96, 102, P70_TEX_METAL, 0},
    {P70_KIND_HALL, P70_PART_DOOR, -308.000f, 200.920f, 1.750f, 2.200f, 0.080f, 0.750f, 70, 96, 120, P70_TEX_METAL, 0},
    {P70_KIND_HALL, P70_PART_RAIL, -308.000f, 200.900f, 2.575f, 2.600f, 0.060f, 0.075f, 60, 64, 70, P70_TEX_METAL, 0},
    {P70_KIND_HALL, P70_PART_WINDOW, -302.500f, 200.920f, 2.100f, 1.000f, 0.080f, 0.500f, 180, 220, 230, P70_TEX_FLAT, 0},
    {P70_KIND_RAMP, P70_PART_STEP_A, -308.000f, 198.500f, 0.375f, 3.000f, 0.500f, 0.375f, 188, 190, 184, P70_TEX_STONE, 0},
    {P70_KIND_RAMP, P70_PART_STEP_B, -308.000f, 197.500f, 0.250f, 3.000f, 0.500f, 0.250f, 196, 198, 192, P70_TEX_STONE, 0},
    {P70_KIND_RAMP, P70_PART_STEP_C, -308.000f, 196.500f, 0.125f, 3.000f, 0.500f, 0.125f, 204, 206, 200, P70_TEX_STONE, 0},
    {P70_KIND_RAMP, P70_PART_CAN_A, -310.000f, 200.200f, 1.425f, 0.260f, 0.260f, 0.425f, 190, 195, 200, P70_TEX_METAL, 0},
    {P70_KIND_RAMP, P70_PART_CAN_B, -306.000f, 200.200f, 1.425f, 0.260f, 0.260f, 0.425f, 205, 210, 215, P70_TEX_METAL, 0},
    {P70_KIND_RAMP, P70_PART_CAN_C, -309.500f, 198.500f, 1.175f, 0.260f, 0.260f, 0.425f, 190, 195, 200, P70_TEX_METAL, 0},
    {P70_KIND_RAMP, P70_PART_CAN_D, -306.500f, 198.500f, 1.175f, 0.260f, 0.260f, 0.425f, 205, 210, 215, P70_TEX_METAL, 0},
    {P70_KIND_RAMP, P70_PART_CAN_E, -308.000f, 197.500f, 0.925f, 0.260f, 0.260f, 0.425f, 190, 195, 200, P70_TEX_METAL, 0},
    {P70_KIND_RAMP, P70_PART_CAN_F, -308.000f, 196.500f, 0.675f, 0.260f, 0.260f, 0.425f, 205, 210, 215, P70_TEX_METAL, 0},
    {P70_KIND_TANKER, P70_PART_SLAB, -288.000f, 191.500f, 0.060f, 6.500f, 4.000f, 0.060f, 196, 198, 192, P70_TEX_STONE, 0},
    {P70_KIND_TANKER, P70_PART_TANKPOST_A, -292.000f, 188.300f, 0.620f, 0.180f, 0.180f, 0.500f, 230, 190, 40, P70_TEX_METAL, 0},
    {P70_KIND_TANKER, P70_PART_TANKPOST_B, -284.000f, 188.300f, 0.620f, 0.180f, 0.180f, 0.500f, 230, 190, 40, P70_TEX_METAL, 0},
    {P70_KIND_BOILER, P70_PART_BOILER_BODY, -297.500f, 208.500f, 1.300f, 2.000f, 1.800f, 1.300f, 150, 110, 90, P70_TEX_METAL, 0},
    {P70_KIND_BOILER, P70_PART_CHIMNEY, -297.500f, 209.500f, 4.400f, 0.450f, 0.450f, 1.800f, 170, 90, 70, P70_TEX_STONE, 0},
    {P70_KIND_BOILER, P70_PART_CAP, -297.500f, 209.500f, 6.350f, 0.600f, 0.600f, 0.150f, 60, 60, 64, P70_TEX_METAL, 0},
    {P70_KIND_OFFICE, P70_PART_OFFICE_BODY, -297.000f, 198.000f, 1.400f, 3.000f, 2.200f, 1.400f, 232, 224, 200, P70_TEX_STONE, 0},
    {P70_KIND_OFFICE, P70_PART_OFFICE_ROOF, -297.000f, 198.000f, 2.900f, 3.200f, 2.400f, 0.100f, 80, 84, 90, P70_TEX_METAL, 0},
    {P70_KIND_OFFICE, P70_PART_OFFICE_DOOR, -295.800f, 195.720f, 1.100f, 0.550f, 0.080f, 0.900f, 120, 84, 50, P70_TEX_WOOD, 0},
    {P70_KIND_OFFICE, P70_PART_OFFICE_WINDOW, -298.600f, 195.720f, 1.900f, 1.100f, 0.080f, 0.500f, 255, 220, 150, P70_TEX_FLAT, 1},
    {P70_KIND_OFFICE, P70_PART_SIGN, -298.600f, 195.720f, 2.600f, 1.400f, 0.080f, 0.150f, 255, 200, 90, P70_TEX_FLAT, 1},
    {P70_KIND_YARD, P70_PART_CR_A_LO, -314.000f, 193.500f, 0.350f, 0.900f, 0.700f, 0.350f, 170, 130, 80, P70_TEX_WOOD, 0},
    {P70_KIND_YARD, P70_PART_CR_A_HI, -314.000f, 193.500f, 1.050f, 0.800f, 0.620f, 0.350f, 184, 144, 94, P70_TEX_WOOD, 0},
    {P70_KIND_YARD, P70_PART_CR_B_LO, -290.000f, 192.500f, 0.470f, 0.900f, 0.700f, 0.350f, 170, 130, 80, P70_TEX_WOOD, 0},
    {P70_KIND_YARD, P70_PART_CR_B_HI, -290.000f, 192.500f, 1.170f, 0.800f, 0.620f, 0.350f, 184, 144, 94, P70_TEX_WOOD, 0},
    {P70_KIND_YARD, P70_PART_CR_C_LO, -317.000f, 202.000f, 0.350f, 0.900f, 0.700f, 0.350f, 170, 130, 80, P70_TEX_WOOD, 0},
    {P70_KIND_YARD, P70_PART_CR_C_HI, -317.000f, 202.000f, 1.050f, 0.800f, 0.620f, 0.350f, 184, 144, 94, P70_TEX_WOOD, 0},
    {P70_KIND_YARD, P70_PART_FENCE_N, -300.000f, 214.000f, 0.850f, 19.000f, 0.040f, 0.850f, 96, 110, 104, P70_TEX_METAL, 0},
    {P70_KIND_YARD, P70_PART_FENCE_S_W, -310.500f, 186.000f, 0.850f, 8.500f, 0.040f, 0.850f, 96, 110, 104, P70_TEX_METAL, 0},
    {P70_KIND_YARD, P70_PART_FENCE_S_E, -289.500f, 186.000f, 0.850f, 8.500f, 0.040f, 0.850f, 96, 110, 104, P70_TEX_METAL, 0},
    {P70_KIND_YARD, P70_PART_FENCE_E, -281.000f, 200.000f, 0.850f, 0.040f, 13.960f, 0.850f, 96, 110, 104, P70_TEX_METAL, 0},
    {P70_KIND_YARD, P70_PART_FENCE_W, -319.000f, 200.000f, 0.850f, 0.040f, 13.960f, 0.850f, 96, 110, 104, P70_TEX_METAL, 0},
    {P70_KIND_YARD, P70_PART_GATE, -300.000f, 186.000f, 0.850f, 2.000f, 0.040f, 0.850f, 52, 96, 150, P70_TEX_METAL, 0},
    {P70_KIND_YARD, P70_PART_LAMP_A_POST, -302.500f, 187.500f, 1.600f, 0.070f, 0.070f, 1.600f, 70, 74, 80, P70_TEX_METAL, 0},
    {P70_KIND_YARD, P70_PART_LAMP_A_HEAD, -302.500f, 187.500f, 3.310f, 0.220f, 0.220f, 0.110f, 255, 238, 200, P70_TEX_FLAT, 1},
    {P70_KIND_YARD, P70_PART_LAMP_B_POST, -297.500f, 187.500f, 1.600f, 0.070f, 0.070f, 1.600f, 70, 74, 80, P70_TEX_METAL, 0},
    {P70_KIND_YARD, P70_PART_LAMP_B_HEAD, -297.500f, 187.500f, 3.310f, 0.220f, 0.220f, 0.110f, 255, 238, 200, P70_TEX_FLAT, 1},
};

// Host-Rueckruf (siehe Kopf). ctx wird unveraendert durchgereicht.
typedef int (*P70AddBoxFn)(void *ctx, float cx, float cy, float cz,
                           float hx, float hy, float hz,
                           int texId, int r, int g, int b, int glow);

struct P70Host {
    P70AddBoxFn addBox;
    void *ctx;
};

// Laufzustand: gebaute Box-Indizes je Tabelleneintrag (-1 =
// keine Box abgelehnt) plus ehrliche Zaehler fuer Test und
// Diagnose.
struct P70State {
    int built;
    int boxIdx[P70_BOX_COUNT];
    int builtBoxes;
};

static inline int p70BoxCount(void) {
    return P70_BOX_COUNT;
}

// Standort und Masse einer Tabellenbox lesen (1 = ok, 0 = falsch).
static inline int p70BoxDef(int idx, const P70Def **out) {
    if (idx < 0 || idx >= P70_BOX_COUNT) return 0;
    if (out == NULL) return 0;
    *out = &kP70Molkerei[idx];
    return 1;
}

// Zustand nullen (Box-Indizes zuruecksetzen).
static inline void p70Reset(P70State *st) {
    int i;
    if (st == NULL) return;
    st->built = 0;
    for (i = 0; i < P70_BOX_COUNT; i++) st->boxIdx[i] = -1;
    st->builtBoxes = 0;
}

// Alle 46 Molkerei-Boxen einmalig an den Host melden: genau
// ein addBox je Tabelleneintrag, keine Wandkollisionen,
// kein Tick. Rueckgabe ist die Zahl erfolgreich gebuchter
// Boxen (0 ohne Zustand oder Host). Der Host muss VOR dem
// Spieler-Block aufgerufen werden, damit die Boxen
// statisch im Grid landen.
static inline int p70Build(P70State *st, P70Host *host) {
    int i;
    int built = 0;
    if (st == NULL) return 0;
    p70Reset(st);
    if (host == NULL || host->addBox == NULL) return 0;
    for (i = 0; i < P70_BOX_COUNT; i++) {
        const P70Def *d = &kP70Molkerei[i];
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

#endif // GTA_PS2_GFX_MOLKEREI_P70_H
