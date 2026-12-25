// LAB522: Build-Schleife im LAB-03-Hallenframe (Tabellen lokal).
// PS2-Grafik Pfeiler 11: Liebevolle Innenraum-Details in der LAB-Haupthalle.
// Reines C++98 (ee-g++ 3.2.3), kein Heap, kein STL: nur eine const-Tabelle
// und eine Bau-Schleife ueber die Helfer der Hauptdatei (makeColor,
// addBox, addGlowBox, cpuBoxes, numCpuBoxes, lastCpuBoxIdx). Wird erst
// nach deren Definition eingebunden und in buildRoom() vor dem
// Spieler-Block aufgerufen, damit die Boxen automatisch im
// gta_far_render-Grid landen. Statisch: 0 Laufzeit-Kosten je Bild.
//
// Budget: exakt 46 Boxen (<= 48), 0 wallCols (reine Deko, keine neue
// Kollision), keine Texturen, keine Meshes.
// 581: Die 16 Pflanzen-Boxen (Kind 7..10) werden nicht mehr gebaut
// (Wuerfel-Look); stattdessen 4x MESH_POT-Mesh (Terrakotta + Blattfaecher,
// gen_furniture581.py) an denselben Ecken, s. Build-Schleife unten. Damit
// 30 Boxen + 4 Meshes. Tabellen-Eintraege Kind>=7 bleiben Positionsdoku.
//
// Hallen-Innenmasse (aus buildRoom() in main_ps2.cpp auf 3dc39e2
// + scene_tweaks.h):
//   Boden 28,4 x 16,4 m, Oberkante z = 0; Innenflaechen der Waende
//   x = -13,975..13,975, y = -7,975..7,975 (Wandmitten +-14,15/+-8,15,
//   Dicke 0,35 m). Bestehende Sockelleiste unten reicht bis 0,14 m
//   hoch. Querbalken-Unterseite z = 5,80 m (Binder 5,80..6,20 m,
//   Pfetten 6,20..6,36 m, Dachdeck-Oberkante 6,54 m, wt-172).
//   Suedtuer-Luecke x = -1,7..1,7 in
//   y = -8,15 mit PHYSISCHER Doppeltuer (registerDoor "heim-halle",
//   Angel (+-1,7,-8,15), Blattlaenge 1,7 m, Hoehe 2,55 m): die
//   Fluegel schwenken bei Annaeherung um 1,85 rad (106 Grad) NACH
//   INNEN (updateDoors) - Schwenksektoren Radius 1,7 m um die
//   Angeln bleiben 100 % frei (keine Laeufer-, Leisten- oder
//   Pflanzenbox in einem Sektor; _test prueft das exakt).
//   Spieler-Start (0,-4,8) mit Blick nach Norden (+y).
//   Verdrahtung (aktive Linie): Include vor buildRoom(), Aufruf
//   beim Weltaufbau direkt nach portBuildDressing(), also VOR
//   dem Spieler-Block (playerCpuStart) - statischer Bereich.
//   Zonenmatten (GUI) liegen als 0,04..0,21 m hohe Flaechen im Raum;
//   alle Boden-Laeufer hier liegen ausschliesslich auf freiem Boden.
//
// Inhalt (46 Boxen):
//   1) 6 Decken-Lichtbaender = 12 Boxen: Metallgehaeuse (3,60 x 0,42 m,
//      Oberkante z = 5,78 m, 0,02 m unter den Querbalken bei y = -3/0/3)
//      plus warmweisses Leuchtpanel (255,246,220, glow = 1) darunter.
//      Die Baender stehen bei x = +-4,5 m und beruehren die sechs
//      bestehenden Pendelleuchten (x = -8/0/8, y = +-3) nicht.
//   2) 4 farbige Wand-Sockelleisten (0,04 m vor der Wandflaechen,
//      z = 0,18..0,32 m ueber der Bestandssockelleiste) und 3 gerahmte
//      Aushang-Tafeln (dunkler Rahmen + helles Blatt, Rueckseite
//      0,04 m vor der Wand): Hausordnung West, Essensplan Nord,
//      Deutschkurs Ost. Die Suedleiste beginnt erst oestlich des
//      rechten Tuer-Schwenksektors (x >= 2,2 m) und endet vor der
//      Synagogen-Luecke (x <= 8,7 m). = 10 Boxen.
//   3) 4 Boden-Laeufer = je hellem Saum unten + Hauptflaeche oben
//      (Hauptflaeche: Mitte z = 0,035 m, Halbmass hz = 0,012 m, also
//      z0 = 0,023 m, keine Beruehrung mit dem Boden z = 0): Mittelgang
//      Nord-Sued, vor ANMELDUNG, vor KUECHE und vor WERKSTATT.
//      Alle vier liegen vollstaendig auf zonenfreiem Boden und sind
//      untereinander disjunkt. Dunkelblau/Ocker im Wechsel.
//   4) 4 Zimmerpflanzen in Terrakotta-Kuebeln in den Hallenecken =
//      je 4 Boxen (Topf, Erde, Blattstufe 1, Blattstufe 2): NW, NO,
//      SW, SO. Kuebel stehen mit z0 = 0 wie alle Bestandsmoebel (die
//      Ecken ueber den Zonenmatten SCHLAF/POLIZEI senken sich wie die
//      Betten in die Matte, keine koinzidente Oberseite). Jede Pflanze
//      haelt >= 1,2 m Abstand (Mitte zu Mitte) zu Betten, Stationen
//      und dem Spieler-Start; engste Stelle ist der Kuehlschrank im
//      NO mit 1,27 m.
#ifndef ASYLHEIM_GTA_PS2_GFX_HALL_INTERIOR_H
#define ASYLHEIM_GTA_PS2_GFX_HALL_INTERIOR_H

// Box-Arten der Tabelle (nur Doku und Test, keine Logik im Spiel).
#define GFX_HALL_KIND_LIGHT_HOUSE 0
#define GFX_HALL_KIND_LIGHT_PANEL 1
#define GFX_HALL_KIND_SKIRTING    2
#define GFX_HALL_KIND_BOARD_FRAME 3
#define GFX_HALL_KIND_BOARD_SHEET 4
#define GFX_HALL_KIND_RUNNER_SEAM 5
#define GFX_HALL_KIND_RUNNER_MAIN 6
#define GFX_HALL_KIND_PLANT_POT   7
#define GFX_HALL_KIND_PLANT_SOIL  8
#define GFX_HALL_KIND_PLANT_LEAF1 9
#define GFX_HALL_KIND_PLANT_LEAF2 10

#define GFX_HALL_INTERIOR_BOX_COUNT 46

struct GtaGfxHallInteriorBox {
    float x, y, z0, w, d, h;
    int r, g, b;
    int glow; // 1 = Leuchtflaeche ueber das glow-Flag der Hauptdatei
    int kind; // siehe GFX_HALL_KIND_*
};

// 46 Boxen: 12 Deckenleuchten, 4 Sockelleisten + 6 Tafel-Boxen,
// 8 Laeufer-Boxen, 16 Pflanzen-Boxen. Alle innerhalb
// x = -13,975..13,975, y = -7,975..7,975, z = 0..5,78.
// Tafeln sitzen mit der Mitte auf Augenhoehe z = 1,55 m.
static const GtaGfxHallInteriorBox kGtaGfxHallInteriorBoxes[
    GFX_HALL_INTERIOR_BOX_COUNT] = {
    // --- 1) Decken-Lichtbaender (12): Gehaeuse + Panel je Band.
    // --- y = -3/0/3 liegt unter den Querbalken (Unterkante 5,80 m).
    {-4.50f, -3.00f, 5.66f, 3.60f, 0.42f, 0.12f,  92,  96, 100, 0, GFX_HALL_KIND_LIGHT_HOUSE}, // Band SW Gehaeuse
    {-4.50f, -3.00f, 5.54f, 3.30f, 0.30f, 0.12f, 255, 246, 220, 1, GFX_HALL_KIND_LIGHT_PANEL}, // Band SW Panel
    { 4.50f, -3.00f, 5.66f, 3.60f, 0.42f, 0.12f,  92,  96, 100, 0, GFX_HALL_KIND_LIGHT_HOUSE}, // Band SO Gehaeuse
    { 4.50f, -3.00f, 5.54f, 3.30f, 0.30f, 0.12f, 255, 246, 220, 1, GFX_HALL_KIND_LIGHT_PANEL}, // Band SO Panel
    {-4.50f,  0.00f, 5.66f, 3.60f, 0.42f, 0.12f,  92,  96, 100, 0, GFX_HALL_KIND_LIGHT_HOUSE}, // Band W Mitte Gehaeuse
    {-4.50f,  0.00f, 5.54f, 3.30f, 0.30f, 0.12f, 255, 246, 220, 1, GFX_HALL_KIND_LIGHT_PANEL}, // Band W Mitte Panel
    { 4.50f,  0.00f, 5.66f, 3.60f, 0.42f, 0.12f,  92,  96, 100, 0, GFX_HALL_KIND_LIGHT_HOUSE}, // Band O Mitte Gehaeuse
    { 4.50f,  0.00f, 5.54f, 3.30f, 0.30f, 0.12f, 255, 246, 220, 1, GFX_HALL_KIND_LIGHT_PANEL}, // Band O Mitte Panel
    {-4.50f,  3.00f, 5.66f, 3.60f, 0.42f, 0.12f,  92,  96, 100, 0, GFX_HALL_KIND_LIGHT_HOUSE}, // Band NW Gehaeuse
    {-4.50f,  3.00f, 5.54f, 3.30f, 0.30f, 0.12f, 255, 246, 220, 1, GFX_HALL_KIND_LIGHT_PANEL}, // Band NW Panel
    { 4.50f,  3.00f, 5.66f, 3.60f, 0.42f, 0.12f,  92,  96, 100, 0, GFX_HALL_KIND_LIGHT_HOUSE}, // Band NO Gehaeuse
    { 4.50f,  3.00f, 5.54f, 3.30f, 0.30f, 0.12f, 255, 246, 220, 1, GFX_HALL_KIND_LIGHT_PANEL}, // Band NO Panel

    // --- 2) Wand-Sockelleisten (4) und Aushang-Tafeln (3 x 2).
    // --- Rueckseite je 0,04 m vor der Wand-Innenflaeche.
    { 0.00f,  7.915f, 0.18f, 20.00f, 0.04f, 0.14f, 190, 140,  70, 0, GFX_HALL_KIND_SKIRTING}, // Nordleiste Ocker
    {13.915f,  4.50f, 0.18f,  0.04f, 6.00f, 0.14f,  54,  96, 110, 0, GFX_HALL_KIND_SKIRTING}, // Ostleiste Petrol
    { 5.45f, -7.915f, 0.18f,  6.50f, 0.04f, 0.14f, 150,  72,  52, 0, GFX_HALL_KIND_SKIRTING}, // Suedleiste Rotbraun
    {-13.915f, 0.00f, 0.18f,  0.04f, 12.00f, 0.14f, 110, 130,  96, 0, GFX_HALL_KIND_SKIRTING}, // Westleiste Salbei
    {-13.905f, -2.00f, 1.08f, 0.06f, 1.50f, 0.95f,  62,  48,  36, 0, GFX_HALL_KIND_BOARD_FRAME}, // Hausordnung Rahmen West
    {-13.860f, -2.00f, 1.18f, 0.03f, 1.30f, 0.75f, 238, 232, 210, 0, GFX_HALL_KIND_BOARD_SHEET}, // Hausordnung Blatt
    { 6.00f,  7.905f, 1.08f, 1.50f, 0.06f, 0.95f,  62,  48,  36, 0, GFX_HALL_KIND_BOARD_FRAME}, // Essensplan Rahmen Nord
    { 6.00f,  7.860f, 1.18f, 1.30f, 0.03f, 0.75f, 246, 224, 150, 0, GFX_HALL_KIND_BOARD_SHEET}, // Essensplan Blatt
    {13.905f,  5.20f, 1.08f, 0.06f, 1.50f, 0.95f,  62,  48,  36, 0, GFX_HALL_KIND_BOARD_FRAME}, // Deutschkurs Rahmen Ost
    {13.860f,  5.20f, 1.18f, 0.03f, 1.30f, 0.75f, 200, 216, 224, 0, GFX_HALL_KIND_BOARD_SHEET}, // Deutschkurs Blatt

    // --- 3) Boden-Laeufer (8): Saum (unten, 0,16 m breiter) + Haupt-\n    // --- flaeche (oben, Mitte z = 0,035 m, hz = 0,012 m).
    { 0.50f, -2.20f, 0.011f, 1.76f, 3.56f, 0.012f, 228, 218, 188, 0, GFX_HALL_KIND_RUNNER_SEAM}, // Mittelgang Saum
    { 0.50f, -2.20f, 0.023f, 1.60f, 3.40f, 0.024f,  44,  62, 110, 0, GFX_HALL_KIND_RUNNER_MAIN}, // Mittelgang Blau
    {-8.00f, -1.20f, 0.011f, 4.56f, 1.26f, 0.012f, 228, 218, 188, 0, GFX_HALL_KIND_RUNNER_SEAM}, // Anmeldung Saum
    {-8.00f, -1.20f, 0.023f, 4.40f, 1.10f, 0.024f, 176, 132,  64, 0, GFX_HALL_KIND_RUNNER_MAIN}, // Anmeldung Ocker
    { 5.50f,  0.60f, 0.011f, 3.56f, 1.36f, 0.012f, 228, 218, 188, 0, GFX_HALL_KIND_RUNNER_SEAM}, // Kueche Saum
    { 5.50f,  0.60f, 0.023f, 3.40f, 1.20f, 0.024f,  44,  62, 110, 0, GFX_HALL_KIND_RUNNER_MAIN}, // Kueche Blau
    {-2.35f,  2.50f, 0.011f, 1.06f, 3.76f, 0.012f, 228, 218, 188, 0, GFX_HALL_KIND_RUNNER_SEAM}, // Werkstatt Saum
    {-2.35f,  2.50f, 0.023f, 0.90f, 3.60f, 0.024f, 176, 132,  64, 0, GFX_HALL_KIND_RUNNER_MAIN}, // Werkstatt Ocker

    // --- 4) Zimmerpflanzen in den Ecken (16): Topf + Erde + 2 Stufen.
    {-13.35f,  7.35f, 0.00f, 0.52f, 0.52f, 0.42f, 176,  96,  64, 0, GFX_HALL_KIND_PLANT_POT},  // NW Topf
    {-13.35f,  7.35f, 0.42f, 0.44f, 0.44f, 0.05f,  74,  54,  38, 0, GFX_HALL_KIND_PLANT_SOIL}, // NW Erde
    {-13.35f,  7.35f, 0.47f, 0.78f, 0.78f, 0.42f,  70, 130,  74, 0, GFX_HALL_KIND_PLANT_LEAF1}, // NW Blatt 1
    {-13.35f,  7.35f, 0.89f, 0.52f, 0.52f, 0.42f,  96, 158,  88, 0, GFX_HALL_KIND_PLANT_LEAF2}, // NW Blatt 2
    { 13.35f,  7.45f, 0.00f, 0.52f, 0.52f, 0.42f, 176,  96,  64, 0, GFX_HALL_KIND_PLANT_POT},  // NO Topf
    { 13.35f,  7.45f, 0.42f, 0.44f, 0.44f, 0.05f,  74,  54,  38, 0, GFX_HALL_KIND_PLANT_SOIL}, // NO Erde
    { 13.35f,  7.45f, 0.47f, 0.78f, 0.78f, 0.42f,  70, 130,  74, 0, GFX_HALL_KIND_PLANT_LEAF1}, // NO Blatt 1
    { 13.35f,  7.45f, 0.89f, 0.52f, 0.52f, 0.42f,  96, 158,  88, 0, GFX_HALL_KIND_PLANT_LEAF2}, // NO Blatt 2
    {-13.35f, -7.35f, 0.00f, 0.52f, 0.52f, 0.42f, 176,  96,  64, 0, GFX_HALL_KIND_PLANT_POT},  // SW Topf
    {-13.35f, -7.35f, 0.42f, 0.44f, 0.44f, 0.05f,  74,  54,  38, 0, GFX_HALL_KIND_PLANT_SOIL}, // SW Erde
    {-13.35f, -7.35f, 0.47f, 0.78f, 0.78f, 0.42f,  70, 130,  74, 0, GFX_HALL_KIND_PLANT_LEAF1}, // SW Blatt 1
    {-13.35f, -7.35f, 0.89f, 0.52f, 0.52f, 0.42f,  96, 158,  88, 0, GFX_HALL_KIND_PLANT_LEAF2}, // SW Blatt 2
    { 13.35f, -7.35f, 0.00f, 0.52f, 0.52f, 0.42f, 176,  96,  64, 0, GFX_HALL_KIND_PLANT_POT},  // SO Topf
    { 13.35f, -7.35f, 0.42f, 0.44f, 0.44f, 0.05f,  74,  54,  38, 0, GFX_HALL_KIND_PLANT_SOIL}, // SO Erde
    { 13.35f, -7.35f, 0.47f, 0.78f, 0.78f, 0.42f,  70, 130,  74, 0, GFX_HALL_KIND_PLANT_LEAF1}, // SO Blatt 1
    { 13.35f, -7.35f, 0.89f, 0.52f, 0.52f, 0.42f,  96, 158,  88, 0, GFX_HALL_KIND_PLANT_LEAF2}, // SO Blatt 2
};

static inline void gtaGfxHallInteriorBuild(void) {
    int before = numCpuBoxes;
    int i;
    FrameLab522 lab522(kLab522HCx, kLab522HCy, kLab522A); // LAB522: Tabellen lokal, Welt gedreht
    for (i = 0; i < GFX_HALL_INTERIOR_BOX_COUNT; i++) {
        const GtaGfxHallInteriorBox *b = &kGtaGfxHallInteriorBoxes[i];
        if (b->kind >= GFX_HALL_KIND_PLANT_POT) continue; // 581: Pflanzen als Mesh unten
        if (numCpuBoxes >= MAX_CPU_BOXES - 64) return; // Pool-Wache aktive Linie (24576)
        lab522.box(b->x, b->y, b->z0, b->w, b->d, b->h,
                   makeColor(b->r, b->g, b->b), -1, -1, 0,
                   makeColor(b->r, b->g, b->b), b->glow);
    }
    // 581: 4 Zimmerpflanzen als MESH_POT (581-Blattfaecher) an den Tabellen-Ecken.
    // Alt: Topf 0,52 m / Blattstufe1 0,78 m / Gesamthoehe 1,31 m. Neu: Scale
    // 2.45/2.4 -> Topf-Ø ~0,45 m, Blattreichweite ~0,39 m, Hoehe ~1,22 m
    // (Fussabdruck wie alt, Wandabstand >= 0,20 m, keine neue Kollision).
    lab522.mesh(MESH_POT, -13.35f,  7.35f, 0.0f, 0.3f, 2.45f, 2.45f, 2.40f, 128, 128, 128, 30.0f);
    lab522.mesh(MESH_POT,  13.35f,  7.45f, 0.0f, 1.9f, 2.45f, 2.45f, 2.40f, 128, 128, 128, 30.0f); // 600: Blattfaecher frei von Ostwand
    lab522.mesh(MESH_POT, -13.35f, -7.35f, 0.0f, 3.8f, 2.45f, 2.45f, 2.40f, 128, 128, 128, 30.0f);
    lab522.mesh(MESH_POT,  13.35f, -7.35f, 0.0f, 5.2f, 2.45f, 2.45f, 2.40f, 128, 128, 128, 30.0f); // 600
    printf("gta gfx hall interior built boxes=%d\n", numCpuBoxes - before);
    fflush(stdout);
}

#endif // ASYLHEIM_GTA_PS2_GFX_HALL_INTERIOR_H
