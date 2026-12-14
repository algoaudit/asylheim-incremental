// Compat: old SCE SDK <eestruct.h> (EE register structs).
// librw only includes it; register addresses live in ee_regs.h.
#ifndef COMPAT_EESTRUCT_H
#define COMPAT_EESTRUCT_H
#include <ee_regs.h>
// ps2immed.cpp expects the SCE_GIF_* helpers from the old toolkit headers.
#include <libgraph.h>
#endif
