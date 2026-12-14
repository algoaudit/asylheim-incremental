// Compat: old SCE SDK <libdma.h> on top of modern ps2sdk dma.h.
// sceDmaChan is a view over the hardware DMAC channel registers;
// chcr bit layout follows the EE DMAC CHCR register.
#ifndef COMPAT_LIBDMA_H
#define COMPAT_LIBDMA_H
#include <dma.h>
#include <dma_registers.h>

#define SCE_DMA_VIF0    0
#define SCE_DMA_VIF1    1
#define SCE_DMA_GIF     2
#define SCE_DMA_fromIPU 3
#define SCE_DMA_toIPU   4
#define SCE_DMA_fromSIF0 5
#define SCE_DMA_toSIF1  6
#define SCE_DMA_SIF2    7
#define SCE_DMA_fromSPR 8
#define SCE_DMA_toSPR   9

typedef struct sceDmaChan {
    volatile struct {
        unsigned int DIR : 1;
        unsigned int _pad0 : 1;
        unsigned int MODE : 2;
        unsigned int ASP : 2;
        unsigned int TTE : 1;
        unsigned int TIE : 1;
        unsigned int STR : 1;
        unsigned int _pad1 : 7;
        unsigned int TAG : 16;
    } chcr;
    volatile unsigned int _regs[23]; // MADR/QWC/TADR/ASR padding, unused
} sceDmaChan;

sceDmaChan *sceDmaGetChan(int channel);
void sceDmaSend(sceDmaChan *chan, void *data);
void sceDmaReset(int channel);

#endif
