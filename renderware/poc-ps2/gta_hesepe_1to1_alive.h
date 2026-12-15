// gta_hesepe_1to1_alive.h - Bruecken-Fassade zwischen den echten
// 1:1-Hesepe-Lebendigkeits-Modulen und der PS2-Engine (C++98, Zero
// Heap, kein STL). Verbindet:
//   hesepe_real_data.h          (Pass-3-Tabellen: Zonen/POIs/Karte)
//   gta_living_1to1_routes.h    (6 Routen, LAB-Linienbus, RB18)
//   gta_hesepe_1to1_pois.h      (6 Bus-Haltestellen, 5 Gross-POIs)
// Der Host (Adapter in main_ps2.cpp, siehe tools/apply_hesepe_alive.py)
// ruft je Bildfolge genau einmal aliveTickAndInteract() und kopiert
// danach die 14 festen AliveMeshSlot-Werte (x/y/z/yaw/hidden) 1:1 in
// seine CpuMeshInst-Eintraege. Ferne/unsichtbare Slots bekommen
// hidden=1 und kosten im Renderer null Zeit (260-m-Cull).
//
// Slot-Belegung (fest, kein Wachstum):
//   0..9   generische Fahrzeuge aus l1rCollectVisibleVehicles()
//          (max. 10 sichtbare innerhalb 260 m, L1R_CULL_DIST)
//   10     Linienbus (1)
//   11..13 RB18-Waggons 0..2 (Triebwagen, Mitte, Steuer; je Wagen
//          eigener 260-m-Cull ueber l1rTrainCarPos)
//   = 14 Slots: die teuerste Bildfolge begrenzt die Logik auf
//   12 Fahrzeuge + Bus + Zug zu ticken (l1rTick) und hoechstens
//   14 Mesh-Positionen zu schreiben - 50 FPS bleiben sicher.
//
// Zonen-Banner: aliveZoneBannerName() liefert die echten Banner-
// texte der 1:1-Karte; aliveZoneToLwId() mappt auf die LW-Zonen-
// IDs von gta_living_world.h, damit lwDrawBanner() sie unveraendert
// zeichnet (die LW-Tabelle wird vom Adapter mit den 1:1-Rechtecken
// aus l1rZoneAt gefuellt).
//
// Bahnuebergang: aliveCrossingActive()/crossingLamp/bellPulse
// speisen die blinkenden Warnlampen und die Glocke der Roadside-/
// Ambience-Module (gta_roadside_details.h / gta_zone_ambience.h),
// sobald sie im Baum sind; die Fassade haelt die Signale dafuer
// strategie-frei bereit (Lampenphase 0=aus,1=A,2=B, Bellpuls je
// Phasenwechsel).
#ifndef GTA_HESEPE_1TO1_ALIVE_H
#define GTA_HESEPE_1TO1_ALIVE_H

#include <math.h>
#include <stddef.h>
#include <string.h>

#include "hesepe_real_data.h"
#include "gta_living_1to1_routes.h"
#include "gta_hesepe_1to1_pois.h"

// ---- Feste Slot- und Schwellenwerte ----------------------------------
#define ALIVE_MAX_VEHICLE_SLOTS 10
#define ALIVE_BUS_SLOT 10
#define ALIVE_TRAIN_FIRST_SLOT 11
#define ALIVE_TRAIN_CAR_COUNT 3
#define ALIVE_SLOT_COUNT 14
#define ALIVE_CULL_DIST L1R_CULL_DIST   // 260 m, wie im Routenmodul
#define ALIVE_BUS_STOP_RANGE 8.0f       // Bus-Einstieg um die Haltestelle
#define ALIVE_PROMPT_CAP 48             // poiGetPrompt: max. 40 + NUL
// Lampenwechsel alle ~0,55 s: Phase = (int)(elapsed * 1.8) % 2.
#define ALIVE_CROSSING_BLINK_MUL 1.8f

// Rueckgabe-Flags von aliveTickAndInteract() (Bitmaske, 0 = nichts Neues).
#define ALIVE_EV_NONE 0
#define ALIVE_EV_ZONE_CHANGED 1
#define ALIVE_EV_CROSSING_ON 2
#define ALIVE_EV_CROSSING_OFF 4
#define ALIVE_EV_HORN 8
#define ALIVE_EV_TRAIN_ARRIVE 16
#define ALIVE_EV_BUS_STOP 32
#define ALIVE_EV_POI_OK 64
#define ALIVE_EV_POI_ERR 128
#define ALIVE_EV_BUS_OK 256
#define ALIVE_EV_BUS_ERR 512

// LW-Zonen-IDs (Spiegel von gta_living_world.h, dort nicht erfinden):
// LAB 0, REHHAGEN 1, HAUPTSTRASSE 2 (= Ortskern 1:1), B68_GEWERBE 3,
// ANSCHLUSS 4, BAHNHOF 5, Innenraeume 6..10. Die LW-Namen kommen aus
// der vom Adapter gesetzten Tabelle; hier stehen nur die IDs.
#define ALIVE_LW_ZONE_LAB 0
#define ALIVE_LW_ZONE_REHHAGEN 1
#define ALIVE_LW_ZONE_ORTSKERN 2
#define ALIVE_LW_ZONE_GEWERBE 3
#define ALIVE_LW_ZONE_ANSCHLUSS 4
#define ALIVE_LW_ZONE_BAHNHOF 5

// ---- Feste Mesh-Slots (Spiegel der CpuMeshInst-Felder) ----------------
// Der Engine-Adapter kopiert x/y/z/yaw/hidden 1:1 in cpuMeshes[idx]
// seiner reservierten Slots. hidden=1 heisst: Renderer ueberspringt.
struct AliveMeshSlot {
    int active;     // 1 = diesen Frame einem sichtbaren Ref zugeordnet
    int kind;       // L1R_REF_VEHICLE / _BUS / _TRAIN, sonst -1
    int refSlot;    // Fahrzeug-Slot (0..11), Bus 0, Zug-Kopf 0
    int car;        // Zugwagen 0..2, sonst -1
    float x, y, z;
    float yaw;
    int hidden;     // 1 = nicht zeichnen (fern oder ohne Ref)
};

// ---- Eingaben je Bildfolge (Host fuellt, Modul rechnet nie selbst) ---
struct AliveInput {
    float dt;
    float playerX, playerY;
    float bulliX, bulliY;
    int bulliActive;      // Bulli als Hindernis fuer die Routen-Logik
    int inBulli;          // Spieler sitzt im Bulli (POI-Modus)
    int portalInterior;   // -1 draussen, 0..4 Innenraum
    float camX, camY;     // Cull-Mitte (sonst Spielerposition)
    int wantedStars;      // Fahndung fuer die Bus-Sperre (ab 2)
    int interactPressed;  // 1 = EIN Druck (Kreuz) in dieser Bildfolge
    int busPressed;       // 1 = EIN Druck (Quadrat) in dieser Bildfolge
};

// ---- Fassaden-Zustand (fest, kein Heap) --------------------------------
struct AliveState {
    L1rState routes;
    AliveMeshSlot slots[ALIVE_SLOT_COUNT];
    int inited;
    int zone;             // letzte l1r-Zone (L1R_ZONE_*), Start -1
    int lwZone;           // zugeordnete LW-Zonen-ID
    int crossingActive;   // l1rCrossingActive() der letzten Bildfolge
    int crossingLamp;     // 0 aus, 1 Lampe A, 2 Lampe B
    int crossingBellPulse;// 1 genau in der Bildfolge des Lampenwechsels
    int hornPulse;        // 1-Bildfolge-Flag aus dem Routen-Event-Sink
    int trainArrived;     // 1-Bildfolge-Flag (RB18 am Bahnhof)
    int busStopped;       // 1-Bildfolge-Flag (Linienbus an Haltestelle)
    int visibleVehicles;  // generische Fahrzeuge im Pool (<= 10)
    int visibleBus;       // 0/1
    int visibleTrainCars; // sichtbare RB18-Waggons (0..3)
    int promptPoiIdx;     // POI unter dem Prompt, sonst -1
    char prompt[ALIVE_PROMPT_CAP];
    int promptLen;        // 0 = kein Prompt
    int nearBusStop;      // naechste Bus-Haltestelle in Reichweite, -1
    int busSel;           // persistente Ziel-Auswahl (Zyklus)
    int busTravelTarget;  // Ziel-Haltestelle nach erfolgreicher Reise
    int lastPoiResult;    // POI_* des letzten Drucks, sonst -1
    int lastBusResult;    // POI_BUS_* des letzten Drucks, sonst -1
    int nextPoiIdx;       // GPS-Vorschlag (poiGetNextAvailableTarget)
    float nextPoiX, nextPoiY;
};

// ---- Zonen: Bannertexte, LW-Zuordnung, Pass-3-Bezug -------------------
// Echte Bannertexte der 1:1-Karte je l1r-Zone. Die sechs Aussen-Zonen
// tragen die Namen, die der Spieler beim Fahren ueber Bramsche-
// Hesepe sieht; Innenraeume (6..10) fallen auf l1rZoneName() zurueck.
static const char *aliveZoneBannerName(int l1rZone) {
    switch (l1rZone) {
        case L1R_ZONE_LAB:      return "LAB IM REHHAGEN";
        case L1R_ZONE_REHHAGEN: return "WOHNGEBIET WEST";
        case L1R_ZONE_GEWERBE:  return "GEWERBE B68";
        case L1R_ZONE_ANSCHLUSS: return "B68 / B218 ANSCHLUSS";
        case L1R_ZONE_ORTSKERN: return "ORTSKERN HESEPE";
        case L1R_ZONE_BAHNHOF:  return "BAHNHOF & FELDER";
        default:                return l1rZoneName(l1rZone);
    }
}

// l1r-Zone -> LW-Zonen-ID fuer lwDrawBanner()/lwZoneName(). Die
// LW-Tabelle des Adapters traegt zu diesen IDs die 1:1-Rechtecke aus
// l1rZoneAt() und exakt die Bannertexte oben, also zeichnet das
// bestehende Banner-System die 1:1-Zonen ohne Codeaenderung.
static int aliveZoneToLwId(int l1rZone) {
    switch (l1rZone) {
        case L1R_ZONE_LAB:      return ALIVE_LW_ZONE_LAB;
        case L1R_ZONE_REHHAGEN: return ALIVE_LW_ZONE_REHHAGEN;
        case L1R_ZONE_GEWERBE:  return ALIVE_LW_ZONE_GEWERBE;
        case L1R_ZONE_ANSCHLUSS: return ALIVE_LW_ZONE_ANSCHLUSS;
        case L1R_ZONE_ORTSKERN: return ALIVE_LW_ZONE_ORTSKERN;
        case L1R_ZONE_BAHNHOF:  return ALIVE_LW_ZONE_BAHNHOF;
        default:
            if (l1rZone >= L1R_ZONE_INTERIOR_BASE &&
                l1rZone < L1R_ZONE_INTERIOR_BASE + 5) {
                return l1rZone;
            }
            return -1;
    }
}

// Pass-3-Zonenname (kHesepeZones aus hesepe_real_data.h) zur Zone 0..5.
// Dient als Soll-Vergleich der Bannertexte und der Kartenpruefung.
static const char *alivePass3ZoneName(int id) {
    if (id < 0 || id >= kNumHesepeZones) return "";
    return kHesepeZones[id].name;
}

// Liegt der Punkt noch auf der echten 1:1-Karte (Pass-3-Grenzen)?
static int aliveOnMap(float x, float y) {
    return x >= (float)kHesepeMapWest && x <= (float)kHesepeMapEast &&
           y >= (float)kHesepeMapSouth && y <= (float)kHesepeMapNorth;
}

// ---- Bahnuebergang: Signal fuer Warnlampen und Glocke -----------------
// Aktiv genau wie im Routenmodul (sichtbarer RB18 innerhalb 280 m um
// den Uebergang B218 x Gleis). Der Adapter / die Roadside-Module
// lesen crossingLamp (blinkend) und crossingBellPulse (Glocke).
static int aliveCrossingActive(const AliveState *st) {
    if (st == NULL) return 0;
    return l1rCrossingActive(&st->routes);
}

static int aliveCrossingLampFor(float elapsed, int active) {
    int phase;
    if (!active) return 0;
    if (elapsed < 0.0f) elapsed = 0.0f;
    phase = (int)(elapsed * ALIVE_CROSSING_BLINK_MUL) % 2;
    return phase + 1;   // 1 = Lampe A an, 2 = Lampe B an (Wechselblink)
}

// ---- POI-Einzelaufruf unter dem Aufgaben-Namen -------------------------
// poiTryInteract ist der kompakte Name fuer poiInteract() aus
// gta_hesepe_1to1_pois.h (Reichweite, Modus, Cooldown, Geld/Ruf/Tank
// unveraendert). Die Fassade ruft ihn ueber diesen Wrapper, damit
// Host und Tests genau einen Einstieg fuer alle 5 Gross-Hesepe-POIs
// (Sonderposten B68, Bahnhof Hesepe, Kirche Hesepe, Grundschule
// Hesepe, B68 Tank-Stop) haben.
static int poiTryInteract(HesepePoiHost *host, int idx, float px, float py) {
    return poiInteract(host, idx, px, py);
}

// ---- Routen-Events in 1-Bildfolge-Flags uebersetzen --------------------
static void aliveEventSink(void *user, int kind, float a, float b) {
    AliveState *st = (AliveState *)user;
    (void)a;
    (void)b;
    if (st == NULL) return;
    if (kind == L1R_EV_TRAIN_HORN) st->hornPulse = 1;
    else if (kind == L1R_EV_TRAIN_ARRIVE) st->trainArrived = 1;
    else if (kind == L1R_EV_BUS_STOP) st->busStopped = 1;
    // Zone/Kreuzung vergleicht die Fassade selbst nach dem Tick,
    // damit Banner-Auftrag und Lampenphase immer aktuell sind.
}

// ---- Init ----------------------------------------------------------------
static void aliveInputInit(AliveInput *in) {
    memset(in, 0, sizeof(*in));
    in->dt = 0.016f;
    in->playerX = 0.0f;
    in->playerY = 0.0f;
    in->bulliX = 0.0f;
    in->bulliY = 0.0f;
    in->bulliActive = 0;
    in->inBulli = 0;
    in->portalInterior = -1;
    in->camX = 0.0f;
    in->camY = 0.0f;
    in->wantedStars = 0;
    in->interactPressed = 0;
    in->busPressed = 0;
}

static void aliveClearSlots(AliveState *st) {
    int i;
    for (i = 0; i < ALIVE_SLOT_COUNT; i++) {
        st->slots[i].active = 0;
        st->slots[i].kind = -1;
        st->slots[i].refSlot = -1;
        st->slots[i].car = -1;
        st->slots[i].hidden = 1;
    }
    st->visibleVehicles = 0;
    st->visibleBus = 0;
    st->visibleTrainCars = 0;
}

static void aliveInit(AliveState *st) {
    int i;
    memset(st, 0, sizeof(*st));
    l1rInit(&st->routes);
    l1rSetEventSink(&st->routes, aliveEventSink, st);
    poiInit();
    aliveClearSlots(st);
    for (i = 0; i < ALIVE_SLOT_COUNT; i++) {
        st->slots[i].x = 0.0f;
        st->slots[i].y = 0.0f;
        st->slots[i].z = 0.0f;
        st->slots[i].yaw = 0.0f;
    }
    st->zone = L1R_ZONE_NONE;
    st->lwZone = -1;
    st->crossingActive = 0;
    st->crossingLamp = 0;
    st->crossingBellPulse = 0;
    st->promptPoiIdx = -1;
    st->promptLen = 0;
    st->prompt[0] = 0;
    st->nearBusStop = -1;
    st->busSel = 0;
    st->busTravelTarget = -1;
    st->lastPoiResult = -1;
    st->lastBusResult = -1;
    st->nextPoiIdx = -1;
    st->nextPoiX = 0.0f;
    st->nextPoiY = 0.0f;
    st->inited = 1;
}

// Cooldowns der Gross-POIs zuruecksetzen (Neustart/Neuladen).
static void aliveResetCooldowns(AliveState *st) {
    (void)st;
    poiResetCooldowns();
}

// ---- Slot-Pool je Bildfolge auffuellen ----------------------------------
// Erst alle Slots auf hidden=1, dann hoechstens 10 Fahrzeuge + Bus aus
// l1rCollectVisibleVehicles() (260 m um camX/camY) und die 3 RB18-
// Waggons mit eigenem Wagen-Cull eintragen. Der Adapter kopiert die
// so gesetzten x/y/z/yaw/hidden in seine CpuMeshInst-Slots; ferne
// Slots bleiben hidden und kosten gar nichts.
static void aliveRefreshSlots(AliveState *st, float camX, float camY) {
    L1rRef refs[ALIVE_SLOT_COUNT];
    int n, i, vehCount = 0;
    float md2 = ALIVE_CULL_DIST * ALIVE_CULL_DIST;
    float ox, oy;
    aliveClearSlots(st);
    n = l1rCollectVisibleVehicles(&st->routes, camX, camY,
                                  ALIVE_CULL_DIST, refs, ALIVE_SLOT_COUNT);
    for (i = 0; i < n; i++) {
        if (refs[i].kind == L1R_REF_VEHICLE) {
            AliveMeshSlot *s;
            int slot;
            if (vehCount >= ALIVE_MAX_VEHICLE_SLOTS) continue;
            if (refs[i].slot < 0 || refs[i].slot >= L1R_MAX_VEHICLES) continue;
            slot = vehCount++;
            s = &st->slots[slot];
            l1rVehiclePos(&st->routes, refs[i].slot, &ox, &oy);
            s->active = 1;
            s->kind = L1R_REF_VEHICLE;
            s->refSlot = refs[i].slot;
            s->car = -1;
            s->x = ox;
            s->y = oy;
            s->z = 0.0f;
            s->yaw = st->routes.vehicles[refs[i].slot].yaw;
            s->hidden = 0;
            st->visibleVehicles++;
        } else if (refs[i].kind == L1R_REF_BUS) {
            AliveMeshSlot *s = &st->slots[ALIVE_BUS_SLOT];
            l1rBusPos(&st->routes, &ox, &oy);
            s->active = 1;
            s->kind = L1R_REF_BUS;
            s->refSlot = 0;
            s->car = -1;
            s->x = ox;
            s->y = oy;
            s->z = 0.0f;
            s->yaw = st->routes.bus.yaw;
            s->hidden = 0;
            st->visibleBus = 1;
        } else if (refs[i].kind == L1R_REF_TRAIN) {
            int car;
            for (car = 0; car < ALIVE_TRAIN_CAR_COUNT; car++) {
                AliveMeshSlot *s =
                    &st->slots[ALIVE_TRAIN_FIRST_SLOT + car];
                float yaw = 0.0f;
                l1rTrainCarPos(&st->routes, car, &ox, &oy, &yaw);
                if (l1rDist2(camX, camY, ox, oy) > md2) continue;
                s->active = 1;
                s->kind = L1R_REF_TRAIN;
                s->refSlot = 0;
                s->car = car;
                s->x = ox;
                s->y = oy;
                s->z = 0.0f;
                s->yaw = yaw;
                s->hidden = 0;
                st->visibleTrainCars++;
            }
        }
    }
}

// ---- EIN Einstieg je Bildfolge -------------------------------------------
// Tickt Routen/Bus/RB18 (l1rTick), aktualisiert Zone + Banner-Zuordnung
// (l1rZoneAt), Bahnuebergang (l1rCrossingActive + Wechselblink +
// Bellpuls), den 14er-Mesh-Slot-Pool (260-m-Cull), den POI-Prompt der
// 5 Gross-Hesepe-POIs und - nur auf EINEN Druck je Bildfolge -
// POI-Interaktion (poiTryInteract) bzw. Bus-Schnellreise zu den
// 6 Haltestellen (poiBusTryTravel, Ziel im Zyklus). host darf NULL
// sein: dann laufen Welt und Prompts, aber keine Kassen-Aktion.
// Rueckgabe: ALIVE_EV_*-Bitmaske fuer Ton/Banner/Teleport des Hosts.
static int aliveTickAndInteract(AliveState *st, const AliveInput *in,
                                HesepePoiHost *host) {
    L1rInput li;
    int flags = ALIVE_EV_NONE;
    int z, ca, lamp, res;
    float ex, ey;

    if (st == NULL || in == NULL) return ALIVE_EV_NONE;
    if (!st->inited) aliveInit(st);

    st->hornPulse = 0;
    st->trainArrived = 0;
    st->busStopped = 0;
    st->busTravelTarget = -1;

    l1rInputInit(&li);
    li.dt = in->dt;
    li.playerX = in->playerX;
    li.playerY = in->playerY;
    li.bulliX = in->bulliX;
    li.bulliY = in->bulliY;
    li.bulliActive = in->bulliActive;
    li.portalInterior = in->portalInterior;
    l1rTick(&st->routes, &li);

    if (st->hornPulse) flags |= ALIVE_EV_HORN;
    if (st->trainArrived) flags |= ALIVE_EV_TRAIN_ARRIVE;
    if (st->busStopped) flags |= ALIVE_EV_BUS_STOP;

    // Zone + Banner: l1rZoneAt ist die 1:1-Wahrheit, die LW-ID und
    // der Bannertext folgen daraus (Adapter zeichnet via lwDrawBanner).
    z = l1rZoneAt(in->playerX, in->playerY, in->portalInterior);
    if (z != st->zone) {
        st->zone = z;
        flags |= ALIVE_EV_ZONE_CHANGED;
    }
    st->lwZone = aliveZoneToLwId(st->zone);

    // Bahnuebergang: aktiv, Wechselblink, Bellpuls beim Phasenwechsel
    // (Warnlampen/Glocke der Roadside- und Ambience-Module).
    ca = l1rCrossingActive(&st->routes);
    lamp = aliveCrossingLampFor(st->routes.elapsed, ca);
    st->crossingBellPulse = (ca && lamp != st->crossingLamp) ? 1 : 0;
    if (ca && !st->crossingActive) flags |= ALIVE_EV_CROSSING_ON;
    if (!ca && st->crossingActive) flags |= ALIVE_EV_CROSSING_OFF;
    st->crossingActive = ca;
    st->crossingLamp = lamp;

    aliveRefreshSlots(st, in->camX, in->camY);

    // Effektive Position: zu Fuss Spieler, im Bulli die Bulli-Position
    // (Tank-Stop). Prompt und Interaktion muessen denselben Punkt sehen.
    ex = in->inBulli ? in->bulliX : in->playerX;
    ey = in->inBulli ? in->bulliY : in->playerY;
    if (in->inBulli && !in->bulliActive) {
        ex = in->playerX;
        ey = in->playerY;
    }
    st->promptLen = poiGetPrompt(ex, ey, in->inBulli, st->prompt,
                                 ALIVE_PROMPT_CAP);
    st->promptPoiIdx = (st->promptLen > 0) ? poiFindPoiInRange(ex, ey) : -1;

    // Bus-Haltestelle nur zu Fuss (wie der GPS-Bus des Hosts).
    st->nearBusStop = in->inBulli ? -1
        : poiFindNearestBusStop(in->playerX, in->playerY,
                                ALIVE_BUS_STOP_RANGE);

    st->nextPoiIdx = -1;
    if (host != NULL) {
        st->nextPoiIdx = poiGetNextAvailableTarget(ex, ey, host,
                                                   &st->nextPoiX,
                                                   &st->nextPoiY);
    }

    // EIN Druck = EIN Kauf/Reward. POI-Prompt hat Vorrang vor dem Bus.
    st->lastPoiResult = -1;
    st->lastBusResult = -1;
    if (in->interactPressed) {
        if (host == NULL) {
            st->lastPoiResult = POI_ERR_BAD;
            flags |= ALIVE_EV_POI_ERR;
        } else if (st->promptPoiIdx >= 0) {
            res = poiTryInteract(host, st->promptPoiIdx, ex, ey);
            st->lastPoiResult = res;
            flags |= (res == POI_OK) ? ALIVE_EV_POI_OK : ALIVE_EV_POI_ERR;
        }
    }
    if (in->busPressed && st->lastPoiResult != POI_OK &&
        st->nearBusStop >= 0) {
        if (host == NULL) {
            st->lastBusResult = POI_BUS_ERR_SAME;
            flags |= ALIVE_EV_BUS_ERR;
        } else {
            int target = poiBusCycleTarget(st->busSel, st->nearBusStop, 1);
            st->busSel = target;
            res = poiBusTryTravel(host, in->wantedStars,
                                  st->nearBusStop, target);
            st->lastBusResult = res;
            if (res == POI_BUS_OK) {
                st->busTravelTarget = target;
                flags |= ALIVE_EV_BUS_OK;
            } else {
                flags |= ALIVE_EV_BUS_ERR;
            }
        }
    }
    return flags;
}

// ---- Selbsttest (reine Logik, 1 = alles bestanden) -----------------------
static int aliveRunSelfTest(void) {
    AliveState st;
    AliveInput in;
    HesepePoiHost host;
    static const float zoneX[6] = {0.0f, 440.0f, 1020.0f, 730.0f,
                                   950.0f, 1080.0f};
    static const float zoneY[6] = {0.0f, 85.0f, 300.0f, -540.0f,
                                   -325.0f, -440.0f};
    static const int zoneL1r[6] = {L1R_ZONE_LAB, L1R_ZONE_REHHAGEN,
                                   L1R_ZONE_GEWERBE, L1R_ZONE_ANSCHLUSS,
                                   L1R_ZONE_ORTSKERN, L1R_ZONE_BAHNHOF};
    static const int zoneLw[6] = {ALIVE_LW_ZONE_LAB, ALIVE_LW_ZONE_REHHAGEN,
                                  ALIVE_LW_ZONE_GEWERBE,
                                  ALIVE_LW_ZONE_ANSCHLUSS,
                                  ALIVE_LW_ZONE_ORTSKERN,
                                  ALIVE_LW_ZONE_BAHNHOF};
    static const char *const zoneText[6] = {
        "LAB IM REHHAGEN", "WOHNGEBIET WEST", "GEWERBE B68",
        "B68 / B218 ANSCHLUSS", "ORTSKERN HESEPE", "BAHNHOF & FELDER"};
    int i, flags, steps, seenCars, seenCrossing, seenLampB, seenHorn;

    for (i = 0; i < 6; i++) {
        if (strcmp(aliveZoneBannerName(i), zoneText[i]) != 0) return 0;
        if (aliveZoneToLwId(i) != zoneLw[i]) return 0;
        if (alivePass3ZoneName(i)[0] == 0) return 0;
    }
    if (kNumHesepeZones != 6 || kNumHesepeNamedPois != 11) return 0;
    if (aliveZoneToLwId(8) != 8 || aliveZoneToLwId(-1) != -1) return 0;
    if (!aliveOnMap(1080.0f, -440.0f) || aliveOnMap(5000.0f, 5000.0f)) {
        return 0;
    }
    if (aliveCrossingLampFor(0.0f, 0) != 0) return 0;
    if (aliveCrossingLampFor(0.0f, 1) != 1) return 0;
    if (aliveCrossingLampFor(0.6f, 1) != 2) return 0;
    if (!l1rRunSelfTest()) return 0;
    // Gewerbe-Haltestelle des Linienbusses liegt exakt auf der Route.
    if (l1rPolylineDist(905.0f, 60.0f, kL1rBusPts, kL1rBusPtCount, 0) > 1.0f) {
        return 0;
    }

    aliveInit(&st);
    aliveInputInit(&in);
    memset(&host, 0, sizeof(host));
    host.geld = 20;
    host.ruf = 50;
    host.bulliFuel = 10.0f;
    host.bulliFuelMax = 100.0f;
    host.inBulli = 0;
    host.simTime = 100.0f;
    host.day = 1;
    host.vorrat = 0;
    in.dt = 0.05f;
    in.playerX = 0.0f;
    in.playerY = 5000.0f;
    in.camX = 0.0f;
    in.camY = 5000.0f;
    // Fern-Cull: alles hidden, null sichtbare Slots weit draussen.
    aliveTickAndInteract(&st, &in, &host);
    if (st.visibleVehicles != 0 || st.visibleBus != 0 ||
        st.visibleTrainCars != 0) {
        return 0;
    }
    for (i = 0; i < ALIVE_SLOT_COUNT; i++) {
        if (!st.slots[i].hidden || st.slots[i].active) return 0;
    }

    // Zonen-Banner-Reihe ueber ganz Bramsche-Hesepe.
    for (i = 0; i < 6; i++) {
        in.playerX = zoneX[i];
        in.playerY = zoneY[i];
        in.bulliX = zoneX[i];
        in.bulliY = zoneY[i];
        in.camX = zoneX[i];
        in.camY = zoneY[i];
        in.portalInterior = -1;
        in.interactPressed = 0;
        in.busPressed = 0;
        flags = aliveTickAndInteract(&st, &in, &host);
        if (st.zone != zoneL1r[i] || st.lwZone != zoneLw[i]) return 0;
        if (strcmp(aliveZoneBannerName(st.zone), zoneText[i]) != 0) return 0;
        if (!(flags & ALIVE_EV_ZONE_CHANGED)) return 0;
        if (st.visibleVehicles > ALIVE_MAX_VEHICLE_SLOTS) return 0;
        if (st.visibleVehicles + st.visibleBus + st.visibleTrainCars >
            ALIVE_SLOT_COUNT) {
            return 0;
        }
    }
    // Innenraum schlaegt die Aussen-Zone (Portal 2 -> Zone 8).
    in.portalInterior = 2;
    aliveTickAndInteract(&st, &in, &host);
    if (st.zone != L1R_ZONE_INTERIOR_BASE + 2) return 0;
    in.portalInterior = -1;

    // POI Sonderposten B68: Prompt, Kauf, Cooldown, Reset.
    aliveResetCooldowns(&st);
    host.geld = 20; host.ruf = 50; host.vorrat = 0; host.simTime = 100.0f;
    in.playerX = 1020.0f; in.playerY = 260.0f;
    in.bulliX = 1020.0f; in.bulliY = 260.0f;
    in.camX = 1020.0f; in.camY = 260.0f;
    in.inBulli = 0; in.bulliActive = 0;
    in.interactPressed = 1;
    flags = aliveTickAndInteract(&st, &in, &host);
    if (st.promptPoiIdx != POI_SONDERPOSTEN || st.promptLen <= 0) return 0;
    if (!(flags & ALIVE_EV_POI_OK) || st.lastPoiResult != POI_OK) return 0;
    if (host.geld != 14 || host.ruf != 52 || host.vorrat != 3) return 0;
    flags = aliveTickAndInteract(&st, &in, &host);   // sofort erneut
    if (st.lastPoiResult != POI_ERR_COOLDOWN || host.geld != 14) return 0;
    aliveResetCooldowns(&st);
    aliveTickAndInteract(&st, &in, &host);
    if (st.lastPoiResult != POI_OK || host.geld != 8) return 0;
    in.interactPressed = 0;

    // Tank-Stop: zu Fuss kein Prompt, im Bulli volltanken.
    host.geld = 20; host.bulliFuel = 10.0f; host.inBulli = 0;
    in.playerX = 879.0f; in.playerY = 40.0f;
    in.bulliX = 879.0f; in.bulliY = 40.0f;
    in.camX = 879.0f; in.camY = 40.0f;
    aliveTickAndInteract(&st, &in, &host);
    if (st.promptLen != 0 || st.promptPoiIdx != -1) return 0;
    in.inBulli = 1; in.bulliActive = 1; host.inBulli = 1;
    in.interactPressed = 1;
    aliveTickAndInteract(&st, &in, &host);
    if (st.lastPoiResult != POI_OK) return 0;
    if (host.bulliFuel < 99.9f || host.geld != 12) return 0;
    in.interactPressed = 0; in.inBulli = 0; in.bulliActive = 0;
    host.inBulli = 0; host.bulliFuel = 10.0f;

    // Bus-Schnellreise: LAB -> Ziel, dann Sperren (Fahndung, Geld).
    host.geld = 10; host.ruf = 50; host.day = 1;
    in.playerX = 8.0f; in.playerY = -18.0f;
    in.bulliX = 8.0f; in.bulliY = -18.0f;
    in.camX = 8.0f; in.camY = -18.0f;
    in.wantedStars = 0; in.busPressed = 1;
    flags = aliveTickAndInteract(&st, &in, &host);
    if (st.nearBusStop != POI_BUS_LAB) return 0;
    if (!(flags & ALIVE_EV_BUS_OK) || st.busTravelTarget < 0 ||
        st.busTravelTarget == POI_BUS_LAB ||
        st.lastBusResult != POI_BUS_OK || host.geld != 8) {
        return 0;
    }
    in.wantedStars = 2;
    aliveTickAndInteract(&st, &in, &host);
    if (st.lastBusResult != POI_BUS_ERR_WANTED || host.geld != 8) return 0;
    in.wantedStars = 0; host.geld = 0; host.ruf = 10; host.day = 1;
    aliveTickAndInteract(&st, &in, &host);
    if (st.lastBusResult != POI_BUS_ERR_MONEY || host.geld != 0) return 0;
    in.busPressed = 0;

    // RB18-Waggons im Pool + Bahnuebergang mit Wechselblink/Horn.
    seenCars = 0; seenCrossing = 0; seenLampB = 0; seenHorn = 0;
    for (steps = 0; steps < 16000; steps++) {
        in.playerX = st.routes.train.x;
        in.playerY = st.routes.train.y;
        in.bulliX = in.playerX;
        in.bulliY = in.playerY;
        in.camX = in.playerX;
        in.camY = in.playerY;
        in.portalInterior = -1;
        aliveTickAndInteract(&st, &in, &host);
        if (st.visibleTrainCars > 0) seenCars = 1;
        if (st.crossingActive) seenCrossing = 1;
        if (st.crossingLamp == 2) seenLampB = 1;
        if (st.hornPulse) seenHorn = 1;
        if (st.visibleVehicles > ALIVE_MAX_VEHICLE_SLOTS) return 0;
        if (seenCars && seenCrossing && seenLampB && seenHorn) break;
    }
    if (!seenCars || !seenCrossing || !seenLampB || !seenHorn) return 0;
    if (aliveCrossingActive(&st) != st.crossingActive) return 0;
    // Selbsttest hinterlaesst Cooldowns im globalen POI-Zustand:
    // vor der Rueckgabe zuruecksetzen, damit Boot/Host frisch starten.
    aliveResetCooldowns(&st);
    return 1;
}

#endif // GTA_HESEPE_1TO1_ALIVE_H
