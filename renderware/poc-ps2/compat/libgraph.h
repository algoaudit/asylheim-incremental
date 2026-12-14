// Compat: old SCE SDK <libgraph.h> on top of modern ps2sdk.
// Register setters/addresses map to gs_gp.h / gs_privileged.h,
// whose bit layouts are the hardware definitions.
#ifndef COMPAT_LIBGRAPH_H
#define COMPAT_LIBGRAPH_H
#include <graph.h>
#include <gs_gp.h>
#include <gs_privileged.h>
#include <kernel.h>
#include <ee_regs.h>

// CRT modes (SCE values; also match modern graph_set_mode args)
#define SCE_GS_NTSC 0
#define SCE_GS_PAL 1
#define SCE_GS_NONINTERLACE 0
#define SCE_GS_INTERLACE 1
#define SCE_GS_FIELD 0
#define SCE_GS_FRAME 1

// GIF tag helpers. Layout of the low 64 bits:
// NLOOP 0-14, EOP 15, PRE 46, PRIM 47-57, FLG 58-59, NREG 60-63.
#define SCE_GIF_PACKED 0
#define SCE_GIF_REGLIST 1
#define SCE_GIF_IMAGE 2
#define SCE_GIF_SET_TAG(nloop, eop, pre, prim, flg, nreg) \
    (((unsigned long)(nloop) & 0x7FFF) | \
     (((unsigned long)(eop) & 1) << 15) | \
     (((unsigned long)(pre) & 1) << 46) | \
     (((unsigned long)(prim) & 0x7FF) << 47) | \
     (((unsigned long)(flg) & 3) << 58) | \
     (((unsigned long)(nreg) & 0xF) << 60))

// Register value setters (SCE PMODE setter had a 7th NFLD arg, always 0 here)
#define SCE_GS_SET_PMODE(en1, en2, mmod, amod, slbg, alp, nfld) \
    GS_SET_PMODE(en1, en2, mmod, amod, slbg, alp)
#define SCE_GS_SET_DISPFB(fbp, fbw, psm, dbx, dby) GS_SET_DISPFB(fbp, fbw, psm, dbx, dby)
#define SCE_GS_SET_FRAME(fba, fbw, psm, fmsk) GS_SET_FRAME(fba, fbw, psm, fmsk)
#define SCE_GS_SET_ZBUF(zba, zsm, zmsk) GS_SET_ZBUF(zba, zsm, zmsk)
#define SCE_GS_SET_XYOFFSET(x, y) GS_SET_XYOFFSET(x, y)
#define SCE_GS_SET_SCISSOR(x0, x1, y0, y1) GS_SET_SCISSOR(x0, x1, y0, y1)

// GIF register IDs for A+D packets
#define SCE_GS_FRAME_1 GS_REG_FRAME_1
#define SCE_GS_FRAME_2 GS_REG_FRAME_2
#define SCE_GS_ZBUF_1 GS_REG_ZBUF_1
#define SCE_GS_ZBUF_2 GS_REG_ZBUF_2
#define SCE_GS_XYOFFSET_1 GS_REG_XYOFFSET_1
#define SCE_GS_XYOFFSET_2 GS_REG_XYOFFSET_2
#define SCE_GS_SCISSOR_1 GS_REG_SCISSOR_1
#define SCE_GS_SCISSOR_2 GS_REG_SCISSOR_2

// Privileged GS registers (pointer macros, as in SCE libgraph.h)
#define GS_PMODE GS_REG_PMODE
#define GS_DISPFB1 GS_REG_DISPFB1
#define GS_DISPLAY1 GS_REG_DISPLAY1
#define GS_DISPFB2 GS_REG_DISPFB2
#define GS_DISPLAY2 GS_REG_DISPLAY2
#define GS_BGCOLOR GS_REG_BGCOLOR

// Pixel storage modes (hardware PSM values)
#define SCE_GS_PSMCT32 0x00
#define SCE_GS_PSMCT24 0x01
#define SCE_GS_PSMCT16 0x02
#define SCE_GS_PSMCT16S 0x0A
#define SCE_GS_PSMZ32 0x30
#define SCE_GS_PSMZ24 0x31
#define SCE_GS_PSMZ16 0x32
#define SCE_GS_PSMZ16S 0x3A

// PRIM field values (low 3 bits of the PRIM register)
#define SCE_GS_PRIM_POINTLIST 0
#define SCE_GS_PRIM_LINELIST 1
#define SCE_GS_PRIM_LINESTRIP 2
#define SCE_GS_PRIM_TRIANGLE 3
#define SCE_GS_PRIM_TRISTRIP 4
#define SCE_GS_PRIM_TRIFAN 5
#define SCE_GS_PRIM_SPRITE 6

// GIF register IDs used by librw's PS2 backend
#define SCE_GS_PRIM GS_REG_PRIM
#define SCE_GS_RGBAQ GS_REG_RGBAQ
#define SCE_GS_XYZ2 GS_REG_XYZ2
#define SCE_GS_TEX0_1 GS_REG_TEX0_1
#define SCE_GS_TEX1_1 GS_REG_TEX1_1
#define SCE_GS_CLAMP_1 GS_REG_CLAMP_1
#define SCE_GS_PRMODECONT GS_REG_PRMODECONT
#define SCE_GS_PRMODE GS_REG_PRMODE
#define SCE_GS_FOGCOL GS_REG_FOGCOL
#define SCE_GS_TEXFLUSH GS_REG_TEXFLUSH
#define SCE_GS_ALPHA_1 GS_REG_ALPHA_1
#define SCE_GS_COLCLAMP GS_REG_COLCLAMP
#define SCE_GS_TEST_1 GS_REG_TEST_1
#define SCE_GS_FINISH GS_REG_FINISH

// Register setters
#define SCE_GS_SET_PRMODE(iip, tme, fge, abe, aa1, fst, ctxt, fix) \
    GS_SET_PRMODE(iip, tme, fge, abe, aa1, fst, ctxt, fix)
#define SCE_GS_SET_RGBAQ(r, g, b, a, q) GS_SET_RGBAQ(r, g, b, a, q)
#define SCE_GS_SET_TEST(aten, atMeth, atref, atfail, daten, datmd, zten, ztmeth) \
    GS_SET_TEST(aten, atMeth, atref, atfail, daten, datmd, zten, ztmeth)
#define SCE_GS_SET_XYZ(x, y, z) GS_SET_XYZ(x, y, z)

// Privileged registers and status masks
#define GS_CSR GS_REG_CSR
#define GS_IMR GS_REG_IMR
#define GS_CSR_SIGNAL_M (1UL << 0)
#define GS_CSR_FINISH_M (1UL << 1)
#define GS_IMR_FINISHMSK_M (1UL << 8)
#define GS_IMR_SIGMSK_M (1UL << 9)
#define GIF_MODE R_EE_GIF_CTRL
#define VIF1_MARK R_EE_VIF1_MARK
#define VIF1_FBRST R_EE_VIF1_FBRST

void sceGsResetGraph(int channel, int inter, int mode, int ff);
void sceGsResetPath(void);
void sceGsSyncPath(int channel, int immediate);
void sceGsSyncV(int channel);

#endif
