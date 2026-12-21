// 495: Kontinuierliches SPU2-ADPCM-Streaming von DVD.
// Radio: ps2snd.irx (IOP liest die Datei selbst, Doppelpuffer im SPU-RAM, Stimmen Kern 1 22/23).
//        Fallback falls ps2snd nicht oeffnet: EE-Ring-Streamer (gleiche Stimmen, EE liest Bloecke).
// Umgebung: EE-Ring-Streamer auf Kern-1-Stimme 18 (Doppelpuffer = Ring im SPU-RAM; ps2snd kann nur
//        einen Stream, ein IOP-Compiler fehlt im Tree - DVD-Lesen EE-seitig, Dekodierung durch SPU2).
// Dateien auf der Disc (495e): ZR{s}{track:04}.ADP (Radio, 22050 Stereo), ZA{sender}0000.ADP (Umgebung, 22050 Mono).
// Fehlt eine Datei, greift der alte HPC1-Pfad aus 485 (Integrationssicherheit).

static volatile int g495skipRadio = 0, g495skipAmb = 0;
static int g495radioLive = 0;
static volatile int g495luaGate = 1; // V71 Boot-Race: Disc-Streaming erst nach Lua-Load (engineInit gibt frei)

static FILE *open495(const char *name) {
    char p[80];
    snprintf(p, sizeof(p), "cdrom0:\\%s;1", name); FILE *f = fopen(p, "rb"); if (f) return f;
    snprintf(p, sizeof(p), "cdrom0:%s", name); f = fopen(p, "rb"); if (f) return f;
    return fopen(name, "rb");
}
static long long adpBlocks495(FILE *f, int ch) {
    if (!f) return 0;
    long cur = ftell(f);
    fseek(f, 0, SEEK_END); long sz = ftell(f); fseek(f, cur, SEEK_SET);
    return sz > 16 ? (sz - 16) / (16 * ch) : 0;
}
// 495e: Z-Praefix - die IOP-cdfs-Verzeichnissuche findet die Boot-ELF
// (SLES_999.99) sonst hinter 390 Root-Dateien nicht (open fail).
static void radioName495(char *out, int station, int track) {
    snprintf(out, 24, "ZR%d%04d.ADP", station, track);
}
static void ambName495(char *out, int sender) {
    snprintf(out, 24, "ZA%d0000.ADP", sender);
}

// ---------------- Umgebung: EE-Ring (Stimme 18) ----------------
struct Amb495 {
    FILE *f; int sender; bool live; int volReg;
    long long fileBlocks, filePos;
    int writeBlock; int restartBlock; // Ringblock mit Loop-Neustart (Predictor-Reset)
    int retryAt;
    unsigned char buf[16384] __attribute__((aligned(64))); // 495d: 64er-Ausrichtung der SIF-DMA-Quelle
};
static Amb495 amb495;
#define AMB495_BASE 0x40000u // Bank (ab 0x10000) endet bei 0x33E70; Ring 0x40000..0x60000
#define AMB495_RINGBLOCKS 8192
#define AMB495_CHUNK 1024

static void ambStop495(void) {
    if (amb495.live) koff495(18);
    if (amb495.f) { fclose(amb495.f); amb495.f = NULL; }
    amb495.live = false;
}
static void ambUploadChunk495(void) {
    int bytes = AMB495_CHUNK * 16;
    if (amb495.filePos >= amb495.fileBlocks) {
        amb495.restartBlock = amb495.writeBlock;
        fseek(amb495.f, 16, SEEK_SET);
        amb495.filePos = 0;
    }
    int want = bytes;
    long long left = (amb495.fileBlocks - amb495.filePos) * 16;
    if (left < want) want = (int)left;
    int got = want > 0 ? (int)fread(amb495.buf, 1, want, amb495.f) : 0;
    if (got < bytes) memset(amb495.buf + got, 0, bytes - got);
    for (int j = 0; j < AMB495_CHUNK; j++) {
        int zb = (amb495.writeBlock + j) % AMB495_RINGBLOCKS;
        amb495.buf[j * 16 + 1] = (char)(zb == 0 ? 0x04 : (zb == AMB495_RINGBLOCKS - 1 ? 0x03 : 0x00)); // Flags in Byte 1 (Byte 0 = Shift/Filter!)
    }
    int trc = trans495(18, amb495.buf, AMB495_BASE + (u32)(amb495.writeBlock * 16), bytes);
    if (trc < 0) { static int ambFailLogged; if (!ambFailLogged) { ambFailLogged = 1; printf("pak495 ambience upload FAIL rc=%d\n", trc); fflush(stdout); } }
    amb495.filePos += AMB495_CHUNK;
    amb495.writeBlock += AMB495_CHUNK;
    if (amb495.writeBlock >= AMB495_RINGBLOCKS) amb495.writeBlock = 0;
}
static int ambPlayBlock495(void) {
    u32 nax = sceSdGetAddr((u16)(SD_VADDR_NAX | SD_VOICE(1, 18)));
    if (nax < AMB495_BASE || nax >= AMB495_BASE + (u32)(AMB495_RINGBLOCKS * 16)) return -1;
    return (int)((nax - AMB495_BASE) / 16);
}
static void ambTick495(void) {
    bool indoors = insideEnterableBuilding(playerX, playerY, 0) ||
        (fabsf(playerX) < 14.15f && playerY > -8.15f && playerY < 8.15f);
    int want = 0, gainPct = 0;
    if (!indoors) {
        if (weatherState == 2) want = 4;
        else if (weatherState == 1) want = 9;
        else if (dayClock < 5.5f || dayClock > 20.5f) want = 7;
        else if (dayClock < 9.5f) want = 6;
        else if (dayClock > 17.5f && dayClock < 19.5f) want = 8;
        else want = 5;
        gainPct = ((weatherState == 2 ? 44 : 30) * optVolSfx) / 100;
    } else if (gameState == GS_PLAY && gPakTrackCount > 0) {
        want = 5; gainPct = 12 * optVolSfx / 100;
    }
    if (want == 0) { ambStop495(); g495skipAmb = 0; return; }
    if (!amb495.live && amb495.sender == want && amb495.retryAt > g495block) { g495skipAmb = 0; return; }
    if (!amb495.live || amb495.sender != want) {
        ambStop495();
        char nm[24]; ambName495(nm, want);
        FILE *f = open495(nm);
        if (!f) { amb495.sender = want; amb495.retryAt = g495block + 200; g495skipAmb = 0; return; }
        amb495.f = f; amb495.sender = want;
        amb495.fileBlocks = adpBlocks495(f, 1);
        amb495.filePos = 0; amb495.writeBlock = 0; amb495.restartBlock = -1;
        if (amb495.fileBlocks <= 0) { ambStop495(); g495skipAmb = 0; return; }
        for (int i = 0; i < AMB495_RINGBLOCKS / AMB495_CHUNK - 2; i++) ambUploadChunk495();
        int vc = SD_VOICE(1, 18);
        sceSdSetAddr((u16)(SD_ADDR_TSA | vc), AMB495_BASE);
        sceSdSetAddr((u16)(SD_VADDR_LSAX | vc), AMB495_BASE);
        sceSdSetParam((u16)(SD_VPARAM_PITCH | vc), 0x1000);
        amb495.volReg = -1;
        amb495.live = true;
        sustain495(18);
        kon495(18);
        printf("pak495 ambience sender=%d blocks=%lld\n", want, amb495.fileBlocks); fflush(stdout);
    }
    int vr = gainPct * 16383 / 100;
    if (vr != amb495.volReg) {
        amb495.volReg = vr;
        int vc = SD_VOICE(1, 18);
        sceSdSetParam((u16)(SD_VPARAM_VOLL | vc), (u16)vr);
        sceSdSetParam((u16)(SD_VPARAM_VOLR | vc), (u16)vr);
    }
    int ahead;
    int pb = ambPlayBlock495();
    if (pb >= 0) {
        ahead = amb495.writeBlock - pb;
        if (ahead < 0) ahead += AMB495_RINGBLOCKS;
        if (amb495.restartBlock >= 0) {
            int rb = amb495.restartBlock;
            bool crossed = (rb >= pb && rb < amb495.writeBlock);
            if (crossed) {
                koff495(18);
                sceSdSetAddr((u16)(SD_ADDR_TSA | SD_VOICE(1, 18)), AMB495_BASE + (u32)(rb * 16));
                kon495(18);
                amb495.restartBlock = -1;
                printf("pak495 ambience looprestart block=%d\n", rb); fflush(stdout);
            }
        }
    } else {
        ahead = 4096; // NAX unplausibel: grosszuegig nachfuellen (Ring laeuft nicht leer, solange Datei da)
    }
    int guard = 0;
    while (ahead < 2 * AMB495_CHUNK && guard++ < 4) {
        ambUploadChunk495();
        ahead += AMB495_CHUNK;
        if (ahead >= AMB495_RINGBLOCKS) ahead -= AMB495_RINGBLOCKS;
    }
    g495skipAmb = 1;
}

// ---------------- Radio: ps2snd (primaer) / EE-Ring (Fallback) ----------------
#define RADIO495_BUFS 0x100000u
#define RADIO495_RINGBLOCKS 4096
#define RADIO495_CHUNK 1024
struct Radio495 {
    int mode; // 0 offen, 1 ps2snd, 2 EE-Ring
    int station, track; bool playing;
    long long blocks; // Blocks der laufenden Datei (Stereo-Frames/28)
    int volReg;
    FILE *f; long long filePos; int writeBlock;
    unsigned char raw[32768] __attribute__((aligned(64)));
    unsigned char bufL[16384] __attribute__((aligned(64))); // 495d: 64er-Ausrichtung der SIF-DMA-Quelle
    unsigned char bufR[16384] __attribute__((aligned(64)));
};
static Radio495 rad495;

static long long radioBlocks495(const char *name) {
    FILE *f = open495(name);
    if (!f) return 0;
    long long b = adpBlocks495(f, 2);
    fclose(f);
    return b;
}
static int sndOpen495(const char *name, int station, int track) {
    char p1[80], p2[80];
    snprintf(p1, sizeof(p1), "cdrom0:\\%s;1", name);
    snprintf(p2, sizeof(p2), "cdrom0:%s", name);
    int rc = sndStreamOpen(p1, (u32)(SD_VOICE(1, 22) | (SD_VOICE(1, 23) << 16)), STREAM_STEREO, RADIO495_BUFS, 1024);
    if (rc < 0) rc = sndStreamOpen(p2, (u32)(SD_VOICE(1, 22) | (SD_VOICE(1, 23) << 16)), STREAM_STEREO, RADIO495_BUFS, 1024);
    if (rc < 0) rc = sndStreamOpen((char *)name, (u32)(SD_VOICE(1, 22) | (SD_VOICE(1, 23) << 16)), STREAM_STEREO, RADIO495_BUFS, 1024);
    (void)station; (void)track;
    return rc;
}
static u32 g495ringUp, g495ringUnder; // QA-Zaehler: erfolgreiche Nachschuebe / Unterlaeufe
static int g495ringAhead, g495ringPb; // QA: letzter ahead/pb-Stand des Radio-Rings
static void ringUploadChunk495(void) {
    int frames = RADIO495_CHUNK;
    int want = frames * 32;
    long long left = (rad495.blocks - rad495.filePos) * 32;
    if (left < want) want = (int)left;
    int got = want > 0 ? (int)fread(rad495.raw, 1, want, rad495.f) : 0;
    if (got < frames * 32) memset(rad495.raw + got, 0, frames * 32 - got);
    for (int i = 0; i < frames; i++) {
        memcpy(rad495.bufL + i * 16, rad495.raw + i * 32, 16);
        memcpy(rad495.bufR + i * 16, rad495.raw + i * 32 + 16, 16);
        int zb = (rad495.writeBlock + i) % RADIO495_RINGBLOCKS;
        unsigned char fl = zb == 0 ? 0x04 : (zb == RADIO495_RINGBLOCKS - 1 ? 0x03 : 0x00); // Flags Byte 1 (Byte 0 = Shift/Filter); LSAX = Ringanfang
        rad495.bufL[i * 16 + 1] = (char)fl; rad495.bufR[i * 16 + 1] = (char)fl;
    }
    trans495(22, rad495.bufL, 0x70000u + (u32)(rad495.writeBlock * 16), RADIO495_CHUNK * 16);
    trans495(23, rad495.bufR, 0x90000u + (u32)(rad495.writeBlock * 16), RADIO495_CHUNK * 16);
    rad495.filePos += frames;
    g495ringUp++;
    rad495.writeBlock += frames;
    if (rad495.writeBlock >= RADIO495_RINGBLOCKS) rad495.writeBlock = 0;
}
static int ringStart495(int station, int track) {
    if (rad495.f) { fclose(rad495.f); rad495.f = NULL; }
    koff495(22); koff495(23);
    { u32 t495 = cpu_ticks(); while ((u32)(cpu_ticks() - t495) < 588624000u) { // bis 2 s: Release abwarten, sonst ignoriert die SPU2 das KON (Neustart im Release)
        if (!sceSdGetParam((u16)(SD_VPARAM_ENVX | SD_VOICE(1, 22))) && !sceSdGetParam((u16)(SD_VPARAM_ENVX | SD_VOICE(1, 23)))) break; } }
    char nm[24]; radioName495(nm, station, track);
    FILE *f = open495(nm);
    if (!f) return -1;
    fseek(f, 16, SEEK_SET);
    rad495.f = f; rad495.station = station; rad495.track = track;
    rad495.blocks = radioBlocks495(nm);
    rad495.filePos = 0; rad495.writeBlock = 0;
    if (rad495.blocks <= 0) { fclose(f); rad495.f = NULL; return -1; }
    int pre = RADIO495_RINGBLOCKS / RADIO495_CHUNK - 1;
    if (rad495.blocks < pre * RADIO495_CHUNK) pre = (int)(rad495.blocks / RADIO495_CHUNK);
    for (int i = 0; i < pre; i++) ringUploadChunk495();
    int vcL = SD_VOICE(1, 22), vcR = SD_VOICE(1, 23);
    sceSdSetAddr((u16)(SD_ADDR_TSA | vcL), 0x70000u);
    sceSdSetAddr((u16)(SD_VADDR_LSAX | vcL), 0x70000u);
    sceSdSetAddr((u16)(SD_ADDR_TSA | vcR), 0x90000u);
    sceSdSetAddr((u16)(SD_VADDR_LSAX | vcR), 0x90000u);
    sceSdSetParam((u16)(SD_VPARAM_PITCH | vcL), 0x1000);
    sceSdSetParam((u16)(SD_VPARAM_PITCH | vcR), 0x1000);
    sceSdSetParam((u16)(SD_VPARAM_VOLR | vcL), 0);
    sceSdSetParam((u16)(SD_VPARAM_VOLL | vcR), 0);
    rad495.volReg = -1;
    sustain495(22); sustain495(23);
    kon495(22); kon495(23);
    rad495.playing = true;
    return 0;
}
static int ringPlayBlock495(void) {
    u32 nax = sceSdGetAddr((u16)(SD_VADDR_NAX | SD_VOICE(1, 22)));
    if (nax < 0x70000u || nax >= 0x70000u + (u32)(RADIO495_RINGBLOCKS * 16)) return -1;
    return (int)((nax - 0x70000u) / 16);
}
static void radioSwitch495(int station, int track) {
    unsigned t0 = cpu_ticks();
    char nm[24]; radioName495(nm, station, track);
    if (rad495.mode == 1) {
        sndStreamClose();
        int rc = sndOpen495(nm, station, track);
        if (rc == 0) {
            sndStreamPlay();
            rad495.station = station; rad495.track = track; rad495.playing = true;
            rad495.blocks = radioBlocks495(nm);
            printf("pak495 radio switch st=%d tr=%d rc=%d gapTicks=%u blocks=%lld\n",
                   station, track, rc, cpu_ticks() - t0, rad495.blocks);
        } else {
            printf("pak495 radio switch FAIL st=%d tr=%d rc=%d gapTicks=%u\n", station, track, rc, cpu_ticks() - t0);
            rad495.mode = 0; rad495.playing = false;
        }
        fflush(stdout);
    } else if (rad495.mode == 2) {
        int rc = ringStart495(station, track);
        printf("pak495 radio ring st=%d tr=%d rc=%d gapTicks=%u\n", station, track, rc, cpu_ticks() - t0); fflush(stdout);
        rad495.playing = (rc == 0);
    }
}
static void radioTick495(void) {
    int want = (gameState == GS_MENU && gPakTrackCount > 0) ? 1 : pakRadioMode;
    if (want < 1 || want > 3) {
        if (rad495.playing) {
            if (rad495.mode == 1) sndStreamPause();
            else { koff495(22); koff495(23); }
            rad495.playing = false;
        }
        g495radioLive = 0; g495skipRadio = 0;
        return;
    }
    if (rad495.mode == 0) {
        char nm[24]; radioName495(nm, want, 0);
        unsigned t0 = cpu_ticks();
        // Lauf-4-Probe: EE-Ring primaer. ps2snd-Datei-Reader lieferte im Emulator
        // nur einen Dauerton (512-Samples-Periode), kein Musiksignal.
        int rc = -1; (void)t0;
        printf("pak495 radio ps2snd open st=%d rc=%d ticks=%u sndRc=%d\n", want, rc, cpu_ticks() - t0, g495sndRc); fflush(stdout);
        if (rc == 0) {
            rad495.mode = 1;
            sndStreamPlay();
            rad495.station = want; rad495.track = 0; rad495.playing = true;
            rad495.blocks = radioBlocks495(nm);
            printf("pak495 radio ps2snd started blocks=%lld\n", rad495.blocks); fflush(stdout);
        } else {
            rad495.mode = 2;
            if (ringStart495(want, 0) != 0) {
                printf("pak495 radio ring start FAIL st=%d\n", want); fflush(stdout);
                g495radioLive = 0; g495skipRadio = 0;
                return;
            }
            printf("pak495 radio ring started\n"); fflush(stdout);
        }
    }
    if (!rad495.playing) {
        if (rad495.mode == 1) { sndStreamPlay(); rad495.playing = true; }
        else if (rad495.mode == 2 && rad495.f) { kon495(22); kon495(23); rad495.playing = true; }
        else { g495skipRadio = 0; g495radioLive = 0; return; }
    }
    if (rad495.station != want) {
        radioSwitch495(want, 0);
    } else if ((g495block & 15) == 0) {
        bool eof = false;
        if (rad495.mode == 1) {
            int pos = sndStreamGetPosition();
            if (pos >= rad495.blocks - 128) eof = true;
        } else {
            if (rad495.filePos >= rad495.blocks) eof = true;
        }
        if (eof) {
            int nt = (rad495.track + 1) % 128;
            radioSwitch495(rad495.station, nt);
            if (!rad495.playing) { // naechste Dateien fehlen: alte HPC1-Strecke uebernehmen
                if (rad495.mode == 1) sndStreamClose();
                rad495.mode = 0;
                g495skipRadio = 0; g495radioLive = 0;
                return;
            }
        }
    }
    if (rad495.mode == 2 && rad495.playing) {
        int pb = ringPlayBlock495();
        int ahead = 2048;
        if (pb >= 0) {
            ahead = rad495.writeBlock - pb;
            if (ahead < 0) ahead += RADIO495_RINGBLOCKS;
        }
        g495ringAhead = ahead; g495ringPb = pb;
        if (ahead < RADIO495_CHUNK) g495ringUnder++;
        if (pb < 0) {
            g495ringUnder++; // Fehler zaehlen statt lautlos leerlaufen
            if ((g495block & 63) == 0 && rad495.playing && rad495.mode == 2) {
                koff495(22); koff495(23);
                { u32 t495 = cpu_ticks(); while ((u32)(cpu_ticks() - t495) < 147456000u) {
                    if (!sceSdGetParam((u16)(SD_VPARAM_ENVX | SD_VOICE(1, 22))) && !sceSdGetParam((u16)(SD_VPARAM_ENVX | SD_VOICE(1, 23)))) break; } }
                kon495(22); kon495(23);
            }
        }
        int guard = 0;
        while (ahead < 2 * RADIO495_CHUNK && rad495.filePos < rad495.blocks && guard++ < 3) {
            ringUploadChunk495();
            ahead += RADIO495_CHUNK;
            if (ahead >= RADIO495_RINGBLOCKS) ahead -= RADIO495_RINGBLOCKS;
        }
    }
    g495radioLive = rad495.playing ? 1 : 0;
    g495skipRadio = rad495.playing ? 1 : 0;
}
static void radio495SetVolume(int bgGain) {
    if (!rad495.playing) return;
    int v = bgGain * 16383 / 256;
    if (v < 0) v = 0; if (v > 16383) v = 16383;
    if (v == rad495.volReg) return;
    rad495.volReg = v;
    if (rad495.mode == 1) {
        sndStreamSetVolume(v, v);
    } else if (rad495.mode == 2) {
        sceSdSetParam((u16)(SD_VPARAM_VOLL | SD_VOICE(1, 22)), (u16)v);
        sceSdSetParam((u16)(SD_VPARAM_VOLR | SD_VOICE(1, 23)), (u16)v);
    }
}

static void stream495Tick(void) {
    g495block++;
    if (g495luaGate) { g495skipRadio = 0; g495skipAmb = 0; g495radioLive = 0; return; } // V71: kein ZA/ZR-fread parallel zum SCRIPTS.LUA-Laden (EE100%-Heapkorruption)
    if (!g495bankOk) { g495skipRadio = 0; g495skipAmb = 0; g495radioLive = 0; return; } // ps2snd fehlt: EE-RPC wuerde haengen, HPC1/485-Fallback
    radioTick495();
    ambTick495();
}
static void stream495Init(void) {
    printf("pak495 stream init ambBase=%05x radioMode=%d\n", AMB495_BASE, rad495.mode);
    fflush(stdout);
}
