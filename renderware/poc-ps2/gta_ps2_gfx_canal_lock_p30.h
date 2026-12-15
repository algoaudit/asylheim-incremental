// Stichkanal-Schleuse mit Steuerhaus, Hesepe Wertstoffhof und
// Kanal-Brueckenlaternen (PS2 AAA Grafik-Pfeiler 30) fuer die
// 1:1-Hesepe-Welt (1600 m x 1600 m, Ursprung (0,0) =
// LAB-Hallenmitte, x Ost, y Nord): Schleusenanlage am
// Stichkanal noerdlich der B218-Bruecke (1251,-1000) und des
// Anlegers aus Pfeiler 22 (1285,-882), offene Stahlhalle des
// Wertstoffhofs im Gewerbegebiet (Zone 3, x 880..1350,
// y 0..450) und 4 hohe Kanal-/Brueckenlaternen mit
// Kanal-Kilometertafeln.
// Reines C++98 (ee-g++ 3.2.3), kein Heap, kein STL, keine
// Laufzeit-Trig: nur eine const-Tabelle und Host-Rueckrufe.
//
// Budget (50-FPS-Garantie): genau 44 statische Boxen
// (P30_BOX_COUNT = 44), keine neue Wandkollision. Der
// Boot-Hook laeuft im Weltaufbau VOR dem Spieler-Block, also
// landen alle Boxen im statischen Bereich
// (< playerCpuStart) und damit im gta_far_render-Grid:
// gedistanziert und gecullt, null Laufzeit-CPU-Kosten pro
// Bild, kein Tick, keine Updates, keine neuen Texturen im
// VRAM (nur die vorhandenen TEX_-Slots Metall/Holz bzw.
// flache Farben).
//
// Bestandteile (44 Boxen):
//   Gruppe A (18): Stichkanal-Schleuse bei y = -925 auf der
//     Stichkanal-Achse (Strassentyp 6, Breite 14, Mitte
//     (1269,3,-925), Kanalbett 14 m): 2 massive Beton-
//     Widerlager beidseits des Kanals (0..2,8 m, Westmitte
//     (1259,-925), Ostmitte (1279,-925)), schweres anthra-
//     zites Stahl-Schleusentor (TEX_METAL, 0..2,7 m) mit
//     rot-weissem Warnstreifen-Paar an der Nordseite,
//     Mittelstrebe suedlich und Laufsteg auf dem Tor
//     (OK 2,86 m). Die Tor-Boxen stehen im Kanalbett
//     (Typ-6-Achse = Wasser, keine Fahrbahn) und sind von
//     der Wasserachs-Pruefung ausgenommen; zu allen 144
//     Fahrbahnsegmenten halten sie wie alle Boxen
//     >= 4,5 m Abstand (Mitte und Ecken). Dazu das zwei-
//     geschossige Schleusen-
//     Steuerhaus (`5,8 m` hoch, OK Dach 5,80 m) am Westufer
//     bei (1248,-912): Klinkersockel (0..0,4), 4 Waende
//     Putz (0,4..5,5), anthrazites Flachdach (5,5..5,8) mit
//     warmer verglaster Kanzel im Obergeschoss (glow = 1,
//     suedlich und westlich, z = 3,2..5,2), Tuer in der
//     Westwand (0,4..2,3 auf dem Sockel) und gruen-rote
//     Schleusen-Ampel (glow = 1) an der Ostwand zum Tor.
//   Gruppe B (14): Wertstoffhof / Bauhof-Ueberdachung im
//     Gewerbegebiet, Mitte (982,138) suedlich der Halle
//     (985,165): Bodenplatte, offene Stahlhalle (TEX_METAL,
//     Dach z = 3,65..3,85 m, OK 3,85) mit 4 Pfosten und
//     2 Rueckwand-Lamellen an der Nordseite, 3 farbige
//     Abrollcontainer darunter (Blau Altpapier (32,78,184),
//     Gruen Gruenschnitt (46,160,70), Gelb Wertstoff
//     (240,200,60)) und gelb-schwarze Einfahrtsschranke
//     (Pfosten, gelber Balken, schwarze Spitze) an der
//     Suedeinfahrt. Die Schranke haelt >= 8 m Abstand zu
//     jeder Fahrbahnmitte (Ist > 40 m), alle Hallecken
//     >= 4,5 m, und die ganze Anlage bleibt abseits aller
//     219 Gebaeude.
//   Gruppe C (12): 4 hohe Kanal-/Brueckenlaternen
//     (`6,8 m` Masthoehe, OK Leuchtkopf 6,80 m, glow = 1):
//     Westufer an der Schleuse (1252,-940), Ostufer
//     noerdlich der Schleuse (1286,-906), an der B218-
//     Bruecke ueber den Stichkanal (1270,-985) und an der
//     B218-Bruecke ueber den Hauptkanal (1362,-1098).
//     Dazu 2 Kanal-Kilometertafeln (Pfosten plus blaue
//     Tafel, TEX_METAL) am Westufer (1242,-960) und am
//     Ostufer suedlich der Bahnbruecke (1268,-1052).
//     Alle Boxen dieser Gruppe halten >= 4,5 m Abstand
//     zu jeder Fahrbahnmitte (Mitte und Ecken).
//
// Freiraum-Garantien (der _test prueft sie exakt nach):
// jede Boxenmitte und jede Ecke haelt >= 4,5 m Abstand zu
// allen Fahrbahn-/Wegsegmenten der 154 Segmente aus
// hesepe_real_data.h; einzige Ausnahme sind die Tor-Boxen
// (Tor, Warnstreifen, Laufsteg, Mittelstrebe) auf der
// Stichkanal-Wasserachse (Typ 6 = Kanalbett, keine
// Fahrbahn) - sie halten zu allen Fahrbahnsegmenten
// (Typ != 6) >= 4,5 m, Mitte und Ecken.
// Die Schrankenmitte haelt >= 8 m. Keine Box kollidiert
// dreidimensional mit den 219 Gebaeuden einschliesslich
// LAB, dem Bulli-Stand oder den Pfeilern 20 bis 29
// (P21 hat null 3D-Boxen). Beruehrende Bauteilfugen
// (Float-Dust) gelten als disjunkt.
//
// Host-Vertrag wie bei gta_ps2_gfx_canal_biergarten_p22.h:
// addBox meldet eine achsparallele Box (Mitte cx,cy,cz,
// Halbmase hx,hy,hz, Textur texId wie TEX_* in main_ps2.cpp,
// reine Farbe r,g,b, glow 1 = Leuchtflaeche) und gibt den
// stabilen Box-Index zurueck oder -1. Empfohlener Adapter:
// appendCpuBox plus texTop/texSide auf texId und glow setzen.
#ifndef GTA_PS2_GFX_CANAL_LOCK_P30_H
#define GTA_PS2_GFX_CANAL_LOCK_P30_H

#include <stddef.h>

#define P30_BOX_COUNT 44
#define P30_LOCK_BOXES 18
#define P30_YARD_BOXES 14
#define P30_LAMP_BOXES 12

// Arten der Tabelle (nur Doku, Zaehlung und Vorschau).
#define P30_KIND_LOCK 0
#define P30_KIND_YARD 1
#define P30_KIND_LAMP 2

// Teile je Art (part-Feld der Tabelle).
#define P30_PART_WIDER_W 0     // Schleuse: Widerlager West (Beton)
#define P30_PART_WIDER_E 1     // Schleuse: Widerlager Ost (Beton)
#define P30_PART_GATE 2        // Schleuse: Stahl-Schleusentor (TEX_METAL)
#define P30_PART_WARN_R 3      // Schleuse: Warnstreifen rot (Nordseite)
#define P30_PART_WARN_W 4      // Schleuse: Warnstreifen weiss (Nordseite)
#define P30_PART_GATE_WALK 5   // Schleuse: Laufsteg auf dem Tor
#define P30_PART_GATE_POST 6   // Schleuse: Mittelstrebe (Suedseite)
#define P30_PART_SH_BASE 7     // Steuerhaus: Klinker-Sockel
#define P30_PART_SH_WALL_S 8   // Steuerhaus: Wand suedlich
#define P30_PART_SH_WALL_N 9   // Steuerhaus: Wand noerdlich
#define P30_PART_SH_WALL_W 10  // Steuerhaus: Wand westlich
#define P30_PART_SH_WALL_O 11  // Steuerhaus: Wand oestlich
#define P30_PART_SH_ROOF 12    // Steuerhaus: Flachdach (5,5..5,8)
#define P30_PART_SH_KANZEL_S 13 // Steuerhaus: Kanzelverglasung suedlich (glow)
#define P30_PART_SH_KANZEL_W 14 // Steuerhaus: Kanzelverglasung westlich (glow)
#define P30_PART_SH_DOOR 15    // Steuerhaus: Tuer (Westwand, 0,4..2,3)
#define P30_PART_SH_AMPEL_G 16 // Steuerhaus: Schleusen-Ampel gruen (glow)
#define P30_PART_SH_AMPEL_R 17 // Steuerhaus: Schleusen-Ampel rot (glow)
#define P30_PART_YARD_SLAB 0   // Wertstoffhof: Bodenplatte
#define P30_PART_YARD_ROOF 1   // Wertstoffhof: Stahlhallen-Dach (3,65..3,85, TEX_METAL)
#define P30_PART_YARD_POST 2   // Wertstoffhof: Hallenpfosten (4x, TEX_METAL)
#define P30_PART_YARD_LAM_LOW 3 // Wertstoffhof: Rueckwand-Lamelle unten
#define P30_PART_YARD_LAM_HIGH 4 // Wertstoffhof: Rueckwand-Lamelle oben
#define P30_PART_CONT_BLUE 5   // Wertstoffhof: Container Blau Altpapier
#define P30_PART_CONT_GREEN 6  // Wertstoffhof: Container Gruen Gruenschnitt
#define P30_PART_CONT_YELLOW 7 // Wertstoffhof: Container Gelb Wertstoff
#define P30_PART_BAR_POST 8    // Wertstoffhof: Schrankenpfosten gelb
#define P30_PART_BAR_ARM 9     // Wertstoffhof: Schrankenbalken gelb
#define P30_PART_BAR_TIP 10    // Wertstoffhof: Schranken-Spitze schwarz
#define P30_PART_LAMP_MAST 0   // Laterne: Mast (0..6,5)
#define P30_PART_LAMP_HEAD 1   // Laterne: Leuchtkopf (6,5..6,8, glow)
#define P30_PART_KM_POST 2     // Kilometertafel: Pfosten
#define P30_PART_KM_PLATE 3    // Kilometertafel: blaue Tafel

// Texturen wie TEX_* in main_ps2.cpp (9 Metall, -1 flach).
#define P30_TEX_FLAT (-1)
#define P30_TEX_METAL 9

struct P30Def {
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

// Die 44 Boxen in Baufolge (Meter, Ursprung Hallenmitte).
// Jede Gruppe haelt ihre Bauart-Reihenfolge ein; der _test
// vergleicht diese Tabelle zeilengenau mit dem Kompilat.
static const P30Def kP30Props[P30_BOX_COUNT] = {
    // Gruppe A: Schleuse (1269,3,-925), Widerlager + Tor (7)
    {P30_KIND_LOCK, P30_PART_WIDER_W, 1259.0f, -925.0f, 1.40f, 2.00f, 3.20f, 1.40f, 168, 165, 156, -1, 0},
    {P30_KIND_LOCK, P30_PART_WIDER_E, 1279.0f, -925.0f, 1.40f, 2.00f, 3.20f, 1.40f, 168, 165, 156, -1, 0},
    {P30_KIND_LOCK, P30_PART_GATE, 1269.3f, -925.0f, 1.35f, 7.70f, 0.30f, 1.35f, 48, 50, 56, 9, 0},
    {P30_KIND_LOCK, P30_PART_WARN_R, 1269.3f, -924.62f, 2.20f, 7.70f, 0.08f, 0.30f, 216, 38, 32, -1, 0},
    {P30_KIND_LOCK, P30_PART_WARN_W, 1269.3f, -924.62f, 1.55f, 7.70f, 0.08f, 0.30f, 242, 242, 238, -1, 0},
    {P30_KIND_LOCK, P30_PART_GATE_WALK, 1269.3f, -925.0f, 2.78f, 7.70f, 1.10f, 0.08f, 70, 72, 78, 9, 0},
    {P30_KIND_LOCK, P30_PART_GATE_POST, 1269.3f, -925.38f, 1.00f, 0.18f, 0.08f, 1.00f, 38, 40, 46, 9, 0},
    // Gruppe A: Steuerhaus (1248,-912), OK Dach 5,80 m (11)
    {P30_KIND_LOCK, P30_PART_SH_BASE, 1248.0f, -912.0f, 0.20f, 3.05f, 2.35f, 0.20f, 150, 95, 70, -1, 0},
    {P30_KIND_LOCK, P30_PART_SH_WALL_S, 1248.0f, -914.08f, 2.95f, 2.90f, 0.12f, 2.55f, 228, 220, 200, -1, 0},
    {P30_KIND_LOCK, P30_PART_SH_WALL_N, 1248.0f, -909.92f, 2.95f, 2.90f, 0.12f, 2.55f, 228, 220, 200, -1, 0},
    {P30_KIND_LOCK, P30_PART_SH_WALL_W, 1245.22f, -912.0f, 2.95f, 0.12f, 1.96f, 2.55f, 228, 220, 200, -1, 0},
    {P30_KIND_LOCK, P30_PART_SH_WALL_O, 1250.78f, -912.0f, 2.95f, 0.12f, 1.96f, 2.55f, 228, 220, 200, -1, 0},
    {P30_KIND_LOCK, P30_PART_SH_ROOF, 1248.0f, -912.0f, 5.65f, 3.15f, 2.45f, 0.15f, 55, 58, 64, 9, 0},
    {P30_KIND_LOCK, P30_PART_SH_KANZEL_S, 1248.0f, -914.26f, 4.20f, 2.20f, 0.06f, 1.00f, 255, 196, 110, -1, 1},
    {P30_KIND_LOCK, P30_PART_SH_KANZEL_W, 1245.04f, -912.0f, 4.20f, 0.06f, 1.60f, 1.00f, 255, 196, 110, -1, 1},
    {P30_KIND_LOCK, P30_PART_SH_DOOR, 1245.02f, -913.0f, 1.35f, 0.08f, 0.50f, 0.95f, 70, 60, 50, -1, 0},
    {P30_KIND_LOCK, P30_PART_SH_AMPEL_G, 1250.96f, -910.8f, 3.60f, 0.06f, 0.28f, 0.22f, 34, 232, 96, -1, 1},
    {P30_KIND_LOCK, P30_PART_SH_AMPEL_R, 1250.96f, -910.8f, 3.05f, 0.06f, 0.28f, 0.22f, 242, 42, 42, -1, 1},
    // Gruppe B: Wertstoffhof (982,138), Dach 3,65..3,85 (14)
    {P30_KIND_YARD, P30_PART_YARD_SLAB, 982.0f, 138.0f, 0.03f, 6.00f, 4.00f, 0.03f, 150, 148, 140, -1, 0},
    {P30_KIND_YARD, P30_PART_YARD_ROOF, 982.0f, 138.0f, 3.75f, 6.30f, 4.30f, 0.10f, 90, 96, 104, 9, 0},
    {P30_KIND_YARD, P30_PART_YARD_POST, 976.3f, 134.3f, 1.855f, 0.09f, 0.09f, 1.795f, 60, 64, 70, 9, 0},
    {P30_KIND_YARD, P30_PART_YARD_POST, 987.7f, 134.3f, 1.855f, 0.09f, 0.09f, 1.795f, 60, 64, 70, 9, 0},
    {P30_KIND_YARD, P30_PART_YARD_POST, 976.3f, 141.7f, 1.855f, 0.09f, 0.09f, 1.795f, 60, 64, 70, 9, 0},
    {P30_KIND_YARD, P30_PART_YARD_POST, 987.7f, 141.7f, 1.855f, 0.09f, 0.09f, 1.795f, 60, 64, 70, 9, 0},
    {P30_KIND_YARD, P30_PART_YARD_LAM_LOW, 982.0f, 141.88f, 0.85f, 5.40f, 0.06f, 0.79f, 90, 96, 104, 9, 0},
    {P30_KIND_YARD, P30_PART_YARD_LAM_HIGH, 982.0f, 141.88f, 2.45f, 5.40f, 0.06f, 0.79f, 90, 96, 104, 9, 0},
    {P30_KIND_YARD, P30_PART_CONT_BLUE, 978.2f, 136.2f, 0.66f, 1.70f, 1.00f, 0.60f, 32, 78, 184, 9, 0},
    {P30_KIND_YARD, P30_PART_CONT_GREEN, 982.0f, 136.2f, 0.66f, 1.70f, 1.00f, 0.60f, 46, 160, 70, 9, 0},
    {P30_KIND_YARD, P30_PART_CONT_YELLOW, 985.8f, 136.2f, 0.66f, 1.70f, 1.00f, 0.60f, 240, 200, 60, 9, 0},
    {P30_KIND_YARD, P30_PART_BAR_POST, 982.0f, 131.5f, 0.45f, 0.18f, 0.18f, 0.45f, 240, 200, 60, 9, 0},
    {P30_KIND_YARD, P30_PART_BAR_ARM, 983.44f, 131.5f, 1.00f, 1.26f, 0.09f, 0.09f, 240, 200, 60, -1, 0},
    {P30_KIND_YARD, P30_PART_BAR_TIP, 985.0f, 131.5f, 1.00f, 0.30f, 0.10f, 0.10f, 25, 25, 28, -1, 0},
    // Gruppe C: 4 Kanal-Laternen 6,8 m (8) + 2 Kilometertafeln (4)
    {P30_KIND_LAMP, P30_PART_LAMP_MAST, 1252.0f, -940.0f, 3.25f, 0.14f, 0.14f, 3.25f, 56, 58, 64, 9, 0},
    {P30_KIND_LAMP, P30_PART_LAMP_HEAD, 1252.0f, -940.0f, 6.65f, 0.32f, 0.32f, 0.15f, 255, 214, 140, -1, 1},
    {P30_KIND_LAMP, P30_PART_LAMP_MAST, 1286.0f, -906.0f, 3.25f, 0.14f, 0.14f, 3.25f, 56, 58, 64, 9, 0},
    {P30_KIND_LAMP, P30_PART_LAMP_HEAD, 1286.0f, -906.0f, 6.65f, 0.32f, 0.32f, 0.15f, 255, 214, 140, -1, 1},
    {P30_KIND_LAMP, P30_PART_LAMP_MAST, 1270.0f, -985.0f, 3.25f, 0.14f, 0.14f, 3.25f, 56, 58, 64, 9, 0},
    {P30_KIND_LAMP, P30_PART_LAMP_HEAD, 1270.0f, -985.0f, 6.65f, 0.32f, 0.32f, 0.15f, 255, 214, 140, -1, 1},
    {P30_KIND_LAMP, P30_PART_LAMP_MAST, 1362.0f, -1098.0f, 3.25f, 0.14f, 0.14f, 3.25f, 56, 58, 64, 9, 0},
    {P30_KIND_LAMP, P30_PART_LAMP_HEAD, 1362.0f, -1098.0f, 6.65f, 0.32f, 0.32f, 0.15f, 255, 214, 140, -1, 1},
    {P30_KIND_LAMP, P30_PART_KM_POST, 1242.0f, -960.0f, 0.70f, 0.06f, 0.06f, 0.70f, 112, 116, 122, 9, 0},
    {P30_KIND_LAMP, P30_PART_KM_PLATE, 1242.0f, -959.89f, 1.40f, 0.40f, 0.05f, 0.30f, 32, 78, 184, 9, 0},
    {P30_KIND_LAMP, P30_PART_KM_POST, 1268.0f, -1052.0f, 0.70f, 0.06f, 0.06f, 0.70f, 112, 116, 122, 9, 0},
    {P30_KIND_LAMP, P30_PART_KM_PLATE, 1268.0f, -1051.89f, 1.40f, 0.40f, 0.05f, 0.30f, 32, 78, 184, 9, 0},
};

// Host-Rueckruf (siehe Kopf). ctx wird unveraendert durchgereicht.
typedef int (*P30AddBoxFn)(void *ctx, float cx, float cy, float cz,
                           float hx, float hy, float hz,
                           int texId, int r, int g, int b, int glow);

struct P30Host {
    P30AddBoxFn addBox;
    void *ctx;
};

// Laufzustand: gebaute Box-Indizes je Tabelleneintrag (-1 =
// keine Box abgelehnt) plus Zaehler je Gruppe fuer Test
// und Diagnose.
struct P30State {
    int built;
    int boxIdx[P30_BOX_COUNT];
    int builtBoxes;
    int lockCount;
    int yardCount;
    int lampCount;
};

static inline int p30BoxCount(void) {
    return P30_BOX_COUNT;
}

// Standort und Masse einer Tabellenbox lesen (1 = ok, 0 = falsch).
static inline int p30BoxDef(int idx, const P30Def **out) {
    if (idx < 0 || idx >= P30_BOX_COUNT) return 0;
    if (out == NULL) return 0;
    *out = &kP30Props[idx];
    return 1;
}

// Zustand nullen (Box-Indizes und Gruppenzaehler zuruecksetzen).
static inline void p30Reset(P30State *st) {
    int i;
    if (st == NULL) return;
    st->built = 0;
    for (i = 0; i < P30_BOX_COUNT; i++) st->boxIdx[i] = -1;
    st->builtBoxes = 0;
    st->lockCount = 0;
    st->yardCount = 0;
    st->lampCount = 0;
}

// Alle 44 Canal-Lock-Boxen einmalig an den Host melden:
// genau ein addBox je Tabelleneintrag, keine Wand-
// kollisionen, kein Tick. Rueckgabe ist die Zahl
// erfolgreich gebuchter Boxen (0 ohne Zustand oder Host).
// Der Host muss VOR dem Spieler-Block aufgerufen werden,
// damit die Boxen statisch im Grid landen.
static inline int p30Build(P30State *st, P30Host *host) {
    int i;
    int built = 0;
    if (st == NULL) return 0;
    p30Reset(st);
    if (host == NULL || host->addBox == NULL) return 0;
    for (i = 0; i < P30_BOX_COUNT; i++) {
        const P30Def *d = &kP30Props[i];
        int idx = host->addBox(host->ctx, d->x, d->y, d->cz,
                               d->hx, d->hy, d->hz, d->texId,
                               d->r, d->g, d->b, d->glow);
        st->boxIdx[i] = idx;
        if (idx >= 0) {
            built++;
            if (d->kind == P30_KIND_LOCK) st->lockCount++;
            else if (d->kind == P30_KIND_YARD) st->yardCount++;
            else if (d->kind == P30_KIND_LAMP) st->lampCount++;
        }
    }
    st->builtBoxes = built;
    st->built = 1;
    return built;
}

#endif // GTA_PS2_GFX_CANAL_LOCK_P30_H
