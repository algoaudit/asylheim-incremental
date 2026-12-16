// gta_substance.h - Alkohol und Kippen (Chunk 1, Teil 2B).
// Reine Regeln in C++98 ohne Engine-Abhaengigkeit (Muster Combat/Bed/Mob):
// Pegel 0..100 mit Abbau 2,5/s, Stufen 0..4, Trink-/Rauch-/Kotz-Kanaele
// (Dauern hier, Fortschritt im Adapter), Blackout, Kater, Uebelkeit,
// Kettenrauchen mit Husten-/Finger-Regeln, Eigenbrand-Chance am Bett
// und Sucht-Folgen (10x Trinken/Rauchen je Spieltag). Der Adapter in
// main_ps2.cpp bzw. der Web-Block SUBSTANCE-LOGIK uebersetzt Ereignis-
// Flaggen in Geld, HP, Toasts, HUD und Save-Felder; diese Datei kennt
// weder Geld noch Positionen. Zufall: eigener LCG (seedbar, testbar,
// gleiches Raster wie bedRoll im Betten-Header).
#ifndef GTA_SUBSTANCE_H
#define GTA_SUBSTANCE_H

#include <stddef.h>
#include <string.h>

static const float kSubPegMax = 100.0f;
static const float kSubDecayPerSec = 2.5f;   // 100 -> 0 in 40 s
static const int kSubBierPeg = 18;
static const int kSubWodkaPeg = 45;
static const int kSubStockMax = 40;
static const int kSubPackSize = 20;
static const float kSubSmokeSek = 20.0f;
static const float kSubChainSek = 120.0f;
static const float kSubHangoverSek = 120.0f;
static const float kSubNauseaSek = 10.0f;
static const float kSubBierChanSek = 1.2f;
static const float kSubWodkaChanSek = 2.0f;
static const float kSubSmokeChanSek = 1.6f;
static const float kSubVomitChanSek = 2.5f;
static const float kSubDrinkCdSek = 0.8f;
static const float kSubBlackoutSek = 5.0f;
static const float kSubCoughSek = 25.0f;
// ASCII-Namen (PS2-Schrift); Web-Spiegel nutzt Umlaute.
static const char *kSubStageName[5] = {"NUECHTERN", "ANGEHEITERT",
                                      "BETRUNKEN", "STERNVOLLS", "FILMRISS"};

struct SubState {
    float alkPeg;      // 0..100
    float smokeT;      // Rest-Rauchzeit der laufenden Kippe (s)
    float hangoverT;   // Kater-Restzeit (s)
    float nauseaT;     // Uebelkeit nach Kotzen (s)
    float chainT;      // Restfenster des Ketten-Zaahler (s)
    float coughAcc;    // Husten-Ansammlung in der Kette (s)
    float vomitAcc;    // Minuten-Ansammlung ab Stufe 3 (s)
    float blackoutAcc; // Zeit bei Pegel >= 100 (s)
    float fatigueT;    // Kettenraucha-Erschoepfung (s)
    int alkToday;      // getrunkene Zuege heute
    int zigToday;      // gerauchte Kippen heute
    int zigStock;      // Kippen auf Vorrat 0..40
    int chain;         // Kippen im 120-s-Fenster
    int maxStage;      // hoechste Stufe seit Pegel 0 (Kater-Grundlage)
    int lastStage;     // Stufe vom letzten Tick (Wechsel-Erkennung)
    int blackoutDone;  // Blackout dieser Pegel-Spitze schon gemeldet
    unsigned int rng;
};

struct SubFlags {
    int stage;
    int stageChanged;
    int hangoverStarted;
    int blackoutReady;
    int vomitReady;
    int coughReady;
};

static float subClampf(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

static void subReset(SubState *s, unsigned int seed) {
    if (s == NULL) return;
    memset(s, 0, sizeof(*s));
    s->rng = seed != 0u ? seed : 0x2545F491u;
}

// Save-Staende klemmen (alte Staende -> 0, Ueberlauf -> Deckel).
static void subClampState(SubState *s) {
    if (s == NULL) return;
    s->alkPeg = subClampf(s->alkPeg, 0.0f, kSubPegMax);
    s->smokeT = subClampf(s->smokeT, 0.0f, kSubSmokeSek);
    s->hangoverT = subClampf(s->hangoverT, 0.0f, kSubHangoverSek);
    s->nauseaT = subClampf(s->nauseaT, 0.0f, kSubNauseaSek);
    s->chainT = subClampf(s->chainT, 0.0f, kSubChainSek);
    s->coughAcc = subClampf(s->coughAcc, 0.0f, kSubCoughSek);
    s->vomitAcc = subClampf(s->vomitAcc, 0.0f, 60.0f);
    s->blackoutAcc = subClampf(s->blackoutAcc, 0.0f, kSubBlackoutSek);
    s->fatigueT = subClampf(s->fatigueT, 0.0f, kSubChainSek);
    if (s->alkToday < 0) s->alkToday = 0;
    if (s->zigToday < 0) s->zigToday = 0;
    if (s->zigStock < 0) s->zigStock = 0;
    if (s->zigStock > kSubStockMax) s->zigStock = kSubStockMax;
    if (s->chain < 0) s->chain = 0;
    if (s->chain > 99) s->chain = 99;
    if (s->maxStage < 0) s->maxStage = 0;
    if (s->maxStage > 4) s->maxStage = 4;
    if (s->lastStage < 0) s->lastStage = 0;
    if (s->lastStage > 4) s->lastStage = 4;
    if (s->blackoutDone != 0 && s->blackoutDone != 1) s->blackoutDone = 0;
    if (s->rng == 0u) s->rng = 0x2545F491u;
}

static int subStageForPeg(float peg) {
    if (peg <= 0.0f) return 0;
    if (peg <= 30.0f) return 1;
    if (peg <= 65.0f) return 2;
    if (peg <= 89.0f) return 3;
    return 4;
}

static const char *subStageName(int stage) {
    if (stage < 0) stage = 0;
    if (stage > 4) stage = 4;
    return kSubStageName[stage];
}

static float subSwayFactor(int stage) {
    if (stage == 1) return 0.3f;
    if (stage == 2) return 0.8f;
    if (stage == 3) return 1.4f;
    if (stage == 4) return 1.4f;
    return 0.0f;
}

// Ziel-Konus-Faktor: ab Stufe 2 enger (x0,8 Winkel, Adapter rechnet cos).
static float subAimConeFactor(int stage) {
    return stage >= 2 ? 0.8f : 1.0f;
}

static float subStageChannelFactor(int stage) {
    if (stage == 1) return 0.95f;
    if (stage == 2) return 0.85f;
    if (stage >= 3) return 0.7f;
    return 1.0f;
}

// Kanaltempo: Alkohol-Stufe, Kater (x0,8) und Uebelkeit (x0,8) stapeln.
static float subChannelFactor(const SubState *s) {
    if (s == NULL) return 1.0f;
    float f = subStageChannelFactor(subStageForPeg(s->alkPeg));
    if (s->hangoverT > 0.0f) f *= 0.8f;
    if (s->nauseaT > 0.0f) f *= 0.8f;
    return f;
}

// Nahkampf-Mut: Alkohol oder Kippe, aber niemals gestapelt (MAX).
static float subMeleeFactor(const SubState *s) {
    if (s == NULL) return 1.0f;
    int st = subStageForPeg(s->alkPeg);
    float alc = 1.0f;
    if (st == 1) alc = 1.10f;
    else if (st == 2) alc = 1.15f;
    else if (st == 3) alc = 1.10f;
    float smoke = s->smokeT > 0.0f ? 1.10f : 1.0f;
    return alc > smoke ? alc : smoke;
}

static float subWhiffChance(int stage) {
    return stage == 3 ? 0.20f : 0.0f;
}

static int subRollPct(SubState *s) {
    if (s == NULL) return 0;
    s->rng = s->rng * 1664525u + 1013904223u;
    return (int)((s->rng >> 16) % 100u);
}

// Trinken beendet (Adapter-Kanalende). kind 1 = Bier, 2 = Wodka.
// Rueckgabe 1 genau beim 10. Zug des Tages (Sucht-Kandidat).
static int subDrink(SubState *s, int kind) {
    if (s == NULL) return 0;
    int add = kind == 2 ? kSubWodkaPeg : kSubBierPeg;
    s->alkPeg = subClampf(s->alkPeg + (float)add, 0.0f, kSubPegMax);
    s->alkToday++;
    int st = subStageForPeg(s->alkPeg);
    if (st > s->maxStage) s->maxStage = st;
    return s->alkToday == 10 ? 1 : 0;
}

// Kippe beendet. Rueckgabe -1 ohne Vorrat, 1 genau bei der 10. Kippe
// des Tages (Sucht-Kandidat), sonst 0.
static int subSmoke(SubState *s) {
    if (s == NULL || s->zigStock <= 0) return -1;
    s->zigStock--;
    s->zigToday++;
    s->smokeT = kSubSmokeSek;
    s->chain++;
    s->chainT = kSubChainSek;
    s->coughAcc = 0.0f;
    if (s->chain >= 8) s->fatigueT = kSubChainSek;
    return s->zigToday == 10 ? 1 : 0;
}

// Vorrat aufstocken (Schachtel oeffnen), Deckel 40. Rueckgabe: Zuwachs.
static int subAddStock(SubState *s, int n) {
    if (s == NULL || n <= 0) return 0;
    int before = s->zigStock;
    s->zigStock += n;
    if (s->zigStock > kSubStockMax) s->zigStock = kSubStockMax;
    if (s->zigStock < 0) s->zigStock = 0;
    return s->zigStock - before;
}

static void subApplyVomit(SubState *s) {
    if (s == NULL) return;
    s->alkPeg = subClampf(s->alkPeg - 8.0f, 0.0f, kSubPegMax);
    s->nauseaT = kSubNauseaSek;
}

// Nach dem Blackout: Pegel weg, Kater auf, Kippe aus.
static void subBlackoutWake(SubState *s) {
    if (s == NULL) return;
    s->alkPeg = 0.0f;
    s->hangoverT = kSubHangoverSek;
    s->nauseaT = 0.0f;
    s->smokeT = 0.0f;
    s->blackoutAcc = 0.0f;
    s->blackoutDone = 0;
    s->maxStage = 0;
    s->vomitAcc = 0.0f;
}

static int subEigenbrandPct(const SubState *s) {
    if (s == NULL || s->smokeT <= 0.0f) return 0;
    return subStageForPeg(s->alkPeg) >= 2 ? 50 : 25;
}

static void subNewDay(SubState *s) {
    if (s == NULL) return;
    s->alkToday = 0;
    s->zigToday = 0;
}

static void subTick(SubState *s, float dt, SubFlags *fl) {
    SubFlags local;
    if (fl == NULL) fl = &local;
    memset(fl, 0, sizeof(*fl));
    if (s == NULL || dt <= 0.0f) return;
    if (s->smokeT > 0.0f) { s->smokeT -= dt; if (s->smokeT < 0.0f) s->smokeT = 0.0f; }
    if (s->hangoverT > 0.0f) { s->hangoverT -= dt; if (s->hangoverT < 0.0f) s->hangoverT = 0.0f; }
    if (s->nauseaT > 0.0f) { s->nauseaT -= dt; if (s->nauseaT < 0.0f) s->nauseaT = 0.0f; }
    if (s->fatigueT > 0.0f) { s->fatigueT -= dt; if (s->fatigueT < 0.0f) s->fatigueT = 0.0f; }
    if (s->chainT > 0.0f) {
        s->chainT -= dt;
        if (s->chainT <= 0.0f) { s->chainT = 0.0f; s->chain = 0; s->coughAcc = 0.0f; }
    }
    if (s->alkPeg > 0.0f) {
        s->alkPeg -= kSubDecayPerSec * dt;
        if (s->alkPeg <= 0.0f) {
            s->alkPeg = 0.0f;
            if (s->maxStage >= 2) { s->hangoverT = kSubHangoverSek; fl->hangoverStarted = 1; }
            s->maxStage = 0;
        }
    }
    int stage = subStageForPeg(s->alkPeg);
    if (stage > s->maxStage && s->alkPeg > 0.0f) s->maxStage = stage;
    if (stage != s->lastStage) fl->stageChanged = 1;
    s->lastStage = stage;
    fl->stage = stage;
    // Blackout: Pegel am Deckel halten (Stufe 4). Der Abbau zieht den
    // Pegel sofort vom Deckel, also zaehlt die Stufe-4-Zeit; wer bei
    // 90+ nachtrinkt, bleibt im Filmriss und kippt nach 5 s um.
    if (stage >= 4) {
        if (!s->blackoutDone) {
            s->blackoutAcc += dt;
            if (s->blackoutAcc >= kSubBlackoutSek) { fl->blackoutReady = 1; s->blackoutDone = 1; }
        }
    } else {
        s->blackoutAcc = 0.0f;
        s->blackoutDone = 0;
    }
    if (stage >= 3) {
        s->vomitAcc += dt;
        if (s->vomitAcc >= 60.0f) {
            s->vomitAcc = 0.0f;
            int pct = stage >= 4 ? 60 : 30;
            if (subRollPct(s) < pct) fl->vomitReady = 1;
        }
    } else {
        s->vomitAcc = 0.0f;
    }
    if (s->chain >= 4 && s->chainT > 0.0f) {
        s->coughAcc += dt;
        if (s->coughAcc >= kSubCoughSek) { s->coughAcc = 0.0f; fl->coughReady = 1; }
    } else {
        s->coughAcc = 0.0f;
    }
}

// Selbsttest (deterministisch, Seed fest): Pegel-Raster, Stufengrenzen,
// Blackout-Schwelle, Kotz-/Eigenbrand-RNG-Gitter, Kater nur aus
// Stufe >= 2, Vorrat-Deckel, Kette/Husten, Save-Klemmung, 10er-Folge.
static void subSelfTest(int *pass, int *fail) {
    SubState s;
    SubFlags fl;
    int i, cnt;
#define SUB_CHECK(cond) do { if (cond) (*pass)++; else (*fail)++; } while (0)
    subReset(&s, 1u);
    SUB_CHECK(subDrink(&s, 1) == 0 && s.alkPeg == 18.0f);
    SUB_CHECK(subDrink(&s, 2) == 0 && s.alkPeg == 63.0f);
    SUB_CHECK(subDrink(&s, 2) == 0 && s.alkPeg == 100.0f);
    subTick(&s, 4.0f, &fl);
    SUB_CHECK(s.alkPeg == 90.0f);
    subTick(&s, 36.0f, &fl);
    SUB_CHECK(s.alkPeg == 0.0f && fl.hangoverStarted == 1 && s.hangoverT == kSubHangoverSek);
    subReset(&s, 1u);
    subDrink(&s, 1);
    subTick(&s, 8.0f, &fl);
    SUB_CHECK(s.alkPeg == 0.0f && fl.hangoverStarted == 0 && s.hangoverT == 0.0f);
    SUB_CHECK(subStageForPeg(0.0f) == 0 && subStageForPeg(1.0f) == 1);
    SUB_CHECK(subStageForPeg(30.0f) == 1 && subStageForPeg(31.0f) == 2);
    SUB_CHECK(subStageForPeg(65.0f) == 2 && subStageForPeg(66.0f) == 3);
    SUB_CHECK(subStageForPeg(89.0f) == 3 && subStageForPeg(90.0f) == 4);
    SUB_CHECK(subStageForPeg(100.0f) == 4);
    SUB_CHECK(subSwayFactor(0) == 0.0f && subSwayFactor(1) == 0.3f);
    SUB_CHECK(subSwayFactor(2) == 0.8f && subSwayFactor(3) == 1.4f);
    SUB_CHECK(subAimConeFactor(1) == 1.0f && subAimConeFactor(2) == 0.8f);
    SUB_CHECK(subWhiffChance(2) == 0.0f && subWhiffChance(3) == 0.2f);
    subReset(&s, 7u);
    s.alkPeg = 100.0f; s.maxStage = 4; s.lastStage = 4;
    for (i = 0; i < 4; i++) subTick(&s, 1.0f, &fl);
    SUB_CHECK(fl.blackoutReady == 0 && s.blackoutAcc == 4.0f);
    subTick(&s, 2.0f, &fl);
    SUB_CHECK(fl.blackoutReady == 0 && s.blackoutAcc == 0.0f);
    s.alkPeg = 100.0f;
    for (i = 0; i < 4; i++) subTick(&s, 1.0f, &fl);
    subDrink(&s, 2);
    subTick(&s, 1.0f, &fl);
    SUB_CHECK(fl.blackoutReady == 1);
    subTick(&s, 1.0f, &fl);
    SUB_CHECK(fl.blackoutReady == 0);
    subBlackoutWake(&s);
    SUB_CHECK(s.alkPeg == 0.0f && s.hangoverT == kSubHangoverSek && s.smokeT == 0.0f);
    subReset(&s, 12345u);
    cnt = 0;
    for (i = 0; i < 100; i++) if (subRollPct(&s) < 30) cnt++;
    SUB_CHECK(cnt == 30);
    subReset(&s, 777u);
    cnt = 0;
    for (i = 0; i < 200; i++) if (subRollPct(&s) < 25) cnt++;
    SUB_CHECK(cnt == 61);
    subReset(&s, 777u);
    SUB_CHECK(subEigenbrandPct(&s) == 0);
    s.smokeT = 5.0f; s.alkPeg = 10.0f;
    SUB_CHECK(subEigenbrandPct(&s) == 25);
    s.alkPeg = 40.0f;
    SUB_CHECK(subEigenbrandPct(&s) == 50);
    s.alkPeg = 0.0f;
    SUB_CHECK(subEigenbrandPct(&s) == 25);
    subReset(&s, 3u);
    SUB_CHECK(subAddStock(&s, 20) == 20 && s.zigStock == 20);
    SUB_CHECK(subAddStock(&s, 20) == 20 && s.zigStock == 40);
    SUB_CHECK(subAddStock(&s, 20) == 0 && s.zigStock == 40);
    SUB_CHECK(subSmoke(&s) == 0 && s.zigStock == 39 && s.smokeT == kSubSmokeSek);
    SUB_CHECK(s.chain == 1 && s.zigToday == 1);
    subSmoke(&s); subSmoke(&s);
    SUB_CHECK(subSmoke(&s) == 0 && s.chain == 4);
    subTick(&s, 25.0f, &fl);
    SUB_CHECK(fl.coughReady == 1);
    subTick(&s, 96.0f, &fl);
    SUB_CHECK(s.chain == 0);
    subReset(&s, 5u);
    s.zigStock = 40;
    for (i = 0; i < 8; i++) subSmoke(&s);
    SUB_CHECK(s.chain == 8 && s.fatigueT == kSubChainSek);
    SUB_CHECK(subMeleeFactor(&s) == 1.10f);
    s.alkPeg = 50.0f;
    SUB_CHECK(subMeleeFactor(&s) == 1.15f);
    s.smokeT = 0.0f;
    SUB_CHECK(subMeleeFactor(&s) == 1.15f);
    subReset(&s, 9u);
    s.alkPeg = 150.0f; s.zigStock = 99; s.smokeT = -3.0f; s.hangoverT = 999.0f;
    s.chain = -2; s.alkToday = -1;
    subClampState(&s);
    SUB_CHECK(s.alkPeg == 100.0f && s.zigStock == 40 && s.smokeT == 0.0f);
    SUB_CHECK(s.hangoverT == kSubHangoverSek && s.chain == 0 && s.alkToday == 0);
    subReset(&s, 11u);
    for (i = 0; i < 9; i++) SUB_CHECK(subDrink(&s, 1) == 0);
    SUB_CHECK(subDrink(&s, 1) == 1 && s.alkToday == 10);
    subNewDay(&s);
    SUB_CHECK(s.alkToday == 0 && s.zigToday == 0);
    subReset(&s, 13u);
    s.zigStock = 40;
    for (i = 0; i < 9; i++) SUB_CHECK(subSmoke(&s) == 0);
    SUB_CHECK(subSmoke(&s) == 1 && s.zigToday == 10);
    subReset(&s, 17u);
    s.alkPeg = 80.0f; s.maxStage = 3; s.lastStage = 3;
    subApplyVomit(&s);
    SUB_CHECK(s.alkPeg == 72.0f && s.nauseaT == kSubNauseaSek);
    SUB_CHECK(subChannelFactor(&s) > 0.55f && subChannelFactor(&s) < 0.57f);
    subReset(&s, 19u);
    SUB_CHECK(subSmoke(&s) == -1);
#undef SUB_CHECK
}

#endif // GTA_SUBSTANCE_H
