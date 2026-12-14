/*
 * gta_anim_radio.h
 * GTA-artige Aktions-Animationen, schritt-synchrone Fuss-Schritte,
 * lebendige NPC-Gesten und das 3-Sender-Bulli-Radio (Heim-Bulli).
 * Reine Mathematik auf globalen Zustaenden: keine Dreiecke, keine
 * Heap-Speicher, keine Allokationen in Schleifen. Ziel: PS2-EE
 * (striktes C++98) und Host-Compiler fuer die Pruefsuite.
 *
 * Einbindung in main_ps2.cpp (nur Haken, Logik hier):
 *   - je Bildfolge gaUpdateAnim(dt) + gaStrideUpdate(...) aufrufen
 *   - bei Spieler-Aktionen gaTriggerAction(...) ausloesen (Rueckgabe
 *     ist die SFX-Art fuer den 6-Kanal-SFX-Teil des Mixers)
 *   - AnimPose in die Ego-Haende (1. Person) und auf die Arme der
 *     3. Person legen, NPC-Gesten je Bewohner anwenden
 *   - Bulli-Radio: R1 wechselt gaRadioCycle(); der Audio-Faden spielt
 *     gaRadioCache[Sender-1] auf dem Musik-Kanal (mit Auto-Ducking)
 *
 * Radio-Schleifen: je Sender 8 Bloecke zu 8192 Samples (Masterphase
 * wie SFX_BG), am Schleifenrand 512 Samples ausgeblendet, so dass
 * der Uebergang vom letzten zum ersten Sample wertgleich ist
 * (Naht-Delta 0) und der Spitzenpegel 9000 nie ueberschreitet.
 */
#ifndef GTA_ANIM_RADIO_H
#define GTA_ANIM_RADIO_H

#include <math.h>
#include <stdio.h>
#include "audio_sfx_v2.h"

/* ---- 8 physische Aktions-Typen (+ Ruhezustand) ---- */
#define ACT_NONE          0
#define ACT_COOK          1
#define ACT_CLEAN         2
#define ACT_PAPER         3
#define ACT_PEEL          4
#define ACT_SHOP_PICKUP   5
#define ACT_REPAIR_REFUEL 6
#define ACT_PORTAL_DOOR   7
#define ACT_HEAL_USE      8

/* Pose-Ergebnis: Ego-Hand-Offets (m) + Nick + 3rd-Person-Arme (rad). */
struct AnimPose {
    float vmF, vmR, vmU;
    float pitch;
    float armL, armR;
    float bobY, bobX;
    int active;
};

/* NPC-Geste: Blickziel (rad), Armwinkel (rad), Atem-Schwung, Flags. */
struct NpcGesture {
    float yaw;
    float armL, armR;
    float swingAdd;
    int wave;
    int face;
};

static int gaActType = ACT_NONE;
static float gaActT = 0.0f;
static float gaActDur = 0.0f;

static float gaStridePhase = 0.0f;
static float gaStridePrevSin = 0.0f;
static float gaBobY = 0.0f;
static float gaBobX = 0.0f;
static float gaBobAmp = 0.0f;
static float gaCfgBobScale = 1.0f; /* CFG anim_bob_prozent (100 = aus) */

static int gaRadioMode = 0;              /* 0 aus, 1..3 Sender */
static volatile int gaRadioModeVol = 0;  /* fuer den Audio-Faden */
static float gaRadioBannerT = 0.0f;
static short gaRadioCache[3][65536];
static int gaRadioReady = 0;

static float gaNpcYaw[28];
static int gaNpcYawInit[28];
static float gaNpcWaveT[28];
static float gaNpcWaveCd[28];

static float gaClampf(float v, float a, float b)
{
    if (v < a) return a;
    if (v > b) return b;
    return v;
}

static float gaWrapPi(float a)
{
    while (a > 3.14159265f) a -= 6.2831853f;
    while (a < -3.14159265f) a += 6.2831853f;
    return a;
}

static float gaLerpAngle(float a, float b, float t)
{
    float d = gaWrapPi(b - a);
    return a + d * t;
}

/* Weiche Puls-Huellkurve um eine Mitte (1 an der Mitte, 0 aussen). */
static float gaPulse(float t01, float center, float width)
{
    float d = (t01 - center) / width;
    float v;
    if (d < -2.0f || d > 2.0f) return 0.0f;
    v = 1.0f - d * d;
    if (v < 0.0f) v = 0.0f;
    return v * v;
}

static float gaActDuration(int act)
{
    switch (act) {
    case ACT_COOK: return 1.1f;
    case ACT_CLEAN: return 0.9f;
    case ACT_PAPER: return 0.85f;
    case ACT_PEEL: return 0.7f;
    case ACT_SHOP_PICKUP: return 0.65f;
    case ACT_REPAIR_REFUEL: return 1.2f;
    case ACT_PORTAL_DOOR: return 0.9f;
    case ACT_HEAL_USE: return 0.8f;
    default: return 0.0f;
    }
}

static int gaActSfx(int act)
{
    switch (act) {
    case ACT_COOK: return SFX_PEEL;
    case ACT_CLEAN: return SFX_SCRUB;
    case ACT_PAPER: return SFX_STAMP;
    case ACT_PEEL: return SFX_PEEL;
    case ACT_SHOP_PICKUP: return SFX_CASH;
    case ACT_REPAIR_REFUEL: return SFX_WRENCH;
    case ACT_PORTAL_DOOR: return SFX_DOORWHOOSH;
    case ACT_HEAL_USE: return SFX_EVENT;
    default: return 0;
    }
}

/* Aktion starten; Rueckgabe = SFX-Art (0 = kein Klang). */
static int gaTriggerAction(int act)
{
    if (act <= ACT_NONE || act > ACT_HEAL_USE) return 0;
    gaActType = act;
    gaActT = 0.0f;
    gaActDur = gaActDuration(act);
    return gaActSfx(act);
}

/* Aktion lautlos neu starten (Dauer-Kanaele: Kochen, Putzen, ...). */
static void gaRestartAction(int act)
{
    if (act <= ACT_NONE || act > ACT_HEAL_USE) return;
    gaActType = act;
    gaActT = 0.0f;
    gaActDur = gaActDuration(act);
}

static int gaActionActive(void)
{
    return (gaActType != ACT_NONE && gaActT < gaActDur) ? 1 : 0;
}

static void gaStopAction(void)
{
    gaActType = ACT_NONE;
    gaActT = 0.0f;
    gaActDur = 0.0f;
}

/* Tagesstations-Index (0..5) auf die passende Aktion abbilden. */
static int gaStationAction(int si)
{
    switch (si) {
    case 2: return ACT_COOK;       /* ESSEN in der Kueche */
    case 3: return ACT_CLEAN;      /* DUSCHEN */
    case 4: return ACT_CLEAN;      /* REINIGUNG */
    case 5: return ACT_PAPER;      /* BERATUNG */
    case 0: return ACT_PAPER;      /* AUFNAHME */
    case 1: return ACT_HEAL_USE;   /* SCHLAFEN / Ruhen */
    default: return ACT_NONE;
    }
}

static void gaUpdateAnim(float dt)
{
    if (dt < 0.0f) dt = 0.0f;
    if (gaActType != ACT_NONE) {
        gaActT += dt;
        if (gaActT >= gaActDur) gaStopAction();
    }
    if (gaRadioBannerT > 0.0f) {
        gaRadioBannerT -= dt;
        if (gaRadioBannerT < 0.0f) gaRadioBannerT = 0.0f;
    }
}

/*
 * Aktuelle Pose aus dem Zustandsautomaten. Ohne aktive Aktion sind
 * alle Aktions-Offets null; das Schritt-Wippen (bobY/bobX) traegt
 * dann allein. armL/armR sind absolute Schwingwinkel (rad) fuer die
 * 3rd-Person-Arme und nur bei aktiver Aktion zu verwenden.
 */
static void gaActionPose(AnimPose *out)
{
    float t01, env, w;
    if (!out) return;
    out->vmF = 0.0f;
    out->vmR = 0.0f;
    out->vmU = 0.0f;
    out->pitch = 0.0f;
    out->armL = 0.0f;
    out->armR = 0.0f;
    out->bobY = gaBobY;
    out->bobX = gaBobX;
    out->active = 0;
    if (!gaActionActive() || gaActDur <= 0.0f) return;
    t01 = gaClampf(gaActT / gaActDur, 0.0f, 1.0f);
    env = sfxV2Smooth(t01 / 0.18f) * sfxV2Smooth((1.0f - t01) / 0.22f);
    out->active = 1;
    switch (gaActType) {
    case ACT_COOK: /* Ruehren: zwei enge Kreise mit der Kelle */
        w = t01 * 12.5663706f;
        out->vmR = sinf(w) * 0.032f * env;
        out->vmF = cosf(w) * 0.020f * env;
        out->vmU = (-0.012f + sinf(w) * 0.008f) * env;
        out->pitch = 0.10f * sinf(w) * env;
        out->armR = 0.85f + sinf(w) * 0.30f * env;
        out->armL = 0.55f * env + 0.10f * sinf(w + 1.0f) * env;
        break;
    case ACT_CLEAN: /* Schrubben: drei schnelle Hin-und-Her-Striche */
        w = t01 * 18.849556f;
        out->vmF = sinf(w) * 0.045f * env;
        out->vmR = sinf(w * 2.0f) * 0.010f * env;
        out->vmU = (-0.020f + fabsf(sinf(w)) * 0.010f) * env;
        out->pitch = 0.18f * sinf(w) * env;
        out->armR = 1.00f + sinf(w) * 0.35f * env;
        out->armL = 0.40f * env;
        break;
    case ACT_PAPER: /* Stempeln: Arm hebt, schlaegt zweimal nieder */
        {
            float down = gaPulse(t01, 0.32f, 0.15f) + gaPulse(t01, 0.74f, 0.15f);
            if (down > 1.0f) down = 1.0f;
            out->vmF = 0.020f * env;
            out->vmU = (-0.030f - 0.028f * down) * env;
            out->vmR = 0.008f * sinf(t01 * 12.5663706f) * env;
            out->pitch = (-0.25f * down + 0.08f) * env;
            out->armR = 0.70f + 0.45f * down * env;
            out->armL = 0.50f * env;
        }
        break;
    case ACT_PEEL: /* Schaelen: kurze Messerstriche, linke Hand haelt */
        w = t01 * 25.132741f;
        out->vmR = sinf(w) * 0.020f * env;
        out->vmF = sinf(w) * 0.015f * env;
        out->vmU = (-0.015f + sinf(w * 2.0f) * 0.012f) * env;
        out->pitch = 0.22f * sinf(w + 0.6f) * env;
        out->armR = 0.75f + sinf(w) * 0.22f * env;
        out->armL = 0.60f * env;
        break;
    case ACT_SHOP_PICKUP: /* Greifen und Anheben beim Kauf */
        w = sinf(3.14159265f * t01);
        out->vmF = 0.070f * w * env;
        out->vmU = 0.030f * w * env;
        out->pitch = -0.15f * w * env;
        out->armR = 0.40f + 0.90f * w * env;
        out->armL = 0.30f * w * env;
        break;
    case ACT_REPAIR_REFUEL: /* Schrauben: drei Drehbewegungen */
        w = t01 * 18.849556f;
        out->vmR = (0.5f + 0.5f * sinf(w)) * 0.030f * env;
        out->vmU = -0.020f * env;
        out->pitch = 0.30f * sinf(w) * env;
        out->armR = 0.90f + sinf(w) * 0.25f * env;
        out->armL = 0.50f * env;
        break;
    case ACT_PORTAL_DOOR: /* Tuer aufdruecken beim Uebergang */
        w = sinf(3.14159265f * t01);
        out->vmF = 0.090f * w * env;
        out->vmU = 0.010f * env;
        out->pitch = 0.12f * w * env;
        out->armR = 0.30f + 1.10f * w * env;
        out->armL = 0.30f + 0.90f * w * env;
        break;
    case ACT_HEAL_USE: /* Verband anlegen: sanfte Kreise */
        w = t01 * 9.424778f;
        out->vmR = sinf(w) * 0.015f * env;
        out->vmU = (-0.010f + cosf(w) * 0.010f) * env;
        out->pitch = 0.08f * sinf(w) * env;
        out->armR = 0.70f + sinf(w) * 0.12f * env;
        out->armL = 0.55f + cosf(w) * 0.08f * env;
        break;
    default:
        break;
    }
}

/*
 * Schritt-Takt und Lauf-Wippen. hSpeed in m/s (5 = gehen,
 * 7,75 = Sprinten inkl. Kaffee-Schub). frozen=1 (Zielen, Fahren,
 * Modal/Menue) haelt die Phase an und laesst Wippen auf null
 * auslaufen. Rueckgabe 1 genau im Schritt-Tal (Phasen-Nulldurchgang
 * nach oben), damit der Aufrufer den Fuss-Schritt ausloest.
 */
static int gaStrideUpdate(float dt, float hSpeed, int frozen)
{
    float targetAmp, s;
    int due = 0;
    if (dt < 0.0f) dt = 0.0f;
    if (frozen || hSpeed < 0.3f) targetAmp = 0.0f;
    else targetAmp = gaClampf(hSpeed / 7.75f, 0.15f, 1.0f);
    gaBobAmp += (targetAmp - gaBobAmp) * gaClampf(dt * 7.0f, 0.0f, 1.0f);
    if (gaBobAmp < 0.001f) gaBobAmp = 0.0f;
    if (!frozen && hSpeed > 0.3f) {
        float rate = hSpeed * 1.9f;
        if (rate > 16.0f) rate = 16.0f;
        gaStridePhase += dt * rate;
    }
    s = sinf(gaStridePhase);
    if (!frozen && gaBobAmp > 0.25f && gaStridePrevSin <= 0.0f && s > 0.0f)
        due = 1;
    gaStridePrevSin = s;
    gaBobY = sinf(gaStridePhase * 2.0f) * 0.014f * gaBobAmp * gaCfgBobScale;
    gaBobX = cosf(gaStridePhase) * 0.011f * gaBobAmp * gaCfgBobScale;
    return due;
}

/* Kamera-Augen-Wippen (m), aus dem Schritt-Takt abgeleitet. */
static float gaCamBobY(void)
{
    return gaBobY * 1.6f;
}

/* Hand-Nick aus dem Laufschwung (rad), fuer die Ego-Haende. */
static float gaHandSwayPitch(void)
{
    return sinf(gaStridePhase) * 0.03f * gaBobAmp * gaCfgBobScale;
}

/*
 * NPC-Leben je Bildfolge: Atem-/Ruhe-Schwung, weiches Zuwenden zum
 * Spieler bei Nahdistanz oder laufender Interaktion und ein
 * Begruesungswinken des Ladenpersonals bei Annaeherung. Der
 * Lauf-Schwung (Beine/Arme im Gehtakt) bleibt Sache des Aufrufers;
 * swingAdd kommt nur hinzu. idx 0..27 (feste NPC-Tabelle).
 */
static void gaNpcGesture(int idx, float dt, float elapsed,
                         float nx, float ny, float px, float py,
                         float curYaw, float npcSpeed,
                         int isStaff, int interacting, NpcGesture *out)
{
    float dx, dy, dist, ph;
    (void)npcSpeed;
    if (!out) return;
    out->yaw = curYaw;
    out->armL = 0.0f;
    out->armR = 0.0f;
    out->swingAdd = 0.0f;
    out->wave = 0;
    out->face = 0;
    if (idx < 0 || idx >= 28) return;
    if (dt < 0.0f) dt = 0.0f;
    if (!gaNpcYawInit[idx]) {
        gaNpcYaw[idx] = curYaw;
        gaNpcYawInit[idx] = 1;
    }
    ph = (float)idx * 1.37f;
    dx = px - nx;
    dy = py - ny;
    dist = sqrtf(dx * dx + dy * dy);
    /* Atmung und ruhiges Schaukeln, je Figur eigene Phase */
    out->swingAdd = sinf(elapsed * 1.15f + ph) * 0.045f
                  + sinf(elapsed * 2.3f + ph * 1.53f) * 0.015f;
    out->armL = 0.06f * sinf(elapsed * 1.15f + ph);
    out->armR = 0.06f * sinf(elapsed * 1.15f + ph + 0.7f);
    /* Zuwenden: nahe am Spieler oder in Interaktion weich drehen */
    if (interacting || dist < 3.2f) {
        float ty = atan2f(dy, dx);
        float t = gaClampf(dt * 4.5f, 0.0f, 1.0f);
        gaNpcYaw[idx] = gaLerpAngle(gaNpcYaw[idx], ty, t);
        out->yaw = gaNpcYaw[idx];
        out->face = 1;
    } else {
        gaNpcYaw[idx] = curYaw;
    }
    /* Begruesungswinken des Personals (abklingende Sperre) */
    if (gaNpcWaveT[idx] > 0.0f) {
        gaNpcWaveT[idx] -= dt;
        if (gaNpcWaveT[idx] < 0.0f) gaNpcWaveT[idx] = 0.0f;
    }
    if (gaNpcWaveCd[idx] > 0.0f) {
        gaNpcWaveCd[idx] -= dt;
        if (gaNpcWaveCd[idx] < 0.0f) gaNpcWaveCd[idx] = 0.0f;
    }
    if (isStaff && dist < 4.2f && gaNpcWaveT[idx] <= 0.0f
        && gaNpcWaveCd[idx] <= 0.0f) {
        gaNpcWaveT[idx] = 1.8f;
        gaNpcWaveCd[idx] = 6.0f;
    }
    if (gaNpcWaveT[idx] > 0.0f) {
        float wt = gaNpcWaveT[idx];
        float env = sfxV2Smooth((1.8f - wt) / 0.3f) * sfxV2Smooth(wt / 0.3f);
        float raiseArm = 2.55f + 0.38f * sinf(elapsed * 9.0f);
        out->armR = out->armR * (1.0f - env) + raiseArm * env;
        out->wave = 1;
    }
}

/* ---- Bulli-Radio: Sender-Zustand, Banner und PCM-Schleifen ---- */
static const char *gaRadioName(int mode)
{
    switch (mode) {
    case 1: return "HESEPE LO-FI FM";
    case 2: return "BRAMSCHE DORF-FUNK";
    case 3: return "NACHTSCHICHT SYNTH";
    default: return "RADIO AUS";
    }
}

static const char *gaRadioShort(int mode)
{
    switch (mode) {
    case 1: return "HESEPE";
    case 2: return "BRAMSCHE";
    case 3: return "NACHT";
    default: return "AUS";
    }
}

static void gaRadioSetMode(int mode)
{
    if (mode < 0) mode = 0;
    if (mode > 3) mode = 3;
    gaRadioMode = mode;
    gaRadioModeVol = mode;
    gaRadioBannerT = (mode > 0) ? 2.5f : 0.0f;
}

static int gaRadioCycle(void)
{
    int m = (gaRadioMode + 1) & 3;
    gaRadioSetMode(m);
    return m;
}

static int gaRadioBannerActive(void)
{
    return (gaRadioBannerT > 0.0f) ? 1 : 0;
}

/*
 * Alle drei Sender-Schleifen einmalig rendern (8 Bloecke zu 8192
 * Samples je Sender, Masterphase wie SFX_BG) und die Nahtstelle
 * mit je 512 Samples Kopf-/Endblende wertgleich machen.
 */
static void gaBuildRadioCaches(void)
{
    int st, b, i;
    if (gaRadioReady) return;
    for (st = 0; st < 3; st++) {
        float ph = 0.0f;
        int step = 0;
        for (b = 0; b < 8; b++) {
            renderToneV2(SFX_RADIO1 + st, &gaRadioCache[st][b * 8192],
                         8192, &ph, &step);
        }
        for (i = 0; i < 512; i++) {
            float w = sfxV2Smooth((float)i / 512.0f);
            gaRadioCache[st][i] = (short)((float)gaRadioCache[st][i] * w);
        }
        for (i = 0; i < 512; i++) {
            float w = sfxV2Smooth((float)i / 512.0f);
            int pos = 65535 - i;
            gaRadioCache[st][pos] = (short)((float)gaRadioCache[st][pos] * w);
        }
    }
    gaRadioReady = 1;
}

/* ---- Start-Selbstpruefung (Boot-Log: anim_radio_checks ...) ---- */
static void runAnimRadioSelfTest(void)
{
    static short sfxBuf[8192];
    int ok = 1;
    int i, a, st, k;
    int kinds[4];
    float dt = 1.0f / 60.0f;
    int steps = 0;
    float bobRun, bobFrozen;
    int worstPeak = 0, worstSeam = 0;
    float worstRms = 0.0f;
    float waveArm = 0.0f;
    int cookSfx = 0;
    NpcGesture g;
    AnimPose pose;
    kinds[0] = SFX_DOORWHOOSH;
    kinds[1] = SFX_SCRUB;
    kinds[2] = SFX_WRENCH;
    kinds[3] = SFX_PEEL;
    for (a = 1; a <= 8; a++) {
        if (gaActDuration(a) <= 0.05f) ok = 0;
    }
    for (a = 0; a <= 5; a++) {
        if (gaStationAction(a) <= ACT_NONE) ok = 0;
    }
    gaCfgBobScale = 1.0f;
    gaStopAction();
    for (i = 0; i < 120; i++) gaStrideUpdate(dt, 7.75f, 0);
    for (i = 0; i < 600; i++) {
        if (gaStrideUpdate(dt, 7.75f, 0)) steps++;
    }
    bobRun = gaBobY;
    if (bobRun < 0.0f) bobRun = -bobRun;
    for (i = 0; i < 240; i++) gaStrideUpdate(dt, 7.75f, 1);
    bobFrozen = gaBobY;
    if (bobFrozen < 0.0f) bobFrozen = -bobFrozen;
    if (steps < 5 || bobFrozen > 0.002f) ok = 0;
    (void)gaCamBobY();
    (void)gaHandSwayPitch();
    gaBuildRadioCaches();
    for (st = 0; st < 3; st++) {
        int peak = 0;
        float sum2 = 0.0f;
        float rms;
        int seam;
        for (i = 0; i < 65536; i++) {
            int v = (int)gaRadioCache[st][i];
            int av = v < 0 ? -v : v;
            if (av > peak) peak = av;
            sum2 += (float)(v * v);
        }
        rms = sqrtf(sum2 / 65536.0f);
        seam = (int)gaRadioCache[st][0] - (int)gaRadioCache[st][65535];
        if (seam < 0) seam = -seam;
        if (peak > worstPeak) worstPeak = peak;
        if (seam > worstSeam) worstSeam = seam;
        if (st == 0 || rms < worstRms) worstRms = rms;
        if (peak > 9000 || seam >= 120 || rms < 300.0f) ok = 0;
    }
    for (k = 0; k < 4; k++) {
        int dummy = 0;
        int n = renderToneV2(kinds[k], sfxBuf, 8192, NULL, &dummy);
        int peak = 0;
        if (n <= 0) { ok = 0; continue; }
        for (i = 0; i < n; i++) {
            int v = (int)sfxBuf[i];
            int av = v < 0 ? -v : v;
            if (av > peak) peak = av;
        }
        if (peak > 28000 || peak < 1000) ok = 0;
        if (sfxBuf[0] != 0 || sfxBuf[n - 1] != 0) ok = 0;
    }
    gaNpcWaveT[3] = 0.0f;
    gaNpcWaveCd[3] = 0.0f;
    gaNpcYawInit[3] = 0;
    g.yaw = 0.0f; g.armL = 0.0f; g.armR = 0.0f;
    g.swingAdd = 0.0f; g.wave = 0; g.face = 0;
    for (i = 0; i < 40; i++) {
        gaNpcGesture(3, dt, 10.0f + (float)i * dt, 0.0f, 0.0f, 2.0f, 0.0f,
                     0.0f, 0.0f, 1, 0, &g);
    }
    waveArm = g.armR;
    if (!g.wave || g.armR < 1.0f || !g.face) ok = 0;
    cookSfx = gaTriggerAction(ACT_COOK);
    gaUpdateAnim(0.2f);
    gaActionPose(&pose);
    if (!pose.active || cookSfx != SFX_PEEL) ok = 0;
    gaRadioSetMode(0);
    if (gaRadioCycle() != 1 || gaRadioCycle() != 2) ok = 0;
    gaRadioSetMode(0);
    if (gaRadioBannerActive() || gaRadioName(1) == NULL) ok = 0;
    if (gaRadioShort(2) == NULL || gaRadioShort(0) == NULL) ok = 0;
    gaStopAction();
    gaRestartAction(ACT_PEEL);
    if (!gaActionActive()) ok = 0;
    gaStopAction();
    printf("anim_radio_checks ok=%d steps=%d bob_run=%.4f bob_frozen=%.4f "
           "peak=%d seam=%d rms_min=%.0f wave_arm=%.2f cook_sfx=%d\n",
           ok, steps, bobRun, bobFrozen, worstPeak, worstSeam,
           worstRms, waveArm, cookSfx);
    fflush(stdout);
}

#endif /* GTA_ANIM_RADIO_H */
