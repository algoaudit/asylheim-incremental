// PS2-Grafik-Pfeiler 12 fuer Bramsche-Hesepe (1600 m x 1600 m,
// Ursprung (0,0) = LAB-Halle): 6 detaillierte deutsche
// Glasdach-Bushaltestellen-Haeuschen an allen 6 echten
// Schnellreise-Haltestellen aus gta_hesepe_1to1_pois.h
// (HESEPE LAB, IM REHHAGEN, B68 SONDERPOSTEN, B68/B218 ANSCHLUSS,
// HESEPE KIRCHE, BAHNHOF HESEPE). Jedes Haeuschen steht sauber
// neben der Fahrbahn, die Rueckwand zur Fahrbahn abgewandt, die
// offene Front mit den drei Stahlpfosten zur Strasse: je
// Haltestelle genau 9 Boxen, gesamt exakt 54 Boxen.
//
// Aufbau je Haeuschen (lokale Achsen: u = entlang der Strasse,
// v = Richtung Fahrbahn):
//   1 dunkles Stahl-Glasdach (140,170,192), Mitte z = 2,80 m
//     (Unterkante 2,75 m, Oberkante 2,85 m)
//   3 schlanke Anthrazit-Stahlpfosten (52,58,68), Frontkante
//   1 verglaste Rueckwand (125,158,182)
//   1 warme Holz-Sitzbank (148,96,52)
//   1 gelb-gruener Haltestellenmast (150,165,45)
//   1 gelbes H-Schild (244,206,46), glow = 1: jede Haltestelle
//     ist auch abends aus der Ferne zu erkennen
//
// 1:1-Proportionen (wt-176, Referenz Spieler 1,75 m):
// Glasdach-Unterkante 2,75 m (Kopffreiheit 1,0 m), Front-
// pfosten 0..2,80 m, Rueckwand 0,45..2,75 m, Sitzbank-
// Oberkante 0,46 m, H-Schild 3,10..3,30 m (Mitte 3,20 m)
// auf Mast 0..3,30 m - weithin ueber PKWs sichtbar.
//   1 weisser Fahrplan-Kasten (242,242,238) an der Rueckwand
//
// Platzierung (Designzeit aus hesepe_real_data.h und den
// Haltestellen-Punkten abgeleitet, Literale in der Tabelle):
// Haeuschen-Mitte je 4,5 m von der Fahrbahnmitte abgewandt
// versetzt, Laengsachse parallel zur naechsten Fahrbahn. Alle
// 54 Box-Mittelpunkte liegen hoechstens 5,41 m von ihrer
// Haltestelle (<= 8,0 m) und mindestens 3,72 m vom
// Ausstiegspunkt selbst (Tuer/Bulli-Spawn); der kleinste
// Abstand einer Box-Ecke zur naechsten Fahrbahn-Mittellinie
// betraegt 11,45 m (>= 3,5 m). Kein Box-Eckpunkt trifft eine
// Gebaeude-Grundflaeche der 1:1-Daten.
//
// Reines C++98 (ee-g++ 3.2.3): kein Heap, kein STL, keine
// Wandkollisionen (0 Kollisionseintraege), keinerlei
// Laufzeit-Arbeit nach dem einmaligen Aufbau beim Weltbau:
// die 54 Boxen werden VOR dem Spieler-Block angelegt und
// landen damit automatisch im gta_far_render-Spatial-Grid
// (480er-Cullung bis 450 m, 0 CPU-Kosten je Bild).
//
// Host-Vertrag wie in den Schwester-Modulen:
//   addBox(cx, cy, cz, yaw, hx, hy, hz, r, g, b, glow) legt
//   eine Box an und gibt ihren Handle (>= 0) zurueck oder
//   -1 bei vollem Host-Pool. yaw dreht die Box um die
//   Hochachse; pitch/roll bleiben 0. Einen Tick gibt es
//   bewusst nicht (rein statisch).
#ifndef GTA_PS2_GFX_BUS_SHELTERS_H
#define GTA_PS2_GFX_BUS_SHELTERS_H

#include <stddef.h>

#define GFXBUS_STOP_COUNT 6
#define GFXBUS_BOXES_PER_STOP 9
#define GFXBUS_TOTAL_BOXES 54
#define GFXBUS_ROOF_Z 2.80f

// Box-Arten in der Tabelle (Reihenfolge je Haeuschen fest).
#define GFXBUS_KIND_ROOF 0
#define GFXBUS_KIND_POST 1
#define GFXBUS_KIND_BACK 2
#define GFXBUS_KIND_BENCH 3
#define GFXBUS_KIND_MAST 4
#define GFXBUS_KIND_SIGN 5
#define GFXBUS_KIND_TIMETABLE 6

// Mittelpunkt, Gierwinkel (Rad), Halbmasse, Farbe, Leuchtflagge
// und Art einer Haeuschen-Box. Alle Winkel sind Literale; das
// Modul ruft kein sin/cos/atan zur Laufzeit.
struct GfxBusShelterBox {
    float x; float y; float z; float yaw;
    float hx; float hy; float hz;
    int r; int g; int b; int glow; int kind;
};

// 54 Haeuschen-Boxen: 6 Haltestellen x 9 Boxen in fester
// Reihenfolge (Dach, 3 Pfosten, Rueckwand, Bank, Mast,
// H-Schild, Fahrplan). Die Haeuschen-Mitte liegt je 4,5 m
// auf der fahrbahnabgewandten Seite ihrer Haltestelle.
static const GfxBusShelterBox kGfxBusShelters[GFXBUS_TOTAL_BOXES] = {
    // HESEPE LAB
    {12.500f, -18.000f, 2.800f, 1.571f, 2.200f, 0.900f, 0.050f, 140, 170, 192, 0, 0},
    {11.720f, -19.950f, 1.400f, 1.571f, 0.060f, 0.060f, 1.400f, 52, 58, 68, 0, 1},
    {11.720f, -18.000f, 1.400f, 1.571f, 0.060f, 0.060f, 1.400f, 52, 58, 68, 0, 1},
    {11.720f, -16.050f, 1.400f, 1.571f, 0.060f, 0.060f, 1.400f, 52, 58, 68, 0, 1},
    {13.320f, -18.000f, 1.600f, 1.571f, 2.200f, 0.040f, 1.150f, 125, 158, 182, 0, 2},
    {12.980f, -18.000f, 0.240f, 1.571f, 1.800f, 0.240f, 0.220f, 148, 96, 52, 0, 3},
    {11.550f, -15.550f, 1.650f, 1.571f, 0.050f, 0.050f, 1.650f, 150, 165, 45, 0, 4},
    {11.480f, -15.550f, 3.200f, 1.571f, 0.500f, 0.030f, 0.100f, 244, 206, 46, 1, 5},
    {13.250f, -19.300f, 1.450f, 1.571f, 0.380f, 0.030f, 0.520f, 242, 242, 238, 0, 6},
    // IM REHHAGEN
    {-198.506f, 54.775f, 2.800f, 1.521f, 2.200f, 0.900f, 0.050f, 140, 170, 192, 0, 0},
    {-199.382f, 52.867f, 1.400f, 1.521f, 0.060f, 0.060f, 1.400f, 52, 58, 68, 0, 1},
    {-199.285f, 54.814f, 1.400f, 1.521f, 0.060f, 0.060f, 1.400f, 52, 58, 68, 0, 1},
    {-199.187f, 56.762f, 1.400f, 1.521f, 0.060f, 0.060f, 1.400f, 52, 58, 68, 0, 1},
    {-197.687f, 54.734f, 1.600f, 1.521f, 2.200f, 0.040f, 1.150f, 125, 158, 182, 0, 2},
    {-198.026f, 54.751f, 0.240f, 1.521f, 1.800f, 0.240f, 0.220f, 148, 96, 52, 0, 3},
    {-199.332f, 57.270f, 1.650f, 1.521f, 0.050f, 0.050f, 1.650f, 150, 165, 45, 0, 4},
    {-199.402f, 57.273f, 3.200f, 1.521f, 0.500f, 0.030f, 0.100f, 244, 206, 46, 1, 5},
    {-197.821f, 53.439f, 1.450f, 1.521f, 0.380f, 0.030f, 0.520f, 242, 242, 238, 0, 6},
    // B68 SONDERPOSTEN
    {1024.500f, 259.940f, 2.800f, 1.557f, 2.200f, 0.900f, 0.050f, 140, 170, 192, 0, 0},
    {1023.694f, 258.001f, 1.400f, 1.557f, 0.060f, 0.060f, 1.400f, 52, 58, 68, 0, 1},
    {1023.720f, 259.950f, 1.400f, 1.557f, 0.060f, 0.060f, 1.400f, 52, 58, 68, 0, 1},
    {1023.746f, 261.900f, 1.400f, 1.557f, 0.060f, 0.060f, 1.400f, 52, 58, 68, 0, 1},
    {1025.320f, 259.929f, 1.600f, 1.557f, 2.200f, 0.040f, 1.150f, 125, 158, 182, 0, 2},
    {1024.980f, 259.934f, 0.240f, 1.557f, 1.800f, 0.240f, 0.220f, 148, 96, 52, 0, 3},
    {1023.582f, 262.402f, 1.650f, 1.557f, 0.050f, 0.050f, 1.650f, 150, 165, 45, 0, 4},
    {1023.512f, 262.403f, 3.200f, 1.557f, 0.500f, 0.030f, 0.100f, 244, 206, 46, 1, 5},
    {1025.232f, 258.630f, 1.450f, 1.557f, 0.380f, 0.030f, 0.520f, 242, 242, 238, 0, 6},
    // B68/B218 ANSCHLUSS
    {762.010f, -491.637f, 2.800f, 3.868f, 2.200f, 0.900f, 0.050f, 140, 170, 192, 0, 0},
    {763.986f, -490.924f, 1.400f, 3.868f, 0.060f, 0.060f, 1.400f, 52, 58, 68, 0, 1},
    {762.529f, -492.220f, 1.400f, 3.868f, 0.060f, 0.060f, 1.400f, 52, 58, 68, 0, 1},
    {761.071f, -493.515f, 1.400f, 3.868f, 0.060f, 0.060f, 1.400f, 52, 58, 68, 0, 1},
    {761.466f, -491.024f, 1.600f, 3.868f, 2.200f, 0.040f, 1.150f, 125, 158, 182, 0, 2},
    {761.691f, -491.278f, 0.240f, 3.868f, 1.800f, 0.240f, 0.220f, 148, 96, 52, 0, 3},
    {760.810f, -493.974f, 1.650f, 3.868f, 0.050f, 0.050f, 1.650f, 150, 165, 45, 0, 4},
    {760.857f, -494.027f, 3.200f, 3.868f, 0.500f, 0.030f, 0.100f, 244, 206, 46, 1, 5},
    {762.484f, -490.212f, 1.450f, 3.868f, 0.380f, 0.030f, 0.520f, 242, 242, 238, 0, 6},
    // HESEPE KIRCHE
    {1043.298f, -170.555f, 2.800f, 3.298f, 2.200f, 0.900f, 0.050f, 140, 170, 192, 0, 0},
    {1045.346f, -171.021f, 1.400f, 3.298f, 0.060f, 0.060f, 1.400f, 52, 58, 68, 0, 1},
    {1043.420f, -171.326f, 1.400f, 3.298f, 0.060f, 0.060f, 1.400f, 52, 58, 68, 0, 1},
    {1041.494f, -171.630f, 1.400f, 3.298f, 0.060f, 0.060f, 1.400f, 52, 58, 68, 0, 1},
    {1043.170f, -169.745f, 1.600f, 3.298f, 2.200f, 0.040f, 1.150f, 125, 158, 182, 0, 2},
    {1043.223f, -170.081f, 0.240f, 3.298f, 1.800f, 0.240f, 0.220f, 148, 96, 52, 0, 3},
    {1041.026f, -171.876f, 1.650f, 3.298f, 0.050f, 0.050f, 1.650f, 150, 165, 45, 0, 4},
    {1041.037f, -171.945f, 3.200f, 3.298f, 0.500f, 0.030f, 0.100f, 244, 206, 46, 1, 5},
    {1044.465f, -169.611f, 1.450f, 3.298f, 0.380f, 0.030f, 0.520f, 242, 242, 238, 0, 6},
    // BAHNHOF HESEPE
    {1247.510f, -735.299f, 2.800f, -1.504f, 2.200f, 0.900f, 0.050f, 140, 170, 192, 0, 0},
    {1248.159f, -733.302f, 1.400f, -1.504f, 0.060f, 0.060f, 1.400f, 52, 58, 68, 0, 1},
    {1248.288f, -735.247f, 1.400f, -1.504f, 0.060f, 0.060f, 1.400f, 52, 58, 68, 0, 1},
    {1248.418f, -737.193f, 1.400f, -1.504f, 0.060f, 0.060f, 1.400f, 52, 58, 68, 0, 1},
    {1246.692f, -735.354f, 1.600f, -1.504f, 2.200f, 0.040f, 1.150f, 125, 158, 182, 0, 2},
    {1247.031f, -735.331f, 0.240f, -1.504f, 1.800f, 0.240f, 0.220f, 148, 96, 52, 0, 3},
    {1248.621f, -737.681f, 1.650f, -1.504f, 0.050f, 0.050f, 1.650f, 150, 165, 45, 0, 4},
    {1248.691f, -737.676f, 3.200f, -1.504f, 0.500f, 0.030f, 0.100f, 244, 206, 46, 1, 5},
    {1246.675f, -734.052f, 1.450f, -1.504f, 0.380f, 0.030f, 0.520f, 242, 242, 238, 0, 6},
};

// ---- Host-Vertrag und Aufbau ---------------------------------------------
struct GfxBusShelterHost {
    virtual ~GfxBusShelterHost() {}
    // Legt eine gedrehte Box an (Mittelpunkt, Gierwinkel,
    // Halbmasse, Farbe, Leuchtflagge) und gibt ihren Handle
    // (>= 0) zurueck oder -1 bei vollem Host-Pool.
    virtual int addBox(float cx, float cy, float cz, float yaw,
                       float hx, float hy, float hz,
                       int r, int g, int b, int glow) = 0;
protected:
    GfxBusShelterHost() {}
private:
    GfxBusShelterHost(const GfxBusShelterHost &);
    GfxBusShelterHost &operator=(const GfxBusShelterHost &);
};

// Kleiner Zustandsblock (kein Heap): nur Bauzaehler fuer
// Diagnose und Test; ein Bild-Tick existiert nicht.
struct GfxBusShelterState {
    int built;
    int builtBoxes;
};

// Zustand auf Anfangswerte zuruecksetzen.
static inline void gfxBusShelterReset(GfxBusShelterState *st) {
    if (st == NULL) return;
    st->built = 0;
    st->builtBoxes = 0;
}

// Alle 54 Haeuschen-Boxen statisch an den Host melden: je
// Haltestelle Dach, 3 Pfosten, Rueckwand, Bank, Mast,
// H-Schild und Fahrplan-Kasten. Beim Weltaufbau VOR dem
// Spieler-Block aufrufen, damit die Boxen im statischen
// Spatial-Grid landen. Rueckgabe ist die Zahl erfolgreich
// gebuchter Boxen (0 bei NULL-Host).
static inline int gfxBusShelterBuild(GfxBusShelterState *st,
                              GfxBusShelterHost *host) {
    int i = 0;
    int made = 0;
    if (st == NULL || host == NULL) return 0;
    for (i = 0; i < GFXBUS_TOTAL_BOXES; i++) {
        int idx = host->addBox(kGfxBusShelters[i].x, kGfxBusShelters[i].y,
                               kGfxBusShelters[i].z, kGfxBusShelters[i].yaw,
                               kGfxBusShelters[i].hx, kGfxBusShelters[i].hy,
                               kGfxBusShelters[i].hz,
                               kGfxBusShelters[i].r, kGfxBusShelters[i].g,
                               kGfxBusShelters[i].b, kGfxBusShelters[i].glow);
        if (idx >= 0) made++;
    }
    st->builtBoxes = made;
    st->built = 1;
    return made;
}

#endif // GTA_PS2_GFX_BUS_SHELTERS_H

