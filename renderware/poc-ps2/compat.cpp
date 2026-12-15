// Compat implementations: old SCE SDK calls used by librw's PS2 backend,
// mapped to the open modern ps2sdk (v1.2.0 tarball layout).
#include <rw.h>
#include <cstdio>
#include <string.h>
#include <dma.h>
#include <eetypes.h>
#include <graph.h>
#include <loadfile.h>
#include <sifrpc.h>
#include <tamtypes.h>

#include "compat/libdma.h"
#include "compat/libgraph.h"
#include "compat/libpc.h"

// errno in die kleine Daten (.sdata) legen: Die C-Bibliothek greift
// per GP-Relativadresse zu; mit Lua (fopen/fread) wuerde die Kopie
// aus libkernel im grossen .data-Bereich ausserhalb des 16-Bit-
// GP-Fensters landen (Linkfehler "relocation truncated ... errno").
#undef errno
extern "C" { int errno __attribute__((section(".sdata"))) = 0; }

// ------------------------------------------------------------------ DMA
// Hardware DMAC CHCR addresses per channel (EE register map).
static const unsigned int dmacChcrAddr[10] = {
    0x10008000, // VIF0
    0x10009000, // VIF1
    0x1000a000, // GIF
    0x1000b000, // fromIPU
    0x1000b400, // toIPU
    0x1000c000, // fromSIF0
    0x1000c400, // toSIF1
    0x1000c800, // SIF2
    0x1000d000, // fromSPR
    0x1000d400, // toSPR
};

sceDmaChan *
sceDmaGetChan(int channel)
{
    return (sceDmaChan *)(unsigned int)dmacChcrAddr[channel & 0xF];
}

// Walk a DMAC chain the way the hardware DMAC does, counting quads.
// Only used for the QWC register, which chain mode ignores while TTE
// is set, so the count may be approximate; the walk just must end.
// Tag word0: QWC bits 0-15, ID bits 28-30. Word1 low32: ADDR pointer
// for REF/CNT/CALL tags (librw stores full KSEG pointers there).
static unsigned int
chainQwc(void *data)
{
    u_long128 *tag = (u_long128*)data;
    u_long128 *retStack[16];
    int sp = 0;
    unsigned int total = 0;
    for (int guard = 0; guard < 100000; guard++) {
        unsigned int low = (unsigned int)*tag;
        unsigned int addr = (unsigned int)*(tag + 1);
        int qwc = (int)(low & 0xFFFF);
        int id = (int)((low >> 28) & 7);
        total += 1;
        if (id == 2 || id == 4 || id == 7) { // END / ENDF variants
            total += (unsigned int)qwc;
            break;
        } else if (id == 3) { // REF: data elsewhere, next tag follows inline
            tag += 1;
        } else if (id == 1) { // CNT: next tag at ADDR
            tag = (u_long128 *)(addr | 0x80000000);
        } else if (id == 5) { // CALL: push return, jump to ADDR
            if (sp < 16) retStack[sp++] = tag + 1;
            tag = (u_long128 *)(addr | 0x80000000);
        } else if (id == 6) { // RET
            if (sp > 0) tag = retStack[--sp];
            else break;
        } else { // 0 = REFE: external data, then chain ends
            break;
        }
    }
    return total;
}

void
sceDmaSend(sceDmaChan *chan, void *data)
{
    int channel = -1;
    for (int i = 0; i < 10; i++)
        if ((unsigned int)chan == dmacChcrAddr[i]) channel = i;
    if (channel < 0) return;

    // Program the DMAC registers directly, like the SCE sceDmaSend:
    // keep the channel configuration librw set up (ASP/TTE/TIE),
    // select chain mode, set MADR/QWC and start with STR.
    volatile unsigned int *chcr = (volatile unsigned int *)dmacChcrAddr[channel];
    volatile unsigned int *madr = (volatile unsigned int *)(dmacChcrAddr[channel] + 0x10);
    volatile unsigned int *qwcReg = (volatile unsigned int *)(dmacChcrAddr[channel] + 0x20);

    *madr = (unsigned int)data & 0x0FFFFFFF;
    *qwcReg = chainQwc(data);
    unsigned int v = *chcr;
    v &= ~(1u << 0);          // DIR = 0 (main memory -> channel)
    v &= ~(3u << 2);          // MODE = 0, then set below
    v |= (1u << 2);           // MODE = 1 (chain)
    v |= (1u << 8);           // STR = 1 (start)
    *chcr = v;
}

void
sceDmaReset(int channel)
{
    (void)channel;
    dma_reset();
}

// ------------------------------------------------------------------ GS
void
sceGsResetGraph(int channel, int inter, int mode, int ff)
{
    (void)channel;
    // Order matters: graph_set_mode records the mode and resets the
    // GS; graph_initialize then programs the CRTC registers for that
    // mode. The reverse order would wipe the CRTC programming again.
    // librw overwrites framebuffer/display registers itself afterwards.
    // SCE mode enum (NTSC=0, PAL=1) differs from ps2sdk graph enum
    // (GRAPH_MODE_NTSC=1, GRAPH_MODE_PAL=2): map before calling.
    graph_set_mode(inter, mode == 1 ? 2 : 1, ff, ff);
    graph_initialize(0, 640, 448, 0, 0, 0);
    // graph_initialize alone leaves the display output disabled
    // (PMODE.EN1 = 0); PCSX2 then reports "No Image" forever.
    graph_enable_output();
    // Belt and braces: force SMODE2 interlace/field bits directly
    // (MODE bits stay 0 = NTSC, matching librw's VIDEOMODE).
    *GS_REG_SMODE2 = GS_SET_SMODE2(inter ? 1 : 0, ff ? 1 : 0, 0);
}

void
sceGsResetPath(void)
{
    // Modern ps2sdk has no GIF path reset; channel init happens in
    // sceDmaReset/dma_reset at device open.
}

void
sceGsSyncPath(int channel, int immediate)
{
    (void)channel;
    (void)immediate;
    sceDmaChan *gif = sceDmaGetChan(SCE_DMA_GIF);
    // Sync = wait until the GIF path is idle, with a safety cap so a
    // broken transfer can never hang the EE forever.
    for (long i = 0; i < 2000000L && gif->chcr.STR == 1; i++) { }
}

void
sceGsSyncV(int channel)
{
    (void)channel;
    // Poll the GS CSR VSINT bit directly (same as ps2sdk's
    // graph_wait_vsync), but bounded: if the CRTC never signals,
    // return anyway instead of hanging the whole program.
    static bool printed = false;
    volatile unsigned long *csr = GS_REG_CSR;
    if (!printed) {
        printf("SyncV first CSR=%08x SMODE2=%08x\n",
               (unsigned int)*csr, (unsigned int)*GS_REG_SMODE2);
        fflush(stdout);
        printed = true;
    }
    for (long i = 0; i < 5000000L; i++) {
        unsigned long v = *csr;
        if (v & 0x8UL) { // VSINT set: acknowledge by writing the bit back
            *csr = v | 0x8UL;
            break;
        }
    }
}

// ------------------------------------------------------------------ PC timer
// librw starts this counter once each frame. COP0 Count runs continuously
// at 294912 ticks/ms (500 PAL VSyncs). Unsigned subtraction handles wrap.
static unsigned int frameStart452;

static inline unsigned int readCount452(void)
{
    unsigned int count;
    __asm__ volatile ("mfc0 %0, $9" : "=r" (count));
    return count;
}

void
scePcStart(int config, int counter, int mode)
{
    (void)config;
    (void)mode;
    frameStart452 = readCount452() - (unsigned int)counter;
}

unsigned int
scePcGetCounter0(void)
{
    return readCount452() - frameStart452;
}

// ------------------------------------------------------------------ SIF
void
sceSifInitRpc(int mode)
{
    SifInitRpc(mode);
}

// Embedded IOP modules (linked from ps2sdk irx files, see Makefile).
// Loading from memory makes the ELF a single self-contained file:
// no host folder layout needed at boot.
extern "C" {
extern const unsigned char _binary_sio2man_irx_start[];
extern const unsigned char _binary_sio2man_irx_end[];
extern const unsigned char _binary_padman_irx_start[];
extern const unsigned char _binary_padman_irx_end[];
extern const unsigned char _binary_audsrv_irx_start[];
extern const unsigned char _binary_audsrv_irx_end[];
extern const unsigned char _binary_libsd_irx_start[];
extern const unsigned char _binary_libsd_irx_end[];
extern const unsigned char _binary_cdfs_irx_start[];
extern const unsigned char _binary_cdfs_irx_end[];
}

static int
loadEmbedded(const unsigned char *start, const unsigned char *end,
             int arg_len, const char *args)
{
    // Copy into a 16-byte aligned EE buffer; SIF DMA prefers alignment.
    static unsigned char buf[65536] __attribute__((aligned(16)));
    unsigned int size = (unsigned int)(end - start);
    const unsigned char *ptr = start;
    if (size <= sizeof(buf)) {
        memcpy(buf, start, size);
        ptr = buf;
    }
    return SifExecModuleBuffer((void*)ptr, size, arg_len, args, nil);
}

int
sceSifLoadModule(const char *path, int arg_len, const char *args)
{
    // Wichtig (Emulator-Befund): Module aus dem Speicher laden
    // (SifExecModuleBuffer) startet sie in PCSX2 nicht wirklich -
    // padInit/audsrv_init blieben dann ohne Antwort haengen.
    // Echte Ladungen ueber rom0: bzw. cdrom0: laufen dagegen und
    // antworten (PS2SDK-Beispiele laden genau so). Eingebettete
    // Kopien bleiben als Rueckfall fuer Geraete ohne diese Wege.
    if (strstr(path, "sio2man")) {
        int rc = SifLoadModule("rom0:SIO2MAN", 0, NULL);
        printf("loadmod sio2man rom0 rc=%d\n", rc);
        fflush(stdout);
        if (rc >= 0) return rc;
        rc = loadEmbedded(_binary_sio2man_irx_start,
                          _binary_sio2man_irx_end, arg_len, args);
        printf("loadmod sio2man embedded rc=%d\n", rc);
        fflush(stdout);
        return rc;
    }
    if (strstr(path, "padman")) {
        int rc = SifLoadModule("rom0:PADMAN", 0, NULL);
        printf("loadmod padman rom0 rc=%d\n", rc);
        fflush(stdout);
        if (rc >= 0) return rc;
        rc = loadEmbedded(_binary_padman_irx_start,
                          _binary_padman_irx_end, arg_len, args);
        printf("loadmod padman embedded rc=%d\n", rc);
        fflush(stdout);
        return rc;
    }
    if (strstr(path, "libsd")) {
        int rc = SifLoadModule("rom0:LIBSD", 0, NULL);
        printf("loadmod libsd rom0 rc=%d\n", rc);
        fflush(stdout);
        if (rc >= 0) return rc;
        rc = loadEmbedded(_binary_libsd_irx_start,
                          _binary_libsd_irx_end, arg_len, args);
        printf("loadmod libsd embedded rc=%d\n", rc);
        fflush(stdout);
        return rc;
    }
    if (strstr(path, "audsrv")) {
        int rc = SifLoadModule("cdrom0:\\AUDSRV.IRX;1", 0, NULL);
        printf("loadmod audsrv cdrom rc=%d\n", rc);
        fflush(stdout);
        if (rc >= 0) return rc;
        rc = loadEmbedded(_binary_audsrv_irx_start,
                          _binary_audsrv_irx_end, arg_len, args);
        printf("loadmod audsrv embedded rc=%d\n", rc);
        fflush(stdout);
        return rc;
    }
    if (strstr(path, "cdfs")) {
        printf("loadmod cdfs...\n");
        int rc = loadEmbedded(_binary_cdfs_irx_start,
                              _binary_cdfs_irx_end, arg_len, args);
        printf("loadmod cdfs rc=%d\n", rc);
        return rc;
    }
    return SifLoadModule(path, arg_len, args);
}

// ------------------------------------------------- foreign backend stubs
// librw's texture/skin/matfx objects dispatch to every backend at
// runtime. Those entry points are never called on PS2 (the platform
// check selects the ps2 implementation), but the symbols must exist
// for the link. All stubs are unreachable no-ops.
namespace rw {

namespace gl3 {
void *destroyNativeData(void *object, int32, int32) { (void)object; return nil; }
Texture *readNativeTexture(Stream *) { return nil; }
void writeNativeTexture(Texture *, Stream *) { }
uint32 getSizeNativeTexture(Texture *) { return 0; }
void initSkin(void) { }
void initMatFX(void) { }
void registerPlatformPlugins(void) { }
}

namespace d3d8 {
void *destroyNativeData(void *object, int32, int32) { (void)object; return nil; }
Stream *readNativeData(Stream *stream, int32, void *, int32, int32) { return stream; }
Stream *writeNativeData(Stream *stream, int32, void *, int32, int32) { return stream; }
int32 getSizeNativeData(void *, int32, int32) { return 0; }
Texture *readNativeTexture(Stream *) { return nil; }
void writeNativeTexture(Texture *, Stream *) { }
uint32 getSizeNativeTexture(Texture *) { return 0; }
void initSkin(void) { }
void initMatFX(void) { }
void registerPlatformPlugins(void) { }
}

namespace d3d9 {
void *destroyNativeData(void *object, int32, int32) { (void)object; return nil; }
Stream *readNativeData(Stream *stream, int32, void *, int32, int32) { return stream; }
Stream *writeNativeData(Stream *stream, int32, void *, int32, int32) { return stream; }
int32 getSizeNativeData(void *, int32, int32) { return 0; }
Texture *readNativeTexture(Stream *) { return nil; }
void writeNativeTexture(Texture *, Stream *) { }
uint32 getSizeNativeTexture(Texture *) { return 0; }
void initSkin(void) { }
void initMatFX(void) { }
void registerPlatformPlugins(void) { }
}

namespace xbox {
int32 nativeRasterOffset = 0;
void *destroyNativeData(void *object, int32, int32) { (void)object; return nil; }
Stream *readNativeData(Stream *stream, int32, void *, int32, int32) { return stream; }
Stream *writeNativeData(Stream *stream, int32, void *, int32, int32) { return stream; }
int32 getSizeNativeData(void *, int32, int32) { return 0; }
Stream *readNativeSkin(Stream *stream, int32, void *, int32) { return stream; }
Stream *writeNativeSkin(Stream *stream, int32, void *, int32) { return stream; }
int32 getSizeNativeSkin(void *, int32) { return 0; }
Texture *readNativeTexture(Stream *) { return nil; }
void writeNativeTexture(Texture *, Stream *) { }
uint32 getSizeNativeTexture(Texture *) { return 0; }
void initSkin(void) { }
void initMatFX(void) { }
void registerPlatformPlugins(void) { }
}

namespace wdgl {
void *destroyNativeData(void *object, int32, int32) { (void)object; return nil; }
Stream *readNativeData(Stream *stream, int32, void *, int32, int32) { return stream; }
Stream *writeNativeData(Stream *stream, int32, void *, int32, int32) { return stream; }
int32 getSizeNativeData(void *, int32, int32) { return 0; }
Stream *readNativeSkin(Stream *stream, int32, void *, int32) { return stream; }
Stream *writeNativeSkin(Stream *stream, int32, void *, int32) { return stream; }
int32 getSizeNativeSkin(void *, int32) { return 0; }
void initSkin(void) { }
void initMatFX(void) { }
void registerPlatformPlugins(void) { }
}

namespace d3d {
int32 nativeRasterOffset = 0;
void allocateDXT(Raster *, int32, int32, bool32) { }
void setTexels(Raster *, void *, int32) { }
}

}
