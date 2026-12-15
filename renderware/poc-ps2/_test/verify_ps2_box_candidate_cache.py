#!/usr/bin/env python3
"""Host-Beweis fuer den Kandidaten-Cache im GTA-PS2-BOX-SPATIAL-TURBO.

Extrahiert den Karten-Block (ready/if/else) woertlich aus dem
aktuellen main_ps2.cpp und vergleicht ihn im Host-Harness mit
dem woertlich eingebetteten Alt-Block (Stand vor diesem
Patch). Beide Bloecke laufen ueber denselben synthetischen
BxState (echter Header, bxBuild ueber Gain-Adapter wie in
main_ps2.cpp) und dieselben cpuBoxVisible/emitCpuBox-Stubs,
die ihre Aufrufreihenfolge aufzeichnen. Geprueft je Kamera:
exakt gleiche cpuBoxVisible-Aufrufe und exakt gleiche
emitCpuBox-Reihenfolge (Alt gegen Neu), stationaer dreimal,
NaN-Kamera, +/-0-Schluessel, 1-Ulp-/Perturbations-Miss,
Reset-Fallback (ready==0) und ein Vergiftungs-Beweis: nach
dem Sammeln werden Sensor-/Zellfelder vergiftet; der neue
Block (Cache-Treffer) zeichnet unveraendert dieselbe Folge,
der alte Block nicht mehr (Harness meldet, ob die Vergiftung
in den Versuchen ueberhaupt eine Folge aendert).

Zaehlscope der Einsparung (nur zur Meldung): je Kamera die
Zahl der bxCellCulled-/bxProxVisible-/bxLargeVisible-Aufrufe
des Alt-Pfads (aeussere Replikation im Harness). Der neue
Block enthaelt statisch (geprueft) keinen dieser Aufrufe;
auf einem Cache-Treffer entfallen sie samt bxQueryRange
vollstaendig. Statisch zusaetzlich: keine ungesuffixed
Gleitkomma-Literale und keine "double"-Worte im neuen
Header-Abschnitt und im extrahierten Block, Klammerbilanz 0,
candValid-Lebenszyklus (Reset loescht, Collect setzt).

Aufruf: python verify_ps2_box_candidate_cache.py [poc-ps2-dir]
Braucht g++/clang++ im PATH oder unter C:\\msys64\\... .
"""
import os
import pathlib
import re
import shutil
import subprocess
import sys
import tempfile

OLD_BLOCK = '        if (g_bxState.ready) { // GTA-PS2-BOX-SPATIAL-TURBO HOOK: Raumgitter v3: nur Zellen nach Grobpruefung (Staffel-Kreis/Ebenen je Zell-Maximalradius), Grid-Boxen nach Sensor-Vortest, largeList nach Vortest, danach unveraendert cpuBoxVisible/emitCpuBox je Box\n            int gx0, gx1, gy0, gy1, gy, gx, k;\n            bxQueryRange(&g_bxState, viewEye[0], viewEye[1],\n                         &gx0, &gx1, &gy0, &gy1);\n            for (gy = gy0; gy <= gy1; gy++) {\n                for (gx = gx0; gx <= gx1; gx++) {\n                    int cell = gy * BX_COLS + gx;\n                    int begin, end;\n                    if (g_bxState.cellCount[cell] == 0) continue;\n                    if (bxCellCulled(&g_bxState, cell,\n                                     viewEye[0], viewEye[1],\n                                     viewEye[2],\n                                     viewFwd[0], viewFwd[1], viewFwd[2],\n                                     viewRight[0], viewRight[1],\n                                     viewRight[2],\n                                     viewUp[0], viewUp[1], viewUp[2]))\n                        continue;\n                    begin = g_bxState.cellStart[cell];\n                    end = begin + g_bxState.cellCount[cell];\n                    for (k = begin; k < end; k++) {\n                        int idx;\n                        if (!bxProxVisible(&g_bxState, k,\n                                           viewEye[0], viewEye[1],\n                                           viewEye[2],\n                                           viewFwd[0], viewFwd[1],\n                                           viewFwd[2],\n                                           viewRight[0], viewRight[1],\n                                           viewRight[2],\n                                           viewUp[0], viewUp[1],\n                                           viewUp[2]))\n                            continue;\n                        idx = g_bxState.sortedIdx[k];\n                        if (cpuBoxVisible(&cpuBoxes[idx]))\n                            emitCpuBox(&cpuBoxes[idx]);\n                    }\n                }\n            }\n            for (k = 0; k < g_bxState.numLarge; k++) {\n                int idx;\n                if (!bxLargeVisible(&g_bxState, k,\n                                    viewEye[0], viewEye[1], viewEye[2],\n                                    viewFwd[0], viewFwd[1], viewFwd[2],\n                                    viewRight[0], viewRight[1],\n                                    viewRight[2],\n                                    viewUp[0], viewUp[1], viewUp[2]))\n                    continue;\n                idx = g_bxState.largeIdx[k];\n                if (cpuBoxVisible(&cpuBoxes[idx]))\n                    emitCpuBox(&cpuBoxes[idx]);\n            }\n        } else { // Fallback ready == 0: alte lineare Schleife 1:1\n            for (int i = 0; i < playerCpuStart; i++) {\n                if (cpuBoxVisible(&cpuBoxes[i])) emitCpuBox(&cpuBoxes[i]);\n            }\n        } // GTA-PS2-BOX-SPATIAL-TURBO HOOK Ende'

HARNESS = r"""
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include "gta_ps2_box_spatial_turbo.h"

struct CpuBox {
    float cen[3];
    float rad;
    int hidden;
    int secSt;
};
static CpuBox cpuBoxes[1600];
static int numCpuBoxes = 0;
static int playerCpuStart = -1;
static float viewEye[3], viewFwd[3], viewRight[3], viewUp[3];
static BxState g_bxState;
static int visCalls[4096];
static int visNum = 0;
static int emitCalls[4096];
static int emitNum = 0;

static bool cpuBoxVisible(const CpuBox *b) {
    float dx, dy, dz, vz, vx, vy, maxD;
    if (visNum < 4096) visCalls[visNum++] = (int)(b - cpuBoxes);
    if (b->hidden) return false;
    if (b->secSt == 2) return false;
    dx = b->cen[0] - viewEye[0];
    dy = b->cen[1] - viewEye[1];
    dz = b->cen[2] - viewEye[2];
    vz = dx * viewFwd[0] + dy * viewFwd[1] + dz * viewFwd[2];
    if (vz + b->rad < 0.12f) return false;
    if (b->rad < 0.75f) maxD = 20.0f;
    else if (b->rad < 1.65f) maxD = 34.0f;
    else if (b->rad < 3.40f) maxD = 54.0f;
    else maxD = 142.0f;
    if (vz - b->rad > maxD) return false;
    vx = dx * viewRight[0] + dy * viewRight[1] + dz * viewRight[2];
    if (fabsf(vx) > vz * 0.7711f + b->rad * 1.27f) return false;
    vy = dx * viewUp[0] + dy * viewUp[1] + dz * viewUp[2];
    if (fabsf(vy) > vz * 0.5398f + b->rad * 1.14f) return false;
    return true;
}
static void emitCpuBox(const CpuBox *b) {
    if (emitNum < 4096) emitCalls[emitNum++] = (int)(b - cpuBoxes);
}
static float bxGainAdapter(void *ctx, int idx, int field) {
    const CpuBox *b;
    (void)ctx;
    b = &cpuBoxes[idx];
    if (field == BX_GAIN_X) return b->cen[0];
    if (field == BX_GAIN_Y) return b->cen[1];
    if (field == BX_GAIN_Z) return b->cen[2];
    return b->rad;
}
static void runOld(void) {
__OLD_BLOCK__
}
static void runNew(void) {
__NEW_BLOCK__
}

struct Cam { float eye[3], f[3], r[3], u[3]; };
static unsigned int rngState = 987654321u;
static float rndf(void) {
    rngState = rngState * 1664525u + 1013904223u;
    return (float)((rngState >> 8) & 0xffffffu) * (1.0f / 16777216.0f);
}
static void setView(const Cam *c) {
    memcpy(viewEye, c->eye, sizeof(viewEye));
    memcpy(viewFwd, c->f, sizeof(viewFwd));
    memcpy(viewRight, c->r, sizeof(viewRight));
    memcpy(viewUp, c->u, sizeof(viewUp));
}
static void makeCam(Cam *c) {
    float yaw = rndf() * 6.2831853f;
    float pitch = (rndf() - 0.5f) * 0.8f;
    float cp = cosf(pitch), rl;
    float rx, ry;
    c->eye[0] = -400.0f + 800.0f * rndf();
    c->eye[1] = -400.0f + 800.0f * rndf();
    c->eye[2] = rndf() * 20.0f;
    c->f[0] = cosf(yaw) * cp; c->f[1] = sinf(yaw) * cp; c->f[2] = sinf(pitch);
    rx = c->f[1]; ry = -c->f[0];
    rl = sqrtf(rx * rx + ry * ry);
    if (rl < 1e-6f) { rx = 1.0f; ry = 0.0f; rl = 1.0f; }
    c->r[0] = rx / rl; c->r[1] = ry / rl; c->r[2] = 0.0f;
    c->u[0] = c->r[1] * c->f[2] - c->r[2] * c->f[1];
    c->u[1] = c->r[2] * c->f[0] - c->r[0] * c->f[2];
    c->u[2] = c->r[0] * c->f[1] - c->r[1] * c->f[0];
}
static int camMatches(const BxState *st, const Cam *c) {
    return bxCacheMatches(st, c->eye[0], c->eye[1], c->eye[2],
                          c->f[0], c->f[1], c->f[2],
                          c->r[0], c->r[1], c->r[2],
                          c->u[0], c->u[1], c->u[2]);
}
static int collectCam(BxState *st, const Cam *c) {
    return bxCollectCandidates(st, c->eye[0], c->eye[1], c->eye[2],
                               c->f[0], c->f[1], c->f[2],
                               c->r[0], c->r[1], c->r[2],
                               c->u[0], c->u[1], c->u[2]);
}
static void countTests(const Cam *c, long *nc, long *np, long *nl) {
    int gx0, gx1, gy0, gy1, gx, gy, k, begin, end;
    *nc = 0; *np = 0; *nl = 0;
    bxQueryRange(&g_bxState, c->eye[0], c->eye[1], &gx0, &gx1, &gy0, &gy1);
    for (gy = gy0; gy <= gy1; gy++) {
        for (gx = gx0; gx <= gx1; gx++) {
            int cell = gy * BX_COLS + gx;
            if (g_bxState.cellCount[cell] == 0) continue;
            (*nc)++;
            if (bxCellCulled(&g_bxState, cell, c->eye[0], c->eye[1], c->eye[2],
                             c->f[0], c->f[1], c->f[2],
                             c->r[0], c->r[1], c->r[2],
                             c->u[0], c->u[1], c->u[2])) continue;
            begin = g_bxState.cellStart[cell];
            end = begin + g_bxState.cellCount[cell];
            for (k = begin; k < end; k++) {
                (*np)++;
                (void)bxProxVisible(&g_bxState, k, c->eye[0], c->eye[1], c->eye[2],
                                    c->f[0], c->f[1], c->f[2],
                                    c->r[0], c->r[1], c->r[2],
                                    c->u[0], c->u[1], c->u[2]);
            }
        }
    }
    for (k = 0; k < g_bxState.numLarge; k++) {
        (*nl)++;
        (void)bxLargeVisible(&g_bxState, k, c->eye[0], c->eye[1], c->eye[2],
                             c->f[0], c->f[1], c->f[2],
                             c->r[0], c->r[1], c->r[2],
                             c->u[0], c->u[1], c->u[2]);
    }
}
static int seqEq(const int *a, int na, const int *b, int nb) {
    int i;
    if (na != nb) return 0;
    for (i = 0; i < na; i++) if (a[i] != b[i]) return 0;
    return 1;
}
static int gFail = 0;
static void check(int cond, const char *msg, int at) {
    if (!cond) {
        printf("FAIL %s (at %d)\n", msg, at);
        gFail = 1;
    }
}
static void clearRec(void) { visNum = 0; emitNum = 0; }

static float nanFloat(void) {
    unsigned int bits = 0x7fc00000u;
    float v;
    memcpy(&v, &bits, sizeof(v));
    return v;
}
static float negZero(void) {
    unsigned int bits = 0x80000000u;
    float v;
    memcpy(&v, &bits, sizeof(v));
    return v;
}

/* Vergiftungs-Snapshot (nur benutzte Eintraege). */
static short svQx[BX_MAX_BOXES], svQy[BX_MAX_BOXES], svQz[BX_MAX_BOXES];
static unsigned char svQr[BX_MAX_BOXES];
static unsigned char svCellMax[BX_CELLS];
static short svLx[BX_MAX_LARGE], svLy[BX_MAX_LARGE], svLz[BX_MAX_LARGE];
static unsigned char svLr[BX_MAX_LARGE];
static float svLR2[BX_MAX_LARGE];
static void snapFields(void) {
    memcpy(svQx, g_bxState.proxQx, sizeof(short) * g_bxState.numGrid);
    memcpy(svQy, g_bxState.proxQy, sizeof(short) * g_bxState.numGrid);
    memcpy(svQz, g_bxState.proxQz, sizeof(short) * g_bxState.numGrid);
    memcpy(svQr, g_bxState.proxQr, g_bxState.numGrid);
    memcpy(svCellMax, g_bxState.cellMaxQ, BX_CELLS);
    memcpy(svLx, g_bxState.largeQx, sizeof(short) * g_bxState.numLarge);
    memcpy(svLy, g_bxState.largeQy, sizeof(short) * g_bxState.numLarge);
    memcpy(svLz, g_bxState.largeQz, sizeof(short) * g_bxState.numLarge);
    memcpy(svLr, g_bxState.largeQr, g_bxState.numLarge);
    memcpy(svLR2, g_bxState.largeR2, sizeof(float) * g_bxState.numLarge);
}
static void poisonFields(void) {
    int i;
    for (i = 0; i < g_bxState.numGrid; i++) {
        g_bxState.proxQx[i] = 30000; g_bxState.proxQy[i] = -30000;
        g_bxState.proxQz[i] = 30000; g_bxState.proxQr[i] = 255;
    }
    for (i = 0; i < BX_CELLS; i++) g_bxState.cellMaxQ[i] = 255;
    for (i = 0; i < g_bxState.numLarge; i++) {
        g_bxState.largeQx[i] = 30000; g_bxState.largeQy[i] = -30000;
        g_bxState.largeQz[i] = 30000; g_bxState.largeQr[i] = 254;
        g_bxState.largeR2[i] = 1.0f;
    }
}
static void restoreFields(void) {
    memcpy(g_bxState.proxQx, svQx, sizeof(short) * g_bxState.numGrid);
    memcpy(g_bxState.proxQy, svQy, sizeof(short) * g_bxState.numGrid);
    memcpy(g_bxState.proxQz, svQz, sizeof(short) * g_bxState.numGrid);
    memcpy(g_bxState.proxQr, svQr, g_bxState.numGrid);
    memcpy(g_bxState.cellMaxQ, svCellMax, BX_CELLS);
    memcpy(g_bxState.largeQx, svLx, sizeof(short) * g_bxState.numLarge);
    memcpy(g_bxState.largeQy, svLy, sizeof(short) * g_bxState.numLarge);
    memcpy(g_bxState.largeQz, svLz, sizeof(short) * g_bxState.numLarge);
    memcpy(g_bxState.largeQr, svLr, g_bxState.numLarge);
    memcpy(g_bxState.largeR2, svLR2, sizeof(float) * g_bxState.numLarge);
}

int main(void) {
    static const float radTab[10] = {0.3f, 0.7f, 1.2f, 2.0f, 3.0f,
                                     5.0f, 9.0f, 25.0f, 60.0f, 120.0f};
    static int refVis[4096], refEmit[4096];
    int i, t, refVisNum, refEmitNum;
    long totC = 0, totP = 0, totL = 0;
    int poisonChanged = 0;
    Cam c, c2;

    for (i = 0; i < 1500; i++) {
        float u = rndf();
        cpuBoxes[i].hidden = (rndf() < 0.05f) ? 1 : 0;
        cpuBoxes[i].secSt = (rndf() < 0.10f) ? 2 : ((rndf() < 0.10f) ? 1 : 0);
        cpuBoxes[i].rad = radTab[(int)(rndf() * 10.0f) % 10];
        if (u < 0.85f) {
            cpuBoxes[i].cen[0] = -350.0f + 700.0f * rndf();
            cpuBoxes[i].cen[1] = -350.0f + 700.0f * rndf();
        } else if (u < 0.95f) {
            cpuBoxes[i].cen[0] = -1600.0f + 3200.0f * rndf();
            cpuBoxes[i].cen[1] = -1600.0f + 3200.0f * rndf();
        } else {
            cpuBoxes[i].cen[0] = -200.0f + 400.0f * rndf();
            cpuBoxes[i].cen[1] = -200.0f + 400.0f * rndf();
        }
        cpuBoxes[i].cen[2] = -2.0f + 27.0f * rndf();
    }
    cpuBoxes[7].cen[0] = nanFloat();
    cpuBoxes[123].cen[1] = nanFloat();
    numCpuBoxes = 1500;
    playerCpuStart = 1500;
    check(bxBuild(&g_bxState, numCpuBoxes, bxGainAdapter, 0) == 1, "bxBuild", 1);
    check(g_bxState.ready == 1, "ready", 2);
    check(g_bxState.candValid == 0, "candValid initial 0", 3);
    printf("scene static=%d grid=%d large=%d sizeofBxState=%d\n",
           g_bxState.numStatic, g_bxState.numGrid, g_bxState.numLarge,
           (int)sizeof(BxState));

    /* Zufalls-Kameras: Alt gegen Neu, exakte Folgen. */
    for (t = 0; t < 120; t++) {
        long nc, npp, nl;
        makeCam(&c);
        setView(&c);
        clearRec(); runOld();
        refVisNum = visNum; refEmitNum = emitNum;
        memcpy(refVis, visCalls, sizeof(int) * visNum);
        memcpy(refEmit, emitCalls, sizeof(int) * emitNum);
        clearRec(); runNew();
        check(seqEq(refVis, refVisNum, visCalls, visNum), "vis seq random", t);
        check(seqEq(refEmit, refEmitNum, emitCalls, emitNum), "emit seq random", t);
        check(camMatches(&g_bxState, &c) == 1, "cache valid after runNew", t);
        countTests(&c, &nc, &npp, &nl);
        totC += nc; totP += npp; totL += nl;
        if (gFail) break;
    }
    printf("random cams done avg tests/frame cells=%.1f prox=%.1f large=%.1f\n",
           (double)totC / 120.0, (double)totP / 120.0, (double)totL / 120.0);

    /* Stationaer: dreimal dieselbe Kamera, Folgen identisch. */
    makeCam(&c);
    setView(&c);
    clearRec(); runOld();
    refVisNum = visNum; refEmitNum = emitNum;
    memcpy(refVis, visCalls, sizeof(int) * visNum);
    memcpy(refEmit, emitCalls, sizeof(int) * emitNum);
    for (t = 0; t < 3; t++) {
        clearRec(); runNew();
        check(seqEq(refVis, refVisNum, visCalls, visNum), "vis seq stationary", t);
        check(seqEq(refEmit, refEmitNum, emitCalls, emitNum), "emit seq stationary", t);
    }

    /* Schluessel: +/-0 trifft, Perturbation und NaN nicht. */
    c.eye[0] = 0.0f;
    check(collectCam(&g_bxState, &c) == 1, "collect zero cam", 10);
    c2 = c; c2.eye[0] = negZero();
    check(camMatches(&g_bxState, &c2) == 1, "minus zero matches", 11);
    c2 = c; c2.eye[1] += 0.001f;
    check(camMatches(&g_bxState, &c2) == 0, "perturbed misses", 12);
    c2 = c; c2.eye[0] = nanFloat();
    check(collectCam(&g_bxState, &c2) == 1, "collect nan cam", 13);
    check(camMatches(&g_bxState, &c2) == 0, "nan never matches", 14);
    setView(&c2);
    clearRec(); runOld();
    refVisNum = visNum; refEmitNum = emitNum;
    memcpy(refVis, visCalls, sizeof(int) * visNum);
    memcpy(refEmit, emitCalls, sizeof(int) * emitNum);
    clearRec(); runNew();
    check(seqEq(refVis, refVisNum, visCalls, visNum), "vis seq nan cam", 15);
    check(seqEq(refEmit, refEmitNum, emitCalls, emitNum), "emit seq nan cam", 16);

    /* Vergiftung: Treffer ignoriert Sensor-/Zellfelder. */
    snapFields();
    for (t = 0; t < 24 && !poisonChanged; t++) {
        makeCam(&c);
        setView(&c);
        clearRec(); runNew();
        refVisNum = visNum; refEmitNum = emitNum;
        memcpy(refVis, visCalls, sizeof(int) * visNum);
        memcpy(refEmit, emitCalls, sizeof(int) * emitNum);
        poisonFields();
        clearRec(); runNew();
        check(seqEq(refVis, refVisNum, visCalls, visNum), "vis seq poisoned new", t);
        check(seqEq(refEmit, refEmitNum, emitCalls, emitNum), "emit seq poisoned new", t);
        clearRec(); runOld();
        if (!seqEq(refVis, refVisNum, visCalls, visNum) ||
            !seqEq(refEmit, refEmitNum, emitCalls, emitNum))
            poisonChanged = 1;
        restoreFields();
        clearRec(); runNew();
        check(seqEq(refVis, refVisNum, visCalls, visNum), "vis seq restored new", t);
        check(seqEq(refEmit, refEmitNum, emitCalls, emitNum), "emit seq restored new", t);
    }
    check(poisonChanged == 1, "poison changes old path at least once", 20);
    printf("poison changed old path: %d (attempts used)\n", poisonChanged);

    /* ready==0: Fallback linear, Alt gegen Neu identisch. */
    makeCam(&c);
    setView(&c);
    bxReset(&g_bxState);
    check(g_bxState.ready == 0 && g_bxState.candValid == 0, "reset clears", 30);
    clearRec(); runOld();
    refVisNum = visNum; refEmitNum = emitNum;
    memcpy(refVis, visCalls, sizeof(int) * visNum);
    memcpy(refEmit, emitCalls, sizeof(int) * emitNum);
    clearRec(); runNew();
    check(seqEq(refVis, refVisNum, visCalls, visNum), "vis seq fallback", 31);
    check(seqEq(refEmit, refEmitNum, emitCalls, emitNum), "emit seq fallback", 32);
    check(bxBuild(&g_bxState, numCpuBoxes, bxGainAdapter, 0) == 1, "rebuild", 33);
    clearRec(); runNew();
    check(seqEq(refVis, refVisNum, visCalls, visNum) == 0 ||
          g_bxState.ready == 1, "rebuild ready", 34);

    if (gFail) { printf("RESULT FAIL\n"); return 1; }
    printf("RESULT PASS\n");
    return 0;
}
"""


def strip_comment(line):
    return line.split("//", 1)[0]


def find_bad_literals(code_lines, where):
    bad = []
    for ln in code_lines:
        code = strip_comment(ln)
        code = re.sub(r'"[^"]*"', '""', code)
        for m in re.finditer(r"\b\d+\.\d+(?![fF])|\b\d+[eE][+-]?\d+(?![fF])", code):
            bad.append((where, m.group(0), ln.strip()))
        if re.search(r"\bdouble\b", code):
            bad.append((where, "double-word", ln.strip()))
    return bad


def extract_new_block(main_path):
    lines = main_path.read_text(encoding="utf-8").split("\n")
    start = None
    end = None
    for i, ln in enumerate(lines):
        if start is None and ln.strip().startswith("if (g_bxState.ready)") and "HOOK" in ln:
            start = i
        if start is not None and "GTA-PS2-BOX-SPATIAL-TURBO HOOK Ende" in ln:
            end = i
            break
    if start is None or end is None:
        raise SystemExit("FAIL: HOOK block not found in main_ps2.cpp")
    return "\n".join(lines[start:end + 1]), lines[start:end + 1]


def find_compiler():
    for name in ("g++", "clang++"):
        w = shutil.which(name)
        if w:
            return w
    for cand in (r"C:\msys64\mingw64\bin\g++.exe",
                 r"C:\msys64\ucrt64\bin\g++.exe",
                 r"C:\msys64\clang64\bin\clang++.exe"):
        if pathlib.Path(cand).exists():
            return cand
    return None


def main():
    script_dir = pathlib.Path(__file__).resolve().parent
    poc = pathlib.Path(sys.argv[1]).resolve() if len(sys.argv) > 1 else script_dir.parent
    main_path = poc / "main_ps2.cpp"
    header_path = poc / "gta_ps2_box_spatial_turbo.h"
    main_lines = main_path.read_text(encoding="utf-8").split("\n")
    header_lines = header_path.read_text(encoding="utf-8").split("\n")
    fails = []

    def req(cond, msg):
        print(("PASS " if cond else "FAIL ") + msg)
        if not cond:
            fails.append(msg)

    new_block, new_lines = extract_new_block(main_path)
    code_block = "\n".join(strip_comment(l) for l in new_lines)
    req("bxCacheMatches" in code_block, "block uses bxCacheMatches")
    req("bxCollectCandidates" in code_block, "block uses bxCollectCandidates")
    for sym in ("bxCellCulled", "bxProxVisible", "bxLargeVisible", "bxQueryRange"):
        req(sym not in code_block, "block has no %s call (hit path)" % sym)
    bal = sum(l.count("{") - l.count("}") for l in code_block)
    req(bal == 0, "block brace balance 0")
    bad = find_bad_literals(new_lines, "main-block")
    req(not bad, "no unsuffixed literals/double in block %s" % (bad[:2],))

    htext = "\n".join(header_lines)
    req("bxCacheMatches" in htext and "bxCollectCandidates" in htext,
        "header defines cache API")
    m = re.search(r"static inline void bxReset.*?^}", htext, re.S | re.M)
    req(bool(m) and "candValid = 0" in m.group(0), "bxReset clears candValid")
    m2 = re.search(r"static inline int bxCollectCandidates.*?^}", htext, re.S | re.M)
    req(bool(m2) and "candValid = 1" in m2.group(0), "collect sets candValid")
    if m2:
        seg = m2.group(0).split("\n")
        bad = find_bad_literals(seg, "header-collect")
        req(not bad, "no unsuffixed literals/double in collect %s" % (bad[:2],))
    m3 = re.search(r"static inline int bxCacheMatches.*?^}", htext, re.S | re.M)
    if m3:
        bad = find_bad_literals(m3.group(0).split("\n"), "header-matches")
        req(not bad, "no unsuffixed literals/double in matches %s" % (bad[:2],))
    req("candGrid[BX_MAX_BOXES]" in htext and "candLarge[BX_MAX_LARGE]" in htext,
        "header cache fields present")

    cxx = find_compiler()
    req(cxx is not None, "C++ compiler found")
    if fails:
        print("RESULT FAIL (static)")
        return 1

    src = HARNESS.replace("__OLD_BLOCK__", OLD_BLOCK).replace("__NEW_BLOCK__", new_block)
    # sanity: extraction preserved both hook ends
    assert "HOOK Ende" in src
    tmp = pathlib.Path(tempfile.mkdtemp(prefix="bxcache299_"))
    try:
        hpath = tmp / "harness.cpp"
        epath = tmp / "harness.exe"
        hpath.write_text(src, encoding="utf-8", newline="")
        cmd = [cxx, "-std=c++98", "-Wall", "-Wextra", "-O2",
               "-I", str(poc), str(hpath), "-o", str(epath)]
        print("compile:", " ".join(cmd))
        env = dict(os.environ)
        # MSYS2-g++ findet seine Helfer nur mit eigenem bin im PATH.
        env["PATH"] = str(pathlib.Path(cxx).parent) + os.pathsep + env.get("PATH", "")
        r = subprocess.run(cmd, capture_output=True, text=True, env=env)
        if r.stdout:
            print(r.stdout)
        if r.stderr:
            print(r.stderr)
        req(r.returncode == 0, "harness compiles (exit %d)" % r.returncode)
        if r.returncode == 0:
            r2 = subprocess.run([str(epath)], capture_output=True, text=True)
            print(r2.stdout)
            if r2.stderr:
                print(r2.stderr)
            req(r2.returncode == 0 and "RESULT PASS" in r2.stdout,
                "harness equivalence PASS (exit %d)" % r2.returncode)
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    print("RESULT " + ("FAIL" if fails else "PASS"))
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main())
