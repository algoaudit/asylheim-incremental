// leben494.h - Datengetriebenes Ambient-Leben (PS2, C++98).
//
// Ergaenzt die 4 Hauptstrassen-Autos (trafficCars), die 5 Strassen-
// Walker und die 6 Dorf-Walker (396-alltag) um einen allgemeinen
// Verkehrs- und Fusssaenger-Direktor auf einem Knoten/Kanten-
// Strassennetz: Autos mit Spurziel (Pure-Pursuit-Vorschau), Abbiegen
// an Kreuzungen mit Vorfahrt (wer naeher am Knoten ist, faehrt zu-
// erst), Bremsen vor dem Spieler, vor Fusssaengern und vor voraus-
// fahrenden Wagen, Spurwechsel-Ausweichen auf Einspurstrassen,
// Hupen nach Stillstand vor Hindernis, Radfahrer, Traktor auf
// Feldweg/Suedring, Tagesrhythmus (morgens Pendler, mittags Ein-
// kauf, abends Kneipe/Dorfplatz, nachts fast leer) und Spawn/
// Despawn im Ring um den Spieler, nie sichtbar im Bild: Kandidaten
// im Blickkegel des Spielers werden abgelehnt (Ausnahme nur hinter
// Gebaeude-Verdeckung, Sichtlinie ueber lb494LosBlocked), Ausblenden
// ebenso nur ausserhalb des Kegels oder dahinter. Aus Kampf (488)
// und Fahndung (490) loesen Flucht und Zeugenstarre aus
// (lb494Alert / wanted-Reaktion ueber die Schritt-Eingaben).
//
// Das Netz ist reine Tabelle (LbNode/LbEdge): fuer die grosse
// Hesepe-Welt (477) ersetzt der Integrator nur die Tabellen durch
// lb494BuildGraphFromSegs ueber den OSM-Segmenten (kOsmRoadSegs
// bzw. die 477er Segmentliste) - Schritt- und Direktorcode bleibt.
// Reine Logik ohne Renderer wie gta_dorf_alltag.h: der Adapter in
// main_ps2.cpp setzt nur Figuren (makeFigureCpuOnly + addCharMesh,
// Pose ueber poseFigure wie 481) und Mesh-Instanzen (addMeshInst,
// Fahrzeug-Meshes wie bei trafficCars/makeCar). Kein Heap, kein
// STL; je Bildfolge nur Abstandstests und der laufende Abschnitt
// je Agent (feste Pools, harte Obergrenzen s. u.).
#ifndef LEBEN494_H
#define LEBEN494_H

#include <math.h>

#define LB494_PI 3.14159265f

// Agenten-Arten.
#define LB494_K_AUTO 0
#define LB494_K_FUSS 1
#define LB494_K_RAD 2
#define LB494_K_TRAKTOR 3
#define LB494_K_COUNT 4

// Kanten-Merkmale (wer darf fahren/laufen).
#define LB494_E_CAR 1
#define LB494_E_PED 2
#define LB494_E_RAD 4
#define LB494_E_TRAKTOR 8
// Spur-Sonderfall: Fusssaenger/Rad auf der festen Nordseite (+y)
// statt richtungsabhaengiger Seite (Hofgasse: Parkwagen suedlich).
#define LB494_E_NORTHSIDE 16
// Fuss-Spur fest auf Nordseite (+y, Versatz halfW+0.45: Suedring-
// Gehweg; Suedseite hat Baeume) bzw. Suedseite (-y: Ring Nord,
// Nordhaeuser stehen direkt an der Fahrbahnkante, Gehweg suedlich,
// Versatz halfW+0.15 damit die Spur vor der Schul-Nordwand
// (y=-18.5) bleibt).
#define LB494_E_FUSSNORD 32
#define LB494_E_FUSSSUED 64

// Knoten-Merkmale (Pausenverhalten am Routenende).
#define LB494_N_PUB 1     // Kneipe/Dorfplatz: abends lange Pause
#define LB494_N_SHOP 2    // Ladenfront: mittags Einkaufspause
#define LB494_N_HOME 4    // Wohnhaus-Tor: nachts heim

// Tagesbaender nach dayClock (0..24), wie 396-alltag.
#define LB494_BAND_MORGEN 0   // 06:00-10:30 (Pendler)
#define LB494_BAND_TAG 1      // 10:30-16:30 (Einkauf)
#define LB494_BAND_ABEND 2    // 16:30-20:30 (Kneipe/Heimweg)
#define LB494_BAND_NACHT 3    // sonst (wenig Leben)

#define LB494_MAX_AGENTS 24   // Pool: 8 Auto + 11 Fuss + 3 Rad + 2 Traktor
#define LB494_MAX_ROUTE 20    // Knoten je Route (inkl. Startknoten)

// Aktive Obergrenze je Art bei Dichtek = 1.0 (nachts anteilig).
#define LB494_CAP_AUTO 8
#define LB494_CAP_FUSS 11
#define LB494_KIND_RAD_CAP 3
#define LB494_CAP_TRAKTOR 2

// Spawn-/Despawn-Radien (m, Abstand zum Spieler). Spawn immer
// ausserhalb des sofort Sichtbaren und oberhalb der Mesh-
// Fernweite der Figuren (75 m).
#define LB494_SPAWN_AUTO_MIN 80.0f
#define LB494_SPAWN_AUTO_MAX 120.0f
#define LB494_DESPAWN_AUTO 165.0f
#define LB494_SPAWN_FUSS_MIN 60.0f
#define LB494_SPAWN_FUSS_MAX 78.0f
#define LB494_DESPAWN_FUSS 90.0f
#define LB494_SPAWN_RAD_MIN 65.0f
#define LB494_SPAWN_RAD_MAX 95.0f
#define LB494_DESPAWN_RAD 110.0f
#define LB494_SPAWN_TRAK_MIN 85.0f
#define LB494_SPAWN_TRAK_MAX 125.0f
#define LB494_DESPAWN_TRAK 170.0f

typedef struct Lb494Node {
    float x, y;
    int flags; // LB494_N_*
} Lb494Node;

typedef struct Lb494Edge {
    int a, b;      // Knotenindex
    float halfW;   // halbe Fahrbahnbreite (m)
    int flags;     // LB494_E_* (wer fahren darf)
} Lb494Edge;

typedef struct Lb494Graph {
    const Lb494Node *nodes;
    int nNodes;
    const Lb494Edge *edges;
    int nEdges;
    float lookScale; // Vorschau-Faktor (Kernnetz 1.0, OSM 0.55)
} Lb494Graph;

typedef struct Lb494Agent {
    int kind;          // LB494_K_*
    int active;
    int slot;          // Pool-Index je Art (Adapter-Mesh/Figur)
    float x, y, yaw;
    float speed, maxSpeed;
    float walkPhase;   // Schrittphase fuer poseFigure
    int seq[LB494_MAX_ROUTE];        // Routen-Knotenfolge
    int nSeq;
    int segIdx;                      // Zielknoten = seq[segIdx]
    float laneAx[LB494_MAX_ROUTE - 1], laneAy[LB494_MAX_ROUTE - 1];
    float laneBx[LB494_MAX_ROUTE - 1], laneBy[LB494_MAX_ROUTE - 1];
    int side;          // Fuss: +1 rechts, -1 links der Richtung
    float evade;       // Ausweich-Versatz (Einspur-Begegnung), m
    float pauseT;      // Restpause am Routenende (Fuss)
    float fleeT;       // Rest-Fluchtzeit (s)
    float fleeX, fleeY;
    float brakeT;      // Brems-Starre nach Schreck (Auto)
    float fleeCd;      // Abklingzeit fuer erneute Flucht/Stare-Prioritaet
    float yieldT;      // Wartezeit an Kreuzung (Deadlock-Schutz)
    float blockedT;    // Stillstand vor Spieler/Hindernis (s)
    float stuckT;      // Festsitz-Waechter (s ohne >=2,5 m Fortschritt)
    float stuckX, stuckY; // Fortschritts-Anker
    float honkCd;
    int honkWanted;    // Adapter spielt Hupe (sfxPlay(8))
    int blockedByPlayer;
    int witness;       // Zeuge: steht und schaut zum Spieler
    int seenAlert;     // hat ein Ereignis in Reichweite miterlebt
    float seenAge;     // s seit dem letzten Alert (Ablauf fuer Zeugen)
    unsigned seed;     // je Agent LCG-Zustand (Routenwahl)
} Lb494Agent;

typedef struct Lb494Obstacle {
    float x, y, r;     // parkende Autos (Kreis-Naeherung, m)
} Lb494Obstacle;

// Gebaeude-Rechteck (gedreht): Mitte, Halbausdehnung, Achsen
// (cs,sn) = (cos yaw, sin yaw) wie die Bestand-Bauachsen.
// Fuer Sichtlinien (lb494LosBlocked) und den OSM-Filter im Builder.
typedef struct Lb494Rect {
    float cx, cy, hx, hy, cs, sn;
} Lb494Rect;

typedef struct Lb494State {
    Lb494Agent ag[LB494_MAX_AGENTS];
    const Lb494Obstacle *obs;
    int nObs;
    unsigned rng;
    float dirT;        // Direktor-Takt (s bis zum naechsten Tick)
    int inited;
    float pX, pY;      // Spielerstand (fuer Blickkegel, s. lb494SetPlayer)
    float pYaw;        // Spieler-Blickrichtung (cos/sin-Konvention)
    int hasYaw;        // pYaw gueltig (sonst keine Kegelpruefung)
    const Lb494Rect *bld;
    int nBld;
} Lb494State;

// Spielerstand/-blick fuer Spawn-/Despawn-Sichtbarkeit setzen.
// Der Adapter ruft dies je Bild vor dem Direktor-Tick; ohne
// Aufruf bleibt hasYaw=0 und es gilt nur der Abstandsring.
static void lb494SetPlayer(Lb494State *st, float px, float py, float yaw) {
    st->pX = px; st->pY = py; st->pYaw = yaw; st->hasYaw = 1;
}
// Gebaeude-Rechtecke fuer Sichtlinienpruefung registrieren
// (0/0 = keine: jede Linie gilt als frei).
static void lb494SetBuildings(Lb494State *st, const Lb494Rect *bld, int n) {
    st->bld = bld; st->nBld = (bld && n > 0) ? n : 0;
}

// Sichtbare Halbwinkel 62 Grad (grosszuegiger als das Bildfeld,
// damit auch Kanten nicht "ins Bild platzen").
#define LB494_VIEW_COS 0.4695f
static int lb494InViewCone(const Lb494State *st, float x, float y) {
    if (!st->hasYaw) return 0;
    float dx = x - st->pX, dy = y - st->pY;
    float d2 = dx * dx + dy * dy;
    if (d2 < 0.0001f) return 1;
    float fwd = dx * cosf(st->pYaw) + dy * sinf(st->pYaw);
    return fwd > 0.0f && (fwd * fwd) > LB494_VIEW_COS * LB494_VIEW_COS * d2;
}

// Segment <-> gedrehtes Rechteck (aufgeblaeht um infl): 1 = trifft.
static int lb494SegRectHit(float x0, float y0, float x1, float y1,
                           const Lb494Rect *r, float infl) {
    float ex = r->hx + infl, ey = r->hy + infl;
    float ax0 = x0 - r->cx, ay0 = y0 - r->cy;
    float ax1 = x1 - r->cx, ay1 = y1 - r->cy;
    float lx0 = ax0 * r->cs + ay0 * r->sn;
    float ly0 = -ax0 * r->sn + ay0 * r->cs;
    float lx1 = ax1 * r->cs + ay1 * r->sn;
    float ly1 = -ax1 * r->sn + ay1 * r->cs;
    float t0 = 0.0f, t1 = 1.0f;
    float ddx = lx1 - lx0, ddy = ly1 - ly0;
    if (fabsf(ddx) < 1e-9f) {
        if (lx0 < -ex || lx0 > ex) return 0;
    } else {
        float ta = (-ex - lx0) / ddx, tb = (ex - lx0) / ddx;
        if (ta > tb) { float t = ta; ta = tb; tb = t; }
        if (ta > t0) t0 = ta;
        if (tb < t1) t1 = tb;
        if (t0 > t1) return 0;
    }
    if (fabsf(ddy) < 1e-9f) {
        if (ly0 < -ey || ly0 > ey) return 0;
    } else {
        float ta = (-ey - ly0) / ddy, tb = (ey - ly0) / ddy;
        if (ta > tb) { float t = ta; ta = tb; tb = t; }
        if (ta > t0) t0 = ta;
        if (tb < t1) t1 = tb;
        if (t0 > t1) return 0;
    }
    return 1;
}

// Sichtlinie durch ein registriertes Gebaeude unterbrochen?
static int lb494LosBlocked(const Lb494State *st, float x0, float y0,
                           float x1, float y1) {
    for (int i = 0; i < st->nBld; i++)
        if (lb494SegRectHit(x0, y0, x1, y1, &st->bld[i], 0.0f)) return 1;
    return 0;
}

// Zufall: einfacher LCG (deterministisch, kein Heap).
static unsigned lb494Rand(Lb494State *st) {
    st->rng = st->rng * 1664525u + 1013904223u;
    return (st->rng >> 8) & 0xFFFFFFu;
}
static int lb494RandInt(Lb494State *st, int n) {
    if (n <= 1) return 0;
    return (int)(lb494Rand(st) % (unsigned)n);
}
static float lb494Rand01(Lb494State *st) {
    return (float)lb494Rand(st) * (1.0f / 16777216.0f);
}

static float lb494WrapAngle(float a) {
    while (a > LB494_PI) a -= 2.0f * LB494_PI;
    while (a < -LB494_PI) a += 2.0f * LB494_PI;
    return a;
}
static float lb494Clampf(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

// ---- Tagesband und Dichte je Art (0..1) -------------------------
static int lb494BandOfHour(float hour) {
    float h = hour;
    while (h < 0.0f) h += 24.0f;
    while (h >= 24.0f) h -= 24.0f;
    if (h >= 6.0f && h < 10.5f) return LB494_BAND_MORGEN;
    if (h >= 10.5f && h < 16.5f) return LB494_BAND_TAG;
    if (h >= 16.5f && h < 20.5f) return LB494_BAND_ABEND;
    return LB494_BAND_NACHT;
}
// Anteil aktiver Agenten je Art und Band. Nachts fast leer; der
// Bestand (trafficCars/Walker/396) faehrt/laeuft unveraendert
// weiter, das Ambient-System legt nur die Dichte obendrauf.
static float lb494Density(int kind, int band) {
    if (kind == LB494_K_AUTO) {
        if (band == LB494_BAND_MORGEN) return 0.85f;
        if (band == LB494_BAND_TAG) return 1.0f;
        if (band == LB494_BAND_ABEND) return 0.65f;
        return 0.13f;
    }
    if (kind == LB494_K_FUSS) {
        if (band == LB494_BAND_MORGEN) return 1.0f;
        if (band == LB494_BAND_TAG) return 0.9f;
        if (band == LB494_BAND_ABEND) return 0.75f;
        return 0.1f;
    }
    if (kind == LB494_K_RAD) {
        if (band == LB494_BAND_MORGEN) return 1.0f;
        if (band == LB494_BAND_TAG) return 0.9f;
        if (band == LB494_BAND_ABEND) return 0.5f;
        return 0.0f;
    }
    // Traktor: Feldarbeit tagsueber.
    if (band == LB494_BAND_MORGEN) return 0.8f;
    if (band == LB494_BAND_TAG) return 1.0f;
    if (band == LB494_BAND_ABEND) return 0.3f;
    return 0.0f;
}
static int lb494KindFlag(int kind) {
    if (kind == LB494_K_AUTO) return LB494_E_CAR;
    if (kind == LB494_K_FUSS) return LB494_E_PED;
    if (kind == LB494_K_RAD) return LB494_E_RAD;
    return LB494_E_TRAKTOR;
}
static int lb494KindCap(int kind) {
    if (kind == LB494_K_AUTO) return LB494_CAP_AUTO;
    if (kind == LB494_K_FUSS) return LB494_CAP_FUSS;
    if (kind == LB494_K_RAD) return LB494_KIND_RAD_CAP;
    return LB494_CAP_TRAKTOR;
}
// Geschwindigkeiten (m/s): Punktzahlen wie 351-tempo (Hauptstrasse
// ~19-21 km/h, Fuss 3,2-4,4 km/h).
static float lb494KindSpeed(Lb494State *st, int kind) {
    float r = lb494Rand01(st);
    if (kind == LB494_K_AUTO) return 4.6f + r * 1.4f;    // 16,6-21,6 km/h
    if (kind == LB494_K_FUSS) return 0.9f + r * 0.45f;   // 3,2-4,9 km/h
    if (kind == LB494_K_RAD) return 3.8f + r * 1.2f;     // 13,7-18,0 km/h
    return 2.6f + r * 0.9f;                              // Traktor 9,4-12,6
}

// ---- Spur-Punkte --------------------------------------------------
// Seitlicher Versatz zur Kantenlinie je nach Art. Rechtsseite =
// (dy,-dx) zur Fahrtrichtung (Hauptstrasse: Ostspur suedlich
// y=-32.85, Westspur noerdlich y=-31.15 wie trafficCars).
// Zweispurige Strassen (halfW >= 2.2): feste Spur halbe(innerer)
// Breite 0.34*halfW (Hauptstrasse 0.85 wie Bestand). Einspurige
// (halfW < 2.2): Mitte, Begegnungen loest die Ausweich-Schicht
// im Schritt (s. lb494StepAgent). Rad: nahe der Kante. Fuss:
// Gehwegversatz halfW+0.45 (Hauptstrasse: -29.05/-34.95 wie die
// Bestand-Walker). NORTHSIDE-Kanten: feste Nordseite (+y).
static float lb494LaneOffset(int kind, const Lb494Edge *e, int side) {
    if (kind == LB494_K_AUTO || kind == LB494_K_TRAKTOR) {
        if (e->halfW >= 2.2f) return e->halfW * 0.50f; // 598 (592): Hauptstrasse-Spurmitte +-1,5 m (vorher 0,85 m, Spuren lagen 1,7 m auseinander)
        return 0.0f; // Einspur: Mitte (Ausweichen im Schritt)
    }
    if (kind == LB494_K_RAD) {
        if (e->flags & LB494_E_NORTHSIDE) return 0.0f; // absolut +y s. LanePointAt
        float o = e->halfW - 0.55f;
        return o > 0.0f ? o : 0.0f;
    }
    // FUSS
    if (e->flags & (LB494_E_NORTHSIDE | LB494_E_FUSSNORD | LB494_E_FUSSSUED))
        return 0.0f; // absolut s. LanePointAt
    if (e->halfW >= 2.0f) return (float)side * (e->halfW + 0.45f);
    return (float)side * e->halfW * 0.55f;
}

// Punkt auf der Spur: Knoten an frac (0..1 von u nach v), mit
// Versatz wie lb494LaneOffset. NORTHSIDE beliefert absolutes +y.
static void lb494LanePointAt(const Lb494Graph *g, const Lb494Edge *e,
                             int fromNode, float frac, int kind, int side,
                             float *outX, float *outY) {
    const Lb494Node *u = &g->nodes[e->a];
    const Lb494Node *v = &g->nodes[e->b];
    float ux = u->x, uy = u->y, vx = v->x, vy = v->y;
    if (fromNode != e->a) { float tx = ux; ux = vx; vx = tx; float ty = uy; uy = vy; vy = ty; }
    float dx = vx - ux, dy = vy - uy;
    float len = sqrtf(dx * dx + dy * dy);
    float cx = ux + dx * frac, cy = uy + dy * frac;
    if (len < 0.0001f) { *outX = cx; *outY = cy; return; }
    dx /= len; dy /= len;
    float rx = dy, ry = -dx; // Rechtsseite
    float off = lb494LaneOffset(kind, e, side);
    cx += rx * off;
    cy += ry * off;
    if (kind == LB494_K_FUSS && (e->flags & LB494_E_FUSSNORD)) {
        cy += e->halfW + 0.45f;
    } else if (kind == LB494_K_FUSS && (e->flags & LB494_E_FUSSSUED)) {
        cy -= e->halfW + 0.05f; // Gehweg Ring suedlich (y=-18.35)
    } else if ((e->flags & LB494_E_NORTHSIDE) &&
               (kind == LB494_K_FUSS || kind == LB494_K_RAD)) {
        cy += (kind == LB494_K_FUSS) ? (e->halfW - 0.30f)
                                     : (e->halfW - 0.35f);
    }
    *outX = cx;
    *outY = cy;
}

// Kante zwischen zwei Knoten (-1 wenn keine).
static int lb494FindEdge(const Lb494Graph *g, int a, int b) {
    for (int i = 0; i < g->nEdges; i++) {
        const Lb494Edge *e = &g->edges[i];
        if ((e->a == a && e->b == b) || (e->a == b && e->b == a)) return i;
    }
    return -1;
}
// Grad eines Knotens fuer eine Art (Kanten mit Art-Merkmal).
static int lb494Degree(const Lb494Graph *g, int node, int kindFlag) {
    int n = 0;
    for (int i = 0; i < g->nEdges; i++) {
        const Lb494Edge *e = &g->edges[i];
        if (!(e->flags & kindFlag)) continue;
        if (e->a == node || e->b == node) n++;
    }
    return n;
}

// Naechsten Knoten an curNode waehlen (nie zurueck, ausser Sack-
// gasse). Geradeaus wird bevorzugt (weniger Abbiege-Ruckeln).
static int lb494PickNext(const Lb494Graph *g, int kindFlag, int curNode,
                         int prevNode, float inYaw, Lb494State *st) {
    int straight[12], other[12];
    int nS = 0, nO = 0;
    for (int i = 0; i < g->nEdges; i++) {
        const Lb494Edge *e = &g->edges[i];
        if (!(e->flags & kindFlag)) continue;
        int to = -1;
        if (e->a == curNode) to = e->b;
        else if (e->b == curNode) to = e->a;
        else continue;
        if (to == prevNode) continue;
        const Lb494Node *c = &g->nodes[curNode];
        const Lb494Node *t = &g->nodes[to];
        float yaw = atan2f(t->y - c->y, t->x - c->x);
        float d = lb494WrapAngle(yaw - inYaw);
        if (d > -0.9f && d < 0.9f && nS < 12) straight[nS++] = to;
        else if (nO < 12) other[nO++] = to;
    }
    if (nS > 0 && (lb494Rand01(st) < 0.65f || nO == 0))
        return straight[lb494RandInt(st, nS)];
    if (nO > 0) return other[lb494RandInt(st, nO)];
    if (nS > 0) return straight[lb494RandInt(st, nS)];
    return prevNode; // Sackgasse: zurueck (U-Turn macht der Pursuit)
}

// Spur-Punkte je Routenabschnitt aus der Knotenfolge fuellen.
static void lb494FillLanes(const Lb494Graph *g, Lb494Agent *a) {
    int kind = a->kind;
    for (int i = 0; i + 1 < a->nSeq && i < LB494_MAX_ROUTE - 1; i++) {
        int ei = lb494FindEdge(g, a->seq[i], a->seq[i + 1]);
        if (ei < 0) {
            float sx = g->nodes[a->seq[i]].x, sy = g->nodes[a->seq[i]].y;
            a->laneAx[i] = sx; a->laneAy[i] = sy;
            a->laneBx[i] = g->nodes[a->seq[i + 1]].x;
            a->laneBy[i] = g->nodes[a->seq[i + 1]].y;
            continue;
        }
        const Lb494Edge *e = &g->edges[ei];
        lb494LanePointAt(g, e, a->seq[i], 0.0f, kind, a->side,
                         &a->laneAx[i], &a->laneAy[i]);
        lb494LanePointAt(g, e, a->seq[i], 1.0f, kind, a->side,
                         &a->laneBx[i], &a->laneBy[i]);
    }
}

// Route ab Startknoten bauen: seq[0]=Start, seq[1]=Erstziel, dann
// Zufalls-Kreuzungswahl bis zur Ziellaenge je Art.
static void lb494BuildRoute(const Lb494Graph *g, Lb494Agent *a,
                            int startNode, int firstTarget, Lb494State *st) {
    int want = (a->kind == LB494_K_FUSS) ? 8 : (a->kind == LB494_K_TRAKTOR ? 6 : 12);
    int kindFlag = lb494KindFlag(a->kind);
    a->seq[0] = startNode;
    a->seq[1] = firstTarget;
    a->nSeq = 2;
    a->segIdx = 1;
    int prev = startNode, cur = firstTarget;
    int guard = 0;
    while (a->nSeq < want && guard++ < 80) {
        const Lb494Node *c = &g->nodes[cur];
        const Lb494Node *p = &g->nodes[prev];
        float inYaw = atan2f(c->y - p->y, c->x - p->x);
        int nxt = lb494PickNext(g, kindFlag, cur, prev, inYaw, st);
        if (nxt < 0 || nxt == cur) break;
        if (nxt == prev && lb494Degree(g, cur, kindFlag) > 1) break; // defensiv
        a->seq[a->nSeq++] = nxt;
        prev = cur; cur = nxt;
        if (a->nSeq >= LB494_MAX_ROUTE) break;
    }
    lb494FillLanes(g, a);
}

// Pause am Routenende (Fuss): Kneipe abends lang, Laden mittags,
// Schule morgens, sonst kurz; nachts zu Hause am laengsten.
static float lb494EndPause(const Lb494Graph *g, const Lb494Agent *a,
                           int band, float r01) {
    int node = a->seq[a->nSeq - 1];
    int fl = (node >= 0 && node < g->nNodes) ? g->nodes[node].flags : 0;
    float p = 2.0f + r01 * 3.0f;
    if ((fl & LB494_N_PUB) && band == LB494_BAND_ABEND) p = 16.0f + r01 * 18.0f;
    else if ((fl & LB494_N_SHOP) && band == LB494_BAND_TAG) p = 6.0f + r01 * 8.0f;
    else if ((fl & LB494_N_HOME) && band == LB494_BAND_NACHT) p = 10.0f + r01 * 14.0f;
    return p;
}

// ---- Schritt je Agent ---------------------------------------------
// Liefert 1, wenn der Zielknoten des laufenden Abschnitts erreicht
// ist. outDistNext: Abstand entlang der Route zum Knoten danach
// (fuer die Kreuzungs-Vorfahrt), -1 wenn keiner mehr folgt.
static int lb494RouteTarget(const Lb494Agent *a, float lookahead,
                            float *outX, float *outY, float *outDistNext,
                            float *outDistTurn) {
    int seg = a->segIdx - 1;
    *outDistNext = -1.0f;
    *outDistTurn = -1.0f;
    if (seg < 0 || seg + 1 >= a->nSeq || seg >= LB494_MAX_ROUTE - 1) {
        *outX = a->x; *outY = a->y;
        return 1;
    }
    float ax = a->laneAx[seg], ay = a->laneAy[seg];
    float bx = a->laneBx[seg], by = a->laneBy[seg];
    float dx = bx - ax, dy = by - ay;
    float len = sqrtf(dx * dx + dy * dy);
    float travel = 0.0f;
    if (len > 0.0001f) {
        travel = ((a->x - ax) * dx + (a->y - ay) * dy) / len;
        if (travel < 0.0f) travel = 0.0f;
        if (travel > len) travel = len;
    }
    float endDx = a->x - bx, endDy = a->y - by;
    float arrR2 = (a->kind == LB494_K_FUSS) ? 4.84f : 2.25f; // 2,2 / 1,5 m
    if ((len > 0.0001f && travel >= len - 0.05f) ||
        (endDx * endDx + endDy * endDy < arrR2)) {
        *outX = bx; *outY = by;
        return 1;
    }
    // Zielpunkt: Vorschau von der Projektion entlang der Spur.
    float want = travel + lookahead; // ab Abschnittsanfang
    float acc = 0.0f;
    float tx = bx, ty = by;
    for (int s = seg; s < a->nSeq - 1 && s < LB494_MAX_ROUTE - 1; s++) {
        float sx = a->laneAx[s], sy = a->laneAy[s];
        float ex = a->laneBx[s], ey = a->laneBy[s];
        float sd = sqrtf((ex - sx) * (ex - sx) + (ey - sy) * (ey - sy));
        if (want <= acc + sd || s + 2 >= a->nSeq) {
            float tt = sd > 0.0001f ? (want - acc) / sd : 0.0f;
            if (tt < 0.0f) tt = 0.0f;
            if (tt > 1.0f) tt = 1.0f;
            tx = sx + (ex - sx) * tt;
            ty = sy + (ey - sy) * tt;
            break;
        }
        acc += sd;
    }
    float distNext = -1.0f;
    if (seg + 1 < a->nSeq - 1 && seg + 1 < LB494_MAX_ROUTE - 1) {
        float nx = a->laneBx[seg + 1] - a->laneAx[seg + 1];
        float ny = a->laneBy[seg + 1] - a->laneAy[seg + 1];
        distNext = (len - travel) + sqrtf(nx * nx + ny * ny);
        *outDistTurn = len - travel; // Abstand zum Abbiegeknoten
    }
    *outX = tx; *outY = ty;
    *outDistNext = distNext;
    return 0;
}

static float lb494Lookahead(const Lb494Graph *g, const Lb494Agent *a) {
    float ls = (g && g->lookScale > 0.05f) ? g->lookScale : 1.0f;
    if (a->kind == LB494_K_FUSS) return 1.7f * ls;
    if (a->kind == LB494_K_RAD) return 4.0f * ls;
    if (a->kind == LB494_K_TRAKTOR) return 8.0f * ls;
    return (4.5f + a->speed * 0.55f) * ls;
}
static float lb494MaxTurn(const Lb494Agent *a) {
    if (a->kind == LB494_K_FUSS) return 3.2f;
    if (a->kind == LB494_K_RAD) return 2.4f;
    if (a->kind == LB494_K_TRAKTOR) return 1.05f;
    float t = 1.9f - a->speed * 0.06f;
    return t < 0.85f ? 0.85f : t;
}

// Ausweich-Versatz vor parkenden Autos (und uebergebenen
// Hindernissen): lateral weg vom Hindernis, je naeher desto
// staerker. Gibt den Versatz in Heading-Rechtsrichtung zurueck.
static float lb494ObstacleShift(const Lb494State *st, const Lb494Agent *a,
                                float fx, float fy, float cap,
                                float tx, float ty) {
    // Noetiger Mitte-Mitte-Lateralabstand: Fuss 1,35 m (Parkwagen-
    // Halbbreite 1,0 + Koerper), Fahrzeuge 2,15 m (plus Halbbreiten).
    float need = (a->kind == LB494_K_FUSS) ? 1.35f :
                 ((a->kind == LB494_K_RAD) ? 1.4f : 2.15f);
    float rx = fy, ry = -fx;
    float shift = 0.0f;
    float capEff = cap;
    for (int i = 0; i < st->nObs; i++) {
        const Lb494Obstacle *o = &st->obs[i];
        float relx = o->x - a->x, rely = o->y - a->y;
        float ahead = relx * fx + rely * fy;
        if (ahead < -2.0f || ahead > 11.0f) continue;
        float lat = relx * rx + rely * ry;
        float alat = fabsf(lat);
        // Bedarf aus dem Hindernisradius. Fuer Fussgaenger gilt
        // er immer (Parkwagen r=1,5 -> 1,85 m Mitte-Mitte) und
        // die Kappe wird auf den Bedarf angehoben; sonst bleibt
        // die Spur neben Parkern zu eng (Hosttest S1/S2). Fuer
        // Rad/Fahrzeuge bleibt es beim bisherigen Verhalten
        // (Bedarf nur fuer grosse Hindernisse r > 1,6 angehoben):
        // die groessere Kappe schob sie in den Hosttests in
        // gegenueberliegende Parkwagen/Gebaeude.
        float halfK = (a->kind == LB494_K_RAD) ? 0.4f : 0.95f;
        float needO = need;
        if (a->kind == LB494_K_FUSS) {
            needO = o->r + 0.35f;
            if (needO > capEff) capEff = needO;
        } else if (o->r > 1.6f) {
            needO = o->r + halfK;
            if (needO > capEff) capEff = needO;
        }
        if (alat >= needO + 0.35f) continue;
        float want = needO - alat;
        if (want <= 0.0f) continue;
        // Ausweichseite nach Lage des Hindernisses zur SPUR
        // (Zielpunkt): Hindernis rechts der Spur -> links vorbei,
        // umgekehrt; exakt auf der Spur nach rechts. So bleibt
        // die Seite stabil, wenn der Agent selbst abweicht.
        float dlat = (o->x - tx) * rx + (o->y - ty) * ry;
        float sgn;
        if (dlat > 0.05f) sgn = -1.0f;
        else if (dlat < -0.05f) sgn = 1.0f;
        else sgn = (ry >= 0.0f) ? -1.0f : 1.0f; // Gleichstand: suedlich
        float w = 1.0f - (ahead > 0.0f ? ahead : 0.0f) / 11.0f;
        float sc = (o->r > 1.6f || a->kind == LB494_K_FUSS)
                       ? 1.0f : (0.45f + 0.55f * w);
        shift += sgn * want * sc;
    }
    if (shift > capEff) shift = capEff;
    if (shift < -capEff) shift = -capEff;
    return shift;
}

// Route umkehren: vom Zielknoten zurueck zum Ausgangsknoten und
// von dort neu wuerfeln (Gegenueber-Deadlock an Sackgassen loesen).
static void lb494ReverseRoute(const Lb494Graph *g, Lb494Agent *a,
                              Lb494State *st) {
    if (a->segIdx < 1 || a->segIdx >= a->nSeq) return;
    int tnode = a->seq[a->segIdx];
    int bnode = a->seq[a->segIdx - 1];
    a->seq[0] = tnode;
    a->seq[1] = bnode;
    a->nSeq = 2;
    a->segIdx = 1;
    int kindFlag = lb494KindFlag(a->kind);
    int want = (a->kind == LB494_K_FUSS) ? 8 : 10;
    int prev = tnode, cur = bnode, guard = 0;
    while (a->nSeq < want && guard++ < 60 && a->nSeq < LB494_MAX_ROUTE) {
        const Lb494Node *c = &g->nodes[cur];
        const Lb494Node *pp = &g->nodes[prev];
        float inYaw = atan2f(c->y - pp->y, c->x - pp->x);
        int nxt = lb494PickNext(g, kindFlag, cur, prev, inYaw, st);
        if (nxt < 0 || nxt == cur) break;
        a->seq[a->nSeq++] = nxt;
        prev = cur; cur = nxt;
    }
    lb494FillLanes(g, a);
    a->pauseT = 0.0f;
    a->fleeT = 0.0f;
}

// Ein Schritt fuer einen aktiven Agenten. px/py Spielerposition,
// hour dayClock, wanted notorietyStars (0..5). Setzt honkWanted
// (Adapter loest aus und loescht); seenAlert laeuft nach 20 s
// ab. Route wird bei Erreichen des Endes neu
// gewuerfelt (Fuss: nach Pause), nie mitten im Abschnitt.
static void lb494StepAgent(Lb494State *st, const Lb494Graph *g,
                           Lb494Agent *a, float px, float py,
                           float hour, int wanted, float dt) {
    if (!a->active || dt <= 0.0f) return;
    int band = lb494BandOfHour(hour);
    if (a->fleeCd > 0.0f) a->fleeCd -= dt;
    if (a->honkCd > 0.0f) a->honkCd -= dt;
    if (a->brakeT > 0.0f) a->brakeT -= dt;
    // Zeugen-Erinnerung laeuft ab (20 s), sonst bliebe ein einmal
    // erschrockener Passant fuer 490 dauerhaft Zeuge.
    if (a->seenAlert) {
        a->seenAge += dt;
        if (a->seenAge > 20.0f) a->seenAlert = 0;
    }
    float pdx = px - a->x, pdy = py - a->y;
    float distP = sqrtf(pdx * pdx + pdy * pdy);
    int isFuss = (a->kind == LB494_K_FUSS);
    int isVeh = !isFuss;

    // Fuss-Reaktion auf Fahndung: Zeugenstarre / Flucht.
    int fleeing = 0;
    int staring = 0;
    if (isFuss) {
        if (a->fleeT > 0.0f) {
            fleeing = 1;
            a->fleeT -= dt;
        } else if (wanted >= 2 && distP < 5.5f && a->fleeCd <= 0.0f) {
            a->fleeT = 4.0f;
            a->fleeCd = 9.0f;
            float inv = distP > 0.001f ? 1.0f / distP : 0.0f;
            a->fleeX = a->x - pdx * inv * 16.0f;
            a->fleeY = a->y - pdy * inv * 16.0f;
            fleeing = 1;
        } else if (wanted >= 1 && distP < 9.0f) {
            staring = 1;
        }
        a->witness = staring;
    }

    // Routenende-Pause (nur Fuss; andere bauen sofort neu).
    if (isFuss && a->pauseT > 0.0f && !fleeing) {
        a->pauseT -= dt;
        a->speed = 0.0f;
        if (a->pauseT <= 0.0f && a->nSeq >= 2) {
            int start = a->seq[a->nSeq - 1];
            int prev = a->seq[a->nSeq - 2];
            const Lb494Node *c = &g->nodes[start];
            const Lb494Node *p = &g->nodes[prev];
            float inYaw = atan2f(c->y - p->y, c->x - p->x);
            int nxt = lb494PickNext(g, LB494_E_PED, start, prev, inYaw, st);
            a->side = (lb494Rand01(st) < 0.5f) ? -a->side : a->side;
            lb494BuildRoute(g, a, start, nxt, st);
        }
        return;
    }

    // Zielpunkt: Fluchtpunkt, Starre (kein Ziel) oder Route.
    float tx = a->x, ty = a->y;
    float distNext = -1.0f;
    float distTurn = -1.0f;
    int arrived = 0;
    if (fleeing) {
        tx = a->fleeX; ty = a->fleeY;
    } else if (!staring) {
        float look = lb494Lookahead(g, a);
        if ((isFuss || a->kind == LB494_K_RAD) && (a->evade > 0.05f || a->evade < -0.05f)) look *= 0.4f; // 598 (592): Fahrzeuge behalten die Vorschau (kein Quer-Yaw beim Ausweichen)
        arrived = lb494RouteTarget(a, look, &tx, &ty, &distNext, &distTurn);
    }

    float fx = cosf(a->yaw), fy = sinf(a->yaw);
    float rx = fy, ry = -fx; // Rechtsseite zum aktuellen Heading

    float targetSpeed = a->maxSpeed;
    if (isFuss) {
        if (fleeing) targetSpeed = a->maxSpeed * 1.85f;
        else if (staring) targetSpeed = 0.0f;
        else if (a->speed > targetSpeed) targetSpeed = a->maxSpeed;
    }

    int blockedByPlayer = 0;
    int blockedAhead = 0;
    int doReverse = 0;
    float evadeTarget = 0.0f;
    if (isVeh && !fleeing) {
        // Spieler im Korridor vor dem Fahrzeug: bremsen (+ Hupe).
        float aheadP = pdx * fx + pdy * fy;
        float latP = pdx * rx + pdy * ry;
        float limAhead = (a->kind == LB494_K_RAD) ? 6.0f : 20.0f; // 598 (592i): Fenster wie Verkehr (vorher 9,0 binaer)
        float limLat = (a->kind == LB494_K_RAD) ? 1.0f : 1.35f;
        if (aheadP > 0.0f && aheadP < limAhead && fabsf(latP) < limLat) {
            if (a->kind == LB494_K_RAD) targetSpeed = 0.0f;
            else { float fP494 = (aheadP - 12.8f) / 4.3f; if (fP494 < 0.0f) fP494 = 0.0f; else if (fP494 > 1.0f) fP494 = 1.0f; targetSpeed = a->maxSpeed * fP494; } // 598 (592i): proportional Stopp 12,8 m Mitte (8,4-m-Kamera-Auge bleibt frei)
            blockedByPlayer = 1;
        }
        if (a->brakeT > 0.0f) targetSpeed = 0.0f;
        // Andere Agenten: Folgen, Begegnung (Einspur), Fussganger.
        for (int i = 0; i < LB494_MAX_AGENTS; i++) {
            Lb494Agent *o = &st->ag[i];
            if (o == a || !o->active) continue;
            float relx = o->x - a->x, rely = o->y - a->y;
            float ahead = relx * fx + rely * fy;
            float lat = relx * rx + rely * ry;
            float ofx = cosf(o->yaw), ofy = sinf(o->yaw);
            float dot = fx * ofx + fy * ofy;
            if (o->kind == LB494_K_FUSS) {
                if (ahead > 0.0f && ahead < 7.0f && fabsf(lat) < 1.6f) {
                    if (ahead < 3.5f) { targetSpeed = 0.0f; blockedAhead = 1; }
                    else if (o->speed < targetSpeed) targetSpeed = o->speed;
                }
                continue;
            }
            {
                float ddx2 = relx * relx + rely * rely;
                float odx = cosf(o->yaw), ody = sinf(o->yaw);
                float dotAll = fx * odx + fy * ody;
                if (ddx2 < 2.56f && ahead > -1.0f) {
                    // < 1,6 m absolut: stehen (kein Mittelpunkt-
                    // Durchdringen in Wendboegen, egal welche Lage)
                    targetSpeed = 0.0f;
                    blockedAhead = 1;
                    if (a->blockedT > 2.5f && o->speed < 0.3f &&
                        a->honkCd <= 0.0f && a->seed < o->seed &&
                        a->segIdx >= 1)
                        doReverse = 1;
                } else if (dotAll > -0.4f && ddx2 < 21.16f &&
                    ahead > -2.5f && ahead < 6.5f && fabsf(lat) < 2.3f) {
                    float allow2 = o->speed;
                    if (ddx2 < 6.25f)
                        allow2 = (a->blockedT > 2.5f) ? 0.7f : 0.0f;
                    if (allow2 < targetSpeed) targetSpeed = allow2;
                    if (ddx2 < 6.25f) blockedAhead = 1;
                } else if (ddx2 < 4.0f && ahead > -1.0f && fabsf(lat) < 1.55f) {
                    // < 2,0 m in irgendeiner Lage: stehen. Versetzt
                    // (|lat| >= 1,2) nach 2,5 s vorbei-kriechen;
                    // spureng (|lat| < 1,2) faehrt EINER von beiden
                    // nach 2,5 s zurueck (Seed-Vergleich, Abklingzeit
                    // ueber honkCd) statt sich zu durchdringen.
                    float allow3 = (a->blockedT > 2.5f && fabsf(lat) >= 1.2f)
                                         ? 0.9f : 0.0f;
                    if (allow3 < targetSpeed) targetSpeed = allow3;
                    blockedAhead = 1;
                    if (a->blockedT > 2.5f && fabsf(lat) < 1.2f &&
                        o->speed < 0.3f && a->honkCd <= 0.0f &&
                        a->seed < o->seed && a->segIdx >= 1)
                        doReverse = 1;
                }
            }
            if (ahead <= 0.0f || ahead > 16.0f || fabsf(lat) >= 2.4f) continue;
            if (dot > 0.5f) { // gleichgerichtet: Abstand halten
                if (ahead < 8.0f && fabsf(lat) < 1.5f) {
                    float allow = o->speed * lb494Clampf((ahead - 3.0f) / 4.0f, 0.0f, 1.0f);
                    if (allow < targetSpeed) targetSpeed = allow;
                    if (ahead < 3.4f) blockedAhead = 1;
                }
            } else if (dot < -0.4f) { // entgegen: Einspur-Ausweichen
                evadeTarget = (a->kind == LB494_K_RAD) ? 0.7f : 0.95f;
                if (distTurn > 0.0f && distTurn < 7.0f) evadeTarget *= 0.45f;
                if (targetSpeed > 2.0f) targetSpeed = 2.0f;
            }
        }
        // Kreuzungs-Vorfahrt: naechster Knoten mit Grad >= 3 in
        // Reichweite - wer weiter weg ist, wartet.
        if ((a->kind == LB494_K_AUTO || a->kind == LB494_K_TRAKTOR) &&
            a->segIdx + 1 < a->nSeq && distTurn > 0.0f && distTurn < 6.0f &&
            arrived == 0) {
            int jnode = a->seq[a->segIdx]; // Knoten, auf den ich zufahre
            if (lb494Degree(g, jnode, lb494KindFlag(a->kind)) >= 3) {
                int mustYield = 0;
                for (int i = 0; i < LB494_MAX_AGENTS; i++) {
                    Lb494Agent *o = &st->ag[i];
                    if (o == a || !o->active || o->kind == LB494_K_FUSS) continue;
                    float ndx = g->nodes[jnode].x - o->x;
                    float ndy = g->nodes[jnode].y - o->y;
                    float od = sqrtf(ndx * ndx + ndy * ndy);
                    int onRoute = 0;
                    for (int s2 = 0; s2 < o->nSeq; s2++)
                        if (o->seq[s2] == jnode) { onRoute = 1; break; }
                    if (onRoute && od < distTurn && od < 6.0f) mustYield = 1;
                }
                if (mustYield) {
                    a->yieldT += dt;
                    float creep = (a->yieldT > 2.0f) ? 1.2f : 0.0f;
                    if (targetSpeed > creep) targetSpeed = creep;
                }
            }
        }
        if (doReverse && a->segIdx >= 1 && a->segIdx < a->nSeq) { // 598 (592): auf breiter Strasse nicht wenden (Kriech-Passage statt U-Turn quer ueber die Fahrbahn)
            int cei598 = lb494FindEdge(g, a->seq[a->segIdx - 1], a->seq[a->segIdx]);
            if (cei598 >= 0 && g->edges[cei598].halfW >= 2.2f) { doReverse = 0; a->blockedT = 0.0f; a->honkCd = 6.0f; }
        }
        if (doReverse) {
            lb494ReverseRoute(g, a, st);
            a->blockedT = 0.0f;
            a->evade = 0.0f;
            a->honkCd = 6.0f;
            return;
        }
        if (targetSpeed > 0.01f) a->yieldT = 0.0f;
        // Knoten naeht sich: bei scharfem Abbiegewinkel vorher
        // abbremsen, damit der Schwung eng bleibt.
        if (arrived == 0 && distTurn > 0.0f && distTurn < 9.0f &&
            a->segIdx >= 1 && a->segIdx < a->nSeq - 1) {
            int sg = a->segIdx - 1;
            float d1x = a->laneBx[sg] - a->laneAx[sg];
            float d1y = a->laneBy[sg] - a->laneAy[sg];
            float d2x = a->laneBx[sg + 1] - a->laneAx[sg + 1];
            float d2y = a->laneBy[sg + 1] - a->laneAy[sg + 1];
            float l1 = sqrtf(d1x*d1x + d1y*d1y);
            float l2 = sqrtf(d2x*d2x + d2y*d2y);
            if (l1 > 0.1f && l2 > 0.1f) {
                float cs = (d1x*d2x + d1y*d2y) / (l1 * l2);
                if (cs > 1.0f) cs = 1.0f;
                if (cs < -1.0f) cs = -1.0f;
                float turnAng = acosf(cs);
                if (turnAng > 0.6f) {
                    float cap = a->maxSpeed *
                        lb494Clampf(1.15f - turnAng * 0.42f, 0.16f, 1.0f);
                    float ramp = lb494Clampf(distTurn / 9.0f, 0.0f, 1.0f);
                    float want = cap + (a->maxSpeed - cap) * ramp;
                    if (want < targetSpeed) targetSpeed = want;
                }
            }
        }
    }
    a->blockedByPlayer = blockedByPlayer;

    // Hupe: Stillstand vor Spieler/Fahrzeug/Fussgaenger > 1,2 s.
    if ((blockedByPlayer || blockedAhead) && a->speed < 0.3f) {
        a->blockedT += dt;
        if (a->blockedT > 1.2f && a->honkCd <= 0.0f) {
            a->honkWanted = 1;
            a->honkCd = 5.0f + lb494Rand01(st) * 3.0f;
        }
    } else {
        a->blockedT = 0.0f;
    }

    // Auf schmalen Einspur-Gassen (NORTHSIDE) das Gegenverkehr-
    // Ausweichen daempfen: die volle Amplitude schob Rad/Fuss in
    // Parkreihen und Hausfronten (Hosttest S1). Speed-Regel oben
    // (langsam) bleibt, nur die Auslenkung wird kleiner.
    if (evadeTarget != 0.0f && a->segIdx >= 1 && a->segIdx < a->nSeq) {
        int cei = lb494FindEdge(g, a->seq[a->segIdx - 1], a->seq[a->segIdx]);
        if (cei >= 0 && g->edges[cei].halfW < 1.4f &&
            (g->edges[cei].flags & LB494_E_NORTHSIDE)) evadeTarget = 0.0f;
    }

    // Ausweichen weich ein/abblenden.
    float evStep = 2.6f * dt;
    float evDiff = evadeTarget - a->evade;
    if (evDiff > evStep) a->evade += evStep;
    else if (evDiff < -evStep) a->evade -= evStep;
    else a->evade = evadeTarget;

    // Ziel-Winkel + Kurven-Bremsung.
    float wantYaw = a->yaw;
    if (staring) {
        wantYaw = atan2f(pdy, pdx);
    } else {
        float oxCap = isFuss ? 1.0f : (a->kind == LB494_K_RAD ? 0.55f :
                        (a->kind == LB494_K_TRAKTOR ? 1.2f : 1.4f));
        float ox = lb494ObstacleShift(st, a, fx, fy, oxCap, tx, ty);
        // Gesamt-Lateralversatz begrenzen: Ausweichen + Hindernis
        // duerfen den Agenten nicht ueber die Hausfront schieben
        // (Hosttest S1: Rad-Streifkontakte an Hofgasse/Ring).
        float totLat = a->evade + ox;
        float maxLat = isFuss ? 2.8f :
                       (a->kind == LB494_K_RAD ? 0.6f : 1.7f);
        if (totLat > maxLat) totLat = maxLat;
        else if (totLat < -maxLat) totLat = -maxLat;
        float shX = rx * totLat;
        float shY = ry * totLat;
        wantYaw = atan2f((ty + shY) - a->y, (tx + shX) - a->x);
        if ((a->kind == LB494_K_AUTO || a->kind == LB494_K_TRAKTOR) && a->segIdx >= 1 && a->segIdx < a->nSeq) { // 598 (592 P0-2): Gier hoechstens 25 Grad zur Spurrichtung - kein Querstehen nach Ausweichen/Kollision
            int sg598 = a->segIdx - 1;
            float segYaw598 = atan2f(a->laneBy[sg598] - a->laneAy[sg598], a->laneBx[sg598] - a->laneAx[sg598]);
            float dSeg598 = lb494WrapAngle(wantYaw - segYaw598);
            if (dSeg598 > 0.45f) wantYaw = segYaw598 + 0.45f;
            else if (dSeg598 < -0.45f) wantYaw = segYaw598 - 0.45f;
        }
        if (isVeh && !fleeing) {
            float dyaw0 = lb494WrapAngle(wantYaw - a->yaw);
            float ad = fabsf(dyaw0);
            if (ad > 0.7f) {
                float f = lb494Clampf(1.0f - (ad - 0.7f) * 0.45f, 0.3f, 1.0f);
                targetSpeed *= f;
            }
        }
    }
    float dyaw = lb494WrapAngle(wantYaw - a->yaw);
    float dyawRaw = dyaw;
    float maxTurn = staring ? 2.5f : lb494MaxTurn(a);
    float turnStep = maxTurn * dt;
    if (dyaw > turnStep) dyaw = turnStep;
    else if (dyaw < -turnStep) dyaw = -turnStep;
    a->yaw += dyaw;

    // Tempo mit Beschleunigungs-/Bremsgrenzen.
    if (isFuss) {
        if (staring) { a->speed = 0.0f; }
        else {
        // Sanftes An-/Auslaufen mit Rampe (Fluchtstart nicht hart).
        float dv = targetSpeed - a->speed;
        float mxr = (targetSpeed > a->speed ? 2.2f : 4.5f) * dt;
        if (dv > mxr) dv = mxr;
        else if (dv < -mxr) dv = -mxr;
        a->speed += dv;
        if (a->speed < 0.0f) a->speed = 0.0f;
        if (a->speed > a->maxSpeed * 2.0f) a->speed = a->maxSpeed * 2.0f;
        }
    } else {
        // Rad: Ziel hinter dem Agenten (U-Wende nach Routenumkehr)
        // nur kriechend drehen, sonst schwingt der Bogen auf
        // schmalen Gassen in Hausfronten/Parkreihen (Hosttest S1).
        if (a->kind == LB494_K_RAD && fabsf(dyawRaw) > 2.0f &&
            targetSpeed > 0.7f) targetSpeed = 0.7f;
        float acc = (targetSpeed > a->speed)
                        ? ((fabsf(dyawRaw) > 0.9f) ? 0.5f :
                           ((fabsf(dyawRaw) > 0.5f) ? 0.8f : 2.6f)) : 6.5f;
        float dv = targetSpeed - a->speed;
        float dvMax = acc * dt;
        if (dv > dvMax) dv = dvMax;
        else if (dv < -dvMax) dv = -dvMax;
        a->speed += dv;
        if (a->speed < 0.0f) a->speed = 0.0f;
    }
    fx = cosf(a->yaw); fy = sinf(a->yaw);
    a->x += fx * a->speed * dt;
    a->y += fy * a->speed * dt;
    a->walkPhase += dt * a->speed * 3.4f;

    // Festsitz-Waechter: 6 s ohne 2,5 m Fortschritt (Muster:
    // Ziel-Oszillation/Kreisen am Wendepunkt oder Hindernis) ->
    // Route umkehren statt fuer immer zu kreisen. Spieler-Block
    // und Schreck-Bremsung ausgenommen (Hupe/Vorfahrt regelt die).
    if (isVeh) {
        float adx = a->x - a->stuckX, ady = a->y - a->stuckY;
        if (adx * adx + ady * ady > 6.25f) {
            a->stuckX = a->x; a->stuckY = a->y; a->stuckT = 0.0f;
        } else {
            a->stuckT += dt;
            if (a->stuckT > 6.0f && !blockedByPlayer && a->brakeT <= 0.0f &&
                a->honkCd <= 0.0f && a->segIdx >= 1) {
                int ceiW598 = lb494FindEdge(g, a->seq[a->segIdx - 1], a->seq[a->segIdx]);
                if (ceiW598 < 0 || g->edges[ceiW598].halfW < 2.2f) lb494ReverseRoute(g, a, st); // 598 (592): breite Strasse = kein Wenden, nur Stuck-Ruecksetzen unten
                a->stuckT = 0.0f;
                a->stuckX = a->x; a->stuckY = a->y;
                a->blockedT = 0.0f;
                a->evade = 0.0f;
                a->honkCd = 6.0f;
                return;
            }
        }
    }

    // Knoten erreicht: weiter, oder Routenende behandeln.
    if (arrived && !fleeing && !staring) {
        a->segIdx++;
        a->yieldT = 0.0f;
        if (a->segIdx >= a->nSeq) {
            if (isFuss) {
                a->pauseT = lb494EndPause(g, a, band, lb494Rand01(st));
                a->speed = 0.0f;
            } else {
                int start = a->seq[a->nSeq - 1];
                int prev = a->seq[a->nSeq - 2];
                const Lb494Node *c = &g->nodes[start];
                const Lb494Node *p = &g->nodes[prev];
                float inYaw = atan2f(c->y - p->y, c->x - p->x);
                int nxt = lb494PickNext(g, lb494KindFlag(a->kind), start, prev, inYaw, st);
                lb494BuildRoute(g, a, start, nxt, st);
            }
        }
    }
}

// ---- Anlage, Direktor (Spawn/Despawn) -----------------------------
static void lb494ClearAgent(Lb494Agent *a) {
    a->kind = 0; a->active = 0; a->slot = 0;
    a->x = 0.0f; a->y = 0.0f; a->yaw = 0.0f;
    a->speed = 0.0f; a->maxSpeed = 1.0f; a->walkPhase = 0.0f;
    a->nSeq = 0; a->segIdx = 0; a->side = 1;
    a->evade = 0.0f; a->pauseT = 0.0f;
    a->fleeT = 0.0f; a->fleeX = 0.0f; a->fleeY = 0.0f;
    a->brakeT = 0.0f; a->fleeCd = 0.0f; a->yieldT = 0.0f;
    a->blockedT = 0.0f; a->stuckT = 0.0f; a->stuckX = 0.0f; a->stuckY = 0.0f;
    a->honkCd = 0.0f; a->honkWanted = 0;
    a->blockedByPlayer = 0; a->witness = 0; a->seenAlert = 0;
    a->seed = 1u;
    for (int i = 0; i < LB494_MAX_ROUTE; i++) a->seq[i] = -1;
}

static void lb494Init(Lb494State *st, const Lb494Obstacle *obs, int nObs,
                      unsigned seed) {
    st->obs = obs;
    st->nObs = nObs;
    st->rng = seed ? seed : 1u;
    st->dirT = 0.0f;
    st->pX = 0.0f; st->pY = 0.0f; st->pYaw = 0.0f; st->hasYaw = 0;
    st->bld = 0; st->nBld = 0;
    int idx = 0;
    for (int kind = 0; kind < LB494_K_COUNT; kind++) {
        int cap = lb494KindCap(kind);
        for (int s = 0; s < cap; s++) {
            Lb494Agent *a = &st->ag[idx++];
            lb494ClearAgent(a);
            a->kind = kind;
            a->slot = s;
            a->seed = st->rng ^ (unsigned)(idx * 7919 + 13);
            a->walkPhase = (float)(idx % 7) * 0.9f;
        }
    }
    for (; idx < LB494_MAX_AGENTS; idx++) lb494ClearAgent(&st->ag[idx]);
    st->inited = 1;
}

static int lb494ActiveCount(const Lb494State *st, int kind) {
    int n = 0;
    for (int i = 0; i < LB494_MAX_AGENTS; i++)
        if (st->ag[i].active && st->ag[i].kind == kind) n++;
    return n;
}
static float lb494DespawnR(int kind) {
    if (kind == LB494_K_AUTO) return LB494_DESPAWN_AUTO;
    if (kind == LB494_K_FUSS) return LB494_DESPAWN_FUSS;
    if (kind == LB494_K_RAD) return LB494_DESPAWN_RAD;
    return LB494_DESPAWN_TRAK;
}
static void lb494SpawnRange(int kind, float *lo, float *hi) {
    if (kind == LB494_K_AUTO) { *lo = LB494_SPAWN_AUTO_MIN; *hi = LB494_SPAWN_AUTO_MAX; }
    else if (kind == LB494_K_FUSS) { *lo = LB494_SPAWN_FUSS_MIN; *hi = LB494_SPAWN_FUSS_MAX; }
    else if (kind == LB494_K_RAD) { *lo = LB494_SPAWN_RAD_MIN; *hi = LB494_SPAWN_RAD_MAX; }
    else { *lo = LB494_SPAWN_TRAK_MIN; *hi = LB494_SPAWN_TRAK_MAX; }
}

// Spawnversuch: freie Pool-Zelle einer Art an einer Kante im
// Spawnring um den Spieler (nie sichtbar nah), frei von anderen
// Agenten und Hindernissen. Die Route waechst vom Zielknoten aus
// in den Graphen hinein (Fahrtrichtung = Kantenrichtung).
static int lb494TrySpawn(Lb494State *st, const Lb494Graph *g, int kind,
                         float px, float py) {
    Lb494Agent *a = 0;
    for (int i = 0; i < LB494_MAX_AGENTS; i++) {
        if (!st->ag[i].active && st->ag[i].kind == kind) { a = &st->ag[i]; break; }
    }
    if (!a || g->nEdges <= 0) return 0;
    int kindFlag = lb494KindFlag(kind);
    float lo, hi;
    lb494SpawnRange(kind, &lo, &hi);
    for (int tries = 0; tries < 48; tries++) {
        int ei = lb494RandInt(st, g->nEdges);
        const Lb494Edge *e = &g->edges[ei];
        if (!(e->flags & kindFlag)) continue;
        int toNode = (lb494Rand01(st) < 0.5f) ? e->b : e->a;
        int fromNode = (toNode == e->b) ? e->a : e->b;
        int side = (kind == LB494_K_FUSS && lb494Rand01(st) < 0.5f) ? -1 : 1;
        float frac = 0.12f + 0.76f * lb494Rand01(st);
        float x, y;
        lb494LanePointAt(g, e, fromNode, frac, kind, side, &x, &y);
        float dx = x - px, dy = y - py;
        float d = sqrtf(dx * dx + dy * dy);
        if (d < lo || d > hi) continue;
        // Nie mitten im Bild auftauchen: Kandidat im Blickkegel
        // wird verworfen, ausser die Sichtlinie ist durch ein
        // registriertes Gebaeude verdeckt.
        if (lb494InViewCone(st, x, y) &&
            !lb494LosBlocked(st, px, py, x, y)) continue;
        int blocked = 0;
        float clearR = (kind == LB494_K_FUSS) ? 5.0f : 9.0f;
        for (int i = 0; i < LB494_MAX_AGENTS && !blocked; i++) {
            const Lb494Agent *o = &st->ag[i];
            if (!o->active || o == a) continue;
            float ox = o->x - x, oy = o->y - y;
            if (ox * ox + oy * oy < clearR * clearR) blocked = 1;
        }
        for (int i = 0; i < st->nObs && !blocked; i++) {
            float ox = st->obs[i].x - x, oy = st->obs[i].y - y;
            if (ox * ox + oy * oy < 12.25f) blocked = 1; // < 3,5 m
        }
        if (blocked) continue;
        const Lb494Node *u = &g->nodes[fromNode];
        const Lb494Node *v = &g->nodes[toNode];
        a->x = x; a->y = y;
        a->yaw = atan2f(v->y - u->y, v->x - u->x);
        a->side = side;
        a->maxSpeed = lb494KindSpeed(st, kind);
        a->speed = a->maxSpeed * 0.7f;
        a->evade = 0.0f; a->pauseT = 0.0f; a->fleeT = 0.0f;
        a->brakeT = 0.0f; a->fleeCd = 0.0f; a->yieldT = 0.0f;
        a->blockedT = 0.0f; a->stuckT = 0.0f; a->honkCd = lb494Rand01(st) * 3.0f;
        a->honkWanted = 0; a->witness = 0; a->seenAlert = 0; a->seenAge = 0.0f;
        lb494BuildRoute(g, a, fromNode, toNode, st);
        a->active = 1;
        return 1;
    }
    return 0;
}

// Direktor-Takt (0,5 s): Despawn ausserhalb der Radien, dann
// Spawn bis zum Tagesziel je Art.
static void lb494DirectorTick(Lb494State *st, const Lb494Graph *g,
                              float px, float py, float hour, float dt) {
    if (!st->inited) return;
    st->dirT -= dt;
    if (st->dirT > 0.0f) return;
    st->dirT = 0.5f;
    int band = lb494BandOfHour(hour);
    for (int i = 0; i < LB494_MAX_AGENTS; i++) {
        Lb494Agent *a = &st->ag[i];
        if (!a->active) continue;
        float dx = a->x - px, dy = a->y - py;
        float r = lb494DespawnR(a->kind);
        float d2 = dx * dx + dy * dy;
        if (d2 > r * r) {
            // Kein Pop-out im Bild: erst ausserhalb des Blickkegels
            // (oder verdeckt) despawnen; im Kegel erst weit draussen.
            float hard = r * 1.8f;
            if (d2 > hard * hard || !lb494InViewCone(st, a->x, a->y) ||
                lb494LosBlocked(st, px, py, a->x, a->y)) a->active = 0;
        }
    }
    for (int kind = 0; kind < LB494_K_COUNT; kind++) {
        int target = (int)(lb494KindCap(kind) * lb494Density(kind, band) + 0.5f);
        // Fehlschlag einer Art blockiert den Takt nicht: feste
        // Zahl Versuche je Art, dann zur naechsten Art weiter.
        int tries = 0;
        while (lb494ActiveCount(st, kind) < target && tries++ < 6) {
            lb494TrySpawn(st, g, kind, px, py);
        }
    }
}

// Alle aktiven Agenten einen Schritt (Aufruf je Bildfolge).
static void lb494StepAll(Lb494State *st, const Lb494Graph *g,
                         float px, float py, float hour, int wanted,
                         float dt) {
    if (!st->inited || dt <= 0.0f) return;
    for (int i = 0; i < LB494_MAX_AGENTS; i++)
        lb494StepAgent(st, g, &st->ag[i], px, py, hour, wanted, dt);
}

// ---- Ereignisse (488 Kampf / 490 Fahndung) --------------------------
// kind 1 = Schuss/Schlag-Laerm (Radius 26 m), 2 = Explosion (36 m).
// Fussgaenger fliehen vom Ereignis weg und merken es sich als
// Zeuge (seenAlert, s. lb494WitnessNear); Autos/Raeder bremsen
// erschrocken und hupen einmal. 490 kann Zeugen zahlen und daraus
// Fahndung fuettern, 488 ruft dies bei Schuss/Treffer/Explosion.
static void lb494Alert(Lb494State *st, float x, float y, int kind) {
    if (!st->inited) return;
    float rad = (kind == 2) ? 36.0f : 26.0f;
    for (int i = 0; i < LB494_MAX_AGENTS; i++) {
        Lb494Agent *a = &st->ag[i];
        if (!a->active) continue;
        float dx = a->x - x, dy = a->y - y;
        float d = sqrtf(dx * dx + dy * dy);
        if (d > rad) continue;
        if (a->kind == LB494_K_FUSS) {
            a->seenAlert = 1; a->seenAge = 0.0f;
            if (a->fleeCd <= 0.0f) {
                float ang = atan2f(dy, dx);
                float jit = (float)((a->seed >> 3) % 100) / 100.0f - 0.5f;
                ang += jit * 1.4f; // +/- ~40 Grad Streuung
                a->fleeX = a->x + cosf(ang) * 18.0f;
                a->fleeY = a->y + sinf(ang) * 18.0f;
                a->fleeT = (kind == 2) ? 7.0f : 5.0f;
                a->fleeCd = 9.0f;
                a->pauseT = 0.0f;
                a->witness = 0;
            }
        } else {
            if (a->brakeT < 1.5f) a->brakeT = 1.5f;
            if (d < 16.0f && a->honkCd <= 0.0f) {
                a->honkWanted = 1;
                a->honkCd = 6.0f;
            }
        }
    }
}

// Zeugen in der Naehe: nur frische seenAlert (< 20 s, Ablauf im
// Schritt) mit freier Sichtlinie zum Punkt (registrierte
// Gebaeude-Rechtecke; ohne Rechtecke gilt die Linie als frei).
// Der Spiel-Adapter zaehlt zusaetzlich mit der Bestands-losClear.
static int lb494WitnessNear(const Lb494State *st, float x, float y, float r) {
    int n = 0;
    for (int i = 0; i < LB494_MAX_AGENTS; i++) {
        const Lb494Agent *a = &st->ag[i];
        if (!a->active || a->kind != LB494_K_FUSS || !a->seenAlert ||
            a->seenAge > 20.0f) continue;
        float dx = a->x - x, dy = a->y - y;
        if (dx * dx + dy * dy >= r * r) continue;
        if (lb494LosBlocked(st, a->x, a->y, x, y)) continue;
        n++;
    }
    return n;
}
static void lb494ClearSeen(Lb494State *st) {
    for (int i = 0; i < LB494_MAX_AGENTS; i++) {
        st->ag[i].seenAlert = 0; st->ag[i].seenAge = 0.0f;
    }
}

// ---- Tiere (Hund/Katze/Voegel, reine Logik) -------------------------
#define LB494_MAX_DOGS 3
#define LB494_MAX_DOG_WP 4
#define LB494_MAX_CATS 2
#define LB494_BIRD_FLOCKS 2
#define LB494_BIRDS 3

typedef struct Lb494Dog {
    float x, y, yaw, walkPhase;
    float pauseT;
    int sniff;         // Kopf unten (Adapter posed so)
    int wp;            // aktuelles Wegpunkt-Ziel
    float fleeT;       // Restzeit in s: heimlaufen (0 = normal)
    int started;
} Lb494Dog;

typedef struct Lb494Cat {
    float x, y, yaw, pauseT, tailPhase;
    int anchor;        // Ziel-Anker (0/1), nach Ankunft Wechsel
    int trips;
    int started;
} Lb494Cat;

typedef struct Lb494Flock {
    float cx, cy, r, h, omega, phase, t;
} Lb494Flock;

typedef struct Lb494AnimalState {
    Lb494Dog dogs[LB494_MAX_DOGS];
    float dogWp[LB494_MAX_DOGS][LB494_MAX_DOG_WP][2];
    int dogNWp[LB494_MAX_DOGS];
    Lb494Cat cats[LB494_MAX_CATS];
    float catWp[LB494_MAX_CATS][2][2];
    Lb494Flock flocks[LB494_BIRD_FLOCKS];
    int inited;
} Lb494AnimalState;

static void lb494AnimalInit(Lb494AnimalState *as) {
    for (int i = 0; i < LB494_MAX_DOGS; i++) {
        Lb494Dog *d = &as->dogs[i];
        d->x = 0.0f; d->y = 0.0f; d->yaw = 0.0f; d->walkPhase = 0.0f;
        d->pauseT = 0.0f; d->sniff = 0; d->wp = 0; d->fleeT = 0;
        d->started = 0;
        as->dogNWp[i] = 0;
        for (int w = 0; w < LB494_MAX_DOG_WP; w++) {
            as->dogWp[i][w][0] = 0.0f; as->dogWp[i][w][1] = 0.0f;
        }
    }
    for (int i = 0; i < LB494_MAX_CATS; i++) {
        Lb494Cat *c = &as->cats[i];
        c->x = 0.0f; c->y = 0.0f; c->yaw = 0.0f; c->pauseT = 0.0f;
        c->tailPhase = (float)i * 1.3f; c->anchor = 0; c->trips = 0;
        c->started = 0;
        for (int a2 = 0; a2 < 2; a2++) {
            as->catWp[i][a2][0] = 0.0f; as->catWp[i][a2][1] = 0.0f;
        }
    }
    // Vogel-Schwaerme ueber Hauptstrasse und Hofgasse/Bahnhof.
    as->flocks[0].cx = 0.0f; as->flocks[0].cy = -32.0f;
    as->flocks[0].r = 16.0f; as->flocks[0].h = 13.0f;
    as->flocks[0].omega = 0.22f; as->flocks[0].phase = 0.0f; as->flocks[0].t = 0.0f;
    as->flocks[1].cx = 43.0f; as->flocks[1].cy = -54.0f;
    as->flocks[1].r = 12.0f; as->flocks[1].h = 12.0f;
    as->flocks[1].omega = -0.27f; as->flocks[1].phase = 2.0f; as->flocks[1].t = 0.0f;
    as->inited = 1;
}

static void lb494DogSetLoop(Lb494AnimalState *as, int idx,
                            const float pts[][2], int n) {
    if (idx < 0 || idx >= LB494_MAX_DOGS || n < 1) return;
    if (n > LB494_MAX_DOG_WP) n = LB494_MAX_DOG_WP;
    for (int i = 0; i < n; i++) {
        as->dogWp[idx][i][0] = pts[i][0];
        as->dogWp[idx][i][1] = pts[i][1];
    }
    as->dogNWp[idx] = n;
}
static void lb494CatSetAnchors(Lb494AnimalState *as, int idx,
                               float ax, float ay, float bx, float by) {
    if (idx < 0 || idx >= LB494_MAX_CATS) return;
    as->catWp[idx][0][0] = ax; as->catWp[idx][0][1] = ay;
    as->catWp[idx][1][0] = bx; as->catWp[idx][1][1] = by;
}

// Ereignis fuer Tiere: Hunde laufen heim, Katzen stieben los.
static void lb494AlertAnimals(Lb494AnimalState *as, float x, float y,
                              int kind) {
    if (!as->inited) return;
    float rad = (kind == 2) ? 36.0f : 26.0f;
    for (int i = 0; i < LB494_MAX_DOGS; i++) {
        Lb494Dog *d = &as->dogs[i];
        if (!d->started) continue;
        float dx = d->x - x, dy = d->y - y;
        if (dx * dx + dy * dy < rad * rad) d->fleeT = 6.0f;
    }
    for (int i = 0; i < LB494_MAX_CATS; i++) {
        Lb494Cat *c = &as->cats[i];
        if (!c->started) continue;
        float dx = c->x - x, dy = c->y - y;
        if (dx * dx + dy * dy < rad * rad || c->pauseT > 0.0f) {
            c->pauseT = 0.0f; // sofort losstieben
        }
    }
}

// Hund: Schleife aus Wegpunkten, Trab/Schnueffel-Pausen; bei
// Flucht geradewegs zum Startpunkt (Heim). Gibt 1 zurueck wenn
// der Adapter das Tier posen soll (Nahbereich); ausserhalb 95 m
// bleibt die Pose stehen (Adapter blendet aus).
static int lb494DogStep(Lb494AnimalState *as, int idx, float px, float py,
                        float dt) {
    if (!as->inited || idx < 0 || idx >= LB494_MAX_DOGS) return 0;
    Lb494Dog *d = &as->dogs[idx];
    int n = as->dogNWp[idx];
    if (n < 1 || dt <= 0.0f) return 0;
    if (!d->started) {
        d->x = as->dogWp[idx][0][0]; d->y = as->dogWp[idx][0][1];
        d->wp = (n > 1) ? 1 : 0;
        d->started = 1;
        d->pauseT = 2.0f;
    }
    float dxp = px - d->x, dyp = py - d->y;
    if (dxp * dxp + dyp * dyp > 95.0f * 95.0f) return 0;
    if (d->fleeT > 0.0f) d->fleeT -= dt;
    float tx, ty, speed;
    d->sniff = 0;
    if (d->fleeT > 0.0f) {
        tx = as->dogWp[idx][0][0]; ty = as->dogWp[idx][0][1];
        speed = 3.4f;
    } else {
        tx = as->dogWp[idx][d->wp][0]; ty = as->dogWp[idx][d->wp][1];
        speed = 2.1f;
    }
    float dx = tx - d->x, dy = ty - d->y;
    float dist = sqrtf(dx * dx + dy * dy);
    if (d->pauseT > 0.0f) {
        d->pauseT -= dt;
        d->sniff = 1;
        if (d->pauseT <= 0.0f && d->fleeT <= 0.0f && dist < 0.4f) {
            d->wp = (d->wp + 1) % n;
        }
        return 1;
    }
    if (dist < 0.4f) {
        if (d->fleeT > 0.0f) { d->fleeT = 0.0f; d->pauseT = 4.0f; }
        else { d->pauseT = 2.0f + (float)((idx * 3 + d->wp * 5) % 4); d->wp = (d->wp + 1) % n; }
        d->sniff = 1;
        return 1;
    }
    float wantYaw = atan2f(dy, dx);
    float dyaw = lb494WrapAngle(wantYaw - d->yaw);
    float step = 3.5f * dt;
    if (dyaw > step) dyaw = step;
    else if (dyaw < -step) dyaw = -step;
    d->yaw += dyaw;
    float fx = cosf(d->yaw), fy = sinf(d->yaw);
    float mv = speed * dt;
    if (mv > dist) mv = dist;
    d->x += fx * mv; d->y += fy * mv;
    d->walkPhase += dt * speed * 4.2f;
    return 1;
}

// Katze: Sitzen (Schwanzwedeln) <-> Stieben zwischen zwei Ankern.
static int lb494CatStep(Lb494AnimalState *as, int idx, float px, float py,
                        float dt) {
    if (!as->inited || idx < 0 || idx >= LB494_MAX_CATS) return 0;
    Lb494Cat *c = &as->cats[idx];
    if (!c->started) {
        c->x = as->catWp[idx][0][0]; c->y = as->catWp[idx][0][1];
        c->anchor = 1;
        c->started = 1;
        c->pauseT = 6.0f + (float)idx * 4.0f;
    }
    float dxp = px - c->x, dyp = py - c->y;
    if (dxp * dxp + dyp * dyp > 95.0f * 95.0f) return 0;
    c->tailPhase += dt * 3.0f;
    float tx = as->catWp[idx][c->anchor][0];
    float ty = as->catWp[idx][c->anchor][1];
    if (c->pauseT > 0.0f) {
        c->pauseT -= dt;
        return 1;
    }
    float dx = tx - c->x, dy = ty - c->y;
    float dist = sqrtf(dx * dx + dy * dy);
    if (dist < 0.3f) {
        c->trips++;
        c->anchor = 1 - c->anchor;
        c->pauseT = 6.0f + (float)(c->trips % 4) * 3.0f;
        return 1;
    }
    c->yaw = atan2f(dy, dx);
    float mv = 4.2f * dt;
    if (mv > dist) mv = dist;
    c->x += dx / dist * mv; c->y += dy / dist * mv;
    return 1;
}

// Schwarm-Schritt + Vogelzustand (Position/Yaw/Fluegelschlag).
static void lb494BirdFlockStep(Lb494AnimalState *as, float dt) {
    if (!as->inited || dt <= 0.0f) return;
    for (int f = 0; f < LB494_BIRD_FLOCKS; f++) {
        as->flocks[f].phase += as->flocks[f].omega * dt;
        as->flocks[f].t += dt;
    }
}
static void lb494BirdState(const Lb494AnimalState *as, int flock, int bird,
                           float *outX, float *outY, float *outZ,
                           float *outYaw, float *outFlap) {
    const Lb494Flock *f = &as->flocks[flock];
    float ang = f->phase + (float)bird * 2.1f;
    float ca = cosf(ang), sa = sinf(ang);
    *outX = f->cx + ca * f->r;
    *outY = f->cy + sa * f->r;
    *outZ = f->h + sinf(f->t * 0.7f + (float)bird * 1.9f) * 0.8f;
    float dirSign = (f->omega >= 0.0f) ? 1.0f : -1.0f;
    *outYaw = ang + dirSign * LB494_PI * 0.5f;
    *outFlap = sinf(f->t * 9.0f + (float)bird * 1.7f);
}

// ---- Graph aus Segmenten bauen (477-Skalierung) --------------------
// Baut Knoten/Kanten aus einer Segmentliste (x1,y1,x2,y2,klasse
// wie OsmRoadSeg/kOsmRoadSegs bzw. die 477er Liste). Endpunkte
// innerhalb 0,35 m werden ein Knoten. Klassen: 0 Haupt/Fern,
// 1 Vorrang, 2 Wohn (Auto+Fuss+Rad), 3 Service (Auto+Fuss),
// 4 Feldweg (Traktor+Fuss), 5 Pfad (Fuss), >=6 Fuss. Halbbreiten
// wie t349RoadW im Bestand (volle Breiten 7.5/6/5.5/3.5/2.5/1.8).
// Einmaliger Aufbau zur Ladezeit; der Integrator 477 legt die
// Puffer (feste Groesse) bereit. Rueckgabe Kanten- oder -1 Fehler.
// Gebaeudefilter (auch ohne 477 Pflicht): Segmente, deren
// auf Halbbreite+margin aufgeblasene Linie ein Gebaeude-Rechteck
// trifft, werden verworfen (rohe OSM-Mittellinien durchschneiden
// sonst Gebaeude). margin deckt Spurversatz + Fahrzeug-Halbbreite
// ab (Empfehlung 1,8 m; Hosttest S5 misst die Tiefentreffer).
// bld=0/nBld=0 schaltet den Filter ab (nur fuer Tests ohne Daten).
typedef struct Lb494Seg {
    float x1, y1, x2, y2;
    int klasse;
} Lb494Seg;

static int lb494FindOrAddNode(Lb494Node *nodes, int *nNodes, int maxNodes,
                              float x, float y) {
    for (int i = 0; i < *nNodes; i++) {
        float dx = nodes[i].x - x, dy = nodes[i].y - y;
        if (dx * dx + dy * dy < 0.1225f) return i; // 0,35 m
    }
    if (*nNodes >= maxNodes) return -1;
    int id = (*nNodes)++;
    nodes[id].x = x; nodes[id].y = y; nodes[id].flags = 0;
    return id;
}

static int lb494BuildGraphFromSegs(const Lb494Seg *segs, int nSegs,
                                   Lb494Node *nodes, int maxNodes,
                                   Lb494Edge *edges, int maxEdges,
                                   const Lb494Rect *bld, int nBld,
                                   float margin, int *outNodes) {
    static const float hwTab[6] = {3.75f, 3.0f, 2.75f, 1.75f, 1.25f, 0.9f};
    int nNodes = 0, nEdges = 0;
    for (int i = 0; i < nSegs; i++) {
        const Lb494Seg *s = &segs[i];
        float dx = s->x2 - s->x1, dy = s->y2 - s->y1;
        if (dx * dx + dy * dy < 0.25f) continue; // < 0,5 m: verwerfen
        int kl0 = s->klasse < 0 ? 0 : (s->klasse > 5 ? 5 : s->klasse);
        if (bld && nBld > 0 && margin >= 0.0f) {
            float infl = hwTab[kl0] + margin;
            int hit = 0;
            for (int bi = 0; bi < nBld; bi++) {
                if (lb494SegRectHit(s->x1, s->y1, s->x2, s->y2,
                                    &bld[bi], infl)) { hit = 1; break; }
            }
            if (hit) continue; // Achse durch Gebaeude: verwerfen
        }
        int a = lb494FindOrAddNode(nodes, &nNodes, maxNodes, s->x1, s->y1);
        int b = lb494FindOrAddNode(nodes, &nNodes, maxNodes, s->x2, s->y2);
        if (a < 0 || b < 0 || a == b) {
            if (outNodes) *outNodes = nNodes;
            return -1;
        }
        int dup = 0;
        for (int j = 0; j < nEdges; j++) {
            if ((edges[j].a == a && edges[j].b == b) ||
                (edges[j].a == b && edges[j].b == a)) { dup = 1; break; }
        }
        if (dup) continue;
        if (nEdges >= maxEdges) {
            if (outNodes) *outNodes = nNodes;
            return -1;
        }
        int kl = s->klasse;
        int flags;
        if (kl <= 2) flags = LB494_E_CAR | LB494_E_PED | LB494_E_RAD;
        else if (kl == 3) flags = LB494_E_CAR | LB494_E_PED;
        else if (kl == 4) flags = LB494_E_TRAKTOR | LB494_E_PED;
        else flags = LB494_E_PED;
        edges[nEdges].a = a;
        edges[nEdges].b = b;
        edges[nEdges].halfW = hwTab[kl < 0 ? 0 : (kl > 5 ? 5 : kl)];
        edges[nEdges].flags = flags;
        nEdges++;
    }
    if (outNodes) *outNodes = nNodes;
    return nEdges;
}

// ---- Kernnetz der Hand-Karte (469) ----------------------------------
// Knoten/Kanten aus den gebauten Strassen in buildVillage:
// 599: Fahrzeug-Slots 0..9 auf echter Regerstrasse (roads596, s-geordnet mit
// Bank/Thomas/Tank-Snaps); Fuss/Rad-Netz darunter unveraendert (Torweg x=0 etc.).
// Alt: Hauptstrasse (y=-32, Gebaeudefronten/Gehwege wie 396-alltag),
// Torweg/Heimweg (x=0), Nordverbinder x=-30/x=38 zum Ring Nord
// (y=-16.5), Gartenweg y=-20.6, Kirchenweg x=40, Bahnhofsweg
// x=50, Ostweg ueber x=46.25 (daRoute 396), Hofgasse (y=-53.8),
// Rueckgasse (y=-44.3), Schulweg x=-47 und der West-Feldweg
// (387-Anschluss, Punkte aus 465). Autos nur auf Hauptstrasse.
// 536a-Fix: Suedring/Links/Ring-Aussen/Rueckgasse-West gestrichen -
// deren Kanten unten auf Flag 0 (Knoten bleiben, kein Agent faehrt mehr dort).
// (Ring Nord ist mit Parkwagen und Haeusern beidseits 3,6 m eng:
// nur Fuss/Rad); Hofgasse/Rueckgasse/Torweg sind zu eng
// bzw. durch Parkwagen blockiert und bleiben Fuss/Rad.
#define LB494_N_SCHOOL 8

static const Lb494Node kLb494CoreNodes[44] = {
    {-88.7f, -50.1f, 0}, {-81.8f, -42.5f, 0}, {-66.4f, -33.4f, 0}, // 599: Hauptstrassen-Slots 0..9 = Regerstrasse (roads596) West->Ost
    {-31.6f, -10.9f, 0}, {-24.0f, -6.6f, LB494_N_SHOP}, // Bank-Snap (596-Zentrum -19/-15,6 auf Linie projiziert)
    {-10.8f, 0.8f, LB494_N_SHOP}, {-0.5f, 6.6f, 0}, // Thomas-Snap (599 SHOP-Ziel)
    {23.6f, 16.6f, 0}, {65.9f, 34.2f, 0}, // Tank-Snap
    {145.1f, 61.0f, 0},
    {0.0f, -26.0f, 0}, {0.0f, -22.0f, LB494_N_PUB}, {0.0f, -20.6f, 0},
    {0.0f, -14.0f, 0},
    {-30.0f, -16.5f, 0}, {-84.0f, -16.5f, 0}, {38.0f, -16.5f, 0},
    {84.0f, -16.5f, 0},
    {-130.0f, -68.0f, 0}, {-62.0f, -68.0f, 0}, {0.0f, -68.0f, 0},
    {43.0f, -68.0f, 0}, {130.0f, -68.0f, 0},
    {-104.0f, -53.8f, 0}, {-62.0f, -44.3f, 0}, {0.0f, -44.3f, 0}, // 601: 24/25 auf Rueckgasse (Heimweg-Spur lief durch haus47/596-Reihe)
    {43.0f, -53.8f, 0}, {50.0f, -53.8f, LB494_N_HOME}, {61.0f, -53.8f, 0},
    {40.0f, -43.2f, LB494_N_SHOP}, {46.25f, -43.2f, 0}, {46.25f, -53.5f, 0},
    {-47.0f, -27.2f, LB494_N_SCHOOL},
    {-66.0f, -44.3f, 0}, {34.0f, -44.3f, 0}, {36.0f, -43.2f, 0},
    {-56.0f, -20.6f, 0}, {-30.0f, -20.8f, 0}, {-10.5f, -20.8f, 0}, // 601: 37/38 im Hofgasse-Korridor (Bank suedlich / haus5+20 noerdlich frei)
    {38.0f, -20.6f, 0}, {56.0f, -20.6f, 0},
    {-127.0f, -23.0f, 0}, {-107.9f, -36.6f, 0}, {-88.7f, -50.1f, 0} // 599: Feldweg-Slots = West-Anschluss (OSM, wie Navi598)
};
// Kanten: Hauptstrasse(9) Torweg(4) Verbinder(4: je 2 Teilstuecke
// ueber die Gartenweg-Knoten) Ring(2) Hofgasse(2) Kirchenweg(1)
// Ostweg(3) Schulweg(1) Gartenweg(2) Feldweg(2) = 39 Eintraege (601: +3 Rueckgasse-Links).
// 536a-Fix: Suedring(4)/Links(2)/Ring-Aussen(2)/Rueckgasse-West(1)
// auf Flag 0 stillgelegt (Knoten/Indizes unveraendert) - Agenten
// betreten diese Kanten nicht mehr (Spawn/PickNext pruefen Flags).
// Bewusst weggelassen (Fuss-Spur laege im
// Bestand in Gebaeuden): Rueckgasse y=-44.3 (Bank/Baumarkt/Markt-
// Rueckwaende), Bahnhofsweg x=50 (haus12/haus37), Hofgasse-Mitte
// x=0..50 (Kirche-Suedwand), Link Ost x=43 (Kirche), Gartenweg
// West x=-56..-30 (Schule). Erreichbarkeit bleibt ueber
// Kirchenweg/Ostweg (daRoute-396-Spuren x=40/x=46.25) und
// Hofgasse-Ost ab x=50 (Haus bei (60,-55.5) an der Nordspur).
static const Lb494Edge kLb494CoreEdges[39] = { // 601: 39 (Rueckgasse y=-44.3 statt Heimweg durch 596-Reihe)
    {0, 1, 2.75f, LB494_E_CAR | LB494_E_RAD}, // 599 Regerstrasse Kl.2 (5,5 m), Fuss nicht auf Fahrbahn
    {1, 2, 2.75f, LB494_E_CAR | LB494_E_RAD}, // 599 Regerstrasse Kl.2 (5,5 m), Fuss nicht auf Fahrbahn
    {2, 3, 2.75f, LB494_E_CAR | LB494_E_RAD}, // 599 Regerstrasse Kl.2 (5,5 m), Fuss nicht auf Fahrbahn
    {3, 4, 2.75f, LB494_E_CAR | LB494_E_RAD}, // 599 Regerstrasse Kl.2 (5,5 m), Fuss nicht auf Fahrbahn
    {4, 5, 2.75f, LB494_E_CAR | LB494_E_RAD}, // 599 Regerstrasse Kl.2 (5,5 m), Fuss nicht auf Fahrbahn
    {5, 6, 2.75f, LB494_E_CAR | LB494_E_RAD}, // 599 Regerstrasse Kl.2 (5,5 m), Fuss nicht auf Fahrbahn
    {6, 7, 2.75f, LB494_E_CAR | LB494_E_RAD}, // 599 Regerstrasse Kl.2 (5,5 m), Fuss nicht auf Fahrbahn
    {7, 8, 2.75f, LB494_E_CAR | LB494_E_RAD}, // 599 Regerstrasse Kl.2 (5,5 m), Fuss nicht auf Fahrbahn
    {8, 9, 2.75f, LB494_E_CAR | LB494_E_RAD}, // 599 Regerstrasse Kl.2 (5,5 m), Fuss nicht auf Fahrbahn
    {4, 10, 1.8f, 0}, // 601: Torweg-Diagonale stillgelegt (Spur in Bank-NE-Ecke + platz; Torweg-Komponente wandert lokal, 599-Muster)
    {10, 11, 1.8f, LB494_E_PED | LB494_E_RAD},
    {11, 12, 1.8f, LB494_E_PED | LB494_E_RAD},
    {12, 13, 1.8f, LB494_E_PED | LB494_E_RAD},
    {3, 37, 1.8f, LB494_E_PED | LB494_E_RAD},
    {37, 14, 1.8f, LB494_E_PED | LB494_E_RAD},
    {5, 39, 1.8f, 0}, // 599: Ost-Verbinder aus (Diagonal 47 m ueber Markt-Grundstueck; Ost-Komponente wandert lokal)
    {39, 16, 1.8f, 0}, // 599: s.o. (536a-Muster)
    {15, 14, 1.8f, 0}, // 536a-Fix: Nordring-Aussen gestrichen
    {16, 17, 1.8f, 0}, // 536a-Fix: Nordring-Aussen gestrichen
    {18, 19, 1.8f, 0}, // 536a-Fix: Suedring gestrichen
    {19, 20, 1.8f, 0}, // 536a-Fix: Suedring gestrichen
    {20, 21, 1.8f, 0}, // 536a-Fix: Suedring gestrichen
    {21, 22, 1.8f, 0}, // 536a-Fix: Suedring gestrichen
    {19, 24, 1.8f, 0}, // 536a-Fix: Sued-Link gestrichen
    {20, 25, 1.8f, 0}, // 536a-Fix: Sued-Link gestrichen
    {23, 24, 1.1f, 0}, // 536a-Fix: Rueckgasse-West gestrichen
    {24, 25, 0.55f, LB494_E_PED}, // 601: Rueckgasse-Spur zwischen 596-Reihen (y=-49/-39.5 frei), keine Fahrbahn
    {6, 29, 1.0f, 0}, // 599: Hofgasse-Anschluss aus (Diagonal 64 m ab Reger; Suedost-Komponente wandert lokal)
    {29, 30, 0.55f, LB494_E_PED},
    {30, 31, 0.75f, LB494_E_PED},
    {31, 27, 0.75f, LB494_E_PED},
    {2, 32, 1.0f, LB494_E_PED},
    {37, 38, 0.35f, LB494_E_PED}, // 601: schmale Spur im Korridor y=-20.8 (Bank/haus5/haus20 mit 0,3m-Puffer frei)
    {39, 40, 0.8f, LB494_E_PED},
    {41, 42, 2.75f, LB494_E_TRAKTOR | LB494_E_PED},
    {42, 43, 2.75f, LB494_E_TRAKTOR | LB494_E_PED},
    {24, 33, 1.0f, LB494_E_PED}, // 601: Rueckgasse West (N24<->N33, y=-44.3)
    {2, 33, 1.0f, LB494_E_PED}, // 601: Reger R2 -> Rueckgasse West (x=-66 frei)
    {25, 13, 1.8f, LB494_E_PED | LB494_E_RAD} // 601: Rueckgasse Ost -> Torweg (x=0, Bank/Baumarkt frei)
};
static const Lb494Graph kLb494CoreGraph = {kLb494CoreNodes, 44, kLb494CoreEdges, 39, 1.0f};

// Parkende Autos als Hindernisse (Kreis r=1.5): alle makeCar-
// Standorte des Bestands (Heim-Parkplatz, Ring innen, Hofgasse,
// Rueckgasse) plus die 494er-Erganzungen (Anlage im Adapter unten
// ueber makeCar). 536a-Fix: Plaetze der gestrichenen Wagen
// (Suedring, Ring-Aussen, Rueckgasse-West) auf die neuen Plaetze
// der 494er-Wagen umgesetzt; 28 unveraendert, die fuenf
// ueberzaehligen Slots decken die Wagenenden der Neueren ab.
#define LB494_CORE_PARKED_N 28
static const Lb494Obstacle kLb494CoreParked[LB494_CORE_PARKED_N] = { // 509r: Koordinaten an makeCar-Standorte angeglichen
    {-23.5f, -10.5f, 1.5f}, {-19.5f, -10.5f, 1.5f}, {-16.0f, -10.5f, 1.5f},
    {27.5f, -44.3f, 2.3f}, // 586: Tankstellen-Wagen an der Hofgasse (W7.17, war 23.9/-29.0 Vorplatz)
    {-38.60f, -19.47f, 1.5f}, {33.0f, -17.15f, 1.5f}, {39.6f, -17.15f, 1.5f}, // 599 P4: von Fahrbahn (d0,8) auf suedl. Verge (d3,4)
    {-52.0f, -16.2f, 1.5f}, {46.1f, -17.15f, 1.5f},
    {-46.24f, -15.83f, 1.5f}, {54.0f, -17.3f, 1.5f}, // 599 P9: noerdl. Verge d3,8 (+536a-Fix: neue 494-Plaetze)
    {51.0f, -53.9f, 1.5f}, {-30.0f, -53.85f, 1.5f}, {8.0f, -53.85f, 1.5f},
    {54.0f, -53.85f, 1.5f}, {-44.0f, -53.85f, 1.5f}, // 599: Luecke vor haus45 (war in Footprint) + 536a-Fix (Rennsaeule -52 frei)
    {-44.0f, -44.3f, 1.5f}, {16.0f, -44.3f, 1.5f},
    {-24.0f, -53.85f, 1.5f}, {40.0f, -53.85f, 1.5f}, // 536a-Fix
    {-22.6f, -53.85f, 1.5f}, {41.4f, -53.85f, 1.5f}, // 536a-Fix: Wagenenden
    {-45.03f, -15.53f, 1.5f}, {54.4f, -17.3f, 1.5f}, // 599 P22: noerdl. Verge d3,4 (+536a-Fix: Wagenenden)
    {-42.6f, -53.85f, 1.5f}, {36.0f, -53.85f, 1.5f}, // 536a-Fix: Wagenende zu (-44)
    {-58.0f, -44.3f, 1.5f}, {26.0f, -44.3f, 1.5f}
};

#endif // LEBEN494_H
