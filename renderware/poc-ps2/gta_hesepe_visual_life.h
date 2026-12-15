// Wahrzeichen-Belebung fuer die 1:1-Welt Bramsche-Hesepe (1600 m x
// 1600 m, Ursprung (0,0) = LAB-Halle): zwei niedersaechsische
// Windraeder auf den suedwestlichen Feldern, das B68-Hinweisportal
// noerdlich der Anschlussstelle B68/B218 und warmes Fenster-Gluehen
// an Kirche, Bahnhof und Sonderpostenmarkt. Aus 200 bis 450 m
// Entfernung bleibt die Skyline dadurch als lebendig lesbar, ohne
// einen einzigen zusaetzlichen Mesh- oder Texturaufwand.
//
// Reines C++98 (ee-g++ 3.2.3): kein Heap, kein STL, nur feste
// Arrays im kleinen Zustandsblock. Host-Vertrag wie in den
// Schwester-Modulen: das Modul meldet jede Box genau einmal und
// berechnet nur Mittelpunkte, Drehungen und Farben selbst.
//
// HOST-API (HesepeVlHost):
//   addBox(cx, cy, cz, yaw, pitch, roll, hx, hy, hz, texId,
//          r, g, b, glow) legt eine Box an und gibt ihren Handle
//          (>= 0) zurueck oder -1 bei vollem Host-Pool. Drehung
//          R = Rz(yaw) * Ry(pitch) * Rx(roll); statische Boxen
//          nutzen pitch = roll = 0 (reine Drehung um die Z-Achse,
//          texId -1 = reine Farbe, glow 1 = Leuchtflaeche abends).
//   updateRotBox(handle, cx, cy, cz, yaw, pitch, roll, r, g, b,
//          glow) setzt Mittelpunkt, Drehung und Farbe einer
//          bestehenden Box neu (Halbmasse bleiben vom addBox).
// Eine Wand-Kollision meldet dieses Modul bewusst NIE (0 wallCols):
// Turmfuesse und Portalpfeiler stehen abseits aller Fahrbahnen und
// Gebaeude, die Host-Kollision bleibt unangetastet.
//
// BOXBUDGET (50-FPS-Garantie): je Windrad 7 Boxen (Plinthe, Turm,
// Gondel, 3 Rotorblaetter, Flugwarnlicht) = 14, Portal 5 Boxen
// (2 Pfeiler, Balken, Hinweisschild, Gelbband) und 3 Glueh-Boxen
// (Kirche, Bahnhof, Markt) = 22 Boxen gesamt (Deckel 24).
//
// BAUSTANDORTE (gegen hesepe_real_data.h geprueft, s. Test):
//   Windrad West  (-140, -680) auf dem Feld westlich der D3-Route,
//     7,5 m noerdlich der Feldweg-Mittellinie (-250,-700)-(60,-665);
//     naechstes Gebaeude (150,-460) bzw. (-60,-820) ueber 150 m weg.
//   Windrad Ost   (280, -860) auf dem suedlichen Feld, ueber 100 m
//     von jedem Weg (D3-Ast 340,-720..410,-880) und Haus entfernt.
//   B68-Portal    Westpfeiler exakt (735, -420); der Balken spannt
//     36 m ost-suedostlich (yaw -15,5 Grad, senkrecht zur B68 bei
//     (788,-320)-(752,-450)) und ueberquert die Fahrbahn bei etwa
//     (758, -427). Kleinstes Lichtmass unter dem Hinweisschild:
//     5,5 m (Bulli und Bus passieren mit Reserve).
//   Glueh-Boxen  duenne Platten 0,25 m vor den Fassaden von
//     Kirchturm (1062,-175, Bau 311), Bahnhof (1080,-440) und
//     Sonderpostenmarkt (1020,300) - beruehren kein Bauwerk.
//
// VL-TICK (einmal je Bild): vlTick(&st, host, dt, nightGlow) mit
// dt in Sekunden (wird auf 0..0,25 geklemmt) und nightGlow 0..1
// (0 = Tag, 1 = tiefe Nacht, wird geklemmt). Aktualisiert nur die
// 6 Rotorblatt-Boxen (Rollen-Winkel, je 120 Grad versetzt, 0,9
// rad/s = 8,6 U/min, langsam und stetig), die 2 Flugwarnlichter
// (Rotblinken, Periode 1,6 s, nur bei nightGlow > 0,35) und die
// 3 Glueh-Farben (Tagglas -> warmgold). 11 updateRotBox-Aufrufe,
// keine Allokation, klar unter 0,01 ms je Tick.
#ifndef GTA_HESEPE_VISUAL_LIFE_H
#define GTA_HESEPE_VISUAL_LIFE_H

#include <math.h>
#include <stddef.h>

#define VL_TEX_FLAT (-1)
#define VL_PI_F 3.14159265f
#define VL_TAU_F 6.2831853f

#define VL_TURBINE_COUNT 2
#define VL_TOWER_H 34.0f
#define VL_HUB_Z 34.3f
#define VL_HUB_DIST 3.8f
#define VL_BLADE_HALF 5.5f
#define VL_BLADE_R 5.6f
#define VL_ROTOR_SPEED 0.9f
#define VL_FACING_YAW 3.9269908f
#define VL_BEACON_PERIOD 1.6f
#define VL_BEACON_ON 0.35f
#define VL_NIGHT_ON 0.35f

#define VL_GANTRY_X 735.0f
#define VL_GANTRY_Y (-420.0f)
#define VL_GANTRY_SPAN 36.0f
#define VL_GANTRY_YAW (-0.27013f)
#define VL_CLEAR_Z 5.5f

#define VL_MAX_BOXES 24
#define VL_TOTAL_BOXES 22

static const float kVlFacingCos = -0.70710678f;
static const float kVlFacingSin = -0.70710678f;
static const float kVlTurbineX[VL_TURBINE_COUNT] = {-140.0f, 280.0f};
static const float kVlTurbineY[VL_TURBINE_COUNT] = {-680.0f, -860.0f};
static const float kVlGlowX[3] = {1062.0f, 1080.0f, 1020.0f};
static const float kVlGlowY[3] = {-189.45f, -447.45f, 272.05f};

struct HesepeVlHost {
    virtual ~HesepeVlHost() {}
    virtual int addBox(float cx, float cy, float cz,
                       float yaw, float pitch, float roll,
                       float hx, float hy, float hz,
                       int texId, int r, int g, int b, int glow) = 0;
    virtual void updateRotBox(int handle,
                              float cx, float cy, float cz,
                              float yaw, float pitch, float roll,
                              int r, int g, int b, int glow) = 0;
protected:
    HesepeVlHost() {}
private:
    HesepeVlHost(const HesepeVlHost &);
    HesepeVlHost &operator=(const HesepeVlHost &);
};

// Kleiner Zustandsblock auf dem Stapel des Hosts (kein Heap):
// Rotorwinkel je Rad, Blinkphase und die Handles der animierten
// Boxen (6 Blaetter, 2 Leuchten, 3 Glueh-Platten).
struct HesepeVlState {
    float rotorAngle[VL_TURBINE_COUNT];
    float blinkPhase;
    int bladeHandle[VL_TURBINE_COUNT][3];
    int beaconHandle[VL_TURBINE_COUNT];
    int glowHandle[3];
    int boxCount;
    int built;
};

// nightGlow auf 0..1 klemmen (auch NaN-sicher: NaN faellt auf 0).
static float vlClamp01(float v) {
    if (!(v >= 0.0f)) return 0.0f;
    if (v > 1.0f) return 1.0f;
    return v;
}

// Winkel auf [0, 2pi) wickeln; Eingaben bleiben durch den
// Tick-Schritt (max. 0,225 rad) immer klein.
static float vlWrapAngle(float a) {
    while (a >= VL_TAU_F) a -= VL_TAU_F;
    while (a < 0.0f) a += VL_TAU_F;
    return a;
}

// Farbkanal zwischen Tag- und Nachtwert gleitend mischen.
static int vlMix(int dayVal, int nightVal, float t) {
    float v = (float)dayVal + ((float)nightVal - (float)dayVal) * t;
    return (int)(v + 0.5f);
}

// Zustand auf Anfangswerte zuruecksetzen (Rotoren gestaffelt,
// damit beide Raeder nicht gleichphasig laufen).
static void vlReset(HesepeVlState *st) {
    int i = 0;
    int k = 0;
    if (st == NULL) return;
    st->rotorAngle[0] = 0.4f;
    st->rotorAngle[1] = 1.7f;
    st->blinkPhase = 0.0f;
    st->boxCount = 0;
    st->built = 0;
    for (i = 0; i < VL_TURBINE_COUNT; i++) {
        st->beaconHandle[i] = -1;
        for (k = 0; k < 3; k++) st->bladeHandle[i][k] = -1;
    }
    for (k = 0; k < 3; k++) st->glowHandle[k] = -1;
}

// Blattmittelpunkt fuer Rotorwinkel ang: Nabenpunkt (3,8 m vor dem
// Turm in Blickrichtung, z = 34,3 m) plus Radialrichtung * 5,6 m.
// Radialrichtung in der Rotor Ebene (senkrecht zur Blickrichtung):
// R = V1*cos(ang) + V2*sin(ang) mit V1 = (-sin, cos, 0), V2 = (0,0,1).
// Die Blattbox nutzt yaw = Blickrichtung, pitch = 0, roll = ang;
// damit zeigt die lokale HalbmaSS-Achse hy (5,5 m) exakt radial,
// hx (0,14 m) entlang der Nabenachse und hz (0,45 m) tangential.
static void vlBladeCenter(float tx, float ty, float ang,
                          float *outX, float *outY, float *outZ) {
    float c = (float)cos((double)ang);
    float s = (float)sin((double)ang);
    float v1x = -kVlFacingSin;
    float v1y = kVlFacingCos;
    float hubX = tx + kVlFacingCos * VL_HUB_DIST;
    float hubY = ty + kVlFacingSin * VL_HUB_DIST;
    *outX = hubX + v1x * c * VL_BLADE_R;
    *outY = hubY + v1y * c * VL_BLADE_R;
    *outZ = VL_HUB_Z + s * VL_BLADE_R;
}

// Ein Windrad bauen (7 Boxen): Plinthe 0..1, Turm 0..34 m weiss,
// Gondel an der Turmspitze, 3 Blaetter (11 m, Durchmesser 22 m,
// tiefster Punkt 23,1 m ueber Grund) und rote Leuchte auf dem
// Gondeldach. Rueckgabe 7, bei NULL-Host 0.
static int vlBuildTurbine(HesepeVlHost *host, HesepeVlState *st,
                          int ti, float tx, float ty,
                          float startAngle) {
    float bx = 0.0f;
    float by = 0.0f;
    float bz = 0.0f;
    int k = 0;
    int made = 0;
    if (host == NULL || st == NULL) return 0;
    host->addBox(tx, ty, 0.5f, 0.0f, 0.0f, 0.0f,
                 2.2f, 2.2f, 0.5f, VL_TEX_FLAT, 160, 160, 156, 0);
    made++;
    host->addBox(tx, ty, 17.0f, VL_FACING_YAW, 0.0f, 0.0f,
                 1.6f, 1.6f, 17.0f, VL_TEX_FLAT, 235, 238, 240, 0);
    made++;
    host->addBox(tx + kVlFacingCos * 0.2f, ty + kVlFacingSin * 0.2f,
                 VL_HUB_Z, VL_FACING_YAW, 0.0f, 0.0f,
                 3.0f, 1.15f, 1.1f, VL_TEX_FLAT, 228, 230, 232, 0);
    made++;
    for (k = 0; k < 3; k++) {
        float ang = startAngle + (float)k * 2.0943951f;
        vlBladeCenter(tx, ty, ang, &bx, &by, &bz);
        st->bladeHandle[ti][k] = host->addBox(
            bx, by, bz, VL_FACING_YAW, 0.0f, ang,
            0.14f, VL_BLADE_HALF, 0.45f, VL_TEX_FLAT, 240, 242, 244, 0);
        made++;
    }
    st->beaconHandle[ti] = host->addBox(
        tx - kVlFacingCos * 2.4f, ty - kVlFacingSin * 2.4f, 35.7f,
        VL_FACING_YAW, 0.0f, 0.0f,
        0.3f, 0.3f, 0.3f, VL_TEX_FLAT, 96, 20, 16, 0);
    made++;
    return made;
}

// Eine Portalbox im Portalrahmen melden: Ursprung ist der
// Westpfeiler (735, -420), lokale +X-Achse zeigt entlang des
// Balkens (yaw -15,5 Grad, senkrecht zur B68-Achse).
static void vlGantryBox(HesepeVlHost *host, float c, float s,
                        float lx, float ly, float cz,
                        float hx, float hy, float hz,
                        int r, int g, int b) {
    if (host == NULL) return;
    host->addBox(VL_GANTRY_X + lx * c - ly * s,
                 VL_GANTRY_Y + lx * s + ly * c, cz,
                 VL_GANTRY_YAW, 0.0f, 0.0f, hx, hy, hz,
                 VL_TEX_FLAT, r, g, b, 0);
}

// B68-Hinweisportal bauen (5 Boxen): zwei Betonpfeiler 0..7 m
// (Westpfeiler exakt (735,-420), Ostpfeiler 36 m entlang yaw bei
// etwa (769,7,-429,6), rund 12 m oestlich der Fahrbahnmitte),
// Stahlbalken 6,45..7,15 m, gruener Hinweisschild-Kasten mit
// Unterkante 5,5 m (= VL_CLEAR_Z) und gelbes B68-Band auf der
// Suedseite des Schilds. Rueckgabe 5, bei NULL-Host 0.
static int vlBuildGantry(HesepeVlHost *host) {
    float c = (float)cos((double)VL_GANTRY_YAW);
    float s = (float)sin((double)VL_GANTRY_YAW);
    if (host == NULL) return 0;
    vlGantryBox(host, c, s, 0.0f, 0.0f, 3.5f,
                0.55f, 0.55f, 3.5f, 150, 150, 146);
    vlGantryBox(host, c, s, VL_GANTRY_SPAN, 0.0f, 3.5f,
                0.55f, 0.55f, 3.5f, 150, 150, 146);
    vlGantryBox(host, c, s, 18.0f, 0.0f, 6.8f,
                18.0f, 0.35f, 0.35f, 120, 126, 134);
    vlGantryBox(host, c, s, 18.0f, 0.0f, 6.02f,
                15.0f, 0.12f, 0.52f, 18, 120, 64);
    vlGantryBox(host, c, s, 18.0f, -0.16f, 5.85f,
                15.0f, 0.06f, 0.3f, 245, 205, 45);
    return 5;
}

// Glueh-Platten bauen (3 Boxen, Startfarbe Tagglas): Kirche
// Hesepe am Turm (1062,-189,45, z 13,5), Bahnhof Hesepe an der
// Gleisfront (1080,-447,45, z 3,4), Sonderpostenmarkt an der
// Suedfront (1020,272,05, z 4,6). Die Farben stellt vlTick je
// nach nightGlow ein (Tagglas -> warmgold, glow ab 0,35).
static int vlBuildGlows(HesepeVlHost *host, HesepeVlState *st) {
    static const float kCz[3] = {13.5f, 3.4f, 4.6f};
    static const float kHx[3] = {5.0f, 10.0f, 18.0f};
    static const float kHz[3] = {2.4f, 1.7f, 2.5f};
    int i = 0;
    int made = 0;
    if (host == NULL || st == NULL) return 0;
    for (i = 0; i < 3; i++) {
        st->glowHandle[i] = host->addBox(
            kVlGlowX[i], kVlGlowY[i], kCz[i], 0.0f, 0.0f, 0.0f,
            kHx[i], 0.2f, kHz[i], VL_TEX_FLAT, 70, 95, 115, 0);
        made++;
    }
    return made;
}

// Gesamte Szene bauen: 2 Windraeder (14) + Portal (5) + Gluehen
// (3) = 22 Boxen, 0 Wandkollisionen. Einmalig beim Weltbau nach
// vlReset aufrufen; Rueckgabe ist die gebaute Boxzahl (0 bei
// NULL-Eingaben). Der Host muss addBox-Handles stabil halten,
// damit vlTick die Rotoren spaeter per updateRotBox drehen kann.
static int vlBuild(HesepeVlState *st, HesepeVlHost *host) {
    int total = 0;
    if (st == NULL || host == NULL) return 0;
    vlReset(st);
    total += vlBuildTurbine(host, st, 0, kVlTurbineX[0],
                            kVlTurbineY[0], st->rotorAngle[0]);
    total += vlBuildTurbine(host, st, 1, kVlTurbineX[1],
                            kVlTurbineY[1], st->rotorAngle[1]);
    total += vlBuildGantry(host);
    total += vlBuildGlows(host, st);
    st->boxCount = total;
    st->built = 1;
    return total;
}

// Ein Bild fortschalten: Rotoren um dt*0,9 rad drehen (Winkel
// stetig gewickelt, Rollen je Blatt um 120 Grad versetzt),
// Flugwarnlichter bei nightGlow > 0,35 alle 1,6 s fuer 0,35 s
// rot aufblinken lassen (sonst dunkelrot ruhig) und die drei
// Glueh-Farben tagsueber als Glas, nachts warmgold setzen.
// dt wird auf 0..0,25 s und nightGlow auf 0..1 geklemmt, damit
// auch lange Frames keine Spruenge erzeugen. Pro Aufruf genau
// 11 updateRotBox-Aufrufe (6 Blaetter, 2 Leuchten, 3 Platten).
static void vlTick(HesepeVlState *st, HesepeVlHost *host,
                   float dt, float nightGlow) {
    float d = 0.0f;
    float ng = 0.0f;
    float cz[3] = {13.5f, 3.4f, 4.6f};
    int ti = 0;
    int k = 0;
    int on = 0;
    int glowOn = 0;
    int gr = 0;
    int gg = 0;
    int gb = 0;
    if (st == NULL || host == NULL || st->built == 0) return;
    d = dt;
    if (!(d > 0.0f)) d = 0.0f;
    if (d > 0.25f) d = 0.25f;
    ng = vlClamp01(nightGlow);
    st->blinkPhase += d;
    while (st->blinkPhase >= VL_BEACON_PERIOD) {
        st->blinkPhase -= VL_BEACON_PERIOD;
    }
    on = (ng > VL_NIGHT_ON && st->blinkPhase < VL_BEACON_ON) ? 1 : 0;
    glowOn = (ng > VL_NIGHT_ON) ? 1 : 0;
    gr = vlMix(70, 255, ng);
    gg = vlMix(95, 196, ng);
    gb = vlMix(115, 110, ng);
    for (ti = 0; ti < VL_TURBINE_COUNT; ti++) {
        float tx = kVlTurbineX[ti];
        float ty = kVlTurbineY[ti];
        st->rotorAngle[ti] = vlWrapAngle(
            st->rotorAngle[ti] + d * VL_ROTOR_SPEED);
        for (k = 0; k < 3; k++) {
            float bx = 0.0f;
            float by = 0.0f;
            float bz = 0.0f;
            float ang = st->rotorAngle[ti] + (float)k * 2.0943951f;
            if (st->bladeHandle[ti][k] < 0) continue;
            vlBladeCenter(tx, ty, ang, &bx, &by, &bz);
            host->updateRotBox(st->bladeHandle[ti][k], bx, by, bz,
                               VL_FACING_YAW, 0.0f, ang,
                               240, 242, 244, 0);
        }
        if (st->beaconHandle[ti] >= 0) {
            float bx2 = tx - kVlFacingCos * 2.4f;
            float by2 = ty - kVlFacingSin * 2.4f;
            if (on != 0) {
                host->updateRotBox(st->beaconHandle[ti], bx2, by2,
                                   35.7f, VL_FACING_YAW, 0.0f, 0.0f,
                                   255, 42, 30, 1);
            } else {
                host->updateRotBox(st->beaconHandle[ti], bx2, by2,
                                   35.7f, VL_FACING_YAW, 0.0f, 0.0f,
                                   96, 20, 16, 0);
            }
        }
    }
    for (k = 0; k < 3; k++) {
        if (st->glowHandle[k] < 0) continue;
        host->updateRotBox(st->glowHandle[k], kVlGlowX[k],
                           kVlGlowY[k], cz[k], 0.0f, 0.0f, 0.0f,
                           gr, gg, gb, glowOn);
    }
}

#endif // GTA_HESEPE_VISUAL_LIFE_H
