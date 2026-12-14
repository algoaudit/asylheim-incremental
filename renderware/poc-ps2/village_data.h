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
};
static const int kNumVillageBuildings = 10;

#endif // ASYLHEIM_VILLAGE_DATA_H
