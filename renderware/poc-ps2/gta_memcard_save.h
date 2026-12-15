// gta_memcard_save.h -- nicht blockierender PS2-Memory-Card-Spielstand
// (ASYL, Version 2) mit sicherem RAM-Rueckfall. Eigenstaendig, C++98,
// keine Ausnahmen, keine dynamische Allokation.
//
// IOP-Befund (Boot in compat.cpp / Makefile, Stand Basis 474017a):
//   compat.cpp laedt "rom0:SIO2MAN" und danach "rom0:PADMAN"
//   (Rueckfall: eingebettete sio2man.irx / padman.irx). Es werden
//   KEINE XSIO2MAN/XPADMAN-Module geladen, und bislang gar keine
//   MC-Module (kein MCMAN/MCSERV/XMCMAN/XMCSERV im Lader).
//   Dazu passt die normale MC-Familie: rom0:MCMAN + rom0:MCSERV mit
//   mcInit(MC_TYPE_MC). Die X-Familie (rom0:XMCMAN + rom0:XMCSERV mit
//   mcInit(MC_TYPE_XMC)) gehoert zu einem Boot mit rom0:XSIO2MAN und
//   rom0:XPADMAN. Familien mischen ist die bekannte Haenge-Ursache:
//   mcInit der falschen Familie nach padInit() kann im Emulator
//   blockieren. Darum hier Standard GTA_MEMCARD_USE_XMC=0 passend zum
//   echten Boot; nur zusammen mit XSIO2MAN/XPADMAN auf 1 stellen.
//
// Ablauf (nie je Bildfolge, nur auf ausdruecklichen Speicher-/Lade-
// versuch): Module einmal laden -> mcInit einmal -> mcGetInfo einmal.
//   Erst bei sauberem mcGetInfo (rc=0) wird fopen("mc0:/...") angerufen.
//   Schlaegt ein Schritt fehl, gilt der Zustand als KEINE KARTE /
//   FEHLER und wird zwischengespeichert: kein erneuter Versuch je
//   Bild, keine Blockade. Gespeichert wird immer zusaetzlich im RAM,
//   geladen wird notfalls aus dem RAM (Sitzungs-Checkpoint).
//
// Dateiformat: Kopf 20 Byte ("ASYL", Version, Kopf-/Nutzdatenlaenge,
// CRC32 ueber die Nutzdaten, Sequenznummer), danach die Nutzdaten
// fest verdrahtet Little-Endian Feld fuer Feld (kein Struct-Abbild,
// keine Ausrichtung/Bool-Groessen von Host oder EE abhaengig).
#ifndef GTA_MEMCARD_SAVE_H_INCLUDED
#define GTA_MEMCARD_SAVE_H_INCLUDED
#include <stddef.h>
#include <stdio.h>
#include <string.h>

// --- Typen ohne <stdint.h> (ee-g++ 3.2.3): EE und Host sind 32-Bit-int.
typedef unsigned int GtaMcU32;
typedef unsigned short GtaMcU16;
typedef unsigned char GtaMcU8;
typedef int GtaMcI32;

// --- Familienwahl: 0 = MCMAN/MCSERV + MC_TYPE_MC (SIO2MAN/PADMAN-Boot),
// 1 = XMCMAN/XMCSERV + MC_TYPE_XMC (XSIO2MAN/XPADMAN-Boot). Nicht mischen.
#ifndef GTA_MEMCARD_USE_XMC
#define GTA_MEMCARD_USE_XMC 0
#endif
#ifndef MC_TYPE_MC
#define GTA_MEMCARD_MC_TYPE_MC 0
#endif
#ifndef MC_TYPE_XMC
#define GTA_MEMCARD_MC_TYPE_XMC 1
#endif
#if GTA_MEMCARD_USE_XMC
#define GTA_MC_MODMAN_PATH "rom0:XMCMAN"
#define GTA_MC_MODSERV_PATH "rom0:XMCSERV"
#define GTA_MC_INIT_TYPE GTA_MEMCARD_MC_TYPE_XMC
#else
#define GTA_MC_MODMAN_PATH "rom0:MCMAN"
#define GTA_MC_MODSERV_PATH "rom0:MCSERV"
#define GTA_MC_INIT_TYPE GTA_MEMCARD_MC_TYPE_MC
#endif
#define GTA_MC_PS2_PATH "mc0:/ASYLHEIM/SAVE.DAT"
#define GTA_MC_PS2_PATH_FLAT "mc0:/SAVE.DAT"

enum {
    GTA_MC_NPC_MAX = 28,      // wie kMaxNpcs / CheckpointState npc*[28]
    GTA_MC_INV_COUNT = 9,     // wie INV_COUNT in main_ps2.cpp
    GTA_MC_INV_TAKEN = 8,     // wie invPickups[8]
    GTA_MC_PENALTIES = 24,    // wie kMaxPenalties
    GTA_MC_REVIEWS = 4,       // wie essenceReviews[4]
    GTA_MC_NEEDS = 7,         // wie needsNow[7]
    GTA_MC_OPT_MAGIC = 0x4D454E55, // "MENU", wie OPT_MAGIC in main_ps2.cpp
    GTA_MC_BUF_CAP = 2048,    // Kopf+Nutzdaten liegen weit darunter
    GTA_MC_HEADER_SIZE = 20,
    GTA_MC_VERSION = 2
};

enum GtaMcState {
    GTA_MC_ST_NOT_TRIED = 0,
    GTA_MC_ST_READY = 1,
    GTA_MC_ST_NO_CARD = 2,    // mcGetInfo ohne Karte: RAM-Betrieb
    GTA_MC_ST_FAILED = 3      // Modul/mcInit Fehler: RAM-Betrieb
};

enum GtaMcResult {
    GTA_MC_OK_CARD = 0,       // auf MC0 gespeichert / von MC0 geladen
    GTA_MC_OK_RAM = 1,        // nur RAM (keine Karte oder Schreibfehler)
    GTA_MC_ERR_NONE = 2,      // weder Karte noch RAM hat einen Stand
    GTA_MC_ERR_CORRUPT = 3,   // Datei da, aber Magic/Version/CRC falsch
    GTA_MC_ERR_IO = 4,        // Lesen/Schreiben fehlgeschlagen
    GTA_MC_ERR_ARG = 5        // Nullzeiger / Puffer zu klein
};

struct GtaMcPenalty {
    char name[12];
    GtaMcI32 amount;
};
struct GtaMcReview {
    GtaMcI32 stars10;
    GtaMcI32 timeSec;
    char text[44];
};

// Spielstand (Spiegel der CheckpointState-Felder aus main_ps2.cpp,
// plus mcSequence nicht hier: Sequenz steht im Dateikopf).
struct AsylSaveV2 {
    float x, y, yaw;
    bool hasWeapon;
    GtaMcI32 ammo;
    bool armed[GTA_MC_NPC_MAX];
    bool npcDead[GTA_MC_NPC_MAX];
    bool npcTaken[GTA_MC_NPC_MAX];
    float npcHp[GTA_MC_NPC_MAX];
    GtaMcI32 geld, ruf, weekNumber;
    float weekTimeLeft;
    GtaMcI32 upLv[4];
    bool tagesDone[6];
    GtaMcI32 missionDone[10], missionCount, tagesCount;
    GtaMcI32 stockR, stockE, stockW, stockS;
    GtaMcPenalty penalties[GTA_MC_PENALTIES];
    GtaMcI32 penaltyCount;
    bool hasBroom, hasGarlic;
    float bulliX, bulliY, bulliYaw, bulliTank;
    GtaMcI32 bulliCargo;
    GtaMcI32 goalKind, goalIdx;
    float goalTimeLeft;
    GtaMcI32 storyChapter;
    bool storyStationDone;
    GtaMcI32 privHausStufe, privAutoStufe, privSchaden, stressStatus;
    float entzugTimer;
    bool seminarActive;
    GtaMcI32 seminarCheckins, seminarLastDay, dayNumber, raubDoneDay;
    GtaMcI32 weaponSlot;
    bool hasMesser, hasSchlaeger;
    GtaMcI32 peelerLv;
    bool potatoActive;
    GtaMcI32 potatoTotal, potatoPeeled;
    float potatoProg, potatoAutoT;
    GtaMcI32 synTriggerCount, triggersSinceVip;
    bool eisencodeActive;
    float eisencodeTimer;
    GtaMcI32 optMusic, optSfx;
    bool optVoice, optThird;
    GtaMcI32 optMagic;
    GtaMcI32 staffLv[4];
    GtaMcU32 milestoneMask;
    GtaMcI32 incrEarned, incrStations, incrDeliveries, incrTaxWeeks;
    float needs[GTA_MC_NEEDS];
    float essenceBonusPt;
    GtaMcI32 essenceResolved, essenceIgnored, tanzResolved, tanzIgnored;
    GtaMcReview essenceReviews[GTA_MC_REVIEWS];
    GtaMcI32 essenceReviewCount;
    GtaMcI32 invCount[GTA_MC_INV_COUNT];
    float invCoffeeT;
    bool invTaken[GTA_MC_INV_TAKEN];
};

// ---------------------------------------------------------------- CRC32
static GtaMcU32 gtaMcCrcTable[256];
static int gtaMcCrcReady = 0;
static void gtaMcCrcBuild(void) {
    int i, k;
    for (i = 0; i < 256; i++) {
        GtaMcU32 c = (GtaMcU32)i;
        for (k = 0; k < 8; k++)
            c = (c & 1u) ? (0xEDB88320u ^ (c >> 1)) : (c >> 1);
        gtaMcCrcTable[i] = c;
    }
    gtaMcCrcReady = 1;
}
static GtaMcU32 gtaMcCrc32(const unsigned char *data, unsigned int len) {
    GtaMcU32 crc = 0xFFFFFFFFu;
    unsigned int i;
    if (!gtaMcCrcReady) gtaMcCrcBuild();
    if (!data) return 0u;
    for (i = 0; i < len; i++)
        crc = gtaMcCrcTable[(crc ^ data[i]) & 0xFFu] ^ (crc >> 8);
    return crc ^ 0xFFFFFFFFu;
}

// ------------------------------------------------------- Lese-/Schreibpuffer
// Jeder Zugriff prueft die Grenze; Ueberschreiten setzt nur das
// Fehlerbit, schreibt oder liest aber nie ausserhalb des Puffers.
struct GtaMcWriter {
    unsigned char *buf;
    int cap;
    int pos;
    int fail;
};
struct GtaMcReader {
    const unsigned char *buf;
    int len;
    int pos;
    int fail;
};
static void gtaMcWBytes(GtaMcWriter *w, const void *src, int n) {
    if (w->fail) return;
    if (!src || n < 0 || w->pos + n > w->cap) { w->fail = 1; return; }
    if (n > 0) memcpy(w->buf + w->pos, src, (size_t)n);
    w->pos += n;
}
static void gtaMcWU8(GtaMcWriter *w, unsigned int v) {
    unsigned char b = (unsigned char)(v & 0xFFu);
    gtaMcWBytes(w, &b, 1);
}
static void gtaMcWU32(GtaMcWriter *w, GtaMcU32 v) {
    unsigned char b[4];
    b[0] = (unsigned char)(v & 0xFFu);
    b[1] = (unsigned char)((v >> 8) & 0xFFu);
    b[2] = (unsigned char)((v >> 16) & 0xFFu);
    b[3] = (unsigned char)((v >> 24) & 0xFFu);
    gtaMcWBytes(w, b, 4);
}
static void gtaMcWI32(GtaMcWriter *w, GtaMcI32 v) {
    gtaMcWU32(w, (GtaMcU32)v);
}
static void gtaMcWF32(GtaMcWriter *w, float v) {
    GtaMcU32 bits = 0;
    memcpy(&bits, &v, sizeof(bits));
    gtaMcWU32(w, bits);
}
static void gtaMcWBool(GtaMcWriter *w, bool v) { gtaMcWU8(w, v ? 1u : 0u); }

static void gtaMcRBytes(GtaMcReader *r, void *dst, int n) {
    if (r->fail) return;
    if (!dst || n < 0 || r->pos + n > r->len) { r->fail = 1; return; }
    if (n > 0) memcpy(dst, r->buf + r->pos, (size_t)n);
    r->pos += n;
}
static unsigned int gtaMcRU8(GtaMcReader *r) {
    unsigned char b = 0;
    gtaMcRBytes(r, &b, 1);
    return b;
}
static GtaMcU32 gtaMcRU32(GtaMcReader *r) {
    unsigned char b[4] = {0, 0, 0, 0};
    gtaMcRBytes(r, b, 4);
    return (GtaMcU32)b[0] | ((GtaMcU32)b[1] << 8) |
           ((GtaMcU32)b[2] << 16) | ((GtaMcU32)b[3] << 24);
}
static GtaMcI32 gtaMcRI32(GtaMcReader *r) { return (GtaMcI32)gtaMcRU32(r); }
static float gtaMcRF32(GtaMcReader *r) {
    GtaMcU32 bits = gtaMcRU32(r);
    float v = 0.0f;
    memcpy(&v, &bits, sizeof(v));
    return v;
}
static bool gtaMcRBool(GtaMcReader *r) { return gtaMcRU8(r) != 0u; }
static GtaMcU32 gtaMcReadU32At(const unsigned char *p, int off) {
    return (GtaMcU32)p[off] | ((GtaMcU32)p[off + 1] << 8) |
           ((GtaMcU32)p[off + 2] << 16) | ((GtaMcU32)p[off + 3] << 24);
}
static GtaMcU32 gtaMcReadU16At(const unsigned char *p, int off) {
    return (GtaMcU32)p[off] | ((GtaMcU32)p[off + 1] << 8);
}
static void gtaMcWriteU32At(unsigned char *p, int off, GtaMcU32 v) {
    p[off] = (unsigned char)(v & 0xFFu);
    p[off + 1] = (unsigned char)((v >> 8) & 0xFFu);
    p[off + 2] = (unsigned char)((v >> 16) & 0xFFu);
    p[off + 3] = (unsigned char)((v >> 24) & 0xFFu);
}

// ------------------------------------------------------- Werte begrenzen
// Gleiche Grenzen wie loadCheckpoint() in main_ps2.cpp, plus harte
// Obergrenzen gegen kaputte oder veraenderte Dateien.
static GtaMcI32 gtaMcClampI(GtaMcI32 v, GtaMcI32 lo, GtaMcI32 hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}
static float gtaMcClampF(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}
static void gtaMcSanitize(AsylSaveV2 *s) {
    int i;
    if (!s) return;
    s->ammo = gtaMcClampI(s->ammo, 0, 99);
    s->weaponSlot = gtaMcClampI(s->weaponSlot, 0, 3);
    for (i = 0; i < GTA_MC_NPC_MAX; i++)
        s->npcHp[i] = gtaMcClampF(s->npcHp[i], 0.0f, 1000.0f);
    s->weekNumber = s->weekNumber < 1 ? 1 : s->weekNumber;
    s->weekTimeLeft = s->weekTimeLeft < 0.0f ? 0.0f : s->weekTimeLeft;
    for (i = 0; i < 4; i++) s->upLv[i] = gtaMcClampI(s->upLv[i], 0, 99);
    for (i = 0; i < 4; i++) s->staffLv[i] = gtaMcClampI(s->staffLv[i], 0, 3);
    s->tagesCount = gtaMcClampI(s->tagesCount, 0, 9999);
    s->missionCount = gtaMcClampI(s->missionCount, 0, 9999);
    s->penaltyCount = gtaMcClampI(s->penaltyCount, 0, GTA_MC_PENALTIES);
    for (i = 0; i < GTA_MC_PENALTIES; i++) {
        s->penalties[i].name[11] = 0;
        if (s->penalties[i].amount < 0) s->penalties[i].amount = 0;
    }
    s->bulliTank = gtaMcClampF(s->bulliTank, 0.0f, 100.0f);
    s->bulliCargo = gtaMcClampI(s->bulliCargo, 0, 99);
    s->goalTimeLeft = s->goalTimeLeft < 0.0f ? 0.0f : s->goalTimeLeft;
    s->storyChapter = gtaMcClampI(s->storyChapter, 0, 6);
    s->privHausStufe = gtaMcClampI(s->privHausStufe, 0, 3);
    s->privAutoStufe = gtaMcClampI(s->privAutoStufe, 0, 3);
    s->privSchaden = s->privSchaden < 0 ? 0 : s->privSchaden;
    s->stressStatus = gtaMcClampI(s->stressStatus, 0, 3);
    s->entzugTimer = s->entzugTimer < 0.0f ? 0.0f : s->entzugTimer;
    s->seminarCheckins = gtaMcClampI(s->seminarCheckins, 0, 9999);
    s->seminarLastDay = s->seminarLastDay < 0 ? 0 : s->seminarLastDay;
    s->dayNumber = s->dayNumber < 1 ? 1 : s->dayNumber;
    s->raubDoneDay = s->raubDoneDay < 0 ? 0 : s->raubDoneDay;
    s->peelerLv = gtaMcClampI(s->peelerLv, 0, 5);
    s->potatoTotal = gtaMcClampI(s->potatoTotal, 0, 9999);
    s->potatoPeeled = gtaMcClampI(s->potatoPeeled, 0, 9999);
    if (s->potatoPeeled > s->potatoTotal) s->potatoPeeled = s->potatoTotal;
    s->potatoProg = s->potatoProg < 0.0f ? 0.0f : s->potatoProg;
    s->synTriggerCount = gtaMcClampI(s->synTriggerCount, 0, 9999);
    s->triggersSinceVip = gtaMcClampI(s->triggersSinceVip, 0, 9999);
    s->eisencodeTimer = s->eisencodeTimer < 0.0f ? 0.0f : s->eisencodeTimer;
    s->optMusic = gtaMcClampI(s->optMusic, 0, 100);
    s->optSfx = gtaMcClampI(s->optSfx, 0, 100);
    s->milestoneMask &= 0x3FFu;
    s->incrEarned = s->incrEarned < 0 ? 0 : s->incrEarned;
    s->incrStations = s->incrStations < 0 ? 0 : s->incrStations;
    s->incrDeliveries = s->incrDeliveries < 0 ? 0 : s->incrDeliveries;
    s->incrTaxWeeks = s->incrTaxWeeks < 0 ? 0 : s->incrTaxWeeks;
    for (i = 0; i < GTA_MC_NEEDS; i++)
        s->needs[i] = gtaMcClampF(s->needs[i], 0.0f, 100.0f);
    s->essenceBonusPt = gtaMcClampF(s->essenceBonusPt, -0.9f, 0.6f);
    s->essenceResolved = gtaMcClampI(s->essenceResolved, 0, 9999);
    s->essenceIgnored = gtaMcClampI(s->essenceIgnored, 0, 9999);
    s->tanzResolved = gtaMcClampI(s->tanzResolved, 0, 9999);
    s->tanzIgnored = gtaMcClampI(s->tanzIgnored, 0, 9999);
    for (i = 0; i < GTA_MC_REVIEWS; i++) {
        s->essenceReviews[i].stars10 = gtaMcClampI(s->essenceReviews[i].stars10, 0, 50);
        s->essenceReviews[i].timeSec = gtaMcClampI(s->essenceReviews[i].timeSec, 0, 999999);
        s->essenceReviews[i].text[43] = 0;
    }
    s->essenceReviewCount = gtaMcClampI(s->essenceReviewCount, 0, GTA_MC_REVIEWS);
    for (i = 0; i < GTA_MC_INV_COUNT; i++)
        s->invCount[i] = gtaMcClampI(s->invCount[i], 0, 99);
    s->invCoffeeT = gtaMcClampF(s->invCoffeeT, 0.0f, 15.0f);
}

// --------------------------------------------------------- Serialisieren
// Feste Feldreihenfolge; Schreiben und Lesen muessen gleich bleiben.
static void gtaMcWritePayload(GtaMcWriter *w, const AsylSaveV2 *s) {
    int i;
    gtaMcWF32(w, s->x); gtaMcWF32(w, s->y); gtaMcWF32(w, s->yaw);
    gtaMcWBool(w, s->hasWeapon);
    gtaMcWI32(w, s->ammo);
    gtaMcWI32(w, s->weaponSlot);
    gtaMcWBool(w, s->hasMesser); gtaMcWBool(w, s->hasSchlaeger);
    for (i = 0; i < GTA_MC_NPC_MAX; i++) gtaMcWBool(w, s->armed[i]);
    for (i = 0; i < GTA_MC_NPC_MAX; i++) gtaMcWBool(w, s->npcDead[i]);
    for (i = 0; i < GTA_MC_NPC_MAX; i++) gtaMcWBool(w, s->npcTaken[i]);
    for (i = 0; i < GTA_MC_NPC_MAX; i++) gtaMcWF32(w, s->npcHp[i]);
    gtaMcWI32(w, s->geld); gtaMcWI32(w, s->ruf);
    gtaMcWI32(w, s->dayNumber); gtaMcWI32(w, s->weekNumber);
    gtaMcWF32(w, s->weekTimeLeft);
    for (i = 0; i < 4; i++) gtaMcWI32(w, s->upLv[i]);
    for (i = 0; i < 4; i++) gtaMcWI32(w, s->staffLv[i]);
    for (i = 0; i < 6; i++) gtaMcWBool(w, s->tagesDone[i]);
    for (i = 0; i < 10; i++) gtaMcWI32(w, s->missionDone[i]);
    gtaMcWI32(w, s->missionCount); gtaMcWI32(w, s->tagesCount);
    gtaMcWI32(w, s->stockR); gtaMcWI32(w, s->stockE);
    gtaMcWI32(w, s->stockW); gtaMcWI32(w, s->stockS);
    for (i = 0; i < GTA_MC_INV_COUNT; i++) gtaMcWI32(w, s->invCount[i]);
    gtaMcWF32(w, s->invCoffeeT);
    for (i = 0; i < GTA_MC_INV_TAKEN; i++) gtaMcWBool(w, s->invTaken[i]);
    gtaMcWBool(w, s->hasBroom); gtaMcWBool(w, s->hasGarlic);
    gtaMcWI32(w, s->privHausStufe); gtaMcWI32(w, s->privAutoStufe);
    gtaMcWI32(w, s->privSchaden); gtaMcWI32(w, s->stressStatus);
    gtaMcWF32(w, s->entzugTimer);
    gtaMcWF32(w, s->bulliX); gtaMcWF32(w, s->bulliY);
    gtaMcWF32(w, s->bulliYaw); gtaMcWF32(w, s->bulliTank);
    gtaMcWI32(w, s->bulliCargo);
    gtaMcWI32(w, s->goalKind); gtaMcWI32(w, s->goalIdx);
    gtaMcWF32(w, s->goalTimeLeft);
    gtaMcWI32(w, s->storyChapter); gtaMcWBool(w, s->storyStationDone);
    gtaMcWBool(w, s->seminarActive);
    gtaMcWI32(w, s->seminarCheckins); gtaMcWI32(w, s->seminarLastDay);
    gtaMcWI32(w, s->raubDoneDay);
    gtaMcWI32(w, s->peelerLv); gtaMcWBool(w, s->potatoActive);
    gtaMcWI32(w, s->potatoTotal); gtaMcWI32(w, s->potatoPeeled);
    gtaMcWF32(w, s->potatoProg); gtaMcWF32(w, s->potatoAutoT);
    gtaMcWI32(w, s->synTriggerCount); gtaMcWI32(w, s->triggersSinceVip);
    gtaMcWBool(w, s->eisencodeActive); gtaMcWF32(w, s->eisencodeTimer);
    gtaMcWI32(w, s->optMusic); gtaMcWI32(w, s->optSfx);
    gtaMcWBool(w, s->optVoice); gtaMcWBool(w, s->optThird);
    gtaMcWI32(w, s->optMagic);
    gtaMcWU32(w, s->milestoneMask);
    gtaMcWI32(w, s->incrEarned); gtaMcWI32(w, s->incrStations);
    gtaMcWI32(w, s->incrDeliveries); gtaMcWI32(w, s->incrTaxWeeks);
    for (i = 0; i < GTA_MC_NEEDS; i++) gtaMcWF32(w, s->needs[i]);
    gtaMcWF32(w, s->essenceBonusPt);
    gtaMcWI32(w, s->essenceResolved); gtaMcWI32(w, s->essenceIgnored);
    gtaMcWI32(w, s->tanzResolved); gtaMcWI32(w, s->tanzIgnored);
    for (i = 0; i < GTA_MC_REVIEWS; i++) {
        gtaMcWI32(w, s->essenceReviews[i].stars10);
        gtaMcWI32(w, s->essenceReviews[i].timeSec);
        gtaMcWBytes(w, s->essenceReviews[i].text, 44);
    }
    gtaMcWI32(w, s->essenceReviewCount);
    gtaMcWI32(w, s->penaltyCount);
    for (i = 0; i < GTA_MC_PENALTIES; i++) {
        gtaMcWBytes(w, s->penalties[i].name, 12);
        gtaMcWI32(w, s->penalties[i].amount);
    }
}
static void gtaMcReadPayload(GtaMcReader *r, AsylSaveV2 *s) {
    int i;
    s->x = gtaMcRF32(r); s->y = gtaMcRF32(r); s->yaw = gtaMcRF32(r);
    s->hasWeapon = gtaMcRBool(r);
    s->ammo = gtaMcRI32(r);
    s->weaponSlot = gtaMcRI32(r);
    s->hasMesser = gtaMcRBool(r); s->hasSchlaeger = gtaMcRBool(r);
    for (i = 0; i < GTA_MC_NPC_MAX; i++) s->armed[i] = gtaMcRBool(r);
    for (i = 0; i < GTA_MC_NPC_MAX; i++) s->npcDead[i] = gtaMcRBool(r);
    for (i = 0; i < GTA_MC_NPC_MAX; i++) s->npcTaken[i] = gtaMcRBool(r);
    for (i = 0; i < GTA_MC_NPC_MAX; i++) s->npcHp[i] = gtaMcRF32(r);
    s->geld = gtaMcRI32(r); s->ruf = gtaMcRI32(r);
    s->dayNumber = gtaMcRI32(r); s->weekNumber = gtaMcRI32(r);
    s->weekTimeLeft = gtaMcRF32(r);
    for (i = 0; i < 4; i++) s->upLv[i] = gtaMcRI32(r);
    for (i = 0; i < 4; i++) s->staffLv[i] = gtaMcRI32(r);
    for (i = 0; i < 6; i++) s->tagesDone[i] = gtaMcRBool(r);
    for (i = 0; i < 10; i++) s->missionDone[i] = gtaMcRI32(r);
    s->missionCount = gtaMcRI32(r); s->tagesCount = gtaMcRI32(r);
    s->stockR = gtaMcRI32(r); s->stockE = gtaMcRI32(r);
    s->stockW = gtaMcRI32(r); s->stockS = gtaMcRI32(r);
    for (i = 0; i < GTA_MC_INV_COUNT; i++) s->invCount[i] = gtaMcRI32(r);
    s->invCoffeeT = gtaMcRF32(r);
    for (i = 0; i < GTA_MC_INV_TAKEN; i++) s->invTaken[i] = gtaMcRBool(r);
    s->hasBroom = gtaMcRBool(r); s->hasGarlic = gtaMcRBool(r);
    s->privHausStufe = gtaMcRI32(r); s->privAutoStufe = gtaMcRI32(r);
    s->privSchaden = gtaMcRI32(r); s->stressStatus = gtaMcRI32(r);
    s->entzugTimer = gtaMcRF32(r);
    s->bulliX = gtaMcRF32(r); s->bulliY = gtaMcRF32(r);
    s->bulliYaw = gtaMcRF32(r); s->bulliTank = gtaMcRF32(r);
    s->bulliCargo = gtaMcRI32(r);
    s->goalKind = gtaMcRI32(r); s->goalIdx = gtaMcRI32(r);
    s->goalTimeLeft = gtaMcRF32(r);
    s->storyChapter = gtaMcRI32(r); s->storyStationDone = gtaMcRBool(r);
    s->seminarActive = gtaMcRBool(r);
    s->seminarCheckins = gtaMcRI32(r); s->seminarLastDay = gtaMcRI32(r);
    s->raubDoneDay = gtaMcRI32(r);
    s->peelerLv = gtaMcRI32(r); s->potatoActive = gtaMcRBool(r);
    s->potatoTotal = gtaMcRI32(r); s->potatoPeeled = gtaMcRI32(r);
    s->potatoProg = gtaMcRF32(r); s->potatoAutoT = gtaMcRF32(r);
    s->synTriggerCount = gtaMcRI32(r); s->triggersSinceVip = gtaMcRI32(r);
    s->eisencodeActive = gtaMcRBool(r); s->eisencodeTimer = gtaMcRF32(r);
    s->optMusic = gtaMcRI32(r); s->optSfx = gtaMcRI32(r);
    s->optVoice = gtaMcRBool(r); s->optThird = gtaMcRBool(r);
    s->optMagic = gtaMcRI32(r);
    s->milestoneMask = gtaMcRU32(r);
    s->incrEarned = gtaMcRI32(r); s->incrStations = gtaMcRI32(r);
    s->incrDeliveries = gtaMcRI32(r); s->incrTaxWeeks = gtaMcRI32(r);
    for (i = 0; i < GTA_MC_NEEDS; i++) s->needs[i] = gtaMcRF32(r);
    s->essenceBonusPt = gtaMcRF32(r);
    s->essenceResolved = gtaMcRI32(r); s->essenceIgnored = gtaMcRI32(r);
    s->tanzResolved = gtaMcRI32(r); s->tanzIgnored = gtaMcRI32(r);
    for (i = 0; i < GTA_MC_REVIEWS; i++) {
        s->essenceReviews[i].stars10 = gtaMcRI32(r);
        s->essenceReviews[i].timeSec = gtaMcRI32(r);
        gtaMcRBytes(r, s->essenceReviews[i].text, 44);
    }
    s->essenceReviewCount = gtaMcRI32(r);
    s->penaltyCount = gtaMcRI32(r);
    for (i = 0; i < GTA_MC_PENALTIES; i++) {
        gtaMcRBytes(r, s->penalties[i].name, 12);
        s->penalties[i].amount = gtaMcRI32(r);
    }
}

// ------------------------------------------------------ Datei zusammenbauen
// Kopf: 0..3 "ASYL", 4 u16 Version, 6 u16 Kopflaenge, 8 u32
// Nutzdatenlaenge, 12 u32 CRC32(Nutzdaten), 16 u32 Sequenz.
// Rueckgabe Gesamtlaenge oder -1 bei Fehler (Puffer zu klein / Arg).
static int gtaMcSerialize(const AsylSaveV2 *s, GtaMcU32 seq,
                          unsigned char *out, int cap) {
    GtaMcWriter w;
    int payload;
    if (!s || !out || cap < GTA_MC_HEADER_SIZE) return -1;
    w.buf = out + GTA_MC_HEADER_SIZE;
    w.cap = cap - GTA_MC_HEADER_SIZE;
    w.pos = 0; w.fail = 0;
    gtaMcWritePayload(&w, s);
    if (w.fail) return -1;
    payload = w.pos;
    out[0] = 'A'; out[1] = 'S'; out[2] = 'Y'; out[3] = 'L';
    out[4] = (unsigned char)(GTA_MC_VERSION & 0xFF);
    out[5] = (unsigned char)((GTA_MC_VERSION >> 8) & 0xFF);
    out[6] = (unsigned char)(GTA_MC_HEADER_SIZE & 0xFF);
    out[7] = (unsigned char)((GTA_MC_HEADER_SIZE >> 8) & 0xFF);
    gtaMcWriteU32At(out, 8, (GtaMcU32)payload);
    gtaMcWriteU32At(out, 12, gtaMcCrc32(out + GTA_MC_HEADER_SIZE,
                                         (unsigned int)payload));
    gtaMcWriteU32At(out, 16, seq);
    return GTA_MC_HEADER_SIZE + payload;
}
// Rueckgabe 0 = ok; -1 Arg, -2 Magic, -3 Version, -4 Laenge,
// -5 CRC falsch, -6 abgebrochen/Extra-Byte. *out wird nur bei rc=0
// gesetzt; bei Fehler nicht verwenden.
static int gtaMcDeserialize(const unsigned char *in, int len, AsylSaveV2 *out) {
    GtaMcReader r;
    AsylSaveV2 tmp;
    GtaMcU32 payload, crcStored, crcCalc;
    unsigned int version, headerSize;
    int i;
    if (!in || !out || len < GTA_MC_HEADER_SIZE) return -1;
    if (in[0] != 'A' || in[1] != 'S' || in[2] != 'Y' || in[3] != 'L')
        return -2;
    version = gtaMcReadU16At(in, 4);
    if (version != (unsigned int)GTA_MC_VERSION) return -3;
    headerSize = gtaMcReadU16At(in, 6);
    if (headerSize != (unsigned int)GTA_MC_HEADER_SIZE) return -4;
    payload = gtaMcReadU32At(in, 8);
    if (payload == 0u || payload > (GtaMcU32)(GTA_MC_BUF_CAP - GTA_MC_HEADER_SIZE))
        return -4;
    if (len < GTA_MC_HEADER_SIZE + (int)payload) return -6;
    if (len > GTA_MC_HEADER_SIZE + (int)payload) return -6;
    crcStored = gtaMcReadU32At(in, 12);
    crcCalc = gtaMcCrc32(in + GTA_MC_HEADER_SIZE, payload);
    if (crcStored != crcCalc) return -5;
    memset(&tmp, 0, sizeof(tmp));
    r.buf = in + GTA_MC_HEADER_SIZE;
    r.len = (int)payload;
    r.pos = 0; r.fail = 0;
    gtaMcReadPayload(&r, &tmp);
    if (r.fail || r.pos != r.len) return -6;
    for (i = 0; i < GTA_MC_PENALTIES; i++) tmp.penalties[i].name[11] = 0;
    for (i = 0; i < GTA_MC_REVIEWS; i++) tmp.essenceReviews[i].text[43] = 0;
    gtaMcSanitize(&tmp);
    *out = tmp;
    return 0;
}

// ------------------------------------------------------------ Zustand + RAM
static AsylSaveV2 gtaMcRamSave;
static int gtaMcRamValid = 0;
static GtaMcU32 gtaMcSequence = 0;
static int gtaMcState = GTA_MC_ST_NOT_TRIED;
#if !defined(GTA_MEMCARD_HOST_TEST)
static int gtaMcModManRc = -99;
static int gtaMcModServRc = -99;
static int gtaMcInitRc = -99;
static int gtaMcInfoRc = -99;
static int gtaMcModulesLoaded = 0;
static int gtaMcInitDone = 0;
#endif

static int gtaMcGetState(void) { return gtaMcState; }
static int gtaMcHasRamSave(void) { return gtaMcRamValid; }
static GtaMcU32 gtaMcGetSequence(void) { return gtaMcSequence; }

#if defined(GTA_MEMCARD_HOST_TEST)
// Host-Test: Datei ueber stdio an freigegebenem Pfad, kein IOP.
static char gtaMcHostPath[128] = "";
static void gtaMcSetHostPath(const char *path) {
    size_t i = 0;
    gtaMcHostPath[0] = 0;
    if (!path) return;
    while (path[i] && i < sizeof(gtaMcHostPath) - 1) {
        gtaMcHostPath[i] = path[i];
        i++;
    }
    gtaMcHostPath[i] = 0;
}
static int gtaMcEnsureReady(int force) {
    (void)force;
    if (gtaMcHostPath[0] == 0) { gtaMcState = GTA_MC_ST_NO_CARD; return 0; }
    gtaMcState = GTA_MC_ST_READY;
    return 1;
}
static FILE *gtaMcOpenWrite(void) {
    if (!gtaMcEnsureReady(0)) return NULL;
    return fopen(gtaMcHostPath, "wb");
}
static FILE *gtaMcOpenRead(void) {
    if (!gtaMcEnsureReady(0)) return NULL;
    return fopen(gtaMcHostPath, "rb");
}
#else
// PS2: nur die aufruferseitig verlinkten Symbole, keine Struct-Typen
// aus einer Kopfdatei abhaengig (mcGetInfo-Info wird als Puffer gelesen,
// nie ausgewertet). Link: -lmc (siehe Makefile LIBS).
extern "C" {
int SifLoadModule(const char *path, int arg_len, const char *args);
int mcInit(int type);
int mcGetInfo(int port, int slot, int *type, int *free, int *format);
int mcSync(int mode, int *cmd, int *result);
}
// Einmalige, zwischengespeicherte Vorbereitung. force=1 erlaubt einen
// neuen Versuch nach Kartenwechsel; Module werden nie doppelt geladen.
static int gtaMcEnsureReady(int force) {
    unsigned char info[64];
    int i;
    if (gtaMcState == GTA_MC_ST_READY) return 1;
    if (!force && (gtaMcState == GTA_MC_ST_NO_CARD ||
                   gtaMcState == GTA_MC_ST_FAILED)) return 0;
    if (!gtaMcModulesLoaded) {
        gtaMcModManRc = SifLoadModule(GTA_MC_MODMAN_PATH, 0, NULL);
        gtaMcModServRc = SifLoadModule(GTA_MC_MODSERV_PATH, 0, NULL);
        if (gtaMcModManRc >= 0 || gtaMcModServRc >= 0)
            gtaMcModulesLoaded = 1;
    }
    if (!gtaMcModulesLoaded) { gtaMcState = GTA_MC_ST_FAILED; return 0; }
    if (!gtaMcInitDone || force) {
        gtaMcInitRc = mcInit(GTA_MC_INIT_TYPE);
        if (gtaMcInitRc != 0) { gtaMcState = GTA_MC_ST_FAILED; return 0; }
        gtaMcInitDone = 1;
    }
    (void)info; (void)i;
    {
        int mcType = 0, mcFree = 0, mcFmt = 0, mcSyncRet = -1;
        gtaMcInfoRc = mcGetInfo(0, 0, &mcType, &mcFree, &mcFmt);
        if (gtaMcInfoRc != 0) { gtaMcState = GTA_MC_ST_NO_CARD; return 0; }
        mcSync(0, NULL, &mcSyncRet);
        if (mcSyncRet < -2 || mcType == 0) { gtaMcState = GTA_MC_ST_NO_CARD; return 0; }
    }
    gtaMcState = GTA_MC_ST_READY;
    return 1;
}
// Erst nach sauberem mcGetInfo wird die Datei angefasst. Fehlt das
// ASYLHEIM-Verzeichnis auf der Karte, faellt ein Schreibversuch einmal
// auf den flachen Namen zurueck; Lesen probiert dieselbe Reihenfolge.
static FILE *gtaMcOpenWrite(void) {
    FILE *f;
    if (!gtaMcEnsureReady(0)) return NULL;
    f = fopen(GTA_MC_PS2_PATH, "wb");
    if (!f) f = fopen(GTA_MC_PS2_PATH_FLAT, "wb");
    return f;
}
static FILE *gtaMcOpenRead(void) {
    FILE *f;
    if (!gtaMcEnsureReady(0)) return NULL;
    f = fopen(GTA_MC_PS2_PATH, "rb");
    if (!f) f = fopen(GTA_MC_PS2_PATH_FLAT, "rb");
    return f;
}
#endif

static int gtaMcRetryInit(void) {
    // Expliziter neuer Versuch (z. B. nach Kartenwechsel). Der Aufruf
    // gehoert an eine seltene Spielerauszloesung, nie in die Bildfolge.
    gtaMcState = GTA_MC_ST_NOT_TRIED;
    return gtaMcEnsureReady(1);
}

static int gtaMcWriteCard(const AsylSaveV2 *s) {
    unsigned char buf[GTA_MC_BUF_CAP];
    FILE *f;
    int total;
    if (!s) return GTA_MC_ERR_ARG;
    gtaMcSequence++;
    if (gtaMcSequence == 0u) gtaMcSequence = 1u;
    total = gtaMcSerialize(s, gtaMcSequence, buf, (int)sizeof(buf));
    if (total < 0) return GTA_MC_ERR_IO;
    f = gtaMcOpenWrite();
    if (!f) return GTA_MC_ERR_IO;
    if (fwrite(buf, 1, (size_t)total, f) != (size_t)total) {
        fclose(f);
        return GTA_MC_ERR_IO;
    }
    fclose(f);
    return GTA_MC_OK_CARD;
}
static int gtaMcReadCard(AsylSaveV2 *out) {
    unsigned char buf[GTA_MC_BUF_CAP];
    FILE *f;
    size_t got;
    int total;
    if (!out) return GTA_MC_ERR_ARG;
    f = gtaMcOpenRead();
    if (!f) return GTA_MC_ERR_NONE;
    got = fread(buf, 1, sizeof(buf), f);
    fclose(f);
    if (got == 0u) return GTA_MC_ERR_NONE;
    if (got < (size_t)GTA_MC_HEADER_SIZE) return GTA_MC_ERR_CORRUPT;
    total = gtaMcDeserialize(buf, (int)got, out);
    if (total == 0) {
        gtaMcRamSave = *out;
        gtaMcRamValid = 1;
        return GTA_MC_OK_CARD;
    }
    return GTA_MC_ERR_CORRUPT;
}

// Immer erst RAM, dann Karte im selben Versuch. Ergebnis sagt der
// Anzeige, welche Quelle gilt (siehe Aufrufer im Spiel).
static int gtaMcSave(const AsylSaveV2 *s) {
    AsylSaveV2 tmp;
    int rc;
    if (!s) return GTA_MC_ERR_ARG;
    tmp = *s;
    gtaMcSanitize(&tmp);
    gtaMcRamSave = tmp;
    gtaMcRamValid = 1;
    rc = gtaMcWriteCard(&tmp);
    if (rc == GTA_MC_OK_CARD) return GTA_MC_OK_CARD;
    return GTA_MC_OK_RAM;
}
// Karte zuerst; ohne Karte oder bei kaputter Datei RAM-Stand, wenn da.
static int gtaMcLoad(AsylSaveV2 *out) {
    int rc;
    if (!out) return GTA_MC_ERR_ARG;
    rc = gtaMcReadCard(out);
    if (rc == GTA_MC_OK_CARD) return GTA_MC_OK_CARD;
    if (gtaMcRamValid) {
        *out = gtaMcRamSave;
        return GTA_MC_OK_RAM;
    }
    if (rc == GTA_MC_ERR_CORRUPT) return GTA_MC_ERR_CORRUPT;
    return GTA_MC_ERR_NONE;
}

#endif // GTA_MEMCARD_SAVE_H_INCLUDED
