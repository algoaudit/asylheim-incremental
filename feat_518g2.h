// 518g2: Fussgaenger-Reaktionen (Spur H).
// Eingebunden nach p486_font.h. Reine Logik mit Zustand je NPC
// (28 Plaetze wie kMaxNpcs in der Hauptdatei), damit der Hosttest
// sie pur pruefen kann. Aufruf je NPC-Schritt in der Figuren-
// Schleife, nachdem Ziel/Verfolgung/Gegner-Zustand feststehen:
// der Aufrufer entscheidet per canDodge, ob der NPC ausweichen
// darf (Kampf-/Flucht-Reaktionen, Verfolgung, Demenz, Tanz und
// Weste gewinnen immer). Rueckkehr laeuft ueber das normale
// Ziel-Lerp der Hauptdatei — kein Sprung, kein Aufpoppen.

#include <math.h>

static float h518g2DodgeX518[28];
static float h518g2DodgeY518[28];
static float h518g2DodgeT518[28]; // Rest-Haltezeit der Ausweichposition

static void h518g2Reset518(void) {
    for (int i = 0; i < 28; i++) {
        h518g2DodgeX518[i] = 0.0f;
        h518g2DodgeY518[i] = 0.0f;
        h518g2DodgeT518[i] = 0.0f;
    }
}

static int h518g2DodgeActive518(int i) {
    return (i >= 0 && i < 28 && h518g2DodgeT518[i] > 0.0f) ? 1 : 0;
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
    if (!canDodge) {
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
    } else if (h518g2DodgeT518[i] > 0.0f) {
        h518g2DodgeT518[i] -= dt;
        if (h518g2DodgeT518[i] <= 0.0f) {
            h518g2DodgeT518[i] = 0.0f;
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
