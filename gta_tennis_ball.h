// gta_tennis_ball.h - Tennisball als Wurfwaffe: reine Flug-/Posenlogik.
// Self-contained wie gta_combat_expansion.h (nur <cmath> ueber den
// Aufrufer). Alle Regeln sind reine Funktionen mit Wert-Parametern,
// der Boot-Selbsttest prueft sie deterministisch. Das Rendern
// (Mesh MESH_TENNIS_BALL, 68 mm ITF-Mass) und die Personenkollision
// bleiben im Aufrufer (main_ps2.cpp).
//
// Masse: echter Tennisball, Durchmesser 6,7 cm (Mesh 68 mm mit Naht-
// relief), Gewicht 57 g. Wurfgeschwindigkeit ~19-21 m/s (schneller
// Ueberkopf-Wurf), Schwerkraft 9,81 m/s^2, leichter Luftwiderstand,
// Spin: Topspin drueckt den Flug leicht ab + kickt beim Aufprall
// vorwaerts, Rueckdrall (Backspin) traegt leicht (Magnus).
// Treffer: Koerper 10 LP, Kopf 18 LP (stumpf, kein Blutstapel).
#ifndef GTA_TENNIS_BALL_H
#define GTA_TENNIS_BALL_H

static const float kTennisRadius = 0.034f;     // 34 mm (Ø 68 mm)
static const float kTennisDiameter = 0.068f;
static const float kTennisGravity = 9.81f;
static const float kTennisThrowSpeed = 19.0f;  // m/s, schneller Wurf
static const float kTennisAimSpeed = 21.0f;    // m/s beim Zielen (R1)
static const float kTennisRestitution = 0.55f; // Aufprall Boden
static const float kTennisDrag = 0.012f;       // je s (linear genahert)
static const float kTennisSpinTop = -26.0f;    // rad/s Topspin (Wurf)
static const float kTennisSpinBack = 14.0f;    // rad/s Backspin (Zielwurf)
static const float kTennisMaxBalls = 12.0f;
static const float kTennisPrice = 10.0f;       // EUR je Ball bei Willi

struct TennisProj {
    float x, y, z;        // Mittelpunkt
    float vx, vy, vz;
    float spin;           // rad/s um die Querachse (neg = Topspin)
    float ang;            // Rollwinkel fuer die Naht-Drehung
    int active;           // 1 = unterwegs oder liegend
    int resting;          // 1 = liegt am Boden, aufnehmbar
    int hitDone;          // 1 = Treffer schon abgerechnet
    int bounces;
};

static float tennisClamp01(float v) { return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v); }
static float tennisSmooth(float v) { float t = tennisClamp01(v); return t * t * (3.0f - 2.0f * t); }

// Wurfrichtung aus Spieler-Yaw + Blickneigung (wie der Zielkegel).
static void tennisThrowVelocity(float yaw, float pitch, float speed,
                                float *ox, float *oy, float *oz) {
    float cp = cosf(pitch);
    *ox = cosf(yaw) * cp * speed;
    *oy = sinf(yaw) * cp * speed;
    *oz = sinf(pitch) * speed;
}

// Spin-Magnus: Topspin (spin<0) drueckt die Bahn ab, Backspin hebt sie
// leicht an. Rueckgabe Beschleunigung zusaetzlich zur Schwerkraft.
static float tennisMagnusZ(float spin, float horizSpeed) {
    return spin * horizSpeed * 0.004f; // -26*19*0.004 ~ -2.0 m/s^2 Topspin
}

// Ein Flugschritt ohne Waende/Personen (die macht der Aufrufer):
// Schwerkraft + Magnus + Widerstand, Bodenaufprall mit Spin-Kick.
static void tennisStepFlight(TennisProj *p, float dt) {
    if (!p || !p->active || p->resting) return;
    if (dt <= 0.0f) return;
    float hs = sqrtf(p->vx * p->vx + p->vy * p->vy);
    float dragK = 1.0f - kTennisDrag * dt;
    if (dragK < 0.0f) dragK = 0.0f;
    p->vx *= dragK; p->vy *= dragK; p->vz *= dragK;
    p->vz += (-kTennisGravity + tennisMagnusZ(p->spin, hs)) * dt;
    p->x += p->vx * dt;
    p->y += p->vy * dt;
    p->z += p->vz * dt;
    p->ang += p->spin * dt; // Naht-Rotation (Topspin rollt vorwaerts)
    if (p->z < kTennisRadius) {
        p->z = kTennisRadius;
        if (p->vz < -0.9f) {
            p->vz = -p->vz * kTennisRestitution;
            // Tangentialer Reibungsverlust + Spin-Kick: Topspin
            // (spin<0) schiebt den Ball beim Aufsetzen vorwaerts.
            float kick = -p->spin * 0.055f; // Topspin -26 -> +1.43 m/s
            if (hs > 0.001f) {
                float sp = kick / hs;
                p->vx = p->vx * 0.82f + p->vx * sp * 0.35f;
                p->vy = p->vy * 0.82f + p->vy * sp * 0.35f;
            }
            p->spin *= 0.55f;
            p->bounces++;
        } else {
            p->vz = 0.0f;
            p->vx *= 0.72f; p->vy *= 0.72f;
            p->spin *= 0.6f;
            if (sqrtf(p->vx * p->vx + p->vy * p->vy) < 0.35f) {
                p->vx = 0.0f; p->vy = 0.0f; p->resting = 1;
            }
        }
    }
}

// Treffer-Schaden: stumpf, Kopf deutlich mehr (Abwurf-Reaktion).
static float tennisHitDamage(float speed, int headshot) {
    float d = speed * 0.62f;              // 19 m/s -> ~11.8 LP
    if (headshot) d *= 1.55f;             // Kopf -> ~18 LP
    if (d < 3.0f) d = 3.0f;
    if (d > 26.0f) d = 26.0f;
    return d;
}

// ---- Impact-Reaktion (Trefferpose der getroffenen Person) ----------
// Betaeubungsdauer des Abwurfs: Koerper 0,8 s, Kopf 1,6 s (der
// Aufrufer setzt dieselben Werte in stunT; die Pose laeuft exakt
// ueber diese Dauer und klingt im letzten Drittel aus).
static const float kTennisStunBodySec = 0.8f;
static const float kTennisStunHeadSec = 1.6f;
static float tennisStunSec(int head) {
    return head ? kTennisStunHeadSec : kTennisStunBodySec;
}

// Reine Posenwerte fuer poseFigure: amt = Gesamtstaerke (Kopf 1,0,
// Koerper 0,58), headBend = Kopfnicken vorwaerts (rad, relativ zum
// Torso), torsoBend = Torso-Knicken rueckwaerts (rad, vom Ball weg),
// armHead/armBody = Arme zum Kopf bzw. an den Koerper (0..1: Winkel-
// und Weganteile), dip = Absinken des Koerperschwerpunkts (m).
struct TennisImpactPose {
    float amt;
    float headBend;
    float torsoBend;
    float armHead;
    float armBody;
    float dip;
};
static TennisImpactPose tennisImpactPose(float ageSec, int head, float durSec) {
    TennisImpactPose r; r.amt = 0.0f; r.headBend = 0.0f; r.torsoBend = 0.0f;
    r.armHead = 0.0f; r.armBody = 0.0f; r.dip = 0.0f;
    if (durSec <= 0.05f || ageSec <= 0.0f || ageSec >= durSec) return r;
    float attack = tennisSmooth(ageSec / 0.09f);              // schneller Snap
    float rel0 = durSec * 0.62f;
    float fade = 1.0f - tennisSmooth((ageSec - rel0) / (durSec - rel0));
    float env = attack * fade;
    float peak = head ? 1.0f : 0.58f;
    r.amt = env * peak;
    r.headBend = r.amt * (head ? 0.85f : 0.38f);   // Kopf: starkes Nicken
    r.torsoBend = r.amt * (head ? 0.48f : 0.62f);  // Koerper: Torso knickt weg
    r.armHead = head ? r.amt : r.amt * 0.25f;      // Haende zum Kopf
    r.armBody = head ? r.amt * 0.35f : r.amt;      // Haende an den Koerper
    r.dip = r.amt * 0.10f;
    return r;
}

// ---- Treffer-Voice: Clip-Auswahl (Bank ab 73, siehe gen_voicebank) --
// Gruppen je 4: [maennlich Koerper, weiblich Koerper, maennlich Kopf,
// weiblich Kopf]; Bewohner 73..76, Beamte (Polizei/Security/Steuer)
// 77..80. Variante 1 liefert fuer vier Kombinationen die Ersatz-
// zeilen 81..84, sonst die Primarzeile.
static const int kTennisVoiceFirst = 73;
static const int kTennisVoiceCount = 12;
// 529c3/W8: ohne Aufrufer im Hauptprogramm - die Voice-Bank endet bei 72,
// Clips 73..84 existieren nicht; die Auswahl unten nutzt nur der Selbsttest.
static int tennisVoiceClip(int head, int official, int female, int variant) {
    int idx = (official ? 77 : 73) + (female ? 1 : 0) + (head ? 2 : 0);
    if (variant == 1) {
        if (!official && !female && !head) return 81;
        if (!official && female && head) return 82;
        if (official && !female && head) return 83;
        if (official && female && !head) return 84;
    }
    return idx;
}

// ---- Wurfpose (geteilt Ego-Viewmodel + Aussenansicht) --------------
// Phasen: 0..WINDUP Ausholen (Arm zurueck-hoch), Release bei WINDUP,
// danach FOLLOW (Arm vor-den-Koerper, Oberkoerper dreht mit).
struct TennisPose {
    float back;    // 0..1 Aushol-Stellung (Hand zurueck/hoch)
    float follow;  // 0..1 Nachlauf (Hand vor/abwaerts, Drehung)
    float twist;   // Koerperdrehung (rad, + = in den Wurf hinein)
};
static const float kTennisWindupSec = 0.24f;
static const float kTennisFollowSec = 0.42f;
static TennisPose tennisThrowPose(float t) {
    TennisPose r; r.back = 0.0f; r.follow = 0.0f; r.twist = 0.0f;
    if (t < 0.0f) return r;
    if (t < kTennisWindupSec) {
        r.back = tennisSmooth(t / kTennisWindupSec);
        r.twist = -0.30f * r.back;       // Oberkoerper gegenrotiert
    } else {
        float f = (t - kTennisWindupSec) / kTennisFollowSec;
        r.follow = tennisSmooth(f);
        r.twist = -0.30f + 0.65f * r.follow; // Drehung in den Wurf
        if (f >= 1.0f) { r.twist = 0.35f * (1.0f - tennisSmooth((f - 1.0f))); }
    }
    return r;
}
static int tennisThrowReleased(float tPrev, float tNow) {
    return (tPrev < kTennisWindupSec && tNow >= kTennisWindupSec) ? 1 : 0;
}
static float tennisBallCountClamp(float n) {
    if (n < 0.0f) return 0.0f;
    if (n > kTennisMaxBalls) return kTennisMaxBalls;
    return n;
}

// ---- Selbsttest ------------------------------------------------------
static void tennisRunChecks(int *pass, int *fail) {
    int p = 0, fn = 0;
#define TENNIS_CHECK(cond) do { if (cond) { p++; } else { fn++; } } while (0)
    // Echte Masse
    TENNIS_CHECK(kTennisRadius > 0.032f && kTennisRadius < 0.036f
              && kTennisDiameter > 0.064f && kTennisDiameter < 0.070f);
    // Wurfrichtung: flach ostwaerts, dann angehoben
    {
        float vx, vy, vz;
        tennisThrowVelocity(0.0f, 0.0f, 19.0f, &vx, &vy, &vz);
        TENNIS_CHECK(vx > 18.9f && vy > -0.01f && vy < 0.01f && vz > -0.01f && vz < 0.01f);
        tennisThrowVelocity(0.0f, 0.5f, 19.0f, &vx, &vy, &vz);
        float sp = sqrtf(vx * vx + vy * vy + vz * vz);
        TENNIS_CHECK(sp > 18.9f && sp < 19.1f && vz > 4.0f);
    }
    // Flug: Schwerkraft zieht nach 0,5 s um ~4,9 m/s ab (Magnus klein)
    {
        TennisProj pr; pr.x = 0; pr.y = 0; pr.z = 10.0f;
        pr.vx = 19.0f; pr.vy = 0; pr.vz = 0; pr.spin = 0.0f; pr.ang = 0;
        pr.active = 1; pr.resting = 0; pr.hitDone = 0; pr.bounces = 0;
        for (int i = 0; i < 50; i++) tennisStepFlight(&pr, 0.01f);
        TENNIS_CHECK(pr.vz < -4.4f && pr.vz > -5.0f && pr.x > 8.0f && pr.z < 9.0f);
    }
    // Magnus: Topspin drueckt ab, Backspin hebt
    TENNIS_CHECK(tennisMagnusZ(kTennisSpinTop, 19.0f) < -1.2f
              && tennisMagnusZ(kTennisSpinBack, 19.0f) > 0.6f);
    // Bodenaufprall: Richtungswechsel gedaempft, Topspin-Kick vorwaerts
    {
        TennisProj pr; pr.x = 0; pr.y = 0; pr.z = 0.05f;
        pr.vx = 10.0f; pr.vy = 0; pr.vz = -6.0f; pr.spin = kTennisSpinTop; pr.ang = 0;
        pr.active = 1; pr.resting = 0; pr.hitDone = 0; pr.bounces = 0;
        tennisStepFlight(&pr, 0.01f);
        TENNIS_CHECK(pr.bounces == 1 && pr.vz > 2.5f && pr.vx > 8.0f);
    }
    // Liegenbleiben bei langsamer Fahrt am Boden
    {
        TennisProj pr; pr.x = 0; pr.y = 0; pr.z = kTennisRadius;
        pr.vx = 0.2f; pr.vy = 0; pr.vz = -0.2f; pr.spin = 0; pr.ang = 0;
        pr.active = 1; pr.resting = 0; pr.hitDone = 0; pr.bounces = 0;
        for (int i = 0; i < 40; i++) tennisStepFlight(&pr, 0.02f);
        TENNIS_CHECK(pr.resting == 1 && pr.z <= kTennisRadius + 0.001f);
    }
    // Schaden: Koerper < Kopf, gedeckelt
    TENNIS_CHECK(tennisHitDamage(19.0f, 0) > 9.0f && tennisHitDamage(19.0f, 0) < 14.0f
              && tennisHitDamage(19.0f, 1) > tennisHitDamage(19.0f, 0) * 1.4f
              && tennisHitDamage(60.0f, 1) <= 26.0f);
    // Pose: Ausholen zuerst, Release bei Windup-Ende, Nachlauf danach
    {
        TennisPose a = tennisThrowPose(0.0f);
        TennisPose b = tennisThrowPose(kTennisWindupSec * 0.5f);
        TennisPose c = tennisThrowPose(kTennisWindupSec + 0.05f);
        TennisPose d = tennisThrowPose(kTennisWindupSec + kTennisFollowSec + 0.1f);
        TENNIS_CHECK(a.back == 0.0f && a.follow == 0.0f);
        TENNIS_CHECK(b.back > 0.3f && b.back < 0.7f && b.follow == 0.0f && b.twist < 0.0f);
        TENNIS_CHECK(c.back == 0.0f && c.follow > 0.0f && c.twist > -0.3f);
        TENNIS_CHECK(d.follow > 0.9f);
        TENNIS_CHECK(tennisThrowReleased(0.20f, 0.26f) == 1
                  && tennisThrowReleased(0.26f, 0.30f) == 0
                  && tennisThrowReleased(0.10f, 0.20f) == 0);
    }
    // Impact: Dauer 0,8/1,6 s, Kopf staerker als Koerper, Enden bei 0
    TENNIS_CHECK(tennisStunSec(0) == 0.8f && tennisStunSec(1) == 1.6f);
    {
        TennisImpactPose z = tennisImpactPose(0.0f, 1, 1.6f);
        TennisImpactPose e = tennisImpactPose(1.6f, 1, 1.6f);
        TennisImpactPose n = tennisImpactPose(-0.1f, 0, 0.8f);
        TENNIS_CHECK(z.amt == 0.0f && e.amt == 0.0f && n.amt == 0.0f && e.dip == 0.0f);
        TennisImpactPose hp = tennisImpactPose(0.15f, 1, 1.6f);
        TennisImpactPose bp = tennisImpactPose(0.15f, 0, 0.8f);
        TENNIS_CHECK(hp.amt > 0.8f && bp.amt > 0.45f && bp.amt < 0.65f
                  && hp.amt > bp.amt * 1.4f);
        // Kopf: Kopfnicken + Haende zum Kopf dominieren
        TENNIS_CHECK(hp.headBend > hp.torsoBend && hp.armHead > hp.armBody
                  && hp.armHead > 0.7f && hp.dip > 0.07f);
        // Koerper: Torso knickt weg + Haende an den Koerper dominieren
        TENNIS_CHECK(bp.torsoBend > bp.headBend && bp.armBody > bp.armHead * 2.0f);
        // Ausklingen im letzten Drittel, Kopf haelt laenger als Koerper
        TennisImpactPose late = tennisImpactPose(1.36f, 1, 1.6f);
        TENNIS_CHECK(late.amt > 0.1f && late.amt < hp.amt * 0.6f);
        TENNIS_CHECK(tennisImpactPose(0.9f, 0, 0.8f).amt == 0.0f
                  && tennisImpactPose(0.9f, 1, 1.6f).amt > 0.3f);
    }
    // Voice-Auswahl: 73..84, Beamte != Bewohner, Kopf != Koerper,
    // weiblich != maennlich, Variante 1 erreicht 81..84
    TENNIS_CHECK(kTennisVoiceFirst == 73 && kTennisVoiceCount == 12);
    {
        int seen[85]; for (int i = 0; i < 85; i++) seen[i] = 0;
        int okRange = 1;
        for (int hd = 0; hd < 2; hd++) for (int of = 0; of < 2; of++)
            for (int fe = 0; fe < 2; fe++) for (int va = 0; va < 2; va++) {
                int c = tennisVoiceClip(hd, of, fe, va);
                if (c < 73 || c > 84) okRange = 0; else seen[c] = 1;
            }
        int allSeen = 1;
        for (int c = 73; c <= 84; c++) if (!seen[c]) allSeen = 0;
        TENNIS_CHECK(okRange && allSeen);
        TENNIS_CHECK(tennisVoiceClip(0, 0, 0, 0) == 73
                  && tennisVoiceClip(1, 0, 1, 0) == 76
                  && tennisVoiceClip(0, 1, 0, 0) == 77
                  && tennisVoiceClip(1, 1, 1, 0) == 80
                  && tennisVoiceClip(0, 0, 0, 1) == 81
                  && tennisVoiceClip(1, 0, 1, 1) == 82
                  && tennisVoiceClip(1, 1, 0, 1) == 83
                  && tennisVoiceClip(0, 1, 1, 1) == 84
                  && tennisVoiceClip(0, 0, 0, 0) != tennisVoiceClip(0, 1, 0, 0));
    }
    // Ballvorrat geklemmt
    TENNIS_CHECK(tennisBallCountClamp(-3.0f) == 0.0f
              && tennisBallCountClamp(99.0f) == kTennisMaxBalls
              && tennisBallCountClamp(4.0f) == 4.0f);
#undef TENNIS_CHECK
    if (pass) *pass = p;
    if (fail) *fail = fn;
}

#endif // GTA_TENNIS_BALL_H
