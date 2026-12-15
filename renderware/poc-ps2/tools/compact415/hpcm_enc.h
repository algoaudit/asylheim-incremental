/* 397-CODEC HPC1 Host-Encoder (nur PC-Seite, nicht in den PS2-Loader).
   Waehlt je Block den kleinsten von RAW / RICE(feste Praediktoren 0..3) /
   LPC-RICE(Ordnung 2..4) exakt nach kodierten Bits, plus SILENCE/CONST.
   Pradiktor- und Rundungsregeln kommen aus hpcm.h (identisch zum Decoder),
   Historie startet je Block bei 0. */
#ifndef HPC1_ENC_H
#define HPC1_ENC_H

#include "hpcm.h"
#include <math.h>
#include <string.h>

typedef struct HpcmEncWs {
    int resid[HPCM_BLOCK];
    unsigned char bitbuf[HPCM_BLOCK * 2 + 64];
    double ac[5];
    double lev[5];
    double lev2[5];
} HpcmEncWs;

typedef struct HpcmBitW {
    unsigned char *buf;
    int cap;
    unsigned int bits; /* max. Blockbits < 2^31 (2048 Samples) */
    unsigned int acc;
    int accBits;
    int err;
} HpcmBitW;

static void hpcmBitWInit(HpcmBitW *w, unsigned char *buf, int cap) {
    w->buf = buf;
    w->cap = cap;
    w->bits = 0;
    w->acc = 0;
    w->accBits = 0;
    w->err = 0;
}

static void hpcmBitWPut(HpcmBitW *w, int bit) {
    w->acc = (w->acc << 1) | (unsigned int)(bit & 1);
    w->accBits++;
    w->bits++;
    if (w->accBits == 8) {
        if ((w->bits >> 3) - 1 >= (unsigned int)w->cap) { w->err = 1; return; }
        w->buf[(w->bits >> 3) - 1] = (unsigned char)w->acc;
        w->acc = 0;
        w->accBits = 0;
    }
}

static int hpcmBitWFinish(HpcmBitW *w) {
    while (w->accBits > 0 && w->accBits < 8) {
        w->acc <<= 1;
        w->accBits++;
    }
    if (w->accBits == 8) {
        int idx = (int)(((w->bits + 7) >> 3) - 1);
        if (idx >= w->cap) { w->err = 1; return -1; }
        w->buf[idx] = (unsigned char)w->acc;
        w->acc = 0;
        w->accBits = 0;
    }
    if (w->err) return -1;
    return (int)((w->bits + 7) >> 3);
}

static void hpcmBitWPutRice(HpcmBitW *w, unsigned int v, int k) {
    unsigned int q = v >> k;
    unsigned int i;
    int b;
    for (i = 0; i < q; i++) hpcmBitWPut(w, 1);
    hpcmBitWPut(w, 0);
    for (b = k - 1; b >= 0; b--) hpcmBitWPut(w, (int)((v >> b) & 1u));
}

static unsigned int hpcmRiceBits(const int *resid, int ns, int k) {
    unsigned int bits = 0;
    int i;
    for (i = 0; i < ns; i++) {
        bits += (hpcmZigzag(resid[i]) >> k) + 1u + (unsigned int)k;
    }
    return bits;
}

/* Optimales k exakt unter den Kandidaten um log2(Mittelwert) (+-1/+2). */
static unsigned int hpcmBestRice(const int *resid, int ns, int *kOut) {
    unsigned int sum = 0;
    unsigned int best = 0xFFFFFFFFu;
    int meanShift = 0;
    int k0, k, bestK = 0;
    int i;
    for (i = 0; i < ns; i++) sum += hpcmZigzag(resid[i]);
    {
        unsigned int mean = ns > 0 ? sum / (unsigned int)ns : 0;
        while (mean > 1) { mean >>= 1; meanShift++; }
        k0 = meanShift;
    }
    if (k0 > 20) k0 = 20;
    for (k = k0 - 1; k <= k0 + 2; k++) {
        unsigned int bits;
        if (k < 0 || k > 28) continue;
        bits = hpcmRiceBits(resid, ns, k);
        if (bits < best) { best = bits; bestK = k; }
    }
    *kOut = bestK;
    return best;
}

static void hpcmResidFixed(const short *in, int ns, int pred, int *resid) {
    int h[4];
    int i;
    h[0] = h[1] = h[2] = h[3] = 0;
    for (i = 0; i < ns; i++) {
        int s = in[i];
        resid[i] = s - hpcmPredFixed(h, pred);
        h[3] = h[2]; h[2] = h[1]; h[1] = h[0]; h[0] = s;
    }
}

static void hpcmResidLpc(const short *in, int ns, const int *coef, int order, int *resid) {
    int h[4];
    int i;
    h[0] = h[1] = h[2] = h[3] = 0;
    for (i = 0; i < ns; i++) {
        int s = in[i];
        resid[i] = s - hpcmPredLpc(h, coef, order);
        h[3] = h[2]; h[2] = h[1]; h[1] = h[0]; h[0] = s;
    }
}

/* Levinson (double, Host) -> quantisierte Koeffizienten Skala 4096,
   auf [-8192,8192] begrenzt (Decoder-Acc bleibt sicher in int32).
   coef[j] multipliziert hist[j] (j=0 juengster Wert). */
static void hpcmLpcCoef(HpcmEncWs *ws, const short *in, int ns, int order, int *coef) {
    int i, j;
    double e;
    for (j = 0; j <= order; j++) {
        double s = 0.0;
        for (i = j; i < ns; i++) s += (double)in[i] * (double)in[i - j];
        ws->ac[j] = s;
    }
    for (j = 0; j <= order; j++) ws->lev[j] = 0.0;
    ws->lev[0] = 1.0;
    e = ws->ac[0];
    for (i = 1; i <= order; i++) {
        double acc = ws->ac[i];
        double kk;
        for (j = 1; j < i; j++) acc += ws->lev[j] * ws->ac[i - j];
        if (e <= 0.0) break;
        kk = -acc / e;
        if (kk > 0.999999) kk = 0.999999;
        if (kk < -0.999999) kk = -0.999999;
        for (j = 1; j < i; j++) ws->lev2[j] = ws->lev[j] + kk * ws->lev[i - j];
        ws->lev2[i] = kk;
        for (j = 1; j <= i; j++) ws->lev[j] = ws->lev2[j];
        e *= (1.0 - kk * kk);
        if (e < 0.0) e = 0.0;
    }
    for (j = 0; j < order; j++) {
        double p = -ws->lev[j + 1];
        double q = p * 4096.0;
        long v = q >= 0.0 ? (long)(q + 0.5) : -(long)(-q + 0.5);
        if (v > 8192) v = 8192;
        if (v < -8192) v = -8192;
        coef[j] = (int)v;
    }
}

static void hpcmPut16LE(unsigned char *p, int v) {
    unsigned int u = (unsigned int)v & 0xFFFFu;
    p[0] = (unsigned char)(u & 0xFFu);
    p[1] = (unsigned char)((u >> 8) & 0xFFu);
}

/* Kodiert einen Block. Rueckgabe: Bytes gesamt (Header+Payload) oder -1.
   modeOut/paramOut optional (NULL erlaubt). */
static int hpcmEncodeBlock(HpcmEncWs *ws, const short *in, int ns,
                           unsigned char *out, int outCap,
                           int *modeOut, int *paramOut) {
    int i, j;
    int allZero = 1, allConst = 1;
    int bestMode = HPC_MODE_RAW, bestParam = 0, bestPred = 0, bestOrder = 0, bestK = 0;
    int bestPayload = 2 * ns;
    int bestCoef[4];
    int coef[4];
    for (i = 0; i < ns; i++) {
        if (in[i] != 0) allZero = 0;
        if (in[i] != in[0]) allConst = 0;
    }
    bestCoef[0] = bestCoef[1] = bestCoef[2] = bestCoef[3] = 0;
    if (allZero || allConst) {
        int mode = allZero ? HPC_MODE_SILENCE : HPC_MODE_CONST;
        int plen = allZero ? 0 : 2;
        if (outCap < 6 + plen) return -1;
        out[0] = (unsigned char)mode;
        out[1] = 0;
        hpcmPut16LE(out + 2, ns);
        hpcmPut16LE(out + 4, plen);
        if (!allZero) hpcmPut16LE(out + 6, in[0]);
        if (modeOut) *modeOut = mode;
        if (paramOut) *paramOut = 0;
        return 6 + plen;
    }
    for (j = 0; j <= 3; j++) {
        int k;
        unsigned int bits;
        int payload;
        hpcmResidFixed(in, ns, j, ws->resid);
        bits = hpcmBestRice(ws->resid, ns, &k);
        payload = (int)((bits + 7) >> 3);
        if (payload < bestPayload) {
            bestPayload = payload;
            bestMode = HPC_MODE_RICE;
            bestK = k;
            bestPred = j;
        }
    }
    for (j = 2; j <= 4; j++) {
        int k;
        unsigned int bits;
        int payload;
        hpcmLpcCoef(ws, in, ns, j, coef);
        hpcmResidLpc(in, ns, coef, j, ws->resid);
        bits = hpcmBestRice(ws->resid, ns, &k);
        payload = (int)((bits + 7) >> 3) + 2 * j;
        if (payload < bestPayload) {
            int t;
            bestPayload = payload;
            bestMode = HPC_MODE_LPC;
            bestK = k;
            bestOrder = j;
            for (t = 0; t < 4; t++) bestCoef[t] = coef[t];
        }
    }
    if (bestMode == HPC_MODE_RICE) bestParam = bestK | (bestPred << 5);
    if (bestMode == HPC_MODE_LPC) bestParam = bestK | (bestOrder << 5);
    if (outCap < 6 + bestPayload) return -1;
    out[0] = (unsigned char)bestMode;
    out[1] = (unsigned char)bestParam;
    hpcmPut16LE(out + 2, ns);
    hpcmPut16LE(out + 4, bestPayload);
    if (bestMode == HPC_MODE_RAW) {
        for (i = 0; i < ns; i++) hpcmPut16LE(out + 6 + 2 * i, in[i]);
    } else {
        HpcmBitW w;
        int payloadBytes;
        unsigned char *dst = out + 6;
        if (bestMode == HPC_MODE_LPC) {
            for (i = 0; i < bestOrder; i++) hpcmPut16LE(dst + 2 * i, bestCoef[i]);
            dst += 2 * bestOrder;
        }
        if (bestMode == HPC_MODE_LPC) hpcmResidLpc(in, ns, bestCoef, bestOrder, ws->resid);
        else hpcmResidFixed(in, ns, bestPred, ws->resid);
        hpcmBitWInit(&w, ws->bitbuf, (int)sizeof(ws->bitbuf));
        for (i = 0; i < ns; i++) hpcmBitWPutRice(&w, hpcmZigzag(ws->resid[i]), bestK);
        payloadBytes = hpcmBitWFinish(&w);
        if (payloadBytes < 0) return -1;
        if (payloadBytes + (bestMode == HPC_MODE_LPC ? 2 * bestOrder : 0) != bestPayload) return -1;
        memcpy(dst, ws->bitbuf, (size_t)payloadBytes);
    }
    if (modeOut) *modeOut = bestMode;
    if (paramOut) *paramOut = bestParam;
    return 6 + bestPayload;
}

#endif /* HPC1_ENC_H */
