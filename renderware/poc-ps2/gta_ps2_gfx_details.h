// PS2-Grafik-Pfeiler 2 fuer Bramsche-Hesepe (1600 m x 1600 m,
// Ursprung (0,0) = LAB-Halle): gestochen scharfe deutsche
// Strassenmarkierungen (gestrichelte Mittellinien Im Rehhagen und
// B68-Kernbereich, 2 Zebrastreifen), architektonische Dach- und
// Fassaden-Details (Firste, Schornsteine, Vordaecher) an den
// zentralen Gebaeuden sowie 24 beleuchtete Abend-Fensterbaender
// an Wohnhaeusern entlang Im Rehhagen und im Ortskern. Tagsueber
// kuehles Fensterglas, abends (glowAmt > 0,25) warmes Wohngluehen,
// sodass ganz Hesepe gemuetlich leuchtet - bei 0 wallCols, 0
// Laufzeit-sin/cos und hartem Boxdeckel (124 <= 128).
//
// Tabellen aus renderware/poc-ps2/hesepe_real_data.h abgeleitet
// (Designzeit, nicht von Hand aendern): Fahrbahnmarkierungen
// liegen auf den echten Segmenten (Typ 4 = Im-Rehhagen-Achse
// (0,-60)..(888,170), Typ 0 = B68-Nord-Sued-Achse), Zebrastreifen
// am LAB-Haupteingang (Halt Im Rehhagen LAB) und am Ortskern
// (Halt Hauptstrasse Nord bei der Hesepe Kirche), Dachdetails auf
// LAB-Halle, Sonderpostenmarkt, Kirche, Bahnhof, Gewerbe B68 und
// den Wohnhaeusern am Rehhagen, Abendfenster an deren Strassen-
// fassaden (Im Rehhagen bzw. B68-Ortskern). Alle Winkel sind
// Literale; das Modul ruft kein sin/cos/atan zur Laufzeit.
//
// Reines C++98 (ee-g++ 3.2.3): kein Heap, kein STL, nur feste
// Arrays im kleinen Zustandsblock. Host-Vertrag wie in den
// Schwester-Modulen (gta_hesepe_visual_life.h):
//   addBox(cx, cy, cz, yaw, pitch, roll, hx, hy, hz, texId,
//          r, g, b, glow) legt eine Box an und gibt ihren Handle
//          (>= 0) zurueck oder -1 bei vollem Host-Pool.
//   updateRotBox(handle, cx, cy, cz, yaw, pitch, roll, r, g, b,
//          glow) setzt Mittelpunkt, Drehung und Farbe einer
//          bestehenden Box neu (Halbmasse bleiben vom addBox).
// Eine Wand-Kollision meldet dieses Modul NIE (0 wallCols):
// Markierungen sind flache Boeden (z 0,055, hz 0,015), Dachboxen
// sitzen auf Daaehern/Fassaden abseits aller Fahrbahnen.
//
// BOXBUDGET (50-FPS-Garantie): 48 Fahrbahnboxen (16 Rehhagen- +
// 22 B68-Striche + 2x5 Zebrastreifen) + 52 Dachboxen statisch
// beim Weltaufbau (damit sie im gta_far_render-Spatial-Grid
// landen und bis 450 m sauber gecullt werden) + 24 dynamische
// Abendfenster im Pool ab playerCpuStart = 124 Boxen gesamt
// (Deckel 128), 0 wallCols, 0 librw-Atomics.
//
// ABENDFENSTER-TICK: gfxEveningTick(&st, host, glowAmt) mit
// glowAmt 0..1 (wird geklemmt). Umschalten ausschliesslich bei
// der 0,25-Schwelle (O(1)-Dirty-Flag im Zustand): Tag =
// (76,94,114, glow 0), Abend = (248,198,108, glow 1). Bei
// konstantem Tag/Nacht-Stand 0 Host-Aufrufe im Steady State.
#ifndef GTA_PS2_GFX_DETAILS_H
#define GTA_PS2_GFX_DETAILS_H

#include <stddef.h>

#define GFX_TEX_FLAT (-1)
#define GFX_PAINT_R 230
#define GFX_PAINT_G 232
#define GFX_PAINT_B 236
#define GFX_WIN_DAY_R 76
#define GFX_WIN_DAY_G 94
#define GFX_WIN_DAY_B 114
#define GFX_WIN_NIGHT_R 248
#define GFX_WIN_NIGHT_G 198
#define GFX_WIN_NIGHT_B 108
#ifndef GFX_GLOW_ON // Welle 7: identisch zu gta_ps2_gfx_lighting.h (0.25f), Guard gegen Makro-Kollision
#define GFX_GLOW_ON 0.25f
#endif

#define GFX_PAINT_COUNT 48
#define GFX_ROOF_COUNT 52
#define GFX_WIN_COUNT 24
#define GFX_STATIC_BOXES 100
#define GFX_DYN_BOXES 24
#define GFX_TOTAL_BOXES 124
#define GFX_MAX_BOXES 128

// Halbmasse der Fahrbahnmarkierungen (flache Boeden, z 0,055).
#define GFX_PAINT_Z 0.055f
#define GFX_PAINT_HZ 0.015f
#define GFX_DASH_HX 3.0f
#define GFX_DASH_HY 0.09f
#define GFX_ZEBRA_HX 0.3f
#define GFX_ZEBRA_HY 2.4f

// Fahrbahnmarkierung: Mittelpunkt (Z flach), Gierwinkel (Rad),
// Halbmasse, Art (0 = Mittellinien-Strich, 1 = Zebrastreifen).
struct GfxPaintBox {
    float x; float y; float z; float yaw;
    float hx; float hy; float hz; int kind;
};

// Dach-/Fassadendetail: Mittelpunkt, Gierwinkel, Halbmasse,
// Farbe, Art (0 = First, 1 = Schornstein, 2 = Vordach, 3 = Kappe).
struct GfxRoofBox {
    float x; float y; float z; float yaw;
    float hx; float hy; float hz;
    int r; int g; int b; int kind;
};

// Abendfensterband an einer Hausfassade (Farbe stellt der Tick).
struct GfxWinBox {
    float x; float y; float z; float yaw;
    float hx; float hy; float hz;
};

static const GfxPaintBox kGfxPaint[GFX_PAINT_COUNT] = {
    {23.534f, -55.293f, 0.055f, 0.197f, 3.000f, 0.090f, 0.015f, 0},
    {66.060f, -44.182f, 0.055f, 0.291f, 3.000f, 0.090f, 0.015f, 0},
    {107.696f, -29.999f, 0.055f, 0.347f, 3.000f, 0.090f, 0.015f, 0},
    {149.081f, -15.054f, 0.055f, 0.347f, 3.000f, 0.090f, 0.015f, 0},
    {190.465f, -0.110f, 0.055f, 0.347f, 3.000f, 0.090f, 0.015f, 0},
    {231.849f, 14.834f, 0.055f, 0.347f, 3.000f, 0.090f, 0.015f, 0},
    {273.348f, 29.449f, 0.055f, 0.322f, 3.000f, 0.090f, 0.015f, 0},
    {315.090f, 43.363f, 0.055f, 0.322f, 3.000f, 0.090f, 0.015f, 0},
    {356.832f, 57.277f, 0.055f, 0.322f, 3.000f, 0.090f, 0.015f, 0},
    {398.574f, 71.191f, 0.055f, 0.322f, 3.000f, 0.090f, 0.015f, 0},
    {440.319f, 85.097f, 0.055f, 0.297f, 3.000f, 0.090f, 0.015f, 0},
    {482.398f, 97.955f, 0.055f, 0.297f, 3.000f, 0.090f, 0.015f, 0},
    {524.478f, 110.813f, 0.055f, 0.297f, 3.000f, 0.090f, 0.015f, 0},
    {566.557f, 123.670f, 0.055f, 0.297f, 3.000f, 0.090f, 0.015f, 0},
    {608.637f, 136.528f, 0.055f, 0.297f, 3.000f, 0.090f, 0.015f, 0},
    {651.618f, 145.646f, 0.055f, 0.177f, 3.000f, 0.090f, 0.015f, 0},
    {898.715f, 264.543f, 0.055f, -1.684f, 3.000f, 0.090f, 0.015f, 0},
    {894.886f, 230.760f, 0.055f, -1.684f, 3.000f, 0.090f, 0.015f, 0},
    {891.057f, 196.976f, 0.055f, -1.684f, 3.000f, 0.090f, 0.015f, 0},
    {886.964f, 163.227f, 0.055f, -1.723f, 3.000f, 0.090f, 0.015f, 0},
    {881.824f, 129.618f, 0.055f, -1.723f, 3.000f, 0.090f, 0.015f, 0},
    {876.684f, 96.009f, 0.055f, -1.723f, 3.000f, 0.090f, 0.015f, 0},
    {871.095f, 62.473f, 0.055f, -1.742f, 3.000f, 0.090f, 0.015f, 0},
    {865.289f, 28.972f, 0.055f, -1.742f, 3.000f, 0.090f, 0.015f, 0},
    {859.108f, -4.458f, 0.055f, -1.768f, 3.000f, 0.090f, 0.015f, 0},
    {852.440f, -37.798f, 0.055f, -1.768f, 3.000f, 0.090f, 0.015f, 0},
    {845.772f, -71.138f, 0.055f, -1.768f, 3.000f, 0.090f, 0.015f, 0},
    {839.104f, -104.478f, 0.055f, -1.768f, 3.000f, 0.090f, 0.015f, 0},
    {832.437f, -137.817f, 0.055f, -1.768f, 3.000f, 0.090f, 0.015f, 0},
    {825.240f, -171.038f, 0.055f, -1.816f, 3.000f, 0.090f, 0.015f, 0},
    {816.994f, -204.023f, 0.055f, -1.816f, 3.000f, 0.090f, 0.015f, 0},
    {808.748f, -237.008f, 0.055f, -1.816f, 3.000f, 0.090f, 0.015f, 0},
    {800.502f, -269.993f, 0.055f, -1.816f, 3.000f, 0.090f, 0.015f, 0},
    {792.256f, -302.978f, 0.055f, -1.816f, 3.000f, 0.090f, 0.015f, 0},
    {783.609f, -335.857f, 0.055f, -1.841f, 3.000f, 0.090f, 0.015f, 0},
    {774.535f, -368.624f, 0.055f, -1.841f, 3.000f, 0.090f, 0.015f, 0},
    {765.461f, -401.391f, 0.055f, -1.841f, 3.000f, 0.090f, 0.015f, 0},
    {756.387f, -434.158f, 0.055f, -1.841f, 3.000f, 0.090f, 0.015f, 0},
    {10.720f, -57.856f, 0.055f, 0.197f, 0.300f, 2.400f, 0.015f, 1},
    {11.994f, -57.601f, 0.055f, 0.197f, 0.300f, 2.400f, 0.015f, 1},
    {13.269f, -57.346f, 0.055f, 0.197f, 0.300f, 2.400f, 0.015f, 1},
    {14.544f, -57.091f, 0.055f, 0.197f, 0.300f, 2.400f, 0.015f, 1},
    {15.819f, -56.836f, 0.055f, 0.197f, 0.300f, 2.400f, 0.015f, 1},
    {993.607f, -222.851f, 0.055f, 0.157f, 0.300f, 2.400f, 0.015f, 1},
    {994.892f, -222.649f, 0.055f, 0.157f, 0.300f, 2.400f, 0.015f, 1},
    {996.176f, -222.446f, 0.055f, 0.157f, 0.300f, 2.400f, 0.015f, 1},
    {997.460f, -222.243f, 0.055f, 0.157f, 0.300f, 2.400f, 0.015f, 1},
    {998.744f, -222.040f, 0.055f, 0.157f, 0.300f, 2.400f, 0.015f, 1},
};

// Dachdetails: LAB-Halle, Sonderpostenmarkt, Kirche, Bahnhof,
// Gewerbe B68 und Wohnhaeuser an Im Rehhagen / Ortskern.
// LAB-First und -Schornsteine sitzen auf dem neuen Dachdeck
// (Oberkante 6,54 m, wt-172 P0-Skalierung der LAB-Halle).
static const GfxRoofBox kGfxRoof[GFX_ROOF_COUNT] = {
    {0.000f, 0.000f, 6.990f, 0.000f, 9.372f, 0.450f, 0.450f, 150, 92, 74, 0},
    {7.952f, 0.000f, 7.540f, 0.000f, 0.650f, 0.650f, 1.200f, 146, 90, 70, 1},
    {-7.952f, 0.000f, 7.540f, 0.000f, 0.650f, 0.650f, 1.200f, 146, 90, 70, 1},
    {0.000f, -9.700f, 3.400f, 0.000f, 6.248f, 1.500f, 0.180f, 44, 46, 52, 2},
    {1020.000f, 300.000f, 13.550f, 0.000f, 36.300f, 0.450f, 0.450f, 58, 60, 66, 0},
    {980.000f, 300.000f, 14.200f, 0.000f, 2.000f, 2.000f, 1.200f, 120, 126, 134, 3},
    {1060.000f, 300.000f, 14.200f, 0.000f, 2.000f, 2.000f, 1.200f, 120, 126, 134, 3},
    {1020.000f, 271.000f, 3.400f, 0.000f, 24.200f, 1.500f, 0.180f, 44, 46, 52, 2},
    {1062.000f, -175.000f, 27.600f, 0.000f, 8.500f, 14.500f, 0.500f, 52, 54, 60, 3},
    {1062.000f, -175.000f, 29.400f, 0.000f, 0.400f, 0.400f, 1.400f, 180, 160, 90, 3},
    {1080.000f, -440.000f, 8.550f, 0.000f, 9.900f, 0.450f, 0.450f, 150, 92, 74, 0},
    {1088.400f, -440.000f, 9.300f, 0.000f, 0.650f, 0.650f, 1.200f, 146, 90, 70, 1},
    {1080.000f, -448.500f, 3.400f, 0.000f, 6.600f, 1.500f, 0.180f, 44, 46, 52, 2},
    {985.000f, 165.000f, 9.550f, 0.000f, 19.800f, 0.450f, 0.450f, 58, 60, 66, 0},
    {1001.800f, 165.000f, 10.300f, 0.000f, 0.650f, 0.650f, 1.200f, 146, 90, 70, 1},
    {985.000f, 148.500f, 3.400f, 0.000f, 13.200f, 1.500f, 0.180f, 44, 46, 52, 2},
    {1115.000f, 295.000f, 8.550f, 0.000f, 23.100f, 0.450f, 0.450f, 150, 92, 74, 0},
    {1093.000f, 295.000f, 9.200f, 0.000f, 2.000f, 2.000f, 1.200f, 120, 126, 134, 3},
    {1137.000f, 295.000f, 9.200f, 0.000f, 2.000f, 2.000f, 1.200f, 120, 126, 134, 3},
    {87.800f, -21.200f, 7.950f, 0.349f, 3.927f, 0.450f, 0.450f, 58, 60, 66, 0},
    {90.931f, -20.060f, 8.700f, 0.349f, 0.650f, 0.650f, 1.200f, 146, 90, 70, 1},
    {164.900f, 6.600f, 7.750f, 0.349f, 3.894f, 0.450f, 0.450f, 150, 92, 74, 0},
    {168.005f, 7.730f, 8.500f, 0.349f, 0.650f, 0.650f, 1.200f, 146, 90, 70, 1},
    {242.000f, 34.500f, 8.550f, 0.349f, 4.851f, 0.450f, 0.450f, 58, 60, 66, 0},
    {245.868f, 35.908f, 9.300f, 0.349f, 0.650f, 0.650f, 1.200f, 146, 90, 70, 1},
    {319.500f, 60.700f, 8.650f, 0.314f, 3.366f, 0.450f, 0.450f, 150, 92, 74, 0},
    {322.216f, 61.583f, 9.400f, 0.314f, 0.650f, 0.650f, 1.200f, 146, 90, 70, 1},
    {396.700f, 86.400f, 8.550f, 0.314f, 3.729f, 0.450f, 0.450f, 58, 60, 66, 0},
    {399.709f, 87.378f, 9.300f, 0.314f, 0.650f, 0.650f, 1.200f, 146, 90, 70, 1},
    {448.500f, 103.300f, 7.150f, 0.297f, 3.927f, 0.450f, 0.450f, 150, 92, 74, 0},
    {451.686f, 104.274f, 7.900f, 0.297f, 0.650f, 0.650f, 1.200f, 146, 90, 70, 1},
    {525.600f, 126.800f, 7.250f, 0.297f, 3.861f, 0.450f, 0.450f, 58, 60, 66, 0},
    {528.733f, 127.758f, 8.000f, 0.297f, 0.650f, 0.650f, 1.200f, 146, 90, 70, 1},
    {602.800f, 150.400f, 6.950f, 0.297f, 4.587f, 0.450f, 0.450f, 150, 92, 74, 0},
    {606.522f, 151.538f, 7.700f, 0.297f, 0.650f, 0.650f, 1.200f, 146, 90, 70, 1},
    {687.400f, 167.300f, 6.550f, 0.175f, 3.993f, 0.450f, 0.450f, 58, 60, 66, 0},
    {690.737f, 167.888f, 7.300f, 0.175f, 0.650f, 0.650f, 1.200f, 146, 90, 70, 1},
    {775.400f, 180.600f, 8.950f, 0.035f, 4.323f, 0.450f, 0.450f, 150, 92, 74, 0},
    {779.066f, 180.728f, 9.700f, 0.035f, 0.650f, 0.650f, 1.200f, 146, 90, 70, 1},
    {98.000f, -49.500f, 8.950f, 0.349f, 4.521f, 0.450f, 0.450f, 58, 60, 66, 0},
    {101.605f, -48.188f, 9.700f, 0.349f, 0.650f, 0.650f, 1.200f, 146, 90, 70, 1},
    {226.500f, -3.000f, 7.650f, 0.349f, 3.201f, 0.450f, 0.450f, 150, 92, 74, 0},
    {229.052f, -2.071f, 8.400f, 0.349f, 0.650f, 0.650f, 1.200f, 146, 90, 70, 1},
    {354.700f, 40.800f, 7.650f, 0.314f, 4.620f, 0.450f, 0.450f, 58, 60, 66, 0},
    {358.428f, 42.011f, 8.400f, 0.314f, 0.650f, 0.650f, 1.200f, 146, 90, 70, 1},
    {457.200f, 74.600f, 7.050f, 0.297f, 3.234f, 0.450f, 0.450f, 150, 92, 74, 0},
    {459.824f, 75.402f, 7.800f, 0.297f, 0.650f, 0.650f, 1.200f, 146, 90, 70, 1},
    {560.100f, 106.000f, 8.250f, 0.297f, 3.960f, 0.450f, 0.450f, 58, 60, 66, 0},
    {563.313f, 106.982f, 9.000f, 0.297f, 0.650f, 0.650f, 1.200f, 146, 90, 70, 1},
    {692.600f, 137.700f, 6.150f, 0.175f, 3.465f, 0.450f, 0.450f, 150, 92, 74, 0},
    {695.495f, 138.211f, 6.900f, 0.175f, 0.650f, 0.650f, 1.200f, 146, 90, 70, 1},
    {803.762f, 181.773f, 7.700f, 0.035f, 0.650f, 0.650f, 1.200f, 146, 90, 70, 1},
};

// Abendfenster: Wohnhaeuser Im Rehhagen (Nord/Sued) + Ortskern B68.
static const GfxWinBox kGfxWin[GFX_WIN_COUNT] = {
    {86.261f, -16.971f, 3.100f, 0.349f, 3.200f, 0.120f, 0.550f},
    {163.275f, 11.064f, 3.100f, 0.349f, 3.200f, 0.120f, 0.550f},
    {240.666f, 38.165f, 3.100f, 0.349f, 3.200f, 0.120f, 0.550f},
    {318.295f, 64.409f, 3.100f, 0.314f, 2.856f, 0.120f, 0.550f},
    {395.170f, 91.108f, 3.100f, 0.314f, 3.164f, 0.120f, 0.550f},
    {447.257f, 107.364f, 3.100f, 0.297f, 3.200f, 0.120f, 0.550f},
    {524.299f, 131.056f, 3.100f, 0.297f, 3.200f, 0.120f, 0.550f},
    {601.543f, 154.512f, 3.100f, 0.297f, 3.200f, 0.120f, 0.550f},
    {686.601f, 171.830f, 3.100f, 0.175f, 3.200f, 0.120f, 0.550f},
    {775.252f, 184.847f, 3.100f, 0.035f, 3.200f, 0.120f, 0.550f},
    {807.246f, 186.297f, 3.100f, 0.035f, 3.200f, 0.120f, 0.550f},
    {839.219f, 188.297f, 3.100f, 0.035f, 3.200f, 0.120f, 0.550f},
    {99.727f, -54.245f, 3.100f, 0.349f, 3.200f, 0.120f, 0.550f},
    {228.210f, -7.698f, 3.100f, 0.349f, 2.716f, 0.120f, 0.550f},
    {356.291f, 35.902f, 3.100f, 0.314f, 3.200f, 0.120f, 0.550f},
    {456.060f, 78.330f, 3.100f, 0.297f, 2.744f, 0.120f, 0.550f},
    {558.755f, 110.399f, 3.100f, 0.297f, 3.200f, 0.120f, 0.550f},
    {691.931f, 141.492f, 3.100f, 0.175f, 2.940f, 0.120f, 0.550f},
    {875.603f, -565.355f, 3.100f, 1.344f, 2.996f, 0.120f, 0.550f},
    {897.701f, -478.061f, 3.100f, 1.292f, 3.200f, 0.120f, 0.550f},
    {923.121f, -384.652f, 3.100f, 1.326f, 3.200f, 0.120f, 0.550f},
    {950.538f, -284.318f, 3.100f, 1.274f, 2.576f, 0.120f, 0.550f},
    {979.560f, -191.132f, 3.100f, 1.239f, 3.200f, 0.120f, 0.550f},
    {1000.560f, -131.132f, 3.100f, 1.239f, 2.772f, 0.120f, 0.550f},
};

struct GtaGfxHost {
    virtual ~GtaGfxHost() {}
    virtual int addBox(float cx, float cy, float cz,
                       float yaw, float pitch, float roll,
                       float hx, float hy, float hz,
                       int texId, int r, int g, int b, int glow) = 0;
    virtual void updateRotBox(int handle,
                              float cx, float cy, float cz,
                              float yaw, float pitch, float roll,
                              int r, int g, int b, int glow) = 0;
protected:
    GtaGfxHost() {}
private:
    GtaGfxHost(const GtaGfxHost &);
    GtaGfxHost &operator=(const GtaGfxHost &);
};

// Kleiner Zustandsblock (kein Heap): Handles der 24 Abendfenster,
// Bauzaehler und das Daemmerungs-Flag (-1 unbekannt, 0 Tag, 1 Abend).
struct GtaGfxState {
    int winHandle[GFX_WIN_COUNT];
    int staticCount;
    int dynCount;
    int built;
    int glowOn;
};

// Zustand auf Anfangswerte zuruecksetzen (Tag-Stand unbekannt,
// damit der erste Tick die Abendfarben sicher setzt).
static void gfxReset(GtaGfxState *st) {
    int i = 0;
    if (st == NULL) return;
    st->staticCount = 0;
    st->dynCount = 0;
    st->built = 0;
    st->glowOn = -1;
    for (i = 0; i < GFX_WIN_COUNT; i++) st->winHandle[i] = -1;
}

// Statische Details bauen (100 Boxen: 48 Fahrbahnmarkierungen +
// 52 Dachdetails). Beim Weltaufbau VOR dem Spieler-Block aufrufen,
// damit die Boxen im statischen Spatial-Grid landen. Rueckgabe
// ist die gebaute Boxzahl (0 bei NULL-Host).
static int gfxBuildStatic(GtaGfxState *st, GtaGfxHost *host) {
    int i = 0;
    int made = 0;
    if (st == NULL || host == NULL) return 0;
    for (i = 0; i < GFX_PAINT_COUNT; i++) {
        host->addBox(kGfxPaint[i].x, kGfxPaint[i].y, kGfxPaint[i].z,
                     kGfxPaint[i].yaw, 0.0f, 0.0f,
                     kGfxPaint[i].hx, kGfxPaint[i].hy, kGfxPaint[i].hz,
                     GFX_TEX_FLAT, GFX_PAINT_R, GFX_PAINT_G, GFX_PAINT_B, 0);
        made++;
    }
    for (i = 0; i < GFX_ROOF_COUNT; i++) {
        host->addBox(kGfxRoof[i].x, kGfxRoof[i].y, kGfxRoof[i].z,
                     kGfxRoof[i].yaw, 0.0f, 0.0f,
                     kGfxRoof[i].hx, kGfxRoof[i].hy, kGfxRoof[i].hz,
                     GFX_TEX_FLAT, kGfxRoof[i].r, kGfxRoof[i].g, kGfxRoof[i].b, 0);
        made++;
    }
    st->staticCount = made;
    return made;
}

// 24 Abendfenster im dynamischen Pool bauen (Startfarbe Tagglas).
// Nach dem Spieler-Block aufrufen (Index >= playerCpuStart);
// Rueckgabe 24, bei NULL-Eingaben 0.
static int gfxBuildEvening(GtaGfxState *st, GtaGfxHost *host) {
    int i = 0;
    int made = 0;
    if (st == NULL || host == NULL) return 0;
    for (i = 0; i < GFX_WIN_COUNT; i++) {
        st->winHandle[i] = host->addBox(
            kGfxWin[i].x, kGfxWin[i].y, kGfxWin[i].z, kGfxWin[i].yaw,
            0.0f, 0.0f, kGfxWin[i].hx, kGfxWin[i].hy, kGfxWin[i].hz,
            GFX_TEX_FLAT, GFX_WIN_DAY_R, GFX_WIN_DAY_G, GFX_WIN_DAY_B, 0);
        made++;
    }
    st->dynCount = made;
    st->built = 1;
    st->glowOn = 0;
    return made;
}

// Daemmerungs-Tick: schaltet die 24 Fenster nur bei Wechsel der
// 0,25-Schwelle um (Tagglas -> Gold, glow an/aus); sonst 0
// Host-Aufrufe. Rueckgabe ist die Zahl der updateRotBox-Aufrufe.
static int gfxEveningTick(GtaGfxState *st, GtaGfxHost *host, float glowAmt) {
    float g = glowAmt;
    int on = 0;
    int i = 0;
    int calls = 0;
    if (st == NULL || host == NULL || st->built == 0) return 0;
    if (!(g >= 0.0f)) g = 0.0f;
    if (g > 1.0f) g = 1.0f;
    on = (g > GFX_GLOW_ON) ? 1 : 0;
    if (on == st->glowOn) return 0;
    st->glowOn = on;
    for (i = 0; i < GFX_WIN_COUNT; i++) {
        if (st->winHandle[i] < 0) continue;
        if (on != 0) {
            host->updateRotBox(st->winHandle[i], kGfxWin[i].x, kGfxWin[i].y,
                               kGfxWin[i].z, kGfxWin[i].yaw, 0.0f, 0.0f,
                               GFX_WIN_NIGHT_R, GFX_WIN_NIGHT_G, GFX_WIN_NIGHT_B, 1);
        } else {
            host->updateRotBox(st->winHandle[i], kGfxWin[i].x, kGfxWin[i].y,
                               kGfxWin[i].z, kGfxWin[i].yaw, 0.0f, 0.0f,
                               GFX_WIN_DAY_R, GFX_WIN_DAY_G, GFX_WIN_DAY_B, 0);
        }
        calls++;
    }
    return calls;
}

#endif // GTA_PS2_GFX_DETAILS_H
