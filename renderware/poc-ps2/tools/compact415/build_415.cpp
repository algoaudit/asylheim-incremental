/* 415-compact: Baut eine vollstaendig HPC1-komprimierte HESEPE.PAK (397-Codec)
   aus der V19-ISO und verifiziert jedes Sample mit dem echten 397-Decoder.
   Aufrufe:
     build_415 build   <iso> <out.pak> <manifest.tsv>
     build_415 verify  <iso> <pak>
   Encoder/Decoder: hpcm_enc.h / hpcm.h aus 397-codec (unveraenderte Kopien).
   Geometrie: Kopf/Geo-Index/Geo-Daten/Verzeichnispositionen bleiben gleich;
   nur @28 wird HPC1-Tag (loescht den leeren Geo-Eintrag 0 mit), Track-
   Offsets zeigen auf die komprimierten Bloecke, samples/sender unveraendert. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <vector>
#include "hpcm_enc.h"

typedef struct MemSrc { const unsigned char *data; int len; int pos; } MemSrc;
static int memRead(void *ctx, unsigned char *buf, int want) {
    MemSrc *m = (MemSrc *)ctx;
    int avail = m->len - m->pos;
    if (avail <= 0) return 0;
    if (want > avail) want = avail;
    memcpy(buf, m->data + m->pos, (size_t)want);
    m->pos += want;
    return want;
}

static unsigned int rd32le(const unsigned char *p) {
    return (unsigned int)p[0] | ((unsigned int)p[1] << 8) |
           ((unsigned int)p[2] << 16) | ((unsigned int)p[3] << 24);
}
static void wr32le(unsigned char *p, unsigned int v) {
    p[0] = (unsigned char)(v & 0xFFu);
    p[1] = (unsigned char)((v >> 8) & 0xFFu);
    p[2] = (unsigned char)((v >> 16) & 0xFFu);
    p[3] = (unsigned char)((v >> 24) & 0xFFu);
}

typedef struct TrackEnt { unsigned int off; unsigned int samples; int sender; } TrackEnt;
typedef struct PakInfo {
    long long pakBase; long long pakSize;
    unsigned int cols, rows, tracks, adir, total;
    std::vector<TrackEnt> ents;
} PakInfo;

static int readAt(FILE *f, long long off, void *buf, size_t n) {
    if (fseek(f, (long)off, SEEK_SET) != 0) return -1;
    return fread(buf, 1, n, f) == n ? 0 : -1;
}

/* ISO-9660-Kette wie 362: PVD -> Pfadtabelle Sektor 257 -> Root -> HESEPE.PAK;1 */
static int findPakInIso(FILE *iso, long long *baseOut, long long *sizeOut) {
    unsigned char pvd[2048];
    unsigned char pt[4096];
    unsigned int ptSize, ptSector, rootExtent, rootSize;
    unsigned char root[2048];
    unsigned int pos;
    if (readAt(iso, 16LL * 2048, pvd, 2048) != 0) return -1;
    if (pvd[0] != 1 || memcmp(pvd + 1, "CD001", 5) != 0) return -2;
    ptSize = rd32le(pvd + 132);
    ptSector = rd32le(pvd + 140);
    rootExtent = rd32le(pvd + 158);
    rootSize = rd32le(pvd + 166);
    if (ptSector != 257 || ptSize == 0 || ptSize > sizeof(pt)) return -3;
    if (readAt(iso, 257LL * 2048, pt, ptSize) != 0) return -4;
    if (pt[0] != 1 || pt[1] != 0 || rd32le(pt + 2) != rootExtent) return -5;
    if (rootSize == 0 || rootSize > sizeof(root)) return -6;
    if (readAt(iso, (long long)rootExtent * 2048, root, rootSize) != 0) return -7;
    pos = 0;
    while (pos < rootSize) {
        unsigned int rl = root[pos];
        unsigned int nl;
        if (rl == 0) { pos = (pos / 2048 + 1) * 2048; continue; }
        if (rl < 33 || pos + rl > rootSize) return -8;
        nl = root[pos + 32];
        if (33 + nl <= rl && nl == 12 &&
            memcmp(root + pos + 33, "HESEPE.PAK;1", 12) == 0) {
            *baseOut = (long long)rd32le(root + pos + 2) * 2048;
            *sizeOut = (long long)rd32le(root + pos + 10);
            return 0;
        }
        pos += rl;
    }
    return -9;
}

/* Liest Kopf + Verzeichnis einer HSPK-PAK aus einer ISO-Position. */
static int readPakInfo(FILE *f, long long base, PakInfo *info) {
    unsigned char hdr[36];
    unsigned int i;
    info->pakBase = base;
    info->pakSize = 0;
    info->cols = info->rows = info->tracks = info->adir = info->total = 0;
    info->ents.clear();
    if (readAt(f, base, hdr, 36) != 0) return -1;
    if (memcmp(hdr, "HSPK", 4) != 0) return -2;
    if (rd32le(hdr + 4) != 1) return -3;
    info->cols = rd32le(hdr + 8);
    info->rows = rd32le(hdr + 12);
    info->tracks = rd32le(hdr + 16);
    info->adir = rd32le(hdr + 20);
    info->total = rd32le(hdr + 24);
    if (info->tracks == 0 || info->adir + info->tracks * 12u < info->adir) return -4;
    info->ents.resize(info->tracks);
    for (i = 0; i < info->tracks; i++) {
        unsigned char ent[12];
        if (readAt(f, base + info->adir + (long long)i * 12, ent, 12) != 0) return -5;
        info->ents[i].off = rd32le(ent);
        info->ents[i].samples = rd32le(ent + 4);
        info->ents[i].sender = ent[8];
    }
    return 0;
}

static unsigned long long fnvAdd(unsigned long long h, const short *s, int n) {
    int i;
    for (i = 0; i < n; i++) {
        unsigned int u = (unsigned int)s[i] & 0xFFFFu;
        h ^= (unsigned long long)(u & 0xFFu); h *= 1099511628211ULL;
        h ^= (unsigned long long)((u >> 8) & 0xFFu); h *= 1099511628211ULL;
    }
    return h;
}

/* APPEND-2 */
int runBuild(const char *isoPath, const char *outPath, const char *maniPath) {
    FILE *iso = fopen(isoPath, "rb");
    FILE *out = NULL;
    FILE *mani = NULL;
    PakInfo info;
    long long pakBase = 0, pakSize = 0;
    unsigned long long dirEnd;
    unsigned int ti;
    long long fails = 0;
    unsigned long long totalSpl = 0, totalRaw = 0, totalComp = 0;
    unsigned long long modeCount[6];
    unsigned long long fnv = 14695981039346656037ULL;
    std::vector<unsigned int> newOff;
    std::vector<unsigned int> compBytesTrack;
    clock_t t0 = clock();
    int mi;
    unsigned char hdr36[36];
    if (!iso) { printf("FAIL open iso %s\n", isoPath); return 1; }
    if (findPakInIso(iso, &pakBase, &pakSize) != 0) {
        printf("FAIL HESEPE.PAK in ISO nicht gefunden\n"); fclose(iso); return 1;
    }
    if (readPakInfo(iso, pakBase, &info) != 0 || info.pakBase != pakBase) {
        printf("FAIL HSPK-Kopf\n"); fclose(iso); return 1;
    }
    info.pakSize = pakSize;
    dirEnd = (unsigned long long)info.adir + (unsigned long long)info.tracks * 12ULL;
    printf("Quelle ISO=%s PAK@%lld size=%lld HSPK %ux%u tracks=%u adir=%u total=%u dirEnd=%llu\n",
           isoPath, pakBase, pakSize, info.cols, info.rows, info.tracks, info.adir, info.total, dirEnd);
    /* Quelle muss unkomprimiert und lueckenlos roh sein. */
    if (readAt(iso, pakBase + 28, hdr36 + 28, 8) != 0 ||
        rd32le(hdr36 + 28) != 0 || rd32le(hdr36 + 32) != 0) {
        printf("FAIL Quelle @28/@32 nicht 0 (keine Roh-PAK?)\n"); fclose(iso); return 1;
    }
    {
        unsigned long long prevEnd = dirEnd;
        for (ti = 0; ti < info.tracks; ti++) {
            const TrackEnt &e = info.ents[ti];
            if (e.samples == 0 || e.sender < 1 || e.sender > 9 ||
                (unsigned long long)e.off != prevEnd ||
                prevEnd + (unsigned long long)e.samples * 2ULL > (unsigned long long)pakSize) {
                printf("FAIL Roh-Geometrie Track %u off=%u samples=%u sender=%d prevEnd=%llu\n",
                       ti, e.off, e.samples, e.sender, prevEnd);
                fclose(iso); return 1;
            }
            prevEnd += (unsigned long long)e.samples * 2ULL;
        }
        if (prevEnd != (unsigned long long)pakSize) {
            printf("FAIL Roh-PAK Ende %llu != size %lld\n", prevEnd, pakSize);
            fclose(iso); return 1;
        }
    }
    newOff.assign(info.tracks, 0);
    compBytesTrack.assign(info.tracks, 0);
    for (mi = 0; mi < 6; mi++) modeCount[mi] = 0;
    out = fopen(outPath, "wb");
    if (!out) { printf("FAIL open out %s\n", outPath); fclose(iso); return 1; }
    /* Praefix [0,dirEnd) aus der ISO kopieren (Geo-Daten bytegleich). */
    {
        unsigned char buf[1024 * 1024];
        unsigned long long left = dirEnd;
        long long pos = pakBase;
        if (fseek(iso, (long)pakBase, SEEK_SET) != 0) { fclose(iso); fclose(out); return 1; }
        while (left > 0) {
            size_t want = left > sizeof(buf) ? sizeof(buf) : (size_t)left;
            size_t got = fread(buf, 1, want, iso);
            if (got == 0 || fwrite(buf, 1, got, out) != got) {
                printf("FAIL Praefix-Kopie\n"); fclose(iso); fclose(out); return 1;
            }
            left -= got;
        }
        (void)pos;
    }
    /* HPC1-Tag @28 setzen (Geo-Eintrag 0 ist in der Quelle 0,0). */
    {
        unsigned char tag[4];
        wr32le(tag, HPCM_TAG397);
        if (fseek(out, 28L, SEEK_SET) != 0 || fwrite(tag, 1, 4, out) != 4) {
            printf("FAIL Tag schreiben\n"); fclose(iso); fclose(out); return 1;
        }
    }
    if (fseek(out, (long)dirEnd, SEEK_SET) != 0) { fclose(iso); fclose(out); return 1; }
    mani = fopen(maniPath, "w");
    if (!mani) { printf("FAIL open manifest %s\n", maniPath); fclose(iso); fclose(out); return 1; }
    fprintf(mani, "# 415-compact Manifest (Builder build_415.cpp, Codec 397 hpcm_enc.h/hpcm.h)\n");
    fprintf(mani, "# track\tsender\tsamples\traw_off\traw_bytes\tcomp_off\tcomp_bytes\tfnv64_hex\n");
    /* Je Track: roh lesen, HPC1 kodieren, sofort dekodieren + vergleichen. */
    {
        HpcmEncWs ws;
        short inBuf[HPCM_BLOCK];
        short decBuf[HPCM_BLOCK];
        unsigned char encBuf[16384];
        for (ti = 0; ti < info.tracks && !fails; ti++) {
            const TrackEnt &e = info.ents[ti];
            unsigned long long trackF = 14695981039346656037ULL;
            unsigned int remaining = e.samples;
            unsigned int tcomp = 0;
            long posNow;
            newOff[ti] = (unsigned int)ftell(out);
            if (fseek(iso, (long)(pakBase + e.off), SEEK_SET) != 0) {
                printf("FAIL seek rohtrack %u\n", ti); fails++; break;
            }
            while (remaining > 0) {
                int ns = remaining < (unsigned int)HPCM_BLOCK
                             ? (int)remaining : HPCM_BLOCK;
                int mode = -1, param = 0, nenc, ndec;
                MemSrc ms;
                HpcmDec dec;
                if ((int)fread(inBuf, 2, (size_t)ns, iso) != ns) {
                    printf("FAIL roh lesen track %u\n", ti); fails++; break;
                }
                nenc = hpcmEncodeBlock(&ws, inBuf, ns, encBuf,
                                       (int)sizeof(encBuf), &mode, &param);
                if (nenc < 0 || mode < 0 || mode > 5) {
                    printf("FAIL encode track %u mode=%d nenc=%d\n", ti, mode, nenc);
                    fails++; break;
                }
                if (fwrite(encBuf, 1, (size_t)nenc, out) != (size_t)nenc) {
                    printf("FAIL schreiben track %u\n", ti); fails++; break;
                }
                ms.data = encBuf; ms.len = nenc; ms.pos = 0;
                hpcmInit(&dec, memRead, &ms);
                ndec = hpcmDecodeBlock(&dec, decBuf, HPCM_BLOCK);
                if (ndec != ns || memcmp(inBuf, decBuf, (size_t)ns * 2) != 0) {
                    printf("FAIL roundtrip track %u ns=%d ndec=%d mode=%d param=%d\n",
                           ti, ns, ndec, mode, param);
                    fails++; break;
                }
                /* Decoder muss den Block exakt verbraucht haben (nur Fillbits offen). */
                if (ms.pos != nenc && dec.payloadLeft != 0) {
                    printf("FAIL payload-rest track %u pos=%d len=%d left=%d\n",
                           ti, ms.pos, nenc, dec.payloadLeft);
                    fails++; break;
                }
                fnv = fnvAdd(fnv, decBuf, ns);
                trackF = fnvAdd(trackF, decBuf, ns);
                modeCount[mode]++;
                tcomp += (unsigned int)nenc;
                remaining -= (unsigned int)ns;
            }
            if (fails) break;
            compBytesTrack[ti] = tcomp;
            totalSpl += e.samples;
            totalRaw += (unsigned long long)e.samples * 2ULL;
            totalComp += tcomp;
            fprintf(mani, "%u\t%d\t%u\t%u\t%u\t%u\t%u\t%016llx\n",
                    ti, e.sender, e.samples, e.off, e.samples * 2u,
                    newOff[ti], tcomp, trackF);
            if ((ti + 1) % 50 == 0 || ti + 1 == info.tracks) {
                printf("...tracks %u/%u samples=%llu raw=%llu comp=%llu fails=%lld\n",
                       ti + 1, info.tracks, totalSpl, totalRaw, totalComp, fails);
                fflush(stdout);
                fflush(mani);
            }
            posNow = ftell(out);
            (void)posNow;
        }
    }
    if (!fails) {
        /* Neues Verzeichnis an dieselbe Stelle: nur Offsets aendern sich. */
        if (fseek(out, (long)info.adir, SEEK_SET) != 0) fails++;
        for (ti = 0; ti < info.tracks && !fails; ti++) {
            unsigned char ent[12];
            const TrackEnt &e = info.ents[ti];
            memset(ent, 0, sizeof(ent));
            wr32le(ent, newOff[ti]);
            wr32le(ent + 4, e.samples);
            ent[8] = (unsigned char)e.sender;
            if (fwrite(ent, 1, 12, out) != 12) fails++;
        }
        if (!fails && fseek(out, 0L, SEEK_END) != 0) fails++;
    }
    {
        long outSize = fails ? -1L : ftell(out);
        unsigned long long expectSize = dirEnd + totalComp;
        int sizeOk = !fails && (unsigned long long)outSize == expectSize;
        fprintf(mani, "# TOTAL tracks=%u samples=%llu raw_audio=%llu comp_audio=%llu out_size=%ld expect=%llu\n",
                info.tracks, totalSpl, totalRaw, totalComp,
                fails ? -1L : outSize, expectSize);
        fprintf(mani, "# MODES raw=%llu rice=%llu silence=%llu const=%llu reserved=%llu lpc=%llu fnv=%llu fails=%lld\n",
                modeCount[0], modeCount[1], modeCount[2], modeCount[3], modeCount[4], modeCount[5],
                fnv, fails);
        printf("BUILD tracks=%u samples=%llu raw=%llu comp=%llu ratio=%.4f out=%ld expect=%llu sizeOk=%d\n",
               info.tracks, totalSpl, totalRaw, totalComp,
               totalRaw ? (double)totalComp / (double)totalRaw : 0.0,
               fails ? -1L : outSize, expectSize, sizeOk);
        printf("MODES raw=%llu rice=%llu silence=%llu const=%llu reserved=%llu lpc=%llu\n",
               modeCount[0], modeCount[1], modeCount[2], modeCount[3], modeCount[4], modeCount[5]);
        printf("FNV=%llu fails=%lld elapsed=%.1fs\n", fnv, fails,
               (double)(clock() - t0) / (double)CLOCKS_PER_SEC);
        if (!sizeOk) fails++;
    }
    fclose(iso); fclose(out); fclose(mani);
    return fails ? 1 : 0;
}

/* Block-Kopf-Lauf: prueft Modi, nsamp-Folge und exakte Track-Laenge. */
static int walkBlocks(FILE *pak, unsigned int compOff, unsigned int samples,
                      unsigned int compSize) {
    unsigned int remaining = samples;
    long long pos = compOff;
    long long end = (long long)compOff + compSize;
    if (fseek(pak, (long)compOff, SEEK_SET) != 0) return -1;
    while (remaining > 0) {
        unsigned char h[6];
        int mode, param, ns, plen, expectNs;
        if (fread(h, 1, 6, pak) != 6) return -2;
        mode = h[0]; param = h[1];
        ns = h[2] | (h[3] << 8);
        plen = h[4] | (h[5] << 8);
        expectNs = remaining < (unsigned int)HPCM_BLOCK
                       ? (int)remaining : HPCM_BLOCK;
        if (mode != 0 && mode != 1 && mode != 2 && mode != 3 && mode != 5) return -3;
        if (ns != expectNs) return -4;
        if (mode == 0 && plen != 2 * ns) return -5;
        if (mode == 2 && plen != 0) return -6;
        if (mode == 3 && plen != 2) return -7;
        if (mode == 5) {
            int order = (param >> 5) & 7;
            if (order < 1 || order > 4 || plen < 2 * order) return -8;
        }
        pos += 6 + plen;
        if (pos > end) return -9;
        if (fseek(pak, (long)plen, SEEK_CUR) != 0) return -10; /* Kopf schon gelesen */
        remaining -= (unsigned int)ns;
    }
    return pos == end ? 0 : -11;
}

/* APPEND-4 */
int runVerify(const char *isoPath, const char *pakPath) {
    FILE *iso = fopen(isoPath, "rb");
    FILE *pak = NULL;
    PakInfo orig, comp;
    long long pakBase = 0, pakSync = 0, isoSize = 0;
    long long fails = 0;
    unsigned long long dirEnd;
    unsigned int ti;
    unsigned long long totalSpl = 0;
    unsigned long long fnv = 14695981039346656037ULL;
    clock_t t0 = clock();
    unsigned char hOrig[36], hComp[36];
    if (!iso) { printf("FAIL open iso %s\n", isoPath); return 1; }
    if (findPakInIso(iso, &pakBase, &isoSize) != 0) {
        printf("FAIL HESEPE.PAK in ISO nicht gefunden\n"); fclose(iso); return 1;
    }
    if (readPakInfo(iso, pakBase, &orig) != 0) {
        printf("FAIL Orig-Kopf\n"); fclose(iso); return 1;
    }
    pak = fopen(pakPath, "rb");
    if (!pak) { printf("FAIL open pak %s\n", pakPath); fclose(iso); return 1; }
    if (fseek(pak, 0L, SEEK_END) != 0) { printf("FAIL pak seek\n"); fclose(iso); fclose(pak); return 1; }
    pakSync = (long long)ftell(pak);
    if (readPakInfo(pak, 0, &comp) != 0) {
        printf("FAIL Komp-Kopf\n"); fclose(iso); fclose(pak); return 1;
    }
    comp.pakSize = pakSync;
    dirEnd = (unsigned long long)orig.adir + (unsigned long long)orig.tracks * 12ULL;
    printf("VERIFY iso-pak@%lld size=%lld komp-size=%lld tracks=%u adir=%u dirEnd=%llu\n",
           pakBase, isoSize, pakSync, comp.tracks, comp.adir, dirEnd);
    if (readAt(iso, pakBase, hOrig, 36) != 0) { printf("FAIL orig kopfbytes\n"); fails++; }
    if (readAt(pak, 0, hComp, 36) != 0) { printf("FAIL komp kopfbytes\n"); fails++; }
    if (memcmp(hOrig, "HSPK", 4) != 0 || memcmp(hComp, "HSPK", 4) != 0) fails++;
    if (rd32le(hComp + 4) != 1 || rd32le(hComp + 28) != HPCM_TAG397 ||
        rd32le(hComp + 32) != 0) {
        printf("FAIL komp Tag/Version @28=%08x @32=%08x\n",
               rd32le(hComp + 28), rd32le(hComp + 32));
        fails++;
    }
    if (comp.cols != orig.cols || comp.rows != orig.rows ||
        comp.tracks != orig.tracks || comp.adir != orig.adir ||
        comp.total != orig.total) {
        printf("FAIL Kopf-Felder abweichend\n"); fails++;
    }
    /* Geometrie: Geo-Index ab Eintrag 1 und Geo-Daten bytegleich. */
    if (!fails) {
        unsigned int nGeo = orig.cols * orig.rows;
        unsigned int gi;
        unsigned char eO[8], eC[8];
        if (readAt(iso, pakBase + 28, eO, 8) != 0 || readAt(pak, 28, eC, 8) != 0 ||
            rd32le(eO) != 0 || rd32le(eO + 4) != 0 ||
            rd32le(eC) != HPCM_TAG397 || rd32le(eC + 4) != 0) {
            printf("FAIL Geo-Eintrag0 orig/comp Tag\n"); fails++;
        }
        for (gi = 1; gi < nGeo && !fails; gi++) {
            if (readAt(iso, pakBase + 28 + (long long)gi * 8, eO, 8) != 0 ||
                readAt(pak, 28 + (long long)gi * 8, eC, 8) != 0 ||
                memcmp(eO, eC, 8) != 0) {
                printf("FAIL Geo-Index Eintrag %u\n", gi); fails++;
            }
        }
        if (!fails) {
            long long geoStart = 28LL + (long long)nGeo * 8;
            long long geoLen = (long long)orig.adir - geoStart;
            unsigned char b1[65536], b2[65536];
            long long done = 0;
            if (fseek(iso, (long)(pakBase + geoStart), SEEK_SET) != 0 ||
                fseek(pak, (long)geoStart, SEEK_SET) != 0) fails++;
            while (!fails && done < geoLen) {
                size_t want = (geoLen - done) > (long long)sizeof(b1)
                                  ? sizeof(b1) : (size_t)(geoLen - done);
                size_t g1 = fread(b1, 1, want, iso);
                size_t g2 = fread(b2, 1, want, pak);
                if (g1 != want || g2 != want || memcmp(b1, b2, want) != 0) {
                    printf("FAIL Geo-Daten bei %lld\n", done); fails++;
                }
                done += (long long)want;
            }
            if (!fails) printf("GEO index(%u)+daten(%lld B) bytegleich\n", nGeo, geoLen);
        }
    }
    /* Verzeichnis: samples/sender gleich, Offsets lueckenlos. */
    {
        unsigned long long prevEnd = dirEnd;
        for (ti = 0; ti < comp.tracks && ti < orig.tracks; ti++) {
            if (comp.ents[ti].samples != orig.ents[ti].samples ||
                comp.ents[ti].sender != orig.ents[ti].sender ||
                (unsigned long long)comp.ents[ti].off != prevEnd) {
                printf("FAIL Verzeichnis track %u comp(off=%u spl=%u snd=%d) orig(spl=%u snd=%d) prev=%llu\n",
                       ti, comp.ents[ti].off, comp.ents[ti].samples, comp.ents[ti].sender,
                       orig.ents[ti].samples, orig.ents[ti].sender, prevEnd);
                fails++;
                break;
            }
            {
                unsigned int endOff = (ti + 1 < comp.tracks)
                    ? comp.ents[ti + 1].off : (unsigned int)pakSync;
                if (endOff <= comp.ents[ti].off) { printf("FAIL comp-Laenge track %u\n", ti); fails++; break; }
                prevEnd = endOff;
            }
        }
        if (!fails && prevEnd != (unsigned long long)pakSync) {
            printf("FAIL letzter Track endet %llu != Dateigroesse %lld\n", prevEnd, pakSync);
            fails++;
        }
    }
    /* Jeder Track: Blockwalk + echte 397-Dekodierung der Datei gegen ISO-Rohdaten. */
    if (!fails) {
        short rawBuf[HPCM_BLOCK];
        short decBuf[HPCM_BLOCK];
        for (ti = 0; ti < comp.tracks && !fails; ti++) {
            unsigned int endOff = (ti + 1 < comp.tracks)
                ? comp.ents[ti + 1].off : (unsigned int)pakSync;
            unsigned int compSize = endOff - comp.ents[ti].off;
            unsigned int samples = comp.ents[ti].samples;
            unsigned int remaining = samples;
            int wrc = walkBlocks(pak, comp.ents[ti].off, samples, compSize);
            HpcmDec dec;
            if (wrc != 0) {
                printf("FAIL Blockwalk track %u rc=%d\n", ti, wrc); fails++; break;
            }
            if (fseek(pak, (long)comp.ents[ti].off, SEEK_SET) != 0 ||
                fseek(iso, (long)(pakBase + orig.ents[ti].off), SEEK_SET) != 0) {
                printf("FAIL seek track %u\n", ti); fails++; break;
            }
            hpcmInit(&dec, hpcmReadFile, pak);
            while (remaining > 0) {
                int expectNs = remaining < (unsigned int)HPCM_BLOCK
                                   ? (int)remaining : HPCM_BLOCK;
                int ndec = hpcmDecodeBlock(&dec, decBuf, HPCM_BLOCK);
                if (ndec != expectNs) {
                    printf("FAIL decode track %u expect=%d got=%d (err=%d)\n",
                           ti, expectNs, ndec, dec.err);
                    fails++; break;
                }
                if ((int)fread(rawBuf, 2, (size_t)expectNs, iso) != expectNs ||
                    memcmp(rawBuf, decBuf, (size_t)expectNs * 2) != 0) {
                    printf("FAIL sample-vergleich track %u bei remaining=%u\n", ti, remaining);
                    fails++; break;
                }
                fnv = fnvAdd(fnv, decBuf, expectNs);
                remaining -= (unsigned int)expectNs;
            }
            if (fails) break;
            totalSpl += samples;
            if ((ti + 1) % 50 == 0 || ti + 1 == comp.tracks) {
                printf("...verify tracks %u/%u samples=%llu fails=%lld\n",
                       ti + 1, comp.tracks, totalSpl, fails);
                fflush(stdout);
            }
        }
    }
    printf("VERIFY-RESULT tracks=%u samples=%llu fnv=%llu fails=%lld elapsed=%.1fs %s\n",
           comp.tracks, totalSpl, fnv, fails,
           (double)(clock() - t0) / (double)CLOCKS_PER_SEC,
           fails ? "FAIL" : "OK");
    fclose(iso); fclose(pak);
    return fails ? 1 : 0;
}

int main(int argc, char **argv) {
    if (argc >= 2 && strcmp(argv[1], "build") == 0) {
        if (argc != 5) { printf("usage: build_415 build <iso> <out.pak> <manifest.tsv>\n"); return 2; }
        return runBuild(argv[2], argv[3], argv[4]);
    }
    if (argc >= 2 && strcmp(argv[1], "verify") == 0) {
        if (argc != 4) { printf("usage: build_415 verify <iso> <pak>\n"); return 2; }
        return runVerify(argv[2], argv[3]);
    }
    printf("usage: build_415 build <iso> <out.pak> <manifest.tsv> | verify <iso> <pak>\n");
    return 2;
}
