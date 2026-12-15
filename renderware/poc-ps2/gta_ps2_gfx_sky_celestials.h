// PS2 graphics pillar 8: glowing sun/moon sky arc (C++98, EE-safe).
// Self-contained: zero heap, zero STL, zero world boxes, zero wall
// columns, no runtime trig calls (64-entry sine LUT with linear
// interpolation). Drawing goes through one callback sink.
// Budget: at most 20 screen quads per frame, every quad strictly
// inside 0..640 by 0..220 (sun layers 0..210, night layers 8..195).
//
// Existing sky content stays untouched: the 32-band gradient, the
// sun/moon discs in emitSky and the sky-arc layer in gta_sky_fx.h
// draw their discs exactly as before. This header adds ONLY soft
// glow quads around those existing bodies, centred on the same sun
// arc (06:30..19:30, east through south to west) and the same fixed
// moon direction, so no second sun or moon appears:
//   day   05:30..20:30 : 3-layer sun glow (wide gold halo, mid
//                        sunshine, bright core); warm deep orange
//                        gold near sunrise/sunset, pale sun-white
//                        gold at midday.
//   night 20:00..06:00 : cool silver moon halo (2 quads) plus 14
//                        deterministic stars with individual soft
//                        twinkle driven by animTime through the LUT.
// Overlap windows (20:00..20:30, 05:30..06:00) emit both layers;
// the hard cap of 20 quads always holds (3 + 2 + 14 = 19 max).
// Centres are clamped into the sky band when the look direction
// points at a body near the zenith or the screen edge, so the glow
// spills into the visible sky instead of falling out of frame.
// Projection uses the host convention: fwd from yaw/pitch, right =
// (sin yaw, -cos yaw, 0), up = right cross fwd, focal 415 px,
// screen centre 320/224 -- identical to gta_sky_fx.h.
#ifndef GTA_PS2_GFX_SKY_CELESTIALS_H
#define GTA_PS2_GFX_SKY_CELESTIALS_H

#include <stddef.h>
#include <math.h>

#define CEL_LUT_COUNT 64
#define CEL_MAX_QUADS 20
#define CEL_STAR_COUNT 14
#define CEL_SCREEN_W 640.0f
#define CEL_SKY_BOTTOM 220.0f
#define CEL_FOCAL 415.0f
#define CEL_PI 3.14159265f
#define CEL_TAU 6.2831853f

// Quad sink: x/y = top-left corner, w/h = size in pixels (640x448
// screen space, but this layer only emits inside the sky band).
typedef void (*CelQuadFn)(void *ctx, float x, float y, float w, float h,
                          int r, int g, int b, int a);

static const float celSinLut[CEL_LUT_COUNT] = {
    0.000000f, 0.098017f, 0.195090f, 0.290285f, 0.382683f, 0.471397f, 0.555570f, 0.634393f,
    0.707107f, 0.773010f, 0.831470f, 0.881921f, 0.923880f, 0.956940f, 0.980785f, 0.995185f,
    1.000000f, 0.995185f, 0.980785f, 0.956940f, 0.923880f, 0.881921f, 0.831470f, 0.773010f,
    0.707107f, 0.634393f, 0.555570f, 0.471397f, 0.382683f, 0.290285f, 0.195090f, 0.098017f,
    0.000000f, -0.098017f, -0.195090f, -0.290285f, -0.382683f, -0.471397f, -0.555570f, -0.634393f,
    -0.707107f, -0.773010f, -0.831470f, -0.881921f, -0.923880f, -0.956940f, -0.980785f, -0.995185f,
    -1.000000f, -0.995185f, -0.980785f, -0.956940f, -0.923880f, -0.881921f, -0.831470f, -0.773010f,
    -0.707107f, -0.634393f, -0.555570f, -0.471397f, -0.382683f, -0.290285f, -0.195090f, -0.098017f
};

static inline float celClampf(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}
static inline int celClampi(int v, int lo, int hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}
static inline int celMixI(int a, int b, float t) {
    return celClampi((int)((float)a + ((float)b - (float)a) * t + 0.5f), 0, 255);
}
static inline float celFinite(float v, float fallback) {
    return v == v ? v : fallback; // NaN guard
}
// Sine from the 64-entry LUT (linear interpolation), any phase.
static inline float celSinVal(float phase) {
    float u = phase * (float)CEL_LUT_COUNT / CEL_TAU;
    u = celFinite(u, 0.0f);
    if (u > 1048576.0f) u = 1048576.0f;
    if (u < -1048576.0f) u = -1048576.0f;
    float whole = (float)(int)(u / (float)CEL_LUT_COUNT) * (float)CEL_LUT_COUNT;
    float f = u - whole;
    if (f < 0.0f) f += (float)CEL_LUT_COUNT;
    int i0 = (int)f;
    float fr = f - (float)i0;
    int i1 = i0 + 1;
    if (i1 >= CEL_LUT_COUNT) i1 = 0;
    if (i0 >= CEL_LUT_COUNT) i0 = CEL_LUT_COUNT - 1;
    float a = celSinLut[i0];
    float b = celSinLut[i1];
    return a + (b - a) * fr;
}
static inline float celCosLut(float phase) {
    return celSinVal(phase + CEL_PI * 0.5f);
}

struct CelEmitState {
    CelQuadFn fn;
    void *ctx;
    int count;
};
// Clip every quad to 0..640 by [yLo..yHi] and emit; empty or
// beyond-cap rects are skipped without counting.
static inline void celEmitClip(CelEmitState *st, float x, float y, float w, float h,
                        float yLo, float yHi, int r, int g, int b, int a) {
    float x0, y0, x1, y1;
    if (st->count >= CEL_MAX_QUADS || st->fn == NULL) return;
    x = celFinite(x, -1000.0f); y = celFinite(y, -1000.0f);
    w = celFinite(w, 0.0f); h = celFinite(h, 0.0f);
    x0 = x < 0.0f ? 0.0f : x;
    y0 = y < yLo ? yLo : y;
    x1 = x + w > CEL_SCREEN_W ? CEL_SCREEN_W : x + w;
    y1 = y + h > yHi ? yHi : y + h;
    if (x1 <= x0 || y1 <= y0) return;
    st->fn(st->ctx, x0, y0, x1 - x0, y1 - y0,
           celClampi(r, 0, 255), celClampi(g, 0, 255),
           celClampi(b, 0, 255), celClampi(a, 0, 255));
    st->count++;
}
// Project a world direction through the yaw/pitch basis. Returns 1
// when the direction is in front of the camera (vz > 0.05).
static inline int celProject(const float dir[3], const float fwd[3],
                      const float right[3], const float up[3],
                      float *sx, float *sy) {
    float vx = dir[0] * right[0] + dir[1] * right[1] + dir[2] * right[2];
    float vy = dir[0] * up[0] + dir[1] * up[1] + dir[2] * up[2];
    float vz = dir[0] * fwd[0] + dir[1] * fwd[1] + dir[2] * fwd[2];
    if (!(vz > 0.05f)) return 0;
    *sx = celFinite(320.0f + CEL_FOCAL * vx / vz, -1000.0f);
    *sy = celFinite(224.0f - CEL_FOCAL * vy / vz, -1000.0f);
    return 1;
}
// Faded-dome projection for stars: compressed denominator keeps
// the front hemisphere spread over the band instead of piling at
// the screen edges (sun/moon keep the true projection above).
static inline int celProjectStar(const float dir[3], const float fwd[3],
                          const float right[3], const float up[3],
                          float *sx, float *sy) {
    float vx = dir[0] * right[0] + dir[1] * right[1] + dir[2] * right[2];
    float vy = dir[0] * up[0] + dir[1] * up[1] + dir[2] * up[2];
    float vz = dir[0] * fwd[0] + dir[1] * fwd[1] + dir[2] * fwd[2];
    float den;
    if (!(vz > 0.05f)) return 0;
    den = vz + 0.6f;
    *sx = celFinite(320.0f + CEL_FOCAL * vx / den, -1000.0f);
    *sy = celFinite(224.0f - CEL_FOCAL * vy / den, -1000.0f);
    return 1;
}
// Deterministic dome direction for star idx (0..13): LCG-seeded
// azimuth over the full circle, elevation share 0.15..0.55 (about
// 9 to 33 degrees), so roughly half the dome faces any camera.
static inline void celStarDir(int idx, float dir[3]) {
    unsigned int seed = 424243u + (unsigned int)idx * 7919u;
    seed = seed * 1664525u + 1013904223u;
    float f1 = (float)((seed >> 8) & 0xffffffu) / 16777216.0f;
    seed = seed * 1664525u + 1013904223u;
    float f2 = (float)((seed >> 8) & 0xffffffu) / 16777216.0f;
    float az = f1 * CEL_TAU;
    float el = 0.15f + f2 * 0.40f;
    float horiz = 1.0f - el * el;
    horiz = horiz > 0.0f ? sqrtf(horiz) : 0.05f;
    dir[0] = celCosLut(az) * horiz;
    dir[1] = celSinVal(az) * horiz;
    dir[2] = el;
}
// Soft twinkle 0.55..1.0 per star from animTime through the LUT.
static inline float celTwinkle(int idx, float animTime) {
    float speed = 1.15f + (float)(idx % 5) * 0.47f + (float)(idx % 3) * 0.19f;
    float phase = (float)idx * 1.37f;
    float c = celCosLut(animTime * speed + phase);
    float tw = 0.775f + 0.225f * c;
    return celClampf(tw, 0.55f, 1.0f);
}

// Draw the celestial glow layer. Returns quads emitted (<= 20).
// gameHour 0..24 (dayClock), camYaw/camPitch in radians, weatherState
// 0 clear / 1 cloudy / 2 heavy rain, inInterior != 0 indoors.
static inline int celDrawSky(float gameHour, float camYaw, float camPitch,
                      int weatherState, int inInterior, float animTime,
                      CelQuadFn quadFn, void *ctx) {
    CelEmitState st;
    float h, yaw, pitch, tsec;
    float fwd[3], right[3], up[3];
    float cp, sp, syaw, cyaw;
    int dayOn, nightOn;
    float dim;
    if (inInterior != 0 || weatherState == 2 || quadFn == NULL) return 0;
    h = celFinite(gameHour, 12.0f);
    while (h < 0.0f) h += 24.0f;
    while (h >= 24.0f) h -= 24.0f;
    yaw = celFinite(camYaw, 0.0f);
    pitch = celClampf(celFinite(camPitch, 0.0f), -1.50f, 1.50f);
    tsec = celFinite(animTime, 0.0f);
    if (tsec < 0.0f) tsec = 0.0f;
    dim = (weatherState == 1) ? 0.62f : 1.0f;

    cp = celCosLut(pitch);
    sp = celSinVal(pitch);
    syaw = celSinVal(yaw);
    cyaw = celCosLut(yaw);
    fwd[0] = cp * cyaw; fwd[1] = cp * syaw; fwd[2] = sp;
    right[0] = syaw; right[1] = -cyaw; right[2] = 0.0f;
    up[0] = right[1] * fwd[2] - right[2] * fwd[1];
    up[1] = right[2] * fwd[0] - right[0] * fwd[2];
    up[2] = right[0] * fwd[1] - right[1] * fwd[0];

    st.fn = quadFn;
    st.ctx = ctx;
    st.count = 0;

    dayOn = (h >= 5.5f && h <= 20.5f) ? 1 : 0;
    nightOn = (h >= 20.0f || h < 6.0f) ? 1 : 0;

    // ---- Day: 3-layer sun glow around the existing sun discs ----
    if (dayOn) {
        float tt = celClampf((h - 6.5f) / 13.0f, 0.0f, 1.0f);
        float az = tt * CEL_PI;
        float dir[3];
        float fadeIn = celClampf((h - 5.5f) / 0.75f, 0.0f, 1.0f);
        float fadeOut = celClampf((20.5f - h) / 0.75f, 0.0f, 1.0f);
        float vis = fadeIn < fadeOut ? fadeIn : fadeOut;
        float warmM = celClampf((8.0f - h) / 2.0f, 0.0f, 1.0f);
        float warmE = celClampf((h - 17.5f) / 2.0f, 0.0f, 1.0f);
        float warm = warmM > warmE ? warmM : warmE;
        float sx = 0.0f, sy = 0.0f;
        dir[0] = celCosLut(az);
        dir[1] = -celSinVal(az) * 0.85f - 0.22f;
        dir[2] = celSinVal(az) * 0.95f - 0.05f;
        if (vis > 0.02f && celProject(dir, fwd, right, up, &sx, &sy)
            && sx > -170.0f && sx < 810.0f
            && sy > -260.0f && sy < 470.0f) {
            float cx = celClampf(sx, -30.0f, 670.0f);
            float cy = celClampf(sy, 26.0f, 184.0f);
            float grow = 0.85f + 0.30f * warm + 0.15f * (1.0f - celSinVal(az));
            int aOuter = (int)(30.0f * vis * dim + 0.5f);
            int aMid = (int)(54.0f * vis * dim + 0.5f);
            int aCore = (int)(96.0f * vis * dim + 0.5f);
            int rO = celMixI(255, 255, warm);
            int gO = celMixI(214, 132, warm);
            int bO = celMixI(118, 44, warm);
            int rM = celMixI(255, 255, warm);
            int gM = celMixI(228, 158, warm);
            int bM = celMixI(150, 62, warm);
            int rC = celMixI(255, 255, warm);
            int gC = celMixI(246, 196, warm);
            int bC = celMixI(205, 96, warm);
            float wO = 176.0f * grow, hO = 124.0f * grow;
            float wM = 112.0f * grow, hM = 82.0f * grow;
            float wC = 58.0f * grow, hC = 42.0f * grow;
            celEmitClip(&st, cx - wO * 0.5f, cy - hO * 0.5f, wO, hO,
                        0.0f, 210.0f, rO, gO, bO, aOuter);
            celEmitClip(&st, cx - wM * 0.5f, cy - hM * 0.5f, wM, hM,
                        0.0f, 210.0f, rM, gM, bM, aMid);
            celEmitClip(&st, cx - wC * 0.5f, cy - hC * 0.5f, wC, hC,
                        0.0f, 210.0f, rC, gC, bC, aCore);
        }
    }

    // ---- Night: silver moon halo + 14 twinkling stars ----
    if (nightOn) {
        float fadeIn = (h >= 20.0f) ? celClampf((h - 20.0f) / 1.0f, 0.0f, 1.0f)
                                    : celClampf((h + 2.0f) / 1.0f, 0.0f, 1.0f);
        float fadeOut = (h < 6.0f) ? celClampf((6.0f - h) / 1.0f, 0.0f, 1.0f) : 1.0f;
        float vis = fadeIn < fadeOut ? fadeIn : fadeOut;
        if (vis > 0.02f) {
            float mdir[3];
            float msx = 0.0f, msy = 0.0f;
            mdir[0] = 0.45f; mdir[1] = -0.55f; mdir[2] = 0.32f;
            if (celProject(mdir, fwd, right, up, &msx, &msy)
                && msx > -90.0f && msx < 730.0f
                && msy > -150.0f && msy < 360.0f) {
                float cx = celClampf(msx, 36.0f, 604.0f);
                float cy = celClampf(msy, 30.0f, 166.0f);
                int aO = (int)(26.0f * vis * dim + 0.5f);
                int aI = (int)(50.0f * vis * dim + 0.5f);
                celEmitClip(&st, cx - 46.0f, cy - 46.0f, 92.0f, 92.0f,
                            8.0f, 195.0f, 150, 170, 205, aO);
                celEmitClip(&st, cx - 27.0f, cy - 27.0f, 54.0f, 54.0f,
                            8.0f, 195.0f, 185, 200, 228, aI);
            }
            {
                int i;
                for (i = 0; i < CEL_STAR_COUNT; i++) {
                    float sd[3];
                    float px = 0.0f, py = 0.0f;
                    float tw, size;
                    int alpha, cr, cg, cb;
                    celStarDir(i, sd);
                    if (!celProjectStar(sd, fwd, right, up, &px, &py)) continue;
                    if (px < -260.0f || px > 900.0f || py < -260.0f || py > 700.0f) continue;
                    px = celClampf(px, 2.0f, 634.0f);
                    py = celClampf(py, 10.0f, 193.0f);
                    tw = celTwinkle(i, tsec);
                    alpha = (int)(165.0f * vis * dim * tw + 0.5f);
                    if (alpha < 10) alpha = 10;
                    size = (i % 4 == 0) ? 4.0f : 3.0f;
                    cr = 205; cg = 225;
                    cb = (i % 3 == 0) ? 255 : 242;
                    celEmitClip(&st, px, py, size, size,
                                8.0f, 195.0f, cr, cg, cb, alpha);
                }
            }
        }
    }
    return st.count;
}

#endif // GTA_PS2_GFX_SKY_CELESTIALS_H
