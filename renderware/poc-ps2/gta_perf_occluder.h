// GTA perf indoor occluder: deep-inside LAB hall culling of outdoor
// objects. Pure C++98 for the PS2 EE toolchain, zero heap use: a
// handful of static floats, no STL, no allocation.
//
// Problem (PCSX2 profile on 6b526e7): even INSIDE the LAB hall the
// renderer transformed and tested every outdoor house, tree and car
// behind the opaque brick walls (ms_mesh around 9.6 ms at
// ms_tot 19.5 ms). With the coming 1600 m x 1600 m Bramsche-Hesepe
// 1:1 map a clean indoor occluder frees roughly 6-8 ms of 50 FPS
// reserve.
//
// Hall geometry, read from main_ps2.cpp buildRoom() (lines 6571-6577
// plus caps 6580-6591), synagogue annex (lines 6738-6741) and the
// shipped portalCulled() precedent (lines 12786-12798):
//   wall thickness 0.35 m everywhere, wall height 1.15 m (syn 1.5 m)
//   north wall   center y =  8.15, length 28.4 (x -14.2 .. 14.2)
//   west wall    center x = -14.15, depth 16.4 (y -8.2 .. 8.2)
//   east wall    center x =  14.15, depth 16.4 (y -8.2 .. 8.2)
//   south wall   center y = -8.15, segments x[-14.1,-1.7],
//                [1.7,8.7] and [10.3,14.1]: main door gap x[-1.7,1.7]
//                (open wings inside at x=+-1.95, y=-7.95) and the
//                synagogue gap x[8.7,10.3] into the annex south of
//                the hall (synagogue spans x 7.1 .. 11.9,
//                y -11.65 .. -8.2, own south door gap x[8.8,10.2])
//   inner faces: x = +-13.975, y = +-7.975
//   outer faces: x = +-14.325, y = +-8.325
// playerInHall() (line 1749) uses the looser |x| <= 14.5,
// y -12.5 .. 9.5; this module activates only deep inside, with
// OCC_SAFE_MARGIN metres of clearance to every inner face, so near
// a wall or near/in the door nothing is ever falsely culled.
//
// Usage (host side, once per frame before the box/mesh loops):
//   occSetDriving(drivingBulli ? 1 : 0);
//   occBeginFrame(viewEye[0], viewEye[1], viewEye[2],
//                 viewFwd[0], viewFwd[1], portalInterior);
//   // in cpuBoxVisible / cpuMeshVisible, before any transform:
//   if (occCullOutdoorObj(b->cen[0], b->cen[1], b->rad)) return false;
//   if (occCullOutdoorMesh(m->x, m->y, meshRad)) return false; // meshes
// Counters for the profiler: occCulledBoxes() / occCulledMeshes()
// report the culls since the last occBeginFrame (which resets them).
//
// Safety contract:
// - Interior objects (walls, beds, kitchen, workbench, residents,
//   synagogue furniture) can never be culled: a cull requires the
//   object disc to lie clearly outside the expanded hall hull
//   (OCC_OBJ_MARGIN plus the object radius), which no interior disc
//   satisfies.
// - Outdoor objects south of the hall stay visible whenever their
//   disc intersects the sight wedge through the main door gap or
//   the synagogue gap (both wedges, exact disc-to-ray distance,
//   OCC_DOOR_RANGE metres from the eye, plus OCC_DOOR_SLACK), so
//   there is no black hole through the open door. The wedges are
//   built from the inner-face gap corners, which over-covers the
//   true thick-wall sight lines (over-keeping is safe).
// - North, east and west walls are closed (no gaps), so clearly
//   outside objects there are culled unconditionally, matching the
//   opaque-wall treatment of the shipped portalCulled() south rule.
// - Always-off fail-safes: eye outside the deep-inside rect (this
//   covers the door threshold, the south apron and the Bulli parked
//   outside), eye height outside [0, OCC_EYE_MAX_Z) (same 5.0 m gate
//   as portalCulled; the Bulli chase eye sits at 3.1 m but is also
//   caught by occSetDriving), portalInterior >= 0 (portal dimension
//   interiors 0..4), driving the Bulli, zero/NaN forward, NaN eye or
//   object data. Every doubt keeps the object drawn.
#ifndef GTA_PERF_OCCLUDER_H
#define GTA_PERF_OCCLUDER_H

#include <math.h>

// ---- Hall shell (metres, from buildRoom above) ----------------------
#define OCC_INNER_HX 13.975f   // inner face |x| of east/west walls
#define OCC_INNER_YN 7.975f    // inner face y of the north wall
#define OCC_INNER_YS (-7.975f) // inner face y of the south wall
#define OCC_OUTER_HX 14.325f   // outer face |x|
#define OCC_OUTER_YN 8.325f    // outer face y (north)
#define OCC_OUTER_YS (-8.325f) // outer face y (south)

// ---- Margins ---------------------------------------------------------
#define OCC_SAFE_MARGIN 2.0f   // eye must stay this far inside all walls
#define OCC_OBJ_MARGIN 2.0f    // objects must clear the hull by this + rad
#define OCC_DOOR_SLACK 0.75f   // extra disc tolerance on the door wedges
#define OCC_DOOR_RANGE 65.0f   // door sight kept up to this eye distance
#define OCC_EYE_MAX_Z 5.0f     // same gate as portalCulled (eyeZ < 5.0)
#define OCC_RAY_LEN 400.0f     // wedge ray length (past the 300 m far plane)
#define OCC_RAD_CAP 80.0f      // larger radii are treated as OCC_RAD_CAP

// ---- South wall gaps (inner-face plane y = OCC_INNER_YS) -------------
#define OCC_GAP_Y OCC_INNER_YS
#define OCC_DOOR_X0 (-1.7f)    // main south door gap x[-1.7, 1.7]
#define OCC_DOOR_X1 (1.7f)
#define OCC_SYN_X0 (8.7f)      // synagogue gap x[8.7, 10.3]
#define OCC_SYN_X1 (10.3f)

// ---- Frame state (all static, zero heap) -----------------------------
static int occOn = 0;          // 1 = deep inside, outdoor culling armed
static int occDriving = 0;     // host latch: 1 while driving the Bulli
static float occEyeX = 0.0f, occEyeY = 0.0f;
static float occFwdX = 0.0f, occFwdY = -1.0f; // normalized, for the profiler
static float occRayEx[4], occRayEy[4];       // wedge ray far endpoints
static int occHitBoxes = 0;    // culls since occBeginFrame (boxes)
static int occHitMeshes = 0;   // culls since occBeginFrame (meshes)

// Distance from point (px,py) to segment (ax,ay)-(bx,by) in 2D.
static float occSegDist(float px, float py, float ax, float ay,
                        float bx, float by) {
    float abx = bx - ax, aby = by - ay;
    float apx = px - ax, apy = py - ay;
    float len2 = abx * abx + aby * aby;
    float t = 0.0f;
    float cx, cy, dx, dy;
    if (len2 > 1e-12f) {
        t = (apx * abx + apy * aby) / len2;
        if (t < 0.0f) t = 0.0f;
        if (t > 1.0f) t = 1.0f;
    }
    cx = ax + abx * t;
    cy = ay + aby * t;
    dx = px - cx;
    dy = py - cy;
    return sqrtf(dx * dx + dy * dy);
}

// Build the four sight rays from the eye through both south gap
// corners (main door and synagogue gap) on the inner-face plane.
// Ray start is always the eye itself.
static void occBuildRays(void) {
    static const float gapX[4] = {OCC_DOOR_X0, OCC_DOOR_X1,
                                  OCC_SYN_X0, OCC_SYN_X1};
    int i;
    for (i = 0; i < 4; i++) {
        float dx = gapX[i] - occEyeX;
        float dy = OCC_GAP_Y - occEyeY;
        float len = sqrtf(dx * dx + dy * dy);
        if (len > 1e-6f) {
            occRayEx[i] = occEyeX + dx / len * OCC_RAY_LEN;
            occRayEy[i] = occEyeY + dy / len * OCC_RAY_LEN;
        } else {
            occRayEx[i] = gapX[i];
            occRayEy[i] = OCC_GAP_Y;
        }
    }
}

// 1 when the segment eye->(ox,oy) crosses the south wall plane
// inside the gap x[x0,x1] (the disc center itself is door-visible).
static int occWedgeCenterIn(float ox, float oy, float x0, float x1) {
    float dy = oy - occEyeY;
    float t, cx;
    if (oy >= OCC_GAP_Y || dy > -1e-6f) return 0;
    t = (OCC_GAP_Y - occEyeY) / dy;
    if (!(t > 0.0f && t < 1.0f)) return 0;
    cx = occEyeX + t * (ox - occEyeX);
    return (cx >= x0 && cx <= x1) ? 1 : 0;
}

// 1 when the object disc (ox,oy,rad) intersects the door sight
// wedges within OCC_DOOR_RANGE of the eye (surface distance), so it
// must stay drawn. Both south gaps count as exits; a disc visible
// through the synagogue annex is always inside the hall-gap wedge
// first, so no outside point reachable through the annex is missed.
static int occDiscInDoorView(float ox, float oy, float rad) {
    float dx = ox - occEyeX;
    float dy = oy - occEyeY;
    float dist = sqrtf(dx * dx + dy * dy);
    float limit = rad + OCC_DOOR_SLACK;
    int i;
    if (dist - rad > OCC_DOOR_RANGE) return 0;
    if (occWedgeCenterIn(ox, oy, OCC_DOOR_X0, OCC_DOOR_X1)) return 1;
    if (occWedgeCenterIn(ox, oy, OCC_SYN_X0, OCC_SYN_X1)) return 1;
    for (i = 0; i < 4; i++) {
        if (occSegDist(ox, oy, occEyeX, occEyeY,
                       occRayEx[i], occRayEy[i]) <= limit)
            return 1;
    }
    return 0;
}

// Open one frame. Returns 1 when outdoor culling is armed (eye deep
// inside the closed hall), 0 when everything must stay drawn.
// fwdX/fwdY need only a direction (zero/NaN disarms, fail-safe).
// portalInterior follows main_ps2.cpp: -1 outdoors, 0..4 inside a
// portal dimension (any value >= 0 disarms here).
static int occBeginFrame(float eyeX, float eyeY, float eyeZ,
                         float fwdX, float fwdY, int portalInterior) {
    float fl, safeHx, safeYn, safeYs;
    occOn = 0;
    occHitBoxes = 0;
    occHitMeshes = 0;
    occEyeX = eyeX;
    occEyeY = eyeY;
    if (!(eyeX == eyeX) || !(eyeY == eyeY) || !(eyeZ == eyeZ)) return 0;
    fl = sqrtf(fwdX * fwdX + fwdY * fwdY);
    if (!(fl > 1e-6f)) return 0;
    occFwdX = fwdX / fl;
    occFwdY = fwdY / fl;
    if (portalInterior >= 0) return 0;
    if (occDriving) return 0;
    if (!(eyeZ >= 0.0f && eyeZ < OCC_EYE_MAX_Z)) return 0;
    safeHx = OCC_INNER_HX - OCC_SAFE_MARGIN;
    safeYn = OCC_INNER_YN - OCC_SAFE_MARGIN;
    safeYs = OCC_INNER_YS + OCC_SAFE_MARGIN;
    if (eyeX < -safeHx || eyeX > safeHx) return 0;
    if (eyeY < safeYs || eyeY > safeYn) return 0;
    occBuildRays();
    occOn = 1;
    return 1;
}

// Host latch: call with the Bulli driving state before occBeginFrame.
// While set, no object is ever culled (chase camera behind the Bulli
// must never lose outdoor geometry).
static void occSetDriving(int driving) {
    occDriving = driving ? 1 : 0;
}

static int occIsActive(void) { return occOn; }
static int occCulledBoxes(void) { return occHitBoxes; }
static int occCulledMeshes(void) { return occHitMeshes; }

// Shared core: 1 = surely occluded by the hall shell, skip the
// object (saves its transform and draw). Every doubt returns 0.
static int occCullCore(float ox, float oy, float rad, int isMesh) {
    float hx, hyn, hys;
    int outE, outW, outN, outS;
    if (!occOn) return 0;
    if (!(ox == ox) || !(oy == oy) || !(rad == rad)) return 0;
    if (rad < 0.0f) rad = 0.0f;
    if (rad > OCC_RAD_CAP) rad = OCC_RAD_CAP;
    hx = OCC_OUTER_HX + OCC_OBJ_MARGIN;
    hyn = OCC_OUTER_YN + OCC_OBJ_MARGIN;
    hys = OCC_OUTER_YS - OCC_OBJ_MARGIN;
    outE = (ox + rad < -hx);
    outW = (ox - rad > hx);
    outN = (oy - rad > hyn);
    outS = (oy + rad < hys);
    if (!outE && !outW && !outN && !outS) return 0; // touches hall hull: keep
    if (outS && occDiscInDoorView(ox, oy, rad)) return 0; // door sight: keep
    if (isMesh) occHitMeshes++;
    else occHitBoxes++;
    return 1;
}

// Cull test for one outdoor CPU box (center ox,oy, footprint rad).
static int occCullOutdoorObj(float ox, float oy, float rad) {
    return occCullCore(ox, oy, rad, 0);
}

// Cull test for one outdoor mesh instance (center ox,oy, radius rad).
static int occCullOutdoorMesh(float ox, float oy, float rad) {
    return occCullCore(ox, oy, rad, 1);
}

#endif // GTA_PERF_OCCLUDER_H
