// GTA-Minispiel-Politur: Bulli-Express, Heim-Flow und Fanfare.
// Reine Regeln ohne Spiel-Globals: Zustand in GmpState, Persistenz in
// GmpSave. Das Hauptspiel ruft die Hooks und spielt die Toene ab:
// Kasse ist Klang 6, Aufstieg ist Klang 7 (siehe sfxPlay im Hauptspiel).
// Express: erstes Kistenladen im Dorf startet 90 s Zeitbonus ohne
// Strafe bei Ablauf; Heim-Abladen in der Frist zahlt 25 % extra plus
// 1 Ruf. Flow: Heim-Stationen in Folge geben bis zu 40 % Bonus.
// Fanfare: 3,2 s Banner oben mittig zu Meilenstein und Rang.
#ifndef GTA_MINIGAMES_POLISH_H
#define GTA_MINIGAMES_POLISH_H

#include <cstdio>
#include <cstring>

#define GMP_EXPRESS_SECONDS 90.0f
#define GMP_EXPRESS_BONUS_PERCENT 25
#define GMP_EXPRESS_RUF 1
#define GMP_FLOW_WINDOW_SECONDS 45.0f
#define GMP_FLOW_MAX_LEVEL 5
#define GMP_FLOW_STEP_PERCENT 10
#define GMP_FANFARE_SECONDS 3.2f
#define GMP_SFX_CASH 6
#define GMP_SFX_UPGRADE 7

enum GmpFanfareKind {
    GMP_FANFARE_NONE = 0,
    GMP_FANFARE_MILESTONE = 1,
    GMP_FANFARE_RANK = 2,
    GMP_FANFARE_EXPRESS = 3
};

struct GmpState {
    float expressLeft;
    int expressWins;
    float flowLeft;
    int flowChain;
    int flowLast;
    int flowBest;
    float fanfareLeft;
    int fanfareKind;
    char fanfareTitle[44];
    char fanfareSub[44];
    int shownRank;
};

struct GmpSave {
    float expressLeft;
    int expressWins;
    float flowLeft;
    int flowChain;
    int flowLast;
    int flowBest;
    int shownRank;
};

static float gmpClampF(float v, float lo, float hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}
static int gmpClampI(int v, int lo, int hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}
static void gmpCopyText(char *dst, int dstSize, const char *src) {
    if (!dst || dstSize < 2) return;
    if (!src) { dst[0] = 0; return; }
    strncpy(dst, src, (size_t)(dstSize - 1));
    dst[dstSize - 1] = 0;
}

// Rangnamen der Leiterlaufbahn und Schwellen wie im Hauptspiel.
static const char *gmpRankNameFor(int idx) {
    static const char *names[5] = {"PRAKTIKANT", "SACHBEARBEITER",
                                   "HEIMLEITER", "OBER-HEIMLEITER",
                                   "LANDKREIS-LEGENDE"};
    return names[gmpClampI(idx, 0, 4)];
}
static int gmpRankIndexForScore(int score) {
    if (score >= 1700) return 4;
    if (score >= 1100) return 3;
    if (score >= 600) return 2;
    if (score >= 250) return 1;
    return 0;
}

// Flow-Kette: Stufe 1 ohne Bonus, je Stufe 10 Prozent, Kappe bei 5.
static int gmpFlowLevelForChain(int chain) {
    if (chain <= 0) return 0;
    if (chain > GMP_FLOW_MAX_LEVEL) return GMP_FLOW_MAX_LEVEL;
    return chain;
}
static int gmpFlowBonusPercentForChain(int chain) {
    int lv = gmpFlowLevelForChain(chain);
    if (lv <= 1) return 0;
    return (lv - 1) * GMP_FLOW_STEP_PERCENT;
}
static float gmpFlowMultForChain(int chain) {
    return 1.0f + (float)gmpFlowBonusPercentForChain(chain) / 100.0f;
}
static int gmpFlowBonusEur(int baseEur, int chain) {
    if (baseEur <= 0 || chain <= 1) return 0;
    int bonus = (baseEur * gmpFlowBonusPercentForChain(chain) + 50) / 100;
    return bonus < 1 ? 1 : bonus;
}
static int gmpExpressBonusEur(int baseEur) {
    if (baseEur <= 0) return 0;
    int bonus = (baseEur * GMP_EXPRESS_BONUS_PERCENT + 50) / 100;
    return bonus < 1 ? 1 : bonus;
}
static int gmpNewMilestoneBits(unsigned int beforeMask,
                               unsigned int afterMask) {
    unsigned int added = afterMask & ~beforeMask & 0x3FFu;
    int count = 0;
    for (int i = 0; i < 10; i++) {
        if (added & (1u << i)) count++;
    }
    return count;
}

// Fanfare-Banner: Titel je Art, 3,2 s sichtbar, ohne Sperre.
static const char *gmpFanfareTitleForKind(int kind) {
    if (kind == GMP_FANFARE_MILESTONE) return "MEILENSTEIN FREIGESCHALTET!";
    if (kind == GMP_FANFARE_RANK) return "NEUER RANG!";
    if (kind == GMP_FANFARE_EXPRESS) return "EXPRESS-BONUS!";
    return "";
}
static void gmpFanfareShow(GmpState *s, int kind, const char *sub) {
    if (!s) return;
    if (kind < GMP_FANFARE_MILESTONE || kind > GMP_FANFARE_EXPRESS) {
        s->fanfareKind = GMP_FANFARE_NONE;
        s->fanfareLeft = 0.0f;
        s->fanfareTitle[0] = 0;
        s->fanfareSub[0] = 0;
        return;
    }
    s->fanfareKind = kind;
    s->fanfareLeft = GMP_FANFARE_SECONDS;
    gmpCopyText(s->fanfareTitle, 44, gmpFanfareTitleForKind(kind));
    gmpCopyText(s->fanfareSub, 44, sub);
}
static void gmpFanfareTick(GmpState *s, float dt) {
    if (!s || s->fanfareLeft <= 0.0f) return;
    if (dt < 0.0f) dt = 0.0f;
    s->fanfareLeft -= dt;
    if (s->fanfareLeft <= 0.0f) {
        s->fanfareLeft = 0.0f;
        s->fanfareKind = GMP_FANFARE_NONE;
        s->fanfareTitle[0] = 0;
        s->fanfareSub[0] = 0;
    }
}
static int gmpFanfareActive(const GmpState *s) {
    return s != NULL && s->fanfareLeft > 0.0f
        && s->fanfareKind >= GMP_FANFARE_MILESTONE
        && s->fanfareKind <= GMP_FANFARE_EXPRESS;
}

static void gmpInit(GmpState *s) {
    if (!s) return;
    memset(s, 0, sizeof(*s));
    s->flowLast = -1;
}

// Express: Start nur bei leerer Uhr, Ablauf ohne Strafe, Auszahlung
// nur in der Frist und mit Ablade-Basis groesser als null.
static int gmpExpressActive(const GmpState *s) {
    return s != NULL && s->expressLeft > 0.0f;
}
static int gmpExpressStart(GmpState *s) {
    if (!s || s->expressLeft > 0.0f) return 0;
    s->expressLeft = GMP_EXPRESS_SECONDS;
    return 1;
}
static int gmpExpressTick(GmpState *s, float dt) {
    if (!s || s->expressLeft <= 0.0f) return 0;
    if (dt < 0.0f) dt = 0.0f;
    s->expressLeft -= dt;
    if (s->expressLeft <= 0.0f) {
        s->expressLeft = 0.0f;
        return 1;
    }
    return 0;
}
static int gmpExpressTryDeliver(GmpState *s, int baseEur) {
    if (!s || s->expressLeft <= 0.0f) return 0;
    s->expressLeft = 0.0f;
    int bonus = gmpExpressBonusEur(baseEur);
    if (bonus <= 0) return 0;
    s->expressWins++;
    char sub[44];
    snprintf(sub, sizeof(sub), "+%d EUR +1 RUF", bonus);
    gmpFanfareShow(s, GMP_FANFARE_EXPRESS, sub);
    return bonus;
}

// Flow: Station in der 45-s-Fensterfolge zaehlt die Kette hoch,
// Pause oder Ablauf lassen die Kette auf null fallen.
static int gmpFlowChainOf(const GmpState *s) {
    if (!s || s->flowChain < 0) return 0;
    return s->flowChain;
}
static float gmpFlowMultOf(const GmpState *s) {
    return gmpFlowMultForChain(gmpFlowChainOf(s));
}
static int gmpFlowVisible(const GmpState *s) {
    return s != NULL && s->flowChain >= 2 && s->flowLeft > 0.0f;
}
static int gmpFlowOnStation(GmpState *s, int stationIdx) {
    if (!s) return 0;
    if (stationIdx < 0 || stationIdx > 5) return gmpFlowChainOf(s);
    if (s->flowLeft > 0.0f && s->flowChain > 0) s->flowChain++;
    else s->flowChain = 1;
    s->flowLeft = GMP_FLOW_WINDOW_SECONDS;
    s->flowLast = stationIdx;
    if (s->flowChain > s->flowBest) s->flowBest = s->flowChain;
    return s->flowChain;
}
static void gmpFlowTick(GmpState *s, float dt) {
    if (!s) return;
    if (dt < 0.0f) dt = 0.0f;
    if (s->flowLeft <= 0.0f) {
        s->flowChain = 0;
        s->flowLast = -1;
        return;
    }
    s->flowLeft -= dt;
    if (s->flowLeft <= 0.0f) {
        s->flowLeft = 0.0f;
        s->flowChain = 0;
        s->flowLast = -1;
    }
}
static int gmpFormatFlowText(const GmpState *s, char *buf, int bufSize) {
    if (!buf || bufSize < 2) return 0;
    buf[0] = 0;
    if (!gmpFlowVisible(s)) return 0;
    snprintf(buf, (size_t)bufSize, "FLOW x%d +%d%%",
             gmpFlowLevelForChain(s->flowChain),
             gmpFlowBonusPercentForChain(s->flowChain));
    return 1;
}
static int gmpFormatExpressText(const GmpState *s, char *buf, int bufSize) {
    if (!buf || bufSize < 2) return 0;
    buf[0] = 0;
    if (!gmpExpressActive(s)) return 0;
    int secs = (int)(s->expressLeft + 0.999f);
    if (secs < 0) secs = 0;
    snprintf(buf, (size_t)bufSize, "EXPRESS %d:%02d", secs / 60, secs % 60);
    return 1;
}

// Rang: Aufstieg loest die Fanfare aus, Laden setzt den Stand still.
static int gmpDetectRankUp(GmpState *s, int currentRank) {
    if (!s) return 0;
    int cur = gmpClampI(currentRank, 0, 4);
    if (cur <= s->shownRank) return 0;
    s->shownRank = cur;
    gmpFanfareShow(s, GMP_FANFARE_RANK, gmpRankNameFor(cur));
    return 1;
}
static void gmpSyncRank(GmpState *s, int currentRank) {
    if (!s) return;
    s->shownRank = gmpClampI(currentRank, 0, 4);
}

// Persistenz: nur Uhr, Kette und Zaehler; die Fanfare bleibt fluechtig.
static void gmpSavePack(const GmpState *s, GmpSave *out) {
    if (!out) return;
    if (!s) {
        memset(out, 0, sizeof(*out));
        out->flowLast = -1;
        return;
    }
    out->expressLeft = gmpClampF(s->expressLeft, 0.0f, GMP_EXPRESS_SECONDS);
    out->expressWins = s->expressWins < 0 ? 0 : s->expressWins;
    out->flowLeft = gmpClampF(s->flowLeft, 0.0f, GMP_FLOW_WINDOW_SECONDS);
    out->flowChain = gmpClampI(s->flowChain, 0, 999);
    out->flowLast = gmpClampI(s->flowLast, -1, 5);
    out->flowBest = gmpClampI(s->flowBest, 0, 999);
    out->shownRank = gmpClampI(s->shownRank, 0, 4);
}
static void gmpSaveUnpack(GmpState *s, const GmpSave *in) {
    if (!s) return;
    float expressLeft = 0.0f;
    float flowLeft = 0.0f;
    int expressWins = 0;
    int flowChain = 0;
    int flowLast = -1;
    int flowBest = 0;
    int shownRank = 0;
    if (in) {
        expressLeft = gmpClampF(in->expressLeft, 0.0f, GMP_EXPRESS_SECONDS);
        flowLeft = gmpClampF(in->flowLeft, 0.0f, GMP_FLOW_WINDOW_SECONDS);
        expressWins = in->expressWins < 0 ? 0 : in->expressWins;
        flowChain = gmpClampI(in->flowChain, 0, 999);
        flowLast = gmpClampI(in->flowLast, -1, 5);
        flowBest = gmpClampI(in->flowBest, 0, 999);
        shownRank = gmpClampI(in->shownRank, 0, 4);
    }
    s->expressLeft = expressLeft;
    s->expressWins = expressWins;
    s->flowLeft = flowLeft;
    s->flowChain = flowChain;
    s->flowLast = flowLast;
    s->flowBest = flowBest;
    if (s->flowChain <= 0) {
        s->flowChain = 0;
        s->flowLeft = 0.0f;
        s->flowLast = -1;
    }
    s->fanfareLeft = 0.0f;
    s->fanfareKind = GMP_FANFARE_NONE;
    s->fanfareTitle[0] = 0;
    s->fanfareSub[0] = 0;
    s->shownRank = shownRank;
}

#endif


