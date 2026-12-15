/*
 * gta_city_life.h - Stadtleben auf der Hauptstrasse Hesepe:
 * ruhiger Strassenverkehr, Gehweg-Fussgaenger, Abendlicht.
 *
 * Reine Logik in C++98 ohne Heap: Zustand + Schritt-Funktionen.
 * Das Zeichnen (Mesh-Instanzen, Hupton, Gluhkisten) macht der
 * Adapter in main_ps2.cpp ueber die HOOK-Stellen; dieses
 * Kopfstueck kennt den Renderer nicht und laeuft auch auf dem
 * Host (Compile-Check + Selbsttest).
 *
 * Welt nach village.json: Hauptstrasse x[-38,38] y[-34.5,-29.5],
 * Gehweg Nord y=-29.2, Gehweg Sued y=-34.8 (je 76 m lang).
 * Spuren mit Rechtsverkehr: Ost y=-32.9, West y=-31.1. Die
 * Wende an den Strassenenden laeuft auf Kreisen (Rad 0.7) um
 * (+-34.8, -32.2/-31.8); selbst die Karosserie-Ecken bleiben
 * dabei auf der Fahrbahn. Autos: MESH_CAR_SEDAN,
 * MESH_CAR_HATCH, MESH_CAR_POLICE; Fussgaenger:
 * MESH_CHAR_FULL. Die Mesh-IDs uebergibt der Adapter.
 *
 * Budget: genau 3 Autos + 5 Fussgaenger. Weiter als 38 m vom
 * Spieler entfernt gelten sie als versteckt (der Adapter setzt
 * zusaetzlich maxDist=38 an den Mesh-Instanzen), und in der
 * Halle sind alle unsichtbar.
 */
#ifndef GTA_CITY_LIFE_H
#define GTA_CITY_LIFE_H

#include <math.h>
#include <stdio.h>
#include <string.h>

/* Fahrbahn und Spuren (Meter, village.json) */
#define CL_ROAD_X0     (-37.0f)
#define CL_ROAD_X1     ( 37.0f)
#define CL_ROAD_Y0     (-34.4f)
#define CL_ROAD_Y1     (-29.6f)
#define CL_LANE_EAST_Y (-32.9f)   /* Fahrtrichtung +x, Suedspur */
#define CL_LANE_WEST_Y (-31.1f)   /* Fahrtrichtung -x, Nordspur */
#define CL_TURN_X      ( 34.8f)
#define CL_TURN_R      (  0.7f)
#define CL_TURN_SPEED  (  1.6f) /* 351-tempo: Wendekreis 5,8 statt 8,6 km/h */
#define CL_CAR_HL      (  1.8f)   /* halbe Laenge */
#define CL_CAR_HW      (  0.9f)   /* halbe Breite */
#define CL_BRAKE_DIST  (  5.5f)   /* Bremsen ab diesem Abstand */
#define CL_STOP_GAP    (  1.15f)  /* Anhalteabstand zur Front */
#define CL_CULL_DIST   ( 38.0f)
#define CL_PI          (  3.14159265f)

/* Gehwege */
#define CL_PED_X       ( 35.0f)   /* Wendepunkt auf den Gehwegen */
#define CL_WALK_NORD_Y (-29.2f)
#define CL_WALK_SUED_Y (-34.8f)

struct CityLifeCar {
    float x, y, yaw, speed, cruise;
    int dir;              /* +1 ostwaerts (Suedspur), -1 westwaerts */
    int mode;             /* 0 = fahren, 1 = Wendekreis */
    float turnPhi;        /* 0..PI im Wendemanöver */
    float turnCx, turnCy;
    float drift;          /* seitlicher Versatz zur Spur nach der Wende */
    float blockT;         /* Dauer des Stehenbleibens (Hupe ab 3 s) */
    float honkCd;
    int hornNow;          /* Puls fuer den Adapter: ein Bild lang 1 */
    int hidden;
    int meshId, meshIdx;
};

struct CityLifePed {
    float x, y;           /* y inkl. Ausweich-Versatz = Zeichenposition */
    float laneY;          /* Gehweg-Mitte */
    float yaw, phase, speed, baseSpeed;
    int dir;
    float pauseX;         /* Haltepunkt: Sparkasse / Markt / Tankstelle */
    float pauseT, pauseCd, rng;
    float asideT, asideLat;
    int active, hidden;
    int meshId, meshIdx;
};

struct CityLifeInput {
    float dt;
    float playerX, playerY;
    int playerSprint;
    float bulliX, bulliY, bulliYaw;
    int bulliHorn;        /* 1 = Bulli-Hupe blitzt gerade auf */
    int indoors;          /* Spieler in der Halle */
    float dayHour;        /* Spielstunde 0..24 */
};

struct CityLifeState {
    CityLifeCar cars[3];
    CityLifePed peds[5];
    float lampGlow;       /* 0..1 Laternenkegel-Abendkurve */
    float windowGlow;     /* 0..1 Schaufenster-Abendkurve */
    unsigned int rng;
};

/* Einzige Instanz (Adapter in main_ps2.cpp nutzt sie). */
static CityLifeState g_cityLife;
static int cityLifeEnabled = 0;

static float clClampF(float v, float lo, float hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

/* Zielgeschwindigkeit beim Annähern an ein Hindernis:
 * ab CL_BRAKE_DIST sanft herunter, CL_STOP_GAP vor der Front aus. */
static float clBrakeTarget(float cruise, float gap, float stopGap) {
    float t;
    if (gap <= stopGap) return 0.0f;
    t = (gap - stopGap) * 1.4f;
    return t < cruise ? t : cruise;
}

static float clLaneY(int dir) {
    return dir > 0 ? CL_LANE_EAST_Y : CL_LANE_WEST_Y;
}

static float clYawForDir(int dir) {
    return dir > 0 ? 0.0f : CL_PI;
}

/* Kürzester Winkelweg, begrenzt auf maxStep. */
static float clAngleStep(float cur, float target, float maxStep) {
    float d = target - cur;
    while (d > CL_PI) d -= 2.0f * CL_PI;
    while (d < -CL_PI) d += 2.0f * CL_PI;
    if (d > maxStep) d = maxStep;
    if (d < -maxStep) d = -maxStep;
    return cur + d;
}

/* Abendlicht-Kurve zur Spielstunde: 17:00-18:45 hoch (Smootherstep-
 * artig per t*t), volle Nacht bis 5:30, bis 7:00 wieder aus. */
static float cityLifeGlowForHour(float hour) {
    float h = fmodf(hour, 24.0f);
    float t;
    if (h < 0.0f) h += 24.0f;
    if (h >= 18.75f || h < 5.5f) return 1.0f;
    if (h >= 5.5f && h < 7.0f) return 1.0f - (h - 5.5f) / 1.5f;
    if (h >= 17.0f && h < 18.75f) {
        t = (h - 17.0f) / 1.75f;
        return t * t * (3.0f - 2.0f * t);
    }
    return 0.0f;
}

/* Fussgaenger-Zahl: tags 5, abends 3, nachts 2 (Rest im Haus). */
static int cityLifePedActiveCount(float hour) {
    float h = fmodf(hour, 24.0f);
    if (h < 0.0f) h += 24.0f;
    if (h >= 21.5f || h < 6.0f) return 2;
    if (h >= 18.5f) return 3;
    return 5;
}

static float clRand01(CityLifeState *s) {
    s->rng = s->rng * 1664525u + 1013904223u;
    return (float)((s->rng >> 8) & 0xFFFFu) / 65535.0f;
}

static void cityLifeInit(CityLifeState *s, int meshCar0, int meshCar1,
                         int meshCar2, int meshPed) {
    static const float carX[3] = {-24.0f, 14.0f, -6.0f};
    static const int carDir[3] = {1, -1, -1};
    static const float carCruise[3] = {5.3f, 4.7f, 5.6f}; /* 351-tempo: 19,1/16,9/20,2 km/h (vorher 19,8/18,0/22,3) */
    static const float pedX[5] = {-26.0f, 6.0f, -14.0f, 16.0f, -30.0f};
    static const int pedDir[5] = {1, -1, 1, -1, 1};
    static const float pedSpeed[5] = {1.35f, 1.5f, 1.3f, 1.45f, 1.25f};
    static const float pedLaneY[5] = {CL_WALK_NORD_Y, CL_WALK_NORD_Y,
                                      CL_WALK_SUED_Y, CL_WALK_SUED_Y,
                                      CL_WALK_SUED_Y};
    /* Haltepunkte: Tankstelle Nord x=20, Sparkasse x=-19, Markt x=8 */
    static const float pedPauseX[5] = {20.0f, 20.0f, -19.0f, 8.0f, -19.0f};
    int ids[3];
    int i;
    memset(s, 0, sizeof(*s));
    s->rng = 123456789u;
    ids[0] = meshCar0; ids[1] = meshCar1; ids[2] = meshCar2;
    for (i = 0; i < 3; i++) {
        CityLifeCar *c = &s->cars[i];
        c->x = carX[i];
        c->y = clLaneY(carDir[i]);
        c->yaw = clYawForDir(carDir[i]);
        c->dir = carDir[i];
        c->cruise = carCruise[i];
        c->speed = carCruise[i] * 0.8f;
        c->meshId = ids[i];
        c->meshIdx = -1;
    }
    for (i = 0; i < 5; i++) {
        CityLifePed *p = &s->peds[i];
        p->x = pedX[i];
        p->laneY = pedLaneY[i];
        p->y = pedLaneY[i] - 0.25f * (float)pedDir[i];
        p->dir = pedDir[i];
        p->yaw = clYawForDir(pedDir[i]);
        p->baseSpeed = pedSpeed[i];
        p->pauseX = pedPauseX[i];
        p->pauseCd = 6.0f + (float)i * 3.0f;
        p->rng = 0.31f + 0.17f * (float)i;
        p->phase = (float)i * 1.37f;
        p->active = 1;
        p->meshId = meshPed;
        p->meshIdx = -1;
    }
    s->lampGlow = 0.0f;
    s->windowGlow = 0.0f;
}

/* Abstand zweier Punkte (nur Quadrat, für Cull-/Nah-Tests). */
static float clDist2(float ax, float ay, float bx, float by) {
    float dx = ax - bx, dy = ay - by;
    return dx * dx + dy * dy;
}

/* Ein Auto einen Bildschritt fahren. */
static void clUpdateCar(CityLifeState *s, const CityLifeInput *in,
                        CityLifeCar *c, int selfIdx) {
    float dt = in->dt;
    float target = c->cruise;
    int blocked = 0;
    int j;
    c->hornNow = 0;
    if (c->honkCd > 0.0f) c->honkCd -= dt;

    if (c->mode == 0) {
        float laneY = clLaneY(c->dir);
        float fx = (float)c->dir;
        /* Hindernis: Spieler in der Spur voraus */
        float aheadP = (in->playerX - c->x) * fx;
        float latP = fabsf(in->playerY - laneY);
        if (aheadP > 0.0f && latP < 1.35f) {
            float gap = aheadP - CL_CAR_HL;
            float t = clBrakeTarget(c->cruise, gap, CL_STOP_GAP);
            if (t < target) target = t;
            if (gap < CL_BRAKE_DIST) blocked = 1;
        }
        /* Hindernis: Heim-Bulli in der Spur voraus */
        {
            float rx = in->bulliX - c->x, ry = in->bulliY - c->y;
            float aheadB = rx * fx;
            float latB = fabsf(ry);
            float bulliHalf = 1.2f;
            if (aheadB > 0.0f && latB < 1.7f) {
                float gap = aheadB - CL_CAR_HL - bulliHalf;
                float t = clBrakeTarget(c->cruise, gap, CL_STOP_GAP);
                if (t < target) target = t;
                if (gap < CL_BRAKE_DIST) blocked = 1;
            }
        }
        /* Auto voraus in derselben Spur: Abstand halten */
        for (j = 0; j < 3; j++) {
            const CityLifeCar *o = &s->cars[j];
            float gap;
            if (j == selfIdx || o->mode != 0 || o->dir != c->dir) continue;
            if (fabsf(o->y - c->y) > 1.0f) continue;
            gap = (o->x - c->x) * fx - 2.0f * CL_CAR_HL;
            if (gap > -1.0f && gap < 7.0f) {
                float t = clBrakeTarget(c->cruise, gap, 2.4f);
                if (o->speed < t) t = o->speed +
                    clClampF((gap - 2.4f) * 0.8f, 0.0f, 3.0f);
                if (t < target) target = t;
                if (gap < 3.0f) blocked = 1;
            }
        }
        /* Beschleunigen sanft, Bremsen fest aber weich */
        if (target > c->speed) {
            c->speed += 2.0f * dt; // 351-tempo: vorher 2,4
            if (c->speed > target) c->speed = target;
        } else {
            c->speed -= 5.0f * dt; // 351-tempo: vorher 5,5
            if (c->speed < target) c->speed = target;
        }
        if (c->speed < 0.0f) c->speed = 0.0f;
        c->drift -= c->drift * dt * c->speed * 0.22f;
        c->x += fx * c->speed * dt;
        c->y = laneY + c->drift;
        c->yaw = clAngleStep(c->yaw, clYawForDir(c->dir), 8.0f * dt);
        /* Wende an der Strassenecke einleiten */
        if ((c->dir > 0 && c->x >= CL_TURN_X) ||
            (c->dir < 0 && c->x <= -CL_TURN_X)) {
            c->mode = 1;
            c->turnPhi = 0.0f;
            c->drift = 0.0f;
            if (c->dir > 0) {
                c->turnCx = CL_TURN_X;
                c->turnCy = CL_LANE_EAST_Y + CL_TURN_R;
            } else {
                c->turnCx = -CL_TURN_X;
                c->turnCy = CL_LANE_WEST_Y - CL_TURN_R;
            }
        }
    } else {
        /* Wendekreis: halber Kreis Rad CL_TURN_R um (turnCx,turnCy).
         * Ostende: Eintritt (Cx, Cy-R) Kopf Ost -> Austritt Kopf West. */
        float dPhi;
        if (c->speed > CL_TURN_SPEED) c->speed -= 4.5f * dt; // 351-tempo: vorher 5,5
        else if (c->speed < CL_TURN_SPEED) c->speed += 1.8f * dt; // 351-tempo: vorher 3,0
        dPhi = c->speed * dt / CL_TURN_R;
        c->turnPhi += dPhi;
        if (c->turnCx > 0.0f) {
            c->x = c->turnCx + CL_TURN_R * sinf(c->turnPhi);
            c->y = c->turnCy - CL_TURN_R * cosf(c->turnPhi);
            c->yaw = c->turnPhi;
        } else {
            c->x = c->turnCx - CL_TURN_R * sinf(c->turnPhi);
            c->y = c->turnCy + CL_TURN_R * cosf(c->turnPhi);
            c->yaw = atan2f(-sinf(c->turnPhi), -cosf(c->turnPhi));
        }
        if (c->turnPhi >= CL_PI) {
            c->mode = 0;
            c->dir = c->turnCx > 0.0f ? -1 : 1;
            c->x = c->turnCx;
            c->y = clLaneY(c->dir) +
                (c->dir > 0 ? 0.4f : -0.4f);
            c->drift = c->dir > 0 ? 0.4f : -0.4f;
            c->yaw = clYawForDir(c->dir);
            if (c->speed < 2.0f) c->speed = 2.0f;
        }
    }

    /* Hupe, wenn lange blockiert */
    if (blocked && c->speed < 0.35f) {
        c->blockT += dt;
    } else if (c->blockT > 0.0f) {
        c->blockT -= 2.0f * dt;
        if (c->blockT < 0.0f) c->blockT = 0.0f;
    }
    if (c->blockT > 3.0f && c->honkCd <= 0.0f) {
        c->hornNow = 1;
        c->honkCd = 4.0f;
        c->blockT = 0.0f;
    }

    /* Sichtbarkeit: drinnen oder ueber 38 m weg = unsichtbar */
    c->hidden = (in->indoors ||
                 clDist2(c->x, c->y, in->playerX, in->playerY) >
                 CL_CULL_DIST * CL_CULL_DIST) ? 1 : 0;
}

/* Ein Fussgaenger einen Bildschritt bewegen. */
static void clUpdatePed(CityLifeState *s, const CityLifeInput *in,
                        CityLifePed *p, int activeNow) {
    float dt = in->dt;
    float cur = 0.0f;
    p->active = activeNow ? 1 : 0;
    if (!activeNow) {
        p->hidden = 1;
        p->speed = 0.0f;
        return;
    }
    if (p->pauseCd > 0.0f) p->pauseCd -= dt;
    if (p->asideT > 0.0f) p->asideT -= dt;

    /* Ausweichen: Sprint oder Bulli-Hupe in der Naehe */
    {
        float d2 = clDist2(p->x, p->y, in->playerX, in->playerY);
        if (in->playerSprint && d2 < 2.4f * 2.4f) p->asideT = 1.1f;
        if (in->bulliHorn &&
            clDist2(p->x, p->y, in->bulliX, in->bulliY) < 16.0f)
            p->asideT = 1.1f;
    }
    {
        float sideSign = p->laneY > -32.0f ? 1.0f : -1.0f;
        float want = p->asideT > 0.0f ? sideSign * 0.45f : 0.0f;
        float d = want - p->asideLat;
        float step = 5.0f * dt;
        if (d > step) d = step;
        if (d < -step) d = -step;
        p->asideLat += d;
    }

    /* Pause am Haltepunkt oder an der Gehwegecke */
    if (p->pauseT > 0.0f) {
        p->pauseT -= dt;
        cur = 0.0f;
    } else {
        float prevX = p->x;
        cur = p->baseSpeed * (p->asideT > 0.0f ? 0.55f : 1.0f);
        p->x += (float)p->dir * cur * dt;
        if (p->dir > 0 && prevX < p->pauseX && p->x >= p->pauseX &&
            p->pauseCd <= 0.0f) {
            p->pauseT = 1.6f + clRand01(s) * 1.8f;
            p->pauseCd = 14.0f + clRand01(s) * 10.0f;
            p->x = p->pauseX;
            cur = 0.0f;
        } else if (p->dir < 0 && prevX > p->pauseX && p->x <= p->pauseX &&
                   p->pauseCd <= 0.0f) {
            p->pauseT = 1.6f + clRand01(s) * 1.8f;
            p->pauseCd = 14.0f + clRand01(s) * 10.0f;
            p->x = p->pauseX;
            cur = 0.0f;
        }
        if (p->x > CL_PED_X) {
            p->x = CL_PED_X;
            p->dir = -1;
            p->pauseT = 0.5f;
        } else if (p->x < -CL_PED_X) {
            p->x = -CL_PED_X;
            p->dir = 1;
            p->pauseT = 0.5f;
        }
    }
    p->speed = cur;
    if (cur > 0.01f) p->phase += dt * cur * 3.4f;
    p->yaw = clAngleStep(p->yaw, clYawForDir(p->dir), 6.0f * dt);
    p->y = p->laneY - 0.25f * (float)p->dir + p->asideLat;
    p->y = clClampF(p->y, p->laneY - 0.5f, p->laneY + 0.5f);
    p->hidden = (in->indoors ||
                 clDist2(p->x, p->y, in->playerX, in->playerY) >
                 CL_CULL_DIST * CL_CULL_DIST) ? 1 : 0;
}

/* Stadtleben einen Bildschritt fortschreiben. */
static void cityLifeUpdate(CityLifeState *s, const CityLifeInput *in) {
    int i;
    int activeCount;
    CityLifeInput step;
    if (in->dt <= 0.0f) return;
    step = *in;
    step.dt = in->dt > 0.05f ? 0.05f : in->dt;
    s->lampGlow = cityLifeGlowForHour(step.dayHour);
    s->windowGlow = s->lampGlow * 0.92f;
    activeCount = cityLifePedActiveCount(step.dayHour);
    for (i = 0; i < 3; i++) clUpdateCar(s, &step, &s->cars[i], i);
    for (i = 0; i < 5; i++)
        clUpdatePed(s, &step, &s->peds[i], i < activeCount);
}

/* Kreis gegen alle Auto-Rechtecke schieben (Spieler/Bulli).
 * px,py zeigen auf die zu schiebende Position. */
static void cityLifeCollidePoint(const CityLifeState *s, float *px,
                                 float *py, float rad) {
    int i;
    for (i = 0; i < 3; i++) {
        const CityLifeCar *c = &s->cars[i];
        float fx = cosf(c->yaw), fy = sinf(c->yaw);
        float dx = *px - c->x, dy = *py - c->y;
        float lx, ly, hx, hy;
        if (dx * dx + dy * dy > 16.0f) continue;
        lx = dx * fx + dy * fy;          /* entlang der Fahrtrichtung */
        ly = -dx * fy + dy * fx;         /* quer dazu */
        hx = CL_CAR_HL + rad;
        hy = CL_CAR_HW + rad;
        if (fabsf(lx) < hx && fabsf(ly) < hy) {
            float penX = hx - fabsf(lx);
            float penY = hy - fabsf(ly);
            float pushX = 0.0f, pushY = 0.0f;
            if (penX < penY) pushX = (lx >= 0.0f ? penX : -penX);
            else pushY = (ly >= 0.0f ? penY : -penY);
            *px += fx * pushX - fy * pushY;
            *py += fy * pushX + fx * pushY;
        }
    }
}

/* Boot-Selbsttest: Bremsen vor dem Spieler + Spuren frei von
 * Fahrbahnrand und Gebaeuden (Separations-Test der Logik). */
static int runCityLifeSelfTest(void) {
    CityLifeState s;
    CityLifeInput in;
    int brakeOk = 1;
    int laneClear = 1;
    int step, i;
    float minGap;

    /* Bremsen: Spieler 4,5 m vor der Front in der Spur */
    cityLifeInit(&s, 0, 3, 2, 8);
    memset(&in, 0, sizeof(in));
    in.dt = 1.0f / 60.0f;
    in.playerX = s.cars[0].x + CL_CAR_HL + 4.5f;
    in.playerY = CL_LANE_EAST_Y;
    in.bulliX = in.playerX + 100.0f;
    in.bulliY = CL_LANE_WEST_Y;
    in.bulliYaw = CL_PI;
    in.dayHour = 12.0f;
    minGap = 1e9f;
    for (step = 0; step < 600; step++) {
        float gap;
        cityLifeUpdate(&s, &in);
        gap = in.playerX - (s.cars[0].x + CL_CAR_HL);
        if (gap < minGap) minGap = gap;
        if (gap < 0.05f) brakeOk = 0;
    }
    if (s.cars[0].speed > 0.05f) brakeOk = 0;
    if (minGap < 0.3f) brakeOk = 0;

    /* Spurtreue: 150 s ohne Hindernis, alle bleiben auf der
     * Fahrbahn bzw. auf ihren Gehwegen. */
    cityLifeInit(&s, 0, 3, 2, 8);
    memset(&in, 0, sizeof(in));
    in.dt = 1.0f / 60.0f;
    in.playerX = 0.0f;
    in.playerY = 20.0f;            /* weit abseits jeder Spur */
    in.bulliX = -60.0f;
    in.bulliY = 20.0f;
    in.dayHour = 12.0f;
    for (step = 0; step < 9000; step++) {
        cityLifeUpdate(&s, &in);
        for (i = 0; i < 3; i++) {
            const CityLifeCar *c = &s.cars[i];
            if (c->x < CL_ROAD_X0 - 1.0f || c->x > CL_ROAD_X1 + 1.0f ||
                c->y < CL_ROAD_Y0 || c->y > CL_ROAD_Y1)
                laneClear = 0;
        }
        for (i = 0; i < 5; i++) {
            const CityLifePed *p = &s.peds[i];
            float lo = p->laneY - 0.51f, hi = p->laneY + 0.51f;
            if (p->x < -CL_PED_X - 0.01f || p->x > CL_PED_X + 0.01f ||
                p->y < lo || p->y > hi)
                laneClear = 0;
        }
    }
    printf("city_life_checks cars=3 peds=5 brake_ok=%d lane_clear=%d\n",
           brakeOk ? 1 : 0, laneClear ? 1 : 0);
    fflush(stdout);
    return (brakeOk && laneClear) ? 1 : 0;
}

#endif /* GTA_CITY_LIFE_H */
