// gta_difficulty_mode.h - Spielmodi / Schwierigkeitsgrade
// (ENTSPANNT / STANDARD / HERAUSFORDERUNG) als reine Multiplikator-
// Regeln, C++98 (ee-g++ 3.2.3), ohne STL, ohne Heap. Wird in
// main_ps2.cpp oben eingebunden; die Aufrufe dort tragen die Marke
// GTA-DIFFICULTY HOOK. STANDARD (1) ist der Default und liefert
// ueberall exakt 1.0f bzw. das bisherige Startgeld (60 EUR), das
// Spielverhalten bleibt dann unveraendert.
//
// Faktoren je Modus:
//   0 ENTSPANNT:      Abgabe x0.65, Einnahmen/Passiv x1.25,
//                     Bedarfsverfall x0.65, Druck x0.60, Start 120 EUR
//   1 STANDARD:       alle Faktoren 1.0f, Start 60 EUR (wie bisher)
//   2 HERAUSFORDERUNG: Abgabe x1.35, Einnahmen x0.90,
//                     Bedarfsverfall x1.25, Druck x1.35,
//                     Prestige-Bonus +25 %, Start 60 EUR
// Druck = Tempo der Beschwerde-Uhr (errIn): hoeher = Beschwerden
// kommen schneller. Der Prestige-Bonus wird nur auf den bereits
// verdienten Prestige-Anteil (Musterheim-Stufe) aufgeschlagen.
#ifndef GTA_DIFFICULTY_MODE_H
#define GTA_DIFFICULTY_MODE_H

// Aktiver Modus (0..2); Default 1 = STANDARD. Einzige globale
// Variable dieses Moduls (Ein-Uebersetzungseinheit in main_ps2.cpp).
static int gtaDiffMode = 1;

static int gtaDiffClamp(int m) {
    if (m < 0) return 0;
    if (m > 2) return 2;
    return m;
}

static int gtaDiffCurrent(void) { return gtaDiffClamp(gtaDiffMode); }

static void gtaDiffSet(int m) { gtaDiffMode = gtaDiffClamp(m); }

// Menue-Wechsel mit Umschlag: Schritt 0->1->2->0 (Links/Rechts).
static int gtaDiffStep(int m, int dir) {
    int n = gtaDiffClamp(m) + dir;
    while (n < 0) n += 3;
    while (n > 2) n -= 3;
    return n;
}

static const char *gtaDiffLabel(int m) {
    if (gtaDiffClamp(m) == 0) return "ENTSPANNT";
    if (gtaDiffClamp(m) == 2) return "HERAUSFORDERUNG";
    return "STANDARD";
}

// Kurzbeschreibung fuer das Hauptmenue (ASCII, hoechstens 46 Zeichen).
static const char *gtaDiffHint(int m) {
    if (gtaDiffClamp(m) == 0)
        return "ABGABE X0.65 . EINNAHMEN X1.25 . START 120";
    if (gtaDiffClamp(m) == 2)
        return "ABGABE X1.35 . EINNAHMEN X0.90 . PRESTIGE +25%";
    return "WIE BISHER . ALLES X1.0 . START 60";
}

// Wochenabgabe: Steuerbussen der Wochenpruefung (und Landkreis-Busse).
static float gtaDiffTaxMult(int m) {
    if (gtaDiffClamp(m) == 0) return 0.65f;
    if (gtaDiffClamp(m) == 2) return 1.35f;
    return 1.0f;
}

// Einnahmen und Passiv-Einkommen (addGeld und Personal-Passiv).
static float gtaDiffIncomeMult(int m) {
    if (gtaDiffClamp(m) == 0) return 1.25f;
    if (gtaDiffClamp(m) == 2) return 0.90f;
    return 1.0f;
}

// Bedarfsverfall der Beduerfnis-Pyramide je Sekunde.
static float gtaDiffDecayMult(int m) {
    if (gtaDiffClamp(m) == 0) return 0.65f;
    if (gtaDiffClamp(m) == 2) return 1.25f;
    return 1.0f;
}

// Druck: Tempo der Beschwerde-Uhr (errIn) der Bewohner.
static float gtaDiffPressureMult(int m) {
    if (gtaDiffClamp(m) == 0) return 0.60f;
    if (gtaDiffClamp(m) == 2) return 1.35f;
    return 1.0f;
}

// Prestige-Bonus (nur HERAUSFORDERUNG): verdiente Prestige-Anteile
// werden mit diesem Faktor weitergerechnet (+25 % auf den Bonus).
static float gtaDiffPrestigeMult(int m) {
    if (gtaDiffClamp(m) == 2) return 1.25f;
    return 1.0f;
}

// Startgeld bei "Neues Spiel": ENTSPANNT 120 EUR, sonst bisherige 60.
static int gtaDiffStartGeld(int m) {
    if (gtaDiffClamp(m) == 0) return 120;
    return 60;
}

// Betrag (EUR) mit Faktor skalieren, kaufmaennisch gerundet.
// Null und Negative bleiben unveraendert; positive Betraege bleiben
// mindestens 1. Faktor 1.0f (STANDARD) ist exakt die Identitaet.
static int gtaDiffScaleAmt(int amt, float mult) {
    int v;
    if (amt <= 0) return amt;
    v = (int)((float)amt * mult + 0.5f);
    if (v < 1) v = 1;
    return v;
}

// Zusatz-EUR auf einen bereits verdienten Prestige-Bonus:
// HERAUSFORDERUNG +25 % des Bonus (gerundet), sonst 0 EUR.
static int gtaDiffPrestigeExtraFuer(int bonusAmt, int m) {
    if (bonusAmt <= 0) return 0;
    return (int)((float)bonusAmt * (gtaDiffPrestigeMult(m) - 1.0f) + 0.5f);
}

#endif // GTA_DIFFICULTY_MODE_H
