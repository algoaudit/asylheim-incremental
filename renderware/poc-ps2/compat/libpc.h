// Compat: old SCE SDK <libpc.h> performance counters.
// Implemented in compat.cpp on top of the EE COP0 count register.
#ifndef COMPAT_LIBPC_H
#define COMPAT_LIBPC_H

// Counter config bits (values are ignored by our scePcStart stub).
#define SCE_PC0_CPU_CYCLE 0x00000001
#define SCE_PC_U0 0x00000004
#define SCE_PC_S0 0x00000008
#define SCE_PC_K0 0x00000010
#define SCE_PC_EXL0 0x00000020
#define SCE_PC1_DCACHE_MISS 0x00000100
#define SCE_PC_U1 0x00000400
#define SCE_PC_CTE 0x80000000

#define TIMERCONTROL 0

#define DI() __asm__ __volatile__ ("di")
#define EI() __asm__ __volatile__ ("ei")

void scePcStart(int config, int counter, int mode);
unsigned int scePcGetCounter0(void);

#endif
