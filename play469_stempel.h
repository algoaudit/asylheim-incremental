// play469_stempel.h - STEMPEL-P0: Laufzeit-Geruuest der Story-Linie.
// Nur Zustand, Defaults und Normalisierung. Keine Gameplay-Logik.
// Daten (Akte, Endings, Events, Balance) kommen aus play469_stempel_data.h,
// erzeugt von stempel/gen_stempel.py aus stempel/stempel_story.json.
// C++98, keine Exceptions, kein STL, keine dynamische Allokation.
#ifndef PLAY469_STEMPEL_H
#define PLAY469_STEMPEL_H

#include "play469_stempel_data.h"

enum { STEMPEL_STATE_VERSION = 1 };
enum { STEMPEL_SCHIMPFWORT_STANDARD = 1 }; // Stufe "Asylheim"

struct StempelState {
    unsigned int version;     // STEMPEL_STATE_VERSION; 0 = alter Stand
    int akt;                  // 0..7
    unsigned int storyFlags;  // Bitmaske, Zuordnung folgt in P1+
    int chaos;                // 0..100, Start 10
    int leichen;              // >= 0
    int beamtenpunkte;        // >= 0
    int schimpfwortstufe;     // 0..2, Standard 1 ("Asylheim")
    int prestigeAnzahl;       // >= 0, beendete Amtsperioden
    unsigned int endingMaske; // Bit je Ending-Index in kStempelEndings
    int gesamtumsatz;         // Euro, >= 0 (fuer Prestige/Beamtenpunkte)
    int amtsbonus;            // >= 0, 0 = keiner gewuerfelt
    int amtsfluch;            // >= 0, 0 = keiner gewuerfelt
    int ngPlus;               // 0 oder 1 ("Endlos-Amt")
    int hermannBegegnungen;   // 0..7
    int bossSiege;            // >= 0
};

static int stempelClampInt(int wert, int lo, int hi) {
    return wert < lo ? lo : (wert > hi ? hi : wert);
}

static StempelState stempelDefaultState(void) {
    StempelState s;
    s.version = STEMPEL_STATE_VERSION;
    s.akt = 0;
    s.storyFlags = 0;
    s.chaos = STEMPEL_START_CHAOS;
    s.leichen = STEMPEL_START_LEICHEN;
    s.beamtenpunkte = 0;
    s.schimpfwortstufe = STEMPEL_SCHIMPFWORT_STANDARD;
    s.prestigeAnzahl = 0;
    s.endingMaske = 0;
    s.gesamtumsatz = 0;
    s.amtsbonus = 0;
    s.amtsfluch = 0;
    s.ngPlus = 0;
    s.hermannBegegnungen = 0;
    s.bossSiege = 0;
    return s;
}

// Alte oder leere Staende (version 0 oder unbekannt) bekommen die Defaults.
// Bekannte Staende werden nur geklemmt, vorhandene Werte bleiben.
static void stempelNormalizeState(StempelState *st) {
    if (!st) return;
    if (st->version != (unsigned int)STEMPEL_STATE_VERSION) {
        *st = stempelDefaultState();
        return;
    }
    st->akt = stempelClampInt(st->akt, 0, STEMPEL_AKTE_ANZAHL - 1);
    st->chaos = stempelClampInt(st->chaos, 0, 100);
    st->schimpfwortstufe = stempelClampInt(st->schimpfwortstufe, 0, 2);
    st->ngPlus = stempelClampInt(st->ngPlus, 0, 1);
    st->hermannBegegnungen = stempelClampInt(st->hermannBegegnungen, 0, 7);
    if (st->leichen < 0) st->leichen = 0;
    if (st->beamtenpunkte < 0) st->beamtenpunkte = 0;
    if (st->prestigeAnzahl < 0) st->prestigeAnzahl = 0;
    if (st->gesamtumsatz < 0) st->gesamtumsatz = 0;
    if (st->amtsbonus < 0) st->amtsbonus = 0;
    if (st->amtsfluch < 0) st->amtsfluch = 0;
    if (st->bossSiege < 0) st->bossSiege = 0;
}

static int stempelFlagGet(const StempelState *st, unsigned int bit) {
    if (!st || bit >= 32) return 0;
    return (st->storyFlags & (1u << bit)) ? 1 : 0;
}

static void stempelFlagSet(StempelState *st, unsigned int bit) {
    if (!st || bit >= 32) return;
    st->storyFlags |= (1u << bit);
}

static void stempelFlagClear(StempelState *st, unsigned int bit) {
    if (!st || bit >= 32) return;
    st->storyFlags &= ~(1u << bit);
}

static void stempelAddChaos(StempelState *st, int delta) {
    if (!st) return;
    st->chaos = stempelClampInt(st->chaos + delta, 0, 100);
}

// Text eines Events fuer die gewuenschte Schimpfwortstufe (0..2).
static const char *stempelEventText(const StempelEventData *ev, int stufe) {
    if (!ev) return "";
    if (stufe <= 0) return ev->textStufe0;
    if (stufe >= 2) return ev->textStufe2;
    return ev->textStufe1;
}

// Einzige globale Instanz (Header wird nur in play469_main.cpp eingebunden).
static StempelState gStempel = stempelDefaultState();

#endif // PLAY469_STEMPEL_H
