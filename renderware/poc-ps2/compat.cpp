// Compat implementations: old SCE SDK calls used by librw's PS2 backend,
// mapped to the open modern ps2sdk (v1.2.0 tarball layout).
#include <rw.h>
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

// Count quads of a DMAC chain in memory until (and including) its END tag.
// Tag low word: QWC in bits 0-15, tag ID in bits 28-30 (END = 7).
static int
chainQwc(void *data)
{
    u_long128 *tag = (u_long128*)data;
    int total = 0;
    for (;;) {
        unsigned int low = (unsigned int)*tag;
        int qwc = (int)(low & 0xFFFF);
        int id = (int)((low >> 28) & 7);
        total += 1 + qwc;
        if (id == 7) break; // DMAend
        tag += 1 + qwc;
    }
    return total;
}

void
sceDmaSend(sceDmaChan *chan, void *data)
{
    int channel = (int)((unsigned int)chan - dmacChcrAddr[0]) / 0x1000;
    // Channel blocks are not evenly spaced above; find the index instead.
    for (int i = 0; i < 10; i++)
        if ((unsigned int)chan == dmacChcrAddr[i]) channel = i;
    dma_channel_send_chain(channel, data, chainQwc(data), 0, 0);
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
    graph_set_mode(inter, mode, ff, ff);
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
    while (gif->chcr.STR == 0) { }
}

void
sceGsSyncV(int channel)
{
    (void)channel;
    graph_wait_vsync();
}

// ------------------------------------------------------------------ PC timer
void
scePcStart(int config, int counter, int mode)
{
    (void)config;
    (void)counter;
    (void)mode;
}

unsigned int
scePcGetCounter0(void)
{
    unsigned int count;
    __asm__ volatile ("mfc0 %0, $9" : "=r" (count));
    // COP0 count runs at half the EE clock; librw expects EE-clock units.
    return count * 2;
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
    if (strstr(path, "sio2man"))
        return loadEmbedded(_binary_sio2man_irx_start,
                            _binary_sio2man_irx_end, arg_len, args);
    if (strstr(path, "padman"))
        return loadEmbedded(_binary_padman_irx_start,
                            _binary_padman_irx_end, arg_len, args);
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
