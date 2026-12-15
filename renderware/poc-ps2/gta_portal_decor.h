// GTA-Portal-Interieur-Dekor: warme Einbauten und Lichtleisten fuer
// die fuenf abgetrennten Portalraeume (x = 400 + 60*i, y = 0).
// Layout-Vertrag wie die Portal-Huelle: 14 x 10 m, Tuerluecke 1,8 m
// in der Suedwand (y = -5), Eintritt bei (cx, -3,3). Jede Deko-Box
// liegt innerhalb [cx-6,5 .. cx+6,5, -4,5 .. 4,5, 0 .. 3,0] und
// laesst den Laufweg vor der Tuer (|dx| < 0,95, y < -2,8) sowie die
// Thekenfront frei. Budget: 116 Boxen gesamt (hoechstens 27 je
// Raum), keine einzige neue Wandkollision (0 wallCols) - reine
// Deko ueber addBoxPTex, Leuchtflaechen ueber das glow-Flag.
// Privathaus (i = 4): Basis der Stufe 1 immer sichtbar; Luxus der
// Stufen 2 (Buecherregal, groesserer Fernseher, Sessel) und 3
// (Pflanze, Wandregal mit Vase) schaltet
// gtaPortalDecorRefreshHouse(privHausLv) per hidden-Flag um.
// Dieser Header haengt von den Helfern der Hauptdatei ab
// (makeColor, addBoxPTex, cpuBoxes, numCpuBoxes, lastCpuBoxIdx,
// TEX_WOOD) und wird erst nach deren Definition eingebunden.
#ifndef ASYLHEIM_GTA_PORTAL_DECOR_H
#define ASYLHEIM_GTA_PORTAL_DECOR_H

static const float kPortalDecorOffX[5] = {400.0f, 460.0f, 520.0f, 580.0f, 640.0f};
static const int kGtaPortalDecorInteriors = 5;

// Eine Deko-Box: dx relativ zur Raummitte cx, y/z0 absolut.
struct GtaPortalDecorBox {
    float dx, y, z0, w, d, h;
    int r, g, b;
    int pattern;              // 0 einfach, 2 Streifen, 3 Bretter, 4 Stein, 5 Rauten
    int r2, g2, b2;           // Musterfarbe B
    int texTop, texSide;      // -1 = keine Bildtextur
    int glow;                 // 1 = Leuchtflaeche (abends/nachts hell)
    int lvl;                  // 0 Basis, 2 = Haus-Stufe 2, 3 = Haus-Stufe 3
};

// --- 0 Sparkasse (x = 400): Rotband, Geldautomat, Tresenglas, Bank,
// --- Marmorlaeufer, zwei warme Deckenleisten. 19 Boxen.
static const GtaPortalDecorBox kGtaPortalDecorSparkasse[] = {
    { 0.00f,  4.44f, 1.15f, 10.00f, 0.10f, 0.55f, 198,  40,  50, 0, 198,  40,  50, -1, -1, 0, 0}, // rotes Akzentband Nordwand
    { 0.00f,  4.44f, 0.18f, 10.00f, 0.10f, 0.30f, 150,  32,  42, 0, 150,  32,  42, -1, -1, 0, 0}, // dunkles Band darunter
    {-6.05f, -1.50f, 0.00f,  0.80f, 1.40f, 1.60f,  58,  64,  78, 0,  58,  64,  78, -1, -1, 0, 0}, // Geldautomat-Kiosk Westwand
    {-5.63f, -1.50f, 0.95f,  0.06f, 0.90f, 0.55f, 120, 220, 190, 0, 120, 220, 190, -1, -1, 1, 0}, // leuchtender ATM-Bildschirm
    {-5.63f, -1.50f, 0.45f,  0.06f, 0.50f, 0.12f, 198, 152,  64, 0, 198, 152,  64, -1, -1, 0, 0}, // Kartenschlitz Gold
    {-2.00f,  2.40f, 1.14f,  3.60f, 0.08f, 0.55f, 196, 216, 222, 0, 196, 216, 222, -1, -1, 0, 0}, // Milchglas-Trenner links
    { 2.00f,  2.40f, 1.14f,  3.60f, 0.08f, 0.55f, 196, 216, 222, 0, 196, 216, 222, -1, -1, 0, 0}, // Milchglas-Trenner rechts
    { 6.15f, -2.00f, 0.45f,  0.60f, 2.40f, 0.12f, 118,  90,  58, 3,  94,  70,  44, -1, TEX_WOOD, 0, 0}, // Wartebank Sitz
    { 6.40f, -2.00f, 0.57f,  0.10f, 2.40f, 0.55f, 118,  90,  58, 3,  94,  70,  44, -1, TEX_WOOD, 0, 0}, // Wartebank Lehne
    { 6.15f, -2.95f, 0.00f,  0.40f, 0.12f, 0.45f,  58,  64,  78, 0,  58,  64,  78, -1, -1, 0, 0}, // Bankfuss sued
    { 6.15f, -1.05f, 0.00f,  0.40f, 0.12f, 0.45f,  58,  64,  78, 0,  58,  64,  78, -1, -1, 0, 0}, // Bankfuss nord
    { 0.00f, -1.30f, 0.02f,  2.20f, 3.40f, 0.04f, 214, 208, 196, 4, 150, 150, 142, -1, -1, 0, 0}, // Marmorlaeufer (flach)
    { 0.00f, -1.60f, 2.82f,  6.00f, 0.50f, 0.08f, 255, 226, 170, 0, 255, 226, 170, -1, -1, 1, 0}, // Deckenleiste warm sued
    { 0.00f,  1.60f, 2.82f,  6.00f, 0.50f, 0.08f, 255, 226, 170, 0, 255, 226, 170, -1, -1, 1, 0}, // Deckenleiste warm nord
    {-1.60f, -0.80f, 0.00f,  0.14f, 0.14f, 0.90f, 198, 152,  64, 0, 198, 152,  64, -1, -1, 0, 0}, // Warteschlangen-Pfosten L
    { 1.60f, -0.80f, 0.00f,  0.14f, 0.14f, 0.90f, 198, 152,  64, 0, 198, 152,  64, -1, -1, 0, 0}, // Warteschlangen-Pfosten R
    {-6.10f,  3.85f, 0.00f,  0.50f, 0.50f, 0.50f, 150,  84,  52, 0, 150,  84,  52, -1, -1, 0, 0}, // Pflanzentopf NW
    {-6.10f,  3.85f, 0.50f,  0.75f, 0.75f, 0.80f,  70, 130,  74, 0,  70, 130,  74, -1, -1, 0, 0}, // Pflanzenlaub NW
    {-6.42f,  0.60f, 1.85f,  0.10f, 0.70f, 0.70f, 255, 232, 180, 0, 255, 232, 180, -1, -1, 1, 0}, // Wanduhr leuchtend West
};

// --- 1 Baumarkt (x = 460): orange/graue Regalwochen, Farbdosen-
// --- reihe, Holzbalken, Werkzeugtafel, zwei helle Deckenleisten.
// --- 25 Boxen.
static const GtaPortalDecorBox kGtaPortalDecorBaumarkt[] = {
    {-2.50f,  1.00f, 0.00f,  6.50f, 0.90f, 1.80f, 232, 120,  40, 0, 232, 120,  40, -1, -1, 0, 0}, // Regalblock orange sued
    {-4.90f,  0.42f, 0.55f,  0.90f, 0.30f, 0.50f, 210, 208, 200, 0, 210, 208, 200, -1, -1, 0, 0}, // Ware Regal 1 west
    {-3.40f,  0.42f, 0.55f,  0.90f, 0.30f, 0.50f, 178,  58,  46, 0, 178,  58,  46, -1, -1, 0, 0}, // Ware Regal 1 mitte
    {-1.90f,  0.42f, 0.55f,  0.90f, 0.30f, 0.50f,  61, 107, 122, 0,  61, 107, 122, -1, -1, 0, 0}, // Ware Regal 1 ost
    {-2.50f,  1.00f, 1.80f,  6.70f, 1.05f, 0.09f,  52,  54,  58, 0,  52,  54,  58, -1, -1, 0, 0}, // Regalhaube 1 dunkel
    {-2.50f,  2.90f, 0.00f,  6.50f, 0.90f, 1.80f, 140, 140, 145, 0, 140, 140, 145, -1, -1, 0, 0}, // Regalblock grau nord
    {-4.90f,  2.32f, 0.55f,  0.90f, 0.30f, 0.50f, 214, 172,  64, 0, 214, 172,  64, -1, -1, 0, 0}, // Ware Regal 2 west
    {-3.40f,  2.32f, 0.55f,  0.90f, 0.30f, 0.50f, 232, 120,  40, 0, 232, 120,  40, -1, -1, 0, 0}, // Ware Regal 2 mitte
    {-1.90f,  2.32f, 0.55f,  0.90f, 0.30f, 0.50f, 120, 120, 125, 0, 120, 120, 125, -1, -1, 0, 0}, // Ware Regal 2 ost
    {-2.50f,  2.90f, 1.80f,  6.70f, 1.05f, 0.09f,  52,  54,  58, 0,  52,  54,  58, -1, -1, 0, 0}, // Regalhaube 2 dunkel
    { 1.15f,  0.35f, 0.00f,  1.40f, 0.90f, 0.12f, 150, 112,  70, 3, 118,  90,  58, -1, TEX_WOOD, 0, 0}, // Palette unter Farbdosen
    { 0.75f,  0.30f, 0.12f,  0.38f, 0.38f, 0.42f, 220,  88,  60, 0, 220,  88,  60, -1, -1, 0, 0}, // Farbdose rot
    { 1.20f,  0.30f, 0.12f,  0.38f, 0.38f, 0.42f, 240, 238, 230, 0, 240, 238, 230, -1, -1, 0, 0}, // Farbdose weiss
    { 1.62f,  0.55f, 0.12f,  0.38f, 0.38f, 0.42f,  61, 107, 122, 0,  61, 107, 122, -1, -1, 0, 0}, // Farbdose blau
    { 6.10f,  2.95f, 0.18f,  0.70f, 2.90f, 0.34f, 150, 112,  70, 3, 118,  90,  58, -1, TEX_WOOD, 0, 0}, // Holzbalken unten Ost
    { 6.10f,  2.95f, 0.62f,  0.70f, 2.90f, 0.34f, 150, 112,  70, 3, 118,  90,  58, -1, TEX_WOOD, 0, 0}, // Holzbalken mitte Ost
    { 6.10f,  2.95f, 1.06f,  0.70f, 2.90f, 0.34f, 172, 134,  88, 3, 140, 108,  70, -1, TEX_WOOD, 0, 0}, // Holzbalken oben Ost
    { 6.35f,  1.60f, 0.00f,  0.14f, 0.14f, 1.60f,  52,  54,  58, 0,  52,  54,  58, -1, -1, 0, 0}, // Regalpfosten sued
    { 6.35f,  4.30f, 0.00f,  0.14f, 0.14f, 1.60f,  52,  54,  58, 0,  52,  54,  58, -1, -1, 0, 0}, // Regalpfosten nord
    {-6.42f,  0.80f, 0.90f,  0.08f, 3.40f, 1.40f,  96,  84,  66, 3,  76,  66,  50, -1, TEX_WOOD, 0, 0}, // Werkzeugtafel Westwand
    {-6.34f, -0.15f, 1.15f,  0.06f, 0.40f, 0.55f, 170, 170, 175, 0, 170, 170, 175, -1, -1, 0, 0}, // Werkzeug 1 an Tafel
    {-6.34f,  0.80f, 1.15f,  0.06f, 0.40f, 0.55f, 232, 120,  40, 0, 232, 120,  40, -1, -1, 0, 0}, // Werkzeug 2 an Tafel
    {-6.34f,  1.75f, 1.15f,  0.06f, 0.40f, 0.55f, 170, 170, 175, 0, 170, 170, 175, -1, -1, 0, 0}, // Werkzeug 3 an Tafel
    {-1.50f, -1.70f, 2.82f,  5.00f, 0.35f, 0.08f, 228, 242, 255, 0, 228, 242, 255, -1, -1, 1, 0}, // Werkstatt-Deckenleiste sued
    {-1.50f,  1.95f, 2.82f,  5.00f, 0.35f, 0.08f, 228, 242, 255, 0, 228, 242, 255, -1, -1, 1, 0}, // Werkstatt-Deckenleiste nord
};

// --- 2 Nahversorger (x = 520): beleuchteter Kuehler, Obstinseln,
// --- Gangregale, Kassen-Trenner, zwei warme Deckenleisten. 24 Boxen.
static const GtaPortalDecorBox kGtaPortalDecorMarkt[] = {
    {-5.20f,  0.60f, 0.00f,  0.90f, 4.60f, 1.80f, 150, 112,  70, 3, 118,  90,  58, -1, TEX_WOOD, 0, 0}, // Gangregal West
    {-4.68f, -0.90f, 0.55f,  0.30f, 0.80f, 0.50f, 220, 160,  70, 0, 220, 160,  70, -1, -1, 0, 0}, // Ware Gangregal 1 sued
    {-4.68f,  0.50f, 0.55f,  0.30f, 0.80f, 0.50f, 200,  90,  70, 0, 200,  90,  70, -1, -1, 0, 0}, // Ware Gangregal 1 nord
    {-5.20f,  0.60f, 1.80f,  1.05f, 4.80f, 0.09f,  52,  54,  58, 0,  52,  54,  58, -1, -1, 0, 0}, // Regalhaube West
    {-3.30f,  0.60f, 0.00f,  0.90f, 4.60f, 1.80f,  70, 150,  80, 0,  70, 150,  80, -1, -1, 0, 0}, // Gangregal Mitte gruen
    {-2.78f, -0.90f, 0.55f,  0.30f, 0.80f, 0.50f, 120, 170, 200, 0, 120, 170, 200, -1, -1, 0, 0}, // Ware Gangregal 2 sued
    {-2.78f,  0.50f, 0.55f,  0.30f, 0.80f, 0.50f, 232, 140,  40, 0, 232, 140,  40, -1, -1, 0, 0}, // Ware Gangregal 2 nord
    {-3.30f,  0.60f, 1.80f,  1.05f, 4.80f, 0.09f,  52,  54,  58, 0,  52,  54,  58, -1, -1, 0, 0}, // Regalhaube Mitte
    { 6.00f,  0.40f, 0.00f,  0.95f, 3.20f, 2.00f, 240, 238, 228, 0, 240, 238, 228, -1, -1, 0, 0}, // Getraenkekuehler Koerper Ost
    { 5.50f, -0.35f, 0.35f,  0.06f, 1.20f, 1.40f, 170, 225, 250, 0, 170, 225, 250, -1, -1, 1, 0}, // Kuehler-Leuchtfront sued
    { 5.50f,  1.15f, 0.35f,  0.06f, 1.20f, 1.40f, 170, 225, 250, 0, 170, 225, 250, -1, -1, 1, 0}, // Kuehler-Leuchtfront nord
    { 5.50f,  0.40f, 1.82f,  0.06f, 3.00f, 0.18f,  70, 150,  80, 0,  70, 150,  80, -1, -1, 1, 0}, // Kuehler-Leuchtband oben
    {-1.90f, -1.70f, 0.00f,  3.40f, 1.10f, 0.85f, 150, 112,  70, 3, 118,  90,  58, -1, TEX_WOOD, 0, 0}, // Obstinsel Tisch
    {-3.00f, -1.70f, 0.85f,  1.00f, 0.80f, 0.30f,  92, 168,  84, 0,  92, 168,  84, -1, -1, 0, 0}, // Obstkiste gruen
    {-1.90f, -1.70f, 0.85f,  1.00f, 0.80f, 0.30f, 200,  60,  50, 0, 200,  60,  50, -1, -1, 0, 0}, // Obstkiste rot
    {-0.80f, -1.70f, 0.85f,  1.00f, 0.80f, 0.30f, 240, 200,  70, 0, 240, 200,  70, -1, -1, 0, 0}, // Obstkiste gelb
    { 3.80f,  2.70f, 1.14f,  3.20f, 0.08f, 0.50f, 196, 216, 222, 0, 196, 216, 222, -1, -1, 0, 0}, // Kassen-Trennwand Glas
    { 3.80f,  2.70f, 1.64f,  3.30f, 0.12f, 0.07f, 198, 152,  64, 0, 198, 152,  64, -1, -1, 0, 0}, // Kassen-Trennleiste Gold
    { 0.00f, -1.60f, 2.82f,  6.00f, 0.50f, 0.08f, 255, 226, 170, 0, 255, 226, 170, -1, -1, 1, 0}, // Laden-Deckenleiste sued
    { 0.00f,  1.60f, 2.82f,  6.00f, 0.50f, 0.08f, 255, 226, 170, 0, 255, 226, 170, -1, -1, 1, 0}, // Laden-Deckenleiste nord
    {-6.05f, -2.80f, 0.00f,  0.80f, 2.40f, 1.50f, 150, 112,  70, 3, 118,  90,  58, -1, TEX_WOOD, 0, 0}, // Brotregal SW
    {-5.60f, -3.30f, 0.95f,  0.25f, 0.60f, 0.30f, 214, 168,  98, 0, 214, 168,  98, -1, -1, 0, 0}, // Brotlaib sued
    {-5.60f, -2.30f, 0.95f,  0.25f, 0.60f, 0.30f, 200, 150,  80, 0, 200, 150,  80, -1, -1, 0, 0}, // Brotlaib nord
    { 5.95f, -2.60f, 0.00f,  0.90f, 0.90f, 0.55f,  61, 107, 122, 0,  61, 107, 122, -1, -1, 0, 0}, // Getraenkekiste SO
};

// --- 3 Tankstelle (x = 580): Oelflaschen-Regal, Kaffee-/Snack-
// --- Ecke, Plakatrahmen, Fussmatte, zwei helle Service-Leisten.
// --- 21 Boxen.
static const GtaPortalDecorBox kGtaPortalDecorTank[] = {
    {-6.05f,  1.60f, 0.00f,  0.75f, 3.00f, 1.60f,  52,  54,  58, 0,  52,  54,  58, -1, -1, 0, 0}, // Oelregal Westwand
    {-5.62f,  0.75f, 0.50f,  0.25f, 0.55f, 0.50f,  61, 107, 122, 0,  61, 107, 122, -1, -1, 0, 0}, // Oelflasche blau sued
    {-5.62f,  1.55f, 0.50f,  0.25f, 0.55f, 0.50f, 220, 120,  40, 0, 220, 120,  40, -1, -1, 0, 0}, // Oelflasche orange mitte
    {-5.62f,  2.40f, 0.50f,  0.25f, 0.55f, 0.50f,  61, 107, 122, 0,  61, 107, 122, -1, -1, 0, 0}, // Oelflasche blau nord
    {-5.62f,  1.55f, 1.10f,  0.25f, 0.55f, 0.50f, 220, 120,  40, 0, 220, 120,  40, -1, -1, 0, 0}, // Oelflasche orange oben
    {-3.40f,  4.05f, 0.00f,  1.10f, 0.70f, 1.70f,  52,  54,  58, 0,  52,  54,  58, -1, -1, 0, 0}, // Kaffeeautomat Nordwand
    {-3.40f,  3.68f, 1.05f,  0.75f, 0.06f, 0.55f, 255, 196, 105, 0, 255, 196, 105, -1, -1, 1, 0}, // Kaffeeautomat Leuchtfeld
    {-0.60f,  4.42f, 1.15f,  2.40f, 0.12f, 0.90f,  96,  84,  66, 3,  76,  66,  50, -1, TEX_WOOD, 0, 0}, // Snackregal Nordwand
    {-1.20f,  4.33f, 1.35f,  0.55f, 0.12f, 0.45f, 220,  60,  50, 0, 220,  60,  50, -1, -1, 0, 0}, // Snackpack rot
    {-0.10f,  4.33f, 1.35f,  0.55f, 0.12f, 0.45f, 214, 172,  64, 0, 214, 172,  64, -1, -1, 0, 0}, // Snackpack gold
    { 4.60f,  4.43f, 1.20f,  2.40f, 0.08f, 1.50f, 220, 120,  40, 0, 220, 120,  40, -1, -1, 0, 0}, // Plakatrahmen Orange NO
    { 4.60f,  4.37f, 1.50f,  1.90f, 0.06f, 0.80f, 240, 238, 228, 0, 240, 238, 228, -1, -1, 0, 0}, // Plakat Bildfeld
    { 4.60f,  4.33f, 1.62f,  1.50f, 0.05f, 0.25f,  52,  54,  58, 0,  52,  54,  58, -1, -1, 0, 0}, // Plakat Balken
    { 0.00f, -3.95f, 0.02f,  2.20f, 1.00f, 0.04f,  64,  62,  58, 2,  90,  88,  80, -1, -1, 0, 0}, // Fussmatte Eingang (flach)
    { 0.00f, -3.65f, 0.05f,  1.80f, 0.14f, 0.03f, 220, 120,  40, 0, 220, 120,  40, -1, -1, 1, 0}, // Fussmatten-Leuchtstreifen
    { 0.00f, -1.60f, 2.82f,  6.00f, 0.50f, 0.08f, 240, 248, 255, 0, 240, 248, 255, -1, -1, 1, 0}, // Service-Deckenleiste sued
    { 0.00f,  1.60f, 2.82f,  6.00f, 0.50f, 0.08f, 240, 248, 255, 0, 240, 248, 255, -1, -1, 1, 0}, // Service-Deckenleiste nord
    { 5.90f, -2.70f, 0.00f,  0.85f, 0.85f, 0.40f,  40,  42,  46, 0,  40,  42,  46, -1, -1, 0, 0}, // Reifenstapel unten SO
    { 5.90f, -2.70f, 0.40f,  0.70f, 0.70f, 0.35f,  66,  68,  72, 0,  66,  68,  72, -1, -1, 0, 0}, // Reifenstapel oben SO
    { 4.00f, -3.90f, 0.00f,  2.00f, 0.60f, 0.90f,  96, 100, 110, 0,  96, 100, 110, -1, -1, 0, 0}, // Pflegeregal SO
    { 4.00f, -3.90f, 0.90f,  1.60f, 0.40f, 0.35f, 200, 180, 120, 0, 200, 180, 120, -1, -1, 0, 0}, // Pflegeflaschen-Reihe oben
};

// --- 4 Privathaus haus1 (x = 640): gemusterter Teppich, Stehlampe,
// --- Sofa mit Couchtisch und Fernseher, gerahmtes Bild (Basis 15),
// --- Stufe 2: Buecherregal, groesserer Fernseher, Sessel (8),
// --- Stufe 3: grosse Pflanze, Wandregal mit Vase (4). 27 Boxen.
static const GtaPortalDecorBox kGtaPortalDecorHaus[] = {
    {-3.20f, -0.90f, 0.045f, 4.40f, 3.20f, 0.03f, 168,  84,  64, 5, 120,  58,  48, -1, -1, 0, 0}, // Wohnzimmerteppich Rauten (flach)
    {-4.90f, -0.90f, 0.00f,  0.95f, 2.60f, 0.50f, 120,  88,  66, 0, 120,  88,  66, -1, -1, 0, 0}, // Sofa Sitz
    {-5.45f, -0.90f, 0.00f,  0.18f, 2.60f, 0.95f, 106,  76,  56, 0, 106,  76,  56, -1, -1, 0, 0}, // Sofa Lehne West
    {-4.90f, -2.25f, 0.50f,  0.95f, 0.25f, 0.75f, 120,  88,  66, 0, 120,  88,  66, -1, -1, 0, 0}, // Sofa Armlehne sued
    {-4.90f,  0.45f, 0.50f,  0.95f, 0.25f, 0.75f, 120,  88,  66, 0, 120,  88,  66, -1, -1, 0, 0}, // Sofa Armlehne nord
    {-4.95f, -1.45f, 0.50f,  0.70f, 0.60f, 0.18f, 198, 152,  64, 0, 198, 152,  64, -1, -1, 0, 0}, // Sofakissen Gold
    {-3.30f, -0.90f, 0.38f,  1.30f, 0.70f, 0.07f, 150, 112,  70, 3, 118,  90,  58, -1, TEX_WOOD, 0, 0}, // Couchtisch Platte
    {-3.30f, -0.90f, 0.00f,  0.90f, 0.45f, 0.38f,  52,  54,  58, 0,  52,  54,  58, -1, -1, 0, 0}, // Couchtisch Koerper
    {-1.60f, -0.90f, 0.00f,  0.50f, 2.00f, 0.50f, 150, 112,  70, 3, 118,  90,  58, -1, TEX_WOOD, 0, 0}, // Medienschrank
    {-1.82f, -0.90f, 0.55f,  0.08f, 1.60f, 0.95f,  52,  54,  58, 0,  52,  54,  58, -1, -1, 0, 0}, // Fernseher Rahmen Basis
    {-1.88f, -0.90f, 0.66f,  0.04f, 1.40f, 0.72f, 150, 190, 230, 0, 150, 190, 230, -1, -1, 1, 0}, // Fernseher Bildschirm leuchtend
    {-2.55f,  1.75f, 0.00f,  0.12f, 0.12f, 1.50f,  52,  54,  58, 0,  52,  54,  58, -1, -1, 0, 0}, // Stehlampe Pfosten
    {-2.55f,  1.75f, 1.50f,  0.45f, 0.45f, 0.35f, 255, 214, 150, 0, 255, 214, 150, -1, -1, 1, 0}, // Stehlampe Schirm warm
    { 1.80f,  4.43f, 1.45f,  1.30f, 0.08f, 0.95f,  52,  54,  58, 0,  52,  54,  58, -1, -1, 0, 0}, // Bilderrahmen Nordwand
    { 1.80f,  4.37f, 1.55f,  1.10f, 0.06f, 0.75f, 120, 170, 200, 0, 120, 170, 200, -1, -1, 0, 0}, // Bildfeld Blau
    {-6.25f, -3.30f, 0.00f,  0.45f, 2.00f, 1.70f, 150, 112,  70, 3, 118,  90,  58, -1, TEX_WOOD, 0, 2}, // Buecherregal Stufe 2
    {-6.00f, -3.75f, 0.55f,  0.12f, 0.28f, 0.50f, 198,  40,  50, 0, 198,  40,  50, -1, -1, 0, 2}, // Buch rot Stufe 2
    {-6.00f, -3.30f, 0.55f,  0.12f, 0.28f, 0.50f,  61, 107, 122, 0,  61, 107, 122, -1, -1, 0, 2}, // Buch blau Stufe 2
    {-6.00f, -2.85f, 0.55f,  0.12f, 0.28f, 0.50f, 214, 172,  64, 0, 214, 172,  64, -1, -1, 0, 2}, // Buch gold Stufe 2
    {-1.98f, -0.90f, 0.62f,  0.06f, 1.95f, 1.12f,  40,  42,  46, 0,  40,  42,  46, -1, -1, 0, 2}, // Groesserer Fernseher Rahmen Stufe 2
    {-2.04f, -0.90f, 0.70f,  0.05f, 1.80f, 0.95f, 170, 210, 245, 0, 170, 210, 245, -1, -1, 1, 2}, // Groesserer Bildschirm Stufe 2
    {-3.40f,  2.20f, 0.00f,  1.00f, 0.90f, 0.45f, 120,  88,  66, 0, 120,  88,  66, -1, -1, 0, 2}, // Sessel Sitz Stufe 2
    {-3.40f,  2.68f, 0.00f,  1.00f, 0.18f, 0.80f, 106,  76,  56, 0, 106,  76,  56, -1, -1, 0, 2}, // Sessel Lehne Stufe 2
    { 6.05f, -1.40f, 0.00f,  0.50f, 0.50f, 0.55f, 150,  84,  52, 0, 150,  84,  52, -1, -1, 0, 3}, // Pflanzentopf Stufe 3
    { 6.05f, -1.40f, 0.55f,  0.80f, 0.80f, 1.00f,  60, 120,  66, 0,  60, 120,  66, -1, -1, 0, 3}, // Pflanzenlaub Stufe 3
    { 4.30f,  4.38f, 1.60f,  1.60f, 0.16f, 0.08f, 150, 112,  70, 3, 118,  90,  58, -1, TEX_WOOD, 0, 3}, // Wandregal Stufe 3
    { 4.30f,  4.32f, 1.68f,  0.30f, 0.24f, 0.45f, 214, 172,  64, 0, 214, 172,  64, -1, -1, 0, 3}, // Vase auf Regal Stufe 3
};

static const GtaPortalDecorBox *kGtaPortalDecorTables[5] = {
    kGtaPortalDecorSparkasse, kGtaPortalDecorBaumarkt, kGtaPortalDecorMarkt,
    kGtaPortalDecorTank, kGtaPortalDecorHaus};
static const int kGtaPortalDecorCounts[5] = {
    (int)(sizeof(kGtaPortalDecorSparkasse) / sizeof(GtaPortalDecorBox)),
    (int)(sizeof(kGtaPortalDecorBaumarkt) / sizeof(GtaPortalDecorBox)),
    (int)(sizeof(kGtaPortalDecorMarkt) / sizeof(GtaPortalDecorBox)),
    (int)(sizeof(kGtaPortalDecorTank) / sizeof(GtaPortalDecorBox)),
    (int)(sizeof(kGtaPortalDecorHaus) / sizeof(GtaPortalDecorBox))};

// Privathaus-Register der Stufen 2/3 (CpuBox-Indizes fuer hidden).
static int gtaPortalDecorLv2Cpu[16];
static int gtaPortalDecorLv2Num = 0;
static int gtaPortalDecorLv3Cpu[16];
static int gtaPortalDecorLv3Num = 0;

static void gtaPortalDecorRefreshHouse(int privHausLv) {
    int lv = privHausLv;
    int i;
    if (lv < 0) lv = 0;
    if (lv > 3) lv = 3;
    for (i = 0; i < gtaPortalDecorLv2Num; i++) {
        int idx = gtaPortalDecorLv2Cpu[i];
        if (idx >= 0 && idx < numCpuBoxes)
            cpuBoxes[idx].hidden = lv >= 2 ? 0 : 1;
    }
    for (i = 0; i < gtaPortalDecorLv3Num; i++) {
        int idx = gtaPortalDecorLv3Cpu[i];
        if (idx >= 0 && idx < numCpuBoxes)
            cpuBoxes[idx].hidden = lv >= 3 ? 0 : 1;
    }
}

static void gtaPortalDecorApply(int interior, float cx) {
    const GtaPortalDecorBox *tab = kGtaPortalDecorTables[interior];
    int n = kGtaPortalDecorCounts[interior];
    int i;
    for (i = 0; i < n; i++) {
        const GtaPortalDecorBox *b = &tab[i];
        if (numCpuBoxes >= 3000) return; // harte Decke, Puffer zur 3072-Grenze
        addBoxPTex(cx + b->dx, b->y, b->z0, b->w, b->d, b->h,
                   makeColor(b->r, b->g, b->b), b->pattern,
                   makeColor(b->r2, b->g2, b->b2), b->texTop, b->texSide);
        if (lastCpuBoxIdx < 0 || lastCpuBoxIdx >= numCpuBoxes) continue;
        if (b->glow) cpuBoxes[lastCpuBoxIdx].glow = 1;
        if (b->lvl == 2 && gtaPortalDecorLv2Num < 16)
            gtaPortalDecorLv2Cpu[gtaPortalDecorLv2Num++] = lastCpuBoxIdx;
        else if (b->lvl == 3 && gtaPortalDecorLv3Num < 16)
            gtaPortalDecorLv3Cpu[gtaPortalDecorLv3Num++] = lastCpuBoxIdx;
    }
}

static void gtaPortalDecorBuild(void) {
    int i;
    int before = numCpuBoxes;
    gtaPortalDecorLv2Num = 0;
    gtaPortalDecorLv3Num = 0;
    for (i = 0; i < kGtaPortalDecorInteriors; i++)
        gtaPortalDecorApply(i, kPortalDecorOffX[i]);
    gtaPortalDecorRefreshHouse(0);
    printf("gta portal decor built boxes=%d lv2=%d lv3=%d\n",
           numCpuBoxes - before, gtaPortalDecorLv2Num, gtaPortalDecorLv3Num);
    fflush(stdout);
}

#endif // ASYLHEIM_GTA_PORTAL_DECOR_H
