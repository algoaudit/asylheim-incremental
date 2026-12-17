#ifndef FEAT_518BC_H
#define FEAT_518BC_H
// 518b+c: Sprinttempo (518b) und weicher Steuerdialog (518c), Spur H.
// Reine Logik + Zustand ohne Spiel-Globals. Stackt auf 518a (feat_518.h),
// funktioniert aber auch auf reiner Basis (keine 518a-Hilfe wird benutzt).
//
// 518c: Der Steuerdialog (MODAL_TAX) haelt die Welt nicht mehr an. Er
// bleibt modal angezeigt (512-Zonen/Gates unveraendert), aber updateGame
// laeuft weiter: NPCs, Uhr und Systeme ticken, die Figur steht (jumpBound)
// und alle Aktionsknopfe gehen ans Fenster (L2=Betreuer, KREUZ=weiter).
// Die Beschwerde war schon immer ein Sticky-Banner ohne Weltstopp und
// bleibt unveraendert; sie oeffnet wie bisher nach dem Steuerdialog.
// 518b: Sprint 5,9 m/s statt 4,4 (Gehen 3,4), Ausdauer leert in ~10 s (543 W3.1b).
#include <math.h>

// --- 518b: Sprint -----------------------------------------------------------
static const float kH518bcSprintTempo = 5.9f;      // m/s (vorher 4,4); 527b W6: nur noch Altstand pV30r_main liest ihn, Schiffsweg nutzt k527SprintTempo
static const float kH518bcSprintDrainSek = 10.0f;   // Ausdauer-Vorrat beim Sprinten (543 W3.1b: 10 s statt 6,5 s)
static const float kH518bcStaminaRegenLauf = 0.38f; // je Sekunde beim Gehen
static const float kH518bcStaminaRegenStand = 0.5f; // je Sekunde im Stand

// Ausdauer-Schritt wie im Hauptcode, nur mit den 518b-Raten. Kaffee-Boost
// sprintet ohne Verbrauch; Sprint nur mit moving (Aufrufer liefert das).
static float h518bcStaminaStep(float stamina, int sprinting, int coffeeBoost,
                               int moving, float dt) {
    if (sprinting && !coffeeBoost) {
        stamina -= dt / kH518bcSprintDrainSek;
    } else {
        stamina += dt * (moving ? kH518bcStaminaRegenLauf
                                : kH518bcStaminaRegenStand);
    }
    if (stamina < 0.0f) stamina = 0.0f;
    if (stamina > 1.0f) stamina = 1.0f;
    return stamina;
}

// --- 518c: weicher Steuerdialog --------------------------------------------
// Zustand: 1 = Steuerdialog weich offen (beim Oeffnen von runTaxAudit
// gesetzt, von confirmTaxAudit geloescht). Selbstheilung je Frame:
// kein Modal oder andere Modalart -> weich aus. Ein harter Steuerdialog
// (soft=0 beim Oeffnen, Alt-Pfad) bleibt hart und unberuehrt.
static int g518bcTaxSoft = 0;

static int h518bcSoftStep(int soft, int modal, int kindIsTax) {
    if (!modal || !kindIsTax) return 0;
    return soft ? 1 : 0;
}

#endif /* FEAT_518BC_H */
