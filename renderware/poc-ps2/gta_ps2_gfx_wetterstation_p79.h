// Wetterstation: schlanker Messmast (Stufen bis 9,55 m)
// mit 2 Querauslegern und roter Signalleuchte,
// Windmesser-Drehkopf mit Windarm, 2 Schalen,
// Windfahne und Sensorbox, Regenmesser mit
// Sammelgefaess und Trichter (bis 1,32 m), weisse
// Messhuette auf Beinen mit Lamellenkoerper und
// 2-stufigem Dach (bis 2,52 m), Solarfeld mit
// 2 Modulen auf Pfosten, Wechselrichter und
// Batteriespeicher, Technikschrank mit
// Kontrollleuchte, Zaun mit Tor und 2 Hofleuchten
// (PS2-Grafik).
// Ursprung (0,0) = Hofmitte, x Ost, y Nord. Alle
// Masse in Metern im echten 1:1-Massstab (Spieler 1,75 m).
// Reines C++98 (ee-g++ 3.2.3), kein Heap, kein STL, keine
// Laufzeit-Trig: nur eine const-Tabelle und Host-Rueckrufe.
//
// Budget (statisch, 0 Laufzeit-Kosten): genau 44 Boxen
// (P79_BOX_COUNT = 44), 0 neue Wandkollisionen, 0 neue
// Texturen. Der Boot-Hook laeuft im Weltaufbau VOR dem
// Spieler-Block, also landen alle Boxen im statischen
// Bereich (< playerCpuStart) im gta_far_render-Grid:
// kein Tick, keine Updates, keine neuen Texturen im VRAM.
// Nur emissives Licht (4 glow-Flaechen), keine PointLights.
//
// Lage (gegen hesepe_real_data.h, village_data.h mit
// kOsmRoadSegs und kVillageBuildings sowie allen
// Bestands-Headern geprueft): Die Anlage steht
// suedwestlich der Halle auf freier Flaeche mit Mitte
// (-350,-90), Fussabdruck x [-368,-332], y [-104,-76]:
// Messmast mit Windmesser im Nordwesten, Regenmesser
// im Norden, weisse Messhuette mit Technikschrank im
// Osten, Solarfeld im Suedwesten, Zaun auf der Sued-
// und Ostgrenze mit Tor im Suedzaun und 2 Leuchten in
// den Hofecken. Der Fussabdruck bleibt ueber 30 m von
// beiden Achsen fern (Ost-Kante 332 m ab y-Achse,
// Nord-Kante 76 m ab x-Achse) und ausserhalb der
// Hallen-Ausschlusszone x [-45,45], y [-45,45].
// Kleinster Abstand jeder Box-Kante zu allen Strassen-
// achsen aus beiden Datensaetzen: ueber 80 m (Real)
// und ueber 70 m (OSM), gefordert >= 4,5 m; zur
// Gleisachse (Typ 5) ueber 1000 m fern (gefordert
// >= 5,5 m). Zu allen Gebaeuden beider Tabellen bleiben
// ueber 25 m Abstand (gefordert >= 3 m, 3D-disjunkt).
// Zu allen Bestands-Boxen bleiben ueber 100 m Abstand,
// zu den Mittelpunkten aller Bestands-Pfeiler ueber
// 100 m (Kante), und es gibt keine 3D-Ueberlappung.
//
// Abgrenzung zu Bestandsmotiven (kein Doppel): Der
// Messmast ist ein schlanker Einzelmast mit Stufen
// bis 9,55 m, 2 seitlichen Querauslegern und kleinen
// Sensorboxen, nicht der 14,50 m hohe Gitter-Funkmast
// mit Richtfunk-Trommeln, Antennenbuehnen und
// Technik-Container des Pfeilers 45; die Messhuette
// ist der weisse Lamellen-Stand auf Beinen fuer
// Thermometer und Hygrometer, keine Werk- oder
// Buerohuette der Nachbar-Pfeiler; das Solarfeld mit
// Wechselrichter und Speicher ist eigene Technik
// (kein P45-Solar-Wegpoller, keine P66-Hallenanlage).
//
// Bestandteile (44 Boxen):
//   Gruppe A Messmast (8): Plinthe (z 0,00..0,30),
//     3 Maststufen (bis 9,40 m), Spitze (bis 9,55 m),
//     Querausleger unten (z 2,93..3,07) und oben
//     (z 8,54..8,66) seitlich am Mast, rote
//     Signalleuchte an der Suedseite (glow = 1).
//   Gruppe B Windmesser (7): Drehkopf auf der Spitze
//     (z 9,55..9,80), Windarm mit 2 Schalen Ost und
//     West (z 9,80..9,92), Fahnenbalken nach Nord
//     mit Fahnenblatt (z 8,73..9,37) und Sensorbox
//     auf dem oberen Querausleger (z 8,66..9,04).
//   Gruppe C Regenmesser (4): Sockel (z 0,00..0,20),
//     Sammelgefaess (z 0,20..0,90), Trichter
//     (z 0,90..1,20) und Trichterrand (z 1,20..1,32).
//   Gruppe D Messhuette (8): 2 Beine (z 0,00..0,90),
//     Bodenplatte (z 0,90..1,02), Lamellenkoerper in
//     2 Stufen (bis 2,22 m), Dach in 2 Stufen
//     (bis 2,52 m) und Ost-Lamellenblende.
//   Gruppe E Solarfeld (6): 2 Gestellpfosten
//     (z 0,00..0,90), 2 dunkelblaue Module
//     (z 0,90..1,04), Wechselrichter und
//     Batteriespeicher daneben am Boden.
//   Gruppe F Technikschrank (3): Koerper
//     (z 0,00..1,70), Dachplatte (z 1,70..1,82) und
//     warm leuchtende Kontrollleuchte an der
//     Suedwand (glow = 1).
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
// texTop/texSide/glow setzen. Alle 44 Boxen sind
// achsparallele Literale (0 Laufzeit-Trig). Innerhalb
// der Tabelle beruehren sich die Boxen nur an den
// konstruktiven Verbindungsflaechen (Stufen,
// Mast/Querausleger, Kopf/Windarm, Pfosten/Modul).
#ifndef GTA_PS2_GFX_WETTERSTATION_P79_H
#define GTA_PS2_GFX_WETTERSTATION_P79_H

#include <stddef.h>

#define P79_BOX_COUNT 44
#define P79_MAST_BOXES 8
#define P79_WIND_BOXES 7
#define P79_RAIN_BOXES 4
#define P79_SCREEN_BOXES 8
#define P79_SOLAR_BOXES 6
#define P79_TECH_BOXES 3
#define P79_FENCE_BOXES 4
#define P79_LAMP_BOXES 4

#define P79_KIND_MAST 0
#define P79_KIND_WIND 1
#define P79_KIND_RAIN 2
#define P79_KIND_SCREEN 3
#define P79_KIND_SOLAR 4
#define P79_KIND_TECH 5
#define P79_KIND_FENCE 6
#define P79_KIND_LAMP 7

#define P79_PART_MAST_PLINTH 0
#define P79_PART_MAST_MAST_LOW 1
#define P79_PART_MAST_MAST_MID 2
#define P79_PART_MAST_MAST_TOP 3
#define P79_PART_MAST_TIP 4
#define P79_PART_MAST_ARM_LOW 5
#define P79_PART_MAST_ARM_HIGH 6
#define P79_PART_MAST_BEACON 7
#define P79_PART_WIND_HUB 0
#define P79_PART_WIND_ROTOR_ARM 1
#define P79_PART_WIND_CUP_EAST 2
#define P79_PART_WIND_CUP_WEST 3
#define P79_PART_WIND_VANE_BOOM 4
#define P79_PART_WIND_VANE_BLADE 5
#define P79_PART_WIND_SENSOR_BOX 6
#define P79_PART_RAIN_BASE 0
#define P79_PART_RAIN_COLLECTOR 1
#define P79_PART_RAIN_FUNNEL 2
#define P79_PART_RAIN_RIM 3
#define P79_PART_SCREEN_LEG_WEST 0
#define P79_PART_SCREEN_LEG_EAST 1
#define P79_PART_SCREEN_FLOOR 2
#define P79_PART_SCREEN_BODY_LOW 3
#define P79_PART_SCREEN_BODY_TOP 4
#define P79_PART_SCREEN_ROOF_LOW 5
#define P79_PART_SCREEN_ROOF_TOP 6
#define P79_PART_SCREEN_EAST_LOUVRE 7
#define P79_PART_SOLAR_POST_WEST 0
#define P79_PART_SOLAR_POST_EAST 1
#define P79_PART_SOLAR_PANEL_WEST 2
#define P79_PART_SOLAR_PANEL_EAST 3
#define P79_PART_SOLAR_INVERTER 4
#define P79_PART_SOLAR_BATTERY 5
#define P79_PART_TECH_CABINET 0
#define P79_PART_TECH_CABINET_ROOF 1
#define P79_PART_TECH_PILOT_LIGHT 2
#define P79_PART_FENCE_SOUTH_WEST 0
#define P79_PART_FENCE_GATE 1
#define P79_PART_FENCE_SOUTH_EAST 2
#define P79_PART_FENCE_EAST 3
#define P79_PART_LAMP_POST 0
#define P79_PART_LAMP_HEAD 1

// Texturen wie TEX_* in main_ps2.cpp (0 Stein, 3 Holz, 9 Metall).
#define P79_TEX_STONE 0
#define P79_TEX_WOOD 3
#define P79_TEX_METAL 9
#define P79_TEX_FLAT (-1)

struct P79Def {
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

// Die 44 Wetterstations-Boxen in Baufolge (Meter, Ursprung
// Anlagenmitte). Der _test vergleicht diese Tabelle
// zeilengenau mit dem Kompilat.
static const P79Def kP79Wetterstation[P79_BOX_COUNT] = {
    {P79_KIND_MAST, P79_PART_MAST_PLINTH, -362.0f, -83.0f, 0.15f, 1.7f, 1.7f, 0.15f, 150, 146, 138, P79_TEX_STONE, 0},
    {P79_KIND_MAST, P79_PART_MAST_MAST_LOW, -362.0f, -83.0f, 1.9f, 0.28f, 0.28f, 1.6f, 104, 108, 114, P79_TEX_METAL, 0},
    {P79_KIND_MAST, P79_PART_MAST_MAST_MID, -362.0f, -83.0f, 5.0f, 0.22f, 0.22f, 1.5f, 112, 116, 122, P79_TEX_METAL, 0},
    {P79_KIND_MAST, P79_PART_MAST_MAST_TOP, -362.0f, -83.0f, 7.95f, 0.17f, 0.17f, 1.45f, 120, 124, 130, P79_TEX_METAL, 0},
    {P79_KIND_MAST, P79_PART_MAST_TIP, -362.0f, -83.0f, 9.475f, 0.09f, 0.09f, 0.075f, 140, 144, 150, P79_TEX_METAL, 0},
    {P79_KIND_MAST, P79_PART_MAST_ARM_LOW, -362.0f, -82.65f, 3.0f, 1.4f, 0.07f, 0.07f, 88, 92, 98, P79_TEX_METAL, 0},
    {P79_KIND_MAST, P79_PART_MAST_ARM_HIGH, -362.0f, -82.77f, 8.6f, 1.1f, 0.06f, 0.06f, 88, 92, 98, P79_TEX_METAL, 0},
    {P79_KIND_MAST, P79_PART_MAST_BEACON, -362.0f, -83.23f, 7.5f, 0.12f, 0.06f, 0.12f, 230, 40, 40, P79_TEX_FLAT, 1},
    {P79_KIND_WIND, P79_PART_WIND_HUB, -362.0f, -83.0f, 9.675f, 0.16f, 0.16f, 0.125f, 150, 154, 160, P79_TEX_METAL, 0},
    {P79_KIND_WIND, P79_PART_WIND_ROTOR_ARM, -362.0f, -83.0f, 9.86f, 0.86f, 0.05f, 0.06f, 96, 100, 106, P79_TEX_METAL, 0},
    {P79_KIND_WIND, P79_PART_WIND_CUP_EAST, -361.0f, -83.0f, 9.86f, 0.14f, 0.14f, 0.06f, 196, 84, 40, P79_TEX_METAL, 0},
    {P79_KIND_WIND, P79_PART_WIND_CUP_WEST, -363.0f, -83.0f, 9.86f, 0.14f, 0.14f, 0.06f, 196, 84, 40, P79_TEX_METAL, 0},
    {P79_KIND_WIND, P79_PART_WIND_VANE_BOOM, -362.0f, -81.98f, 9.05f, 0.06f, 0.85f, 0.06f, 140, 144, 150, P79_TEX_METAL, 0},
    {P79_KIND_WIND, P79_PART_WIND_VANE_BLADE, -362.0f, -81.09f, 9.05f, 0.38f, 0.04f, 0.32f, 214, 96, 36, P79_TEX_METAL, 0},
    {P79_KIND_WIND, P79_PART_WIND_SENSOR_BOX, -361.2f, -82.77f, 8.85f, 0.18f, 0.12f, 0.19f, 232, 228, 218, P79_TEX_METAL, 0},
    {P79_KIND_RAIN, P79_PART_RAIN_BASE, -338.0f, -83.0f, 0.1f, 0.65f, 0.65f, 0.1f, 150, 146, 138, P79_TEX_STONE, 0},
    {P79_KIND_RAIN, P79_PART_RAIN_COLLECTOR, -338.0f, -83.0f, 0.55f, 0.32f, 0.32f, 0.35f, 226, 224, 216, P79_TEX_METAL, 0},
    {P79_KIND_RAIN, P79_PART_RAIN_FUNNEL, -338.0f, -83.0f, 1.05f, 0.48f, 0.48f, 0.15f, 190, 194, 198, P79_TEX_METAL, 0},
    {P79_KIND_RAIN, P79_PART_RAIN_RIM, -338.0f, -83.0f, 1.26f, 0.55f, 0.55f, 0.06f, 70, 74, 80, P79_TEX_METAL, 0},
    {P79_KIND_SCREEN, P79_PART_SCREEN_LEG_WEST, -341.9f, -93.0f, 0.45f, 0.07f, 0.5f, 0.45f, 120, 124, 128, P79_TEX_METAL, 0},
    {P79_KIND_SCREEN, P79_PART_SCREEN_LEG_EAST, -340.1f, -93.0f, 0.45f, 0.07f, 0.5f, 0.45f, 120, 124, 128, P79_TEX_METAL, 0},
    {P79_KIND_SCREEN, P79_PART_SCREEN_FLOOR, -341.0f, -93.0f, 0.96f, 1.15f, 0.65f, 0.06f, 214, 214, 208, P79_TEX_METAL, 0},
    {P79_KIND_SCREEN, P79_PART_SCREEN_BODY_LOW, -341.0f, -93.0f, 1.47f, 1.05f, 0.6f, 0.45f, 240, 240, 236, P79_TEX_WOOD, 0},
    {P79_KIND_SCREEN, P79_PART_SCREEN_BODY_TOP, -341.0f, -93.0f, 2.07f, 0.95f, 0.55f, 0.15f, 228, 228, 222, P79_TEX_WOOD, 0},
    {P79_KIND_SCREEN, P79_PART_SCREEN_ROOF_LOW, -341.0f, -93.0f, 2.33f, 1.25f, 0.75f, 0.11f, 210, 212, 208, P79_TEX_METAL, 0},
    {P79_KIND_SCREEN, P79_PART_SCREEN_ROOF_TOP, -341.0f, -93.0f, 2.48f, 1.0f, 0.62f, 0.04f, 196, 198, 194, P79_TEX_METAL, 0},
    {P79_KIND_SCREEN, P79_PART_SCREEN_EAST_LOUVRE, -339.89f, -93.0f, 1.47f, 0.06f, 0.5f, 0.32f, 224, 224, 218, P79_TEX_WOOD, 0},
    {P79_KIND_SOLAR, P79_PART_SOLAR_POST_WEST, -363.5f, -98.0f, 0.45f, 0.07f, 0.07f, 0.45f, 88, 92, 98, P79_TEX_METAL, 0},
    {P79_KIND_SOLAR, P79_PART_SOLAR_POST_EAST, -358.5f, -98.0f, 0.45f, 0.07f, 0.07f, 0.45f, 88, 92, 98, P79_TEX_METAL, 0},
    {P79_KIND_SOLAR, P79_PART_SOLAR_PANEL_WEST, -362.8f, -98.0f, 0.97f, 1.75f, 1.1f, 0.07f, 28, 52, 96, P79_TEX_METAL, 0},
    {P79_KIND_SOLAR, P79_PART_SOLAR_PANEL_EAST, -359.2f, -98.0f, 0.97f, 1.75f, 1.1f, 0.07f, 28, 52, 96, P79_TEX_METAL, 0},
    {P79_KIND_SOLAR, P79_PART_SOLAR_INVERTER, -356.8f, -98.0f, 0.5f, 0.5f, 0.35f, 0.5f, 168, 170, 166, P79_TEX_METAL, 0},
    {P79_KIND_SOLAR, P79_PART_SOLAR_BATTERY, -356.8f, -99.8f, 0.35f, 0.55f, 0.4f, 0.35f, 60, 64, 70, P79_TEX_METAL, 0},
    {P79_KIND_TECH, P79_PART_TECH_CABINET, -336.0f, -93.0f, 0.85f, 0.65f, 0.45f, 0.85f, 128, 138, 132, P79_TEX_METAL, 0},
    {P79_KIND_TECH, P79_PART_TECH_CABINET_ROOF, -336.0f, -93.0f, 1.76f, 0.75f, 0.55f, 0.06f, 70, 76, 80, P79_TEX_METAL, 0},
    {P79_KIND_TECH, P79_PART_TECH_PILOT_LIGHT, -336.0f, -93.51f, 1.45f, 0.3f, 0.06f, 0.12f, 255, 238, 200, P79_TEX_FLAT, 1},
    {P79_KIND_FENCE, P79_PART_FENCE_SOUTH_WEST, -359.5f, -103.95f, 0.8f, 8.5f, 0.05f, 0.8f, 96, 104, 110, P79_TEX_METAL, 0},
    {P79_KIND_FENCE, P79_PART_FENCE_GATE, -349.0f, -103.95f, 0.8f, 2.0f, 0.05f, 0.8f, 52, 96, 150, P79_TEX_METAL, 0},
    {P79_KIND_FENCE, P79_PART_FENCE_SOUTH_EAST, -339.5f, -103.95f, 0.8f, 7.5f, 0.05f, 0.8f, 96, 104, 110, P79_TEX_METAL, 0},
    {P79_KIND_FENCE, P79_PART_FENCE_EAST, -332.05f, -89.95f, 0.8f, 0.05f, 13.95f, 0.8f, 96, 104, 110, P79_TEX_METAL, 0},
    {P79_KIND_LAMP, P79_PART_LAMP_POST, -367.0f, -102.0f, 1.6f, 0.07f, 0.07f, 1.6f, 96, 100, 106, P79_TEX_METAL, 0},
    {P79_KIND_LAMP, P79_PART_LAMP_HEAD, -367.0f, -102.0f, 3.31f, 0.22f, 0.22f, 0.11f, 255, 238, 200, P79_TEX_FLAT, 1},
    {P79_KIND_LAMP, P79_PART_LAMP_POST, -333.0f, -79.0f, 1.6f, 0.07f, 0.07f, 1.6f, 96, 100, 106, P79_TEX_METAL, 0},
    {P79_KIND_LAMP, P79_PART_LAMP_HEAD, -333.0f, -79.0f, 3.31f, 0.22f, 0.22f, 0.11f, 255, 238, 200, P79_TEX_FLAT, 1},
};

// Host-Rueckruf (siehe Kopf). ctx wird unveraendert durchgereicht.
typedef int (*P79AddBoxFn)(void *ctx, float cx, float cy, float cz,
                           float hx, float hy, float hz,
                           int texId, int r, int g, int b, int glow);

struct P79Host {
    P79AddBoxFn addBox;
    void *ctx;
};

// Laufzustand: gebaute Box-Indizes je Tabelleneintrag (-1 =
// keine Box abgelehnt) plus ehrliche Zaehler fuer Test und
// Diagnose.
struct P79State {
    int built;
    int boxIdx[P79_BOX_COUNT];
    int builtBoxes;
};

static inline int p79BoxCount(void) {
    return P79_BOX_COUNT;
}

// Standort und Masse einer Tabellenbox lesen (1 = ok, 0 = falsch).
static inline int p79BoxDef(int idx, const P79Def **out) {
    if (idx < 0 || idx >= P79_BOX_COUNT) return 0;
    if (out == NULL) return 0;
    *out = &kP79Wetterstation[idx];
    return 1;
}

// Zustand nullen (Box-Indizes zuruecksetzen).
static inline void p79Reset(P79State *st) {
    int i;
    if (st == NULL) return;
    st->built = 0;
    for (i = 0; i < P79_BOX_COUNT; i++) st->boxIdx[i] = -1;
    st->builtBoxes = 0;
}

// Alle 44 Wetterstations-Boxen einmalig an den Host melden:
// genau ein addBox je Tabelleneintrag, keine
// Wandkollisionen, kein Tick. Rueckgabe ist die Zahl
// erfolgreich gebuchter Boxen (0 ohne Zustand oder Host).
// Der Host muss VOR dem Spieler-Block aufgerufen werden,
// damit die Boxen statisch im Grid landen.
static inline int p79Build(P79State *st, P79Host *host) {
    int i;
    int built = 0;
    if (st == NULL) return 0;
    p79Reset(st);
    if (host == NULL || host->addBox == NULL) return 0;
    for (i = 0; i < P79_BOX_COUNT; i++) {
        const P79Def *d = &kP79Wetterstation[i];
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

#endif // GTA_PS2_GFX_WETTERSTATION_P79_H
