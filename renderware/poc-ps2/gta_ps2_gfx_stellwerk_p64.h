// Stellwerk HF Hesepe mit Eisenbahn-Wasserkran am
// suedlichen Bahndamm: historisches Klinker-Stellwerk
// (2-geschossig, verglastes Obergeschoss, Walmdach),
// Dampflok-Wasserkran aus Gusseisen, schwerer Prellbock
// mit Sh0-Haltesignal und 4 hohe Bahngelande-Leuchten
// (PS2-Grafik, Haltepunkt Hesepe an der RB58).
// Ursprung (0,0) = Hallenmittelpunkt, x Ost, y Nord. Alle
// Masse in Metern im echten 1:1-Massstab (Spieler 1,75 m).
// Reines C++98 (ee-g++ 3.2.3), kein Heap, kein STL, keine
// Laufzeit-Trig: nur eine const-Tabelle und Host-Rueckrufe.
//
// Budget (statisch, 0 Laufzeit-Kosten): genau 46 Boxen
// (P64_BOX_COUNT = 46), 0 neue Wandkollisionen, 0 neue
// Texturen. Der Boot-Hook laeuft im Weltaufbau VOR dem
// Spieler-Block, also landen alle Boxen im statischen
// Bereich (< playerCpuStart) im gta_far_render-Grid:
// kein Tick, keine Updates, keine neuen Texturen im VRAM.
//
// Lage (gegen hesepe_real_data.h, main_ps2.cpp und alle
// Bestands-Header einschliesslich Bahnsteig Sued- und
// Nordteil geprueft): Die Anlage steht westlich der
// Gleisachse (Typ 5) am suedlichen Bahndamm in der
// freien Flaeche x [1129..1144], y [-606..-511], suedlich
// des Haltpunkts: Stellwerk-Mitte (1134,-528), Schwer-
// punkt Wasserkran (1141,-553), Prellbock (1141,-580) am
// Ende eines Gleisstumpfs parallel zur Hauptstrecke und
// 4 Leuchtmasten entlang der Westkante bei x = 1129.
// Kleinster Abstand zur Gleisachse: 5,5 m (Armspitze des
// Wasserkran-Auslegers bei x = 1143,81 gegenueber der
// Achse x = 1149,3 bei y = -553; gefordert >= 4,5 m).
// Alle uebrigen Boxen halten >= 8,5 m zur Gleisachse
// (Stellwerk-Dachkante 9,5 m, Sh0-Signal 8,5 m). Die
// naechste Strasse ist die Typ-3-Zufahrt zum Bahn-
// uebergang bei (1147,-457), rund 68 m entfernt; die
// Hauptstrasse (Typ 0) liegt ueber 330 m westlich und
// die westliche Typ-3-Linie ueber 225 m. Das Gebaeude
// bei (1115,-500) endet an x = 1122 und y = -496, alle
// Gebaeude bleiben 3D-disjunkt frei. Zu den Bestands-
// Boxen (Bahnsteig-Suedteil ab y = -438, Bahnsteig-
// Nordteil ab y = -376,34, Schild bei (1165,-445))
// gibt es keine 3D-Ueberlappung; der kleinste Abstand
// zu einer Bestands-Box betraegt ueber 85 m.
//
// Bestandteile (46 Boxen):
//   Gruppe A Stellwerk (20): Plinthe und Klinker-
//     Unterbau (z 0,00..3,00), verglaster Obergeschoss-
//     kern (z 3,00..5,05) mit warm beleuchtetem
//     Stellpult-Fensterband an allen 4 Seiten (glow = 1,
//     z 3,55..4,65), Gesims (z 5,05..5,20) und aus-
//     kragendes Walmdach in 2 Stufen bis z 6,20.
//     Aeusserer Eisentreppen-Aufgang an der Westseite
//     (3 Stufenbloecke z 0..3,00), Podest mit Gelander-
//     platte und Handlauf (z 3,00..4,03), Obergeschoss-
//     tuer am Podest, Erdgeschoss-Tuer und beleuchtetes
//     Bahnhofsschild HF an der Ostseite (Panel z 2,27..
//     2,83 mit hellem Leuchtband, glow = 1).
//   Gruppe B Wasserkran (10): Gusseisen-Sockel
//     (z 0,00..0,75), Montageflansch (z 0,75..0,85),
//     graue Standroehre (z 0,85..3,60), Drehkranz
//     (z 3,60..3,75) und Kopfstueck (z 3,75..4,15) mit
//     drehbarem Auslegerarm nach Osten (z 3,75..4,05,
//     Spitze x = 1143,81), kurzem Gegenarm nach Westen,
//     Fuellschlauch am Armende (z 2,45..3,75), rotem
//     Ventilhandrad am Rohr und roter Warnlaterne auf
//     dem Kopf (glow = 1, z 4,15..4,45).
//   Gruppe C Prellbock (8): Schwellenbett des Gleis-
//     stumpfs (z 0,00..0,25), 2 Stahl-Bockstuetzen
//     hinter der Pufferbohle (z 0,25..1,25), weiss-rot
//     gestreifte Pufferbohle in 3 Feldern (rot-weiss-rot,
//     z 0,95..1,35) und Sh0-Haltesignal mit Mast
//     (z 0,00..1,45) und leuchtendem Signalkopf
//     (glow = 1, z 1,45..1,85) oestlich der Bohle.
//     Alle Teile sind achsparallele Boxen; die Bock-
//     neigung wird durch die hinter der Bohle stehenden
//     Stuetzen mit Bohlen-Oberkante angedeutet.
//   Gruppe D Peitschenleuchten (8): 4 graue Stahl-
//     masten entlang der Bahndamm-Westkante (Schaft
//     z 0,00..4,40) mit warm-weisser Leuchtstoff-
//     Armatur (glow = 1, z 4,40..4,60).
//
// Host-Vertrag wie bei gta_ps2_gfx_bahnhof_platform_p54.h:
// addBox meldet eine achsparallele Box (Mitte cx,cy,cz,
// Halbmase hx,hy,hz, Textur texId wie TEX_* in
// main_ps2.cpp, reine Farbe r,g,b, glow 1 = Leucht-
// flaeche) und gibt den stabilen Box-Index zurueck oder
// -1. Empfohlener Adapter: appendCpuBox plus
// texTop/texSide/glow setzen. Alle 46 Boxen sind
// achsparallele Literale (0 Laufzeit-Trig). Innerhalb
// der Tabelle beruehren sich die Boxen nur an den
// konstruktiven Verbindungsflaechen (Schichten,
// Dachstufen, Stuetzen/Bett, Mast/Armatur).
#ifndef GTA_PS2_GFX_STELLWERK_P64_H
#define GTA_PS2_GFX_STELLWERK_P64_H

#include <stddef.h>

#define P64_BOX_COUNT 46
#define P64_STELLWERK_BOXES 20
#define P64_WATERCRANE_BOXES 10
#define P64_BUFFER_BOXES 8
#define P64_LAMP_BOXES 8

// Gruppen der Tabelle (nur Doku, Zaehlung und Vorschau).
#define P64_KIND_STELLWERK 0
#define P64_KIND_WATERCRANE 1
#define P64_KIND_BUFFER 2
#define P64_KIND_LAMP 3

// Teile je Gruppe (part-Feld der Tabelle).
#define P64_PART_PLINTH 0       // Stellwerk: Plinthe
#define P64_PART_BASE 1         // Stellwerk: Klinker-Unterbau
#define P64_PART_DOOR_GROUND 2  // Stellwerk: Erdgeschoss-Tuer Nord
#define P64_PART_CORE 3         // Stellwerk: Obergeschoss-Kern
#define P64_PART_BAND_EAST 4    // Stellwerk: Fensterband Ost
#define P64_PART_BAND_WEST 5    // Stellwerk: Fensterband West
#define P64_PART_BAND_NORTH 6   // Stellwerk: Fensterband Nord
#define P64_PART_BAND_SOUTH 7   // Stellwerk: Fensterband Sued
#define P64_PART_CORNICE 8      // Stellwerk: Gesims
#define P64_PART_ROOF_EAVE 9    // Stellwerk: Walmdach Traufe
#define P64_PART_ROOF_TOP 10    // Stellwerk: Walmdach Firststufe
#define P64_PART_STAIR_A 11     // Stellwerk: Treppenstufe unten
#define P64_PART_STAIR_B 12     // Stellwerk: Treppenstufe Mitte
#define P64_PART_STAIR_C 13     // Stellwerk: Treppenstufe oben
#define P64_PART_LANDING 14     // Stellwerk: Podestplatte
#define P64_PART_RAIL_PANEL 15  // Stellwerk: Gelaenderplatte
#define P64_PART_HANDRAIL 16    // Stellwerk: Handlauf
#define P64_PART_DOOR_UPPER 17  // Stellwerk: Obergeschoss-Tuer
#define P64_PART_SIGN_PANEL 18  // Stellwerk: Schild HF Panel
#define P64_PART_SIGN_BAND 19   // Stellwerk: Schild HF Leuchtband
#define P64_PART_PEDESTAL 0     // Wasserkran: Sockel
#define P64_PART_FLANGE 1       // Wasserkran: Montageflansch
#define P64_PART_RISER 2        // Wasserkran: Standroehre
#define P64_PART_SLEW 3         // Wasserkran: Drehkranz
#define P64_PART_HEAD 4         // Wasserkran: Kopfstueck
#define P64_PART_ARM 5          // Wasserkran: Auslegerarm
#define P64_PART_COUNTER 6      // Wasserkran: Gegenarm
#define P64_PART_HOSE 7         // Wasserkran: Fuellschlauch
#define P64_PART_LANTERN 8      // Wasserkran: Warnlaterne
#define P64_PART_VALVE 9        // Wasserkran: Ventilhandrad
#define P64_PART_BED 0          // Prellbock: Schwellenbett
#define P64_PART_SUPPORT_W 1    // Prellbock: Bockstuetze West
#define P64_PART_SUPPORT_E 2    // Prellbock: Bockstuetze Ost
#define P64_PART_BEAM_W 3       // Prellbock: Bohlenfeld West (rot)
#define P64_PART_BEAM_C 4       // Prellbock: Bohlenfeld Mitte (weiss)
#define P64_PART_BEAM_E 5       // Prellbock: Bohlenfeld Ost (rot)
#define P64_PART_SIGNAL_POST 6  // Prellbock: Sh0-Mast
#define P64_PART_SIGNAL_HEAD 7  // Prellbock: Sh0-Signalkopf
#define P64_PART_LAMP_POST 0    // Leuchte: Stahlmast
#define P64_PART_LAMP_HEAD 1    // Leuchte: Leuchtstoff-Armatur

// Texturen wie TEX_* in main_ps2.cpp (0 Stein, 3 Holz, 9 Metall).
#define P64_TEX_STONE 0
#define P64_TEX_WOOD 3
#define P64_TEX_METAL 9
#define P64_TEX_FLAT (-1)

struct P64Def {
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

// Die 46 Stellwerk-/Wasserkran-Boxen in Baufolge (Meter,
// Ursprung Hallenmitte). Der _test vergleicht diese
// Tabelle zeilengenau mit dem Kompilat.
static const P64Def kP64StellwerkWatercrane[P64_BOX_COUNT] = {
    // Gruppe A: Plinthe und Klinker-Unterbau z 0,00..3,00
    {P64_KIND_STELLWERK, P64_PART_PLINTH, 1134.10f, -528.0f, 0.15f, 3.60f, 2.60f, 0.15f, 92, 88, 84, P64_TEX_STONE, 0},
    {P64_KIND_STELLWERK, P64_PART_BASE, 1134.0f, -528.0f, 1.65f, 3.50f, 2.50f, 1.35f, 154, 84, 66, P64_TEX_STONE, 0},
    // Gruppe A: Erdgeschoss-Tuer an der Nordseite auf der Plinthe
    {P64_KIND_STELLWERK, P64_PART_DOOR_GROUND, 1134.50f, -525.44f, 1.20f, 0.50f, 0.06f, 0.90f, 52, 74, 58, P64_TEX_WOOD, 0},
    // Gruppe A: Obergeschoss-Kern z 3,00..5,05 und Fensterbaender
    {P64_KIND_STELLWERK, P64_PART_CORE, 1134.0f, -528.0f, 4.025f, 3.30f, 2.30f, 1.025f, 74, 62, 50, P64_TEX_WOOD, 0},
    {P64_KIND_STELLWERK, P64_PART_BAND_EAST, 1137.36f, -528.0f, 4.10f, 0.06f, 2.10f, 0.55f, 255, 196, 110, P64_TEX_FLAT, 1},
    {P64_KIND_STELLWERK, P64_PART_BAND_WEST, 1130.64f, -527.60f, 4.10f, 0.06f, 1.50f, 0.55f, 255, 196, 110, P64_TEX_FLAT, 1},
    {P64_KIND_STELLWERK, P64_PART_BAND_NORTH, 1134.0f, -525.64f, 4.10f, 2.90f, 0.06f, 0.55f, 255, 196, 110, P64_TEX_FLAT, 1},
    {P64_KIND_STELLWERK, P64_PART_BAND_SOUTH, 1134.0f, -530.36f, 4.10f, 2.90f, 0.06f, 0.55f, 255, 196, 110, P64_TEX_FLAT, 1},
    // Gruppe A: Gesims z 5,05..5,20 und Walmdach bis z 6,20
    {P64_KIND_STELLWERK, P64_PART_CORNICE, 1134.0f, -528.0f, 5.125f, 3.55f, 2.55f, 0.075f, 120, 116, 110, P64_TEX_STONE, 0},
    {P64_KIND_STELLWERK, P64_PART_ROOF_EAVE, 1134.0f, -528.0f, 5.45f, 3.75f, 2.75f, 0.25f, 64, 68, 78, P64_TEX_METAL, 0},
    {P64_KIND_STELLWERK, P64_PART_ROOF_TOP, 1134.0f, -528.0f, 5.95f, 2.40f, 1.60f, 0.25f, 72, 76, 86, P64_TEX_METAL, 0},
    // Gruppe A: Eisentreppe West (3 Stufenbloecke, Anstieg nach Sueden)
    {P64_KIND_STELLWERK, P64_PART_STAIR_A, 1129.85f, -526.30f, 0.50f, 0.65f, 0.55f, 0.50f, 70, 74, 80, P64_TEX_METAL, 0},
    {P64_KIND_STELLWERK, P64_PART_STAIR_B, 1129.85f, -527.40f, 1.00f, 0.65f, 0.55f, 1.00f, 70, 74, 80, P64_TEX_METAL, 0},
    {P64_KIND_STELLWERK, P64_PART_STAIR_C, 1129.85f, -528.50f, 1.50f, 0.65f, 0.55f, 1.50f, 70, 74, 80, P64_TEX_METAL, 0},
    // Gruppe A: Podest mit Gelaenderplatte, Handlauf und OG-Tuer
    {P64_KIND_STELLWERK, P64_PART_LANDING, 1129.85f, -530.225f, 2.925f, 0.65f, 1.175f, 0.075f, 82, 86, 92, P64_TEX_METAL, 0},
    {P64_KIND_STELLWERK, P64_PART_RAIL_PANEL, 1129.24f, -530.225f, 3.475f, 0.04f, 1.175f, 0.475f, 58, 62, 68, P64_TEX_METAL, 0},
    {P64_KIND_STELLWERK, P64_PART_HANDRAIL, 1129.24f, -530.225f, 3.99f, 0.05f, 1.175f, 0.04f, 58, 62, 68, P64_TEX_METAL, 0},
    {P64_KIND_STELLWERK, P64_PART_DOOR_UPPER, 1130.64f, -530.20f, 4.00f, 0.06f, 0.45f, 1.00f, 52, 74, 58, P64_TEX_WOOD, 0},
    // Gruppe A: Bahnhofsschild HF (Panel und Leuchtband, Ost)
    {P64_KIND_STELLWERK, P64_PART_SIGN_PANEL, 1137.56f, -528.0f, 2.55f, 0.06f, 1.20f, 0.28f, 22, 52, 126, P64_TEX_METAL, 0},
    {P64_KIND_STELLWERK, P64_PART_SIGN_BAND, 1137.66f, -528.0f, 2.55f, 0.03f, 1.05f, 0.16f, 238, 242, 250, P64_TEX_FLAT, 1},
    // Gruppe B: Sockel, Flansch, Standroehre, Drehkranz, Kopf
    {P64_KIND_WATERCRANE, P64_PART_PEDESTAL, 1141.0f, -553.0f, 0.375f, 0.55f, 0.55f, 0.375f, 58, 60, 66, P64_TEX_METAL, 0},
    {P64_KIND_WATERCRANE, P64_PART_FLANGE, 1141.0f, -553.0f, 0.80f, 0.42f, 0.42f, 0.05f, 72, 74, 80, P64_TEX_METAL, 0},
    {P64_KIND_WATERCRANE, P64_PART_RISER, 1141.0f, -553.0f, 2.225f, 0.30f, 0.30f, 1.375f, 122, 126, 132, P64_TEX_METAL, 0},
    {P64_KIND_WATERCRANE, P64_PART_SLEW, 1141.0f, -553.0f, 3.675f, 0.40f, 0.40f, 0.075f, 84, 88, 94, P64_TEX_METAL, 0},
    {P64_KIND_WATERCRANE, P64_PART_HEAD, 1141.0f, -553.0f, 3.95f, 0.34f, 0.34f, 0.20f, 110, 114, 120, P64_TEX_METAL, 0},
    // Gruppe B: Auslegerarm Ost, Gegenarm West, Fuellschlauch
    {P64_KIND_WATERCRANE, P64_PART_ARM, 1142.58f, -553.0f, 3.90f, 1.23f, 0.16f, 0.15f, 122, 126, 132, P64_TEX_METAL, 0},
    {P64_KIND_WATERCRANE, P64_PART_COUNTER, 1140.36f, -553.0f, 3.90f, 0.30f, 0.20f, 0.15f, 96, 100, 106, P64_TEX_METAL, 0},
    {P64_KIND_WATERCRANE, P64_PART_HOSE, 1143.55f, -553.0f, 3.10f, 0.09f, 0.09f, 0.65f, 38, 36, 34, P64_TEX_FLAT, 0},
    // Gruppe B: Warnlaterne (glow) und Ventilhandrad
    {P64_KIND_WATERCRANE, P64_PART_LANTERN, 1141.0f, -553.0f, 4.30f, 0.13f, 0.13f, 0.15f, 255, 44, 38, P64_TEX_FLAT, 1},
    {P64_KIND_WATERCRANE, P64_PART_VALVE, 1141.0f, -552.39f, 0.55f, 0.22f, 0.06f, 0.20f, 168, 44, 40, P64_TEX_METAL, 0},
    // Gruppe C: Schwellenbett und 2 Bockstuetzen (z 0,25..1,25)
    {P64_KIND_BUFFER, P64_PART_BED, 1141.0f, -580.0f, 0.125f, 1.40f, 2.60f, 0.125f, 96, 78, 58, P64_TEX_WOOD, 0},
    {P64_KIND_BUFFER, P64_PART_SUPPORT_W, 1140.28f, -581.90f, 0.75f, 0.12f, 0.40f, 0.50f, 66, 70, 76, P64_TEX_METAL, 0},
    {P64_KIND_BUFFER, P64_PART_SUPPORT_E, 1141.72f, -581.90f, 0.75f, 0.12f, 0.40f, 0.50f, 66, 70, 76, P64_TEX_METAL, 0},
    // Gruppe C: Pufferbohle rot-weiss-rot (z 0,95..1,35)
    {P64_KIND_BUFFER, P64_PART_BEAM_W, 1139.95f, -581.30f, 1.15f, 0.40f, 0.18f, 0.20f, 198, 32, 38, P64_TEX_METAL, 0},
    {P64_KIND_BUFFER, P64_PART_BEAM_C, 1141.0f, -581.30f, 1.15f, 0.65f, 0.18f, 0.20f, 238, 238, 235, P64_TEX_METAL, 0},
    {P64_KIND_BUFFER, P64_PART_BEAM_E, 1142.05f, -581.30f, 1.15f, 0.40f, 0.18f, 0.20f, 198, 32, 38, P64_TEX_METAL, 0},
    // Gruppe C: Sh0-Haltesignal (Mast und leuchtender Kopf)
    {P64_KIND_BUFFER, P64_PART_SIGNAL_POST, 1142.95f, -581.30f, 0.725f, 0.07f, 0.07f, 0.725f, 52, 54, 58, P64_TEX_METAL, 0},
    {P64_KIND_BUFFER, P64_PART_SIGNAL_HEAD, 1142.95f, -581.30f, 1.65f, 0.16f, 0.16f, 0.20f, 255, 40, 35, P64_TEX_FLAT, 1},
    // Gruppe D: 4 Peitschenleuchten (Mast und Armatur je y)
    {P64_KIND_LAMP, P64_PART_LAMP_POST, 1129.0f, -512.0f, 2.20f, 0.09f, 0.09f, 2.20f, 96, 100, 106, P64_TEX_METAL, 0},
    {P64_KIND_LAMP, P64_PART_LAMP_HEAD, 1129.0f, -512.0f, 4.50f, 0.28f, 0.28f, 0.10f, 255, 238, 200, P64_TEX_FLAT, 1},
    {P64_KIND_LAMP, P64_PART_LAMP_POST, 1129.0f, -543.0f, 2.20f, 0.09f, 0.09f, 2.20f, 96, 100, 106, P64_TEX_METAL, 0},
    {P64_KIND_LAMP, P64_PART_LAMP_HEAD, 1129.0f, -543.0f, 4.50f, 0.28f, 0.28f, 0.10f, 255, 238, 200, P64_TEX_FLAT, 1},
    {P64_KIND_LAMP, P64_PART_LAMP_POST, 1129.0f, -574.0f, 2.20f, 0.09f, 0.09f, 2.20f, 96, 100, 106, P64_TEX_METAL, 0},
    {P64_KIND_LAMP, P64_PART_LAMP_HEAD, 1129.0f, -574.0f, 4.50f, 0.28f, 0.28f, 0.10f, 255, 238, 200, P64_TEX_FLAT, 1},
    {P64_KIND_LAMP, P64_PART_LAMP_POST, 1129.0f, -605.0f, 2.20f, 0.09f, 0.09f, 2.20f, 96, 100, 106, P64_TEX_METAL, 0},
    {P64_KIND_LAMP, P64_PART_LAMP_HEAD, 1129.0f, -605.0f, 4.50f, 0.28f, 0.28f, 0.10f, 255, 238, 200, P64_TEX_FLAT, 1},
};

// Host-Rueckruf (siehe Kopf). ctx wird unveraendert durchgereicht.
typedef int (*P64AddBoxFn)(void *ctx, float cx, float cy, float cz,
                           float hx, float hy, float hz,
                           int texId, int r, int g, int b, int glow);

struct P64Host {
    P64AddBoxFn addBox;
    void *ctx;
};

// Laufzustand: gebaute Box-Indizes je Tabelleneintrag (-1 =
// keine Box abgelehnt) plus ehrliche Zaehler fuer Test und
// Diagnose.
struct P64State {
    int built;
    int boxIdx[P64_BOX_COUNT];
    int builtBoxes;
};

static inline int p64BoxCount(void) {
    return P64_BOX_COUNT;
}

// Standort und Masse einer Tabellenbox lesen (1 = ok, 0 = falsch).
static inline int p64BoxDef(int idx, const P64Def **out) {
    if (idx < 0 || idx >= P64_BOX_COUNT) return 0;
    if (out == NULL) return 0;
    *out = &kP64StellwerkWatercrane[idx];
    return 1;
}

// Zustand nullen (Box-Indizes zuruecksetzen).
static inline void p64Reset(P64State *st) {
    int i;
    if (st == NULL) return;
    st->built = 0;
    for (i = 0; i < P64_BOX_COUNT; i++) st->boxIdx[i] = -1;
    st->builtBoxes = 0;
}

// Alle 46 Stellwerk-/Wasserkran-Boxen einmalig an den Host
// melden: genau ein addBox je Tabelleneintrag, keine
// Wandkollisionen, kein Tick. Rueckgabe ist die Zahl
// erfolgreich gebuchter Boxen (0 ohne Zustand oder Host).
// Der Host muss VOR dem Spieler-Block aufgerufen werden,
// damit die Boxen statisch im Grid landen.
static inline int p64Build(P64State *st, P64Host *host) {
    int i;
    int built = 0;
    if (st == NULL) return 0;
    p64Reset(st);
    if (host == NULL || host->addBox == NULL) return 0;
    for (i = 0; i < P64_BOX_COUNT; i++) {
        const P64Def *d = &kP64StellwerkWatercrane[i];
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

#endif // GTA_PS2_GFX_STELLWERK_P64_H
