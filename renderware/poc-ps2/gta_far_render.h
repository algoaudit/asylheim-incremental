// GTA far-render engine: static 2D spatial grid, cone + distance
// culling, three-stage LOD and a per-frame triangle budget keeper.
// Pure C++98 for the PS2 EE toolchain, zero heap use: every store is
// a fixed static array and every list is an intrusive chain through
// those arrays (cache friendly, constant-time cell lookup).
//
// World coverage: X [-350 m .. +1450 m], Y [-1250 m .. +550 m],
// split into a 36 x 36 lattice of 50 m cells (1296 cells, 1800 m x
// 1800 m, zero extra RAM versus the old symmetric lattice). The
// real 1:1 Bramsche-Hesepe world spans x [-250..1350], y
// [-1150..450]; the shifted origin leaves 100 m margin on every
// side, so no world object is clamped at the east/south rim.
//
// Per frame the caller opens one query (frQueryBegin) with camera
// position, 2D forward unit vector, cosine of the half field of
// view and the draw range, then walks candidates with
// frQueryNextItem. Only cells inside the draw range whose center
// passes the cone test (dot(cellDir, camFwd) + pad/dist >=
// cosHalfFov, pad = half cell diagonal) are visited. Each item is
// handed out once per query (frame stamp de-duplicates items that
// span several cells). Exact per-object frustum tests stay with the
// host renderer; the grid is a pure pre-filter and never draws.
//
// LOD bands (San Andreas style, adaptive near threshold):
//   FR_LOD_NEAR  0 .. frNearDist()   full detail, host mesh or boxes
//   FR_LOD_MID   .. frMidDist()      silhouette/roof/road ribbon proxy
//   FR_LOD_FAR   .. item maxDist     landmark silhouette, heavy fog
// Beyond the item maxDist (or the global far draw range) the item
// is culled. Fog blending (frBlendFogRGB) eases every far object
// toward the horizon color so silhouettes never pop in.
//
// Triangle costs per kind follow the real mesh sizes of this game
// (house full mesh 240 tris, oak 250 tris) and the host proxy boxes
// (about 12 visible tris per building, 2 per road quad).
#ifndef GTA_FAR_RENDER_H
#define GTA_FAR_RENDER_H

#include <math.h>

// ---- World lattice --------------------------------------------------
#define FR_MIN_X (-350.0f)
#define FR_MIN_Y (-1250.0f)
#define FR_WORLD_SIZE 1800.0f
#define FR_WORLD_SIZE_X 1800.0f
#define FR_WORLD_SIZE_Y 1800.0f
#define FR_WORLD_MAX_X (FR_MIN_X + FR_WORLD_SIZE_X)
#define FR_WORLD_MAX_Y (FR_MIN_Y + FR_WORLD_SIZE_Y)
#define FR_CELL_SIZE 50.0f
#define FR_GRID_N 36
#define FR_CELL_COUNT 1296
#define FR_CELL_PAD 35.3553f // half diagonal of one 50 m cell

#define FR_MAX_ITEMS 4096
// Macro-only 1:1 world measured 1004 items / 9072 entries; 16384
// leaves safe headroom for the village bestand items on top.
#define FR_MAX_ENTRIES 16384

// ---- LOD bands and draw ranges (meters) -----------------------------
#define FR_LOD_NEAR 0
#define FR_LOD_MID 1
#define FR_LOD_FAR 2
#define FR_LOD_CULLED (-1)

#define FR_NEAR_BASE 75.0f
#define FR_NEAR_MIN 55.0f
#define FR_MID_BASE 220.0f
#define FR_MID_MIN 150.0f
#define FR_FAR_MAX 480.0f
#define FR_DRAW_DEFAULT 450.0f // far sight used when a query passes 0

// ---- Frame triangle budget (50 FPS keeper) --------------------------
#define FR_TRI_BUDGET 2800
#define FR_TRI_TARGET 2590 // keeper stops below the 2600 proof line

// ---- Item kinds ------------------------------------------------------
#define FR_KIND_BUILDING 0
#define FR_KIND_ROAD 1
#define FR_KIND_TREE 2
#define FR_KIND_PROP 3
#define FR_KIND_BOX 4
#define FR_KIND_MESH 5
#define FR_KIND_LANDMARK 6
#define FR_KIND_COUNT 7

// Cone cosine for the host view: viewOutcode uses tan(halfH)=0.7711
// and tan(halfV)=0.5398, diagonal half angle cos is about 0.728.
// 0.70 keeps a small safety margin for pitched views.
#define FR_TAN_HHALF 0.7711f
#define FR_COS_CONE 0.20f

typedef struct FrItem {
    float x, y;
    float radius;  // footprint radius in meters (cell overlap)
    float maxDist; // hard sight limit for this item
    int kind;
    int refIdx;    // host index: cpuBox, cpuMesh or world object id
    int triNear, triMid, triFar;
} FrItem;

typedef struct FrEntry {
    int itemIdx;
    int next; // next entry index in the same cell, -1 = end
} FrEntry;

// Default triangle costs (near/mid/far) and sight limits per kind.
static const int frKindTriNear[FR_KIND_COUNT] = {240, 2, 250, 80, 12, 240, 24};
static const int frKindTriMid[FR_KIND_COUNT] = {12, 2, 12, 6, 12, 12, 12};
static const int frKindTriFar[FR_KIND_COUNT] = {4, 2, 2, 0, 4, 4, 6};
static const float frKindMaxDist[FR_KIND_COUNT] =
    {480.0f, 420.0f, 240.0f, 150.0f, 480.0f, 480.0f, 480.0f};

// ---- Grid storage (all static, zero heap) ---------------------------
static FrItem frItems[FR_MAX_ITEMS];
static int frNumItems = 0;
static FrEntry frEntries[FR_MAX_ENTRIES];
static int frNumEntries = 0;
static int frCellHead[FR_CELL_COUNT];
static int frItemStamp[FR_MAX_ITEMS];
static int frStampFrame = 0;
static int frDroppedInserts = 0;

// ---- Query state -----------------------------------------------------
static float frQCamX = 0.0f, frQCamY = 0.0f;
static float frQFwdX = 1.0f, frQFwdY = 0.0f;
static float frQCosHalf = FR_COS_CONE;
static float frQMaxDist = FR_DRAW_DEFAULT;
static int frQCx0 = 0, frQCx1 = -1, frQCy0 = 0, frQCy1 = -1;
static int frQCurCx = 0, frQCurCy = 0, frQCurEntry = -1;
static int frQCellReady = 0;
static int frStatScanned = 0, frStatVisited = 0, frStatCandidates = 0;

// ---- Budget keeper state ---------------------------------------------
static float frNearDistNow = FR_NEAR_BASE;
static float frMidDistNow = FR_MID_BASE;
static float frTierScaleNow = 1.0f;
static int frBudgetTris = 0;
static int frBudgetItems = 0;
static int frLastFrameTris = 0;
static int frLastFrameBoxes = 0;

static float frClampf(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}
static int frClampi(int v, int lo, int hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

// ---- Cell math ---------------------------------------------------------
static int frCellCoordX(float w) {
    int c = (int)((w - FR_MIN_X) / FR_CELL_SIZE);
    return frClampi(c, 0, FR_GRID_N - 1);
}
static int frCellCoordY(float w) {
    int c = (int)((w - FR_MIN_Y) / FR_CELL_SIZE);
    return frClampi(c, 0, FR_GRID_N - 1);
}
static int frCellIndex(int cx, int cy) {
    return frClampi(cy, 0, FR_GRID_N - 1) * FR_GRID_N +
           frClampi(cx, 0, FR_GRID_N - 1);
}
static float frCellCenterX(int cx) {
    return FR_MIN_X + ((float)cx + 0.5f) * FR_CELL_SIZE;
}
static float frCellCenterY(int cy) {
    return FR_MIN_Y + ((float)cy + 0.5f) * FR_CELL_SIZE;
}
static int frNumCells(void) { return FR_CELL_COUNT; }
static int frItemCount(void) { return frNumItems; }
static int frEntryCount(void) { return frNumEntries; }
static int frDroppedCount(void) { return frDroppedInserts; }
static const FrItem *frGetItem(int idx) {
    if (idx < 0 || idx >= frNumItems) return NULL;
    return &frItems[idx];
}
static int frCellItemCount(int cx, int cy) {
    int n = 0;
    int e = frCellHead[frCellIndex(cx, cy)];
    while (e >= 0 && n < FR_MAX_ENTRIES) { n++; e = frEntries[e].next; }
    return n;
}

// ---- Grid build (once at boot) -----------------------------------------
static void frGridReset(void) {
    int i;
    for (i = 0; i < FR_CELL_COUNT; i++) frCellHead[i] = -1;
    for (i = 0; i < FR_MAX_ITEMS; i++) frItemStamp[i] = 0;
    frNumItems = 0;
    frNumEntries = 0;
    frStampFrame = 0;
    frDroppedInserts = 0;
    frStatScanned = 0; frStatVisited = 0; frStatCandidates = 0;
    frQCurEntry = -1; frQCellReady = 0;
}

// Insert one world object. The footprint [x-radius, x+radius] may span
// several cells; one entry per touched cell is chained into that
// cell list. Returns the item index or -1 when the pools are full.
static int frGridInsertItem(int kind, int refIdx, float x, float y,
                            float radius, int triNear, int triMid,
                            int triFar, float maxDist) {
    FrItem *it;
    int idx, cx0, cx1, cy0, cy1, cx, cy;
    if (frNumItems >= FR_MAX_ITEMS) { frDroppedInserts++; return -1; }
    if (kind < 0 || kind >= FR_KIND_COUNT) kind = FR_KIND_BUILDING;
    if (radius < 0.0f) radius = 0.0f;
    idx = frNumItems++;
    it = &frItems[idx];
    it->x = x; it->y = y; it->radius = radius;
    it->maxDist = maxDist > 0.0f ? maxDist : frKindMaxDist[kind];
    it->kind = kind; it->refIdx = refIdx;
    it->triNear = triNear; it->triMid = triMid; it->triFar = triFar;
    frItemStamp[idx] = 0;
    cx0 = frCellCoordX(x - radius); cx1 = frCellCoordX(x + radius);
    cy0 = frCellCoordY(y - radius); cy1 = frCellCoordY(y + radius);
    for (cy = cy0; cy <= cy1; cy++) {
        for (cx = cx0; cx <= cx1; cx++) {
            int cell, e;
            if (frNumEntries >= FR_MAX_ENTRIES) {
                frDroppedInserts++;
                continue;
            }
            cell = frCellIndex(cx, cy);
            e = frNumEntries++;
            frEntries[e].itemIdx = idx;
            frEntries[e].next = frCellHead[cell];
            frCellHead[cell] = e;
        }
    }
    return idx;
}

// Insert with the per-kind default costs and sight limit.
static int frInsertDefault(int kind, int refIdx, float x, float y,
                           float radius) {
    int k = frClampi(kind, 0, FR_KIND_COUNT - 1);
    return frGridInsertItem(kind, refIdx, x, y, radius,
                            frKindTriNear[k], frKindTriMid[k],
                            frKindTriFar[k], frKindMaxDist[k]);
}

// ---- Fog ---------------------------------------------------------------
static float frFogFactor(float dist, float fogStart, float fogEnd) {
    float span;
    if (fogEnd <= fogStart) return dist >= fogEnd ? 1.0f : 0.0f;
    if (dist <= fogStart) return 0.0f;
    if (dist >= fogEnd) return 1.0f;
    span = fogEnd - fogStart;
    return (dist - fogStart) / span;
}

static int frFogChan(int c, int horizon, float f) {
    float v = (float)c * (1.0f - f) + (float)horizon * f + 0.5f;
    return frClampi((int)v, 0, 255);
}

// Atmospheric blend toward the horizon color. Factor 0 keeps the
// object color, factor 1 yields the pure horizon color.
static void frBlendFogRGB(int r, int g, int b, int horR, int horG,
                          int horB, float dist, float fogStart,
                          float fogEnd, int *outR, int *outG, int *outB) {
    float f = frFogFactor(dist, fogStart, fogEnd);
    *outR = frFogChan(r, horR, f);
    *outG = frFogChan(g, horG, f);
    *outB = frFogChan(b, horB, f);
}

// ---- LOD + budget --------------------------------------------------------
static float frNearDist(void) { return frNearDistNow; }
static float frMidDist(void) { return frMidDistNow; }
static float frTierScale(void) { return frTierScaleNow; }
static int frBudgetTrisNow(void) { return frBudgetTris; }
static int frLastTris(void) { return frLastFrameTris; }
static int frLastBoxes(void) { return frLastFrameBoxes; }

static float frEffDist(const FrItem *it, float dist) {
    float d = dist - it->radius;
    return d > 0.0f ? d : 0.0f;
}

// LOD band for one item at center distance dist (meters).
static int frLodForDist(const FrItem *it, float dist) {
    float eff = frEffDist(it, dist);
    float limit = it->maxDist;
    if (limit > FR_DRAW_DEFAULT) limit = FR_DRAW_DEFAULT;
    if (eff > limit) return FR_LOD_CULLED;
    if (eff <= frNearDistNow) return FR_LOD_NEAR;
    if (eff <= frMidDistNow) return FR_LOD_MID;
    if (it->triFar <= 0) return FR_LOD_CULLED;
    return FR_LOD_FAR;
}

static int frLodTris(const FrItem *it, int lod) {
    if (lod == FR_LOD_NEAR) return it->triNear;
    if (lod == FR_LOD_MID) return it->triMid;
    if (lod == FR_LOD_FAR) return it->triFar;
    return 0;
}

static void frBudgetBeginFrame(void) {
    frBudgetTris = 0;
    frBudgetItems = 0;
}

// Decide the LOD for one item and charge the frame budget. When the
// wanted band would pass the triangle target, the item demotes one
// band at a time (near to mid to far) and is skipped only when even
// the far silhouette no longer fits. Returns 1 when drawn.
static int frBudgetFit(const FrItem *it, float dist, int *outLod,
                       int *outTris) {
    int lod = frLodForDist(it, dist);
    int cost;
    *outLod = lod;
    *outTris = 0;
    if (lod == FR_LOD_CULLED) return 0;
    cost = frLodTris(it, lod);
    while (cost > 0 && frBudgetTris + cost > FR_TRI_TARGET &&
           lod < FR_LOD_FAR) {
        lod++;
        cost = frLodTris(it, lod);
    }
    if (cost <= 0) { *outLod = FR_LOD_CULLED; return 0; }
    if (frBudgetTris + cost > FR_TRI_TARGET) {
        *outLod = FR_LOD_CULLED;
        return 0;
    }
    *outLod = lod;
    *outTris = cost;
    frBudgetTris += cost;
    frBudgetItems++;
    return 1;
}

// Manual charge for host-side geometry (boxes/meshes already drawn).
static void frBudgetCharge(int tris, int items) {
    frBudgetTris += tris;
    frBudgetItems += items;
}

// End-of-frame adaptation: heavy frames pull the near/mid bands and
// the box tier scale down smoothly, light frames recover toward the
// base values. Never steps, so the picture does not pump.
static void frBudgetEndFrame(int drawnTris, int drawnBoxes) {
    frLastFrameTris = drawnTris;
    frLastFrameBoxes = drawnBoxes;
    if (drawnTris > 5400) {
        frNearDistNow = frClampf(frNearDistNow - 4.0f, FR_NEAR_MIN, FR_NEAR_BASE);
        frMidDistNow = frClampf(frMidDistNow - 6.0f, FR_MID_MIN, FR_MID_BASE);
        frTierScaleNow = frClampf(frTierScaleNow - 0.04f, 0.82f, 1.0f);
    } else if (drawnTris > 4200) {
        frNearDistNow = frClampf(frNearDistNow - 1.5f, FR_NEAR_MIN, FR_NEAR_BASE);
        frMidDistNow = frClampf(frMidDistNow - 2.5f, FR_MID_MIN, FR_MID_BASE);
        frTierScaleNow = frClampf(frTierScaleNow - 0.02f, 0.82f, 1.0f);
    } else {
        frNearDistNow = frClampf(frNearDistNow + 2.0f, FR_NEAR_MIN, FR_NEAR_BASE);
        frMidDistNow = frClampf(frMidDistNow + 3.0f, FR_MID_MIN, FR_MID_BASE);
        frTierScaleNow = frClampf(frTierScaleNow + 0.04f, 0.82f, 1.0f);
    }
}

// ---- Per-frame cone + distance query -------------------------------------
static int frStatScannedCells(void) { return frStatScanned; }
static int frStatVisitedCells(void) { return frStatVisited; }
static int frStatCandidateItems(void) { return frStatCandidates; }

static float frDist2D(float x0, float y0, float x1, float y1) {
    float dx = x1 - x0, dy = y1 - y0;
    return sqrtf(dx * dx + dy * dy);
}

// Open one query. fwdX/fwdY need not be normalized (zero falls back
// to +X). maxDist 0 selects FR_DRAW_DEFAULT. cosHalf is the cosine
// of the (diagonal) half field of view, FR_COS_CONE for this game.
static void frQueryBegin(float camX, float camY, float fwdX, float fwdY,
                         float cosHalf, float maxDist) {
    float fl = sqrtf(fwdX * fwdX + fwdY * fwdY);
    int ccx, ccy, r, i;
    if (fl < 1e-6f) { fwdX = 1.0f; fwdY = 0.0f; fl = 1.0f; }
    frQCamX = camX; frQCamY = camY;
    frQFwdX = fwdX / fl; frQFwdY = fwdY / fl;
    frQCosHalf = cosHalf;
    frQMaxDist = maxDist > 0.0f ? maxDist : FR_DRAW_DEFAULT;
    if (frQMaxDist > FR_FAR_MAX) frQMaxDist = FR_FAR_MAX;
    ccx = frCellCoordX(camX); ccy = frCellCoordY(camY);
    r = (int)(frQMaxDist / FR_CELL_SIZE) + 1;
    frQCx0 = ccx - r < 0 ? 0 : ccx - r;
    frQCx1 = ccx + r > FR_GRID_N - 1 ? FR_GRID_N - 1 : ccx + r;
    frQCy0 = ccy - r < 0 ? 0 : ccy - r;
    frQCy1 = ccy + r > FR_GRID_N - 1 ? FR_GRID_N - 1 : ccy + r;
    frQCurCx = frQCx0; frQCurCy = frQCy0;
    frQCurEntry = -1; frQCellReady = 0;
    frStatScanned = 0; frStatVisited = 0; frStatCandidates = 0;
    frStampFrame++;
    if (frStampFrame <= 0 || frStampFrame > 1000000000) {
        for (i = 0; i < FR_MAX_ITEMS; i++) frItemStamp[i] = 0;
        frStampFrame = 1;
    }
}

// Advance to the next cell inside draw range and the camera cone.
// Cell test: distance from camera to the cell center minus the cell
// pad must stay within maxDist, and dot(cellDir, camFwd) + pad/dist
// must reach cosHalf (rewritten as dot >= cosHalf - pad/dist, with
// the pad covering half the diagonal so edge cells never pop).
static int frQueryAdvanceCell(void) {
    float reach = frQMaxDist + FR_CELL_PAD;
    float reach2 = reach * reach;
    while (frQCurCy <= frQCy1) {
        while (frQCurCx <= frQCx1) {
            float cx = frCellCenterX(frQCurCx);
            float cy = frCellCenterY(frQCurCy);
            float dx = cx - frQCamX, dy = cy - frQCamY;
            int curCx = frQCurCx, curCy = frQCurCy;
            float d2 = dx * dx + dy * dy;
            frQCurCx++;
            frStatScanned++;
            if (d2 > reach2) continue;
            if (d2 > 55.0f * 55.0f) {
                float d = sqrtf(d2);
                float dot = (dx * frQFwdX + dy * frQFwdY) / d;
                if (dot < frQCosHalf - FR_CELL_PAD / d) continue;
            }
            frStatVisited++;
            frQCurEntry = frCellHead[frCellIndex(curCx, curCy)];
            frQCellReady = 1;
            return 1;
        }
        frQCurCx = frQCx0;
        frQCurCy++;
    }
    return 0;
}

// Next candidate item index, or -1 when the query is exhausted.
// Items spanning several cells are returned once (frame stamp).
// The returned item still needs the host exact frustum test; the
// grid guarantees only range, cone and de-duplication.
static int frQueryNextItem(void) {
    for (;;) {
        int e, idx;
        const FrItem *it;
        float dx, dy, dist;
        if (!frQCellReady) {
            if (!frQueryAdvanceCell()) return -1;
        }
        e = frQCurEntry;
        if (e < 0) {
            frQCellReady = 0;
            continue;
        }
        frQCurEntry = frEntries[e].next;
        idx = frEntries[e].itemIdx;
        if (idx < 0 || idx >= frNumItems) continue;
        if (frItemStamp[idx] == frStampFrame) continue;
        frItemStamp[idx] = frStampFrame;
        it = &frItems[idx];
        dx = it->x - frQCamX; dy = it->y - frQCamY;
        dist = sqrtf(dx * dx + dy * dy);
        if (dist - it->radius > frQMaxDist) continue;
        if (dist > 42.0f && dist > it->radius) {
            float dot = (dx * frQFwdX + dy * frQFwdY) / dist;
            if (dot < frQCosHalf - it->radius / dist) continue;
        }
        frStatCandidates++;
        return idx;
    }
}

// Center distance of an item from a point (meters).
static float frItemDistance(int idx, float x, float y) {
    const FrItem *it = frGetItem(idx);
    if (it == NULL) return -1.0f;
    return frDist2D(x, y, it->x, it->y);
}

#endif // GTA_FAR_RENDER_H
