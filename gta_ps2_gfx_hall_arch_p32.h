// LAB522: Build-Schleife im LAB-03-Hallenframe (Tabellen lokal).
// PS2 AAA Grafik-Pfeiler 32 (1:1-Massstab): Architektonische
// Veredelung der 6,20-m-LAB-Halle. Reines C++98 (ee-g++ 3.2.3),
// kein Heap, kein STL: nur eine const-Tabelle und eine Bau-
// Schleife ueber die Helfer der Hauptdatei (makeColor, addBox,
// addGlowBox, cpuBoxes, numCpuBoxes). Wird nach deren Definition
// eingebunden und in buildRoom() NACH dem Hallen-Innenraum
// (Pfeiler 11) und VOR dem Spieler-Block (playerCpuStart)
// aufgerufen: alle Boxen sind statisch (0 Laufzeit-Kosten je
// Bild) und landen im gta_far_render-Grid.
//
// Budget: exakt 48 Boxen (hart gedeckelt, <= 48), 0 wallCols
// (reine Deko, keine neue Kollision), keine Texturen/Meshes.
//
// Hallenmasse (1:1-Umbau, main_ps2.cpp buildRoom):
//   Aussenwaende x = +-14,15 / y = +-8,15 (Dicke 0,35 m), Hoehe
//   6,20 m; Innenflaechen x = +-13,975, y = +-7,975. Trennwaende
//   3,00 m: W1 (-9,35/0,8, 9,5x0,25), W2 (-3,1/4,4, 0,25x7,0),
//   W3 (5,2/5,15, 0,25x5,5), W4 (10,3/-1,2, 7,4x0,25). Binder
//   5,80..6,20 m (y = -6/-3/0/3/6), Pfetten 6,20..6,36 m,
//   Deckenleuchten 5,34..5,78 m. Suedtuer-Luecke x = -1,7..1,7
//   bei y = -8,15 (Hoehe 2,55 m, Doppeltuer schwenkt nach innen).
//   Spieler-Start (0,-4,8). Durchgangs-Stuerze: L1 (-3,85/0,8)
//   und L2 (5,2/1,9), Unterkante 2,50 m; Schwellen bei
//   (-3,85/0,8), (5,2/2,1) und (6,2/-1,2).
//
// Inhalt (48 Boxen):
//   1) 8 Wandpilaster (Nord x = +-12,2 ausserhalb der Empore,
//      Ost y = -4,5/-1,8/3,0, West y = -4,5/0,2/3,0), z = 0..5,80 m
//      direkt unter die Binder-Unterkante, Vorsprung 0,22 m vor
//      der Innenflaeche, Ruecken 0,125 m in der Wand. Ost/West
//      meiden Aushang-Tafeln (West y = -2,0, Ost y = 5,2),
//      Eckpflanzen und Sanitär an der Ostwand.
//   2) Emporen-Galerie Nordwand (16): Deckplatte x = -9,5..9,5,
//      y = 5,8..7,9, z = 3,15..3,35 m (Bodenfreiheit 3,15 m ueber
//      den 3,00-m-Trennwaenden, Kappen-Oberkante 3,06 m bleibt
//      frei). 4 Stuetzen (x = -8,9/-2,2/2,2/8,9, y = 7,55) bis zum
//      Boden in der freien Wandzone nord der Betten/Regale.
//      Stahl-Gelaender: Front-Handlauf + Mittellauf (y = 5,88,
//      Oberkante 4,35 m), West-Ruecklauf mit Leiter-Oeffnung
//      (y = 6,83..7,45 frei), Ost-Ruecklauf geschlossen,
//      4 Frontpfosten. Stahl-Steigleiter an der Westseite
//      (x = -9,65, y = 6,95/7,40) auf freiem Boden nord der
//      Bettenreihe.
//   3) 4 Tuerzargen an den Trennwand-Durchgaengen (je links/
//      rechts/Sturz, Sturz z = 2,45..2,58 m, Holz): F1 Schlaf-
//      zimmer in W1 (Oeffnung x = -4,60..-3,225 unter Sturz L1),
//      F2 Kueche in W3 (Oeffnung y = 1,40..2,40 unter Sturz L2),
//      F3 Duschen in W4 (Oeffnung x = 5,55..6,60 am Westende),
//      F4 Werkstatt-Aisle an der W2-Suedkante (Oeffnung
//      y = -0,40..0,96, Nordpfosten in der W2-Spitze, Suedpfosten
//      frei auf der verlaengerten W2-Ebene). Zargen-Innenflaechen
//      liegen buendig an den Oeffnungskanten: kein Durchgang
//      wird verengt (lichte Breiten 1,38/1,00/1,05/1,36 m).
//   4) Hohe Einrichtung (12): 2 Holz-Spinde (Korpus + Krone,
//      2,05 m) an der Ostwand zwischen den Pilastern, 1 hohes
//      Regal (2,20 m: 2 Pfosten + Rueckwand + Bord) unter der
//      Empore im Lagerstreifen an der Nordwand (x = 3,4),
//      1 erhoehter Empfangs-Aufsatz (2 Pfosten + Glas + Balken,
//      Oberkante 1,88 m) auf dem Ost-Anmeldeschreibtisch.
//      Alle 3D-disjunkt zu Bestandmoebeln, Stationen, NPCs,
//      Spieler-Start und Suedtuer-Korridor.
#ifndef ASYLHEIM_GTA_PS2_GFX_HALL_ARCH_P32_H
#define ASYLHEIM_GTA_PS2_GFX_HALL_ARCH_P32_H

// Box-Arten der Tabelle (nur Doku und Test, keine Logik im Spiel).
#define GFX_HALL_ARCH_KIND_PILASTER 0
#define GFX_HALL_ARCH_KIND_DECK 1
#define GFX_HALL_ARCH_KIND_SUPPORT 2
#define GFX_HALL_ARCH_KIND_RAIL 3
#define GFX_HALL_ARCH_KIND_POST 4
#define GFX_HALL_ARCH_KIND_LADDER 5
#define GFX_HALL_ARCH_KIND_DOOR_JAMB 6
#define GFX_HALL_ARCH_KIND_DOOR_HEAD 7
#define GFX_HALL_ARCH_KIND_SPIND 8
#define GFX_HALL_ARCH_KIND_REGAL 9
#define GFX_HALL_ARCH_KIND_TRESEN 10

#define GFX_HALL_ARCH_P32_BOX_COUNT 48

struct GtaGfxHallArchP32Box {
    float x, y, z0, w, d, h;
    int r, g, b;
    int glow; // 1 = Leuchtflaeche ueber das glow-Flag der Hauptdatei
    int kind; // siehe GFX_HALL_ARCH_KIND_*
};

// 48 Boxen: 8 Pilaster, 16 Emporen-Teile, 12 Tuerzargen-Teile,
// 12 Einrichtungs-Teile. Alle innerhalb
// x = -14,15..14,15, y = -8,15..8,15, z = 0..5,80.
// Format je Zeile: x, y, z0, w, d, h, r, g, b, glow, kind.
static const GtaGfxHallArchP32Box kGtaGfxHallArchP32Boxes[
    GFX_HALL_ARCH_P32_BOX_COUNT] = {
    // --- 1) Wandpilaster (8): z = 0..5,80, Vorsprung 0,22 m.
    {-12.200f, 7.9275f, 0.00f, 0.600f, 0.345f, 5.80f, 196, 184, 158, 0, GFX_HALL_ARCH_KIND_PILASTER}, // Nord West
    { 12.200f, 7.9275f, 0.00f, 0.600f, 0.345f, 5.80f, 196, 184, 158, 0, GFX_HALL_ARCH_KIND_PILASTER}, // Nord Ost
    { 13.9275f, -4.50f, 0.00f, 0.345f, 0.600f, 5.80f, 196, 184, 158, 0, GFX_HALL_ARCH_KIND_PILASTER}, // Ost Sued
    { 13.9275f, -1.80f, 0.00f, 0.345f, 0.600f, 5.80f, 196, 184, 158, 0, GFX_HALL_ARCH_KIND_PILASTER}, // Ost Mitte
    { 13.9275f,  3.00f, 0.00f, 0.345f, 0.600f, 5.80f, 196, 184, 158, 0, GFX_HALL_ARCH_KIND_PILASTER}, // Ost Nord
    {-13.9275f, -4.50f, 0.00f, 0.345f, 0.600f, 5.80f, 196, 184, 158, 0, GFX_HALL_ARCH_KIND_PILASTER}, // West Sued
    {-13.9275f,  0.20f, 0.00f, 0.345f, 0.600f, 5.80f, 196, 184, 158, 0, GFX_HALL_ARCH_KIND_PILASTER}, // West Mitte
    {-13.9275f,  3.00f, 0.00f, 0.345f, 0.600f, 5.80f, 196, 184, 158, 0, GFX_HALL_ARCH_KIND_PILASTER}, // West Nord

    // --- 2) Emporen-Galerie Nordwand (16).
    { 0.00f, 6.85f, 3.15f, 19.00f, 2.10f, 0.20f, 110, 116, 124, 0, GFX_HALL_ARCH_KIND_DECK}, // Deckplatte
    {-8.90f, 7.55f, 0.00f, 0.24f, 0.24f, 3.15f, 84, 90, 98, 0, GFX_HALL_ARCH_KIND_SUPPORT}, // Stuetze NW
    {-2.20f, 7.55f, 0.00f, 0.24f, 0.24f, 3.15f, 84, 90, 98, 0, GFX_HALL_ARCH_KIND_SUPPORT}, // Stuetze WM
    { 2.20f, 7.55f, 0.00f, 0.24f, 0.24f, 3.15f, 84, 90, 98, 0, GFX_HALL_ARCH_KIND_SUPPORT}, // Stuetze OM
    { 8.90f, 7.55f, 0.00f, 0.24f, 0.24f, 3.15f, 84, 90, 98, 0, GFX_HALL_ARCH_KIND_SUPPORT}, // Stuetze NO
    { 0.00f, 5.88f, 4.27f, 18.80f, 0.08f, 0.08f, 140, 148, 156, 0, GFX_HALL_ARCH_KIND_RAIL}, // Front-Handlauf
    { 0.00f, 5.82f, 3.83f, 18.88f, 0.05f, 0.06f, 140, 148, 156, 0, GFX_HALL_ARCH_KIND_RAIL}, // Front-Mittellauf
    {-9.44f, 6.33f, 4.27f, 0.08f, 1.00f, 0.08f, 140, 148, 156, 0, GFX_HALL_ARCH_KIND_RAIL}, // West-Handlauf
    {-9.505f, 6.33f, 3.83f, 0.05f, 1.00f, 0.06f, 140, 148, 156, 0, GFX_HALL_ARCH_KIND_RAIL}, // West-Mittellauf
    { 9.44f, 6.85f, 4.27f, 0.08f, 2.02f, 0.08f, 140, 148, 156, 0, GFX_HALL_ARCH_KIND_RAIL}, // Ost-Handlauf
    {-7.50f, 5.88f, 3.35f, 0.07f, 0.07f, 0.92f, 140, 148, 156, 0, GFX_HALL_ARCH_KIND_POST}, // Pfosten W
    {-2.50f, 5.88f, 3.35f, 0.07f, 0.07f, 0.92f, 140, 148, 156, 0, GFX_HALL_ARCH_KIND_POST}, // Pfosten WM
    { 2.50f, 5.88f, 3.35f, 0.07f, 0.07f, 0.92f, 140, 148, 156, 0, GFX_HALL_ARCH_KIND_POST}, // Pfosten OM
    { 7.50f, 5.88f, 3.35f, 0.07f, 0.07f, 0.92f, 140, 148, 156, 0, GFX_HALL_ARCH_KIND_POST}, // Pfosten O
    {-9.65f, 6.95f, 0.00f, 0.08f, 0.10f, 3.35f, 100, 106, 114, 0, GFX_HALL_ARCH_KIND_LADDER}, // Leiter-Schiene S
    {-9.65f, 7.40f, 0.00f, 0.08f, 0.10f, 3.35f, 100, 106, 114, 0, GFX_HALL_ARCH_KIND_LADDER}, // Leiter-Schiene N

    // --- 3) Tuerzargen (12): je 2 Pfosten + Sturz 2,45..2,58 m.
    // F1 Schlafzimmer in W1: Oeffnung x = -4,60..-3,225.
    {-4.66f, 0.80f, 0.00f, 0.12f, 0.31f, 2.45f, 120, 90, 52, 0, GFX_HALL_ARCH_KIND_DOOR_JAMB}, // F1 Pfosten W
    {-3.165f, 0.80f, 0.00f, 0.12f, 0.31f, 2.45f, 120, 90, 52, 0, GFX_HALL_ARCH_KIND_DOOR_JAMB}, // F1 Pfosten O
    {-3.9575f, 0.80f, 2.45f, 1.405f, 0.31f, 0.13f, 138, 104, 60, 0, GFX_HALL_ARCH_KIND_DOOR_HEAD}, // F1 Sturz
    // F2 Kueche in W3: Oeffnung y = 1,40..2,40.
    {5.20f, 1.34f, 0.00f, 0.31f, 0.12f, 2.45f, 120, 90, 52, 0, GFX_HALL_ARCH_KIND_DOOR_JAMB}, // F2 Pfosten S
    {5.20f, 2.46f, 0.00f, 0.31f, 0.12f, 2.45f, 120, 90, 52, 0, GFX_HALL_ARCH_KIND_DOOR_JAMB}, // F2 Pfosten N
    {5.20f, 1.90f, 2.45f, 0.31f, 1.24f, 0.13f, 138, 104, 60, 0, GFX_HALL_ARCH_KIND_DOOR_HEAD}, // F2 Sturz
    // F3 Duschen in W4: Oeffnung x = 5,55..6,60 am Westende.
    {5.49f, -1.20f, 0.00f, 0.12f, 0.31f, 2.45f, 120, 90, 52, 0, GFX_HALL_ARCH_KIND_DOOR_JAMB}, // F3 Pfosten W
    {6.66f, -1.20f, 0.00f, 0.12f, 0.31f, 2.45f, 120, 90, 52, 0, GFX_HALL_ARCH_KIND_DOOR_JAMB}, // F3 Pfosten O
    {6.075f, -1.20f, 2.45f, 1.29f, 0.31f, 0.13f, 138, 104, 60, 0, GFX_HALL_ARCH_KIND_DOOR_HEAD}, // F3 Sturz
    // F4 Werkstatt-Aisle an W2-Suedkante: Oeffnung y = -0,40..0,96.
    {-3.10f, 1.02f, 0.00f, 0.31f, 0.12f, 2.45f, 120, 90, 52, 0, GFX_HALL_ARCH_KIND_DOOR_JAMB}, // F4 Pfosten N
    {-3.10f, -0.46f, 0.00f, 0.31f, 0.12f, 2.45f, 120, 90, 52, 0, GFX_HALL_ARCH_KIND_DOOR_JAMB}, // F4 Pfosten S
    {-3.10f, 0.28f, 2.45f, 0.31f, 1.48f, 0.13f, 138, 104, 60, 0, GFX_HALL_ARCH_KIND_DOOR_HEAD}, // F4 Sturz

    // --- 4) Hohe Einrichtung (12).
    // 2 Spinde Ostwand: Korpus 0..1,95 + Krone 1,95..2,05 m.
    {13.45f, -3.15f, 0.00f, 0.60f, 0.80f, 1.95f, 128, 96, 58, 0, GFX_HALL_ARCH_KIND_SPIND}, // Spind 1 Korpus
    {13.45f, -3.15f, 1.95f, 0.66f, 0.86f, 0.10f, 104, 76, 44, 0, GFX_HALL_ARCH_KIND_SPIND}, // Spind 1 Krone
    {13.45f, -6.30f, 0.00f, 0.60f, 0.80f, 1.95f, 128, 96, 58, 0, GFX_HALL_ARCH_KIND_SPIND}, // Spind 2 Korpus
    {13.45f, -6.30f, 1.95f, 0.66f, 0.86f, 0.10f, 104, 76, 44, 0, GFX_HALL_ARCH_KIND_SPIND}, // Spind 2 Krone
    // Hohes Regal unter der Empore (Nordwand, x = 3,4): 2,20 m.
    {2.86f, 7.55f, 0.00f, 0.12f, 0.45f, 2.20f, 140, 108, 66, 0, GFX_HALL_ARCH_KIND_REGAL}, // Regal Pfosten W
    {3.94f, 7.55f, 0.00f, 0.12f, 0.45f, 2.20f, 140, 108, 66, 0, GFX_HALL_ARCH_KIND_REGAL}, // Regal Pfosten O
    {3.40f, 7.72f, 0.00f, 0.96f, 0.06f, 2.20f, 124, 94, 56, 0, GFX_HALL_ARCH_KIND_REGAL}, // Regal Rueckwand
    {3.40f, 7.5075f, 1.06f, 0.96f, 0.365f, 0.08f, 140, 108, 66, 0, GFX_HALL_ARCH_KIND_REGAL}, // Regal Bord
    // Empfangs-Aufsatz auf Ost-Anmeldetisch: Oberkante 1,88 m.
    {-6.67f, -4.50f, 0.874f, 0.08f, 0.08f, 0.906f, 106, 78, 46, 0, GFX_HALL_ARCH_KIND_TRESEN}, // Tresen Pfosten W (600: auf D2-Platte 0.874)
    {-5.63f, -4.50f, 0.874f, 0.08f, 0.08f, 0.906f, 106, 78, 46, 0, GFX_HALL_ARCH_KIND_TRESEN}, // Tresen Pfosten O (600)
    {-6.15f, -4.50f, 1.02f, 0.96f, 0.04f, 0.66f, 168, 198, 208, 0, GFX_HALL_ARCH_KIND_TRESEN}, // Tresen Glas (600)
    {-6.15f, -4.50f, 1.78f, 1.12f, 0.14f, 0.10f, 128, 96, 58, 0, GFX_HALL_ARCH_KIND_TRESEN}, // Tresen Balken (600)
};

static inline void gtaGfxHallArchP32Build(void) {
    int before = numCpuBoxes;
    int i;
    FrameLab522 lab522(kLab522HCx, kLab522HCy, kLab522A); // LAB522: Tabellen lokal, Welt gedreht
    for (i = 0; i < GFX_HALL_ARCH_P32_BOX_COUNT; i++) {
        const GtaGfxHallArchP32Box *b = &kGtaGfxHallArchP32Boxes[i];
        if (numCpuBoxes >= MAX_CPU_BOXES - 64) return; // Pool-Wache aktive Linie (24576)
        lab522.box(b->x, b->y, b->z0, b->w, b->d, b->h,
                   makeColor(b->r, b->g, b->b), -1, -1, 0,
                   makeColor(b->r, b->g, b->b), b->glow);
    }
    printf("gta gfx hall arch p32 built boxes=%d\n", numCpuBoxes - before);
    fflush(stdout);
}

#endif // ASYLHEIM_GTA_PS2_GFX_HALL_ARCH_P32_H
