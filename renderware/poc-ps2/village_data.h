// Dorfwelt Hesepe: Gebaeudetabelle (datengetrieben).
// Quelle: village.json in diesem Ordner (von Hand synchron halten).
// main_ps2.cpp baut daraus Strassen, Waende mit Tuerluecken, Innen-
// raeume (Theke/Regale/Zapfsäulen) und die Ansprechpersonen. Typen:
// 0 Bank, 1 Baumarkt, 2 Nahversorger, 3 Tankstelle, 4 Wohnhaus
// (Kulisse). tuerNord=1: Tuer in der Nordwand, sonst in der Suedwand.
// npcKind: 6 Berater, 7 Verkaeufer, 8 Kassierer, 9 Tankwart, -1 keiner.
#ifndef ASYLHEIM_VILLAGE_DATA_H
#define ASYLHEIM_VILLAGE_DATA_H

struct VillageBuilding {
    const char *id;
    int typ;
    float x, y, w, d;
    int tuerNord;
    int wr, wg, wb;      // Wandfarbe
    int sr, sg, sb;      // Schild-/Akzentfarbe (Funktion erkennbar)
    int npcKind;
    float npcX, npcY;
    float buyX, buyY;
};

static const VillageBuilding kVillageBuildings[] = {
    {"bank",       0, -19.0f, -40.0f, 12.0f, 7.0f, 1, 205, 198, 178, 198, 152,  64,  6, -19.0f, -42.9f, -19.0f, -40.7f},
    {"baumarkt",   1,  -5.5f, -40.5f, 13.0f, 8.0f, 1, 196, 188, 168, 178,  58,  46,  7,  -2.0f, -44.1f,  -2.0f, -41.8f},
    {"markt",      2,   8.0f, -40.0f, 12.0f, 7.0f, 1, 210, 204, 186,  70, 150,  80,  8,  11.0f, -43.3f,  11.0f, -41.4f},
    {"tankstelle", 3,  20.0f, -25.1f, 10.0f, 6.0f, 0, 215, 210, 196, 220, 120,  40,  9,  20.0f, -23.0f,  20.0f, -25.2f},
    {"haus1",      4, -30.0f, -39.5f,  8.0f, 6.0f, 1, 214, 196, 168, 150,  95,  78, -1,   0.0f,   0.0f,   0.0f,   0.0f},
    {"haus2",      4, -12.0f, -49.0f,  8.0f, 6.0f, 1, 196, 186, 166, 132,  84,  66, -1,   0.0f,   0.0f,   0.0f,   0.0f},
    {"haus3",      4,   4.0f, -49.0f,  8.0f, 6.0f, 1, 212, 198, 178, 158, 104,  80, -1,   0.0f,   0.0f,   0.0f,   0.0f},
    {"haus4",      4,  18.5f, -39.5f,  7.0f, 6.0f, 1, 200, 190, 172, 140,  92,  70, -1,   0.0f,   0.0f,   0.0f,   0.0f},
    {"haus5",      4, -24.0f, -24.5f,  8.0f, 6.0f, 0, 208, 194, 176, 146,  88,  72, -1,   0.0f,   0.0f,   0.0f,   0.0f},
    {"haus6",      4,  28.0f, -39.5f,  8.0f, 6.0f, 1, 202, 192, 170, 136,  98,  74, -1,   0.0f,   0.0f,   0.0f,   0.0f},
    {"haus7",      4, -28.0f, -49.0f,  8.0f, 6.0f, 1, 206, 194, 172, 144,  96,  76, -1,   0.0f,   0.0f,   0.0f,   0.0f},
    {"haus8",      4, -20.0f, -49.0f,  8.0f, 6.0f, 1, 198, 188, 168, 138,  90,  70, -1,   0.0f,   0.0f,   0.0f,   0.0f},
    {"haus9",      4,  12.0f, -49.0f,  8.0f, 6.0f, 1, 210, 198, 176, 152, 102,  78, -1,   0.0f,   0.0f,   0.0f,   0.0f},
    {"haus10",     4,  20.0f, -49.0f,  8.0f, 6.0f, 1, 202, 190, 170, 142,  94,  72, -1,   0.0f,   0.0f,   0.0f,   0.0f},
    {"haus11",     4,  30.0f, -49.0f,  8.0f, 6.0f, 1, 214, 200, 178, 156, 104,  80, -1,   0.0f,   0.0f,   0.0f,   0.0f},
    {"kirche",     4,  40.0f, -49.5f,  9.0f, 11.0f, 1, 222, 214, 196, 120, 110, 96, -1,   0.0f,   0.0f,   0.0f,   0.0f},
    {"haus12",     4,  47.0f, -39.5f,  8.0f, 6.0f, 1, 204, 192, 172, 146,  98,  74, -1,   0.0f,   0.0f,   0.0f,   0.0f},
    {"haus13",     4,  56.0f, -39.5f,  8.0f, 6.0f, 1, 200, 190, 170, 140,  92,  72, -1,   0.0f,   0.0f,   0.0f,   0.0f},
    {"haus14",     4,  44.0f, -24.5f,  8.0f, 6.0f, 0, 208, 196, 174, 148, 100,  78, -1,   0.0f,   0.0f,   0.0f,   0.0f},
    {"haus15",     4,  52.0f, -24.5f,  8.0f, 6.0f, 0, 202, 192, 170, 142,  96,  74, -1,   0.0f,   0.0f,   0.0f,   0.0f},
    {"haus16",     4, -36.0f, -24.5f,  8.0f, 6.0f, 0, 212, 198, 176, 154, 104,  80, -1,   0.0f,   0.0f,   0.0f,   0.0f},
    {"schule",     4, -47.0f, -22.5f, 11.0f, 8.0f, 0, 226, 216, 192, 178, 120, 84, -1,   0.0f,   0.0f,   0.0f,   0.0f},
    {"bahnhof",    4,  50.0f, -58.0f, 10.0f, 6.0f, 1, 214, 206, 188, 140, 130, 110, -1,   0.0f,   0.0f,   0.0f,   0.0f},
    // Dichte-Runde: geschlossene Strassenfronten (Sued + Nord), zweite
    // Reihe und die beiden Ringstrassen "Im Rehhagen" (y=-11,8, Tuer
    // sued zur Ringstrasse). Alle Kulissen mit Kollisionsbox.
    {"haus17",     4, -39.0f, -39.5f,  8.0f, 6.0f, 1, 214, 200, 176, 152, 104,  80, -1,   0.0f,   0.0f,   0.0f,   0.0f},
    {"haus18",     4, -48.0f, -39.5f,  8.0f, 6.0f, 1, 198, 186, 166, 132,  84,  66, -1,   0.0f,   0.0f,   0.0f,   0.0f},
    {"haus19",     4,  35.5f, -39.5f,  6.0f, 6.0f, 1, 206, 194, 172, 144,  96,  76, -1,   0.0f,   0.0f,   0.0f,   0.0f},
    {"haus20",     4, -12.0f, -24.5f,  8.0f, 6.0f, 0, 200, 190, 170, 140,  92,  70, -1,   0.0f,   0.0f,   0.0f,   0.0f},
    {"platz",       6,  -5.0f, -21.5f,  6.0f,  6.5f, 1, 178, 172, 158, 120, 150,  90, -1,   0.0f,   0.0f,   0.0f,   0.0f},
    {"haus21",     4,   8.0f, -24.5f,  8.0f, 6.0f, 0, 212, 198, 176, 154, 104,  80, -1,   0.0f,   0.0f,   0.0f,   0.0f},
    {"haus22",     4,  32.0f, -24.5f,  8.0f, 6.0f, 0, 198, 188, 168, 138,  90,  70, -1,   0.0f,   0.0f,   0.0f,   0.0f},
    {"haus23",     4, -36.0f, -49.0f,  8.0f, 6.0f, 1, 208, 196, 174, 148, 100,  78, -1,   0.0f,   0.0f,   0.0f,   0.0f},
    {"haus24",     4, -45.0f, -49.0f,  8.0f, 6.0f, 1, 214, 202, 180, 156, 104,  80, -1,   0.0f,   0.0f,   0.0f,   0.0f},
    {"haus25",     4,  -4.0f, -49.0f,  8.0f, 6.0f, 1, 202, 192, 170, 142,  96,  74, -1,   0.0f,   0.0f,   0.0f,   0.0f},
    {"haus26",     4, -44.0f, -11.8f,  8.0f, 6.0f, 0, 206, 194, 172, 146,  98,  76, -1,   0.0f,   0.0f,   0.0f,   0.0f},
    {"haus27",     4, -36.0f, -11.8f,  8.0f, 6.0f, 0, 198, 188, 168, 138,  90,  70, -1,   0.0f,   0.0f,   0.0f,   0.0f},
    {"haus28",     4,  36.0f, -11.8f,  8.0f, 6.0f, 0, 210, 198, 176, 152, 102,  78, -1,   0.0f,   0.0f,   0.0f,   0.0f},
    {"haus29",     4,  44.0f, -11.8f,  8.0f, 6.0f, 0, 202, 192, 172, 142,  94,  72, -1,   0.0f,   0.0f,   0.0f,   0.0f},
    {"haus30",     4,  52.0f, -11.8f,  8.0f, 6.0f, 0, 214, 200, 178, 156, 104,  80, -1,   0.0f,   0.0f,   0.0f,   0.0f},
};
static const int kNumVillageBuildings = 38;

#endif // ASYLHEIM_VILLAGE_DATA_H
