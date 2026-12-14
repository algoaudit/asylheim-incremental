// GTA-POLICE-WANTED: 1-3-Sterne-System fuer Polizei/Ordnungsamt.
// Reine Regeln + HUD-Geometrie, C++98, ohne STL und ohne Extra-Geometrie
// in der Welt (die Sterne sind 2D-HUD-Dreiecke). Waffen-Schutzregeln
// (evaluateShot in main_ps2.cpp) bleiben davon unberuehrt.
#ifndef ASYLHEIM_GTA_POLICE_WANTED_H
#define ASYLHEIM_GTA_POLICE_WANTED_H

#include <math.h>

static const int PW_MAX_STARS = 3;
// Busse je Sternstand (gesamt, EUR): zahlen loescht die Fahndung.
static const int PW_FINE_1 = 15;
static const int PW_FINE_2 = 25;
static const int PW_FINE_3 = 40;
// Ruhezeit (Sekunden), bis ein Stern faellt: 1 Stern 35 s, 2 Sterne 45 s.
// 3 Sterne fallen nie durch Ruhe allein (nur zahlen oder Festnahme).
static const float PW_CALM_1_SEC = 35.0f;
static const float PW_CALM_2_SEC = 45.0f;
// Festnahme an 3 Sternen: 40 EUR und -6 Ruf, Ruecksetzen zur Anmeldung.
static const int PW_ARREST_RUF_3 = -6;
static const float PW_RESET_X = -8.0f;
static const float PW_RESET_Y = -4.5f;
// Erwischt: ab 2 Sternen bei dieser Distanz (Meter) zum Beamten.
static const float PW_CATCH_DIST = 1.5f;
// Ausserhalb dieser Distanz (oder drinnen) zaehlt Ruhezeit als ruhig.
static const float PW_SIGHT_DIST = 18.0f;
// Verfolgungsgeschwindigkeit des Beamten (Meter/Sekunde).
static const float PW_OFFICER_SPEED_2 = 2.4f;
static const float PW_OFFICER_SPEED_3 = 3.1f;
// Halle (Anmeldung/Heim): drinnen gilt als ruhig, wie playerInHall().
static const float PW_HALL_X = 14.5f;
static const float PW_HALL_YMIN = -12.5f;
static const float PW_HALL_YMAX = 9.5f;
// HUD-Lage: rechte Leiste unter der Geld/Ruf-Karte (y=10..66), frei von
// Radar (ab y=346), Waffen-Kapsel (y=318) und Banner (Mitte oben).
static const float PW_HUD_X = 452.0f;
static const float PW_HUD_Y = 92.0f;
static const float PW_HUD_W = 178.0f;
static const float PW_HUD_H = 22.0f;
static const float PW_STAR_R = 7.0f;
static const float PW_STAR_STEP = 19.0f;

enum PwOffence {
    PW_OFF_RECKLESS = 0,     // Bulli-Kollision mit NPCs / zu schnell
    PW_OFF_BRANDISH = 1,     // Pistole auf Person in Hesepe gerichtet
    PW_OFF_FIRE = 2,         // Schuss ohne Treffer in Hesepe
    PW_OFF_FINE_IGNORE = 3,  // Steuerbusse im Dialog offen gelassen
    PW_OFF_SCUFFLE = 4,      // eskalierende Roulette-Rauferei
    PW_OFF_COUNT = 5
};

struct PwWanted {
    int stars;        // 0..3
    float calmT;      // ruhige Sekunden auf dem Weg zum Sternabfall
    float pulseT;     // Pulsphase fuer Sterne und Blaulicht-Leiste
    int offenceCount; // Summe der Vergehen (Protokoll/Tests)
    int lastOffence;  // PW_OFF_* oder -1
};

static int pwClampStars(int stars) {
    if (stars < 0) return 0;
    if (stars > PW_MAX_STARS) return PW_MAX_STARS;
    return stars;
}

static void pwInit(PwWanted *w) {
    if (!w) return;
    w->stars = 0;
    w->calmT = 0.0f;
    w->pulseT = 0.0f;
    w->offenceCount = 0;
    w->lastOffence = -1;
}

static void pwReset(PwWanted *w) { pwInit(w); }

static int pwFineForStars(int stars) {
    stars = pwClampStars(stars);
    if (stars == 1) return PW_FINE_1;
    if (stars == 2) return PW_FINE_2;
    if (stars == 3) return PW_FINE_3;
    return 0;
}

static float pwCalmNeedFor(int stars) {
    stars = pwClampStars(stars);
    if (stars == 1) return PW_CALM_1_SEC;
    if (stars == 2) return PW_CALM_2_SEC;
    return 0.0f; // 0 und 3 Sterne: kein Ruhe-Abbau
}

static const char *pwLabelFor(int stars) {
    stars = pwClampStars(stars);
    if (stars == 1) return "ORDNUNGSAMT";
    if (stars == 2) return "STREIFENWAGEN";
    if (stars == 3) return "PLATZVERWEIS";
    return "";
}

// Mindest-Sternstand je Vergehen; jedes Vergehen hebt zusaetzlich um
// einen Stern (Deckel 3), damit Wiederholung immer eskaliert.
static int pwOffenceFloor(int offence) {
    if (offence == PW_OFF_FIRE) return 2;
    if (offence == PW_OFF_RECKLESS || offence == PW_OFF_BRANDISH) return 1;
    return 0;
}

static int pwEscalate(PwWanted *w, int offence) {
    if (!w) return 0;
    int next = pwClampStars(w->stars) + 1;
    int floorStars = (offence >= 0 && offence < PW_OFF_COUNT)
        ? pwOffenceFloor(offence) : 0;
    if (next < floorStars) next = floorStars;
    w->stars = pwClampStars(next);
    w->calmT = 0.0f;
    w->offenceCount++;
    w->lastOffence = offence;
    return w->stars;
}

static int pwSirenOnEscalate(int prevStars, int newStars) {
    return pwClampStars(newStars) == 3 && pwClampStars(prevStars) < 3;
}

static int pwInHall(float x, float y) {
    float ax = x < 0.0f ? -x : x;
    return ax <= PW_HALL_X && y >= PW_HALL_YMIN && y <= PW_HALL_YMAX;
}

// Ruhig = drinnen (Halle) oder kein Beamter in Sichtweite.
static int pwIsCalm(float px, float py, float ox, float oy,
                    int hasOfficer, int indoors) {
    if (indoors) return 1;
    if (!hasOfficer) return 1;
    float dx = px - ox, dy = py - oy;
    return (dx * dx + dy * dy) > PW_SIGHT_DIST * PW_SIGHT_DIST;
}

// Ein Bildschritt Ruhe-Abbau. Rueckgabe 1 genau im Frame des Abfalls.
static int pwStep(PwWanted *w, float dt, int calm) {
    if (!w || dt <= 0.0f) return 0;
    w->stars = pwClampStars(w->stars);
    w->pulseT += dt;
    if (w->stars == 0) { w->calmT = 0.0f; return 0; }
    if (!calm) { w->calmT = 0.0f; return 0; }
    float need = pwCalmNeedFor(w->stars);
    if (need <= 0.0f) return 0;
    w->calmT += dt;
    if (w->calmT < need) return 0;
    w->stars--;
    w->calmT = 0.0f;
    return 1;
}

static float pwOfficerSpeedFor(int stars) {
    stars = pwClampStars(stars);
    if (stars == 2) return PW_OFFICER_SPEED_2;
    if (stars == 3) return PW_OFFICER_SPEED_3;
    return 0.0f;
}

// Ein Verfolgungsschritt ohne Ueberschreiten des Ziels.
static void pwOfficerStep(float ox, float oy, float px, float py,
                          float speed, float dt, float *outX, float *outY) {
    if (!outX || !outY) return;
    float dx = px - ox, dy = py - oy;
    float dist = sqrtf(dx * dx + dy * dy);
    float step = speed * dt;
    if (dist < 0.0001f || step <= 0.0f || dist <= step) {
        *outX = px; *outY = py;
        if (dist < 0.0001f || step <= 0.0f) { *outX = ox; *outY = oy; }
        return;
    }
    *outX = ox + dx / dist * step;
    *outY = oy + dy / dist * step;
}

static int pwCheckCatch(int stars, float officerDist) {
    if (pwClampStars(stars) < 2) return 0;
    if (officerDist < 0.0f) return 0;
    return officerDist <= PW_CATCH_DIST;
}

// Busse zahlen: nur mit genug Geld, sonst unveraendert (kein Minus).
static int pwTryPay(PwWanted *w, int geld, int *paidOut) {
    if (paidOut) *paidOut = 0;
    if (!w) return 0;
    int cost = pwFineForStars(w->stars);
    if (cost <= 0) return 0;
    if (geld < cost) return 0;
    w->stars = 0;
    w->calmT = 0.0f;
    if (paidOut) *paidOut = cost;
    return 1;
}

// Festnahme: Busse vom Stand abziehen (nie unter 0), Ruf nur an
// 3 Sternen -6 (gelemmt 0..100), Fahndung loeschen. Rueckgabe = Busse.
static int pwApplyArrest(PwWanted *w, int geld, int ruf,
                         int *newGeld, int *newRuf) {
    int stars = w ? pwClampStars(w->stars) : 0;
    int fine = pwFineForStars(stars);
    int g = geld - fine;
    if (g < 0) g = 0;
    int r = ruf;
    if (stars >= 3) r += PW_ARREST_RUF_3;
    if (r < 0) r = 0;
    if (r > 100) r = 100;
    if (newGeld) *newGeld = g;
    if (newRuf) *newRuf = r;
    if (w) { w->stars = 0; w->calmT = 0.0f; }
    return fine;
}

static int pwStarActive(int stars, int idx) {
    return idx >= 0 && idx < pwClampStars(stars);
}

static float pwStarCenterX(int idx) {
    return PW_HUD_X + PW_HUD_W - 16.0f - (float)(PW_MAX_STARS - 1 - idx) * PW_STAR_STEP;
}

static float pwStarCenterY(void) { return PW_HUD_Y + PW_HUD_H * 0.5f; }

// Gold pulsiert (hell/dunkel im Takt), inaktive Sterne stumpf grau.
static void pwStarColor(int stars, int idx, float pulseT,
                        int *r, int *g, int *b) {
    if (pwStarActive(stars, idx)) {
        int bright = ((int)(pulseT * 2.0f) & 1) == 0;
        if (r) *r = bright ? 255 : 190;
        if (g) *g = bright ? 215 : 150;
        if (b) *b = bright ? 95 : 55;
    } else {
        if (r) *r = 70;
        if (g) *g = 72;
        if (b) *b = 82;
    }
}

// Blaulicht-Leiste ab 2 Sternen: blau/rot im Wechsel. 1 wenn aktiv.
static int pwAlertColor(int stars, float pulseT, int *r, int *g, int *b) {
    if (pwClampStars(stars) < 2) return 0;
    int phase = ((int)(pulseT * 2.0f) & 1) == 0;
    if (phase) {
        if (r) { *r = 60; }
        if (g) { *g = 120; }
        if (b) { *b = 255; }
    } else {
        if (r) { *r = 255; }
        if (g) { *g = 60; }
        if (b) { *b = 60; }
    }
    return 1;
}

// 10-Punkt-Stern (5 Spitzen): k=0 Spitze oben, Aussenradius r,
// Innenradius 0.48*r. Reine 2D-Geometrie fuer die HUD-Zeichnung.
static void pwStarPoint(float cx, float cy, float r, int k,
                        float *outX, float *outY) {
    if (!outX || !outY) return;
    if (k < 0) k = 0;
    if (k > 9) k = 9;
    float base = -1.5707963f; // Spitze nach oben
    float ang = base + (float)k * 0.6283185f;
    float rad = (k & 1) ? r * 0.48f : r;
    *outX = cx + cosf(ang) * rad;
    *outY = cy + sinf(ang) * rad;
}

#endif // ASYLHEIM_GTA_POLICE_WANTED_H
