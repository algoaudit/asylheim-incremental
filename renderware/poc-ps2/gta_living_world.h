// GTA Living World (PS2 EE, C++98): Bezirks-Banner, Linienbus,
// Regionalzug RB18, Himmelsvoegel und Multi-Road-Verkehrsgraph fuer
// die Hesepe-Welt. Reine Logik ohne Renderer-Abhaengigkeit: Der
// Host (main_ps2.cpp) tickt mit LwInput und zeichnet die Zustaende
// ueber die LW*-Sink-Callbacks (Quad/Text/Dreieck) bzw. eigene
// Meshes/Boxen. Kein Heap, keine Allokation in dieser Datei.
//
// Kartenbezug: Die Standard-Tabelle und die Standard-Routen passen
// zur aktuellen komprimierten Karte (Halle, Torweg, Hauptstrasse,
// Ringstrassen, Bahnhofsgleis y=-60.5). Fuer die kommende
// 1:1-Hesepe-Karte ersetzt der Host nur die Tabellen ueber
// lwSetZoneTable / lwAddNode / lwVehicleSpawn; Tick-, Banner-,
// Bus- und Zuglogik bleiben unveraendert.
//
// Budget: Banner <= 5 Primitive, Voegel 2 Dreiecke je Vogel
// (max. 6 Voegel), Bus 7 Boxen, Zug 3 Wagen a 3 Boxen + Licht.
#ifndef GTA_LIVING_WORLD_H
#define GTA_LIVING_WORLD_H

#include <math.h>
#include <string.h>

#define LW_PI 3.14159265f
#define LW_MAX_ZONES 12
#define LW_MAX_NODES 24
#define LW_MAX_VEHICLES 6
#define LW_MAX_EXTRAS 3
#define LW_BIRD_COUNT 6

#define LW_BANNER_DURATION 2.8f
#define LW_BANNER_COOLDOWN 4.0f
#define LW_BANNER_FADE_IN 0.45f
#define LW_BANNER_FADE_OUT 0.65f
#define LW_BANNER_X_RIGHT 632.0f
#define LW_BANNER_W 304.0f
#define LW_BANNER_Y 304.0f
#define LW_BANNER_H 34.0f
#define LW_FOCAL 415.0f

// Zonen-IDs (Standard-Tabelle; eigene Tabellen duerfen eigene IDs
// vergeben, solange lwZoneAt/lwZoneName aus denselben Eintraegen
// lesen).
#define LW_ZONE_NONE (-1)
#define LW_ZONE_LAB 0
#define LW_ZONE_REHHAGEN 1
#define LW_ZONE_HAUPTSTRASSE 2
#define LW_ZONE_B68_GEWERBE 3
#define LW_ZONE_ANSCHLUSS 4
#define LW_ZONE_BAHNHOF 5
#define LW_ZONE_SPARKASSE 6
#define LW_ZONE_BAUMARKT 7
#define LW_ZONE_NAHVERSORGER 8
#define LW_ZONE_TANKSTELLE 9
#define LW_ZONE_PRIVATHAUS 10
#define LW_ZONE_COUNT 11

// Portal-Innenraeume (portalInterior 0..4) -> Zonen-ID.
static int lwZoneForPortal(int portalInterior) {
    if (portalInterior == 0) return LW_ZONE_SPARKASSE;
    if (portalInterior == 1) return LW_ZONE_BAUMARKT;
    if (portalInterior == 2) return LW_ZONE_NAHVERSORGER;
    if (portalInterior == 3) return LW_ZONE_TANKSTELLE;
    if (portalInterior == 4) return LW_ZONE_PRIVATHAUS;
    return LW_ZONE_NONE;
}

// Strassenarten des Multi-Road-Graphen (Tempo-Standardwerte unten).
#define LW_ROAD_DORF 0
#define LW_ROAD_B68 1
#define LW_ROAD_B218 2
#define LW_ROAD_RAMPE 3

static float lwRoadSpeedMps(int roadKind) {
    if (roadKind == LW_ROAD_B68) return 60.0f / 3.6f; // 351-tempo: vorher 70 km/h
    if (roadKind == LW_ROAD_B218) return 55.0f / 3.6f; // 351-tempo: vorher 65 km/h
    if (roadKind == LW_ROAD_RAMPE) return 20.0f / 3.6f; // 351-tempo: vorher 30 km/h
    return 30.0f / 3.6f; // Dorf (351-tempo: vorher 35 km/h)
}

// Ereignisarten fuer den optionalen Host-Callback (Log/Sound).
#define LW_EV_ZONE 1
#define LW_EV_BUS_STOP 2
#define LW_EV_BUS_DEPART 3
#define LW_EV_BUS_DOOR 4
#define LW_EV_TRAIN_ARRIVE 5
#define LW_EV_TRAIN_DEPART 6
#define LW_EV_TRAIN_HORN 7

typedef void (*LwEventFn)(void *user, int kind, float a, float b);
typedef void (*LwQuadFn)(void *user, float x, float y, float w, float h,
                         int r, int g, int b, int a);
// Text rechtsbuendig auf rightX; Rueckgabe = gezeichnete Breite.
typedef float (*LwTextFn)(void *user, float rightX, float y,
                          const char *text, int r, int g, int b,
                          float scale);
typedef void (*LwTriFn)(void *user, float x1, float y1, float x2,
                        float y2, float x3, float y3, int r, int g,
                        int b);

struct LwZoneDef {
    int id;
    const char *name;
    float x0, x1, y0, y1;       // Haupt-Rechteck (inklusiv)
    int hasRect2;
    float x0b, x1b, y0b, y1b;   // optionales zweites Rechteck
};

struct LwRouteNode {
    float x, y;
    float speedLimit; // m/s auf dem Weg zu diesem Knoten
    int roadKind;
    int next;         // Folgeknoten, -1 = Routenende
    int isStop;       // Bushaltestelle (nur Linienbus haelt)
    float dwell;      // Haltedauer in Sekunden
};

struct LwVehicle {
    int active;
    float x, y, yaw, speed, cruise;
    int nodeIdx;      // Knoten, der gerade angefahren wird
    int routeStart;   // Startknoten fuer Schleifen
    int loop;
    float halfLen;    // halbe Fahrzeuglaenge (Bremsabstand)
    int blocked;
    int meshId;       // Host setzt die Mesh-ID (Modul kennt keine)
};

#define LW_BUS_DRIVE 0
#define LW_BUS_APPROACH 1
#define LW_BUS_DWELL 2

struct LwBus {
    float x, y, yaw, speed, cruise, halfLen;
    int nodeIdx;
    int mode;
    float dwellT, dwellTotal;
    int blocked, hazard, doorOpen;
    int hornPulse, doorPulse, stopPulse;
    int paxAboard;    // 1 = wartende Fahrgaeste schon eingestiegen
    float boarding;   // 0..1 Fortschritt waehrend des Halts
    float stopX, stopY;
};

#define LW_TRAIN_WAIT 0
#define LW_TRAIN_APPROACH 1
#define LW_TRAIN_DWELL 2
#define LW_TRAIN_DEPART 3
#define LW_TRAIN_PERIOD 95.0f
#define LW_TRAIN_DWELL_TIME 10.0f

struct LwTrain {
    float x, y, yaw, speed, cruise;
    int mode;
    float stationX, spawnX, exitX, trackY;
    float waitT, waitTotal, cycleT, dwellT;
    float carSpacing, carLen;
    int visible, hornPulse, bellPulse;
};

struct LwBird {
    float cx, cy, radius, height, angSpeed, phase;
    float ang, flapPhase, x, y, z, flap;
    int dirSign;
};

struct LwInput {
    float dt;
    float playerX, playerY;
    float bulliX, bulliY;
    int bulliActive;
    int portalInterior; // -1 draussen, 0..4 Innenraum
    float hour;         // 0..24
    int weather;        // 0 klar, 1 bewoelkt, 2 Regen
    int indoors;        // Halle oder Portal-Innenraum (fuer Voegel)
    float extraX[LW_MAX_EXTRAS];
    float extraY[LW_MAX_EXTRAS];
    float extraHalfLen; // Host-Fahrzeuge (z. B. Stadtleben-Autos)
    int numExtra;
};

struct LwState {
    LwZoneDef zones[LW_MAX_ZONES];
    int numZones;
    int fallbackZone;
    int zone;
    int bannerZone;
    float bannerAge, bannerCooldown;
    int bannerShown, bannerSuppressed;
    LwRouteNode nodes[LW_MAX_NODES];
    int numNodes;
    LwVehicle vehicles[LW_MAX_VEHICLES];
    LwBus bus;
    LwTrain train;
    LwBird birds[LW_BIRD_COUNT];
    int birdsActive;
    float rushFactor, lampGlow, windowGlow;
    float elapsed;
    unsigned int rng;
    LwEventFn eventFn;
    void *eventUser;
};

static void lwFireEvent(LwState *st, int kind, float a, float b) {
    if (st->eventFn != NULL) st->eventFn(st->eventUser, kind, a, b);
}

static void lwSetEventSink(LwState *st, LwEventFn fn, void *user) {
    st->eventFn = fn;
    st->eventUser = user;
}

static float lwClampf(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}
static int lwClampi(int v, int lo, int hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}
static int lwMixI(int a, int b, float t) {
    t = lwClampf(t, 0.0f, 1.0f);
    return lwClampi((int)((float)a + ((float)b - (float)a) * t + 0.5f),
                    0, 255);
}

// Winkel diffaenz in [-pi, pi] und Schritt begrenzen (Lenken).
static float lwAngleStep(float cur, float target, float maxStep) {
    float d = target - cur;
    float r;
    while (d > LW_PI) d -= 2.0f * LW_PI;
    while (d < -LW_PI) d += 2.0f * LW_PI;
    if (d > maxStep) r = cur + maxStep;
    else if (d < -maxStep) r = cur - maxStep;
    else r = cur + d;
    while (r > LW_PI) r -= 2.0f * LW_PI;
    while (r < -LW_PI) r += 2.0f * LW_PI;
    return r;
}

// Heading-Fehler in [-pi, pi] (fuer Kurvenbremsung).
static float lwHeadingError(float yaw, float want) {
    float d = want - yaw;
    while (d > LW_PI) d -= 2.0f * LW_PI;
    while (d < -LW_PI) d += 2.0f * LW_PI;
    return d;
}

// Zieltempo beim Annaehern: gap<=stopGap = Halt, sonst weich
// herunter (gleiche Bremkurve wie im Stadtleben-Modul).
static float lwBrakeTarget(float cruise, float gap, float stopGap) {
    float t;
    if (gap <= stopGap) return 0.0f;
    t = (gap - stopGap) * 1.15f;
    return t < cruise ? t : cruise;
}

static float lwApproachSpeed(float speed, float target, float dt,
                             float accel, float decel) {
    if (speed < target) {
        speed += accel * dt;
        return speed > target ? target : speed;
    }
    speed -= decel * dt;
    return speed < target ? target : speed;
}

// Berufsverkehr: morgens 07-09 und nachmittags 16-18 dicht
// (Faktor 1), mittags mittel, abends/nachts ruhig.
static float lwTrapezoid(float h, float r0, float r1, float f0,
                         float f1) {
    if (h <= r0 || h >= f1) return 0.0f;
    if (h < r1) return (h - r0) / (r1 - r0);
    if (h <= f0) return 1.0f;
    return 1.0f - (h - f0) / (f1 - f0);
}

static float lwRushFactor(float hour) {
    float h = hour;
    float morning, afternoon, v;
    while (h < 0.0f) h += 24.0f;
    while (h >= 24.0f) h -= 24.0f;
    morning = lwTrapezoid(h, 6.5f, 7.0f, 9.0f, 10.0f);
    afternoon = lwTrapezoid(h, 15.5f, 16.0f, 18.0f, 19.0f);
    v = morning > afternoon ? morning : afternoon;
    if (v > 0.0f) return 0.45f + 0.55f * v;
    if (h >= 10.0f && h < 15.5f) return 0.55f;
    if (h >= 19.0f && h < 21.5f) return 0.30f;
    return 0.18f;
}

// Abendlicht: Laternen/Fenster ab ~18:30 an, morgens bis ~06:30.
static float lwGlowForHour(float hour, int isLamp) {
    float h = hour;
    float evening, morning, v;
    while (h < 0.0f) h += 24.0f;
    while (h >= 24.0f) h -= 24.0f;
    evening = lwTrapezoid(h, 18.2f, 19.2f, 23.8f, 24.0f);
    morning = lwTrapezoid(h, 0.0f, 0.0f, 5.6f, 6.6f);
    if (h < 5.6f) morning = 1.0f;
    v = evening > morning ? evening : morning;
    if (h >= 19.2f && h <= 23.8f) v = 1.0f;
    if (!isLamp && v > 0.0f) v = 0.25f + 0.75f * v;
    return lwClampf(v, 0.0f, 1.0f);
}

static unsigned int lwRandNext(LwState *st) {
    st->rng = st->rng * 1664525u + 1013904223u;
    return (st->rng >> 8) & 0xffffffu;
}
static float lwRand01(LwState *st) {
    return (float)lwRandNext(st) / 16777216.0f;
}

// ---- Zonen -------------------------------------------------------
// Standard-Rechtecke der aktuellen Karte (Meter). Suchreihenfolge
// = Tabellenreihenfolge: Bahnhof/Anschluss vor Hauptstrasse, damit
// die Ostspitze nicht im Ortskern untergeht.
static void lwDefaultZones(LwState *st) {
    static const LwZoneDef defs[LW_ZONE_COUNT] = {
        {LW_ZONE_BAHNHOF, "BAHNHOF HESEPE",
         37.0f, 63.0f, -62.5f, -52.5f, 0, 0, 0, 0, 0},
        {LW_ZONE_ANSCHLUSS, "B218 / B68 ANSCHLUSSSTELLE",
         40.0f, 88.0f, -38.0f, -26.0f, 0, 0, 0, 0, 0},
        {LW_ZONE_B68_GEWERBE, "B68 GEWERBEGEBIET",
         14.0f, 36.5f, -28.6f, -18.0f, 0, 0, 0, 0, 0},
        {LW_ZONE_HAUPTSTRASSE, "HESEPE HAUPTSTRASSE",
         -88.0f, 40.0f, -36.8f, -28.6f, 0, 0, 0, 0, 0},
        {LW_ZONE_REHHAGEN, "IM REHHAGEN",
         -56.0f, 56.0f, -18.6f, -14.4f, 1,
         -2.0f, 2.0f, -29.5f, -12.5f},
        {LW_ZONE_LAB, "LAB BRAMSCHE-HESEPE",
         -14.5f, 14.5f, -12.5f, 9.5f, 0, 0, 0, 0, 0},
        {LW_ZONE_SPARKASSE, "SPARKASSE HESEPE",
         0, 0, 0, 0, 0, 0, 0, 0, 0},
        {LW_ZONE_BAUMARKT, "BAUMARKT", 0, 0, 0, 0, 0, 0, 0, 0, 0},
        {LW_ZONE_NAHVERSORGER, "NAHVERSORGER",
         0, 0, 0, 0, 0, 0, 0, 0, 0},
        {LW_ZONE_TANKSTELLE, "TANKSTELLE",
         0, 0, 0, 0, 0, 0, 0, 0, 0},
        {LW_ZONE_PRIVATHAUS, "PRIVATHAUS",
         0, 0, 0, 0, 0, 0, 0, 0, 0}
    };
    int i;
    st->numZones = LW_ZONE_COUNT;
    for (i = 0; i < LW_ZONE_COUNT; i++) st->zones[i] = defs[i];
    st->fallbackZone = LW_ZONE_REHHAGEN;
}

// Eigene Tabelle fuer die 1:1-Karte einsetzen (Kopie, kein Heap).
static void lwSetZoneTable(LwState *st, const LwZoneDef *defs,
                           int count, int fallbackZone) {
    int i;
    if (defs == NULL || count < 1) return;
    if (count > LW_MAX_ZONES) count = LW_MAX_ZONES;
    st->numZones = count;
    for (i = 0; i < count; i++) st->zones[i] = defs[i];
    st->fallbackZone = fallbackZone;
}

static int lwFindZone(const LwState *st, int id) {
    int i;
    for (i = 0; i < st->numZones; i++) {
        if (st->zones[i].id == id) return i;
    }
    return -1;
}

static const char *lwZoneName(const LwState *st, int id) {
    static const char *const kNames[LW_ZONE_COUNT] = {
        "LAB BRAMSCHE-HESEPE", "IM REHHAGEN", "HESEPE HAUPTSTRASSE",
        "B68 GEWERBEGEBIET", "B218 / B68 ANSCHLUSSSTELLE",
        "BAHNHOF HESEPE", "SPARKASSE HESEPE", "BAUMARKT",
        "NAHVERSORGER", "TANKSTELLE", "PRIVATHAUS"
    };
    int idx = lwFindZone(st, id);
    if (idx >= 0 && st->zones[idx].name != NULL) {
        return st->zones[idx].name;
    }
    if (id >= 0 && id < LW_ZONE_COUNT) return kNames[id];
    return "";
}

static int lwInRect(float x, float y, float x0, float x1, float y0,
                    float y1) {
    return x >= x0 && x <= x1 && y >= y0 && y <= y1;
}

// Zone aus Spielerposition + Portal-Index. Innenraum schlaegt
// alles; sonst erstes passendes Rechteck der Tabelle; sonst
// Fallback (noerdlich der Rehhagen-Linie: LAB, sonst Rehhagen).
static int lwZoneAt(const LwState *st, float x, float y,
                    int portalInterior) {
    int i, z;
    z = lwZoneForPortal(portalInterior);
    if (z != LW_ZONE_NONE) return z;
    for (i = 0; i < st->numZones; i++) {
        const LwZoneDef *d = &st->zones[i];
        if (lwInRect(x, y, d->x0, d->x1, d->y0, d->y1)) return d->id;
        if (d->hasRect2 && lwInRect(x, y, d->x0b, d->x1b, d->y0b,
                                    d->y1b)) {
            return d->id;
        }
    }
    if (y >= -13.5f && lwFindZone(st, LW_ZONE_LAB) >= 0) {
        return LW_ZONE_LAB;
    }
    if (lwFindZone(st, LW_ZONE_REHHAGEN) >= 0) {
        return LW_ZONE_REHHAGEN;
    }
    if (st->fallbackZone >= 0) return st->fallbackZone;
    return st->numZones > 0 ? st->zones[0].id : LW_ZONE_NONE;
}

// ---- Bezirks-Banner (GTA-Stil, unten rechts ueber dem Radar) -----
static float lwBannerAlpha(const LwState *st) {
    float age = st->bannerAge;
    if (st->bannerZone < 0 || age < 0.0f) return 0.0f;
    if (age >= LW_BANNER_DURATION) return 0.0f;
    if (age < LW_BANNER_FADE_IN) return age / LW_BANNER_FADE_IN;
    if (age > LW_BANNER_DURATION - LW_BANNER_FADE_OUT) {
        return (LW_BANNER_DURATION - age) / LW_BANNER_FADE_OUT;
    }
    return 1.0f;
}

// Seitlicher Versatz beim Ein-/Ausgleiten (Pixel nach rechts).
static float lwBannerOffsetX(const LwState *st) {
    float age = st->bannerAge;
    if (st->bannerZone < 0 || age < 0.0f) return 36.0f;
    if (age < LW_BANNER_FADE_IN) {
        return (1.0f - age / LW_BANNER_FADE_IN) * 36.0f;
    }
    if (age > LW_BANNER_DURATION - LW_BANNER_FADE_OUT) {
        float t = (age - (LW_BANNER_DURATION - LW_BANNER_FADE_OUT))
                / LW_BANNER_FADE_OUT;
        return t * 36.0f;
    }
    return 0.0f;
}

static void lwTickZones(LwState *st, const LwInput *in) {
    float dt = in->dt;
    int z;
    st->bannerAge += dt;
    st->bannerCooldown -= dt;
    z = lwZoneAt(st, in->playerX, in->playerY, in->portalInterior);
    if (z == st->zone) return;
    st->zone = z;
    lwFireEvent(st, LW_EV_ZONE, (float)z, 0.0f);
    if (st->bannerCooldown <= 0.0f
        && st->bannerAge >= LW_BANNER_DURATION) {
        st->bannerZone = z;
        st->bannerAge = 0.0f;
        st->bannerCooldown = LW_BANNER_COOLDOWN;
        st->bannerShown++;
    } else {
        // Anti-Flacker: Wechsel im Cooldown (oder waehrend ein
        // Banner laeuft) zeigt kein neues Banner.
        st->bannerSuppressed++;
    }
}

// Banner zeichnen: dunkle Karte mit Goldlinie, Text mit Schatten,
// rechtsbuendig ueber dem Radar (Radar-Oberkante y=346). Rueckgabe
// = Zahl der Quad-Aufrufe (Text separat gezaehlt beim Host).
static int lwDrawBanner(const LwState *st, LwQuadFn quadFn,
                        LwTextFn textFn, void *user) {
    float alpha = lwBannerAlpha(st);
    float slide = lwBannerOffsetX(st);
    const char *name;
    float px, rightX;
    int tr, tg, tb, n = 0;
    if (alpha <= 0.01f || quadFn == NULL) return 0;
    name = lwZoneName(st, st->bannerZone);
    px = LW_BANNER_X_RIGHT - LW_BANNER_W + slide;
    rightX = LW_BANNER_X_RIGHT - 10.0f + slide;
    quadFn(user, px, LW_BANNER_Y, LW_BANNER_W, LW_BANNER_H,
           12, 14, 20, (int)(alpha * 168.0f));
    n++;
    quadFn(user, px, LW_BANNER_Y + LW_BANNER_H - 2.0f, LW_BANNER_W,
           2.0f, 255, 205, 90, (int)(alpha * 235.0f));
    n++;
    quadFn(user, px, LW_BANNER_Y, LW_BANNER_W, 1.0f,
           255, 205, 90, (int)(alpha * 150.0f));
    n++;
    if (textFn != NULL) {
        tr = lwMixI(45, 255, alpha);
        tg = lwMixI(45, 214, alpha);
        tb = lwMixI(50, 95, alpha);
        textFn(user, rightX + 2.0f, LW_BANNER_Y + 11.0f, name,
               8, 8, 10, 1.35f);
        textFn(user, rightX, LW_BANNER_Y + 9.0f, name, tr, tg, tb,
               1.35f);
    }
    return n;
}

// ---- Multi-Road-Wegpunktgraph ------------------------------------
static int lwAddNode(LwState *st, float x, float y, int roadKind,
                     int next, int isStop, float dwell) {
    LwRouteNode *nd;
    if (st->numNodes >= LW_MAX_NODES) return -1;
    nd = &st->nodes[st->numNodes];
    nd->x = x;
    nd->y = y;
    nd->roadKind = roadKind;
    nd->speedLimit = lwRoadSpeedMps(roadKind);
    nd->next = next;
    nd->isStop = isStop;
    nd->dwell = dwell;
    return st->numNodes++;
}

// Fahrzeug an einem Startknoten einsetzen; es faehrt danach den
// Knoten next des Startknotens an (bei Schleifen endlos).
static int lwVehicleSpawn(LwState *st, int slot, int startNode,
                          float cruise, int loop) {
    LwVehicle *v;
    const LwRouteNode *nd;
    if (slot < 0 || slot >= LW_MAX_VEHICLES) return 0;
    if (startNode < 0 || startNode >= st->numNodes) return 0;
    nd = &st->nodes[startNode];
    v = &st->vehicles[slot];
    v->active = 1;
    v->x = nd->x;
    v->y = nd->y;
    v->yaw = nd->next >= 0
        ? atan2f(st->nodes[nd->next].y - nd->y,
                 st->nodes[nd->next].x - nd->x)
        : 0.0f;
    v->speed = cruise * 0.6f;
    v->cruise = cruise;
    v->nodeIdx = nd->next;
    v->routeStart = startNode;
    v->loop = loop;
    v->halfLen = 2.0f;
    v->blocked = 0;
    v->meshId = -1;
    return 1;
}

static void lwDefaultNodes(LwState *st) {
    int dorf, bus, b68;
    st->numNodes = 0;
    // Dorf-Runde: Hauptstrasse mit Wendeboegen an beiden Enden.
    dorf = st->numNodes;
    lwAddNode(st, -34.0f, -32.9f, LW_ROAD_DORF, dorf + 1, 0, 0.0f);
    lwAddNode(st, 34.0f, -32.9f, LW_ROAD_DORF, dorf + 2, 0, 0.0f);
    lwAddNode(st, 35.0f, -32.0f, LW_ROAD_DORF, dorf + 3, 0, 0.0f);
    lwAddNode(st, 34.0f, -31.1f, LW_ROAD_DORF, dorf + 4, 0, 0.0f);
    lwAddNode(st, -34.0f, -31.1f, LW_ROAD_DORF, dorf + 5, 0, 0.0f);
    lwAddNode(st, -35.0f, -32.0f, LW_ROAD_DORF, dorf + 0, 0, 0.0f);
    // Bus-Loop: gleiche Strasse, groesserer Radius, Halt (Knoten 4
    // der Busfolge) direkt vor dem LAB-Torweg auf der Westspur.
    bus = st->numNodes;
    lwAddNode(st, -52.0f, -32.9f, LW_ROAD_DORF, bus + 1, 0, 0.0f);
    lwAddNode(st, 52.0f, -32.9f, LW_ROAD_DORF, bus + 2, 0, 0.0f);
    lwAddNode(st, 53.4f, -32.0f, LW_ROAD_DORF, bus + 3, 0, 0.0f);
    lwAddNode(st, 52.0f, -31.1f, LW_ROAD_DORF, bus + 4, 0, 0.0f);
    lwAddNode(st, 4.5f, -31.1f, LW_ROAD_DORF, bus + 5, 1, 12.0f);
    lwAddNode(st, -52.0f, -31.1f, LW_ROAD_DORF, bus + 6, 0, 0.0f);
    lwAddNode(st, -53.4f, -32.0f, LW_ROAD_DORF, bus + 0, 0, 0.0f);
    // B68-Oststamm + Anschlussknoten (1:1-Vorbereitung; die
    // Asphaltflaeche der Hauptstrasse reicht bis x=+-88).
    b68 = st->numNodes;
    lwAddNode(st, 60.0f, -32.9f, LW_ROAD_B68, b68 + 1, 0, 0.0f);
    lwAddNode(st, 88.0f, -32.9f, LW_ROAD_B68, b68 + 2, 0, 0.0f);
    lwAddNode(st, 96.0f, -32.0f, LW_ROAD_B218, b68 + 3, 0, 0.0f);
    lwAddNode(st, 96.0f, -10.0f, LW_ROAD_B218, b68 + 4, 0, 0.0f);
    lwAddNode(st, 96.0f, 30.0f, LW_ROAD_B218, -1, 0, 0.0f);
    // Rampen/Verbinder Hauptstrasse <-> Ringstrassen Im Rehhagen.
    lwAddNode(st, 38.0f, -24.4f, LW_ROAD_RAMPE, st->numNodes + 1,
              0, 0.0f);
    lwAddNode(st, 38.0f, -16.5f, LW_ROAD_RAMPE, -1, 0, 0.0f);
    lwAddNode(st, -30.0f, -24.4f, LW_ROAD_RAMPE, st->numNodes + 1,
              0, 0.0f);
    lwAddNode(st, -30.0f, -16.5f, LW_ROAD_RAMPE, -1, 0, 0.0f);
}

// Kleinster freier Abstand vorne (Mitte zu Fronten), 999 = frei.
// skipVeh: eigener Slot der generischen Fahrzeuge (-1 = keiner);
// includeBus schaltet den Linienbus als Hindernis dazu.
static float lwObstacleGap(const LwState *st, const LwInput *in,
                           float x, float y, float yaw,
                           float halfLen, float lookahead,
                           int skipVeh, int includeBus) {
    float fx = cosf(yaw), fy = sinf(yaw);
    float best = 999.0f;
    int i;
    float fwd, lat, gap, ehl;
    ehl = in->extraHalfLen > 0.1f ? in->extraHalfLen : 1.9f;
    // Spieler (nur draussen), Heim-Bulli, Host-Fahrzeuge.
    for (i = -1; i < in->numExtra; i++) {
        float ox, oy, ohl;
        if (i == -1) {
            if (in->indoors) continue;
            ox = in->playerX; oy = in->playerY; ohl = 0.4f;
        } else {
            ox = in->extraX[i]; oy = in->extraY[i]; ohl = ehl;
        }
        fwd = (ox - x) * fx + (oy - y) * fy;
        lat = -(ox - x) * fy + (oy - y) * fx;
        if (fwd > 0.0f && fwd < halfLen + lookahead + ohl
            && lat > -1.7f && lat < 1.7f) {
            gap = fwd - halfLen - ohl;
            if (gap < best) best = gap;
        }
    }
    if (in->bulliActive) {
        fwd = (in->bulliX - x) * fx + (in->bulliY - y) * fy;
        lat = -(in->bulliX - x) * fy + (in->bulliY - y) * fx;
        if (fwd > 0.0f && fwd < halfLen + lookahead
            && lat > -1.8f && lat < 1.8f) {
            gap = fwd - halfLen - 2.0f;
            if (gap < best) best = gap;
        }
    }
    for (i = 0; i < LW_MAX_VEHICLES; i++) {
        const LwVehicle *v = &st->vehicles[i];
        if (i == skipVeh || !v->active) continue;
        fwd = (v->x - x) * fx + (v->y - y) * fy;
        lat = -(v->x - x) * fy + (v->y - y) * fx;
        if (fwd > 0.0f && fwd < halfLen + lookahead + v->halfLen
            && lat > -1.7f && lat < 1.7f) {
            gap = fwd - halfLen - v->halfLen;
            if (gap < best) best = gap;
        }
    }
    if (includeBus) {
        fwd = (st->bus.x - x) * fx + (st->bus.y - y) * fy;
        lat = -(st->bus.x - x) * fy + (st->bus.y - y) * fx;
        if (fwd > 0.0f
            && fwd < halfLen + lookahead + st->bus.halfLen
            && lat > -1.9f && lat < 1.9f) {
            gap = fwd - halfLen - st->bus.halfLen;
            if (gap < best) best = gap;
        }
    }
    return best;
}

static float lwNodeDist(float x, float y, float nx, float ny) {
    float dx = nx - x, dy = ny - y;
    return sqrtf(dx * dx + dy * dy);
}

static void lwTickVehicle(LwState *st, const LwInput *in, int slot) {
    LwVehicle *v = &st->vehicles[slot];
    const LwRouteNode *nd;
    float dx, dy, dist, target, limit, gap, look;
    if (!v->active) return;
    if (v->nodeIdx < 0 || v->nodeIdx >= st->numNodes) {
        if (v->loop && v->routeStart >= 0
            && v->routeStart < st->numNodes) {
            v->nodeIdx = st->nodes[v->routeStart].next;
        } else {
            v->active = 0;
            v->speed = 0.0f;
            return;
        }
    }
    if (v->nodeIdx < 0) { v->active = 0; v->speed = 0.0f; return; }
    nd = &st->nodes[v->nodeIdx];
    dx = nd->x - v->x;
    dy = nd->y - v->y;
    dist = sqrtf(dx * dx + dy * dy);
    v->yaw = lwAngleStep(v->yaw, atan2f(dy, dx),
                         (0.5f + v->speed * 0.07f) * in->dt * 3.0f); // 351-tempo: Lenkrate ruhiger (vorher 0,12)
    limit = nd->speedLimit > 0.1f ? nd->speedLimit : v->cruise;
    target = v->cruise < limit ? v->cruise : limit;
    // Tageszeit: Berufsverkehr etwas dichter/schneller begrenzt,
    // nachts ruhiger (Faktor aus lwRushFactor).
    target *= 0.55f + 0.45f * st->rushFactor;
    look = 3.0f + v->speed * 1.1f;
    gap = lwObstacleGap(st, in, v->x, v->y, v->yaw, v->halfLen,
                        look, slot, 1);
    v->blocked = gap < 2.5f ? 1 : 0;
    if (gap < 900.0f) {
        float bt = lwBrakeTarget(target, gap, 1.1f);
        if (bt < target) target = bt;
    }
    // Kurven kurz ab dem Kern: scharfes Ziel bremst mit.
    {
        float want = atan2f(dy, dx);
        float d = want - v->yaw;
        while (d > LW_PI) d -= 2.0f * LW_PI;
        while (d < -LW_PI) d += 2.0f * LW_PI;
        if (d > 0.7f || d < -0.7f) {
            if (target > 2.5f) target = 2.5f;
        }
    }
    v->speed = lwApproachSpeed(v->speed, target, in->dt, 2.6f, 6.0f); // 351-tempo: vorher 3,5/7,0
    v->x += cosf(v->yaw) * v->speed * in->dt;
    v->y += sinf(v->yaw) * v->speed * in->dt;
    if (dist < 1.5f) {
        v->nodeIdx = nd->next;
        if (v->nodeIdx < 0 && v->loop) {
            v->nodeIdx = st->nodes[v->routeStart].next;
        }
    }
}

static void lwTickTraffic(LwState *st, const LwInput *in) {
    int i;
    for (i = 0; i < LW_MAX_VEHICLES; i++) {
        lwTickVehicle(st, in, i);
    }
}

// ---- Linienbus HESEPE LAB ----------------------------------------
// Einsetzen an einem Startknoten der Busfolge (Standard: Knoten 6
// der Standardtabelle). Haelt an jedem isStop-Knoten der Folge.
static int lwBusInit(LwState *st, int startNode) {
    LwBus *b = &st->bus;
    const LwRouteNode *nd;
    if (startNode < 0 || startNode >= st->numNodes) return 0;
    nd = &st->nodes[startNode];
    b->x = nd->x;
    b->y = nd->y;
    b->yaw = nd->next >= 0
        ? atan2f(st->nodes[nd->next].y - nd->y,
                 st->nodes[nd->next].x - nd->x)
        : 0.0f;
    b->speed = 5.0f;
    b->cruise = 7.5f; // 351-tempo: Bus 27,0 statt 30,6 km/h
    b->halfLen = 5.2f;
    b->nodeIdx = nd->next;
    b->mode = LW_BUS_DRIVE;
    b->dwellT = 0.0f;
    b->dwellTotal = 12.0f;
    b->blocked = 0;
    b->hazard = 0;
    b->doorOpen = 0;
    b->hornPulse = 0;
    b->doorPulse = 0;
    b->stopPulse = 0;
    b->paxAboard = 0;
    b->boarding = 0.0f;
    b->stopX = nd->x;
    b->stopY = nd->y;
    {
        int idx = startNode;
        int guard = 0;
        while (idx >= 0 && idx < st->numNodes && guard < LW_MAX_NODES) {
            if (st->nodes[idx].isStop) {
                b->stopX = st->nodes[idx].x;
                b->stopY = st->nodes[idx].y;
                break;
            }
            idx = st->nodes[idx].next;
            guard++;
        }
    }
    return 1;
}

static void lwTickBus(LwState *st, const LwInput *in) {
    LwBus *b = &st->bus;
    const LwRouteNode *nd;
    float dx, dy, dist, target, gap, look;
    b->hornPulse = 0;
    b->doorPulse = 0;
    b->stopPulse = 0;
    if (b->nodeIdx < 0 || b->nodeIdx >= st->numNodes) return;
    nd = &st->nodes[b->nodeIdx];
    if (b->mode == LW_BUS_DWELL) {
        b->speed = 0.0f;
        b->hazard = 1;
        b->dwellT += in->dt;
        b->doorOpen = b->dwellT > 0.4f ? 1 : 0;
        b->boarding = lwClampf(b->dwellT / 8.0f, 0.0f, 1.0f);
        if (b->dwellT > 8.0f) b->paxAboard = 1;
        if (b->dwellT >= b->dwellTotal) {
            b->mode = LW_BUS_DRIVE;
            b->doorOpen = 0;
            b->hazard = 0;
            b->nodeIdx = nd->next;
            lwFireEvent(st, LW_EV_BUS_DEPART, b->x, b->y);
        }
        return;
    }
    dx = nd->x - b->x;
    dy = nd->y - b->y;
    dist = sqrtf(dx * dx + dy * dy);
    b->yaw = lwAngleStep(b->yaw, atan2f(dy, dx),
                         (0.5f + b->speed * 0.06f) * in->dt * 3.0f); // 351-tempo: Bus-Lenkrate ruhiger (vorher 0,10)
    // Halt naehert sich weich: Zieltempo aus dem Restweg.
    if (nd->isStop) {
        b->stopX = nd->x;
        b->stopY = nd->y;
        b->mode = dist < 14.0f ? LW_BUS_APPROACH : LW_BUS_DRIVE;
    } else if (b->mode == LW_BUS_APPROACH) {
        b->mode = LW_BUS_DRIVE;
    }
    target = b->cruise;
    if (nd->isStop && dist < 14.0f) {
        float creep = dist * 0.85f;
        if (creep < target) target = creep;
    }
    {
        float herr = lwHeadingError(b->yaw, atan2f(dy, dx));
        if ((herr > 0.55f || herr < -0.55f) && target > 2.4f) {
            target = 2.4f;
        }
    }
    look = 4.0f + b->speed * 1.2f;
    gap = lwObstacleGap(st, in, b->x, b->y, b->yaw, b->halfLen,
                        look, -1, 0);
    b->blocked = gap < 3.0f ? 1 : 0;
    if (gap < 900.0f) {
        float bt = lwBrakeTarget(target, gap, 1.2f);
        if (bt < target) target = bt;
    }
    b->hazard = (b->mode == LW_BUS_APPROACH && dist < 7.0f) ? 1 : 0;
    {
        float decel = b->blocked ? 6.5f : 4.0f; // 351-tempo: vorher 8,0/4,5
        b->speed = lwApproachSpeed(b->speed, target, in->dt,
                                   2.2f, decel);
    }
    b->x += cosf(b->yaw) * b->speed * in->dt;
    b->y += sinf(b->yaw) * b->speed * in->dt;
    if (nd->isStop && !b->blocked && dist < 0.45f
        && b->speed < 0.8f) {
        b->mode = LW_BUS_DWELL;
        b->dwellT = 0.0f;
        b->dwellTotal = nd->dwell > 0.5f ? nd->dwell : 12.0f;
        b->speed = 0.0f;
        b->hazard = 1;
        b->doorOpen = 0;
        b->boarding = 0.0f;
        b->paxAboard = 0;
        b->stopPulse = 1;
        b->doorPulse = 1;
        lwFireEvent(st, LW_EV_BUS_STOP, b->x, b->y);
        lwFireEvent(st, LW_EV_BUS_DOOR, b->x, b->y);
        return;
    }
    if (dist < 2.2f && !nd->isStop) {
        b->nodeIdx = nd->next;
    }
}

// Wartende/einsteigende Fahrgaeste (Slots 0..1): vor der Ankunft
// am Gehweg an der Haltestelle, im Halt zur Tuer (rechte Seite).
// Sichtbar, bis sie eingestiegen sind (paxAboard).
static int lwBusPassengerPos(const LwState *st, int slot, float *ox,
                             float *oy) {
    const LwBus *b = &st->bus;
    float fx, fy, rx, ry, wlat, along, t;
    float waitX, waitY, doorX, doorY;
    if (st->bus.paxAboard) return 0;
    if (slot < 0 || slot > 1) return 0;
    fx = cosf(b->yaw);
    fy = sinf(b->yaw);
    rx = fy;
    ry = -fx;
    // Warteposition: Gehweg neben der Haltestelle (Bus steht bei
    // Ankunft schon am Stop-Punkt, vorher die Knotenposition).
    wlat = 2.0f;
    along = slot == 0 ? -1.5f : 1.4f;
    if (b->mode == LW_BUS_DWELL || b->mode == LW_BUS_APPROACH) {
        waitX = b->stopX + rx * wlat + fx * along * 0.4f;
        waitY = b->stopY + ry * wlat + fy * along * 0.4f;
    } else {
        waitX = b->stopX + along;
        waitY = b->stopY + 2.0f;
    }
    doorX = b->x + fx * 3.4f + rx * 1.55f;
    doorY = b->y + fy * 3.4f + ry * 1.55f;
    t = b->mode == LW_BUS_DWELL ? b->boarding : 0.0f;
    *ox = waitX + (doorX - waitX) * t;
    *oy = waitY + (doorY - waitY) * t;
    return 1;
}

// ---- Regionalzug RB18 --------------------------------------------
// 3 Wagen (Triebwagen, Mittelwagen, Steuerwagen), gerade Strecke
// in +x-Richtung. spawnX -> stationX (Halt 10 s) -> exitX; danach
// Warten, bis der 95-s-Fahrplan die naechste Einfahrt ausloest.
static void lwTrainInit(LwState *st) {
    LwTrain *t = &st->train;
    t->trackY = -60.5f;
    t->stationX = 50.0f;
    t->spawnX = -95.0f;
    t->exitX = 150.0f;
    t->x = t->spawnX;
    t->y = t->trackY;
    t->yaw = 0.0f;
    t->speed = 0.0f;
    t->cruise = 12.0f; // 351-tempo: Zug 43,2 statt 50,4 km/h
    t->mode = LW_TRAIN_WAIT;
    t->waitT = 0.0f;
    t->waitTotal = 6.0f;
    t->cycleT = 0.0f;
    t->dwellT = 0.0f;
    t->carSpacing = 10.8f;
    t->carLen = 10.2f;
    t->visible = 0;
    t->hornPulse = 0;
    t->bellPulse = 0;
}

static void lwTickTrain(LwState *st, const LwInput *in) {
    LwTrain *t = &st->train;
    float dt = in->dt;
    float dist, target;
    t->hornPulse = 0;
    t->bellPulse = 0;
    if (t->mode == LW_TRAIN_WAIT) {
        t->visible = 0;
        t->speed = 0.0f;
        t->waitT += dt;
        if (t->waitT >= t->waitTotal) {
            t->mode = LW_TRAIN_APPROACH;
            t->x = t->spawnX;
            t->y = t->trackY;
            t->yaw = 0.0f;
            t->speed = 4.0f;
            t->cycleT = 0.0f;
            t->dwellT = 0.0f;
            t->visible = 1;
        }
        return;
    }
    t->cycleT += dt;
    t->visible = 1;
    if (t->mode == LW_TRAIN_DWELL) {
        t->speed = 0.0f;
        t->dwellT += dt;
        if (t->dwellT >= LW_TRAIN_DWELL_TIME) {
            t->mode = LW_TRAIN_DEPART;
            t->hornPulse = 1;
            lwFireEvent(st, LW_EV_TRAIN_HORN, t->x, t->y);
            lwFireEvent(st, LW_EV_TRAIN_DEPART, t->x, t->y);
        }
        return;
    }
    if (t->mode == LW_TRAIN_APPROACH) {
        dist = t->stationX - t->x;
        target = t->cruise;
        if (dist < 25.0f) {
            float creep = dist * 0.55f;
            if (creep < 0.0f) creep = 0.0f;
            if (creep < target) target = creep;
        }
        t->speed = lwApproachSpeed(t->speed, target, dt, 3.0f, 4.0f);
        t->x += t->speed * dt;
        t->y = t->trackY;
        if (dist < 0.6f && t->speed < 1.2f) {
            t->mode = LW_TRAIN_DWELL;
            t->dwellT = 0.0f;
            t->speed = 0.0f;
            t->bellPulse = 1;
            lwFireEvent(st, LW_EV_TRAIN_ARRIVE, t->x, t->y);
        }
        return;
    }
    // DEPART: weich beschleunigen bis zur Ausfahrt, dann parken
    // (unsichtbar) und Restzeit bis zum 95-s-Takt warten.
    t->speed = lwApproachSpeed(t->speed, t->cruise, dt, 2.5f, 4.0f);
    t->x += t->speed * dt;
    t->y = t->trackY;
    if (t->x >= t->exitX) {
        float rest = LW_TRAIN_PERIOD - t->cycleT;
        t->mode = LW_TRAIN_WAIT;
        t->waitT = 0.0f;
        t->waitTotal = rest < 5.0f ? 5.0f : rest;
        t->visible = 0;
        t->speed = 0.0f;
        t->x = t->spawnX;
    }
}

// Wagenmitte: Wagen 0 = Triebwagen (Front), 1 = Mitte, 2 = Steuer.
static void lwTrainCarPos(const LwState *st, int car, float *ox,
                          float *oy) {
    const LwTrain *t = &st->train;
    float back = (float)(car - 1) * t->carSpacing;
    *ox = t->x - cosf(t->yaw) * back;
    *oy = t->y - sinf(t->yaw) * back;
}

// ---- Himmelsvoegel + Tageszeit -----------------------------------
static int lwBirdsActive(float hour, int weather, int indoors) {
    float h = hour;
    while (h < 0.0f) h += 24.0f;
    while (h >= 24.0f) h -= 24.0f;
    if (indoors) return 0;
    if (weather == 2) return 0;
    return h >= 6.0f && h <= 20.0f ? 1 : 0;
}

static void lwInitBirds(LwState *st) {
    static const float cx[LW_BIRD_COUNT] = {0.0f, -20.0f, 25.0f,
                                             10.0f, -35.0f, 40.0f};
    static const float cy[LW_BIRD_COUNT] = {-30.0f, -25.0f, -35.0f,
                                             -15.0f, -40.0f, -20.0f};
    static const float rad[LW_BIRD_COUNT] = {16.0f, 21.0f, 14.0f,
                                              24.0f, 18.0f, 26.0f};
    static const float hgt[LW_BIRD_COUNT] = {19.0f, 23.0f, 17.0f,
                                              25.0f, 20.0f, 22.0f};
    int i;
    for (i = 0; i < LW_BIRD_COUNT; i++) {
        LwBird *b = &st->birds[i];
        b->cx = cx[i];
        b->cy = cy[i];
        b->radius = rad[i];
        b->height = hgt[i];
        b->angSpeed = 0.16f + (float)i * 0.025f;
        b->phase = (float)i * 1.93f;
        b->ang = (float)i * 1.11f;
        b->flapPhase = (float)i * 0.9f;
        b->dirSign = i % 2 == 0 ? 1 : -1;
        b->x = b->cx + b->radius;
        b->y = b->cy;
        b->z = b->height;
        b->flap = 0.0f;
    }
}

static void lwTickBirds(LwState *st, const LwInput *in) {
    int i;
    st->birdsActive = lwBirdsActive(in->hour, in->weather,
                                    in->indoors);
    if (!st->birdsActive) return;
    for (i = 0; i < LW_BIRD_COUNT; i++) {
        LwBird *b = &st->birds[i];
        b->ang += (float)b->dirSign * b->angSpeed * in->dt;
        b->flapPhase += in->dt * 7.0f;
        b->x = b->cx + cosf(b->ang) * b->radius;
        b->y = b->cy + sinf(b->ang) * b->radius;
        b->z = b->height + sinf(b->ang * 2.0f + b->phase) * 1.6f;
        b->flap = sinf(b->flapPhase);
    }
}

// Voegel als V-Silhouetten: 2 Dreiecke je Vogel (640x448, Fokus
// wie im Sky-Modul). Rueckgabe = gezeichnete Dreiecke (max. 12).
static int lwDrawBirds(const LwState *st, LwTriFn triFn, void *user,
                       const float eye[3], const float fwd[3],
                       const float right[3], const float up[3]) {
    int i, n = 0;
    float dx, dy, dz, vx, vy, vz, sx, sy, wing, flapPx;
    if (!st->birdsActive || triFn == NULL) return 0;
    for (i = 0; i < LW_BIRD_COUNT; i++) {
        const LwBird *b = &st->birds[i];
        dx = b->x - eye[0];
        dy = b->y - eye[1];
        dz = b->z - eye[2];
        vx = dx * right[0] + dy * right[1] + dz * right[2];
        vy = dx * up[0] + dy * up[1] + dz * up[2];
        vz = dx * fwd[0] + dy * fwd[1] + dz * fwd[2];
        if (vz < 5.0f) continue;
        sx = 320.0f + LW_FOCAL * vx / vz;
        sy = 224.0f - LW_FOCAL * vy / vz;
        if (sx < -30.0f || sx > 670.0f || sy < -30.0f
            || sy > 478.0f) {
            continue;
        }
        wing = LW_FOCAL * 1.7f / vz;
        if (wing < 3.0f) wing = 3.0f;
        if (wing > 26.0f) wing = 26.0f;
        flapPx = wing * b->flap * 0.55f;
        // Linker Fluegel: Mitte, Spitze, Koerpermitte unten.
        triFn(user, sx, sy, sx - wing, sy - flapPx, sx, sy + 2.0f,
              35, 38, 45);
        n++;
        // Rechter Fluegel: Mitte, Koerpermitte, Spitze.
        triFn(user, sx, sy, sx, sy + 2.0f, sx + wing, sy - flapPx,
              35, 38, 45);
        n++;
    }
    return n;
}

static void lwTickDay(LwState *st, const LwInput *in) {
    st->rushFactor = lwRushFactor(in->hour);
    st->lampGlow = lwGlowForHour(in->hour, 1);
    st->windowGlow = lwGlowForHour(in->hour, 0);
}

// ---- Gesamtzustand + Master-Tick -------------------------------
static void lwInputInit(LwInput *in) {
    memset(in, 0, sizeof(*in));
    in->dt = 0.016f;
    in->playerX = 0.0f;
    in->playerY = 0.0f;
    in->bulliActive = 1;
    in->bulliX = -6.5f;
    in->bulliY = -15.5f;
    in->portalInterior = -1;
    in->hour = 10.5f;
    in->weather = 0;
    in->indoors = 0;
    in->extraHalfLen = 1.9f;
    in->numExtra = 0;
}

static void lwInitDefaultWorld(LwState *st) {
    int i;
    memset(st, 0, sizeof(*st));
    st->zone = LW_ZONE_NONE;
    st->bannerZone = LW_ZONE_NONE;
    st->bannerAge = 99.0f;
    st->bannerCooldown = 0.0f;
    st->rng = 1234567u;
    lwDefaultZones(st);
    lwDefaultNodes(st);
    // Dorf-Runde: zwei generische Fahrzeuge (Slots 0/1), Schleife.
    lwVehicleSpawn(st, 0, 0, 6.4f, 1); // 351-tempo: vorher 7,0 m/s (25,2 km/h)
    lwVehicleSpawn(st, 1, 3, 5.6f, 1); // 351-tempo: vorher 6,2 m/s (22,3 km/h)
    // Linienbus-Startknoten 6 (erste Busfolge), Zug + Voegel.
    lwBusInit(st, 6);
    lwTrainInit(st);
    lwInitBirds(st);
    st->rushFactor = lwRushFactor(10.5f);
    st->lampGlow = lwGlowForHour(10.5f, 1);
    st->windowGlow = lwGlowForHour(10.5f, 0);
    for (i = 0; i < LW_MAX_VEHICLES; i++) {
        if (i > 1) st->vehicles[i].meshId = -1;
    }
}

// Einzelner Bildschritt: Zonen/Banner, Tageszeit, Verkehr, Bus,
// Zug und Voegel. dt wird gegen Spikes auf 0.5 s begrenzt.
static void lwTick(LwState *st, const LwInput *in) {
    LwInput clamped;
    clamped = *in;
    clamped.dt = lwClampf(in->dt, 0.0f, 0.5f);
    if (clamped.numExtra > LW_MAX_EXTRAS) {
        clamped.numExtra = LW_MAX_EXTRAS;
    }
    if (clamped.numExtra < 0) clamped.numExtra = 0;
    st->elapsed += clamped.dt;
    lwTickZones(st, &clamped);
    lwTickDay(st, &clamped);
    lwTickTraffic(st, &clamped);
    lwTickBus(st, &clamped);
    lwTickTrain(st, &clamped);
    lwTickBirds(st, &clamped);
}

// ---- Selbsttest (reine Logik, Rueckgabe 1 = alles bestanden) ----
static int lwRunSelfTest(void) {
    LwState s;
    LwInput in;
    int i, steps, sawDwell, sawDepart, sawHorn, dwellSteps;
    float startX, startY, px, py;
    lwInitDefaultWorld(&s);
    lwInputInit(&in);
    in.playerX = 0.0f;
    in.playerY = 0.0f;
    in.bulliActive = 0;
    if (lwZoneAt(&s, 0.0f, 0.0f, -1) != LW_ZONE_LAB) return 0;
    if (lwZoneAt(&s, -42.0f, -16.5f, -1) != LW_ZONE_REHHAGEN) return 0;
    if (lwZoneAt(&s, 0.0f, -32.0f, -1) != LW_ZONE_HAUPTSTRASSE) {
        return 0;
    }
    if (lwZoneAt(&s, 20.0f, -25.0f, -1) != LW_ZONE_B68_GEWERBE) {
        return 0;
    }
    if (lwZoneAt(&s, 45.0f, -32.0f, -1) != LW_ZONE_ANSCHLUSS) return 0;
    if (lwZoneAt(&s, 50.0f, -58.0f, -1) != LW_ZONE_BAHNHOF) return 0;
    for (i = 0; i < 5; i++) {
        if (lwZoneAt(&s, 0.0f, 0.0f, i) != LW_ZONE_SPARKASSE + i) {
            return 0;
        }
    }
    if (!lwBirdsActive(10.0f, 0, 0) || lwBirdsActive(23.0f, 0, 0)
        || lwBirdsActive(10.0f, 2, 0) || lwBirdsActive(10.0f, 0, 1)) {
        return 0;
    }
    if (lwRushFactor(8.0f) < 0.99f || lwRushFactor(17.5f) < 0.99f) {
        return 0;
    }
    // Banner: erster Eintritt zeigt, Wechsel im Cooldown nicht.
    in.dt = 0.05f;
    lwTickZones(&s, &in);
    if (s.bannerShown != 1 || s.bannerZone != LW_ZONE_LAB) return 0;
    in.playerX = 0.0f;
    in.playerY = -32.0f;
    for (i = 0; i < 10; i++) lwTickZones(&s, &in);
    if (s.bannerSuppressed < 1) return 0;
    // Bus: bis nach dem Halt wieder fahren (Spieler weit weg).
    lwInitDefaultWorld(&s);
    lwInputInit(&in);
    in.dt = 0.05f;
    in.playerX = 0.0f;
    in.playerY = 80.0f;
    in.bulliActive = 0;
    sawDwell = 0;
    sawDepart = 0;
    dwellSteps = 0;
    for (steps = 0; steps < 8000 && !sawDepart; steps++) {
        int wasDwell = s.bus.mode == LW_BUS_DWELL;
        lwTick(&s, &in);
        if (s.bus.mode == LW_BUS_DWELL) {
            sawDwell = 1;
            dwellSteps++;
        }
        if (wasDwell && s.bus.mode == LW_BUS_DRIVE) sawDepart = 1;
    }
    if (!sawDwell || !sawDepart) return 0;
    if (dwellSteps < 200 || dwellSteps > 280) return 0;
    // Zug: Ankunft, 10-s-Halt, Horn bei Abfahrt (Spieler weit weg).
    lwInitDefaultWorld(&s);
    lwInputInit(&in);
    in.dt = 0.1f;
    in.playerX = 0.0f;
    in.playerY = 80.0f;
    in.bulliActive = 0;
    sawDwell = 0;
    sawHorn = 0;
    dwellSteps = 0;
    for (steps = 0; steps < 3000 && !sawHorn; steps++) {
        lwTick(&s, &in);
        if (s.train.mode == LW_TRAIN_DWELL) {
            sawDwell = 1;
            dwellSteps++;
        }
        if (s.train.hornPulse) sawHorn = 1;
    }
    if (!sawDwell || !sawHorn) return 0;
    if (dwellSteps < 90 || dwellSteps > 115) return 0;
    // Eigene Zone-Tabelle (1:1-Karte) wird ueber denselben Codepfad
    // gefunden und benannt wie die Standard-Tabelle.
    {
        static const LwZoneDef custom[2] = {
            {42, "TEST NORD", 100.0f, 200.0f, 100.0f, 200.0f,
             0, 0, 0, 0, 0},
            {43, "TEST SUED", -200.0f, -100.0f, -200.0f, -100.0f,
             0, 0, 0, 0, 0}
        };
        lwInitDefaultWorld(&s);
        lwSetZoneTable(&s, custom, 2, 43);
        if (lwZoneAt(&s, 150.0f, 150.0f, -1) != 42) return 0;
        if (lwZoneAt(&s, -150.0f, -150.0f, -1) != 43) return 0;
        if (strcmp(lwZoneName(&s, 42), "TEST NORD") != 0) return 0;
    }
    // Verkehr: Dorf-Fahrzeug bewegt sich entlang der Knotenfolge.
    lwInitDefaultWorld(&s);
    lwInputInit(&in);
    in.dt = 0.05f;
    in.playerX = 0.0f;
    in.playerY = 80.0f;
    in.bulliActive = 0;
    in.hour = 12.0f;
    startX = s.vehicles[0].x;
    startY = s.vehicles[0].y;
    for (steps = 0; steps < 60; steps++) lwTick(&s, &in);
    px = s.vehicles[0].x - startX;
    py = s.vehicles[0].y - startY;
    if (px * px + py * py < 9.0f) return 0;
    (void)lwNodeDist(startX, startY, 0.0f, 0.0f);
    (void)lwRand01(&s);
    return 1;
}

#endif // GTA_LIVING_WORLD_H
