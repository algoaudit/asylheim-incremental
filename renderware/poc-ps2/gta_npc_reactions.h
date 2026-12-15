/*
 * gta_npc_reactions.h - lebendige ambient NPC-Reaktionen:
 * Regen-Eile, Bulli-Hupe, Ruf-Begruessung und Stimmungs-Pip.
 *
 * Reine Logik in C++98 ohne Heap: Zustand + Schritt-Funktionen.
 * Das Zeichnen (Figuren-Pose, Pip-Box) macht der Adapter in
 * main_ps2.cpp ueber die HOOK-Stellen; dieses Kopfstueck kennt
 * den Renderer nicht und laeuft auch auf dem Host.
 *
 * Reaktionen:
 * - Regen (Wetter 2) draussen: 30 Prozent schneller (1.30x).
 *   Drinnen (Hallengrundriss) bleibt es bei 1.00x.
 * - Bulli-Hupe: wer innerhalb von 10 m steht, dreht sich 1.6 s
 *   zum Bulli und tritt 0.7 m seitwaerts von der Fahrbahn weg.
 * - Hoher Ruf (mind. 80): Wer an einem freien Bewohner innerhalb
 *   von 4.0 m vorbeilauft, loest eine freundliche Welle aus,
 *   je Bewohner nur alle 25 s (kein Spam).
 * - Stimmung je Bewohner mit Vorrang: Beschwerde (rot) schlaegt
 *   offene Papiere (gold) schlaegt gerade begruesst (cyan).
 *   Angezeigt wird hoechstens EIN Pip ueber dem naechsten
 *   hilfebeduerftigen Bewohner (PS2-Budget: 50 FPS).
 *
 * Wetter-Kennung wie im Web-Spiel und im Wetter-Modul:
 * 0 = klar, 1 = bewoelkt, 2 = Regen. Die Haus-Wetteruhr
 * (NrWeatherStep) taktet sie lokal durch, der Adapter ruft
 * sie je Bild und schreibt das Ergebnis in nrState.weather.
 * Slot-Nummern: Bewohner
 * ihren npc-Index (0..27), Dorf-Fussgaenger NR_WALKER_SLOT_BASE+i.
 */
#ifndef GTA_NPC_REACTIONS_H
#define GTA_NPC_REACTIONS_H

#include <math.h>

#define NR_WEATHER_CLEAR   0
#define NR_WEATHER_CLOUDY  1
#define NR_WEATHER_RAIN    2
#define NR_WEATHER_CLEAR_SEC  60.0f
#define NR_WEATHER_CLOUDY_SEC 45.0f
#define NR_WEATHER_RAIN_SEC   40.0f

#define NR_RAIN_SPEED_MULT 1.30f
#define NR_HORN_RADIUS     10.0f
#define NR_HORN_HOLD_SEC   1.6f
#define NR_SIDESTEP_M      0.7f
#define NR_GREET_RADIUS    4.0f
#define NR_GREET_RUF_MIN   80
#define NR_GREET_COOLDOWN  25.0f
#define NR_WAVE_HOLD_SEC   1.2f
#define NR_ROAD_CENTER_Y   (-32.0f)
#define NR_PIP_Z           2.05f
#define NR_PIP_BOB         0.08f
#define NR_MAX_SLOTS       40
#define NR_WALKER_SLOT_BASE 32

/* Hallengrundriss (Bodenplatte 28.4 x 16.4 m um 0,0): */
#define NR_HALL_X0 (-14.2f)
#define NR_HALL_X1 ( 14.2f)
#define NR_HALL_Y0 ( -8.2f)
#define NR_HALL_Y1 (  8.2f)

/* Hoeherer Wert = dringender. Reihenfolge ist der Vorrang. */
enum NrMood {
    NR_MOOD_NONE      = 0,
    NR_MOOD_HAPPY     = 1,   /* gerade freundlich begruesst */
    NR_MOOD_PAPERS    = 2,   /* offene Papiere / Quest */
    NR_MOOD_COMPLAINT = 3    /* aktive Beschwerde */
};

struct NrSlot {
    float startleT;        /* Restsekunden: zum Bulli gedreht */
    float waveT;           /* Restsekunden: Welle laeuft */
    float greetCd;         /* Restsekunden bis zur naechsten Welle */
    float sideOffX, sideOffY;  /* Ausweich-Ziel (m) bei Schreck */
    float curOffX, curOffY;    /* geglaetteter Ist-Versatz (m) */
};

struct NrState {
    NrSlot slots[NR_MAX_SLOTS];
    int weather;           /* 0 klar, 1 bewoelkt, 2 Regen */
    float weatherT;        /* Restsekunden im aktuellen Wetter */
    int pipSlot;           /* Slot des angezeigten Pips, -1 = aus */
    float pipDist;
    int pipMood;
    float pipX, pipY;
};

static void NrInit(NrState *st) {
    int i;
    if (st == NULL) return;
    for (i = 0; i < NR_MAX_SLOTS; i++) {
        st->slots[i].startleT = 0.0f;
        st->slots[i].waveT = 0.0f;
        st->slots[i].greetCd = 0.0f;
        st->slots[i].sideOffX = 0.0f;
        st->slots[i].sideOffY = 0.0f;
        st->slots[i].curOffX = 0.0f;
        st->slots[i].curOffY = 0.0f;
    }
    st->weather = NR_WEATHER_CLEAR;
    st->weatherT = NR_WEATHER_CLEAR_SEC;
    st->pipSlot = -1;
    st->pipDist = 0.0f;
    st->pipMood = NR_MOOD_NONE;
    st->pipX = 0.0f;
    st->pipY = 0.0f;
}

static NrSlot *NrSlotAt(NrState *st, int slot) {
    if (st == NULL || slot < 0 || slot >= NR_MAX_SLOTS) return NULL;
    return &st->slots[slot];
}

static int NrIsIndoors(float x, float y) {
    return x >= NR_HALL_X0 && x <= NR_HALL_X1
        && y >= NR_HALL_Y0 && y <= NR_HALL_Y1;
}

static float NrDist(float x0, float y0, float x1, float y1) {
    float dx = x1 - x0, dy = y1 - y0;
    return sqrtf(dx * dx + dy * dy);
}

/* Regen-Eile: nur draussen im Regen schneller, sonst Grundtempo. */
static float NrSpeedMult(int weather, float x, float y) {
    if (weather == NR_WEATHER_RAIN && !NrIsIndoors(x, y))
        return NR_RAIN_SPEED_MULT;
    return 1.0f;
}

static float NrWeatherHoldSec(int weather) {
    if (weather == NR_WEATHER_CLOUDY) return NR_WEATHER_CLOUDY_SEC;
    if (weather == NR_WEATHER_RAIN) return NR_WEATHER_RAIN_SEC;
    return NR_WEATHER_CLEAR_SEC;
}

/* Haus-Wetteruhr: Wetter alle Haltezeit einen Schritt weiter
 * (klar -> bewoelkt -> Regen -> klar). Rueckgabe 0/1/2. */
static int NrWeatherStep(NrState *st, float dt) {
    if (st == NULL) return NR_WEATHER_CLEAR;
    if (st->weather < NR_WEATHER_CLEAR || st->weather > NR_WEATHER_RAIN) {
        st->weather = NR_WEATHER_CLEAR;
        st->weatherT = NR_WEATHER_CLEAR_SEC;
    }
    if (dt > 0.0f) {
        st->weatherT -= dt;
        if (st->weatherT <= 0.0f) {
            st->weather = (st->weather + 1) % 3;
            st->weatherT = NrWeatherHoldSec(st->weather);
        }
    }
    return st->weather;
}

static float NrYawToward(float x, float y, float tx, float ty) {
    return atan2f(ty - y, tx - x);
}

/* Hupe: Figur im Radius dreht zum Bulli und weicht seitwaerts
 * von der Fahrbahnmitte weg (Norden +, Sueden -). 1 = erschrocken. */
static int NrHornReact(NrState *st, int slot, float x, float y,
                       float bulliX, float bulliY) {
    NrSlot *s = NrSlotAt(st, slot);
    if (s == NULL) return 0;
    if (NrDist(x, y, bulliX, bulliY) > NR_HORN_RADIUS) return 0;
    s->startleT = NR_HORN_HOLD_SEC;
    s->sideOffX = 0.0f;
    s->sideOffY = (y >= NR_ROAD_CENTER_Y) ? NR_SIDESTEP_M : -NR_SIDESTEP_M;
    return 1;
}

/* Zeit-Timer abbauen und Ausweich-Versatz weich nachfuehren. */
static void NrStepSlot(NrSlot *s, float dt) {
    float targetX, targetY, blend;
    if (s == NULL || dt <= 0.0f) return;
    s->startleT -= dt;
    if (s->startleT < 0.0f) s->startleT = 0.0f;
    s->waveT -= dt;
    if (s->waveT < 0.0f) s->waveT = 0.0f;
    s->greetCd -= dt;
    if (s->greetCd < 0.0f) s->greetCd = 0.0f;
    targetX = (s->startleT > 0.0f) ? s->sideOffX : 0.0f;
    targetY = (s->startleT > 0.0f) ? s->sideOffY : 0.0f;
    blend = dt * 6.0f;
    if (blend > 1.0f) blend = 1.0f;
    s->curOffX += (targetX - s->curOffX) * blend;
    s->curOffY += (targetY - s->curOffY) * blend;
}

/* Freundliche Welle: hoher Ruf, nah vorbei, Bewohner frei,
 * Abklingzeit abgelaufen. 1 = Welle startet jetzt. */
static int NrGreetCheck(NrState *st, int slot, float dist, int ruf,
                        int freeResident) {
    NrSlot *s = NrSlotAt(st, slot);
    if (s == NULL || !freeResident) return 0;
    if (ruf < NR_GREET_RUF_MIN || dist > NR_GREET_RADIUS) return 0;
    if (s->greetCd > 0.0f) return 0;
    s->waveT = NR_WAVE_HOLD_SEC;
    s->greetCd = NR_GREET_COOLDOWN;
    return 1;
}

/* Stimmung mit Vorrang: Beschwerde > Papiere > begruesst. */
static int NrMoodFor(int hasComplaint, int paperOpen, int greeted) {
    if (hasComplaint) return NR_MOOD_COMPLAINT;
    if (paperOpen) return NR_MOOD_PAPERS;
    if (greeted) return NR_MOOD_HAPPY;
    return NR_MOOD_NONE;
}

static void NrMoodColor(int mood, int *r, int *g, int *b) {
    if (r == NULL || g == NULL || b == NULL) return;
    if (mood == NR_MOOD_COMPLAINT) { *r = 240; *g = 50;  *b = 40; }
    else if (mood == NR_MOOD_PAPERS) { *r = 245; *g = 190; *b = 40; }
    else if (mood == NR_MOOD_HAPPY) { *r = 60;  *g = 200; *b = 240; }
    else { *r = 0; *g = 0; *b = 0; }
}

/* Pip-Auswahl je Bild neu: hoechste Dringlichkeit gewinnt,
 * bei Gleichstand der naechste Bewohner. */
static void NrPipReset(NrState *st) {
    if (st == NULL) return;
    st->pipSlot = -1;
    st->pipDist = 0.0f;
    st->pipMood = NR_MOOD_NONE;
    st->pipX = 0.0f;
    st->pipY = 0.0f;
}

static void NrPipConsider(NrState *st, int slot, float dist, int mood,
                          float x, float y) {
    if (st == NULL || slot < 0 || slot >= NR_MAX_SLOTS) return;
    if (mood == NR_MOOD_NONE) return;
    if (st->pipSlot >= 0) {
        if (mood < st->pipMood) return;
        if (mood == st->pipMood && dist >= st->pipDist) return;
    }
    st->pipSlot = slot;
    st->pipDist = dist;
    st->pipMood = mood;
    st->pipX = x;
    st->pipY = y;
}

/* Pip-Hoehe mit leichtem Wippen ueber dem Kopf. */
static float NrPipZ(float elapsed) {
    return NR_PIP_Z + sinf(elapsed * 3.0f) * NR_PIP_BOB;
}

#endif /* GTA_NPC_REACTIONS_H */
