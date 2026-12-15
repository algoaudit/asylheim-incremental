// Illegales Gluecksspiel "ASYLANTEN-CASINO": detaillierter Roulette-
// Hinterzimmer-Tisch fuer die Halle (Kueche / Schlafraum / WC).
//
// Dieses Modul ist die reine Regel- und Tabellen-Schicht des neuen
// Casino-Dens. Die Spielsmechanik bleibt unveraendert in main_ps2.cpp
// (Lua-CFG roulette_*, rouletteColorOf, rouletteReturnTotal, Aggression,
// Abwehr-Raufelei, Beschmutzt, Melden per SELECT/L1, Spots, Trigger und
// runRouletteSelfTest). Hier liegen nur die Darstellungs-Regeln:
//
//   - Europaeische Taschenfolge (37 Taschen: 0 gruen, 18 rot, 18 schwarz,
//     streng alternierend) fuer das 3D-Rad.
//   - Wett-Layout: 36 Zahlenfelder (12 Spalten x 3 Reihen) plus die drei
//     Einsatzfelder ROT / SCHWARZ / NULL auf der gruenen Filzplatte.
//   - Prozedurale Filz-Textur (128x128): gruener Filz, Zahlenraster mit
//     roten/schwarzen Zellen und die drei Wettfelder unten. Die Pixel
//     werden zur Laufzeit in main_ps2.cpp in den GS-VRAM geladen
//     (TEX_FELT, eine neue 128x128-Textur, 32 VRAM-Pages).
//   - Animationszustand fuer Rotor, Kugel und die flackernde
//     Gluehbirne (rein arithmetisch, deterministisch pruefbar).
//   - Sichtbarkeits- und Spot-Regeln: der Den ist nur sichtbar, wenn
//     der Tisch aktiv steht (rouletteActive + gueltiger Spot). Beim
//     Checkpoint-Laden wird er wie der Tisch ruhig zurueckgesetzt
//     (kein eigener Save-Stand, keine Phantom-Zustaende).
//
// Der Host-Vertrag wie in den Schwester-Modulen: main_ps2.cpp baut die
// Tisch aus den Massen unten als CPU-Boxen (appendCpuBox, Pool-Wache),
// bewegt Rotor/Kugel/Figuren je Frame und versteckt alles bei inaktivem
// Tisch. Budget: 150 CPU-Boxen (Tisch 12, Layout 39, Rad 46, Props 23,
// Figuren 24, Lampe/Schild 6), nur sichtbar wenn aktiv, 0 wallCols,
// 0 librw-Atomics.
//
// Spinne: 0 gruen, 1 rot, 2 schwarz (identisch zu rouletteColorOf).
#ifndef GTA_GAMBLING_DEN_H
#define GTA_GAMBLING_DEN_H

#include <stddef.h>

// ------------------------------------------------------------------
// Zaehler und Box-Indizes (Build-Reihenfolge in main_ps2.cpp)
// ------------------------------------------------------------------
#define GAMBLE_DEN_POCKETS 37
#define GAMBLE_DEN_FIGURES 4
#define GAMBLE_DEN_TABLE_BOXES 12
#define GAMBLE_DEN_LAYOUT_BOXES 39 // 36 Zahlen + ROT + SCHWARZ + NULL
#define GAMBLE_DEN_WHEEL_BOXES 46  // 2 Basis + 37 Taschen + 4 Rotor + Nabe + Spindel + Kugel
#define GAMBLE_DEN_PROP_BOXES 23   // Chips, Karten, Wuerfel, Ascher, Flasche
#define GAMBLE_DEN_FIGURE_BOXES 24 // 4 Figuren x 6 Teile (2 Beine, Rumpf, Kopf, 2 Arme)
#define GAMBLE_DEN_LAMP_BOXES 6    // Kabel, Schirm, Birne, Schildtafel, 2 Neon-Leisten
#define GAMBLE_DEN_TOTAL_BOXES 150

// Indizes der Den-Boxen (lueckenlos, in dieser Reihenfolge gebaut).
#define GAMBLE_DEN_IDX_TABLE0 0
#define GAMBLE_DEN_IDX_FELT 11
#define GAMBLE_DEN_IDX_LAYOUT0 12
#define GAMBLE_DEN_IDX_WHEEL_BASE0 51
#define GAMBLE_DEN_IDX_POCKET0 53
#define GAMBLE_DEN_IDX_ROTOR0 90
#define GAMBLE_DEN_IDX_HUB 94
#define GAMBLE_DEN_IDX_SPINDLE 95
#define GAMBLE_DEN_IDX_BALL 96
#define GAMBLE_DEN_IDX_PROP0 97
#define GAMBLE_DEN_IDX_FIGURE0 120
#define GAMBLE_DEN_IDX_LAMP0 144
#define GAMBLE_DEN_IDX_BULB 146
#define GAMBLE_DEN_IDX_SIGN0 147

// Geometrie (Meter, Ursprung = Tischmitte, x ost, y nord, z hoch).
#define GAMBLE_TABLE_HX 0.850f
#define GAMBLE_TABLE_HY 0.550f
#define GAMBLE_TABLE_TOP_Z 0.755f
#define GAMBLE_FELT_Z 0.785f
#define GAMBLE_LAYOUT_Z 0.798f
#define GAMBLE_WHEEL_CX (-0.420f)
#define GAMBLE_WHEEL_CY 0.000f
#define GAMBLE_WHEEL_DRUM_Z 0.825f
#define GAMBLE_POCKET_RING_R 0.235f
#define GAMBLE_POCKET_Z 0.930f
#define GAMBLE_ROTOR_Z 0.985f
#define GAMBLE_BALL_Z 0.975f
#define GAMBLE_TWO_PI 6.2831853f

// ------------------------------------------------------------------
// Taschenfolge und Farben (europaeisches Ein-Null-Rad)
// ------------------------------------------------------------------
// Reihenfolge der 37 Taschen am Rad (strikt rot/schwarz alternierend).
static const int kGamblePocketOrder[GAMBLE_DEN_POCKETS] = {
    0, 32, 15, 19, 4, 21, 2, 25, 17, 34, 6, 27, 13, 36, 11, 30, 8, 23,
    10, 5, 24, 16, 33, 1, 20, 14, 31, 9, 22, 18, 29, 7, 28, 12, 35, 3, 26
};

// Farbe einer Zahl: 0 gruen, 1 rot (18), 2 schwarz (18). Identisch zu
// rouletteColorOf in main_ps2.cpp / rouletteColorOf im Web.
static inline int gambleNumColor(int num) {
    if (num <= 0) return 0;
    switch (num) {
        case 1: case 3: case 5: case 7: case 9: case 12: case 14:
        case 16: case 18: case 19: case 21: case 23: case 25: case 27:
        case 30: case 32: case 34: case 36:
            return 1;
        default:
            return 2;
    }
}

// Farbe der Tasche an Rad-Index idx (0..36), -1 ausserhalb.
static inline int gamblePocketColorAt(int idx) {
    if (idx < 0 || idx >= GAMBLE_DEN_POCKETS) return -1;
    return gambleNumColor(kGamblePocketOrder[idx]);
}

// Winkel der Tasche idx auf dem Rad (Radiant, 0 = Ost, gegen Uhr).
static inline float gamblePocketAngle(int idx) {
    if (idx < 0 || idx >= GAMBLE_DEN_POCKETS) return 0.0f;
    return (float)idx * (GAMBLE_TWO_PI / (float)GAMBLE_DEN_POCKETS);
}

// ------------------------------------------------------------------
// Wett-Layout (36 Zahlenfelder + ROT / SCHWARZ / NULL)
// ------------------------------------------------------------------
// Spalten 0..11 (Zahlengruppen 1-3, 4-6, ...), Reihen 0..2.
static inline void gambleLayoutColRow(int num, int *colOut, int *rowOut) {
    int n = num - 1;
    if (n < 0) n = 0;
    if (n > 35) n = 35;
    if (colOut) *colOut = n / 3;
    if (rowOut) *rowOut = n % 3;
}

static inline int gambleLayoutNumberAt(int col, int row) {
    if (col < 0 || col > 11 || row < 0 || row > 2) return -1;
    return col * 3 + row + 1;
}

// Mitte eines Zahlenfeldes relativ zur Tischmitte (Ostteil der Platte).
static inline void gambleLayoutTilePos(int num, float *dxOut, float *dyOut) {
    int col = 0, row = 0;
    gambleLayoutColRow(num, &col, &row);
    if (dxOut) *dxOut = 0.030f + (float)col * 0.065f;
    if (dyOut) *dyOut = -0.140f + (float)row * 0.115f;
}

// Einsatzfelder: bet 0 = ROT, 1 = SCHWARZ, 2 = NULL (Reihenfolge wie
// ROUL_RED / ROUL_BLACK / ROUL_ZERO). Gibt Halbmase ueber hxOut/hyOut.
static inline void gambleBetFieldPos(int bet, float *dxOut, float *dyOut,
                                     float *hxOut, float *hyOut) {
    float dx = 0.300f, dy = -0.375f;
    if (bet == 1) dx = 0.530f;
    else if (bet == 2) dx = 0.070f;
    if (dxOut) *dxOut = dx;
    if (dyOut) *dyOut = dy;
    if (hxOut) *hxOut = 0.105f;
    if (hyOut) *hyOut = 0.065f;
}

// ------------------------------------------------------------------
// Prozedurale Filz-Textur (128x128, von main_ps2.cpp in den GS-VRAM
// geladen): gruener Filz, oben das Zahlenraster (12 x 3, rote und
// schwarze Zellen mit heller Umrandung), unten die drei Wettfelder
// NULL (gruen) / ROT / SCHWARZ. Deterministisch (Hash-Rauschen).
// ------------------------------------------------------------------
static inline unsigned int gambleFeltHash(int x, int y) {
    unsigned int h = (unsigned int)(x * 374761393 + y * 668265263 + 97);
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}

static inline void gambleFeltPixel(int x, int y, int *rOut, int *gOut,
                                   int *bOut) {
    int r = 18, g = 104, b = 52; // dunkelgruener Filz
    if (x < 0 || x > 127 || y < 0 || y > 127) {
        if (rOut) *rOut = r;
        if (gOut) *gOut = g;
        if (bOut) *bOut = b;
        return;
    }
    int noise = (int)(gambleFeltHash(x, y) % 13u) - 6;
    // Die Filz-Box nutzt Kachel 1.6 m: UV v laeuft 0..0.625 ueber die
    // Platte (v=0 am suedlichen Spieler-Rand). Das Layout liegt deshalb
    // komprimiert in den Zeilen 0..79: unten Wettfelder (Suedrand),
    // Trennlinie, dann das Zahlenraster. Zeilen ab 80 sind reiner Filz.
    if (y < 24) {
        // Wettfelder am Spielerrand: Drittel NULL (gruen) / ROT / SCHWARZ.
        if (x < 42) { r = 16; g = 118; b = 58; }
        else if (x < 86) { r = 178; g = 34; b = 30; }
        else { r = 24; g = 24; b = 28; }
        if (x == 42 || x == 86) { r = 232; g = 224; b = 198; }
    } else if (y < 32) {
        r = 232; g = 224; b = 198; // Trennlinie
    } else if (y < 80) {
        // Zahlenraster: 12 Spalten x 3 Reihen, Zelle ~10 x 16 px.
        int col = x * 12 / 128;
        int row = (y - 32) * 3 / 48;
        if (col > 11) col = 11;
        if (row > 2) row = 2;
        int num = gambleLayoutNumberAt(col, row);
        int c = gambleNumColor(num);
        if (c == 1) { r = 168; g = 34; b = 30; }
        else if (c == 2) { r = 26; g = 26; b = 30; }
        else { r = 18; g = 104; b = 52; }
        int lx = x - col * 128 / 12;
        int ly = y - 32 - row * 48 / 3;
        int cw = 128 / 12;
        int ch = 48 / 3;
        // Helle Saeume der Filzfelder (abgestossener Landkreis-Filz).
        if (lx <= 0 || ly <= 0 || lx >= cw - 1 || ly >= ch - 1) {
            r = 232; g = 224; b = 198;
        }
        // Helle Ziffern-Andeutung in der Zellmitte (zwei Striche).
        if (lx >= cw / 2 - 1 && lx <= cw / 2 + 1 && ly >= 3 && ly <= ch - 4) {
            r = 238; g = 232; b = 210;
        }
    }
    // Abgestossene Filzoberflaeche: leichtes Rauschen, kein Spiegel.
    r += noise; g += noise; b += noise;
    if (y >= 24 && y < 32) { r = 232; g = 224; b = 198; }
    if (rOut) *rOut = r < 0 ? 0 : (r > 255 ? 255 : r);
    if (gOut) *gOut = g < 0 ? 0 : (g > 255 ? 255 : g);
    if (bOut) *bOut = b < 0 ? 0 : (b > 255 ? 255 : b);
}

// ------------------------------------------------------------------
// Sichtbarkeit, Spots und Animationszustand (rein arithmetisch)
// ------------------------------------------------------------------
static inline int gambleSpotValid(int spot) {
    return spot >= 0 && spot < 3;
}

static inline int gambleDenVisible(int active, int spot) {
    return active && gambleSpotValid(spot);
}

struct GambleDenAnim {
    float rotorAngle;  // Rotorwinkel (0..2pi)
    float ballAngle;   // Kugelwinkel (laeuft gegen den Rotor)
    float ballRadius;  // Kugelradius (Ring -> Taschen)
    float speed;       // Rotor-Drehzahl (rad/s)
    float spinT;       // Restsekunden des Dreh-Boosts nach rouletteSpin
    float time;        // Animations-Uhr fuer Flackern und Wippen
    float lampLevel;   // Birne 0.35..1.0
    int winNum;        // letzte Gewinnzahl (-1 = keine)
};

static inline float gambleWrapAngle(float a) {
    while (a >= GAMBLE_TWO_PI) a -= GAMBLE_TWO_PI;
    while (a < 0.0f) a += GAMBLE_TWO_PI;
    return a;
}

static inline void gambleDenAnimInit(GambleDenAnim *st) {
    if (!st) return;
    st->rotorAngle = 0.0f;
    st->ballAngle = 0.0f;
    st->ballRadius = 0.305f;
    st->speed = 0.7f;
    st->spinT = 0.0f;
    st->time = 0.0f;
    st->lampLevel = 0.95f;
    st->winNum = -1;
}

// Dreh-Boost nach einem Roulette-Spiel: Rotor und Kugel laufen an,
// die Kugel faellt danach in den Taschenring (Radius 0.235).
static inline void gambleDenAnimSpin(GambleDenAnim *st, int winNum) {
    if (!st) return;
    int n = winNum % 37;
    if (n < 0) n += 37;
    st->winNum = n;
    st->spinT = 2.4f;
    st->ballRadius = 0.305f;
}

// Gesamter Animationsschritt (nur Anzeige, keine Spielregel).
static inline void gambleDenAnimStep(GambleDenAnim *st, float dt) {
    if (!st) return;
    if (dt < 0.0f) dt = 0.0f;
    if (dt > 0.10f) dt = 0.10f;
    st->time += dt;
    if (st->spinT > 0.0f) st->spinT -= dt;
    float target = st->spinT > 0.0f ? 5.2f : 0.7f;
    float blend = dt * 3.0f;
    if (blend > 1.0f) blend = 1.0f;
    st->speed += (target - st->speed) * blend;
    st->rotorAngle = gambleWrapAngle(st->rotorAngle + st->speed * dt);
    st->ballAngle = gambleWrapAngle(
        st->ballAngle - (st->speed * 1.7f + 0.9f) * dt);
    if (st->spinT <= 0.0f) {
        float k = dt * 0.55f;
        if (k > 1.0f) k = 1.0f;
        st->ballRadius += (GAMBLE_POCKET_RING_R - st->ballRadius) * k;
    }
    if (st->ballRadius < 0.20f) st->ballRadius = 0.20f;
    if (st->ballRadius > 0.32f) st->ballRadius = 0.32f;
    // Flackernde nackte Gluehbirne: selten ein Einbruch, sonst hell.
    int tick = (int)(st->time * 9.0f);
    unsigned int h = gambleFeltHash(tick, 7);
    if ((h % 13u) == 0u) st->lampLevel = 0.45f;
    else st->lampLevel = 0.88f + 0.02f * (float)(h % 6u);
}

// Ruhiger Neustart (Checkpoint-Laden / Tisch abbauen): kein Boost,
// keine Gewinnzahl, Rotor im Leerlauf. Erzeugt keine Phantomwerte.
static inline void gambleDenAnimReset(GambleDenAnim *st) {
    gambleDenAnimInit(st);
}

// ------------------------------------------------------------------
// Selbsttest der reinen Regeln (Boot, deterministisch)
// Zaehlt pass/fail; main_ps2.cpp meldet die Zeile
// "gambling_den_checks pass=... fail=...".
// ------------------------------------------------------------------
static inline void gambleDenRunChecks(int *passOut, int *failOut) {
    int pass = 0, fail = 0;
#define GD_CHECK(cond) do { if (cond) pass++; else fail++; } while (0)
    // 1) Taschenfolge: jede Zahl 0..36 genau einmal.
    int seen[37];
    int i, n;
    for (i = 0; i < 37; i++) seen[i] = 0;
    for (i = 0; i < GAMBLE_DEN_POCKETS; i++) {
        int num = kGamblePocketOrder[i];
        if (num >= 0 && num < 37) seen[num]++;
    }
    int seenOk = 1;
    for (n = 0; n < 37; n++) if (seen[n] != 1) seenOk = 0;
    GD_CHECK(seenOk);
    GD_CHECK(kGamblePocketOrder[0] == 0);
    // 2) Farbverteilung nach Zahl und nach Taschenfolge: 1 / 18 / 18.
    int byNum[3] = {0, 0, 0};
    int byPocket[3] = {0, 0, 0};
    for (n = 0; n <= 36; n++) byNum[gambleNumColor(n)]++;
    for (i = 0; i < GAMBLE_DEN_POCKETS; i++)
        byPocket[gamblePocketColorAt(i)]++;
    GD_CHECK(byNum[0] == 1 && byNum[1] == 18 && byNum[2] == 18);
    GD_CHECK(byPocket[0] == 1 && byPocket[1] == 18 && byPocket[2] == 18);
    // 3) Strenges Rot/Schwarz hinter der Null (keine zwei gleichen).
    int altOk = 1;
    for (i = 2; i < GAMBLE_DEN_POCKETS; i++) {
        if (gamblePocketColorAt(i) == gamblePocketColorAt(i - 1)) altOk = 0;
    }
    GD_CHECK(altOk);
    GD_CHECK(gamblePocketColorAt(1) == 1 && gamblePocketColorAt(2) == 2);
    GD_CHECK(gamblePocketColorAt(-1) == -1 && gamblePocketColorAt(37) == -1);
    // 4) Stichproben der Farben (deckt rouletteColorOf-Verhalten ab).
    GD_CHECK(gambleNumColor(0) == 0 && gambleNumColor(1) == 1
             && gambleNumColor(2) == 2 && gambleNumColor(35) == 2
             && gambleNumColor(36) == 1);
    // 5) Taschenwinkel: wachsend, im Kreis, Null bei Index 0.
    GD_CHECK(gamblePocketAngle(0) == 0.0f);
    GD_CHECK(gamblePocketAngle(36) < GAMBLE_TWO_PI
             && gamblePocketAngle(36) > gamblePocketAngle(35));
    // 6) Layout-Rundlauf: Zahl -> Feld -> Zahl, alle 36 einmalig.
    int layoutSeen[37];
    for (i = 0; i < 37; i++) layoutSeen[i] = 0;
    int layoutOk = 1;
    for (n = 1; n <= 36; n++) {
        int col = -1, row = -1;
        gambleLayoutColRow(n, &col, &row);
        int back = gambleLayoutNumberAt(col, row);
        if (back != n) layoutOk = 0;
        if (back >= 1 && back <= 36) layoutSeen[back]++;
        float dx = 0.0f, dy = 0.0f;
        gambleLayoutTilePos(n, &dx, &dy);
        if (dx + 0.032f > GAMBLE_TABLE_HX || dx - 0.032f < GAMBLE_WHEEL_CX + 0.32f)
            layoutOk = 0;
        if (dy < -GAMBLE_TABLE_HY || dy > GAMBLE_TABLE_HY) layoutOk = 0;
    }
    for (n = 1; n <= 36; n++) if (layoutSeen[n] != 1) layoutOk = 0;
    GD_CHECK(layoutOk);
    // 7) Wettfelder ROT / SCHWARZ / NULL: drei getrennte Faelder.
    float bdx[3] = {0.0f, 0.0f, 0.0f};
    float bdy2[3] = {0.0f, 0.0f, 0.0f};
    float bhx = 0.0f, bhy = 0.0f;
    for (i = 0; i < 3; i++)
        gambleBetFieldPos(i, &bdx[i], &bdy2[i], &bhx, &bhy);
    GD_CHECK(bdx[2] < bdx[0] && bdx[0] < bdx[1]);
    GD_CHECK(bdy2[0] == bdy2[1] && bdy2[1] == bdy2[2]);
    GD_CHECK(bhx > 0.0f && bhy > 0.0f && bhx <= GAMBLE_TABLE_HX);
    // 8) Filz-Textur: deterministisch, Wettfelder in den Dritteln,
    //    Rasterzelle passend zur Layout-Farbe.
    int r1 = 0, g1 = 0, b1 = 0, r2 = 0, g2 = 0, b2 = 0;
    gambleFeltPixel(20, 10, &r1, &g1, &b1);
    gambleFeltPixel(20, 10, &r2, &g2, &b2);
    GD_CHECK(r1 == r2 && g1 == g2 && b1 == b2);
    GD_CHECK(g1 > r1 && g1 > b1); // NULL-Feld gruen
    gambleFeltPixel(64, 10, &r1, &g1, &b1);
    GD_CHECK(r1 > g1 && r1 > b1); // ROT-Feld rot
    gambleFeltPixel(110, 10, &r1, &g1, &b1);
    GD_CHECK(r1 < 80 && g1 < 80 && b1 < 80); // SCHWARZ-Feld dunkel
    int col5 = 5, row1v = 1;
    int num51 = gambleLayoutNumberAt(col5, row1v);
    int px = col5 * 128 / 12 + 3;
    int py = 32 + row1v * 48 / 3 + 3;
    gambleFeltPixel(px, py, &r1, &g1, &b1);
    if (gambleNumColor(num51) == 1) GD_CHECK(r1 > g1 && r1 > b1);
    else GD_CHECK(r1 < 80 && g1 < 80 && b1 < 80);
    // 9) Spot- und Sichtbarkeitsregeln (Kueche / Schlafraum / WC).
    GD_CHECK(!gambleSpotValid(-1) && gambleSpotValid(0)
             && gambleSpotValid(1) && gambleSpotValid(2)
             && !gambleSpotValid(3));
    GD_CHECK(!gambleDenVisible(0, 0) && gambleDenVisible(1, 0)
             && gambleDenVisible(1, 2) && !gambleDenVisible(1, -1)
             && !gambleDenVisible(1, 3));
    // 10) Animation: Spin-Boost, Winkel im Kreis, Radius in Grenzen.
    GambleDenAnim scratch;
    gambleDenAnimInit(&scratch);
    GD_CHECK(scratch.winNum == -1 && scratch.spinT == 0.0f
             && scratch.ballRadius > 0.20f && scratch.ballRadius <= 0.32f);
    gambleDenAnimSpin(&scratch, 36);
    GD_CHECK(scratch.winNum == 36 && scratch.spinT > 0.0f);
    int animOk = 1;
    for (i = 0; i < 240; i++) {
        gambleDenAnimStep(&scratch, 1.0f / 60.0f);
        if (scratch.rotorAngle < 0.0f || scratch.rotorAngle >= GAMBLE_TWO_PI)
            animOk = 0;
        if (scratch.ballAngle < 0.0f || scratch.ballAngle >= GAMBLE_TWO_PI)
            animOk = 0;
        if (scratch.ballRadius < 0.20f || scratch.ballRadius > 0.32f)
            animOk = 0;
        if (scratch.lampLevel < 0.30f || scratch.lampLevel > 1.05f)
            animOk = 0;
    }
    GD_CHECK(animOk);
    GD_CHECK(scratch.spinT <= 0.0f); // Boost nach 4 s abgelaufen
    // 11) Reset-Rundlauf: kein Boost, keine Phantom-Gewinnzahl.
    gambleDenAnimReset(&scratch);
    GD_CHECK(scratch.winNum == -1 && scratch.spinT == 0.0f
             && scratch.speed == 0.7f);
    gambleDenAnimStep(&scratch, -1.0f); // negative Zeit = 0, kein Sprung
    GD_CHECK(scratch.time == 0.0f);
    // 12) Box-Budget und Index-Geruest.
    GD_CHECK(GAMBLE_DEN_TOTAL_BOXES == GAMBLE_DEN_TABLE_BOXES
             + GAMBLE_DEN_LAYOUT_BOXES + GAMBLE_DEN_WHEEL_BOXES
             + GAMBLE_DEN_PROP_BOXES + GAMBLE_DEN_FIGURE_BOXES
             + GAMBLE_DEN_LAMP_BOXES);
    GD_CHECK(GAMBLE_DEN_TOTAL_BOXES == 150 && GAMBLE_DEN_TOTAL_BOXES <= 180);
    GD_CHECK(GAMBLE_DEN_POCKETS == 37 && GAMBLE_DEN_FIGURES == 4);
    GD_CHECK(GAMBLE_DEN_IDX_POCKET0 + GAMBLE_DEN_POCKETS == GAMBLE_DEN_IDX_ROTOR0);
    GD_CHECK(GAMBLE_DEN_IDX_LAMP0 + GAMBLE_DEN_LAMP_BOXES
             == GAMBLE_DEN_TOTAL_BOXES);
    // 13) Faelle rund um bestehende Roulette-Regeln bleiben stabil:
    //     Null zahlt 36x (im Spiel), hier nur die Farb-Zuordnung der
    //     drei Einsatzfelder zu den Radfarben.
    GD_CHECK(gambleNumColor(0) == 0 && gamblePocketColorAt(0) == 0);
#undef GD_CHECK
    if (passOut) *passOut = pass;
    if (failOut) *failOut = fail;
}

#endif // GTA_GAMBLING_DEN_H
