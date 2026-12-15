/*
 * gta_ambient_sfx.h
 * Synthetisierte Umgebungs- und Welt-Klaenge fuer Bramsche-Hesepe,
 * 22050 Hz, 16 Bit, Mono (PS2-Audioformat, wie audio_sfx_v2.h).
 *
 * Fuenf Klaenge, einmalig beim Start in statische PCM-Puffer
 * vorgerechnet (gtaAmbInit, kein Heap, keine Laufzeit-Synthese):
 *   AMB_KIND_RAIN  - weiches Regenrauschen, 16384 Samples, nahtlose
 *                    Schleife (periodisch gefiltertes Rauschen, daher
 *                    kein Sprung an der Schleifengrenze), Peak <= 5500.
 *   AMB_KIND_BELL  - Bramscher Kirchenglocke: Grundton 196 Hz mit
 *                    Teiltoenen 2.0 / 2.4 / 3.0, natuerlicher Abklang,
 *                    zwei Schlaege. Laeutet um 12:00 und 18:00 Uhr.
 *   AMB_KIND_BIRD  - kurzer Vogelruf (Triller) am Tag bei klarem Wetter.
 *   AMB_KIND_SIREN - deutsches Martinshorn: 440 Hz / 587 Hz (Quarte),
 *                    Ta-tue-ta-ta-Folge bei Polizeialarm.
 *   AMB_KIND_SHOP  - helle mechanische Kassenklingel (Ladenkauf/Lieferung).
 *
 * Ausloesung (rein zustandsbasiert, keine Wartezeiten, kein Blockieren):
 *   Regen laeuft als Schleife im 8-Kanal-Mischer, sobald
 *   weatherState == 2 (Regen) und der Spieler draussen ist; drinnen
 *   (Halle, Dorfgebaeude, Portal-Innenraeume) wird er sanft ausgeblendet.
 *   Glocke bei Uhrzeit-Uebertritt 12:00 / 18:00 draussen, Vogelruf bei
 *   weatherState == 0 (klar) draussen alle ~28..45 s am Tag, Sirene bei
 *   Wanted-Sternen >= 2 oder Polizeialarm, Kassenklingel bei Kaufen.
 *   gtaAmbTick() liefert je Bild hoechstens einen Einmal-Klang zurueck;
 *   der Aufrufer traegt ihn nur in die Audio-Warteschlange ein.
 *
 * Pegel: Jeder Klang ist auf seine Zielspitze normiert und hart auf
 * +-28000 begrenzt (wie im Bestand); die Summe im Mischer bleibt durch
 * die vorhandene +-32000-Begrenzung sicher.
 * C++98 (PS2-EE): NULL statt nullptr, kein auto, keine Lambdas, kein STL.
 */
#ifndef GTA_AMBIENT_SFX_H
#define GTA_AMBIENT_SFX_H

#include <math.h>

#define AMB_KIND_RAIN  20
#define AMB_KIND_BELL  21
#define AMB_KIND_BIRD  22
#define AMB_KIND_SIREN 23
#define AMB_KIND_SHOP  24

#define AMB_RAIN_LEN   16384
#define AMB_BELL_LEN   77175
#define AMB_BIRD_LEN   16537
#define AMB_SIREN_LEN  61740
#define AMB_SHOP_LEN   11025

/* Vorgerechnete PCM-Puffer (statisch, einmalig gefuellt, kein Heap). */
static short gtaAmbRain[AMB_RAIN_LEN];
static short gtaAmbBell[AMB_BELL_LEN];
static short gtaAmbBird[AMB_BIRD_LEN];
static short gtaAmbSiren[AMB_SIREN_LEN];
static short gtaAmbShop[AMB_SHOP_LEN];

static int gtaAmbInitDone = 0;

/* Regenpegel fuer den Audio-Faden: 0..256 (256 = volle Staerke). */
static volatile int gtaAmbRainGain256 = 0;

/*
 * Ausloese-Zustand. birdNextAt/sirenNextAt in Spielsekunden (elapsed),
 * prevDayClock in Spielstunden 0..24, rainGain weich 0..1 eingefaded.
 * rngLcg haelt den deterministic Vogelruf-Abstand (28..45 s).
 */
struct GtaAmbState {
    float prevDayClock;
    float birdNextAt;
    float sirenNextAt;
    float rainGain;
    unsigned int rngLcg;
    int started;
};
static GtaAmbState gtaAmb;

/* Harte Pegelbegrenzung (16-Bit-Sicherheit, wie sfxV2Clamp). */
static short gtaAmbClamp(float v, float limit)
{
    if (v > limit) v = limit;
    else if (v < -limit) v = -limit;
    return (short)v;
}

/* Glatte Rampe 0..1 (Smoothstep), Eingabe wird begrenzt. */
static float gtaAmbSmooth(float x)
{
    if (x < 0.0f) x = 0.0f;
    else if (x > 1.0f) x = 1.0f;
    return x * x * (3.0f - 2.0f * x);
}

/* Deterministischer Rauschgenerator (LCG), Rueckgabe in [-1, +1]. */
static float gtaAmbNoise(unsigned int *state)
{
    *state = (*state) * 1103515245u + 12345u;
    return (float)((*state >> 16) & 0x7fffu) * (1.0f / 16383.5f) - 1.0f;
}

/*
 * Regen: periodisch gefiltertes Rauschen (nahtlose Schleife).
 * Weissrauschen wird ueber den Pufferende-Anfang zweimal zirkulär
 * tiefpass-gefiltert (Zustand laeuft ueber die Grenze weiter, mehrere
 * Umlaeufe bis zur Periodizitaet); langsame + schnelle Stufe ergeben
 * rosa-aehnliches, weiches Prasseln. Danach Normierung auf Peak 5400.
 */
static void gtaAmbBuildRain(void)
{
    static float white[AMB_RAIN_LEN];
    static float mix[AMB_RAIN_LEN];
    unsigned int seed = 975318642u;
    float stSlow = 0.0f, stFast = 0.0f;
    float peak = 0.0f;
    int i, pass;
    for (i = 0; i < AMB_RAIN_LEN; i++) white[i] = gtaAmbNoise(&seed);
    /* Sechs Umlaeufe: der Filterzustand erreicht die Kreisloesung,
       die Nahtstelle Stufe fuer Stufe stetig (ein Schritt je Stufe). */
    for (pass = 0; pass < 6; pass++) {
        for (i = 0; i < AMB_RAIN_LEN; i++) {
            stSlow += 0.42f * (white[i] - stSlow);
            stFast += 0.14f * (white[i] - stFast);
            mix[i] = 0.68f * stSlow + 0.32f * stFast;
        }
    }
    /* Naht glätten: zirkuläre [1,2,1]-Glättung (12 Durchläufe) verteilt
       den Stufensprung an der Schleifengrenze, eine lineare Rampe
       (mix[0]-mix[N-1]) schliesst die Restdifferenz exakt auf ~0. */
    {
        static float tmp[AMB_RAIN_LEN];
        float dRamp;
        for (pass = 0; pass < 12; pass++) {
            for (i = 0; i < AMB_RAIN_LEN; i++) {
                int prev = (i == 0) ? (AMB_RAIN_LEN - 1) : (i - 1);
                int next = (i + 1 >= AMB_RAIN_LEN) ? 0 : (i + 1);
                tmp[i] = 0.25f * mix[prev] + 0.5f * mix[i] + 0.25f * mix[next];
            }
            for (i = 0; i < AMB_RAIN_LEN; i++) mix[i] = tmp[i];
        }
        dRamp = mix[0] - mix[AMB_RAIN_LEN - 1];
        for (i = 0; i < AMB_RAIN_LEN; i++) {
            mix[i] += dRamp * ((float)i / (float)(AMB_RAIN_LEN - 1));
        }
    }
    for (i = 0; i < AMB_RAIN_LEN; i++) {
        float a = mix[i] < 0.0f ? -mix[i] : mix[i];
        if (a > peak) peak = a;
    }
    if (peak < 0.001f) peak = 0.001f;
    for (i = 0; i < AMB_RAIN_LEN; i++) {
        gtaAmbRain[i] = gtaAmbClamp(mix[i] * (5400.0f / peak), 5500.0f);
    }
}

/*
 * Kirchenglocke: Grundton 196 Hz, Teiltoene 1.0 / 2.0 / 2.4 / 3.0 mit
 * fallendem Abklang (hoehere Teiltoene klingen schneller ab), zwei
 * Schlaege (voll bei 0, weicher bei 1,5 s). Normiert auf Peak 13000.
 */
/* Schnelle 256-Eintraege-Sinus-LUT fuer blitzschnellen PS2-EE-Start (<30 ms) */
static float gtaAmbSinLut[256];
static int gtaAmbSinReady = 0;
static void gtaAmbSinInit(void)
{
    int i;
    if (gtaAmbSinReady) return;
    for (i = 0; i < 256; i++) {
        gtaAmbSinLut[i] = sinf((float)i * (6.283185307f / 256.0f));
    }
    gtaAmbSinReady = 1;
}
static inline float gtaAmbSin(float ph)
{
    float idx = ph * 40.74366543f;
    int k = (int)idx;
    if (idx < 0.0f) k--;
    return gtaAmbSinLut[k & 255];
}

static void gtaAmbBuildBell(void)
{
    const float twoPi = 6.283185307f;
    const float fs = 22050.0f;
    float ph1 = 0.0f, ph2 = 0.0f, ph24 = 0.0f, ph3 = 0.0f;
    float i1 = twoPi * 196.0f / fs;
    float i2 = twoPi * 392.0f / fs;
    float i24 = twoPi * 470.4f / fs;
    float i3 = twoPi * 588.0f / fs;
    float a1 = 1.0f, a2 = 1.0f, a24 = 1.0f, a3 = 1.0f;
    float q1 = 0.0f, q2 = 0.0f, q24 = 0.0f, q3 = 0.0f;
    float b1 = 0.0f, b2 = 0.0f, b24 = 0.0f, b3 = 0.0f;
    int i;
    for (i = 0; i < AMB_BELL_LEN; i++) {
        float v, atk, env;
        ph1 += i1; ph2 += i2; ph24 += i24; ph3 += i3;
        a1 *= 0.999965f; a2 *= 0.999945f; a24 *= 0.999930f; a3 *= 0.999910f;
        v = 1.00f * a1 * gtaAmbSin(ph1) + 0.55f * a2 * gtaAmbSin(ph2)
          + 0.42f * a24 * gtaAmbSin(ph24) + 0.26f * a3 * gtaAmbSin(ph3);
        if (i == 33075) { b1 = 0.55f; b2 = 0.55f; b24 = 0.55f; b3 = 0.55f; }
        if (i >= 33075) {
            q1 += i1; q2 += i2; q24 += i24; q3 += i3;
            b1 *= 0.999965f; b2 *= 0.999945f; b24 *= 0.999930f; b3 *= 0.999910f;
            v += b1 * gtaAmbSin(q1) + 0.55f * b2 * gtaAmbSin(q2)
               + 0.42f * b24 * gtaAmbSin(q24) + 0.26f * b3 * gtaAmbSin(q3);
        }
        atk = i < 110 ? (float)i / 110.0f : 1.0f;
        env = gtaAmbSmooth((float)(AMB_BELL_LEN - 1 - i) / 2205.0f);
        v *= atk * env;
        gtaAmbBell[i] = gtaAmbClamp(v * 13000.0f, 28000.0f);
    }
}

/*
 * Vogelruf: fuenf kurze Triller-Silben mit gleitender Tonhoehe
 * (FM). Grundfrequenzen je Silbe fest, Vibrato obendrauf; jede Silbe
 * weich ein/aus-gehuellt. Normiert auf Peak 9500.
 */
static void gtaAmbBuildBird(void)
{
    const float twoPi = 6.283185307f;
    const float fs = 22050.0f;
    static const float chirpHz[5] = {3200.0f, 3900.0f, 3500.0f, 4300.0f, 3700.0f};
    static const int chirpStart[5] = {0, 3087, 6174, 9261, 12348};
    float ph = 0.0f;
    float vib = 0.0f;
    int i, c;
    for (i = 0; i < AMB_BIRD_LEN; i++) {
        float f, g, v;
        int active = -1;
        for (c = 0; c < 5; c++) {
            if (i >= chirpStart[c] && i < chirpStart[c] + 1985) active = c;
        }
        if (active < 0) {
            gtaAmbBird[i] = 0;
            continue;
        }
        {
            int li = i - chirpStart[active];
            float glide = (float)li / 1985.0f;
            float sweep = (active % 2 == 0) ? (1.0f - glide) : glide;
            vib += twoPi * 38.0f / fs;
            f = chirpHz[active] * (0.82f + 0.36f * sweep)
              + 260.0f * gtaAmbSin(vib);
            ph += twoPi * f / fs;
            g = gtaAmbSmooth((float)li / 220.0f)
              * gtaAmbSmooth((float)(1984 - li) / 220.0f);
            v = g * (gtaAmbSin(ph) + 0.16f * gtaAmbSin(2.0f * ph));
            gtaAmbBird[i] = gtaAmbClamp(v * 9500.0f, 28000.0f);
        }
    }
}

/*
 * Martinshorn: 440 Hz / 587 Hz im Ta-tue-ta-ta-Muster (Quarte),
 * 2,8 s: tief-hoch-tief-hoch-tief-hoch(lang)-tief(kurz). Uebergange
 * 12 ms weich geblendet, obertonreich (Grund + 0,35/0,12). Peak 11500.
 */
static void gtaAmbBuildSiren(void)
{
    const float twoPi = 6.283185307f;
    const float fs = 22050.0f;
    static const int segEnd[7] = {7717, 15435, 23152, 30870, 38587, 54022, 61740};
    static const float segHz[7] = {440.0f, 587.33f, 440.0f, 587.33f,
                                   440.0f, 587.33f, 440.0f};
    float phLo = 0.0f, phHi = 0.0f;
    int i, s;
    for (i = 0; i < AMB_SIREN_LEN; i++) {
        float vLo, vHi, w, g, v;
        int seg = 6;
        for (s = 0; s < 7; s++) {
            if (i < segEnd[s]) { seg = s; break; }
        }
        phLo += twoPi * 440.0f / fs;
        phHi += twoPi * 587.33f / fs;
        vLo = gtaAmbSin(phLo) + 0.35f * gtaAmbSin(2.0f * phLo) + 0.12f * gtaAmbSin(3.0f * phLo);
        vHi = gtaAmbSin(phHi) + 0.35f * gtaAmbSin(2.0f * phHi) + 0.12f * gtaAmbSin(3.0f * phHi);
        /* Blendfenster am Segmentanfang (ausser bei 0): vom anderen Ton herueber. */
        w = 1.0f;
        if (seg > 0 && i >= segEnd[seg - 1] && i < segEnd[seg - 1] + 265)
            w = (float)(i - segEnd[seg - 1]) / 265.0f;
        if (segHz[seg] < 500.0f) v = vHi + (vLo - vHi) * w;
        else v = vLo + (vHi - vLo) * w;
        g = 1.0f;
        if (i < 662) g = gtaAmbSmooth((float)i / 662.0f);
        else if (i >= AMB_SIREN_LEN - 1764)
            g = gtaAmbSmooth((float)(AMB_SIREN_LEN - 1 - i) / 1764.0f);
        gtaAmbSiren[i] = gtaAmbClamp(v * g * 11500.0f, 28000.0f);
    }
}

/*
 * Kassenklingel: heller Metall-Ding (1568 Hz + Teiltoene) plus
 * zweiter weicherer Schlag nach 90 ms (2093 Hz), winziger Mechanik-
 * Klick am Anfang. 0,5 s, auf Null ausgeklungen. Peak 10500.
 */
static void gtaAmbBuildShop(void)
{
    const float twoPi = 6.283185307f;
    const float fs = 22050.0f;
    float p1 = 0.0f, p1b = 0.0f, p1c = 0.0f;
    float q1 = 0.0f, q1b = 0.0f;
    float a1 = 1.0f, a1b = 1.0f, a1c = 1.0f;
    float b1 = 0.0f, b1b = 0.0f;
    unsigned int seed = 135792468u;
    float lp = 0.0f;
    int i;
    for (i = 0; i < AMB_SHOP_LEN; i++) {
        float nz = gtaAmbNoise(&seed);
        float hp, v, env;
        p1 += twoPi * 1567.98f / fs;
        p1b += twoPi * 2637.0f / fs;
        p1c += twoPi * 3520.0f / fs;
        a1 *= 0.9976f; a1b *= 0.9968f; a1c *= 0.9955f;
        v = a1 * gtaAmbSin(p1) + 0.45f * a1b * gtaAmbSin(p1b) + 0.20f * a1c * gtaAmbSin(p1c);
        if (i == 1985) { b1 = 0.6f; b1b = 0.6f; }
        if (i >= 1985) {
            q1 += twoPi * 2093.0f / fs;
            q1b += twoPi * 3136.0f / fs;
            b1 *= 0.9976f; b1b *= 0.9968f;
            v += b1 * gtaAmbSin(q1) + 0.4f * b1b * gtaAmbSin(q1b);
        }
        lp += 0.5f * (nz - lp);
        hp = nz - lp;
        if (i < 66) v += 0.30f * hp * (1.0f - (float)i / 66.0f);
        env = gtaAmbSmooth((float)(AMB_SHOP_LEN - 1 - i) / 1102.0f);
        gtaAmbShop[i] = gtaAmbClamp(v * env * 10500.0f, 28000.0f);
    }
}

/* Alle Puffer einmalig fuellen und Ausloese-Zustand zuruecksetzen. */
static void gtaAmbInit(void)
{
    if (gtaAmbInitDone) return;
    gtaAmbSinInit();
    gtaAmbBuildRain();
    gtaAmbBuildBell();
    gtaAmbBuildBird();
    gtaAmbBuildSiren();
    gtaAmbBuildShop();
    gtaAmb.prevDayClock = 0.0f;
    gtaAmb.birdNextAt = 8.0f;
    gtaAmb.sirenNextAt = 0.0f;
    gtaAmb.rainGain = 0.0f;
    gtaAmb.rngLcg = 246813579u;
    gtaAmb.started = 0;
    gtaAmbRainGain256 = 0;
    gtaAmbInitDone = 1;
}

/* PCM-Zugriff fuer den Mischer: Puffer + Laenge je Klangnummer. */
static const short *gtaAmbPcm(int kind, int *outLen)
{
    if (kind == AMB_KIND_RAIN) { *outLen = AMB_RAIN_LEN; return gtaAmbRain; }
    if (kind == AMB_KIND_BELL) { *outLen = AMB_BELL_LEN; return gtaAmbBell; }
    if (kind == AMB_KIND_BIRD) { *outLen = AMB_BIRD_LEN; return gtaAmbBird; }
    if (kind == AMB_KIND_SIREN) { *outLen = AMB_SIREN_LEN; return gtaAmbSiren; }
    if (kind == AMB_KIND_SHOP) { *outLen = AMB_SHOP_LEN; return gtaAmbShop; }
    *outLen = 0;
    return NULL;
}

/*
 * Glockenziel-Uebertritt: liefert 12 oder 18, wenn das Intervall
 * (prev, cur] die Stunde kreuzt, sonst 0. Mitternachts-Umbruch
 * (prev > cur) wird als Weg ueber 24/0 gelesen; ein Uebertritt von
 * 12 waere dann nur bei sehr grossen Zeitschritten denkbar und wird
 * durch die Segmentpruefung beider Stunden sicher erkannt.
 */
static int gtaAmbBellHourCrossed(float prev, float cur)
{
    float marks[2];
    int k;
    marks[0] = 12.0f;
    marks[1] = 18.0f;
    for (k = 0; k < 2; k++) {
        float m = marks[k];
        if (prev <= cur) {
            if (prev < m && cur >= m) return (int)m;
        } else if (prev < m || cur >= m) {
            return (int)m;
        }
    }
    return 0;
}

/* Regen-Zielpegel 0/1: nur bei Regenwetter (2) und draussen. */
static float gtaAmbRainTarget(int weatherState, int indoors)
{
    if (weatherState == 2 && !indoors) return 1.0f;
    return 0.0f;
}

/*
 * Bild-Schritt der Umgebungs-Ausloesung. Parameter: dt (s), elapsed
 * (Spielsekunden), dayClock (Spielstunde 0..24), weatherState
 * (0 klar, 1 bewoelkt, 2 Regen), indoors (Spieler drinnen),
 * wantedStars (>= 2 loest die Sirene aus), policeAlert (1 = Alarm).
 * Rueckgabe: AMB_KIND_BELL / AMB_KIND_BIRD / AMB_KIND_SIREN oder 0.
 * Vorrang Glocke > Sirene > Vogel; hoechstens ein Klang je Bild.
 * Der Regenpegel wird weich nachgefuehrt und fuer den Audio-Faden
 * in gtaAmbRainGain256 (0..256) geschrieben (kein Warten).
 */
static int gtaAmbTick(float dt, float elapsed, float dayClock,
                      int weatherState, int indoors,
                      int wantedStars, int policeAlert)
{
    float target, step;
    int trig = 0;
    int crossed;
    if (!gtaAmbInitDone) gtaAmbInit();
    if (dt < 0.0f) dt = 0.0f;
    if (dt > 0.1f) dt = 0.1f;
    if (!gtaAmb.started) {
        gtaAmb.prevDayClock = dayClock;
        gtaAmb.birdNextAt = elapsed + 8.0f;
        gtaAmb.started = 1;
    }
    /* Regen weich ein-/ausblenden (~1,5 s), drinnen immer stumm. */
    target = gtaAmbRainTarget(weatherState, indoors);
    step = dt / 1.5f;
    if (gtaAmb.rainGain < target) {
        gtaAmb.rainGain += step;
        if (gtaAmb.rainGain > target) gtaAmb.rainGain = target;
    } else if (gtaAmb.rainGain > target) {
        gtaAmb.rainGain -= step;
        if (gtaAmb.rainGain < target) gtaAmb.rainGain = target;
    }
    if (gtaAmb.rainGain < 0.0f) gtaAmb.rainGain = 0.0f;
    if (gtaAmb.rainGain > 1.0f) gtaAmb.rainGain = 1.0f;
    gtaAmbRainGain256 = (int)(gtaAmb.rainGain * 256.0f + 0.5f);
    /* Glocke: 12:00 / 18:00 draussen. */
    crossed = gtaAmbBellHourCrossed(gtaAmb.prevDayClock, dayClock);
    gtaAmb.prevDayClock = dayClock;
    if (crossed != 0 && !indoors) trig = AMB_KIND_BELL;
    /* Sirene: Wanted >= 2 oder Polizeialarm, mit Atempause. */
    if (!trig && (wantedStars >= 2 || policeAlert)) {
        if (elapsed >= gtaAmb.sirenNextAt) {
            trig = AMB_KIND_SIREN;
            gtaAmb.sirenNextAt = elapsed + 2.8f + 1.5f;
        }
    }
    /* Vogelruf: klar, draussen, tags (6..19 Uhr), alle 28..45 s. */
    if (!trig && weatherState == 0 && !indoors
        && dayClock >= 6.0f && dayClock < 19.0f) {
        if (elapsed >= gtaAmb.birdNextAt) {
            trig = AMB_KIND_BIRD;
            gtaAmb.rngLcg = gtaAmb.rngLcg * 1103515245u + 12345u;
            gtaAmb.birdNextAt = elapsed + 28.0f
                + (float)((gtaAmb.rngLcg >> 16) % 18u);
        }
    }
    return trig;
}

#endif /* GTA_AMBIENT_SFX_H */
