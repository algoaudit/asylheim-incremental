// Freilichtbuehne: kleine offene Buehne mit Podest,
// Vortritt, Portalpfosten und Oberbalken, rotem
// Vorhang (2 Bahnen plus oberer Behang) vor bemalter
// Kulisse (Himmel, Huegelband, 2 Seitenkulissen),
// 4 offenen Sitzreihen mit Bankbrettern, 2
// Scheinwerfermasten vor der Buehne plus 2
// Portal-Scheinwerfern am Balken, Kassenhaeuschen
// mit Leuchtfenster und -schild am Eingangstor,
// Zaun mit offenem Tor und 2 Hofleuchten
// (PS2-Grafik).
// Ursprung (0,0) = Hallenmitte, x Ost, y Nord. Alle
// Masse in Metern im echten 1:1-Massstab (Spieler
// 1,75 m). Reines C++98 (ee-g++ 3.2.3), kein Heap,
// kein STL, keine Laufzeit-Trig: nur eine
// const-Tabelle und Host-Rueckrufe.
//
// Budget (statisch, 0 Laufzeit-Kosten): genau 42
// Boxen (P80_BOX_COUNT = 42), 0 neue Wandkollisionen,
// 0 neue Texturen. Der Boot-Hook laeuft im Weltbau
// VOR dem Spieler-Block, also landen alle Boxen im
// statischen Bereich (< playerCpuStart) im
// gta_far_render-Grid: kein Tick, keine Updates,
// keine neuen Texturen im VRAM. Nur emissives Licht
// (8 glow-Flaechen: 2 Mastkoepfe, 2 Portal-Spots,
// Kassenfenster, Kassenschild, 2 Hofleuchtenkoepfe),
// keine PointLights.
//
// Lage (gegen hesepe_real_data.h, village_data.h mit
// kOsmRoadSegs und kVillageBuildings sowie allen
// Bestands-Headern geprueft): Die Anlage steht
// suedostlich der Halle auf freier Flaeche mit Mitte
// (70,-148), Fussabdruck x [54,95, 85,05], y
// [-159,05, -137,05]: Buehne mit Kulisse im Norden,
// Vorhang an der Buehnenfront, 4 Sitzreihen davor
// nach Sueden gestaffelt, Scheinwerfermasten beidseits
// der Buehne, Kassenhaeuschen am Suedost-Tor, Zaun
// an der Sued-, West- und Ostgrenze (Nordseite zur
// Hinterbuehne offen) und 2 Leuchten an der
// Westgrenze. Abstand der Fussabdruck-Kante zu
// beiden Koordinatenachsen: zur y-Achse (x = 0)
// 54,95 m und zur x-Achse (y = 0) 137,05 m, gefordert
// jeweils ueber 30 m. Kleinster Abstand jeder
// Box-Kante zu allen Strassenachsen aus beiden
// Datensaetzen: ueber 14 m (Real) und ueber 40 m
// (OSM), gefordert >= 4,5 m; zur Gleisachse (Typ 5)
// ueber 1000 m fern (gefordert >= 5,5 m). Zu allen
// Gebaeuden beider Tabellen bleiben ueber 40 m
// Abstand (gefordert >= 3 m, 3D-disjunkt). Der
// Fussabdruck liegt ausserhalb der Hallen-
// Ausschlusszone x [-45,45], y [-45,45]. Zu allen
// Bestands-Boxen bleiben ueber 11 m Abstand, zu den
// Mittelpunkten aller Bestands-Pfeiler ueber 33 m
// (Kante), und es gibt keine 3D-Ueberlappung.
//
// Abgrenzung zu Bestandsmotiven (kein Doppel): Die
// Sitzreihen sind offene, ueberdachte Tribuehne
// (P38: 3 Reihen unter Dach mit Stuetzen, Rueckwand
// und Windschutz am Schulhof; P55/P50 nur als
// Nachbar-Bezug) - hier 4 massive Reihen am Boden
// ohne Dach, ohne Stuetzen, mit Bankbrettern, der
// Buehne gegenueber. Die Buehne ist eine
// Spielbuehne mit Vorhang und Kulisse (1,10 m
// Podest, Portalbalken 4,95 m), nicht die flache
// Annahmebuehne der Mosterei P75 (0,35 m) und nicht
// der Buehnenring der Windmuehle P67. Die
// Scheinwerfer sind Buehnenscheinwerfer an Masten
// und Portalbalken (nur emissive Koepfe), nicht die
// Bulli-/Flutlicht-Scheinwerfer der Nachbar-Pfeiler.
// Das Kassenhaeuschen ist das kleine Haeuschen am
// eigenen Eingangstor (Fenster/Theke und Schild),
// kein Marktstand (P53/P76) und keine Bude der
// Nachbar-Pfeiler.
//
// Bestandteile (42 Boxen):
//   Gruppe A Buehne (8): Plinthe (z 0,00..0,25),
//     Koerper (z 0,25..1,10), Vortritt suedlich
//     (z 0,00..0,70), 2 Zugangsstufen Ost/West,
//     2 Portalpfosten auf der Plinthe
//     (z 0,25..4,50) und Oberbalken (z 4,50..4,95).
//   Gruppe B Vorhang (3): 2 rote Bahnen
//     (z 1,10..4,50, Buehnenboden bis Balken) und
//     Behang oben davor (z 3,90..4,50).
//   Gruppe C Kulisse (4): Rueckkulisse Himmel
//     (z 1,10..4,90), Huegelband davor
//     (z 1,10..2,00) und 2 Seitenkulissen
//     (z 1,10..3,60).
//   Gruppe D Sitzreihen (8): 4 Reihen mit je
//     Unterbau am Boden und Bankbrett oben,
//     Oberkanten 0,45 / 0,90 / 1,35 / 1,80 m von
//     der Buehne weg gestaffelt.
//   Gruppe E Scheinwerfer (6): 2 Stahlmasten
//     beidseits der Buehne (Schaft z 0,00..4,30)
//     mit Leuchtkopf (glow = 1, z 4,30..4,60) und
//     2 Portal-Scheinwerfer unter dem Behang
//     (glow = 1, z 3,30..3,60).
//   Gruppe F Kassenhaeuschen (5): Koerper
//     (z 0,00..2,60), Dach (z 2,60..2,90),
//     leuchtendes Verkaufsfenster suedlich
//     (glow = 1), leuchtendes Schild darueber
//     (glow = 1) und blaue Tuer an der Ostseite.
//   Gruppe G Zaun und Tor (4): Zaun an der Sued-
//     grenze mit offenem Tor (5,00 m Luecke vor dem
//     Kassenfenster) sowie an West- und Ostgrenze
//     (z 0,00..1,60), Nordseite offen.
//   Gruppe H Leuchten (4): 2 Stahlmasten an der
//     Westgrenze (Schaft z 0,00..3,20) mit
//     warm-weissen Leuchtkopfen (glow = 1,
//     z 3,20..3,42).
//
// Host-Vertrag wie bei gta_ps2_gfx_stellwerk_p64.h:
// addBox meldet eine achsparallele Box (Mitte
// cx,cy,cz, Halbmase hx,hy,hz, Textur texId wie
// TEX_* in main_ps2.cpp, reine Farbe r,g,b, glow 1
// = Leuchtflaeche) und gibt den stabilen Box-Index
// zurueck oder -1. Empfohlener Adapter:
// appendCpuBox plus texTop/texSide/glow setzen.
// Alle 42 Boxen sind achsparallele Literale
// (0 Laufzeit-Trig). Innerhalb der Tabelle beruehren
// sich die Boxen nur an den konstruktiven
// Verbindungsflaechen (Plinthe/Koerper, Pfosten/
// Balken, Vorhang/Behang, Mast/Kopf, Sitzreihen-
// Unterbau/Bankbrett).
#ifndef GTA_PS2_GFX_FREILICHTBUEHNE_P80_H
#define GTA_PS2_GFX_FREILICHTBUEHNE_P80_H

#include <stddef.h>

#define P80_BOX_COUNT 42
#define P80_STAGE_BOXES 8
#define P80_CURTAIN_BOXES 3
#define P80_BACKDROP_BOXES 4
#define P80_SEAT_BOXES 8
#define P80_SPOT_BOXES 6
#define P80_BOOTH_BOXES 5
#define P80_FENCE_BOXES 4
#define P80_LAMP_BOXES 4

#define P80_KIND_STAGE 0
#define P80_KIND_CURTAIN 1
#define P80_KIND_BACKDROP 2
#define P80_KIND_SEATS 3
#define P80_KIND_SPOTS 4
#define P80_KIND_BOOTH 5
#define P80_KIND_FENCE 6
#define P80_KIND_LAMP 7

#define P80_PART_STAGE_PLINTH 0
#define P80_PART_STAGE_BODY 1
#define P80_PART_STAGE_APRON 2
#define P80_PART_STAGE_STEP_W 3
#define P80_PART_STAGE_POST_W 4
#define P80_PART_STAGE_POST_E 5
#define P80_PART_STAGE_BEAM 6
#define P80_PART_STAGE_STEP_E 7
#define P80_PART_CURTAIN_W 0
#define P80_PART_CURTAIN_E 1
#define P80_PART_CURTAIN_VALANCE 2
#define P80_PART_BACKDROP_SKY 0
#define P80_PART_BACKDROP_HILL 1
#define P80_PART_BACKDROP_SIDE_W 2
#define P80_PART_BACKDROP_SIDE_E 3
#define P80_PART_SEAT_BASE 0
#define P80_PART_SEAT_TOP 1
#define P80_PART_SPOT_MAST_W 0
#define P80_PART_SPOT_HEAD_W 1
#define P80_PART_SPOT_MAST_E 2
#define P80_PART_SPOT_HEAD_E 3
#define P80_PART_SPOT_PORTAL_W 4
#define P80_PART_SPOT_PORTAL_E 5
#define P80_PART_BOOTH_BODY 0
#define P80_PART_BOOTH_ROOF 1
#define P80_PART_BOOTH_WINDOW 2
#define P80_PART_BOOTH_SIGN 3
#define P80_PART_BOOTH_DOOR 4
#define P80_PART_FENCE_S_W 0
#define P80_PART_FENCE_S_E 1
#define P80_PART_FENCE_W 2
#define P80_PART_FENCE_E 3
#define P80_PART_LAMP_POST 0
#define P80_PART_LAMP_HEAD 1

// Texturen wie TEX_* in main_ps2.cpp (0 Stein, 3 Holz, 9 Metall).
#define P80_TEX_STONE 0
#define P80_TEX_WOOD 3
#define P80_TEX_METAL 9
#define P80_TEX_FLAT (-1)

struct P80Def {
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

// Die 42 Freilichtbuehne-Boxen in Baufolge (Meter,
// Ursprung Hallenmitte, Anlage Mitte (70,-148)).
// Der _test vergleicht diese Tabelle zeilengenau
// mit dem Kompilat.
static const P80Def kP80Freilichtbuehne[P80_BOX_COUNT] = {
    {P80_KIND_STAGE, P80_PART_STAGE_PLINTH, 70.0f, -141.5f, 0.125f, 8.0f, 3.0f, 0.125f, 150, 146, 138, P80_TEX_STONE, 0},
    {P80_KIND_STAGE, P80_PART_STAGE_BODY, 70.0f, -141.5f, 0.675f, 7.0f, 2.5f, 0.425f, 150, 116, 78, P80_TEX_WOOD, 0},
    {P80_KIND_STAGE, P80_PART_STAGE_APRON, 70.0f, -145.1f, 0.35f, 6.0f, 0.6f, 0.35f, 128, 94, 58, P80_TEX_WOOD, 0},
    {P80_KIND_STAGE, P80_PART_STAGE_STEP_W, 62.2f, -145.3f, 0.175f, 0.8f, 0.55f, 0.175f, 150, 146, 138, P80_TEX_STONE, 0},
    {P80_KIND_STAGE, P80_PART_STAGE_POST_W, 63.0f, -144.3f, 2.375f, 0.25f, 0.25f, 2.125f, 62, 64, 68, P80_TEX_METAL, 0},
    {P80_KIND_STAGE, P80_PART_STAGE_POST_E, 77.0f, -144.3f, 2.375f, 0.25f, 0.25f, 2.125f, 62, 64, 68, P80_TEX_METAL, 0},
    {P80_KIND_STAGE, P80_PART_STAGE_BEAM, 70.0f, -144.3f, 4.725f, 7.5f, 0.3f, 0.225f, 70, 74, 80, P80_TEX_METAL, 0},
    {P80_KIND_STAGE, P80_PART_STAGE_STEP_E, 77.8f, -145.3f, 0.175f, 0.8f, 0.55f, 0.175f, 150, 146, 138, P80_TEX_STONE, 0},
    {P80_KIND_CURTAIN, P80_PART_CURTAIN_W, 65.5f, -144.75f, 2.8f, 2.5f, 0.1f, 1.7f, 138, 32, 42, P80_TEX_FLAT, 0},
    {P80_KIND_CURTAIN, P80_PART_CURTAIN_E, 74.5f, -144.75f, 2.8f, 2.5f, 0.1f, 1.7f, 138, 32, 42, P80_TEX_FLAT, 0},
    {P80_KIND_CURTAIN, P80_PART_CURTAIN_VALANCE, 70.0f, -144.95f, 4.2f, 7.2f, 0.1f, 0.3f, 118, 26, 36, P80_TEX_FLAT, 0},
    {P80_KIND_BACKDROP, P80_PART_BACKDROP_SKY, 70.0f, -138.4f, 3.0f, 6.5f, 0.125f, 1.9f, 168, 196, 224, P80_TEX_FLAT, 0},
    {P80_KIND_BACKDROP, P80_PART_BACKDROP_HILL, 70.0f, -138.65f, 1.55f, 6.0f, 0.075f, 0.45f, 96, 140, 84, P80_TEX_FLAT, 0},
    {P80_KIND_BACKDROP, P80_PART_BACKDROP_SIDE_W, 63.2f, -141.5f, 2.35f, 0.125f, 2.5f, 1.25f, 120, 150, 96, P80_TEX_FLAT, 0},
    {P80_KIND_BACKDROP, P80_PART_BACKDROP_SIDE_E, 76.8f, -141.5f, 2.35f, 0.125f, 2.5f, 1.25f, 120, 150, 96, P80_TEX_FLAT, 0},
    {P80_KIND_SEATS, P80_PART_SEAT_BASE, 70.0f, -148.5f, 0.15f, 6.0f, 0.5f, 0.15f, 168, 164, 156, P80_TEX_STONE, 0},
    {P80_KIND_SEATS, P80_PART_SEAT_TOP, 70.0f, -148.5f, 0.375f, 6.2f, 0.55f, 0.075f, 150, 116, 78, P80_TEX_WOOD, 0},
    {P80_KIND_SEATS, P80_PART_SEAT_BASE, 70.0f, -150.2f, 0.375f, 6.0f, 0.5f, 0.375f, 168, 164, 156, P80_TEX_STONE, 0},
    {P80_KIND_SEATS, P80_PART_SEAT_TOP, 70.0f, -150.2f, 0.825f, 6.2f, 0.55f, 0.075f, 150, 116, 78, P80_TEX_WOOD, 0},
    {P80_KIND_SEATS, P80_PART_SEAT_BASE, 70.0f, -151.9f, 0.6f, 6.0f, 0.5f, 0.6f, 168, 164, 156, P80_TEX_STONE, 0},
    {P80_KIND_SEATS, P80_PART_SEAT_TOP, 70.0f, -151.9f, 1.275f, 6.2f, 0.55f, 0.075f, 150, 116, 78, P80_TEX_WOOD, 0},
    {P80_KIND_SEATS, P80_PART_SEAT_BASE, 70.0f, -153.6f, 0.825f, 6.0f, 0.5f, 0.825f, 168, 164, 156, P80_TEX_STONE, 0},
    {P80_KIND_SEATS, P80_PART_SEAT_TOP, 70.0f, -153.6f, 1.725f, 6.2f, 0.55f, 0.075f, 150, 116, 78, P80_TEX_WOOD, 0},
    {P80_KIND_SPOTS, P80_PART_SPOT_MAST_W, 60.5f, -146.5f, 2.15f, 0.12f, 0.12f, 2.15f, 96, 100, 106, P80_TEX_METAL, 0},
    {P80_KIND_SPOTS, P80_PART_SPOT_HEAD_W, 60.5f, -146.5f, 4.45f, 0.35f, 0.25f, 0.15f, 255, 238, 200, P80_TEX_FLAT, 1},
    {P80_KIND_SPOTS, P80_PART_SPOT_MAST_E, 79.5f, -146.5f, 2.15f, 0.12f, 0.12f, 2.15f, 96, 100, 106, P80_TEX_METAL, 0},
    {P80_KIND_SPOTS, P80_PART_SPOT_HEAD_E, 79.5f, -146.5f, 4.45f, 0.35f, 0.25f, 0.15f, 255, 238, 200, P80_TEX_FLAT, 1},
    {P80_KIND_SPOTS, P80_PART_SPOT_PORTAL_W, 66.5f, -145.05f, 3.45f, 0.3f, 0.15f, 0.15f, 255, 238, 200, P80_TEX_FLAT, 1},
    {P80_KIND_SPOTS, P80_PART_SPOT_PORTAL_E, 73.5f, -145.05f, 3.45f, 0.3f, 0.15f, 0.15f, 255, 238, 200, P80_TEX_FLAT, 1},
    {P80_KIND_BOOTH, P80_PART_BOOTH_BODY, 81.5f, -156.0f, 1.3f, 1.5f, 1.25f, 1.3f, 232, 220, 198, P80_TEX_STONE, 0},
    {P80_KIND_BOOTH, P80_PART_BOOTH_ROOF, 81.5f, -156.0f, 2.75f, 1.7f, 1.45f, 0.15f, 72, 76, 84, P80_TEX_METAL, 0},
    {P80_KIND_BOOTH, P80_PART_BOOTH_WINDOW, 81.5f, -157.31f, 1.7f, 0.8f, 0.06f, 0.45f, 255, 238, 200, P80_TEX_FLAT, 1},
    {P80_KIND_BOOTH, P80_PART_BOOTH_SIGN, 81.5f, -157.31f, 2.425f, 1.1f, 0.06f, 0.125f, 255, 238, 200, P80_TEX_FLAT, 1},
    {P80_KIND_BOOTH, P80_PART_BOOTH_DOOR, 83.06f, -156.0f, 1.0f, 0.06f, 0.5f, 1.0f, 52, 96, 150, P80_TEX_METAL, 0},
    {P80_KIND_FENCE, P80_PART_FENCE_S_W, 66.75f, -159.0f, 0.8f, 11.75f, 0.05f, 0.8f, 96, 104, 110, P80_TEX_METAL, 0},
    {P80_KIND_FENCE, P80_PART_FENCE_S_E, 84.25f, -159.0f, 0.8f, 0.75f, 0.05f, 0.8f, 96, 104, 110, P80_TEX_METAL, 0},
    {P80_KIND_FENCE, P80_PART_FENCE_W, 55.0f, -148.0f, 0.8f, 0.05f, 10.95f, 0.8f, 96, 104, 110, P80_TEX_METAL, 0},
    {P80_KIND_FENCE, P80_PART_FENCE_E, 85.0f, -148.0f, 0.8f, 0.05f, 10.95f, 0.8f, 96, 104, 110, P80_TEX_METAL, 0},
    {P80_KIND_LAMP, P80_PART_LAMP_POST, 56.5f, -157.5f, 1.6f, 0.07f, 0.07f, 1.6f, 96, 100, 106, P80_TEX_METAL, 0},
    {P80_KIND_LAMP, P80_PART_LAMP_HEAD, 56.5f, -157.5f, 3.31f, 0.22f, 0.22f, 0.11f, 255, 238, 200, P80_TEX_FLAT, 1},
    {P80_KIND_LAMP, P80_PART_LAMP_POST, 56.5f, -138.5f, 1.6f, 0.07f, 0.07f, 1.6f, 96, 100, 106, P80_TEX_METAL, 0},
    {P80_KIND_LAMP, P80_PART_LAMP_HEAD, 56.5f, -138.5f, 3.31f, 0.22f, 0.22f, 0.11f, 255, 238, 200, P80_TEX_FLAT, 1},

};

// Host-Rueckruf (siehe Kopf). ctx wird unveraendert durchgereicht.
typedef int (*P80AddBoxFn)(void *ctx, float cx, float cy, float cz,
                           float hx, float hy, float hz,
                           int texId, int r, int g, int b, int glow);

struct P80Host {
    P80AddBoxFn addBox;
    void *ctx;
};

// Laufzustand: gebaute Box-Indizes je Tabelleneintrag (-1 =
// keine Box abgelehnt) plus ehrliche Zaehler fuer Test und
// Diagnose.
struct P80State {
    int built;
    int boxIdx[P80_BOX_COUNT];
    int builtBoxes;
};

static inline int p80BoxCount(void) {
    return P80_BOX_COUNT;
}

// Standort und Masse einer Tabellenbox lesen (1 = ok, 0 = falsch).
static inline int p80BoxDef(int idx, const P80Def **out) {
    if (idx < 0 || idx >= P80_BOX_COUNT) return 0;
    if (out == NULL) return 0;
    *out = &kP80Freilichtbuehne[idx];
    return 1;
}

// Zustand nullen (Box-Indizes zuruecksetzen).
static inline void p80Reset(P80State *st) {
    int i;
    if (st == NULL) return;
    st->built = 0;
    for (i = 0; i < P80_BOX_COUNT; i++) st->boxIdx[i] = -1;
    st->builtBoxes = 0;
}

// Alle 42 Freilichtbuehne-Boxen einmalig an den Host melden:
// genau ein addBox je Tabelleneintrag, keine
// Wandkollisionen, kein Tick. Rueckgabe ist die Zahl
// erfolgreich gebuchter Boxen (0 ohne Zustand oder Host).
// Der Host muss VOR dem Spieler-Block aufgerufen werden,
// damit die Boxen statisch im Grid landen.
static inline int p80Build(P80State *st, P80Host *host) {
    int i;
    int built = 0;
    if (st == NULL) return 0;
    p80Reset(st);
    if (host == NULL || host->addBox == NULL) return 0;
    for (i = 0; i < P80_BOX_COUNT; i++) {
        const P80Def *d = &kP80Freilichtbuehne[i];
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

#endif // GTA_PS2_GFX_FREILICHTBUEHNE_P80_H
