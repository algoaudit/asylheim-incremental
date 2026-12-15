// Horizon atmosphere for the 450 m Bramsche-Hesepe view (PS2 EE, C++98).
// Self-contained: zero heap, no STL, pure math on stack values.
// Solves the hard colour edge at the horizon: the horizon RGB in the
// state is exactly the distance-fog colour, so far houses and trees
// blend into the horizon seamlessly at every hour and weather.
//
// Day curve: 6 smoothstep-interpolated support points
//   00:00 deep moon night    05:30 dawn           08:30 clear morning
//   13:00 sunny noon         18:30 golden sunset  21:30 blue hour
// wrapping back to 00:00, so hour 0 and hour 24 are identical (cyclic).
// Key colours follow the DayKey values in main_ps2.cpp (horR/G/B,
// dayAmb, daySunI, glow), weather dims/cools like kDim/kCool/kGlow there.
//
// Dynamic fog by weatherState (0 clear, 1 cloudy, 2 rain):
//   clear  240..450 m (full view to kFarZ)   cloudy 195..390 m
//   rain   140..300 m (moody haze, never below 140 m)
#ifndef GTA_HORIZON_ATMOSPHERE_H
#define GTA_HORIZON_ATMOSPHERE_H

#include <math.h>

#define GTA_ATMOS_SKY_BANDS 32
#define GTA_ATMOS_FOG_MIN 140.0f
#define GTA_ATMOS_FAR_MAX 450.0f
#define GTA_ATMOS_FOG_MAX_BLEND 0.95f

struct GtaAtmosState {
    int zenR, zenG, zenB;       // sky zenith colour
    int horR, horG, horB;       // horizon colour == distance fog colour
    int sunR, sunG, sunB;       // sun (at night: moon) colour
    float lightR, lightG, lightB; // directional light tint (dayLightR/G/B)
    float amb;                  // ambient light (dayAmb)
    float sunI;                 // sun intensity (daySunI)
    float fogStart;             // fog begins here (metres)
    float fogEnd;               // fog colour reached here (metres, <= 450)
    float nightGlow;            // 0..1 window/lantern glow (glowAmt)
    float warm;                 // 0..1 golden-hour warmth of the phase
};

static float atmosClampf(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}
static int atmosClampi(int v, int lo, int hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}
static float atmosLerpF(float a, float b, float t) { return a + (b - a) * t; }
static int atmosLerpI(int a, int b, float t) {
    return (int)((float)a + (float)(b - a) * t + 0.5f);
}
static float atmosSmooth(float t) { return t * t * (3.0f - 2.0f * t); }

struct GtaAtmosKey {
    float h;
    int zenR, zenG, zenB;
    int horR, horG, horB;
    int sunR, sunG, sunB;
    float amb, sunI, glow, warm, night;
};
static const GtaAtmosKey kAtmosKeys[6] = {
    /* 00:00 deep moon night */ { 0.0f,
        8, 12, 28, 18, 24, 44, 120, 140, 180, 0.34f, 0.04f, 1.00f, 0.00f, 1.00f },
    /* 05:30 dawn */ { 5.5f,
        35, 55, 95, 205, 150, 105, 255, 175, 105, 0.42f, 0.32f, 0.75f, 0.60f, 0.35f },
    /* 08:30 clear morning */ { 8.5f,
        60, 115, 205, 176, 205, 226, 255, 245, 210, 0.62f, 1.00f, 0.00f, 0.00f, 0.00f },
    /* 13:00 sunny noon */ { 13.0f,
        55, 110, 210, 185, 212, 230, 255, 248, 215, 0.65f, 1.08f, 0.00f, 0.00f, 0.00f },
    /* 18:30 golden sunset over Bramsche-Hesepe */ { 18.5f,
        45, 70, 140, 250, 130, 60, 255, 150, 70, 0.48f, 0.75f, 0.45f, 1.00f, 0.05f },
    /* 21:30 blue hour */ { 21.5f,
        12, 18, 42, 70, 55, 75, 180, 130, 110, 0.36f, 0.10f, 0.95f, 0.15f, 0.65f }
};

// Pure atmosphere for one hour (0..24, wraps cyclically) and weather
// (0 clear, 1 cloudy, 2 rain; anything else counts as clear).
// Writes the full state to *out; a NULL out is a no-op.
static void atmosEval(float hour24, int weatherState, GtaAtmosState *out) {
    if (out == NULL) return;
    float h = hour24;
    if (h != h) h = 12.0f; // NaN guard: fall back to noon
    while (h < 0.0f) h += 24.0f;
    while (h >= 24.0f) h -= 24.0f; // hour 24 == hour 0, bit-exact

    int i = 5;
    int j;
    for (j = 0; j < 6; j++) {
        if (h >= kAtmosKeys[j].h) i = j;
    }
    j = (i + 1) % 6;
    float h0 = kAtmosKeys[i].h;
    float h1 = kAtmosKeys[j].h;
    if (j == 0) h1 = 24.0f; // wrap segment 21:30 -> 24:00 (= key 0)
    float span = h1 - h0;
    float t = span > 0.001f ? (h - h0) / span : 0.0f;
    t = atmosSmooth(atmosClampf(t, 0.0f, 1.0f));

    const GtaAtmosKey *a = &kAtmosKeys[i];
    const GtaAtmosKey *b = &kAtmosKeys[j];
    out->zenR = atmosLerpI(a->zenR, b->zenR, t);
    out->zenG = atmosLerpI(a->zenG, b->zenG, t);
    out->zenB = atmosLerpI(a->zenB, b->zenB, t);
    out->horR = atmosLerpI(a->horR, b->horR, t);
    out->horG = atmosLerpI(a->horG, b->horG, t);
    out->horB = atmosLerpI(a->horB, b->horB, t);
    out->sunR = atmosLerpI(a->sunR, b->sunR, t);
    out->sunG = atmosLerpI(a->sunG, b->sunG, t);
    out->sunB = atmosLerpI(a->sunB, b->sunB, t);
    float amb = atmosLerpF(a->amb, b->amb, t);
    float sunI = atmosLerpF(a->sunI, b->sunI, t);
    float glow = atmosLerpF(a->glow, b->glow, t);
    float warm = atmosLerpF(a->warm, b->warm, t);
    float night = atmosLerpF(a->night, b->night, t);

    // Light tint per channel: sun colour, golden warmth, night blue
    // (same recipe as updateDayLighting in main_ps2.cpp).
    float lightR = 0.86f + 0.26f * ((float)out->sunR / 255.0f)
                 + warm * 0.28f - night * 0.10f;
    float lightG = 0.86f + 0.20f * ((float)out->sunG / 255.0f)
                 - warm * 0.04f + night * 0.04f;
    float lightB = 0.84f + 0.22f * ((float)out->sunB / 255.0f)
                 - warm * 0.30f + night * 0.18f;
    lightR = atmosClampf(lightR, 0.30f, 1.30f);
    lightG = atmosClampf(lightG, 0.30f, 1.30f);
    lightB = atmosClampf(lightB, 0.30f, 1.30f);

    // Weather modulation (kDim/kCool/kGlow of main_ps2.cpp):
    // cloudy and rain cool and grey the sky, dim the light, pull the
    // fog closer and let windows/lanterns glow a little earlier.
    float dim = 1.0f, cool = 0.0f, glowAdd = 0.0f;
    float fogStart = 240.0f, fogEnd = 450.0f;
    if (weatherState == 1) {
        dim = 0.88f; cool = 0.5f; glowAdd = 0.15f;
        fogStart = 195.0f; fogEnd = 390.0f;
    } else if (weatherState == 2) {
        dim = 0.70f; cool = 1.0f; glowAdd = 0.40f;
        fogStart = GTA_ATMOS_FOG_MIN; fogEnd = 300.0f;
    }
    if (cool > 0.001f) {
        float hm = ((float)out->horR + (float)out->horG
                  + (float)out->horB) / 3.0f;
        float cw = cool * 0.55f;
        out->horR = atmosClampi((int)((float)out->horR
            + (hm * 0.92f - (float)out->horR) * cw + 0.5f), 0, 255);
        out->horG = atmosClampi((int)((float)out->horG
            + (hm * 0.97f - (float)out->horG) * cw + 0.5f), 0, 255);
        out->horB = atmosClampi((int)((float)out->horB
            + (hm * 1.04f - (float)out->horB) * cw + 0.5f), 0, 255);
        float zw = cool * 0.45f;
        out->zenR = atmosClampi((int)((float)out->zenR
            + (hm * 0.55f - (float)out->zenR) * zw + 0.5f), 0, 255);
        out->zenG = atmosClampi((int)((float)out->zenG
            + (hm * 0.62f - (float)out->zenG) * zw + 0.5f), 0, 255);
        out->zenB = atmosClampi((int)((float)out->zenB
            + (hm * 0.72f - (float)out->zenB) * zw + 0.5f), 0, 255);
    }
    lightR = atmosClampf(lightR * dim, 0.22f, 1.30f);
    lightG = atmosClampf(lightG * dim, 0.22f, 1.30f);
    lightB = atmosClampf(lightB * dim, 0.22f, 1.30f);
    sunI *= 1.0f - cool * 0.55f;
    amb = atmosClampf(amb * dim + cool * 0.05f, 0.05f, 1.20f);

    out->lightR = lightR;
    out->lightG = lightG;
    out->lightB = lightB;
    out->amb = amb;
    out->sunI = atmosClampf(sunI, 0.0f, 1.30f);
    out->fogStart = fogStart;
    out->fogEnd = fogEnd;
    out->nightGlow = atmosClampf(glow + glowAdd, 0.0f, 1.0f);
    out->warm = atmosClampf(warm, 0.0f, 1.0f);
}

// Soft sky-band colour for elevation elev01 (0 horizon .. 1 zenith),
// meant to be sampled per band (GTA_ATMOS_SKY_BANDS bands). Elevation 0
// returns the horizon/fog colour exactly and elevation 1 the zenith
// exactly, so the lowest band meets the fog without a hard edge. In
// golden hour a warm band glows just above the horizon (zero at the
// horizon itself, peaking in the lowest third, gone at the zenith).
static void atmosSkyBandRgb(const GtaAtmosState *a, float elev01,
                            unsigned char *r, unsigned char *g,
                            unsigned char *b) {
    if (r == NULL || g == NULL || b == NULL) return;
    if (a == NULL) { *r = 0; *g = 0; *b = 0; return; }
    float e = elev01;
    if (e != e) e = 0.0f; // NaN guard: horizon
    e = atmosClampf(e, 0.0f, 1.0f);
    float t = atmosSmooth(e);
    float fr = atmosLerpF((float)a->horR, (float)a->zenR, t);
    float fg = atmosLerpF((float)a->horG, (float)a->zenG, t);
    float fb = atmosLerpF((float)a->horB, (float)a->zenB, t);
    float warmAmt = atmosClampf(a->warm, 0.0f, 1.0f);
    if (warmAmt > 0.001f && e > 0.0f && e < 1.0f) {
        float bump = sinf(e * 2.6f) * (1.0f - e) * (1.0f - e);
        float k = atmosClampf(bump, 0.0f, 1.0f) * warmAmt * 0.45f;
        fr += ((float)a->sunR - fr) * k;
        fg += ((float)a->sunG - fg) * k;
        fb += ((float)a->sunB - fb) * k;
    }
    *r = (unsigned char)atmosClampi((int)(fr + 0.5f), 0, 255);
    *g = (unsigned char)atmosClampi((int)(fg + 0.5f), 0, 255);
    *b = (unsigned char)atmosClampi((int)(fb + 0.5f), 0, 255);
}

// Linear distance-fog blend 0..0.95 for a depth in metres, using the
// state's dynamic range (mirrors fogFactor/kFogMax in main_ps2.cpp).
static float atmosFogFactor(const GtaAtmosState *a, float depth) {
    if (a == NULL) return 0.0f;
    if (!(depth == depth)) return 0.0f; // NaN depth: no fog, no NaN out
    if (depth <= a->fogStart) return 0.0f;
    float span = a->fogEnd - a->fogStart;
    if (span < 0.001f) return GTA_ATMOS_FOG_MAX_BLEND;
    float f = (depth - a->fogStart) / span * GTA_ATMOS_FOG_MAX_BLEND;
    return atmosClampf(f, 0.0f, GTA_ATMOS_FOG_MAX_BLEND);
}

#endif
