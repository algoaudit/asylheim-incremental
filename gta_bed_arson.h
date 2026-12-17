// gta_bed_arson.h - Betten anzuenden / Brandstifter (Feature d-beds).
// Reine Regeln in C++98 ohne Engine-Abhaengigkeit: 8 Betten im
// Schlafraum (PS2: x=-11.5/-9/-6.5/-4, y=5.8/2.6, gleiche Slots wie
// im Web-Bau in main_ps2.cpp), Zustaende intakt/brennend/ausgebrannt,
// Halte-Anzuenden, Kettenbrand mit Deckel, Loeschen, Reparaturkosten
// (Geld zieht der Adapter in main_ps2.cpp ab), Brandstifter-XP mit
// 5 Leveln und Perks, 3-stufige Sidequest, Feuerwehrinspektor-Event
// und Zeugen-Regel (Bewohner in 5 m werden aggressiv). Geld, Ruf,
// Nachrichten, NPC-Jagd und die 3D-Flammen macht main_ps2.cpp ueber
// die Ereignis-Liste (BedArsonEvent). Persistenz: Pack mit 28 Werten
// fuer den CheckpointState-Anhang (bedPack), nur kompatibel ergaenzt.
// Schwarzhumorige Texte stehen im Adapter, hier nur Perk-Namen.
#ifndef GTA_BED_ARSON_H
#define GTA_BED_ARSON_H

#include <stddef.h>
#include <string.h>

enum BedArsonSt { BED_INTAKT = 0, BED_BRENNEND = 1, BED_AUSGEBRANNT = 2 };
enum BedArsonEv {
    BED_EV_IGNITED = 1, BED_EV_SPREAD = 2, BED_EV_BURNTOUT = 3,
    BED_EV_EXTINGUISHED = 4, BED_EV_REPAIRED = 5, BED_EV_LEVELUP = 6,
    BED_EV_QUESTDONE = 7, BED_EV_EVENTSTART = 8, BED_EV_EVENTEXPIRED = 9,
    BED_EV_CHAINSTART = 10,
    BED_EV_INSPAID = 11,     // Chunk 3: Versicherung nach 60 s Ruhe ausgezahlt (aux = EUR)
    BED_EV_INSFORFEIT = 12   // Chunk 3: Neubrand verfaellt die Zahlung (aux = verlorene EUR)
};
enum BedArsonEventState { BED_EV_IDLE = 0, BED_EV_ACTIVE = 1, BED_EV_COOLDOWN = 2 };

static const int kBedArsonCount = 8;
static const int kBedArsonMaxBurning = 4;
static const float kBedArsonX[8] = {-839.67f, -837.91f, -836.15f, -834.38f,
                                    -837.40f, -835.64f, -833.88f, -832.11f}; // LAB522 D09 synchron B11
static const float kBedArsonY[8] = {554.66f, 556.44f, 558.21f, 559.99f,
                                    552.41f, 554.18f, 555.96f, 557.73f};
static const float kBedArsonSpreadDist = 2.6f;
static const float kBedArsonWitnessDist = 5.0f;
static const int kBedArsonRepairCost = 20;
static const int kBedArsonEventPay = 35;
static const int kBedArsonEventFine = 70;      // Basis (0 ausgebrannte Betten)
static const int kBedArsonEventFinePer = 20;   // Chunk 3: +20 je ausgebranntem Bett
static const int kBedArsonEventFineCap = 150;  // Chunk 3: Deckel
static const int kBedArsonEventFineRuf = 6;
static const float kBedArsonInsWaitSek = 60.0f; // Chunk 3: Versicherung erst nach 60 s ohne Neubrand
static const float kBedArsonEventSeconds = 45.0f;
static const float kBedArsonEventCooldown = 60.0f;
static const int kBedArsonQuestReward[3] = {25, 60, 150};
static const int kBedArsonLvXp[5] = {0, 20, 70, 150, 260};
static const char *kBedArsonPerk[5] = {
    "KLEINZUENDLER", "SCHNELLZUENDER", "VERSICHERUNGSHAI",
    "GLUTWAECHTER", "FEUERTEUFEL"};
static const int kBedArsonPackCount = 28;

struct BedArsonState {
    unsigned char st[8]; // BED_INTAKT / BED_BRENNEND / BED_AUSGEBRANNT
    float tm[8];         // Rest-Brennzeit (nur wenn brennend)
    int xp;
    int ignTotal;        // alle Anzuendungen (von Hand + Kettenbrand)
    int burnTotal;       // komplett ausgebrannte Betten
    int questStage;      // 0 offen, 1/2/3 = naechste Stufe - 1 erledigt
    int questIgn;        // Anzuendungen fuer die Sidequest (Info)
    int questBurnt;      // Ausbrennungen fuer die Sidequest (Info)
    int questFlags;      // Bit 0: Kettenbrand schon gehabt
    int eventState;      // BED_EV_*
    float eventT;        // Restzeit aktiv / Abklingzeit
    float spreadT;       // Zeit bis zum naechsten Kettenbrand-Versuch
    unsigned int rng;
    int igniteIdx;       // Laufzeit (nicht gespeichert): Halte-Ziel
    float igniteProg;    // Laufzeit (nicht gespeichert): Halte-Fortschritt
    int insCash;         // Laufzeit (nicht gespeichert): haengende Versicherungs-Summe
    float insT;          // Laufzeit (nicht gespeichert): Ruhe-Fenster bis zur Zahlung
};

struct BedArsonEvent {
    int code;
    int idx;
    int aux; // Level / Queststufe / Versicherungs-EUR je nach Code
};

static BedArsonState bedS;

static float bedArsonClampf(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

static int bedArsonLevelForXp(int xp) {
    int lv = 1;
    for (int i = 0; i < 5; i++)
        if (xp >= kBedArsonLvXp[i]) lv = i + 1;
    return lv;
}

// XP-Schwelle fuer den naechsten Level (0 wenn Max erreicht).
static int bedArsonNextLvXp(int level) {
    if (level < 1 || level >= 5) return 0;
    return kBedArsonLvXp[level];
}

static float bedArsonIgniteSeconds(int level) {
    return level >= 2 ? 0.5f : 0.8f; // Lv2: schnelleres Anzuenden
}
static float bedArsonSpreadSeconds(int level) {
    return level >= 2 ? 9.0f : 14.0f; // Lv2: schnellere Ausbreitung
}
static float bedArsonBurnSeconds(int level) {
    return level >= 4 ? 33.0f : 25.0f; // Lv4: laengere Glut
}
static int bedArsonXpIgnite(int level) {
    int v = 10;
    if (level >= 5) v = 20;      // Lv5 Feuerteufel: doppelt
    else if (level >= 2) v = 12; // Lv2: mehr Punkte
    return v;
}
static int bedArsonXpBurnout(int level) {
    if (level >= 5) return 40; // Lv5: doppelt (Basis Lv4: 25)
    if (level >= 4) return 25; // Lv4: laengere Glut gibt mehr XP
    return 15;
}
static int bedArsonInsurance(int level) {
    // Lv3 Versicherungsbetrug, Lv5 doppelt. Auszahlung erst nach
    // 60 s ohne Neubrand (Chunk 3, s. bedArsonBurnOut/Tick).
    if (level >= 5) return 60;
    if (level >= 3) return 30;
    return 0;
}
// Chunk 3: Inspektor-Busse skaliert mit den ausgebrannten Betten.
static int bedArsonInspectorFine(int burntCount) {
    int f = kBedArsonEventFine + kBedArsonEventFinePer * (burntCount > 0 ? burntCount : 0);
    return f > kBedArsonEventFineCap ? kBedArsonEventFineCap : f;
}
static const char *bedArsonPerkName(int level) {
    if (level < 1) level = 1;
    if (level > 5) level = 5;
    return kBedArsonPerk[level - 1];
}
static int bedArsonIsWitness(float dist, int joined, int dead) {
    return (joined && !dead && dist < kBedArsonWitnessDist) ? 1 : 0;
}

static void bedArsonReset(BedArsonState *s, unsigned int seed) {
    if (s == NULL) return;
    memset(s, 0, sizeof(*s));
    for (int i = 0; i < kBedArsonCount; i++) s->st[i] = BED_INTAKT;
    s->rng = seed != 0u ? seed : 0x2545F491u;
    s->igniteIdx = -1;
    s->igniteProg = 0.0f;
}

// Save-Staende klemmen (alte/fremde Daten): keine Phantom-Braende.
// Brennend mit abgelaufener Zeit wird ausgebrannt, kein Feuer aus dem Nichts.
static void bedArsonClampState(BedArsonState *s) {
    if (s == NULL) return;
    if (s->xp < 0) s->xp = 0;
    if (s->ignTotal < 0) s->ignTotal = 0;
    if (s->burnTotal < 0) s->burnTotal = 0;
    if (s->questIgn < 0) s->questIgn = 0;
    if (s->questBurnt < 0) s->questBurnt = 0;
    if (s->questStage < 0) s->questStage = 0;
    if (s->questStage > 3) s->questStage = 3;
    s->questFlags &= 1;
    if (s->eventState < 0 || s->eventState > 2) s->eventState = 0;
    s->eventT = bedArsonClampf(s->eventT, 0.0f, 90.0f);
    if (s->eventState == 0) s->eventT = 0.0f;
    s->spreadT = bedArsonClampf(s->spreadT, 0.0f, 30.0f);
    if (s->rng == 0u) s->rng = 0x2545F491u;
    s->igniteIdx = -1;
    s->igniteProg = 0.0f;
    s->insCash = 0; s->insT = 0.0f; // Chunk 3: haengende Versicherung ist Laufzeit, nie aus dem Save
    for (int i = 0; i < kBedArsonCount; i++) {
        if (s->st[i] > BED_AUSGEBRANNT) s->st[i] = BED_INTAKT;
        if (s->st[i] == BED_BRENNEND) {
            if (s->tm[i] <= 0.0f) {
                s->st[i] = BED_AUSGEBRANNT;
                s->tm[i] = 0.0f;
            } else if (s->tm[i] > 40.0f) {
                s->tm[i] = 40.0f;
            }
        } else {
            s->tm[i] = 0.0f;
        }
    }
}

static int bedArsonBurningCount(const BedArsonState *s) {
    int n = 0;
    if (s == NULL) return 0;
    for (int i = 0; i < kBedArsonCount; i++)
        if (s->st[i] == BED_BRENNEND) n++;
    return n;
}
static int bedArsonBurntCount(const BedArsonState *s) {
    int n = 0;
    if (s == NULL) return 0;
    for (int i = 0; i < kBedArsonCount; i++)
        if (s->st[i] == BED_AUSGEBRANNT) n++;
    return n;
}
static int bedArsonIntactCount(const BedArsonState *s) {
    int n = 0;
    if (s == NULL) return 0;
    for (int i = 0; i < kBedArsonCount; i++)
        if (s->st[i] == BED_INTAKT) n++;
    return n;
}

// Naechstes Bett in Reichweite (-1 = keins). Gleichstand: kleiner Index.
static int bedArsonNearestBed(float x, float y, float maxDist) {
    int best = -1;
    float bestD2 = maxDist * maxDist;
    for (int i = 0; i < kBedArsonCount; i++) {
        float dx = x - kBedArsonX[i];
        float dy = y - kBedArsonY[i];
        float d2 = dx * dx + dy * dy;
        if (d2 < bestD2) {
            bestD2 = d2;
            best = i;
        }
    }
    return best;
}

static void bedArsonPushEv(BedArsonEvent *evs, int *nEv, int code, int idx,
                           int aux) {
    if (evs == NULL || nEv == NULL) return;
    if (*nEv >= 16) return;
    evs[*nEv].code = code;
    evs[*nEv].idx = idx;
    evs[*nEv].aux = aux;
    (*nEv)++;
}

static unsigned int bedArsonRoll(BedArsonState *s) {
    s->rng = s->rng * 1664525u + 1013904223u;
    return (s->rng >> 16) % 100u;
}

static void bedArsonGainXp(BedArsonState *s, int amt, BedArsonEvent *evs,
                           int *nEv) {
    int before = bedArsonLevelForXp(s->xp);
    s->xp += amt;
    if (s->xp < 0) s->xp = 0;
    int now = bedArsonLevelForXp(s->xp);
    if (now > before)
        bedArsonPushEv(evs, nEv, BED_EV_LEVELUP, -1, now);
}

// Sidequest: Stufe 1 = 1 Bett, Stufe 2 = 3 ausgebrannt,
// Stufe 3 = Kettenbrand gehabt und Feuer ist aus (Meute ueberstanden).
static void bedArsonQuestCheck(BedArsonState *s, BedArsonEvent *evs,
                               int *nEv) {
    if (s->questStage == 0 && s->questIgn >= 1) {
        s->questStage = 1;
        bedArsonPushEv(evs, nEv, BED_EV_QUESTDONE, -1, 1);
    }
    if (s->questStage == 1 && s->burnTotal >= 3) {
        s->questStage = 2;
        bedArsonPushEv(evs, nEv, BED_EV_QUESTDONE, -1, 2);
    }
    if (s->questStage == 2 && (s->questFlags & 1) &&
        bedArsonBurningCount(s) == 0 && s->burnTotal >= 3) {
        s->questStage = 3;
        bedArsonPushEv(evs, nEv, BED_EV_QUESTDONE, -1, 3);
    }
}

// Bett entzuenden (von Hand oder Kettenbrand). 1 = Feuer gelegt.
static int bedArsonIgniteNow(BedArsonState *s, int idx, int spread,
                             BedArsonEvent *evs, int *nEv) {
    if (s == NULL || idx < 0 || idx >= kBedArsonCount) return 0;
    if (s->st[idx] != BED_INTAKT) return 0;
    if (bedArsonBurningCount(s) >= kBedArsonMaxBurning) return 0;
    int level = bedArsonLevelForXp(s->xp);
    s->st[idx] = BED_BRENNEND;
    s->tm[idx] = bedArsonBurnSeconds(level);
    if (s->insCash > 0) { // Chunk 3: Neubrand in der Halle verfaellt die haengende Zahlung
        bedArsonPushEv(evs, nEv, BED_EV_INSFORFEIT, idx, s->insCash);
        s->insCash = 0;
        s->insT = 0.0f;
    }
    s->ignTotal++;
    s->questIgn++;
    if (s->spreadT == 0.0f && bedArsonBurningCount(s) >= 2)
        s->spreadT = 0.1f; // erster Kettenbrand-Versuch kommt bald
    bedArsonPushEv(evs, nEv, spread ? BED_EV_SPREAD : BED_EV_IGNITED, idx, 0);
    bedArsonGainXp(s, bedArsonXpIgnite(level), evs, nEv);
    if (bedArsonBurningCount(s) >= 2 && !(s->questFlags & 1)) {
        s->questFlags |= 1;
        bedArsonPushEv(evs, nEv, BED_EV_CHAINSTART, idx,
                       bedArsonBurningCount(s));
    }
    bedArsonQuestCheck(s, evs, nEv);
    return 1;
}

static void bedArsonHoldReset(BedArsonState *s) {
    if (s == NULL) return;
    s->igniteIdx = -1;
    s->igniteProg = 0.0f;
}

// Halte-Anzuenden: Fortschritt je Sekunde, bei Ziel Feuer gelegt.
// idx < 0 oder kein intaktes Bett bricht den Halt ab. 1 = gerade angezuendet.
static int bedArsonHoldTick(BedArsonState *s, int idx, float dt,
                            BedArsonEvent *evs, int *nEv) {
    if (s == NULL || dt <= 0.0f) return 0;
    if (idx < 0 || idx >= kBedArsonCount || s->st[idx] != BED_INTAKT) {
        bedArsonHoldReset(s);
        return 0;
    }
    if (bedArsonBurningCount(s) >= kBedArsonMaxBurning) {
        bedArsonHoldReset(s);
        return 0;
    }
    if (s->igniteIdx != idx) {
        s->igniteIdx = idx;
        s->igniteProg = 0.0f;
    }
    int level = bedArsonLevelForXp(s->xp);
    s->igniteProg += dt;
    if (s->igniteProg < bedArsonIgniteSeconds(level)) return 0;
    int ok = bedArsonIgniteNow(s, idx, 0, evs, nEv);
    bedArsonHoldReset(s);
    return ok;
}

static float bedArsonHoldProgress(const BedArsonState *s) {
    if (s == NULL || s->igniteIdx < 0) return 0.0f;
    float need = bedArsonIgniteSeconds(bedArsonLevelForXp(s->xp));
    if (need <= 0.0f) return 1.0f;
    return bedArsonClampf(s->igniteProg / need, 0.0f, 1.0f);
}

// Brennendes Bett loeschen: wird ausgebrannt (Reparatur noetig),
// aber ohne Ausbrenn-XP und ohne Versicherungs-Geld.
static int bedArsonExtinguish(BedArsonState *s, int idx, BedArsonEvent *evs,
                              int *nEv) {
    if (s == NULL || idx < 0 || idx >= kBedArsonCount) return 0;
    if (s->st[idx] != BED_BRENNEND) return 0;
    s->st[idx] = BED_AUSGEBRANNT;
    s->tm[idx] = 0.0f;
    bedArsonHoldReset(s);
    bedArsonPushEv(evs, nEv, BED_EV_EXTINGUISHED, idx, 0);
    bedArsonQuestCheck(s, evs, nEv);
    return 1;
}

// Ausgebranntes Bett reparieren (Kosten zieht der Adapter ab).
static int bedArsonRepair(BedArsonState *s, int idx, BedArsonEvent *evs,
                          int *nEv) {
    if (s == NULL || idx < 0 || idx >= kBedArsonCount) return 0;
    if (s->st[idx] != BED_AUSGEBRANNT) return 0;
    s->st[idx] = BED_INTAKT;
    s->tm[idx] = 0.0f;
    bedArsonPushEv(evs, nEv, BED_EV_REPAIRED, idx, 0);
    return 1;
}

// Inspektor abfertigen (Kasse zieht der Adapter ab). 1 = war aktiv.
static int bedArsonEventPay(BedArsonState *s) {
    if (s == NULL || s->eventState != BED_EV_ACTIVE) return 0;
    s->eventState = BED_EV_COOLDOWN;
    s->eventT = kBedArsonEventCooldown;
    return 1;
}

static void bedArsonBurnOut(BedArsonState *s, int idx, BedArsonEvent *evs,
                            int *nEv) {
    int level = bedArsonLevelForXp(s->xp);
    int pay = bedArsonInsurance(level);
    s->st[idx] = BED_AUSGEBRANNT;
    s->tm[idx] = 0.0f;
    s->burnTotal++;
    s->questBurnt++;
    if (pay > 0) { // Chunk 3: erst haengen, nach 60 s Ruhe zahlen (Neubrand = Verfall)
        s->insCash += pay;
        s->insT = kBedArsonInsWaitSek;
    }
    bedArsonPushEv(evs, nEv, BED_EV_BURNTOUT, idx, pay);
    bedArsonGainXp(s, bedArsonXpBurnout(level), evs, nEv);
    if (s->eventState == BED_EV_IDLE && bedArsonRoll(s) < 45u) {
        s->eventState = BED_EV_ACTIVE;
        s->eventT = kBedArsonEventSeconds;
        bedArsonPushEv(evs, nEv, BED_EV_EVENTSTART, -1, 0);
    }
    bedArsonQuestCheck(s, evs, nEv);
}

// Zeitlaufen: Brenndauer, Kettenbrand, Inspektor-Frist.
static void bedArsonTick(BedArsonState *s, float dt, BedArsonEvent *evs,
                         int *nEv) {
    if (s == NULL || dt <= 0.0f) return;
    for (int i = 0; i < kBedArsonCount; i++) {
        if (s->st[i] != BED_BRENNEND) continue;
        s->tm[i] -= dt;
        if (s->tm[i] <= 0.0f) bedArsonBurnOut(s, i, evs, nEv);
    }
    if (s->insCash > 0) { // Chunk 3: 60 s ohne Neubrand -> Auszahlung
        s->insT -= dt;
        if (s->insT <= 0.0f) {
            bedArsonPushEv(evs, nEv, BED_EV_INSPAID, -1, s->insCash);
            s->insCash = 0;
            s->insT = 0.0f;
        }
    }
    // Kettenbrand: je Intervall springt hoechstens ein Feuer ueber.
    if (bedArsonBurningCount(s) > 0) {
        s->spreadT += dt;
        int level = bedArsonLevelForXp(s->xp);
        float step = bedArsonSpreadSeconds(level);
        while (s->spreadT >= step) {
            s->spreadT -= step;
            int spreadDone = 0;
            for (int i = 0; i < kBedArsonCount && !spreadDone; i++) {
                if (s->st[i] != BED_BRENNEND) continue;
                int best = -1;
                float bestD2 = kBedArsonSpreadDist * kBedArsonSpreadDist;
                for (int j = 0; j < kBedArsonCount; j++) {
                    if (s->st[j] != BED_INTAKT) continue;
                    float dx = kBedArsonX[j] - kBedArsonX[i];
                    float dy = kBedArsonY[j] - kBedArsonY[i];
                    float d2 = dx * dx + dy * dy;
                    if (d2 < bestD2) {
                        bestD2 = d2;
                        best = j;
                    }
                }
                if (best >= 0 &&
                    bedArsonIgniteNow(s, best, 1, evs, nEv)) {
                    spreadDone = 1;
                }
            }
            if (bedArsonBurningCount(s) >= kBedArsonMaxBurning) {
                s->spreadT = 0.0f;
                break;
            }
        }
    } else {
        s->spreadT = 0.0f;
    }
    if (s->eventState == BED_EV_ACTIVE) {
        s->eventT -= dt;
        if (s->eventT <= 0.0f) {
            s->eventState = BED_EV_COOLDOWN;
            s->eventT = kBedArsonEventCooldown;
            bedArsonPushEv(evs, nEv, BED_EV_EVENTEXPIRED, -1, 0);
        }
    } else if (s->eventState == BED_EV_COOLDOWN) {
        s->eventT -= dt;
        if (s->eventT <= 0.0f) {
            s->eventState = BED_EV_IDLE;
            s->eventT = 0.0f;
        }
    }
}

// Pack (28 Werte): 0 xp, 1 ignTotal, 2 burnTotal, 3 questStage,
// 4 questIgn, 5 questBurnt, 6 questFlags, 7 eventState, 8 rng>>16,
// 9 eventT*10, 10 spreadT*10, 11..18 Zustand je Bett,
// 19..26 Rest-Brennzeit*10 je Bett, 27 rng&0xFFFF.
// Halte-Fortschritt ist Laufzeit und wird nicht gespeichert.
static int bedArsonTenths(float v) {
    if (v <= 0.0f) return 0;
    return (int)(v * 10.0f + 0.5f);
}

static void bedArsonPack(const BedArsonState *s, int *out) {
    if (out == NULL) return;
    for (int i = 0; i < kBedArsonPackCount; i++) out[i] = 0;
    if (s == NULL) return;
    out[0] = s->xp;
    out[1] = s->ignTotal;
    out[2] = s->burnTotal;
    out[3] = s->questStage;
    out[4] = s->questIgn;
    out[5] = s->questBurnt;
    out[6] = s->questFlags;
    out[7] = s->eventState;
    out[8] = (int)(s->rng >> 16);
    out[9] = bedArsonTenths(s->eventT);
    out[10] = bedArsonTenths(s->spreadT);
    for (int i = 0; i < kBedArsonCount; i++) {
        out[11 + i] = (int)s->st[i];
        out[19 + i] = bedArsonTenths(s->tm[i]);
    }
    out[27] = (int)(s->rng & 0xFFFFu);
}

static void bedArsonUnpack(const int *in, BedArsonState *s) {
    if (s == NULL) return;
    memset(s, 0, sizeof(*s));
    if (in == NULL) {
        bedArsonReset(s, 0x2545F491u);
        return;
    }
    s->xp = in[0];
    s->ignTotal = in[1];
    s->burnTotal = in[2];
    s->questStage = in[3];
    s->questIgn = in[4];
    s->questBurnt = in[5];
    s->questFlags = in[6];
    s->eventState = in[7];
    s->rng = ((unsigned int)(in[8] & 0xFFFF) << 16) |
             (unsigned int)(in[27] & 0xFFFF);
    s->eventT = (float)in[9] * 0.1f;
    s->spreadT = (float)in[10] * 0.1f;
    for (int i = 0; i < kBedArsonCount; i++) {
        s->st[i] = (unsigned char)in[11 + i];
        s->tm[i] = (float)in[19 + i] * 0.1f;
    }
    s->igniteIdx = -1;
    s->igniteProg = 0.0f;
    bedArsonClampState(s);
}

// Deterministischer Boot-Selbsttest (reine Regeln, keine Engine).
// Der Adapter gibt die Zeile "bed_arson_checks pass=.. fail=.." aus.
static void bedArsonSelfTest(int *passOut, int *failOut) {
    int pass = 0, fail = 0;
    BedArsonState t;
    BedArsonEvent evs[16];
    int n = 0;
    int i = 0;
    int codeSeen = 0;
    bedArsonReset(&t, 777u);
    // Level-Grenzen.
    if (bedArsonLevelForXp(0) == 1) pass++; else fail++;
    if (bedArsonLevelForXp(19) == 1) pass++; else fail++;
    if (bedArsonLevelForXp(20) == 2) pass++; else fail++;
    if (bedArsonLevelForXp(69) == 2) pass++; else fail++;
    if (bedArsonLevelForXp(70) == 3) pass++; else fail++;
    if (bedArsonLevelForXp(150) == 4) pass++; else fail++;
    if (bedArsonLevelForXp(260) == 5) pass++; else fail++;
    if (bedArsonLevelForXp(100000) == 5) pass++; else fail++;
    if (bedArsonNextLvXp(1) == 20) pass++; else fail++;
    if (bedArsonNextLvXp(5) == 0) pass++; else fail++;
    // Perk-Werte steigen mit dem Level.
    if (bedArsonIgniteSeconds(1) > bedArsonIgniteSeconds(2)) pass++; else fail++;
    if (bedArsonSpreadSeconds(1) > bedArsonSpreadSeconds(2)) pass++; else fail++;
    if (bedArsonBurnSeconds(4) > bedArsonBurnSeconds(1)) pass++; else fail++;
    if (bedArsonInsurance(2) == 0) pass++; else fail++;
    if (bedArsonInsurance(3) == 30) pass++; else fail++;
    if (bedArsonInsurance(5) == 60) pass++; else fail++;
    if (bedArsonXpBurnout(5) > bedArsonXpBurnout(1)) pass++; else fail++;
    if (bedArsonXpIgnite(5) == 2 * bedArsonXpIgnite(1)) pass++; else fail++;
    // Frischer Stand: 8 intakte Betten, kein Feuer.
    if (bedArsonIntactCount(&t) == 8) pass++; else fail++;
    if (bedArsonBurningCount(&t) == 0) pass++; else fail++;
    if (bedArsonBurntCount(&t) == 0) pass++; else fail++;
    // Naechstes Bett + Reichweite.
    if (bedArsonNearestBed(kBedArsonX[3], kBedArsonY[3], 2.2f) == 3) pass++; else fail++;
    if (bedArsonNearestBed(0.0f, 0.0f, 2.2f) == -1) pass++; else fail++;
    // Halte-Anzuenden: kurz reicht nicht, voll zuendet.
    n = 0;
    if (bedArsonHoldTick(&t, 0, 0.1f, evs, &n) == 0) pass++; else fail++;
    if (t.st[0] == BED_INTAKT) pass++; else fail++;
    if (bedArsonHoldProgress(&t) > 0.0f) pass++; else fail++;
    n = 0;
    if (bedArsonHoldTick(&t, 0, 2.0f, evs, &n) == 1) pass++; else fail++;
    if (t.st[0] == BED_BRENNEND) pass++; else fail++;
    if (t.xp == bedArsonXpIgnite(1)) pass++; else fail++;
    if (t.questStage == 1) pass++; else fail++; // Sidequest Stufe 1 fertig
    // Kettenbrand springt auf das Nachbarbett (Abstand 2,5 m).
    n = 0;
    bedArsonTick(&t, bedArsonSpreadSeconds(1) + 0.5f, evs, &n);
    codeSeen = 0;
    for (i = 0; i < n; i++) if (evs[i].code == BED_EV_SPREAD) codeSeen = 1;
    if (codeSeen) pass++; else fail++;
    if (t.st[1] == BED_BRENNEND) pass++; else fail++;
    if ((t.questFlags & 1) != 0) pass++; else fail++;
    // Deckel: hoechstens 4 Betten gleichzeitig brennend.
    bedArsonHoldTick(&t, 2, 2.0f, evs, &n);
    bedArsonHoldTick(&t, 3, 2.0f, evs, &n);
    if (bedArsonBurningCount(&t) == 4) pass++; else fail++;
    n = 0;
    if (bedArsonHoldTick(&t, 4, 2.0f, evs, &n) == 0) pass++; else fail++;
    if (t.st[4] == BED_INTAKT) pass++; else fail++;
    // Loeschen: ausgebrannt, aber kein Ausbrenn-Fortschritt.
    {
        int xpBefore = t.xp;
        int burnBefore = t.burnTotal;
        n = 0;
        if (bedArsonExtinguish(&t, 2, evs, &n) == 1) pass++; else fail++;
        if (t.st[2] == BED_AUSGEBRANNT) pass++; else fail++;
        if (t.xp == xpBefore) pass++; else fail++;
        if (t.burnTotal == burnBefore) pass++; else fail++;
        if (bedArsonExtinguish(&t, 2, evs, &n) == 0) pass++; else fail++;
    }
    // Reparatur: zurueck intakt, nur aus ausgebrannt.
    n = 0;
    if (bedArsonRepair(&t, 2, evs, &n) == 1) pass++; else fail++;
    if (t.st[2] == BED_INTAKT) pass++; else fail++;
    if (bedArsonRepair(&t, 2, evs, &n) == 0) pass++; else fail++;
    // Ausbrennen nach Brenndauer: 3 Betten (0,1,3) -> Sidequest Stufe 2.
    n = 0;
    bedArsonTick(&t, 40.0f, evs, &n);
    codeSeen = 0;
    for (i = 0; i < n; i++) if (evs[i].code == BED_EV_BURNTOUT) codeSeen = 1;
    if (codeSeen) pass++; else fail++;
    if (t.burnTotal >= 3) pass++; else fail++;
    if (t.questStage >= 2) pass++; else fail++;
    if (bedArsonBurningCount(&t) == 0) pass++; else fail++;
    // Versicherung: Lv3 haengt 30 EUR je Ausbrand an (aux im Ereignis),
    // Auszahlung erst nach 60 s ohne Neubrand (Chunk 3).
    {
        BedArsonState v;
        int paySeen = 0, paidSeen = 0;
        bedArsonReset(&v, 42u);
        v.xp = 100; // Level 3 (70..149)
        n = 0;
        bedArsonHoldTick(&v, 5, 2.0f, evs, &n);
        bedArsonTick(&v, 40.0f, evs, &n);
        for (i = 0; i < n; i++)
            if (evs[i].code == BED_EV_BURNTOUT && evs[i].aux == 30) paySeen = 1;
        if (paySeen) pass++; else fail++;
        if (v.insCash == 30) pass++; else fail++; // haengt, noch nicht gezahlt
        n = 0;
        bedArsonTick(&v, 61.0f, evs, &n);
        for (i = 0; i < n; i++)
            if (evs[i].code == BED_EV_INSPAID && evs[i].aux == 30) paidSeen = 1;
        if (paidSeen) pass++; else fail++;
        if (v.insCash == 0) pass++; else fail++;
    }
    // Neubrand im Ruhe-Fenster verfaellt die Zahlung (Chunk 3).
    {
        BedArsonState v;
        int forfeitSeen = 0, paidSeen = 0;
        bedArsonReset(&v, 43u);
        v.xp = 100;
        bedArsonHoldTick(&v, 5, 2.0f, evs, &n);
        bedArsonTick(&v, 40.0f, evs, &n); // Ausbrand, 30 haengt
        n = 0;
        bedArsonHoldTick(&v, 6, 2.0f, evs, &n); // Neubrand -> Verfall
        for (i = 0; i < n; i++)
            if (evs[i].code == BED_EV_INSFORFEIT && evs[i].aux == 30) forfeitSeen = 1;
        if (forfeitSeen) pass++; else fail++;
        if (v.insCash == 0) pass++; else fail++;
        bedArsonExtinguish(&v, 6, evs, &n); // kein neuer Ausbrand -> keine neue Haengung
        n = 0;
        bedArsonTick(&v, 80.0f, evs, &n);
        for (i = 0; i < n; i++)
            if (evs[i].code == BED_EV_INSPAID) paidSeen = 1;
        if (!paidSeen) pass++; else fail++;
    }
    // Inspektor-Busse: 70 + 20 je Ausbrand, Deckel 150 (Chunk 3).
    if (bedArsonInspectorFine(0) == 70) pass++; else fail++;
    if (bedArsonInspectorFine(1) == 90) pass++; else fail++;
    if (bedArsonInspectorFine(4) == 150) pass++; else fail++;
    if (bedArsonInspectorFine(8) == 150) pass++; else fail++;
    // Sidequest Stufe 3: Kettenbrand + alles aus + 3 ausgebrannt.
    {
        BedArsonState w;
        bedArsonReset(&w, 99u);
        bedArsonHoldTick(&w, 0, 2.0f, evs, &n);
        bedArsonHoldTick(&w, 2, 2.0f, evs, &n);
        n = 0;
        bedArsonTick(&w, bedArsonSpreadSeconds(bedArsonLevelForXp(w.xp)) + 0.5f,
                     evs, &n);
        n = 0;
        bedArsonTick(&w, 40.0f, evs, &n);
        if (w.questStage == 3) pass++; else fail++;
        if (w.burnTotal >= 3) pass++; else fail++;
    }
    // Inspektor-Event: zahlen loest aus, Ablauf kostet (Code 9).
    {
        BedArsonState e;
        bedArsonReset(&e, 7u);
        e.eventState = BED_EV_ACTIVE;
        e.eventT = 45.0f;
        if (bedArsonEventPay(&e) == 1) pass++; else fail++;
        if (e.eventState == BED_EV_COOLDOWN) pass++; else fail++;
        if (bedArsonEventPay(&e) == 0) pass++; else fail++;
        e.eventState = BED_EV_ACTIVE;
        e.eventT = 0.1f;
        n = 0;
        bedArsonTick(&e, 0.2f, evs, &n);
        codeSeen = 0;
        for (i = 0; i < n; i++) if (evs[i].code == BED_EV_EVENTEXPIRED) codeSeen = 1;
        if (codeSeen) pass++; else fail++;
        if (e.eventState == BED_EV_COOLDOWN) pass++; else fail++;
    }
    // Zeugen-Regel.
    if (bedArsonIsWitness(4.9f, 1, 0) == 1) pass++; else fail++;
    if (bedArsonIsWitness(5.1f, 1, 0) == 0) pass++; else fail++;
    if (bedArsonIsWitness(3.0f, 0, 0) == 0) pass++; else fail++;
    if (bedArsonIsWitness(3.0f, 1, 1) == 0) pass++; else fail++;
    // Save-Roundtrip ueber das 28er-Pack (Zehnter Genauigkeit).
    {
        BedArsonState a, b;
        int pack[kBedArsonPackCount];
        bedArsonReset(&a, 1234u);
        a.xp = 137;
        a.ignTotal = 9;
        a.burnTotal = 4;
        a.questStage = 2;
        a.questIgn = 9;
        a.questBurnt = 4;
        a.questFlags = 1;
        a.eventState = BED_EV_ACTIVE;
        a.eventT = 12.3f;
        a.spreadT = 4.5f;
        a.st[0] = BED_BRENNEND; a.tm[0] = 17.3f;
        a.st[3] = BED_AUSGEBRANNT;
        a.st[6] = BED_BRENNEND; a.tm[6] = 3.0f;
        bedArsonPack(&a, pack);
        memset(&b, 0x5A, sizeof(b));
        bedArsonUnpack(pack, &b);
        if (b.xp == 137) pass++; else fail++;
        if (b.ignTotal == 9 && b.burnTotal == 4) pass++; else fail++;
        if (b.questStage == 2 && b.questFlags == 1) pass++; else fail++;
        if (b.eventState == BED_EV_ACTIVE) pass++; else fail++;
        if (b.rng == 1234u) pass++; else fail++;
        if (b.st[0] == BED_BRENNEND && b.tm[0] > 17.2f && b.tm[0] < 17.4f) pass++; else fail++;
        if (b.st[3] == BED_AUSGEBRANNT) pass++; else fail++;
        if (b.st[6] == BED_BRENNEND && b.tm[6] > 2.9f && b.tm[6] < 3.1f) pass++; else fail++;
        if (b.st[1] == BED_INTAKT) pass++; else fail++;
    }
    // Klemmen: Muell wird sicher, abgelaufenes Feuer wird Asche.
    {
        BedArsonState c;
        bedArsonReset(&c, 5u);
        c.xp = -50;
        c.st[0] = 9;
        c.st[1] = BED_BRENNEND; c.tm[1] = -3.0f;
        c.eventState = 9;
        bedArsonClampState(&c);
        if (c.xp == 0) pass++; else fail++;
        if (c.st[0] == BED_INTAKT) pass++; else fail++;
        if (c.st[1] == BED_AUSGEBRANNT) pass++; else fail++;
        if (c.eventState == BED_EV_IDLE) pass++; else fail++;
    }
    // Halte-Abbruch loescht den Fortschritt.
    {
        BedArsonState d;
        bedArsonReset(&d, 11u);
        bedArsonHoldTick(&d, 0, 0.3f, evs, &n);
        bedArsonHoldTick(&d, -1, 0.3f, evs, &n);
        if (bedArsonHoldProgress(&d) == 0.0f) pass++; else fail++;
        if (d.st[0] == BED_INTAKT) pass++; else fail++;
    }
    if (passOut != NULL) *passOut = pass;
    if (failOut != NULL) *failOut = fail;
}

#endif // GTA_BED_ARSON_H
