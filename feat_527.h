#ifndef FEAT_527_H
#define FEAT_527_H
// 527: Ego-Umsehen und Lauftempo realistisch (Spur 527, gegen V31).
// Reine Logik + Zustand ohne Spiel-Globals; der Hauptcode liefert die
// Sticks (radiale Totzone 20 % in directPadPair), die Modi (Ego/3. Person,
// Sprint) und dt und wendet die Ergebnisse an.
//
// Befund V31 (play469_main.cpp + feat_518.h):
// - Umsehen linear ohne Kurve: Yaw 2,0 rad/s = 114,6 Grad/s (Ego und
//   3. Person gleich), Pitch 1,7 rad/s = 97,4 Grad/s, Pfeiltasten 1,9 rad/s.
// - Laufen: fest 3,4 m/s ohne Sprint (Stick-Betrag egal), Sprint L3 fest
//   5,9 m/s, Bunny-Kette bis x1,48. Anfahren und Stopp ohne Rampe (sofort).
// - FOV fest 62 Grad, Ego-Auge 1,62 m mit Wippen 0,025 m * swingAmp.
// - Gangphase an die Strecke gekoppelt (advance481), Schrittlänge aber
//   fest aus 359 mm + 65 mm * run gebildet (Sprint ~424 mm halbe Länge).
//
// Jetzt:
// - Blickraten getrennt: Ego Yaw 105 Grad/s, Pitch 70 Grad/s; 3. Person
//   Yaw 100 Grad/s, Pitch 70 Grad/s. Kurve mit weichem Anfang
//   (543 W3.1b: x*(0,35+0,65*|x|)), leichte Glättung der Rate
//   (14/s, ~55 ms Zeitkonstante, kein spürbarer Lag).
// - Tempo aus dem Stick-Betrag: halb = Gehen 1,5 m/s, voll = Joggen
//   3,0 m/s, L3 voll = Sprinten 6,0 m/s (Deckel 6,5). Trägheit als
//   exponentielle Annäherung: Anlauf tau 0,12 s (90 % in ~0,28 s),
//   Bremsen tau 0,09 s (90 % in ~0,21 s). Kein Sofortstopp, kein Rutschen.
// - Sprint-FOV hoechtens +5 Grad (62 -> 67), weich ein- und ausgeblendet.
#include <math.h>

static const float k527EgoYawRad = 1.8326f;       // 105 Grad/s bei Vollausschlag
static const float k527EgoPitchRad = 1.2217f;     // 70 Grad/s
static const float k527ThirdYawRad = 1.7453f;     // 100 Grad/s (3. Person)
static const float k527ThirdPitchRad = 1.2217f;   // 70 Grad/s (3. Person)
static const float k527JogTempo = 3.6f;           // m/s bei Vollausschlag ohne Sprint (halb = Gehen 1,8 m/s); 537: flotter
static const float k527SprintTempo = 6.5f;        // m/s bei Vollausschlag mit L3; 537: bis zum Deckel
static const float k527SprintMaxTempo = 6.5f;     // harter Deckel fuer jeden Tempoweg
static const float k527LookSmoothRate = 14.0f;    // 1/s, Blickraten-Glaettung
static const float k527AccelRate = 8.3333f;       // 1/s: tau 0,12 s, 90 % in 0,28 s
static const float k527BrakeRate = 11.1111f;      // 1/s: tau 0,09 s, 90 % in 0,21 s
static const float k527FovBase = 62.0f;           // wie setFOV beim Start
static const float k527FovSprint = 67.0f;         // +5 Grad beim Sprinten
static const float k527SideBackFactor = 0.80f;    // 527b: seitwaerts/rueckwaerts 80 %

typedef struct H527State {
    float vx, vy;       // Ist-Geschwindigkeit des Spielers (m/s, Welt)
    float yawRate;      // geglaettete Blick-Drehrate (rad/s, + = links)
    float pitchRate;    // geglaettete Blick-Neigerate (rad/s)
    float fov;          // gefuehrtes FOV in Grad (0 = noch nicht gesetzt)
    float lx, ly;       // letzte Spielerposition (Teleport-Erkennung)
    int init;           // lx/ly gueltig
} H527State;

static H527State g527; // ein TU (Hauptdatei), Null-Init

static void h527Reset(H527State *s) {
    if (!s) return;
    s->vx = 0.0f; s->vy = 0.0f;
    s->yawRate = 0.0f; s->pitchRate = 0.0f;
    s->fov = k527FovBase;
    s->lx = 0.0f; s->ly = 0.0f; s->init = 0;
}

// Ansprechkurve 543 W3.1b: weicher Anfang x*(0,35+0,65*|x|); halber Ausschlag 0,34 statt 0,25 (vorher Quadrat).
// Eingang ist der totzonen-bereinigte Stick (-1..1); 0,5 -> 0,34, 1 -> 1.
static float h527Curve(float x) {
    if (x > 1.0f) x = 1.0f;
    if (x < -1.0f) x = -1.0f;
    return x * (0.35f + 0.65f * fabsf(x)); // 543 W3.1b: 0,5 -> 0,34 (vorher x*|x| -> 0,25)
}

// Zeitfaktor 1-exp(-rate*dt), dt auf 0,05 s geklemmt (wie h518Damp,
// nur ohne die 1,0-Klemmung des Exponenten, damit die Raten oben exakt
// die angegebenen Zeitkonstanten ergeben).
static float h527Damp(float dt, float rate) {
    if (dt < 0.0f) dt = 0.0f;
    if (dt > 0.05f) dt = 0.05f;
    return 1.0f - expf(-rate * dt);
}

// Ein Wert naehert sich einem Ziel weich an (Blickraten, FOV).
static float h527SmoothRate(float cur, float target, float dt, float rate) {
    return cur + (target - cur) * h527Damp(dt, rate);
}

// Zieltempo aus Stick-Betrag (0..1) und Modus. cfgJog/cfgSprint kommen
// aus der CFG (lauf_tempo/sprint_tempo) mit den 527-Defaults 3,0/6,0;
// der Sprint wird auf 6,5 m/s gedeckelt.
static float h527TargetSpeed(float mag, int sprinting, float cfgJog,
                             float cfgSprint) {
    float tempo = sprinting ? cfgSprint : cfgJog;
    if (sprinting && tempo > k527SprintMaxTempo) tempo = k527SprintMaxTempo;
    if (tempo < 0.0f) tempo = 0.0f;
    if (mag < 0.0f) mag = 0.0f;
    if (mag > 1.0f) mag = 1.0f;
    return tempo * mag;
}

// 527b: Richtungsfaktor aus dem Vorwaertsanteil des Sticks. Rein
// vorwaerts (fwd/len = 1) = 1,0; rein seitwaerts oder rueckwaerts
// (fwd/len <= 0) = 0,80; diagonal vorwaerts steht zwischen beiden
// (45 Grad: 0,94). Staetig, keine Richtungsspruenge. Die Richtung
// selbst bleibt unveraendert, nur das Zieltempo wird gedrosselt.
static float h527DirFactor(float fwd, float strafe, float len) {
    (void)strafe;
    if (len < 0.0001f) return 1.0f;
    float fn = fwd / len;
    if (fn > 1.0f) fn = 1.0f;
    if (fn < -1.0f) fn = -1.0f;
    if (fn <= 0.0f) return k527SideBackFactor;
    return k527SideBackFactor + (1.0f - k527SideBackFactor) * fn;
}

// Ist-Geschwindigkeit einen Schritt zu (tx, ty) hin fuehren: beim
// Anfahren/Beschleunigen mit k527AccelRate, beim Abbremsen (Ziel langs
// oder null) mit k527BrakeRate. Unter 0,03 m/s im Stand exakt null.
static void h527VelStep(H527State *s, float tx, float ty, float dt,
                        int braking) {
    if (!s) return;
    float a = h527Damp(dt, braking ? k527BrakeRate : k527AccelRate);
    s->vx += (tx - s->vx) * a;
    s->vy += (ty - s->vy) * a;
    if (tx == 0.0f && ty == 0.0f) {
        float m2 = s->vx * s->vx + s->vy * s->vy;
        if (m2 < 0.0009f) { s->vx = 0.0f; s->vy = 0.0f; }
    }
}

#endif /* FEAT_527_H */
