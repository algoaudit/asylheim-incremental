// gta_menu_grants.h - Hauptmenue-Erweiterung (Y-Achse), Mixer-
// Lautstaerken als Festkomma-Gain (0..256), Landkreis-Foerder-
// programme und Tagesbilanz. Wird in main_ps2.cpp vor drawMainMenu
// eingebunden; fruehere Stellen (Audio-Faden, Eingabe, Checkpoint)
// rufen die Vorwaerts-Deklarationen oben bei den Menue-Globals.
//
// Foerderstufen aus dem Ruf: Stufe 1 ab 20 (Grundfoerderung:
// Wochengeld-Basis +15 %), Stufe 2 ab 50 (Integrations-Siegel:
// Steuerbusse -20 %), Stufe 3 ab 80 (Musterheim: Gesamteinkommen
// x1,25). Ganzzahl-Mathe je Stufe mit Abrundung, Reihenfolge:
// Basis-Bonus, dann Prestige-Multiplikator, Busse separat mild.
//
// Tagesbilanz: Einnahmen = gutgeschriebene Betraege (addGeld-Haken),
// Ausgaben = Kassenabfluss des Tages (Startbestand + Einnahmen -
// Endbestand, da Kaufstellen direkt abbuchen), Netto = Differenz,
// Ruf-Aenderung und Foerderstufe als Snapshot beim Tageswechsel.
#ifndef GTA_MENU_GRANTS_H
#define GTA_MENU_GRANTS_H

static const int kMgGrantRuf1 = 20;
static const int kMgGrantRuf2 = 50;
static const int kMgGrantRuf3 = 80;
static const int kMgGrantPct1 = 15;  // Stufe 1: +15 % Wochengeld-Basis
static const int kMgGrantPct2 = 20;  // Stufe 2: -20 % Steuerbusse
static const char *kMgGrantName[4] = {"KEINE FOERDERUNG",
                                      "GRUNDFOERDERUNG +15%",
                                      "INTEGRATIONS-SIEGEL -20% STEUER",
                                      "MUSTERHEIM x1.25"};

static int mgInvertY = 0;        // 0 = normal, 1 = Y-Achse invertiert
static int mgGrantStufe = 0;     // aktuelle Foerderstufe 0..3
static int mgLedgerIncome = 0;   // Einnahmen heute (gutgeschrieben)
static int mgLedgerStartGeld = 0;
static int mgLedgerStartRuf = 0;
static int mgLedgerDay = 1;
static int mgLedgerRufDelta = 0;
static int mgLedgerExpense = 0;
static int mgLedgerNet = 0;
static int mgLedgerShownDay = 0;
static int mgLedgerShownRuf = 0;
static int mgLedgerShownStufe = 0;
static int mgLedgerOpen = 0;
static float mgLedgerTtl = 0.0f;

// ---- Lautstaerke: Prozent 0..100 als Festkomma-Gain 0..256 -------
// sample * gain256 >> 8 trifft bei 100 % exakt das Original; der
// Hoechstbetrag |32767 * 256| bleibt weit unter der int32-Grenze,
// der Mischer klemmt danach wie bisher auf +-32000.
static int mgClampVolFuer(int vol) {
    if (vol < 0) return 0;
    if (vol > 100) return 100;
    return vol;
}
static int mgGain256Fuer(int vol) {
    return mgClampVolFuer(vol) * 256 / 100;
}
static int mgMusicGain256(void) { return mgGain256Fuer(optVolMusic); }
static int mgSfxGain256(void) { return mgGain256Fuer(optVolSfx); }

// ---- Y-Achse ------------------------------------------------------
static int mgInvertSignFuer(int invertY) { return invertY ? -1 : 1; }
static int mgInvertSign(void) { return mgInvertSignFuer(mgInvertY); }
static void mgToggleInvertY(void) {
    mgInvertY = mgInvertY ? 0 : 1;
    printf("mainmenu option yaxis=%s\n", mgInvertY ? "invert" : "normal");
    fflush(stdout);
}

// ---- Foerderstufen (rein, mit Stufen-Parameter fuer den Test) ----
static int mgGrantStufeFuer(int rufVal) {
    int r = rufVal;
    if (r < 0) r = 0;
    if (r > 100) r = 100;
    if (r >= kMgGrantRuf3) return 3;
    if (r >= kMgGrantRuf2) return 2;
    if (r >= kMgGrantRuf1) return 1;
    return 0;
}
static int mgGrantWeeklyBaseFuer(int base, int stufe) {
    if (base <= 0) return 0;
    if (stufe >= 1) return base + base * kMgGrantPct1 / 100;
    return base;
}
static int mgGrantPrestigeMulFuer(int amt, int stufe) {
    if (amt > 0 && stufe >= 3) return amt * 125 / 100;
    return amt;
}
static int mgGrantFineAfterFuer(int fine, int stufe) {
    if (fine > 0 && stufe >= 2) return fine - fine * kMgGrantPct2 / 100;
    return fine;
}
static int mgGrantWeeklyBase(int base) {
    return mgGrantWeeklyBaseFuer(base, mgGrantStufe);
}
static int mgGrantPrestigeMul(int amt) {
    return mgGrantPrestigeMulFuer(amt, mgGrantStufe);
}
static int mgGrantFineAfter(int fine) {
    return mgGrantFineAfterFuer(fine, mgGrantStufe);
}

// ---- Tagesbilanz --------------------------------------------------
static int mgLedgerNetFuer(int income, int expense) {
    return income - expense;
}
static void mgLedgerAddIncome(int credited) {
    if (credited > 0) mgLedgerIncome += credited;
}
static void mgLedgerResetTag(int startGeld, int startRuf, int day) {
    mgLedgerIncome = 0;
    mgLedgerStartGeld = startGeld;
    mgLedgerStartRuf = startRuf;
    mgLedgerDay = day;
}
// Tageswechsel: Snapshot anzeigen, Stufe aus dem neuen Ruf ziehen,
// Zaehler fuer den folgenden Tag neu starten.
static void mgDayClose(void) {
    int expense = mgLedgerStartGeld + mgLedgerIncome - geld;
    if (expense < 0) expense = 0;
    mgGrantStufe = mgGrantStufeFuer(ruf);
    mgLedgerExpense = expense;
    mgLedgerNet = mgLedgerNetFuer(mgLedgerIncome, expense);
    mgLedgerRufDelta = ruf - mgLedgerStartRuf;
    mgLedgerShownDay = mgLedgerDay;
    mgLedgerShownRuf = ruf;
    mgLedgerShownStufe = mgGrantStufe;
    mgLedgerOpen = 1;
    mgLedgerTtl = 8.0f;
    printf("ledger close day=%d income=%d expense=%d net=%d ruf_delta=%d grant=%d\n",
           mgLedgerShownDay, mgLedgerIncome, expense, mgLedgerNet,
           mgLedgerRufDelta, mgGrantStufe);
    fflush(stdout);
    mgLedgerResetTag(geld, ruf, dayNumber);
}
static void mgLedgerUpdate(unsigned int pressed, float dt) {
    if (!mgLedgerOpen) return;
    mgLedgerTtl -= dt;
    if (pressed != 0 || mgLedgerTtl <= 0.0f) mgLedgerOpen = 0;
}

// ---- Menue-Kamera: langsamer Orbit um den Spieler -----------------
static int mgMenuOrbitEye(float eye[3], float tgt[3]) {
    float yaw = playerYaw + sinf(gameClock * 0.12f) * 0.55f;
    float dist = 4.0f;
    eye[0] = playerX - cosf(yaw) * dist;
    eye[1] = playerY - sinf(yaw) * dist;
    eye[2] = 2.3f;
    tgt[0] = playerX;
    tgt[1] = playerY;
    tgt[2] = 1.25f;
    return 1;
}

// ---- Tagesbilanz-Overlay (HUD, nach dem Menue-Zweig) --------------
static void mgDrawLedger(qword_t **q) {
    if (!mgLedgerOpen) return;
    float px = 120.0f, py = 62.0f, pw = 400.0f, ph = 164.0f;
    emitScreenQuadA(q, 0.0f, 0.0f, 640.0f, 448.0f, 6, 8, 14, 110);
    emitGlassPanel(q, px, py, pw, ph, 255, 210, 90);
    emitScreenQuadA(q, px, py, pw, 6.0f, 205, 45, 50, 255);
    char buf[80];
    snprintf(buf, sizeof(buf), "TAGESBILANZ TAG %d", mgLedgerShownDay);
    drawUiTextCentered(q, 320.0f, py + 16.0f, buf, 255, 210, 90, 1.5f);
    snprintf(buf, sizeof(buf), "EINNAHMEN +%d EUR", mgLedgerIncome);
    drawUiText(q, px + 36.0f, py + 52.0f, buf, 150, 230, 150, 1.15f);
    snprintf(buf, sizeof(buf), "AUSGABEN -%d EUR", mgLedgerExpense);
    drawUiText(q, px + 36.0f, py + 74.0f, buf, 235, 150, 130, 1.15f);
    snprintf(buf, sizeof(buf), "NETTO %d EUR", mgLedgerNet);
    drawUiText(q, px + 36.0f, py + 96.0f, buf, 255, 230, 160, 1.3f);
    snprintf(buf, sizeof(buf), "RUF %d (%+d)", mgLedgerShownRuf, mgLedgerRufDelta);
    drawUiText(q, px + 36.0f, py + 118.0f, buf, 170, 230, 255, 1.1f);
    snprintf(buf, sizeof(buf), "FOERDERUNG: %s",
             kMgGrantName[mgLedgerShownStufe]);
    drawUiText(q, px + 36.0f, py + 138.0f, buf, 235, 238, 242, 1.0f);
    drawUiTextCentered(q, 320.0f, py + ph - 22.0f,
                       "TASTE = WEITER", 150, 165, 180, 0.85f);
}

// ---- Checkpoint (Felder in CheckpointState) -----------------------
static void mgPersistSave(void) {
    checkpoint.optInvertY = mgInvertY;
    checkpoint.grantStufe = mgGrantStufe;
    checkpoint.ledgerIncome = mgLedgerIncome;
    checkpoint.ledgerExpense = mgLedgerExpense;
    checkpoint.ledgerRufDelta = mgLedgerRufDelta;
    checkpoint.ledgerDay = mgLedgerDay;
    checkpoint.ledgerStartGeld = mgLedgerStartGeld;
    checkpoint.ledgerStartRuf = mgLedgerStartRuf;
}
static void mgPersistLoad(void) {
    mgInvertY = 0;
    mgGrantStufe = mgGrantStufeFuer(ruf);
    mgLedgerIncome = 0;
    mgLedgerExpense = 0;
    mgLedgerRufDelta = 0;
    mgLedgerDay = dayNumber;
    mgLedgerStartGeld = geld;
    mgLedgerStartRuf = ruf;
    mgLedgerOpen = 0;
    if (checkpoint.optMagic == OPT_MAGIC) {
        mgInvertY = checkpoint.optInvertY ? 1 : 0;
        mgGrantStufe = checkpoint.grantStufe;
        if (mgGrantStufe < 0) mgGrantStufe = 0;
        if (mgGrantStufe > 3) mgGrantStufe = 3;
        mgLedgerIncome = checkpoint.ledgerIncome > 0
            ? checkpoint.ledgerIncome : 0;
        mgLedgerExpense = checkpoint.ledgerExpense > 0
            ? checkpoint.ledgerExpense : 0;
        mgLedgerRufDelta = checkpoint.ledgerRufDelta;
        mgLedgerDay = checkpoint.ledgerDay > 0
            ? checkpoint.ledgerDay : dayNumber;
        mgLedgerStartGeld = checkpoint.ledgerStartGeld;
        mgLedgerStartRuf = checkpoint.ledgerStartRuf;
    }
}

// ---- Boots-Selbsttest: Gains, Foerdermathe, Ledger, Y-Achse -------
static int mgRunChecks(void) {
    int ok = 0;
    ok += (mgGain256Fuer(0) == 0 && mgGain256Fuer(100) == 256
           && mgGain256Fuer(50) == 128) ? 1 : 0;
    ok += (mgGain256Fuer(-5) == 0 && mgGain256Fuer(150) == 256) ? 1 : 0;
    ok += (mgGrantStufeFuer(0) == 0 && mgGrantStufeFuer(20) == 1
           && mgGrantStufeFuer(50) == 2
           && mgGrantStufeFuer(80) == 3) ? 1 : 0;
    ok += (mgGrantWeeklyBaseFuer(200, 1) == 230
           && mgGrantWeeklyBaseFuer(200, 0) == 200) ? 1 : 0;
    ok += (mgGrantFineAfterFuer(20, 2) == 16
           && mgGrantFineAfterFuer(10, 2) == 8
           && mgGrantFineAfterFuer(20, 1) == 20) ? 1 : 0;
    ok += (mgGrantPrestigeMulFuer(200, 3) == 250
           && mgGrantPrestigeMulFuer(200, 2) == 200) ? 1 : 0;
    int combined = mgGrantPrestigeMulFuer(
        mgGrantWeeklyBaseFuer(200, 3), 3);
    ok += (combined == 287
           && mgLedgerNetFuer(300, 120) == 180) ? 1 : 0;
    ok += (mgInvertSignFuer(0) == 1 && mgInvertSignFuer(1) == -1) ? 1 : 0;
    printf("weapons_menu_grants_checks gain_music=%d gain_sfx=%d "
           "grant_base=%d grant_fine=%d grant_mul=%d combined=%d "
           "ledger_net=%d invert_sign=%d knife_tris=%d bat_tris=%d "
           "pistol_tris=%d ok=%d/8\n",
           mgMusicGain256(), mgSfxGain256(),
           mgGrantWeeklyBaseFuer(200, 1), mgGrantFineAfterFuer(20, 2),
           mgGrantPrestigeMulFuer(200, 3), combined,
           mgLedgerNetFuer(300, 120), mgInvertSign(),
           wvmKnifeTris(), wvmBatTris(), wvmPistolTris(), ok);
    fflush(stdout);
    return ok;
}

#endif // GTA_MENU_GRANTS_H
