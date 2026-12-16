#ifndef FEAT_518_H
#define FEAT_518_H
// 518a: Freie Schulterkamera (Spur H, Spielgefuehl wie Open World statt RPG).
// Reine Logik ohne Spiel-Globals: Zustand und Eingaben kommen als Parameter.
// Hauptcode-Anker: Include nach p486_font.h, computeCameraPos (3. Person),
// Stick-Block in updateGame, Laufschritt in updateGame.
// Vorher: rechter Stick drehte playerYaw selbst -- die Figur wirbelte beim
// blossen Umschauen mit, die Kamera sass immer starr hinter der Figur,
// Laufen ging nur relativ zur Figurenrichtung mit sofortigem Drehsprung.
// Jetzt (nur 3. Person; Ego und Bulli-Kamera unveraendert):
//  - eigener Kamera-Yaw, rechter Stick/die Pfeiltasten drehen nur die Kamera
//  - Laufen ist kamerarelativ, die Figur dreht weich zur Laufrichtung
//  - Zielen (aiming aus dem Vorjahr-Frame) dreht die Figur schnell zur Kamera
//  - Resync auf playerYaw bei Start, Teleport (>3 m) und Fahrzeugwechsel
#include <math.h>

static float h518Wrap(float a) {
    const float PI518 = 3.14159265f;
    const float TAU518 = 6.2831853f;
    while (a > PI518) a -= TAU518;
    while (a < -PI518) a += TAU518;
    return a;
}
// Zeitgedaempfter Faktor 1-exp(-rate*dt), dt auf einen Frame geklemmt.
static float h518Damp(float dt, float rate) {
    float x = dt * rate;
    if (x < 0.0f) x = 0.0f;
    if (x > 1.0f) x = 1.0f;
    return 1.0f - expf(-x);
}
// Kuerzesten Winkelweg zur Zielrichtung, weich (exp. Annaherung).
static float h518TurnToward(float cur, float tgt, float dt, float rate) {
    return h518Wrap(cur + h518Wrap(tgt - cur) * h518Damp(dt, rate));
}

typedef struct H518Cam {
    float yaw;        // freier Kamera-Yaw (nur 3. Person wirksam)
    float lastX;      // letzte bekannte Spielerposition (Teleport-Sprung)
    float lastY;
    int init;         // yaw/lastX/lastY gueltig
    int wasDriving;   // letzter Sync lief im Fahrzeug
} H518Cam;

static H518Cam g518Cam; // ein TU (Hauptdatei), Null-Init = init 0

static float h518CamYaw(float playerYawFallback) {
    return g518Cam.init ? g518Cam.yaw : playerYawFallback;
}

// Schulterversatz in Metern: Auge und Ziel um diesen Betrag nach rechts.
// Rechter Vektor zur Blickrichtung (cos yaw, sin yaw) ist (sin yaw, -cos yaw),
// wie die Laufrechnung im Hauptcode (forward (c,s), right (s,-c)).
static const float kH518Shoulder = 0.55f;

// Ein Sync je Frame aus updateGame. rightx = rechter Stick X (Vorzeichen wie
// im Hauptcode: playerYaw -= rightx*2*dt), keyYawRate = Pfeiltasten-Drehrate
// (+1.9 links, -1.9 rechts, 0 sonst). Schreibt den (ggf. gedrehten) Spieler-Yaw
// nach *outPlayerYaw und gibt den Kamera-Yaw zurueck.
static float h518SyncCam(H518Cam *c, float px, float py, float pyaw,
                         float rightx, float keyYawRate, float dt,
                         int thirdPerson, int driving, int aiming,
                         float *outPlayerYaw) {
    float outP = pyaw;
    if (!c || !outPlayerYaw) return pyaw;
    if (driving) { // Bulli-Kamera bleibt Sache des Hauptcodes (bulliLook)
        c->init = 1; c->wasDriving = 1; c->yaw = pyaw;
        c->lastX = px; c->lastY = py;
        *outPlayerYaw = h518Wrap(pyaw);
        return c->yaw;
    }
    if (!thirdPerson) { // Ego: wie bisher, Figur und Blick sind eins
        outP = h518Wrap(pyaw - rightx * 2.0f * dt + keyYawRate * dt);
        c->init = 1; c->wasDriving = 0; c->yaw = outP;
        c->lastX = px; c->lastY = py;
        *outPlayerYaw = outP;
        return c->yaw;
    }
    {
        float dx = px - c->lastX, dy = py - c->lastY;
        int jump = c->init && (dx * dx + dy * dy > 9.0f); // >3 m: Teleport/Laden
        if (!c->init || jump || c->wasDriving) {
            c->yaw = pyaw; // Resync: Kamera hinter die Figur
        } else {
            c->yaw = h518Wrap(c->yaw - rightx * 2.0f * dt + keyYawRate * dt);
            if (aiming) // Zielen: Figur richtet sich schnell zur Kamera
                outP = h518TurnToward(pyaw, c->yaw, dt, 18.0f);
        }
    }
    c->init = 1; c->wasDriving = 0; c->lastX = px; c->lastY = py;
    *outPlayerYaw = h518Wrap(outP);
    return c->yaw;
}

#endif /* FEAT_518_H */
