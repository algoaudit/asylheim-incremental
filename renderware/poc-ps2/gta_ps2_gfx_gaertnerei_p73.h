// Gaertnerei: Gewaechshaus (16 x 8 m, Grundmauern
// z 0,15..0,90, Glaswaende bis 2,70 m, Dachplatten
// bis First 3,35 m) mit Tuer im Suedglas, 2
// Pflanztische auf Beinen mit Anzucht-Schalen und
// gruenen Setzlingen darauf, 2 Anzuchtbeete mit
// Gruenreihen, Geraeteschuppen mit Dach und Tuer,
// IBC-Wassertank auf Rahmen, gestufter Kompost-
// haufen, 2 Kiesweg-Platten, Topfstapel, Zaun mit
// Tor und 2 Hofleuchten (PS2-Grafik).
// Ursprung (0,0) = Hallenmittelpunkt, x Ost, y Nord. Alle
// Masse in Metern im echten 1:1-Massstab (Spieler 1,75 m).
// Reines C++98 (ee-g++ 3.2.3), kein Heap, kein STL, keine
// Laufzeit-Trig: nur eine const-Tabelle und Host-Rueckrufe.
//
// Budget (statisch, 0 Laufzeit-Kosten): genau 45 Boxen
// (P73_BOX_COUNT = 45), 0 neue Wandkollisionen, 0 neue
// Texturen. Der Boot-Hook laeuft im Weltaufbau VOR dem
// Spieler-Block, also landen alle Boxen im statischen
// Bereich (< playerCpuStart) im gta_far_render-Grid:
// kein Tick, keine Updates, keine neuen Texturen im VRAM.
//
// Lage (gegen village_data.h mit kOsmRoadSegs und
// kVillageBuildings, hesepe_real_data.h mit allen
// Strassen-, Gleis- (Typ 5) und Gebaeude-Tabellen sowie
// allen Bestands-Headern geprueft): Die Anlage steht
// nordwestlich der Halle in freier Flaeche, Mitte
// (-240,205), Fussabdruck x [-259,-221], y [193,217]:
// kleinster Abstand jeder Box-Kante zur OSM-Strasse
// 36,8 m, zur Real-Strasse 66,3 m (gefordert
// >= 4,5 m), zur Gleisachse Typ 5 1430,1 m
// (gefordert >= 5,5 m), zu allen Gebaeuden beider
// Tabellen 31,0 m (gefordert >= 3 m,
// 3D-disjunkt). Der Fussabdruck liegt ausserhalb der
// Hallen-Ausschlusszone x [-45,45], y [-45,45]. Zu den
// Mittelpunkten aller Bestands-Pfeiler bleiben von der
// Box-Kante 41,5 m Abstand (gefordert >= 25 m),
// und zu allen Bestands-Boxen gibt es keine
// 3D-Ueberlappung. Motiv-Abgrenzung: kommerzielle
// Gaertnerei mit Gewaechshaus (P41 Kleingaerten sind
// Parzellen-/Schuppenanlagen weit im Osten).
//
// Bestandteile (45 Boxen):
//   Gruppe A Gewaechshaus (13): Bodenplatte
//     (z 0,00..0,15), 4 Grundmauern (z 0,15..0,90),
//     5 Glaswand-Felder (z 0,90..2,70, Suedseite mit
//     Tuerluecke), Tuerblatt (z 0,15..2,70), Dach-
//     platte (z 2,70..3,00) und Firstbalken
//     (z 3,00..3,35).
//   Gruppe B Pflanztische (6): je Tisch 2 Bein-
//     paneele (z 0,00..0,75) und Tischplatte
//     (z 0,75..0,90) aus Holz.
//   Gruppe C Anzucht-Schalen (4): je Tisch eine
//     Schale aus Erdbox (z 0,90..1,04) und gruener
//     Setzlingsreihe (z 1,04..1,32).
//   Gruppe D Anzuchtbeete (4): je Beet Holzrahmen
//     (z 0,00..0,45) und gruene Reihe (z 0,45..0,68).
//   Gruppe E Geraeteschuppen (3): Koerper
//     (z 0,00..2,40), Dachplatte (z 2,40..2,65) und
//     Tuer an der Suedseite (z 0,10..2,00).
//   Gruppe F Wassertank (2): Rahmen (z 0,00..0,50)
//     und heller IBC-Koerper (z 0,50..1,95).
//   Gruppe G Kompost (2): 2 gestufte Haufen-
//     stufen (z 0,00..0,60 und 0,60..1,05).
//   Gruppe H Wegeplatten (2): 2 Kiesplatten
//     (z 0,00..0,08) vor den Pflanztischen.
//   Gruppe I Topfstapel (1): Terrakotta-Stapel
//     (z 0,00..1,10) neben dem Tank.
//   Gruppe J Zaun und Tor (4): Zaunplatten an
//     Sued- und Ostgrenze (z 0,00..1,70) und blaues
//     Eingangstor in der Suedluecke.
//   Gruppe K Leuchten (4): 2 Stahlmasten
//     (Schaft z 0,00..3,20) mit warm-weissen
//     Leuchtkopfen (glow = 1, z 3,20..3,42).
//
// Host-Vertrag wie bei gta_ps2_gfx_stellwerk_p64.h:
// addBox meldet eine achsparallele Box (Mitte cx,cy,cz,
// Halbmase hx,hy,hz, Textur texId wie TEX_* in
// main_ps2.cpp, reine Farbe r,g,b, glow 1 = Leucht-
// flaeche) und gibt den stabilen Box-Index zurueck oder
// -1. Empfohlener Adapter: appendCpuBox plus
// texTop/texSide/glow setzen. Alle 45 Boxen sind
// achsparallele Literale (0 Laufzeit-Trig). Innerhalb
// der Tabelle beruehren sich die Boxen nur an den
// konstruktiven Verbindungsflaechen (Schichten,
// Tischplatte/Schale, Mast/Leuchtkopf).
#ifndef GTA_PS2_GFX_GAERTNEREI_P73_H
#define GTA_PS2_GFX_GAERTNEREI_P73_H

#include <stddef.h>

#define P73_BOX_COUNT 45
#define P73_GEWAECHSHAUS_BOXES 13
#define P73_PFLANZTISCH_BOXES 6
#define P73_ANZUCHTTRAY_BOXES 4
#define P73_ANZUCHTBEET_BOXES 4
#define P73_GERAETESCHUPPEN_BOXES 3
#define P73_WASSERTANK_BOXES 2
#define P73_KOMPOSTHAUFEN_BOXES 2
#define P73_WEGEPLATTE_BOXES 2
#define P73_TOPFSTAPEL_BOXES 1
#define P73_ZAUNTOR_BOXES 4
#define P73_HOFLEUCHTE_BOXES 4

// Gruppen der Tabelle (nur Doku, Zaehlung und Vorschau).
#define P73_KIND_GEWAECHSHAUS 0
#define P73_KIND_PFLANZTISCH 1
#define P73_KIND_ANZUCHTTRAY 2
#define P73_KIND_ANZUCHTBEET 3
#define P73_KIND_GERAETESCHUPPEN 4
#define P73_KIND_WASSERTANK 5
#define P73_KIND_KOMPOSTHAUFEN 6
#define P73_KIND_WEGEPLATTE 7
#define P73_KIND_TOPFSTAPEL 8
#define P73_KIND_ZAUNTOR 9
#define P73_KIND_HOFLEUCHTE 10

// Teile je Gruppe (part-Feld der Tabelle).
#define P73_PART_FLOOR 0 // Gewaechshaus: Bodenplatte
#define P73_PART_BASE_N 1 // Gewaechshaus: Grundmauer Nord
#define P73_PART_BASE_S 2 // Gewaechshaus: Grundmauer Sued
#define P73_PART_BASE_W 3 // Gewaechshaus: Grundmauer West
#define P73_PART_BASE_E 4 // Gewaechshaus: Grundmauer Ost
#define P73_PART_GLASS_N 5 // Gewaechshaus: Glaswand Nord
#define P73_PART_GLASS_S_W 6 // Gewaechshaus: Glaswand Sued West
#define P73_PART_GLASS_S_E 7 // Gewaechshaus: Glaswand Sued Ost
#define P73_PART_GLASS_W 8 // Gewaechshaus: Glaswand West
#define P73_PART_GLASS_E 9 // Gewaechshaus: Glaswand Ost
#define P73_PART_DOOR 10 // Gewaechshaus: Tuerblatt Sued
#define P73_PART_ROOF 11 // Gewaechshaus: Dachplatte (Glas)
#define P73_PART_RIDGE 12 // Gewaechshaus: Firstbalken
#define P73_PART_LEG_A 13 // Pflanztisch: Beinpaneel West
#define P73_PART_LEG_B 14 // Pflanztisch: Beinpaneel Ost
#define P73_PART_TOP 15 // Pflanztisch: Tischplatte
#define P73_PART_TRAY_SOIL 16 // Anzucht: Erdschale
#define P73_PART_TRAY_GREEN 17 // Anzucht: Setzlingsreihe (gruen)
#define P73_PART_FRAME 18 // Anzuchtbeet: Holzrahmen
#define P73_PART_ANZUCHTBEET_TOP 19 // Anzuchtbeet: Gruenreihe
#define P73_PART_BODY 20 // Schuppen: Koerper
#define P73_PART_GERAETESCHUPPEN_ROOF 21 // Schuppen: Dachplatte
#define P73_PART_GERAETESCHUPPEN_DOOR 22 // Schuppen: Tuer Sued
#define P73_PART_WASSERTANK_FRAME 23 // Tank: Stahlrahmen
#define P73_PART_WASSERTANK_BODY 24 // Tank: IBC-Koerper
#define P73_PART_LOW 25 // Kompost: untere Stufe
#define P73_PART_KOMPOSTHAUFEN_TOP 26 // Kompost: obere Stufe
#define P73_PART_SLAB_A 27 // Weg: Kiesplatte West
#define P73_PART_SLAB_B 28 // Weg: Kiesplatte Ost
#define P73_PART_STACK 29 // Topfstapel (Terrakotta)
#define P73_PART_S_W 30 // Zaun: Suedfeld West
#define P73_PART_GATE 31 // Zaun: Eingangstor
#define P73_PART_S_E 32 // Zaun: Suedfeld Ost
#define P73_PART_E 33 // Zaun: Ostfeld
#define P73_PART_POST 34 // Leuchte: Stahlmast
#define P73_PART_HEAD 35 // Leuchte: Leuchtkopf

// Texturen wie TEX_* in main_ps2.cpp (0 Stein, 3 Holz, 9 Metall).
#define P73_TEX_STONE 0
#define P73_TEX_WOOD 3
#define P73_TEX_METAL 9
#define P73_TEX_FLAT (-1)

struct P73Def {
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

// Die 45 Gaertnerei-Boxen in Baufolge (Meter, Ursprung
// Hallenmitte). Der _test vergleicht diese Tabelle
// zeilengenau mit dem Kompilat.
static const P73Def kP73Gaertnerei[P73_BOX_COUNT] = {
    {P73_KIND_GEWAECHSHAUS, P73_PART_FLOOR, -246.0f, 209.0f, 0.075f, 8.2f, 4.2f, 0.075f, 150, 146, 138, P73_TEX_STONE, 0},
    {P73_KIND_GEWAECHSHAUS, P73_PART_BASE_N, -246.0f, 212.8f, 0.525f, 8.0f, 0.2f, 0.375f, 206, 204, 190, P73_TEX_STONE, 0},
    {P73_KIND_GEWAECHSHAUS, P73_PART_BASE_S, -246.0f, 205.2f, 0.525f, 8.0f, 0.2f, 0.375f, 206, 204, 190, P73_TEX_STONE, 0},
    {P73_KIND_GEWAECHSHAUS, P73_PART_BASE_W, -253.8f, 209.0f, 0.525f, 0.2f, 3.6f, 0.375f, 206, 204, 190, P73_TEX_STONE, 0},
    {P73_KIND_GEWAECHSHAUS, P73_PART_BASE_E, -238.2f, 209.0f, 0.525f, 0.2f, 3.6f, 0.375f, 206, 204, 190, P73_TEX_STONE, 0},
    {P73_KIND_GEWAECHSHAUS, P73_PART_GLASS_N, -246.0f, 212.8f, 1.8f, 8.0f, 0.2f, 0.9f, 168, 214, 208, P73_TEX_FLAT, 0},
    {P73_KIND_GEWAECHSHAUS, P73_PART_GLASS_S_W, -250.35f, 205.2f, 1.8f, 3.65f, 0.2f, 0.9f, 168, 214, 208, P73_TEX_FLAT, 0},
    {P73_KIND_GEWAECHSHAUS, P73_PART_GLASS_S_E, -241.65f, 205.2f, 1.8f, 3.65f, 0.2f, 0.9f, 168, 214, 208, P73_TEX_FLAT, 0},
    {P73_KIND_GEWAECHSHAUS, P73_PART_GLASS_W, -253.8f, 209.0f, 1.8f, 0.2f, 3.6f, 0.9f, 168, 214, 208, P73_TEX_FLAT, 0},
    {P73_KIND_GEWAECHSHAUS, P73_PART_GLASS_E, -238.2f, 209.0f, 1.8f, 0.2f, 3.6f, 0.9f, 168, 214, 208, P73_TEX_FLAT, 0},
    {P73_KIND_GEWAECHSHAUS, P73_PART_DOOR, -246.0f, 204.96f, 1.425f, 0.7f, 0.04f, 1.275f, 84, 120, 110, P73_TEX_METAL, 0},
    {P73_KIND_GEWAECHSHAUS, P73_PART_ROOF, -246.0f, 209.0f, 2.85f, 8.4f, 4.4f, 0.15f, 150, 196, 192, P73_TEX_FLAT, 0},
    {P73_KIND_GEWAECHSHAUS, P73_PART_RIDGE, -246.0f, 209.0f, 3.175f, 8.2f, 1.5f, 0.175f, 90, 110, 104, P73_TEX_METAL, 0},
    {P73_KIND_PFLANZTISCH, P73_PART_LEG_A, -253.7f, 200.0f, 0.375f, 0.075f, 0.75f, 0.375f, 110, 84, 54, P73_TEX_WOOD, 0},
    {P73_KIND_PFLANZTISCH, P73_PART_LEG_B, -248.3f, 200.0f, 0.375f, 0.075f, 0.75f, 0.375f, 110, 84, 54, P73_TEX_WOOD, 0},
    {P73_KIND_PFLANZTISCH, P73_PART_TOP, -251.0f, 200.0f, 0.825f, 3.0f, 0.85f, 0.075f, 150, 116, 74, P73_TEX_WOOD, 0},
    {P73_KIND_PFLANZTISCH, P73_PART_LEG_A, -245.7f, 200.0f, 0.375f, 0.075f, 0.75f, 0.375f, 110, 84, 54, P73_TEX_WOOD, 0},
    {P73_KIND_PFLANZTISCH, P73_PART_LEG_B, -240.3f, 200.0f, 0.375f, 0.075f, 0.75f, 0.375f, 110, 84, 54, P73_TEX_WOOD, 0},
    {P73_KIND_PFLANZTISCH, P73_PART_TOP, -243.0f, 200.0f, 0.825f, 3.0f, 0.85f, 0.075f, 150, 116, 74, P73_TEX_WOOD, 0},
    {P73_KIND_ANZUCHTTRAY, P73_PART_TRAY_SOIL, -251.0f, 200.0f, 0.97f, 2.5f, 0.6f, 0.07f, 74, 58, 40, P73_TEX_WOOD, 0},
    {P73_KIND_ANZUCHTTRAY, P73_PART_TRAY_GREEN, -251.0f, 200.0f, 1.18f, 2.3f, 0.475f, 0.14f, 86, 168, 72, P73_TEX_FLAT, 0},
    {P73_KIND_ANZUCHTTRAY, P73_PART_TRAY_SOIL, -243.0f, 200.0f, 0.97f, 2.5f, 0.6f, 0.07f, 74, 58, 40, P73_TEX_WOOD, 0},
    {P73_KIND_ANZUCHTTRAY, P73_PART_TRAY_GREEN, -243.0f, 200.0f, 1.18f, 2.3f, 0.475f, 0.14f, 86, 168, 72, P73_TEX_FLAT, 0},
    {P73_KIND_ANZUCHTBEET, P73_PART_FRAME, -233.0f, 202.0f, 0.225f, 2.5f, 0.7f, 0.225f, 128, 96, 60, P73_TEX_WOOD, 0},
    {P73_KIND_ANZUCHTBEET, P73_PART_ANZUCHTBEET_TOP, -233.0f, 202.0f, 0.565f, 2.3f, 0.55f, 0.115f, 96, 150, 70, P73_TEX_FLAT, 0},
    {P73_KIND_ANZUCHTBEET, P73_PART_FRAME, -233.0f, 207.0f, 0.225f, 2.5f, 0.7f, 0.225f, 128, 96, 60, P73_TEX_WOOD, 0},
    {P73_KIND_ANZUCHTBEET, P73_PART_ANZUCHTBEET_TOP, -233.0f, 207.0f, 0.565f, 2.3f, 0.55f, 0.115f, 96, 150, 70, P73_TEX_FLAT, 0},
    {P73_KIND_GERAETESCHUPPEN, P73_PART_BODY, -229.0f, 212.0f, 1.2f, 2.5f, 1.75f, 1.2f, 150, 132, 96, P73_TEX_WOOD, 0},
    {P73_KIND_GERAETESCHUPPEN, P73_PART_GERAETESCHUPPEN_ROOF, -229.0f, 212.0f, 2.525f, 2.7f, 1.95f, 0.125f, 84, 88, 96, P73_TEX_METAL, 0},
    {P73_KIND_GERAETESCHUPPEN, P73_PART_GERAETESCHUPPEN_DOOR, -229.0f, 210.21f, 1.05f, 0.6f, 0.04f, 0.95f, 96, 72, 46, P73_TEX_WOOD, 0},
    {P73_KIND_WASSERTANK, P73_PART_WASSERTANK_FRAME, -227.0f, 199.0f, 0.25f, 1.25f, 1.25f, 0.25f, 96, 100, 106, P73_TEX_METAL, 0},
    {P73_KIND_WASSERTANK, P73_PART_WASSERTANK_BODY, -227.0f, 199.0f, 1.225f, 1.05f, 1.05f, 0.725f, 210, 224, 232, P73_TEX_FLAT, 0},
    {P73_KIND_KOMPOSTHAUFEN, P73_PART_LOW, -257.0f, 214.0f, 0.3f, 1.75f, 1.25f, 0.3f, 92, 84, 52, P73_TEX_WOOD, 0},
    {P73_KIND_KOMPOSTHAUFEN, P73_PART_KOMPOSTHAUFEN_TOP, -257.0f, 214.0f, 0.825f, 1.15f, 0.85f, 0.225f, 104, 96, 58, P73_TEX_WOOD, 0},
    {P73_KIND_WEGEPLATTE, P73_PART_SLAB_A, -248.0f, 195.5f, 0.04f, 3.5f, 0.9f, 0.04f, 168, 160, 142, P73_TEX_STONE, 0},
    {P73_KIND_WEGEPLATTE, P73_PART_SLAB_B, -240.0f, 195.5f, 0.04f, 3.5f, 0.9f, 0.04f, 168, 160, 142, P73_TEX_STONE, 0},
    {P73_KIND_TOPFSTAPEL, P73_PART_STACK, -226.0f, 196.5f, 0.55f, 0.7f, 0.7f, 0.55f, 176, 102, 72, P73_TEX_FLAT, 0},
    {P73_KIND_ZAUNTOR, P73_PART_S_W, -251.0f, 193.05f, 0.85f, 8.0f, 0.05f, 0.85f, 96, 104, 110, P73_TEX_METAL, 0},
    {P73_KIND_ZAUNTOR, P73_PART_GATE, -241.0f, 193.05f, 0.85f, 2.0f, 0.05f, 0.85f, 52, 96, 150, P73_TEX_METAL, 0},
    {P73_KIND_ZAUNTOR, P73_PART_S_E, -230.0f, 193.05f, 0.85f, 9.0f, 0.05f, 0.85f, 96, 104, 110, P73_TEX_METAL, 0},
    {P73_KIND_ZAUNTOR, P73_PART_E, -221.05f, 205.05f, 0.85f, 0.05f, 11.95f, 0.85f, 96, 104, 110, P73_TEX_METAL, 0},
    {P73_KIND_HOFLEUCHTE, P73_PART_POST, -258.4f, 197.0f, 1.6f, 0.07f, 0.07f, 1.6f, 96, 100, 106, P73_TEX_METAL, 0},
    {P73_KIND_HOFLEUCHTE, P73_PART_HEAD, -258.4f, 197.0f, 3.31f, 0.22f, 0.22f, 0.11f, 255, 238, 200, P73_TEX_FLAT, 1},
    {P73_KIND_HOFLEUCHTE, P73_PART_POST, -222.0f, 215.0f, 1.6f, 0.07f, 0.07f, 1.6f, 96, 100, 106, P73_TEX_METAL, 0},
    {P73_KIND_HOFLEUCHTE, P73_PART_HEAD, -222.0f, 215.0f, 3.31f, 0.22f, 0.22f, 0.11f, 255, 238, 200, P73_TEX_FLAT, 1},
};

// Host-Rueckruf (siehe Kopf). ctx wird unveraendert durchgereicht.
typedef int (*P73AddBoxFn)(void *ctx, float cx, float cy, float cz,
                           float hx, float hy, float hz,
                           int texId, int r, int g, int b, int glow);

struct P73Host {
    P73AddBoxFn addBox;
    void *ctx;
};

// Laufzustand: gebaute Box-Indizes je Tabelleneintrag (-1 =
// keine Box abgelehnt) plus ehrliche Zaehler fuer Test und
// Diagnose.
struct P73State {
    int built;
    int boxIdx[P73_BOX_COUNT];
    int builtBoxes;
};

static inline int p73BoxCount(void) {
    return P73_BOX_COUNT;
}

// Standort und Masse einer Tabellenbox lesen (1 = ok, 0 = falsch).
static inline int p73BoxDef(int idx, const P73Def **out) {
    if (idx < 0 || idx >= P73_BOX_COUNT) return 0;
    if (out == NULL) return 0;
    *out = &kP73Gaertnerei[idx];
    return 1;
}

// Zustand nullen (Box-Indizes zuruecksetzen).
static inline void p73Reset(P73State *st) {
    int i;
    if (st == NULL) return;
    st->built = 0;
    for (i = 0; i < P73_BOX_COUNT; i++) st->boxIdx[i] = -1;
    st->builtBoxes = 0;
}

// Alle 45 Gaertnerei-Boxen einmalig an den Host melden:
// genau ein addBox je Tabelleneintrag, keine
// Wandkollisionen, kein Tick. Rueckgabe ist die Zahl
// erfolgreich gebuchter Boxen (0 ohne Zustand oder Host).
// Der Host muss VOR dem Spieler-Block aufgerufen werden,
// damit die Boxen statisch im Grid landen.
static inline int p73Build(P73State *st, P73Host *host) {
    int i;
    int built = 0;
    if (st == NULL) return 0;
    p73Reset(st);
    if (host == NULL || host->addBox == NULL) return 0;
    for (i = 0; i < P73_BOX_COUNT; i++) {
        const P73Def *d = &kP73Gaertnerei[i];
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

#endif // GTA_PS2_GFX_GAERTNEREI_P73_H
