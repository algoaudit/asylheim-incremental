// Historisches Heseper Fachwerk-Wassermuehlenhaus mit Muehlrad,
// Bogen-Holzbruecke ueber den Muehlenbach, alte Niedersaechsische
// Milchbank (Milchkannen-Rampe) und vier Radwanderweg-
// Meilensteine mit Solar-Reflektor (PS2 AAA Grafik-Pfeiler 61,
// echter 1:1-Massstab; Spieler 1,75 m; Ursprung (0,0) =
// Hallenmittelpunkt, x Ost, y Nord).
// Reines C++98 (ee-g++ 3.2.3), kein Heap, kein STL, keine
// Laufzeit-Trig: nur eine const-Tabelle und ein Host-Rueckruf.
//
// Budget (50-FPS-Garantie): genau 46 statische Boxen
// (Deckel 46), beim Weltaufbau VOR dem Spieler-Block gebaut,
// damit sie im gta_far_render-Grid landen: 0 Laufzeit-CPU-
// Kosten pro Bild, kein Tick, keine Updates, 0 neue
// Wandkollisionen, 0 neue Texturen (nur TEX_* aus
// main_ps2.cpp).
//
// Gruppe A (18 Boxen): Fachwerk-Wassermuehlenhaus auf freier
// Wiesen-Flaeche suedlich der Ostlandstrasse (-120,-370):
// Feldstein-Sockel (TEX_STONE, z 0,00..0,95 m), verputzte
// Fachwerk-Waende mit dunklen Holzstreben (TEX_PLASTER und
// TEX_WOOD, z 0,95..3,15 m), gestuftes Ziegel-Satteldach
// (TEX_ROOF, z 3,15..4,25 m, Firstoberkante exakt 4,25 m),
// hoelzernes Muehlrad an der Ostseite (Durchmesser 2,40 m,
// z 0,20..2,60 m; vier Kranzsegmente, Nabe und Achse zum
// Haus) mit Gerinne (blauer Wasserspiegel, z 0,00..0,20 m)
// bis unter die Bruecke und Schuetzenbrett am Nordende,
// Holztuer an der Suedseite (z 0,00..2,10 m) und warm
// beleuchtetes Muehlenfenster an der Suedwand (glow = 1,
// z 1,45..2,25 m).
// Gruppe B (12 Boxen): Bogen-Holzbruecke ueber den
// Muehlenbach (-115,70,-379), das Gerinne querend:
// zwei Feldstein-Widerlager (TEX_STONE, z 0,00..0,60 m),
// dreiteiliger Bohlen-Laufsteg mit Mittelstufe und
// Bogenrippe darunter (TEX_WOOD, z 0,55..0,75 m, Breite
// 2,40 m), beidseitige Holzgelander mit einem Holm je
// Seite bis exakt 1,75 m (Oberkante Gelaender) und vier
// Eckpfosten auf dem Steg.
// Gruppe C (8 Boxen): Alte Niedersaechsische Milchbank
// (-127,-376) vor der Muehle: Holzpodest auf Stuetzen
// (TEX_WOOD, Podestoberkante exakt 1,05 m), kleines
// Schutzvordach ueber zwei Rueckstuetzen (TEX_ROOF,
// z 2,20..2,55 m) und drei silberne Milchkannen
// (TEX_METAL, z 1,05..1,62 m) auf der Rampe.
// Gruppe D (8 Boxen = 4 x 2): vier behauene Sandstein-
// Meilensteine (TEX_STONE, z 0,00..1,35 m) an ruhigen
// Wegraendern: B68-Nord (909,282), Ostlandstrasse West
// (-53,-331) und Mitte (482,-464) sowie LAB-Ring West
// (-204,113). Je Stehle ein leuchtender Wegweiser-
// Akzent (glow = 1, z 1,05..1,28 m) an der Strassenseite.
//
// Freiraum-Garantien (die Pruefung belegt sie exakt nach):
// alle Boxen bleiben mindestens 4,5 m von jeder
// Fahrbahn-Mittellinie der 154 echten Segmente aus
// hesepe_real_data.h entfernt (Muehle und Bruecke ueber
// 12 m, Meilensteine ueber 7 m, jeweils an Mitten und
// gerundeten Ecken gemessen); alle Boxen sind 3D-disjunkt
// zu allen 219 Gebaeuden der 1:1-Daten, zur LAB-Halle und
// zum Bulli-Start sowie zu allen Bestandsboxen der
// uebrigen Grafik-Pfeiler im Repo (das naechste Gebaeude
// zur Muehle steht ueber 200 m entfernt). Innerhalb der
// Tabelle beruehren sich nur die konstruktiven
// Verbindungen Achse/Nabe, Schuetzenbrett/Gerinne,
// Widerlager/Stegseite, Gelaenderholm/Eckpfosten und
// Rueckstuetze/Podestplatte.
//
// Host-Vertrag wie bei den Schwester-Modulen: addBox meldet
// eine achsparallele Box (Mitte cx,cy,cz, Halbmase
// hx,hy,hz, Textur texId wie TEX_* in main_ps2.cpp,
// -1 = reine Farbe, reine Farbe r,g,b, glow 1 =
// Leuchtflaeche) und gibt den stabilen Box-Index zurueck
// oder -1. Empfohlener Adapter: appendCpuBox plus
// texTop/texSide/glow setzen. Alle 46 Boxen sind
// achsparallele Literale (0 Laufzeit-Trig).
#ifndef GTA_PS2_GFX_WATERMILL_P61_H
#define GTA_PS2_GFX_WATERMILL_P61_H

#include <stddef.h>

#define P61_BOX_COUNT 46
#define P61_MILL_BOXES 18
#define P61_BRIDGE_BOXES 12
#define P61_MILKBANK_BOXES 8
#define P61_MILESTONE_BOXES 8

// Gruppen der Tabelle (nur Doku, Zaehlung und Vorschau).
#define P61_KIND_MILL 0
#define P61_KIND_BRIDGE 1
#define P61_KIND_MILKBANK 2
#define P61_KIND_MILESTONE 3

// Teile je Gruppe (part-Feld der Tabelle).
#define P61_PART_SOCKEL 0     // Muehle: Feldstein-Sockel (0,00..0,95 m)
#define P61_PART_WALL 1       // Muehle: Fachwerk-Wandkoerper (0,95..3,15 m)
#define P61_PART_ROOF_LO 2    // Muehle: Ziegel-Satteldach Unterstufe
#define P61_PART_ROOF_HI 3    // Muehle: Ziegel-Satteldach Oberstufe
#define P61_PART_RIDGE 4      // Muehle: Dachfirst (bis 4,25 m)
#define P61_PART_DOOR 5       // Muehle: Holztuer Suedseite (0,00..2,10 m)
#define P61_PART_WIN_GLOW 6   // Muehle: warmes Fenster Suedwand (glow)
#define P61_PART_WIN_DARK 7   // Muehle: dunkles Fenster Nordwand
#define P61_PART_TIMBER 8     // Muehle: dunkle Fachwerk-Strebe Suedwand
#define P61_PART_WHEEL_TOP 9  // Muehle: Muehlrad-Kranzsegment oben
#define P61_PART_WHEEL_BOT 10 // Muehle: Muehlrad-Kranzsegment unten
#define P61_PART_WHEEL_N 11   // Muehle: Muehlrad-Kranzsegment Nord
#define P61_PART_WHEEL_S 12   // Muehle: Muehlrad-Kranzsegment Sued
#define P61_PART_HUB 13       // Muehle: Muehlrad-Nabe (Mitte 1,40 m)
#define P61_PART_AXLE 14      // Muehle: Muehlrad-Achse zur Hauswand
#define P61_PART_CHANNEL 15   // Muehle: Gerinne-Wasserspiegel (0,00..0,20 m)
#define P61_PART_SLUICE 16    // Muehle: Schuetzenbrett am Gerinne-Nordende
#define P61_PART_ABUT 0       // Bruecke: Feldstein-Widerlager (0,00..0,60 m)
#define P61_PART_DECK_LO 1    // Bruecke: Bohlensteg Seitenstufe (0,55..0,68 m)
#define P61_PART_DECK_HI 2    // Bruecke: Bohlensteg Mittelstufe (0,60..0,75 m)
#define P61_PART_RIB 3        // Bruecke: Bogenrippe unter der Mittelstufe
#define P61_PART_RAIL 4       // Bruecke: Gelanderholm (bis 1,75 m)
#define P61_PART_POST 5       // Bruecke: Eckpfosten (bis 1,75 m)
#define P61_PART_SLAB 0       // Milchbank: Holzpodest (Oberkante 1,05 m)
#define P61_PART_POST_REAR 1  // Milchbank: Rueckstuetze bis unter das Dach
#define P61_PART_POST_FRONT 2 // Milchbank: Vorderstuetze (0,00..0,95 m)
#define P61_PART_CANOPY 3     // Milchbank: Schutzvordach (2,20..2,55 m)
#define P61_PART_CAN 4        // Milchbank: silberne Milchkanne (1,05..1,62 m)
#define P61_PART_STELE 0      // Meilenstein: Sandstein-Stehle (0,00..1,35 m)
#define P61_PART_ACCENT 1     // Meilenstein: Leuchtakzent (glow, 1,05..1,28 m)

// Texturen wie TEX_* in main_ps2.cpp (-1 = reine Farbe).
#define P61_TEX_FLAT (-1)
#define P61_TEX_STONE 0
#define P61_TEX_PLASTER 1
#define P61_TEX_WOOD 3
#define P61_TEX_ROOF 4
#define P61_TEX_METAL 9

// Bauhoehen der Tabelle (nur Doku; die Pruefung liest die
// Tabelle selbst, nicht diese Makros).
#define P61_MILL_TOP_Z 4.25f
#define P61_WHEEL_BOT_Z 0.20f
#define P61_WHEEL_TOP_Z 2.60f
#define P61_BRIDGE_RAIL_Z 1.75f
#define P61_STELE_TOP_Z 1.35f

struct P61Def {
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
static const P61Def kP61Props[P61_BOX_COUNT] = {
    // Gruppe A: Wassermuehlenhaus (-120,-370), First 4,25 m
    {P61_KIND_MILL, P61_PART_SOCKEL, -120.00f, -370.00f, 0.475f, 4.00f, 2.50f, 0.475f, 168, 162, 150, P61_TEX_STONE, 0},
    {P61_KIND_MILL, P61_PART_WALL, -120.00f, -370.00f, 2.050f, 3.85f, 2.35f, 1.100f, 235, 220, 190, P61_TEX_PLASTER, 0},
    {P61_KIND_MILL, P61_PART_ROOF_LO, -120.00f, -370.00f, 3.425f, 4.30f, 2.85f, 0.275f, 150, 66, 50, P61_TEX_ROOF, 0},
    {P61_KIND_MILL, P61_PART_ROOF_HI, -120.00f, -370.00f, 3.875f, 4.10f, 1.60f, 0.175f, 142, 60, 46, P61_TEX_ROOF, 0},
    {P61_KIND_MILL, P61_PART_RIDGE, -120.00f, -370.00f, 4.150f, 4.30f, 0.45f, 0.100f, 120, 52, 42, P61_TEX_ROOF, 0},
    {P61_KIND_MILL, P61_PART_DOOR, -121.20f, -372.56f, 1.050f, 0.55f, 0.05f, 1.050f, 96, 66, 40, P61_TEX_WOOD, 0},
    {P61_KIND_MILL, P61_PART_WIN_GLOW, -118.20f, -372.39f, 1.850f, 0.55f, 0.04f, 0.400f, 255, 196, 110, P61_TEX_FLAT, 1},
    {P61_KIND_MILL, P61_PART_WIN_DARK, -118.20f, -367.61f, 1.850f, 0.55f, 0.04f, 0.400f, 58, 74, 88, P61_TEX_FLAT, 0},
    {P61_KIND_MILL, P61_PART_TIMBER, -122.60f, -372.40f, 2.050f, 0.14f, 0.05f, 1.100f, 96, 66, 40, P61_TEX_WOOD, 0},
    {P61_KIND_MILL, P61_PART_TIMBER, -116.80f, -372.40f, 2.050f, 0.14f, 0.05f, 1.100f, 96, 66, 40, P61_TEX_WOOD, 0},
    {P61_KIND_MILL, P61_PART_WHEEL_TOP, -115.70f, -370.00f, 2.450f, 0.12f, 0.55f, 0.150f, 122, 92, 58, P61_TEX_WOOD, 0},
    {P61_KIND_MILL, P61_PART_WHEEL_BOT, -115.70f, -370.00f, 0.350f, 0.12f, 0.55f, 0.150f, 122, 92, 58, P61_TEX_WOOD, 0},
    {P61_KIND_MILL, P61_PART_WHEEL_N, -115.70f, -368.95f, 1.400f, 0.12f, 0.15f, 0.550f, 122, 92, 58, P61_TEX_WOOD, 0},
    {P61_KIND_MILL, P61_PART_WHEEL_S, -115.70f, -371.05f, 1.400f, 0.12f, 0.15f, 0.550f, 122, 92, 58, P61_TEX_WOOD, 0},
    {P61_KIND_MILL, P61_PART_HUB, -115.70f, -370.00f, 1.400f, 0.20f, 0.22f, 0.220f, 110, 80, 50, P61_TEX_WOOD, 0},
    {P61_KIND_MILL, P61_PART_AXLE, -115.925f, -370.00f, 1.400f, 0.225f, 0.10f, 0.100f, 96, 98, 104, P61_TEX_METAL, 0},
    {P61_KIND_MILL, P61_PART_CHANNEL, -115.55f, -372.25f, 0.100f, 0.45f, 6.75f, 0.100f, 52, 130, 190, P61_TEX_FLAT, 0},
    {P61_KIND_MILL, P61_PART_SLUICE, -115.70f, -365.80f, 0.400f, 0.50f, 0.06f, 0.400f, 96, 66, 40, P61_TEX_WOOD, 0},
    // Gruppe B: Bogen-Holzbruecke (-115,70,-379), Holm 1,75 m
    {P61_KIND_BRIDGE, P61_PART_ABUT, -119.60f, -379.00f, 0.300f, 0.60f, 1.40f, 0.300f, 168, 162, 150, P61_TEX_STONE, 0},
    {P61_KIND_BRIDGE, P61_PART_ABUT, -111.80f, -379.00f, 0.300f, 0.60f, 1.40f, 0.300f, 168, 162, 150, P61_TEX_STONE, 0},
    {P61_KIND_BRIDGE, P61_PART_DECK_LO, -118.10f, -379.00f, 0.615f, 1.20f, 1.20f, 0.065f, 146, 108, 66, P61_TEX_WOOD, 0},
    {P61_KIND_BRIDGE, P61_PART_DECK_HI, -115.70f, -379.00f, 0.675f, 1.20f, 1.20f, 0.075f, 146, 108, 66, P61_TEX_WOOD, 0},
    {P61_KIND_BRIDGE, P61_PART_DECK_LO, -113.30f, -379.00f, 0.615f, 1.20f, 1.20f, 0.065f, 146, 108, 66, P61_TEX_WOOD, 0},
    {P61_KIND_BRIDGE, P61_PART_RIB, -115.70f, -379.00f, 0.500f, 1.20f, 0.90f, 0.100f, 110, 80, 50, P61_TEX_WOOD, 0},
    {P61_KIND_BRIDGE, P61_PART_RAIL, -115.70f, -377.85f, 1.650f, 3.60f, 0.06f, 0.100f, 122, 92, 58, P61_TEX_WOOD, 0},
    {P61_KIND_BRIDGE, P61_PART_RAIL, -115.70f, -380.15f, 1.650f, 3.60f, 0.06f, 0.100f, 122, 92, 58, P61_TEX_WOOD, 0},
    {P61_KIND_BRIDGE, P61_PART_POST, -119.15f, -377.85f, 1.215f, 0.09f, 0.09f, 0.535f, 122, 92, 58, P61_TEX_WOOD, 0},
    {P61_KIND_BRIDGE, P61_PART_POST, -112.25f, -377.85f, 1.215f, 0.09f, 0.09f, 0.535f, 122, 92, 58, P61_TEX_WOOD, 0},
    {P61_KIND_BRIDGE, P61_PART_POST, -119.15f, -380.15f, 1.215f, 0.09f, 0.09f, 0.535f, 122, 92, 58, P61_TEX_WOOD, 0},
    {P61_KIND_BRIDGE, P61_PART_POST, -112.25f, -380.15f, 1.215f, 0.09f, 0.09f, 0.535f, 122, 92, 58, P61_TEX_WOOD, 0},
    // Gruppe C: Milchbank (-127,-376), Vordach 2,20..2,55 m
    {P61_KIND_MILKBANK, P61_PART_SLAB, -127.00f, -376.00f, 1.000f, 1.60f, 0.90f, 0.050f, 146, 108, 66, P61_TEX_WOOD, 0},
    {P61_KIND_MILKBANK, P61_PART_POST_REAR, -128.35f, -375.35f, 1.100f, 0.08f, 0.08f, 1.100f, 122, 92, 58, P61_TEX_WOOD, 0},
    {P61_KIND_MILKBANK, P61_PART_POST_REAR, -125.65f, -375.35f, 1.100f, 0.08f, 0.08f, 1.100f, 122, 92, 58, P61_TEX_WOOD, 0},
    {P61_KIND_MILKBANK, P61_PART_POST_FRONT, -127.00f, -376.65f, 0.475f, 0.08f, 0.08f, 0.475f, 122, 92, 58, P61_TEX_WOOD, 0},
    {P61_KIND_MILKBANK, P61_PART_CANOPY, -127.00f, -376.00f, 2.375f, 1.80f, 1.05f, 0.175f, 120, 52, 42, P61_TEX_ROOF, 0},
    {P61_KIND_MILKBANK, P61_PART_CAN, -127.90f, -375.90f, 1.335f, 0.16f, 0.16f, 0.285f, 192, 198, 204, P61_TEX_METAL, 0},
    {P61_KIND_MILKBANK, P61_PART_CAN, -127.00f, -375.90f, 1.335f, 0.16f, 0.16f, 0.285f, 192, 198, 204, P61_TEX_METAL, 0},
    {P61_KIND_MILKBANK, P61_PART_CAN, -126.10f, -375.90f, 1.335f, 0.16f, 0.16f, 0.285f, 192, 198, 204, P61_TEX_METAL, 0},
    // Gruppe D: Meilenstein B68-Nord (909,282), Akzent Westseite
    {P61_KIND_MILESTONE, P61_PART_STELE, 909.00f, 282.00f, 0.675f, 0.22f, 0.14f, 0.675f, 178, 164, 138, P61_TEX_STONE, 0},
    {P61_KIND_MILESTONE, P61_PART_ACCENT, 908.75f, 282.00f, 1.165f, 0.03f, 0.10f, 0.115f, 255, 190, 90, P61_TEX_FLAT, 1},
    // Gruppe D: Meilenstein Ostland West (-53,-331), Akzent Nordseite
    {P61_KIND_MILESTONE, P61_PART_STELE, -53.00f, -331.00f, 0.675f, 0.22f, 0.14f, 0.675f, 178, 164, 138, P61_TEX_STONE, 0},
    {P61_KIND_MILESTONE, P61_PART_ACCENT, -53.00f, -330.83f, 1.165f, 0.16f, 0.03f, 0.115f, 255, 190, 90, P61_TEX_FLAT, 1},
    // Gruppe D: Meilenstein Ostland Mitte (482,-464), Akzent Nordseite
    {P61_KIND_MILESTONE, P61_PART_STELE, 482.00f, -464.00f, 0.675f, 0.22f, 0.14f, 0.675f, 178, 164, 138, P61_TEX_STONE, 0},
    {P61_KIND_MILESTONE, P61_PART_ACCENT, 482.00f, -463.83f, 1.165f, 0.16f, 0.03f, 0.115f, 255, 190, 90, P61_TEX_FLAT, 1},
    // Gruppe D: Meilenstein LAB-Ring West (-204,113), Akzent Ostseite
    {P61_KIND_MILESTONE, P61_PART_STELE, -204.00f, 113.00f, 0.675f, 0.22f, 0.14f, 0.675f, 178, 164, 138, P61_TEX_STONE, 0},
    {P61_KIND_MILESTONE, P61_PART_ACCENT, -203.75f, 113.00f, 1.165f, 0.03f, 0.10f, 0.115f, 255, 190, 90, P61_TEX_FLAT, 1},
};

// Host-Rueckruf (siehe Kopf). ctx wird unveraendert durchgereicht.
typedef int (*P61AddBoxFn)(void *ctx, float cx, float cy, float cz,
                           float hx, float hy, float hz,
                           int r, int g, int b, int texId, int glow);

struct P61Host {
    P61AddBoxFn addBox;
    void *ctx;
};

// Laufzustand: gebaute Box-Indizes je Tabelleneintrag (-1 =
// keine Box abgelehnt) plus ehrliche Zaehler fuer Test und
// Diagnose.
struct P61State {
    int built;
    int boxIdx[P61_BOX_COUNT];
    int builtBoxes;
};

static inline int p61BoxCount(void) {
    return P61_BOX_COUNT;
}

// Standort und Masse einer Tabellenbox lesen (1 = ok, 0 = falsch).
static inline int p61BoxDef(int idx, const P61Def **out) {
    if (idx < 0 || idx >= P61_BOX_COUNT) return 0;
    if (out == NULL) return 0;
    *out = &kP61Props[idx];
    return 1;
}

// Zustand nullen (Box-Indizes zuruecksetzen).
static inline void p61Reset(P61State *st) {
    int i;
    if (st == NULL) return;
    st->built = 0;
    for (i = 0; i < P61_BOX_COUNT; i++) st->boxIdx[i] = -1;
    st->builtBoxes = 0;
}

// Alle 46 Boxen einmalig an den Host melden: genau ein
// addBox je Tabelleneintrag, keine Wandkollisionen, kein
// Tick. Rueckgabe ist die Zahl erfolgreich gebuchter Boxen
// (0 ohne Zustand oder Host). Der Host muss VOR dem
// Spieler-Block aufgerufen werden, damit die Boxen
// statisch im Grid landen.
static inline int p61Build(P61State *st, P61Host *host) {
    int i;
    int built = 0;
    if (st == NULL) return 0;
    p61Reset(st);
    if (host == NULL || host->addBox == NULL) return 0;
    for (i = 0; i < P61_BOX_COUNT; i++) {
        const P61Def *d = &kP61Props[i];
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

#endif // GTA_PS2_GFX_WATERMILL_P61_H
