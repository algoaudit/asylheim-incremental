// Heim-Bulli Fahrgefuehl (rein rechnerisch, ohne Szene-Zugriff):
// gedampfte Federung fuer Wagen-Neigen in Laengs- und Querrichtung,
// geschwindigkeitsabhaengige Lenkempfindlichkeit, Virtual-Gang
// (R/N/1/2/3/4), Abend-/Regen-Scheinwerfer und Bremslicht-Zustand
// sowie das kompakte HUD-Format. Alle Werte je Bild aus wenigen
// Floats; Geometrie (Scheinwerfer-Kegel, Bremslicht) bleibt bei den
// Boxen des Aufrufers. C++98, keine STL.
#ifndef ASYLHEIM_GTA_BULLI_FEEL_H
#define ASYLHEIM_GTA_BULLI_FEEL_H

#include <cmath>
#include <cstdio>

namespace GtaBulliFeel {

struct BulliFeelState {
    float roll;      // gefedertes Querneigen (rad), positiv = eine Seite tief
    float rollVel;
    float pitch;     // gefederte Laengsneigung (rad), positiv = Nase hoch
    float pitchVel;
    float rollOut;   // Ausgabe inkl. Leerlauf-Vibration
    float pitchOut;
    float time;      // Sekunden seit Zustandserstellung (Vibration)
    float speedAbs;  // Betrag der zuletzt gemeldeten Geschwindigkeit
    float steerSens; // 1.0 bei Stillstand, 0.5 bei Hoechsttempo
    float camEyeKick; // Kamera-Aufsatz aus Pitch (Augenhoehe)
    float camTgtKick; // Kamera-Aufsatz aus Pitch (Zielhoehe)
    int gear;        // -1 = R, 0 = N, 1..4 = Vorwaertsgang
    int engineOn;    // Motor laeuft (Leerlauf-Vibration aktiv)
    int headlightsOn; // Abend/Nacht oder Regen
    int brakeGlow;   // Brems- oder Rueckwaertslicht an
};

inline float bulliFeelClampf(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

// Grenzen der Federungs-Neigung (rad): weit unter Kippen, spuerbar
// im Bild, und als harte Klammer fuer jeden Eingang.
inline float bulliFeelRollMax() { return 0.085f; }
inline float bulliFeelPitchMax() { return 0.065f; }

// Lenkempfindlichkeit: am Stand voll (enge Gassen), bei Tempo halb.
inline float bulliFeelSteerSensitivity(float speedAbs) {
    float s = speedAbs < 0.0f ? -speedAbs : speedAbs;
    float t = bulliFeelClampf(s / 12.0f, 0.0f, 1.0f); // 351-tempo: Nenner ans neue Bulli-Tempo (vorher 14,0)
    return 1.0f - 0.5f * t;
}

inline int bulliFeelHeadlightsOn(float dayHour, int weatherState) {
    if (dayHour >= 17.5f || dayHour < 6.5f) return 1;
    if (weatherState == 2) return 1;
    return 0;
}

inline int bulliFeelBrakeGlow(float brake, float speed) {
    if (brake > 0.05f) return 1;
    if (speed < -0.05f) return 1;
    return 0;
}

inline int bulliFeelKmh(float speed) {
    float s = speed < 0.0f ? -speed : speed;
    return (int)(s * 3.6f + 0.5f);
}

inline const char *bulliFeelGearName(int gear) {
    static const char *const kNames[6] = {"R", "N", "1", "2", "3", "4"};
    int idx = gear + 1;
    if (idx < 0) idx = 0;
    if (idx > 5) idx = 5;
    return kNames[idx];
}

inline void bulliFeelReset(BulliFeelState *s) {
    if (s == NULL) return;
    s->roll = 0.0f;
    s->rollVel = 0.0f;
    s->pitch = 0.0f;
    s->pitchVel = 0.0f;
    s->rollOut = 0.0f;
    s->pitchOut = 0.0f;
    s->time = 0.0f;
    s->speedAbs = 0.0f;
    s->steerSens = 1.0f;
    s->camEyeKick = 0.0f;
    s->camTgtKick = 0.0f;
    s->gear = 0;
    s->engineOn = 0;
    s->headlightsOn = 0;
    s->brakeGlow = 0;
}

// Virtual-Gang aus Geschwindigkeit und Gas, mit Hysterese gegen
// Flackern an den Schaltpunkten (Baender in m/s, Bulli max. ~14,8 mit Motorstufe 3, 351-tempo).
inline int bulliFeelGearUpdate(int gear, float speed, float throttle) {
    if (speed < -0.35f) return -1;
    float s = speed < 0.0f ? -speed : speed;
    if (s < 0.35f && throttle < 0.5f) return 0;
    if (gear < 1) return 1;
    if (gear == 1 && s > 5.2f) return 2;
    if (gear == 2 && s > 9.6f) return 3;
    if (gear == 3 && s > 12.6f) return 4;
    if (gear == 4 && s < 11.6f) return 3;
    if (gear == 3 && s < 8.6f) return 2;
    if (gear == 2 && s < 4.2f) return 1;
    return gear;
}

inline float bulliFeelSpringStep(float x, float vel, float target,
                                 float stiff, float damp, float dt,
                                 float limit, float *velOut) {
    float acc = stiff * (target - x) - damp * vel;
    vel += acc * dt;
    float vmax = 2.5f;
    vel = bulliFeelClampf(vel, -vmax, vmax);
    x += vel * dt;
    x = bulliFeelClampf(x, -limit, limit);
    *velOut = vel;
    return x;
}

// Zustand je Bild fortschreiben. steer: geglaettete Lenkung -1..1;
// speed: vorwaerts positiv (m/s); throttle/brake: 0..1; dayHour:
// Spielstunde 0..24; weatherState: 2 = Regen.
inline void bulliFeelUpdate(BulliFeelState *s, float dt, float steer,
                            float speed, float throttle, float brake,
                            int engineOn, float dayHour,
                            int weatherState) {
    if (s == NULL) return;
    dt = bulliFeelClampf(dt, 0.0f, 0.05f);
    steer = bulliFeelClampf(steer, -1.0f, 1.0f);
    throttle = bulliFeelClampf(throttle, 0.0f, 1.0f);
    brake = bulliFeelClampf(brake, 0.0f, 1.0f);
    s->time += dt;
    s->engineOn = engineOn ? 1 : 0;
    s->speedAbs = speed < 0.0f ? -speed : speed;
    s->steerSens = bulliFeelSteerSensitivity(s->speedAbs);
    s->headlightsOn = bulliFeelHeadlightsOn(dayHour, weatherState);
    s->brakeGlow = bulliFeelBrakeGlow(brake, speed);
    s->gear = bulliFeelGearUpdate(s->gear, speed, throttle);

    float rollTarget = 0.0f;
    float pitchTarget = 0.0f;
    if (s->engineOn) {
        // Querkraft aus Lenken mal Fahrt: bulliSteer * speed.
        rollTarget = bulliFeelClampf(steer * speed * 0.0075f,
                                     -bulliFeelRollMax(),
                                     bulliFeelRollMax());
        // Bremsen: Nase runter (Dive); Gas: Heck drueckt, Nase hoch.
        pitchTarget = throttle * 0.030f - brake * 0.050f;
        pitchTarget = bulliFeelClampf(pitchTarget,
                                      -bulliFeelPitchMax(),
                                      bulliFeelPitchMax());
    }
    s->roll = bulliFeelSpringStep(s->roll, s->rollVel, rollTarget,
                                  110.0f, 16.0f, dt,
                                  bulliFeelRollMax() * 1.3f,
                                  &s->rollVel);
    s->pitch = bulliFeelSpringStep(s->pitch, s->pitchVel, pitchTarget,
                                   85.0f, 13.0f, dt,
                                   bulliFeelPitchMax() * 1.3f,
                                   &s->pitchVel);

    s->rollOut = s->roll;
    s->pitchOut = s->pitch;
    if (s->engineOn && s->speedAbs < 0.4f) {
        // Leerlauf-Vibration: zwei schnelle Sinustoene, fest begrenzt.
        float vib = sinf(s->time * 43.0f) * 0.0016f
                  + sinf(s->time * 29.0f) * 0.0011f;
        s->pitchOut += vib;
        s->rollOut += vib * 0.5f;
    }
    s->pitchOut = bulliFeelClampf(s->pitchOut, -bulliFeelPitchMax() * 1.4f,
                                  bulliFeelPitchMax() * 1.4f);
    s->rollOut = bulliFeelClampf(s->rollOut, -bulliFeelRollMax() * 1.4f,
                                 bulliFeelRollMax() * 1.4f);
    s->camEyeKick = -s->pitchOut * 1.4f;
    s->camTgtKick = s->pitchOut * 2.2f;
}

// HUD-Zeile: "BULLI 38 KMH [G3] TANK 82%".
inline void bulliFeelFormatHud(char *buf, int bufSize, float speed,
                               float tankPct, int gear) {
    if (buf == NULL || bufSize < 8) return;
    int tank = (int)(bulliFeelClampf(tankPct, 0.0f, 100.0f) + 0.5f);
    snprintf(buf, (size_t)bufSize, "BULLI %d KMH [G%s] TANK %d%%",
             bulliFeelKmh(speed), bulliFeelGearName(gear), tank);
}

} // namespace GtaBulliFeel

#endif // ASYLHEIM_GTA_BULLI_FEEL_H
