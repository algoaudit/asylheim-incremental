// PS2 AAA Grafik-Pfeiler 17 fuer Bramsche-Hesepe (1600 m x 1600 m,
// Ursprung (0,0) = LAB-Hallenmitte, x Ost, y Nord): Niedersachsen-
// Dorfcharme mit vier gelben deutschen Ortseingangsschildern
// HESEPE / STADT BRAMSCHE, dem Dorfbrunnen am Kirchplatz bei der
// St.-Martin-Kirche, sieben roten und gelben Geranien-Blumenkaesten
// und zwei deutschen Post- und Paket-Punkten.
//
//   Gruppe A (16 Boxen = 4 Schilder x 4): je Schild 2 graue
//     Stahlpfosten (TEX_METAL) plus gelbe Tafel (246,206,36) plus
//     schwarzer Rahmenbalken (32,34,38) oben auf der Tafel. Die
//     Schilder stehen an den echten Zufahrten aus
//     hesepe_real_data.h: S1 B68-Nord-Einfahrt (888,120) an der
//     B68-Achse (Typ 0), S2 B68-Sued-Einfahrt (733,-495) an der
//     B68/B218-Anschlussstelle (730,-540), S3 Im-Rehhagen-
//     Einmuendung (8,-70) am LAB-Ring (Typ 7) / Rehhagen-Achse
//     (Typ 4) suedlich der Halle und S4 Bahnhofstrasse Ost
//     (1165,-445) am Bahnuebergang Ostland (1147,-457).
//   Gruppe B (6 Boxen): Dorfbrunnen am Kirchplatz suedlich der
//     St.-Martin-Kirche (Kirche aus gta_hesepe_landmarks.h steht
//     bei (1062,-175)): kreuzfoermiges Sandstein-Becken aus zwei
//     sich kreuzenden Boxen (TEX_STONE) plus blau schimmernde
//     Wasserflaeche (58,138,186) plus mittlere Brunnensaeule plus
//     Bronze-Kugelspitze plus kleiner Wasserstrahl-Akzent (glow).
//   Gruppe C (14 Boxen = 7 Kaesten x 2): je Kasten ein dunkler
//     Trog plus eine farbige Bluetenkrone (Geranien Rot/Gelb im
//     Wechsel). Drei Kaesten an der sonnigen LAB-Hallen-/
//     Suedfassade (y = -9,35, links und rechts vom Eingang; die
//     Tuerachse x = 0 bleibt mit 2,7 m je Seite frei) und vier an
//     Hesepe-Dorfhaeusern im Ortskern (Kirchplatz, Markt,
//     Hauptstrasse, Bahnhofstrasse).
//   Gruppe D (8 Boxen = 2 Punkte x 4): gelber Briefkasten
//     (246,204,24) auf Pfosten am Nahversorger Markt (1020,300)
//     im Dorfzentrum plus kleine gelb-graue DHL-Paketstation am
//     Bahnhof Hesepe (838,-532), westlich und suedlich der
//     Station (860,-515) und abseits von Bahnsteig- und
//     Strassenmitte.
//
// Alle Winkel und Lagen sind Literale; das Modul braucht zur
// Bauzeit keine Trigonometrie und enthaelt nirgends eine
// Laufzeit-Winkelfunktion. Reines C++98 (ee-g++ 3.2.3), kein Heap,
// kein STL: nur eine feste Tabelle und ein Host-Rueckruf wie bei
// gta_ps2_gfx_courtyard_props.h. Eine Wand-Kollision meldet dieses
// Modul nie (0 Kollisionen): alle Boxen sind reine Sicht-Props.
//
// BOXBUDGET (50-FPS-Garantie): genau 44 statische Boxen (Deckel
// 44), beim Weltaufbau VOR dem Spieler-Block gebaut, damit sie im
// gta_far_render-Spatial-Grid landen und bis 450 m sauber
// gecullt werden. Danach 0 Aufwand je Bild (kein Tick).
//
// 1:1-Proportionen (wt-176, Referenz Spieler 1,75 m):
// Ortsschilder: Pfosten 0..3,15 m, Tafel 2,25..3,15 m,
// Rahmenbalken 3,15..3,27 m. Dorfbrunnen: Becken
// 0..0,85 m hoch und 6,0 m im Kreuz, Saeule bis 2,45 m,
// Kugel 2,45..3,05 m, Strahl 3,05..3,75 m. Briefkasten:
// Einwurfschlitz Mitte 1,35 m. DHL-Station: gesamt
// 0..2,25 m (Korpus bis 2,05 m, Dachkappe bis 2,25 m).
//
// PORT AKTIVE LINIE 3dc39e2 (Paket B, wt-145): Tabelle und Bauart
// 1:1 aus wt-140 uebernommen (OSM-Rahmen wie die 3dc39e2-Dressing-
// Module). Zusaetzlich gegen die gebaute Geometrie von 3dc39e2
// geprueft (_test): die drei LAB-Blumenkaesten an der Suedfassade
// (y = -9,35) bleiben 2,7 m je Seite von der Tuerachse x = 0 frei
// (Torweg x = +-1,8; Tuerfluegel schwenken nach innen), der
// Bulli-Start (-6,5,-15,5) und der Parkplatz (x -26..-14) bleiben
// frei, Schild S3 (8,-70) haelt Abstand zur Rueckgasse (y = -53,8)
// und zum Gleisbett (y = -60,5, x 38..62). Host-Pool der aktiven
// Linie ist cpuBoxes[MAX_CPU_BOXES] (24576); die Wache steht im
// Adapter, nicht hier.
//
// Freiraum-Garantien (der _test prueft sie exakt nach): alle 44
// Mitten sind mindestens 5,85 m und alle Box-Ecken mindestens
// 5,10 m von jeder der 154 Strassen-Mittellinien aus
// hesepe_real_data.h entfernt (Ortsschilder-Mitten mindestens
// 5,97 m); die LAB-Tuer bleibt 2,7 m je Seite frei, kein
// Fussabdruck liegt im Bulli-Parkrechteck um (-6,5,-15,5) und
// jedes Schild ist mindestens 53 m vom LAB-Tor (0,-22) entfernt.
//
// Host-Vertrag wie bei gta_ps2_gfx_courtyard_props.h: addBox
// meldet eine achsparallele Box (Mitte cx,cy,cz, Halbmase
// hx,hy,hz, reine Farbe r,g,b, Textur texId mit -1 = flach bzw.
// 9 = TEX_METAL und 0 = TEX_STONE wie in main_ps2.cpp, glow 1 =
// Leuchtflaeche) und gibt den stabilen Box-Index zurueck oder -1.
// Empfohlener Adapter: appendCpuBox mit Einheitsachsen plus
// texTop/texSide/glow setzen.
#ifndef GTA_PS2_GFX_VILLAGE_CHARM_H
#define GTA_PS2_GFX_VILLAGE_CHARM_H

#include <stddef.h>

#define VC_BOX_COUNT 44
#define VC_MAX_BOXES 44
#define VC_SIGN_COUNT 4
#define VC_FLOWER_COUNT 7
#define VC_POST_COUNT 2

// Gruppen der Tabelle (nur Doku, Zaehlung und Vorschau).
#define VC_KIND_SIGN 0
#define VC_KIND_FOUNTAIN 1
#define VC_KIND_FLOWER 2
#define VC_KIND_POST 3

// Teile je Gruppe (part-Feld der Tabelle).
#define VC_PART_SIGN_POST_L 0   // Schild: Stahlpfosten links
#define VC_PART_SIGN_POST_R 1   // Schild: Stahlpfosten rechts
#define VC_PART_SIGN_PANEL 2    // Schild: gelbe Tafel
#define VC_PART_SIGN_FRAME 3    // Schild: schwarzer Rahmenbalken
#define VC_PART_FOUNT_BASIN_A 0 // Brunnen: Becken laengs (Kreuzarm 1)
#define VC_PART_FOUNT_BASIN_B 1 // Brunnen: Becken quer (Kreuzarm 2)
#define VC_PART_FOUNT_WATER 2   // Brunnen: Wasserflaeche
#define VC_PART_FOUNT_COLUMN 3  // Brunnen: Mittelsaeule
#define VC_PART_FOUNT_BALL 4    // Brunnen: Bronze-Kugelspitze
#define VC_PART_FOUNT_JET 5     // Brunnen: Wasserstrahl-Akzent
#define VC_PART_FLOWER_TROUGH 0 // Kasten: dunkler Trog
#define VC_PART_FLOWER_CROWN 1  // Kasten: Bluetenkrone
#define VC_PART_POST_BASE 0     // Post-Punkt: Sockel bzw. Pfosten
#define VC_PART_POST_BODY 1     // Post-Punkt: gelber Koerper
#define VC_PART_POST_TOP 2      // Post-Punkt: Deckel bzw. Klappe
#define VC_PART_POST_FACE 3     // Post-Punkt: Schlitz bzw. Tuer

// Texturen wie in main_ps2.cpp (-1 = reine Farbe).
#define VC_TEX_FLAT (-1)
#define VC_TEX_STONE 0
#define VC_TEX_METAL 9

struct VcDef {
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

// Die 44 Dorfcharme-Boxen in Baufolge (Meter, Ursprung Hallenmitte).
// Jede Gruppe haelt ihre Bauart-Reihenfolge ein; der _test
// vergleicht diese Tabelle zeilengenau mit dem Kompilat.
static const VcDef kVcProps[VC_BOX_COUNT] = {
    // Schild S1 B68-Nord (888,120): Pfosten, Tafel, Rahmen
    {VC_KIND_SIGN, VC_PART_SIGN_POST_L, 886.75f, 120.00f, 1.575f, 0.09f, 0.09f, 1.575f, 150, 156, 164, VC_TEX_METAL, 0},
    {VC_KIND_SIGN, VC_PART_SIGN_POST_R, 889.25f, 120.00f, 1.575f, 0.09f, 0.09f, 1.575f, 150, 156, 164, VC_TEX_METAL, 0},
    {VC_KIND_SIGN, VC_PART_SIGN_PANEL, 888.00f, 120.00f, 2.700f, 1.60f, 0.06f, 0.450f, 246, 206, 36, VC_TEX_FLAT, 0},
    {VC_KIND_SIGN, VC_PART_SIGN_FRAME, 888.00f, 120.00f, 3.210f, 1.60f, 0.09f, 0.060f, 32, 34, 38, VC_TEX_FLAT, 0},
    // Schild S2 B68-Sued (733,-495): gleiche Bauart
    {VC_KIND_SIGN, VC_PART_SIGN_POST_L, 731.75f, -495.00f, 1.575f, 0.09f, 0.09f, 1.575f, 150, 156, 164, VC_TEX_METAL, 0},
    {VC_KIND_SIGN, VC_PART_SIGN_POST_R, 734.25f, -495.00f, 1.575f, 0.09f, 0.09f, 1.575f, 150, 156, 164, VC_TEX_METAL, 0},
    {VC_KIND_SIGN, VC_PART_SIGN_PANEL, 733.00f, -495.00f, 2.700f, 1.60f, 0.06f, 0.450f, 246, 206, 36, VC_TEX_FLAT, 0},
    {VC_KIND_SIGN, VC_PART_SIGN_FRAME, 733.00f, -495.00f, 3.210f, 1.60f, 0.09f, 0.060f, 32, 34, 38, VC_TEX_FLAT, 0},
    // Schild S3 Im Rehhagen (8,-70): Tafel quer zur Ost-West-Achse
    {VC_KIND_SIGN, VC_PART_SIGN_POST_L, 8.00f, -71.25f, 1.575f, 0.09f, 0.09f, 1.575f, 150, 156, 164, VC_TEX_METAL, 0},
    {VC_KIND_SIGN, VC_PART_SIGN_POST_R, 8.00f, -68.75f, 1.575f, 0.09f, 0.09f, 1.575f, 150, 156, 164, VC_TEX_METAL, 0},
    {VC_KIND_SIGN, VC_PART_SIGN_PANEL, 8.00f, -70.00f, 2.700f, 0.06f, 1.60f, 0.450f, 246, 206, 36, VC_TEX_FLAT, 0},
    {VC_KIND_SIGN, VC_PART_SIGN_FRAME, 8.00f, -70.00f, 3.210f, 0.09f, 1.60f, 0.060f, 32, 34, 38, VC_TEX_FLAT, 0},
    // Schild S4 Bahnhofstrasse Ost (1165,-445): gleiche Bauart
    {VC_KIND_SIGN, VC_PART_SIGN_POST_L, 1165.00f, -446.25f, 1.575f, 0.09f, 0.09f, 1.575f, 150, 156, 164, VC_TEX_METAL, 0},
    {VC_KIND_SIGN, VC_PART_SIGN_POST_R, 1165.00f, -443.75f, 1.575f, 0.09f, 0.09f, 1.575f, 150, 156, 164, VC_TEX_METAL, 0},
    {VC_KIND_SIGN, VC_PART_SIGN_PANEL, 1165.00f, -445.00f, 2.700f, 0.06f, 1.60f, 0.450f, 246, 206, 36, VC_TEX_FLAT, 0},
    {VC_KIND_SIGN, VC_PART_SIGN_FRAME, 1165.00f, -445.00f, 3.210f, 0.09f, 1.60f, 0.060f, 32, 34, 38, VC_TEX_FLAT, 0},
    // Dorfbrunnen (1045,-196): Kreuzbecken, Wasser, Saeule, Kugel, Strahl
    {VC_KIND_FOUNTAIN, VC_PART_FOUNT_BASIN_A, 1045.00f, -196.00f, 0.425f, 3.00f, 1.60f, 0.425f, 198, 182, 158, VC_TEX_STONE, 0},
    {VC_KIND_FOUNTAIN, VC_PART_FOUNT_BASIN_B, 1045.00f, -196.00f, 0.425f, 1.60f, 3.00f, 0.425f, 198, 182, 158, VC_TEX_STONE, 0},
    {VC_KIND_FOUNTAIN, VC_PART_FOUNT_WATER, 1045.00f, -196.00f, 0.750f, 2.35f, 2.35f, 0.050f, 58, 138, 186, VC_TEX_FLAT, 0},
    {VC_KIND_FOUNTAIN, VC_PART_FOUNT_COLUMN, 1045.00f, -196.00f, 1.575f, 0.38f, 0.38f, 0.875f, 172, 158, 134, VC_TEX_STONE, 0},
    {VC_KIND_FOUNTAIN, VC_PART_FOUNT_BALL, 1045.00f, -196.00f, 2.750f, 0.30f, 0.30f, 0.300f, 150, 105, 55, VC_TEX_FLAT, 0},
    {VC_KIND_FOUNTAIN, VC_PART_FOUNT_JET, 1045.00f, -196.00f, 3.400f, 0.13f, 0.13f, 0.350f, 150, 205, 235, VC_TEX_FLAT, 1},
    // Blumenkaesten LAB-Suedfassade: Trog dunkel, Krone Rot/Gelb
    {VC_KIND_FLOWER, VC_PART_FLOWER_TROUGH, -5.80f, -9.35f, 0.28f, 0.90f, 0.32f, 0.28f, 48, 40, 34, VC_TEX_FLAT, 0},
    {VC_KIND_FLOWER, VC_PART_FLOWER_CROWN, -5.80f, -9.35f, 0.72f, 0.80f, 0.26f, 0.18f, 214, 64, 54, VC_TEX_FLAT, 0},
    {VC_KIND_FLOWER, VC_PART_FLOWER_TROUGH, -3.60f, -9.35f, 0.28f, 0.90f, 0.32f, 0.28f, 48, 40, 34, VC_TEX_FLAT, 0},
    {VC_KIND_FLOWER, VC_PART_FLOWER_CROWN, -3.60f, -9.35f, 0.72f, 0.80f, 0.26f, 0.18f, 242, 198, 64, VC_TEX_FLAT, 0},
    {VC_KIND_FLOWER, VC_PART_FLOWER_TROUGH, 3.60f, -9.35f, 0.28f, 0.90f, 0.32f, 0.28f, 48, 40, 34, VC_TEX_FLAT, 0},
    {VC_KIND_FLOWER, VC_PART_FLOWER_CROWN, 3.60f, -9.35f, 0.72f, 0.80f, 0.26f, 0.18f, 214, 64, 54, VC_TEX_FLAT, 0},
    // Blumenkaesten Dorfhaeuser: Kirchplatz, Markt, Hauptstr., Bahnhof
    {VC_KIND_FLOWER, VC_PART_FLOWER_TROUGH, 1038.00f, -190.00f, 0.28f, 0.90f, 0.32f, 0.28f, 48, 40, 34, VC_TEX_FLAT, 0},
    {VC_KIND_FLOWER, VC_PART_FLOWER_CROWN, 1038.00f, -190.00f, 0.72f, 0.80f, 0.26f, 0.18f, 242, 198, 64, VC_TEX_FLAT, 0},
    {VC_KIND_FLOWER, VC_PART_FLOWER_TROUGH, 1010.00f, 290.00f, 0.28f, 0.90f, 0.32f, 0.28f, 48, 40, 34, VC_TEX_FLAT, 0},
    {VC_KIND_FLOWER, VC_PART_FLOWER_CROWN, 1010.00f, 290.00f, 0.72f, 0.80f, 0.26f, 0.18f, 214, 64, 54, VC_TEX_FLAT, 0},
    {VC_KIND_FLOWER, VC_PART_FLOWER_TROUGH, 958.00f, -270.00f, 0.28f, 0.90f, 0.32f, 0.28f, 48, 40, 34, VC_TEX_FLAT, 0},
    {VC_KIND_FLOWER, VC_PART_FLOWER_CROWN, 958.00f, -270.00f, 0.72f, 0.80f, 0.26f, 0.18f, 242, 198, 64, VC_TEX_FLAT, 0},
    {VC_KIND_FLOWER, VC_PART_FLOWER_TROUGH, 1098.00f, -418.00f, 0.28f, 0.90f, 0.32f, 0.28f, 48, 40, 34, VC_TEX_FLAT, 0},
    {VC_KIND_FLOWER, VC_PART_FLOWER_CROWN, 1098.00f, -418.00f, 0.72f, 0.80f, 0.26f, 0.18f, 214, 64, 54, VC_TEX_FLAT, 0},
    // Briefkasten am Markt (1032,287): Pfosten, Korpus gelb, Deckel, Schlitz
    {VC_KIND_POST, VC_PART_POST_BASE, 1032.00f, 287.00f, 0.28f, 0.09f, 0.09f, 0.28f, 40, 42, 46, VC_TEX_FLAT, 0},
    {VC_KIND_POST, VC_PART_POST_BODY, 1032.00f, 287.00f, 0.95f, 0.42f, 0.30f, 0.45f, 246, 204, 24, VC_TEX_FLAT, 0},
    {VC_KIND_POST, VC_PART_POST_TOP, 1032.00f, 287.00f, 1.44f, 0.46f, 0.34f, 0.08f, 32, 34, 38, VC_TEX_FLAT, 0},
    {VC_KIND_POST, VC_PART_POST_FACE, 1032.00f, 286.69f, 1.350f, 0.30f, 0.03f, 0.10f, 32, 34, 38, VC_TEX_FLAT, 0},
    // DHL-Paketstation (838,-532): Sockel, Korpus gelb, Tuer grau, Dach dunkel
    {VC_KIND_POST, VC_PART_POST_BASE, 838.00f, -532.00f, 0.060f, 1.25f, 0.65f, 0.060f, 90, 92, 96, VC_TEX_FLAT, 0},
    {VC_KIND_POST, VC_PART_POST_BODY, 838.00f, -532.00f, 1.085f, 1.15f, 0.55f, 0.965f, 250, 200, 30, VC_TEX_FLAT, 0},
    {VC_KIND_POST, VC_PART_POST_FACE, 838.00f, -532.57f, 1.100f, 0.85f, 0.04f, 0.850f, 140, 144, 148, VC_TEX_FLAT, 0},
    {VC_KIND_POST, VC_PART_POST_TOP, 838.00f, -532.00f, 2.150f, 1.25f, 0.65f, 0.100f, 60, 62, 66, VC_TEX_FLAT, 0}
};

// Host-Rueckruf (siehe Kopf). ctx wird unveraendert durchgereicht.
typedef int (*VcAddBoxFn)(void *ctx, float cx, float cy, float cz,
                          float hx, float hy, float hz,
                          int r, int g, int b, int texId, int glow);

struct VcHost {
    VcAddBoxFn addBox;
    void *ctx;
};

// Laufzustand: gebaute Box-Indizes je Tabelleneintrag (-1 = keine
// Box abgelehnt) plus ehrliche Zaehler fuer Test und Diagnose.
struct VcState {
    int built;
    int boxIdx[VC_BOX_COUNT];
    int builtBoxes;
};

static inline int vcBoxCount(void) {
    return VC_BOX_COUNT;
}

// Standort und Masse einer Tabellenbox lesen (1 = ok, 0 = falsch).
static inline int vcBoxDef(int idx, const VcDef **out) {
    if (idx < 0 || idx >= VC_BOX_COUNT) return 0;
    if (out == NULL) return 0;
    *out = &kVcProps[idx];
    return 1;
}

// Zustand nullen (Box-Indizes zuruecksetzen).
static inline void vcReset(VcState *st) {
    int i;
    if (st == NULL) return;
    st->built = 0;
    for (i = 0; i < VC_BOX_COUNT; i++) st->boxIdx[i] = -1;
    st->builtBoxes = 0;
}

// Alle 44 Dorfcharme-Boxen einmalig an den Host melden: genau ein
// addBox je Tabelleneintrag, keine Wandkollisionen, kein Tick.
// Rueckgabe ist die Zahl erfolgreich gebuchter Boxen (0 ohne
// Zustand oder Host). Der Host muss VOR dem Spieler-Block
// aufgerufen werden, damit die Boxen statisch im Grid landen.
static inline int vcBuild(VcState *st, VcHost *host) {
    int i;
    int built = 0;
    if (st == NULL) return 0;
    vcReset(st);
    if (host == NULL || host->addBox == NULL) return 0;
    for (i = 0; i < VC_BOX_COUNT; i++) {
        const VcDef *d = &kVcProps[i];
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

#endif // GTA_PS2_GFX_VILLAGE_CHARM_H
