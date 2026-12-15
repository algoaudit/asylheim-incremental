// Mosterei mit Kelterhaus: offenes Presshaus (Waende
// 3,60 m, First 5,40 m) mit Sturzbalken und sichtbarer
// Schraubenkelter (Sockel, Presskorb, Spindel, Druck-
// balken), Apfelannahme-Buehne mit Vordach, Pfosten,
// Theke und Leuchtschild, 3 Obstkistenstapel mit roten,
// gelben und rotgelben Aepfeln, 3 Faesser mit Deckeln
// in einer Reihe, kleiner Lageranbau, Holz-Zaun mit
// gruenen Tor und 2 Hofleuchten (PS2-Grafik).
// Ursprung (0,0) = Hallenmittelpunkt, x Ost, y Nord. Alle
// Masse in Metern im echten 1:1-Massstab (Spieler 1,75 m).
// Reines C++98 (ee-g++ 3.2.3), kein Heap, kein STL, keine
// Laufzeit-Trig: nur eine const-Tabelle und Host-Rueckrufe.
//
// Budget (statisch, 0 Laufzeit-Kosten): genau 45 Boxen
// (P75_BOX_COUNT = 45), 0 neue Wandkollisionen, 0 neue
// Texturen. Der Boot-Hook laeuft im Weltaufbau VOR dem
// Spieler-Block, also landen alle Boxen im statischen
// Bereich (< playerCpuStart) im gta_far_render-Grid:
// kein Tick, keine Updates, keine neuen Texturen im VRAM.
// Licht nur als emissive Flaechen (glow = 1): Annahme-
// schild und 2 Leuchtenkoepfe, 0 neue PointLights.
//
// Lage (gegen hesepe_real_data.h, village_data.h und alle
// Bestands-Header geprueft): Die Anlage steht suedwestlich
// der Halle in freier Flaeche, Mitte (-235,-235),
// Fussabdruck x [-255,2,-214,8], y [-248,2,-221,8].
// Kleinster Abstand jeder Box-Kante zu allen Strassen-
// achsen aus den Real-Daten: ueber 60 m (gefordert
// >= 4,5 m), zu den OSM-Strassen ueber 45 m, zur
// Gleisachse (Typ 5) ueber 1300 m (gefordert >= 5,5 m).
// Zu allen Gebaeuden beider Datensaetze bleiben ueber
// 30 m Abstand (gefordert >= 3 m, 3D-disjunkt). Der
// Fussabdruck liegt ausserhalb der Hallen-Ausschlusszone
// x [-45,45], y [-45,45]. Zu den Mittelpunkten aller
// Bestands-Pfeiler bleiben ueber 55 m Abstand von der
// Box-Kante (gefordert >= 25 m), und zu allen Bestands-
// Boxen gibt es keine 3D-Ueberlappung.
//
// Abgrenzung zum Bestand (doppelte Motive geprueft):
// P49 enthaelt eine geschlossene Obst-Mosterei-Scheune
// (450,370) mit Torwand, Fass-/Kisten-Bloecken vor der
// Wand und 1 Hofleuchte. P75 ist ein offenes Kelter-
// Presshaus im Suedwesten mit sichtbarer Schrauben-
// presse, Annahme-Vordach mit Theke, einzeln gedeckelten
// Faessern und Apfelkisten mit Aepfel-Oberlagen - kein
// Scheunen-Nachbau, keine Ueberlappung (Abstand > 800 m).
// Die Streuobst-Apfelbaeume (P26, Web (-135,250)) liegen
// gut 70 m oestlich und bleiben frei.
//
// Bestandteile (45 Boxen):
//   Gruppe A Kelter-Presshaus (12): Bodenplatte,
//     Rueckwand Nord und 2 Seitenwaende (z 0,00..3,60),
//     Dach in 3 Stufen bis zum First bei z 5,40, offener
//     Sturzbalken an der Suedseite (z 2,80..3,60) und
//     Schraubenkelter im Inneren (Sockel z 0,15..0,95,
//     Presskorb z 0,95..2,15, Spindel z 2,15..3,05,
//     Druckbalken z 3,05..3,45) nahe der offenen Front.
//   Gruppe B Apfelannahme (6): Buehne (z 0,00..0,35),
//     Vordach-Platte (z 3,00..3,30) auf 2 Pfosten ab der
//     Buehne, Theke (z 0,35..1,35) und Leuchtschild
//     (glow = 1, z 2,30..3,00) an der Suedkante.
//   Gruppe C Obstkisten (9): 3 Stapel aus je
//     Kiste unten, Kiste oben und Aepfel-Oberlage
//     (Stapel 1 auf der Buehne bis z 1,45, Stapel 2/3
//     am Boden bis z 1,10; rot, gelb, rotgelb).
//   Gruppe D Faesser (6): 3 boxy Faesser (z 0,00..1,25)
//     mit je einem hellen Deckel (z 1,25..1,37) in einer
//     Reihe suedlich vor dem Presshaus.
//   Gruppe E Lageranbau (4): Koerper (z 0,00..2,80),
//     Dachplatte (z 2,80..3,05), dunkle Tuer und Fenster
//     (flach, ohne glow) an der Suedwand.
//   Gruppe F Zaun und Tor (4): Holz-Zaunplatten an der
//     Sued- und Ostgrenze (z 0,00..1,50) und gruener
//     Eingangstor-Abschnitt im Suedzaun.
//   Gruppe G Hoflicht (4): 2 Stahlmasten (Schaft
//     z 0,00..3,20) mit warm-weissen Leuchtkopfen
//     (glow = 1, z 3,20..3,42) an der Suedwestecke und
//     nordostlich am Lageranbau.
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
// Dachstufen, Sockel/Korb/Spindel, Buehne/Kiste,
// Pfosten/Vordach, Mast/Leuchtkopf, Zaunfelder).
#ifndef GTA_PS2_GFX_MOSTEREI_P75_H
#define GTA_PS2_GFX_MOSTEREI_P75_H

#include <stddef.h>

#define P75_BOX_COUNT 45
#define P75_PRESSHAUS_BOXES 12
#define P75_ANNAHME_BOXES 6
#define P75_CRATE_BOXES 9
#define P75_BARREL_BOXES 6
#define P75_STORAGE_BOXES 4
#define P75_FENCE_BOXES 4
#define P75_LAMP_BOXES 4

// Gruppen der Tabelle (nur Doku, Zaehlung und Vorschau).
#define P75_KIND_PRESSHAUS 0
#define P75_KIND_ANNAHME 1
#define P75_KIND_CRATE 2
#define P75_KIND_BARREL 3
#define P75_KIND_STORAGE 4
#define P75_KIND_FENCE 5
#define P75_KIND_LAMP 6

// Teile je Gruppe (part-Feld der Tabelle).
#define P75_PART_FLOOR 0        // Presshaus: Bodenplatte
#define P75_PART_WALL_BACK 1    // Presshaus: Rueckwand Nord
#define P75_PART_WALL_WEST 2    // Presshaus: Seitenwand West
#define P75_PART_WALL_EAST 3    // Presshaus: Seitenwand Ost
#define P75_PART_ROOF_1 4       // Presshaus: Dachstufe 1 (Traufe)
#define P75_PART_ROOF_2 5       // Presshaus: Dachstufe 2
#define P75_PART_ROOF_RIDGE 6   // Presshaus: Dachstufe First
#define P75_PART_LINTEL 7       // Presshaus: Sturzbalken sued
#define P75_PART_PRESS_BASE 8   // Kelter: Sockel
#define P75_PART_PRESS_BASKET 9 // Kelter: Presskorb
#define P75_PART_SPINDLE 10     // Kelter: Spindel
#define P75_PART_PRESS_BEAM 11  // Kelter: Druckbalken
#define P75_PART_PLATFORM 0     // Annahme: Buehne
#define P75_PART_CANOPY 1       // Annahme: Vordach-Platte
#define P75_PART_POST_WEST 2    // Annahme: Pfosten West
#define P75_PART_POST_EAST 3    // Annahme: Pfosten Ost
#define P75_PART_COUNTER 4      // Annahme: Theke
#define P75_PART_SIGN 5         // Annahme: Leuchtschild
#define P75_PART_CRATE_LOW 0    // Kisten: untere Kiste
#define P75_PART_CRATE_TOP 1    // Kisten: obere Kiste
#define P75_PART_APPLES 2       // Kisten: Aepfel-Oberlage
#define P75_PART_BARREL_BODY 0  // Fass: Koerper
#define P75_PART_BARREL_LID 1   // Fass: Deckel
#define P75_PART_STORAGE_BODY 0 // Lager: Koerper
#define P75_PART_STORAGE_ROOF 1 // Lager: Dachplatte
#define P75_PART_DOOR 2         // Lager: Tuer sued
#define P75_PART_WINDOW 3       // Lager: Fenster sued
#define P75_PART_FENCE_SW 0     // Zaun: Suedfeld West
#define P75_PART_FENCE_GATE 1   // Zaun: Eingangstor
#define P75_PART_FENCE_SE 2     // Zaun: Suedfeld Ost
#define P75_PART_FENCE_E 3      // Zaun: Ostfeld
#define P75_PART_LAMP_POST 0    // Hoflicht: Stahlmast
#define P75_PART_LAMP_HEAD 1    // Hoflicht: Leuchtkopf

// Texturen wie TEX_* in main_ps2.cpp (0 Stein, 3 Holz, 9 Metall).
#define P75_TEX_STONE 0
#define P75_TEX_WOOD 3
#define P75_TEX_METAL 9
#define P75_TEX_FLAT (-1)

struct P75Def {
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

// Die 45 Mosterei-Boxen in Baufolge (Meter, Ursprung
// Hallenmitte). Der _test vergleicht diese Tabelle
// zeilengenau mit dem Kompilat.
static const P75Def kP75Mosterei[P75_BOX_COUNT] = {
    {P75_KIND_PRESSHAUS, P75_PART_FLOOR, -245.0f, -228.2f, 0.075f, 6.6f, 3.8f, 0.075f, 150, 146, 138, P75_TEX_STONE, 0},
    {P75_KIND_PRESSHAUS, P75_PART_WALL_BACK, -245.0f, -224.2f, 1.8f, 6.6f, 0.2f, 1.8f, 120, 92, 62, P75_TEX_WOOD, 0},
    {P75_KIND_PRESSHAUS, P75_PART_WALL_WEST, -251.8f, -228.0f, 1.8f, 0.2f, 4.0f, 1.8f, 112, 86, 58, P75_TEX_WOOD, 0},
    {P75_KIND_PRESSHAUS, P75_PART_WALL_EAST, -238.2f, -228.0f, 1.8f, 0.2f, 4.0f, 1.8f, 112, 86, 58, P75_TEX_WOOD, 0},
    {P75_KIND_PRESSHAUS, P75_PART_ROOF_1, -245.0f, -228.0f, 3.775f, 7.6f, 4.4f, 0.175f, 84, 88, 96, P75_TEX_METAL, 0},
    {P75_KIND_PRESSHAUS, P75_PART_ROOF_2, -245.0f, -228.0f, 4.3f, 7.4f, 2.8f, 0.35f, 76, 80, 88, P75_TEX_METAL, 0},
    {P75_KIND_PRESSHAUS, P75_PART_ROOF_RIDGE, -245.0f, -228.0f, 5.025f, 7.2f, 1.2f, 0.375f, 68, 72, 80, P75_TEX_METAL, 0},
    {P75_KIND_PRESSHAUS, P75_PART_LINTEL, -245.0f, -231.8f, 3.2f, 6.6f, 0.2f, 0.4f, 96, 76, 50, P75_TEX_WOOD, 0},
    {P75_KIND_PRESSHAUS, P75_PART_PRESS_BASE, -247.0f, -230.0f, 0.55f, 1.5f, 1.5f, 0.4f, 150, 146, 138, P75_TEX_STONE, 0},
    {P75_KIND_PRESSHAUS, P75_PART_PRESS_BASKET, -247.0f, -230.0f, 1.55f, 1.0f, 1.0f, 0.6f, 150, 110, 66, P75_TEX_WOOD, 0},
    {P75_KIND_PRESSHAUS, P75_PART_SPINDLE, -247.0f, -230.0f, 2.6f, 0.2f, 0.2f, 0.45f, 62, 64, 68, P75_TEX_METAL, 0},
    {P75_KIND_PRESSHAUS, P75_PART_PRESS_BEAM, -247.0f, -230.0f, 3.25f, 1.7f, 0.3f, 0.2f, 96, 76, 50, P75_TEX_WOOD, 0},
    {P75_KIND_ANNAHME, P75_PART_PLATFORM, -226.0f, -240.0f, 0.175f, 4.0f, 2.0f, 0.175f, 170, 164, 152, P75_TEX_STONE, 0},
    {P75_KIND_ANNAHME, P75_PART_CANOPY, -226.0f, -240.0f, 3.15f, 4.3f, 2.3f, 0.15f, 84, 88, 96, P75_TEX_METAL, 0},
    {P75_KIND_ANNAHME, P75_PART_POST_WEST, -229.5f, -241.5f, 1.675f, 0.12f, 0.12f, 1.325f, 96, 100, 106, P75_TEX_METAL, 0},
    {P75_KIND_ANNAHME, P75_PART_POST_EAST, -222.5f, -241.5f, 1.675f, 0.12f, 0.12f, 1.325f, 96, 100, 106, P75_TEX_METAL, 0},
    {P75_KIND_ANNAHME, P75_PART_COUNTER, -226.0f, -241.0f, 0.85f, 1.8f, 0.45f, 0.5f, 180, 150, 100, P75_TEX_WOOD, 0},
    {P75_KIND_ANNAHME, P75_PART_SIGN, -226.0f, -242.36f, 2.65f, 1.8f, 0.06f, 0.35f, 255, 238, 200, P75_TEX_FLAT, 1},
    {P75_KIND_CRATE, P75_PART_CRATE_LOW, -228.0f, -239.0f, 0.575f, 1.2f, 0.8f, 0.225f, 206, 176, 116, P75_TEX_WOOD, 0},
    {P75_KIND_CRATE, P75_PART_CRATE_TOP, -228.0f, -239.0f, 1.025f, 1.05f, 0.7f, 0.225f, 218, 188, 128, P75_TEX_WOOD, 0},
    {P75_KIND_CRATE, P75_PART_APPLES, -228.0f, -239.0f, 1.35f, 1.1f, 0.75f, 0.1f, 192, 62, 44, P75_TEX_FLAT, 0},
    {P75_KIND_CRATE, P75_PART_CRATE_LOW, -233.0f, -236.0f, 0.225f, 1.2f, 0.8f, 0.225f, 198, 168, 108, P75_TEX_WOOD, 0},
    {P75_KIND_CRATE, P75_PART_CRATE_TOP, -233.0f, -236.0f, 0.675f, 1.05f, 0.7f, 0.225f, 210, 180, 120, P75_TEX_WOOD, 0},
    {P75_KIND_CRATE, P75_PART_APPLES, -233.0f, -236.0f, 1.0f, 1.1f, 0.75f, 0.1f, 206, 182, 72, P75_TEX_FLAT, 0},
    {P75_KIND_CRATE, P75_PART_CRATE_LOW, -220.0f, -234.0f, 0.225f, 1.2f, 0.8f, 0.225f, 190, 160, 100, P75_TEX_WOOD, 0},
    {P75_KIND_CRATE, P75_PART_CRATE_TOP, -220.0f, -234.0f, 0.675f, 1.05f, 0.7f, 0.225f, 202, 172, 112, P75_TEX_WOOD, 0},
    {P75_KIND_CRATE, P75_PART_APPLES, -220.0f, -234.0f, 1.0f, 1.1f, 0.75f, 0.1f, 198, 120, 60, P75_TEX_FLAT, 0},
    {P75_KIND_BARREL, P75_PART_BARREL_BODY, -243.0f, -235.0f, 0.625f, 0.48f, 0.48f, 0.625f, 140, 102, 62, P75_TEX_WOOD, 0},
    {P75_KIND_BARREL, P75_PART_BARREL_LID, -243.0f, -235.0f, 1.31f, 0.52f, 0.52f, 0.06f, 180, 140, 92, P75_TEX_WOOD, 0},
    {P75_KIND_BARREL, P75_PART_BARREL_BODY, -241.8f, -235.0f, 0.625f, 0.48f, 0.48f, 0.625f, 140, 102, 62, P75_TEX_WOOD, 0},
    {P75_KIND_BARREL, P75_PART_BARREL_LID, -241.8f, -235.0f, 1.31f, 0.52f, 0.52f, 0.06f, 180, 140, 92, P75_TEX_WOOD, 0},
    {P75_KIND_BARREL, P75_PART_BARREL_BODY, -240.6f, -235.0f, 0.625f, 0.48f, 0.48f, 0.625f, 140, 102, 62, P75_TEX_WOOD, 0},
    {P75_KIND_BARREL, P75_PART_BARREL_LID, -240.6f, -235.0f, 1.31f, 0.52f, 0.52f, 0.06f, 180, 140, 92, P75_TEX_WOOD, 0},
    {P75_KIND_STORAGE, P75_PART_STORAGE_BODY, -222.0f, -227.0f, 1.4f, 4.0f, 3.0f, 1.4f, 232, 228, 214, P75_TEX_STONE, 0},
    {P75_KIND_STORAGE, P75_PART_STORAGE_ROOF, -222.0f, -227.0f, 2.925f, 4.2f, 3.2f, 0.125f, 72, 76, 84, P75_TEX_METAL, 0},
    {P75_KIND_STORAGE, P75_PART_DOOR, -222.0f, -230.06f, 1.0f, 0.6f, 0.06f, 1.0f, 74, 58, 44, P75_TEX_FLAT, 0},
    {P75_KIND_STORAGE, P75_PART_WINDOW, -224.0f, -230.06f, 1.7f, 0.5f, 0.06f, 0.45f, 44, 62, 78, P75_TEX_FLAT, 0},
    {P75_KIND_FENCE, P75_PART_FENCE_SW, -243.0f, -248.0f, 0.75f, 7.0f, 0.05f, 0.75f, 110, 88, 58, P75_TEX_WOOD, 0},
    {P75_KIND_FENCE, P75_PART_FENCE_GATE, -232.0f, -248.0f, 0.75f, 2.0f, 0.05f, 0.75f, 52, 110, 80, P75_TEX_METAL, 0},
    {P75_KIND_FENCE, P75_PART_FENCE_SE, -222.5f, -248.0f, 0.75f, 7.5f, 0.05f, 0.75f, 110, 88, 58, P75_TEX_WOOD, 0},
    {P75_KIND_FENCE, P75_PART_FENCE_E, -215.0f, -241.975f, 0.75f, 0.05f, 5.975f, 0.75f, 110, 88, 58, P75_TEX_WOOD, 0},
    {P75_KIND_LAMP, P75_PART_LAMP_POST, -253.0f, -246.0f, 1.6f, 0.07f, 0.07f, 1.6f, 96, 100, 106, P75_TEX_METAL, 0},
    {P75_KIND_LAMP, P75_PART_LAMP_HEAD, -253.0f, -246.0f, 3.31f, 0.22f, 0.22f, 0.11f, 255, 238, 200, P75_TEX_FLAT, 1},
    {P75_KIND_LAMP, P75_PART_LAMP_POST, -217.0f, -224.0f, 1.6f, 0.07f, 0.07f, 1.6f, 96, 100, 106, P75_TEX_METAL, 0},
    {P75_KIND_LAMP, P75_PART_LAMP_HEAD, -217.0f, -224.0f, 3.31f, 0.22f, 0.22f, 0.11f, 255, 238, 200, P75_TEX_FLAT, 1},
};

// Host-Rueckruf (siehe Kopf). ctx wird unveraendert durchgereicht.
typedef int (*P75AddBoxFn)(void *ctx, float cx, float cy, float cz,
                           float hx, float hy, float hz,
                           int texId, int r, int g, int b, int glow);

struct P75Host {
    P75AddBoxFn addBox;
    void *ctx;
};

// Laufzustand: gebaute Box-Indizes je Tabelleneintrag (-1 =
// keine Box abgelehnt) plus ehrliche Zaehler fuer Test und
// Diagnose.
struct P75State {
    int built;
    int boxIdx[P75_BOX_COUNT];
    int builtBoxes;
};

static inline int p75BoxCount(void) {
    return P75_BOX_COUNT;
}

// Standort und Masse einer Tabellenbox lesen (1 = ok, 0 = falsch).
static inline int p75BoxDef(int idx, const P75Def **out) {
    if (idx < 0 || idx >= P75_BOX_COUNT) return 0;
    if (out == NULL) return 0;
    *out = &kP75Mosterei[idx];
    return 1;
}

// Zustand nullen (Box-Indizes zuruecksetzen).
static inline void p75Reset(P75State *st) {
    int i;
    if (st == NULL) return;
    st->built = 0;
    for (i = 0; i < P75_BOX_COUNT; i++) st->boxIdx[i] = -1;
    st->builtBoxes = 0;
}

// Alle 45 Mosterei-Boxen einmalig an den Host melden:
// genau ein addBox je Tabelleneintrag, keine
// Wandkollisionen, kein Tick. Rueckgabe ist die Zahl
// erfolgreich gebuchter Boxen (0 ohne Zustand oder Host).
// Der Host muss VOR dem Spieler-Block aufgerufen werden,
// damit die Boxen statisch im Grid landen.
static inline int p75Build(P75State *st, P75Host *host) {
    int i;
    int built = 0;
    if (st == NULL) return 0;
    p75Reset(st);
    if (host == NULL || host->addBox == NULL) return 0;
    for (i = 0; i < P75_BOX_COUNT; i++) {
        const P75Def *d = &kP75Mosterei[i];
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

#endif // GTA_PS2_GFX_MOSTEREI_P75_H
