// feat_510.h - Fernsicht Schritt 1 (klein): geformte Traktor-/
// Anhaenger-Proxys statt Farbklotz, Ultra-Baum ueber 200 m,
// Fern-Haus-Silhouette (510c: flach, 224-300 m, nur Haeuser).
// Nebel/Cull/Far und
// LOD-Dither bleiben Basis (Ausweitung gab Himmelfehler + Kosten,
// Bisektion s. BERICHT_510). Eingebunden in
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

// Fernsilhouette fuer Haeuser/Scheune ueber 224 m (510c): flach,
// untexturiert, nur kameraseitige Flaechen (hoechstens 9 Dreiecke
// je Haus: 2 Waende, Dachschraenge, Giebel). View-Z je Ecke auf
// 240 m geklemmt: Projektion (x/z) unveraendert, kFarZ 246 m gilt
// fuer alles andere weiter; Nebel bei 240 m = Vollnebel (Basis ab
// 210 m), Silhouette also in Horizontfarbe eingeblendet.
// Wicklungen nach Review H1 korrigiert: Wand-Quads, Dach 0 und
// Giebel +X gegenueber der 510-Fassung gedreht (Normale gleich).
static void emitFarQuad510c(const float a[3], const float b[3],
                            const float c[3], const float d[3],
                            const float nW[3], int br, int bg, int bb,
                            float sR, float sG, float sB) {
    float nv[3];
    nv[0] = nW[0] * viewRight[0] + nW[1] * viewRight[1] + nW[2] * viewRight[2];
    nv[1] = nW[0] * viewUp[0] + nW[1] * viewUp[1] + nW[2] * viewUp[2];
    nv[2] = nW[0] * viewFwd[0] + nW[1] * viewFwd[1] + nW[2] * viewFwd[2];
    if (nv[0] * a[0] + nv[1] * a[1] + nv[2] * a[2] >= 0.0f) return; // Rueckseite (wie pushTriView)
    int r, g, bl;
    feat510FaceColor(nW, br, bg, bb, sR, sG, sB, &r, &g, &bl);
    pushTriView(a, b, c, nv, r, g, bl);
    pushTriView(a, c, d, nv, r, g, bl);
}

static void emitFarTri510c(const float a[3], const float b[3], const float c[3],
                           const float nW[3], int br, int bg, int bb,
                           float sR, float sG, float sB) {
    float nv[3];
    nv[0] = nW[0] * viewRight[0] + nW[1] * viewRight[1] + nW[2] * viewRight[2];
    nv[1] = nW[0] * viewUp[0] + nW[1] * viewUp[1] + nW[2] * viewUp[2];
    nv[2] = nW[0] * viewFwd[0] + nW[1] * viewFwd[1] + nW[2] * viewFwd[2];
    if (nv[0] * a[0] + nv[1] * a[1] + nv[2] * a[2] >= 0.0f) return;
    int r, g, bl;
    feat510FaceColor(nW, br, bg, bb, sR, sG, sB, &r, &g, &bl);
    pushTriView(a, b, c, nv, r, g, bl);
}

static void emitFarHouse510(const CpuMeshInst *m) {
    float hxW, hyW, wallTop, ridgeZ;
    int roofR, roofG, roofB, wallR, wallG, wallB;
    int id = m->meshId;
    if (id == MESH_HOUSE_A) {
        hxW = 3.73f; hyW = 3.02f; wallTop = 2.50f; ridgeZ = 5.02f;
        roofR = 96; roofG = 94; roofB = 92; wallR = 206; wallG = 196; wallB = 182;
    } else if (id == MESH_HOUSE_A_HD) {
        hxW = 3.68f; hyW = 2.98f; wallTop = 2.65f; ridgeZ = 4.74f;
        roofR = 96; roofG = 94; roofB = 92; wallR = 206; wallG = 196; wallB = 182;
    } else if (id == MESH_HOUSE_B) {
        hxW = 3.66f; hyW = 2.43f; wallTop = 2.95f; ridgeZ = 4.72f;
        roofR = 92; roofG = 94; roofB = 104; wallR = 206; wallG = 196; wallB = 182;
    } else if (id == MESH_HOUSE_B_HD) {
        hxW = 3.61f; hyW = 2.40f; wallTop = 3.08f; ridgeZ = 4.44f;
        roofR = 92; roofG = 94; roofB = 104; wallR = 206; wallG = 196; wallB = 182;
    } else if (id == MESH_HOUSE_C_HD) { // 572: fehlte, fiel auf BARN-Masse
        hxW = 3.75f; hyW = 2.83f; wallTop = 2.69f; ridgeZ = 4.74f;
        roofR = 96; roofG = 94; roofB = 92; wallR = 206; wallG = 196; wallB = 182;
    } else { // MESH_BARN
        hxW = 6.32f; hyW = 3.71f; wallTop = 3.30f; ridgeZ = 5.62f;
        roofR = 88; roofG = 102; roofB = 94; wallR = 150; wallG = 84; wallB = 62;
    }
    // Harte Obergrenze je Bild (Far-Liste tiefensortiert: naechste
    // Fernhaeuser zuerst). Reset am Ruecksprung von numCpuTris.
    static int s_farHouseN510c = 0;
    static int s_farHouseLast510c = -1;
    if (numCpuTris < s_farHouseLast510c) s_farHouseN510c = 0;
    s_farHouseLast510c = numCpuTris;
    if (s_farHouseN510c >= 24) return;
    s_farHouseN510c++;
    if (!(m->sx >= 0.05f && m->sx <= 8.0f && m->sy >= 0.05f && m->sy <= 8.0f &&
          m->sz >= 0.05f && m->sz <= 8.0f)) return; // 510c-Wache: Fehl-Skale nie emittieren
    float hx = hxW * m->sx, hy = hyW * m->sy;
    float wt = wallTop * m->sz, rz = ridgeZ * m->sz;
    if (!m->yawOkC || m->yawKeyC != m->yaw) { m->yawCosC = cosf(m->yaw); m->yawSinC = sinf(m->yaw); m->yawKeyC = m->yaw; m->yawOkC = 1; } // 510e: Trig-Cache statt libm je Haus
    float cy = m->yawCosC, sy = m->yawSinC;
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
    // Ecken: 0..3 Fuss, 4..7 Traufe, 8/9 Firstenden (lokal), dann
    // View-Raum mit Z-Klemme 240 m (s. Kopfkommentar).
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
    float V[10][3];
    for (int i = 0; i < 10; i++) {
        toView(P[i], V[i]);
        if (V[i][2] > 240.0f) {
            float s510c = 240.0f / V[i][2];
            V[i][0] *= s510c; V[i][1] *= s510c; V[i][2] = 240.0f;
        } else if (V[i][2] < 1.0f) { s_triSoftCap = savedCap; return; }
        if (!(V[i][2] >= 20.0f) || fabsf(V[i][0]) > V[i][2] * 1.3f ||
            fabsf(V[i][1]) > V[i][2] * 1.0f) { s_triSoftCap = savedCap; return; } // 510c-Wache: NaN/Riesen-Ecke
    }
    float nrm[4][3]; // 0:-Y 1:+X 2:+Y 3:-X (Seitenreihenfolge unten)
    feat510WorldNormal(cy, sy, 0.0f, -1.0f, 0.0f, nrm[0]);
    feat510WorldNormal(cy, sy, 1.0f, 0.0f, 0.0f, nrm[1]);
    feat510WorldNormal(cy, sy, 0.0f, 1.0f, 0.0f, nrm[2]);
    feat510WorldNormal(cy, sy, -1.0f, 0.0f, 0.0f, nrm[3]);
    // Waende einzeilig (H1-Wicklung: P[i1],P[i0],P[top0],P[top1]).
    for (int s = 0; s < 4; s++) {
        int i0 = (s == 0 ? 0 : s == 1 ? 1 : s == 2 ? 2 : 3);
        int i1 = (s == 0 ? 1 : s == 1 ? 2 : s == 2 ? 3 : 0);
        int top0 = i0 + 4, top1 = i1 + 4;
        emitFarQuad510c(V[i1], V[i0], V[top0], V[top1],
                        nrm[s], wallR, wallG, wallB, sR, sG, sB);
    }
    // Dachschraegen: Schraenge 0 gedreht (H1), Schraenge 1 Basis.
    float dzSlope = rz - wt;
    float slopeLen = sqrtf(hy * hy + dzSlope * dzSlope);
    float nSlope[2][3];
    float invS = 1.0f / (slopeLen > 1e-6f ? slopeLen : 1.0f);
    feat510WorldNormal(cy, sy, 0.0f, -dzSlope * invS, hy * invS, nSlope[0]);
    feat510WorldNormal(cy, sy, 0.0f, dzSlope * invS, hy * invS, nSlope[1]);
    emitFarQuad510c(V[5], V[4], V[8], V[9],
                    nSlope[0], roofR, roofG, roofB, sR, sG, sB);
    emitFarQuad510c(V[7], V[6], V[9], V[8],
                    nSlope[1], roofR, roofG, roofB, sR, sG, sB);
    // Giebel: -X Basis, +X gedreht (H1).
    emitFarTri510c(V[4], V[7], V[8], nrm[3], wallR, wallG, wallB, sR, sG, sB);
    emitFarTri510c(V[6], V[5], V[9], nrm[1], wallR, wallG, wallB, sR, sG, sB);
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

// Ultra-Fernbaum ueber 200 m: Stamm-Quad (A-Ebene), Kronen-
// Trapez auf A- und B-Ebene, zwei Spitztriangel = hoechstens
// 8 Dreiecke (440-Form ist 24+). Masse/Farben wie 440.
static void emitTreeUltraFar510(const CpuMeshInst *m) {
    int id = m->meshId;
    int pine = (id == MESH_TREE_PINE || id == MESH_TREE_PINE_HD || (id >= MESH_NADEL576_A && id <= MESH_NADEL576_B_MID)) ? 1 : 0; // 576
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


static bool feat510IsFarHouse(int id) {
    return id == MESH_HOUSE_A || id == MESH_HOUSE_B ||
           id == MESH_HOUSE_A_HD || id == MESH_HOUSE_B_HD || id == MESH_HOUSE_C_HD ||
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
    if (id == MESH_TRACTOR) { emitFarTractor510(m); return; } // 510: kein Farbklotz-Fallback (514)
    if (id == MESH_TRAILER) { emitFarTrailer510(m); return; } // 510: kein Farbklotz-Fallback (514)
    if (vz > 200.0f && (id == MESH_TREE_OAK || id == MESH_TREE_PINE || id == MESH_TREE_OAK_HD || id == MESH_TREE_PINE_HD || (id >= MESH_TREE576_A && id <= MESH_BUSCH576_MID))) // 576 { emitTreeUltraFar510(m); return; }
    emitMeshProxyLod(m);
}

#endif // FEAT510_H

