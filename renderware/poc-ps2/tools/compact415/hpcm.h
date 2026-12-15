/* 397-CODEC HPC1: verlustfreier blockweiser PCM16-(Mono-)Decoder, C++98.
   Format (siehe FORMAT.md): Block = 6-B-Header + Payload, hoechstens
   HPCM_BLOCK Samples. Jeder Block ist unabhaengig dekodierbar
   (Praediktor-Historie startet je Block bei 0), daher ist Seek auf
   beliebige Blockgrenzen und Skip einzelner Bloecke sicher.
   Decoder: kein Heap, fester Zustand (~300 B), Eingabe ueber Callback
   in 256-B-Haeppchen. Nur Integer-Arithmetik, keine Bibliotheksaufrufe
   ausser dem vom Aufrufer gelieferten Lese-Callback (hpcmReadFile fuer
   FILE* liegt bei). Alle Bytes im Strom sind explizit LE zusammengesetzt
   (keine unalignten Pointer-Casts). */
#ifndef HPC1_H
#define HPC1_H

#include <stdio.h>

#define HPCM_BLOCK 2048 /* Samples je Block (4 KB roh) */
#define HPCM_TAG397 0x31435048u /* 'HPC1' LE im HSPK-Kopf offset 28 */

#define HPC_MODE_RAW 0     /* Payload: nsamp*2 B PCM LE */
#define HPC_MODE_RICE 1    /* Payload: Rice(zigzag(Residual)); param: k | pred<<5 */
#define HPC_MODE_SILENCE 2 /* Payload leer; alles 0 */
#define HPC_MODE_CONST 3   /* Payload: 2 B Sample LE */
#define HPC_MODE_LPC 5     /* Payload: order*2 B Koeff. (Skala 4096) + Rice; param: k | order<<5 */

/* Lese-Callback: liefert bis zu 'want' Bytes, Rueckgabe = gelieferte Bytes (0 = EOF). */
typedef int (*HpcmReadFn)(void *ctx, unsigned char *buf, int want);

typedef struct HpcmDec {
    HpcmReadFn read;
    void *ctx;
    unsigned char inbuf[256];
    int inLen;
    int inPos;
    unsigned int bitAcc; /* naechste Bits linksbuendig */
    int bitCnt;
    int payloadLeft;     /* noch zu verbrauchende Payload-Bytes des Blocks */
    int err;
} HpcmDec;

static int hpcmReadFile(void *ctx, unsigned char *buf, int want) {
    FILE *f = (FILE *)ctx;
    int got = 0;
    while (got < want) {
        size_t n = fread(buf + got, 1, (size_t)(want - got), f);
        if (n == 0) break;
        got += (int)n;
    }
    return got;
}

static void hpcmInit(HpcmDec *d, HpcmReadFn fn, void *ctx) {
    d->read = fn;
    d->ctx = ctx;
    d->inLen = 0;
    d->inPos = 0;
    d->bitAcc = 0;
    d->bitCnt = 0;
    d->payloadLeft = 0;
    d->err = 0;
}

/* Naechstes Byte aus dem (gepufferten) Strom, -1 = EOF. */
static int hpcmGetByte(HpcmDec *d) {
    if (d->inPos >= d->inLen) {
        int n = d->read(d->ctx, d->inbuf, 256);
        if (n <= 0) return -1;
        d->inLen = n;
        d->inPos = 0;
    }
    if (d->payloadLeft > 0) d->payloadLeft--;
    return d->inbuf[d->inPos++];
}

static int hpcmGetBit(HpcmDec *d) {
    if (d->bitCnt <= 0) {
        int b = hpcmGetByte(d);
        if (b < 0) return -1;
        d->bitAcc = (unsigned int)b;
        d->bitCnt = 8;
    }
    {
        int bit = (int)((d->bitAcc >> 7) & 1u);
        d->bitAcc <<= 1;
        d->bitCnt--;
        return bit;
    }
}

static unsigned int hpcmGetBits(HpcmDec *d, int k) {
    unsigned int v = 0;
    int i;
    for (i = 0; i < k; i++) {
        int bit = hpcmGetBit(d);
        if (bit < 0) { d->err = 1; return 0; }
        v = (v << 1) | (unsigned int)bit;
    }
    return v;
}

/* Praediktoren aus Historie h[0]=letzter, h[1], h[2] (Blockstart: alles 0). */
static int hpcmPredFixed(const int *h, int pred) {
    if (pred == 0) return 0;
    if (pred == 1) return h[0];
    if (pred == 2) return 2 * h[0] - h[1];
    return 3 * h[0] - 3 * h[1] + h[2];
}

/* LPC: Koeffizienten Skala 4096, symmetrische Rundung (plattformgleich). */
static int hpcmPredLpc(const int *h, const int *coef, int order) {
    int acc = 0;
    int j;
    for (j = 0; j < order; j++) acc += coef[j] * h[j];
    if (acc >= 0) return (acc + 2048) >> 12;
    return -(((-acc) + 2048) >> 12);
}

static unsigned int hpcmZigzag(int r) {
    return r >= 0 ? (unsigned int)(2 * r) : (unsigned int)(-2 * r - 1);
}

static int hpcmUnzigzag(unsigned int v) {
    return (v & 1u) ? -(int)(v >> 1) - 1 : (int)(v >> 1);
}

static int hpcmClamp16(int v) {
    if (v > 32767) return 32767;
    if (v < -32768) return -32768;
    return v;
}

/* Verwirft den Rest der laufenden Payload (nach gelesenen Symbolen oder
   bei Skip): Bitpuffer verwerfen, payloadLeft-Bytes ueber getByte ziehen,
   weil die Pufferbytes sonst im Strom verloren gingen. */
static int hpcmDiscardPayload(HpcmDec *d) {
    d->bitCnt = 0;
    d->bitAcc = 0;
    while (d->payloadLeft > 0) {
        if (hpcmGetByte(d) < 0) return -1;
    }
    return 0;
}

/* Liest einen 6-B-Header. Rueckgabe: 1 = Block da, 0 = sauberes EOF am
   Blockanfang, -1 = Fehler/abgebrochen. Setzt payloadLeft und gibt die
   Felder ueber Zeiger zurueck. */
static int hpcmReadHeader(HpcmDec *d, int *mode, int *param, int *nsamp, int *plen) {
    int b[6];
    int i;
    d->bitCnt = 0;
    d->bitAcc = 0;
    for (i = 0; i < 6; i++) {
        b[i] = hpcmGetByte(d);
        if (b[i] < 0) {
            if (i == 0) return 0;
            d->err = 1;
            return -1;
        }
    }
    *mode = b[0];
    *param = b[1];
    *nsamp = b[2] | (b[3] << 8);
    *plen = b[4] | (b[5] << 8);
    d->payloadLeft = *plen;
    if (*nsamp <= 0 || *nsamp > HPCM_BLOCK) { d->err = 1; return -1; }
    return 1;
}

/* Dekodiert genau einen Block nach 'out' (Kapazitaet outCap Samples).
   Rueckgabe: Samples >0, 0 = sauberes EOF (Trackende), -1 = Fehler
   (abgebrochener Strom, ungueltiger Modus, outCap zu klein, Truncation).
   Nach einem Fehler ist der Strom nicht mehr synchron (Neustart/Seek
   noetig); der Loader beendet dann den Track wie beim Lesefehler. */
static int hpcmDecodeBlock(HpcmDec *d, short *out, int outCap) {
    int mode, param, nsamp, plen;
    int hr = hpcmReadHeader(d, &mode, &param, &nsamp, &plen);
    int hist[4];
    int i;
    if (hr <= 0) return hr;
    if (nsamp > outCap) { d->err = 1; return -1; }
    hist[0] = hist[1] = hist[2] = hist[3] = 0;
    if (mode == HPC_MODE_SILENCE) {
        if (plen != 0) { d->err = 1; return -1; }
        for (i = 0; i < nsamp; i++) out[i] = 0;
        return nsamp;
    }
    if (mode == HPC_MODE_CONST) {
        int lo, hi, val;
        if (plen != 2) { d->err = 1; return -1; }
        lo = hpcmGetByte(d);
        hi = hpcmGetByte(d);
        if (lo < 0 || hi < 0) { d->err = 1; return -1; }
        val = lo | (hi << 8);
        if (val >= 32768) val -= 65536;
        for (i = 0; i < nsamp; i++) out[i] = (short)val;
        return nsamp;
    }
    if (mode == HPC_MODE_RAW) {
        if (plen != 2 * nsamp) { d->err = 1; return -1; }
        for (i = 0; i < nsamp; i++) {
            int lo = hpcmGetByte(d);
            int hi = hpcmGetByte(d);
            int val;
            if (lo < 0 || hi < 0) { d->err = 1; return -1; }
            val = lo | (hi << 8);
            if (val >= 32768) val -= 65536;
            out[i] = (short)val;
        }
        return nsamp;
    }
    if (mode == HPC_MODE_RICE || mode == HPC_MODE_LPC) {
        int k = param & 31;
        int coef[4];
        int order = 0;
        if (mode == HPC_MODE_LPC) {
            order = (param >> 5) & 7;
            if (order < 1 || order > 4) { d->err = 1; return -1; }
            if (plen < 2 * order) { d->err = 1; return -1; }
            for (i = 0; i < order; i++) {
                int lo = hpcmGetByte(d);
                int hi = hpcmGetByte(d);
                int val;
                if (lo < 0 || hi < 0) { d->err = 1; return -1; }
                val = lo | (hi << 8);
                if (val >= 32768) val -= 65536;
                coef[i] = val;
            }
        }
        for (i = 0; i < nsamp; i++) {
            unsigned int q = 0;
            unsigned int rem;
            int pred, sample;
            int bit = hpcmGetBit(d);
            if (bit < 0) { d->err = 1; return -1; }
            while (bit == 1) {
                q++;
                if (q > 1048576u) { d->err = 1; return -1; }
                bit = hpcmGetBit(d);
                if (bit < 0) { d->err = 1; return -1; }
            }
            rem = hpcmGetBits(d, k);
            if (d->err) return -1;
            pred = (mode == HPC_MODE_LPC) ? hpcmPredLpc(hist, coef, order)
                                         : hpcmPredFixed(hist, (param >> 5) & 3);
            sample = hpcmClamp16(pred + hpcmUnzigzag((q << k) | rem));
            out[i] = (short)sample;
            hist[3] = hist[2];
            hist[2] = hist[1];
            hist[1] = hist[0];
            hist[0] = sample;
            if (d->err) return -1;
        }
        if (hpcmDiscardPayload(d) != 0) { d->err = 1; return -1; }
        return nsamp;
    }
    d->err = 1; /* unbekannter/reservierter Modus (4 = reserviert) */
    return -1;
}

/* Ueberspringt genau einen Block (Payload verwerfen). Rueckgabe wie
   hpcmDecodeBlock (1 = uebersprungen, 0 = EOF, -1 = Fehler). Da Bloecke
   unabhaengig sind, bleibt der folgende Block korrekt dekodierbar. */
static int hpcmSkipBlock(HpcmDec *d) {
    int mode, param, nsamp, plen;
    int hr = hpcmReadHeader(d, &mode, &param, &nsamp, &plen);
    if (hr <= 0) return hr;
    if (hpcmDiscardPayload(d) != 0) { d->err = 1; return -1; }
    return 1;
}

#endif /* HPC1_H */
