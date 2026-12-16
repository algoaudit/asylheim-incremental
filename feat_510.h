// feat_510.h - Fernsicht II (Spur A/B): Tageszeit-Nebel bis 305 m,
// Cull 320 m (nachts 250 m), schlanke Fernsilhouetten statt
// Proxy-Kaesten, Ditherband am LOD-Wechsel. Eingebunden in
// main_ps2.cpp direkt vor fogFactor(); die Dreiecks-Emitter
// (pushTriView/pushTriViewTex) und emitMeshProxyLod werden hier
// vordeklariert und spaeter in derselben TU definiert. Texturen
// laufen ueber die 502-Buckets (bestehende IDs, kein neuer Slot).
#ifndef FEAT510_H
#define FEAT510_H

static void pushTriView(const float a[3], const float b[3], const float c[3],
                        const float outN[3], int r, int g, int bl);
static void pushTriViewTex(const float a[3], const float b[3], const float c[3],
                           const float ua[2], const float ub[2], const float uc[2],
                           const float outN[3], int r, int g, int bl, int tex,
                           int baseR, int baseG, int baseB,
                           float invBaseR, float invBaseG, float invBaseB);
static void invBase506(int baseR, int baseG, int baseB, float *ir, float *ig, float *ib);
static void emitMeshProxyLod(const CpuMeshInst *m);
static void toView(const float w[3], float v[3]);
static void tree440Face(const float a[3], const float b[3], const float c[3],
                        const float nv[3], float nd,
                        int br, int bg, int bb,
                        float scaleR, float scaleG, float scaleB);

// Nebelrampe je Bild (gesetzt in feat510UpdateFog aus nightAmt):
// Start 125 m (Basis), Vollnebel Tag 305 m / Nacht 235 m (510-Fix4).
static float s_fogStart510 = 125.0f;
static float s_fogInvSpan510 = 1.0f / 170.0f;
// Dynamische Cull-Weite: Tag 320 m, Nacht 250 m (Vollnebel 235 m).
static float s_cull510 = 320.0f;
// LOD-Dither: s_keep510 = Anteil der Vollmodell-Dreiecke im Band.
static float s_keep510 = 1.0f;
static unsigned int s_ditherSeed510 = 0;

static void feat510UpdateFog(void) {
    float n = nightAmt;
    if (n < 0.0f) n = 0.0f;
    else if (n > 1.0f) n = 1.0f;
    float start = 125.0f; // 510-Fix4: Basis-Start (Bisektion Himmel)
    float full = 305.0f - 70.0f * n;
    s_fogStart510 = start;
    s_fogInvSpan510 = 1.0f / (full - start);
    s_cull510 = 320.0f - 70.0f * n;
}

// Screen-door je Dreieck: stabiler Hash aus Objekt-Seed und
// Dreiecksindex, Schwelle aus der Distanz (s_keep510). Bei
// s_keep510>=1 (ausserhalb des Bandes) kein Verwerfen.
static bool feat510TriDrop(int ti) {
    if (s_keep510 >= 1.0f) return false;
    unsigned int h = s_ditherSeed510 ^ (unsigned int)(ti + 1) * 2654435761u;
    h ^= h >> 13;
    h *= 1274126177u;
    return (int)((h >> 24) & 0xffu) >= (int)(s_keep510 * 255.0f);
}

static unsigned int feat510ObjHash(const CpuMeshInst *m) {
    return (unsigned int)((int)(m->x * 12.9898f + m->y * 78.233f +
                                m->z * 37.719f) * 2654435761u);
}

// Farbton je Flaeche wie 389: dayAmb + Sonne * 0.42 * max(N.sonne,0).
static void feat510FaceColor(const float nW[3], int br, int bg, int bb,
                             float sR, float sG, float sB,
                             int *r, int *g, int *b) {
    float nd = nW[0] * daySunDir[0] + nW[1] * daySunDir[1] +
               nW[2] * daySunDir[2];
    if (nd < 0.0f) nd = 0.0f;
    float shade = dayAmb + daySunI * 0.42f * nd;
    *r = (int)((float)br * sR * shade);
    *g = (int)((float)bg * sG * shade);
    *b = (int)((float)bb * sB * shade);
    if (*r < 0) *r = 0; else if (*r > 255) *r = 255;
    if (*g < 0) *g = 0; else if (*g > 255) *g = 255;
    if (*b < 0) *b = 0; else if (*b > 255) *b = 255;
}

static void feat510WorldNormal(float cy, float sy, float nx, float ny,
                               float nz, float out[3]) {
    out[0] = -sy * nx + cy * ny;
    out[1] = cy * nx + sy * ny;
    out[2] = nz;
}

static void feat510Local510(const CpuMeshInst *m, float cy, float sy,
                            float lx, float ly, float lz, float out[3]) {
    out[0] = m->x - sy * lx + cy * ly;
    out[1] = m->y + cy * lx + sy * ly;
    out[2] = m->z + lz;
}

// Texturquad (Welt-Ecken) mit Flaechenlicht wie emitPrismTri389.
static void feat510QuadTex510(const float a[3], const float b[3],
                              const float c[3], const float d[3],
                              const float ua[2], const float ub[2],
                              const float uc[2], const float ud[2],
                              const float nW[3], int br, int bg, int bb,
                              float sR, float sG, float sB, int tex) {
    int r, g, bl;
    feat510FaceColor(nW, br, bg, bb, sR, sG, sB, &r, &g, &bl);
    float av[3], bv[3], cv[3], dv[3], nv[3];
    toView(a, av); toView(b, bv); toView(c, cv); toView(d, dv);
    nv[0] = nW[0] * viewRight[0] + nW[1] * viewRight[1] + nW[2] * viewRight[2];
    nv[1] = nW[0] * viewUp[0] + nW[1] * viewUp[1] + nW[2] * viewUp[2];
    nv[2] = nW[0] * viewFwd[0] + nW[1] * viewFwd[1] + nW[2] * viewFwd[2];
    float ir510, ig510, ib510;
    invBase506(br, bg, bb, &ir510, &ig510, &ib510); // 510-Fix3: 497-Signatur
    pushTriViewTex(av, bv, cv, ua, ub, uc, nv, r, g, bl, tex, br, bg, bb, ir510, ig510, ib510);
    pushTriViewTex(av, cv, dv, ua, uc, ud, nv, r, g, bl, tex, br, bg, bb, ir510, ig510, ib510);
}

// Untexturiertes Quad (Welt-Ecken) mit Flaechenlicht.
static void feat510QuadFlat510(const float a[3], const float b[3],
                               const float c[3], const float d[3],
                               const float nW[3], int br, int bg, int bb,
                               float sR, float sG, float sB) {
    int r, g, bl;
    feat510FaceColor(nW, br, bg, bb, sR, sG, sB, &r, &g, &bl);
    float av[3], bv[3], cv[3], dv[3], nv[3];
    toView(a, av); toView(b, bv); toView(c, cv); toView(d, dv);
    nv[0] = nW[0] * viewRight[0] + nW[1] * viewRight[1] + nW[2] * viewRight[2];
    nv[1] = nW[0] * viewUp[0] + nW[1] * viewUp[1] + nW[2] * viewUp[2];
    nv[2] = nW[0] * viewFwd[0] + nW[1] * viewFwd[1] + nW[2] * viewFwd[2];
    pushTriView(av, bv, cv, nv, r, g, bl);
    pushTriView(av, cv, dv, nv, r, g, bl);
}

// Achsbox ohne Boden: 5 Quads (Seiten, Front, Heck, Decke).
// Achsen ax0 (Breite) und ax1 (Laenge) normiert angenommen.
static void feat510BoxFlat510(const float ax0[3], const float ax1[3],
                              float cx, float cy, float hx, float hy,
                              float z0, float z1, int br, int bg, int bb,
                              float sR, float sG, float sB) {
    float c[8][3];
    for (int i = 0; i < 8; i++) {
        float u = (i & 1) ? hx : -hx;
        float v = (i & 2) ? hy : -hy;
        float z = (i & 4) ? z1 : z0;
        c[i][0] = cx + ax0[0] * u + ax1[0] * v;
        c[i][1] = cy + ax0[1] * u + ax1[1] * v;
        c[i][2] = z;
    }
    float n[3];
    float up[3] = {0.0f, 0.0f, 1.0f};
    n[0] = -ax0[0]; n[1] = -ax0[1]; n[2] = 0.0f;
    feat510QuadFlat510(c[0], c[2], c[6], c[4], n, br, bg, bb, sR, sG, sB);
    n[0] = ax0[0]; n[1] = ax0[1];
    feat510QuadFlat510(c[1], c[5], c[7], c[3], n, br, bg, bb, sR, sG, sB);
    n[0] = -ax1[0]; n[1] = -ax1[1]; n[2] = 0.0f;
    feat510QuadFlat510(c[0], c[4], c[5], c[1], n, br, bg, bb, sR, sG, sB);
    n[0] = ax1[0]; n[1] = ax1[1];
    feat510QuadFlat510(c[2], c[3], c[7], c[6], n, br, bg, bb, sR, sG, sB);
    feat510QuadFlat510(c[4], c[6], c[7], c[5], up, br, bg, bb, sR, sG, sB);
}

// Fernsilhouette fuer Haeuser/Scheune nur ueber 224 m (alt: Cull).
// Masse wie 475-Fernform minus ~7 cm, aber ohne Oeffnungen und
// ohne Box-Koerper: Waende zweizeilig mit Sockel, Dach, Giebel.
static void emitFarHouse510(const CpuMeshInst *m) {
    float hxW, hyW, wallTop, ridgeZ;
    int wallTex, roofTex, roofR, roofG, roofB, wallR, wallG, wallB;
    int id = m->meshId;
    if (id == MESH_HOUSE_A) {
        hxW = 3.73f; hyW = 3.02f; wallTop = 2.50f; ridgeZ = 5.02f;
        wallTex = TEX_PLASTER; roofTex = TEX_ROOF;
        roofR = 96; roofG = 94; roofB = 92; wallR = 206; wallG = 196; wallB = 182;
    } else if (id == MESH_HOUSE_A_HD) {
        hxW = 3.68f; hyW = 2.98f; wallTop = 2.65f; ridgeZ = 4.74f;
        wallTex = TEX_PLASTER; roofTex = TEX_ROOF;
        roofR = 96; roofG = 94; roofB = 92; wallR = 206; wallG = 196; wallB = 182;
    } else if (id == MESH_HOUSE_B) {
        hxW = 3.66f; hyW = 2.43f; wallTop = 2.95f; ridgeZ = 4.72f;
        wallTex = TEX_BRICK; roofTex = TEX_METAL;
        roofR = 92; roofG = 94; roofB = 104; wallR = 206; wallG = 196; wallB = 182;
    } else if (id == MESH_HOUSE_B_HD) {
        hxW = 3.61f; hyW = 2.40f; wallTop = 3.08f; ridgeZ = 4.44f;
        wallTex = TEX_BRICK; roofTex = TEX_METAL;
        roofR = 92; roofG = 94; roofB = 104; wallR = 206; wallG = 196; wallB = 182;
    } else { // MESH_BARN
        hxW = 6.32f; hyW = 3.71f; wallTop = 3.30f; ridgeZ = 5.62f;
        wallTex = TEX_WOOD; roofTex = TEX_METAL;
        roofR = 88; roofG = 102; roofB = 94; wallR = 150; wallG = 84; wallB = 62;
    }
    float hx = hxW * m->sx, hy = hyW * m->sy;
    float wt = wallTop * m->sz, rz = ridgeZ * m->sz;
    float cy = cosf(m->yaw), sy = sinf(m->yaw);
    float tintR = m->tr ? (float)m->tr / 128.0f : 1.0f;
    float tintG = m->tg ? (float)m->tg / 128.0f : 1.0f;
    float tintB = m->tb ? (float)m->tb / 128.0f : 1.0f;
    unsigned int mh = feat510ObjHash(m);
    float vary = 0.94f + 0.12f * (float)((mh >> 8) & 0xffu) / 255.0f;
    float sR = tintR * dayLightR * vary;
    float sG = tintG * dayLightG * vary;
    float sB = tintB * dayLightB * vary;
    int savedCap = s_triSoftCap;
    if (meshIsBuildingSilhouette(id)) s_triSoftCap = kTriBudget;
    // Ecken: 0..3 Fuss, 4..7 Traufe, 8/9 Firstenden (lokal).
    float P[10][3];
    feat510Local510(m, cy, sy, -hx, -hy, 0.0f, P[0]);
    feat510Local510(m, cy, sy, hx, -hy, 0.0f, P[1]);
    feat510Local510(m, cy, sy, hx, hy, 0.0f, P[2]);
    feat510Local510(m, cy, sy, -hx, hy, 0.0f, P[3]);
    feat510Local510(m, cy, sy, -hx, -hy, wt, P[4]);
    feat510Local510(m, cy, sy, hx, -hy, wt, P[5]);
    feat510Local510(m, cy, sy, hx, hy, wt, P[6]);
    feat510Local510(m, cy, sy, -hx, hy, wt, P[7]);
    feat510Local510(m, cy, sy, -hx, 0.0f, rz, P[8]);
    feat510Local510(m, cy, sy, hx, 0.0f, rz, P[9]);
    float nrm[4][3]; // 0:-Y 1:+X 2:+Y 3:-X (Seitenreihenfolge unten)
    feat510WorldNormal(cy, sy, 0.0f, -1.0f, 0.0f, nrm[0]);
    feat510WorldNormal(cy, sy, 1.0f, 0.0f, 0.0f, nrm[1]);
    feat510WorldNormal(cy, sy, 0.0f, 1.0f, 0.0f, nrm[2]);
    feat510WorldNormal(cy, sy, -1.0f, 0.0f, 0.0f, nrm[3]);
    // Waende: Sockelzeile (Stein) + Oberwand (Putz/Ziegel/Holz).
    // Seiten in Umlaufreihenfolge 0(-Y) 1(+X) 2(+Y) 3(-X).
    static const float k510Uv00[2] = {0.0f, 0.0f};
    static const float k510Uv10[2] = {1.0f, 0.0f};
    static const float k510Uv11[2] = {1.0f, 1.0f};
    static const float k510Uv01[2] = {0.0f, 1.0f};
    static const float k510UvTop[2] = {0.5f, 1.0f};
    for (int s = 0; s < 4; s++) {
        int i0 = (s == 0 ? 0 : s == 1 ? 1 : s == 2 ? 2 : 3);
        int i1 = (s == 0 ? 1 : s == 1 ? 2 : s == 2 ? 3 : 0);
        // Texturquads (510-Fix3, Bisektion): flache Quads liessen
        // den Himmel dunkel werden; Wand einzeilig wie Fix2.
        int top0 = i0 + 4, top1 = i1 + 4;
        feat510QuadTex510(P[i0], P[i1], P[top1], P[top0],
                          k510Uv00, k510Uv10, k510Uv11, k510Uv01,
                          nrm[s], wallR, wallG, wallB, sR, sG, sB,
                          wallTex); // 510-Fix3: Wand einzeilig texturiert
    }
    // Dachschraegen + Giebel wie emitGable389 (UV/Wicklung).
    float dzSlope = rz - wt;
    float slopeLen = sqrtf(hy * hy + dzSlope * dzSlope);
    float nSlope[2][3];
    float invS = 1.0f / (slopeLen > 1e-6f ? slopeLen : 1.0f);
    feat510WorldNormal(cy, sy, 0.0f, -dzSlope * invS, hy * invS, nSlope[0]);
    feat510WorldNormal(cy, sy, 0.0f, dzSlope * invS, hy * invS, nSlope[1]);
    feat510QuadTex510(P[4], P[5], P[9], P[8],
                      k510Uv00, k510Uv10, k510Uv11, k510Uv01,
                      nSlope[0], roofR, roofG, roofB, sR, sG, sB, roofTex);
    feat510QuadTex510(P[7], P[6], P[9], P[8],
                      k510Uv00, k510Uv10, k510Uv11, k510Uv01,
                      nSlope[1], roofR, roofG, roofB, sR, sG, sB, roofTex);
    float giR510, giG510, giB510;
    invBase506(wallR, wallG, wallB, &giR510, &giG510, &giB510); // 510-Fix3
    float av[3], bv[3], cv2[3];
    toView(P[4], av); toView(P[7], bv); toView(P[8], cv2); // 510-Fix3: Giebel mit Textur
    int gr, gg, gb;
    feat510FaceColor(nrm[3], wallR, wallG, wallB, sR, sG, sB, &gr, &gg, &gb);
    float nv[3];
    nv[0] = nrm[3][0] * viewRight[0] + nrm[3][1] * viewRight[1] + nrm[3][2] * viewRight[2];
    nv[1] = nrm[3][0] * viewUp[0] + nrm[3][1] * viewUp[1] + nrm[3][2] * viewUp[2];
    nv[2] = nrm[3][0] * viewFwd[0] + nrm[3][1] * viewFwd[1] + nrm[3][2] * viewFwd[2];
    pushTriViewTex(av, bv, cv2, k510Uv00, k510Uv10, k510UvTop, nv, gr, gg, gb, wallTex, wallR, wallG, wallB, giR510, giG510, giB510);
    toView(P[5], av); toView(P[6], bv); toView(P[9], cv2);
    feat510FaceColor(nrm[1], wallR, wallG, wallB, sR, sG, sB, &gr, &gg, &gb);
    nv[0] = nrm[1][0] * viewRight[0] + nrm[1][1] * viewRight[1] + nrm[1][2] * viewRight[2];
    nv[1] = nrm[1][0] * viewUp[0] + nrm[1][1] * viewUp[1] + nrm[1][2] * viewUp[2];
    nv[2] = nrm[1][0] * viewFwd[0] + nrm[1][1] * viewFwd[1] + nrm[1][2] * viewFwd[2];
    pushTriViewTex(av, bv, cv2, k510Uv00, k510Uv10, k510UvTop, nv, gr, gg, gb, wallTex, wallR, wallG, wallB, giR510, giG510, giB510);
    s_triSoftCap = savedCap;
}

// Mittlere Karosseriefarbe je Mesh (flaechengewichtet, einmalig).
static unsigned char s_carAvg510[64][3];
static bool s_carAvgDone510[64];
static void feat510CarAvgFor(int id) {
    if (id < 0 || id >= 64 || s_carAvgDone510[id]) return;
    s_carAvgDone510[id] = true;
    s_carAvg510[id][0] = 140; s_carAvg510[id][1] = 148; s_carAvg510[id][2] = 164;
    if (id >= MESH_COUNT) return;
    const Ps2MeshDef *d = &g_ps2Meshes[id];
    float sr = 0.0f, sg = 0.0f, sb = 0.0f, sw = 0.0f;
    for (int ti = 0; ti < d->tCount; ti++) {
        const Ps2MeshTri *tt = &g_ps2MeshTris[d->tOff + ti];
        int ia = (int)tt->a - d->vOff, ib = (int)tt->b - d->vOff,
            ic = (int)tt->c - d->vOff;
        if (ia < 0 || ib < 0 || ic < 0 || ia >= d->vCount ||
            ib >= d->vCount || ic >= d->vCount) continue;
        const Ps2MeshVert *va = &g_ps2MeshVerts[d->vOff + ia];
        const Ps2MeshVert *vb = &g_ps2MeshVerts[d->vOff + ib];
        const Ps2MeshVert *vc = &g_ps2MeshVerts[d->vOff + ic];
        float ux = (float)vb->x - (float)va->x;
        float uy = (float)vb->y - (float)va->y;
        float uz = (float)vb->z - (float)va->z;
        float vx = (float)vc->x - (float)va->x;
        float vy = (float)vc->y - (float)va->y;
        float vz2 = (float)vc->z - (float)va->z;
        float cx2 = uy * vz2 - uz * vy;
        float cy2 = uz * vx - ux * vz2;
        float cz2 = ux * vy - uy * vx;
        float wgt = cx2 * cx2 + cy2 * cy2 + cz2 * cz2 + 1.0f;
        int lum = (int)tt->r + (int)tt->g + (int)tt->b_col;
        if (lum < 54) continue; // Reifen/Schatten aus der Lackfarbe halten
        sr += (float)tt->r * wgt; sg += (float)tt->g * wgt;
        sb += (float)tt->b_col * wgt; sw += wgt;
    }
    if (sw > 0.0f) {
        int r = (int)(sr / sw * 1.25f);
        int g = (int)(sg / sw * 1.25f);
        int b = (int)(sb / sw * 1.25f);
        s_carAvg510[id][0] = (unsigned char)(r > 255 ? 255 : r);
        s_carAvg510[id][1] = (unsigned char)(g > 255 ? 255 : g);
        s_carAvg510[id][2] = (unsigned char)(b > 255 ? 255 : b);
    }
}

// Geformter Auto-Proxy statt Einfarbe-Box: Karosserie + Kabine
// in den Proxy-Massen, Lack aus der Mesh-Mittelfarbe mal Tint.
static void emitFarCar510(const CpuMeshInst *m) {
    feat510CarAvgFor(m->meshId);
    float cy = cosf(m->yaw), sy = sinf(m->yaw);
    float ax0[3] = {-sy, cy, 0.0f};
    float ax1[3] = {cy, sy, 0.0f};
    float tintR = m->tr ? (float)m->tr / 128.0f : 1.0f;
    float tintG = m->tg ? (float)m->tg / 128.0f : 1.0f;
    float tintB = m->tb ? (float)m->tb / 128.0f : 1.0f;
    float sR = tintR * dayLightR, sG = tintG * dayLightG, sB = tintB * dayLightB;
    const Ps2MeshDef *d = &g_ps2Meshes[m->meshId];
    float hx = 0.95f * m->sx;
    float hy = 2.05f * m->sy;
    float hTot = 2.0f * d->halfZ * m->sz;
    if (hTot < 0.8f) hTot = 0.8f;
    int id = m->meshId;
    int br = (id >= 0 && id < 64) ? s_carAvg510[id][0] : 140;
    int bg = (id >= 0 && id < 64) ? s_carAvg510[id][1] : 148;
    int bb = (id >= 0 && id < 64) ? s_carAvg510[id][2] : 164;
    float bodyTop = m->z + hTot * 0.58f;
    float bodyBot = m->z + hTot * 0.10f;
    feat510BoxFlat510(ax0, ax1, m->x, m->y, hx, hy, bodyBot, bodyTop,
                      br, bg, bb, sR, sG, sB);
    float cabHx = hx * 0.82f, cabHy = hy * 0.52f;
    float cabCx = m->x + ax1[0] * hy * 0.06f;
    float cabCy = m->y + ax1[1] * hy * 0.06f;
    feat510BoxFlat510(ax0, ax1, cabCx, cabCy, cabHx, cabHy,
                      bodyTop - hTot * 0.06f, m->z + hTot * 0.97f,
                      46, 58, 74, sR, sG, sB);
}

// Figuren-Proxy als Dreiklang (Beine/Oberteil/Kopf) statt
// Einfarbe-Box; Masse aus der bisherigen Proxy-Hoehe.
static void emitFarFigure510(const CpuMeshInst *m) {
    float cy = cosf(m->yaw), sy = sinf(m->yaw);
    float ax0[3] = {-sy, cy, 0.0f};
    float ax1[3] = {cy, sy, 0.0f};
    float tintR = m->tr ? (float)m->tr / 128.0f : 1.0f;
    float tintG = m->tg ? (float)m->tg / 128.0f : 1.0f;
    float tintB = m->tb ? (float)m->tb / 128.0f : 1.0f;
    float sR = tintR * dayLightR, sG = tintG * dayLightG, sB = tintB * dayLightB;
    const Ps2MeshDef *d = &g_ps2Meshes[m->meshId];
    float hTot = 2.0f * d->halfZ * m->sz;
    if (hTot < 1.0f) hTot = 1.7f * m->sz;
    float z0 = m->z;
    feat510BoxFlat510(ax0, ax1, m->x, m->y, 0.17f * m->sx, 0.13f * m->sy,
                      z0, z0 + hTot * 0.45f, 52, 48, 44, sR, sG, sB);
    feat510BoxFlat510(ax0, ax1, m->x, m->y, 0.21f * m->sx, 0.14f * m->sy,
                      z0 + hTot * 0.42f, z0 + hTot * 0.78f,
                      118, 110, 128, sR, sG, sB);
    feat510BoxFlat510(ax0, ax1, m->x, m->y, 0.12f * m->sx, 0.12f * m->sy,
                      z0 + hTot * 0.76f, z0 + hTot, 196, 158, 122, sR, sG, sB);
}

// Ultra-Fernbaum ueber 200 m: Stamm-Quad (A-Ebene), Kronen-
// Trapez auf A- und B-Ebene, zwei Spitztriangel = hoechstens
// 8 Dreiecke (440-Form ist 24+). Masse/Farben wie 440.
static void emitTreeUltraFar510(const CpuMeshInst *m) {
    int id = m->meshId;
    int pine = (id == MESH_TREE_PINE || id == MESH_TREE_PINE_HD) ? 1 : 0;
    if (m->sx <= 0.001f || m->sy <= 0.001f || m->sz <= 0.001f) return;
    if (numCpuTris >= s_triSoftCap) return;
    float ax = viewRight[0], ay = viewRight[1];
    float bx = -ay, by = ax;
    if (bx * viewFwd[0] + by * viewFwd[1] < 0.0f) { bx = -bx; by = -by; }
    float Av[3], Bv[3], Zv[3];
    Av[0] = ax * viewRight[0] + ay * viewRight[1] + viewRight[2] * viewRight[2];
    Av[1] = ax * viewUp[0] + ay * viewUp[1] + viewRight[2] * viewUp[2];
    Av[2] = ax * viewFwd[0] + ay * viewFwd[1] + viewRight[2] * viewFwd[2];
    Bv[0] = bx * viewRight[0] + by * viewRight[1];
    Bv[1] = bx * viewUp[0] + by * viewUp[1];
    Bv[2] = bx * viewFwd[0] + by * viewFwd[1];
    Zv[0] = viewRight[2]; Zv[1] = viewUp[2]; Zv[2] = viewFwd[2];
    float sunA = daySunDir[0] * ax + daySunDir[1] * ay
        + daySunDir[2] * viewRight[2];
    float sunB = daySunDir[0] * bx + daySunDir[1] * by;
    float baseV[3];
    float baseW[3] = {m->x, m->y, m->z};
    toView(baseW, baseV);
    float tintR = m->tr ? (float)m->tr / 128.0f : 1.0f;
    float tintG = m->tg ? (float)m->tg / 128.0f : 1.0f;
    float tintB = m->tb ? (float)m->tb / 128.0f : 1.0f;
    unsigned int mhash = (unsigned int)((int)(m->x * 12.9898f
        + m->y * 78.233f + m->z * 37.719f)) * 2654435761u;
    float objVary = 0.94f + 0.12f * (float)((mhash >> 8) & 0xffu) / 255.0f;
    float scaleR = tintR * dayLightR * objVary;
    float scaleG = tintG * dayLightG * objVary;
    float scaleB = tintB * dayLightB * objVary;
    float zBot = (pine ? 1.90f : 2.30f) * m->sz;
    float rBotX = (pine ? 1.00f : 1.45f) * m->sx;
    float rBotY = (pine ? 1.00f : 1.45f) * m->sy;
    float zTop = (pine ? 4.50f : 4.60f) * m->sz;
    float rTopX = (pine ? 0.48f : 0.55f) * m->sx;
    float rTopY = (pine ? 0.48f : 0.55f) * m->sy;
    float tipZ = (pine ? 5.95f : 5.48f) * m->sz;
    float footR = (pine ? 0.30f : 0.35f) * m->sx;
    float topR = (pine ? 0.20f : 0.22f) * m->sx;
    float trunkTopZ = (pine ? 1.95f : 2.65f) * m->sz; // 510-Fix7: Kiefer-Stamm in die Krone (kein Schlitz)
    int cr = pine ? 36 : 56, cg = pine ? 78 : 106, cb = pine ? 40 : 46;
    float P[4][3];
    P[0][0] = baseV[0] - Av[0] * footR; P[0][1] = baseV[1] - Av[1] * footR; P[0][2] = baseV[2] - Av[2] * footR;
    P[1][0] = baseV[0] + Av[0] * footR; P[1][1] = baseV[1] + Av[1] * footR; P[1][2] = baseV[2] + Av[2] * footR;
    P[2][0] = baseV[0] + Av[0] * topR + Zv[0] * trunkTopZ; P[2][1] = baseV[1] + Av[1] * topR + Zv[1] * trunkTopZ; P[2][2] = baseV[2] + Av[2] * topR + Zv[2] * trunkTopZ;
    P[3][0] = baseV[0] - Av[0] * topR + Zv[0] * trunkTopZ; P[3][1] = baseV[1] - Av[1] * topR + Zv[1] * trunkTopZ; P[3][2] = baseV[2] - Av[2] * topR + Zv[2] * trunkTopZ;
    tree440Face(P[0], P[1], P[2], Av, -sunB, 84, 54, 31, scaleR, scaleG, scaleB);
    tree440Face(P[0], P[2], P[3], Av, -sunB, 84, 54, 31, scaleR, scaleG, scaleB);
    P[0][0] = baseV[0] - Av[0] * rBotX + Zv[0] * zBot; P[0][1] = baseV[1] - Av[1] * rBotX + Zv[1] * zBot; P[0][2] = baseV[2] - Av[2] * rBotX + Zv[2] * zBot;
    P[1][0] = baseV[0] + Av[0] * rBotX + Zv[0] * zBot; P[1][1] = baseV[1] + Av[1] * rBotX + Zv[1] * zBot; P[1][2] = baseV[2] + Av[2] * rBotX + Zv[2] * zBot;
    P[2][0] = baseV[0] + Av[0] * rTopX + Zv[0] * zTop; P[2][1] = baseV[1] + Av[1] * rTopX + Zv[1] * zTop; P[2][2] = baseV[2] + Av[2] * rTopX + Zv[2] * zTop;
    P[3][0] = baseV[0] - Av[0] * rTopX + Zv[0] * zTop; P[3][1] = baseV[1] - Av[1] * rTopX + Zv[1] * zTop; P[3][2] = baseV[2] - Av[2] * rTopX + Zv[2] * zTop;
    tree440Face(P[0], P[1], P[2], Av, sunA, cr, cg, cb, scaleR, scaleG, scaleB);
    tree440Face(P[0], P[2], P[3], Av, sunA, cr, cg, cb, scaleR, scaleG, scaleB);
    float tipA[3] = {baseV[0] + Zv[0] * tipZ, baseV[1] + Zv[1] * tipZ, baseV[2] + Zv[2] * tipZ};
    tree440Face(P[3], P[2], tipA, Av, sunA * 0.6f + 0.2f, cr, cg, cb, scaleR, scaleG, scaleB);
    P[0][0] = baseV[0] - Bv[0] * rBotY + Zv[0] * zBot; P[0][1] = baseV[1] - Bv[1] * rBotY + Zv[1] * zBot; P[0][2] = baseV[2] - Bv[2] * rBotY + Zv[2] * zBot;
    P[1][0] = baseV[0] + Bv[0] * rBotY + Zv[0] * zBot; P[1][1] = baseV[1] + Bv[1] * rBotY + Zv[1] * zBot; P[1][2] = baseV[2] + Bv[2] * rBotY + Zv[2] * zBot;
    P[2][0] = baseV[0] + Bv[0] * rTopY + Zv[0] * zTop; P[2][1] = baseV[1] + Bv[1] * rTopY + Zv[1] * zTop; P[2][2] = baseV[2] + Bv[2] * rTopY + Zv[2] * zTop;
    P[3][0] = baseV[0] - Bv[0] * rTopY + Zv[0] * zTop; P[3][1] = baseV[1] - Bv[1] * rTopY + Zv[1] * zTop; P[3][2] = baseV[2] - Bv[2] * rTopY + Zv[2] * zTop;
    tree440Face(P[0], P[1], P[2], Bv, sunB, cr, cg, cb, scaleR, scaleG, scaleB);
    tree440Face(P[0], P[2], P[3], Bv, sunB, cr, cg, cb, scaleR, scaleG, scaleB);
    tree440Face(P[3], P[2], tipA, Bv, sunB * 0.6f + 0.2f, cr, cg, cb, scaleR, scaleG, scaleB);
}


static bool feat510IsShapedCar(int id) {
    return id == MESH_CAR_SEDAN || id == MESH_CAR_HATCH ||
           id == MESH_CAR_POLICE || id == MESH_CAR_SEDAN_HD ||
           id == MESH_CAR_HATCH_HD || id == MESH_CAR_POLICE_HD;
}
static bool feat510IsFarHouse(int id) {
    return id == MESH_HOUSE_A || id == MESH_HOUSE_B ||
           id == MESH_HOUSE_A_HD || id == MESH_HOUSE_B_HD ||
           id == MESH_BARN;
}


// Geformte Proxys fuer Traktor/Anhaenger statt der generischen
// Einheitsbox (Farbklotz, 514-Inventur): Fahrgestell dunkel,
// Aufbau in der Lack-Mittelfarbe wie beim Auto-Proxy.
static void emitFarTractor510(const CpuMeshInst *m) {
    feat510CarAvgFor(m->meshId);
    float cy = cosf(m->yaw), sy = sinf(m->yaw);
    float ax0[3] = {-sy, cy, 0.0f};
    float ax1[3] = {cy, sy, 0.0f};
    float tintR = m->tr ? (float)m->tr / 128.0f : 1.0f;
    float tintG = m->tg ? (float)m->tg / 128.0f : 1.0f;
    float tintB = m->tb ? (float)m->tb / 128.0f : 1.0f;
    float sR = tintR * dayLightR, sG = tintG * dayLightG, sB = tintB * dayLightB;
    const Ps2MeshDef *d = &g_ps2Meshes[m->meshId];
    float hTot = 2.0f * d->halfZ * m->sz;
    if (hTot < 1.2f) hTot = 2.6f * m->sz;
    int id = m->meshId;
    int br = (id >= 0 && id < 64) ? s_carAvg510[id][0] : 120;
    int bg = (id >= 0 && id < 64) ? s_carAvg510[id][1] : 110;
    int bb = (id >= 0 && id < 64) ? s_carAvg510[id][2] : 90;
    float z0 = m->z;
    feat510BoxFlat510(ax0, ax1, m->x, m->y, 1.02f * m->sx, 1.85f * m->sy,
                      z0, z0 + hTot * 0.36f, 38, 38, 40, sR, sG, sB);
    float hcX = m->x + ax1[0] * (0.55f * m->sy), hcY = m->y + ax1[1] * (0.55f * m->sy);
    feat510BoxFlat510(ax0, ax1, hcX, hcY, 0.92f * m->sx, 1.25f * m->sy,
                      z0 + hTot * 0.30f, z0 + hTot * 0.64f, br, bg, bb, sR, sG, sB);
    float kbX = m->x - ax1[0] * (0.85f * m->sy), kbY = m->y - ax1[1] * (0.85f * m->sy);
    feat510BoxFlat510(ax0, ax1, kbX, kbY, 0.95f * m->sx, 0.78f * m->sy,
                      z0 + hTot * 0.52f, z0 + hTot * 0.98f, br, bg, bb, sR, sG, sB);
}

static void emitFarTrailer510(const CpuMeshInst *m) {
    float cy = cosf(m->yaw), sy = sinf(m->yaw);
    float ax0[3] = {-sy, cy, 0.0f};
    float ax1[3] = {cy, sy, 0.0f};
    float tintR = m->tr ? (float)m->tr / 128.0f : 1.0f;
    float tintG = m->tg ? (float)m->tg / 128.0f : 1.0f;
    float tintB = m->tb ? (float)m->tb / 128.0f : 1.0f;
    float sR = tintR * dayLightR, sG = tintG * dayLightG, sB = tintB * dayLightB;
    const Ps2MeshDef *d = &g_ps2Meshes[m->meshId];
    float hTot = 2.0f * d->halfZ * m->sz;
    if (hTot < 0.8f) hTot = 1.6f * m->sz;
    float z0 = m->z;
    feat510BoxFlat510(ax0, ax1, m->x, m->y, 0.94f * m->sx, 2.10f * m->sy,
                      z0, z0 + hTot * 0.30f, 42, 42, 44, sR, sG, sB);
    feat510BoxFlat510(ax0, ax1, m->x, m->y, 1.00f * m->sx, 2.20f * m->sy,
                      z0 + hTot * 0.28f, z0 + hTot * 0.58f, 122, 98, 72, sR, sG, sB);
    feat510BoxFlat510(ax0, ax1, m->x, m->y, 0.92f * m->sx, 2.05f * m->sy,
                      z0 + hTot * 0.58f, z0 + hTot * 0.82f, 134, 122, 104, sR, sG, sB);
}

// Einheitlicher Proxy-Einstieg fuer LOD-Band und Fernband.
static void emitMeshProxy510(const CpuMeshInst *m, float vz) {
    int id = m->meshId;
    if (id == MESH_CHAR_FULL) { emitFarFigure510(m); return; }
    if (id == MESH_TRACTOR) { emitFarTractor510(m); return; } // 510: kein Farbklotz-Fallback (514)
    if (id == MESH_TRAILER) { emitFarTrailer510(m); return; } // 510: kein Farbklotz-Fallback (514)
    if (feat510IsShapedCar(id)) { emitFarCar510(m); return; }
    if (vz > 200.0f && (id == MESH_TREE_OAK || id == MESH_TREE_PINE || id == MESH_TREE_OAK_HD || id == MESH_TREE_PINE_HD)) { emitTreeUltraFar510(m); return; }
    if (vz > 224.0f && feat510IsFarHouse(id)) { emitFarHouse510(m); return; }
    emitMeshProxyLod(m);
}

#endif // FEAT510_H

