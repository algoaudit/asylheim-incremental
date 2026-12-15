// Strassenleben fuer LAB-Vorhof, Ortskern-Zufahrt und B68
// (PS2 AAA Grafik-Pfeiler 19): helle Granit-Bordsteine an den
// echten Stichstrassen, 6 deutsche Verkehrs- und Wegweiser-
// schilder, 6 warme Schaufenster mit Markisen an den echten
// Geschaeften und 4 Hof-/Dorf-Sitzgruppen und Stromkaesten
// (Ursprung (0,0) = Hallenmittelpunkt, x Ost, y Nord; Haupt-
// tuer x = 0 an der Suedwand y = -8,15, Bulli (-6,5,-15,5),
// Torweg x [-1,8..1,8] y [-32..-22], Hauptstrasse y = -32).
// Reines C++98 (ee-g++ 3.2.3), kein Heap, kein STL, keine
// Laufzeit-Trig: nur eine const-Tabelle und Host-Rueckrufe.
//
// Budget (50-FPS-Garantie): genau 48 statische Boxen
// (P19_BOX_COUNT = 48), 0 neue Wandkollisionen. Der Boot-
// Hook laeuft im Weltaufbau VOR dem Spieler-Block, also
// landen alle Boxen im statischen Bereich (< playerCpuStart)
// im gta_far_render-Grid: 0 Laufzeit-CPU-Kosten pro Bild,
// kein Tick, keine Updates, keine neuen Texturen im VRAM.
//
// Bestandteile (48 Boxen):
//   Gruppe A (16): helle Granit-Bordsteine (TEX_STONE-Art
//     0, Farbe 196,190,174, hz = 0,09, cz = 0,045) exakt an
//     den Kanten der drei Stichstrassen OHNE Bestandskante:
//     Torweg/LAB-Zufahrt (x = -2,05 und +2,05, je 3 Segmente
//     y -28,15..-22,45; 0,45 m Abstand zur Nord-Gehwegplatte
//     der Hauptstrasse y [-29,8..-28,6]), Kirchenweg
//     (x = 38,8/41,2, je 3, y -42,25..-36,15; vor dem
//     Kirchplatz-Sockel y >= -44,2 und der Kirchwand -44),
//     Bahnhofsweg (x = 48,8/51,2, je 2, y -50,2..-42,8;
//     suedlich der Haeuser haus12/13-Suedwand y = -42,5,
//     vor dem Bahnhofsvorplatz y <= -52,3). Die Hauptstras-
//     sen-Bordsteine (y = -29,58/-34,42) aus buildVillage
//     bleiben unangetastet - hier liegt nichts darauf.
//   Gruppe B (12 = 6x2): Stahlpfosten (TEX_METAL 9, grau
//     120,124,128) mit farbiger Schildtafel (ebenfalls 9):
//     B1 gelber B68-Wegweiser OSNABRUECK (896,194), B2 gel-
//     ber B68-Wegweiser BRAMSCHE (882,190) beiderseits des
//     Knotens Im Rehhagen/B68 (HP-Namensschild bei (896,168)
//     bleibt 26 m entfernt frei), B3 Tempo 30 am LAB-Campus
//     (-4,6,-27,4; tuerkorridorfrei, Baum/Bank-Bestand mit
//     Abstand), B4 blaues P-Schild am LAB-Hof (15,9,-11,2;
//     oestlich der Halle, vor den HP-Besucherbuchten),
//     B5 Bahnuebergang-Vorsignal am Bahnhofsweg (59,-52,
//     Tafel quer zur Zufahrt), B6 gelber B68-Wegweiser am
//     B68/B218-Anschluss (718,-528). Jede Tafelmitte und
//     jede Tafelecke bleibt >= 4,2 m von jeder Fahrbahn-
//     mittelinie der 154 echten Segmente (kHesepeRoads)
//     UND der handgebauten Hauptstrasse entfernt.
//   Gruppe C (12 = 6x2): je Geschaeft eine leuchtende
//     Fensterfront (glow = 1, warmes Glas) UNTER den be-
//     stehenden Frontfenstern aus buildVillageBuilding
//     (Fensterzarge z 0,62..2,07, Glas 0,72..1,97; unsere
//     Front z 0,08..0,58) plus eine Markise (z 2,85..3,05)
//     ueber der 2,50-m-Tuer und den Schaufenstern, unter
//     Goldleiste/Schildband (Mitte z 3,9-4,6). Fronten: Nahversorger
//     markt (8,-40), Bank (-19,-40), Baumarkt (-5,5,-40,5,
//     Ostsegment - kein Wandbild dort), Tankstelle
//     (20,-25,1, unter dem Vordach z ab 2,85), Sonderpos-
//     ten B68 (1020,300, suedliche Gewerbefront y = 272,5,
//     Bus-Haltestelle bei (1024,260) bleibt frei), Bahn-
//     hof-Kiosk bahnhof (50,-58, Ostsegment; Wartehaus-
//     chen-Pfosten (49,5,-54,6) bleibt frei). Keine Front
//     betritt eine Tuerluecke (Gebaeude-Tueren sitzen bei
//     der Gebaeudemitte, Fronten auf einem Frontsegment).
//   Gruppe D (8 = 4x2): zwei graue Stromverteilerkaesten
//     (Korpus + Deckel, TEX_METAL) westlich im LAB-Hof
//     (-17,2,-9,8; abseits von Schranke/Kegel/Hecke) und am
//     Kirchenweg (45,6,-43,4; zwischen Kirchwand und
//     haus12-Suedwand) sowie zwei Sitzgruppen (Tischblock
//     + Bankblock, TEX_WOOD): LAB-Osthof (18,2,-9,6/-11,05;
//     keine HP-Parklinie, keine Besucherbuchten-Beruehrung)
//     und Kirchplatz-Ost (45,7,-44,3/-45,75; oestlich der
//     Kirche, westlich des Bahnhofswegs).
//
// Freiraum-Garantien (der _test prueft sie exakt nach):
// keine Box betritt den LAB-Tuerkorridor x [-2..2] von der
// Halle (y = -8,15) bis zum Tor (y = -14,5), keine Boxen-
// mitte liegt in der Bulli-Flaeche x [-8,9..-4,1],
// y [-16,5..-14,5] (plus 0,5 m Rand fuer erhoehte Boxen),
// jede Schildtafel (Mitte und Ecken) haelt >= 4,2 m zu
// allen 154 echten Wegsegmenten und zur Hauptstrasse,
// Fronten/Markisen sind 3D-disjunkt zu allen Bestand-
// Frontboxen (Zarge/Glas/Sockel/Vordach/Schildband) und
// zu allen Gebaeude-Grundrissen der Dorfwelt.
//
// Host-Vertrag wie bei gta_ps2_gfx_guardrails_posts.h:
// addBox meldet eine achsparallele Box (Mitte cx,cy,cz,
// Halbmase hx,hy,hz, Textur texId wie TEX_* in main_ps2.cpp,
// reine Farbe r,g,b, glow 1 = Leuchtflaeche) und gibt den
// stabilen Box-Index zurueck oder -1. Empfohlener Adapter:
// appendCpuBox plus texTop/texSide/glow setzen. Alle
// 48 Boxen sind achsparallele Literale (0 Laufzeit-Trig).
#ifndef GTA_PS2_GFX_STREETLIFE_P19_H
#define GTA_PS2_GFX_STREETLIFE_P19_H

#include <stddef.h>

#define P19_BOX_COUNT 48
#define P19_CURB_BOXES 16
#define P19_SIGN_BOXES 12
#define P19_SHOP_BOXES 12
#define P19_YARD_BOXES 8

// Arten der Tabelle (nur Doku, Zaehlung und Vorschau).
#define P19_KIND_CURB 0
#define P19_KIND_SIGN 1
#define P19_KIND_SHOP 2
#define P19_KIND_YARD 3

// Teile je Art (part-Feld der Tabelle).
#define P19_PART_CURB 0       // Bordstein-Segment: einzige Bauart
#define P19_PART_SIGN_POST 0  // Schild: Stahlpfosten
#define P19_PART_SIGN_PLATE 1 // Schild: farbige Tafel
#define P19_PART_SHOP_WIN 0   // Geschaeft: leuchtende Fensterfront
#define P19_PART_SHOP_AWN 1   // Geschaeft: Markise darueber
#define P19_PART_BOX_BODY 0   // Stromkasten: Korpus
#define P19_PART_BOX_LID 1    // Stromkasten: Deckplatte
#define P19_PART_TABLE 0      // Sitzgruppe: Tischblock
#define P19_PART_BENCH 1      // Sitzgruppe: Bankblock

// Texturen wie TEX_* in main_ps2.cpp (0 Stein, 3 Holz, 9 Metall).
#define P19_TEX_STONE 0
#define P19_TEX_WOOD 3
#define P19_TEX_METAL 9
#define P19_TEX_FLAT (-1)

struct P19Def {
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

// Die 48 Strassenleben-Boxen in Baufolge (Meter, Ursprung
// Hallenmitte). Der _test vergleicht diese Tabelle
// zeilengenau mit dem Kompilat.
static const P19Def kP19Streetlife[P19_BOX_COUNT] = {
    // Gruppe A: Torweg/LAB-Zufahrt West (x=-2,05), hz=0,09
    {P19_KIND_CURB, P19_PART_CURB, -2.05f, -23.3f, 0.045f, 0.16f, 0.85f, 0.09f, 196, 190, 174, 0, 0},
    {P19_KIND_CURB, P19_PART_CURB, -2.05f, -25.3f, 0.045f, 0.16f, 0.85f, 0.09f, 196, 190, 174, 0, 0},
    {P19_KIND_CURB, P19_PART_CURB, -2.05f, -27.3f, 0.045f, 0.16f, 0.85f, 0.09f, 196, 190, 174, 0, 0},
    // Gruppe A: Torweg/LAB-Zufahrt Ost (x=+2,05)
    {P19_KIND_CURB, P19_PART_CURB, 2.05f, -23.3f, 0.045f, 0.16f, 0.85f, 0.09f, 196, 190, 174, 0, 0},
    {P19_KIND_CURB, P19_PART_CURB, 2.05f, -25.3f, 0.045f, 0.16f, 0.85f, 0.09f, 196, 190, 174, 0, 0},
    {P19_KIND_CURB, P19_PART_CURB, 2.05f, -27.3f, 0.045f, 0.16f, 0.85f, 0.09f, 196, 190, 174, 0, 0},
    // Gruppe A: Kirchenweg West (x=38,8)
    {P19_KIND_CURB, P19_PART_CURB, 38.8f, -37.1f, 0.045f, 0.16f, 0.95f, 0.09f, 196, 190, 174, 0, 0},
    {P19_KIND_CURB, P19_PART_CURB, 38.8f, -39.2f, 0.045f, 0.16f, 0.95f, 0.09f, 196, 190, 174, 0, 0},
    {P19_KIND_CURB, P19_PART_CURB, 38.8f, -41.3f, 0.045f, 0.16f, 0.95f, 0.09f, 196, 190, 174, 0, 0},
    // Gruppe A: Kirchenweg Ost (x=41,2)
    {P19_KIND_CURB, P19_PART_CURB, 41.2f, -37.1f, 0.045f, 0.16f, 0.95f, 0.09f, 196, 190, 174, 0, 0},
    {P19_KIND_CURB, P19_PART_CURB, 41.2f, -39.2f, 0.045f, 0.16f, 0.95f, 0.09f, 196, 190, 174, 0, 0},
    {P19_KIND_CURB, P19_PART_CURB, 41.2f, -41.3f, 0.045f, 0.16f, 0.95f, 0.09f, 196, 190, 174, 0, 0},
    // Gruppe A: Bahnhofsweg West (x=48,8)
    {P19_KIND_CURB, P19_PART_CURB, 48.8f, -44.5f, 0.045f, 0.16f, 1.7f, 0.09f, 196, 190, 174, 0, 0},
    {P19_KIND_CURB, P19_PART_CURB, 48.8f, -48.5f, 0.045f, 0.16f, 1.7f, 0.09f, 196, 190, 174, 0, 0},
    // Gruppe A: Bahnhofsweg Ost (x=51,2)
    {P19_KIND_CURB, P19_PART_CURB, 51.2f, -44.5f, 0.045f, 0.16f, 1.7f, 0.09f, 196, 190, 174, 0, 0},
    {P19_KIND_CURB, P19_PART_CURB, 51.2f, -48.5f, 0.045f, 0.16f, 1.7f, 0.09f, 196, 190, 174, 0, 0},
    // Gruppe B: B1 B68-Wegweiser OSNABRUECK (896,194), gelb
    {P19_KIND_SIGN, P19_PART_SIGN_POST, 896.0f, 194.0f, 1.10f, 0.06f, 0.06f, 1.10f, 120, 124, 128, 9, 0},
    {P19_KIND_SIGN, P19_PART_SIGN_PLATE, 896.0f, 194.0f, 1.65f, 0.90f, 0.05f, 0.45f, 240, 200, 40, 9, 0},
    // Gruppe B: B2 B68-Wegweiser BRAMSCHE (882,190), gelb
    {P19_KIND_SIGN, P19_PART_SIGN_POST, 882.0f, 190.0f, 1.10f, 0.06f, 0.06f, 1.10f, 120, 124, 128, 9, 0},
    {P19_KIND_SIGN, P19_PART_SIGN_PLATE, 882.0f, 190.0f, 1.65f, 0.90f, 0.05f, 0.45f, 240, 200, 40, 9, 0},
    // Gruppe B: B3 Tempo 30 LAB-Campus (-5,2,-27,4), weiss
    {P19_KIND_SIGN, P19_PART_SIGN_POST, -5.2f, -27.4f, 1.10f, 0.06f, 0.06f, 1.10f, 120, 124, 128, 9, 0},
    {P19_KIND_SIGN, P19_PART_SIGN_PLATE, -5.2f, -27.4f, 1.55f, 0.55f, 0.05f, 0.55f, 235, 235, 230, 9, 0},
    // Gruppe B: B4 P-Parkplatz LAB-Hof (15,9,-11,2), blau
    {P19_KIND_SIGN, P19_PART_SIGN_POST, 15.9f, -11.2f, 1.10f, 0.06f, 0.06f, 1.10f, 120, 124, 128, 9, 0},
    {P19_KIND_SIGN, P19_PART_SIGN_PLATE, 15.9f, -11.2f, 1.60f, 0.50f, 0.05f, 0.50f, 30, 90, 200, 9, 0},
    // Gruppe B: B5 Bahnuebergang-Vorsignal (59,-52), Tafel quer
    {P19_KIND_SIGN, P19_PART_SIGN_POST, 59.0f, -52.0f, 1.10f, 0.06f, 0.06f, 1.10f, 120, 124, 128, 9, 0},
    {P19_KIND_SIGN, P19_PART_SIGN_PLATE, 59.0f, -52.0f, 1.65f, 0.05f, 0.90f, 0.45f, 232, 232, 226, 9, 0},
    // Gruppe B: B6 B68-Wegweiser Anschluss (718,-528), gelb
    {P19_KIND_SIGN, P19_PART_SIGN_POST, 718.0f, -528.0f, 1.10f, 0.06f, 0.06f, 1.10f, 120, 124, 128, 9, 0},
    {P19_KIND_SIGN, P19_PART_SIGN_PLATE, 718.0f, -528.0f, 1.65f, 0.90f, 0.05f, 0.45f, 240, 200, 40, 9, 0},
    // Gruppe C: Nahversorger markt (8,-40), Westsegment Nord
    {P19_KIND_SHOP, P19_PART_SHOP_WIN, 4.55f, -36.17f, 0.33f, 1.75f, 0.05f, 0.25f, 255, 196, 105, -1, 1},
    {P19_KIND_SHOP, P19_PART_SHOP_AWN, 4.55f, -35.98f, 2.95f, 1.95f, 0.45f, 0.10f, 52, 120, 62, -1, 0},
    // Gruppe C: Bank (-19,-40), Westsegment Nord
    {P19_KIND_SHOP, P19_PART_SHOP_WIN, -22.45f, -36.17f, 0.33f, 1.75f, 0.05f, 0.25f, 255, 206, 120, -1, 1},
    {P19_KIND_SHOP, P19_PART_SHOP_AWN, -22.45f, -35.98f, 2.95f, 1.95f, 0.45f, 0.10f, 150, 120, 60, -1, 0},
    // Gruppe C: Baumarkt (-5,5,-40,5), Ostsegment Nord
    {P19_KIND_SHOP, P19_PART_SHOP_WIN, -1.8f, -36.17f, 0.33f, 2.0f, 0.05f, 0.25f, 255, 196, 105, -1, 1},
    {P19_KIND_SHOP, P19_PART_SHOP_AWN, -1.8f, -35.98f, 2.95f, 2.2f, 0.45f, 0.10f, 150, 60, 45, -1, 0},
    // Gruppe C: Tankstelle (20,-25,1), Westsegment Sued
    {P19_KIND_SHOP, P19_PART_SHOP_WIN, 17.05f, -28.43f, 0.33f, 1.25f, 0.05f, 0.25f, 255, 214, 140, -1, 1},
    {P19_KIND_SHOP, P19_PART_SHOP_AWN, 17.05f, -28.62f, 2.95f, 1.45f, 0.45f, 0.10f, 200, 110, 30, -1, 0},
    // Gruppe C: Sonderposten B68 (1020,300), Suedfront y=272,5
    {P19_KIND_SHOP, P19_PART_SHOP_WIN, 1000.0f, 272.17f, 0.33f, 3.0f, 0.05f, 0.25f, 255, 196, 105, -1, 1},
    {P19_KIND_SHOP, P19_PART_SHOP_AWN, 1000.0f, 271.98f, 2.95f, 3.4f, 0.45f, 0.10f, 170, 60, 60, -1, 0},
    // Gruppe C: Bahnhof-Kiosk bahnhof (50,-58), Ostsegment Nord
    {P19_KIND_SHOP, P19_PART_SHOP_WIN, 52.95f, -54.67f, 0.33f, 1.25f, 0.05f, 0.25f, 255, 206, 120, -1, 1},
    {P19_KIND_SHOP, P19_PART_SHOP_AWN, 52.95f, -54.48f, 2.95f, 1.45f, 0.45f, 0.10f, 120, 110, 90, -1, 0},
    // Gruppe D: Stromkasten LAB-West (-17,2,-9,8)
    {P19_KIND_YARD, P19_PART_BOX_BODY, -17.2f, -9.8f, 0.55f, 0.45f, 0.35f, 0.55f, 150, 155, 150, 9, 0},
    {P19_KIND_YARD, P19_PART_BOX_LID, -17.2f, -9.8f, 1.14f, 0.52f, 0.42f, 0.06f, 110, 115, 110, 9, 0},
    // Gruppe D: Stromkasten Kirchenweg (45,6,-43,4)
    {P19_KIND_YARD, P19_PART_BOX_BODY, 45.6f, -43.4f, 0.55f, 0.45f, 0.35f, 0.55f, 150, 155, 150, 9, 0},
    {P19_KIND_YARD, P19_PART_BOX_LID, 45.6f, -43.4f, 1.14f, 0.52f, 0.42f, 0.06f, 110, 115, 110, 9, 0},
    // Gruppe D: Sitzgruppe LAB-Osthof (18,2,-9,6/-11,05)
    {P19_KIND_YARD, P19_PART_TABLE, 18.2f, -9.6f, 0.36f, 0.75f, 0.45f, 0.36f, 140, 110, 70, 3, 0},
    {P19_KIND_YARD, P19_PART_BENCH, 18.2f, -11.05f, 0.22f, 0.9f, 0.28f, 0.22f, 110, 84, 50, 3, 0},
    // Gruppe D: Sitzgruppe Kirchplatz-Ost (45,7,-44,3/-45,75)
    {P19_KIND_YARD, P19_PART_TABLE, 45.7f, -44.3f, 0.36f, 0.75f, 0.45f, 0.36f, 140, 110, 70, 3, 0},
    {P19_KIND_YARD, P19_PART_BENCH, 45.7f, -45.75f, 0.22f, 0.9f, 0.28f, 0.22f, 110, 84, 50, 3, 0},
};

// Host-Rueckruf (siehe Kopf). ctx wird unveraendert durchgereicht.
typedef int (*P19AddBoxFn)(void *ctx, float cx, float cy, float cz,
                           float hx, float hy, float hz,
                           int texId, int r, int g, int b, int glow);

struct P19Host {
    P19AddBoxFn addBox;
    void *ctx;
};

// Laufzustand: gebaute Box-Indizes je Tabelleneintrag (-1 =
// keine Box abgelehnt) plus ehrliche Zaehler fuer Test und
// Diagnose.
struct P19State {
    int built;
    int boxIdx[P19_BOX_COUNT];
    int builtBoxes;
};

static inline int p19BoxCount(void) {
    return P19_BOX_COUNT;
}

// Standort und Masse einer Tabellenbox lesen (1 = ok, 0 = falsch).
static inline int p19BoxDef(int idx, const P19Def **out) {
    if (idx < 0 || idx >= P19_BOX_COUNT) return 0;
    if (out == NULL) return 0;
    *out = &kP19Streetlife[idx];
    return 1;
}

// Zustand nullen (Box-Indizes zuruecksetzen).
static inline void p19Reset(P19State *st) {
    int i;
    if (st == NULL) return;
    st->built = 0;
    for (i = 0; i < P19_BOX_COUNT; i++) st->boxIdx[i] = -1;
    st->builtBoxes = 0;
}

// Alle 48 Strassenleben-Boxen einmalig an den Host melden:
// genau ein addBox je Tabelleneintrag, keine Wand-
// kollisionen, kein Tick. Rueckgabe ist die Zahl
// erfolgreich gebuchter Boxen (0 ohne Zustand oder Host).
// Der Host muss VOR dem Spieler-Block aufgerufen werden,
// damit die Boxen statisch im Grid landen.
static inline int p19Build(P19State *st, P19Host *host) {
    int i;
    int built = 0;
    if (st == NULL) return 0;
    p19Reset(st);
    if (host == NULL || host->addBox == NULL) return 0;
    for (i = 0; i < P19_BOX_COUNT; i++) {
        const P19Def *d = &kP19Streetlife[i];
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

#endif // GTA_PS2_GFX_STREETLIFE_P19_H
