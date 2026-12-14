// Erzeugt von gui/gui_server.py aus scene.json. Nicht von Hand aendern:
// GUI oeffnen, aendern, speichern, dann neu bauen (../build.sh).
// Muster: 0 einfach, 1 Karo, 2 Streifen, 3 Bretter, 4 Stein, 5 Rauten.
#ifndef ASYLHEIM_SCENE_TWEAKS_H
#define ASYLHEIM_SCENE_TWEAKS_H

struct ZoneTweak {
    const char *id;
    float x, y, z0, w, d, h;
    int r, g, b, r2, g2, b2, pattern;
};

static const ZoneTweak kFloorTweak = {"boden", 0.00f, 0.00f, -0.16f, 28.40f, 16.40f, 0.16f, 185, 176, 155, 150, 140, 120, 0};
static const ZoneTweak kZoneTweaks[] = {
    {"schlaf", -8.50f, 4.00f, 0.00f, 11.00f, 7.00f, 0.05f, 147, 164, 135, 110, 130, 100, 0},
    {"kueche", 8.50f, 4.50f, 0.00f, 9.00f, 6.00f, 0.07f, 217, 164, 65, 180, 130, 45, 0},
    {"duschen", 11.00f, 0.50f, 0.00f, 6.00f, 8.00f, 0.09f, 159, 198, 201, 120, 165, 170, 0},
    {"beratung", 9.00f, -4.50f, 0.00f, 8.00f, 6.00f, 0.11f, 168, 184, 160, 130, 150, 125, 0},
    {"polizei", -11.00f, -5.00f, 0.00f, 6.00f, 6.00f, 0.13f, 176, 141, 122, 140, 110, 95, 0},
    {"eingang", 0.00f, -7.50f, 0.00f, 4.40f, 1.20f, 0.04f, 199, 186, 150, 160, 150, 125, 4},
    {"anmeldung", -8.00f, -4.50f, 0.00f, 6.00f, 4.00f, 0.15f, 150, 170, 160, 110, 135, 125, 0},
    {"warten", -1.50f, -5.90f, 0.00f, 8.00f, 2.00f, 0.17f, 165, 175, 190, 125, 135, 155, 2},
    {"synagoge", 9.50f, -9.90f, 0.00f, 5.00f, 3.60f, 0.21f, 66, 84, 124, 198, 152, 64, 5},
    {"werkstatt", 0.80f, 6.00f, 0.00f, 5.00f, 3.40f, 0.19f, 178, 140, 95, 140, 105, 70, 3},
};
static const int kNumZoneTweaks = 10;

#endif // ASYLHEIM_SCENE_TWEAKS_H
