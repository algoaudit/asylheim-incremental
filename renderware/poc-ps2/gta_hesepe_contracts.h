// gta_hesepe_contracts.h - Grosse Hesepe-Bulli-/Kurier-Auftraege
// (Open-World-Jobs ueber die ganze 1600 m x 1600 m 1:1-Karte,
// PS2, C++98-strikt, Zero Heap, kein STL).
//
// Eigenstaendige Kopfdatei ohne Engine-Abhaengigkeiten: reine Regeln
// plus GPS-Zielausgabe fuer den Host. Die Hauptdatei meldet je
// Bildfolge Spielerposition und Bulli-Sitzstand, startet Aufraege am
// LAB-Tor und zeigt die HUD-Zeile. Reicheweite je Wegpunkt 12 m
// (wie kGpsReachDist in gta_gps_bus_travel.h, dort 10 m zu Fuss).
//
// Pass-3-Koordinaten (hesepe_real_data.h aus wt-52-hesepe-pass3-
// microdetail, Ursprung Hallenmitte, x Ost, y Nord; Karte x
// -250..1350, y -1150..450):
//   LAB-Tor ....................... (0, -20)      [Host-Vorgabe]
//   Hesepe Bahnhof ................ (1080, -440)  [NamedPoi, Zone 5]
//   Sonderposten Gewerbe B68 ...... (1020, 300)   [POI Rolle 6, Zone 3]
//   Hesepe Kirche ................. (1062, -175)  [POI Rolle 9, Zone 4]
//   Grundschule Hesepe ............ (860, -515)   [POI Rolle 10, Zone 4]
//   B68/B218-Anschluss ............ (730, -540)   [NamedPoi Bruecke, Zone 2]
//   Halt Rehhagen Mitte ........... (285, -38)    [NamedPoi, Zone 1]
//
// Zustandsmaschine je Auftrag:
//   CONTRACT_IDLE -> CONTRACT_TO_PICKUP -> CONTRACT_TO_DROPOFF
//   -> CONTRACT_IDLE (geliefert, Belohnung) oder Timeout/Abbruch.
// Aufraege mit Mittelzwischenziel (Aktenkurier, Rehhagen-Rundfahrt)
// bleiben in CONTRACT_TO_DROPOFF und schalten intern ueber leg um:
// leg 0 = Ziel ist die Mittelstation, leg 1 = Endziel. Je Bildfolge
// hoechstens ein Stationswechsel.
//
// Zeitlimit laeuft nur im Bulli (Sitzstand 1). Zu Fuss friert die
// Restzeit ein und loest keine Station aus. Timeout wird vor der
// Ankunftspruefung gewertet: wer in derselben Folge die Zeit reisst
// und am Ziel steht, hat den Auftrag verpasst (deterministisch).
//
// Belohnung (ganze EUR, Integerrechnung ohne Rundungsdrift):
//   EUR = BasisEUR * Serienfaktor (100..150 Bp) / 100 (abgeschnitten)
//   Express: Restzeit > 40 % des Limits -> EUR += EUR / 2 (+50 %)
//   Ruf = Basis-Ruf des Auftrags (Serien-/Expressfrei).
// Serie: jeder Erfolg +5 % bis 1.50x (10 Erfolge), Timeout und
// Abbruch setzen die Serie auf 1.00x zurueck.
//
// Rotation: deterministischer xorshift, gemischt mit der Startzeit;
// der naechste Auftrag ist nie derselbe wie der vorige.
#ifndef GTA_HESEPE_CONTRACTS_H
#define GTA_HESEPE_CONTRACTS_H

#include <math.h>
#include <string.h>

#define HC_CONTRACT_COUNT 6
#define HC_PACK_SIZE 45
#define HC_STREAK_MAX 10

#define CONTRACT_IDLE 0
#define CONTRACT_TO_PICKUP 1
#define CONTRACT_TO_DROPOFF 2

#define HC_EV_NONE 0
#define HC_EV_PICKUP 1      // Abholpunkt erreicht, Fahrt zum Ziel
#define HC_EV_MIDWAY 2      // Mittelstation erreicht, Fahrt zum Endziel
#define HC_EV_DELIVERED 3   // Auftrag erledigt, Belohnung ausgezahlt
#define HC_EV_TIMEOUT 4     // Zeitlimit gerissen, Serie zurueckgesetzt
#define HC_EV_ABORTED 5     // Auftrag abgebrochen, Serie zurueckgesetzt

static const float kHcReachDist = 12.0f;
static const unsigned int kHcRngSeed = 0x9E3779B9u;
static const int kHcPackVersion = 1;

// ---- Auftragstabelle (Pass-3-Anker, siehe Kopfkommentar) ---------------
struct HcContractDef {
    const char *name;        // Vollname, nur fuer Anzeige/Debug
    const char *pickupLabel; // Kurzlabel des Abholpunkts (HUD/GPS)
    const char *midLabel;    // Kurzlabel der Mittelstation (hasMid)
    const char *dropLabel;   // Kurzlabel des Endziels
    float pickupX;
    float pickupY;
    float midX;
    float midY;
    float dropX;
    float dropY;
    int hasMid;              // 1 = Mittelstation zwischen Abholung/Ziel
    int timeLimitSec;        // 90..150 s
    int baseEur;             // 20..42 EUR
    int baseRuf;             // +2..+4 Ruf
};

static const HcContractDef kHcContracts[HC_CONTRACT_COUNT] = {
    // 1. Bahnhof Hesepe -> LAB-Tor: der lange Heimweg quer durchs Dorf.
    {"BAHNHOF-SHUTTLE", "BAHNHOF", "", "LAB-TOR",
     1080.0f, -440.0f, 0.0f, -20.0f, 0.0f, -20.0f, 0, 150, 42, 4},
    // 2. Einkauf beim Sonderposten im Gewerbe B68 -> LAB-Tor.
    {"SONDERPOSTEN-EINKAUF", "SONDERPOSTEN", "", "LAB-TOR",
     1020.0f, 300.0f, 0.0f, -20.0f, 0.0f, -20.0f, 0, 140, 38, 3},
    // 3. Aktenkurier: LAB-Tor -> Kirche Hesepe -> LAB-Tor (Rueckfahrt).
    {"B68-AKTENKURIER", "LAB-TOR", "KIRCHE", "LAB-TOR",
     0.0f, -20.0f, 1062.0f, -175.0f, 0.0f, -20.0f, 1, 150, 40, 4},
    // 4. Lieferung ans LAB-Tor -> Grundschule Hesepe.
    {"GRUNDSCHUL-LIEFERUNG", "LAB-TOR", "", "GRUNDSCHULE",
     0.0f, -20.0f, 0.0f, -20.0f, 860.0f, -515.0f, 0, 130, 36, 3},
    // 5. Kurz-Express vom B68/B218-Anschluss zum Bahnhof.
    {"B218-EXPRESSFAHRT", "B68/B218", "", "BAHNHOF",
     730.0f, -540.0f, 0.0f, -20.0f, 1080.0f, -440.0f, 0, 110, 24, 2},
    // 6. Rundfahrt: Rehhagen Mitte -> Sonderposten B68 -> LAB-Tor.
    {"REHHAGEN-RUNDFAHRT", "REHHAGEN", "SONDERPOSTEN", "LAB-TOR",
     285.0f, -38.0f, 1020.0f, 300.0f, 0.0f, -20.0f, 1, 150, 42, 4}
};

// ---- Zustand (feste Felder, kein Heap) ----------------------------------
struct HcState {
    int inited;
    int state;        // CONTRACT_IDLE / TO_PICKUP / TO_DROPOFF
    int contractIdx;  // 0..5 aktiv, -1 im Leerlauf
    int leg;          // 0 = Abhol-/Mittelziel, 1 = Endziel (nur Fahrt)
    int hasMid;       // Mittelstation des aktiven Auftrags (Start-Latch)
    int streak;       // Erfolgsserie 0..10 (je +5 % bis 1.50x)
    int multBp;       // Serienfaktor in Basispunkten, 100..150
    float timeLeft;   // Restsekunden des aktiven Auftrags
    float timeLimit;  // Limit des aktiven Auftrags (Start-Latch)
    int lastIdx;      // Index des zuletzt gestarteten Auftrags, -1 = keiner
    unsigned int rng; // xorshift-Stand der deterministischen Rotation
    float lastDist;   // Distanz zum aktuellen Ziel, -1 = unbekannt
    int doneCount;    // erledigte Auftraege gesamt
    int timeoutCount; // Timeout-Abbrueche gesamt (Abbruch zaehlt nicht)
};
static HcState g_hc;

static void hcSyncMult(void) {
    int s = g_hc.streak;
    if (s < 0) s = 0;
    if (s > HC_STREAK_MAX) s = HC_STREAK_MAX;
    g_hc.multBp = 100 + s * 5;
}

static void hcInit(void) {
    memset(&g_hc, 0, sizeof(g_hc));
    g_hc.inited = 1;
    g_hc.state = CONTRACT_IDLE;
    g_hc.contractIdx = -1;
    g_hc.lastIdx = -1;
    g_hc.lastDist = -1.0f;
    g_hc.rng = kHcRngSeed;
    hcSyncMult();
}

static void hcEnsureInit(void) {
    if (!g_hc.inited) hcInit();
}

static unsigned int hcRngStep(unsigned int x) {
    if (x == 0u) x = kHcRngSeed;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    if (x == 0u) x = kHcRngSeed;
    return x;
}

// Aktives Ziel (Koordinaten + Kurzlabel) aus Zustand und Laufschritt.
static void hcResolveTarget(float *x, float *y, const char **label) {
    const HcContractDef *def;
    if (x != NULL) *x = 0.0f;
    if (y != NULL) *y = 0.0f;
    if (label != NULL) *label = "";
    if (g_hc.state == CONTRACT_IDLE) return;
    if (g_hc.contractIdx < 0 || g_hc.contractIdx >= HC_CONTRACT_COUNT) return;
    def = &kHcContracts[g_hc.contractIdx];
    if (g_hc.state == CONTRACT_TO_PICKUP) {
        if (x != NULL) *x = def->pickupX;
        if (y != NULL) *y = def->pickupY;
        if (label != NULL) *label = def->pickupLabel;
    } else if (g_hc.leg == 0 && def->hasMid) {
        if (x != NULL) *x = def->midX;
        if (y != NULL) *y = def->midY;
        if (label != NULL) *label = def->midLabel;
    } else {
        if (x != NULL) *x = def->dropX;
        if (y != NULL) *y = def->dropY;
        if (label != NULL) *label = def->dropLabel;
    }
}

// ---- Kleine String-/Masshelfer (kein snprintf, C++98-sicher) -------------
static void hcCopyLabel(char *dst, int cap, const char *src) {
    int i = 0;
    if (dst == NULL || cap < 1) return;
    if (src != NULL) {
        while (src[i] != 0 && i < cap - 1) {
            dst[i] = src[i];
            i++;
        }
    }
    dst[i] = 0;
}

static float hcDistM(float px, float py, float gx, float gy) {
    float dx = gx - px;
    float dy = gy - py;
    return sqrtf(dx * dx + dy * dy);
}

static void hcAppendStr(char *buf, int cap, int *pos, const char *s) {
    if (s == NULL) return;
    while (s[0] != 0 && *pos < cap - 1) {
        buf[*pos] = s[0];
        (*pos)++;
        s++;
    }
}

static void hcAppendInt(char *buf, int cap, int *pos, int v) {
    char tmp[12];
    int n = 0;
    unsigned int u;
    if (v < 0) {
        hcAppendStr(buf, cap, pos, "-");
        u = (unsigned int)(-(v + 1)) + 1u;
    } else {
        u = (unsigned int)v;
    }
    if (u == 0u) {
        tmp[n++] = '0';
    } else {
        char rev[12];
        int m = 0;
        while (u > 0u) {
            rev[m++] = (char)('0' + (int)(u % 10u));
            u /= 10u;
        }
        while (m > 0) tmp[n++] = rev[--m];
    }
    tmp[n] = 0;
    hcAppendStr(buf, cap, pos, tmp);
}

static void hcAppend2Digit(char *buf, int cap, int *pos, int v) {
    char tmp[3];
    if (v < 0) v = 0;
    if (v > 99) v = 99;
    tmp[0] = (char)('0' + v / 10);
    tmp[1] = (char)('0' + v % 10);
    tmp[2] = 0;
    hcAppendStr(buf, cap, pos, tmp);
}

// Entfernung wie im GPS-HUD: "842M" unter 1000 m, sonst "1.2KM".
static void hcFormatDist(float dist, char *buf, int cap) {
    int pos = 0;
    if (buf == NULL || cap < 2) return;
    buf[0] = 0;
    if (dist < 0.0f) dist = 0.0f;
    if (dist < 1000.0f) {
        hcAppendInt(buf, cap, &pos, (int)(dist + 0.5f));
        hcAppendStr(buf, cap, &pos, "M");
    } else {
        int tenths = (int)(dist / 100.0f + 0.5f);
        hcAppendInt(buf, cap, &pos, tenths / 10);
        hcAppendStr(buf, cap, &pos, ".");
        hcAppendInt(buf, cap, &pos, tenths % 10);
        hcAppendStr(buf, cap, &pos, "KM");
    }
    if (pos < cap) buf[pos] = 0;
}

// ---- Start, Abbruch, Folgetakt -------------------------------------------
// Startet den naechsten Auftrag in der deterministischen Rotation
// (nie derselbe wie zuletzt). Rueckgabe 1 = gestartet, 0 = ein
// Auftrag laeuft bereits (Ziel-/Label-Ausgabe zeigt dann den
// laufenden Auftrag). labelOut erhaelt das Abhol-Kurzlabel.
static int hcStartNext(float simTime, float *targetX, float *targetY,
                       char *labelOut, int labelCap) {
    const HcContractDef *def;
    const char *label = "";
    float tx = 0.0f;
    float ty = 0.0f;
    int idx;
    hcEnsureInit();
    if (g_hc.state != CONTRACT_IDLE) {
        hcResolveTarget(&tx, &ty, &label);
        if (targetX != NULL) *targetX = tx;
        if (targetY != NULL) *targetY = ty;
        hcCopyLabel(labelOut, labelCap, label);
        return 0;
    }
    g_hc.rng ^= (unsigned int)(simTime > 0.0f ? simTime * 100.0f : 0.0f)
                + 0x9E3779B9u;
    g_hc.rng = hcRngStep(g_hc.rng);
    idx = (int)(g_hc.rng % (unsigned int)HC_CONTRACT_COUNT);
    if (idx == g_hc.lastIdx) idx = (idx + 1) % HC_CONTRACT_COUNT;
    def = &kHcContracts[idx];
    g_hc.state = CONTRACT_TO_PICKUP;
    g_hc.contractIdx = idx;
    g_hc.lastIdx = idx;
    g_hc.leg = 0;
    g_hc.hasMid = def->hasMid;
    g_hc.timeLimit = (float)def->timeLimitSec;
    g_hc.timeLeft = g_hc.timeLimit;
    g_hc.lastDist = -1.0f;
    if (targetX != NULL) *targetX = def->pickupX;
    if (targetY != NULL) *targetY = def->pickupY;
    hcCopyLabel(labelOut, labelCap, def->pickupLabel);
    return 1;
}

// Bricht den laufenden Auftrag ohne Belohnung ab und setzt die Serie
// auf 1.00x zurueck. Rueckgabe HC_EV_ABORTED, im Leerlauf HC_EV_NONE.
static int hcAbort(void) {
    hcEnsureInit();
    if (g_hc.state == CONTRACT_IDLE) return HC_EV_NONE;
    g_hc.state = CONTRACT_IDLE;
    g_hc.contractIdx = -1;
    g_hc.leg = 0;
    g_hc.hasMid = 0;
    g_hc.timeLeft = 0.0f;
    g_hc.timeLimit = 0.0f;
    g_hc.lastDist = -1.0f;
    g_hc.streak = 0;
    hcSyncMult();
    return HC_EV_ABORTED;
}

// Folgetakt je Bildfolge. rewardEur/rewardRuf werden immer (auch bei
// NULL-Pruefung des Hosts ueber die Zeiger) auf 0 gesetzt und nur bei
// HC_EV_DELIVERED gefuellt. eventCode (falls gesetzt) spiegelt die
// Rueckgabe. Ohne Bulli friert alles ein (Ereignis HC_EV_NONE),
// die HUD-Distanz wird trotzdem nachgefuehrt.
static int hcTick(float dt, float px, float py, int inBulli,
                  int *rewardEur, int *rewardRuf, int *eventCode) {
    const HcContractDef *def;
    float tx = 0.0f;
    float ty = 0.0f;
    const char *label = "";
    int ev = HC_EV_NONE;
    if (rewardEur != NULL) *rewardEur = 0;
    if (rewardRuf != NULL) *rewardRuf = 0;
    if (eventCode != NULL) *eventCode = HC_EV_NONE;
    hcEnsureInit();
    if (g_hc.state == CONTRACT_IDLE) return HC_EV_NONE;
    if (g_hc.contractIdx < 0 || g_hc.contractIdx >= HC_CONTRACT_COUNT) {
        g_hc.state = CONTRACT_IDLE;
        return HC_EV_NONE;
    }
    def = &kHcContracts[g_hc.contractIdx];
    if (dt < 0.0f) dt = 0.0f;
    hcResolveTarget(&tx, &ty, &label);
    g_hc.lastDist = hcDistM(px, py, tx, ty);
    if (!inBulli) return HC_EV_NONE;
    g_hc.timeLeft -= dt;
    if (g_hc.timeLeft <= 0.0f) {
        g_hc.timeLeft = 0.0f;
        g_hc.timeoutCount++;
        if (g_hc.timeoutCount > 999999) g_hc.timeoutCount = 999999;
        g_hc.streak = 0;
        hcSyncMult();
        g_hc.state = CONTRACT_IDLE;
        g_hc.contractIdx = -1;
        g_hc.leg = 0;
        g_hc.hasMid = 0;
        g_hc.lastDist = -1.0f;
        if (eventCode != NULL) *eventCode = HC_EV_TIMEOUT;
        return HC_EV_TIMEOUT;
    }
    if (g_hc.lastDist <= kHcReachDist) {
        if (g_hc.state == CONTRACT_TO_PICKUP) {
            g_hc.state = CONTRACT_TO_DROPOFF;
            g_hc.leg = def->hasMid ? 0 : 1;
            ev = HC_EV_PICKUP;
            hcResolveTarget(&tx, &ty, &label);
            g_hc.lastDist = hcDistM(px, py, tx, ty);
        } else if (g_hc.leg == 0 && def->hasMid) {
            g_hc.leg = 1;
            ev = HC_EV_MIDWAY;
            hcResolveTarget(&tx, &ty, &label);
            g_hc.lastDist = hcDistM(px, py, tx, ty);
        } else {
            int eur = def->baseEur * g_hc.multBp / 100;
            if (g_hc.timeLeft > 0.4f * g_hc.timeLimit) eur += eur / 2;
            if (rewardEur != NULL) *rewardEur = eur;
            if (rewardRuf != NULL) *rewardRuf = def->baseRuf;
            g_hc.doneCount++;
            if (g_hc.doneCount > 999999) g_hc.doneCount = 999999;
            g_hc.streak++;
            if (g_hc.streak > HC_STREAK_MAX) g_hc.streak = HC_STREAK_MAX;
            hcSyncMult();
            g_hc.state = CONTRACT_IDLE;
            g_hc.contractIdx = -1;
            g_hc.leg = 0;
            g_hc.hasMid = 0;
            g_hc.timeLeft = 0.0f;
            g_hc.timeLimit = 0.0f;
            g_hc.lastDist = -1.0f;
            ev = HC_EV_DELIVERED;
        }
    }
    if (eventCode != NULL) *eventCode = ev;
    return ev;
}

// Aktives GPS-Ziel fuer den Host (Pfeil nach gta_gps_bus_travel.h).
// Rueckgabe 1 = Ziel gesetzt, 0 = Leerlauf (Ausgaben 0/leer).
static int hcCurrentTarget(float *targetX, float *targetY,
                           char *labelOut, int labelCap) {
    const char *label = "";
    hcEnsureInit();
    if (g_hc.state == CONTRACT_IDLE) {
        if (targetX != NULL) *targetX = 0.0f;
        if (targetY != NULL) *targetY = 0.0f;
        hcCopyLabel(labelOut, labelCap, "");
        return 0;
    }
    hcResolveTarget(targetX, targetY, &label);
    hcCopyLabel(labelOut, labelCap, label);
    return 1;
}

// Eine HUD-Zeile, reines ASCII, hoechstens 48 Zeichen:
//   Leerlauf:  "AUFTRAG: BEREIT X1.00"
//   aktiv:     "ABHOLEN: BAHNHOF 1.2KM 02:30 X1.05"
//              "LIEFERN: LAB-TOR 842M 01:12 X1.05"
// Vor dem ersten Folgetakt steht die Distanz als "---M".
// Rueckgabe = geschriebene Zeichen ohne Nullterminator.
static int hcFormatHudLine(char *outBuf, int outCap) {
    int pos = 0;
    char dbuf[16];
    const char *label = "";
    if (outBuf == NULL || outCap < 1) return 0;
    outBuf[0] = 0;
    if (outCap < 2) return 0;
    hcEnsureInit();
    if (g_hc.state == CONTRACT_IDLE) {
        hcAppendStr(outBuf, outCap, &pos, "AUFTRAG: BEREIT X");
    } else {
        int secs;
        hcResolveTarget(NULL, NULL, &label);
        hcAppendStr(outBuf, outCap, &pos,
                    g_hc.state == CONTRACT_TO_PICKUP ? "ABHOLEN: "
                                                     : "LIEFERN: ");
        hcAppendStr(outBuf, outCap, &pos, label);
        hcAppendStr(outBuf, outCap, &pos, " ");
        if (g_hc.lastDist < 0.0f) {
            hcAppendStr(outBuf, outCap, &pos, "---M");
        } else {
            hcFormatDist(g_hc.lastDist, dbuf, (int)sizeof(dbuf));
            hcAppendStr(outBuf, outCap, &pos, dbuf);
        }
        hcAppendStr(outBuf, outCap, &pos, " ");
        secs = g_hc.timeLeft > 0.0f ? (int)(g_hc.timeLeft + 0.999f) : 0;
        hcAppend2Digit(outBuf, outCap, &pos, secs / 60);
        hcAppendStr(outBuf, outCap, &pos, ":");
        hcAppend2Digit(outBuf, outCap, &pos, secs % 60);
        hcAppendStr(outBuf, outCap, &pos, " X");
    }
    hcAppendInt(outBuf, outCap, &pos, g_hc.multBp / 100);
    hcAppendStr(outBuf, outCap, &pos, ".");
    hcAppend2Digit(outBuf, outCap, &pos, g_hc.multBp % 100);
    if (pos < outCap) outBuf[pos] = 0;
    return pos;
}

// ---- Lesende Zugriffe fuer Host/HUD --------------------------------------
static int hcIsActive(void) {
    hcEnsureInit();
    return g_hc.state != CONTRACT_IDLE;
}

static int hcStateCode(void) {
    hcEnsureInit();
    return g_hc.state;
}

static int hcContractIndex(void) {
    hcEnsureInit();
    return g_hc.contractIdx;
}

static int hcStreakCount(void) {
    hcEnsureInit();
    return g_hc.streak;
}

static int hcMultBasisPoints(void) {
    hcEnsureInit();
    return g_hc.multBp;
}

static float hcTimeLeftSec(void) {
    hcEnsureInit();
    return g_hc.timeLeft;
}

static int hcDoneCount(void) {
    hcEnsureInit();
    return g_hc.doneCount;
}

static int hcTimeoutCount(void) {
    hcEnsureInit();
    return g_hc.timeoutCount;
}

// ---- Checkpoint-Packung (festes Little-Endian-Abbild, 45 Byte) ----------
// Aufbau: "HSC1" + Version (1 Byte) + 10 x int32 LE:
//   state, contractIdx, leg, streak, timeLeftZehntel, lastDistZehntel,
//   rng, lastIdx, doneCount, timeoutCount.
// Kein Struct-Abbild, daher unabhaengig von Host/Ausrichtung.
static void hcWrU32(unsigned char *buf, unsigned int v) {
    buf[0] = (unsigned char)(v & 0xFFu);
    buf[1] = (unsigned char)((v >> 8) & 0xFFu);
    buf[2] = (unsigned char)((v >> 16) & 0xFFu);
    buf[3] = (unsigned char)((v >> 24) & 0xFFu);
}

static unsigned int hcRdU32(const unsigned char *buf) {
    return (unsigned int)buf[0] | ((unsigned int)buf[1] << 8) |
           ((unsigned int)buf[2] << 16) | ((unsigned int)buf[3] << 24);
}

static void hcWrI32(unsigned char *buf, int v) {
    hcWrU32(buf, (unsigned int)v);
}

static int hcRdI32(const unsigned char *buf) {
    unsigned int u = hcRdU32(buf);
    if (u <= 0x7FFFFFFFu) return (int)u;
    return -1 - (int)(0xFFFFFFFFu - u);
}

static int hcPackState(unsigned char *buf, int cap) {
    int timeDeci;
    int distDeci;
    if (buf == NULL || cap < HC_PACK_SIZE) return 0;
    hcEnsureInit();
    buf[0] = 'H';
    buf[1] = 'S';
    buf[2] = 'C';
    buf[3] = '1';
    buf[4] = (unsigned char)kHcPackVersion;
    timeDeci = g_hc.timeLeft > 0.0f ? (int)(g_hc.timeLeft * 10.0f + 0.5f) : 0;
    distDeci = g_hc.lastDist < 0.0f ? -1 : (int)(g_hc.lastDist * 10.0f + 0.5f);
    hcWrI32(buf + 5, g_hc.state);
    hcWrI32(buf + 9, g_hc.contractIdx);
    hcWrI32(buf + 13, g_hc.leg);
    hcWrI32(buf + 17, g_hc.streak);
    hcWrI32(buf + 21, timeDeci);
    hcWrI32(buf + 25, distDeci);
    hcWrU32(buf + 29, g_hc.rng);
    hcWrI32(buf + 33, g_hc.lastIdx);
    hcWrI32(buf + 37, g_hc.doneCount);
    hcWrI32(buf + 41, g_hc.timeoutCount);
    return HC_PACK_SIZE;
}

// Rueckgabe 1 = Zustand uebernommen. Kaputte Eingabe (Magic/Version/
// Bereich) setzt den Zustand deterministisch auf frisch zurueck
// (Leerlauf, Serie 1.00x, Start-Seed) und gibt 0 zurueck. Laengere
// Puffer werden akzeptiert, nur die ersten 45 Byte gelesen.
static int hcUnpackState(const unsigned char *buf, int len) {
    int state;
    int idx;
    int leg;
    int streak;
    int timeDeci;
    int distDeci;
    int lastIdx;
    int doneCount;
    int timeoutCount;
    unsigned int rng;
    hcEnsureInit();
    if (buf == NULL || len < HC_PACK_SIZE || buf[0] != 'H' ||
        buf[1] != 'S' || buf[2] != 'C' || buf[3] != '1' ||
        buf[4] != (unsigned char)kHcPackVersion) {
        hcInit();
        return 0;
    }
    state = hcRdI32(buf + 5);
    idx = hcRdI32(buf + 9);
    leg = hcRdI32(buf + 13);
    streak = hcRdI32(buf + 17);
    timeDeci = hcRdI32(buf + 21);
    distDeci = hcRdI32(buf + 25);
    rng = hcRdU32(buf + 29);
    lastIdx = hcRdI32(buf + 33);
    doneCount = hcRdI32(buf + 37);
    timeoutCount = hcRdI32(buf + 41);
    if (state < CONTRACT_IDLE || state > CONTRACT_TO_DROPOFF ||
        idx < -1 || idx >= HC_CONTRACT_COUNT || lastIdx < -1 ||
        lastIdx >= HC_CONTRACT_COUNT || leg < 0 || leg > 1 ||
        streak < 0 || streak > HC_STREAK_MAX || timeDeci < 0 ||
        distDeci < -1 || doneCount < 0 || doneCount > 999999 ||
        timeoutCount < 0 || timeoutCount > 999999 ||
        (state != CONTRACT_IDLE && idx < 0)) {
        hcInit();
        return 0;
    }
    g_hc.state = state;
    g_hc.contractIdx = state == CONTRACT_IDLE ? -1 : idx;
    g_hc.leg = leg;
    g_hc.streak = streak;
    g_hc.rng = rng == 0u ? kHcRngSeed : rng;
    g_hc.lastIdx = lastIdx;
    g_hc.doneCount = doneCount;
    g_hc.timeoutCount = timeoutCount;
    g_hc.lastDist = distDeci < 0 ? -1.0f : (float)distDeci / 10.0f;
    if (state == CONTRACT_IDLE) {
        g_hc.hasMid = 0;
        g_hc.timeLeft = 0.0f;
        g_hc.timeLimit = 0.0f;
    } else {
        const HcContractDef *def = &kHcContracts[idx];
        g_hc.hasMid = def->hasMid;
        g_hc.timeLimit = (float)def->timeLimitSec;
        g_hc.timeLeft = (float)timeDeci / 10.0f;
        if (g_hc.timeLeft > g_hc.timeLimit) g_hc.timeLeft = g_hc.timeLimit;
    }
    hcSyncMult();
    return 1;
}

#endif // GTA_HESEPE_CONTRACTS_H

