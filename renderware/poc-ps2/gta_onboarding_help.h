// gta_onboarding_help.h - Erster-Tag-Checkliste (5 Schritte) und
// On-Demand-Steuerungsuebersicht fuer das Pause-Menue. Eigenstaendig
// und C++98-rein (keine Ausnahmen, keine dynamische Allokation):
// Der reine Teil (Maske, Texte, Toggle) laeuft ohne Host-Abhaengig-
// keit und wird vom Host-Test geprueft. Der Host-Teil steht unter
// GTA_ONBOARDING_HOST und wird in main_ps2.cpp erst nach den
// Zeichenhelfern (emitGlassPanel/drawUiText) eingebunden; die
// Spiel-Logik ruft die Vorwaerts-Deklarationen oben in main_ps2.cpp.
//
// Checkliste (nie blockierend, nur ein dezenter Streifen oben rechts
// unter der Geld/Uhr-Karte; fertig = komplett ausgeblendet):
//   0 ANMELDUNG ODER KUECHE ERLEDIGEN    (erste Tagesstation)
//   1 HOF VERLASSEN & HESEPE ERKUNDEN    (draussen im Dorf, y < -16)
//   2 IN DEN HEIM-BULLI EINSTEIGEN (DREIECK)
//   3 IM DORF EINKAUFEN ODER LIEFERN     (Dorf-Kauf oder Bulli-Abladung)
//   4 ERSTES UPGRADE AN WERKBANK KAUFEN  (Upgrade/Personal/Bulli-Umbau)
// Jeder Schritt zahlt einmalig +15 EUR und spielt SFX_UPGRADE; alle
// fuenf zahlen zusaetzlich einmalig +50 EUR und +5 RUF. Die 5-Bit-
// Maske liegt als onboardMask im CheckpointState (saveCheckpoint/
// loadCheckpoint in main_ps2.cpp), wie der GmpSave-Stand.
//
// Steuerung: R3 oeffnet/schliesst im Pause-Menue ein Glas-Overlay.
// R3 ist dort frei: das Pause-Menue belegt L1/R1 (Tabs), D-Pad,
// KREUZ, VIERECK, DREIECK, START und KREIS; R3 (Kamera) und die Hupe
// (L3/R3) sind nur im Spiel bzw. beim Fahren aktiv und im Pause-
// Pfad unerreichbar, weil updateGame dort vorzeitig zurueckkehrt.
#ifndef GTA_ONBOARDING_HELP_H
#define GTA_ONBOARDING_HELP_H

#include <stdio.h>
#include <string.h>

enum {
    GO_STEP_COUNT = 5,
    GO_STEP_EUR = 15,     // Start-Bonus je erledigtem Schritt
    GO_FINISH_EUR = 50,   // Abschluss-Bonus bei allen fuenf Schritten
    GO_FINISH_RUF = 5,
    GO_MASK_ALL = 31,     // Bits 0..4
    GO_REWARD_TTL = 3     // Sekunden Belohnungszeile im Tipp-Streifen
};

// ---- Zustand (Maske wird im CheckpointState gesichert) -------------
struct GtaOnboardState {
    unsigned int mask;    // Bit i = Schritt i erledigt
    int controlsOpen;     // 1 = Steuerungs-Overlay im Pause-Menue offen
    int rewardKind;       // 0 = keine, 1 = Schritt, 2 = Abschluss
    int rewardStep;       // Schritt der letzten Belohnung (0..4)
    float rewardTtl;      // Restzeit der Belohnungszeile in Sekunden
};
static GtaOnboardState gtaOnboardState;

// ---- Texte (volle ASCII-Sauberkeit, nur Grossbuchstaben) ------------
static inline const char* goStepTextAt(int i) {
    switch (i) {
    case 0: return "ANMELDUNG ODER KUECHE ERLEDIGEN";
    case 1: return "HOF VERLASSEN & HESEPE ERKUNDEN";
    case 2: return "IN DEN HEIM-BULLI EINSTEIGEN (DREIECK)";
    case 3: return "IM DORF EINKAUFEN ODER LIEFERN";
    case 4: return "ERSTES UPGRADE AN WERKBANK KAUFEN";
    default: return NULL;
    }
}
// Kurze Form fuer den einzeiligen Tipp-Streifen.
static const char *kGoTipText[5] = {
    "ANMELDUNG ERLEDIGEN",
    "HESEPE ERKUNDEN",
    "BULLI EINSTEIGEN (DREIECK)",
    "DORF-KAUF ODER LIEFERUNG",
    "UPGRADE WERKBANK KAUFEN"
};
// Steuerungs-Overlay: je Spalte 8 Eintraege, alle <= 34 Zeichen.
static const char *kGoControlsHead[2] = {"ZU FUSS", "HEIM-BULLI & MENUE"};
static const char *kGoControlsLeft[8] = {
    "L-STICK/D-PAD LAUFEN",
    "R-STICK UMSEHEN",
    "KREUZ INTERAGIEREN",
    "R2/R1 AKTION/WAFFE",
    "SELECT WAFFE/BUSSE",
    "L3 SPRINT",
    "DREIECK BULLI/UPGRADE",
    "START PAUSE"
};
static const char *kGoControlsRight[8] = {
    "R2/KREUZ GAS",
    "L2/VIERECK BREMSE/RUECKW",
    "L-STICK LENKEN",
    "R1 RADIO-SENDER",
    "L3/R3 HUPE",
    "KREIS KAMERA",
    "PAUSE L1/R1 TABS",
    "DREIECK SPEICHERN"
};

// ---- Reine Logik (mit Zustand als Parameter, testbar) ----------------
static void goReset(GtaOnboardState *s) {
    if (!s) return;
    s->mask = 0u;
    s->controlsOpen = 0;
    s->rewardKind = 0;
    s->rewardStep = -1;
    s->rewardTtl = 0.0f;
}
static int goStepIsDone(const GtaOnboardState *s, int step) {
    if (!s || step < 0 || step >= GO_STEP_COUNT) return 0;
    return (s->mask & (1u << step)) != 0u ? 1 : 0;
}
static int goDoneCount(const GtaOnboardState *s) {
    int n = 0;
    int i;
    if (!s) return 0;
    for (i = 0; i < GO_STEP_COUNT; i++)
        if (goStepIsDone(s, i)) n++;
    return n;
}
// Erster offener Schritt in der Reihenfolge 0..4, sonst -1 (fertig).
static int goActiveStep(const GtaOnboardState *s) {
    int i;
    if (!s) return -1;
    for (i = 0; i < GO_STEP_COUNT; i++)
        if (!(s->mask & (1u << i))) return i;
    return -1;
}
static int goIsFinished(const GtaOnboardState *s) {
    return s && (s->mask & (unsigned int)GO_MASK_ALL)
        == (unsigned int)GO_MASK_ALL ? 1 : 0;
}
// Schritt abschliessen. Rueckgabe: 2 = letzter Schritt (Abschluss-
// Bonus faellig), 1 = Schritt erledigt (Schritt-Bonus faellig),
// 0 = schon erledigt oder ungueltig (kein Bonus, kein Doppelzaehlen).
static int goApplyStep(GtaOnboardState *s, int step) {
    unsigned int bit;
    if (!s || step < 0 || step >= GO_STEP_COUNT) return 0;
    bit = 1u << step;
    if (s->mask & bit) return 0;
    s->mask |= bit;
    s->rewardStep = step;
    s->rewardTtl = (float)GO_REWARD_TTL;
    if ((s->mask & (unsigned int)GO_MASK_ALL)
        == (unsigned int)GO_MASK_ALL) {
        s->rewardKind = 2;
        return 2;
    }
    s->rewardKind = 1;
    return 1;
}
// Belohnungszeile altern lassen; danach gilt wieder der Tipp.
static void goTickState(GtaOnboardState *s, float dt) {
    if (!s) return;
    if (dt < 0.0f) dt = 0.0f;
    if (s->rewardTtl > 0.0f) {
        s->rewardTtl -= dt;
        if (s->rewardTtl <= 0.0f) {
            s->rewardTtl = 0.0f;
            s->rewardKind = 0;
            s->rewardStep = -1;
        }
    }
}
// Streifen sichtbar, solange die Checkliste laeuft oder eine
// Belohnungszeile frisch ist; nach dem Abschluss blendet sie sich
// mit Ablauf der Belohnungszeile komplett aus.
static int goTipVisible(const GtaOnboardState *s) {
    if (!s) return 0;
    if (s->rewardKind != 0 && s->rewardTtl > 0.0f) return 1;
    return goIsFinished(s) ? 0 : 1;
}
// Eine kompakte Zeile: frische Belohnung vor dem naechsten Tipp.
static void goTipLine(const GtaOnboardState *s, char *buf, int cap) {
    int act;
    if (!buf || cap <= 0) return;
    buf[0] = 0;
    if (!s) return;
    if (s->rewardKind == 2 && s->rewardTtl > 0.0f) {
        snprintf(buf, cap, "EINFUEHRUNG ABGESCHLOSSEN!");
        return;
    }
    if (s->rewardKind == 1 && s->rewardTtl > 0.0f) {
        snprintf(buf, cap, "SCHRITT OK: +%d EUR", GO_STEP_EUR);
        return;
    }
    act = goActiveStep(s);
    if (act < 0) return;
    snprintf(buf, cap, "TIPP %d/5: %s", act + 1, kGoTipText[act]);
}
// Steuerungs-Overlay umschalten oder zwangsweise schliessen.
static void goControlsToggleState(GtaOnboardState *s) {
    if (!s) return;
    s->controlsOpen = s->controlsOpen ? 0 : 1;
}
static void goControlsCloseState(GtaOnboardState *s) {
    if (s) s->controlsOpen = 0;
}
// Overlay-Zeile: Spalte 0/1, Zeile 0 = Ueberschrift, 1..8 = Eintraege.
// Rueckgabe 1 bei gueltiger Zeile, sonst 0 (buf bleibt leer).
static int goControlsLine(int col, int row, char *buf, int cap) {
    const char *src = NULL;
    if (!buf || cap <= 0) return 0;
    buf[0] = 0;
    if (col == 0) {
        if (row == 0) src = kGoControlsHead[0];
        else if (row >= 1 && row <= 8) src = kGoControlsLeft[row - 1];
    } else if (col == 1) {
        if (row == 0) src = kGoControlsHead[1];
        else if (row >= 1 && row <= 8) src = kGoControlsRight[row - 1];
    }
    if (!src) return 0;
    snprintf(buf, cap, "%s", src);
    return 1;
}
// ---- Checkpoint: nur die 5-Bit-Maske reist im CheckpointState -------
static unsigned int goPackMask(const GtaOnboardState *s) {
    if (!s) return 0u;
    return s->mask & (unsigned int)GO_MASK_ALL;
}
static void goUnpackMask(GtaOnboardState *s, unsigned int mask) {
    if (!s) return;
    goReset(s); // Overlay startet nach dem Laden geschlossen
    s->mask = mask & (unsigned int)GO_MASK_ALL;
}

#ifdef GTA_ONBOARDING_HOST
// ---- Host-Anbindung (main_ps2.cpp definiert GTA_ONBOARDING_HOST) ----
// Braucht vorher: geld/ruf, checkpoint (CheckpointState mit
// onboardMask), creditGeldNow, sfxPlay, mgLedgerAddIncome und die
// Zeichenhelfer emitGlassPanel/emitScreenQuadA/drawUiText/
// drawUiTextFit/drawUiTextCentered mit qword_t.
static void goPersistSave(void) {
    checkpoint.onboardMask = (int)goPackMask(&gtaOnboardState);
}
static void goPersistLoad(void) {
    goUnpackMask(&gtaOnboardState, (unsigned int)checkpoint.onboardMask);
}
static void goTick(float dt) {
    goTickState(&gtaOnboardState, dt);
}
// R3-Druck im Pause-Menue (Taste ist dort frei, siehe Kopf): das
// Overlay oeffnet oder schliesst; andere Pause-Tasten bleiben zu.
static void goPauseKey(int r3Pressed) {
    if (r3Pressed) goControlsToggleState(&gtaOnboardState);
}
// Pause wird geschlossen (START/KREIS oder DREIECK ins Hauptmenue):
// das Overlay geht mit zu und startet beim naechsten Oeffnen aus.
static void goControlsClose(void) {
    goControlsCloseState(&gtaOnboardState);
}
// Schritt erledigen: einmalig +15 EUR (exakt ueber creditGeldNow,
// ohne Meilenstein-Aufschlag) und SFX_UPGRADE; der letzte offene
// Schritt legt einmalig +50 EUR und +5 RUF obendrauf. Wiederholung
// desselben Schritts zahlt nichts und spielt keinen Ton.
static void goCompleteStep(int step) {
    int rc = goApplyStep(&gtaOnboardState, step);
    if (rc == 0) return;
    creditGeldNow(GO_STEP_EUR);
    mgLedgerAddIncome(GO_STEP_EUR);
    if (rc == 2) {
        creditGeldNow(GO_FINISH_EUR);
        mgLedgerAddIncome(GO_FINISH_EUR);
        ruf += GO_FINISH_RUF;
        if (ruf > 100) ruf = 100;
        if (ruf < 0) ruf = 0;
    }
    sfxPlay(SFX_UPGRADE);
    printf("onboard step=%d done=%d geld=%d ruf=%d\n", step,
           goDoneCount(&gtaOnboardState), geld, ruf);
    fflush(stdout);
}

// Dezenter Tipp-Streifen oben rechts (452..630 x 136..156): Er liegt
// unter der Geld/Uhr-Karte und unter den Pillenzeilen fuer Schmutz,
// Flow/Express und Fahndung (enden bei y=134), darum beruehrt er
// keine andere Karte. Der Aufrufer in main_ps2.cpp zeichnet ihn nur
// im Spiel ohne Pause/Modal und nicht beim Fahren.
static void goDrawTip(qword_t **q) {
    char buf[48];
    int reward;
    if (!goTipVisible(&gtaOnboardState)) return;
    goTipLine(&gtaOnboardState, buf, (int)sizeof(buf));
    if (!buf[0]) return;
    reward = (gtaOnboardState.rewardKind != 0
              && gtaOnboardState.rewardTtl > 0.0f) ? 1 : 0;
    if (reward) emitGlassPanel(q, 452.0f, 136.0f, 178.0f, 20.0f,
                               255, 210, 90);
    else emitGlassPanel(q, 452.0f, 136.0f, 178.0f, 20.0f,
                        110, 200, 190);
    if (reward)
        drawUiTextFit(q, 460.0f, 140.0f, buf, 255, 210, 90, 162.0f, 0.95f);
    else
        drawUiTextFit(q, 460.0f, 140.0f, buf, 235, 240, 245, 162.0f, 0.85f);
}

// Steuerungs-Overlay (R3 im Pause-Menue): dunkle Abdeckung ueber dem
// Pause-Panel, Glaskarte 30..610 x 48..400, zwei Spalten zu je acht
// Eintraegen. Aufruf nur bei offenem Pause-Menue ohne Modal.
static void goDrawControls(qword_t **q) {
    float px = 30.0f, py = 48.0f, pw = 580.0f, ph = 352.0f;
    char buf[40];
    int col, row;
    if (!gtaOnboardState.controlsOpen) return;
    emitScreenQuadA(q, 0.0f, 0.0f, 640.0f, 448.0f, 6, 8, 14, 110);
    emitGlassPanel(q, px, py, pw, ph, 255, 210, 90);
    drawUiTextCentered(q, 320.0f, py + 14.0f,
                       "STEUERUNG (PS2 DUALSHOCK 2)",
                       255, 210, 90, 1.35f);
    emitScreenQuadA(q, px + 24.0f, py + 44.0f, pw - 48.0f, 2.0f,
                    205, 45, 50, 255);
    emitScreenQuadA(q, 319.0f, py + 56.0f, 2.0f, 228.0f,
                    150, 160, 175, 180);
    for (col = 0; col < 2; col++) {
        float cx = col == 0 ? px + 24.0f : px + 308.0f;
        if (goControlsLine(col, 0, buf, (int)sizeof(buf)))
            drawUiText(q, cx, py + 54.0f, buf, 255, 210, 90, 1.15f);
        for (row = 1; row <= 8; row++) {
            if (!goControlsLine(col, row, buf, (int)sizeof(buf)))
                continue;
            drawUiTextFit(q, cx, py + 54.0f + (float)row * 26.0f, buf,
                          235, 240, 245, 256.0f, 1.05f);
        }
    }
    drawUiTextCentered(q, 320.0f, py + ph - 28.0f,
                       "R3 = SCHLIESSEN . START = PAUSE ZU",
                       170, 230, 255, 0.9f);
}
#endif // GTA_ONBOARDING_HOST

#endif // GTA_ONBOARDING_HELP_H
