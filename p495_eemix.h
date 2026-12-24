// 495d: Radio/Umgebung als EE-dekodierte PCM-Kanaele im 485-Mixer (audioMixBuf).
// Der SPU2-Ringweg (p495_stream.h) liefert in PCSX2 nachweislich nichts ins
// SPU-RAM (Ruecklesung nz16=0, pb=-1; Kanal 0/1, IO/DMA/Flush/MMIO und
// 64er-Ausrichtung allesamt widerlegt) - darum hier: ADP-Dateien von Disc
// (gleiche Namen/Form wie p495_stream.h), SPU2-ADPCM-Decode auf dem EE
// (Filtermath wie Spatial485::next in p485_mixer.h). Die ADP-Dateien liegen
// nativ mit 22050 Hz vor - kein Mitteln, keine Dezimierung (495e).
// Radio nur bei pakRadioMode 1..3 bzw. Menu-Sender 1 (wie R15/Radio495),
// Pegel per bgGain (Ducking bei Dialog). Umgebung je Zone/Wetter/Tageszeit
// wie R16/ambTick495, Pegel emixAmbGain495. Fehlt eine ADP-Datei, greift der
// HPC1-Pfad aus V41 (g495skip* = 0). Kein Warten: Fuellstufen begrenzt
// (max. 2 Haeppchen 8 KB je Strom und Block), Leerlauf im Mix-Loop = Stille
// fuer diesen Kanal, alle anderen Kanaele laufen weiter (Polyphonie).
// Nur der Audio-Faden ruft diese Funktionen (wie 485/495).
static unsigned g495eemixTicks = 0, g495eemixBlocks = 0;
static unsigned g495eemixAmbWraps = 0; // 495e: Umgebungs-Wraps (QA-Beleg)
static volatile int g495quietLeft593 = 0; // 593k: >0 = Topup-Ruhe (Spawn-Ladeframes)
static volatile int mainIdleFrames593 = 0; // 593o: gerenderte Frames (Hauptfaden setzt bei dbgFrames++)

struct AdpDec495 {
    int a, b;
    void reset() { a = b = 0; }
    void block28(const unsigned char *p, short *out) {
        static const int f[5][2] = {{0,0},{60,0},{115,-52},{98,-55},{122,-60}};
        int ft = p[0] >> 4, scale = 4096 >> (p[0] & 15);
        if (ft > 4) ft = 0; // 495e W3: ungueltigen Filterindex fremder ADP sicher dekodieren
        for (int i = 0; i < 28; i++) {
            int n = (p[2 + i/2] >> (4 * (i & 1))) & 15;
            int v = ((n >= 8 ? n - 16 : n) * scale) + ((a * f[ft][0] + b * f[ft][1] + 32) >> 6);
            b = a; a = v > 32767 ? 32767 : v < -32768 ? -32768 : v; out[i] = (short)a;
        }
    }
};

#define EEMIX_RAD_FRAMES 32768
#define EEMIX_AMB_SAMPLES 32768
struct Eemix495 {
    FILE *rf; int rst, rtr; bool rplay; long long rframes, rpos; int rretry;
    AdpDec495 rdecL, rdecR;
    short rring[EEMIX_RAD_FRAMES * 2] __attribute__((aligned(64)));
    int rhead, rtail, rcount;
    unsigned char rraw[8192] __attribute__((aligned(64)));
    FILE *af; int asender; bool aplay; long long aframes, apos; int aretry;
    AdpDec495 adec;
    short aring[EEMIX_AMB_SAMPLES] __attribute__((aligned(64)));
    int ahead2, atail2, acount;
    unsigned char araw[8192] __attribute__((aligned(64)));
};
static Eemix495 emix495;
static int emixAmbGain495 = 0;

static void eemixRadOpen495(int station, int track) {
    if (emix495.rf) { fclose(emix495.rf); emix495.rf = NULL; }
    emix495.rplay = false;
    char nm[24]; radioName495(nm, station, track);
    FILE *f = open495(nm);
    if (!f) { emix495.rst = station; emix495.rretry = g495block + 200; return; }
    fseek(f, 16, SEEK_SET);
    emix495.rf = f; emix495.rst = station; emix495.rtr = track;
    emix495.rframes = adpBlocks495(f, 2);
    emix495.rpos = 0; emix495.rhead = emix495.rtail = emix495.rcount = 0;
    emix495.rdecL.reset(); emix495.rdecR.reset();
    emix495.rplay = emix495.rframes > 0;
}
static void eemixAmbOpen495(int sender) {
    if (emix495.af) { fclose(emix495.af); emix495.af = NULL; }
    emix495.aplay = false;
    char nm[24]; ambName495(nm, sender);
    FILE *f = open495(nm);
    if (!f) { emix495.asender = sender; emix495.aretry = g495block + 200; return; }
    fseek(f, 16, SEEK_SET);
    emix495.af = f; emix495.asender = sender;
    emix495.aframes = adpBlocks495(f, 1);
    emix495.apos = 0; emix495.ahead2 = emix495.atail2 = emix495.acount = 0;
    emix495.adec.reset();
    emix495.aplay = emix495.aframes > 0;
}
static void eemixFill495(void) {
    unsigned t0 = cpu_ticks();
    if (emix495.rplay && emix495.rcount < EEMIX_RAD_FRAMES - 15000 && (mainIdleFrames593 > 6 && (g495quietLeft593 <= 0 || emix495.rcount < 2048)) && ((g495block & 3) == 1 || emix495.rcount < 4096)) { // 593h/593k/593l
        for (int c = 0; c < 1 && emix495.rpos < emix495.rframes; c++) { // 593j: 1 Haeppchen je Tick
            long long left = (emix495.rframes - emix495.rpos) * 32;
            int want = left < 2048 ? (int)left : 2048; // 593h: kleine CDVD-Haeeppchen statt 8192 (Frame-Spikes)
            int got = (int)fread(emix495.rraw, 1, want, emix495.rf);
            if (got <= 0) break;
            short tmpL[28], tmpR[28];
            for (int fr = 0; fr + 32 <= got; fr += 32) {
                emix495.rdecL.block28(emix495.rraw + fr, tmpL);
                emix495.rdecR.block28(emix495.rraw + fr + 16, tmpR);
                for (int i = 0; i < 28; i++) {
                    emix495.rring[emix495.rhead * 2] = tmpL[i];
                    emix495.rring[emix495.rhead * 2 + 1] = tmpR[i];
                    emix495.rhead = (emix495.rhead + 1) & (EEMIX_RAD_FRAMES - 1);
                }
                emix495.rcount += 28;
            }
            emix495.rpos += got / 32;
        }
    }
    if (emix495.aplay && emix495.acount < EEMIX_AMB_SAMPLES - 29000 && (mainIdleFrames593 > 6 && (g495quietLeft593 <= 0 || emix495.acount < 2048)) && ((g495block & 3) == 3 || emix495.acount < 4096)) { // 593h/593k/593l
        for (int c = 0; c < 1; c++) { // 593j
            if (emix495.apos >= emix495.aframes) {
                fseek(emix495.af, 16, SEEK_SET); emix495.apos = 0; emix495.adec.reset(); g495eemixAmbWraps++;
            }
            long long left = (emix495.aframes - emix495.apos) * 16;
            int want = left < 2048 ? (int)left : 2048; // 593h
            int got = (int)fread(emix495.araw, 1, want, emix495.af);
            if (got <= 0) break;
            short tmp[28];
            for (int bl = 0; bl + 16 <= got; bl += 16) {
                emix495.adec.block28(emix495.araw + bl, tmp);
                for (int i = 0; i < 28; i++) {
                    emix495.aring[emix495.ahead2] = tmp[i];
                    emix495.ahead2 = (emix495.ahead2 + 1) & (EEMIX_AMB_SAMPLES - 1);
                }
                emix495.acount += 28;
            }
            emix495.apos += got / 16;
        }
    }
    g495eemixTicks += cpu_ticks() - t0;
    g495eemixBlocks++;
}
static void eemixTick495(void) {
    g495block++;
    if (g495luaGate) { g495skipRadio = 1; g495skipAmb = 1; g495radioLive = 0; return; } // V71 Boot-Race: kein ZA/ZR-fread + kein HPC1-Open parallel zum SCRIPTS.LUA-Laden
    int want = (gameState == GS_MENU && gPakTrackCount > 0) ? 1 : pakRadioMode;
    if (want >= 1 && want <= 3) {
        if (!emix495.rplay && emix495.rst == want && emix495.rretry > g495block) {
            // Oeffnen erst nach Cooldown erneut versuchen (Disc ohne ADP: kein Dauerfehler)
        } else if (!emix495.rplay || emix495.rst != want) {
            eemixRadOpen495(want, 0);
        }
        if (emix495.rplay && emix495.rpos >= emix495.rframes && emix495.rcount < 512)
            eemixRadOpen495(want, (emix495.rtr + 1) % 128);
    } else if (emix495.rplay) {
        emix495.rplay = false;
        if (emix495.rf) { fclose(emix495.rf); emix495.rf = NULL; }
    }
    static int cacheBlk593 = -100; static int cacheIn593 = 0; // 593k: Indoors nur alle 32 Bloecke pruefen (ticktopup-Basis)
    if (g495block - cacheBlk593 >= 32) { cacheBlk593 = g495block; cacheIn593 = (insideEnterableBuilding(playerX, playerY, 0) ||
        (fabsf(playerX) < 14.15f && playerY > -8.15f && playerY < 8.15f)) ? 1 : 0; }
    bool indoors = cacheIn593 != 0;
    int awant = 0, again = 0;
    if (!indoors) {
        if (weatherState == 2) awant = 4;
        else if (weatherState == 1) awant = 9;
        else if (dayClock < 5.5f || dayClock > 20.5f) awant = 7;
        else if (dayClock < 9.5f) awant = 6;
        else if (dayClock > 17.5f && dayClock < 19.5f) awant = 8;
        else awant = 5;
        again = ((weatherState == 2 ? 44 : 30) * optVolSfx) / 100;
    } else if (gameState == GS_PLAY && gPakTrackCount > 0) {
        awant = 5; again = 12 * optVolSfx / 100;
    }
    emixAmbGain495 = again;
    if (awant > 0) {
        if (!emix495.aplay && emix495.asender == awant && emix495.aretry > g495block) {
        } else if (!emix495.aplay || emix495.asender != awant) {
            eemixAmbOpen495(awant);
        }
    } else if (emix495.aplay) {
        emix495.aplay = false;
        if (emix495.af) { fclose(emix495.af); emix495.af = NULL; }
    }
    eemixFill495();
    g495skipRadio = emix495.rplay ? 1 : 0;
    g495skipAmb = emix495.aplay ? 1 : 0;
    g495radioLive = emix495.rplay ? 1 : 0;
}
static inline void eemixNext495(int *rl, int *rr, int *amb) {
    *rl = *rr = *amb = 0;
    if (emix495.rplay && emix495.rcount > 0) {
        *rl = emix495.rring[emix495.rtail * 2];
        *rr = emix495.rring[emix495.rtail * 2 + 1];
        emix495.rtail = (emix495.rtail + 1) & (EEMIX_RAD_FRAMES - 1);
        emix495.rcount--;
    }
    if (emix495.aplay && emix495.acount > 0) {
        *amb = emix495.aring[emix495.atail2];
        emix495.atail2 = (emix495.atail2 + 1) & (EEMIX_AMB_SAMPLES - 1);
        emix495.acount--;
    }
}
