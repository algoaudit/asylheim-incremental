// Compat: old SCE SDK pad names on top of modern ps2sdk libpad.h.
#ifndef COMPAT_LIBPAD_H
#define COMPAT_LIBPAD_H
#include_next <libpad.h>

#ifndef scePadDmaBufferMax
#define scePadDmaBufferMax 256
#endif
#define scePadInit padInit
#define scePadPortOpen padPortOpen

// Old scePadRead filled a raw byte buffer; modern padRead wants the
// padButtonStatus struct (same byte layout: stat, id, buttons, sticks).
static inline unsigned char
scePadRead(int port, int slot, void *data)
{
    return padRead(port, slot, (struct padButtonStatus *)data);
}

#endif
