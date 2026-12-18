// gta_combat_expansion.h - Boxlogik, Messerstecherei, 8-Waffen-Arsenal
// und Waffenladen "Waffen-Willi" (COMBAT-EXPANSION, reine Logik).
// Self-contained: keine RenderWare-Abhaengigkeiten, nur <cmath>/<cstring>
// ueber den Aufrufer. Alle Regeln sind reine Funktionen mit Wert-
// Parametern, damit der Boot-Selbsttest sie deterministisch prueft.
// Die Pistolen-Schutzregeln (evaluateShot, 6 Schuss) bleiben unveraendert
// in main_ps2.cpp; dieser Header entscheidet nur Nahkampf/Shop/Boxen.
//
// Slots (Parity zur Web-Fassung): 0 Faust, 1 Messer, 2 Schlaeger,
// 3 Pistole, 4 Knoblauch, 5 Schlagring, 6 Brecheisen, 7 Elektroschocker,
// 8 Tennisball (Wurfwaffe, eigene Logik in gta_tennis_ball.h).
// Trefferarten: stumpf (Faust/Schlaeger/Ring/Brecheisen), scharf (Messer,
// Blutung stapelt), Stink (Knoblauch), Strom (Elektroschocker, Betaeubung).
#ifndef GTA_COMBAT_EXPANSION_H
#define GTA_COMBAT_EXPANSION_H

enum CbtSlot {
    CBT_FIST = 0, CBT_KNIFE = 1, CBT_BAT = 2, CBT_PISTOL = 3,
    CBT_GARLIC = 4, CBT_RING = 5, CBT_CROWBAR = 6, CBT_TASER = 7,
    CBT_TENNIS = 8,
    CBT_SLOT_COUNT = 9
};
// Trefferart fuer Blut-/Funken-Feedback im Aufrufer.
enum CbtHitKind { CBT_HIT_BLUNT = 0, CBT_HIT_SHARP = 1, CBT_HIT_STINK = 2, CBT_HIT_SPARK = 3 };
// Boxschlaege: Jab schnell, Cross mittel, Hook stark seitlich,
// Uppercut langsam mit hohem Stagger/Knockdown.
enum CbtPunch { CBT_JAB = 0, CBT_CROSS = 1, CBT_HOOK = 2, CBT_UPPER = 3 };
// Messer: Stich schnell mit Blutung, Schnitt breiter Bogen.
enum CbtKnife { CBT_THRUST = 0, CBT_SLASH = 1 };
// Combo-Timing: 0 zu frueh/spaet (Whiff, Kette reisst), 1 gut, 2 perfekt.
enum CbtComboQuality { CBT_Q_LATE = 0, CBT_Q_GOOD = 1, CBT_Q_PERFECT = 2 };
// Viewmodel-/Handpose je Slot (Leerlauf, Ausholen, Treffer, Blocken).
enum CbtPose { CBT_POSE_IDLE = 0, CBT_POSE_WINDUP = 1, CBT_POSE_HIT = 2, CBT_POSE_BLOCK = 3 };
// NPC-Boxaktion (KI im Hinterhof-Boxkampf / Messerduell).
enum CbtNpcAct { CBT_ACT_IDLE = 0, CBT_ACT_JAB = 1, CBT_ACT_CROSS = 2,
                 CBT_ACT_BLOCK = 3, CBT_ACT_DODGE = 4, CBT_ACT_HEAVY = 5 };

struct CbtWeaponDef {
    const char *name;
    int price;
    float dmg;
    float range;
    float stamCost;
    float cooldown;
    int hitKind;
};
// Pistole: Preis nur fuer den Laden (120 wie Web); Erwerb per
// Beamten-Entwaffnung bleibt unveraendert moeglich.
static const CbtWeaponDef kCbtWeapons[CBT_SLOT_COUNT] = {
    {"FAUST",          0,  8.0f, 1.35f,  6.0f, 0.34f, CBT_HIT_BLUNT},
    {"MESSER",        25, 14.0f, 1.45f,  5.0f, 0.32f, CBT_HIT_SHARP},
    {"SCHLAEGER",     40, 24.0f, 1.70f, 11.0f, 0.55f, CBT_HIT_BLUNT},
    {"PISTOLE",      120, 80.0f, 14.0f,  0.0f, 0.55f, CBT_HIT_BLUNT}, // 560: Tabellenwert = Schuss-Schaden Koerper
    {"KNOBLAUCH",      0,  4.0f, 1.45f,  4.0f, 0.50f, CBT_HIT_STINK},
    {"SCHLAGRING",    35, 11.0f, 1.35f,  4.0f, 0.30f, CBT_HIT_BLUNT},
    {"BRECHEISEN",    55, 27.0f, 1.75f, 15.0f, 0.68f, CBT_HIT_BLUNT},
    {"ELEKTROSCHOCKER", 80, 6.0f, 1.50f,  3.0f, 0.45f, CBT_HIT_SPARK},
    {"TENNISBALL",    10, 12.0f, 20.0f,  8.0f, 0.72f, CBT_HIT_BLUNT} // je Ball; Flug in gta_tennis_ball.h
};
// Laden-/Ring-Stationen (PS2-Welt: Willi am Baumarkt, Ring in der Halle).
static const float kCbtWilliX = 3.4f, kCbtWilliY = -34.6f; // Gehweg vor Baumarkt/Markt (frei von Tueren/Theken)
static const float kCbtRingX = -824.34f, kCbtRingY = 558.75f; // Hallenmitte suedlich, frei von Betten/Stationspunkten
static const char kCbtWilliName[] = "WAFFEN-WILLI";
static const char kCbtBoxName[] = "HINTERHOF-BOXKAMPF";
static const char kCbtKnifeName[] = "MESSERSTECHEREI IM HOF";
static const int kCbtAmmoPrice = 12;
static const int kCbtTaserCost = 25;
static const int kCbtTaserMax = 100;
static const int kCbtBoxPrize = 15;

static int cbtSlotCount(void) { return CBT_SLOT_COUNT; }
static int cbtShopPrice(int slot) {
    if (slot < 0 || slot >= CBT_SLOT_COUNT) return 0;
    return kCbtWeapons[slot].price;
}
static float cbtClamp01(float v) { return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v); }

// ---- Boxen: Kette, Timing, Ausdauer ------------------------------------
// Kette: Jab -> Cross -> Hook -> Uppercut -> Cross -> Hook -> ...
static int cbtBoxingPunchForCombo(int comboIdx) {
    static const int kChain[6] = {CBT_JAB, CBT_CROSS, CBT_HOOK, CBT_UPPER, CBT_CROSS, CBT_HOOK};
    int i = comboIdx % 6;
    if (i < 0) i += 6;
    return kChain[i];
}
// Sekunden seit dem letzten Schlag -> Timing-Guete des naechsten Schlags.
static int cbtComboQuality(float dtSinceLast) {
    if (dtSinceLast <= 0.55f) return CBT_Q_PERFECT;
    if (dtSinceLast <= 1.10f) return CBT_Q_GOOD;
    return CBT_Q_LATE;
}
// Basis-Schaden je Schlagart (Ausdauer-Faktor und Ring-Bonus kommen dazu).
static float cbtPunchBaseDamage(int punch) {
    if (punch == CBT_JAB) return 7.0f;
    if (punch == CBT_CROSS) return 10.0f;
    if (punch == CBT_HOOK) return 14.0f;
    if (punch == CBT_UPPER) return 18.0f;
    return 7.0f;
}
static float cbtPunchRange(int punch) {
    if (punch == CBT_JAB) return 1.45f;
    if (punch == CBT_CROSS) return 1.35f;
    if (punch == CBT_HOOK) return 1.25f;
    return 1.15f; // Uppercut: nah ran, dafuer Stagger
}
static float cbtPunchStaminaCost(int punch, int ringEquipped) {
    float c = punch == CBT_JAB ? 6.0f : punch == CBT_CROSS ? 9.0f
            : punch == CBT_HOOK ? 13.0f : 17.0f;
    return ringEquipped ? c * 0.70f : c;
}
static float cbtPunchCooldown(int punch) {
    return punch == CBT_JAB ? 0.30f : punch == CBT_CROSS ? 0.38f
         : punch == CBT_HOOK ? 0.48f : 0.62f;
}
// Ausdauer-Faktor: volle Ausdauer = 1.0, leer = 0.55 (langsamer/schwaecher
// wirkt zusaetzlich ueber die Cooldown-Streckung beim Aufrufer).
static float cbtStaminaFactor(float stamina01) {
    return 0.55f + 0.45f * cbtClamp01(stamina01);
}
// Ausdauer-Schritt: Regen 14/s, beim Blocken nur 6/s. 0..100.
static float cbtStaminaStep(float stamina, float dt, int blocking) {
    if (dt < 0.0f) dt = 0.0f;
    float s = stamina + (blocking ? 6.0f : 14.0f) * dt;
    if (s > 100.0f) s = 100.0f;
    if (s < 0.0f) s = 0.0f;
    return s;
}
static float cbtBoxingDamage(int punch, float stamina01, int quality, int ringEquipped) {
    float d = cbtPunchBaseDamage(punch) * cbtStaminaFactor(stamina01);
    if (quality == CBT_Q_PERFECT) d *= 1.35f;
    else if (quality == CBT_Q_LATE) d *= 0.70f;
    if (ringEquipped) d *= 1.30f;
    return d;
}

// ---- Messer: Stich/Schnitt, Blutung stapelt ----------------------------
static int cbtKnifeKindForTiming(float dtSinceLastSwing) {
    return dtSinceLastSwing < 0.50f ? CBT_SLASH : CBT_THRUST;
}
static int cbtBleedAddStacks(int stacks, int add) {
    int s = stacks + add;
    if (s > 5) s = 5;
    if (s < 0) s = 0;
    return s;
}
static float cbtBleedDamagePerSec(int stacks) {
    if (stacks <= 0) return 2.0f;
    return 2.2f * (float)stacks;
}
static float cbtBleedSecondsForStacks(int stacks) {
    if (stacks <= 0) return 0.0f;
    return 6.0f + 2.0f * (float)stacks;
}

// ---- Elektroschocker: Ladung --------------------------------------------
static int cbtElectroStep(int charge, float dt, int fired) {
    int c = charge;
    if (fired) c -= kCbtTaserCost;
    else {
        if (dt > 0.0f) c += (int)(4.0f * dt);
    }
    if (c < 0) c = 0;
    if (c > kCbtTaserMax) c = kCbtTaserMax;
    return c;
}

// ---- Treffer-Aufloesung (Nahkampf, eine Funktion fuer alle Slots) -------
struct CbtStrike {
    float dmg;
    float push;
    float stamCost;
    float cooldown;
    float range;
    int bleedAdd;
    float stunSec;
    int hitKind;
    int whiff;      // 1 = kein Treffer moeglich (ausser Reichweite / leer)
    int parried;    // 1 = Parierfenster getroffen, Konter offen
    int guardBroken;// 1 = Block durchbrochen (Brecheisen)
};
// slot: CBT_*; kindIdx: Punch- oder Knife-Art (Slots 0/5 Punch, Slot 1
// Knife, sonst 0); stamina 0..100; quality: CbtComboQuality;
// dist: Meter zum Ziel; targetGuarding: Ziel blockt gerade;
// parryWindow: 1, wenn der Verteidiger im Parierfenster ist.
static CbtStrike cbtResolveStrike(int slot, int kindIdx, float stamina,
                                  int quality, float dist,
                                  int targetGuarding, int parryWindow) {
    CbtStrike r;
    r.dmg = 0.0f; r.push = 0.0f; r.stamCost = 0.0f; r.cooldown = 0.3f;
    r.range = 1.4f; r.bleedAdd = 0; r.stunSec = 0.0f;
    r.hitKind = CBT_HIT_BLUNT; r.whiff = 1; r.parried = 0; r.guardBroken = 0;
    if (slot < 0 || slot >= CBT_SLOT_COUNT || slot == CBT_PISTOL || slot == CBT_TENNIS) return r; // Tennisball fliegt (eigene Physik)
    const CbtWeaponDef *w = &kCbtWeapons[slot];
    r.hitKind = w->hitKind;
    float stam01 = stamina * 0.01f;
    if (slot == CBT_FIST || slot == CBT_RING) {
        int punch = kindIdx;
        if (punch < CBT_JAB || punch > CBT_UPPER) punch = CBT_JAB;
        int ring = slot == CBT_RING ? 1 : 0;
        r.dmg = cbtBoxingDamage(punch, stam01, quality, ring);
        r.range = cbtPunchRange(punch);
        r.stamCost = cbtPunchStaminaCost(punch, ring);
        r.cooldown = cbtPunchCooldown(punch);
        if (stam01 < 0.15f) r.cooldown *= 1.35f; // erschoepft: langsamer
        r.push = punch == CBT_UPPER ? 1.1f : punch == CBT_HOOK ? 0.85f : 0.6f;
    } else if (slot == CBT_KNIFE) {
        if (kindIdx == CBT_SLASH) {
            r.dmg = 17.0f * cbtStaminaFactor(stam01);
            r.range = 1.55f; r.stamCost = 9.0f; r.cooldown = 0.48f;
            r.bleedAdd = 2; r.push = 0.45f;
        } else {
            r.dmg = 14.0f * cbtStaminaFactor(stam01); // Chunk 3: Stich-Basis 12->14 = Tabellenwert (Schnitt 17 bleibt staerker)
            r.range = 1.5f; r.stamCost = 5.0f; r.cooldown = 0.30f;
            r.bleedAdd = 1; r.push = 0.3f;
        }
    } else if (slot == CBT_BAT) {
        r.dmg = 24.0f * cbtStaminaFactor(stam01);
        r.range = w->range; r.stamCost = 11.0f; r.cooldown = 0.55f; r.push = 0.95f;
    } else if (slot == CBT_CROWBAR) {
        r.dmg = 27.0f * cbtStaminaFactor(stam01);
        r.range = w->range; r.stamCost = 15.0f; r.cooldown = 0.68f; r.push = 1.2f;
    } else if (slot == CBT_GARLIC) {
        r.dmg = 4.0f; r.range = w->range; r.stamCost = 4.0f;
        r.cooldown = 0.50f; r.push = 0.85f; // Stink-Hieb schiebt zurueck
    } else if (slot == CBT_TASER) {
        r.dmg = 6.0f; r.range = w->range; r.stamCost = 3.0f;
        r.cooldown = 0.45f; r.push = 0.2f; r.stunSec = 1.3f;
    }
    if (dist > r.range) return r; // Whiff: ausser Reichweite
    r.whiff = 0;
    if (targetGuarding && slot != CBT_TASER) {
        if (parryWindow) {
            r.dmg = 0.0f; r.push = 0.15f; r.parried = 1;
        } else if (slot == CBT_CROWBAR) {
            r.dmg *= 0.70f; r.push *= 1.3f; r.guardBroken = 1;
        } else {
            r.dmg *= 0.35f; r.push *= 0.5f;
            if (slot == CBT_KNIFE) r.bleedAdd = 0; // Klinge auf Block: kein Blut
        }
    }
    return r;
}
// Pose fuer Viewmodel/Hand und Weltwaffe aus Schwung-Fortschritt 0..1
// (0 = keine Bewegung) und Block-Haltung des Spielers.
static int cbtPoseForSlot(int slot, float swing01, int blocking) {
    (void)slot;
    if (blocking) return CBT_POSE_BLOCK;
    if (swing01 > 0.55f) return CBT_POSE_WINDUP;
    if (swing01 > 0.05f) return CBT_POSE_HIT;
    return CBT_POSE_IDLE;
}

// ---- NPC-Box-KI (deterministisch ueber Seed = Kampfzaehler) -------------
static int cbtNpcBoxAction(int seed, float npcStamina01, float dist) {
    if (dist > 1.9f) return CBT_ACT_IDLE;
    int s = seed % 10;
    if (s < 0) s += 10;
    float st = cbtClamp01(npcStamina01);
    if (st < 0.20f) return s < 6 ? CBT_ACT_BLOCK : CBT_ACT_DODGE;
    if (s < 3) return CBT_ACT_JAB;
    if (s < 5) return CBT_ACT_CROSS;
    if (s < 7) return CBT_ACT_BLOCK;
    if (s < 8) return CBT_ACT_DODGE;
    return st > 0.50f ? CBT_ACT_HEAVY : CBT_ACT_CROSS;
}
static float cbtNpcActCooldown(int act) {
    if (act == CBT_ACT_JAB) return 0.80f;
    if (act == CBT_ACT_CROSS) return 1.05f;
    if (act == CBT_ACT_HEAVY) return 1.30f;
    if (act == CBT_ACT_BLOCK) return 0.90f;
    if (act == CBT_ACT_DODGE) return 0.70f;
    return 0.40f;
}

// ---- Waffenladen: reine Kauf-Regel --------------------------------------
struct CbtBuyResult {
    int ok;
    int reason; // 0 ok, 1 zu teuer, 2 schon im Besitz, 3 nicht verkauft
    int geldAfter;
    int ammoAfter;
    unsigned int ownedAfter;
};
static unsigned int cbtOwnedMaskOf(const int owned[CBT_SLOT_COUNT]) {
    unsigned int m = 0;
    for (int i = 0; i < CBT_SLOT_COUNT; i++) if (owned[i]) m |= (1u << i);
    return m;
}
static CbtBuyResult cbtShopTryBuy(unsigned int ownedMask, int geld, int ammo, int slot) {
    CbtBuyResult r;
    r.ok = 0; r.reason = 3; r.geldAfter = geld; r.ammoAfter = ammo;
    r.ownedAfter = ownedMask;
    if (slot < 0 || slot >= CBT_SLOT_COUNT) return r;
    if (slot == CBT_FIST || slot == CBT_GARLIC) return r; // Faust/Kueche
    int owned = (ownedMask & (1u << slot)) != 0;
    if (slot == CBT_PISTOL && owned) {
        if (ammo >= 6) { r.reason = 2; return r; }
        if (geld < kCbtAmmoPrice) { r.reason = 1; return r; }
        r.ok = 1; r.reason = 0;
        r.geldAfter = geld - kCbtAmmoPrice; r.ammoAfter = 6;
        return r;
    }
    if (owned) { r.reason = 2; return r; }
    int price = cbtShopPrice(slot);
    if (geld < price) { r.reason = 1; return r; }
    r.ok = 1; r.reason = 0;
    r.geldAfter = geld - price;
    r.ownedAfter = ownedMask | (1u << slot);
    if (slot == CBT_PISTOL) r.ammoAfter = 6;
    if (slot == CBT_TASER) r.ammoAfter = ammo; // Ladung laeuft getrennt
    return r;
}

// ---- Save-Felder (Checkpoints: nur angehaengt, geklemmt) ----------------
struct CbtSave {
    unsigned int ownedMask;
    int elektroCharge;
    int boxWins;
    int boxLosses;
    int buys;
};
static void cbtSaveClamp(CbtSave *s) {
    if (!s) return;
    if (s->elektroCharge < 0) s->elektroCharge = 0;
    if (s->elektroCharge > kCbtTaserMax) s->elektroCharge = kCbtTaserMax;
    if (s->boxWins < 0) s->boxWins = 0;
    if (s->boxLosses < 0) s->boxLosses = 0;
    if (s->buys < 0) s->buys = 0;
    s->ownedMask &= (unsigned int)((1u << CBT_SLOT_COUNT) - 1u);
}

// ---- Selbsttest (reine Regeln; Aufrufer gibt die pass/fail-Zeile aus) ---
static void cbtRunChecks(int *pass, int *fail) {
    int p = 0, f = 0;
#define CBT_CHECK(cond) do { if (cond) { p++; } else { f++; } } while (0)
    CBT_CHECK(cbtSlotCount() == 9);
    CBT_CHECK(cbtShopPrice(CBT_TENNIS) == 10);
    CBT_CHECK(cbtShopPrice(CBT_KNIFE) == 25 && cbtShopPrice(CBT_RING) == 35
           && cbtShopPrice(CBT_CROWBAR) == 55 && cbtShopPrice(CBT_TASER) == 80);
    // Combo-Kette und Timing-Fenster
    CBT_CHECK(cbtBoxingPunchForCombo(0) == CBT_JAB && cbtBoxingPunchForCombo(1) == CBT_CROSS
           && cbtBoxingPunchForCombo(2) == CBT_HOOK && cbtBoxingPunchForCombo(3) == CBT_UPPER
           && cbtBoxingPunchForCombo(4) == CBT_CROSS && cbtBoxingPunchForCombo(6) == CBT_JAB);
    CBT_CHECK(cbtComboQuality(0.30f) == CBT_Q_PERFECT && cbtComboQuality(0.80f) == CBT_Q_GOOD
           && cbtComboQuality(2.00f) == CBT_Q_LATE);
    // Schlag-Schaden steigt in der Kette, perfekt > gut > spaet
    CBT_CHECK(cbtPunchBaseDamage(CBT_JAB) < cbtPunchBaseDamage(CBT_CROSS)
           && cbtPunchBaseDamage(CBT_CROSS) < cbtPunchBaseDamage(CBT_HOOK)
           && cbtPunchBaseDamage(CBT_HOOK) < cbtPunchBaseDamage(CBT_UPPER));
    CBT_CHECK(cbtBoxingDamage(CBT_CROSS, 1.0f, CBT_Q_PERFECT, 0)
           > cbtBoxingDamage(CBT_CROSS, 1.0f, CBT_Q_GOOD, 0)
           && cbtBoxingDamage(CBT_CROSS, 1.0f, CBT_Q_GOOD, 0)
           > cbtBoxingDamage(CBT_CROSS, 1.0f, CBT_Q_LATE, 0));
    // Erschopft schlaegt schwaecher; Schlagring haerter bei weniger Ausdauer
    CBT_CHECK(cbtBoxingDamage(CBT_JAB, 0.0f, CBT_Q_GOOD, 0)
           < cbtBoxingDamage(CBT_JAB, 1.0f, CBT_Q_GOOD, 0));
    CBT_CHECK(cbtBoxingDamage(CBT_JAB, 1.0f, CBT_Q_GOOD, 1)
           > cbtBoxingDamage(CBT_JAB, 1.0f, CBT_Q_GOOD, 0)
           && cbtPunchStaminaCost(CBT_JAB, 1) < cbtPunchStaminaCost(CBT_JAB, 0));
    // Ausdauer-Regeneration, Blocken langsamer
    CBT_CHECK(cbtStaminaStep(50.0f, 1.0f, 0) == 64.0f);
    CBT_CHECK(cbtStaminaStep(50.0f, 1.0f, 1) == 56.0f);
    CBT_CHECK(cbtStaminaStep(99.0f, 5.0f, 0) == 100.0f);
    // Reichweite: Uppercut ausser Reichweite trifft nicht, Jab schon
    {
        CbtStrike up = cbtResolveStrike(CBT_FIST, CBT_UPPER, 100.0f, CBT_Q_GOOD, 1.4f, 0, 0);
        CbtStrike jb = cbtResolveStrike(CBT_FIST, CBT_JAB, 100.0f, CBT_Q_GOOD, 1.4f, 0, 0);
        CBT_CHECK(up.whiff == 1 && jb.whiff == 0 && jb.dmg > 0.0f);
    }
    // Block reduziert, Parierfenster negiert + Konter, Brecheisen bricht Block
    {
        CbtStrike open = cbtResolveStrike(CBT_BAT, 0, 80.0f, CBT_Q_GOOD, 1.2f, 0, 0);
        CbtStrike guarded = cbtResolveStrike(CBT_BAT, 0, 80.0f, CBT_Q_GOOD, 1.2f, 1, 0);
        CbtStrike parried = cbtResolveStrike(CBT_FIST, CBT_CROSS, 80.0f, CBT_Q_GOOD, 1.2f, 1, 1);
        CbtStrike crow = cbtResolveStrike(CBT_CROWBAR, 0, 80.0f, CBT_Q_GOOD, 1.2f, 1, 0);
        CBT_CHECK(guarded.dmg < open.dmg * 0.5f);
        CBT_CHECK(parried.dmg == 0.0f && parried.parried == 1);
        CBT_CHECK(crow.guardBroken == 1 && crow.dmg > guarded.dmg);
    }
    // Messer: Schnitt staerker + mehr Blutung, Stich schneller
    {
        CbtStrike thrust = cbtResolveStrike(CBT_KNIFE, CBT_THRUST, 90.0f, CBT_Q_GOOD, 1.0f, 0, 0);
        CbtStrike slash = cbtResolveStrike(CBT_KNIFE, CBT_SLASH, 90.0f, CBT_Q_GOOD, 1.0f, 0, 0);
        CBT_CHECK(slash.dmg > thrust.dmg && slash.bleedAdd == 2 && thrust.bleedAdd == 1
               && thrust.cooldown < slash.cooldown);
        CBT_CHECK(cbtKnifeKindForTiming(0.2f) == CBT_SLASH
               && cbtKnifeKindForTiming(1.5f) == CBT_THRUST);
    }
    // Blutung stapelt bis 5, Schaden skaliert
    CBT_CHECK(cbtBleedAddStacks(4, 2) == 5 && cbtBleedAddStacks(0, 1) == 1);
    CBT_CHECK(cbtBleedDamagePerSec(3) > cbtBleedDamagePerSec(1)
           && cbtBleedSecondsForStacks(5) > cbtBleedSecondsForStacks(1));
    // Knoblauch Stink, Schocker Strom + Betaeubung + Ladung
    {
        CbtStrike gar = cbtResolveStrike(CBT_GARLIC, 0, 90.0f, CBT_Q_GOOD, 1.0f, 0, 0);
        CbtStrike tas = cbtResolveStrike(CBT_TASER, 0, 90.0f, CBT_Q_GOOD, 1.0f, 0, 0);
        CBT_CHECK(gar.hitKind == CBT_HIT_STINK && gar.push > 0.8f);
        CBT_CHECK(tas.hitKind == CBT_HIT_SPARK && tas.stunSec > 1.0f);
    }
    CBT_CHECK(cbtElectroStep(100, 0.0f, 1) == 75);
    CBT_CHECK(cbtElectroStep(10, 10.0f, 0) == 50);
    CBT_CHECK(cbtElectroStep(98, 10.0f, 0) == 100);
    // Laden: Kauf, zu teuer, schon im Besitz, Munition, Knoblauch kein Handel
    {
        unsigned int mask = 1u << CBT_FIST;
        CbtBuyResult buy = cbtShopTryBuy(mask, 100, 0, CBT_RING);
        CBT_CHECK(buy.ok == 1 && buy.geldAfter == 65
               && (buy.ownedAfter & (1u << CBT_RING)) != 0);
        CbtBuyResult poor = cbtShopTryBuy(mask, 10, 0, CBT_RING);
        CBT_CHECK(poor.ok == 0 && poor.reason == 1 && poor.geldAfter == 10);
        CbtBuyResult twice = cbtShopTryBuy(buy.ownedAfter, 100, 0, CBT_RING);
        CBT_CHECK(twice.ok == 0 && twice.reason == 2);
        unsigned int pmask = (1u << CBT_FIST) | (1u << CBT_PISTOL);
        CbtBuyResult ammo = cbtShopTryBuy(pmask, 50, 2, CBT_PISTOL);
        CBT_CHECK(ammo.ok == 1 && ammo.geldAfter == 38 && ammo.ammoAfter == 6);
        CbtBuyResult full = cbtShopTryBuy(pmask, 50, 6, CBT_PISTOL);
        CBT_CHECK(full.ok == 0 && full.reason == 2);
        CbtBuyResult noGarlic = cbtShopTryBuy(mask, 999, 0, CBT_GARLIC);
        CBT_CHECK(noGarlic.ok == 0 && noGarlic.reason == 3);
        CbtBuyResult pistol = cbtShopTryBuy(mask, 200, 0, CBT_PISTOL);
        CBT_CHECK(pistol.ok == 1 && pistol.ammoAfter == 6 && pistol.geldAfter == 80);
    }
    // Save-Klemmung: Ladung und Zaehler nie negativ/ueber Max
    {
        CbtSave sv; sv.ownedMask = 0xFFFFu; sv.elektroCharge = 250;
        sv.boxWins = -3; sv.boxLosses = 7; sv.buys = 2;
        cbtSaveClamp(&sv);
        CBT_CHECK(sv.elektroCharge == 100 && sv.boxWins == 0 && sv.boxLosses == 7
               && (sv.ownedMask & ~((1u << CBT_SLOT_COUNT) - 1u)) == 0);
    }
    // NPC-KI: deterministisch, erschopfter Gegner blockt/weicht nur
    CBT_CHECK(cbtNpcBoxAction(7, 0.9f, 1.0f) == cbtNpcBoxAction(7, 0.9f, 1.0f));
    CBT_CHECK(cbtNpcBoxAction(3, 0.1f, 1.0f) == CBT_ACT_BLOCK
           || cbtNpcBoxAction(3, 0.1f, 1.0f) == CBT_ACT_DODGE);
    CBT_CHECK(cbtNpcBoxAction(3, 0.9f, 5.0f) == CBT_ACT_IDLE);
    // Besitzmaske aus Flags (Slot 0 immer gesetzt ist Aufrufer-Sache)
    {
        int owned[CBT_SLOT_COUNT] = {1, 1, 0, 0, 0, 1, 0, 0};
        CBT_CHECK(cbtOwnedMaskOf(owned) == ((1u << 0) | (1u << 1) | (1u << 5)));
    }
    // Posen: Block schlaegt Schwung, Windup vor Treffer
    CBT_CHECK(cbtPoseForSlot(CBT_FIST, 0.9f, 1) == CBT_POSE_BLOCK
           && cbtPoseForSlot(CBT_KNIFE, 0.9f, 0) == CBT_POSE_WINDUP
           && cbtPoseForSlot(CBT_KNIFE, 0.2f, 0) == CBT_POSE_HIT);
#undef CBT_CHECK
    if (pass) *pass = p;
    if (fail) *fail = f;
}

#endif // GTA_COMBAT_EXPANSION_H
