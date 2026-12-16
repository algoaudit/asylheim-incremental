// 518g1: Fahrkamera — weiches Nachziehen + freier Orbit (Spur H).
// Eingebunden nach p486_font.h. Reine Logik mit Parametern (keine
// globals ausser dem eigenen Zustand), damit der Hosttest sie pur
// pruefen kann. Aufruf je Fahr-Frame aus updateBulliDriving.

#include <math.h>

static float h518g1CamYaw518st = 0.0f; // geglaetteter Kamera-Yaw (Welt)
static float h518g1Orbit518st = 0.0f;  // persistenter Orbit-Versatz (rechter Stick)
static float h518g1NoStick518st = 0.0f; // s ohne Stick bei Fahrt (A3-Rueckfuehrung)
static int h518g1CamInit518st = 0;

static float h518g1Wrap518(float a) {
    while (a > 3.14159265f) a -= 6.28318531f;
    while (a < -3.14159265f) a += 6.28318531f;
    return a;
}

// lookIn: rechter Stick X (-1..1, Totzone schon angewendet).
// Orbit dreht mit gleicher Richtung wie das alte bulliLook
// (Rate 2,0 statt 1,8 rad/s). Er bleibt stehen, solange der Stick
// bewegt wird oder der Bus fast steht (|bulliSpeed| < 2). Faellt
// bei Fahrt (|speed| >= 2) 1,5 s kein Stick an, fuehrt er weich
// hinter das Fahrzeug zurueck (Daempfung 2/s, A3).
// Ziel-Yaw = Fahrzeug-Yaw + Orbit; Kamera folgt mit Daempfung
// (5/s), bei grossem Sprung (Teleport/Einsteigen) sofort.
static void h518g1Drive518(float dt, float lookIn, float bulliYaw, float bulliSpeed) {
    float sp = bulliSpeed < 0.0f ? -bulliSpeed : bulliSpeed;
    if (lookIn != 0.0f) {
        h518g1NoStick518st = 0.0f;
        h518g1Orbit518st = h518g1Wrap518(h518g1Orbit518st - lookIn * 2.0f * dt);
    } else if (sp < 2.0f) {
        h518g1NoStick518st = 0.0f; // fast Stand: Orbit haelt, Uhr zurueck
    } else {
        h518g1NoStick518st += dt;
        if (h518g1NoStick518st > 1.5f) {
            float k = dt * 2.0f;
            if (k > 1.0f) k = 1.0f;
            if (k < 0.0f) k = 0.0f;
            h518g1Orbit518st = h518g1Wrap518(h518g1Orbit518st + (0.0f - h518g1Orbit518st) * k);
        }
    }
    float target = bulliYaw + h518g1Orbit518st;
    if (!h518g1CamInit518st) {
        h518g1CamYaw518st = target;
        h518g1CamInit518st = 1;
        return;
    }
    float d = h518g1Wrap518(target - h518g1CamYaw518st);
    if (d > 2.6f || d < -2.6f) { // Teleport/Einsteigen: sofort (nie durch die Wand drehen)
        h518g1CamYaw518st = target;
        return;
    }
    float k = dt * 5.0f;
    if (k > 1.0f) k = 1.0f;
    if (k < 0.0f) k = 0.0f;
    h518g1CamYaw518st = h518g1Wrap518(h518g1CamYaw518st + d * k);
}

static float h518g1CamYaw518(float bulliYaw, float bulliLook) {
    return h518g1CamInit518st ? h518g1CamYaw518st : bulliYaw + bulliLook;
}

// Blickziel im Bulli-Zweig der Kamera: aus dem Kamera-Yaw (cyaw),
// nicht aus bulliYaw — sonst schaut die Kamera bei grossem Orbit
// am Bus vorbei (A1). Ziel knapp ueber dem Bus, in Kamerarichtung
// voraus. Wandprobe/Seitenversatz des Auges bleiben unberuehrt.
static void h518g1BusTarget518(float bulliX, float bulliY, float cyaw, float tgt[3]) {
    tgt[0] = bulliX + cosf(cyaw) * 3.0f;
    tgt[1] = bulliY + sinf(cyaw) * 3.0f;
    tgt[2] = 1.30f;
}

static void h518g1Reset518(void) {
    h518g1CamInit518st = 0;
    h518g1Orbit518st = 0.0f;
    h518g1CamYaw518st = 0.0f;
    h518g1NoStick518st = 0.0f;
}

// Leichter Hoehengewinn bei Tempo (Auge in computeCameraPos):
// 0 bei Stand, bis +1,5 m bei Spitze.
static float h518g1SpeedBoost518(float speed) {
    float a = speed < 0.0f ? -speed : speed;
    float b = a * 0.055f;
    if (b > 1.5f) b = 1.5f;
    return b;
}
