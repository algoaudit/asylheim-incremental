// 518g2: Fussgaenger-Reaktionen (Spur H).
// Eingebunden nach p486_font.h. Reine Logik mit Zustand je NPC
// (28 Plaetze = kMaxNpcs in der Hauptdatei; die Hauptdatei
// bindet das per Typedef-Check an kMaxNpcs — bei Aenderung dort
// hier synchron halten, der Index-Guard macht kleineres
// kMaxNpcs crash-sicher). Hosttest prueft die Logik pur.
// Aufruf je NPC-Schritt in der Figuren-Schleife, nachdem
// Ziel/Verfolgung/Gegner-Zustand feststehen: der Aufrufer
// entscheidet per canDodge, ob der NPC ausweichen darf
// (Kampf-/Flucht-Reaktionen, Verfolgung, Bout, Demenz, Tanz
// und Weste gewinnen immer). Rueckkehr laeuft ueber das
// normale Ziel-Lerp der Hauptdatei — kein Sprung.
//
// Umfang: nur Stations-NPCs aus npcs[28]. Strassen-Walker und
// die 494-Fussagenten (eigener Direktor) bleiben unveraendert.

#include <math.h>

static float h518g2DodgeX518[28];
static float h518g2DodgeY518[28];
static float h518g2DodgeT518[28]; // Rest-Haltezeit der Ausweichposition
static float h518g2ExitT518[28];  // Restzeit der Yaw-Ausblend-Daempfung

static float h518g2Wrap518(float a) {
    while (a > 3.14159265f) a -= 6.28318531f;
    while (a < -3.14159265f) a += 6.28318531f;
    return a;
}

static void h518g2Reset518(void) {
    for (int i = 0; i < 28; i++) {
        h518g2DodgeX518[i] = 0.0f;
        h518g2DodgeY518[i] = 0.0f;
        h518g2DodgeT518[i] = 0.0f;
        h518g2ExitT518[i] = 0.0f;
    }
}

static int h518g2DodgeActive518(int i) {
    return (i >= 0 && i < 28 && h518g2DodgeT518[i] > 0.0f) ? 1 : 0;
}

// 1, solange die Yaw-Rueckfuehrung nach Ablauf noch daempft.
static int h518g2YawFade518(int i) {
    return (i >= 0 && i < 28 && h518g2ExitT518[i] > 0.0f) ? 1 : 0;
}

// Ausweichen abbrechen (Anker unpassierbar): kein Blick-Override,
// kein Fade — der Arten-Yaw im Aufrufer bleibt alleiniger Massstab.
static void h518g2Cancel518(int i) {
    if (i < 0 || i >= 28) return;
    h518g2DodgeT518[i] = 0.0f;
    h518g2ExitT518[i] = 0.0f;
}

// Blick einen Schritt Richtung Ziel drehen, kuerzester Bogen,
// hoechstens 6 rad/s * dt (bei 1/30 s: 0,2 rad = 11,5 Grad,
// nie ein Sprung — Gegenprobe im Hosttest). Rein dt-basiert,
// funktioniert mit 528-Festschritten wie mit Staffel-dt.
static float h518g2YawStep518(float cur, float target, float dt) {
    float maxStep = 6.0f * dt;
    if (maxStep < 0.0f) maxStep = 0.0f;
    float d = h518g2Wrap518(target - cur);
    if (d > maxStep) d = maxStep;
    else if (d < -maxStep) d = -maxStep;
    return h518g2Wrap518(cur + d);
}

// Korridor-Pruefung: Faht der Bulli (driving, Tempo >= 3 m/s) in
// Bewegungsrichtung auf den Fussgaenger zu (bis 8 m voraus,
// ±2,2 m seitlich), setzt er einmalig einen Ausweich-Anker
// 1,6 m zur Seite (fort von der Fahrspur) + 0,4 m voraus und
// haelt ihn 0,9 s (Auffrischung, solange der Korridor haelt).
// Liefert 1 und schreibt das Ziel; sonst 0 (normales Ziel).
static int h518g2Dodge518(float dt, int i, float px, float py,
                          int driving, float vx, float vy, float vyaw,
                          float vspd, int canDodge, float *tx, float *ty) {
    if (i < 0 || i >= 28) return 0;
    if (h518g2DodgeT518[i] <= 0.0f && h518g2ExitT518[i] > 0.0f) {
        h518g2ExitT518[i] -= dt;
        if (h518g2ExitT518[i] < 0.0f) h518g2ExitT518[i] = 0.0f;
    }
    if (!canDodge) {
        if (h518g2DodgeT518[i] > 0.0f) h518g2ExitT518[i] = 1.0f;
        h518g2DodgeT518[i] = 0.0f;
        return 0;
    }
    float sp = vspd < 0.0f ? -vspd : vspd;
    int threat = 0;
    if (driving && sp >= 3.0f) {
        float fx = cosf(vyaw), fy = sinf(vyaw);
        float sgn = vspd >= 0.0f ? 1.0f : -1.0f;
        float mx = fx * sgn, my = fy * sgn; // Bewegungsrichtung
        float rx = px - vx, ry = py - vy;
        float ahead = rx * mx + ry * my;
        float lat = rx * (-fy) + ry * fx; // links der Heading-Achse
        if (ahead > -1.0f && ahead < 8.0f && lat > -2.2f && lat < 2.2f) {
            threat = 1;
            if (h518g2DodgeT518[i] <= 0.0f) {
                float side = lat >= 0.0f ? 1.0f : -1.0f;
                h518g2DodgeX518[i] = px + (-fy * side) * 1.6f + mx * 0.4f;
                h518g2DodgeY518[i] = py + (fx * side) * 1.6f + my * 0.4f;
            }
        }
    }
    if (threat) {
        h518g2DodgeT518[i] = 0.9f;
        h518g2ExitT518[i] = 0.0f;
    } else if (h518g2DodgeT518[i] > 0.0f) {
        h518g2DodgeT518[i] -= dt;
        if (h518g2DodgeT518[i] <= 0.0f) {
            h518g2DodgeT518[i] = 0.0f;
            h518g2ExitT518[i] = 1.0f;
            return 0;
        }
    }
    if (h518g2DodgeT518[i] > 0.0f) {
        *tx = h518g2DodgeX518[i];
        *ty = h518g2DodgeY518[i];
        return 1;
    }
    return 0;
}
