// GTA far LOD silhouettes: 2-3 box proxies that still read as the
// object they replace (house = wall + roof crown, tree = trunk +
// crown, car = body + dark cabin, figure = torso + head).
// Pure C++98 for the PS2 EE toolchain, zero heap, no STL: the host
// passes every box through one callback (LodBoxSinkFn) and decides
// itself how a box becomes geometry (CpuBox in main_ps2.cpp).
//
// Conventions mirror CpuMeshInst / CpuBox in main_ps2.cpp exactly:
//   Z-up, mesh base at z = 0, +Y is the local forward axis,
//   yaw rotates local +X to (-sin yaw, cos yaw) and local +Y to
//   (cos yaw, sin yaw) (CpuBox ax0/ax1), sx/sy/sz scale the mesh,
//   tint factors follow the host rule (byte t: t ? t/128 : 1).
// Mesh dimensions (radius, halfZ) are mirrored from g_ps2Meshes in
// meshes_embedded.h so this header stays standalone; total mesh
// height is 2*halfZ*sz, which is how the box stacks below are built.
//
// Distance bands (see lodSelectBand / lodSelectBandFor):
//   BAND_FULL        full 3D mesh while near (40..68 m by kind)
//   BAND_SILHOUETTE  these 1-3 boxes up to the kind range (max 260 m)
//   BAND_CULLED      beyond the range; fog already blends to the
//                    horizon color there, so nothing pops out.
// Every emitted color is pre-blended toward the horizon color with
// a smoothstep fog factor (0 at 60 % of the kind range, 0.95 at the
// range end), mirroring frBlendFogRGB/frFogFactor in
// gta_far_render.h. The host visibility caps (meshEffMaxDist) still
// apply upstream; this module only steers full vs. silhouette.
//
// Drop-in for the host proxy emitter: adapt the sink to CpuBox
// (cen = {cx,cy,cz}, ax0/ax1 from yaw as in emitMeshProxyLod,
// hx/hy/hz copied, col = makeColor(r,g,b)) and call
// lodSilhouetteEmit from the far branch. Cost stays tiny: at most
// 3 boxes (36 tris) instead of 450+ mesh tris, so the 50 FPS EE
// budget (emitCpuMeshFast) is never at risk from far objects.
#ifndef GTA_LOD_SILHOUETTES_H
#define GTA_LOD_SILHOUETTES_H

#include <math.h>
#include <string.h>

// ---- Mesh ids (values from meshes_embedded.h, Ps2MeshId) ----------
#ifndef MESH_CAR_SEDAN
#define MESH_CAR_SEDAN 0
#endif
#ifndef MESH_CAR_VAN
#define MESH_CAR_VAN 1
#endif
#ifndef MESH_CAR_POLICE
#define MESH_CAR_POLICE 2
#endif
#ifndef MESH_CAR_HATCH
#define MESH_CAR_HATCH 3
#endif
#ifndef MESH_CAR_VAN_HD
#define MESH_CAR_VAN_HD 36
#endif
#ifndef MESH_CAR_SEDAN_HD
#define MESH_CAR_SEDAN_HD 37
#endif
#ifndef MESH_CAR_POLICE_HD
#define MESH_CAR_POLICE_HD 38
#endif
#ifndef MESH_CAR_HATCH_HD
#define MESH_CAR_HATCH_HD 39
#endif
#ifndef MESH_TREE_OAK_HD
#define MESH_TREE_OAK_HD 40
#endif
#ifndef MESH_TREE_PINE_HD
#define MESH_TREE_PINE_HD 41
#endif
#ifndef MESH_HOUSE_A_HD
#define MESH_HOUSE_A_HD 42
#endif
#ifndef MESH_HOUSE_B_HD
#define MESH_HOUSE_B_HD 43
#endif
#ifndef MESH_TREE_OAK
#define MESH_TREE_OAK 4
#endif
#ifndef MESH_TREE_PINE
#define MESH_TREE_PINE 5
#endif
#ifndef MESH_BUSH
#define MESH_BUSH 6
#endif
#ifndef MESH_ROCK
#define MESH_ROCK 7
#endif
#ifndef MESH_CHAR_FULL
#define MESH_CHAR_FULL 8
#endif
#ifndef MESH_STREET_LAMP
#define MESH_STREET_LAMP 28
#endif
#ifndef MESH_STREET_SIGN
#define MESH_STREET_SIGN 30
#endif
#ifndef MESH_HOUSE_A
#define MESH_HOUSE_A 32
#endif
#ifndef MESH_HOUSE_B
#define MESH_HOUSE_B 33
#endif
#define LOD_SIL_MESH_COUNT 36

// ---- Distance bands --------------------------------------------------
// Full-3D radius is at least 40 m in every budget state so nothing
// near the player ever degrades to boxes; the base value per kind
// (house 68 m .. lamp/sign 40 m) shrinks under tight/critical EE
// budget (factors 0.78 / 0.62, floored at 40 m).
#define LOD_SIL_BAND_FULL 0
#define LOD_SIL_BAND_SILHOUETTE 1
#define LOD_SIL_BAND_CULLED (-1)
#define LOD_SIL_FULL_FLOOR 40.0f
#define LOD_SIL_HORIZON 260.0f // farthest silhouette sight (houses)
#define LOD_SIL_FOG_MAX 0.95f  // same knee as kFogMax in main_ps2.cpp
#define LOD_SIL_FOG_START_FRAC 0.60f // fog starts at 60 % of kind range

// One silhouette box in world space: center (cx,cy,cz), yaw as in
// CpuMeshInst, half extents (hx,hy,hz), fog-blended color. cz is the
// box CENTER height (host CpuBox cen[2]), not the base.
typedef void (*LodBoxSinkFn)(float cx, float cy, float cz, float yaw,
                             float hx, float hy, float hz,
                             unsigned char r, unsigned char g,
                             unsigned char b, void *ctx);

// Mirrored g_ps2Meshes radius / halfZ per mesh id (meshes_embedded.h).
static const float lodSilMeshRadius[LOD_SIL_MESH_COUNT] = {
    2.3243f, 2.4581f, 2.3529f, 2.2030f, 2.7904f, 3.0114f,
    1.0946f, 0.9649f, 0.8992f, 0.4719f, 0.4106f, 0.5119f,
    1.2259f, 0.9067f, 0.4961f, 0.3512f, 0.6733f, 1.0339f,
    0.7268f, 1.2439f, 0.6413f, 1.0038f, 0.3509f, 1.1563f,
    0.4027f, 0.2890f, 0.3480f, 0.8155f, 2.1789f, 0.3651f,
    1.3808f, 0.5191f, 5.0691f, 4.7005f, 1.2638f, 0.8404f};
static const float lodSilMeshHalfZ[LOD_SIL_MESH_COUNT] = {
    0.7260f, 1.0520f, 0.8175f, 0.7415f, 2.7500f, 3.0000f,
    0.5500f, 0.4500f, 0.8800f, 0.4500f, 0.4000f, 0.5000f,
    0.3500f, 0.3800f, 0.4250f, 0.2100f, 0.3550f, 0.9000f,
    0.4490f, 1.0000f, 0.4000f, 0.9000f, 0.2655f, 0.3750f,
    0.2750f, 0.2750f, 0.3250f, 0.8000f, 2.1750f, 0.3545f,
    1.2000f, 0.3500f, 2.4050f, 2.2550f, 0.5780f, 0.5490f};

static float lodSilClampf(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}
static int lodSilClampi(int v, int lo, int hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

// Host tint rule as a factor: byte 0 = neutral, else t/128.
static float lodTintFactor(int t) {
    if (t <= 0) return 1.0f;
    return lodSilClampf((float)t / 128.0f, 0.0f, 2.0f);
}

// ---- Kind tables -------------------------------------------------------
// Base full-3D radius (normal budget) per kind, meters. Houses stay
// full longest because they dominate the skyline; small props flip
// first. Tight/critical budget shrink by 0.78 / 0.62 (floor 40 m).
static float lodSilhouetteFullDist(int meshId, int isTight, int isCrit) {
    float base;
    float f;
    if (meshId == MESH_HOUSE_A || meshId == MESH_HOUSE_B) base = 68.0f;
    else if (meshId == MESH_TREE_OAK || meshId == MESH_TREE_PINE || meshId == MESH_TREE_OAK_HD || meshId == MESH_TREE_PINE_HD) base = 60.0f;
    else if (meshId == MESH_CAR_SEDAN || meshId == MESH_CAR_VAN ||
             meshId == MESH_CAR_POLICE || meshId == MESH_CAR_HATCH || meshId == MESH_CAR_SEDAN_HD || meshId == MESH_CAR_VAN_HD || meshId == MESH_CAR_POLICE_HD || meshId == MESH_CAR_HATCH_HD) base = 52.0f;
    else if (meshId == MESH_CHAR_FULL) base = 44.0f;
    else if (meshId == MESH_BUSH || meshId == MESH_ROCK) base = 44.0f;
    else base = 40.0f;
    f = isCrit ? 0.62f : (isTight ? 0.78f : 1.0f);
    base *= f;
    return base < LOD_SIL_FULL_FLOOR ? LOD_SIL_FULL_FLOOR : base;
}

// Silhouette sight limit per kind (meters), mirroring the host
// meshEffMaxDist caps (house 450 in the host becomes the module
// horizon 260; the host cap still applies upstream when integrated).
static float lodSilhouetteRange(int meshId) {
    if (meshId == MESH_HOUSE_A || meshId == MESH_HOUSE_B) return LOD_SIL_HORIZON;
    if (meshId == MESH_TREE_OAK || meshId == MESH_TREE_PINE || meshId == MESH_TREE_OAK_HD || meshId == MESH_TREE_PINE_HD) return 240.0f;
    if (meshId == MESH_CAR_SEDAN || meshId == MESH_CAR_VAN ||
        meshId == MESH_CAR_POLICE || meshId == MESH_CAR_HATCH || meshId == MESH_CAR_SEDAN_HD || meshId == MESH_CAR_VAN_HD || meshId == MESH_CAR_POLICE_HD || meshId == MESH_CAR_HATCH_HD) return 160.0f;
    if (meshId == MESH_CHAR_FULL) return 130.0f;
    if (meshId == MESH_STREET_LAMP || meshId == MESH_STREET_SIGN) return 120.0f;
    return 70.0f;
}

// ---- Distance bands ----------------------------------------------------
// Band for one mesh kind at center distance dist (meters).
static int lodSelectBandFor(int meshId, float dist, int isTight, int isCrit) {
    if (dist < 0.0f) dist = 0.0f;
    if (dist > lodSilhouetteRange(meshId)) return LOD_SIL_BAND_CULLED;
    if (dist <= lodSilhouetteFullDist(meshId, isTight, isCrit)) return LOD_SIL_BAND_FULL;
    return LOD_SIL_BAND_SILHOUETTE;
}

// Generic band without a kind: full 3D to 52 m (44 m tight, 40 m
// critical), silhouettes to the 260 m horizon, then culled.
static int lodSelectBand(float dist, int isTight, int isCrit) {
    float full;
    if (dist < 0.0f) dist = 0.0f;
    if (dist > LOD_SIL_HORIZON) return LOD_SIL_BAND_CULLED;
    full = isCrit ? 40.0f : (isTight ? 44.0f : 52.0f);
    if (dist <= full) return LOD_SIL_BAND_FULL;
    return LOD_SIL_BAND_SILHOUETTE;
}

// ---- Horizon fog ---------------------------------------------------------
// Smoothstep blend factor 0..LOD_SIL_FOG_MAX between fogStart and
// fogEnd (same knee as the host fogFactor, softened so the horizon
// fade does not pump). Factor 0 = object color, max = near horizon.
static float lodSilhouetteFogFactor(float dist, float fogStart, float fogEnd) {
    float t;
    if (dist <= fogStart) return 0.0f;
    if (fogEnd <= fogStart) return LOD_SIL_FOG_MAX;
    if (dist >= fogEnd) return LOD_SIL_FOG_MAX;
    t = (dist - fogStart) / (fogEnd - fogStart);
    t = t * t * (3.0f - 2.0f * t);
    return LOD_SIL_FOG_MAX * t;
}

// Fog factor for a kind: starts at 60 % of its range, full at the
// range end, so every kind is horizon-colored exactly when culled.
static float lodSilhouetteFogFactorFor(int meshId, float dist) {
    float range = lodSilhouetteRange(meshId);
    return lodSilhouetteFogFactor(dist, range * LOD_SIL_FOG_START_FRAC, range);
}

// Blend one RGB color toward the horizon color (mirrors
// frBlendFogRGB in gta_far_render.h). Null outputs are skipped.
static void lodSilBlendFogRGB(int r, int g, int b, int horR, int horG,
                              int horB, float dist, float fogStart,
                              float fogEnd, int *outR, int *outG,
                              int *outB) {
    float f = lodSilhouetteFogFactor(dist, fogStart, fogEnd);
    float keep = 1.0f - f;
    if (outR) *outR = lodSilClampi((int)((float)r * keep + (float)horR * f + 0.5f), 0, 255);
    if (outG) *outG = lodSilClampi((int)((float)g * keep + (float)horG * f + 0.5f), 0, 255);
    if (outB) *outB = lodSilClampi((int)((float)b * keep + (float)horB * f + 0.5f), 0, 255);
}

// ---- Silhouette emit -----------------------------------------------------
typedef struct LodSilCtx {
    LodBoxSinkFn sink;
    void *ctx;
    float yaw;
    float tintR, tintG, tintB;
    float fog; // 0..LOD_SIL_FOG_MAX, computed once per object
    int horR, horG, horB;
    int count;
} LodSilCtx;

static unsigned char lodSilChan(float base, float tint, const LodSilCtx *c,
                                int horizon) {
    float v = base * tint;
    float keep = 1.0f - c->fog;
    v = v * keep + (float)horizon * c->fog;
    return (unsigned char)lodSilClampi((int)(v + 0.5f), 0, 255);
}

// Emit one stack box. useTint=0 keeps emissive/identity parts (light
// bar, lamp head, skin) from being dyed by the instance tint.
static void lodSilBox(LodSilCtx *c, float cx, float cy, float cz,
                      float hx, float hy, float hz,
                      int r, int g, int b, int useTint) {
    float tr = useTint ? c->tintR : 1.0f;
    float tg = useTint ? c->tintG : 1.0f;
    float tb = useTint ? c->tintB : 1.0f;
    if (hx < 0.01f) hx = 0.01f;
    if (hy < 0.01f) hy = 0.01f;
    if (hz < 0.01f) hz = 0.01f;
    c->sink(cx, cy, cz, c->yaw, hx, hy, hz,
            lodSilChan((float)r, tr, c, c->horR),
            lodSilChan((float)g, tg, c, c->horG),
            lodSilChan((float)b, tb, c, c->horB), c->ctx);
    c->count++;
}

// World center after a local offset (dx along local +X, dy along
// local +Y/forward), same axis convention as CpuBox ax0/ax1.
static void lodSilLocalXY(float x, float y, float yaw, float dx, float dy,
                          float *outX, float *outY) {
    float cy = cosf(yaw), sy = sinf(yaw);
    *outX = x - sy * dx + cy * dy;
    *outY = y + cy * dx + sy * dy;
}

// Boxes this kind emits (0 = unknown id). Hosts can pre-charge the
// frame budget with this before calling lodSilhouetteEmit.
static int lodSilhouetteBoxCount(int meshId) {
    if (meshId == MESH_TREE_PINE || meshId == MESH_TREE_OAK_HD || meshId == MESH_TREE_PINE_HD || meshId == MESH_CAR_POLICE) return 3;
    if (meshId == MESH_HOUSE_A || meshId == MESH_HOUSE_B ||
        meshId == MESH_TREE_OAK || meshId == MESH_CAR_SEDAN ||
        meshId == MESH_CAR_VAN || meshId == MESH_CAR_HATCH || meshId == MESH_CAR_SEDAN_HD || meshId == MESH_CAR_VAN_HD || meshId == MESH_CAR_POLICE_HD || meshId == MESH_CAR_HATCH_HD ||
        meshId == MESH_CHAR_FULL || meshId == MESH_STREET_LAMP ||
        meshId == MESH_STREET_SIGN) return 2;
    if (meshId == MESH_BUSH || meshId == MESH_ROCK) return 1;
    if (meshId >= 0 && meshId < LOD_SIL_MESH_COUNT) return 1;
    return 0;
}

// Short kind label for debug overlays and previews.
static const char *lodSilhouetteName(int meshId) {
    switch (meshId) {
        case MESH_HOUSE_A: return "house_a";
        case MESH_HOUSE_B: return "house_b";
        case MESH_TREE_OAK: return "tree_oak";
        case MESH_TREE_PINE: return "tree_pine";
        case MESH_CAR_SEDAN: return "car_sedan";
        case MESH_CAR_SEDAN_HD: return "car_sedan_hd";
        case MESH_CAR_VAN: return "car_van";
        case MESH_CAR_VAN_HD: return "car_van_hd";
        case MESH_CAR_POLICE: return "car_police";
        case MESH_CAR_POLICE_HD: return "car_police_hd";
        case MESH_CAR_HATCH: return "car_hatch";
        case MESH_CAR_HATCH_HD: return "car_hatch_hd";
        case MESH_CHAR_FULL: return "char_full";
        case MESH_STREET_LAMP: return "street_lamp";
        case MESH_STREET_SIGN: return "street_sign";
        case MESH_BUSH: return "bush";
        case MESH_ROCK: return "rock";
        default: return "prop";
    }
}

// Emit the far silhouette for one instance. (x,y,z) is the mesh base
// center, yaw/sx/sy/sz mirror CpuMeshInst, tint factors come from
// lodTintFactor (or 1,1,1), dist is the camera distance in meters,
// hor* the current horizon color (all <= 0 selects the day default
// 176,205,226). Boxes stack from z=0 to the full mesh height
// 2*halfZ*sz so the silhouette never grows or sinks when the band
// flips. Returns the number of boxes sent to the sink (0 when the
// id is unknown, the sink is null, or dist is beyond the kind range).
static int lodSilhouetteEmit(int meshId, float x, float y, float z,
                             float yaw, float sx, float sy, float sz,
                             float tintR, float tintG, float tintB,
                             float dist, int horR, int horG, int horB,
                             LodBoxSinkFn sink, void *ctx) {
    LodSilCtx c;
    float H, ox, oy;
    if (!sink) return 0;
    if (meshId < 0 || meshId >= LOD_SIL_MESH_COUNT) return 0;
    if (dist < 0.0f) dist = 0.0f;
    if (dist > lodSilhouetteRange(meshId)) return 0;
    if (sx <= 0.0f) sx = 1.0f;
    if (sy <= 0.0f) sy = 1.0f;
    if (sz <= 0.0f) sz = 1.0f;
    memset(&c, 0, sizeof(c));
    c.sink = sink; c.ctx = ctx; c.yaw = yaw;
    c.tintR = lodSilClampf(tintR, 0.0f, 2.0f);
    c.tintG = lodSilClampf(tintG, 0.0f, 2.0f);
    c.tintB = lodSilClampf(tintB, 0.0f, 2.0f);
    c.fog = lodSilhouetteFogFactorFor(meshId, dist);
    if (horR <= 0 && horG <= 0 && horB <= 0) { horR = 176; horG = 205; horB = 226; }
    c.horR = lodSilClampi(horR, 0, 255);
    c.horG = lodSilClampi(horG, 0, 255);
    c.horB = lodSilClampi(horB, 0, 255);
    H = 2.0f * lodSilMeshHalfZ[meshId] * sz;
    if (meshId == MESH_HOUSE_A || meshId == MESH_HOUSE_B) {
        float hx = 3.2f * sx, hy = 2.6f * sy;
        lodSilBox(&c, x, y, z + 0.36f * H, hx, hy, 0.36f * H,
                  188, 178, 162, 1);
        if (meshId == MESH_HOUSE_A)
            lodSilBox(&c, x, y, z + 0.79f * H, hx * 1.08f, hy * 1.08f,
                      0.14f * H, 148, 60, 44, 1);
        else
            lodSilBox(&c, x, y, z + 0.79f * H, hx * 1.08f, hy * 1.08f,
                      0.14f * H, 66, 72, 84, 1);
        return c.count;
    }
    if (meshId == MESH_TREE_OAK) {
        lodSilBox(&c, x, y, z + 0.20f * H, 0.16f * sx, 0.16f * sy,
                  0.20f * H, 96, 68, 44, 0);
        lodSilBox(&c, x, y, z + 0.68f * H, 1.45f * sx, 1.45f * sy,
                  0.30f * H, 56, 116, 50, 0);
        return c.count;
    }
    if (meshId == MESH_TREE_PINE || meshId == MESH_TREE_OAK_HD || meshId == MESH_TREE_PINE_HD) {
        lodSilBox(&c, x, y, z + 0.22f * H, 0.14f * sx, 0.14f * sy,
                  0.22f * H, 88, 62, 40, 0);
        lodSilBox(&c, x, y, z + 0.52f * H, 1.05f * sx, 1.05f * sy,
                  0.20f * H, 36, 84, 48, 0);
        lodSilBox(&c, x, y, z + 0.80f * H, 0.68f * sx, 0.68f * sy,
                  0.18f * H, 44, 96, 54, 0);
        return c.count;
    }
    if (meshId == MESH_CAR_SEDAN || meshId == MESH_CAR_HATCH || meshId == MESH_CAR_SEDAN_HD || meshId == MESH_CAR_VAN_HD || meshId == MESH_CAR_POLICE_HD || meshId == MESH_CAR_HATCH_HD ||
        meshId == MESH_CAR_VAN || meshId == MESH_CAR_POLICE) {
        float cabinHy = 1.02f * sy, cabinOff = 0.12f * sy;
        float cabinHx = 0.78f * sx;
        int br = 104, bg = 118, bb = 138;
        int cr = 32, cg = 38, cb = 50;
        float bodyHx = 0.92f * sx, bodyHy = 2.0f * sy;
        float bodyHz = 0.30f * H, bodyCz = 0.34f * H;
        float cabHz = 0.19f * H, cabCz = 0.79f * H;
        if (meshId == MESH_CAR_HATCH || meshId == MESH_CAR_SEDAN_HD || meshId == MESH_CAR_VAN_HD || meshId == MESH_CAR_POLICE_HD || meshId == MESH_CAR_HATCH_HD) {
            br = 134; bg = 108; bb = 92;
            cabinHy = 1.16f * sy; cabinOff = 0.04f * sy; cabinHx = 0.80f * sx;
        } else if (meshId == MESH_CAR_VAN) {
            br = 96; bg = 104; bb = 114;
            bodyHx = 0.94f * sx; bodyHy = 2.02f * sy;
            bodyHz = 0.26f * H; bodyCz = 0.28f * H;
            cabinHx = 0.90f * sx; cabinHy = 1.90f * sy; cabinOff = -0.04f * sy;
            cabHz = 0.28f * H; cabCz = 0.70f * H;
            cr = 192; cg = 194; cb = 188;
        } else if (meshId == MESH_CAR_POLICE) {
            br = 224; bg = 226; bb = 228;
            cr = 30; cg = 34; cb = 44;
            cabinOff = 0.10f * sy;
        }
        lodSilBox(&c, x, y, z + bodyCz, bodyHx, bodyHy, bodyHz, br, bg, bb, 1);
        lodSilLocalXY(x, y, yaw, 0.0f, cabinOff, &ox, &oy);
        lodSilBox(&c, ox, oy, z + cabCz, cabinHx, cabinHy, cabHz, cr, cg, cb, 1);
        if (meshId == MESH_CAR_POLICE)
            lodSilBox(&c, ox, oy, z + 1.0f * H, 0.52f * sx, 0.30f * sy,
                      0.05f * H, 36, 92, 255, 0);
        return c.count;
    }
    if (meshId == MESH_CHAR_FULL) {
        lodSilBox(&c, x, y, z + 0.36f * H, 0.26f * sx, 0.20f * sy,
                  0.36f * H, 150, 138, 126, 1);
        lodSilBox(&c, x, y, z + 0.86f * H, 0.155f * sx, 0.155f * sy,
                  0.14f * H, 216, 170, 132, 0);
        return c.count;
    }
    if (meshId == MESH_STREET_LAMP) {
        lodSilBox(&c, x, y, z + 0.43f * H, 0.07f * sx, 0.07f * sy,
                  0.43f * H, 84, 88, 94, 1);
        lodSilBox(&c, x, y, z + 0.92f * H, 0.30f * sx, 0.30f * sy,
                  0.08f * H, 255, 216, 144, 0);
        return c.count;
    }
    if (meshId == MESH_STREET_SIGN) {
        lodSilBox(&c, x, y, z + 0.40f * H, 0.06f * sx, 0.06f * sy,
                  0.40f * H, 84, 88, 94, 1);
        lodSilBox(&c, x, y, z + 0.80f * H, 0.66f * sx, 0.09f * sy,
                  0.20f * H, 208, 222, 236, 0);
        return c.count;
    }
    if (meshId == MESH_BUSH) {
        float hz = lodSilMeshHalfZ[meshId] * sz * 0.9f;
        lodSilBox(&c, x, y, z + hz, 0.88f * sx, 0.88f * sy, hz, 64, 112, 56, 1);
        return c.count;
    }
    if (meshId == MESH_ROCK) {
        float hz = lodSilMeshHalfZ[meshId] * sz * 0.85f;
        lodSilBox(&c, x, y, z + hz, 0.82f * sx, 0.68f * sy, hz, 130, 126, 118, 0);
        return c.count;
    }
    lodSilBox(&c, x, y, z + lodSilMeshHalfZ[meshId] * sz,
              lodSilMeshRadius[meshId] * 0.70f * sx,
              lodSilMeshRadius[meshId] * 0.70f * sy,
              lodSilMeshHalfZ[meshId] * sz, 140, 148, 164, 1);
    return c.count;
}

#endif // GTA_LOD_SILHOUETTES_H


