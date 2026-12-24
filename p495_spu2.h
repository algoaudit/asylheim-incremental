// 495: SPU2-Stimmenmanager Kern 1 (libsd/sceSd direkt, PS2SDK, AFL-freie Lizenz wie libps2snd).
// Kern 0 bleibt AUDSRV (PCM-Bus + 24 ADPCM-Kanaele aus 485). Zusammen 48 Hardwarestimmen:
// audsrv-Kanaele 0..23 (Kern 0) + libsd-Stimmen (Kern 1). Reservierungen:
//   Kern 1 Stimme 18: Ambiente-Ring (p495_stream.h), 22/23: Radio (ps2snd oder Ring-Fallback).
//   Kern 1 Stimmen 0..17,19,20,21: SFX-Pool mit Prioritaeten (Stehlen der niedrigsten Prioritaet).
// Nur der Audio-Faden ruft diese Funktionen (wie 485).
#include <libsd.h>
#include <ps2snd.h>

static volatile int g495block = 0; // Audio-Worker-Bloecke (512 Samples @22050 = 1024 @44100)
static int g495sndRc = -999;       // Ladeergebnis ps2snd.irx
static unsigned g495transTicks = 0, g495transCalls = 0, g495konOk = 0, g495konTry = 0;

#define P495_SPU_BASE 0x10000u
static u32 g495bankAddr[18];
static int g495bankBlocks[18];
static int g495bankOk = 0;

// Stimme: 0..23 Kern-1-Nr. prio: 0=frei, sonst Klasse (hoeher = wichtiger)
struct V495 { int prio; int kind; int freeAt; unsigned stamp; };
static V495 g495v[24];
static unsigned g495stamp = 1;

static int prio495(int kind) {
    switch (kind) {
        case 17: return 70; // Explosion
        case 13: return 60; // Schuss
        case 10: return 55; // Sirene
        case 16: return 52; // Treffer
        case 12: return 45; // Tuer
        case 8:  return 40; // Hupe
        case 5: case 14: case 15: return 30; // Schritte
        default: return 25;
    }
}

static int g495lockHeld = 0; // 1 waehrend init495 (Audio-Worker haelt sifLockSema bereits, s. audioWorkerMain)
// Upload EE-RAM -> SPU-RAM Kern 1 (blockierend bis Transstatus frei, mit Obergrenze).
static int trans495(int voice, const unsigned char *src, u32 spuAddr, int bytes) {
    int tookLock = (sifLockSema >= 0 && !g495lockHeld);
    if (tookLock) WaitSema(sifLockSema);
    unsigned t0 = cpu_ticks();
    // ps2snd-VoiceTrans meldet Erfolg als Bytezahl (>=0), -1 wenn beschaeftigt/abgewiesen.
    // DMA-Modus: nur der erste Transfer je Lauf gelingt, alle Folgen -1 (Emulolaeufe 3+4,
    // vermutlich DMA-IRQ-Rueckmeldung in PCSX2). IO-Modus (CPU-Kopie) als Ausweg.
    int rc = -1;
    for (int attempt = 0; attempt < 5; attempt++) {
        u32 a = spuAddr;
        rc = sceSdVoiceTrans((s16)SD_VOICE(1, voice), (u16)(SD_TRANS_WRITE | SD_TRANS_MODE_IO), (u8 *)src, &a, (u32)bytes);
        if (rc >= 0) break;
        for (int spins = 0; spins < 80; spins++) {
            if (sceSdVoiceTransStatus((s16)SD_VOICE(1, voice), 0) == 0) break;
        }
    }
    if (rc >= 0) {
        for (int spins = 0; spins < 200; spins++) {
            if (sceSdVoiceTransStatus((s16)SD_VOICE(1, voice), 0) == 0) break;
        }
    }
    g495transTicks += cpu_ticks() - t0;
    g495transCalls++;
    if (tookLock) SignalSema(sifLockSema);
    return rc;
}

static void voiceParam495(int v) {
    int vc = SD_VOICE(1, v);
    sceSdSetParam((u16)(SD_VPARAM_VOLL | vc), 0);
    sceSdSetParam((u16)(SD_VPARAM_VOLR | vc), 0);
    sceSdSetParam((u16)(SD_VPARAM_PITCH | vc), 0x75A); // 593: Bank 22050 Hz -> Pitch 1882 (vorher 2048 = 24000 Hz, 9% zu hoch)
    sceSdSetParam((u16)(SD_VPARAM_ADSR1 | vc), SD_SET_ADSR1(1, 31, 0, 15));
    sceSdSetParam((u16)(SD_VPARAM_ADSR2 | vc), SD_SET_ADSR2(0, 0, 1, 31));
    sceSdSetSwitch((u16)(SD_SWITCH_VMIXL | vc), 0x3FFF);
    sceSdSetSwitch((u16)(SD_SWITCH_VMIXR | vc), 0x3FFF);
    sceSdSetParam((u16)(SD_PARAM_EVOLL | vc), 0);
    sceSdSetParam((u16)(SD_PARAM_EVOLR | vc), 0);
}
// KON/KOFF direkt ins SPU2-Register (Kern 1):
// Der ps2snd-EE-RPC schneidet die Maske auf u16 ab, Stimmen >=16 liessen
// sich nie starten (Emulofund Lauf D: Radio/Umgebung stumm trotz Daten).
// Physische Karte (ps2sdk iop/include/spu2regs.h): u16-Register ab
// 0xBF900000 (IOP) = 0xBF802000 (EE), Kern-Offset 0x400, KON_HI bei
// 0x1A0 (Stimmen 16..23), KON_LO bei 0x1A2 (Stimmen 0..15) -> Kern 1:
// HI 0xBF8025A0, LO 0xBF8025A2; KOFF: 0xBF8025A4 / 0xBF8025A6.
static void kon495mmio(int v) {
    if (v < 16) *(volatile unsigned short *)0xBF8025A2u = (unsigned short)(1u << v);
    else *(volatile unsigned short *)0xBF8025A0u = (unsigned short)(1u << (v - 16));
}
static void kon495(int v) {
    g495konTry++;
    kon495mmio(v);
    if (sceSdGetParam((u16)(SD_VPARAM_ENVX | SD_VOICE(1, v))) > 0) g495konOk++;
}
static void koff495(int v) {
    if (v < 16) *(volatile unsigned short *)0xBF8025A6u = (unsigned short)(1u << v);
    else *(volatile unsigned short *)0xBF8025A4u = (unsigned short)(1u << (v - 16));
}
// Dauerstimmen brauchen Sustain-Level 15 statt 0 (voiceParam495): sonst
// faellt die Huellkurve in den Sustain ab und wird stumm (Emulofund Lauf 7).
static void sustain495(int v) {
    sceSdSetParam((u16)(SD_VPARAM_ADSR2 | SD_VOICE(1, v)), SD_SET_ADSR2(15, 0, 1, 31));
}

// gainL/gainR: 0..255 (160 = 485-Standardpegel). Rueckgabe Kern-1-Stimme oder -1.
static int spu495Play(int kind, int gainL, int gainR, int prio) {
    if (kind < 0 || kind >= 18 || !g495bankAddr[kind]) return -1;
    if (gainL <= 0 && gainR <= 0) return -1;
    int pick = -1;
    for (int v = 0; v < 24; v++) {
        if (v == 18 || v == 22 || v == 23) continue; // reserviert (Ambiente/Radio)
        if (!g495v[v].prio || g495block >= g495v[v].freeAt) { pick = v; break; }
    }
    if (pick < 0) { // Stehlen: niedrigste Prioritaet (aelteste) unterhalb der Anfrage
        int bestP = prio;
        for (int v = 0; v < 24; v++) {
            if (v == 18 || v == 22 || v == 23) continue;
            if (g495v[v].prio && g495v[v].prio < bestP) { bestP = g495v[v].prio; pick = v; }
        }
        if (pick >= 0) koff495(pick);
    }
    if (pick < 0) return -1;
    int vc = SD_VOICE(1, pick);
    sceSdSetAddr((u16)(SD_ADDR_TSA | vc), g495bankAddr[kind]);
    sceSdSetAddr((u16)(SD_VADDR_LSAX | vc), g495bankAddr[kind]);
    int vl = gainL * 16383 / 255, vr = gainR * 16383 / 255;
    if (vl > 16383) vl = 16383; if (vr > 16383) vr = 16383;
    sceSdSetParam((u16)(SD_VPARAM_VOLL | vc), (u16)vl);
    sceSdSetParam((u16)(SD_VPARAM_VOLR | vc), (u16)vr);
    g495v[pick].prio = prio; g495v[pick].kind = kind; g495v[pick].stamp = g495stamp++;
    g495v[pick].freeAt = g495block + (g495bankBlocks[kind] * 28) / 512 + 3;
    kon495(pick);
#ifdef ASYLHEIM_QA_HOFKAMERA
    printf("p495QA play k=%d v=%d prio=%d envx=%d\n", kind, pick, prio,
           (int)sceSdGetParam((u16)(SD_VPARAM_ENVX | SD_VOICE(1, pick))));
#endif
    return pick;
}

static void init495(void) {
    // Laeuft im Audio-Worker unter gehaltener sifLockSema (audioWorkerMain):
    // trans495 darf dann nicht erneut warten (Deadlock, Emulofund 20:45 UTC).
    // Kern-1-Freigabe per sceSdInit(1) + SetCoreAttr(0x1C01) unten.
    g495lockHeld = 1;
    printf("pak495 init core1 sndRc=%d\n", g495sndRc); fflush(stdout);
    if (g495sndRc < 0) { printf("pak495 init uebersprungen: ps2snd fehlt, Fallback 485/HPC1\n"); fflush(stdout); g495lockHeld = 0; return; }
    // Pflicht: bindet den ps2snd-RPC-Server (EE-sceSd* stammen aus libps2snd.a).
    // Ohne Bindung haengt der erste sceSd-Aufruf fuer immer (Emulofund 21:18 UTC).
    int rcSdInit = sceSdInit(1);
    printf("pak495 sceSdInit rc=%d\n", rcSdInit); fflush(stdout);
    sceSdSetCoreAttr((u16)0x1C01, (u16)SD_SPU2_ON);
    printf("pak495 core1 on ok\n"); fflush(stdout);
    sceSdSetParam((u16)(SD_PARAM_MVOLL | 1), 0x3FFF);
    sceSdSetParam((u16)(SD_PARAM_MVOLR | 1), 0x3FFF);
    printf("pak495 init mvol core1 ok\n"); fflush(stdout);
    for (int v = 0; v < 24; v++) voiceParam495(v);
    printf("pak495 init voiceparams ok\n"); fflush(stdout);
    u32 addr = P495_SPU_BASE;
    int ok = 0, failRc = 0;
    for (int k = 0; k < 18; k++) {
        if (!p485data[k] || p485size[k] <= 16) continue;
        addr = (addr + 255) & ~255u;
        int bytes = p485size[k] - 16;
        int rc = trans495(0, p485data[k] + 16, addr, bytes);
        printf("pak495 bankupload k=%d rc=%d\n", k, rc); fflush(stdout);
        if (rc < 0) { failRc = rc; continue; }
        g495bankAddr[k] = addr;
        g495bankBlocks[k] = bytes / 16;
        addr += (bytes + 15) & ~15;
        ok++;
    }
    g495bankOk = ok;
    printf("pak495 bank core1 ok=%d failRc=%d endAddr=%05x transTicks=%u konProbe0=%d\n",
           ok, failRc, addr, g495transTicks, (int)sceSdGetParam((u16)(SD_VPARAM_ENVX | SD_VOICE(1, 0))));
    fflush(stdout);
    g495lockHeld = 0;
}
