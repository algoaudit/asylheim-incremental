/*
 * gta_mob_mentality.h - Asylanten-Meute: schnellere Aggression und
 * Solidarität der Bewohner (PS2 + Web-Spiegelung, reine Logik).
 *
 * Wer einen Bewohner schlägt/erschiesst, eine Waffe fuchtelt, beim
 * Roulette absahnt, eine Sprengung auslöst oder (später) ein Bett
 * anzündet, bekommt es mit einer solidarischen Meute zu tun: die
 * Stimmung (0..100) steigt bei Wiederholung deutlich schneller,
 * einzelne Bewohner merken sich den Groll, schliessen sich in einem
 * Solidaritätsradius zusammen, kreisen den Spieler ein und prügeln
 * ab der Eskalationsstufe AGGRESSIV zu. Beruhigung: Abstand + Zeit,
 * Dusche/Essen am Stationenrand, Entschuldigung gegen Bezahlung.
 *
 * Reine C++98-Logik ohne Heap und ohne Renderer-Kenntnis. Der Adapter
 * in main_ps2.cpp füllt je Bild Positions-/Berechtigungs-Arrays
 * (28 NPC-Slots, nur eingezogene lebende Bewohner sind elgible),
 * bewegt die Meute-Mitglieder auf die Ringziele und wendet den
 * Schaden über hurtPlayer() an. Die Web-Version spiegelt dieselben
 * Regeln in src/main.js (MOB-LOGIC-Block).
 *
 * Öffentliche API (fremde Systeme/doecken nur diese an):
 *   mobProvokeKind(kind, x, y, severity, ruf)  - globaler Zustand
 *   mobOnResidentHitKind(idx, dmg, x, y, shot) - Treffer auf Person
 *   mobUpdateGlobal(dt, px, py, npcX, npcY, eligible) - je Bildfolge
 *   mobProvoke / mobOnResidentHit / mobUpdate (Kurzformen unten)
 *   mobCalmGlobal(moodDrop, grudgeDrop)        - Beruhigung (Dusche
 *     legt 6 ab, Entschuldigung 25, Flucht wirkt über mobUpdate)
 * Brand-/Boxkampf-Chunks rufen mobProvokeKind(MOB_KIND_FIRE, ...)
 * bzw. MOB_KIND_HIT_MELEE auf, ohne hier etwas zu kennen.
 *
 * Spielstand: MobSave ist der Checkpoint-Ausschnitt (append-only in
 * CheckpointState). mobPack/mobUnpack klemmen jeden Wert einzeln,
 * ein alter oder kaputter Stand erzeugt keine Phantom-Meute:
 * Mitglieder kommen nur mit gesetztem Maskenbit und gueltiger Stufe
 * zurueck, mobSanitize wirft Tote/Abwesende sofort heraus.
 */
#ifndef GTA_MOB_MENTALITY_H
#define GTA_MOB_MENTALITY_H

#include <math.h>
#include <string.h>

#define MOB_MAX_NPCS 28
#define MOB_KIND_HIT_MELEE    0 /* Faust/Messer/Schlaeger auf Bewohner */
#define MOB_KIND_HIT_SHOT     1 /* Schuss auf Bewohner */
#define MOB_KIND_WEAPON       2 /* Waffe ziehen/fuchteln, Schuss in Luft */
#define MOB_KIND_ROULETTE_WIN 3 /* Roulette-Gewinn vor aller Augen */
#define MOB_KIND_EXPLOSION    4 /* Sprengung / Weste hochgegangen */
#define MOB_KIND_FIRE         5 /* Brandstiftung (Hook fuer spaetere Chunks) */
#define MOB_KIND_DISTURBANCE  6 /* Ruhe stoeren: Schlägerei-Verlierer, Lärm */
#define MOB_KIND_COUNT        7

/* Eskalationsstufen aus der Stimmung: Schwellen 0/25/50/70/85. */
#define MOB_LEVEL_RUHIG      0
#define MOB_LEVEL_GENERVT    1
#define MOB_LEVEL_SAUER      2
#define MOB_LEVEL_AGGRESSIV  3
#define MOB_LEVEL_MEUTE      4

#define MOB_HOT_WINDOW_SEC 20.0f /* Wiederholung in diesem Fenster staerkt */
#define MOB_APOLOGY_COST   15    /* EUR, Zahlt der Adapter bei mobCalmGlobal */

struct MobState {
    float mood;                 /* 0..100 globale Meute-Stimmung */
    float grudge[MOB_MAX_NPCS]; /* 0..100 Groll je Bewohner */
    int joined[MOB_MAX_NPCS];   /* 1 = Meute-Mitglied */
    float atkCd[MOB_MAX_NPCS];  /* Schlaeger-Takt je Mitglied (s) */
    float hotT;                 /* s seit letzter Provokation */
    int chain;                  /* Provokationen in der Kette (Wiederholung) */
    float lastX, lastY;         /* Ort der letzten Provokation */
    float barkT;                /* Bark-Abklingen (Spam-Schutz) */
    int lastKind;               /* letzte Provokationsart (Bark-Wahl) */
    int members;                /* Anzahl joined (gezählt, nie geraten) */
    int level;                  /* 0..4, aus mood abgeleitet */
};

/* Checkpoint-Ausschnitt: feste Felder, kein Struct-Abbild auf Disc. */
struct MobSave {
    float mood;
    float grudge[MOB_MAX_NPCS];
    unsigned int memberMask;    /* Bit i = NPC i war Meute-Mitglied */
    float atkCd[MOB_MAX_NPCS];
    float hotT;
    int chain;
    float lastX, lastY;
    int lastKind;
    int level;
};

static MobState gMobState; /* globaler Zustand für die Kurz-API */

static float mobClampF(float v, float lo, float hi) {
    if (!(v >= lo)) return lo; /* faengt NaN gleich mit ab */
    return v > hi ? hi : v;
}

static int mobLevelForMood(float mood) {
    if (mood >= 85.0f) return MOB_LEVEL_MEUTE;
    if (mood >= 70.0f) return MOB_LEVEL_AGGRESSIV;
    if (mood >= 50.0f) return MOB_LEVEL_SAUER;
    if (mood >= 25.0f) return MOB_LEVEL_GENERVT;
    return MOB_LEVEL_RUHIG;
}

static const char *mobLevelName(int level) {
    if (level >= MOB_LEVEL_MEUTE) return "MEUTE";
    if (level == MOB_LEVEL_AGGRESSIV) return "AGGRESSIV";
    if (level == MOB_LEVEL_SAUER) return "SAUER";
    if (level == MOB_LEVEL_GENERVT) return "GENERVT";
    return "RUHIG";
}

static const char *mobKindName(int kind) {
    if (kind == MOB_KIND_HIT_MELEE) return "SCHLAEGEREI";
    if (kind == MOB_KIND_HIT_SHOT) return "SCHUSS";
    if (kind == MOB_KIND_WEAPON) return "WAFFE";
    if (kind == MOB_KIND_ROULETTE_WIN) return "ROULETTE-GEWINN";
    if (kind == MOB_KIND_EXPLOSION) return "SPRENGUNG";
    if (kind == MOB_KIND_FIRE) return "BRAND";
    if (kind == MOB_KIND_DISTURBANCE) return "STOERUNG";
    return "VORFALL";
}

/* Barks je Art: kurz, schwarz, Landkreis-Ton. Die Banner-Texte
 * (DIE MEUTE KOMMT / PRUEGELSTRAFE) setzt der Adapter bei Stufenwechsel. */
static const char *mobBarkFor(int kind, int level) {
    if (level >= MOB_LEVEL_MEUTE && kind != MOB_KIND_FIRE)
        return "ALLE DA! DAS IST JETZT UNSERE RUNDE!";
    if (kind == MOB_KIND_HIT_MELEE) return "HAND WEG VON UNSEREN LEUTEN!";
    if (kind == MOB_KIND_HIT_SHOT) return "SCHUSS! DAS WAR ZU VIEL!";
    if (kind == MOB_KIND_WEAPON) return "WAFFE RUNTER, CHEF!";
    if (kind == MOB_KIND_ROULETTE_WIN) return "DER SAHNT WIEDER AB!";
    if (kind == MOB_KIND_EXPLOSION) return "KNALLT ES JETZT UEBERALL?";
    if (kind == MOB_KIND_FIRE) return "ES BRENNT! FEUER! AUSRUECKEN!";
    if (kind == MOB_KIND_DISTURBANCE) return "RUHE HIER! KEIN SPIELPLATZ!";
    return "WIR HABEN DICH IM AUGE!";
}

static const char *mobCalmBark(void) {
    return "NA GUT - HAUSVERBOT VORBEI. BENIMM DICH.";
}

/* Grundanstieg je Art: Schuss und Brand am schlimmsten, blosser
 * Lärm klein. Das ist der "schnellere" Aufbau gegenueber dem alten
 * Roulette-Alleinwert (100 erst nach vielen Runden). */
static float mobBaseGain(int kind) {
    if (kind == MOB_KIND_HIT_MELEE) return 16.0f;
    if (kind == MOB_KIND_HIT_SHOT) return 26.0f;
    if (kind == MOB_KIND_WEAPON) return 9.0f;
    if (kind == MOB_KIND_ROULETTE_WIN) return 11.0f;
    if (kind == MOB_KIND_EXPLOSION) return 20.0f;
    if (kind == MOB_KIND_FIRE) return 28.0f;
    if (kind == MOB_KIND_DISTURBANCE) return 6.0f;
    return 8.0f;
}

/* Respekt-Perk: ab Ruf 80 startet die Meute eine Spur langsamer. */
static float mobRespectFactor(int ruf) {
    if (ruf >= 80) return 0.70f;
    if (ruf >= 60) return 0.85f;
    return 1.0f;
}

static float mobSeverityMult(int severity) {
    if (severity <= 1) return 1.0f;
    if (severity == 2) return 1.4f;
    if (severity == 3) return 1.9f;
    return 1.0f + 0.3f * (float)severity;
}

/* Wiederholung wirkt: Kette 1..5 gibt bis x2. Davon lebt das
 * "schneller aggressiv als bisher". */
static float mobChainMult(int chain) {
    int c = chain - 1;
    if (c < 0) c = 0;
    if (c > 4) c = 4;
    return 1.0f + 0.25f * (float)c;
}

static float mobGainFor(int kind, int severity, int chain, int ruf) {
    return mobBaseGain(kind) * mobSeverityMult(severity)
         * mobChainMult(chain) * mobRespectFactor(ruf);
}

/* Solidaritätsradius um den Vorfallort (m), waechst mit der Stufe:
 * GENERVT hoert nur den Nachbartisch, MEUTE das halbe Heim. */
static float mobSolidarityRadius(int level) {
    return 5.0f + 2.5f * (float)(level < 0 ? 0 : (level > 4 ? 4 : level));
}

/* Wie viele Bewohner sich hoechstens zusammenschliessen. */
static int mobMaxMembers(int level) {
    static const int kMax[5] = {0, 2, 4, 7, 10};
    if (level < 0) level = 0;
    if (level > 4) level = 4;
    return kMax[level];
}

/* Laufgeschwindigkeit der Meute (m/s): deutlich, aber spritbar. */
static float mobSpeedFor(int level) {
    if (level < 0) level = 0;
    if (level > 4) level = 4;
    return 2.3f + 0.35f * (float)level;
}

static void mobRecount(MobState *st) {
    int i, n = 0;
    if (!st) return;
    for (i = 0; i < MOB_MAX_NPCS; i++) if (st->joined[i]) n++;
    st->members = n;
    st->level = mobLevelForMood(st->mood);
}

static void mobInit(MobState *st) {
    int i;
    if (!st) return;
    st->mood = 0.0f;
    st->hotT = 999.0f;
    st->chain = 0;
    st->lastX = 0.0f; st->lastY = 0.0f;
    st->barkT = 0.0f;
    st->lastKind = -1;
    for (i = 0; i < MOB_MAX_NPCS; i++) {
        st->grudge[i] = 0.0f;
        st->joined[i] = 0;
        st->atkCd[i] = 0.0f;
    }
    mobRecount(st);
}

/* Einstieg aller Provokationen: Kette pflegen, Stimmung heben.
 * Rueckgabe: tatsaechlicher Stimmungs-Anstieg (fuer Log/Tests). */
static float mobApplyGain(MobState *st, int kind, float x, float y,
                          int severity, int ruf) {
    float gain;
    if (!st) return 0.0f;
    if (st->hotT <= MOB_HOT_WINDOW_SEC) {
        st->chain++;
        if (st->chain > 12) st->chain = 12;
    } else {
        st->chain = 1;
    }
    gain = mobGainFor(kind, severity, st->chain, ruf);
    st->mood = mobClampF(st->mood + gain, 0.0f, 100.0f);
    st->hotT = 0.0f;
    st->lastX = x; st->lastY = y;
    st->lastKind = kind;
    if (st->barkT < 0.25f) st->barkT = 0.25f;
    mobRecount(st);
    return gain;
}

static void mobProvoke(MobState *st, int kind, float x, float y,
                       int severity, int ruf) {
    (void)mobApplyGain(st, kind, x, y, severity, ruf);
}

/* Treffer auf einen Bewohner: Stimmung rauf und Groll des Opfers
 * merken. Ruf nur fuer den Respekt-Faktor (0 = neutral). */
static float mobOnResidentHitState(MobState *st, int npcIdx, float dmg,
                                   float x, float y, int isShot, int ruf) {
    int severity = dmg >= 50.0f ? 3 : (dmg >= 15.0f ? 2 : 1);
    float gain;
    if (!st) return 0.0f;
    gain = mobApplyGain(st, isShot ? MOB_KIND_HIT_SHOT : MOB_KIND_HIT_MELEE,
                        x, y, severity, ruf);
    if (npcIdx >= 0 && npcIdx < MOB_MAX_NPCS)
        st->grudge[npcIdx] = mobClampF(st->grudge[npcIdx] + 12.0f + dmg * 0.25f,
                                       0.0f, 100.0f);
    return gain;
}

/* Schaden eines Meute-Schlags: Stufe rauf, Schaden rauf; grosser
 * Groll = gezielter Tritt (bei MEUTE ab Groll 60 wie ein Schlaeger). */
static int mobDamageFor(const MobState *st, int npcIdx) {
    float g = 0.0f;
    int base;
    if (!st) return 0;
    if (npcIdx >= 0 && npcIdx < MOB_MAX_NPCS) g = st->grudge[npcIdx];
    if (st->level >= MOB_LEVEL_MEUTE) base = 10;
    else if (st->level == MOB_LEVEL_AGGRESSIV) base = 7;
    else if (st->level == MOB_LEVEL_SAUER) base = 5;
    else if (st->level == MOB_LEVEL_GENERVT) base = 3;
    else return 0;
    base += (int)(g * 0.06f);
    if (st->level >= MOB_LEVEL_MEUTE && g > 60.0f) base += 3; /* Schlaeger-Moment */
    if (base > 18) base = 18;
    return base;
}

/* Schlagtakt: hoehere Stufe und groesserer Groll = schnellerer Tritt,
 * aber nie schneller als 0,45 s (sonst frisst die Meute den Spieler
 * in einem Frame auf). */
static float mobAttackCdFor(const MobState *st, int npcIdx) {
    float cd, g = 0.0f;
    if (!st) return 1.0f;
    if (npcIdx >= 0 && npcIdx < MOB_MAX_NPCS) g = st->grudge[npcIdx];
    if (st->level >= MOB_LEVEL_MEUTE) cd = 0.72f;
    else if (st->level == MOB_LEVEL_AGGRESSIV) cd = 1.0f;
    else if (st->level == MOB_LEVEL_SAUER) cd = 1.3f;
    else cd = 1.6f;
    cd -= g * 0.004f;
    return cd < 0.45f ? 0.45f : cd;
}

static int mobIsMember(const MobState *st, int npcIdx) {
    if (!st || npcIdx < 0 || npcIdx >= MOB_MAX_NPCS) return 0;
    return st->joined[npcIdx] ? 1 : 0;
}

/* Darf dieses Mitglied jetzt zuschlagen? Setzt den Takt gleich mit
 * zurueck und gibt den Schaden (0 = kein Schlag). Nur ab AGGRESSIV
 * wird gepruegelt; darunter wird eingekreist und gerufen. */
static int mobTryAttack(MobState *st, int npcIdx, float distToPlayer) {
    if (!st || !mobIsMember(st, npcIdx)) return 0;
    if (st->level < MOB_LEVEL_AGGRESSIV) return 0;
    if (distToPlayer < 0.0f || distToPlayer > 1.6f) return 0;
    if (st->atkCd[npcIdx] > 0.0f) return 0;
    st->atkCd[npcIdx] = mobAttackCdFor(st, npcIdx);
    return mobDamageFor(st, npcIdx);
}

/* Ringziel um den Spieler: Mitglieder bekommen feste Winkelplaetze
 * (Reihenfolge nach NPC-Index), alle auf einem Punkt waere ein
 * Klumpen und kein Einkreisen. Rueckgabe 0 wenn kein Mitglied. */
static int mobEncircleTarget(const MobState *st, int npcIdx,
                             float px, float py, float *outX, float *outY) {
    int i, rank = 0, total = 0;
    float ang;
    if (!st || !outX || !outY || !mobIsMember(st, npcIdx)) return 0;
    for (i = 0; i < MOB_MAX_NPCS; i++) {
        if (!st->joined[i]) continue;
        if (i < npcIdx) rank++;
        total++;
    }
    if (total <= 0) total = 1;
    ang = (float)rank * 6.2831853f / (float)total + 0.6f * (float)st->level;
    *outX = px + cosf(ang) * 1.3f;
    *outY = py + sinf(ang) * 1.3f;
    return 1;
}

/* Teilnehmer auswaehlen: Naehe zum Vorfallort (oder herausragender
 * Groll) entscheidet, die Stufe deckelt die Zahl. Tote und vom
 * Adapter als beschaeftigt markierte Bewohner (eligible==0) nie. */
static void mobRecruit(MobState *st, const float *npcX, const float *npcY,
                       const int *eligible, float px, float py) {
    int idx[MOB_MAX_NPCS];
    float dist[MOB_MAX_NPCS];
    int i, j, n = 0, cap;
    float ring;
    if (!st || !npcX || !npcY || !eligible) return;
    cap = mobMaxMembers(st->level);
    ring = mobSolidarityRadius(st->level);
    for (i = 0; i < MOB_MAX_NPCS; i++) {
        float dx, dy, d;
        if (!eligible[i] || st->joined[i]) continue;
        dx = npcX[i] - st->lastX; dy = npcY[i] - st->lastY;
        d = sqrtf(dx * dx + dy * dy);
        dx = npcX[i] - px; dy = npcY[i] - py;
        {
            float dp = sqrtf(dx * dx + dy * dy);
            if (dp * 0.7f < d) d = dp * 0.7f; /* Spielernaehe zaehlt fast gleich */
        }
        if (st->grudge[i] >= 40.0f) d -= 1000.0f; /* Opfer/Groll-Veteran zuerst */
        if (d <= ring || st->grudge[i] >= 40.0f) {
            idx[n] = i; dist[n] = d; n++;
        }
    }
    /* Auswahl-Sortierung nach Score aufsteigend (28 Slots, billig). */
    for (i = 0; i < n; i++) {
        int m = i;
        for (j = i + 1; j < n; j++) if (dist[j] < dist[m]) m = j;
        if (m != i) {
            float td = dist[i]; dist[i] = dist[m]; dist[m] = td;
            int ti = idx[i]; idx[i] = idx[m]; idx[m] = ti;
        }
    }
    for (i = 0; i < n && i < cap; i++) {
        /* schon beigetretene zaehlen in die Obergrenze mit ein */
        int already = 0, k;
        for (k = 0; k < MOB_MAX_NPCS; k++) if (st->joined[k]) already++;
        if (already >= cap) break;
        st->joined[idx[i]] = 1;
    }
    mobRecount(st);
}

/* Obergrenze nach Stufe durchsetzen: Naechste zum Spieler bleiben,
 * der groesste Grolltraeger (Opfer) faellt nie heraus, solange er
 * lebt und die Meute ueberhaupt noch existiert (Stufe >= 1). */
static void mobEnforceCap(MobState *st, const float *npcX, const float *npcY,
                          float px, float py) {
    int idx[MOB_MAX_NPCS];
    float dist[MOB_MAX_NPCS];
    int i, j, n = 0, cap, victim = -1;
    float bestG = -1.0f;
    if (!st || !npcX || !npcY) return;
    cap = mobMaxMembers(st->level);
    for (i = 0; i < MOB_MAX_NPCS; i++) {
        if (!st->joined[i]) continue;
        idx[n] = i;
        {
            float dx = npcX[i] - px, dy = npcY[i] - py;
            dist[n] = sqrtf(dx * dx + dy * dy);
        }
        n++;
        if (st->grudge[i] > bestG) { bestG = st->grudge[i]; victim = i; }
    }
    if (n <= cap) return;
    for (i = 0; i < n; i++) {
        int m = i;
        for (j = i + 1; j < n; j++) if (dist[j] < dist[m]) m = j;
        if (m != i) {
            float td = dist[i]; dist[i] = dist[m]; dist[m] = td;
            int ti = idx[i]; idx[i] = idx[m]; idx[m] = ti;
        }
    }
    for (i = 0; i < MOB_MAX_NPCS; i++) st->joined[i] = 0;
    for (i = 0; i < n && i < cap; i++) st->joined[idx[i]] = 1;
    if (victim >= 0 && cap > 0 && bestG >= 40.0f && !st->joined[victim]) {
        /* Fernstes eingetauschtes Mitglied weicht dem Opfer. */
        for (i = cap - 1; i >= 0; i--) {
            if (st->joined[idx[i]]) { st->joined[idx[i]] = 0; break; }
        }
        st->joined[victim] = 1;
    }
    mobRecount(st);
}

/* Tote/off-stage/beschaeftigte sofort heraus (keine Phantom-Meute
 * nach Tod, Ladezustand oder Tanz). */
static void mobSanitize(MobState *st, const int *eligible) {
    int i;
    if (!st || !eligible) return;
    for (i = 0; i < MOB_MAX_NPCS; i++) {
        if (!eligible[i]) { st->joined[i] = 0; st->atkCd[i] = 0.0f; }
    }
    mobRecount(st);
}

/* Beruhigung in einer Zahl: Dusche/Essen (adapter-getaktet, kleine
 * Betraege), Entschuldigung zahlen (MOOD -25), Abstand wirkt über
 * mobUpdate schneller. Kette wird gebrochen - Ruhe kauft man sich. */
static void mobCalmAmount(MobState *st, float moodDrop, float grudgeDrop) {
    int i;
    if (!st) return;
    if (moodDrop < 0.0f) moodDrop = 0.0f;
    if (grudgeDrop < 0.0f) grudgeDrop = 0.0f;
    st->mood = mobClampF(st->mood - moodDrop, 0.0f, 100.0f);
    for (i = 0; i < MOB_MAX_NPCS; i++)
        st->grudge[i] = mobClampF(st->grudge[i] - grudgeDrop, 0.0f, 100.0f);
    if (moodDrop >= 10.0f) st->chain = 0;
    mobRecount(st);
    if (st->level <= MOB_LEVEL_RUHIG) {
        for (i = 0; i < MOB_MAX_NPCS; i++) st->joined[i] = 0;
        mobRecount(st);
    }
}

/* Je Bildfolge: Timer, Abklingen, Beitritt, Obergrenze.
 * "Weit weg" = Spieler ist >12 m vom Vorfallort und kein Mitglied
 * steht im Nahkampf: dann klingt die Stimmung mit 1,6/s ab (meist
 * ist der Spieler dann schon ueber alle Berge). Sonst 0,45/s -
 * langsam, aber die Meute laesst bei Flucht sichtbar los.
 * Groll klingt immer langsamer nach (Erinnerung bleibt). */
static void mobUpdate(MobState *st, float dt, float px, float py,
                      const float *npcX, const float *npcY,
                      const int *eligible) {
    int i;
    float rate, grate;
    int farAway = 1, nearMember = 0;
    if (!st || !npcX || !npcY || !eligible) return;
    if (!(dt > 0.0f)) dt = 0.0f;
    if (dt > 1.0f) dt = 1.0f;
    st->hotT += dt;
    if (st->hotT > 25.0f) st->chain = 0;
    if (st->barkT > 0.0f) st->barkT -= dt;
    for (i = 0; i < MOB_MAX_NPCS; i++) {
        if (st->atkCd[i] > 0.0f) st->atkCd[i] -= dt;
        if (st->joined[i] && eligible[i]) {
            float dx = npcX[i] - px, dy = npcY[i] - py;
            if (dx * dx + dy * dy < 9.0f) nearMember = 1; /* <3m am Spieler */
        }
    }
    {
        float dx = px - st->lastX, dy = py - st->lastY;
        farAway = (dx * dx + dy * dy > 144.0f && !nearMember) ? 1 : 0;
    }
    rate = farAway ? 1.6f : 0.45f;
    if (nearMember && st->level >= MOB_LEVEL_AGGRESSIV) rate = 0.15f;
    grate = farAway ? 0.8f : 0.35f;
    st->mood = mobClampF(st->mood - rate * dt, 0.0f, 100.0f);
    for (i = 0; i < MOB_MAX_NPCS; i++)
        if (st->grudge[i] > 0.0f)
            st->grudge[i] = mobClampF(st->grudge[i] - grate * dt, 0.0f, 100.0f);
    mobRecount(st);
    mobSanitize(st, eligible);
    if (st->level >= MOB_LEVEL_GENERVT) {
        mobRecruit(st, npcX, npcY, eligible, px, py);
        mobEnforceCap(st, npcX, npcY, px, py);
    } else {
        for (i = 0; i < MOB_MAX_NPCS; i++) st->joined[i] = 0;
        mobRecount(st);
    }
}

/* ---- Spielstand: Pack/Unpack mit Einzelklemmung je Feld -------- */
static void mobPack(const MobState *st, MobSave *sv) {
    int i;
    if (!sv) return;
    if (!st) { memset(sv, 0, sizeof(*sv)); return; }
    sv->mood = mobClampF(st->mood, 0.0f, 100.0f);
    sv->memberMask = 0u;
    for (i = 0; i < MOB_MAX_NPCS; i++) {
        sv->grudge[i] = mobClampF(st->grudge[i], 0.0f, 100.0f);
        sv->atkCd[i] = mobClampF(st->atkCd[i], 0.0f, 3.0f);
        if (st->joined[i]) sv->memberMask |= (1u << i);
    }
    sv->hotT = mobClampF(st->hotT, 0.0f, 999.0f);
    sv->chain = st->chain < 0 ? 0 : (st->chain > 12 ? 12 : st->chain);
    sv->lastX = st->lastX; sv->lastY = st->lastY;
    sv->lastKind = st->lastKind;
    sv->level = mobLevelForMood(sv->mood);
}

static void mobUnpack(const MobSave *sv, MobState *st) {
    int i;
    if (!st) return;
    if (!sv) { mobInit(st); return; }
    mobInit(st);
    st->mood = mobClampF(sv->mood, 0.0f, 100.0f);
    for (i = 0; i < MOB_MAX_NPCS; i++) {
        st->grudge[i] = mobClampF(sv->grudge[i], 0.0f, 100.0f);
        st->atkCd[i] = mobClampF(sv->atkCd[i], 0.0f, 3.0f);
        st->joined[i] = (sv->memberMask & (1u << i)) ? 1 : 0;
    }
    st->hotT = mobClampF(sv->hotT, 0.0f, 999.0f);
    st->chain = sv->chain < 0 ? 0 : (sv->chain > 12 ? 12 : sv->chain);
    st->lastX = sv->lastX; st->lastY = sv->lastY;
    st->lastKind = sv->lastKind;
    st->barkT = 0.0f;
    mobRecount(st);
    /* Stufe 0 traegt keine Meute mit sich herum (kein Phantom). */
    if (st->level <= MOB_LEVEL_RUHIG) {
        for (i = 0; i < MOB_MAX_NPCS; i++) st->joined[i] = 0;
        mobRecount(st);
    }
}

/* ---- Globale Kurz-API (Aufrufer ohne Eigenzustand) -------------- */
/* Fremde Chunks (Brand, Boxkampf, Sprengung) sprechen nur diese
 * Funktionen an; der Adapter in main_ps2.cpp nutzt zusaetzlich die
 * Positions-Variante mobUpdate(st, ...) mit den NPC-Arrays. */
static void mobProvokeKind(int kind, float x, float y, int severity, int ruf) {
    mobProvoke(&gMobState, kind, x, y, severity, ruf);
}

static void mobProvoke(int kind, float x, float y, int severity) {
    mobProvokeKind(kind, x, y, severity, 0);
}

static float mobOnResidentHitKind(int npcIdx, float dmg, float x, float y,
                                  int isShot, int ruf) {
    return mobOnResidentHitState(&gMobState, npcIdx, dmg, x, y, isShot, ruf);
}

static float mobOnResidentHit(int npcIdx, float dmg, float x, float y) {
    return mobOnResidentHitKind(npcIdx, dmg, x, y, 0, 0);
}

static void mobCalmGlobal(float moodDrop, float grudgeDrop) {
    mobCalmAmount(&gMobState, moodDrop, grudgeDrop);
}

/* Nur Timer/Abklingen ohne NPC-Arrays (fremde Aufrufer, die keine
 * Positionen kennen). Der Spiel-Adapter nutzt die volle Variante. */
static void mobUpdate(float dt) {
    MobState *st = &gMobState;
    int i;
    if (!(dt > 0.0f)) return;
    if (dt > 1.0f) dt = 1.0f;
    st->hotT += dt;
    if (st->hotT > 25.0f) st->chain = 0;
    if (st->barkT > 0.0f) st->barkT -= dt;
    for (i = 0; i < MOB_MAX_NPCS; i++) {
        if (st->atkCd[i] > 0.0f) st->atkCd[i] -= dt;
        if (st->grudge[i] > 0.0f)
            st->grudge[i] = mobClampF(st->grudge[i] - 0.35f * dt, 0.0f, 100.0f);
    }
    st->mood = mobClampF(st->mood - 0.45f * dt, 0.0f, 100.0f);
    mobRecount(st);
}

static void mobUpdateGlobal(float dt, float px, float py,
                            const float *npcX, const float *npcY,
                            const int *eligible) {
    mobUpdate(&gMobState, dt, px, py, npcX, npcY, eligible);
}

/* ---- Boot-Selbsttest: deterministische Regeln, kein Spielstand -- */
static void mobTestCheck(int cond, int *pass, int *fail) {
    if (cond) (*pass)++; else (*fail)++;
}

static int mobSelfTest(void) {
    int pass = 0, fail = 0, i;
    MobState a, b;
    MobSave sv;
    float xs[MOB_MAX_NPCS], ys[MOB_MAX_NPCS];
    int el[MOB_MAX_NPCS];
    float g1, g2, mBefore, d1, d2, tx1, ty1, tx2, ty2;

    for (i = 0; i < MOB_MAX_NPCS; i++) {
        xs[i] = 30.0f + (float)i; ys[i] = 30.0f; el[i] = 1;
    }
    /* 1: Nahkampf-Treffer hebt Stimmung ordentlich, Opfer merkt Groll */
    mobInit(&a);
    g1 = mobOnResidentHitState(&a, 0, 10.0f, 0.0f, 0.0f, 0, 0);
    mobTestCheck(g1 >= 15.0f && g1 <= 30.0f && a.grudge[0] > 10.0f, &pass, &fail);
    /* 2: Wiederholung in der Kette hebt den Zuwachs sichtbar */
    mBefore = a.mood;
    g2 = mobOnResidentHitState(&a, 0, 10.0f, 0.0f, 0.0f, 0, 0);
    mobTestCheck(g2 > g1 * 1.1f && a.mood > mBefore + g2 - 0.01f, &pass, &fail);
    /* 3: Schuss ist schlimmer als Pruegelei, Roulette kleiner */
    mobInit(&a); d1 = mobOnResidentHitState(&a, 1, 60.0f, 0.0f, 0.0f, 1, 0);
    mobInit(&b); mobProvoke(&b, MOB_KIND_ROULETTE_WIN, 0.0f, 0.0f, 1, 0);
    d2 = b.mood;
    mobTestCheck(d1 > 30.0f && d2 > 5.0f && d2 < d1, &pass, &fail);
    /* 4: Eskalationsstufen an festen Schwellen */
    mobTestCheck(mobLevelForMood(0.0f) == 0 && mobLevelForMood(24.0f) == 0
              && mobLevelForMood(25.0f) == 1 && mobLevelForMood(60.0f) == 2
              && mobLevelForMood(75.0f) == 3 && mobLevelForMood(90.0f) == 4,
              &pass, &fail);
    /* 5: Respekt-Perk bremst den Aufbau (Ruf 90 langsamer als Ruf 10) */
    mobInit(&a); mobProvoke(&a, MOB_KIND_HIT_MELEE, 0.0f, 0.0f, 2, 10);
    mobInit(&b); mobProvoke(&b, MOB_KIND_HIT_MELEE, 0.0f, 0.0f, 2, 90);
    mobTestCheck(b.mood < a.mood * 0.85f, &pass, &fail);
    /* 6: Brand-Hook ist der haerteste Fall, Stoerung der kleinste */
    mobInit(&a); mobProvoke(&a, MOB_KIND_FIRE, 0.0f, 0.0f, 1, 0);
    mobInit(&b); mobProvoke(&b, MOB_KIND_DISTURBANCE, 0.0f, 0.0f, 1, 0);
    mobTestCheck(a.mood > 24.0f && b.mood > 0.0f && b.mood < 10.0f, &pass, &fail);
    /* 7: Beitritt - nahe kommen, Ferne und Beschaeftigte nicht */
    mobInit(&a);
    mobOnResidentHitState(&a, 0, 10.0f, 0.0f, 0.0f, 0, 0);
    mobOnResidentHitState(&a, 0, 10.0f, 0.0f, 0.0f, 0, 0);
    mobOnResidentHitState(&a, 0, 10.0f, 0.0f, 0.0f, 0, 0);
    xs[0] = 1.0f; ys[0] = 0.0f; xs[1] = 2.0f; ys[1] = 0.0f;
    xs[2] = 3.0f; ys[2] = 0.0f; xs[3] = 25.0f; ys[3] = 0.0f;
    xs[4] = 2.5f; ys[4] = 0.0f; el[4] = 0;
    mobUpdate(&a, 0.05f, 0.0f, 0.0f, xs, ys, el);
    mobTestCheck(a.level >= 2 && mobIsMember(&a, 0) && mobIsMember(&a, 1)
              && mobIsMember(&a, 2) && !mobIsMember(&a, 3) && !mobIsMember(&a, 4),
              &pass, &fail);
    el[4] = 1;
    /* 8: Ringziele sind verschieden und ~1,3 m vom Spieler entfernt */
    mobTestCheck(mobEncircleTarget(&a, 0, 0.0f, 0.0f, &tx1, &ty1) == 1
              && mobEncircleTarget(&a, 1, 0.0f, 0.0f, &tx2, &ty2) == 1
              && (tx1 != tx2 || ty1 != ty2), &pass, &fail);
    /* 9: Schaden waechst mit Stufe und Groll, Takt schuetzt zweiter Schlag */
    mobInit(&a); a.mood = 60.0f; a.grudge[0] = 0.0f; mobRecount(&a);
    {
        int low = mobDamageFor(&a, 0);
        mobInit(&b); b.mood = 95.0f; b.grudge[0] = 80.0f; mobRecount(&b);
        mobTestCheck(mobDamageFor(&b, 0) > low + 3, &pass, &fail);
        b.joined[0] = 1; mobRecount(&b);
        mobTestCheck(mobTryAttack(&b, 0, 1.0f) > 0
                  && mobTryAttack(&b, 0, 1.0f) == 0, &pass, &fail);
        mobTestCheck(mobTryAttack(&b, 0, 5.0f) == 0, &pass, &fail);
    }
    /* 10: Abklingen weit weg, Beruhigung per Entschuldigung */
    mobInit(&a);
    mobOnResidentHitState(&a, 0, 10.0f, 0.0f, 0.0f, 0, 0);
    mobOnResidentHitState(&a, 0, 60.0f, 0.0f, 0.0f, 1, 0);
    mBefore = a.mood;
    for (i = 0; i < 10; i++) mobUpdate(&a, 1.0f, 100.0f, 100.0f, xs, ys, el);
    mobTestCheck(a.mood < mBefore - 10.0f, &pass, &fail);
    mBefore = a.mood;
    mobCalmAmount(&a, 25.0f, 20.0f);
    mobTestCheck(a.mood <= mBefore - 24.0f && a.chain == 0, &pass, &fail);
    /* 11: Spielstand-Rundlauf behaelt Stimmung, Groll, Mitglieder */
    mobInit(&a);
    mobOnResidentHitState(&a, 2, 10.0f, 3.0f, 4.0f, 0, 0);
    mobOnResidentHitState(&a, 2, 10.0f, 3.0f, 4.0f, 0, 0);
    xs[2] = 3.0f; ys[2] = 4.0f;
    mobUpdate(&a, 0.05f, 3.0f, 4.0f, xs, ys, el);
    mobPack(&a, &sv);
    {
        float moodPack = a.mood, grPack = a.grudge[2];
        unsigned int maskPack = sv.memberMask;
        mobInit(&b);
        mobUnpack(&sv, &b);
        mobTestCheck(b.mood == moodPack && b.grudge[2] == grPack
                  && b.members == a.members && maskPack != 0u
                  && mobIsMember(&b, 2) == mobIsMember(&a, 2), &pass, &fail);
    }
    /* 12: Kaputter Stand wird geklemmt, Phantom wird entsorgt */
    mobInit(&a); a.mood = 999.0f; a.grudge[27] = -50.0f;
    a.joined[27] = 1; a.joined[3] = 1; mobRecount(&a);
    mobPack(&a, &sv);
    sv.mood = 999.0f;
    mobUnpack(&sv, &b);
    el[27] = 0;
    mobSanitize(&b, el);
    mobTestCheck(b.mood == 100.0f && b.grudge[27] >= 0.0f
              && mobIsMember(&b, 27) == 0, &pass, &fail);
    el[27] = 1;
    for (i = 0; i < MOB_MAX_NPCS; i++) if (i != 3) el[i] = 0;
    el[3] = 1;
    mobSanitize(&b, el);
    mobTestCheck(mobIsMember(&b, 3) == 1, &pass, &fail);
    /* 13: Reset loescht alles spurenlos */
    mobInit(&a);
    mobTestCheck(a.mood == 0.0f && a.members == 0 && a.level == 0
              && a.chain == 0 && a.grudge[0] == 0.0f, &pass, &fail);

    printf("mob_mentality_checks pass=%d fail=%d bark_fire=%s bark_shot=%s\n",
           pass, fail, mobBarkFor(MOB_KIND_FIRE, 2),
           mobBarkFor(MOB_KIND_HIT_SHOT, 2));
    fflush(stdout);
    return fail;
}

#endif /* GTA_MOB_MENTALITY_H */
