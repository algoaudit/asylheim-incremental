// gta_story_missions.h - Bramsche-Hesepe Story-Ausbau (Kapitel 1..15),
// Bewohner-Mikro-Aufgaben und Hilfs-Serien-Multiplikator (PS2, C++98).
//
// Eigenstaendige Kopfdatei ohne Engine-Abhaengigkeiten: reine Logik fuer
// den erweiterten Kapitelbogen, die dynamischen Mikro-Aufgaben der
// Bewohner und die Serien-/Prestige-Multiplikatoren. Die Hauptdatei
// (main_ps2.cpp) verdrahtet nur: sie fuellt je Bildfolge einen
// GtaStorySnap aus den Live-Spielwerten, ruft die Tick-/Aktions-Funktionen
// und zeigt die HUD-Zeilen. Alle Regeln, Schwellen und Belohnungen
// stehen hier (Lua-CFG in scripts.lua ueberschreibt die Standardwerte).
//
// Kapitelbogen: Die Kapitel 1..10 (Index 0..9) laufen parallel zu den
// zehn Missionen der Hauptdatei (gleiche Reihenfolge, gleiches Bit in
// missionMask) und zahlen keine zweite Belohnung. Die Kapitel 11..15
// (Index 10..14) sind die neuen Midgame-/Endgame-Ziele mit Belohnung.
// Abschluss des Kapitels 15 schaltet den dauerhaften HEIM-MEISTER-
// Prestige-Bonus von +15 % frei.
//
// Mikro-Aufgaben: Ein namentlich bekannter Bewohner stellt alle
// ~150 s (CFG) eine kurze, gewaltfreie Bitte. Die Aufgabe laeuft nie
// ueber ein Modal, die Synagoge, das Roulette oder die Kartoffelpflicht
// (die Hauptdatei meldet blockiert = 1, dann pausieren Start und
// Zeitlimit). Erledigt wird sie durch die zum Wunsch passende Tat im
// Spiel (Station, Papiere, Inventar, Dorfeinkauf, Bulli-Abladung).
// Erledigung zahlt sofort EUR und Ruf (Basiswerte hier), hebt die
// Hilfs-Serie (0..6, je Schritt +5 %, hoechstens x1.30) und wird im
// Geld des Spielers mit Serien- und Prestige-Faktor verrechnet.
// Zeitablauf setzt die Serie nur sanft auf 0 zurueck.
#ifndef GTA_STORY_MISSIONS_H
#define GTA_STORY_MISSIONS_H

#include <cstddef> // NULL (C++98)

// ---- CFG-Standardwerte (scripts.lua: mikro_*, kapitel11..15) -------
// Die Hauptdatei liest die Lua-Werte und schreibt sie in diese
// Variablen; ohne Lua gelten die ruhigen Standards hier.
static float gtaCfgMicroIntervall = 150.0f; // Sekunden zwischen Aufgaben
static float gtaCfgMicroDauer = 90.0f;      // Zeitlimit je Aufgabe
static float gtaCfgMicroErster = 45.0f;     // erste Aufgabe nach dem Start
static int gtaCfgCh11Kaeufe = 3;            // Kap. 11: Dorfeinkaeufe noetig
static int gtaCfgCh11Ruf = 72;              // Kap. 11: Ruf-Schwelle
static int gtaCfgCh13Need = 70;             // Kap. 13: Bedarfs-Schnitt
static int gtaCfgCh14Ruf = 85;             // Kap. 14: Ruf-Schwelle
static int gtaCfgCh14Geld = 500;            // Kap. 14: Kassen-Schwelle (EUR)
static int gtaCfgCh14Upgrades = 3;          // Kap. 14: Upgrade-Stufen gesamt
static int gtaCfgCh15Geld = 1500;           // Kap. 15: Kassen-Schwelle (EUR)
static int gtaCfgCh15Mikro = 8;             // Kap. 15: Mikro-Aufgaben noetig

#define GTA_STORY_CHAPTERS 15      // Kapitel 1..15 gesamt
#define GTA_STORY_EXT_START 10     // Index von Kapitel 11 (erster Ausbau)
#define GTA_MICRO_KINDS 8          // Vorlagen der Mikro-Aufgaben
#define GTA_MICRO_NAMES 8          // Bewohner-Namen fuer die Bitten
#define GTA_MICRO_STREAK_MAX 6     // Hilfs-Serie 0..6 (je Schritt +5 %)

// ---- Spielstand des Story-Ausbaus (Checkpoint-Felder in der Hauptdatei)
struct GtaStoryState {
    int chapterExt;       // naechstes aktives Kapitel (0..14), 15 = fertig
    int streak;           // Hilfs-Serie 0..6
    int meisterPrestige;  // 1 = HEIM-MEISTER aktiv (dauerhaft +15 %)
    int hesepeBuys;       // Dorfeinkaeufe gesamt (Kapitel 11)
    int microDone;        // erledigte Mikro-Aufgaben gesamt
    int microSpawned;     // gestartete Mikro-Aufgaben gesamt
    int dailyFullSeen;    // voller Tageskreis schon erlebt (Kapitel 12)
    int microActive;      // 1 = Mikro-Aufgabe laeuft gerade
    int microKind;        // Vorlage der laufenden Aufgabe (0..7)
    int microNameIdx;     // Bewohner-Index der laufenden Aufgabe (0..7)
    float microTimeLeft;  // Restsekunden der laufenden Aufgabe
    float microNextIn;    // Sekunden bis zur naechsten Aufgabe
    unsigned int rng;     // kleiner Zufallsgeber (xorshift)
};

// ---- Momentaufnahme der Live-Spielwerte (von der Hauptdatei gefuellt)
struct GtaStorySnap {
    unsigned int missionMask; // Bit i (0..9) = Mission i fertig
    int ruf;                  // aktueller Ruf
    int geld;                 // aktuelles Geld (EUR)
    int tagesCount;           // erledigte Stationen im laufenden Kreis
    int activeComplaints;     // offene Beschwerden
    float needAvg;            // Schnitt der Bedarfs-Pyramide (0..100)
    int kitchenStock;         // Essensvorrat der Kueche
    int staffSum;             // Personal-Stufen gesamt (Laeden 0..3 je Rolle)
    int upgradeSum;           // Upgrade-Stufen gesamt (Laeden 0..3 je Ausbau)
};

// Eindeutige Instanz der Hauptdatei (Verdrahtung in main_ps2.cpp;
// die Kopfdatei wird im Spiel nur von dieser einen Datei gelesen).
GtaStoryState gtaStoryState;

// ---- Kapitel 1..15: Titel und Belohnungen des Ausbaus ---------------
// Index 0..9 spiegeln die zehn Missionen (Tageskreis, Betreuer,
// Dorflieferung, Steuerwoche, Upgrade, Synagoge, Kredit, Betten,
// zweite Steuerwoche, Legende) mit denselben Titeln wie dort.
static const char *kGtaChapterTitel[GTA_STORY_CHAPTERS] = {
    "TAGESKREIS", "BETREUER", "DORF-LIEFERUNG", "STEUERWOCHE", "UPGRADE",
    "SYNAGOGE SICHERN", "KREDIT TILGEN", "BETTEN-AUSBAU",
    "STEUERWOCHE 2 SAUBER", "HESEPE-LEGENDE", "HESEPE-INTEGRATION",
    "LANDKREIS-AUDIT", "NACHBARSCHAFTSFEST", "MUSTERHEIM",
    "HEIM-MEISTER-FINALE"};
// Belohnungen nur fuer die neuen Kapitel 11..15 (Index 10..14 der
// Arrays unten: EUR gut, EUR gut). Die Kapitel 1..10 zahlen nichts
// extra, weil die Missionen dort bereits zahlen.
static const int kGtaChapterGeld[5] = {40, 50, 60, 80, 150}; // Kap. 11..15
static const int kGtaChapterRuf[5] = {3, 3, 4, 4, 6};        // Kap. 11..15

// ---- Mikro-Aufgaben: acht Vorlagen ----------------------------------
// Die Hauptdatei meldet Taten mit Aktion + Zahlenwert:
//   Station  (1): Wert = Stations-Index 0..5 wie in den Tagesstationen
//                 (0 Aufnahme, 1 Schlafen, 2 Essen, 3 Duschen,
//                  4 Reinigung, 5 Beratung)
//   Papiere  (2): Wert egal (Papierarbeit eines Bewohners fertig)
//   Inventar (3): Wert = Inventar-Index (0 Kaffee, 1 Verband, ...)
//   Dorfeinkauf (4): Wert egal (Kauf in einem Hesepe-Laden)
//   Bulli    (5): Wert egal (Kofferraum am Heim abgeladen)
// Jede Vorlage akzeptiert ihren Haupt-Wert und optional einen zweiten
// (aktionParam2, -1 = kein zweiter). Belohnungs-Basen liegen immer in
// 18..38 EUR und 3..5 Ruf; Multiplikatoren kommen erst beim Auszahlen
// in der Hauptdatei dazu.
enum {
    GTA_MICRO_ACT_STATION = 1,
    GTA_MICRO_ACT_PAPER = 2,
    GTA_MICRO_ACT_INV = 3,
    GTA_MICRO_ACT_VILLAGE = 4,
    GTA_MICRO_ACT_BULLI = 5
};
struct GtaMicroVorlage {
    const char *kurz;     // HUD-Kurztext der Bitte
    int aktion;           // noetige Tat (GTA_MICRO_ACT_*)
    int aktionParam;      // Haupt-Wert der Tat (Station/Inventar)
    int aktionParam2;     // zweiter akzeptierter Wert, -1 = keiner
    int geldMin, geldMax; // Basis-Belohnung in EUR
    int rufMin, rufMax;   // Basis-Belohnung in Ruf
};
static const GtaMicroVorlage kGtaMicroVorlage[GTA_MICRO_KINDS] = {
    // kurz, Aktion, Wert, Wert2, EUR von-bis, Ruf von-bis
    {"WARME MAHLZEIT", GTA_MICRO_ACT_STATION, 2, -1, 18, 24, 3, 4},
    {"KAFFEE ODER VERBAND", GTA_MICRO_ACT_INV, 0, 1, 20, 26, 3, 4},
    {"BERATUNG GUT?", GTA_MICRO_ACT_STATION, 5, -1, 22, 28, 4, 5},
    {"DORM+WC SAUBER", GTA_MICRO_ACT_STATION, 4, 3, 18, 25, 3, 4},
    {"MARKT-EINKAUF", GTA_MICRO_ACT_VILLAGE, 0, -1, 26, 34, 3, 4},
    {"BULLI ENTLADEN", GTA_MICRO_ACT_BULLI, 0, -1, 30, 38, 4, 5},
    {"FRISCHE BETTWAESCHE", GTA_MICRO_ACT_STATION, 1, -1, 20, 27, 3, 3},
    {"FORMULAR ZEICHNEN", GTA_MICRO_ACT_PAPER, 0, -1, 24, 32, 4, 4}};
// Bewohner mit Namen bitten um Hilfe (Namen aus dem Heim und dem Dorf).
static const char *kGtaMicroNamen[GTA_MICRO_NAMES] = {
    "LEYLA", "TARIK", "PRIYA", "ARJUN", "OMAR", "SARA", "MIRIAM", "YUSUF"};

// ---- Kleiner Zufallsgeber (xorshift, ohne Bibliotheks-Zugriff) -------
inline unsigned int gtaStoryRand(GtaStoryState *st) {
    if (st == NULL) return 1u;
    unsigned int x = st->rng;
    if (x == 0u) x = 2654435769u; // Startwert, falls nie initialisiert
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    st->rng = x;
    return x;
}
// Ganzzahl im Bereich [lo, hi] (beide Grenzen inklusive).
inline int gtaStoryRandBereich(GtaStoryState *st, int lo, int hi) {
    if (hi < lo) { int t = lo; lo = hi; hi = t; }
    if (hi == lo) return lo;
    unsigned int spanne = (unsigned int)(hi - lo + 1);
    return lo + (int)(gtaStoryRand(st) % spanne);
}

// ---- Multiplikatoren: Hilfs-Serie (x1.00..x1.30) und Prestige (x1.15)
inline float storyStreakMultFor(int streak) {
    if (streak < 0) streak = 0;
    if (streak > GTA_MICRO_STREAK_MAX) streak = GTA_MICRO_STREAK_MAX;
    return 1.0f + 0.05f * (float)streak;
}
inline float storyPrestigeMultFor(int meisterPrestige) {
    return meisterPrestige != 0 ? 1.15f : 1.0f;
}
inline float storyStreakMult(const GtaStoryState *st) {
    return st == NULL ? 1.0f : storyStreakMultFor(st->streak);
}
inline float storyPrestigeMult(const GtaStoryState *st) {
    return st == NULL ? 1.0f : storyPrestigeMultFor(st->meisterPrestige);
}
// Serien- und Prestige-Faktor zusammen (Meilenstein-Faktor der
// Hauptdatei kommt beim Auszahlen noch dazu).
inline float storyCombinedMult(const GtaStoryState *st) {
    return storyStreakMult(st) * storyPrestigeMult(st);
}

// ---- Stand initialisieren und auf gueltige Bereiche zwingen ----------
inline void storyStateInit(GtaStoryState *st) {
    if (st == NULL) return;
    st->chapterExt = 0;
    st->streak = 0;
    st->meisterPrestige = 0;
    st->hesepeBuys = 0;
    st->microDone = 0;
    st->microSpawned = 0;
    st->dailyFullSeen = 0;
    st->microActive = 0;
    st->microKind = 0;
    st->microNameIdx = 0;
    st->microTimeLeft = 0.0f;
    st->microNextIn = gtaCfgMicroErster;
    st->rng = 2654435769u;
}
inline void storyStateSanitize(GtaStoryState *st) {
    if (st == NULL) return;
    if (st->chapterExt < 0) st->chapterExt = 0;
    if (st->chapterExt > GTA_STORY_CHAPTERS) st->chapterExt = GTA_STORY_CHAPTERS;
    if (st->streak < 0) st->streak = 0;
    if (st->streak > GTA_MICRO_STREAK_MAX) st->streak = GTA_MICRO_STREAK_MAX;
    if (st->chapterExt >= GTA_STORY_CHAPTERS) st->meisterPrestige = 1;
    if (st->meisterPrestige != 0) st->meisterPrestige = 1;
    if (st->hesepeBuys < 0) st->hesepeBuys = 0;
    if (st->microDone < 0) st->microDone = 0;
    if (st->microSpawned < 0) st->microSpawned = 0;
    if (st->dailyFullSeen != 0) st->dailyFullSeen = 1;
    if (st->microActive != 0) st->microActive = 1;
    if (st->microKind < 0 || st->microKind >= GTA_MICRO_KINDS) {
        st->microActive = 0;
        st->microKind = 0;
    }
    if (st->microNameIdx < 0 || st->microNameIdx >= GTA_MICRO_NAMES)
        st->microNameIdx = 0;
    if (st->microTimeLeft < 0.0f) st->microTimeLeft = 0.0f;
    if (st->microNextIn < 0.0f) st->microNextIn = 0.0f;
    // Frischer Stand: erste Bitte kommt ruhig nach der CFG-Frist.
    if (!st->microActive && st->microSpawned == 0 && st->microNextIn <= 0.0f)
        st->microNextIn = gtaCfgMicroErster;
    if (st->rng == 0u) st->rng = 2654435769u;
}

// ---- Kapitel 1..15: Bedingung, Vorschub und Belohnung ----------------
// Index 0..9: das Bit der gleichnamigen Mission im Schnappschuss.
// Index 10 (Kap. 11, Hesepe-Integration): genug Dorfeinkaeufe und Ruf.
// Index 11 (Kap. 12, Landkreis-Audit): voller Tageskreis erlebt und
//   gerade keine offene Beschwerde.
// Index 12 (Kap. 13, Nachbarschaftsfest): hoher Bedarfs-Schnitt und
//   Essensvorrat in der Kueche.
// Index 13 (Kap. 14, Musterheim): Personal eingestellt, Ruf 85,
//   solide Kasse und Upgrade-Stufen.
// Index 14 (Kap. 15, Heim-Meister-Finale): grosse Kasse und genuegend
//   erledigte Mikro-Aufgaben; schaltet das Prestige frei.
inline int storyExtChapterDone(const GtaStoryState *st,
                               const GtaStorySnap *sn, int idx) {
    if (st == NULL || sn == NULL) return 0;
    if (idx < 0 || idx >= GTA_STORY_CHAPTERS) return 0;
    if (idx < GTA_STORY_EXT_START)
        return (sn->missionMask & (1u << idx)) != 0u ? 1 : 0;
    if (idx == 10)
        return (st->hesepeBuys >= gtaCfgCh11Kaeufe
                && sn->ruf >= gtaCfgCh11Ruf) ? 1 : 0;
    if (idx == 11)
        return (st->dailyFullSeen != 0
                && sn->activeComplaints <= 0) ? 1 : 0;
    if (idx == 12)
        return (sn->needAvg >= (float)gtaCfgCh13Need
                && sn->kitchenStock >= 1) ? 1 : 0;
    if (idx == 13)
        return (sn->staffSum >= 1 && sn->ruf >= gtaCfgCh14Ruf
                && sn->geld >= gtaCfgCh14Geld
                && sn->upgradeSum >= gtaCfgCh14Upgrades) ? 1 : 0;
    return (sn->geld >= gtaCfgCh15Geld
            && st->microDone >= gtaCfgCh15Mikro) ? 1 : 0;
}
// Schaltet alle erfuellten Kapitel der Reihe nach weiter. Pro Aufruf
// hoechstens doneMax Kapitel (doneMax muss >= 1 sein); erledigte
// Indizes kommen in doneOut (NULL erlaubt, dann zaehlen nur Rueckgabe
// und Fortschritt). Rueckgabe: Zahl der in diesem Aufruf erledigten
// Kapitel. Wer alle auf einmal sehen will, ruft in einer Schleife bis
// zur Rueckgabe 0 weiter. Der Abschluss von Kapitel 15 setzt zuver-
// laessig das HEIM-MEISTER-Prestige im Stand.
inline int storyExtAdvance(GtaStoryState *st, const GtaStorySnap *sn,
                           int *doneOut, int doneMax) {
    int count = 0;
    if (st == NULL || sn == NULL || doneMax < 1) return 0;
    if (st->chapterExt < 0) st->chapterExt = 0;
    if (st->chapterExt > GTA_STORY_CHAPTERS) st->chapterExt = GTA_STORY_CHAPTERS;
    // Voller Tageskreis erlebt? Die Mission 0 und der Live-Zaehler
    // merken sich das zuverlaessig, auch wenn der Kreis danach neu
    // startet und der Zaehler wieder bei 0 steht.
    if ((sn->missionMask & 1u) != 0u || sn->tagesCount >= 6)
        st->dailyFullSeen = 1;
    while (st->chapterExt < GTA_STORY_CHAPTERS && count < doneMax) {
        int idx = st->chapterExt;
        if (!storyExtChapterDone(st, sn, idx)) break;
        if (doneOut != NULL) doneOut[count] = idx;
        count++;
        st->chapterExt++;
        if (idx == GTA_STORY_CHAPTERS - 1) st->meisterPrestige = 1;
    }
    return count;
}
// Belohnung eines Kapitels (nur die neuen Kapitel 11..15 zahlen hier;
// davor zahlen die Missionen selbst).
inline int storyExtRewardGeld(int idx) {
    if (idx < GTA_STORY_EXT_START || idx >= GTA_STORY_CHAPTERS) return 0;
    return kGtaChapterGeld[idx - GTA_STORY_EXT_START];
}
inline int storyExtRewardRuf(int idx) {
    if (idx < GTA_STORY_EXT_START || idx >= GTA_STORY_CHAPTERS) return 0;
    return kGtaChapterRuf[idx - GTA_STORY_EXT_START];
}

// ---- Mikro-Aufgaben: Start, Zeitlimit und Erledigung -----------------
// Rueckgabe von storyMicroTick: 0 nichts Neues, 1 Aufgabe gestartet,
// 2 Aufgabe abgelaufen (Serie sanft auf 0 zurueckgesetzt). Solange
// blockiert != 0 ist, pausieren Starttimer und Zeitlimit: keine neue
// Bitte ueber Modal/Synagoge/Roulette/Kartoffelpflicht und keine
// Strafe, weil ein Modal gerade offen steht.
inline int storyMicroTick(GtaStoryState *st, float dt, int blocked) {
    if (st == NULL) return 0;
    if (dt < 0.0f) dt = 0.0f;
    if (st->microActive) {
        if (blocked) return 0;
        st->microTimeLeft -= dt;
        if (st->microTimeLeft > 0.0f) return 0;
        st->microActive = 0;
        st->microTimeLeft = 0.0f;
        st->streak = 0;
        st->microNextIn = gtaCfgMicroIntervall;
        return 2;
    }
    if (blocked) return 0;
    st->microNextIn -= dt;
    if (st->microNextIn > 0.0f) return 0;
    st->microKind = (int)(gtaStoryRand(st) % (unsigned int)GTA_MICRO_KINDS);
    st->microNameIdx = (int)(gtaStoryRand(st) % (unsigned int)GTA_MICRO_NAMES);
    st->microActive = 1;
    st->microTimeLeft = gtaCfgMicroDauer;
    st->microSpawned++;
    return 1;
}
// Meldet eine Tat des Spielers. Passt sie zur laufenden Bitte, wird
// die Aufgabe erledigt: Basis-Belohnung wuerfeln, Serie um einen
// Schritt heben (hoechstens 6), Aufgabe schliessen und den naechsten
// Starttimer setzen. Rueckgabe 1 = erledigt, dann stehen in geldOut
// und rufOut die Basiswerte (18..38 EUR, 3..5 Ruf) fuer die Auszahlung
// durch die Hauptdatei. Die zuletzt erledigte Vorlage und der Name
// bleiben im Stand stehen, damit das Lob-Banner sie noch zeigen kann.
inline int storyMicroTryAction(GtaStoryState *st, int aktion, int param,
                               int *geldOut, int *rufOut) {
    const GtaMicroVorlage *v;
    if (st == NULL || !st->microActive) return 0;
    if (st->microKind < 0 || st->microKind >= GTA_MICRO_KINDS) return 0;
    v = &kGtaMicroVorlage[st->microKind];
    if (aktion != v->aktion) return 0;
    if (aktion == GTA_MICRO_ACT_STATION || aktion == GTA_MICRO_ACT_INV) {
        if (param != v->aktionParam && param != v->aktionParam2) return 0;
    }
    if (geldOut != NULL)
        *geldOut = gtaStoryRandBereich(st, v->geldMin, v->geldMax);
    if (rufOut != NULL)
        *rufOut = gtaStoryRandBereich(st, v->rufMin, v->rufMax);
    st->streak++;
    if (st->streak > GTA_MICRO_STREAK_MAX) st->streak = GTA_MICRO_STREAK_MAX;
    st->microDone++;
    st->microActive = 0;
    st->microTimeLeft = 0.0f;
    st->microNextIn = gtaCfgMicroIntervall;
    return 1;
}
// Name und Kurztext der laufenden (oder zuletzt erledigten) Bitte.
inline const char *storyMicroName(const GtaStoryState *st) {
    if (st == NULL || st->microNameIdx < 0
        || st->microNameIdx >= GTA_MICRO_NAMES)
        return kGtaMicroNamen[0];
    return kGtaMicroNamen[st->microNameIdx];
}
inline const char *storyMicroKurz(const GtaStoryState *st) {
    if (st == NULL || st->microKind < 0
        || st->microKind >= GTA_MICRO_KINDS)
        return kGtaMicroVorlage[0].kurz;
    return kGtaMicroVorlage[st->microKind].kurz;
}

// ---- Checkpoint-Paket: sechs dauerhafte Felder -----------------------
// Reihenfolge: Kapitelstand, Hilfs-Serie, Meister-Prestige,
// Dorfeinkaeufe, Mikro-Aufgaben erledigt, Tageskreis erlebt. Die
// Hauptdatei legt dieselben Werte in ihre CheckpointState-Felder
// storyChapterExt, microQuestStreak, meisterPrestige, storyHesepeBuys,
// storyMicroDone und storyDailyFullSeen ab (laufzeitnahe Timer wie die
// Restzeit einer Aufgabe bleiben bewusst fluechtig).
inline void storyStatePack(const GtaStoryState *st, int out[6]) {
    if (st == NULL || out == NULL) return;
    out[0] = st->chapterExt;
    out[1] = st->streak;
    out[2] = st->meisterPrestige != 0 ? 1 : 0;
    out[3] = st->hesepeBuys;
    out[4] = st->microDone;
    out[5] = st->dailyFullSeen != 0 ? 1 : 0;
}
inline void storyStateUnpack(GtaStoryState *st, const int in[6]) {
    if (st == NULL || in == NULL) return;
    st->chapterExt = in[0];
    st->streak = in[1];
    st->meisterPrestige = in[2];
    st->hesepeBuys = in[3];
    st->microDone = in[4];
    st->dailyFullSeen = in[5];
    storyStateSanitize(st);
}

// ---- HUD-Zeilen (kleine Schreibhelfer ohne Bibliotheks-Format) -------
inline void storyBufClear(char *buf, int bufSize) {
    if (buf != NULL && bufSize > 0) buf[0] = 0;
}
inline void storyBufCat(char *buf, int bufSize, const char *s) {
    int len = 0;
    if (buf == NULL || bufSize <= 0 || s == NULL) return;
    while (len < bufSize - 1 && buf[len] != 0) len++;
    while (*s != 0 && len < bufSize - 1) {
        buf[len] = *s;
        len++;
        s++;
    }
    buf[len] = 0;
}
inline void storyBufCatInt(char *buf, int bufSize, int wert) {
    char umkehr[12];
    int n = 0;
    unsigned int rest;
    if (buf == NULL || bufSize <= 0) return;
    if (wert < 0) {
        storyBufCat(buf, bufSize, "-");
        rest = (unsigned int)(-(wert + 1)) + 1u;
    } else {
        rest = (unsigned int)wert;
    }
    do {
        umkehr[n] = (char)('0' + (int)(rest % 10u));
        n++;
        rest /= 10u;
    } while (rest != 0u && n < 11);
    while (n > 0) {
        char einzel[2];
        n--;
        einzel[0] = umkehr[n];
        einzel[1] = 0;
        storyBufCat(buf, bufSize, einzel);
    }
}
// Faktor mit zwei Nachkommastellen, zum Beispiel 1.15 oder 1.30.
inline void storyBufCatMult(char *buf, int bufSize, float mult) {
    int hundertstel;
    int ganz;
    int rest;
    if (buf == NULL || bufSize <= 0) return;
    if (mult < 0.0f) mult = 0.0f;
    hundertstel = (int)(mult * 100.0f + 0.5f);
    ganz = hundertstel / 100;
    rest = hundertstel % 100;
    storyBufCatInt(buf, bufSize, ganz);
    storyBufCat(buf, bufSize, ".");
    if (rest < 10) storyBufCat(buf, bufSize, "0");
    storyBufCatInt(buf, bufSize, rest);
}
// Zeile 1 des Trackers: aktuelles Kapitel des Bogen (1..15).
inline void storyChapterLine(const GtaStoryState *st, char *buf, int bufSize) {
    storyBufClear(buf, bufSize);
    if (st == NULL) return;
    if (st->chapterExt >= GTA_STORY_CHAPTERS) {
        storyBufCat(buf, bufSize, "STORY 15/15 HEIM-MEISTER");
        return;
    }
    storyBufCat(buf, bufSize, "KAP ");
    storyBufCatInt(buf, bufSize, st->chapterExt + 1);
    storyBufCat(buf, bufSize, "/15 ");
    if (st->chapterExt >= 0 && st->chapterExt < GTA_STORY_CHAPTERS)
        storyBufCat(buf, bufSize, kGtaChapterTitel[st->chapterExt]);
}
// Zeile 2 des Trackers: laufende Bitte mit Restzeit, sonst die Serie.
inline void storyMicroLine(const GtaStoryState *st, char *buf, int bufSize) {
    storyBufClear(buf, bufSize);
    if (st == NULL) return;
    if (st->microActive) {
        int sekunden = (int)(st->microTimeLeft + 0.999f);
        if (sekunden < 0) sekunden = 0;
        storyBufCat(buf, bufSize, storyMicroName(st));
        storyBufCat(buf, bufSize, " ");
        storyBufCat(buf, bufSize, storyMicroKurz(st));
        storyBufCat(buf, bufSize, " ");
        storyBufCatInt(buf, bufSize, sekunden);
        storyBufCat(buf, bufSize, "s");
        return;
    }
    storyBufCat(buf, bufSize, "SERIE x");
    storyBufCatMult(buf, bufSize, storyStreakMult(st));
    storyBufCat(buf, bufSize, " #");
    storyBufCatInt(buf, bufSize, st->microDone);
}

#endif // GTA_STORY_MISSIONS_H
