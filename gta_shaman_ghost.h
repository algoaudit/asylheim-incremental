// gta_shaman_ghost.h - Schamanengeister (Chunk 3, Teil 2A A5/A6).
// Reine Regeln in C++98 ohne Engine-Abhaengigkeit (Muster wie
// gta_razor.h / gta_mob_mentality.h): Ausloeser (jeder 3. Schnitt
// der Session), Cooldown 45 s, max. 2 aktive Geister, Zielwahl in
// 25 m (Praeferenz Groll/Distanz) mit Ausschluessen in fester
// Reihenfolge (Weste -> kreist nur, Demenz-Hermann -> schwingt
// vorbei, Bout-Gegner -> wartet am Ringrand, schon verfolgter
// Bewohner -> nicht noch einmal), Lebensdauer 30 s oder 5 Treffer,
// Schaden 9 alle 1,1 s mit 1-HP-Deckel (Geist allein toetet nie,
// KO-Ausloeser statt Tod). Der Adapter in main_ps2.cpp bzw. der
// Web-Block GHOST-LOGIK macht Position, Flug, Box-/Mesh-Form,
// HP-Abzug ueber denselben Pfad wie Nahkampf, Flucht, Mob-Hook
// und Toasts. Geister sind transient: kein Save-Feld, Laden
// setzt den Manager ruhig zurueck (ghostReset).
#ifndef GTA_SHAMAN_GHOST_H
#define GTA_SHAMAN_GHOST_H

#include <stddef.h>
#include <string.h>

static const float kGhostCdSek = 45.0f;        // Cooldown zwischen Geistern
static const int kGhostMaxActive = 2;
static const float kGhostLifeSek = 30.0f;      // Lebensdauer
static const int kGhostMaxHits = 5;            // Treffer bis zum Verschwinden
static const float kGhostHitDmg = 9.0f;
static const float kGhostHitCdSek = 1.1f;
static const float kGhostSpeed = 3.0f;         // m/s Flugtempo
static const float kGhostSpawnH = 1.6f;        // Schwebehoehe am Spawn
static const float kGhostRangeM = 25.0f;       // Zielwahl-Reichweite um den Spieler
static const float kGhostInspectSek = 8.0f;    // Inspektions-Dauer ohne Ziel
static const float kGhostDownSek = 20.0f;      // KO-Dauer des Bewohners
static const int kGhostBoxesPer = 5;           // PS2: Kopf/Kamm/Koerper + 2 Aura

enum GhostMode {
    GHOST_MODE_NONE = 0,
    GHOST_MODE_ATTACK = 1,   // Bewohner verfolgen und schlagen
    GHOST_MODE_CIRCLE = 2,   // Weste-Traeger: nur kreisen, nie angreifen
    GHOST_MODE_SWING = 3,    // Demenz-Hermann: einmal vorbeischwingen
    GHOST_MODE_WAIT = 4,     // Bout-Gegner: am Ringrand warten
    GHOST_MODE_INSPECT = 5   // kein Ziel: Szene inspizieren, dann weg
};

// Zielwahl-Kandidat (Adapter fuellt je Bewohner einen Slot).
struct GhostCand {
    int idx;       // NPC-Index
    float dist;    // Meter (vom Spieler/Spawn)
    float grudge;  // 0..100 (Meute-Groll gegen den Spieler)
    int eligible;  // eingezogen + lebend + nicht am Boden
    int isWeste;   // traegt die Sprengweste
    int isDemenz;  // Demenz-Hermann aktiv
    int isBout;    // Bout-Gegner im Ring
    int claimed;   // schon von einem anderen Geist verfolgt
};

struct GhostPick {
    int idx;   // -1 = kein Bewohner (nur Inspektion)
    int mode;  // GHOST_MODE_*
};

struct GhostUnit {
    int active;
    int target;     // NPC-Index oder -1
    int mode;       // GHOST_MODE_*
    float age;      // s seit Spawn
    float hitCd;    // Schuss-Bereitschaft (s)
    int hits;       // gelandete Treffer
    float inspectT; // Inspektions-Zeit (s)
    int complained; // Beschwerde-Wurf schon geworfen
};

struct GhostMgr {
    GhostUnit u[2];
    float cdT;          // Cooldown-Rest (s)
    unsigned int rng;
};

static float ghostClampf(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

static void ghostReset(GhostMgr *m, unsigned int seed) {
    if (m == NULL) return;
    memset(m, 0, sizeof(*m));
    m->rng = seed != 0u ? seed : 0x2545F491u;
    m->u[0].target = -1;
    m->u[1].target = -1;
}

static int ghostRollPct(GhostMgr *m) {
    if (m == NULL) return 0;
    m->rng = m->rng * 1664525u + 1013904223u;
    return (int)((m->rng >> 16) % 100u);
}

static int ghostActiveCount(const GhostMgr *m) {
    int n = 0;
    if (m == NULL) return 0;
    if (m->u[0].active) n++;
    if (m->u[1].active) n++;
    return n;
}

// Wird dieser Bewohner schon von einem anderen Geist verfolgt?
static int ghostClaimedBy(const GhostMgr *m, int idx, int selfSlot) {
    if (m == NULL || idx < 0) return 0;
    for (int s = 0; s < kGhostMaxActive; s++) {
        if (s == selfSlot) continue;
        if (m->u[s].active && m->u[s].mode == GHOST_MODE_ATTACK
            && m->u[s].target == idx) return 1;
    }
    return 0;
}

// Ziel-Score: Groll zieht an, Distanz stoEsst ab (2 m = 1 Groll).
static float ghostScore(const GhostCand *c) {
    if (c == NULL) return -1.0e9f;
    return c->grudge - 2.0f * c->dist;
}

// Reine Zielwahl. Angriffskandidaten schliessen der Reihe nach aus:
// Weste, Demenz, Bout, schon verfolgt. Gibt es keinen Angriffs-
// kandidaten, entscheidet der hoechste Ausschluss nach derselben
// Reihenfolge (Weste > Demenz > Bout) ueber Kreis-/Schwung-/
// Warte-Modus; sonst Inspektion ohne Ziel.
static GhostPick ghostPickTarget(const GhostCand *cands, int n) {
    GhostPick pk;
    pk.idx = -1;
    pk.mode = GHOST_MODE_INSPECT;
    if (cands == NULL || n <= 0) return pk;
    float bestScore = -1.0e30f;
    int bestIdx = -1;
    for (int i = 0; i < n; i++) {
        const GhostCand *c = &cands[i];
        if (!c->eligible) continue;
        if (!(c->dist <= kGhostRangeM)) continue;
        if (c->isWeste || c->isDemenz || c->isBout || c->claimed) continue;
        float sc = ghostScore(c);
        if (sc > bestScore) { bestScore = sc; bestIdx = c->idx; }
    }
    if (bestIdx >= 0) {
        pk.idx = bestIdx;
        pk.mode = GHOST_MODE_ATTACK;
        return pk;
    }
    // Ausschluss-Modi in fester Reihenfolge: Weste, Demenz, Bout.
    for (int kind = 0; kind < 3; kind++) {
        float bs = -1.0e30f;
        int bi = -1;
        for (int i = 0; i < n; i++) {
            const GhostCand *c = &cands[i];
            if (!c->eligible) continue;
            if (!(c->dist <= kGhostRangeM)) continue;
            int hit = (kind == 0 && c->isWeste) || (kind == 1 && c->isDemenz)
                   || (kind == 2 && c->isBout);
            if (!hit) continue;
            float sc = ghostScore(c);
            if (sc > bs) { bs = sc; bi = c->idx; }
        }
        if (bi >= 0) {
            pk.idx = bi;
            pk.mode = kind == 0 ? GHOST_MODE_CIRCLE
                    : kind == 1 ? GHOST_MODE_SWING : GHOST_MODE_WAIT;
            return pk;
        }
    }
    return pk;
}

// Spawn-Versuch nach einem Schnitt: nur jeder 3. Session-Schnitt,
// nur nach Ablauf des 45-s-Cooldowns, hoechstens 2 aktiv.
// Rueckgabe: Slot 0/1 oder -1. Setzt bei Erfolg den Cooldown.
static int ghostTrySpawn(GhostMgr *m, int sessionCuts) {
    int slot = -1;
    if (m == NULL) return -1;
    if (sessionCuts <= 0 || (sessionCuts % 3) != 0) return -1;
    if (m->cdT > 0.0f) return -1;
    if (ghostActiveCount(m) >= kGhostMaxActive) return -1;
    for (int s = 0; s < kGhostMaxActive; s++) {
        if (!m->u[s].active) { slot = s; break; }
    }
    if (slot < 0) return -1;
    memset(&m->u[slot], 0, sizeof(m->u[slot]));
    m->u[slot].active = 1;
    m->u[slot].target = -1;
    m->u[slot].mode = GHOST_MODE_INSPECT;
    m->cdT = kGhostCdSek;
    return slot;
}

// Geist-Schaden auf die 1-HP-Grenze klemmen: der Geist allein
// toetet nie. koTrigger=1 heisst: Bewohner faellt um (KO-Dauer
// im Adapter), statt zu sterben. applied = tatsaechlicher Abzug.
static float ghostClipDamage(float hp, float dmg, int *koTrigger) {
    float applied = 0.0f;
    int ko = 0;
    if (koTrigger != NULL) *koTrigger = 0;
    if (!(dmg > 0.0f)) return 0.0f;
    if (!(hp > 1.0f)) { ko = 1; applied = 0.0f; }
    else if (hp - dmg <= 1.0f) { ko = 1; applied = hp - 1.0f; }
    else { applied = dmg; }
    if (koTrigger != NULL) *koTrigger = ko;
    return applied;
}

// Treffer buchen (Adapter hat getroffen): Zaehlung + neuer Takt.
static void ghostRegisterHit(GhostUnit *u) {
    if (u == NULL || !u->active) return;
    u->hits++;
    u->hitCd = kGhostHitCdSek;
}

// Zeitlauf: Cooldown, Alter, Takt, Inspektion. Abgelaufene Slots
// (30 s, 5 Treffer oder 8 s Inspektion) kommen als Bitmaske in
// expiredMask zurueck (Bit s = Slot s gerade verschwunden).
static void ghostTick(GhostMgr *m, float dt, int *expiredMask) {
    if (expiredMask != NULL) *expiredMask = 0;
    if (m == NULL || !(dt > 0.0f)) return;
    if (m->cdT > 0.0f) { m->cdT -= dt; if (m->cdT < 0.0f) m->cdT = 0.0f; }
    for (int s = 0; s < kGhostMaxActive; s++) {
        GhostUnit *u = &m->u[s];
        if (!u->active) continue;
        u->age += dt;
        if (u->hitCd > 0.0f) { u->hitCd -= dt; if (u->hitCd < 0.0f) u->hitCd = 0.0f; }
        if (u->mode == GHOST_MODE_INSPECT) u->inspectT += dt;
        int gone = (u->age >= kGhostLifeSek) || (u->hits >= kGhostMaxHits)
                || (u->mode == GHOST_MODE_INSPECT && u->inspectT >= kGhostInspectSek);
        if (gone) {
            u->active = 0;
            u->target = -1;
            u->mode = GHOST_MODE_NONE;
            if (expiredMask != NULL) *expiredMask |= (1 << s);
        }
    }
}

// Selbsttest (deterministisch): Spawn-Raster/Cooldown/Max-2,
// Zielwahl-Ausschluesse, Schadens-Deckel, Lebensdauer, Reset.
static void ghostSelfTest(int *pass, int *fail) {
    GhostMgr m;
    GhostUnit u;
    GhostCand c[4];
    GhostPick pk;
    int mask = 0;
    float applied = 0.0f;
    int ko = 0;
#define GHOST_CHECK(cond) do { if (cond) (*pass)++; else (*fail)++; } while (0)
    ghostReset(&m, 11u);
    GHOST_CHECK(ghostTrySpawn(&m, 0) == -1 && ghostTrySpawn(&m, 1) == -1
             && ghostTrySpawn(&m, 2) == -1);
    GHOST_CHECK(ghostTrySpawn(&m, 3) == 0 && ghostActiveCount(&m) == 1);
    m.u[0].mode = GHOST_MODE_ATTACK; m.u[0].target = 9; // Adapter-Zuteilung
    GHOST_CHECK(m.cdT == kGhostCdSek);
    GHOST_CHECK(ghostTrySpawn(&m, 6) == -1); // Cooldown laeuft
    ghostTick(&m, 44.9f, &mask); // 30-s-Leben abgelaufen, Cd-Rest 0,1 s
    GHOST_CHECK(ghostActiveCount(&m) == 0 && (mask & 1) == 1);
    GHOST_CHECK(ghostTrySpawn(&m, 3) == -1);
    ghostTick(&m, 0.2f, &mask);
    GHOST_CHECK(ghostTrySpawn(&m, 6) == 0);
    m.u[0].mode = GHOST_MODE_ATTACK; m.u[0].target = 9;
    m.cdT = 0.0f; // Cap isoliert pruefen (45-s-Cd < 30-s-Leben sonst leer)
    GHOST_CHECK(ghostTrySpawn(&m, 9) == 1 && ghostActiveCount(&m) == 2);
    m.cdT = 0.0f;
    GHOST_CHECK(ghostTrySpawn(&m, 12) == -1 && ghostActiveCount(&m) == 2);
    // Lebensdauer: 30 s loescht beide Slots.
    ghostTick(&m, 31.0f, &mask);
    GHOST_CHECK(ghostActiveCount(&m) == 0 && (mask & 3) == 3);
    // Treffer-Limit: 5 Treffer loeschen beim naechsten Tick.
    memset(&u, 0, sizeof(u));
    u.active = 1; u.mode = GHOST_MODE_ATTACK; u.target = 4;
    for (int i = 0; i < 5; i++) ghostRegisterHit(&u);
    GHOST_CHECK(u.hits == 5 && u.hitCd == kGhostHitCdSek);
    m.u[0] = u;
    ghostTick(&m, 0.01f, &mask);
    GHOST_CHECK(!m.u[0].active && (mask & 1) == 1);
    // Inspektion: 8 s ohne Ziel loescht.
    ghostReset(&m, 12u);
    GHOST_CHECK(ghostTrySpawn(&m, 3) == 0);
    ghostTick(&m, 7.9f, &mask);
    GHOST_CHECK(m.u[0].active && mask == 0);
    ghostTick(&m, 0.2f, &mask);
    GHOST_CHECK(!m.u[0].active);
    // Reset (Laden): kein Geist aus dem Nichts, Cooldown leer.
    ghostReset(&m, 12u); // frischer Manager (Cd aus dem Inspektionstest ist noch heiss)
    GHOST_CHECK(ghostTrySpawn(&m, 3) == 0);
    ghostReset(&m, 13u);
    GHOST_CHECK(ghostActiveCount(&m) == 0 && m.cdT == 0.0f);
    GHOST_CHECK(ghostClaimedBy(&m, 3, 0) == 0);
    // Zielwahl: Groll schlaegt Distanz (Score = Groll - 2*Distanz).
    memset(c, 0, sizeof(c));
    c[0].idx = 0; c[0].dist = 10.0f; c[0].grudge = 20.0f; c[0].eligible = 1;
    c[1].idx = 1; c[1].dist = 3.0f; c[1].grudge = 0.0f; c[1].eligible = 1;
    pk = ghostPickTarget(c, 2);
    GHOST_CHECK(pk.mode == GHOST_MODE_ATTACK && pk.idx == 0);
    // Naeherer Bewohner gewinnt bei gleichem Groll.
    c[0].grudge = 5.0f; c[1].grudge = 5.0f;
    pk = ghostPickTarget(c, 2);
    GHOST_CHECK(pk.mode == GHOST_MODE_ATTACK && pk.idx == 1);
    // Weste schliesst aus dem Angriff aus, wird aber eingekreist.
    memset(c, 0, sizeof(c));
    c[0].idx = 2; c[0].dist = 2.0f; c[0].eligible = 1; c[0].isWeste = 1;
    pk = ghostPickTarget(c, 1);
    GHOST_CHECK(pk.mode == GHOST_MODE_CIRCLE && pk.idx == 2);
    // Daneben ein freier Bewohner: der wird angegriffen.
    c[1].idx = 3; c[1].dist = 12.0f; c[1].eligible = 1;
    pk = ghostPickTarget(c, 2);
    GHOST_CHECK(pk.mode == GHOST_MODE_ATTACK && pk.idx == 3);
    // Demenz: Schwung vorbei, kein Angriff.
    memset(c, 0, sizeof(c));
    c[0].idx = 1; c[0].dist = 4.0f; c[0].eligible = 1; c[0].isDemenz = 1;
    pk = ghostPickTarget(c, 1);
    GHOST_CHECK(pk.mode == GHOST_MODE_SWING && pk.idx == 1);
    // Bout: am Ringrand warten.
    memset(c, 0, sizeof(c));
    c[0].idx = 5; c[0].dist = 4.0f; c[0].eligible = 1; c[0].isBout = 1;
    pk = ghostPickTarget(c, 1);
    GHOST_CHECK(pk.mode == GHOST_MODE_WAIT && pk.idx == 5);
    // Reihenfolge der Ausschluesse: Weste vor Demenz, auch ferner.
    memset(c, 0, sizeof(c));
    c[0].idx = 0; c[0].dist = 2.0f; c[0].eligible = 1; c[0].isDemenz = 1;
    c[1].idx = 1; c[1].dist = 20.0f; c[1].eligible = 1; c[1].isWeste = 1;
    pk = ghostPickTarget(c, 2);
    GHOST_CHECK(pk.mode == GHOST_MODE_CIRCLE && pk.idx == 1);
    // Schon verfolgt: kein zweiter Angriff, nur Inspektion.
    memset(c, 0, sizeof(c));
    c[0].idx = 7; c[0].dist = 3.0f; c[0].eligible = 1; c[0].claimed = 1;
    pk = ghostPickTarget(c, 1);
    GHOST_CHECK(pk.mode == GHOST_MODE_INSPECT && pk.idx == -1);
    // Ausser Reichweite / nicht eingezogen: Inspektion.
    memset(c, 0, sizeof(c));
    c[0].idx = 0; c[0].dist = 26.0f; c[0].eligible = 1;
    pk = ghostPickTarget(c, 1);
    GHOST_CHECK(pk.mode == GHOST_MODE_INSPECT && pk.idx == -1);
    c[0].dist = 5.0f; c[0].eligible = 0;
    pk = ghostPickTarget(c, 1);
    GHOST_CHECK(pk.mode == GHOST_MODE_INSPECT && pk.idx == -1);
    GHOST_CHECK(ghostPickTarget(NULL, 0).mode == GHOST_MODE_INSPECT);
    // Schadens-Deckel: nie unter 1 HP, KO statt Tod.
    applied = ghostClipDamage(100.0f, kGhostHitDmg, &ko);
    GHOST_CHECK(applied == 9.0f && ko == 0);
    applied = ghostClipDamage(10.0f, kGhostHitDmg, &ko);
    GHOST_CHECK(applied == 9.0f && ko == 1);
    applied = ghostClipDamage(5.0f, kGhostHitDmg, &ko);
    GHOST_CHECK(applied == 4.0f && ko == 1);
    applied = ghostClipDamage(1.0f, kGhostHitDmg, &ko);
    GHOST_CHECK(applied == 0.0f && ko == 1);
    GHOST_CHECK(ghostClipDamage(50.0f, 0.0f, &ko) == 0.0f && ko == 0);
    // Claim ueber den Manager: zweiter Geist sieht den ersten.
    ghostReset(&m, 21u);
    ghostTrySpawn(&m, 3);
    m.u[0].mode = GHOST_MODE_ATTACK; m.u[0].target = 9;
    GHOST_CHECK(ghostClaimedBy(&m, 9, 1) == 1 && ghostClaimedBy(&m, 9, 0) == 0
             && ghostClaimedBy(&m, 8, 1) == 0);
#undef GHOST_CHECK
}

#endif // GTA_SHAMAN_GHOST_H
