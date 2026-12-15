// gta_hesepe_1to1_pois.h - Spielbare Aussen-Punkte der echten
// 1600 m x 1600 m Bramsche-Hesepe-Karte (hesepe_real_data.h, Ursprung
// (0,0) = Hallenmittelpunkt, x Ost, y Nord): 6 Bus-Schnellreise-
// Haltestellen ueber die ganze Karte plus 5 Outdoor-Interaktions-
// POIs in Gross-Hesepe. Der geschuetzte LAB-Kern bei (0,0) bleibt
// unangetastet; alle Punkte unten liegen ausserhalb der Hallen-
// flaeche und mit Abstand abseits von Fahrbahnen und Gebaeuden
// (geprueft gegen kHesepeRoads/kHesepeBuildings der 1:1-Daten).
//
// Kompatibel zu gta_gps_bus_travel.h: gleicher Fahrpreis (2 EUR,
// kPoiBusFareEUR = kBusFareEUR), gleiche Ablehnungs-Reihenfolge
// (gleiche Haltestelle, Fahndung ab 2 Sternen, Geld) und der LAB-
// Stop traegt denselben Namen wie der alte kleine Stop. Die alte
// 4er-Tabelle der kleinen Karte wird durch diese 6er-Tabelle der
// 1:1-Karte ersetzt (HESEPE LAB bleibt als Name erhalten).
// Neu nur die Gratis-Regel: Ruf >= 85 oder ab Tag 10 (Stammkarte)
// kostet die Fahrt 0 EUR.
//
// Reine Regeln in C++98: kein STL, kein Heap, keine Host-Zeichen-
// Helfer. Geld/Ruf/Tank laufen ausschliesslich ueber den Host-
// Block (HesepePoiHost); Meldung und Ton sind Host-Callbacks.
// Prompt-Texte sind reines ASCII (PS2-Bitmap-Font), eine Zeile.
#ifndef GTA_HESEPE_1TO1_POIS_H
#define GTA_HESEPE_1TO1_POIS_H

#include <math.h>
#include <stddef.h>
#include <string.h>

// ---- Bussystem -----------------------------------------------------------
enum HesepePoiBusStopIdx {
    POI_BUS_LAB = 0,          // HESEPE LAB (Torweg suedlich der Halle)
    POI_BUS_REHHAGEN = 1,     // IM REHHAGEN (West-Ring)
    POI_BUS_SONDERPOSTEN = 2, // B68 SONDERPOSTEN (Gewerbe Nord-Ost)
    POI_BUS_ANSCHLUSS = 3,    // B68/B218 ANSCHLUSS (Knoten Sued)
    POI_BUS_KIRCHE = 4,       // HESEPE KIRCHE (Ortskern)
    POI_BUS_BAHNHOF = 5,      // BAHNHOF HESEPE (Gleis Sued-Ost)
    POI_BUS_STOP_COUNT = 6
};

static const int kPoiBusFareEUR = 2;        // wie kBusFareEUR im GPS-Bus
static const int kPoiBusFreeRuf = 85;       // ab diesem Ruf gratis
static const int kPoiBusFreeDay = 10;       // ab Tag 10 Stammkarte: gratis
static const int kPoiBusWantedBlock = 2;    // Fahndung ab 2 Sternen sperrt
static const int kPoiRufMin = 0;
static const int kPoiRufMax = 100;
static const int kPoiPromptMaxLen = 40;     // Prompt lasst sich in 1 Zeile

static const int POI_BUS_OK = 0;
static const int POI_BUS_ERR_SAME = 1;    // Ziel = aktuelle Haltestelle
static const int POI_BUS_ERR_WANTED = 2;  // Fahndung ab 2 Sternen
static const int POI_BUS_ERR_MONEY = 3;   // Geld reicht nicht (und kein Frei!)

// faceYaw wie im GPS-Bus: Blickrichtung nach Ankunft (cos, sin);
// Ost = 0, Nord = +PI/2, Sued = -PI/2. zoneId wie in kHesepeZones.
// Ausstiegspunkte: >4 m abseits der Fahrbahnkante, >9 m zu Gebaeuden.
struct HesepeBusStop {
    const char *name;
    float x;
    float y;
    float faceYaw;
    int zoneId;
};
static const HesepeBusStop kHesepe1to1BusStops[POI_BUS_STOP_COUNT] = {
    {"HESEPE LAB",          8.0f,    -18.0f,  1.5708f, 0},
    {"IM REHHAGEN",        -203.0f,   55.0f,  3.1416f, 0},
    {"B68 SONDERPOSTEN",   1020.0f,  260.0f,  1.5708f, 3},
    {"B68/B218 ANSCHLUSS",  765.0f, -495.0f, -2.2320f, 2},
    {"HESEPE KIRCHE",      1044.0f, -175.0f,  0.0f,    4},
    {"BAHNHOF HESEPE",     1252.0f, -735.0f, -1.5708f, 5}
};

// ---- Aussen-POIs ---------------------------------------------------------
enum HesepePoiIdx {
    POI_SONDERPOSTEN = 0, // Schnaeppchen: -6 EUR, +2 Ruf, +3 Vorrat
    POI_BAHNHOF = 1,      // Bewohner abholen: +18 EUR, +3 Ruf
    POI_KIRCHE = 2,       // Gemeinde: +4 Ruf (nur bei niedrigem Ruf)
    POI_GRUNDSCHULE = 3,  // Infostand: +12 EUR, +2 Ruf
    POI_TANKSTOP = 4,     // B68: Bulli volltanken fuer 8 EUR
    POI_COUNT = 5
};

static const int POI_OK = 0;
static const int POI_ERR_BAD = 1;         // Host NULL oder POI-Index falsch
static const int POI_ERR_RANGE = 2;       // zu weit vom POI entfernt
static const int POI_ERR_MODE = 3;        // Bulli-Modus passt nicht
static const int POI_ERR_COOLDOWN = 4;    // noch im Cooldown
static const int POI_ERR_MONEY = 5;       // Geld reicht nicht
static const int POI_ERR_RUF_HIGH = 6;    // Kirche: Ruf schon hoch genug
static const int POI_ERR_TANK_FULL = 7;   // Tank schon voll

static const int POI_SFX_OK = 1;    // Host mappt auf seine Klangsorte
static const int POI_SFX_ERR = 2;
static const int POI_SFX_CASH = 3;  // Aktion bringt Geld ein

static const int kPoiKircheRufMax = 60; // Kirche hilft nur Ruf < 60

// bulliMode: 0 = nur zu Fuss, 1 = nur im Bulli. radius: Interaktions-
// radius in Metern um (x, y). cooldownSec 0 = kein Cooldown.
struct HesepePoiDef {
    const char *name;
    float x;
    float y;
    float radius;
    int cooldownSec;
    int bulliMode;
    int costEUR;     // wird abgezogen (nie unter 0, Pruefung vorher)
    int geldReward;  // wird gutgeschrieben
    int rufReward;   // wird gutgeschrieben, Ruf auf 0..100 geklemmt
    int vorratReward; // wird gutgeschrieben, wenn der Host vorrat pflegt
};
static const HesepePoiDef kHesepePois[POI_COUNT] = {
    {"SONDERPOSTEN B68",  1020.0f,  260.0f, 5.0f,  120, 0, 6, 0,  2, 3},
    {"BAHNHOF HESEPE",    1252.0f, -735.0f, 6.0f,  120, 0, 0, 18, 3, 0},
    {"KIRCHE HESEPE",     1044.0f, -175.0f, 5.0f,  180, 0, 0, 0,  4, 0},
    {"GRUNDSCHULE HESEPE", 985.0f,  138.0f, 5.0f,  180, 0, 0, 12, 2, 0},
    {"B68 TANK-STOP",      879.0f,   40.0f, 14.0f,   0, 1, 8, 0,  0, 0}
};

// ---- Host-Block (alles, was das Modul am Spielstand aendert) -------------
// Die ersten acht Felder sind die Schnittstelle zum Host-Spielstand.
// day und vorrat stehen hinten, damit bestehende Feld-Reihenfolgen
// nicht brechen: day speist die Stammkarte ab Tag 10, vorrat ist das
// optionale Vorrats-Konto fuer den Sonderposten (Host darf es auf 0
// lassen, dann bleibt der Bonus wirkungslos). notify/sfx duerfen NULL
// sein. simTime ist die Host-Uhr in Sekunden (fuer Cooldowns).
struct HesepePoiHost {
    int geld;
    int ruf;
    float bulliFuel;
    float bulliFuelMax;
    int inBulli;
    float simTime;
    void (*notify)(const char *msg);
    void (*sfx)(int id);
    int day;
    int vorrat;
};

// ---- Zustand (fixe Felder, kein Heap) ------------------------------------
// Nur Cooldown-Endzeiten (Host-Zeit) je POI plus Init-Marke.
struct HesepePoiState {
    int inited;
    float cooldownEnd[POI_COUNT];
};
static HesepePoiState g_hesepePois;

static void poiInit(void) {
    memset(&g_hesepePois, 0, sizeof(g_hesepePois));
    g_hesepePois.inited = 1;
}
static void poiEnsureInit(void) {
    if (!g_hesepePois.inited) poiInit();
}
// Cooldowns zuruecksetzen (Neustart/Neuladen): kein alter Wartezeit-
// Rest aus einem frueheren Stand.
static void poiResetCooldowns(void) {
    int i;
    poiEnsureInit();
    for (i = 0; i < POI_COUNT; i++) g_hesepePois.cooldownEnd[i] = 0.0f;
}

// ---- Kleine Helfer ---------------------------------------------------------
static float poiDistM(float px, float py, float gx, float gy) {
    float dx = gx - px;
    float dy = gy - py;
    return sqrtf(dx * dx + dy * dy);
}
static int poiClampRuf(int ruf) {
    if (ruf < kPoiRufMin) return kPoiRufMin;
    if (ruf > kPoiRufMax) return kPoiRufMax;
    return ruf;
}
static float poiTimeOf(const HesepePoiHost *host) {
    if (host == NULL || host->simTime < 0.0f) return 0.0f;
    return host->simTime;
}
// Host-Werte gegen kaputte Staende haerten: Geld nie negativ, Ruf
// 0..100, Tank 0..Max (Max <= 0 heisst 100 wie im Host-Default).
// Schreibt die geklemmten Werte zurueck in den Host-Block.
static void poiSanitizeHost(HesepePoiHost *host) {
    if (host == NULL) return;
    if (host->geld < 0) host->geld = 0;
    host->ruf = poiClampRuf(host->ruf);
    if (host->bulliFuelMax <= 0.0f) host->bulliFuelMax = 100.0f;
    if (host->bulliFuel < 0.0f) host->bulliFuel = 0.0f;
    if (host->bulliFuel > host->bulliFuelMax)
        host->bulliFuel = host->bulliFuelMax;
    if (host->vorrat < 0) host->vorrat = 0;
}
static void poiNotify(HesepePoiHost *host, const char *msg) {
    if (host != NULL && host->notify != NULL && msg != NULL)
        host->notify(msg);
}
static void poiSfx(HesepePoiHost *host, int id) {
    if (host != NULL && host->sfx != NULL) host->sfx(id);
}
static int poiValidPoi(int idx) {
    return idx >= 0 && idx < POI_COUNT;
}
static int poiValidStop(int idx) {
    return idx >= 0 && idx < POI_BUS_STOP_COUNT;
}
// Rest-Cooldown in Sekunden (0 = bereit), Host-Zeit in nowSec.
static float poiCooldownRemaining(int idx, float nowSec) {
    float rest;
    poiEnsureInit();
    if (!poiValidPoi(idx)) return 0.0f;
    if (nowSec < 0.0f) nowSec = 0.0f;
    rest = g_hesepePois.cooldownEnd[idx] - nowSec;
    return rest > 0.0f ? rest : 0.0f;
}
static int poiPoiReady(int idx, float nowSec) {
    return poiCooldownRemaining(idx, nowSec) <= 0.0f;
}

// ---- Linienbus: Suche, Preis, Ziel-Zyklus ----------------------------------
// Naechste Haltestelle in maxDist Metern (inklusive Grenze), sonst -1.
// Bei Gleichstand gewinnt die fruehere Tabellenzeile.
static int poiFindNearestBusStop(float x, float y, float maxDist) {
    int best = -1;
    int i;
    float bestD;
    if (maxDist < 0.0f) return -1;
    bestD = maxDist;
    for (i = 0; i < POI_BUS_STOP_COUNT; i++) {
        float d = poiDistM(x, y, kHesepe1to1BusStops[i].x,
                           kHesepe1to1BusStops[i].y);
        if ((best < 0 && d <= maxDist) || d < bestD) {
            bestD = d;
            best = i;
        }
    }
    return best;
}
// Fahrpreis: 0 EUR bei Ruf >= 85 oder ab Tag 10 (Stammkarte), sonst 2 EUR.
static int poiBusFareEUR(int ruf, int day) {
    if (poiClampRuf(ruf) >= kPoiBusFreeRuf) return 0;
    if (day >= kPoiBusFreeDay) return 0;
    return kPoiBusFareEUR;
}
// Pruefung wie im GPS-Bus, feste Reihenfolge: gleiche Haltestelle
// (oder ungueltiger Index), Fahndung, Geld (mit Frei-Regel).
static int poiBusCanTravel(int geld, int ruf, int day, int wantedStars,
                           int fromIdx, int toIdx) {
    if (!poiValidStop(fromIdx) || !poiValidStop(toIdx) ||
        fromIdx == toIdx)
        return POI_BUS_ERR_SAME;
    if (wantedStars >= kPoiBusWantedBlock) return POI_BUS_ERR_WANTED;
    if (geld < poiBusFareEUR(ruf, day)) return POI_BUS_ERR_MONEY;
    return POI_BUS_OK;
}
// Ziel-Zyklus fuer die Auswahl im Overlay: naechste waehlbare
// Haltestelle in Richtung dir (+1/-1), die aktuelle (fromIdx)
// wird uebersprungen, am Tabellenende gewickelt. Ungueltiges
// fromIdx (-1) heisst: ohne Ueberspringen zyklisch waehlen.
static int poiBusCycleTarget(int sel, int fromIdx, int dir) {
    int guard = 0;
    int step = dir < 0 ? -1 : 1;
    if (sel < 0 || sel >= POI_BUS_STOP_COUNT) sel = 0;
    do {
        sel += step;
        if (sel < 0) sel += POI_BUS_STOP_COUNT;
        if (sel >= POI_BUS_STOP_COUNT) sel -= POI_BUS_STOP_COUNT;
        guard++;
    } while (poiValidStop(fromIdx) && sel == fromIdx &&
             guard < POI_BUS_STOP_COUNT);
    return sel;
}
// Fahrt ausfuehren (Geld-Teil): prueft wie poiBusCanTravel und zieht
// den Fahrpreis vom Host ab (nie unter 0, da vorher geprueft).
// Teleport, Fade und Spielminuten macht der Host wie beim GPS-Bus.
static int poiBusTryTravel(HesepePoiHost *host, int wantedStars,
                           int fromIdx, int toIdx) {
    int chk;
    int fare;
    if (host == NULL) return POI_BUS_ERR_SAME;
    poiSanitizeHost(host);
    chk = poiBusCanTravel(host->geld, host->ruf, host->day, wantedStars,
                          fromIdx, toIdx);
    if (chk != POI_BUS_OK) {
        if (chk == POI_BUS_ERR_MONEY)
            poiNotify(host, "BUSFAHRT: GELD FEHLT");
        poiSfx(host, POI_SFX_ERR);
        return chk;
    }
    fare = poiBusFareEUR(host->ruf, host->day);
    host->geld -= fare;
    if (host->geld < 0) host->geld = 0;
    poiNotify(host, "BUSFAHRT OK");
    poiSfx(host, POI_SFX_OK);
    return POI_BUS_OK;
}

// ---- Aussen-POIs: Suche, Prompt, Interaktion --------------------------------
// Naechster POI, dessen Interaktionsradius den Punkt (px, py) deckt,
// sonst -1. Bei Gleichstand gewinnt die fruehere Tabellenzeile.
static int poiFindPoiInRange(float px, float py) {
    int best = -1;
    int i;
    float bestD = 0.0f;
    for (i = 0; i < POI_COUNT; i++) {
        float d = poiDistM(px, py, kHesepePois[i].x, kHesepePois[i].y);
        if (d <= kHesepePois[i].radius && (best < 0 || d < bestD)) {
            best = i;
            bestD = d;
        }
    }
    return best;
}
// Kompakter Einzeiler fuer den Host-Prompt (reines ASCII, max.
// kPoiPromptMaxLen Zeichen + NUL). Rueckgabe: geschriebene Laenge
// ohne NUL; 0 heisst kein Prompt (zu weit weg oder Modus passt
// nicht: Fuss-POIs nur zu Fuss, Tank-Stop nur im Bulli). Bei NULL-
// Puffer oder cap < 2 wird nichts geschrieben (cap == 1: nur NUL).
// Hinweis: Der Prompt kennt weder Uhr noch Kasse; Cooldown- und
// Geldtexte entscheidet poiInteract beim Ausloesen.
static int poiGetPrompt(float px, float py, int inBulli,
                        char *outBuf, int outCap) {
    const char *txt = NULL;
    int idx;
    int len;
    if (outBuf == NULL || outCap < 1) return 0;
    outBuf[0] = 0;
    if (outCap < 2) return 0;
    idx = poiFindPoiInRange(px, py);
    if (idx < 0) return 0;
    if (kHesepePois[idx].bulliMode == 1 && !inBulli) return 0;
    if (kHesepePois[idx].bulliMode == 0 && inBulli) return 0;
    switch (idx) {
        case POI_SONDERPOSTEN: txt = "SONDERPOSTEN: 6 EUR SCHNAEPPCHEN"; break;
        case POI_BAHNHOF:      txt = "BAHNHOF: BEWOHNER ABHOLEN"; break;
        case POI_KIRCHE:       txt = "KIRCHE: GEMEINDE-GESPRAECH"; break;
        case POI_GRUNDSCHULE:  txt = "SCHULE: INFOSTAND +12 EUR"; break;
        case POI_TANKSTOP:     txt = "TANK-STOP: VOLLTANKEN 8 EUR"; break;
        default:               txt = NULL; break;
    }
    if (txt == NULL) return 0;
    strncpy(outBuf, txt, (size_t)(outCap - 1));
    outBuf[outCap - 1] = 0;
    len = (int)strlen(outBuf);
    return len;
}
// Erfolgs-Meldungen je POI (reines ASCII, eine Zeile).
static const char *poiOkMessage(int idx) {
    switch (idx) {
        case POI_SONDERPOSTEN: return "SCHNAEPPCHEN! +2 RUF +3 VORRAT";
        case POI_BAHNHOF:      return "BEWOHNER ABGEHOLT! +18 EUR +3 RUF";
        case POI_KIRCHE:       return "GEMEINDE-GESPRAECH: +4 RUF";
        case POI_GRUNDSCHULE:  return "INFOSTAND: +12 EUR +2 RUF";
        case POI_TANKSTOP:     return "VOLLTANK: -8 EUR";
        default:               return "POI OK";
    }
}
// Interaktion ausloesen. Feste Pruefreihenfolge: gueltiger Host/POI,
// Reichweite, Bulli-Modus, Cooldown, POI-Sondertor (Kirche-Ruf,
// Tank-voll), Geld. Jeder Fehlschlag laesst Geld/Ruf/Tank/Vorrat
// und Cooldown unveraendert und meldet nur den Fehler-Ton (plus
// Kurzmeldung bei Geld/Ruf/Tank). Erfolg: Kosten abziehen (nie
// negativ), Belohnungen gutschreiben (Ruf 0..100 geklemmt, Tank
// bis Max), Cooldown ab Host-Zeit setzen, Meldung + Ton senden.
// px, py ist die Spielerposition zu Fuss bzw. die Bulli-Position
// am Tank-Stop.
static int poiInteract(HesepePoiHost *host, int idx, float px, float py) {
    float now;
    float dist;
    poiEnsureInit();
    if (host == NULL || !poiValidPoi(idx)) return POI_ERR_BAD;
    poiSanitizeHost(host);
    dist = poiDistM(px, py, kHesepePois[idx].x, kHesepePois[idx].y);
    if (dist > kHesepePois[idx].radius) return POI_ERR_RANGE;
    if (kHesepePois[idx].bulliMode == 1 && !host->inBulli)
        return POI_ERR_MODE;
    if (kHesepePois[idx].bulliMode == 0 && host->inBulli)
        return POI_ERR_MODE;
    now = poiTimeOf(host);
    if (!poiPoiReady(idx, now)) {
        poiSfx(host, POI_SFX_ERR);
        return POI_ERR_COOLDOWN;
    }
    if (idx == POI_KIRCHE && host->ruf >= kPoiKircheRufMax) {
        poiNotify(host, "RUF IST SCHON GUT");
        poiSfx(host, POI_SFX_ERR);
        return POI_ERR_RUF_HIGH;
    }
    if (idx == POI_TANKSTOP &&
        host->bulliFuel >= host->bulliFuelMax) {
        poiNotify(host, "TANK IST VOLL");
        poiSfx(host, POI_SFX_ERR);
        return POI_ERR_TANK_FULL;
    }
    if (host->geld < kHesepePois[idx].costEUR) {
        poiNotify(host, "GELD REICHT NICHT");
        poiSfx(host, POI_SFX_ERR);
        return POI_ERR_MONEY;
    }
    host->geld -= kHesepePois[idx].costEUR;
    if (host->geld < 0) host->geld = 0;
    host->geld += kHesepePois[idx].geldReward;
    host->ruf = poiClampRuf(host->ruf + kHesepePois[idx].rufReward);
    host->vorrat += kHesepePois[idx].vorratReward;
    if (host->vorrat < 0) host->vorrat = 0;
    if (idx == POI_TANKSTOP)
        host->bulliFuel = host->bulliFuelMax;
    if (kHesepePois[idx].cooldownSec > 0)
        g_hesepePois.cooldownEnd[idx] =
            now + (float)kHesepePois[idx].cooldownSec;
    poiNotify(host, poiOkMessage(idx));
    poiSfx(host, kHesepePois[idx].geldReward > 0 ? POI_SFX_CASH
                                                  : POI_SFX_OK);
    return POI_OK;
}
// GPS-Vorschlag: naechster verfuegbarer Gross-Hesepe-POI ab (px, py).
// Verfuegbar = Cooldown abgelaufen und Aktion lohnt sich noch
// (Kirche nur Ruf < 60, Tank nur wenn nicht voll, Sonderposten nur
// ab 6 EUR). POIs, in deren Radius der Spieler schon steht, werden
// uebersprungen (dort loest der Prompt direkt aus). Der aktuelle
// Bulli-Modus spielt keine Rolle: das Ziel ist zu Fuss oder mit
// dem Bulli erreichbar. Rueckgabe: POI-Index oder -1; bei -1
// bleiben *outX/*outY unveraendert. NULL-Host -> -1.
static int poiGetNextAvailableTarget(float px, float py,
                                     const HesepePoiHost *host,
                                     float *outX, float *outY) {
    int best = -1;
    int i;
    float bestD = 0.0f;
    float now;
    if (host == NULL) return -1;
    now = poiTimeOf(host);
    for (i = 0; i < POI_COUNT; i++) {
        float d;
        if (!poiPoiReady(i, now)) continue;
        if (i == POI_KIRCHE && poiClampRuf(host->ruf) >= kPoiKircheRufMax)
            continue;
        if (i == POI_TANKSTOP) {
            float maxF = host->bulliFuelMax > 0.0f ? host->bulliFuelMax
                                                    : 100.0f;
            if (host->bulliFuel >= maxF) continue;
        }
        if (i == POI_SONDERPOSTEN && host->geld < kHesepePois[i].costEUR)
            continue;
        d = poiDistM(px, py, kHesepePois[i].x, kHesepePois[i].y);
        if (d <= kHesepePois[i].radius) continue;
        if (best < 0 || d < bestD) { best = i; bestD = d; }
    }
    if (best < 0) return -1;
    if (outX != NULL) *outX = kHesepePois[best].x;
    if (outY != NULL) *outY = kHesepePois[best].y;
    return best;
}

#endif // GTA_HESEPE_1TO1_POIS_H
