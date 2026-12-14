/*
 * audio_sfx_v2.h
 * Synthesen fuer 22050 Hz, 16 Bit, Mono (PS2-Audioformat).
 * Alle Klaenge entstehen samplesgenau aus Phasenakkumulatoren,
 * Huellkurven und gefiltertem Rauschen. Keine Wellenform-Tabellen,
 * nur winzige Konstantentabellen fuer die Hintergrund-Akkorde.
 *
 * renderToneV2(kind, buf, maxSamples, bgPhase, bgStep)
 *   kind: siehe SFX_-Konstanten (0..12). Unbekannte Werte -> Klick.
 *   buf/maxSamples: Zielpuffer, hoechstens 8192 Samples je Aufruf.
 *   Rueckgabe: Anzahl geschriebener Samples (0 bei NULL/Leer).
 *
 * Schleifenklang SFX_BG (Hintergrundmusik, 16 Schritte zu je
 * 8192 Samples = 0,37 s, Akkordwechsel alle 4 Schritte):
 *   *bgPhase haelt die Masterphase (Radiant, ein Umlauf je Schritt).
 *   Alle Tonfrequenzen sind ganzzahlige Vielfache der Rasterfrequenz
 *   22050/8192 Hz, daher ist der Phasenverlauf ueber Schrittgrenzen
 *   hinweg stetig. Akkordwechsel werden ueber die ersten 512 Samples
 *   des neuen Akkords weich ueberblendet (512-Sample-Kreuzblende).
 *   *bgStep zaehlt die Schritte und wird vom Aufrufer gepflegt
 *   (Start: *bgPhase = 0, *bgStep = 0); beide Zeiger duerfen NULL
 *   sein, dann gilt der Startzustand. Kleinere maxSamples sind
 *   zulaessig: Phase und Schritt werden exakt weitergeschrieben.
 *
 * Schleifenbaustein SFX_ENGINE (Motor, 8192 Samples je Aufruf):
 *   nutzt dieselbe Masterphase *bgPhase (Frequenzraster k*22050/8192
 *   mit k = 20, 40, 60, 80, 100), daher lueckenlos wiederholbar,
 *   auch als einzelner Puffer ohne Phasenfortschreibung.
 *
 * Einmal-Klaenge (0,1,2,4,5,6,7,8,9,10,12) beginnen und enden mit
 * Nullpegel (Anstiegsrampe + 1024-Sample-Ausklang), damit keine
 * Spruenge entstehen. SFX_STEP nutzt einen vorhandenen *bgStep zur
 * Abwechslung zweier Schrittvarianten und schreibt ihn um 1 fort.
 *
 * Pegel: Jede Stimme ist konstruktiv auf < 28000 begrenzt ausgelegt;
 * zusaetzlich harte Begrenzung auf +-28000 in sfxV2Clamp().
 * Nur sfxV2Sin() aus math.h wird benoetigt (wie im Bestand).
 */
#ifndef AUDIO_SFX_V2_H
#define AUDIO_SFX_V2_H

#include <math.h>

/* 1024-Eintraege-Sinus-Tabelle: einmalig gefuellt, ersetzt sinf() in Schleifen. */
static float g_sfxV2SinLut[1024];
static int g_sfxV2SinReady = 0;
static void sfxV2InitLut(void)
{
    int i;
    if (g_sfxV2SinReady) return;
    for (i = 0; i < 1024; i++) {
        g_sfxV2SinLut[i] = sinf((float)i * (6.283185307f / 1024.0f));
    }
    g_sfxV2SinReady = 1;
}
static inline float sfxV2Sin(float x)
{
    float fi = x * (1024.0f / 6.283185307f);
    int idx = (int)fi;
    if (fi < 0.0f) idx--;
    return g_sfxV2SinLut[idx & 1023];
}

#define SFX_CLICK   0
#define SFX_EVENT   1
#define SFX_WARN    2
#define SFX_BG      3
#define SFX_PHONE   4
#define SFX_STEP    5
#define SFX_CASH    6
#define SFX_UPGRADE 7
#define SFX_HORN    8
#define SFX_STAMP   9
#define SFX_SIREN   10
#define SFX_ENGINE  11
#define SFX_DOOR    12
#define SFX_SHOT    13
#define SFX_STEP_IN 14
#define SFX_RADIO1  16
#define SFX_RADIO2  17
#define SFX_RADIO3  18
#define SFX_DOORWHOOSH 19
#define SFX_SCRUB   20
#define SFX_WRENCH  21
#define SFX_PEEL    22

/* Harte Pegelbegrenzung +-28000 (16-Bit-Sicherheit, kein Uebersteuern). */
static short sfxV2Clamp(float v)
{
    if (v > 28000.0f) v = 28000.0f;
    else if (v < -28000.0f) v = -28000.0f;
    return (short)v;
}

/* Deterministischer Rauschgenerator (LCG), Rueckgabe in [-1, +1]. */
static float sfxV2Noise(unsigned int *state)
{
    *state = (*state) * 1103515245u + 12345u;
    return (float)((*state >> 16) & 0x7fffu) * (1.0f / 16383.5f) - 1.0f;
}

/* Glatte Rampe 0..1 (Smoothstep), Eingabe wird begrenzt. */
static float sfxV2Smooth(float x)
{
    if (x < 0.0f) x = 0.0f;
    else if (x > 1.0f) x = 1.0f;
    return x * x * (3.0f - 2.0f * x);
}

/* Ausklang auf Nullpegel in den letzten 1024 Samples (oder Pufferlaenge). */
static float sfxV2Tail(int i, int n)
{
    int rl = 1024;
    if (rl > n) rl = n;
    if (rl <= 0) return 0.0f;
    if (i < n - rl) return 1.0f;
    return sfxV2Smooth((float)(n - 1 - i) / (float)rl);
}

/* Glocke: Grundton + teiltonreiche Obertoene 2.76f und 5.40f. */
static float sfxV2Bell(float p, float a, float ap)
{
    return a * sfxV2Sin(p)
         + ap * (0.30f * sfxV2Sin(2.76f * p) + 0.10f * sfxV2Sin(5.40f * p));
}

/* Hupe-Teilton: Grundton mit fallenden Obertoenen (saegezahnnah). */
static float sfxV2HornTone(float p)
{
    return 0.55f * sfxV2Sin(p) + 0.28f * sfxV2Sin(2.0f * p)
         + 0.18f * sfxV2Sin(3.0f * p) + 0.11f * sfxV2Sin(4.0f * p);
}

/*
 * Hintergrund-Akkordstimme zum Rasterwinkel th (0..2pi je Schritt).
 * Bassk (idx 0) und vier Akkordtoene als ganzzahlige Rasterk.
 * Reihenfolge: Am7 - Fmaj7 - Cmaj7 - G7 (warm, ruhig, Lo-Fi).
 */
static float sfxV2BgChord(int chord, float th)
{
    static const int subK[4] = {41, 32, 24, 36};
    static const int toneK[4][4] = {
        {82, 97, 122, 146},
        {65, 82, 97, 122},
        {61, 73, 92, 97},
        {73, 92, 109, 130}
    };
    static const float toneW[4][4] = {
        {0.30f, 0.26f, 0.26f, 0.16f},
        {0.30f, 0.26f, 0.26f, 0.16f},
        {0.30f, 0.26f, 0.26f, 0.20f},
        {0.30f, 0.26f, 0.26f, 0.16f}
    };
    float sk = (float)subK[chord];
    float v = 0.34f * (sfxV2Sin(sk * th) + 0.30f * sfxV2Sin(2.0f * sk * th));
    int j;
    for (j = 0; j < 4; j++) {
        float k = (float)toneK[chord][j];
        v += toneW[chord][j] * (sfxV2Sin(k * th) + 0.28f * sfxV2Sin(2.0f * k * th));
    }
    return v;
}

/* ---- Bulli-Radio: 3 Sender als 8192er-Bloecke (Masterphase wie SFX_BG) ---- */
/* Harte Pegelgrenze der Radio-Schleifen: +-9000 (leise, nie clipping). */
static short sfxV2RadioClamp(float v)
{
    if (v > 9000.0f) v = 9000.0f;
    else if (v < -9000.0f) v = -9000.0f;
    return (short)v;
}

/*
 * Eine Radio-Stimme zum Rasterwinkel th (0..2pi je 8192er-Block).
 * Alle Frequenzen sind ganzzahlige Rasterk (k*22050/8192 Hz), daher
 * stetig ueber Blockgrenzen; Schrittwechsel laufen ueber Huellkurven,
 * die an den Schrittgrenzen auf Null gehen (kein Klick). cp ist die
 * Lage im Akkord (0..1 ueber 4 Schritte), sic der Schritt im Akkord.
 * Rueckgabe in Einheitspegeln (Skalierung je Sender im Block-Render).
 */
static float sfxV2RadioVoice(int station, int chord, int sic, float th, float cp)
{
    static const int subK1[4] = {41, 32, 24, 36};
    static const int toneK1[4][4] = {
        {82, 97, 122, 146},
        {65, 82, 97, 122},
        {61, 73, 92, 97},
        {73, 92, 109, 130}
    };
    static const int subK2[4] = {37, 32, 24, 27};
    static const int toneK2[4][4] = {
        {74, 92, 110, 139},
        {64, 82, 98, 116},
        {61, 73, 92, 122},
        {55, 69, 92, 116}
    };
    static const int subK3[4] = {28, 35, 24, 31};
    static const int toneK3[4][4] = {
        {56, 84, 112, 140},
        {70, 105, 140, 175},
        {48, 72, 96, 120},
        {62, 93, 124, 155}
    };
    static const float toneW1[4] = {0.27f, 0.23f, 0.23f, 0.15f};
    static const float toneW2[4] = {0.16f, 0.14f, 0.14f, 0.10f};
    static const float toneW2s[4] = {0.30f, 0.24f, 0.24f, 0.12f};
    static const float toneW3[4] = {0.24f, 0.20f, 0.20f, 0.14f};
    static const int arpPat3[4] = {0, 2, 1, 3};
    float sf = cp * 4.0f - (float)sic; /* 0..1 innerhalb des Schritts */
    float v = 0.0f;
    int j;
    if (station == 0) {
        /* HESEPE LO-FI: E-Piano-Pad + Sub + weiches Pluck alle 2 Schritte */
        float sk = (float)subK1[chord];
        float env = (0.82f + 0.28f * (1.0f - cp) * (1.0f - cp))
                  * (0.92f + 0.08f * sfxV2Sin(4.0f * th));
        v = 0.30f * sfxV2Sin(sk * th) + 0.14f * sfxV2Sin(2.0f * sk * th);
        for (j = 0; j < 4; j++) {
            float k = (float)toneK1[chord][j];
            v += toneW1[j] * (sfxV2Sin(k * th) + 0.26f * sfxV2Sin(2.0f * k * th));
        }
        v *= env;
        if (sic == 2) {
            float k2 = (float)toneK1[chord][2];
            float e = (1.0f - sf) * (1.0f - sf) * sfxV2Smooth(sf / 0.125f);
            v += 0.20f * e * (sfxV2Sin(2.0f * k2 * th)
                            + 0.30f * sfxV2Sin(4.0f * k2 * th));
        }
        return v;
    }
    if (station == 1) {
        /* BRAMSCHE DORF-FUNK: Oktav-Bass-Puls + harte Akkord-Stabs */
        float sk = (float)subK2[chord];
        float bk = sk * ((sic == 1 || sic == 3) ? 2.0f : 1.0f);
        float bump = sfxV2Sin(3.14159265f * sf);
        float envP = 0.90f + 0.10f * sfxV2Sin(2.0f * th);
        bump *= bump;
        v += 0.52f * bump * (sfxV2Sin(bk * th) + 0.22f * sfxV2Sin(2.0f * bk * th));
        for (j = 0; j < 4; j++) {
            float k = (float)toneK2[chord][j];
            v += toneW2[j] * (sfxV2Sin(k * th) + 0.25f * sfxV2Sin(2.0f * k * th));
        }
        v *= envP;
        if (sic == 1 || sic == 3) {
            float e = sfxV2Smooth(sf / 0.10f) * (1.0f - sf) * (1.0f - sf);
            for (j = 0; j < 4; j++) {
                float k = (float)toneK2[chord][j];
                v += toneW2s[j] * 1.15f * e
                   * (sfxV2Sin(k * th) + 0.35f * sfxV2Sin(3.0f * k * th));
            }
        }
        return v;
    }
    /* NACHTSCHICHT SYNTH: ruhiges Pad + weiches Arpeggio je Schritt */
    {
        float sk = (float)subK3[chord];
        float envP = 0.88f + 0.12f * sfxV2Sin(6.2831853f * cp);
        float ak = (float)toneK3[chord][arpPat3[sic]] * ((sic >= 2) ? 2.0f : 1.0f);
        float bump = sfxV2Sin(3.14159265f * sf);
        float pad = 0.26f * (sfxV2Sin(sk * th) + 0.20f * sfxV2Sin(2.0f * sk * th));
        for (j = 0; j < 4; j++) {
            float k = (float)toneK3[chord][j];
            pad += toneW3[j] * (sfxV2Sin(k * th) + 0.22f * sfxV2Sin(2.0f * k * th));
        }
        v = pad * envP
          + 0.42f * bump * (sfxV2Sin(ak * th) + 0.28f * sfxV2Sin(2.0f * ak * th));
        return v;
    }
}

/*
 * Ein Klang je Aufruf. Siehe Kopf zur Phasen- und Pegelfuehrung.
 * Alle Frequenzen in Hz bei 22050 Hz Abtastrate.
 */
static int renderToneV2(int kind, short *buf, int maxSamples,
                        float *bgPhase, int *bgStep)
{
    const float twoPi = 6.2831853f;
    int n = 0;
    int i;
    if (!buf || maxSamples <= 0) return 0;
    if (!g_sfxV2SinReady) sfxV2InitLut();
    if (kind < 0 || kind > 22) kind = SFX_CLICK;

    /* ---- Bulli-Radio: Sender 1..3 als 8192er-Bloecke (wie SFX_BG) ---- */
    if (kind >= SFX_RADIO1 && kind <= SFX_RADIO3) {
        static const float radioGain[3] = {4000.0f, 3300.0f, 4600.0f};
        static const float radioXf[3] = {0.3926991f, 0.1963495f, 0.7853982f};
        int station = kind - SFX_RADIO1;
        float th = bgPhase ? *bgPhase : 0.0f;
        int step = bgStep ? *bgStep : 0;
        float dTh = twoPi / 8192.0f;
        int pos;
        n = maxSamples;
        if (n > 8192) n = 8192;
        if (!(th >= 0.0f && th < twoPi)) th = 0.0f;
        pos = (int)(th / dTh + 0.5f);
        if (pos < 0 || pos >= 8192) pos = 0;
        for (i = 0; i < n; i++) {
            int s16 = step % 16;
            int chord, sic;
            float thi = (float)pos * dTh;
            float cp, v;
            if (s16 < 0) s16 += 16;
            chord = s16 >> 2;
            sic = s16 & 3;
            cp = ((float)sic + thi / twoPi) * 0.25f;
            v = sfxV2RadioVoice(station, chord, sic, thi, cp);
            if (sic == 0 && thi < radioXf[station]) {
                float w = sfxV2Smooth(thi / radioXf[station]);
                float pv = sfxV2RadioVoice(station, (chord + 3) & 3, sic, thi, cp);
                v = pv + (v - pv) * w;
            }
            buf[i] = sfxV2RadioClamp(v * radioGain[station]);
            pos++;
            if (pos >= 8192) { pos = 0; step++; }
        }
        if (bgPhase) *bgPhase = (float)pos * dTh;
        if (bgStep) *bgStep = step;
        return n;
    }

    /* ---- Hintergrundmusik: 4-Akkord-Lo-Fi-Groove (E-Piano + Sub) ---- */
    if (kind == SFX_BG) {
        float th = bgPhase ? *bgPhase : 0.0f;
        int step = bgStep ? *bgStep : 0;
        float dTh = twoPi / 8192.0f;
        int pos;
        n = maxSamples;
        if (n > 8192) n = 8192;
        if (!(th >= 0.0f && th < twoPi)) th = 0.0f;
        pos = (int)(th / dTh + 0.5f);
        if (pos < 0 || pos >= 8192) pos = 0;
        for (i = 0; i < n; i++) {
            int s16 = step % 16;
            int chord, sic;
            float thi = (float)pos * dTh;
            float cp, env, v;
            if (s16 < 0) s16 += 16;
            chord = s16 >> 2;
            sic = s16 & 3;
            cp = ((float)sic + thi / twoPi) * 0.25f;
            env = 0.74f + 0.34f * (1.0f - cp) * (1.0f - cp);
            v = sfxV2BgChord(chord, thi) * env;
            if (sic == 0) {
                float xf = thi / 0.3926991f;
                if (xf < 1.0f) {
                    float w = sfxV2Smooth(xf);
                    float pv = sfxV2BgChord((chord + 3) & 3, thi) * 0.74f;
                    v = pv + (v - pv) * w;
                }
            }
            buf[i] = sfxV2Clamp(v * 5400.0f);
            pos++;
            if (pos >= 8192) { pos = 0; step++; }
        }
        if (bgPhase) *bgPhase = (float)pos * dTh;
        if (bgStep) *bgStep = step;
        return n;
    }

    /* ---- Motor: warmer 4-Zylinder-Puls, nahtlos wiederholbar ---- */
    if (kind == SFX_ENGINE) {
        float th = bgPhase ? *bgPhase : 0.0f;
        float dTh = twoPi / 8192.0f;
        int pos;
        n = maxSamples;
        if (n > 8192) n = 8192;
        if (!(th >= 0.0f && th < twoPi)) th = 0.0f;
        pos = (int)(th / dTh + 0.5f);
        if (pos < 0 || pos >= 8192) pos = 0;
        for (i = 0; i < n; i++) {
            float thi = (float)pos * dTh;
            float am = 0.84f + 0.16f * sfxV2Sin(4.0f * thi);
            float v = (0.50f * sfxV2Sin(20.0f * thi) + 0.30f * sfxV2Sin(40.0f * thi)
                     + 0.17f * sfxV2Sin(60.0f * thi) + 0.09f * sfxV2Sin(80.0f * thi)
                     + 0.05f * sfxV2Sin(100.0f * thi)) * am;
            buf[i] = sfxV2Clamp(v * 9500.0f);
            pos++;
            if (pos >= 8192) pos = 0;
        }
        if (bgPhase) *bgPhase = (float)pos * dTh;
        return n;
    }

    /* ---- Klick: weicher Bedienungsklick (Tick + Koerper) ---- */
    if (kind == SFX_CLICK) {
        unsigned int seed = 1357911u;
        float p = 0.0f;
        float inc = twoPi * 1318.5f / 22050.0f;
        float aB = 1.0f, aN = 1.0f, lp = 0.0f;
        n = 1985;
        if (n > maxSamples) n = maxSamples;
        if (n > 8192) n = 8192;
        for (i = 0; i < n; i++) {
            float nz = sfxV2Noise(&seed);
            float hp = nz - lp;
            float atk, v;
            lp += 0.50f * (nz - lp);
            aB *= 0.9976f;
            aN *= 0.9935f;
            atk = i < 22 ? (float)i / 22.0f : 1.0f;
            p += inc;
            v = atk * (0.60f * sfxV2Sin(p) * aB + 0.52f * lp * aN
                     + 0.20f * hp * aN) * sfxV2Tail(i, n);
            buf[i] = sfxV2Clamp(v * 15000.0f);
        }
        return n;
    }

    /* ---- Ereignis: heller Zwei-Ton-Glockenhinweis ---- */
    if (kind == SFX_EVENT) {
        float p1 = 0.0f, p2 = 0.0f;
        float i1 = twoPi * 880.0f / 22050.0f;
        float i2 = twoPi * 1318.5f / 22050.0f;
        float a1 = 1.0f, a1p = 1.0f, a2 = 0.0f, a2p = 0.0f;
        n = 7938;
        if (n > maxSamples) n = maxSamples;
        if (n > 8192) n = 8192;
        for (i = 0; i < n; i++) {
            float atk = i < 22 ? (float)i / 22.0f : 1.0f;
            float r2 = 0.0f;
            float v;
            p1 += i1;
            p2 += i2;
            a1 *= 0.99955f;
            a1p *= 0.99915f;
            if (i == 2646) { p2 = 0.0f; a2 = 1.0f; a2p = 1.0f; }
            if (i >= 2646) {
                a2 *= 0.99945f;
                a2p *= 0.99915f;
                r2 = sfxV2Smooth((float)(i - 2646) / 44.0f);
            }
            v = atk * (sfxV2Bell(p1, a1, a1p)
                     + r2 * sfxV2Bell(p2, a2, a2p)) * sfxV2Tail(i, n);
            buf[i] = sfxV2Clamp(v * 12000.0f);
        }
        return n;
    }

    /* ---- Warnung: praegnanter Doppel-Warnpuls (196 Hz) ---- */
    if (kind == SFX_WARN) {
        float p = 0.0f;
        float inc = twoPi * 196.0f / 22050.0f;
        n = 7938;
        if (n > maxSamples) n = maxSamples;
        if (n > 8192) n = 8192;
        for (i = 0; i < n; i++) {
            float g = 0.0f;
            float v;
            p += inc;
            if (i < 2867) {
                g = sfxV2Smooth((float)i / 132.0f)
                  * sfxV2Smooth((float)(2867 - i) / 132.0f);
            } else if (i >= 4195) {
                g = sfxV2Smooth((float)(i - 4195) / 132.0f);
            }
            v = g * (0.62f * sfxV2Sin(p) + 0.26f * sfxV2Sin(2.0f * p)
                   + 0.12f * sfxV2Sin(3.0f * p)) * sfxV2Tail(i, n);
            buf[i] = sfxV2Clamp(v * 16500.0f);
        }
        return n;
    }

    /* ---- Telefon: kurzer Doppel-Piep (Fallback-Kind 4) ---- */
    if (kind == SFX_PHONE) {
        float p = 0.0f;
        float inc = twoPi * 1046.5f / 22050.0f;
        n = 5292;
        if (n > maxSamples) n = maxSamples;
        if (n > 8192) n = 8192;
        for (i = 0; i < n; i++) {
            float g = 0.0f;
            float v;
            p += inc;
            if (i < 1985) {
                g = sfxV2Smooth((float)i / 110.0f)
                  * sfxV2Smooth((float)(1985 - i) / 110.0f);
            } else if (i >= 2646) {
                g = sfxV2Smooth((float)(i - 2646) / 110.0f);
            }
            v = g * (0.77f * sfxV2Sin(p) + 0.23f * sfxV2Sin(2.0f * p))
              * sfxV2Tail(i, n);
            buf[i] = sfxV2Clamp(v * 13000.0f);
        }
        return n;
    }

    /* ---- Schritt: gefilterter Noise-Burst + tiefer Schuh-Thump ---- */
    if (kind == SFX_STEP || kind == SFX_STEP_IN) {
        int alt = 0;
        float fTh, fBd;
        unsigned int seed;
        float pTh = 0.0f, pBd = 0.0f;
        float aTh = 1.0f, aBd = 1.0f, aN = 1.0f, lp = 0.0f;
        float iTh, iBd;
        if (bgStep) {
            alt = (*bgStep % 2 != 0) ? 1 : 0;
            *bgStep = *bgStep + 1;
        }
        fTh = alt ? 98.0f : 90.0f;
        fBd = alt ? 196.0f : 180.0f;
        seed = alt ? 246813579u : 135792468u;
        if (kind == SFX_STEP_IN) { fTh = 150.0f; fBd = 300.0f; seed = 975318642u; }
        iTh = twoPi * fTh / 22050.0f;
        iBd = twoPi * fBd / 22050.0f;
        n = (kind == SFX_STEP_IN) ? 2646 : 3528;
        if (n > maxSamples) n = maxSamples;
        if (n > 8192) n = 8192;
        for (i = 0; i < n; i++) {
            float nz = sfxV2Noise(&seed);
            float atk = i < 44 ? (float)i / 44.0f : 1.0f;
            float v;
            lp += 0.38f * (nz - lp);
            aTh *= 0.9977f;
            aBd *= 0.9962f;
            aN *= 0.9948f;
            pTh += iTh;
            pBd += iBd;
            v = atk * (0.72f * sfxV2Sin(pTh) * aTh + 0.34f * sfxV2Sin(pBd) * aBd
                     + 0.58f * lp * aN) * sfxV2Tail(i, n);
            buf[i] = sfxV2Clamp(v * 15500.0f);
        }
        return n;
    }

    /* ---- Kasse: Schubladen-Klick + metallischer Doppel-Bell ---- */
    if (kind == SFX_CASH) {
        unsigned int seed = 777001u;
        float pB1 = 0.0f, pB2 = 0.0f, pTh = 0.0f;
        float iB1 = twoPi * 1567.98f / 22050.0f;
        float iB2 = twoPi * 2093.0f / 22050.0f;
        float iTh = twoPi * 150.0f / 22050.0f;
        float aB1 = 1.0f, aB1p = 1.0f, aB2 = 1.0f, aB2p = 1.0f;
        float aTh = 1.0f, aCk = 1.0f, lp = 0.0f;
        n = 7497;
        if (n > maxSamples) n = maxSamples;
        if (n > 8192) n = 8192;
        for (i = 0; i < n; i++) {
            float nz = sfxV2Noise(&seed);
            float hp = nz - lp;
            float atkC = i < 8 ? (float)i / 8.0f : 1.0f;
            float atkT = i < 22 ? (float)i / 22.0f : 1.0f;
            float b1 = 0.0f, b2 = 0.0f;
            float v;
            lp += 0.50f * (nz - lp);
            aCk *= 0.990f;
            aTh *= 0.9972f;
            pTh += iTh;
            if (i == 221) pB1 = 0.0f;
            pB1 += iB1;
            if (i >= 221) {
                aB1 *= 0.99955f;
                aB1p *= 0.99910f;
                b1 = sfxV2Smooth((float)(i - 221) / 22.0f)
                   * sfxV2Bell(pB1, aB1, aB1p);
            }
            if (i == 1985) pB2 = 0.0f;
            pB2 += iB2;
            if (i >= 1985) {
                aB2 *= 0.99955f;
                aB2p *= 0.99910f;
                b2 = sfxV2Smooth((float)(i - 1985) / 22.0f)
                   * sfxV2Bell(pB2, aB2, aB2p);
            }
            v = (atkC * 0.34f * hp * aCk + atkT * 0.40f * sfxV2Sin(pTh) * aTh
               + 0.62f * (b1 + b2)) * sfxV2Tail(i, n);
            buf[i] = sfxV2Clamp(v * 13200.0f);
        }
        return n;
    }

    /* ---- Upgrade: 4-Ton-Arpeggio C5-E5-G5-C6 + Fanfaren-Akkord ---- */
    if (kind == SFX_UPGRADE) {
        float fr[4] = {523.25f, 659.25f, 783.99f, 1046.50f};
        int st[4] = {0, 1764, 3528, 5292};
        float ph[4] = {0.0f, 0.0f, 0.0f, 0.0f};
        float ic[4];
        float am[4] = {1.0f, 1.0f, 1.0f, 1.0f};
        float aPad = 0.0f;
        int j;
        for (j = 0; j < 4; j++) ic[j] = twoPi * fr[j] / 22050.0f;
        n = 7938;
        if (n > maxSamples) n = maxSamples;
        if (n > 8192) n = 8192;
        for (i = 0; i < n; i++) {
            float v = 0.0f;
            for (j = 0; j < 4; j++) {
                if (i == st[j]) { ph[j] = 0.0f; am[j] = 1.0f; }
                ph[j] += ic[j];
                if (i >= st[j]) {
                    float ra, w;
                    am[j] *= (j == 3) ? 0.99975f : 0.99925f;
                    ra = sfxV2Smooth((float)(i - st[j]) / 66.0f);
                    w = (j == 3) ? 0.62f : 0.55f;
                    v += ra * w * am[j]
                       * (sfxV2Sin(ph[j]) + 0.35f * sfxV2Sin(2.0f * ph[j])
                        + 0.12f * sfxV2Sin(3.0f * ph[j]));
                }
            }
            if (i == 5292) aPad = 1.0f;
            if (i >= 5292) {
                float rp;
                aPad *= 0.99985f;
                rp = sfxV2Smooth((float)(i - 5292) / 220.0f);
                v += rp * aPad * 0.13f
                   * (sfxV2Sin(ph[0]) + sfxV2Sin(ph[1]) + sfxV2Sin(ph[2])
                    + 1.4f * sfxV2Sin(ph[3]));
            }
            v *= sfxV2Tail(i, n);
            buf[i] = sfxV2Clamp(v * 13500.0f);
        }
        return n;
    }

    /* ---- Hupe: Zweiton 410 Hz + 515 Hz, saegezahnnahe Obertoene ---- */
    if (kind == SFX_HORN) {
        float p1 = 0.0f, p2 = 0.0f, pA = 0.0f;
        float i1 = twoPi * 410.0f / 22050.0f;
        float i2 = twoPi * 515.0f / 22050.0f;
        float iA = twoPi * 5.0f / 22050.0f;
        n = 8192;
        if (n > maxSamples) n = maxSamples;
        if (n > 8192) n = 8192;
        for (i = 0; i < n; i++) {
            float e, am, v;
            p1 += i1;
            p2 += i2;
            pA += iA;
            if (i < 330) e = sfxV2Smooth((float)i / 330.0f);
            else if (i >= n - 992) e = sfxV2Smooth((float)(n - 1 - i) / 992.0f);
            else e = 1.0f;
            am = 0.93f + 0.07f * sfxV2Sin(pA);
            v = e * am * (sfxV2HornTone(p1) + sfxV2HornTone(p2))
              * sfxV2Tail(i, n);
            buf[i] = sfxV2Clamp(v * 8200.0f);
        }
        return n;
    }

    /* ---- Stempel: tiefer Druckschlag + Papier-Rascheln ---- */
    if (kind == SFX_STAMP) {
        unsigned int seed = 424243u;
        float pTh = 0.0f, glide = 1.0f;
        float aTh = 1.0f, aPap = 1.0f, aClk = 1.0f;
        float lp1 = 0.0f, lp2 = 0.0f;
        n = 6174;
        if (n > maxSamples) n = maxSamples;
        if (n > 8192) n = 8192;
        for (i = 0; i < n; i++) {
            float nz = sfxV2Noise(&seed);
            float hp = nz - lp2;
            float atk = i < 30 ? (float)i / 30.0f : 1.0f;
            float f, v;
            lp2 += 0.85f * (nz - lp2);
            lp1 += 0.45f * (nz - lp1);
            f = 62.0f + 68.0f * glide;
            glide *= 0.99925f;
            pTh += twoPi * f / 22050.0f;
            aTh *= 0.9989f;
            aPap *= 0.9970f;
            aClk *= 0.984f;
            v = atk * (0.68f * sfxV2Sin(pTh) * aTh + 0.48f * lp1 * aPap
                     + 0.38f * hp * aClk) * sfxV2Tail(i, n);
            buf[i] = sfxV2Clamp(v * 16500.0f);
        }
        return n;
    }

    /* ---- Sirene: Hi-Lo-Sweep 700/950 Hz mit weichen Uebergaengen ---- */
    if (kind == SFX_SIREN) {
        float p = 0.0f;
        n = 7938;
        if (n > maxSamples) n = maxSamples;
        if (n > 8192) n = 8192;
        for (i = 0; i < n; i++) {
            int seg = i / 1985;
            int rem = i - seg * 1985;
            float f0 = (seg % 2 == 0) ? 700.0f : 950.0f;
            float f1 = (seg % 2 == 0) ? 950.0f : 700.0f;
            float f = f0;
            float e, v;
            if (seg < 3 && rem > 1324) {
                f = f0 + (f1 - f0) * sfxV2Smooth((float)(rem - 1324) / 661.0f);
            }
            p += twoPi * f / 22050.0f;
            if (i < 220) e = sfxV2Smooth((float)i / 220.0f);
            else if (i >= n - 441) e = sfxV2Smooth((float)(n - 1 - i) / 441.0f);
            else e = 1.0f;
            v = e * (sfxV2Sin(p) + 0.20f * sfxV2Sin(3.0f * p)) * sfxV2Tail(i, n);
            buf[i] = sfxV2Clamp(v * 13500.0f);
        }
        return n;
    }

    /* ---- Tuer: Verriegelungsklick + Karosserie-Thunk + Nachklick ---- */
    if (kind == SFX_DOOR) {
        unsigned int seed = 909090u;
        float pTk = 0.0f, pTk2 = 0.0f, pTh = 0.0f;
        float iTk = twoPi * 2100.0f / 22050.0f;
        float iTk2 = twoPi * 1900.0f / 22050.0f;
        float iTh = twoPi * 135.0f / 22050.0f;
        float aC1 = 1.0f, aTk = 1.0f, aTh = 1.0f, aC2 = 0.0f;
        float lp2 = 0.0f;
        n = 4851;
        if (n > maxSamples) n = maxSamples;
        if (n > 8192) n = 8192;
        for (i = 0; i < n; i++) {
            float nz = sfxV2Noise(&seed);
            float hp = nz - lp2;
            float atk = i < 22 ? (float)i / 22.0f : 1.0f;
            float r2 = 0.0f;
            float v;
            lp2 += 0.80f * (nz - lp2);
            if (i == 1433) { pTk2 = 0.0f; aC2 = 1.0f; }
            pTk += iTk;
            pTk2 += iTk2;
            pTh += iTh;
            aC1 *= 0.981f;
            aTk *= 0.990f;
            aTh *= 0.9964f;
            if (i >= 1433) {
                aC2 *= 0.981f;
                r2 = sfxV2Smooth((float)(i - 1433) / 22.0f);
            }
            v = atk * (0.50f * hp * aC1 + 0.34f * sfxV2Sin(pTk) * aTk
                     + 0.62f * sfxV2Sin(pTh) * aTh)
              + r2 * (0.50f * hp * aC2 + 0.28f * sfxV2Sin(pTk2) * aC2);
            v *= sfxV2Tail(i, n);
            buf[i] = sfxV2Clamp(v * 16000.0f);
        }
        return n;
    }

    /* ---- Schuss: Knall (Hochpass-Rauschen) + Muendungsdruck + Thump ---- */
    if (kind == SFX_SHOT) {
        unsigned int seed = 424242u;
        float pTh = 0.0f;
        float aC = 1.0f, aTh = 1.0f, aB = 1.0f;
        float lpS = 0.0f, lpB = 0.0f;
        n = 6615;
        if (n > maxSamples) n = maxSamples;
        if (n > 8192) n = 8192;
        for (i = 0; i < n; i++) {
            float nz = sfxV2Noise(&seed);
            float atk = i < 6 ? (float)i / 6.0f : 1.0f;
            float fTh = 55.0f + 110.0f * (float)exp(-(float)i / 2600.0f);
            float hp = nz - lpS;
            float v;
            lpS += 0.06f * (nz - lpS);
            lpB += 0.30f * (nz - lpB);
            pTh += twoPi * fTh / 22050.0f;
            aC *= 0.9973f;
            aTh *= 0.9991f;
            aB *= 0.9989f;
            v = atk * (1.05f * hp * aC + 0.80f * sfxV2Sin(pTh) * aTh
                     + 0.55f * lpB * aB);
            v *= sfxV2Tail(i, n);
            buf[i] = sfxV2Clamp(v * 15000.0f);
        }
        return n;
    }

    /* ---- Tuer-Whoosh: weicher Luftzug mit gleitendem Bandpass ---- */
    if (kind == SFX_DOORWHOOSH) {
        unsigned int seed = 13579u;
        float pSw = 0.0f;
        float lpA = 0.0f, lpB = 0.0f;
        n = 8192;
        if (n > maxSamples) n = maxSamples;
        if (n > 8192) n = 8192;
        for (i = 0; i < n; i++) {
            float nz = sfxV2Noise(&seed);
            float env = sfxV2Smooth((float)i / 900.0f)
                      * sfxV2Smooth((float)(n - 1 - i) / 1400.0f);
            float fSw = 180.0f + 260.0f * sfxV2Smooth((float)i / 4096.0f);
            float bp, v;
            lpA += 0.22f * (nz - lpA);
            lpB += 0.03f * (nz - lpB);
            bp = lpA - lpB;
            pSw += twoPi * fSw / 22050.0f;
            v = env * (1.35f * bp + 0.20f * sfxV2Sin(pSw)) * sfxV2Tail(i, n);
            buf[i] = sfxV2Clamp(v * 15000.0f);
        }
        return n;
    }

    /* ---- Schrubben: wiederholte Buesten-Striche (7 Hz) + Druck ---- */
    if (kind == SFX_SCRUB) {
        unsigned int seed = 24680u;
        float pTh = 0.0f;
        float aN = 1.0f, aTh = 1.0f, lp = 0.0f;
        n = 7938;
        if (n > maxSamples) n = maxSamples;
        if (n > 8192) n = 8192;
        for (i = 0; i < n; i++) {
            float nz = sfxV2Noise(&seed);
            float g = fabsf(sfxV2Sin(twoPi * (float)i / 3150.0f));
            float atk = i < 22 ? (float)i / 22.0f : 1.0f;
            float v;
            lp += 0.60f * (nz - lp);
            aN *= 0.9993f;
            aTh *= 0.9990f;
            pTh += twoPi * 95.0f / 22050.0f;
            v = atk * g * (0.85f * lp * aN + 0.38f * sfxV2Sin(pTh) * aTh)
              * sfxV2Tail(i, n);
            buf[i] = sfxV2Clamp(v * 14000.0f);
        }
        return n;
    }

    /* ---- Schraubenschluessel: Ratschen-Klicks + Metallring ---- */
    if (kind == SFX_WRENCH) {
        unsigned int seed = 11235u;
        float pR = 0.0f;
        float aC = 1.0f, aR = 1.0f, lp = 0.0f;
        float iR = twoPi * 2793.0f / 22050.0f;
        n = 6615;
        if (n > maxSamples) n = maxSamples;
        if (n > 8192) n = 8192;
        for (i = 0; i < n; i++) {
            float nz = sfxV2Noise(&seed);
            float hp = nz - lp;
            float atk = i < 12 ? (float)i / 12.0f : 1.0f;
            float v;
            lp += 0.55f * (nz - lp);
            if (i % 882 == 0) { aC = 1.0f; pR = 0.0f; aR = 1.0f; }
            aC *= 0.93f;
            aR *= 0.9993f;
            pR += iR;
            v = atk * (0.90f * hp * aC + 0.45f * sfxV2Sin(pR) * aR
                     + 0.12f * lp) * sfxV2Tail(i, n);
            buf[i] = sfxV2Clamp(v * 13500.0f);
        }
        return n;
    }

    /* ---- Schaelen/Ruehren: Messerstriche mit fallender Klinge ---- */
    if (kind == SFX_PEEL) {
        unsigned int seed = 97531u;
        float pKn = 0.0f;
        float lp = 0.0f;
        n = 6174;
        if (n > maxSamples) n = maxSamples;
        if (n > 8192) n = 8192;
        for (i = 0; i < n; i++) {
            float nz = sfxV2Noise(&seed);
            int seg = i / 2205;
            int rem = i - seg * 2205;
            float g = fabsf(sfxV2Sin(3.14159265f * (float)rem / 2205.0f));
            float fKn = 340.0f - 160.0f * ((float)rem / 2205.0f);
            float atk = i < 22 ? (float)i / 22.0f : 1.0f;
            float v;
            lp += 0.75f * (nz - lp);
            pKn += twoPi * fKn / 22050.0f;
            v = atk * g * (0.80f * lp + 0.28f * sfxV2Sin(pKn)) * sfxV2Tail(i, n);
            buf[i] = sfxV2Clamp(v * 13500.0f);
        }
        return n;
    }

    return 0;
}

#endif /* AUDIO_SFX_V2_H */




