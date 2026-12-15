#!/usr/bin/env python3
"""PS2-Polish-Welle auf dem 733fd4e-Stand (WT-68): 5 Header ankerbasiert
in main_ps2.cpp verdrahten. Fortsetzung von WT-57 (apply_ps2_polish_wave.py
auf ac6ff44) mit vier an 733fd4e angepassten Ankern:

  INC-LAYOUT   gta_far_render.h steht 733 ohne Kommentarzeile vor
               gta_perf_occluder.h; das Raster kommt dazwischen.
  STATS-TICK   733 meldet dazwischen gtaRoadsideCrossUpdate(gameClock);
               die Zeile bleibt unveraendert erhalten.
  PAUSE-R3KEY  733 hat in der Pause zuerst die 1:1-Weltkarte
               (gta_world_map_1to1.h, wm1*): SELECT oeffnet sie weiter
               (gtaMapToggleState + wm1Init/wm1CenterCursorOnPlayer),
               R1 darin bleibt wm1ToggleZoom; goPauseKey(R3) steht
               davor, der Tab-Wechsel L1/R1 (gtaStatsPrevTab/NextTab
               ueber UEBERSICHT/INVENTAR/STATISTIK) laeuft weiterhin
               nur bei geschlossener Karte (!gtaMapIsOpen).
  PAUSE-TABCOMMENT  Der 733-Kommentar am Tab-Wechsel nennt noch den
               alten 2-Tab-Stand; er wird auf 3 Tabs + 1:1-Karte
               aktualisiert (nur Kommentar, kein Code).

Module (Header liegen 1:1 neben main_ps2.cpp):
  gta_stats_codex.h       Pause-Tab 2 STATISTIK + Karriere-Zaehler (WT-24)
  gta_pause_layout.h      3-Tab-Pause-Raster 640x448 (WT-51, Header-only)
  gta_npc_reactions.h     Regen-Eile, Hupen-Schreck, Ruf-Welle, Pip (WT-29)
  gta_difficulty_mode.h   ENTSPANNT/STANDARD/HERAUSFORDERUNG (WT-31)
  gta_onboarding_help.h   Erster-Tag-Checkliste + R3-Steuerung (WT-32)

Jeder Patch ist ein exakter Textanker (alt -> neu). Geprueft wird je
Patch: neuer Text genau einmal vorhanden = schon angewendet (SKIP,
idempotent); alter Anker genau einmal = APPLY; sonst FAIL (fehlt oder
mehrdeutig) und die Datei bleibt unveraendert. Zeilenenden (LF/CRLF)
der Zieldatei werden erkannt und erhalten.

3-Tab-Koordination: Tab-Zaehler/-Namen kommen aus gta_stats_codex.h
(STATUS/INVENTAR/STATISTIK, gtaStatsPrevTab/NextTab), die Tab-Anzahl
wird zusaetzlich ans Raster PAUSE_LAYOUT_TAB_COUNT (ebenfalls 3) aus
gta_pause_layout.h angeglichen; die Kopfzeile laeuft ueber die
62-Zeichen-Rasterpruefung pauseLayoutTextFits. Das Raster selbst
(15 Zeilenhoehe 108..364) kann den Bestand-Tab-0-Inhalt (Essence-App,
Missionen-Raster, Ausbau) nicht ohne Kuerzung aufnehmen, deshalb
rendert pauseRenderFrame hier bewusst NICHT ueber das Bestandspanel:
Host-Adapter (plDrawPauseFrame) sind eingebunden und bereit, das
Panel bleibt die gepruefte Glas-Karte. R3-Overlay (Onboarding) und
MODUS-Zeile (Difficulty) sitzen im Panel wie in ihren QS-Staenden.

Aufruf:
  python3 apply_ps2_polish_on_733.py [--dry-run] [--target main_ps2.cpp]
Ohne --dry-run wird die Zieldatei geschrieben (Backup: <datei>.pre-polish).
Exit: 0 = alles angewendet/uebersprungen, 2 = Anker/Header-Fehler.
"""
import argparse
import difflib
import sys
from pathlib import Path

HEADERS = [
    "gta_stats_codex.h",
    "gta_pause_layout.h",
    "gta_npc_reactions.h",
    "gta_difficulty_mode.h",
    "gta_onboarding_help.h",
]

# (id, alt, neu) -- alt/neu mit \n; wird ans Zeilenende der Datei angepasst.
PATCHES = [
    # --- Includes ------------------------------------------------------
    ("INC-NPC",
     '#include "village_data.h" // Dorfwelt Hesepe: Gebaeudetabelle (village.json)\n'
     '#include "gta_world_map.h" // GTA-WORLD-MAP HOOK: Pause-Weltkarte Bramsche-Hesepe',
     '#include "village_data.h" // Dorfwelt Hesepe: Gebaeudetabelle (village.json)\n'
     '#include "gta_npc_reactions.h" // GTA-NPC-REACTIONS HOOK: NPC-Reaktionen (reine Logik)\n'
     '#include "gta_world_map.h" // GTA-WORLD-MAP HOOK: Pause-Weltkarte Bramsche-Hesepe'),
    ("INC-STATS",
     '#include "font_embedded.h" // Anti-Aliased-Schrift 256x128, proportional (tools/gen_ps2_font.py)',
     '#include "font_embedded.h" // Anti-Aliased-Schrift 256x128, proportional (tools/gen_ps2_font.py)\n'
     '#include "gta_stats_codex.h" // GTA-STATS-CODEX HOOK: Karriere-Statistik Pause-Tab 3 (C++98-Modul)'),
    ("INC-DIFF",
     '#include "gta_memcard_save.h" // GTA-MEMCARD-SAVE HOOK: MC0-Spielstand (ASYL v2) + RAM-Rueckfall',
     '#include "gta_memcard_save.h" // GTA-MEMCARD-SAVE HOOK: MC0-Spielstand (ASYL v2) + RAM-Rueckfall\n'
     '#include "gta_difficulty_mode.h" // GTA-DIFFICULTY HOOK: Spielmodi ENTSPANNT/STANDARD/HERAUSFORDERUNG (reine Multiplikatoren)'),
    ("INC-LAYOUT",  # WT-68: 733 fuehrt Far-Render ohne Kommentar vor Occluder
     '#include "gta_far_render.h"\n'
     '#include "gta_perf_occluder.h" // GTA-OCCLUDER HOOK // GTA-FAR-RENDER HOOK: Spatial-Grid 36x36, 3-Stufen-LOD, 450m Sicht + Budget-Waechter',
     '#include "gta_far_render.h"\n'
     '#include "gta_pause_layout.h" // GTA-PAUSE-LAYOUT HOOK: 3-Tab-Pause-Raster 640x448 (Safe-Area, Konstanten/Frame-Helfer)\n'
     '#include "gta_perf_occluder.h" // GTA-OCCLUDER HOOK // GTA-FAR-RENDER HOOK: Spatial-Grid 36x36, 3-Stufen-LOD, 450m Sicht + Budget-Waechter'),
    ("INC-ONBOARD-HOST",
     '#include "gta_menu_grants.h" // Y-Achse, Mixer-Gains, Foerderprogramme, Tagesbilanz',
     '#include "gta_menu_grants.h" // Y-Achse, Mixer-Gains, Foerderprogramme, Tagesbilanz\n'
     '#define GTA_ONBOARDING_HOST 1 // GTA-ONBOARDING HOOK: Host-Anbindung aktiv\n'
     '#include "gta_onboarding_help.h" // GTA-ONBOARDING HOOK: Erster-Tag-Checkliste + Steuerung (R3)\n'
     '#undef GTA_ONBOARDING_HOST'),
    # --- CheckpointState ----------------------------------------------
    ("STRUCT-STATS",
     '    bool invTaken[8];\n'
     '    GmpSave gmp; // GTA-MINIGAMES-POLISH HOOK: Express/Flow-Stand',
     '    bool invTaken[8];\n'
     '    int gtaStats[GTA_STATS_FIELDS]; // GTA-STATS-CODEX HOOK: Karriere-Stand (Packformat im Header)\n'
     '    int gtaStatsMagic;              // GTA-STATS-CODEX HOOK: 0 im alten Stand = keine Karriere-Zeile\n'
     '    GmpSave gmp; // GTA-MINIGAMES-POLISH HOOK: Express/Flow-Stand'),
    ("STRUCT-DIFF-ONBOARD",
     '    GmpSave gmp; // GTA-MINIGAMES-POLISH HOOK: Express/Flow-Stand\n'
     '    unsigned int heimExpMask; // GTA-HEIM-EXPANSION HOOK: 4-Bit-Maske',
     '    GmpSave gmp; // GTA-MINIGAMES-POLISH HOOK: Express/Flow-Stand\n'
     '    int diffMode; // GTA-DIFFICULTY HOOK: Spielmodus 0..2 (alt = 1 STANDARD)\n'
     '    int onboardMask; // GTA-ONBOARDING HOOK: Erster-Tag-Checkliste (5 Bit)\n'
     '    unsigned int heimExpMask; // GTA-HEIM-EXPANSION HOOK: 4-Bit-Maske'),
    # --- Vorwaerts-Deklarationen ---------------------------------------
    ("FWD-DIFF",
     'static void mgLedgerAddIncome(int credited);\n'
     'static void mgLedgerUpdate(unsigned int pressed, float dt);',
     'static void mgLedgerAddIncome(int credited);\n'
     'static void mgLedgerResetTag(int startGeld, int startRuf, int day); // GTA-DIFFICULTY HOOK fwd\n'
     'static void mgLedgerUpdate(unsigned int pressed, float dt);'),
    ("FWD-ONBOARD",
     'static int wvmRunChecks(void);\n'
     'enum { OPT_MAGIC = 0x4D454E55 }; // "MENU"',
     'static int wvmRunChecks(void);\n'
     '// ---- gta_onboarding_help.h (unten eingebunden): Vorwaerts-\n'
     '// Deklarationen fuer Checkpoint, Schritt-Ereignisse, Pause und HUD.\n'
     'static void goPersistSave(void);   // GTA-ONBOARDING HOOK fwd\n'
     'static void goPersistLoad(void);   // GTA-ONBOARDING HOOK fwd\n'
     'static void goCompleteStep(int step); // GTA-ONBOARDING HOOK fwd\n'
     'static void goTick(float dt);      // GTA-ONBOARDING HOOK fwd\n'
     'static void goPauseKey(int r3Pressed); // GTA-ONBOARDING HOOK fwd\n'
     'static void goControlsClose(void); // GTA-ONBOARDING HOOK fwd\n'
     'enum { OPT_MAGIC = 0x4D454E55 }; // "MENU"'),
    # --- Difficulty: Live-Multiplikatoren ------------------------------
    ("DIFF-PASSIVE",
     'static float staffPassivePerMinEff() { return staffPassiveRawLive() * milestoneMult() * storyCombinedMult(&gtaStoryState); }',
     'static float staffPassivePerMinEff() { return staffPassiveRawLive() * milestoneMult() * storyCombinedMult(&gtaStoryState) * gtaDiffIncomeMult(gtaDiffCurrent()); } // GTA-DIFFICULTY HOOK: Passiv x Modus (STANDARD x1.0)'),
    ("DIFF-NEEDS",
     '    for (int i = 0; i < 7; i++) needsNow[i] -= kNeedDecay[i] * dt * heimExpNeedFactor(heimExpMask);',
     '    for (int i = 0; i < 7; i++) needsNow[i] -= kNeedDecay[i] * dt * heimExpNeedFactor(heimExpMask) * gtaDiffDecayMult(gtaDiffCurrent()); // GTA-DIFFICULTY HOOK: Verfall x Modus'),
    ("DIFF-ADDGELD",
     '    int credited = (int)((float)amt * milestoneMult()\n'
     '                         * storyCombinedMult(&gtaStoryState) + 0.5f);',
     '    int credited = (int)((float)amt * milestoneMult()\n'
     '                         * storyCombinedMult(&gtaStoryState)\n'
     '                         * gtaDiffIncomeMult(gtaDiffCurrent()) + 0.5f); // GTA-DIFFICULTY HOOK: Einnahmen x Modus'),
    ("DIFF-TAXFINE",
     '        f = mgGrantFineAfter(f); // Integrations-Siegel (Stufe 2)',
     '        f = mgGrantFineAfter(f); // Integrations-Siegel (Stufe 2)\n'
     '        f = gtaDiffScaleAmt(f, gtaDiffTaxMult(gtaDiffCurrent())); // GTA-DIFFICULTY HOOK: Wochenabgabe x Modus'),
    ("DIFF-ESSENCEFINE",
     '        essenceFine = 15;',
     '        essenceFine = gtaDiffScaleAmt(15, gtaDiffTaxMult(gtaDiffCurrent())); // GTA-DIFFICULTY HOOK: Landkreis-Busse x Modus'),
    ("DIFF-ERRIN",
     '        n->errIn -= dt * errorFactorFor(hasCare) * complaintDelayFactorForLv(staffLv[2]);',
     '        n->errIn -= dt * errorFactorFor(hasCare) * complaintDelayFactorForLv(staffLv[2]) * gtaDiffPressureMult(gtaDiffCurrent()); // GTA-DIFFICULTY HOOK: Druck x Modus'),
    ("DIFF-PRESTIGE",
     '        amt = mgGrantPrestigeMul(amt); // Musterheim (Stufe 3)',
     '        {   // GTA-DIFFICULTY HOOK: Prestige-Bonus +25 % (nur Herausforderung)\n'
     '            int prePrestige = amt;\n'
     '            amt = mgGrantPrestigeMul(amt); // Musterheim (Stufe 3)\n'
     '            amt += gtaDiffPrestigeExtraFuer(amt - prePrestige, gtaDiffCurrent());\n'
     '        }'),
    # --- Difficulty: Checkpoint ----------------------------------------
    ("DIFF-SAVE",
     '    checkpoint.optMagic = OPT_MAGIC;',
     '    checkpoint.optMagic = OPT_MAGIC;\n'
     '    checkpoint.diffMode = gtaDiffCurrent(); // GTA-DIFFICULTY HOOK: Modus sichern'),
    ("DIFF-LOAD-A",
     '        thirdPerson = checkpoint.optThird;\n'
     '    } else { // alter Stand ohne Menue-Zeile: bisherige Standards',
     '        thirdPerson = checkpoint.optThird;\n'
     '        gtaDiffMode = gtaDiffClamp(checkpoint.diffMode); // GTA-DIFFICULTY HOOK: Modus laden\n'
     '    } else { // alter Stand ohne Menue-Zeile: bisherige Standards'),
    ("DIFF-LOAD-B",
     '        thirdPerson = true; // GTA-Schulterkamera als Standard\n'
     '    }\n'
     '    mgPersistLoad();',
     '        thirdPerson = true; // GTA-Schulterkamera als Standard\n'
     '        gtaDiffMode = 1; // GTA-DIFFICULTY HOOK: alter Stand = STANDARD\n'
     '    }\n'
     '    mgPersistLoad();'),
    ("DIFF-MC",
     '    checkpoint.optMagic = s->optMagic;\n'
     '    for (i = 0; i < 4; i++) checkpoint.staffLv[i] = s->staffLv[i];',
     '    checkpoint.optMagic = s->optMagic;\n'
     '    checkpoint.diffMode = 1; // GTA-DIFFICULTY HOOK: MC-Stand ohne Modus-Feld = STANDARD\n'
     '    for (i = 0; i < 4; i++) checkpoint.staffLv[i] = s->staffLv[i];'),
    # --- Difficulty: Hauptmenue ----------------------------------------
    ("DIFF-MENUSTART-KEEP",
     'static void menuStartGame(int modeNew) { // 1 = Neues Spiel, 0 = Weiter\n'
     '    int keepM = optVolMusic, keepS = optVolSfx, keepV = optVoiceOn;\n'
     '    bool keepT = thirdPerson;',
     'static void menuStartGame(int modeNew) { // 1 = Neues Spiel, 0 = Weiter\n'
     '    int keepM = optVolMusic, keepS = optVolSfx, keepV = optVoiceOn;\n'
     '    bool keepT = thirdPerson;\n'
     '    int keepDiff = gtaDiffCurrent(); // GTA-DIFFICULTY HOOK: Menue-Wahl merken'),
    ("DIFF-MENUSTART-APPLY",
     '    thirdPerson = keepT;\n'
     '    saveCheckpoint();\n'
     '    menuSessionStarted = true;',
     '    thirdPerson = keepT;\n'
     '    if (modeNew) { // GTA-DIFFICULTY HOOK: Neues Spiel mit Menue-Modus + Startgeld\n'
     '        gtaDiffMode = keepDiff;\n'
     '        geld = gtaDiffStartGeld(keepDiff);\n'
     '        mgLedgerResetTag(geld, ruf, dayNumber);\n'
     '        printf("mainmenu difficulty mode=%d label=%s startgeld=%d\\n",\n'
     '               keepDiff, gtaDiffLabel(keepDiff), geld);\n'
     '        fflush(stdout);\n'
     '    }\n'
     '    saveCheckpoint();\n'
     '    menuSessionStarted = true;'),
    ("DIFF-DELETE-KEEP",
     'static void menuDeleteSave() {\n'
     '    int keepM = optVolMusic, keepS = optVolSfx, keepV = optVoiceOn;\n'
     '    bool keepT = thirdPerson;',
     'static void menuDeleteSave() {\n'
     '    int keepM = optVolMusic, keepS = optVolSfx, keepV = optVoiceOn;\n'
     '    bool keepT = thirdPerson;\n'
     '    int keepDiff = gtaDiffCurrent(); // GTA-DIFFICULTY HOOK: Modus wie Lautstaerke behalten'),
    ("DIFF-DELETE-APPLY",
     '    thirdPerson = keepT;\n'
     '    saveCheckpoint();\n'
     '    menuSessionStarted = false;',
     '    thirdPerson = keepT;\n'
     '    gtaDiffMode = keepDiff; // GTA-DIFFICULTY HOOK\n'
     '    saveCheckpoint();\n'
     '    menuSessionStarted = false;'),
    ("DIFF-MENU-PAGE0",
     '        if (pressed & DN) { menuSel = (menuSel + 1) % 6; }\n'
     '        if (pressed & OKB) {',
     '        if (pressed & DN) { menuSel = (menuSel + 1) % 6; }\n'
     '        if (pressed & LF) { // GTA-DIFFICULTY HOOK: Modus links/rechts wechseln\n'
     '            gtaDiffSet(gtaDiffStep(gtaDiffCurrent(), -1));\n'
     '            printf("mainmenu difficulty mode=%d label=%s\\n",\n'
     '                   gtaDiffCurrent(), gtaDiffLabel(gtaDiffCurrent()));\n'
     '            fflush(stdout);\n'
     '        }\n'
     '        if (pressed & RT) { // GTA-DIFFICULTY HOOK\n'
     '            gtaDiffSet(gtaDiffStep(gtaDiffCurrent(), 1));\n'
     '            printf("mainmenu difficulty mode=%d label=%s\\n",\n'
     '                   gtaDiffCurrent(), gtaDiffLabel(gtaDiffCurrent()));\n'
     '            fflush(stdout);\n'
     '        }\n'
     '        if (pressed & OKB) {'),
    ("DIFF-MENU-WRAP",
     '        if (pressed & UP) { menuOptSel = (menuOptSel + 7) % 8; }\n'
     '        if (pressed & DN) { menuOptSel = (menuOptSel + 1) % 8; }',
     '        if (pressed & UP) { menuOptSel = (menuOptSel + 8) % 9; } // GTA-DIFFICULTY HOOK: 9 Zeilen mit SPIELMODUS\n'
     '        if (pressed & DN) { menuOptSel = (menuOptSel + 1) % 9; } // GTA-DIFFICULTY HOOK'),
    ("DIFF-MENU-SEL7",
     '        } else if (menuOptSel == 7) {\n'
     '            if (ok || (pressed & BACK)) {',
     '        } else if (menuOptSel == 7) { // GTA-DIFFICULTY HOOK: SPIELMODUS links/rechts/Kreuz\n'
     '            if (left || right || ok) {\n'
     '                int dir = left ? -1 : 1; // GTA-DIFFICULTY HOOK: Rechts/Kreuz weiter, Links zurueck\n'
     '                gtaDiffSet(gtaDiffStep(gtaDiffCurrent(), dir));\n'
     '                printf("mainmenu difficulty mode=%d label=%s\\n",\n'
     '                       gtaDiffCurrent(), gtaDiffLabel(gtaDiffCurrent()));\n'
     '                fflush(stdout);\n'
     '            }\n'
     '        } else if (menuOptSel == 8) { // GTA-DIFFICULTY HOOK: ZURUECK war 7, jetzt 8\n'
     '            if (ok || (pressed & BACK)) {'),
    ("DIFF-MENU-BACK",
     '        if ((pressed & BACK) && menuPage == 1 && menuOptSel != 7) {',
     '        if ((pressed & BACK) && menuPage == 1 && menuOptSel != 8) { // GTA-DIFFICULTY HOOK'),
    ("DIFF-DRAW-PANEL",
     '    float px = 80.0f, py = 44.0f, pw = 480.0f, ph = 344.0f;',
     '    float px = 80.0f, py = 44.0f, pw = 480.0f, ph = 392.0f; // GTA-DIFFICULTY HOOK: +48 fuer Modus-Zeile + Hinweis'),
    ("DIFF-DRAW-OPTLABELS",
     '        static const char *optLabels[8] = {\n'
     '            "MUSIKLAUTSTAERKE", "EFFEKTLAUTSTAERKE", "STIMMEN",\n'
     '            "KAMERA", "SPRACHE", "Y-ACHSE",\n'
     '            "STEUERUNG ANZEIGEN", "ZURUECK",\n'
     '        };\n'
     '        for (int i = 0; i < 8; i++) {',
     '        static const char *optLabels[9] = { // GTA-DIFFICULTY HOOK: SPIELMODUS als Zeile 7, ZURUECK wird 8\n'
     '            "MUSIKLAUTSTAERKE", "EFFEKTLAUTSTAERKE", "STIMMEN",\n'
     '            "KAMERA", "SPRACHE", "Y-ACHSE",\n'
     '            "STEUERUNG ANZEIGEN", "SPIELMODUS", "ZURUECK",\n'
     '        };\n'
     '        for (int i = 0; i < 9; i++) { // GTA-DIFFICULTY HOOK'),
    ("DIFF-DRAW-OPTROW",
     '            } else if (i == 6) {\n'
     '                drawUiText(q, px + pw - 90.0f, ry, ">", 255, 230, 160, 1.15f);\n'
     '            }\n'
     '        }\n'
     '    } else { // Hauptliste',
     '            } else if (i == 6) {\n'
     '                drawUiText(q, px + pw - 90.0f, ry, ">", 255, 230, 160, 1.15f);\n'
     '            } else if (i == 7) { // GTA-DIFFICULTY HOOK: MODUS-Wert rechts\n'
     '                snprintf(buf, sizeof(buf), "MODUS: %s", gtaDiffLabel(gtaDiffCurrent()));\n'
     '                drawUiTextFit(q, px + pw - 212.0f, ry, buf, 255, 230, 160, 176.0f, 1.15f);\n'
     '            }\n'
     '        }\n'
     '        if (menuOptSel == 7) // GTA-DIFFICULTY HOOK: Kurzbeschreibung unter der Modus-Zeile\n'
     '            drawUiText(q, px + 64.0f, oy + 28.0f + 8.0f * 24.0f + 17.0f,\n'
     '                       gtaDiffHint(gtaDiffCurrent()), 170, 230, 255, 0.85f);\n'
     '    } else { // Hauptliste'),
    ("DIFF-DRAW-MAINLIST",
     '            drawUiText(q, px + 80.0f, ry, label, lr, lg, lb, 1.25f);\n'
     '        }\n'
     '    }\n'
     '    drawUiTextCentered(q, 320.0f, py + ph - 30.0f,',
     '            drawUiText(q, px + 80.0f, ry, label, lr, lg, lb, 1.25f);\n'
     '        }\n'
     '        // GTA-DIFFICULTY HOOK: aktive Modus-Zeile (Links/Rechts wechselt)\n'
     '        snprintf(buf, sizeof(buf), "MODUS: %s", gtaDiffLabel(gtaDiffCurrent()));\n'
     '        drawUiText(q, px + 80.0f, oy + 194.0f, buf, 255, 210, 90, 1.15f);\n'
     '        drawUiText(q, px + 80.0f, oy + 214.0f, gtaDiffHint(gtaDiffCurrent()),\n'
     '                   170, 230, 255, 0.85f);\n'
     '    }\n'
     '    drawUiTextCentered(q, 320.0f, py + ph - 30.0f,'),
    ("DIFF-PAUSE-STATUS",
     '        snprintf(tbuf, sizeof(tbuf), "Bewohner %d . Betreuer %d . Woche %d",\n'
     '                 residentCount(), caregiverHiredCount(), weekNumber);',
     '        snprintf(tbuf, sizeof(tbuf), "Bewohner %d . Betreuer %d . Woche %d . MODUS: %s", // GTA-DIFFICULTY HOOK: Modus im Pause-Status\n'
     '                 residentCount(), caregiverHiredCount(), weekNumber, gtaDiffLabel(gtaDiffCurrent()));'),
    # --- Stats: zentrale Buchung ---------------------------------------
    ("STATS-SPEND",
     'static bool spendMoney(int cost, const char *penName) {\n'
     '    if (cost <= 0) return true;',
     'static bool spendMoney(int cost, const char *penName) {\n'
     '    if (cost <= 0) return true;\n'
     '    gtaStatsAddSpent(&g_gtaStats, cost); // GTA-STATS-CODEX HOOK: Karriere-Ausgaben (zentrale Buchung)'),
    ("STATS-CREDIT",
     '    geld += amt;\n'
     '    totalEarned += amt;\n'
     '    incrEarned += amt;',
     '    geld += amt;\n'
     '    totalEarned += amt;\n'
     '    gtaStatsAddEarned(&g_gtaStats, amt); // GTA-STATS-CODEX HOOK: Karriere-Verdienst (zentrale Gutschrift)\n'
     '    incrEarned += amt;'),
    ("STATS-MISSION",
     '    missionDone[idx] = 1;\n'
     '    missionCount++;\n'
     '    addGeld(kMissionGeld[idx]);',
     '    missionDone[idx] = 1;\n'
     '    missionCount++;\n'
     '    gtaStatsAddTask(&g_gtaStats, 1); // GTA-STATS-CODEX HOOK: Karriere-Aufgabe\n'
     '    gtaStatsStreakAdd(&g_gtaStats, 1); // GTA-STATS-CODEX HOOK: Serie hoch\n'
     '    addGeld(kMissionGeld[idx]);'),
    ("STATS-VILLAGEBUY",
     '    geld -= price;\n'
     '    if (typ == 1 && sub == 0) stockReinigung++;',
     '    geld -= price;\n'
     '    gtaStatsAddSpent(&g_gtaStats, price); gtaStatsAddPurchase(&g_gtaStats, 1); // GTA-STATS-CODEX HOOK: Dorfkauf\n'
     '    if (typ == 1 && sub == 0) stockReinigung++;'),
    ("STATS-WEAPONBUY",
     '    geld -= price;\n'
     '    if (slot == 1) hasMesser = true; else hasSchlaeger = true;',
     '    geld -= price;\n'
     '    gtaStatsAddSpent(&g_gtaStats, price); gtaStatsAddPurchase(&g_gtaStats, 1); // GTA-STATS-CODEX HOOK: Waffen-Kauf\n'
     '    if (slot == 1) hasMesser = true; else hasSchlaeger = true;'),
    ("STATS-DELIV-WERKBANK",
     '    if (stockReinigung > 0) stockReinigung--; else stockWerkzeug--;\n'
     '    incrDeliveries++;',
     '    if (stockReinigung > 0) stockReinigung--; else stockWerkzeug--;\n'
     '    incrDeliveries++;\n'
     '    gtaStatsAddDelivery(&g_gtaStats, 1); gtaStatsStreakAdd(&g_gtaStats, 1); // GTA-STATS-CODEX HOOK: Lieferung Werkbank'),
    ("STATS-DELIV-KUECHE",
     '    stockEssen--;\n'
     '    incrDeliveries++;\n'
     '    needBoost(NEED_ESSEN, 12.0f);',
     '    stockEssen--;\n'
     '    incrDeliveries++;\n'
     '    gtaStatsAddDelivery(&g_gtaStats, 1); gtaStatsStreakAdd(&g_gtaStats, 1); // GTA-STATS-CODEX HOOK: Lieferung Kueche\n'
     '    needBoost(NEED_ESSEN, 12.0f);'),
    ("STATS-DELIV-FAHRZEUG",
     '    stockSprit--;\n'
     '    incrDeliveries++;\n'
     '    addGeld(cfgDeliverFahrzeug);',
     '    stockSprit--;\n'
     '    incrDeliveries++;\n'
     '    gtaStatsAddDelivery(&g_gtaStats, 1); gtaStatsStreakAdd(&g_gtaStats, 1); // GTA-STATS-CODEX HOOK: Lieferung Fahrzeug\n'
     '    addGeld(cfgDeliverFahrzeug);'),
    ("STATS-TAGES-ONBOARD0",
     '    tagesCount++;\n'
     '    incrStations++;',
     '    tagesCount++;\n'
     '    incrStations++;\n'
     '    gtaStatsAddTask(&g_gtaStats, 1); // GTA-STATS-CODEX HOOK: Tagesstation als Karriere-Aufgabe\n'
     '    gtaStatsStreakAdd(&g_gtaStats, 1); // GTA-STATS-CODEX HOOK: Serie hoch\n'
     '    goCompleteStep(0); // GTA-ONBOARDING HOOK: Schritt 0 erste Station'),
    ("STATS-BUYUPG",
     '    spendMoney(cost, "UPGRADE");\n'
     '    (*lv)++;',
     '    spendMoney(cost, "UPGRADE");\n'
     '    gtaStatsAddPurchase(&g_gtaStats, 1); // GTA-STATS-CODEX HOOK: Upgrade-Kauf (Ausgabe via spendMoney)\n'
     '    (*lv)++;'),
    ("STATS-BUYSTAFF",
     '    spendMoney(cost, "PERSONAL");\n'
     '    staffLv[idx]++;',
     '    spendMoney(cost, "PERSONAL");\n'
     '    gtaStatsAddPurchase(&g_gtaStats, 1); // GTA-STATS-CODEX HOOK: Personal-Kauf (Ausgabe via spendMoney)\n'
     '    staffLv[idx]++;'),
    ("STATS-DISTANCE",
     '    bulliX += cosf(bulliYaw) * bulliSpeed * dt;\n'
     '    bulliY += sinf(bulliYaw) * bulliSpeed * dt;',
     '    bulliX += cosf(bulliYaw) * bulliSpeed * dt;\n'
     '    bulliY += sinf(bulliYaw) * bulliSpeed * dt;\n'
     '    gtaStatsAddDistanceMeters(&g_gtaStats, fabsf(bulliSpeed) * dt); // GTA-STATS-CODEX HOOK: Fahrstrecke (Odometer)'),
    # --- Stats: Deklaration, Checkpoint, Tick --------------------------
    ("STATS-DECL",
     'static int pauseTab = 0;          // 0 = Status/Missionen, 1 = Inventar',
     'static int pauseTab = 0;          // 0 = Status/Missionen, 1 = Inventar, 2 = Statistik (GTA-STATS-CODEX HOOK)\n'
     'static GtaCareerStats g_gtaStats; // GTA-STATS-CODEX HOOK: Karriere-Zaehler fuer Pause-Tab 2'),
    ("STATS-SAVE",
     '    for (int i = 0; i < 8; i++) checkpoint.invTaken[i] = invPickups[i].taken;',
     '    for (int i = 0; i < 8; i++) checkpoint.invTaken[i] = invPickups[i].taken;\n'
     '    gtaStatsPack(&g_gtaStats, checkpoint.gtaStats, GTA_STATS_FIELDS); // GTA-STATS-CODEX HOOK: Karriere mitspeichern\n'
     '    checkpoint.gtaStatsMagic = GTA_STATS_MAGIC; // GTA-STATS-CODEX HOOK'),
    ("STATS-LOAD",
     '    for (int i = 0; i < 8; i++) {\n'
     '        invPickups[i].taken = checkpoint.invTaken[i];\n'
     '        invPickups[i].respawnT = 0.0f;\n'
     '        if (invPickups[i].taken && invPickups[i].cpu >= 0)\n'
     '            cpuBoxes[invPickups[i].cpu].hidden = 1;\n'
     '    }',
     '    for (int i = 0; i < 8; i++) {\n'
     '        invPickups[i].taken = checkpoint.invTaken[i];\n'
     '        invPickups[i].respawnT = 0.0f;\n'
     '        if (invPickups[i].taken && invPickups[i].cpu >= 0)\n'
     '            cpuBoxes[invPickups[i].cpu].hidden = 1;\n'
     '    }\n'
     '    if (checkpoint.gtaStatsMagic == GTA_STATS_MAGIC) // GTA-STATS-CODEX HOOK: Karriere laden\n'
     '        gtaStatsUnpack(&g_gtaStats, checkpoint.gtaStats, GTA_STATS_FIELDS);\n'
     '    else\n'
     '        gtaStatsReset(&g_gtaStats); // GTA-STATS-CODEX HOOK: alter Stand ohne Karriere-Zeile'),
    ("STATS-TICK",  # WT-68: Bahnuebergang-Zeile erhalten; WT-86: gainTtl-Zeile
     # weg (Wetter-Tick steht danach, sonst bricht der Skip-Probe).
     '    gameClock += dt;\n'
     '    gtaRoadsideCrossUpdate(gameClock); // GTA-ROADSIDE HOOK: Bahnuebergang-Blinken je Bild',
     '    gameClock += dt;\n'
     '    gtaStatsTickPlay(&g_gtaStats, dt); // GTA-STATS-CODEX HOOK: Spielzeit (Pause-/Menue-Zweig steht davor und haelt an)\n'
     '    gtaStatsNoteRuf(&g_gtaStats, ruf); // GTA-STATS-CODEX HOOK: Spitzen-Ruf je Bildfolge merken\n'
     '    gtaRoadsideCrossUpdate(gameClock); // GTA-ROADSIDE HOOK: Bahnuebergang-Blinken je Bild'),
    # --- Pause-Eingabe: R3 (Onboarding), 3 Tabs (Stats), Guard (Layout) -
    ("PAUSE-R3KEY",  # WT-68: 733-Pause beginnt mit der 1:1-Weltkarte (wm1*)
     '        hideViewModels();\n'
     '        // GTA-WORLD-MAP-1TO1 HOOK: SELECT oeffnet die 1:1-Karte; darin',
     '        hideViewModels();\n'
     '        // GTA-ONBOARDING HOOK: R3 oeffnet/schliesst die Steuerung.\n'
     '        // Die 1:1-Weltkarte unten behaelt SELECT/R1/D-Pad/KREUZ bei\n'
     '        // offener Karte (wm1ToggleZoom, Cursor, GPS-Ziel); L1/R1\n'
     '        // blaettert die Tabs nur bei geschlossener Karte. R3 ist\n'
     '        // im Pause-Pfad frei: Fotomodus, Kamera und Hupe stehen\n'
     '        // ausserhalb dieses Pfads (Spiel/Fahren).\n'
     '        goPauseKey((pressed & (uint32)sk::PADR3) != 0);\n'
     '        // GTA-WORLD-MAP-1TO1 HOOK: SELECT oeffnet die 1:1-Karte; darin'),
    ("PAUSE-TOGGLE",
     '            pauseTab = pauseTab == 0 ? 1 : 0;',
     '            if (pressed & (uint32)sk::PADL1)\n'
     '                pauseTab = gtaStatsPrevTab(pauseTab); // GTA-STATS-CODEX HOOK: L1 = Tab zurueck (0<-1<-2)\n'
     '            else\n'
     '                pauseTab = gtaStatsNextTab(pauseTab); // GTA-STATS-CODEX HOOK: R1 = Tab vor (0->1->2)'),
    ("PAUSE-TABCOMMENT",  # WT-68: 733-Kommentar nennt noch den alten 2-Tab-Stand
     '        // Tab-Wechsel Status <-> Inventar mit L1/R1, Auswahl mit\n'
     '        // D-Pad hoch/runter, Benutzen mit KREUZ (Inventar-Tab).\n'
     '        // Bei offener Weltkarte gehoeren R1/D-Pad/KREUZ der Karte.',
     '        // Tab-Wechsel UEBERSICHT/INVENTAR/STATISTIK mit L1/R1 (Karte zu),\n'
     '        // Auswahl mit D-Pad hoch/runter, Benutzen mit KREUZ (Inventar-Tab).\n'
     '        // Bei offener 1:1-Weltkarte gehoeren R1/D-Pad/KREUZ der Karte.'),
    ("PAUSE-LAYOUT-GUARD",
     '            printf("pause tab=%d\\n", pauseTab);\n'
     '            fflush(stdout);\n'
     '            audioTone(0);\n'
     '        }',
     '            printf("pause tab=%d\\n", pauseTab);\n'
     '            fflush(stdout);\n'
     '            audioTone(0);\n'
     '            if (pauseTab < 0 || pauseTab >= PAUSE_LAYOUT_TAB_COUNT) pauseTab = GTA_TAB_STATUS; // GTA-PAUSE-LAYOUT HOOK: Tab-Zaehler ans 3er-Raster angeglichen\n'
     '        }'),
    ("PAUSE-CLOSE-TRIANGLE",
     '            pauseOpen = false;\n'
     '            gtaMapCloseState(&gtaMapState);\n'
     '            gameState = GS_MENU;',
     '            pauseOpen = false;\n'
     '            goControlsClose(); // GTA-ONBOARDING HOOK: Overlay mit schliessen\n'
     '            gtaMapCloseState(&gtaMapState);\n'
     '            gameState = GS_MENU;'),
    ("PAUSE-CLOSE-START",
     '            pauseOpen = false;\n'
     '            gtaMapCloseState(&gtaMapState);\n'
     '            printf("pause closed\\n");',
     '            pauseOpen = false;\n'
     '            goControlsClose(); // GTA-ONBOARDING HOOK: Overlay mit schliessen\n'
     '            gtaMapCloseState(&gtaMapState);\n'
     '            printf("pause closed\\n");'),
    # --- Pause-Zeichnung: Kopfzeile, Tab 2, Fusszeile (Stats+Onboard) ---
    ("PAUSE-DRAW-TITLE",
     '        drawUiText(q, px2 + 16.0f, oy, "PAUSE - UEBERSICHT", 255, 210, 90, 1.35f);\n'
     '        oy += 24.0f;',
     '        drawUiText(q, px2 + 16.0f, oy, "PAUSE - UEBERSICHT", 255, 210, 90, 1.35f);\n'
     '        oy += 18.0f;\n'
     '        { char tabHead[48]; gtaStatsTabHeader(pauseTab, tabHead, (int)sizeof(tabHead)); if (pauseLayoutTextFits(tabHead)) drawUiTextFit(q, px2 + 16.0f, oy, tabHead, 170, 230, 255, pw2 - 32.0f, 0.85f); } // GTA-STATS-CODEX HOOK: Tab-Kopfzeile (3 Tabs) + GTA-PAUSE-LAYOUT HOOK: 62-Zeichen-Raster\n'
     '        oy += 14.0f;'),
    ("PAUSE-DRAW-HINT",
     '                          "Hoch/Runter waehlen . Kreuz=Benutzen . L1/R1=Status",',
     '                          "Hoch/Runter waehlen . Kreuz=Benutzen . L1/R1=Tab", // GTA-STATS-CODEX HOOK: 3-Tab-Hinweis'),
    ("PAUSE-DRAW-TAB2",
     '        } else { // Tab 0: Status, Essence-App, Personal & Missionen',
     '        } else if (pauseTab == 2) { // GTA-STATS-CODEX HOOK: Tab 2 STATISTIK (nur Anzeige, keine Aktion)\n'
     '            drawUiText(q, px2 + 16.0f, oy, "STATISTIK", 255, 210, 90, 1.0f);\n'
     '            oy += 22.0f;\n'
     '            { char slines[GTA_STATS_LINES][GTA_STATS_LINE_W];\n'
     '              int sn = gtaStatsBuildLines(&g_gtaStats, ruf, slines, GTA_STATS_LINES); // GTA-STATS-CODEX HOOK\n'
     '              for (int si = 0; si < sn; si++) {\n'
     '                  drawUiTextFit(q, px2 + 16.0f, oy, slines[si], 240, 240, 240, pw2 - 32.0f, 1.0f); // GTA-STATS-CODEX HOOK\n'
     '                  oy += 19.0f;\n'
     '              } }\n'
     '            oy += 4.0f;\n'
     '            drawUiTextFit(q, px2 + 16.0f, oy, "L1/R1=Tab wechseln . Start/Kreis=Schliessen", 170, 230, 255, pw2 - 32.0f, 1.0f); // GTA-STATS-CODEX HOOK\n'
     '            oy += 19.0f;\n'
     '        } else { // Tab 0: Status, Essence-App, Personal & Missionen'),
    ("PAUSE-DRAW-ZEIT",
     '        snprintf(tbuf, sizeof(tbuf), "Zeit %d:%02d . L1/R1=Inventar . Viereck=Pers . Kreuz=Aktion . Dreieck=Menue",\n'
     '                 gsec / 60, gsec % 60);',
     '        snprintf(tbuf, sizeof(tbuf), "Zeit %d:%02d . L1/R1=Tab . Viereck=Pers . R3=Steuerung . Dreieck=Menue", // GTA-STATS-CODEX HOOK + GTA-ONBOARDING HOOK: 3 Tabs + R3-Hilfe\n'
     '                 gsec / 60, gsec % 60);'),
    # --- NPC-Reaktionen -------------------------------------------------
    ("NPC-STATE",
     'static int nearWalkerIdx = -1;   // von updateTrafficWalkers gesetzt',
     'static int nearWalkerIdx = -1;   // von updateTrafficWalkers gesetzt\n'
     '// GTA-NPC-REACTIONS HOOK: Reaktions-Zustand + genau eine Pip-Box.\n'
     '// Wetter-Quelle ist die Haus-Wetteruhr im Kopfstueck:\n'
     '// updateTrafficWalkers setzt je Bild nrState.weather aus\n'
     '// NrWeatherStep (0 klar, 1 bewoelkt, 2 Regen), nicht fest 0.\n'
     'static NrState nrState;\n'
     'static int nrPipCpu = -1;'),
    ("NPC-INIT",
     '    for (int i = 0; i < numWalkers; i++)\n'
     '        poseFigure(&walkers[i].fig, walkers[i].x, walkers[i].y, walkers[i].yaw, 0.0f);\n'
     '    printf("traffic ready cars=%d walkers=%d cpu_boxes=%d\\n",',
     '    for (int i = 0; i < numWalkers; i++)\n'
     '        poseFigure(&walkers[i].fig, walkers[i].x, walkers[i].y, walkers[i].yaw, 0.0f);\n'
     '    // GTA-NPC-REACTIONS HOOK: Zustand zuruecksetzen + Pip-Box anlegen\n'
     '    NrInit(&nrState);\n'
     '    nrPipCpu = appendCpuBox(cen0, ax0, ax1, ax2, 0.16f, 0.16f, 0.16f, 0.0f,\n'
     '                            makeColor(245, 190, 40));\n'
     '    printf("traffic ready cars=%d walkers=%d cpu_boxes=%d\\n",'),
    ("NPC-WEATHER",
     'static void updateTrafficWalkers(float dt, float elapsed) {\n'
     '    (void)elapsed;',
     'static void updateTrafficWalkers(float dt, float elapsed) {\n'
     '    (void)elapsed;\n'
     '    // GTA-NPC-REACTIONS HOOK: Wetter je Bild takten (0/1/2),\n'
     '    // damit draussen im Regen wirklich 1.30x laeuft, s.u.\n'
     '    nrState.weather = NrWeatherStep(&nrState, dt);'),
    ("NPC-WALKER",
     '        w->x += (float)w->dir * w->speed * dt;\n'
     '        if (w->x > 50.0f) { w->x = 50.0f; w->dir = -1; }\n'
     '        if (w->x < -50.0f) { w->x = -50.0f; w->dir = 1; }\n'
     '        w->yaw = w->dir > 0 ? 0.0f : 3.14159265f;\n'
     '        w->phase += dt * w->speed * 3.4f;\n'
     '        poseFigure(&w->fig, w->x, w->y, w->yaw, sinf(w->phase) * 0.38f);',
     '        // GTA-NPC-REACTIONS HOOK: Regen-Eile, Hup-Schreck, Welle\n'
     '        NrSlot *nrS = NrSlotAt(&nrState, NR_WALKER_SLOT_BASE + i);\n'
     '        NrStepSlot(nrS, dt);\n'
     '        float nrMult = NrSpeedMult(nrState.weather, w->x, w->y);\n'
     '        w->x += (float)w->dir * w->speed * nrMult * dt;\n'
     '        if (w->x > 50.0f) { w->x = 50.0f; w->dir = -1; }\n'
     '        if (w->x < -50.0f) { w->x = -50.0f; w->dir = 1; }\n'
     '        w->yaw = w->dir > 0 ? 0.0f : 3.14159265f;\n'
     '        if (nrS != NULL && nrS->startleT > 0.0f)\n'
     '            w->yaw = NrYawToward(w->x, w->y, bulliX, bulliY);\n'
     '        w->phase += dt * w->speed * nrMult * 3.4f;\n'
     '        float nrDrawX = w->x, nrDrawY = w->y;\n'
     '        if (nrS != NULL) { nrDrawX += nrS->curOffX; nrDrawY += nrS->curOffY; }\n'
     '        poseFigure(&w->fig, nrDrawX, nrDrawY, w->yaw, sinf(w->phase) * 0.38f);'),
    ("NPC-HORN",
     '        sfxPlay(8); // Hupe\n'
     '        printf("bulli horn\\n");\n'
     '        fflush(stdout);\n'
     '    }',
     '        sfxPlay(8); // Hupe\n'
     '        printf("bulli horn\\n");\n'
     '        fflush(stdout);\n'
     '        // GTA-NPC-REACTIONS HOOK: alle Figuren in 10 m erschrecken\n'
     '        for (int hi = 0; hi < numWalkers; hi++)\n'
     '            NrHornReact(&nrState, NR_WALKER_SLOT_BASE + hi,\n'
     '                        walkers[hi].x, walkers[hi].y, bulliX, bulliY);\n'
     '        for (int hi = 0; hi < numNpcs; hi++)\n'
     '            if (!npcs[hi].offStage && !npcs[hi].dead)\n'
     '                NrHornReact(&nrState, hi, npcs[hi].curX, npcs[hi].curY,\n'
     '                            bulliX, bulliY);\n'
     '    }'),
    ("NPC-PIPRESET",
     '    for (int i = 0; i < numNpcs; i++) {\n'
     '        Npc *n = &npcs[i];\n'
     '        float tx = n->startled ? n->startleX : n->homeX;',
     '    // GTA-NPC-REACTIONS HOOK: Pip-Auswahl je Bild neu beginnen\n'
     '    NrPipReset(&nrState);\n'
     '    for (int i = 0; i < numNpcs; i++) {\n'
     '        Npc *n = &npcs[i];\n'
     '        float tx = n->startled ? n->startleX : n->homeX;'),
    ("NPC-SLOTBLOCK",
     '        if (n->offStage) { n->curX = tx; n->curY = ty; }',
     '        // GTA-NPC-REACTIONS HOOK: Timer, Ruf-Welle, Pip-Kandidat\n'
     '        NrSlot *nrS = NrSlotAt(&nrState, i);\n'
     '        NrStepSlot(nrS, dt);\n'
     '        int nrStartled = (nrS != NULL && nrS->startleT > 0.0f) ? 1 : 0;\n'
     '        if (n->kind == NPC_RESIDENT && !n->offStage && !n->dead) {\n'
     '            float nrD = NrDist(n->curX, n->curY, playerX, playerY);\n'
     '            int nrFree = (paperChannelNpc != i && !tanzIsDancer(i)) ? 1 : 0;\n'
     '            NrGreetCheck(&nrState, i, nrD, ruf, nrFree);\n'
     '            int nrComplaint = 0;\n'
     '            for (int ci = 0; ci < complaintCount; ci++)\n'
     '                if (complaints[ci].resIdx == i) nrComplaint = 1;\n'
     '            int nrMood = NrMoodFor(nrComplaint,\n'
     '                                   n->paperStatus != PAPER_DONE ? 1 : 0,\n'
     '                                   (nrS != NULL && nrS->waveT > 0.0f) ? 1 : 0);\n'
     '            NrPipConsider(&nrState, i, nrD, nrMood, n->curX, n->curY);\n'
     '        }\n'
     '        if (n->offStage) { n->curX = tx; n->curY = ty; }'),
    ("NPC-YAW",
     '        } else if (n->kind == NPC_RESIDENT) {\n'
     '            if (demenzAktiv && i == demenzIdx && n->demenzPhase == 2)',
     '        } else if (n->kind == NPC_RESIDENT) {\n'
     '            if (nrStartled) // GTA-NPC-REACTIONS HOOK: Blick zum Bulli\n'
     '                n->yaw = NrYawToward(n->curX, n->curY, bulliX, bulliY);\n'
     '            else if (demenzAktiv && i == demenzIdx && n->demenzPhase == 2)'),
    ("NPC-POSE",
     '        if (n->dead && !n->taken)\n'
     '            poseFigureLie(&n->fig, n->curX, n->curY, n->yaw);\n'
     '        else\n'
     '            poseFigure(&n->fig, n->curX, n->curY, n->yaw, nswing);',
     '        // GTA-NPC-REACTIONS HOOK: Schreck-Versatz + Wellen-Schwung\n'
     '        float nrPoseX = n->curX, nrPoseY = n->curY;\n'
     '        if (nrS != NULL && !n->dead) {\n'
     '            nrPoseX += nrS->curOffX; nrPoseY += nrS->curOffY;\n'
     '        }\n'
     '        if (nrS != NULL && nrS->waveT > 0.0f && n->kind == NPC_RESIDENT)\n'
     '            nswing = sinf(elapsed * 9.0f) * 0.55f;\n'
     '        if (n->dead && !n->taken)\n'
     '            poseFigureLie(&n->fig, n->curX, n->curY, n->yaw);\n'
     '        else\n'
     '            poseFigure(&n->fig, nrPoseX, nrPoseY, n->yaw, nswing);'),
    ("NPC-PIPDRAW",
     '        }\n'
     '    }\n'
     '    if (thirdPerson && !drivingBulli && equippedSlot == 3 && playerHasWeapon) {',
     '        }\n'
     '    }\n'
     '    // GTA-NPC-REACTIONS HOOK: genau ein Pip ueber dem naechsten\n'
     '    // hilfebeduerftigen Bewohner (Muster wie Polizei-Indikator oben)\n'
     '    if (nrPipCpu >= 0 && nrPipCpu < numCpuBoxes) {\n'
     '        if (nrState.pipSlot >= 0) {\n'
     '            CpuBox *pb = &cpuBoxes[nrPipCpu];\n'
     '            int pr = 0, pg = 0, pbl = 0;\n'
     '            NrMoodColor(nrState.pipMood, &pr, &pg, &pbl);\n'
     '            pb->cen[0] = nrState.pipX; pb->cen[1] = nrState.pipY;\n'
     '            pb->cen[2] = NrPipZ(elapsed);\n'
     '            pb->ax0[0] = 1.0f; pb->ax0[1] = 0.0f; pb->ax0[2] = 0.0f;\n'
     '            pb->ax1[0] = 0.0f; pb->ax1[1] = 1.0f; pb->ax1[2] = 0.0f;\n'
     '            pb->ax2[0] = 0.0f; pb->ax2[1] = 0.0f; pb->ax2[2] = 1.0f;\n'
     '            pb->hx = 0.16f; pb->hy = 0.16f; pb->hz = 0.16f;\n'
     '            pb->rad = 0.27712813f; // 0.16*sqrt(3)\n'
     '            pb->col = makeColor(pr, pg, pbl);\n'
     '            pb->hidden = 0;\n'
     '        } else {\n'
     '            hideCpuBox(nrPipCpu);\n'
     '        }\n'
     '    }\n'
     '    if (thirdPerson && !drivingBulli && equippedSlot == 3 && playerHasWeapon) {'),
    # --- Onboarding: Schritte, Checkpoint, HUD --------------------------
    ("ONBOARD-VILLAGEBUY",
     '    onboardVillage = true;\n'
     '    sfxPlay(gaTriggerAction(ACT_SHOP_PICKUP)); // GTA-ANIM-RADIO HOOK',
     '    onboardVillage = true;\n'
     '    goCompleteStep(3); // GTA-ONBOARDING HOOK: Schritt 3 Dorf-Kauf\n'
     '    sfxPlay(gaTriggerAction(ACT_SHOP_PICKUP)); // GTA-ANIM-RADIO HOOK'),
    ("ONBOARD-SAVE",
     '    gmpSavePack(&g_polish, &checkpoint.gmp);',
     '    gmpSavePack(&g_polish, &checkpoint.gmp);\n'
     '    goPersistSave(); // GTA-ONBOARDING HOOK: onboardMask mitsichern'),
    ("ONBOARD-LOAD",
     '    gmpSyncRank(&g_polish, rankIndex());',
     '    gmpSyncRank(&g_polish, rankIndex());\n'
     '    goPersistLoad(); // GTA-ONBOARDING HOOK: onboardMask laden'),
    ("ONBOARD-BUYUPG",
     '    checkRankUp();\n'
     '    onboardVillage = true;\n'
     '    return true;',
     '    checkRankUp();\n'
     '    onboardVillage = true;\n'
     '    goCompleteStep(4); // GTA-ONBOARDING HOOK: Schritt 4 erstes Upgrade\n'
     '    return true;'),
    ("ONBOARD-BUYBULLI",
     '    missionComplete(4);\n'
     '    checkMilestones();\n'
     '    return true;',
     '    missionComplete(4);\n'
     '    checkMilestones();\n'
     '    goCompleteStep(4); // GTA-ONBOARDING HOOK: Schritt 4 Bulli-Umbau\n'
     '    return true;'),
    ("ONBOARD-BUYSTAFF",
     '    luaEvent("staff_hired", idx, staffLv[idx]);\n'
     '    sfxPlay(7); // Erfolgs-Klang zur Einstellung\n'
     '    checkMilestones();\n'
     '    return true;',
     '    luaEvent("staff_hired", idx, staffLv[idx]);\n'
     '    sfxPlay(7); // Erfolgs-Klang zur Einstellung\n'
     '    checkMilestones();\n'
     '    goCompleteStep(4); // GTA-ONBOARDING HOOK: Schritt 4 Personal\n'
     '    return true;'),
    ("ONBOARD-UNLOAD",
     '    storyQuestAction(GTA_MICRO_ACT_BULLI, unloaded); // GTA-STORY-QUESTS HOOK: Bulli-Abladung fuer Mikro-Aufgabe',
     '    storyQuestAction(GTA_MICRO_ACT_BULLI, unloaded); // GTA-STORY-QUESTS HOOK: Bulli-Abladung fuer Mikro-Aufgabe\n'
     '    goCompleteStep(3); // GTA-ONBOARDING HOOK: Schritt 3 Bulli-Abladung'),
    ("ONBOARD-TICK",
     '    gtaHudUpdate(dt, geld, ruf); // GTA-RADAR-HUD HOOK: Popups altern + Geld/Ruf-Poll',
     '    gtaHudUpdate(dt, geld, ruf); // GTA-RADAR-HUD HOOK: Popups altern + Geld/Ruf-Poll\n'
     '    goTick(dt); // GTA-ONBOARDING HOOK: Belohnungszeile altern lassen'),
    ("ONBOARD-BULLIENTER",
     '            drivingBulli = true;\n'
     '            sfxPlay(12);',
     '            drivingBulli = true;\n'
     '            goCompleteStep(2); // GTA-ONBOARDING HOOK: Schritt 2 Bulli-Einstieg\n'
     '            sfxPlay(12);'),
    ("ONBOARD-VILLAGE1",
     '        if (playerY < -16.0f) onboardVillage = true;',
     '        if (playerY < -16.0f) { onboardVillage = true; goCompleteStep(1); } // GTA-ONBOARDING HOOK: Schritt 1 draussen in Hesepe'),
    ("ONBOARD-TIP",
     '    // GTA-RADAR-HUD HOOK: Ausdauerbalken sitzt unter dem Radar',
     '    if (gameState == GS_PLAY && !pauseOpen && !msgModal && !drivingBulli)\n'
     '        goDrawTip(q); // GTA-ONBOARDING HOOK: Tipp-Streifen unter der Geld-Karte\n'
     '    // GTA-RADAR-HUD HOOK: Ausdauerbalken sitzt unter dem Radar'),
    ("ONBOARD-CONTROLS",
     '        } // else pauseTab == 0\n'
     '        } // else !gtaMapIsOpen\n'
     '    }\n'
     '    // Aktions-Pille unten Mitte (y=414, h=24): beim Fahren das',
     '        } // else pauseTab == 0\n'
     '        } // else !gtaMapIsOpen\n'
     '    }\n'
     '    if (pauseOpen && gameState == GS_PLAY && !msgModal)\n'
     '        goDrawControls(q); // GTA-ONBOARDING HOOK: Steuerungs-Overlay (R3)\n'
     '    // Aktions-Pille unten Mitte (y=414, h=24): beim Fahren das'),
    # --- Pause-Layout: Host-Adapter (Frame-Helfer bereit) ---------------
    ("LAYOUT-ADAPTERS",
     'static float smsMeasureFn(const char *text, float scale) {\n'
     '    return uiTextWidth(text, scale);\n'
     '}',
     'static float smsMeasureFn(const char *text, float scale) {\n'
     '    return uiTextWidth(text, scale);\n'
     '}\n'
     '// GTA-PAUSE-LAYOUT HOOK: Host-Adapter fuer gta_pause_layout.h.\n'
     '// pauseRenderFrame zeichnet Rahmen/Tab-Leiste/Fuss ueber diese\n'
     '// Rueckrufe; im Bestandspanel bewusst nicht aktiviert (Raster-\n'
     '// Inhalt 15 Zeilen < Tab-0-Bestand, siehe Skript-Kopf).\n'
     'static void plQuadFn(void *user, int x0, int y0, int x1, int y1, int r, int g, int b, int a) {\n'
     '    emitScreenQuadA((qword_t **)user, (float)x0, (float)y0, (float)(x1 - x0), (float)(y1 - y0), r, g, b, a);\n'
     '}\n'
     'static void plTextFn(void *user, int x, int y, const char *text, int r, int g, int b, int scale100) {\n'
     '    drawUiText((qword_t **)user, (float)x, (float)y, text, r, g, b, (float)scale100 / 100.0f);\n'
     '}\n'
     'static void plDrawPauseFrame(qword_t **q, int tab) {\n'
     '    PauseLayoutDraw d;\n'
     '    d.quad = plQuadFn; d.text = plTextFn; d.user = q;\n'
     '    pauseRenderFrame(&d, tab);\n'
     '}'),
]


def detect_eol(text):
    head = text[:65536]
    pos = head.find("\n")
    if pos > 0 and head[pos - 1] == "\r":
        return "\r\n"
    return "\n"


def convert(s, eol):
    return s.replace("\n", eol) if eol != "\n" else s


def main(argv=None):
    ap = argparse.ArgumentParser(description="PS2-Polish-Welle in main_ps2.cpp verdrahten (idempotent).")
    ap.add_argument("--dry-run", action="store_true",
                    help="nur berichten + Diff zeigen, nichts schreiben")
    ap.add_argument("--target", default=None,
                    help="Ziel-cxx (Default: ../main_ps2.cpp relativ zu diesem Skript)")
    args = ap.parse_args(argv)

    here = Path(__file__).resolve().parent
    target = Path(args.target) if args.target else here.parent / "main_ps2.cpp"
    if not target.is_file():
        print(f"FEHLER: Zieldatei fehlt: {target}")
        return 2
    missing = [h for h in HEADERS if not (target.parent / h).is_file()]
    if missing:
        print("FEHLER: Polish-Header fehlen neben der Zieldatei:")
        for h in missing:
            print(f"  - {h}")
        return 2

    raw = target.read_bytes()
    text = raw.decode("utf-8", errors="surrogateescape")
    eol = detect_eol(text)
    orig = text
    fails = []
    applied = 0
    skipped = 0
    for pid, old_s, new_s in PATCHES:
        old = convert(old_s, eol)
        new = convert(new_s, eol)
        n_new = text.count(new)
        if n_new == 1:
            print(f"SKIP  {pid} (schon angewendet)")
            skipped += 1
            continue
        if n_new > 1:
            fails.append(pid)
            print(f"FAIL  {pid}: neuer Text {n_new}x vorhanden (mehrdeutig)")
            continue
        n_old = text.count(old)
        if n_old == 1:
            text = text.replace(old, new, 1)
            print(f"APPLY {pid}")
            applied += 1
        else:
            fails.append(pid)
            print(f"FAIL  {pid}: Anker {n_old}x gefunden (erwartet 1x): {old_s.splitlines()[0][:70]!r}")

    print(f"--- {applied} angewendet, {skipped} uebersprungen, {len(fails)} Fehler ---")
    if fails:
        print("ABBRUCH: Datei unveraendert. Fehlende/mehrdeutige Anker:")
        for pid in fails:
            print(f"  - {pid}")
        return 2

    if args.dry_run:
        print("--- Dry-Run: Diff ---")
        diff = difflib.unified_diff(
            orig.splitlines(keepends=True), text.splitlines(keepends=True),
            fromfile="main_ps2.cpp (733fd4e-Stand)", tofile="main_ps2.cpp (733fd4e + Polish-Welle)",
            n=2)
        sys.stdout.writelines(diff)
        print("--- Dry-Run: keine Datei geschrieben ---")
        return 0

    if text == orig:
        print("Keine Aenderung noetig (idempotent).")
        return 0
    backup = target.with_name(target.name + ".pre-polish")
    if backup.exists():
        print(f"Hinweis: Backup existiert schon, bleibt unveraendert: {backup.name}")
    else:
        backup.write_bytes(raw)
        print(f"Backup: {backup.name}")
    target.write_bytes(text.encode("utf-8", errors="surrogateescape"))
    print(f"Geschrieben: {target}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
