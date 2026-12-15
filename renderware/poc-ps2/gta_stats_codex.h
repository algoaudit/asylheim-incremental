// gta_stats_codex.h - Pause-Tab 3 "STATISTIK" (Karriere-Statistik).
//
// Eigenstaendiges C++98-Modul ohne STL: alle Karriere-Zaehler, die
// Formatierung (EUR, KM, HH:MM:SS), die Heimleiter-Bewertung, die
// 3-Tab-Navigation (STATUS/INVENTAR/STATISTIK) und der Aufbau der
// anzuzeigenden Textzeilen liegen hier. main_ps2.cpp traegt nur
// duenne GTA-STATS-CODEX HOOK-Aufrufe an den zentralen Buchungs-
// stellen (Geldeingang/-ausgang, Lieferung, Aufgabe, Kauf, Fahren,
// Spielzeit) sowie das Packen in den Checkpoint.
//
// Zaehler-Regeln: negative oder Null-Zugaenge werden ignoriert,
// alle Felder werden bei 0..GTA_STATS_CAP geklemmt und NIE negativ.
// Die Bewertung ist eine reine Funktion der Zaehler (siehe
// gtaStatsScore) und wird nicht gespeichert.
#ifndef GTA_STATS_CODEX_H
#define GTA_STATS_CODEX_H

#include <cstdio>
#include <cstring>

enum GtaPauseTab {
    GTA_TAB_STATUS    = 0,
    GTA_TAB_INVENTAR  = 1,
    GTA_TAB_STATISTIK = 2,
    GTA_TAB_COUNT     = 3
};
// Checkpoint-Packformat: feste Feldreihenfolge (aeltere Staende mit
// weniger Feldern werden mit 0 aufgefuellt, nie negativ).
enum { GTA_STATS_FIELDS = 10 };
enum { GTA_STATS_MAGIC = 0x47535431 };  // "GST1"
enum { GTA_STATS_CAP = 999999999 };
enum { GTA_STATS_LINE_W = 64 };
enum { GTA_STATS_LINES = 10 };
// Bewertungs-Schwellen (Punkte, siehe gtaStatsScore).
enum { GTA_RATING_B = 500, GTA_RATING_A = 1500, GTA_RATING_A_PLUS = 3000 };

struct GtaCareerStats {
    int totalEurEarned;     // Summe aller Gutschriften in EUR
    int totalEurSpent;      // Summe aller Ausgaben in EUR
    int bulliMetersDriven;  // gefahrene Strecke in Metern (Anzeige KM)
    int deliveriesDone;     // abgeschlossene Lieferungen im Heim
    int tasksCompleted;     // Missionen + Tagesstationen
    int shopPurchases;      // Kauefe (Dorf, Waffen, Upgrades, Personal)
    int peakRuf;            // hoechster je erreichter Ruf (0..100)
    int bestStreak;         // laengste Serie aus Lieferungen/Aufgaben
    int currentStreak;      // laufende Serie (fuer die naechste Bestleistung)
    int playSeconds;        // reine Spielzeit in Sekunden (Anzeige HH:MM:SS)
    float distAccum;        // Meter-Rest (< 1 m), wird nicht gespeichert
    float playAccum;        // Sekunden-Rest (< 1 s), wird nicht gespeichert
};

// ---- Basis: zuruecksetzen und klemmen --------------------------------
inline void gtaStatsReset(GtaCareerStats *s) {
    if (s == NULL) return;
    s->totalEurEarned = 0;
    s->totalEurSpent = 0;
    s->bulliMetersDriven = 0;
    s->deliveriesDone = 0;
    s->tasksCompleted = 0;
    s->shopPurchases = 0;
    s->peakRuf = 0;
    s->bestStreak = 0;
    s->currentStreak = 0;
    s->playSeconds = 0;
    s->distAccum = 0.0f;
    s->playAccum = 0.0f;
}

inline int gtaStatsClampField(int v) {
    if (v < 0) return 0;
    if (v > GTA_STATS_CAP) return GTA_STATS_CAP;
    return v;
}

// Negative Werte auf 0, Ruf auf 0..100, Reste in ganze Einheiten falten.
inline void gtaStatsSanitize(GtaCareerStats *s) {
    if (s == NULL) return;
    s->totalEurEarned = gtaStatsClampField(s->totalEurEarned);
    s->totalEurSpent = gtaStatsClampField(s->totalEurSpent);
    s->bulliMetersDriven = gtaStatsClampField(s->bulliMetersDriven);
    s->deliveriesDone = gtaStatsClampField(s->deliveriesDone);
    s->tasksCompleted = gtaStatsClampField(s->tasksCompleted);
    s->shopPurchases = gtaStatsClampField(s->shopPurchases);
    s->bestStreak = gtaStatsClampField(s->bestStreak);
    s->currentStreak = gtaStatsClampField(s->currentStreak);
    if (s->currentStreak > s->bestStreak) s->bestStreak = s->currentStreak;
    s->playSeconds = gtaStatsClampField(s->playSeconds);
    if (s->peakRuf < 0) s->peakRuf = 0;
    if (s->peakRuf > 100) s->peakRuf = 100;
    if (!(s->distAccum >= 0.0f)) s->distAccum = 0.0f; // negativ oder NaN
    if (!(s->playAccum >= 0.0f)) s->playAccum = 0.0f;
    if (s->distAccum >= 1.0f) {
        float rest = s->distAccum;
        if (rest > 1000000000.0f) rest = 1000000000.0f;
        int whole = (int)rest;
        s->distAccum = rest - (float)whole;
        if (s->bulliMetersDriven > GTA_STATS_CAP - whole)
            s->bulliMetersDriven = GTA_STATS_CAP;
        else
            s->bulliMetersDriven += whole;
    }
    if (s->playAccum >= 1.0f) {
        float rest = s->playAccum;
        if (rest > 1000000000.0f) rest = 1000000000.0f;
        int whole = (int)rest;
        s->playAccum = rest - (float)whole;
        if (s->playSeconds > GTA_STATS_CAP - whole)
            s->playSeconds = GTA_STATS_CAP;
        else
            s->playSeconds += whole;
    }
}

inline void gtaStatsAddCap(int *field, int amt) {
    if (field == NULL || amt <= 0) return;
    if (*field > GTA_STATS_CAP - amt) *field = GTA_STATS_CAP;
    else *field += amt;
}

// ---- Buchungen (amt/n <= 0 wird ignoriert) ---------------------------
inline void gtaStatsAddEarned(GtaCareerStats *s, int amt) {
    if (s != NULL) gtaStatsAddCap(&s->totalEurEarned, amt);
}
inline void gtaStatsAddSpent(GtaCareerStats *s, int amt) {
    if (s != NULL) gtaStatsAddCap(&s->totalEurSpent, amt);
}
inline void gtaStatsAddDelivery(GtaCareerStats *s, int n) {
    if (s != NULL) gtaStatsAddCap(&s->deliveriesDone, n);
}
inline void gtaStatsAddTask(GtaCareerStats *s, int n) {
    if (s != NULL) gtaStatsAddCap(&s->tasksCompleted, n);
}
inline void gtaStatsAddPurchase(GtaCareerStats *s, int n) {
    if (s != NULL) gtaStatsAddCap(&s->shopPurchases, n);
}

// Strecke in Metern (Bruchmeter werden gesammelt, erst volle Meter
// landen im Zaehler). NaN und <= 0 werden ignoriert.
inline void gtaStatsAddDistanceMeters(GtaCareerStats *s, float meters) {
    if (s == NULL || !(meters > 0.0f)) return;
    s->distAccum += meters;
    gtaStatsSanitize(s);
}

// Spielzeit in Sekunden (Bruchsekunden werden gesammelt).
inline void gtaStatsTickPlay(GtaCareerStats *s, float dtSeconds) {
    if (s == NULL || !(dtSeconds > 0.0f)) return;
    s->playAccum += dtSeconds;
    gtaStatsSanitize(s);
}

// Hoechsten Ruf merken (Eingang wird auf 0..100 geklemmt).
inline void gtaStatsNoteRuf(GtaCareerStats *s, int rufVal) {
    if (s == NULL) return;
    if (rufVal < 0) rufVal = 0;
    if (rufVal > 100) rufVal = 100;
    if (rufVal > s->peakRuf) s->peakRuf = rufVal;
}

// Serie: Lieferungen/Aufgaben zaehlen hoch, die Laenge wird gemerkt.
inline void gtaStatsStreakAdd(GtaCareerStats *s, int n) {
    if (s == NULL || n <= 0) return;
    gtaStatsAddCap(&s->currentStreak, n);
    if (s->currentStreak > s->bestStreak) s->bestStreak = s->currentStreak;
}
inline void gtaStatsStreakBreak(GtaCareerStats *s) {
    if (s != NULL) s->currentStreak = 0;
}

// ---- Heimleiter-Bewertung -------------------------------------------
// Punkte: Verdienst/100 + Ausgaben/1000 + Lieferungen*50 + Aufgaben*80
//         + Kauefe*10 + MaxRuf*2 + beste Serie*30. Schwellen: C < 500, B < 1500,
// A < 3000, sonst A+. Frischer Stand (alles 0) ergibt C.
// WT-57: Summen ohne long long (C++98 pedantic -Werror sauber):
// jeder Term und jede Zwischensumme wird bei +-2e9 gesaettigt,
// das Endergebnis ist wie bisher bei 0..2e9 geklemmt.
inline int gtaStatsScoreTermSat(int field, int mul) {
    int lim = 2000000000 / mul;
    if (field > lim) return 2000000000;
    if (field < -lim) return -2000000000;
    return field * mul;
}
inline int gtaStatsScoreAddSat(int v, int term) {
    if (term > 0 && v > 2000000000 - term) return 2000000000;
    if (term < 0 && v < -2000000000 - term) return -2000000000;
    return v + term;
}
inline int gtaStatsScore(const GtaCareerStats *s) {
    int v = 0;
    if (s == NULL) return 0;
    v = gtaStatsScoreAddSat(v, s->totalEurEarned / 100);
    v = gtaStatsScoreAddSat(v, s->totalEurSpent / 1000);
    v = gtaStatsScoreAddSat(v, gtaStatsScoreTermSat(s->deliveriesDone, 50));
    v = gtaStatsScoreAddSat(v, gtaStatsScoreTermSat(s->tasksCompleted, 80));
    v = gtaStatsScoreAddSat(v, gtaStatsScoreTermSat(s->shopPurchases, 10));
    v = gtaStatsScoreAddSat(v, gtaStatsScoreTermSat(s->peakRuf, 2));
    v = gtaStatsScoreAddSat(v, gtaStatsScoreTermSat(s->bestStreak, 30));
    if (v < 0) return 0;
    if (v > 2000000000) return 2000000000;
    return v;
}
inline const char *gtaStatsRating(const GtaCareerStats *s) {
    int score = gtaStatsScore(s);
    if (score >= GTA_RATING_A_PLUS) return "A+";
    if (score >= GTA_RATING_A) return "A";
    if (score >= GTA_RATING_B) return "B";
    return "C";
}

// ---- Formatierung ----------------------------------------------------
// "X.X KM": Zehntel-Kilometer per Integer-Rundung (deterministisch,
// kein float-Runden). 12345 m -> "12.3 KM", 999 m -> "1.0 KM".
inline void gtaStatsFormatKmMeters(int meters, char *buf, int bufSize) {
    if (buf == NULL || bufSize <= 0) return;
    if (meters < 0) meters = 0;
    if (meters > GTA_STATS_CAP) meters = GTA_STATS_CAP;
    int tenthKm = (meters + 50) / 100;
    snprintf(buf, (size_t)bufSize, "%d.%d KM", tenthKm / 10, tenthKm % 10);
}
inline void gtaStatsFormatKm(const GtaCareerStats *s, char *buf, int bufSize) {
    gtaStatsFormatKmMeters(s != NULL ? s->bulliMetersDriven : 0, buf, bufSize);
}

// "HH:MM:SS" (Stunden wachsen ueber 99 hinaus, z. B. "25:01:01").
inline void gtaStatsFormatTime(int seconds, char *buf, int bufSize) {
    if (buf == NULL || bufSize <= 0) return;
    if (seconds < 0) seconds = 0;
    int h = seconds / 3600;
    int m = (seconds % 3600) / 60;
    int sec = seconds % 60;
    snprintf(buf, (size_t)bufSize, "%02d:%02d:%02d", h, m, sec);
}
inline void gtaStatsFormatPlayTime(const GtaCareerStats *s, char *buf,
                                   int bufSize) {
    gtaStatsFormatTime(s != NULL ? s->playSeconds : 0, buf, bufSize);
}

// ---- 3-Tab-Navigation (STATUS/INVENTAR/STATISTIK) ------------------
inline int gtaStatsSanitizeTab(int tab) {
    int t = tab % GTA_TAB_COUNT;
    if (t < 0) t += GTA_TAB_COUNT;
    return t;
}
inline int gtaStatsNextTab(int tab) {
    return (gtaStatsSanitizeTab(tab) + 1) % GTA_TAB_COUNT;
}
inline int gtaStatsPrevTab(int tab) {
    return (gtaStatsSanitizeTab(tab) + GTA_TAB_COUNT - 1) % GTA_TAB_COUNT;
}
inline const char *gtaStatsTabName(int tab) {
    switch (gtaStatsSanitizeTab(tab)) {
        case GTA_TAB_INVENTAR: return "INVENTAR";
        case GTA_TAB_STATISTIK: return "STATISTIK";
        default: return "STATUS";
    }
}
// Kopfzeile mit markiertem aktivem Tab: "[STATUS] INVENTAR STATISTIK".
inline void gtaStatsTabHeader(int tab, char *buf, int bufSize) {
    if (buf == NULL || bufSize <= 0) return;
    int t = gtaStatsSanitizeTab(tab);
    snprintf(buf, (size_t)bufSize, "%s %s %s",
             t == GTA_TAB_STATUS ? "[STATUS]" : "STATUS",
             t == GTA_TAB_INVENTAR ? "[INVENTAR]" : "INVENTAR",
             t == GTA_TAB_STATISTIK ? "[STATISTIK]" : "STATISTIK");
}

// ---- Checkpoint-Packformat ------------------------------------------
// Reihenfolge: 0 Verdient, 1 Ausgegeben, 2 Meter, 3 Lieferungen,
// 4 Aufgaben, 5 Kauefe, 6 MaxRuf, 7 Beste Serie, 8 Laufende Serie,
// 9 Spielsekunden. Fehlende Felder (kuerzerer Stand) bleiben 0.
inline void gtaStatsPack(const GtaCareerStats *s, int *out, int outCount) {
    if (out == NULL || outCount <= 0) return;
    GtaCareerStats zero;
    if (s == NULL) { gtaStatsReset(&zero); s = &zero; }
    int vals[GTA_STATS_FIELDS];
    vals[0] = s->totalEurEarned;
    vals[1] = s->totalEurSpent;
    vals[2] = s->bulliMetersDriven;
    vals[3] = s->deliveriesDone;
    vals[4] = s->tasksCompleted;
    vals[5] = s->shopPurchases;
    vals[6] = s->peakRuf;
    vals[7] = s->bestStreak;
    vals[8] = s->currentStreak;
    vals[9] = s->playSeconds;
    int n = outCount < GTA_STATS_FIELDS ? outCount : GTA_STATS_FIELDS;
    for (int i = 0; i < n; i++) out[i] = gtaStatsClampField(vals[i]);
}

inline void gtaStatsUnpack(GtaCareerStats *s, const int *in, int inCount) {
    if (s == NULL) return;
    gtaStatsReset(s);
    if (in == NULL || inCount <= 0) return;
    int n = inCount < GTA_STATS_FIELDS ? inCount : GTA_STATS_FIELDS;
    int vals[GTA_STATS_FIELDS];
    for (int i = 0; i < GTA_STATS_FIELDS; i++) vals[i] = 0;
    for (int i = 0; i < n; i++) vals[i] = in[i];
    s->totalEurEarned = vals[0];
    s->totalEurSpent = vals[1];
    s->bulliMetersDriven = vals[2];
    s->deliveriesDone = vals[3];
    s->tasksCompleted = vals[4];
    s->shopPurchases = vals[5];
    s->peakRuf = vals[6];
    s->bestStreak = vals[7];
    s->currentStreak = vals[8];
    s->playSeconds = vals[9];
    gtaStatsSanitize(s);
}

// ---- Anzeigezeilen fuer Pause-Tab 2 ---------------------------------
// Baut bis zu maxLines Zeilen (je 64 Zeichen) und liefert die Anzahl.
// liveRuf wird nur als Reserve genutzt, falls noch kein Spitzenruf
// gemerkt wurde (Aufruf aus dem laufenden Spiel: je Bildfolge
// gtaStatsNoteRuf mit dem aktuellen Ruf aufrufen).
inline int gtaStatsBuildLines(const GtaCareerStats *s, int liveRuf,
                              char out[][GTA_STATS_LINE_W], int maxLines) {
    if (out == NULL || maxLines <= 0) return 0;
    GtaCareerStats zero;
    if (s == NULL) { gtaStatsReset(&zero); s = &zero; }
    char km[24];
    char clockBuf[24];
    gtaStatsFormatKm(s, km, (int)sizeof(km));
    gtaStatsFormatPlayTime(s, clockBuf, (int)sizeof(clockBuf));
    int peak = s->peakRuf;
    if (peak <= 0 && liveRuf > peak) {
        peak = liveRuf < 0 ? 0 : (liveRuf > 100 ? 100 : liveRuf);
    }
    const char *fmt[GTA_STATS_LINES];
    fmt[0] = "Verdient %d EUR";
    fmt[1] = "Ausgegeben %d EUR";
    fmt[2] = "Bulli %s";
    fmt[3] = "Lieferungen %d";
    fmt[4] = "Aufgaben %d";
    fmt[5] = "Kaeufe %d";
    fmt[6] = "Max-Ruf %d";
    fmt[7] = "Beste Serie %d";
    fmt[8] = "Spielzeit %s";
    fmt[9] = "Bewertung %s";
    int n = maxLines < GTA_STATS_LINES ? maxLines : GTA_STATS_LINES;
    for (int i = 0; i < n; i++) {
        out[i][0] = 0;
        switch (i) {
            case 0: snprintf(out[i], GTA_STATS_LINE_W, fmt[i], s->totalEurEarned); break;
            case 1: snprintf(out[i], GTA_STATS_LINE_W, fmt[i], s->totalEurSpent); break;
            case 2: snprintf(out[i], GTA_STATS_LINE_W, fmt[i], km); break;
            case 3: snprintf(out[i], GTA_STATS_LINE_W, fmt[i], s->deliveriesDone); break;
            case 4: snprintf(out[i], GTA_STATS_LINE_W, fmt[i], s->tasksCompleted); break;
            case 5: snprintf(out[i], GTA_STATS_LINE_W, fmt[i], s->shopPurchases); break;
            case 6: snprintf(out[i], GTA_STATS_LINE_W, fmt[i], peak); break;
            case 7: snprintf(out[i], GTA_STATS_LINE_W, fmt[i], s->bestStreak); break;
            case 8: snprintf(out[i], GTA_STATS_LINE_W, fmt[i], clockBuf); break;
            default: snprintf(out[i], GTA_STATS_LINE_W, fmt[i], gtaStatsRating(s)); break;
        }
    }
    return n;
}

#endif // GTA_STATS_CODEX_H
