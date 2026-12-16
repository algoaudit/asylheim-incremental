// gta_weapons_vfx.h - Ego-Waffen Deluxe (Slots 1-3) + Rueckstoss und
// Muendungsblitz. Wird in main_ps2.cpp nach vmBoxSet eingebunden und
// nutzt dessen Box-Helfer plus die vmCpu-Slots (16 Boxen). Die
// Schutzregel evaluateShot bleibt unveraendert: hier wird nur gelegt,
// was der Spieler sieht, nie entschieden, was ein Schuss tut.
//
// Dreieck-Budget (waffen-eigene Boxen, 12 Dreiecke je Box): Messer
// 9 Boxen = 108, Schlaeger 9 = 108, Pistole feuernd 12 = 144 - immer
// unter 150, der 50-FPS-Takt bleibt unangetastet. Haende/Aermel sind
// Bestand und zaehlen nicht mit. (R16: Detail-Boxen an Griff/Klinge/
// Schlitten ergaenzt; vmCpu in main_ps2.cpp von 12 auf 16 Slots.)
#ifndef GTA_WEAPONS_VFX_H
#define GTA_WEAPONS_VFX_H

static const int kWvmTriPerBox = 12;
static const int kWvmKnifeBoxes = 9; // +Klingenrille, Griffkappe, Parierplatte (R16)   // Griff, Rille, Klingensteg, Klinge, Spitze, Ruecken
static const int kWvmBatBoxes = 9;   // +2 Tape-Ringe, Endkappe (R16)     // Knauf, Tape-Griff, Tape-Ring, Hals, Lauf, Ringband
static const int kWvmPistolBoxes = 12; // +Magazinbasis, Abzug, Schlittenriefen (R16)  // Griff, Rahmen, Schlitten, Lauf, Korn, Buegel, Kimme, 2 Blitzstacheln

static int wvmKnifeTris(void) { return kWvmKnifeBoxes * kWvmTriPerBox; }
static int wvmBatTris(void) { return kWvmBatBoxes * kWvmTriPerBox; }
static int wvmPistolTris(void) { return kWvmPistolBoxes * kWvmTriPerBox; }

// Glatter Rueckstoss: rec01 ist 1 beim Schuss und faellt auf 0. Die
// Ease-Out-Kurve wirft die Pistole sofort hoch und laesst sie weich
// zurueckfedern statt linear zu rucken.
static float wvmRecoilKick(float rec01) {
    float r = rec01;
    if (r < 0.0f) r = 0.0f;
    if (r > 1.0f) r = 1.0f;
    float inv = 1.0f - r;
    return 1.0f - inv * inv;
}

// Muendungsblitz in 3 Frames: frisch gross und weiss-golden, dann
// kleiner und waermer, zuletzt klein und orange. Frame aus der
// Restzeit wie in vmMuzzleT (0,07 s nach dem Schuss).
static int wvmFlashFrame(float muzzleT) {
    float age = 0.07f - muzzleT;
    if (age < 0.024f) return 0;
    if (age < 0.048f) return 1;
    return 2;
}
static float wvmFlashScale(int frame) {
    static const float kScale[3] = {1.5f, 1.0f, 0.55f};
    if (frame < 0) frame = 0;
    if (frame > 2) frame = 2;
    return kScale[frame];
}
static float wvmFlashPitch(int frame) {
    static const float kPitch[3] = {0.0f, 0.28f, 0.55f};
    if (frame < 0) frame = 0;
    if (frame > 2) frame = 2;
    return kPitch[frame];
}

// Ein Schuss: Rueckstoss und Blitzfenster wie bisher, dazu der
// Synchron-Punkt mit dem Schussknall (SFX_SHOT) im Aufruf.
static void wvmOnShot(void) {
    vmRecoilT = 0.18f;
    vmMuzzleT = 0.07f;
}

// Gemeinsamer Arm: Aermel, Manschette, Griffhand (Slots 0-2).
static void wvmArm(const float eye[3], const float F[3], const float R[3],
                   const float U[3], float sF, float sR, float sU,
                   float rF, float rR, float rU, float swingP) {
    vmBoxSet(vmCpu[0], eye, F, R, U, sF, sR, sU, 0.115f, 0.032f, 0.030f,
             makeColor(44, 52, 68), 0.42f, -0.45f, true);
    vmBoxSet(vmCpu[1], eye, F, R, U, rF - 0.052f, rR + 0.030f, rU - 0.038f,
             0.022f, 0.027f, 0.025f, makeColor(218, 222, 228), 0.42f, -0.45f, true);
    vmBoxSet(vmCpu[2], eye, F, R, U, rF, rR, rU, 0.034f, 0.026f, 0.024f,
             makeColor(214, 168, 130), -0.10f + swingP * 0.65f, -0.25f, true);
}

// Slot 1 - Messer: dunkler Ergonomie-Griff mit Rille, Stahl-Klingen-
// steg als Handschutz, gebuerstete Klinge und heller Ruecken als
// Lichtkante bis zur kurzen Spitze.
static void wvmPoseKnife(const float eye[3], const float F[3], const float R[3],
                         const float U[3], float rF, float rR, float rU,
                         float sF, float sR, float sU, float swingP) {
    float pt = 0.24f + swingP * 0.75f;
    float yw = -0.18f - swingP * 0.35f;
    wvmArm(eye, F, R, U, sF, sR, sU, rF, rR, rU, swingP);
    vmBoxSet(vmCpu[5], eye, F, R, U, rF + 0.025f, rR - 0.008f, rU + 0.016f,
             0.052f, 0.012f, 0.014f, makeColor(54, 42, 34), pt, yw, true);
    vmBoxSet(vmCpu[10], eye, F, R, U, rF + 0.030f, rR - 0.014f, rU + 0.023f,
             0.040f, 0.003f, 0.005f, makeColor(30, 24, 20), pt, yw, true);
    vmBoxSet(vmCpu[6], eye, F, R, U, rF + 0.075f, rR - 0.016f, rU + 0.030f,
             0.008f, 0.016f, 0.026f, makeColor(168, 174, 184), pt, yw, true);
    vmBoxSet(vmCpu[7], eye, F, R, U, rF + 0.155f, rR - 0.030f, rU + 0.052f,
             0.078f, 0.004f, 0.014f, makeColor(218, 224, 232), pt, yw, true);
    vmBoxSet(vmCpu[9], eye, F, R, U, rF + 0.150f, rR - 0.028f, rU + 0.064f,
             0.070f, 0.003f, 0.005f, makeColor(244, 248, 252), pt, yw, true);
    vmBoxSet(vmCpu[8], eye, F, R, U, rF + 0.238f, rR - 0.044f, rU + 0.074f,
             0.024f, 0.003f, 0.008f, makeColor(238, 242, 248), pt + 0.08f, yw, true);
    // R16 Detail: Klingenrille (Fuller), Griff-Endkappe, Parierplatte unten
    vmBoxSet(vmCpu[3], eye, F, R, U, rF + 0.150f, rR - 0.028f, rU + 0.052f,
             0.068f, 0.005f, 0.004f, makeColor(116, 124, 138), pt, yw, true);
    vmBoxSet(vmCpu[4], eye, F, R, U, rF + 0.016f, rR - 0.006f, rU + 0.014f,
             0.010f, 0.014f, 0.016f, makeColor(196, 202, 212), pt, yw, true);
    vmBoxSet(vmCpu[12], eye, F, R, U, rF + 0.070f, rR - 0.016f, rU + 0.022f,
             0.010f, 0.018f, 0.020f, makeColor(158, 166, 178), pt, yw, true);
}

// Slot 2 - Schlaeger: Knaufkappe, dunkler Tape-Griff mit Tape-Ring,
// schlanker Eschen-Hals, breiter Lauf und dunkles Ringband am Ende.
static void wvmPoseBat(const float eye[3], const float F[3], const float R[3],
                       const float U[3], float rF, float rR, float rU,
                       float sF, float sR, float sU, float swingP) {
    float pt = 0.92f + swingP * 0.65f;
    float yw = -0.28f - swingP * 0.45f;
    wvmArm(eye, F, R, U, sF, sR, sU, rF, rR, rU, swingP);
    vmBoxSet(vmCpu[2], eye, F, R, U, rF, rR, rU, 0.036f, 0.028f, 0.026f,
             makeColor(214, 168, 130), -0.10f + swingP * 0.55f, -0.25f, true);
    vmBoxSet(vmCpu[10], eye, F, R, U, rF + 0.004f, rR - 0.002f, rU + 0.014f,
             0.010f, 0.016f, 0.016f, makeColor(30, 30, 34), pt, yw, true);
    vmBoxSet(vmCpu[5], eye, F, R, U, rF + 0.018f, rR - 0.004f, rU + 0.026f,
             0.052f, 0.012f, 0.012f, makeColor(42, 42, 46), pt, yw, true);
    vmBoxSet(vmCpu[9], eye, F, R, U, rF + 0.082f, rR - 0.024f, rU + 0.130f,
             0.014f, 0.020f, 0.020f, makeColor(58, 50, 42), pt, yw, true);
    vmBoxSet(vmCpu[6], eye, F, R, U, rF + 0.056f, rR - 0.018f, rU + 0.095f,
             0.068f, 0.016f, 0.016f, makeColor(156, 108, 56), pt, yw, true);
    vmBoxSet(vmCpu[7], eye, F, R, U, rF + 0.105f, rR - 0.036f, rU + 0.175f,
             0.075f, 0.023f, 0.023f, makeColor(194, 142, 82), pt, yw, true);
    vmBoxSet(vmCpu[8], eye, F, R, U, rF + 0.145f, rR - 0.050f, rU + 0.240f,
             0.012f, 0.022f, 0.022f, makeColor(130, 88, 44), pt, yw, true);
    // R16 Detail: zwei helle Tape-Ringe am Griff + Endkappe am Laufende
    vmBoxSet(vmCpu[3], eye, F, R, U, rF + 0.032f, rR - 0.004f, rU + 0.026f,
             0.006f, 0.014f, 0.014f, makeColor(202, 192, 172), pt, yw, true);
    vmBoxSet(vmCpu[4], eye, F, R, U, rF + 0.056f, rR - 0.004f, rU + 0.026f,
             0.006f, 0.014f, 0.014f, makeColor(202, 192, 172), pt, yw, true);
    vmBoxSet(vmCpu[12], eye, F, R, U, rF + 0.152f, rR - 0.050f, rU + 0.240f,
             0.006f, 0.020f, 0.020f, makeColor(84, 56, 30), pt, yw, true);
}

// Slot 3 - 9mm-Dienstpistole: Zweihandgriff, dunkler Griff mit
// Abzuegelsbuegel, anthrazit-Rahmen, Gunmetal-Schlitten mit Kimme
// und Korn, Laufmuendung. Beim Schuss: Schlitten rueckt zurueck,
// Muendung kippt hoch (glatter Kick), dazu der gekreuzte
// Blitzstern in 3 Frames als warmes Leuchtfeuer (glow).
static void wvmPosePistol(const float eye[3], const float F[3], const float R[3],
                          const float U[3], float rF, float rR, float rU,
                          float lF, float lR, float lU,
                          float sF, float sR, float sU,
                          float aim, float rec01) {
    float kick = wvmRecoilKick(rec01);
    float back = kick * 0.024f;
    float pt = 0.05f + kick * 0.30f;
    float yw = -0.04f + aim * 0.04f;
    vmBoxSet(vmCpu[0], eye, F, R, U, sF, sR, sU, 0.115f, 0.032f, 0.030f,
             makeColor(44, 52, 68), 0.42f, -0.45f, true);
    vmBoxSet(vmCpu[1], eye, F, R, U, rF - 0.050f, rR + 0.026f, rU - 0.036f,
             0.020f, 0.025f, 0.024f, makeColor(218, 222, 228), 0.42f, -0.45f, true);
    vmBoxSet(vmCpu[2], eye, F, R, U, rF, rR, rU - 0.012f, 0.030f, 0.024f, 0.032f,
             makeColor(214, 168, 130), 0.12f + kick * 0.25f, -0.15f, true);
    vmBoxSet(vmCpu[3], eye, F, R, U, lF, lR, lU - 0.010f, 0.028f, 0.024f, 0.024f,
             makeColor(184, 138, 102), 0.18f, 0.28f, true);
    // Griffstueck (schwarz) und Abzuegelsbuegel davor
    vmBoxSet(vmCpu[5], eye, F, R, U, rF + 0.008f, rR, rU - 0.022f,
             0.022f, 0.015f, 0.044f, makeColor(28, 30, 36), -0.34f + kick * 0.20f, yw, true);
    vmBoxSet(vmCpu[4], eye, F, R, U, rF + 0.048f, rR, rU - 0.008f,
             0.030f, 0.006f, 0.008f, makeColor(36, 40, 48), pt, yw, true);
    // Unteres Griffgehaeuse (anthrazit)
    vmBoxSet(vmCpu[6], eye, F, R, U, rF + 0.055f, rR - 0.002f, rU + 0.024f,
             0.068f, 0.015f, 0.014f, makeColor(42, 46, 54), pt, yw, true);
    // Oberer Schlitten (Gunmetal) mit Ruecklauf, Kimme hinten, Korn vorn
    vmBoxSet(vmCpu[7], eye, F, R, U, rF + 0.064f - back, rR - 0.002f, rU + 0.044f,
             0.072f, 0.016f, 0.015f, makeColor(74, 80, 92), pt, yw, true);
    vmBoxSet(vmCpu[12], eye, F, R, U, rF + 0.018f - back, rR - 0.002f, rU + 0.060f,
             0.008f, 0.014f, 0.008f, makeColor(224, 228, 234), pt, yw, true);
    vmBoxSet(vmCpu[9], eye, F, R, U, rF + 0.126f - back, rR - 0.002f, rU + 0.062f,
             0.006f, 0.004f, 0.006f, makeColor(224, 228, 234), pt, yw, true);
    // Muendung / Lauf
    vmBoxSet(vmCpu[8], eye, F, R, U, rF + 0.140f, rR - 0.002f, rU + 0.044f,
             0.016f, 0.009f, 0.010f, makeColor(24, 26, 30), pt, yw, true);
    // R16 Detail: Magazin-Bodenplatte, Abzug im Buegel, Schlitten-Riefen
    vmBoxSet(vmCpu[13], eye, F, R, U, rF + 0.004f, rR, rU - 0.068f,
             0.026f, 0.017f, 0.006f, makeColor(20, 22, 26), -0.34f + kick * 0.20f, yw, true);
    vmBoxSet(vmCpu[14], eye, F, R, U, rF + 0.042f, rR, rU - 0.002f,
             0.006f, 0.005f, 0.018f, makeColor(170, 176, 188), pt, yw, true);
    vmBoxSet(vmCpu[15], eye, F, R, U, rF + 0.032f - back, rR + 0.016f, rU + 0.044f,
             0.028f, 0.002f, 0.012f, makeColor(50, 54, 64), pt, yw, true);
    if (vmMuzzleT > 0.0f) {
        int frame = wvmFlashFrame(vmMuzzleT);
        float ms = vmMuzzleT / 0.07f;
        if (ms > 1.0f) ms = 1.0f;
        ms *= wvmFlashScale(frame);
        float fp = pt + wvmFlashPitch(frame);
        RGBA flashCol = makeColor(255, 214, 110);
        if (frame == 0) flashCol = makeColor(255, 242, 196);
        else if (frame == 2) flashCol = makeColor(255, 166, 66);
        vmBoxSet(vmCpu[10], eye, F, R, U, rF + 0.178f, rR - 0.002f, rU + 0.044f,
                 0.020f + 0.055f * ms, 0.010f + 0.026f * ms, 0.010f + 0.026f * ms,
                 flashCol, fp, yw, true);
        vmBoxSet(vmCpu[11], eye, F, R, U, rF + 0.185f, rR - 0.002f, rU + 0.044f,
                 0.008f + 0.016f * ms, 0.005f, 0.024f + 0.040f * ms,
                 makeColor(255, 248, 220), fp, yw, true);
        if (vmCpu[10] >= 0 && vmCpu[10] < numCpuBoxes) cpuBoxes[vmCpu[10]].glow = 1;
        if (vmCpu[11] >= 0 && vmCpu[11] < numCpuBoxes) cpuBoxes[vmCpu[11]].glow = 1;
    }
}

// Chunk 2 (Rasierer-Hand): Ritz-Pose in Ego, ohne neue vmCpu-Slots.
// Rechte Hand (0..3) faehrt zum flach ausgestreckten linken Unterarm
// (5,7,8); die Klinge nutzt eine Messer-Box (Slot 6, auf
// 0,09 x 0,015 x 0,03 m gestaucht = halbe Ausdehnung unten) und die
// rote Schnitt-Linie eine zweite Box (Slot 4). Neu: 2 Boxen = 24
// Dreiecke, Budget bleibt unter 48. Phasen (prog 0..1 ueber 0,9 s):
// 0,0-0,3 Annaehern, 0,3-0,65 Ziehen (Klinge 6 cm ueber die Linie,
// Linie waechst und wird rot), 0,65-0,9 Absetzen. Kamera-Vorstoss
// als vm-Offset -3 cm in der Mitte; Tremor-Zittern auf der Hand.
static const int kWvmRazorBoxes = 2; // Klinge + Schnitt-Linie
static int wvmRazorTris(void) { return kWvmRazorBoxes * kWvmTriPerBox; }
static float wvmRazorClamp01(float v) {
    return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v);
}
static void wvmPoseRazor(const float eye[3], const float F[3], const float R[3],
                         const float U[3], float rF, float rR, float rU,
                         float lF, float lR, float lU, float sF, float sR,
                         float sU, float prog01, float tremor, float elapsed) {
    float p = wvmRazorClamp01(prog01);
    float t = p * 0.9f;
    float approach = wvmRazorClamp01(t / 0.3f);
    float draw = wvmRazorClamp01((t - 0.3f) / 0.35f);
    float settle = wvmRazorClamp01((t - 0.65f) / 0.25f);
    float pushF = -0.03f * sinf(p * 3.14159265f); // leichter Kamera-Vorstoss
    float shakeU = sinf(elapsed * 23.0f) * 0.004f * tremor;
    float shakeR = cosf(elapsed * 19.0f) * 0.003f * tremor;
    // Linker Unterarm flach vor der Brust (Ruhe-Anker im Sichtraum).
    float aF = lF + 0.02f, aR = -0.175f, aU = -0.245f;
    // Rechte Hand: Start (Rechtshand-Anker) -> Unterarm -> Zug -> Absetzen.
    float hF = rF + (aF + 0.035f - rF) * approach - settle * 0.02f;
    float hR = rR + (aR + 0.105f - rR) * approach + draw * 0.06f + shakeR;
    float hU = rU + (aU + 0.055f - rU) * approach - settle * 0.025f + shakeU;
    RGBA skin = makeColor(214, 168, 130);
    RGBA skinD = makeColor(184, 138, 102);
    // Rechte Hand halb offen: Aermel, Manschette, Faust, Finger.
    vmBoxSet(vmCpu[0], eye, F, R, U, sF + pushF, sR, sU, 0.115f, 0.032f, 0.030f,
             makeColor(44, 52, 68), 0.42f, -0.45f, true);
    vmBoxSet(vmCpu[1], eye, F, R, U, hF + pushF - 0.052f, hR + 0.030f, hU - 0.038f,
             0.022f, 0.027f, 0.025f, makeColor(218, 222, 228), 0.42f, -0.45f, true);
    vmBoxSet(vmCpu[2], eye, F, R, U, hF + pushF, hR, hU, 0.034f, 0.026f, 0.024f,
             skin, -0.35f, -0.35f, true);
    vmBoxSet(vmCpu[3], eye, F, R, U, hF + pushF + 0.030f, hR - 0.018f, hU + 0.010f,
             0.020f, 0.020f, 0.012f, skinD, -0.35f, -0.35f, true);
    // Klinge aus dem Messer-Set (Slot 6), gestaucht, silber.
    vmBoxSet(vmCpu[6], eye, F, R, U, hF + pushF + 0.045f, hR - 0.006f, hU - 0.010f,
             0.045f, 0.0075f, 0.015f, makeColor(218, 224, 232), 0.45f, -0.40f, true);
    // Linke Hand flach ausgestreckt: Aermel, Manschette, flache Hand.
    vmBoxSet(vmCpu[5], eye, F, R, U, aF + pushF - 0.105f, aR - 0.135f, aU - 0.055f,
             0.110f, 0.031f, 0.029f, makeColor(44, 52, 68), 0.15f, 0.35f, true);
    vmBoxSet(vmCpu[7], eye, F, R, U, aF + pushF - 0.055f, aR - 0.030f, aU - 0.035f,
             0.022f, 0.027f, 0.025f, makeColor(218, 222, 228), 0.15f, 0.35f, true);
    vmBoxSet(vmCpu[8], eye, F, R, U, aF + pushF, aR, aU, 0.048f, 0.032f, 0.012f,
             skin, 0.05f, 0.30f, true);
    // Rote Schnitt-Linie auf dem Unterarm: waechst mit dem Zug.
    float lineHalf = 0.004f + 0.031f * draw;
    RGBA lineCol = draw > 0.3f ? makeColor(196, 24, 28) : makeColor(116, 64, 60);
    vmBoxSet(vmCpu[4], eye, F, R, U, aF + pushF + 0.010f, aR + 0.004f, aU + 0.016f,
             lineHalf, 0.002f, 0.002f, lineCol, 0.05f, 0.30f, true);
}

// Boots-Selbsttest: Dreieck-Budget, Kick-Endpunkte und Flash-Frames
// auf festen Werten, ohne Seiteneffekte (wie die anderen Tests).
static int wvmRunChecks(void) {
    int ok = 0;
    ok += (wvmKnifeTris() < 150 && wvmKnifeTris() == 108) ? 1 : 0;
    ok += (wvmBatTris() < 150 && wvmBatTris() == 108) ? 1 : 0;
    ok += (wvmPistolTris() < 150 && wvmPistolTris() == 144) ? 1 : 0;
    ok += (wvmRecoilKick(0.0f) == 0.0f && wvmRecoilKick(1.0f) == 1.0f) ? 1 : 0;
    ok += (wvmRecoilKick(0.5f) > 0.7f && wvmRecoilKick(0.5f) < 0.8f) ? 1 : 0;
    ok += (wvmFlashFrame(0.07f) == 0 && wvmFlashFrame(0.04f) == 1
           && wvmFlashFrame(0.01f) == 2) ? 1 : 0;
    ok += (wvmFlashScale(0) > wvmFlashScale(1)
           && wvmFlashScale(1) > wvmFlashScale(2)
           && wvmFlashScale(2) > 0.0f) ? 1 : 0;
    int razorOk = (wvmRazorTris() == 24 && wvmRazorTris() <= 48) ? 1 : 0; // Chunk 2: Ritz-Pose 2 Boxen = 24 Dreiecke
    ok += razorOk ? 1 : 0;
    printf("wvm_checks knife_tris=%d bat_tris=%d pistol_tris=%d kick_mid=%.2f flash=%d/%d/%d razor_tris=%d ok=%d/8\n",
           wvmKnifeTris(), wvmBatTris(), wvmPistolTris(),
           (double)wvmRecoilKick(0.5f),
           wvmFlashFrame(0.07f), wvmFlashFrame(0.04f), wvmFlashFrame(0.01f),
           wvmRazorTris(), ok);
    fflush(stdout);
    return ok;
}

#endif // GTA_WEAPONS_VFX_H
