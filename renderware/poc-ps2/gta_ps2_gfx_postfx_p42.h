// PS2 graphics pillar 42: GTA-style screen-space post effects
// (C++98, EE-safe). Self-contained: zero heap, zero STL, zero 3D
// boxes, no runtime trig calls (64-entry sine LUT with linear
// interpolation). Drawing goes through one 2D alpha-quad callback;
// the host sink must run with valid GS alpha blending (HUD state)
// before any HUD element, so text stays readable on top.
// Budget: hard cap 18 screen quads per frame in every state, zero
// extra VRAM (plain coloured quads, no texture upload):
//   effect 1 sun lens flare : up to 5 soft warm quads along the
//     sun-to-centre axis (halo plus 4 graded elements, alpha <= 36).
//     Only outdoors, only clear weather (weather == 0), only while
//     the sun sits above the horizon (sunZ > 0.04) inside the front
//     view cone. Never in menu / pause / world map / photo frame.
//   effect 2 golden-hour / night vignette: 4 narrow edge strips,
//     alpha <= 34, never dark enough to hurt HUD readability.
//     Warm amber 18:00..20:30, cool deep blue 21:00..05:00, and
//     completely off (0 quads) during the day.
//   effect 3 rain droplets on the lens: up to 9 small translucent
//     quads sliding deterministically downward with the frame
//     clock. Only outdoors at weather >= 1 (rain / storm), zero
//     quads in dry weather.
// Flare and droplets are weather-exclusive, so the reachable
// maximum is 13 quads (4 + 9 wet, 5 + 4 dry clear); the emitter
// hard-caps every state at 18 regardless.
// Sun azimuth/elevation follow the host day arc (06:30..19:30
// east through south to west, same convention as the day lighting
// sun direction). Screen space is 640x448, centre 320/224.
#ifndef GTA_PS2_GFX_POSTFX_P42_H
#define GTA_PS2_GFX_POSTFX_P42_H

#include <stddef.h>
#include <math.h>

#define P42_MAX_QUADS 18
#define P42_FLARE_QUADS 5
#define P42_VIGNETTE_QUADS 4
#define P42_DROP_QUADS 9
#define P42_LUT_COUNT 64
#define P42_SCREEN_W 640.0f
#define P42_SCREEN_H 448.0f
#define P42_CENTER_X 320.0f
#define P42_CENTER_Y 224.0f
#define P42_PI 3.14159265f
#define P42_TAU 6.2831853f
#define P42_SUN_Z_MIN 0.04f

// Quad sink: x/y = top-left corner, w/h = size in pixels (640x448
// screen space), r/g/b/a in 0..255.
typedef void (*P42QuadFn)(void *ctx, float x, float y, float w, float h,
                          int r, int g, int b, int a);

static const float p42SinLut[P42_LUT_COUNT] = {
    0.000000f, 0.098017f, 0.195090f, 0.290285f, 0.382683f, 0.471397f, 0.555570f, 0.634393f,
    0.707107f, 0.773010f, 0.831470f, 0.881921f, 0.923880f, 0.956940f, 0.980785f, 0.995185f,
    1.000000f, 0.995185f, 0.980785f, 0.956940f, 0.923880f, 0.881921f, 0.831470f, 0.773010f,
    0.707107f, 0.634393f, 0.555570f, 0.471397f, 0.382683f, 0.290285f, 0.195090f, 0.098017f,
    0.000000f, -0.098017f, -0.195090f, -0.290285f, -0.382683f, -0.471397f, -0.555570f, -0.634393f,
    -0.707107f, -0.773010f, -0.831470f, -0.881921f, -0.923880f, -0.956940f, -0.980785f, -0.995185f,
    -1.000000f, -0.995185f, -0.980785f, -0.956940f, -0.923880f, -0.881921f, -0.831470f, -0.773010f,
    -0.707107f, -0.634393f, -0.555570f, -0.471397f, -0.382683f, -0.290285f, -0.195090f, -0.098017f
};

static inline float p42Clampf(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}
static inline int p42Clampi(int v, int lo, int hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}
static inline int p42MixI(int a, int b, float t) {
    float tt = p42Clampf(t, 0.0f, 1.0f);
    return p42Clampi((int)((float)a + ((float)b - (float)a) * tt + 0.5f), 0, 255);
}
// Sine from the 64-entry LUT with linear interpolation (angle wraps
// over the full circle; this is the only trig source in this file).
static inline float p42Sin(float a) {
    float t = a / P42_TAU;
    t = t - (float)(int)t;
    if (t < 0.0f) t += 1.0f;
    if (t != t) t = 0.0f; // NaN guard
    float pos = t * (float)P42_LUT_COUNT;
    int i = (int)pos;
    float f = pos - (float)i;
    if (i < 0) { i = 0; f = 0.0f; }
    if (i > P42_LUT_COUNT - 1) { i = P42_LUT_COUNT - 1; f = 0.0f; }
    int j = (i + 1) >= P42_LUT_COUNT ? 0 : i + 1;
    return p42SinLut[i] + (p42SinLut[j] - p42SinLut[i]) * f;
}
static inline float p42Cos(float a) {
    return p42Sin(a + 1.57079633f);
}
// Positive remainder for v >= 0 (droplet travel wrap, no libm call).
static inline float p42WrapPos(float v, float m) {
    if (m <= 0.0f || v != v) return 0.0f;
    float q = (float)(int)(v / m);
    float r = v - q * m;
    if (r < 0.0f) r += m;
    if (r >= m) r -= m;
    return r;
}
static inline float p42HourNorm(float h) {
    if (h != h) return 12.0f; // NaN guard
    while (h < 0.0f) h += 24.0f;
    while (h >= 24.0f) h -= 24.0f;
    return h;
}
// Smooth 0..1 window in hours: rises r0..r1, holds, falls f0..f1.
static inline float p42Window(float h, float r0, float r1, float f0, float f1) {
    if (h <= r0 || h >= f1) return 0.0f;
    if (h < r1) return (h - r0) / (r1 - r0);
    if (h <= f0) return 1.0f;
    return 1.0f - (h - f0) / (f1 - f0);
}
// Horizontal sun direction for an hour (host day arc 06:30..19:30:
// east in the morning, south at noon, west in the evening).
static inline void p42SunHoriz(float hour, float *sx, float *sy) {
    float h = p42HourNorm(hour);
    float t = p42Clampf((h - 6.5f) / 13.0f, 0.0f, 1.0f);
    float az = t * P42_PI;
    float x = p42Cos(az);
    float y = -p42Sin(az) * 0.85f - 0.22f;
    float len = sqrtf(x * x + y * y);
    if (len < 1e-6f) { x = 0.42f; y = -0.32f; len = 1.0f; }
    *sx = x / len;
    *sy = y / len;
}
// Normalised sun height (z) for an hour on the same day arc the
// host lighting uses; the host passes its live sun z instead.
static inline float p42SunZ(float hour) {
    float h = p42HourNorm(hour);
    float t = p42Clampf((h - 6.5f) / 13.0f, 0.0f, 1.0f);
    float az = t * P42_PI;
    float x = p42Cos(az);
    float y = -p42Sin(az) * 0.85f - 0.22f;
    float z = p42Sin(az) * 0.95f - 0.05f;
    float len = sqrtf(x * x + y * y + z * z);
    if (len < 1e-6f) return 0.85f;
    return z / len;
}
// Cosine of the angle between view yaw (player forward) and sun.
static inline float p42CosDelta(float hour, float camYaw) {
    float sx = 0.0f, sy = 0.0f;
    p42SunHoriz(hour, &sx, &sy);
    return p42Cos(camYaw) * sx + p42Sin(camYaw) * sy;
}
// Sine of the same angle (positive when the sun sits right of view).
static inline float p42SinDelta(float hour, float camYaw) {
    float sx = 0.0f, sy = 0.0f;
    p42SunHoriz(hour, &sx, &sy);
    return p42Cos(camYaw) * sy - p42Sin(camYaw) * sx;
}

// Running post-effect clock, advanced once per frame by the host
// with the frame delta; droplet slide is a pure function of it.
struct P42State {
    float time;  // seconds, wrapped to 0..1800 by the tick
    int frames;  // ticks since init
};
static inline void p42Init(P42State *st) {
    if (st == NULL) return;
    st->time = 0.0f;
    st->frames = 0;
}
static inline void p42Tick(P42State *st, float dt) {
    if (st == NULL) return;
    float d = dt;
    if (d != d) d = 0.0f; // NaN guard
    if (d < 0.0f) d = 0.0f;
    if (d > 0.25f) d = 0.25f;
    st->time = p42WrapPos(st->time + d, 1800.0f);
    st->frames++;
}

// Emit one quad through the sink while the hard cap holds.
static inline int p42Emit(P42QuadFn fn, void *ctx, int n, float x, float y,
                          float w, float h, int r, int g, int b, int a) {
    if (fn == NULL || n >= P42_MAX_QUADS) return n;
    if (a <= 0 || w <= 0.5f || h <= 0.5f) return n;
    int aa = p42Clampi(a, 0, 255);
    fn(ctx, x, y, w, h, p42Clampi(r, 0, 255), p42Clampi(g, 0, 255),
       p42Clampi(b, 0, 255), aa);
    return n + 1;
}

// Draw all post effects for one frame. Returns quads emitted (<= 18).
// animTime: running seconds from the host tick (droplet slide).
// hour: game hour 0..24. camYaw: view yaw in radians. sunZ: live
// sun height (host sun direction z); the flare needs sunZ > 0.04.
// weatherState: 0 clear, 1 overcast, 2 rain. indoors / blocked
// suppress every effect (interior, main menu, pause, world map,
// modal, photo frame).
static inline int p42DrawPostFx(float animTime, float hour, float camYaw,
                                float sunZ, int weatherState,
                                int indoors, int blocked,
                                P42QuadFn fn, void *ctx) {
    if (fn == NULL || indoors != 0 || blocked != 0) return 0;
    int n = 0;
    float h = p42HourNorm(hour);
    float at = animTime != animTime ? 0.0f : animTime;
    if (at < 0.0f) at = 0.0f;
    float sz = sunZ != sunZ ? -1.0f : sunZ; // NaN guard: no flare

    // ---- Effect 2: golden-hour / night vignette (4 strips) ------
    // Daytime stays completely off; alpha never exceeds 34.
    {
        float hn = h >= 12.0f ? h : h + 24.0f;
        float nightAmt = p42Window(hn, 21.0f, 22.0f, 28.0f, 29.0f);
        float goldAmt = p42Window(h, 17.8f, 18.3f, 20.1f, 20.5f);
        if (nightAmt > 0.001f) {
            int a = p42Clampi((int)(32.0f * nightAmt + 0.5f), 0, 34);
            int r = 16, g = 24, b = 58; // cool deep night blue
            n = p42Emit(fn, ctx, n, 0.0f, 0.0f, P42_SCREEN_W, 15.0f, r, g, b, a);
            n = p42Emit(fn, ctx, n, 0.0f, P42_SCREEN_H - 15.0f, P42_SCREEN_W, 15.0f, r, g, b, a);
            n = p42Emit(fn, ctx, n, 0.0f, 0.0f, 13.0f, P42_SCREEN_H, r, g, b, a);
            n = p42Emit(fn, ctx, n, P42_SCREEN_W - 13.0f, 0.0f, 13.0f, P42_SCREEN_H, r, g, b, a);
        } else if (goldAmt > 0.001f) {
            int aTop = p42Clampi((int)(30.0f * goldAmt + 0.5f), 0, 34);
            int aBot = aTop * 2 / 3;
            int aSide = aTop / 2;
            // Warm amber glow, strongest at the top edge.
            n = p42Emit(fn, ctx, n, 0.0f, 0.0f, P42_SCREEN_W, 15.0f, 150, 76, 22, aTop);
            n = p42Emit(fn, ctx, n, 0.0f, P42_SCREEN_H - 15.0f, P42_SCREEN_W, 15.0f, 102, 52, 16, aBot);
            n = p42Emit(fn, ctx, n, 0.0f, 0.0f, 13.0f, P42_SCREEN_H, 102, 52, 16, aSide);
            n = p42Emit(fn, ctx, n, P42_SCREEN_W - 13.0f, 0.0f, 13.0f, P42_SCREEN_H, 102, 52, 16, aSide);
        }
    }

    // ---- Effect 1: GTA sun lens flare (up to 5 quads) -----------
    // Clear weather only, sun above the horizon (sunZ > 0.04) and
    // inside the front view cone; graded elements sun -> centre.
    if (weatherState == 0 && sz > P42_SUN_Z_MIN) {
        float cd = p42CosDelta(h, camYaw);
        if (cd > 0.35f) {
            float strength = p42Clampf((cd - 0.35f) / 0.65f, 0.0f, 1.0f);
            if (strength > 0.001f) {
                float gold = p42Window(h, 17.5f, 18.5f, 19.0f, 20.0f);
                float sd = p42SinDelta(h, camYaw);
                float tx = p42Clampf(sd / (cd > 0.05f ? cd : 0.05f), -1.2f, 1.2f);
                float sunX = p42Clampf(P42_CENTER_X + tx * 300.0f, 30.0f, 610.0f);
                float tt = p42Clampf((h - 6.5f) / 13.0f, 0.0f, 1.0f);
                float elev = p42Sin(tt * P42_PI); // 0 horizon .. 1 noon
                float sunY = p42Clampf(150.0f - elev * 95.0f, 26.0f, 170.0f);
                int cr = p42MixI(255, 255, gold);
                int cg = p42MixI(228, 178, gold);
                int cb = p42MixI(165, 78, gold);
                float eT[P42_FLARE_QUADS];
                float eW[P42_FLARE_QUADS];
                float eH[P42_FLARE_QUADS];
                int eA[P42_FLARE_QUADS];
                eT[0] = 0.0f;  eW[0] = 170.0f; eH[0] = 130.0f; eA[0] = 30;
                eT[1] = 0.30f; eW[1] = 110.0f; eH[1] = 84.0f;  eA[1] = 36;
                eT[2] = 0.55f; eW[2] = 72.0f;  eH[2] = 54.0f;  eA[2] = 28;
                eT[3] = 0.80f; eW[3] = 52.0f;  eH[3] = 40.0f;  eA[3] = 20;
                eT[4] = 1.0f;  eW[4] = 34.0f;  eH[4] = 26.0f;  eA[4] = 16;
                for (int i = 0; i < P42_FLARE_QUADS; i++) {
                    float px = sunX + (P42_CENTER_X - sunX) * eT[i];
                    float py = sunY + (P42_CENTER_Y - sunY) * eT[i];
                    int a = p42Clampi((int)((float)eA[i] * strength + 0.5f), 0, 36);
                    n = p42Emit(fn, ctx, n, px - eW[i] * 0.5f, py - eH[i] * 0.5f,
                                eW[i], eH[i], cr, cg, cb, a);
                }
            }
        }
    }

    // ---- Effect 3: rain droplets on the lens (up to 9 quads) ----
    // Wet weather only (weather >= 1); each slot slides downward
    // deterministically with the host frame clock, wrapping at
    // the screen bottom, with soft fades at both edges.
    if (weatherState >= 1) {
        for (int i = 0; i < P42_DROP_QUADS; i++) {
            float w = 7.0f + (float)(i % 3) * 2.0f;
            float hh = 10.0f + (float)(i % 3) * 3.0f;
            float x = 12.0f + (float)((i * 173) % 600);
            if (x + w > P42_SCREEN_W - 6.0f) x = P42_SCREEN_W - 6.0f - w;
            float speed = 13.0f + (float)(i % 4) * 4.0f;
            float phase = (float)((i * 211) % 448);
            float y = p42WrapPos(at * speed + phase, P42_SCREEN_H) - 6.0f;
            y = p42Clampf(y, 2.0f, P42_SCREEN_H - hh - 2.0f);
            float fadeTop = y / 40.0f;
            float fadeBot = (P42_SCREEN_H - y - hh) / 40.0f;
            float fade = fadeTop < fadeBot ? fadeTop : fadeBot;
            fade = p42Clampf(fade, 0.25f, 1.0f);
            int a = p42Clampi((int)(44.0f * fade + 0.5f), 0, 48);
            n = p42Emit(fn, ctx, n, x, y, w, hh, 185, 214, 240, a);
        }
    }
    return n;
}

#endif // GTA_PS2_GFX_POSTFX_P42_H
