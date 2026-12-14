// GTA Dynamic Sky Arc + micro-particle reward bursts (PS2 EE, C++98).
// Self-contained: pure day-cycle math, screen-space projection and a
// fixed 16-slot particle pool. Drawing goes through two sink function
// pointers registered by the host (main_ps2.cpp), so this header has
// no renderer dependency and compiles standalone on a host compiler.
//
// Sky content (all projected from camera yaw/pitch basis, only drawn
// by the host outdoors, i.e. never inside halls):
//   sun disc + golden halo on the east-west arc 06:00-19:30,
//   warm sunset band 18:00-20:15 and 05:30-07:00,
//   silver moon + 16 twinkling stars 20:00-05:30.
// Cloud amount (0 clear .. 1 overcast, host- or weather-driven) dims
// sun, halo, band, moon and stars smoothly.
// Particles: golden sparks on payouts/upgrades/rank-ups, water and
// soap droplets on cleaning. Screen space (640x448), 0.65 s life,
// zero heap allocation, oldest slot overwritten on overflow.
// Primitive budget: band 1 + halo 1 + sun 1 + moon 3 + stars 16 +
// particles 16 = 38 max, under the 48 cap.
#ifndef GTA_SKY_FX_H
#define GTA_SKY_FX_H

#include <stddef.h>
#include <math.h>

#define GTA_FX_PART_COUNT 16
#define GTA_FX_STAR_COUNT 16
#define GTA_FX_MAX_QUADS 48
#define GTA_FX_PART_LIFE 0.65f
#define GTA_FX_FOCAL 415.0f
#define GTA_FX_PI 3.14159265f

// Drawing sinks (host registers packet emitters; NULL = count only).
typedef void (*GtaFxQuadFn)(float x, float y, float w, float h,
                            int r, int g, int b, int a);
typedef void (*GtaFxDiscFn)(float cx, float cy, float rad, int r, int g, int b);
static GtaFxQuadFn gtaFxQuadSink = NULL;
static GtaFxDiscFn gtaFxDiscSink = NULL;

static float gtaSkyClampf(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}
static int gtaClampi(int v, int lo, int hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}
static int gtaMixI(int a, int b, float t) {
    return gtaClampi((int)((float)a + ((float)b - (float)a) * t + 0.5f), 0, 255);
}
// Smooth 0..1 window: rises r0..r1, holds, falls f0..f1 (hours).
static float gtaDayWindow(float h, float r0, float r1, float f0, float f1) {
    if (h <= r0 || h >= f1) return 0.0f;
    if (h < r1) return (h - r0) / (r1 - r0);
    if (h <= f0) return 1.0f;
    return 1.0f - (h - f0) / (f1 - f0);
}

// Cloud amount arrives via GtaSkyIn.cloud (host/weather layer).
struct GtaSkyIn {
    float hour;    // game hour 0..24 (dayClock)
    float cloud;   // 0 clear .. 1 overcast
    int sunR, sunG, sunB; // sun colour from the day-cycle keys
    int horR, horG, horB; // horizon colour (also fog colour)
};
struct GtaSkyOut {
    float sunElev01;      // 0 at horizon, 1 at arc peak (noon)
    float sunAz;          // 0 east .. pi west
    float sunDir[3];
    float sunVis;         // disc visibility after horizon + cloud fade
    float haloAmt;
    float sunsetAmt;      // golden-hour band strength
    float starVis;
    float moonVis;
    float moonDir[3];
    float dim;            // global cloud dimming factor for colours
};

// Pure sky state for one hour. Sun direction uses the identical arc
// formula as the day lighting in main_ps2.cpp, so disc and light agree.
static void gtaSkyCompute(const GtaSkyIn *in, GtaSkyOut *out) {
    float h = in->hour;
    if (h < 0.0f) h += 24.0f;
    if (h >= 24.0f) h -= 24.0f;
    float cloud = gtaSkyClampf(in->cloud, 0.0f, 1.0f);
    out->dim = 1.0f - cloud * 0.65f;
    // Sun arc 06:00..19:30, east through south to west.
    float t = gtaSkyClampf((h - 6.0f) / 13.5f, 0.0f, 1.0f);
    float az = t * GTA_FX_PI;
    float elev = sinf(az);
    if (h < 5.4f || h > 20.1f) elev = 0.0f;
    out->sunElev01 = elev;
    out->sunAz = az;
    float sx = cosf(az);
    float sy = -sinf(az) * 0.85f - 0.22f;
    float sz = sinf(az) * 0.95f - 0.05f;
    float sl = sqrtf(sx * sx + sy * sy + sz * sz);
    if (sl < 1e-6f) { sx = 0.42f; sy = -0.32f; sz = 0.85f; sl = 1.0f; }
    out->sunDir[0] = sx / sl;
    out->sunDir[1] = sy / sl;
    out->sunDir[2] = sz / sl;
    float daySpan = (h >= 5.4f && h <= 20.1f) ? 1.0f : 0.0f;
    out->sunVis = daySpan * gtaSkyClampf((elev - 0.02f) / 0.10f, 0.0f, 1.0f)
                * (1.0f - cloud * 0.88f);
    out->haloAmt = daySpan * gtaSkyClampf(elev / 0.30f, 0.0f, 1.0f)
                 * (1.0f - cloud * 0.75f);
    // Golden-hour bands: evening 18:00..20:15, morning 05:30..07:00.
    float eve = gtaDayWindow(h, 17.8f, 18.7f, 19.5f, 20.25f);
    float mor = gtaDayWindow(h, 5.4f, 6.1f, 6.6f, 7.1f);
    out->sunsetAmt = (eve > mor ? eve : mor) * (1.0f - cloud * 0.70f);
    // Night window 20:00..05:30 on a shifted axis (hn reaches 29.5).
    float hn = h >= 12.0f ? h : h + 24.0f;
    out->starVis = gtaDayWindow(hn, 20.0f, 21.0f, 28.6f, 29.5f)
                 * (1.0f - cloud);
    out->moonVis = gtaDayWindow(hn, 20.2f, 21.2f, 28.4f, 29.4f)
                 * (1.0f - cloud * 0.85f);
    float nt = gtaSkyClampf((hn - 20.0f) / 9.5f, 0.0f, 1.0f);
    float naz = nt * GTA_FX_PI;
    float mx = cosf(naz) * 0.78f + 0.08f;
    float my = -0.46f;
    float mz = sinf(naz) * 0.58f + 0.30f;
    float ml = sqrtf(mx * mx + my * my + mz * mz);
    if (ml < 1e-6f) { mx = 0.45f; my = -0.55f; mz = 0.32f; ml = 1.0f; }
    out->moonDir[0] = mx / ml;
    out->moonDir[1] = my / ml;
    out->moonDir[2] = mz / ml;
}

// Camera basis from yaw/pitch (identical convention to the host view
// basis: right = fwd x worldUp, up = right x fwd).
static void gtaBasisFromYawPitch(float yaw, float pitch,
                                 float fwd[3], float right[3], float up[3]) {
    float cp = cosf(pitch);
    fwd[0] = cp * cosf(yaw);
    fwd[1] = cp * sinf(yaw);
    fwd[2] = sinf(pitch);
    float rx = fwd[1], ry = -fwd[0], rz = 0.0f;
    float rl = sqrtf(rx * rx + ry * ry);
    if (rl < 1e-6f) { rx = 1.0f; ry = 0.0f; rl = 1.0f; }
    right[0] = rx / rl; right[1] = ry / rl; right[2] = rz;
    up[0] = right[1] * fwd[2] - right[2] * fwd[1];
    up[1] = right[2] * fwd[0] - right[0] * fwd[2];
    up[2] = right[0] * fwd[1] - right[1] * fwd[0];
}

// Project a world direction to screen pixels (640x448, same focal and
// centre as the host renderer). Returns 1 when in front of the camera.
static int gtaProjectDir(const float dir[3], const float eye[3],
                         const float fwd[3], const float right[3],
                         const float up[3], float *sx, float *sy) {
    float dx = dir[0] * 180.0f, dy = dir[1] * 180.0f, dz = dir[2] * 180.0f;
    float vx = dx * right[0] + dy * right[1] + dz * right[2];
    float vy = dx * up[0] + dy * up[1] + dz * up[2];
    float vz = dx * fwd[0] + dy * fwd[1] + dz * fwd[2];
    (void)eye;
    if (vz < 5.0f) return 0;
    *sx = 320.0f + GTA_FX_FOCAL * vx / vz;
    *sy = 224.0f - GTA_FX_FOCAL * vy / vz;
    return 1;
}

// Deterministic star dome directions (16), LCG seeded per index so the
// table is identical on host and EE without any init-order state.
static void gtaStarDir(int idx, float dir[3]) {
    unsigned int seed = 22222u + (unsigned int)idx * 7919u;
    seed = seed * 1664525u + 1013904223u;
    float f1 = (float)((seed >> 8) & 0xffffffu) / 16777216.0f;
    seed = seed * 1664525u + 1013904223u;
    float f2 = (float)((seed >> 8) & 0xffffffu) / 16777216.0f;
    float az = f1 * 2.0f * GTA_FX_PI;
    float el = 0.18f + f2 * 0.78f; // height share above horizon
    float ch = sqrtf(1.0f - el * el);
    dir[0] = cosf(az) * ch;
    dir[1] = sinf(az) * ch;
    dir[2] = el;
}

static void gtaSkyAttach(GtaFxQuadFn quadFn, GtaFxDiscFn discFn) {
    gtaFxQuadSink = quadFn;
    gtaFxDiscSink = discFn;
}

// Draw the sky layer through the registered sinks. tsec is a running
// clock for star twinkle. Returns primitives emitted (hard cap 48:
// the guards below skip off-screen items before counting).
static int gtaSkyDraw(const GtaSkyOut *st, const GtaSkyIn *in,
                      const float eye[3], const float fwd[3],
                      const float right[3], const float up[3], float tsec) {
    int n = 0;
    float pitch = asinf(gtaSkyClampf(fwd[2], -1.0f, 1.0f));
    float hy = 224.0f + GTA_FX_FOCAL * tanf(pitch); // horizon scanline
    // Golden-hour band hugging the horizon line.
    if (st->sunsetAmt > 0.02f && gtaFxQuadSink != NULL) {
        float by = hy - 30.0f;
        if (by > -34.0f && by < 448.0f) {
            int br = gtaMixI(in->horR, 255, st->sunsetAmt * 0.75f);
            int bg = gtaMixI(in->horG, 118, st->sunsetAmt * 0.70f);
            int bb = gtaMixI(in->horB, 52, st->sunsetAmt * 0.65f);
            int ba = (int)(110.0f * st->sunsetAmt);
            gtaFxQuadSink(0.0f, by, 640.0f, 34.0f, br, bg, bb, ba);
            n++;
        }
    }
    float sx = 0.0f, sy = 0.0f;
    // Sun: halo disc, then warm core disc (host base discs stay below).
    if (st->sunVis > 0.02f && gtaProjectDir(st->sunDir, eye, fwd, right, up, &sx, &sy)
        && sx > -70.0f && sx < 710.0f && sy > -70.0f && sy < 518.0f) {
        int wr = gtaMixI(in->sunR, 255, st->sunsetAmt * 0.55f);
        int wg = gtaMixI(in->sunG, 138, st->sunsetAmt * 0.55f);
        int wb = gtaMixI(in->sunB, 62, st->sunsetAmt * 0.55f);
        float dimMix = 1.0f - st->dim;
        wr = gtaMixI(wr, in->horR, dimMix * 0.6f);
        wg = gtaMixI(wg, in->horG, dimMix * 0.6f);
        wb = gtaMixI(wb, in->horB, dimMix * 0.6f);
        if (st->haloAmt > 0.02f && gtaFxDiscSink != NULL) {
            int hr = gtaMixI(in->horR, wr, 0.45f);
            int hg = gtaMixI(in->horG, wg, 0.45f);
            int hb = gtaMixI(in->horB, wb, 0.45f);
            float hrad = 56.0f * (0.65f + 0.35f * st->haloAmt);
            gtaFxDiscSink(sx, sy, hrad, hr, hg, hb);
            n++;
        }
        if (gtaFxDiscSink != NULL) {
            float crad = 24.0f * (0.55f + 0.45f * st->sunVis);
            gtaFxDiscSink(sx, sy, crad, wr, wg, wb);
            n++;
        }
    }
    // Moon: soft rim + silver core, dimmed by its visibility factor.
    if (st->moonVis > 0.02f && gtaProjectDir(st->moonDir, eye, fwd, right, up, &sx, &sy)
        && sx > -40.0f && sx < 680.0f && sy > -40.0f && sy < 488.0f
        && gtaFxDiscSink != NULL) {
        float mv = st->moonVis;
        int rr = gtaMixI(in->horR, 172, mv);
        int rg = gtaMixI(in->horG, 188, mv);
        int rb = gtaMixI(in->horB, 214, mv);
        int cr = gtaMixI(in->horR, 228, mv);
        int cg = gtaMixI(in->horG, 236, mv);
        int cb = gtaMixI(in->horB, 250, mv);
        gtaFxDiscSink(sx, sy, 26.0f, gtaMixI(rr, in->horR, 0.35f),
                      gtaMixI(rg, in->horG, 0.35f), gtaMixI(rb, in->horB, 0.35f));
        n++;
        gtaFxDiscSink(sx, sy, 19.0f, rr, rg, rb);
        n++;
        gtaFxDiscSink(sx, sy, 14.0f, cr, cg, cb);
        n++;
    }
    // 16 twinkling stars (quad sink, alpha carries the twinkle).
    if (st->starVis > 0.02f && gtaFxQuadSink != NULL) {
        for (int i = 0; i < GTA_FX_STAR_COUNT; i++) {
            float sd[3];
            gtaStarDir(i, sd);
            float px = 0.0f, py = 0.0f;
            if (!gtaProjectDir(sd, eye, fwd, right, up, &px, &py)) continue;
            if (px < -4.0f || px > 644.0f || py < -4.0f || py > 452.0f) continue;
            float tw = 0.62f + 0.38f * sinf(tsec * (2.1f + (float)(i % 5) * 0.37f)
                                             + (float)i * 1.71f);
            int sa = (int)(128.0f * st->starVis * tw);
            if (sa < 8) sa = 8;
            float sz2 = (i % 4 == 0) ? 3.0f : 2.0f;
            gtaFxQuadSink(px, py, sz2, sz2, 205, 225, 255, sa);
            n++;
        }
    }
    return n > GTA_FX_MAX_QUADS ? GTA_FX_MAX_QUADS : n;
}

// ---- Micro-particle reward bursts (fixed pool, screen space) ----
struct GtaParticle {
    float x, y;       // screen pixels (640x448)
    float vx, vy;     // pixels per second
    float age, life;  // seconds; drawn while age < life
    int kind;         // 0 golden sparks, 1 water/soap droplets
    int active;
};
static GtaParticle gtaParts[GTA_FX_PART_COUNT];
static int gtaPartCursor = 0;
static unsigned int gtaRngState = 987654321u;

static float gtaRand01(void) {
    gtaRngState = gtaRngState * 1664525u + 1013904223u;
    return (float)((gtaRngState >> 8) & 0xffffffu) / 16777216.0f;
}
static void gtaPartsInit(void) {
    for (int i = 0; i < GTA_FX_PART_COUNT; i++) {
        gtaParts[i].x = 0.0f; gtaParts[i].y = 0.0f;
        gtaParts[i].vx = 0.0f; gtaParts[i].vy = 0.0f;
        gtaParts[i].age = 0.0f; gtaParts[i].life = GTA_FX_PART_LIFE;
        gtaParts[i].kind = 0; gtaParts[i].active = 0;
    }
    gtaPartCursor = 0;
    gtaRngState = 987654321u;
}
// Emit count sparks/droplets at (cx, cy). Round-robin cursor: on a
// full pool the oldest slots are overwritten, never any allocation.
static void gtaBurst(int kind, float cx, float cy, int count) {
    if (count < 1) count = 1;
    if (count > GTA_FX_PART_COUNT) count = GTA_FX_PART_COUNT;
    for (int i = 0; i < count; i++) {
        GtaParticle *p = &gtaParts[gtaPartCursor];
        gtaPartCursor++;
        if (gtaPartCursor >= GTA_FX_PART_COUNT) gtaPartCursor = 0;
        float ang = gtaRand01() * 2.0f * GTA_FX_PI;
        float spd = (kind == 1 ? 25.0f : 18.0f) + gtaRand01() * 55.0f;
        p->kind = kind;
        p->active = 1;
        p->age = 0.0f;
        p->life = (kind == 1 ? 0.55f : GTA_FX_PART_LIFE);
        p->x = cx + (gtaRand01() - 0.5f) * 6.0f;
        p->y = cy + (gtaRand01() - 0.5f) * 6.0f;
        p->vx = cosf(ang) * spd;
        p->vy = sinf(ang) * spd - (kind == 1 ? 12.0f : 28.0f);
    }
}
static void gtaBurstGold(float cx, float cy) { gtaBurst(0, cx, cy, 10); }
static void gtaBurstGoldBig(float cx, float cy) { gtaBurst(0, cx, cy, 16); }
static void gtaBurstWater(float cx, float cy) { gtaBurst(1, cx, cy, 8); }

static void gtaPartsUpdate(float dt) {
    if (dt < 0.0f) dt = 0.0f;
    if (dt > 0.05f) dt = 0.05f;
    for (int i = 0; i < GTA_FX_PART_COUNT; i++) {
        GtaParticle *p = &gtaParts[i];
        if (!p->active) continue;
        p->age += dt;
        if (p->age >= p->life) { p->active = 0; continue; }
        if (p->kind == 1) {
            p->vy += 190.0f * dt; // droplets fall
        } else {
            p->vy += 42.0f * dt;  // sparks drift down slowly
            float drag = 1.0f - 1.8f * dt;
            if (drag < 0.0f) drag = 0.0f;
            p->vx *= drag;
        }
        p->x += p->vx * dt;
        p->y += p->vy * dt;
    }
}
static int gtaPartsAlive(void) {
    int n = 0;
    for (int i = 0; i < GTA_FX_PART_COUNT; i++)
        if (gtaParts[i].active) n++;
    return n;
}
static float gtaPartFade(int idx) {
    const GtaParticle *p = &gtaParts[idx];
    if (!p->active || p->life <= 0.0f) return 0.0f;
    float f = 1.0f - p->age / p->life;
    return f < 0.0f ? 0.0f : (f > 1.0f ? 1.0f : f);
}
// Draw live particles as tiny screen quads through the quad sink.
// Returns quads drawn. Safe with no sink attached (returns count 0).
static int gtaPartsDraw(void) {
    if (gtaFxQuadSink == NULL) return 0;
    int n = 0;
    for (int i = 0; i < GTA_FX_PART_COUNT; i++) {
        const GtaParticle *p = &gtaParts[i];
        if (!p->active) continue;
        float fade = gtaPartFade(i);
        if (fade <= 0.0f) continue;
        int a = (int)(120.0f * fade);
        if (a < 4) a = 4;
        if (p->kind == 1) {
            gtaFxQuadSink(p->x, p->y, 2.0f, 3.0f, 145, 205, 255, a);
        } else {
            int r = gtaMixI(175, 255, fade);
            int g = gtaMixI(118, 212, fade);
            gtaFxQuadSink(p->x, p->y, 3.0f, 3.0f, r, g, 88, a);
        }
        n++;
    }
    return n;
}

#endif // GTA_SKY_FX_H
