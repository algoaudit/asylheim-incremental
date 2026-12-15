// Resident life: daily rhythm + dynamic German dialogue bank.
// Soft schedule: residents drift toward stations by game hour
// (dayClock 0..24) when idle. Dialogue reacts to Ruf, time of
// day and shop context, with a non-repeating ring per person.
// Self-contained C++98: no STL, no heap, fixed tables only.
#ifndef GTA_RESIDENT_LIFE_H
#define GTA_RESIDENT_LIFE_H

#include <stddef.h>

#define RL_MAX_NPCS 28
// Hall floor is 28.4 x 16.4 around (0,0); keep targets inside.
#define RL_HALL_MIN_X (-13.4f)
#define RL_HALL_MAX_X (13.4f)
#define RL_HALL_MIN_Y (-7.4f)
#define RL_HALL_MAX_Y (7.4f)

enum {
    RL_PHASE_MORNING = 0,   // 06:00-10:30 Kueche/Duschen
    RL_PHASE_DAY = 1,       // 10:30-16:30 Anmeldung/Beratung/Hof
    RL_PHASE_EVENING = 2,   // 16:30-20:30 Abendessen/Gemeinschaft
    RL_PHASE_NIGHT = 3      // 20:30-06:00 Nachtruhe an den Betten
};

static float rlClampF(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

static int rlPhaseForHour(float dayHour) {
    float h = dayHour;
    while (h < 0.0f) h += 24.0f;
    while (h >= 24.0f) h -= 24.0f;
    if (h >= 6.0f && h < 10.5f) return RL_PHASE_MORNING;
    if (h >= 10.5f && h < 16.5f) return RL_PHASE_DAY;
    if (h >= 16.5f && h < 20.5f) return RL_PHASE_EVENING;
    return RL_PHASE_NIGHT;
}

// Preferred idle target for a resident at this game hour.
// Anchors are the hall station spots (Kueche 8.5/4.5, Duschen
// 11/0.5, Anmeldung -8/-4.5, Beratung 9/-4.5, Hof -1.5/-5.9,
// Halle 0/0, Betten -8/4.3) with a small per-person spread so
// residents do not stack on one point. The caller keeps the
// current target while the resident is busy (quest, complaint,
// dance or channel); this only returns a soft goal inside the
// hall, never a teleport. Returns false on bad arguments.
static bool rlPreferredTarget(int npcIdx, float dayHour,
                              float *tx, float *ty) {
    if (tx == NULL || ty == NULL) return false;
    if (npcIdx < 0 || npcIdx >= RL_MAX_NPCS) return false;
    int phase = rlPhaseForHour(dayHour);
    float ax = 0.0f, ay = 0.0f;
    if (phase == RL_PHASE_MORNING) {
        if ((npcIdx % 2) == 0) { ax = 8.5f; ay = 4.5f; }
        else { ax = 11.0f; ay = 0.5f; }
    } else if (phase == RL_PHASE_DAY) {
        int pick = npcIdx % 3;
        if (pick == 0) { ax = -8.0f; ay = -4.5f; }
        else if (pick == 1) { ax = 9.0f; ay = -4.5f; }
        else { ax = -1.5f; ay = -5.9f; }
    } else if (phase == RL_PHASE_EVENING) {
        if ((npcIdx % 2) == 0) { ax = 8.5f; ay = 4.5f; }
        else { ax = 0.0f; ay = 0.0f; }
    } else {
        ax = -8.0f; ay = 4.3f;
    }
    int jx = (int)((npcIdx * 37 + phase * 11) % 5) - 2;
    int jy = (int)((npcIdx * 53 + phase * 7) % 5) - 2;
    *tx = rlClampF(ax + (float)jx * 0.7f, RL_HALL_MIN_X, RL_HALL_MAX_X);
    *ty = rlClampF(ay + (float)jy * 0.7f, RL_HALL_MIN_Y, RL_HALL_MAX_Y);
    return true;
}

// ---- dialogue bank: 56 lines, each at most 42 chars, ASCII only ----
// Ruf tiers: low < 45 (worried), mid 45..79 (friendly),
// high >= 80 (proud Musterheim praise).
static const char *kRlRufLow[8] = {
    "ICH HOFFE, ES WIRD BALD BESSER HIER.",
    "DIE NACHT WAR UNRUHIG, ICH BIN MUEDE.",
    "KANNST DU MIR BITTE DIE PAPIERE ERKLAEREN?",
    "IST HEUTE WIEDER SO VIEL LOS IM HAUS?",
    "ICH VERMISSE MEINE FAMILIE SEHR.",
    "GIBT ES HEUTE WARMES ESSEN? BITTE.",
    "ICH HABE LANGE AN DER ANMELDUNG GEWARTET.",
    "BITTE SAGEN SIE MIR, WAS HEUTE LOS IST."
};
static const char *kRlRufMid[8] = {
    "GUTEN TAG! SCHOEN, DASS DU HIER BIST.",
    "DER KAFFEE AM MORGEN HILFT MIR SEHR.",
    "IN DER BERATUNG WAR ES HEUTE RUHIG.",
    "DIE LEUTE IN HESEPE SIND FREUNDLICH.",
    "ICH LERNE JEDEN TAG EIN WORT DEUTSCH.",
    "DAS ESSEN IN DER KUECHE WAR GUT HEUTE.",
    "AM NACHMITTAG GEHE ICH IM HOF SPAZIEREN.",
    "DANKE FUER DEINE HILFE AN DER ANMELDUNG."
};
static const char *kRlRufHigh[8] = {
    "WIR SIND EIN MUSTERHEIM, DAS SIEHT MAN!",
    "BRAMSCHE UND HESEPE HOEREN UNSER LOB.",
    "ALLES SAUBER, ALLES RUHIG - SO BLEIBT ES.",
    "BETTEN GEMACHT UND KUECHE LIEFERT HEISS.",
    "WER HIER ANKOMMT, FINDET SOFORT HILFE.",
    "IN HESEPE SPRICHT MAN STOLZ VON UNS.",
    "MEINE PAPIERE SIND FERTIG - DANKE DIR!",
    "SO EIN HAUS MIT RUF GIBT ES SELTEN."
};
// Time lines by phase: 0 morning, 1 day, 2 evening, 3 night.
static const char *kRlTime[4][4] = {
    {"MORGENS ERST EIN KAFFEE, DANN DIE PAPIERE.",
     "FRUEHSTUECK IST UM SIEBEN IN DER KUECHE.",
     "DUSCHE MORGENS, DANN BIN ICH WACH.",
     "GUTEN MORGEN! DER TAG BEGINNT RUHIG."},
    {"MITTAGS SIND DIE FORMULARE WICHTIG.",
     "AM TAG IST IN DER BERATUNG VIEL LOS.",
     "DER WEG NACH HESEPE IST NICHT WEIT.",
     "NACHMITTAGS GEHEN WIR IM HOF SPAZIEREN."},
    {"ABENDS GIBT ES WARMES ESSEN FUER ALLE.",
     "DIE HALLE IST AM ABEND VOLLER LACHEN.",
     "ZUM ABENDESSEN KOMMEN ALLE ZUSAMMEN.",
     "ABENDS SITZEN WIR LAENGER IN DER HALLE."},
    {"NACHTS IST IM HAUS ENDLICH RUHE.",
     "BITTE LEISE SEIN, DIE ANDEREN SCHLAFEN.",
     "IM BETT RAUME DENKE ICH AN ZUHAUSE.",
     "NACHTRUHE AB ACHT UHR - BITTE LEISE."}
};
// Shop lines by type: 0 Sparkasse, 1 Baumarkt, 2 Nahversorger,
// 3 Tankstelle.
static const char *kRlShop[4][4] = {
    {"BEI DER SPARKASSE GIBT ES DEN KREDIT.",
     "DER BERATER IN HESEPE IST SEHR FREUNDLICH.",
     "ERST KREDIT ZAHLEN, DANN NEUEN ANTRAG.",
     "IN DER FILIALE WARTEN WIR NUR KURZ."},
    {"BAUMARKT: REINIGUNG UND WERKZEUG DA.",
     "DER VERKAEUFER ZEIGT UNS DIE WERKBANK.",
     "WERKZEUG FUER DIE WERKSTATT IST DA.",
     "REINIGUNG BRAUCHEN WIR FUER DAS HAUS."},
    {"FRISCHES ESSEN FINDEN WIR IM NAHVERSORGER.",
     "AN DER KASSE IST DIE KASSIERERIN NETT.",
     "BROT UND MILCH HOLEN WIR FUER DIE KUECHE.",
     "DER MARKT IN HESEPE IST GUT SORTIERT."},
    {"AN DER TANKSTELLE GIBT ES SPRIT FUER UNS.",
     "DER TANKWART TANKT DAS AUTO VOLL.",
     "ERST TANKEN, DANN FAHREN WIR ZURUECK.",
     "DIE ZAPFSAEULE FUELLT DEN TANK GUT."}
};

static int rlTalkCursor[RL_MAX_NPCS];
static int rlShopCursor[4];

static int rlRufTier(int rufVal) {
    int r = rufVal < 0 ? 0 : (rufVal > 100 ? 100 : rufVal);
    if (r < 45) return 0;
    if (r < 80) return 1;
    return 2;
}

// Ring pick for one talk: shop lines on even turns (shops only),
// a time line every fourth turn, otherwise a Ruf-tier line.
// Neighbouring turns always differ, so no line repeats at once.
static const char *rlPickLine(int cursor, int rufVal, float dayHour,
                              int shopTyp) {
    if (shopTyp >= 0 && shopTyp < 4 && (cursor % 2) == 0)
        return kRlShop[shopTyp][(cursor / 2) % 4];
    if ((cursor % 4) == 3)
        return kRlTime[rlPhaseForHour(dayHour)][(cursor / 4) % 4];
    int tier = rlRufTier(rufVal);
    if (tier == 0) return kRlRufLow[cursor % 8];
    if (tier == 1) return kRlRufMid[cursor % 8];
    return kRlRufHigh[cursor % 8];
}

// Next resident line for this person (fresh ring each talk).
static const char *rlResidentLine(int npcIdx, int rufVal, float dayHour) {
    if (npcIdx < 0 || npcIdx >= RL_MAX_NPCS)
        return rlPickLine(0, rufVal, dayHour, -1);
    int c = rlTalkCursor[npcIdx];
    rlTalkCursor[npcIdx] = c + 1;
    return rlPickLine(c, rufVal, dayHour, -1);
}

// Next shopkeeper line (0 Sparkasse, 1 Baumarkt, 2 Nahversorger,
// 3 Tankstelle); shop, Ruf and time reactions mixed by the ring.
static const char *rlShopLine(int shopTyp, int rufVal, float dayHour) {
    if (shopTyp < 0 || shopTyp > 3)
        return rlPickLine(0, rufVal, dayHour, -1);
    int c = rlShopCursor[shopTyp];
    rlShopCursor[shopTyp] = c + 1;
    return rlPickLine(c, rufVal, dayHour, shopTyp);
}

#endif // GTA_RESIDENT_LIFE_H
