// gta_heim_expansion.h - 4 Heim-Ausbaustufen fuer das Asylheim:
// Solardach auf der Halle, Sprachkurs- und Integrationsraum,
// Gemeinschaftsgarten am Hof und Wallbox-Ladestation am Parkplatz.
// Reine Regeln in C++98 ohne Zusatz-Geometrie: Kauf gegen volle Kasse,
// 4-Bit-Maske fuer den Checkpoint, Passiv-EUR je Minute, Steuer-Faktor
// fuer die Wochenabgabe, Faktor fuer den Bedarfs-Verfall, Ruf-Takt des
// Sprachkurses und Nachtank der Wallbox. Die Anbindung an Geld, Ruf,
// Tankstand und HUD macht main_ps2.cpp ueber die HOOK-Stellen; diese
// Datei haelt nur Maske, Kosten und Zaehler und kennt sonst nichts aus
// dem Spielstand. Kauf-Klang ist SFX_UPGRADE (Aufrufer in main_ps2.cpp).
#ifndef GTA_HEIM_EXPANSION_H
#define GTA_HEIM_EXPANSION_H

#include <stddef.h>

enum HeimExpIdx {
    EXP_SOLARDACH = 0,
    EXP_SPRACHKURS = 1,
    EXP_GARTEN = 2,
    EXP_WALLBOX = 3,
    HEIM_EXP_COUNT = 4
};

static const char *kHeimExpName[HEIM_EXP_COUNT] = {
    "SOLARDACH", "SPRACHKURSRAUM", "GEMEINSCHAFTSGARTEN", "WALLBOX"};
static const char *kHeimExpInfo[HEIM_EXP_COUNT] = {
    "-25% STEUERN +8 EUR/MIN",
    "+10 EUR/MIN +1 RUF JE 60S BIS 85",
    "BEDARF -30% VERFALL +6 EUR/MIN",
    "BULLI TANKT AM HOF +5 EUR/MIN"};
static const int kHeimExpCost[HEIM_EXP_COUNT] = {450, 650, 520, 780};
static const int kHeimExpPassive[HEIM_EXP_COUNT] = {8, 10, 6, 5};

static const float kHeimExpTaxMitSolar = 0.75f;
static const float kHeimExpTaxOhne = 1.0f;
static const float kHeimExpNeedMitGarten = 0.70f;
static const float kHeimExpNeedOhne = 1.0f;
static const int kHeimExpRufZiel = 85;
static const float kHeimExpRufSek = 60.0f;
static const float kHeimExpTankSek = 10.0f;
static const float kHeimExpTankPlus = 8.0f;

// Live-Stand: Maske (Bit i gesetzt = Ausbau i gebaut) plus die drei
// Dauerlauf-Zaehler. main_ps2.cpp speichert nur die Maske im Checkpoint.
static unsigned int heimExpMask = 0;
static float heimExpPassiveAcc = 0.0f;
static float heimExpRufT = 0.0f;
static float heimExpTankT = 0.0f;
static int pauseHeimSel = 0;

// Maske auf die 4 Ausbau-Bits klemmen (Laden fremder/alte Staende):
static unsigned int heimExpMaskClean(unsigned int mask) {
    return mask & 0xFu;
}

static int heimExpHas(unsigned int mask, int idx) {
    if (idx < 0 || idx >= HEIM_EXP_COUNT) return 0;
    return (mask & (1u << idx)) != 0u;
}

static int heimExpCount(unsigned int mask) {
    int c = 0;
    for (int i = 0; i < HEIM_EXP_COUNT; i++)
        if (heimExpHas(mask, i)) c++;
    return c;
}

static int heimExpCostFor(int idx) {
    if (idx < 0 || idx >= HEIM_EXP_COUNT) return 0;
    return kHeimExpCost[idx];
}

static int heimExpPassivePerMin(unsigned int mask) {
    int s = 0;
    for (int i = 0; i < HEIM_EXP_COUNT; i++)
        if (heimExpHas(mask, i)) s += kHeimExpPassive[i];
    return s;
}

static float heimExpTaxFactor(unsigned int mask) {
    return heimExpHas(mask, EXP_SOLARDACH) ? kHeimExpTaxMitSolar
                                           : kHeimExpTaxOhne;
}

static float heimExpNeedFactor(unsigned int mask) {
    return heimExpHas(mask, EXP_GARTEN) ? kHeimExpNeedMitGarten
                                        : kHeimExpNeedOhne;
}

// Wochenabgabe (Steuer-Busse aus der Pruefung) mit Ausbau-Faktor,
// ganzzahlig nach unten. Ohne Solardach bleibt der Betrag gleich.
static int heimExpTaxFine(int fineEur, unsigned int mask) {
    if (fineEur <= 0) return 0;
    return (int)((float)fineEur * heimExpTaxFactor(mask));
}

// Kaufversuch gegen volle Kasse (kein Kredit wie bei den Upgrades):
// 1 = gebaut (Kosten von *geld abgezogen, *mask gesetzt),
// 0 = Ausbau schon da, -1 = Geld reicht nicht, -2 = ungueltige Eingabe.
// Bei jedem Fehlschlag bleiben Maske und Geld unveraendert.
static int heimExpTryBuy(unsigned int *mask, int *geld, int idx) {
    if (mask == NULL || geld == NULL) return -2;
    if (idx < 0 || idx >= HEIM_EXP_COUNT) return -2;
    unsigned int bit = 1u << idx;
    if ((*mask & bit) != 0u) return 0;
    int cost = kHeimExpCost[idx];
    if (*geld < cost) return -1;
    *geld -= cost;
    *mask |= bit;
    return 1;
}

// Passiv-Schub: gibt ganze EUR zurueck, Bruchteile bleiben in *acc.
// Ohne Ausbau ist die Rate 0 und der Zaehler bleibt auf 0.
static int heimExpPassiveTick(unsigned int mask, float dt, float *acc) {
    if (acc == NULL || dt <= 0.0f) return 0;
    int rate = heimExpPassivePerMin(mask);
    if (rate <= 0) {
        *acc = 0.0f;
        return 0;
    }
    *acc += (float)rate * dt / 60.0f;
    int whole = (int)(*acc);
    if (whole > 0) *acc -= (float)whole;
    return whole;
}

// Sprachkurs: +1 Ruf je 60 s, hoechstens bis Ruf 85. Ohne Ausbau laeuft
// der Zaehler nicht (Zaehler 0, Ruf unveraendert). Rueckgabe: neuer Ruf.
static int heimExpRufTick(unsigned int mask, int rufVal, float dt,
                          float *timer) {
    if (timer == NULL) return rufVal;
    if (!heimExpHas(mask, EXP_SPRACHKURS)) {
        *timer = 0.0f;
        return rufVal;
    }
    if (dt <= 0.0f) return rufVal;
    *timer += dt;
    while (*timer >= kHeimExpRufSek) {
        *timer -= kHeimExpRufSek;
        if (rufVal < kHeimExpRufZiel) rufVal++;
    }
    if (rufVal > 100) rufVal = 100;
    if (rufVal < 0) rufVal = 0;
    return rufVal;
}

// Wallbox: der am Hof geparkte Bulli tankt kostenlos +8% je 10 s,
// hoechstens 100. parked=1 nur bei Stillstand am Hof-Parkpunkt; sonst
// kein Schub und der Zaehler beginnt neu. Rueckgabe: neuer Tankstand.
static float heimExpTankTick(unsigned int mask, float tank, float dt,
                             int parked, float *timer, float tankMax = 100.0f) {
    if (timer == NULL) return tank;
    if (!heimExpHas(mask, EXP_WALLBOX) || !parked) {
        *timer = 0.0f;
        return tank;
    }
    if (dt <= 0.0f) return tank;
    *timer += dt;
    while (*timer >= kHeimExpTankSek) {
        *timer -= kHeimExpTankSek;
        tank += kHeimExpTankPlus;
    }
    if (tank > tankMax) tank = tankMax;
    if (tank < 0.0f) tank = 0.0f;
    return tank;
}

// Hof-Parkpunkt des Bullis ist sein Startstand. Geparkt am Hof heisst:
// kein Fahrer unterwegs und Abstand waehrend 6 m um den Parkpunkt.
static int heimExpParkedAtHome(float bulliX, float bulliY, int driving) {
    float dx = bulliX - (-6.5f);
    float dy = bulliY - (-15.5f);
    if (driving) return 0;
    return (dx * dx + dy * dy) < 36.0f ? 1 : 0;
}

// Zaehler nach dem Laden zuruecksetzen (kein Schub aus alter Zeit):
static void heimExpResetCounter(void) {
    heimExpPassiveAcc = 0.0f;
    heimExpRufT = 0.0f;
    heimExpTankT = 0.0f;
}

#endif // GTA_HEIM_EXPANSION_H
