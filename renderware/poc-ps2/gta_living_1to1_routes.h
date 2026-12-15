// Hesepe 1:1 Living Routes (PS2 EE, C++98): echte Bramsche-Hesepe-
// Koordinaten der 1600 m x 1600 m Welt als Verkehrsrouten, Linienbus
// HESEPE LAB und Regionalzug RB18 auf der echten Gleisstrecke.
// Reine Logik ohne Renderer-Abhaengigkeit: Der Host (main_ps2.cpp)
// tickt mit L1rInput und zeichnet die Zustaende ueber die L1rRef-
// Liste aus l1rCollectVisibleVehicles (Distanz-Cull, 260 m).
// Kein Heap, kein STL, keine Allokation in dieser Datei.
//
// Koordinatenquelle (1:1): hesepe_real_data.h aus dem Blueprint-
// Worktree (kHesepeRoads / kHesepeTrafficNodes / kHesepeZones).
// Die Wegpunkt-Polylines unten folgen exakt den Segment-Endpunkten
// dieser Tabelle: B68-Spine Typ 0 (Knoten 0..11), B218 Typ 1
// (Knoten 12..25), 2-Ohr-Rampen Typ 2, Ortskern Typ 3, Im-Rehhagen
// Typ 4, Gleis Typ 5. Ursprung (0,0) = Hallenmittelpunkt, x Ost,
// y Nord. Das Modul ist eigenstaendig (kein Include der Daten-
// tabelle), damit es auf der PS2 genauso gebaut wird wie auf dem
// Host; die Zahlen sind identisch zur Blueprint-Tabelle.
#ifndef GTA_LIVING_1TO1_ROUTES_H
#define GTA_LIVING_1TO1_ROUTES_H

#include <math.h>
#include <string.h>

#define L1R_PI 3.14159265f
#define L1R_MAX_VEHICLES 12
#define L1R_CULL_DIST 260.0f
#define L1R_LANE_OFFSET 1.5f

// Routen-IDs (Reihenfolge = kL1rRoutes).
#define L1R_ROUTE_B68_NS 0
#define L1R_ROUTE_B68_SN 1
#define L1R_ROUTE_B218 2
#define L1R_ROUTE_REHHAGEN 3
#define L1R_ROUTE_RAMPEN 4
#define L1R_ROUTE_ORTSKERN 5
#define L1R_ROUTE_COUNT 6

#define L1R_MODE_PINGPONG 0
#define L1R_MODE_LOOP 1

// Strassenarten (nur Anzeige/Tempo-Herkunft).
#define L1R_ROAD_DORF 0
#define L1R_ROAD_B68 1
#define L1R_ROAD_B218 2
#define L1R_ROAD_RAMPE 3
#define L1R_ROAD_ORTSKERN 4

// Fahrzeugarten der generischen Flotte.
#define L1R_VEH_PKW 0
#define L1R_VEH_LKW 1

// DrawItem-Arten fuer l1rCollectVisibleVehicles.
#define L1R_REF_VEHICLE 0
#define L1R_REF_BUS 1
#define L1R_REF_TRAIN 2

// Die echten 6 Hesepe-1:1-Zonen (Blueprint kHesepeZones, mit Prioritaet).
#define L1R_ZONE_LAB 0
#define L1R_ZONE_REHHAGEN 1
#define L1R_ZONE_GEWERBE 2
#define L1R_ZONE_ANSCHLUSS 3
#define L1R_ZONE_ORTSKERN 4
#define L1R_ZONE_BAHNHOF 5
#define L1R_ZONE_NONE (-1)
#define L1R_ZONE_COUNT 6
// Portal-Innenraeume (portalInterior 0..4) -> Zone 6..10.
#define L1R_ZONE_INTERIOR_BASE 6

// Bahnhof Hesepe: Gebaeude-Mittelpunkt aus kHesepeBuildings
// ({1080,-440,30,14,...}) und Gleis-Haltpunkt exakt auf dem
// Gleis-Segment (1152,-380)->(1145,-500) bei y=-440.
#define L1R_STATION_X 1080.0f
#define L1R_STATION_Y (-440.0f)
#define L1R_STATION_TRACK_X 1148.5f
#define L1R_STATION_TRACK_Y (-440.0f)
// Bahnuebergang B218 x Gleis: Schnitt der B218-Strecke
// (1200,-930)->(1280,-1040) mit dem Gleis (1185,-820)->(1225,-980).
#define L1R_CROSSING_X 1219.0f
#define L1R_CROSSING_Y (-956.0f)
#define L1R_CROSSING_RADIUS 280.0f

#define L1R_BUS_DWELL_TIME 10.0f
#define L1R_TRAIN_DWELL_TIME 10.0f
#define L1R_TRAIN_CRUISE 16.0f // 351-tempo: 57,6 statt 79,2 km/h
#define L1R_BUS_STOP_COUNT 4

// Ereignisarten fuer den optionalen Host-Callback (Log/Sound).
#define L1R_EV_ZONE 1
#define L1R_EV_BUS_STOP 2
#define L1R_EV_BUS_DEPART 3
#define L1R_EV_TRAIN_ARRIVE 4
#define L1R_EV_TRAIN_DEPART 5
#define L1R_EV_TRAIN_HORN 6
#define L1R_EV_CROSSING 7

typedef void (*L1rEventFn)(void *user, int kind, float a, float b);

struct L1rPoint {
    float x, y;
};

struct L1rRouteDef {
    const char *name;
    const L1rPoint *pts;
    int count;
    float speed;   // m/s, Routen-Tempo (68/60/38/30/32 km/h)
    int mode;      // L1R_MODE_PINGPONG oder L1R_MODE_LOOP
    int roadKind;
};

struct L1rVehicle {
    int active;
    int kind;        // L1R_VEH_PKW / L1R_VEH_LKW
    int routeIdx;
    int wpIdx;       // Zielwegpunkt
    int dir;         // +1 / -1 entlang der Polyline
    float x, y;      // Mittellinie (Anzeige: + Spurversatz)
    float yaw, speed, cruise, halfLen;
    float prevDist;  // Vorjahres-Abstand zum Ziel (Ueberfahrt)
    int blocked;
    int emergency;   // Notbremsung aktiv (Spieler/Bulli/Hindernis)
};

#define L1R_BUS_DRIVE 0
#define L1R_BUS_APPROACH 1
#define L1R_BUS_DWELL 2

struct L1rBusStopDef {
    int wpIdx;
    const char *name;
    float x, y;
    int paxLoad;     // einsteigende Fahrgaeste (Bahnhof: alle aus)
};

struct L1rBus {
    float x, y, yaw, speed, cruise, halfLen;
    int wpIdx, dir;
    int mode;
    float dwellT, dwellTotal, boarding;
    int blocked, hazard, doorOpen, emergency;
    int stopIdx;         // Haltestelle am Ziel (-1 = keine)
    int paxAboard;
    int stopsServed;     // Halte gesamt (beide Richtungen)
    unsigned int stopMask; // Bit je Haltestelle (0..3)
    int totalBoarded;
    float stopX, stopY;
    float prevDist;
};

#define L1R_TRAIN_RUN 0
#define L1R_TRAIN_DWELL 1
#define L1R_TRAIN_WAIT 2

struct L1rTrain {
    float x, y, yaw, speed, cruise;
    float s;            // Bogenlaenge ab Nordende des Gleises
    float totalLen;
    float stationS;
    int dir;            // +1 = Nord->Suedost, -1 = Rueckfahrt
    int mode;
    float dwellT, waitT, waitTotal;
    int visible, armed; // armed = Halt am Bahnhof noch ausstehend
    int hornPulse, bellPulse;
    int dwellCount;
    float dwellX, dwellY;
};

struct L1rInput {
    float dt;
    float playerX, playerY;
    float bulliX, bulliY;
    int bulliActive;
    int portalInterior; // -1 draussen, 0..4 Innenraum
};

struct L1rRef {
    int kind;  // L1R_REF_VEHICLE / _BUS / _TRAIN
    int slot;
};

struct L1rState {
    L1rVehicle vehicles[L1R_MAX_VEHICLES];
    L1rBus bus;
    L1rTrain train;
    int zone;
    float elapsed;
    int crossingActive;
    L1rEventFn eventFn;
    void *eventUser;
};

// ---- Echte 1:1-Routen (Segment-Endpunkte aus hesepe_real_data.h) --
// B68 Nord-Sued: Typ-0-Spine Knoten 0..11, Nord (912,450) -> Sued
// (790,-1150). 60 km/h als PKW-Tempo (351-tempo, vorher 68); LKW 13,9 m/s (50 km/h).
static const L1rPoint kL1rB68NsPts[] = {
    {912.0f, 450.0f}, {905.0f, 320.0f}, {888.0f, 170.0f},
    {875.0f, 85.0f}, {862.0f, 10.0f}, {828.0f, -160.0f},
    {788.0f, -320.0f}, {752.0f, -450.0f}, {730.0f, -540.0f},
    {748.0f, -700.0f}, {766.0f, -900.0f}, {790.0f, -1150.0f}
};
// B68 Sued-Nord: dieselbe Spine rueckwaerts (Gegenfahrbahn).
static const L1rPoint kL1rB68SnPts[] = {
    {790.0f, -1150.0f}, {766.0f, -900.0f}, {748.0f, -700.0f},
    {730.0f, -540.0f}, {752.0f, -450.0f}, {788.0f, -320.0f},
    {828.0f, -160.0f}, {862.0f, 10.0f}, {875.0f, 85.0f},
    {888.0f, 170.0f}, {905.0f, 320.0f}, {912.0f, 450.0f}
};
// B218 West-Ost: Typ 1 (Knoten 12..25) ueber die Anschlussstelle
// (730,-540) Richtung Ortskern/Osten. 50 km/h = 13,9 m/s (351-tempo, vorher 60).
static const L1rPoint kL1rB218Pts[] = {
    {-250.0f, -310.0f}, {-100.0f, -330.0f}, {80.0f, -365.0f},
    {260.0f, -405.0f}, {440.0f, -460.0f}, {600.0f, -505.0f},
    {730.0f, -540.0f}, {800.0f, -565.0f}, {880.0f, -600.0f},
    {960.0f, -650.0f}, {1040.0f, -720.0f}, {1120.0f, -820.0f},
    {1200.0f, -930.0f}, {1280.0f, -1040.0f}, {1350.0f, -1120.0f}
};
// Im Rehhagen Pendler: LAB-Zufahrt (0,-60) -> obere Rehhagen-
// Strasse Typ 4 -> B68 (888,170) -> suedlich -> Ortskern (1095,15).
// 30 km/h = 8,3 m/s (351-tempo, vorher 38), PingPong LAB <-> Ortskern.
static const L1rPoint kL1rRehhagenPts[] = {
    {0.0f, -60.0f}, {40.0f, -52.0f}, {80.0f, -40.0f},
    {260.0f, 25.0f}, {440.0f, 85.0f}, {620.0f, 140.0f},
    {760.0f, 165.0f}, {888.0f, 170.0f}, {875.0f, 85.0f},
    {862.0f, 10.0f}, {950.0f, -5.0f}, {1055.0f, -35.0f},
    {1095.0f, 15.0f}
};
// B68/B218 2-Ohr-Rampen-Schleife: Typ 2. West-Ohr ab (600,-505) um
// den Knoten (730,-540), Ost-Ohr bis (800,-565), Rueckfahrt ueber
// die B218 zum Start. Geschlossene Schleife, 27 km/h = 7,5 m/s (351-tempo, vorher 30).
static const L1rPoint kL1rRampenPts[] = {
    {600.0f, -505.0f}, {612.0f, -552.0f}, {602.0f, -602.0f},
    {616.0f, -650.0f}, {648.0f, -685.0f}, {692.0f, -688.0f},
    {718.0f, -655.0f}, {728.0f, -605.0f}, {730.0f, -540.0f},
    {775.0f, -500.0f}, {825.0f, -478.0f}, {865.0f, -482.0f},
    {885.0f, -510.0f}, {872.0f, -548.0f}, {835.0f, -565.0f},
    {800.0f, -565.0f}, {730.0f, -540.0f}
};
// Hesepe Ortskern Rundkurs: Typ-3-Strassen. Nordkopf Schule
// (1095,15), Oststrasse an der Kirche (1062,-175 Gebaeude) vorbei
// (1075,-210), Bahnhof-Spur (1080,-390)/(1120,-430) als Wendeschleife.
// 25 km/h = 6,9 m/s (351-tempo, vorher 32), geschlossene Schleife.
static const L1rPoint kL1rOrtskernPts[] = {
    {925.0f, -425.0f}, {950.0f, -325.0f}, {980.0f, -225.0f},
    {1015.0f, -125.0f}, {1055.0f, -35.0f}, {1095.0f, 15.0f},
    {1055.0f, -35.0f}, {1110.0f, -100.0f}, {1075.0f, -210.0f},
    {1040.0f, -320.0f}, {1020.0f, -350.0f}, {1080.0f, -390.0f},
    {1120.0f, -430.0f}, {1080.0f, -390.0f}, {1020.0f, -350.0f},
    {1010.0f, -430.0f}
};

static const L1rRouteDef kL1rRoutes[L1R_ROUTE_COUNT] = {
    {"B68 NORD-SUED", kL1rB68NsPts, 12, 16.7f, // 351-tempo: 60,1 km/h (vorher 19,0 m/s)
     L1R_MODE_PINGPONG, L1R_ROAD_B68},
    {"B68 SUED-NORD", kL1rB68SnPts, 12, 16.7f, // 351-tempo: 60,1 km/h (vorher 19,0 m/s)
     L1R_MODE_PINGPONG, L1R_ROAD_B68},
    {"B218 WEST-OST", kL1rB218Pts, 15, 13.9f, // 351-tempo: 50,0 km/h (vorher 16,5 m/s)
     L1R_MODE_PINGPONG, L1R_ROAD_B218},
    {"IM REHHAGEN PENDLER", kL1rRehhagenPts, 13, 8.3f, // 351-tempo: 29,9 km/h (vorher 10,5 m/s)
     L1R_MODE_PINGPONG, L1R_ROAD_DORF},
    {"B68/B218 2-OHR-RAMPEN-SCHLEIFE", kL1rRampenPts, 17, 7.5f, // 351-tempo: 27,0 km/h (vorher 8,3 m/s)
     L1R_MODE_LOOP, L1R_ROAD_RAMPE},
    {"HESEPE ORTSKERN RUNDKURS", kL1rOrtskernPts, 16, 6.9f, // 351-tempo: 24,8 km/h (vorher 8,8 m/s)
     L1R_MODE_LOOP, L1R_ROAD_ORTSKERN}
};

// Linienbus-Polyline LAB <-> Bahnhof (PingPong). Wegpunkt-Index =
// Haltestellen-Index in kL1rBusStops (0 LAB, 9 Gewerbe, 18 Kirche,
// 21 Bahnhof). Die Gewerbe-Haltestelle ist ein Stich (875,85)->
// (905,60) mit Rueckfahrt; Endpunkt ist die Bahnhof-Spur (1120,-430).
static const L1rPoint kL1rBusPts[] = {
    {0.0f, -60.0f}, {40.0f, -52.0f}, {80.0f, -40.0f},
    {260.0f, 25.0f}, {440.0f, 85.0f}, {620.0f, 140.0f},
    {760.0f, 165.0f}, {888.0f, 170.0f}, {875.0f, 85.0f},
    {905.0f, 60.0f}, {875.0f, 85.0f}, {862.0f, 10.0f},
    {828.0f, -160.0f}, {788.0f, -320.0f}, {860.0f, -365.0f},
    {925.0f, -425.0f}, {950.0f, -325.0f}, {980.0f, -225.0f},
    {1075.0f, -210.0f}, {1040.0f, -320.0f}, {1020.0f, -350.0f},
    {1080.0f, -390.0f}, {1120.0f, -430.0f}
};
static const int kL1rBusPtCount = 23;

static const L1rBusStopDef kL1rBusStops[L1R_BUS_STOP_COUNT] = {
    {0, "LAB-TOR", 0.0f, -60.0f, 3},
    {9, "B68 GEWERBE/SONDERPOSTEN", 905.0f, 60.0f, 1},
    {18, "HESEPE KIRCHE", 1075.0f, -210.0f, 2},
    {21, "BAHNHOF HESEPE", 1080.0f, -390.0f, 0}
};

// RB18-Gleis: Typ 5, Nord (1240,450) -> Suedost (1320,-1150),
// gekruemmt. Index 6 = Haltpunkt am Bahnhof (1148.5,-440).
static const L1rPoint kL1rRailPts[] = {
    {1240.0f, 450.0f}, {1228.0f, 300.0f}, {1212.0f, 140.0f},
    {1192.0f, -40.0f}, {1172.0f, -220.0f}, {1152.0f, -380.0f},
    {1148.5f, -440.0f}, {1145.0f, -500.0f}, {1158.0f, -660.0f},
    {1185.0f, -820.0f}, {1225.0f, -980.0f}, {1280.0f, -1100.0f},
    {1320.0f, -1150.0f}
};
static const int kL1rRailPtCount = 13;
static const int kL1rRailStationIdx = 6;

// ---- Kleine Helfer (wie gta_living_world.h, Zero Heap) ------------
static void l1rFireEvent(L1rState *st, int kind, float a, float b) {
    if (st->eventFn != NULL) st->eventFn(st->eventUser, kind, a, b);
}

static void l1rSetEventSink(L1rState *st, L1rEventFn fn, void *user) {
    st->eventFn = fn;
    st->eventUser = user;
}

static float l1rClampf(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

// Winkel in [-pi, pi] bringen.
static float l1rWrapAngle(float a) {
    while (a > L1R_PI) a -= 2.0f * L1R_PI;
    while (a < -L1R_PI) a += 2.0f * L1R_PI;
    return a;
}

// Lenkschritt zum Zielwinkel begrenzen.
static float l1rAngleStep(float cur, float target, float maxStep) {
    float d = l1rWrapAngle(target - cur);
    float r;
    if (d > maxStep) r = cur + maxStep;
    else if (d < -maxStep) r = cur - maxStep;
    else r = cur + d;
    return l1rWrapAngle(r);
}

// Zieltempo beim Annaehern an ein Hindernis: gap<=stopGap = Halt,
// sonst weich herunter. Zusaetzlich zur linearen Kurve die
// physikalische Bremsweg-Kurve sqrt(2*a*gap) mit a=5.5 m/s^2, damit
// auch ein B68-Fahrzeug mit 19 m/s vor einem Hindernis zum Stehen
// kommt statt darueber hinwegzufahren.
static float l1rBrakeTarget(float cruise, float gap, float stopGap) {
    float t, room;
    if (gap <= stopGap) return 0.0f;
    room = gap - stopGap;
    t = room * 1.15f;
    if (t > cruise) t = cruise;
    {
        float phys = sqrtf(6.4f * room); // a = 3.2 m/s^2 (Reserve)
        if (phys < t) t = phys;
    }
    return t;
}

static float l1rApproachSpeed(float speed, float target, float dt,
                              float accel, float decel) {
    if (speed < target) {
        speed += accel * dt;
        return speed > target ? target : speed;
    }
    speed -= decel * dt;
    return speed < target ? target : speed;
}

static float l1rDist2(float x1, float y1, float x2, float y2) {
    float dx = x2 - x1, dy = y2 - y1;
    return dx * dx + dy * dy;
}

static float l1rPtSegDist(float px, float py, float ax, float ay,
                          float bx, float by) {
    float dx = bx - ax, dy = by - ay;
    float ll = dx * dx + dy * dy;
    float t, cx, cy;
    if (ll <= 0.0f) return sqrtf(l1rDist2(px, py, ax, ay));
    t = ((px - ax) * dx + (py - ay) * dy) / ll;
    t = l1rClampf(t, 0.0f, 1.0f);
    cx = ax + dx * t;
    cy = ay + dy * t;
    return sqrtf(l1rDist2(px, py, cx, cy));
}

// Abstand zu einer Polyline (fuer Host-Tests/Debug, kein Heap).
static float l1rPolylineDist(float x, float y, const L1rPoint *pts,
                             int count, int loop) {
    float best = 1.0e9f;
    int i, n = loop ? count : count - 1;
    for (i = 0; i < n; i++) {
        int j = (i + 1) % count;
        float d = l1rPtSegDist(x, y, pts[i].x, pts[i].y,
                               pts[j].x, pts[j].y);
        if (d < best) best = d;
    }
    return best;
}

static int l1rFinite(float v) {
    return v == v && v > -1.0e30f && v < 1.0e30f;
}

// Spurposition: Mittellinie + Versatz rechts zur Fahrtrichtung.
static void l1rLanePos(float x, float y, float yaw, float off,
                       float *ox, float *oy) {
    *ox = x + sinf(yaw) * off;
    *oy = y - cosf(yaw) * off;
}

// ---- Zonen: die echten 6 Hesepe-1:1-Zonen --------------------------
// Rechtecke aus kHesepeZones (Blueprint). Pruefreihenfolge (eng vor
// weit): Bahnhof-Gebaeude eng, Gewerbe, Ortskern, Bahnhof/Felder
// weit, Anschlussstelle eng, LAB, Im Rehhagen. Fallback ausserhalb
// aller Rechtecke = Bahnhof & Felder (suedliche/offene Flaechen).
static int l1rZoneForPortal(int portalInterior) {
    if (portalInterior >= 0 && portalInterior <= 4) {
        return L1R_ZONE_INTERIOR_BASE + portalInterior;
    }
    return L1R_ZONE_NONE;
}

static const char *l1rZoneName(int id) {
    static const char *const kNames[11] = {
        "LAB-CAMPUS", "IM REHHAGEN", "GEWERBE B68",
        "B68/B218 ANSCHLUSS", "HESEPE ORTSKERN",
        "BAHNHOF & FELDER", "SPARKASSE HESEPE", "BAUMARKT",
        "NAHVERSORGER", "TANKSTELLE", "PRIVATHAUS"
    };
    if (id >= 0 && id < 11) return kNames[id];
    return "";
}

static int l1rInRect(float x, float y, float x0, float x1,
                     float y0, float y1) {
    return x >= x0 && x <= x1 && y >= y0 && y <= y1;
}

// Zone aus Position + Portal-Index. Innenraum schlaegt alles.
static int l1rZoneAt(float x, float y, int portalInterior) {
    int z = l1rZoneForPortal(portalInterior);
    if (z != L1R_ZONE_NONE) return z;
    // Bahnhof-Gebaeude {1080,-440,30,14} eng (vor Ortskern!).
    if (l1rInRect(x, y, 1040.0f, 1130.0f, -500.0f, -380.0f)) {
        return L1R_ZONE_BAHNHOF;
    }
    // Gewerbe B68 (Kern-Tabelle 880..1350, 0..450).
    if (l1rInRect(x, y, 930.0f, 1350.0f, 0.0f, 450.0f)) {
        return L1R_ZONE_GEWERBE;
    }
    // Ortskern (820..1180, -620..70).
    if (l1rInRect(x, y, 820.0f, 1180.0f, -620.0f, 70.0f)) {
        return L1R_ZONE_ORTSKERN;
    }
    // Bahnhof & Felder weit (1020..1350, -1150..-60).
    if (l1rInRect(x, y, 1020.0f, 1350.0f, -1150.0f, -60.0f)) {
        return L1R_ZONE_BAHNHOF;
    }
    // Anschlussstelle eng um den Knoten (730,-540).
    if (l1rInRect(x, y, 600.0f, 900.0f, -720.0f, -420.0f)) {
        return L1R_ZONE_ANSCHLUSS;
    }
    // LAB-Campus (Halle 0,0 + Ringstrasse).
    if (l1rInRect(x, y, -250.0f, 300.0f, -200.0f, 340.0f)) {
        return L1R_ZONE_LAB;
    }
    // Im Rehhagen (Wohngebiet West / Strassen Typ 4).
    if (l1rInRect(x, y, -250.0f, 880.0f, -320.0f, 340.0f)) {
        return L1R_ZONE_REHHAGEN;
    }
    return L1R_ZONE_BAHNHOF;
}

// ---- Hindernis-Abstand (Notbremsung vor Spieler/Bulli/Fahrzeugen) --
// Kleinster freier Abstand vorne (Mitte zu Fronten), 999 = frei.
// Alle Fahrzeuge werden in Spurposition (Mittellinie + Rechtsversatz)
// geprueft, damit Gegenverkehr auf der eigenen Fahrbahn vorbeifaehrt.
static float l1rObstacleGap(const L1rState *st, const L1rInput *in,
                            float x, float y, float yaw,
                            float halfLen, float lookahead,
                            int skipVeh, int includeBus,
                            int includeTrain) {
    float fx = cosf(yaw), fy = sinf(yaw);
    float sx, sy, best = 999.0f;
    int i;
    float fwd, lat, gap, ox, oy;
    l1rLanePos(x, y, yaw, L1R_LANE_OFFSET, &sx, &sy);
    if (in->portalInterior < 0) {
        fwd = (in->playerX - sx) * fx + (in->playerY - sy) * fy;
        lat = -(in->playerX - sx) * fy + (in->playerY - sy) * fx;
        if (fwd > 0.0f && fwd < halfLen + lookahead + 0.4f
            && lat > -1.9f && lat < 1.9f) {
            gap = fwd - halfLen - 0.4f;
            if (gap < best) best = gap;
        }
    }
    if (in->bulliActive) {
        fwd = (in->bulliX - sx) * fx + (in->bulliY - sy) * fy;
        lat = -(in->bulliX - sx) * fy + (in->bulliY - sy) * fx;
        if (fwd > 0.0f && fwd < halfLen + lookahead + 2.0f
            && lat > -2.0f && lat < 2.0f) {
            gap = fwd - halfLen - 2.0f;
            if (gap < best) best = gap;
        }
    }
    for (i = 0; i < L1R_MAX_VEHICLES; i++) {
        const L1rVehicle *v = &st->vehicles[i];
        if (i == skipVeh || !v->active) continue;
        l1rLanePos(v->x, v->y, v->yaw, L1R_LANE_OFFSET, &ox, &oy);
        fwd = (ox - sx) * fx + (oy - sy) * fy;
        lat = -(ox - sx) * fy + (oy - sy) * fx;
        if (fwd > 0.0f && fwd < halfLen + lookahead + v->halfLen
            && lat > -1.9f && lat < 1.9f) {
            gap = fwd - halfLen - v->halfLen;
            if (gap < best) best = gap;
        }
    }
    if (includeBus) {
        l1rLanePos(st->bus.x, st->bus.y, st->bus.yaw,
                   L1R_LANE_OFFSET, &ox, &oy);
        fwd = (ox - sx) * fx + (oy - sy) * fy;
        lat = -(ox - sx) * fy + (oy - sy) * fx;
        if (fwd > 0.0f
            && fwd < halfLen + lookahead + st->bus.halfLen
            && lat > -2.1f && lat < 2.1f) {
            gap = fwd - halfLen - st->bus.halfLen;
            if (gap < best) best = gap;
        }
    }
    if (includeTrain && st->train.visible) {
        fwd = (st->train.x - sx) * fx + (st->train.y - sy) * fy;
        lat = -(st->train.x - sx) * fy + (st->train.y - sy) * fx;
        if (fwd > 0.0f && fwd < halfLen + lookahead + 5.0f
            && lat > -3.0f && lat < 3.0f) {
            gap = fwd - halfLen - 5.0f;
            if (gap < best) best = gap;
        }
    }
    return best;
}

// Naechsten Wegpunkt nach Erreichen bestimmen (PingPong/Schleife).
static void l1rAdvanceWp(int wp, int dir, int mode, int count,
                         int *outWp, int *outDir) {
    int nw = wp + dir;
    int nd = dir;
    if (mode == L1R_MODE_LOOP) {
        if (nw >= count) nw = 0;
        if (nw < 0) nw = count - 1;
    } else {
        if (nw >= count) { nd = -1; nw = count - 2; }
        if (nw < 0) { nd = 1; nw = 1; }
    }
    if (nw < 0) nw = 0;
    if (nw >= count) nw = count - 1;
    *outWp = nw;
    *outDir = nd;
}

// ---- Generische Routenfahrzeuge (PKW/LKW) ---------------------------
static int l1rVehicleSpawn(L1rState *st, int slot, int routeIdx,
                           int startWp, int kind, float cruise) {
    L1rVehicle *v;
    const L1rRouteDef *r;
    const L1rPoint *from, *to;
    if (slot < 0 || slot >= L1R_MAX_VEHICLES) return 0;
    if (routeIdx < 0 || routeIdx >= L1R_ROUTE_COUNT) return 0;
    r = &kL1rRoutes[routeIdx];
    if (startWp < 0 || startWp >= r->count) return 0;
    v = &st->vehicles[slot];
    from = &r->pts[startWp];
    v->active = 1;
    v->kind = kind;
    v->routeIdx = routeIdx;
    v->x = from->x;
    v->y = from->y;
    v->dir = 1;
    v->wpIdx = startWp + 1;
    if (v->wpIdx >= r->count) v->wpIdx = startWp - 1;
    if (v->wpIdx < 0) v->wpIdx = 1;
    if (v->wpIdx < r->count) {
        to = &r->pts[v->wpIdx];
        v->yaw = atan2f(to->y - from->y, to->x - from->x);
        v->dir = v->wpIdx > startWp ? 1 : -1;
    } else {
        v->yaw = 0.0f;
    }
    v->cruise = cruise;
    v->speed = cruise * 0.6f;
    v->halfLen = kind == L1R_VEH_LKW ? 4.2f : 2.0f;
    v->prevDist = 1.0e9f;
    v->blocked = 0;
    v->emergency = 0;
    return 1;
}

static void l1rTickVehicle(L1rState *st, const L1rInput *in, int slot) {
    L1rVehicle *v = &st->vehicles[slot];
    const L1rRouteDef *r;
    const L1rPoint *nd;
    float dx, dy, dist, target, gap, look, want, herr;
    int nw, ndir;
    if (!v->active) return;
    r = &kL1rRoutes[v->routeIdx];
    if (v->wpIdx < 0 || v->wpIdx >= r->count) {
        v->active = 0;
        v->speed = 0.0f;
        return;
    }
    nd = &r->pts[v->wpIdx];
    dx = nd->x - v->x;
    dy = nd->y - v->y;
    dist = sqrtf(dx * dx + dy * dy);
    want = atan2f(dy, dx);
    v->yaw = l1rAngleStep(v->yaw, want,
                          (0.5f + v->speed * 0.07f) * in->dt * 3.0f); // 351-tempo: Lenkrate ruhiger (vorher 0,12)
    target = v->cruise < r->speed ? v->cruise : r->speed;
    herr = l1rWrapAngle(want - v->yaw);
    if (herr > 0.7f || herr < -0.7f) {
        if (target > 2.5f) target = 2.5f;
    }
    // Kurvenbinnen-Bremung: scharfe Wegpunkt-Knicke (Rampen-Ohren,
    // Wendespitzen) langsam anfahren, damit die Spur auf der
    // Mittellinie bleibt statt abzukuerzen.
    {
        int pw = v->wpIdx - v->dir;
        int nx = v->wpIdx + v->dir;
        float ta;
        if (r->mode == L1R_MODE_LOOP) {
            if (pw < 0) pw = r->count - 1;
            if (nx >= r->count) nx = 0;
        }
        if (pw < 0 || pw >= r->count || nx < 0 || nx >= r->count) {
            ta = L1R_PI; // Routenende: Wende im PingPong
        } else {
            float ia = atan2f(nd->y - r->pts[pw].y,
                              nd->x - r->pts[pw].x);
            float oa = atan2f(r->pts[nx].y - nd->y,
                              r->pts[nx].x - nd->x);
            ta = l1rWrapAngle(oa - ia);
            if (ta < 0.0f) ta = -ta;
        }
        if (ta > 0.45f) {
            float cap = 2.0f + dist * 0.30f;
            if (target > cap) target = cap;
        }
    }
    look = 3.0f + v->speed * 1.3f;
    gap = l1rObstacleGap(st, in, v->x, v->y, v->yaw, v->halfLen,
                         look, slot, 1, 1);
    v->blocked = gap < 2.5f ? 1 : 0;
    v->emergency = gap < 4.0f ? 1 : 0;
    if (gap < 900.0f) {
        float bt = l1rBrakeTarget(target, gap, 3.0f);
        if (bt < target) target = bt;
    }
    v->speed = l1rApproachSpeed(v->speed, target, in->dt, 2.6f, // 351-tempo: vorher 3,5
                                gap < 12.0f ? 7.0f : 5.5f); // 351-tempo: vorher 9,0/7,0
    v->x += cosf(v->yaw) * v->speed * in->dt;
    v->y += sinf(v->yaw) * v->speed * in->dt;
    if ((dist < 1.8f || (dist > v->prevDist && dist < 7.0f && dist > 0.5f))
        && v->speed > 0.0f) {
        l1rAdvanceWp(v->wpIdx, v->dir, r->mode, r->count, &nw, &ndir);
        v->wpIdx = nw;
        v->dir = ndir;
        v->prevDist = 1.0e9f;
    } else {
        v->prevDist = dist;
    }
}

// ---- Linienbus HESEPE LAB -------------------------------------------
// PingPong LAB-Tor <-> Bahnhof auf kL1rBusPts. Haelt an allen 4
// Haltestellen (kL1rBusStops) je 10 s mit Warnblinker + Tuerphase,
// Fahrgast-Zaehler und Notbremsung vor Spieler/Bulli/Fahrzeugen.
static int l1rBusStopIndexAt(int wpIdx) {
    int i;
    for (i = 0; i < L1R_BUS_STOP_COUNT; i++) {
        if (kL1rBusStops[i].wpIdx == wpIdx) return i;
    }
    return -1;
}

static int l1rBusInit(L1rState *st) {
    L1rBus *b = &st->bus;
    b->x = kL1rBusPts[0].x;
    b->y = kL1rBusPts[0].y;
    b->yaw = atan2f(kL1rBusPts[1].y - b->y, kL1rBusPts[1].x - b->x);
    b->speed = 4.0f;
    b->cruise = 9.0f; // 351-tempo: Bus 32,4 statt 39,6 km/h // Rehhagen/B68-Abschnitt; Kurven bremsen ab
    b->halfLen = 5.2f;
    b->wpIdx = 0;      // Start = Haltestelle LAB-Tor (Haelt sofort)
    b->dir = 1;
    b->mode = L1R_BUS_DWELL;
    b->dwellT = 0.0f;
    b->dwellTotal = L1R_BUS_DWELL_TIME;
    b->boarding = 0.0f;
    b->blocked = 0;
    b->hazard = 1;
    b->doorOpen = 0;
    b->emergency = 0;
    b->stopIdx = 0;
    b->paxAboard = 0;
    b->stopsServed = 0;
    b->stopMask = 0u;
    b->totalBoarded = 0;
    b->stopX = kL1rBusStops[0].x;
    b->stopY = kL1rBusStops[0].y;
    b->prevDist = 0.0f;
    return 1;
}

static void l1rTickBus(L1rState *st, const L1rInput *in) {
    L1rBus *b = &st->bus;
    const L1rPoint *nd;
    float dx, dy, dist, target, gap, look, want, herr;
    int nw, ndir;
    if (b->wpIdx < 0 || b->wpIdx >= kL1rBusPtCount) return;
    nd = &kL1rBusPts[b->wpIdx];
    if (b->mode == L1R_BUS_DWELL) {
        b->speed = 0.0f;
        b->hazard = 1;
        b->dwellT += in->dt;
        b->doorOpen = (b->dwellT > 0.5f
                       && b->dwellT < b->dwellTotal - 0.5f) ? 1 : 0;
        b->boarding = l1rClampf(b->dwellT / 8.0f, 0.0f, 1.0f);
        if (b->dwellT >= b->dwellTotal) {
            int si = b->stopIdx;
            if (si >= 0 && si < L1R_BUS_STOP_COUNT) {
                if (kL1rBusStops[si].paxLoad > 0) {
                    b->paxAboard += kL1rBusStops[si].paxLoad;
                    b->totalBoarded += kL1rBusStops[si].paxLoad;
                } else {
                    b->paxAboard = 0; // Bahnhof: alle steigen aus
                }
                b->stopsServed++;
                b->stopMask |= (1u << (unsigned int)si);
            }
            b->mode = L1R_BUS_DRIVE;
            b->doorOpen = 0;
            b->hazard = 0;
            b->boarding = 0.0f;
            l1rAdvanceWp(b->wpIdx, b->dir, L1R_MODE_PINGPONG,
                         kL1rBusPtCount, &nw, &ndir);
            b->wpIdx = nw;
            b->dir = ndir;
            b->prevDist = 1.0e9f;
            l1rFireEvent(st, L1R_EV_BUS_DEPART, b->x, b->y);
        }
        return;
    }
    dx = nd->x - b->x;
    dy = nd->y - b->y;
    dist = sqrtf(dx * dx + dy * dy);
    want = atan2f(dy, dx);
    b->yaw = l1rAngleStep(b->yaw, want,
                          (0.5f + b->speed * 0.06f) * in->dt * 3.0f); // 351-tempo: Bus-Lenkrate ruhiger (vorher 0,10)
    b->stopIdx = l1rBusStopIndexAt(b->wpIdx);
    if (b->stopIdx >= 0) {
        b->stopX = nd->x;
        b->stopY = nd->y;
        b->mode = dist < 16.0f ? L1R_BUS_APPROACH : L1R_BUS_DRIVE;
    } else if (b->mode == L1R_BUS_APPROACH) {
        b->mode = L1R_BUS_DRIVE;
    }
    // B68-Abschnitt (Wegpunkte 7..13) darf der Bus schneller fahren.
    target = b->cruise;
    if (b->wpIdx >= 7 && b->wpIdx <= 13 && target < 13.9f) { // 351-tempo: B68-Bustempo 50 km/h (vorher 57,6)
        target = 13.9f; // 351-tempo: vorher 16,0 m/s (57,6 km/h)
    }
    if (b->stopIdx >= 0 && dist < 16.0f) {
        float creep = dist * 0.8f;
        if (creep < target) target = creep;
    }
    herr = l1rWrapAngle(want - b->yaw);
    if ((herr > 0.55f || herr < -0.55f) && target > 2.4f) {
        target = 2.4f;
    }
    // Kurvenbinnen-Bremung wie bei den Routenfahrzeugen (Stiche,
    // Bahnhof-Spur, enge Ortskern-Knicke langsam anfahren).
    {
        int pw = b->wpIdx - b->dir;
        int nx = b->wpIdx + b->dir;
        float ta;
        if (pw < 0 || pw >= kL1rBusPtCount || nx < 0
            || nx >= kL1rBusPtCount) {
            ta = L1R_PI;
        } else {
            float ia = atan2f(nd->y - kL1rBusPts[pw].y,
                              nd->x - kL1rBusPts[pw].x);
            float oa = atan2f(kL1rBusPts[nx].y - nd->y,
                              kL1rBusPts[nx].x - nd->x);
            ta = l1rWrapAngle(oa - ia);
            if (ta < 0.0f) ta = -ta;
        }
        if (ta > 0.45f) {
            float cap = 1.8f + dist * 0.28f;
            if (target > cap) target = cap;
        }
    }
    look = 4.0f + b->speed * 1.3f;
    gap = l1rObstacleGap(st, in, b->x, b->y, b->yaw, b->halfLen,
                         look, -1, 0, 0);
    b->blocked = gap < 3.0f ? 1 : 0;
    b->emergency = gap < 4.0f ? 1 : 0;
    if (gap < 900.0f) {
        float bt = l1rBrakeTarget(target, gap, 1.2f);
        if (bt < target) target = bt;
    }
    b->hazard = (b->mode == L1R_BUS_APPROACH && dist < 8.0f) ? 1 : 0;
    b->speed = l1rApproachSpeed(b->speed, target, in->dt, 2.2f,
                                b->emergency ? 7.0f : 4.0f); // 351-tempo: vorher 9,0/4,5
    b->x += cosf(b->yaw) * b->speed * in->dt;
    b->y += sinf(b->yaw) * b->speed * in->dt;
    if (b->stopIdx >= 0 && !b->blocked && dist < 0.6f
        && b->speed < 0.9f) {
        b->mode = L1R_BUS_DWELL;
        b->dwellT = 0.0f;
        b->dwellTotal = L1R_BUS_DWELL_TIME;
        b->speed = 0.0f;
        b->hazard = 1;
        b->doorOpen = 0;
        b->boarding = 0.0f;
        l1rFireEvent(st, L1R_EV_BUS_STOP, b->x, b->y);
        return;
    }
    if ((dist < 1.5f
         || (dist > b->prevDist && dist < 7.0f && dist > 0.5f))
        && b->stopIdx < 0 && b->speed > 0.0f) {
        l1rAdvanceWp(b->wpIdx, b->dir, L1R_MODE_PINGPONG,
                     kL1rBusPtCount, &nw, &ndir);
        b->wpIdx = nw;
        b->dir = ndir;
        b->prevDist = 1.0e9f;
    } else {
        b->prevDist = dist;
    }
}

// ---- Regionalzug RB18 auf dem echten Gleis --------------------------
// Bogenlaengen-gesteuert entlang kL1rRailPts (Nord -> Suedost),
// 10-s-Halt exakt am Gleis-Haltpunkt (1148.5,-440) vor dem
// Bahnhof-Gebaeude (1080,-440), Horn bei Abfahrt. Am Streckenende
// Wendung und Rueckfahrt mit erneutem Halt.
static float l1rRailLength(void) {
    float total = 0.0f;
    int i;
    for (i = 0; i + 1 < kL1rRailPtCount; i++) {
        float dx = kL1rRailPts[i + 1].x - kL1rRailPts[i].x;
        float dy = kL1rRailPts[i + 1].y - kL1rRailPts[i].y;
        total += sqrtf(dx * dx + dy * dy);
    }
    return total;
}

static float l1rRailStationS(void) {
    float total = 0.0f;
    int i;
    for (i = 0; i < kL1rRailStationIdx; i++) {
        float dx = kL1rRailPts[i + 1].x - kL1rRailPts[i].x;
        float dy = kL1rRailPts[i + 1].y - kL1rRailPts[i].y;
        total += sqrtf(dx * dx + dy * dy);
    }
    return total;
}

// Punkt + Kurs auf dem Gleis bei Bogenlaenge s (s-Reihe = Nord->Sued).
static void l1rRailPointAt(float s, int dir, float *ox, float *oy,
                           float *oyaw) {
    float acc = 0.0f;
    int i;
    if (s < 0.0f) s = 0.0f;
    for (i = 0; i + 1 < kL1rRailPtCount; i++) {
        float ax = kL1rRailPts[i].x, ay = kL1rRailPts[i].y;
        float bx = kL1rRailPts[i + 1].x, by = kL1rRailPts[i + 1].y;
        float dx = bx - ax, dy = by - ay;
        float len = sqrtf(dx * dx + dy * dy);
        if (s <= acc + len || i + 2 >= kL1rRailPtCount) {
            float t = len > 0.0f ? (s - acc) / len : 0.0f;
            t = l1rClampf(t, 0.0f, 1.0f);
            *ox = ax + dx * t;
            *oy = ay + dy * t;
            *oyaw = atan2f(dy * (float)dir, dx * (float)dir);
            return;
        }
        acc += len;
    }
    *ox = kL1rRailPts[kL1rRailPtCount - 1].x;
    *oy = kL1rRailPts[kL1rRailPtCount - 1].y;
    *oyaw = 0.0f;
}

static void l1rTrainInit(L1rState *st) {
    L1rTrain *t = &st->train;
    t->totalLen = l1rRailLength();
    t->stationS = l1rRailStationS();
    t->s = 0.0f;
    t->dir = 1;
    t->speed = 0.0f;
    t->cruise = L1R_TRAIN_CRUISE;
    t->mode = L1R_TRAIN_WAIT;
    t->waitT = 0.0f;
    t->waitTotal = 6.0f;
    t->dwellT = 0.0f;
    t->visible = 0;
    t->armed = 1;
    t->hornPulse = 0;
    t->bellPulse = 0;
    t->dwellCount = 0;
    t->dwellX = L1R_STATION_TRACK_X;
    t->dwellY = L1R_STATION_TRACK_Y;
    l1rRailPointAt(t->s, t->dir, &t->x, &t->y, &t->yaw);
}

static void l1rTickTrain(L1rState *st, const L1rInput *in) {
    L1rTrain *t = &st->train;
    float dt = in->dt;
    float distSt, target;
    t->hornPulse = 0;
    t->bellPulse = 0;
    if (t->mode == L1R_TRAIN_WAIT) {
        t->visible = 0;
        t->speed = 0.0f;
        t->waitT += dt;
        if (t->waitT >= t->waitTotal) {
            t->mode = L1R_TRAIN_RUN;
            t->s = t->dir > 0 ? 0.0f : t->totalLen;
            t->speed = 4.0f;
            t->visible = 1;
            t->armed = 1;
            l1rRailPointAt(t->s, t->dir, &t->x, &t->y, &t->yaw);
        }
        return;
    }
    t->visible = 1;
    if (t->mode == L1R_TRAIN_DWELL) {
        t->speed = 0.0f;
        t->dwellT += dt;
        if (t->dwellT >= L1R_TRAIN_DWELL_TIME) {
            t->mode = L1R_TRAIN_RUN;
            t->hornPulse = 1;
            l1rFireEvent(st, L1R_EV_TRAIN_HORN, t->x, t->y);
            l1rFireEvent(st, L1R_EV_TRAIN_DEPART, t->x, t->y);
        }
        return;
    }
    distSt = t->dir > 0 ? (t->stationS - t->s) : (t->s - t->stationS);
    target = t->cruise;
    if (t->armed && distSt > 0.0f && distSt < 120.0f) {
        // Physikalische Bremskurve v=sqrt(2*a*d) mit a=3.0: die
        // geforderte Verzoegerung bleibt konstant 3.0 und unter der
        // verfuegbaren Bremsrate 4.5 - kein Vorbeischiessen am Halt.
        float creep = sqrtf(6.0f * distSt);
        if (creep < target) target = creep;
    }
    t->speed = l1rApproachSpeed(t->speed, target, dt, 2.5f, 4.5f);
    t->s += (float)t->dir * t->speed * dt;
    if (t->s >= t->totalLen) {
        t->s = t->totalLen;
        t->dir = -1;
        t->armed = 1;
        t->speed = 0.5f;
    } else if (t->s <= 0.0f) {
        t->s = 0.0f;
        t->dir = 1;
        t->armed = 1;
        t->speed = 0.5f;
    }
    l1rRailPointAt(t->s, t->dir, &t->x, &t->y, &t->yaw);
    distSt = t->dir > 0 ? (t->stationS - t->s) : (t->s - t->stationS);
    if (t->armed && distSt > -2.0f && distSt < 1.5f
        && t->speed < 1.5f) {
        t->s = t->stationS;
        l1rRailPointAt(t->s, t->dir, &t->x, &t->y, &t->yaw);
        t->mode = L1R_TRAIN_DWELL;
        t->dwellT = 0.0f;
        t->speed = 0.0f;
        t->armed = 0;
        t->dwellCount++;
        t->dwellX = t->x;
        t->dwellY = t->y;
        t->bellPulse = 1;
        l1rFireEvent(st, L1R_EV_TRAIN_ARRIVE, t->x, t->y);
    }
}

// Wagenmitte: Wagen 0 = Triebwagen (Front), 1 = Mitte, 2 = Steuer.
// Rueckwaerts entlang der Gleis-Bogenlaenge (echte Kruemmung!).
static void l1rTrainCarPos(const L1rState *st, int car, float *ox,
                           float *oy, float *oyaw) {
    const L1rTrain *t = &st->train;
    float s = t->s - (float)t->dir * (float)car * 11.5f;
    if (s < 0.0f) s = 0.0f;
    if (s > t->totalLen) s = t->totalLen;
    l1rRailPointAt(s, t->dir, ox, oy, oyaw);
}

// Bahnuebergang B218 x Gleis bei (1219,-956): aktiv, solange der
// sichtbare Zug innerhalb von 280 m heranrueckt/passiert ist. Bei
// 22 m/s sind das rund 12 s Vorlauf vor dem Ueberqueren.
static int l1rCrossingActive(const L1rState *st) {
    float d2;
    if (!st->train.visible) return 0;
    d2 = l1rDist2(st->train.x, st->train.y,
                  L1R_CROSSING_X, L1R_CROSSING_Y);
    return d2 < L1R_CROSSING_RADIUS * L1R_CROSSING_RADIUS ? 1 : 0;
}

// Anzeigeposition eines Fahrzeuges (Mittellinie + Spurversatz).
static void l1rVehiclePos(const L1rState *st, int slot,
                          float *ox, float *oy) {
    const L1rVehicle *v = &st->vehicles[slot];
    l1rLanePos(v->x, v->y, v->yaw, L1R_LANE_OFFSET, ox, oy);
}

static void l1rBusPos(const L1rState *st, float *ox, float *oy) {
    l1rLanePos(st->bus.x, st->bus.y, st->bus.yaw,
               L1R_LANE_OFFSET, ox, oy);
}

// ---- Distanz-Cull ----------------------------------------------------
// Fuellt out[] mit allen Fahrzeugen (inkl. Bus/Zug-Kopf), deren
// Spurposition hoechstens maxDist von (camX,camY) entfernt ist.
// Rueckgabe = Zahl der Eintraege (<= maxOut). Host zeichnet nur
// diese Eintraege: bei maxDist=260 bleiben es wenige Fahrzeuge
// (50 FPS sicher), Rest wird gar nicht erst uebergeben.
static int l1rCollectVisibleVehicles(const L1rState *st,
                                     float camX, float camY,
                                     float maxDist,
                                     L1rRef *outArray, int maxOut) {
    int n = 0, i;
    float md2, ox, oy;
    if (outArray == NULL || maxOut <= 0) return 0;
    if (maxDist < 0.0f) maxDist = 0.0f;
    md2 = maxDist * maxDist;
    for (i = 0; i < L1R_MAX_VEHICLES && n < maxOut; i++) {
        if (!st->vehicles[i].active) continue;
        l1rVehiclePos(st, i, &ox, &oy);
        if (l1rDist2(camX, camY, ox, oy) <= md2) {
            outArray[n].kind = L1R_REF_VEHICLE;
            outArray[n].slot = i;
            n++;
        }
    }
    if (n < maxOut) {
        l1rBusPos(st, &ox, &oy);
        if (l1rDist2(camX, camY, ox, oy) <= md2) {
            outArray[n].kind = L1R_REF_BUS;
            outArray[n].slot = 0;
            n++;
        }
    }
    if (n < maxOut && st->train.visible) {
        if (l1rDist2(camX, camY, st->train.x, st->train.y) <= md2) {
            outArray[n].kind = L1R_REF_TRAIN;
            outArray[n].slot = 0;
            n++;
        }
    }
    return n;
}

// ---- Gesamtzustand + Master-Tick -------------------------------------
static void l1rInputInit(L1rInput *in) {
    memset(in, 0, sizeof(*in));
    in->dt = 0.016f;
    in->playerX = 0.0f;
    in->playerY = 0.0f;
    in->bulliActive = 0;
    in->bulliX = 0.0f;
    in->bulliY = 0.0f;
    in->portalInterior = -1;
}

static void l1rInit(L1rState *st) {
    memset(st, 0, sizeof(*st));
    st->zone = L1R_ZONE_NONE;
    st->crossingActive = 0;
    // Flotte: B68 je Richtung PKW+LKW, B218 2x PKW, Pendler 2x,
    // Rampen 1x, Ortskern 1x (Slots 10/11 bleiben frei/Reserve).
    l1rVehicleSpawn(st, 0, L1R_ROUTE_B68_NS, 0, L1R_VEH_PKW, 16.7f); // 351-tempo
    l1rVehicleSpawn(st, 1, L1R_ROUTE_B68_NS, 5, L1R_VEH_LKW, 13.9f); // 351-tempo: LKW 50 km/h
    l1rVehicleSpawn(st, 2, L1R_ROUTE_B68_SN, 0, L1R_VEH_PKW, 16.7f); // 351-tempo
    l1rVehicleSpawn(st, 3, L1R_ROUTE_B68_SN, 6, L1R_VEH_LKW, 13.9f); // 351-tempo: LKW 50 km/h
    l1rVehicleSpawn(st, 4, L1R_ROUTE_B218, 2, L1R_VEH_PKW, 13.9f); // 351-tempo
    l1rVehicleSpawn(st, 5, L1R_ROUTE_B218, 9, L1R_VEH_PKW, 12.5f); // 351-tempo: 45 km/h (vorher 15,0 m/s)
    l1rVehicleSpawn(st, 6, L1R_ROUTE_REHHAGEN, 0, L1R_VEH_PKW, 8.3f); // 351-tempo
    l1rVehicleSpawn(st, 7, L1R_ROUTE_REHHAGEN, 6, L1R_VEH_PKW, 8.3f); // 351-tempo
    l1rVehicleSpawn(st, 8, L1R_ROUTE_RAMPEN, 0, L1R_VEH_PKW, 7.5f); // 351-tempo
    l1rVehicleSpawn(st, 9, L1R_ROUTE_ORTSKERN, 0, L1R_VEH_PKW, 6.9f); // 351-tempo
    l1rBusInit(st);
    l1rTrainInit(st);
}

// Einzelner Bildschritt: Zone, Fahrzeuge, Bus, Zug, Bahnuebergang.
// dt wird gegen Spikes auf 0.25 s begrenzt.
static void l1rTick(L1rState *st, const L1rInput *in) {
    L1rInput clamped;
    int i, z, ca;
    clamped = *in;
    clamped.dt = l1rClampf(in->dt, 0.0f, 0.25f);
    st->elapsed += clamped.dt;
    z = l1rZoneAt(in->playerX, in->playerY, in->portalInterior);
    if (z != st->zone) {
        st->zone = z;
        l1rFireEvent(st, L1R_EV_ZONE, (float)z, 0.0f);
    }
    for (i = 0; i < L1R_MAX_VEHICLES; i++) {
        l1rTickVehicle(st, &clamped, i);
    }
    l1rTickBus(st, &clamped);
    l1rTickTrain(st, &clamped);
    ca = l1rCrossingActive(st);
    if (ca != st->crossingActive) {
        st->crossingActive = ca;
        l1rFireEvent(st, L1R_EV_CROSSING, (float)ca, 0.0f);
    }
}

// ---- Selbsttest (reine Logik, Rueckgabe 1 = alles bestanden) --------
static int l1rRunSelfTest(void) {
    L1rState s;
    L1rInput in;
    int i, steps, sawDwell, sawHorn, sawCrossing, finiteOk;
    l1rInit(&s);
    l1rInputInit(&in);
    in.playerX = 0.0f;
    in.playerY = 5000.0f;
    in.bulliActive = 0;
    in.portalInterior = -1;
    if (l1rZoneAt(0.0f, 0.0f, -1) != L1R_ZONE_LAB) return 0;
    if (l1rZoneAt(440.0f, 85.0f, -1) != L1R_ZONE_REHHAGEN) return 0;
    if (l1rZoneAt(1020.0f, 300.0f, -1) != L1R_ZONE_GEWERBE) return 0;
    if (l1rZoneAt(730.0f, -540.0f, -1) != L1R_ZONE_ANSCHLUSS) return 0;
    if (l1rZoneAt(950.0f, -325.0f, -1) != L1R_ZONE_ORTSKERN) return 0;
    if (l1rZoneAt(1080.0f, -440.0f, -1) != L1R_ZONE_BAHNHOF) return 0;
    for (i = 0; i < 5; i++) {
        if (l1rZoneAt(0.0f, 0.0f, i) != L1R_ZONE_INTERIOR_BASE + i) {
            return 0;
        }
    }
    in.dt = 0.05f;
    sawDwell = 0;
    sawHorn = 0;
    sawCrossing = 0;
    finiteOk = 1;
    for (steps = 0; steps < 8000; steps++) {
        l1rTick(&s, &in);
        if (s.bus.mode == L1R_BUS_DWELL) sawDwell = 1;
        if (s.train.hornPulse) sawHorn = 1;
        if (s.crossingActive) sawCrossing = 1;
        if (!l1rFinite(s.bus.x) || !l1rFinite(s.bus.y)
            || !l1rFinite(s.train.x) || !l1rFinite(s.train.y)) {
            finiteOk = 0;
        }
        for (i = 0; i < L1R_MAX_VEHICLES; i++) {
            if (s.vehicles[i].active
                && (!l1rFinite(s.vehicles[i].x)
                    || !l1rFinite(s.vehicles[i].y))) {
                finiteOk = 0;
            }
        }
        if (s.bus.stopMask == 0xfu && s.train.dwellCount >= 1
            && sawHorn && sawCrossing && steps > 2000) {
            break;
        }
    }
    if (!finiteOk || !sawDwell || !sawHorn || !sawCrossing) return 0;
    if (s.bus.stopMask != 0xfu) return 0;
    if (s.train.dwellCount < 1) return 0;
    if (s.train.dwellX < 1147.0f || s.train.dwellX > 1150.0f
        || s.train.dwellY < -441.5f || s.train.dwellY > -438.5f) {
        return 0;
    }
    return 1;
}

#endif // GTA_LIVING_1TO1_ROUTES_H
