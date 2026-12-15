/*
 * gta_zone_ambience.h
 * Zonen-adaptive Umgebungs-Klanglandschaft fuer die Bramsche-Hesepe
 * Welt, 22050 Hz, 16 Bit, Mono (PS2-Audioformat, wie in
 * audio_sfx_v2.h und gta_ambient_sfx.h).
 *
 * Vier synthetisierte Klaenge, einmalig beim Start in statische
 * PCM-Puffer vorgerechnet (zaInit, keine Laufzeit-Synthese):
 *   ZA_FOREST_WIND   sanftes Kiefernwald-Rauschen fuer das LAB
 *                    Bramsche-Hesepe und Im Rehhagen: bandge-
 *                    filtertes weiches Rauschen mit langsamer
 *                    Windwelle, 8192 Samples, nahtlose Schleife,
 *                    Spitze 6800.
 *   ZA_HIGHWAY_HUM   gedaempftes fernes B68/B218-Bett: tiefpass-
 *                    gefiltertes warmes Reifen- und Windrauschen,
 *                    8192 Samples, nahtlose Schleife, Spitze 7500.
 *   ZA_CROSSING_BELL deutsche Bahnuebergangs-Warnklingel: drei
 *                    metallische Schlaege (980 Hz + 2140 Hz und
 *                    Teiltoene), 6144 Samples, Spitze 14000.
 *   ZA_PASS_WHOOSH   kurzes dezentes Vorbeifahrt-Zischen, 4096
 *                    Samples, Spitze 9000.
 * Alle Spitzen bleiben weit unter 26000; beide Schleifen sind an
 * der Naht geschlossen (Restdifferenz hoechstens wenige LSB).
 * Einmal-Klaenge beginnen und enden bei Nullpegel (klickfrei).
 *
 * Steuerung (zaTick je Bild, rein zustandsbasiert):
 *   drinnen bzw. Portal: alles stumm, Schleifenpegel 0.
 *   Zone 0/1 (LAB, Im Rehhagen): ZA_FOREST_WIND sanft im Grund.
 *   Zone 2/3/4 (B68, B218, Gewerbe, Anschluss): ZA_HIGHWAY_HUM
 *     plus ZA_PASS_WHOOSH bei nahem Auto (3,5 s Kuehlzeit).
 *   Zone 5 (Bahnhof Hesepe): ZA_CROSSING_BELL getaktet, solange
 *     trainNear gesetzt ist (Schlagfolge alle 0,62 s).
 *   Ente: Sprache oder Radio aktiv senkt jeden Pegel auf 40 %.
 * Wetter feint den Grundpegel: Regen staerkt den Waldwind und
 * daempft das Strassenbett, bewoelkt liegt dazwischen.
 * Schleifenpegel faden weich ein/aus (0,6 s, drinnen 0,2 s).
 *
 * Anschluss an den 8-Kanal-Mischer nur ueber den ZaPlayFn-
 * Rueckruf: Diese Datei kennt keinen Mischer und aendert keine
 * fremde Datei. Der Host meldet je Bild die aktiven Schleifen
 * (loop != 0, gain256 0..256; Pegel 0 stoppt die Schleife) und
 * Einmal-Klaenge (loop == 0, einmaliger Aufruf beim Ausloesen).
 * Die Puffer selbst liefert zaPcm (gleiche Form wie gtaAmbPcm).
 * C++98 (PS2-EE): NULL statt Nullzeiger-Literal, nur statische
 * Puffer, keine Allokation in dieser Datei.
 */
#ifndef GTA_ZONE_AMBIENCE_H
#define GTA_ZONE_AMBIENCE_H

#include <math.h>
#include <stddef.h>

#define ZA_FOREST_WIND   30
#define ZA_HIGHWAY_HUM   31
#define ZA_CROSSING_BELL 32
#define ZA_PASS_WHOOSH   33

#define ZA_FOREST_LEN 8192
#define ZA_HIGHWAY_LEN 8192
#define ZA_BELL_LEN 6144
#define ZA_WHOOSH_LEN 4096

#define ZA_FS_22050 22050.0f
#define ZA_WHOOSH_COOLDOWN 3.5f
#define ZA_BELL_PERIOD 0.62f
#define ZA_DUCK_FACTOR 0.40f

/* Spiel-Rueckruf: Schleife (loop != 0) laufend bei gain256 setzen,
   Einmal-Klang (loop == 0) bei gain256 ausloesen. */
typedef void (*ZaPlayFn)(void *user, int kind, int gain256, int loop);

/* Vorgerechnete PCM-Puffer (statisch, einmalig gefuellt). */
static short zaForestPcm[ZA_FOREST_LEN];
static short zaHighwayPcm[ZA_HIGHWAY_LEN];
static short zaBellPcm[ZA_BELL_LEN];
static short zaWhooshPcm[ZA_WHOOSH_LEN];

static int zaInitDone = 0;

/* Schleifenpegel fuer den Mischer: 0..256 (256 = volle Staerke). */
static volatile int zaForestGain256 = 0;
static volatile int zaHighwayGain256 = 0;

static ZaPlayFn zaPlayFn = 0;
static void *zaPlayUser = NULL;

/*
 * Ausloese-Zustand: forestLvl/highwayLvl weich 0..1 (Grundpegel
 * vor dem Ente-Faktor), whooshCool Kuehlzeit in Sekunden bis zum
 * naechsten Whoosh, bellWait Wartezeit bis zum naechsten Schlag.
 */
struct ZaState {
    float forestLvl;
    float highwayLvl;
    float whooshCool;
    float bellWait;
};
static ZaState zaSt;

/* Harte Pegelbegrenzung +-25000 (16-Bit-Sicherheit, wie im Bestand). */
static short zaClamp(float v)
{
    if (v > 25000.0f) v = 25000.0f;
    else if (v < -25000.0f) v = -25000.0f;
    return (short)v;
}

/* Glatte Rampe 0..1 (Smoothstep), Eingabe wird begrenzt. */
static float zaSmooth(float x)
{
    if (x < 0.0f) x = 0.0f;
    else if (x > 1.0f) x = 1.0f;
    return x * x * (3.0f - 2.0f * x);
}

/* Deterministischer Rauschgenerator (LCG), Rueckgabe in [-1, +1]. */
static float zaNoise(unsigned int *state)
{
    *state = (*state) * 1103515245u + 12345u;
    return (float)((*state >> 16) & 0x7fffu) * (1.0f / 16383.5f) - 1.0f;
}

/*
 * Naht-Helfer fuer Schleifen: sechs zirkulaere Glaettungen
 * ([1,2,1] ueber den Pufferende-Anfang) plus eine lineare Rampe
 * ueber die Restdifferenz (mix[0] - mix[N-1]). Danach ist die
 * Nahtdifferenz auf Null geschlossen (Rundung hoechstens 1 LSB).
 */
static void zaCloseSeam(float *mix, float *tmp, int n, int passes)
{
    float dRamp;
    int i, pass;
    for (pass = 0; pass < passes; pass++) {
        for (i = 0; i < n; i++) {
            int prev = (i == 0) ? (n - 1) : (i - 1);
            int next = (i + 1 >= n) ? 0 : (i + 1);
            tmp[i] = 0.25f * mix[prev] + 0.5f * mix[i] + 0.25f * mix[next];
        }
        for (i = 0; i < n; i++) mix[i] = tmp[i];
    }
    dRamp = mix[0] - mix[n - 1];
    for (i = 0; i < n; i++) {
        mix[i] += dRamp * ((float)i / (float)(n - 1));
    }
}

/* Spitzenpegel eines Float-Puffers bestimmen. */
static float zaPeakOf(const float *mix, int n)
{
    float peak = 0.0f;
    int i;
    for (i = 0; i < n; i++) {
        float a = mix[i] < 0.0f ? -mix[i] : mix[i];
        if (a > peak) peak = a;
    }
    if (peak < 0.001f) peak = 0.001f;
    return peak;
}

/*
 * Waldwind: bandgefiltertes Rauschen. Zwei zirkulaere Tiefpass-
 * Zweige (schnell 0,30 und langsam 0,045; der Zustand laeuft ueber
 * die Puffergrenze weiter, mehrere Umlaeufe bis zur Periodizitaet)
 * ergeben das Band (schnell minus 0,55 mal langsam: Mitten ohne
 * Tiefengrollen). Eine langsame Windwelle (zwei Schwellungen je
 * Schleife, ganzzahlige Zyklen daher nahtlos) traegt den Pegel.
 * Normiert auf Spitze 6800.
 */
static void zaBuildForest(void)
{
    static float white[ZA_FOREST_LEN];
    static float mid[ZA_FOREST_LEN];
    static float low[ZA_FOREST_LEN];
    static float mix[ZA_FOREST_LEN];
    static float tmp[ZA_FOREST_LEN];
    const float twoPi = 6.283185307f;
    unsigned int seed = 305419896u;
    float st = 0.0f;
    float peak;
    int i, pass;
    for (i = 0; i < ZA_FOREST_LEN; i++) white[i] = zaNoise(&seed);
    for (pass = 0; pass < 4; pass++) {
        for (i = 0; i < ZA_FOREST_LEN; i++) {
            st += 0.30f * (white[i] - st);
            mid[i] = st;
        }
    }
    st = 0.0f;
    for (pass = 0; pass < 6; pass++) {
        for (i = 0; i < ZA_FOREST_LEN; i++) {
            st += 0.045f * (white[i] - st);
            low[i] = st;
        }
    }
    for (i = 0; i < ZA_FOREST_LEN; i++) {
        float swell = 0.76f + 0.24f * sinf(twoPi * 2.0f * (float)i
                                           / (float)ZA_FOREST_LEN);
        mix[i] = (mid[i] - 0.55f * low[i]) * swell;
    }
    zaCloseSeam(mix, tmp, ZA_FOREST_LEN, 6);
    peak = zaPeakOf(mix, ZA_FOREST_LEN);
    for (i = 0; i < ZA_FOREST_LEN; i++) {
        zaForestPcm[i] = zaClamp(mix[i] * (6800.0f / peak));
    }
}

/*
 * Strassenbett: warmes fernes Rauschen. Zirkulaere Tiefpass-
 * Zweige langsam (0,085, Hauptanteil) und schnell (0,30, duenner
 * Koerper) ergeben das weiche Landstrassen-Bett ohne scharfe
 * Hoehen; eine sehr langsame Schwellung (ein Zyklus je Schleife)
 * laesst den fernen Verkehr atmen. Normiert auf Spitze 7500.
 */
static void zaBuildHighway(void)
{
    static float white[ZA_HIGHWAY_LEN];
    static float slow[ZA_HIGHWAY_LEN];
    static float fast[ZA_HIGHWAY_LEN];
    static float mix[ZA_HIGHWAY_LEN];
    static float tmp[ZA_HIGHWAY_LEN];
    const float twoPi = 6.283185307f;
    unsigned int seed = 2654435761u;
    float st = 0.0f;
    float peak;
    int i, pass;
    for (i = 0; i < ZA_HIGHWAY_LEN; i++) white[i] = zaNoise(&seed);
    for (pass = 0; pass < 6; pass++) {
        for (i = 0; i < ZA_HIGHWAY_LEN; i++) {
            st += 0.085f * (white[i] - st);
            slow[i] = st;
        }
    }
    st = 0.0f;
    for (pass = 0; pass < 3; pass++) {
        for (i = 0; i < ZA_HIGHWAY_LEN; i++) {
            st += 0.30f * (white[i] - st);
            fast[i] = st;
        }
    }
    for (i = 0; i < ZA_HIGHWAY_LEN; i++) {
        float swell = 0.90f + 0.10f * sinf(twoPi * (float)i
                                           / (float)ZA_HIGHWAY_LEN);
        mix[i] = (0.75f * slow[i] + 0.25f * fast[i]) * swell;
    }
    zaCloseSeam(mix, tmp, ZA_HIGHWAY_LEN, 4);
    peak = zaPeakOf(mix, ZA_HIGHWAY_LEN);
    for (i = 0; i < ZA_HIGHWAY_LEN; i++) {
        zaHighwayPcm[i] = zaClamp(mix[i] * (7500.0f / peak));
    }
}

/*
 * Bahnuebergangs-Klingel: drei Schlaege bei 0, 2048 und 4096
 * (ding-ding-ding). Jeder Schlag: Grundton 980 Hz mit den
 * Teiltoenen 2140 Hz (0,55), 1470 Hz (0,30) und 2940 Hz (0,18),
 * fallender Abklang je Teilton (Hoehen klingen schneller ab),
 * kurze Anstiegsrampe (2 ms, klickfrei). Kopf- und Endausblendung
 * auf Nullpegel. Normiert auf Spitze 14000.
 */
static void zaBuildBell(void)
{
    static float mix[ZA_BELL_LEN];
    const float twoPi = 6.283185307f;
    const float fs = ZA_FS_22050;
    const float dingGain[3] = {1.0f, 0.92f, 0.84f};
    float ph1 = 0.0f, ph2 = 0.0f, ph3 = 0.0f, ph4 = 0.0f;
    float i1 = twoPi * 980.0f / fs;
    float i2 = twoPi * 2140.0f / fs;
    float i3 = twoPi * 1470.0f / fs;
    float i4 = twoPi * 2940.0f / fs;
    float a1 = 1.0f, a2 = 0.55f, a3 = 0.30f, a4 = 0.18f;
    float peak;
    int i, since = 0, dingIdx = 0;
    for (i = 0; i < ZA_BELL_LEN; i++) {
        float v, atk, env;
        if (i == 2048 || i == 4096) {
            dingIdx++;
            since = 0;
            ph1 = 0.0f; ph2 = 0.0f; ph3 = 0.0f; ph4 = 0.0f;
            a1 = dingGain[dingIdx];
            a2 = 0.55f * dingGain[dingIdx];
            a3 = 0.30f * dingGain[dingIdx];
            a4 = 0.18f * dingGain[dingIdx];
        }
        ph1 += i1; ph2 += i2; ph3 += i3; ph4 += i4;
        a1 *= 0.99855f; a2 *= 0.99780f; a3 *= 0.99820f; a4 *= 0.99720f;
        v = a1 * sinf(ph1) + a2 * sinf(ph2)
          + a3 * sinf(ph3) + a4 * sinf(ph4);
        atk = since < 44 ? zaSmooth((float)since / 44.0f) : 1.0f;
        env = zaSmooth((float)(ZA_BELL_LEN - 1 - i) / 512.0f);
        mix[i] = v * atk * env;
        since++;
    }
    peak = zaPeakOf(mix, ZA_BELL_LEN);
    for (i = 0; i < ZA_BELL_LEN; i++) {
        zaBellPcm[i] = zaClamp(mix[i] * (14000.0f / peak));
    }
}

/*
 * Vorbeifahrt-Zischen: gefiltertes Rauschen mit weicher Huelle
 * (Anstieg 1100 Samples, Abfall 1500 Samples, Anfang und Ende
 * exakt Null). Zwei Tiefpass-Stufen (0,30 und 0,12) plus ein
 * duenner Hochtonanteil geben das Zischen eines nahen Autos.
 * Normiert auf Spitze 9000.
 */
static void zaBuildWhoosh(void)
{
    static float white[ZA_WHOOSH_LEN];
    static float mid[ZA_WHOOSH_LEN];
    static float mix[ZA_WHOOSH_LEN];
    unsigned int seed = 1442695041u;
    float st1 = 0.0f, st2 = 0.0f;
    float peak;
    int i;
    for (i = 0; i < ZA_WHOOSH_LEN; i++) white[i] = zaNoise(&seed);
    for (i = 0; i < ZA_WHOOSH_LEN; i++) {
        float env = zaSmooth((float)i / 1100.0f)
                  * zaSmooth((float)(ZA_WHOOSH_LEN - 1 - i) / 1500.0f);
        st1 += 0.30f * (white[i] - st1);
        mid[i] = st1;
        st2 += 0.12f * (mid[i] - st2);
        mix[i] = (0.85f * st2 + 0.30f * (mid[i] - st2)) * env;
    }
    peak = zaPeakOf(mix, ZA_WHOOSH_LEN);
    for (i = 0; i < ZA_WHOOSH_LEN; i++) {
        zaWhooshPcm[i] = zaClamp(mix[i] * (9000.0f / peak));
    }
}

/* Alle Puffer einmalig fuellen und Ausloese-Zustand zuruecksetzen. */
static void zaInit(void)
{
    if (zaInitDone) return;
    zaBuildForest();
    zaBuildHighway();
    zaBuildBell();
    zaBuildWhoosh();
    zaSt.forestLvl = 0.0f;
    zaSt.highwayLvl = 0.0f;
    zaSt.whooshCool = 0.0f;
    zaSt.bellWait = 0.0f;
    zaForestGain256 = 0;
    zaHighwayGain256 = 0;
    zaInitDone = 1;
}

/* Laufzustand nullen (Puffer bleiben); ein Rueckruf bleibt gesetzt. */
static void zaReset(void)
{
    zaSt.forestLvl = 0.0f;
    zaSt.highwayLvl = 0.0f;
    zaSt.whooshCool = 0.0f;
    zaSt.bellWait = 0.0f;
    zaForestGain256 = 0;
    zaHighwayGain256 = 0;
}

/* Spiel-Rueckruf des Hosts setzen (0 loest die Meldung ab). */
static void zaSetPlayFn(ZaPlayFn fn, void *user)
{
    zaPlayFn = fn;
    zaPlayUser = user;
}

/* PCM-Zugriff fuer den Mischer: Puffer + Laenge je Klangnummer. */
static const short *zaPcm(int kind, int *outLen)
{
    if (kind == ZA_FOREST_WIND) { *outLen = ZA_FOREST_LEN; return zaForestPcm; }
    if (kind == ZA_HIGHWAY_HUM) { *outLen = ZA_HIGHWAY_LEN; return zaHighwayPcm; }
    if (kind == ZA_CROSSING_BELL) { *outLen = ZA_BELL_LEN; return zaBellPcm; }
    if (kind == ZA_PASS_WHOOSH) { *outLen = ZA_WHOOSH_LEN; return zaWhooshPcm; }
    *outLen = 0;
    return NULL;
}

/* Aktueller Schleifenpegel 0..256 je Schleifen-Klang (sonst 0). */
static int zaLoopGain256(int kind)
{
    if (kind == ZA_FOREST_WIND) return zaForestGain256;
    if (kind == ZA_HIGHWAY_HUM) return zaHighwayGain256;
    return 0;
}

/*
 * Schleifenpegel melden: jeder Aufruf mit Pegel groesser 0 und
 * ein abschliessender Aufruf mit Pegel 0 beim Verstummen.
 */
static void zaEmitLoop(int kind, int gain256, int prevGain256)
{
    if (zaPlayFn != 0 && (gain256 > 0 || prevGain256 > 0)) {
        zaPlayFn(zaPlayUser, kind, gain256, 1);
    }
}

/* Waldwind-Grundpegel 0..1 je Wetter (0 klar, 1 bewoelkt, 2 Regen). */
static float zaForestBase(int weather)
{
    if (weather == 2) return 136.0f / 256.0f;
    if (weather == 1) return 92.0f / 256.0f;
    return 104.0f / 256.0f;
}

/* Strassenbett-Grundpegel 0..1 je Wetter (Regen daempft fern). */
static float zaHighwayBase(int weather)
{
    if (weather == 2) return 104.0f / 256.0f;
    if (weather == 1) return 118.0f / 256.0f;
    return 132.0f / 256.0f;
}

/* Pegel linear zum Ziel bewegen (Faden in fadeSec Sekunden). */
static float zaStepLvl(float lvl, float target, float dt, float fadeSec)
{
    float step = dt / fadeSec;
    if (lvl < target) {
        lvl += step;
        if (lvl > target) lvl = target;
    } else if (lvl > target) {
        lvl -= step;
        if (lvl < target) lvl = target;
    }
    if (lvl < 0.0f) lvl = 0.0f;
    if (lvl > 1.0f) lvl = 1.0f;
    return lvl;
}

/*
 * Bild-Schritt der Zonen-Klangsteuerung. Parameter: zoneId
 * (0 LAB, 1 Im Rehhagen, 2 Hauptstrasse, 3 B68 Gewerbe,
 * 4 Anschluss, 5 Bahnhof Hesepe; andere Werte bleiben stumm),
 * indoors (Spieler drinnen oder im Portal), weather (0 klar,
 * 1 bewoelkt, 2 Regen), trainNear (Zug naht), carPassNear
 * (KI-Auto naeher als 8 m auf der Landstrasse), voiceActive und
 * radioActive (Ente auf 40 %), dt in Sekunden. Rueckgabe: die
 * gerade aktive Grundschleife (ZA_FOREST_WIND, ZA_HIGHWAY_HUM
 * oder 0). Schleifen- und Einmal-Klaenge gehen an den
 * ZaPlayFn-Rueckruf; ohne Rueckruf bleibt nur der Pegelzustand.
 */
static int zaTick(int zoneId, int indoors, int weather,
                  int trainNear, int carPassNear,
                  int voiceActive, int radioActive, float dt)
{
    float duck, fade, fTarget, hTarget;
    int fGain, hGain, prevF, prevH, primary;
    int onRoad;
    if (!zaInitDone) zaInit();
    if (dt < 0.0f) dt = 0.0f;
    if (dt > 10.0f) dt = 10.0f;
    duck = (voiceActive || radioActive) ? ZA_DUCK_FACTOR : 1.0f;
    fade = indoors ? 0.2f : 0.6f;
    onRoad = (zoneId == 2 || zoneId == 3 || zoneId == 4) ? 1 : 0;
    /* Grundschleife je Zone; drinnen immer stumm. */
    fTarget = 0.0f;
    hTarget = 0.0f;
    if (!indoors) {
        if (zoneId == 0 || zoneId == 1) fTarget = zaForestBase(weather);
        else if (onRoad) hTarget = zaHighwayBase(weather);
    }
    fTarget *= duck;
    hTarget *= duck;
    prevF = zaForestGain256;
    prevH = zaHighwayGain256;
    zaSt.forestLvl = zaStepLvl(zaSt.forestLvl, fTarget, dt, fade);
    zaSt.highwayLvl = zaStepLvl(zaSt.highwayLvl, hTarget, dt, fade);
    fGain = (int)(zaSt.forestLvl * 256.0f + 0.5f);
    hGain = (int)(zaSt.highwayLvl * 256.0f + 0.5f);
    if (fGain < 0) fGain = 0;
    if (fGain > 256) fGain = 256;
    if (hGain < 0) hGain = 0;
    if (hGain > 256) hGain = 256;
    zaForestGain256 = fGain;
    zaHighwayGain256 = hGain;
    zaEmitLoop(ZA_FOREST_WIND, fGain, prevF);
    zaEmitLoop(ZA_HIGHWAY_HUM, hGain, prevH);
    primary = fGain > 0 ? ZA_FOREST_WIND
                        : (hGain > 0 ? ZA_HIGHWAY_HUM : 0);
    /* Kuehlzeiten ablaufen lassen. */
    if (zaSt.whooshCool > 0.0f) {
        zaSt.whooshCool -= dt;
        if (zaSt.whooshCool < 0.0f) zaSt.whooshCool = 0.0f;
    }
    if (zaSt.bellWait > 0.0f) {
        zaSt.bellWait -= dt;
        if (zaSt.bellWait < 0.0f) zaSt.bellWait = 0.0f;
    }
    if (!indoors) {
        /* Whoosh nur an der Landstrasse, mit 3,5 s Kuehlzeit. */
        if (carPassNear && onRoad && zaSt.whooshCool <= 0.0f) {
            if (zaPlayFn != 0) {
                zaPlayFn(zaPlayUser, ZA_PASS_WHOOSH,
                         (int)(170.0f * duck + 0.5f), 0);
            }
            zaSt.whooshCool = ZA_WHOOSH_COOLDOWN;
        }
        /* Klingel nur am Bahnhof, getaktet solange der Zug naht. */
        if (trainNear && zoneId == 5 && zaSt.bellWait <= 0.0f) {
            if (zaPlayFn != 0) {
                zaPlayFn(zaPlayUser, ZA_CROSSING_BELL,
                         (int)(210.0f * duck + 0.5f), 0);
            }
            zaSt.bellWait = ZA_BELL_PERIOD;
        }
    }
    return primary;
}

#endif /* GTA_ZONE_AMBIENCE_H */
