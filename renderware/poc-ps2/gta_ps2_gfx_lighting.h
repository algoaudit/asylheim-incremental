// GTA San-Andreas-PS2-Beleuchtung, Boden-Kontaktschatten und
// Nacht-Lichtkegel fuer die PS2 (EE, C++98, Zero Heap, kein STL).
// Reine Ganzzahl-/Fixpunkt-Arithmetik im Hot-Path: die Sonnen-
// richtung kommt aus einer 64er-LUT (x1000 gerastert), die
// Fahrzeug-Vorwaertsrichtungen aus einer 64er-Kurs-LUT. Pro
// Flaeche genau 3 Multiplikationen (Skalarprodukt mit der LUT-
// Sonne in 256er-Fixpunkt-Tints). Kosten: < 0,25 ms je Bild.
//
// Farbskala der Engine (wie emitCpuBox in main_ps2.cpp): die
// Box-Farben sind Vertex-RGB 0..255, die Flaechen-Multiplikatoren
// hier sind 256er-Fixpunkt (256 = neutral, wie der Tint /128 bei
// den Meshes, nur auf 256 normiert). Ergebnis wird immer auf
// 0..255 geklemmt, bevor die GS es liest.
//
// Upgrade A - 3-Seiten-Beleuchtung + Horizont-Distanznebel:
//   gfxPrepareFrame() berechnet je Bild einmalig Sonnen-/Mond-
//   richtung, warme Goldstunde (05:30..08:30 und 17:30..20:30),
//   klares Tageslicht (09:00..17:00) und kuehles Mondlicht-Blau
//   (21:00..05:00) samt Wetter-Daempfung. gfxLightFaceRgb() gibt
//   je Welt-Normale (nx,ny,nz) die beleuchtete Wolkenfarbe aus:
//   sonnenbeschienene Fassade warm (~1,06x), Dach (+Z) leicht
//   himmelgetoent, Schattenseite 0,56..0,64x kuehl-tief statt
//   Einheitsgrau. gfxApplyHorizonFog() blendet Objekte jenseits
//   fogStart (z. B. 140..420 m) sanft in exakt die Horizontfarbe
//   (horR,horG,horB) - ferne Haeuser und Baeume verschmelzen mit
//   dem Niedersachsen-Horizont statt hart aufzuploppen.
//
// Upgrade B - weiche Boden-Kontaktschatten (18 dynamische Boxen,
// 0 wallCols): flache dunkle Quads (hz 0,02, z 0,04, RGB
// 24,26,32, glow 0) unter Heim-Bulli, Spieler (aus im Bulli),
// den 14 aktiven Alive-Fahrzeugen (B68/Im Rehhagen, HESEPE-LAB-
// Bus, RB18-Zug) und bis zu 2 nahen Bewohnern. Die Boxen liegen
// im dynamischen Pool ab playerCpuStart (Wache cpuBoxes[3800]).
//
// Upgrade C - warme Abend-/Nacht-Lichtkegel (8 dynamische
// Boxen, 0 wallCols): 2 Bulli-Scheinwerfer-Kegel vor der Front
// (z 0,05, RGB 235,215,150, glow 1, nur bei drivingBulli und
// glowAmt > 0,25, sonst geparkt z -50) plus 6 goldene Laternen-
// Lichtpfuetzen entlang LAB-Tor und Im Rehhagen (glowAmt > 0,25,
// sonst geparkt). Physikalisch liegen alle Kegel auf dem Asphalt
// (Asphalt-Oberkante z 0,00 in Hesepe), Schatten 2 cm darueber,
// Kegel 5 cm darueber - kein Z-Fighting mit der Strasse.
#ifndef GTA_PS2_GFX_LIGHTING_H
#define GTA_PS2_GFX_LIGHTING_H

#include <stddef.h>

#define GFX_SUN_LUT_COUNT 64
#define GFX_SHADOW_COUNT 18
#define GFX_CONE_COUNT 8
#define GFX_DYNAMIC_BOXES 26
#define GFX_VEHICLE_SLOTS 14
#define GFX_PERSON_SLOTS 2
#define GFX_PARK_Z (-50.0f)
#define GFX_SHADOW_Z 0.04f
#define GFX_CONE_Z 0.05f
#define GFX_GLOW_ON 0.25f

// Sonnen-/Mondrichtung je 1/64 Tag (22,5 Spielminuten), x1000.
// Tagbogen 05:30..20:30 (Ost ueber Sued nach West), Nachtbogen
// 20:30..05:30 (Mond, gleiche Bahnform). Die zwei Sprungstellen
// (14->15 bei 05:30 und 54->55 bei 20:30, Sonne setzt westlich,
// Mond geht oestlich auf) werden in gfxPrepareFrame gesnappt.
static const int kGfxSunLut[GFX_SUN_LUT_COUNT][3] = {
    { 250,-746, 617}, /* 00.00 */
    { 156,-758, 633}, /* 00.38 */
    {  62,-764, 642}, /* 00.75 */
    { -31,-765, 643}, /* 01.12 */
    {-125,-761, 637}, /* 01.50 */
    {-219,-751, 623}, /* 01.88 */
    {-314,-735, 602}, /* 02.25 */
    {-408,-712, 571}, /* 02.62 */
    {-503,-682, 531}, /* 03.00 */
    {-597,-643, 479}, /* 03.38 */
    {-688,-594, 416}, /* 03.75 */
    {-774,-535, 339}, /* 04.12 */
    {-851,-462, 249}, /* 04.50 */
    {-914,-378, 146}, /* 04.88 */
    {-959,-283,  32}, /* 05.25 */
    { 972,-235, -24}, /* 05.62 */
    { 954,-296,  47}, /* 06.00 */
    { 928,-354, 116}, /* 06.38 */
    { 895,-408, 181}, /* 06.75 */
    { 856,-457, 242}, /* 07.12 */
    { 811,-502, 299}, /* 07.50 */
    { 763,-543, 350}, /* 07.88 */
    { 712,-580, 397}, /* 08.25 */
    { 658,-612, 438}, /* 08.62 */
    { 603,-640, 475}, /* 09.00 */
    { 547,-665, 508}, /* 09.38 */
    { 491,-687, 537}, /* 09.75 */
    { 434,-705, 561}, /* 10.12 */
    { 377,-720, 582}, /* 10.50 */
    { 320,-733, 600}, /* 10.88 */
    { 263,-744, 614}, /* 11.25 */
    { 206,-752, 626}, /* 11.62 */
    { 150,-758, 634}, /* 12.00 */
    {  94,-763, 640}, /* 12.38 */
    {  37,-765, 643}, /* 12.75 */
    { -19,-765, 644}, /* 13.12 */
    { -75,-764, 641}, /* 13.50 */
    {-131,-760, 636}, /* 13.88 */
    {-188,-755, 629}, /* 14.25 */
    {-244,-747, 618}, /* 14.62 */
    {-301,-737, 605}, /* 15.00 */
    {-358,-725, 588}, /* 15.38 */
    {-415,-710, 569}, /* 15.75 */
    {-472,-693, 545}, /* 16.12 */
    {-528,-673, 518}, /* 16.50 */
    {-585,-649, 487}, /* 16.88 */
    {-640,-622, 451}, /* 17.25 */
    {-694,-591, 411}, /* 17.62 */
    {-746,-556, 366}, /* 18.00 */
    {-796,-517, 316}, /* 18.38 */
    {-841,-473, 262}, /* 18.75 */
    {-882,-425, 202}, /* 19.12 */
    {-918,-372, 138}, /* 19.50 */
    {-946,-316,  71}, /* 19.88 */
    {-967,-256,   0}, /* 20.25 */
    { 968,-249,  -8}, /* 20.62 */
    { 931,-348, 109}, /* 21.00 */
    { 874,-436, 216}, /* 21.38 */
    { 801,-512, 311}, /* 21.75 */
    { 718,-576, 392}, /* 22.12 */
    { 628,-628, 460}, /* 22.50 */
    { 535,-670, 515}, /* 22.88 */
    { 440,-703, 559}, /* 23.25 */
    { 345,-728, 592}  /* 23.62 */
};

// Kurs-LUT (Vorwaerts = (cos yaw, sin yaw) der Engine), x1000,
// 64 Schritte je Vollkreis. Ersetzt die teuren Winkelfunktionen
// beim Poseieren der 26 dynamischen Boxen je Bild.
static const int kGfxHeadCos[GFX_SUN_LUT_COUNT] = {
    1000, 995, 981, 957, 924, 882, 831, 773,
     707, 634, 556, 471, 383, 290, 195,  98,
       0, -98,-195,-290,-383,-471,-556,-634,
    -707,-773,-831,-882,-924,-957,-981,-995,
   -1000,-995,-981,-957,-924,-882,-831,-773,
    -707,-634,-556,-471,-383,-290,-195, -98,
       0,  98, 195, 290, 383, 471, 556, 634,
     707, 773, 831, 882, 924, 957, 981, 995
};
static const int kGfxHeadSin[GFX_SUN_LUT_COUNT] = {
       0,  98, 195, 290, 383, 471, 556, 634,
     707, 773, 831, 882, 924, 957, 981, 995,
    1000, 995, 981, 957, 924, 882, 831, 773,
     707, 634, 556, 471, 383, 290, 195,  98,
       0, -98,-195,-290,-383,-471,-556,-634,
    -707,-773,-831,-882,-924,-957,-981,-995,
   -1000,-995,-981,-957,-924,-882,-831,-773,
    -707,-634,-556,-471,-383,-290,-195, -98
};

// Laternen-Lichtpfuetzen (x, y) auf echtem Asphalt: LAB-Tor-Front
// (Tor bei (0,-22) aus lmBuildLabGate in main_ps2.cpp) und die
// Ringstrassen Im Rehhagen West/Ost (Mittelpunkte (-42,-16.5)
// und (42,-16.5), Breite 3,6 m aus dem Dorfbau).
static const float kGfxLanternPos[6][2] = {
    {   0.0f, -20.0f}, /* LAB-Tor, Mitte */
    {  -4.0f, -20.5f}, /* LAB-Tor, West */
    {   4.0f, -20.5f}, /* LAB-Tor, Ost */
    { -38.0f, -16.5f}, /* Im Rehhagen West */
    { -46.0f, -16.5f}, /* Im Rehhagen West, zweiter Mast */
    {  42.0f, -16.5f}  /* Im Rehhagen Ost */
};

struct GtaGfxLightState {
    float sunX, sunY, sunZ;      // LUT-Sonnenrichtung (Welt, normiert)
    int sunX256, sunY256, sunZ256; // dieselbe Richtung in 256er-Fixpunkt
    float sunI;                  // Sonnenstaerke (Mond: 0,10)
    float amb;                   // Umgebungslicht der Phase
    float warm;                  // 0..1 Goldstunden-Waerme
    float nightW;                // 0..1 Mondnacht-Anteil
    float dayW;                  // 0..1 Taglicht-Anteil (nachts 0)
    float glowAmt;               // 0..1 Fenster-/Laternen-Glut des Moduls
    int amb256, sunI256;         // Fixpunkt-256-Abbilder fuer den Hot-Path
    int tintR256, tintG256, tintB256; // Phasen-Tint (Tag/Gold/Mond, Wetter)
    int horR, horG, horB;        // exakte Horizont-/Nebelfarbe dieses Bilds
    float fogStart, fogEnd;      // Horizontnebel in Metern
    int isMoon;                  // 1 = Mond statt Sonne (20:30..05:30)
    int ready;                   // 1 nach erstem gfxPrepareFrame
    int boxesReady;              // 1 nach Host-Anlage der 26 Boxen
    int shadowCpu[GFX_SHADOW_COUNT]; // CpuBox-Indizes Schatten (Host fuellt)
    int coneCpu[GFX_CONE_COUNT];     // CpuBox-Indizes Lichtkegel (Host fuellt)
};

struct GfxActor {
    float x, y, z, yaw;
    int active;   // 1 = sichtbar/parkend vorhanden
    int kind;     // 0 Pkw, 1 Bus, 2 RB18-Wagen, 3 Person
};

struct GfxFrameInput {
    float bulliX, bulliY, bulliYaw;
    int drivingBulli;
    float playerX, playerY;
    int playerActive;
    float glowAmt;               // Atmosphaeren-Glut des Hosts (0..1)
    GfxActor vehicles[GFX_VEHICLE_SLOTS];
    int vehicleCount;            // 0..14, Rest gilt als inaktiv
    GfxActor persons[GFX_PERSON_SLOTS];
    int personCount;             // 0..2 naechste Bewohner
};

struct GfxBoxPose {
    float x, y, z, yaw;
    float hx, hy, hz;            // Halbmassse wie CpuBox/poseWeaponBox
    int visible;
    int r, g, b;                 // Vertex-RGB 0..255
    int glow;                    // 1 = Leuchtflaeche (CpuBox.glow)
};

static float gfxClampf(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}
static int gfxClampi(int v, int lo, int hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}
static int gfxMix256(int a, int b, int t256) {
    return a + (((b - a) * t256) >> 8);
}
static float gfxSmooth01(float t) {
    float c = gfxClampf(t, 0.0f, 1.0f);
    return c * c * (3.0f - 2.0f * c);
}
// Weiche Goldstunden-Glocke um `center` (Stunden, Halbwert in h).
static float gfxHourBump(float hour, float center, float halfWidth) {
    float d = hour - center;
    if (d < 0.0f) d = -d;
    return gfxSmooth01(1.0f - d / halfWidth);
}
static int gfxRound256(float v) {
    return (int)(v * 256.0f + (v >= 0.0f ? 0.5f : -0.5f));
}

// Kurs-LUT: Vorwaerts zu einem Yaw (Engine-Konvention fx=cos yaw,
// fy=sin yaw). Linear zwischen den 64 Stuetzstellen interpoliert.
static void gfxHeadingCosSin(float yaw, float *outC, float *outS) {
    float t = yaw * 10.18591636f; // 64 / (2*pi)
    int i = (int)t;
    float frac;
    if ((float)i > t) i -= 1;     // floor fuer negative Yaws
    frac = t - (float)i;
    i = i & 63;
    int j = (i + 1) & 63;
    int c0 = kGfxHeadCos[i], c1 = kGfxHeadCos[j];
    int s0 = kGfxHeadSin[i], s1 = kGfxHeadSin[j];
    int ci = c0 + (int)((float)(c1 - c0) * frac + 0.5f);
    int si = s0 + (int)((float)(s1 - s0) * frac + 0.5f);
    if (outC != NULL) *outC = (float)ci * 0.001f;
    if (outS != NULL) *outS = (float)si * 0.001f;
}

// Einmal je Bild aufrufen (vor dem Box-/Mesh-Emit). gameHour ist
// die Spielstunde 0..24 (Engine: dayClock), weatherState 0 klar,
// 1 bewoelkt, 2 Regen. (horR,horG,horB) und fogStart/fogEnd
// kommen vom Host (Atmosphaere in main_ps2.cpp: exakt die
// Horizont- und Nebelfarbe); fogEnd <= fogStart waehlt die
// Wetter-Standardwerte (klar 240..450, bewoelkt 195..390,
// Regen 140..300 m). Ein NULL-Zustand ist eine stumme No-Op.
static void gfxPrepareFrame(GtaGfxLightState *st, float gameHour,
                            int weatherState, int horR, int horG,
                            int horB, float fogStart, float fogEnd) {
    if (st == NULL) return;
    float h = gameHour;
    if (h != h) h = 12.0f; // NaN-Wache: Mittag
    while (h < 0.0f) h += 24.0f;
    while (h >= 24.0f) h -= 24.0f;

    // Sonnen-/Mondrichtung aus der 64er-LUT (linear, Sprungstellen
    // 05:30 und 20:30 gesnappt statt interpoliert).
    float pos = h * (64.0f / 24.0f);
    int i0 = (int)pos;
    float frac = pos - (float)i0;
    if (i0 == 14 || i0 == 54) frac = frac < 0.5f ? 0.0f : 1.0f;
    int i1 = (i0 + 1) & 63;
    float x = (float)kGfxSunLut[i0][0]
        + ((float)kGfxSunLut[i1][0] - (float)kGfxSunLut[i0][0]) * frac;
    float y = (float)kGfxSunLut[i0][1]
        + ((float)kGfxSunLut[i1][1] - (float)kGfxSunLut[i0][1]) * frac;
    float z = (float)kGfxSunLut[i0][2]
        + ((float)kGfxSunLut[i1][2] - (float)kGfxSunLut[i0][2]) * frac;
    st->sunX = x * 0.001f;
    st->sunY = y * 0.001f;
    st->sunZ = z * 0.001f;
    st->sunX256 = gfxRound256(st->sunX);
    st->sunY256 = gfxRound256(st->sunY);
    st->sunZ256 = gfxRound256(st->sunZ);

    int isMoon = (h >= 20.5f || h < 5.5f) ? 1 : 0;
    st->isMoon = isMoon;
    float elev = gfxClampf(st->sunZ, 0.0f, 1.0f);

    // Goldstunde: weiche Glocke um 07:00 und 19:00 (Fenster
    // 05:30..08:30 und 17:30..20:30), Mondnacht weich ab 20:30.
    float warm = gfxHourBump(h, 7.0f, 1.6f);
    float warmAbend = gfxHourBump(h, 19.0f, 1.6f);
    if (warmAbend > warm) warm = warmAbend;
    float nightW = 0.0f;
    if (h >= 20.5f) nightW = gfxSmooth01((h - 20.5f) / 1.0f);
    else if (h < 5.5f) nightW = 1.0f - gfxSmooth01((h - 4.5f) / 1.0f);
    if (nightW > 0.5f) warm *= (1.0f - nightW);

    // Wetter-Daempfung wie kDim/kCool in der Atmosphaere:
    // bewoelkt dimmt und kuehlt, Regen noch staerker.
    float dimF = 1.0f, warmF = 1.0f, coolAmt = 0.0f;
    if (weatherState == 1) {
        dimF = 0.74f; warmF = 0.85f; coolAmt = 0.5f;
    } else if (weatherState == 2) {
        dimF = 0.48f; warmF = 0.60f; coolAmt = 1.0f;
    }
    warm = gfxClampf(warm * warmF, 0.0f, 1.0f);

    if (isMoon) {
        st->sunI = 0.10f * dimF;
        st->amb = 0.34f * dimF + coolAmt * 0.03f;
        st->dayW = 0.0f;
    } else {
        st->sunI = (0.30f + 1.15f * elev) * dimF;
        st->amb = (0.42f + 0.23f * gfxClampf(st->sunZ * 1.4f, 0.0f, 1.0f)) * dimF
                + coolAmt * 0.03f;
        st->dayW = gfxClampf(st->sunZ * 2.2f, 0.0f, 1.0f);
    }
    st->sunI = gfxClampf(st->sunI, 0.0f, 1.30f);
    st->amb = gfxClampf(st->amb, 0.05f, 1.20f);
    st->warm = warm;
    st->nightW = nightW;
    st->glowAmt = gfxClampf(nightW + warm * 0.40f, 0.0f, 1.0f);
    st->amb256 = gfxRound256(st->amb);
    st->sunI256 = gfxRound256(st->sunI);

    // Phasen-Tint (256er-Fixpunkt): Tag (265,258,250), Goldstunde
    // warm (281,245,199), Mondnacht kuehl-blau (209,230,286),
    // Wetter kuehlt zusaetzlich Richtung (240,250,266).
    int warm256 = gfxRound256(warm);
    int night256 = gfxRound256(nightW);
    int tintR = gfxMix256(265, 281, warm256);
    int tintG = gfxMix256(258, 245, warm256);
    int tintB = gfxMix256(250, 199, warm256);
    tintR = gfxMix256(tintR, 209, night256);
    tintG = gfxMix256(tintG, 230, night256);
    tintB = gfxMix256(tintB, 286, night256);
    int cool256 = (int)(coolAmt * 0.35f * 256.0f + 0.5f);
    st->tintR256 = gfxMix256(tintR, 240, cool256);
    st->tintG256 = gfxMix256(tintG, 250, cool256);
    st->tintB256 = gfxMix256(tintB, 266, cool256);

    st->horR = gfxClampi(horR, 0, 255);
    st->horG = gfxClampi(horG, 0, 255);
    st->horB = gfxClampi(horB, 0, 255);
    if (fogEnd <= fogStart + 1.0f) {
        if (weatherState == 1) { fogStart = 195.0f; fogEnd = 390.0f; }
        else if (weatherState == 2) { fogStart = 140.0f; fogEnd = 300.0f; }
        else { fogStart = 240.0f; fogEnd = 450.0f; }
    }
    if (fogStart < 0.0f) fogStart = 0.0f;
    st->fogStart = fogStart;
    st->fogEnd = fogEnd;
    st->ready = 1;
}

// Flaechen-Multiplikatoren (256er-Fixpunkt, 256 = neutral) fuer
// eine Welt-Normale. Genau 3 Multiplikationen im Skalarprodukt
// (nx,ny,nz) x LUT-Sonne; der Rest sind Schiebe-/Clip-Operationen.
// Ergebnis: sonnenbeschienene Fassade warm und hell, Dach (+Z)
// leicht himmelgetoent aufgehellt, Boden (-Z) abgedunkelt,
// Schattenseite kuehl-tief (B-Kanal behaelt die Oberhand).
// glow=1 blendet nachts Richtung warmes Lampenlicht (312,269,200)
// wie die Fenster-Glut in emitCpuBox. NULL-Zeiger sind No-Ops.
static void gfxLightFaceMult256(const GtaGfxLightState *st,
                                float nx, float ny, float nz, int glow,
                                int *outR, int *outG, int *outB) {
    if (outR != NULL) *outR = 256;
    if (outG != NULL) *outG = 256;
    if (outB != NULL) *outB = 256;
    if (st == NULL || !st->ready) return;
    int nxi = (int)(nx * 256.0f);
    int nyi = (int)(ny * 256.0f);
    int nzi = (int)(nz * 256.0f);
    if (nx != nx || ny != ny || nz != nz) { nxi = 0; nyi = 0; nzi = 256; }
    int nd256 = ((nxi * st->sunX256 + nyi * st->sunY256
                  + nzi * st->sunZ256) >> 8);
    nd256 = gfxClampi(nd256, -256, 256);
    int face256 = st->amb256;
    if (nd256 > 0) face256 += (st->sunI256 * nd256) >> 9;
    if (nz > 0.7f) face256 += 14;                        // Himmel-Dach
    else if (nz < -0.7f) face256 = (face256 * 184) >> 8; // Boden 0,72x
    int mr = (face256 * st->tintR256) >> 8;
    int mg = (face256 * st->tintG256) >> 8;
    int mb = (face256 * st->tintB256) >> 8;
    if (nd256 <= 0) { // Schattenseite: kuehl statt flachgrau
        mr = (mr * 235) >> 8;
        mg = (mg * 248) >> 8;
        mb = (mb * 276) >> 8;
    }
    if (glow && st->glowAmt > 0.02f) {
        int gm256 = gfxRound256(st->glowAmt);
        mr += (((296 - mr) * gm256) >> 8);
        mg += (((256 - mg) * gm256) >> 8);
        mb += (((190 - mb) * gm256) >> 8);
    }
    if (outR != NULL) *outR = gfxClampi(mr, 0, 512);
    if (outG != NULL) *outG = gfxClampi(mg, 0, 512);
    if (outB != NULL) *outB = gfxClampi(mb, 0, 512);
}

// Beleuchtete Vertex-Farbe (0..255) aus Basis-RGB (0..255),
// Welt-Normale und Objekt-Variation scale256 (256 = neutral,
// Engine: objVary 0,94..1,06 x 256). Intern ueber
// gfxLightFaceMult256, damit Box- und Musterpfade identisch sind.
static void gfxLightFaceRgb(const GtaGfxLightState *st,
                            int baseR, int baseG, int baseB,
                            float nx, float ny, float nz, int glow,
                            int scale256, int *outR, int *outG, int *outB) {
    int mr = 256, mg = 256, mb = 256;
    gfxLightFaceMult256(st, nx, ny, nz, glow, &mr, &mg, &mb);
    int sc = scale256 < 0 ? 0 : scale256;
    mr = (mr * sc) >> 8;
    mg = (mg * sc) >> 8;
    mb = (mb * sc) >> 8;
    if (outR != NULL) *outR = gfxClampi((baseR * mr) >> 8, 0, 255);
    if (outG != NULL) *outG = gfxClampi((baseG * mg) >> 8, 0, 255);
    if (outB != NULL) *outB = gfxClampi((baseB * mb) >> 8, 0, 255);
}

// Horizontnebel-Faktor 0..0,95 fuer eine Tiefe in Metern
// (wie fogFactor/kFogMax in main_ps2.cpp, Range aus dem Zustand).
static float gfxFogFactor(const GtaGfxLightState *st, float depth) {
    if (st == NULL || !st->ready) return 0.0f;
    if (!(depth == depth)) return 0.0f; // NaN: kein Nebel, kein NaN-Erbe
    if (depth <= st->fogStart) return 0.0f;
    float span = st->fogEnd - st->fogStart;
    if (span < 1.0f) return 0.95f;
    float f = (depth - st->fogStart) / span * 0.95f;
    return gfxClampf(f, 0.0f, 0.95f);
}

// Sanfte GTA-Horizont-Distanznebel-Mischung: Farbe je Kanal von
// (r,g,b) Richtung exakter Horizontfarbe des Zustands. Bei
// Tiefe 0 exakt die Ausgangsfarbe, ab fogEnd 95 % Horizont.
static void gfxApplyHorizonFog(const GtaGfxLightState *st,
                               int r, int g, int b, float dist,
                               int *outR, int *outG, int *outB) {
    if (st == NULL) {
        if (outR != NULL) *outR = gfxClampi(r, 0, 255);
        if (outG != NULL) *outG = gfxClampi(g, 0, 255);
        if (outB != NULL) *outB = gfxClampi(b, 0, 255);
        return;
    }
    float f = gfxFogFactor(st, dist);
    float om = 1.0f - f;
    if (outR != NULL) *outR = gfxClampi((int)((float)r * om + (float)st->horR * f + 0.5f), 0, 255);
    if (outG != NULL) *outG = gfxClampi((int)((float)g * om + (float)st->horG * f + 0.5f), 0, 255);
    if (outB != NULL) *outB = gfxClampi((int)((float)b * om + (float)st->horB * f + 0.5f), 0, 255);
}

static void gfxParkPose(GfxBoxPose *p, int r, int g, int b, int glow) {
    p->x = 0.0f; p->y = 0.0f; p->z = GFX_PARK_Z; p->yaw = 0.0f;
    p->hx = 0.1f; p->hy = 0.1f; p->hz = 0.02f;
    p->visible = 0;
    p->r = r; p->g = g; p->b = b; p->glow = glow;
}

// Alle 26 dynamischen Posen eines Bilds in fester Reihenfolge:
//   [0] Heim-Bulli-Schatten, [1] Spieler-Schatten,
//   [2..15] Alive-Fahrzeuge 0..13 (Pkw/Bus/RB18),
//   [16..17] Bewohner-Schatten, [18..19] Bulli-Lichtkegel,
//   [20..25] Laternen-Lichtpfuetzen.
// Reine Wert-Arithmetik auf dem Eingabe-Stapel (kein Zeichnen):
// der Host kopiert die Posen 1:1 in seine CpuBoxen (poseWeaponBox
// in main_ps2.cpp). Unsichtbare Posen sind auf z -50 geparkt;
// Kegel/Pfuetzen folgen der Host-Glut (glowAmt > 0,25).
static void gfxComputePoses(const GtaGfxLightState *st,
                            const GfxFrameInput *in,
                            GfxBoxPose poses[GFX_DYNAMIC_BOXES]) {
    (void)st; // Posen haengen nur an den Eingaben, nicht an der Phase
    if (poses == NULL) return;
    int i;
    for (i = 0; i < GFX_DYNAMIC_BOXES; i++)
        gfxParkPose(&poses[i], 24, 26, 32, 0);
    if (in == NULL) return;

    // [0] Heim-Bulli: grosser Schatten exakt mit Position/Yaw.
    poses[0].x = in->bulliX; poses[0].y = in->bulliY; poses[0].z = GFX_SHADOW_Z;
    poses[0].yaw = in->bulliYaw;
    poses[0].hx = 2.30f; poses[0].hy = 1.05f; poses[0].hz = 0.02f;
    poses[0].visible = 1;

    // [1] Spieler: kompakter Schatten, im Bulli aus (Sitz im Auto).
    if (in->playerActive && !in->drivingBulli) {
        poses[1].x = in->playerX; poses[1].y = in->playerY; poses[1].z = GFX_SHADOW_Z;
        poses[1].yaw = 0.0f;
        poses[1].hx = 0.42f; poses[1].hy = 0.42f; poses[1].hz = 0.02f;
        poses[1].visible = 1;
    }

    // [2..15] Alive-Fahrzeuge: Grundrisse je Art (Bus lang, Zug breit).
    int vc = in->vehicleCount < 0 ? 0 : in->vehicleCount;
    if (vc > GFX_VEHICLE_SLOTS) vc = GFX_VEHICLE_SLOTS;
    for (i = 0; i < vc; i++) {
        const GfxActor *a = &in->vehicles[i];
        GfxBoxPose *p = &poses[2 + i];
        if (!a->active) continue;
        p->x = a->x; p->y = a->y; p->z = GFX_SHADOW_Z; p->yaw = a->yaw;
        if (a->kind == 1) { p->hx = 5.20f; p->hy = 1.25f; }      // Linienbus
        else if (a->kind == 2) { p->hx = 5.00f; p->hy = 1.30f; } // RB18-Wagen
        else { p->hx = 2.10f; p->hy = 0.95f; }                   // Pkw/Lkw
        p->hz = 0.02f;
        p->visible = 1;
    }

    // [16..17] Bis zu 2 nahe Bewohner (Host waehlt die naechsten).
    int pc = in->personCount < 0 ? 0 : in->personCount;
    if (pc > GFX_PERSON_SLOTS) pc = GFX_PERSON_SLOTS;
    for (i = 0; i < pc; i++) {
        const GfxActor *a = &in->persons[i];
        GfxBoxPose *p = &poses[16 + i];
        if (!a->active) continue;
        p->x = a->x; p->y = a->y; p->z = GFX_SHADOW_Z; p->yaw = a->yaw;
        p->hx = 0.40f; p->hy = 0.40f; p->hz = 0.02f;
        p->visible = 1;
    }

    int nightOn = in->glowAmt > GFX_GLOW_ON ? 1 : 0;

    // [18..19] Bulli-Scheinwerfer-Kegel vor der Front (wie die
    // Beam-Boxen: Mitte 4,4 m vor Mitte, +-0,62 m seitlich).
    if (in->drivingBulli && nightOn) {
        float fx, fy;
        gfxHeadingCosSin(in->bulliYaw, &fx, &fy);
        float rx = -fy, ry = fx;
        int s;
        for (s = 0; s < 2; s++) {
            float side = s == 0 ? 0.62f : -0.62f;
            GfxBoxPose *p = &poses[18 + s];
            p->x = in->bulliX + fx * 4.4f + rx * side;
            p->y = in->bulliY + fy * 4.4f + ry * side;
            p->z = GFX_CONE_Z;
            p->yaw = in->bulliYaw;
            p->hx = 2.30f; p->hy = 0.34f; p->hz = 0.03f;
            p->visible = 1;
            p->r = 235; p->g = 215; p->b = 150;
            p->glow = 1;
        }
    } else {
        poses[18].r = 235; poses[18].g = 215; poses[18].b = 150; poses[18].glow = 1;
        poses[19].r = 235; poses[19].g = 215; poses[19].b = 150; poses[19].glow = 1;
    }

    // [20..25] Laternen-Lichtpfuetzen auf festen Asphalt-Punkten.
    if (nightOn) {
        int li;
        for (li = 0; li < 6; li++) {
            GfxBoxPose *p = &poses[20 + li];
            p->x = kGfxLanternPos[li][0];
            p->y = kGfxLanternPos[li][1];
            p->z = GFX_CONE_Z;
            p->yaw = 0.0f;
            p->hx = 1.60f; p->hy = 1.60f; p->hz = 0.02f;
            p->visible = 1;
            p->r = 235; p->g = 196; p->b = 120;
            p->glow = 1;
        }
    } else {
        int li;
        for (li = 0; li < 6; li++) {
            poses[20 + li].r = 235; poses[20 + li].g = 196;
            poses[20 + li].b = 120; poses[20 + li].glow = 1;
        }
    }
}

#endif
