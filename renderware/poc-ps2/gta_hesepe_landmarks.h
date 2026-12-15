// Ikonische Wahrzeichen fuer die 1:1-Welt am Horizont: Kirchturm,
// Bahnhof, Ueberfuehrung, Gewerbehalle und Behoerdenpforte, gebaut
// aus rotierten Boxen ueber einen kleinen Host-Adapter. Reines
// C++98 (ee-g++ 3.2.3), kein Heap, keine Monatsklassen: die
// Baumeister rechnen nur Mittelpunkte, Halbmase und Farben aus und
// melden jede Box genau einmal an den Host.
//
// Host-Vertrag (HesepeLmHost): addRotBox meldet eine um yaw (Rad,
// 0 = +X, gegen Uhrzeigersinn) gedrehte Box mit Mittelpunkt
// (cx, cy, cz) und Halbmassen (hx, hy, hz); texId -1 heisst reine
// Farbe (r, g, b je 0..255), glow 1 = Leuchtflaeche am Abend.
// addWallCol meldet eine achsparallele Kollisionssaeule (nach der
// Drehung des Bauwerks angepasst: Mittelpunkt plus Halbmase in
// lokaler Laengs-/Querachse, vom Host gedreht zu uebernehmen).
// Beim Merge die Schnittstelle von unten an die vorhandenen
// Helfer (Box mit Drehung und Leuchtflagge, Wandkollision)
// andocken; mehr braucht dieses Modul nicht.
//
// Bauwerksrahmen: lmBuild*(host, x, y, yaw) stellt das Bauwerk mit
// Ursprung (x, y) auf Bodenhoehe 0 und dreht die lokale +X-Achse
// (Laengsachse) um yaw. Vorderseiten zeigen in lokale -Y-Richtung.
// Jede Box sitzt mit cz - hz >= 0 auf dem Boden oder traegt sich
// ueber Wande/Pfeiler darunter; nichts schwebt frei.
//
// Boxbudget (50-FPS-Garantie): Kirche 18, Bahnhof 22, Bruecke 24,
// Halle 18, Pforte 16 = 98 Boxen gesamt (Deckel 115). Wandkollisionen
// sind keine Boxen und zaehlen nicht mit.
#ifndef GTA_HESEPE_LANDMARKS_H
#define GTA_HESEPE_LANDMARKS_H

#include <math.h>
#include <stddef.h>

#define LM_TEX_FLAT (-1)
#define LM_PI_F 3.14159265f

#define LM_CHURCH_BOXES 18
#define LM_STATION_BOXES 22
#define LM_OVERPASS_BOXES 24
#define LM_MARKET_BOXES 18
#define LM_LAB_BOXES 16
#define LM_TOTAL_BOXES 98
#define LM_TOWER_TOP_Z 24.2f
#define LM_DECK_Z 4.6f
#define LM_DECK_CLEAR_Z 4.35f

struct HesepeLmHost {
    virtual ~HesepeLmHost() {}
    virtual void addRotBox(float cx, float cy, float cz, float yaw,
                           float hx, float hy, float hz, int texId,
                           int r, int g, int b, int glow) = 0;
    virtual void addWallCol(float cx, float cy, float hx, float hy) = 0;
protected:
    HesepeLmHost() {}
private:
    HesepeLmHost(const HesepeLmHost &);
    HesepeLmHost &operator=(const HesepeLmHost &);
};

// Lokale (lx, ly) um yaw drehen und auf (x, y) setzen.
static void lmToWorld(float x, float y, float c, float s,
                      float lx, float ly, float *outX, float *outY) {
    *outX = x + lx * c - ly * s;
    *outY = y + lx * s + ly * c;
}

// Eine Bauwerksbox melden: lokale Lage (lx, ly), Hoehe cz,
// Eigenwinkel localYaw zur Bauwerksachse, Halbmase, Farbe, Leuchten.
static void lmBox(HesepeLmHost *host, float x, float y,
                  float c, float s, float yaw,
                  float lx, float ly, float cz, float localYaw,
                  float hx, float hy, float hz,
                  int r, int g, int b, int glow) {
    float wx = 0.0f;
    float wy = 0.0f;
    if (host == NULL) return;
    lmToWorld(x, y, c, s, lx, ly, &wx, &wy);
    host->addRotBox(wx, wy, cz, yaw + localYaw, hx, hy, hz,
                    LM_TEX_FLAT, r, g, b, glow);
}

// Eine Kollisionssaeule melden (lokale Mitte und Halbmase).
static void lmWall(HesepeLmHost *host, float x, float y,
                   float c, float s, float lx, float ly,
                   float hx, float hy) {
    float wx = 0.0f;
    float wy = 0.0f;
    if (host == NULL) return;
    lmToWorld(x, y, c, s, lx, ly, &wx, &wy);
    host->addWallCol(wx, wy, hx, hy);
}

// =====================================================================
// 1. Kirche (18 Boxen): Klinkerschiff, steiles Stufendach, 19-m-Turm
// mit gestufter Spitze, goldenes Turmkreuz (Oberkante 24,2 m) und
// zwei leuchtende Zifferblaetter Nord/Sued - aus 400 m ueber den
// Feldern erkennbar.
// =====================================================================
static void lmBuildChurch(HesepeLmHost *host, float x, float y, float yaw) {
    float c = (float)cos((double)yaw);
    float s = (float)sin((double)yaw);
    if (host == NULL) return;
    // Kirchenschiff und Stufendach (Steilheit ueber Staffelung).
    lmBox(host, x, y, c, s, yaw, 0.0f, 0.0f, 3.5f, 0.0f,
          11.0f, 4.5f, 3.5f, 146, 64, 52, 0);          // Schiff Klinker 0..7
    lmBox(host, x, y, c, s, yaw, 0.0f, 0.0f, 7.7f, 0.0f,
          11.4f, 3.6f, 0.7f, 74, 70, 78, 0);            // Dachstufe 1, 7..8,4
    lmBox(host, x, y, c, s, yaw, 0.0f, 0.0f, 9.1f, 0.0f,
          11.0f, 2.2f, 0.7f, 74, 70, 78, 0);            // Dachstufe 2, 8,4..9,8
    lmBox(host, x, y, c, s, yaw, 0.0f, 0.0f, 10.4f, 0.0f,
          10.6f, 0.9f, 0.6f, 60, 58, 66, 0);            // First, 9,8..11
    lmBox(host, x, y, c, s, yaw, 11.8f, 0.0f, 4.5f, 0.0f,
          0.9f, 3.4f, 4.5f, 132, 58, 48, 0);            // Ostabschluss 0..9
    // Turm am Westende: Schaft, Kranz, dreistufige Spitze, Kreuz.
    lmBox(host, x, y, c, s, yaw, -12.5f, 0.0f, 9.5f, 0.0f,
          2.2f, 2.2f, 9.5f, 158, 74, 60, 0);            // Turmschaft 0..19
    lmBox(host, x, y, c, s, yaw, -12.5f, 0.0f, 19.3f, 0.0f,
          2.7f, 2.7f, 0.3f, 205, 198, 180, 0);          // Turmkranz 19..19,6
    lmBox(host, x, y, c, s, yaw, -12.5f, 0.0f, 20.3f, 0.0f,
          2.1f, 2.1f, 0.7f, 64, 62, 72, 0);             // Spitze 1, 19,6..21
    lmBox(host, x, y, c, s, yaw, -12.5f, 0.0f, 21.5f, 0.0f,
          1.3f, 1.3f, 0.5f, 64, 62, 72, 0);             // Spitze 2, 21..22
    lmBox(host, x, y, c, s, yaw, -12.5f, 0.0f, 22.4f, 0.0f,
          0.55f, 0.55f, 0.4f, 64, 62, 72, 0);           // Spitze 3, 22..22,8
    lmBox(host, x, y, c, s, yaw, -12.5f, 0.0f, 23.5f, 0.0f,
          0.09f, 0.09f, 0.7f, 232, 190, 72, 0);         // Kreuz senkrecht
    lmBox(host, x, y, c, s, yaw, -12.5f, 0.0f, 23.75f, 0.0f,
          0.5f, 0.09f, 0.09f, 232, 190, 72, 0);         // Kreuz quer
    // Zifferblaetter Nord und Sued, abends leuchtend.
    lmBox(host, x, y, c, s, yaw, -12.5f, -2.25f, 16.5f, 0.0f,
          1.1f, 0.08f, 1.1f, 245, 238, 205, 1);         // Blatt sued
    lmBox(host, x, y, c, s, yaw, -12.5f, 2.25f, 16.5f, 0.0f,
          1.1f, 0.08f, 1.1f, 245, 238, 205, 1);         // Blatt nord
    lmBox(host, x, y, c, s, yaw, -12.5f, -2.22f, 13.0f, 0.0f,
          0.5f, 0.06f, 1.2f, 40, 52, 70, 0);            // Turmfenster sued
    // Vorhalle am Turmfuss mit eigenem Dach.
    lmBox(host, x, y, c, s, yaw, -12.5f, -3.4f, 1.75f, 0.0f,
          1.8f, 1.2f, 1.75f, 190, 182, 164, 0);         // Vorhalle 0..3,5
    lmBox(host, x, y, c, s, yaw, -12.5f, -3.4f, 3.75f, 0.0f,
          2.1f, 1.5f, 0.25f, 74, 70, 78, 0);            // Vordach 3,5..4
    // Warme Fensterzeile der Suedseite.
    lmBox(host, x, y, c, s, yaw, -1.0f, -4.55f, 4.0f, 0.0f,
          8.0f, 0.06f, 1.1f, 255, 196, 120, 1);         // Fenster sued
    lmWall(host, x, y, c, s, 0.0f, 0.0f, 11.0f, 4.5f);
    lmWall(host, x, y, c, s, -12.5f, 0.0f, 2.2f, 2.2f);
    lmWall(host, x, y, c, s, -12.5f, -3.4f, 1.8f, 1.2f);
}

// =====================================================================
// 2. Bahnhof (22 Boxen): erhoehter Bahnsteig mit gelber Linie,
// Glas-Stahl-Dach auf vier Stuetzen, Fahrkartenautomat, blauer
// Schildbalken auf zwei Pfosten, zwei leuchtende Lampen, Kiosk,
// Haengedisplay und Fussgaenger-Bohlen ueber das Gleis.
// =====================================================================
static void lmBuildStation(HesepeLmHost *host, float x, float y, float yaw) {
    float c = (float)cos((double)yaw);
    float s = (float)sin((double)yaw);
    if (host == NULL) return;
    lmBox(host, x, y, c, s, yaw, 0.0f, 0.0f, 0.4f, 0.0f,
          20.0f, 1.75f, 0.4f, 122, 122, 120, 0);        // Bahnsteig 0..0,8
    lmBox(host, x, y, c, s, yaw, 0.0f, -1.45f, 0.82f, 0.0f,
          19.5f, 0.18f, 0.02f, 240, 200, 40, 0);        // Gelbe Linie gleisseitig
    lmBox(host, x, y, c, s, yaw, 0.0f, 0.6f, 3.4f, 0.0f,
          12.0f, 2.2f, 0.12f, 150, 180, 195, 0);        // Wartedach Glas/Stahl
    lmBox(host, x, y, c, s, yaw, -9.0f, 1.8f, 2.04f, 0.0f,
          0.15f, 0.15f, 1.24f, 110, 118, 128, 0);       // Stuetze 1
    lmBox(host, x, y, c, s, yaw, -3.0f, 1.8f, 2.04f, 0.0f,
          0.15f, 0.15f, 1.24f, 110, 118, 128, 0);       // Stuetze 2
    lmBox(host, x, y, c, s, yaw, 3.0f, 1.8f, 2.04f, 0.0f,
          0.15f, 0.15f, 1.24f, 110, 118, 128, 0);       // Stuetze 3
    lmBox(host, x, y, c, s, yaw, 9.0f, 1.8f, 2.04f, 0.0f,
          0.15f, 0.15f, 1.24f, 110, 118, 128, 0);       // Stuetze 4
    lmBox(host, x, y, c, s, yaw, -6.0f, -0.9f, 1.35f, 0.0f,
          0.5f, 0.35f, 0.55f, 36, 120, 140, 0);         // Fahrkartenautomat
    lmBox(host, x, y, c, s, yaw, -6.0f, -1.28f, 1.5f, 0.0f,
          0.35f, 0.04f, 0.3f, 150, 230, 230, 1);        // Automat-Schirm leuchtet
    lmBox(host, x, y, c, s, yaw, -15.8f, -0.5f, 1.9f, 0.0f,
          0.12f, 0.12f, 1.1f, 110, 118, 128, 0);        // Schildpfosten links
    lmBox(host, x, y, c, s, yaw, -12.2f, -0.5f, 1.9f, 0.0f,
          0.12f, 0.12f, 1.1f, 110, 118, 128, 0);        // Schildpfosten rechts
    lmBox(host, x, y, c, s, yaw, -14.0f, -0.5f, 2.75f, 0.0f,
          2.0f, 0.09f, 0.5f, 30, 80, 190, 0);           // Blaues Stationsschild
    lmBox(host, x, y, c, s, yaw, -18.0f, 1.2f, 2.6f, 0.0f,
          0.09f, 0.09f, 1.8f, 90, 96, 104, 0);          // Lampe West Mast
    lmBox(host, x, y, c, s, yaw, -18.0f, 1.2f, 4.55f, 0.0f,
          0.35f, 0.35f, 0.15f, 255, 226, 170, 1);       // Lampe West Kopf
    lmBox(host, x, y, c, s, yaw, 18.0f, 1.2f, 2.6f, 0.0f,
          0.09f, 0.09f, 1.8f, 90, 96, 104, 0);          // Lampe Ost Mast
    lmBox(host, x, y, c, s, yaw, 18.0f, 1.2f, 4.55f, 0.0f,
          0.35f, 0.35f, 0.15f, 255, 226, 170, 1);       // Lampe Ost Kopf
    lmBox(host, x, y, c, s, yaw, 14.0f, 1.0f, 1.7f, 0.0f,
          2.2f, 1.2f, 0.9f, 168, 128, 84, 0);           // Kiosk/Unterstand
    lmBox(host, x, y, c, s, yaw, 14.0f, 1.0f, 2.75f, 0.0f,
          2.6f, 1.5f, 0.15f, 84, 80, 78, 0);            // Kiosk Dach
    lmBox(host, x, y, c, s, yaw, 0.0f, 1.2f, 1.25f, 0.0f,
          2.2f, 0.25f, 0.08f, 118, 90, 58, 0);          // Bank Sitz
    lmBox(host, x, y, c, s, yaw, 0.0f, 1.5f, 1.6f, 0.0f,
          2.2f, 0.08f, 0.35f, 118, 90, 58, 0);          // Bank Lehne
    lmBox(host, x, y, c, s, yaw, 6.0f, 0.6f, 2.95f, 0.0f,
          1.5f, 0.1f, 0.45f, 255, 190, 80, 1);          // Haengedisplay leuchtet
    lmBox(host, x, y, c, s, yaw, -16.0f, -3.6f, 0.12f, 0.0f,
          1.0f, 1.85f, 0.06f, 150, 140, 120, 0);        // Uebergang Bohlen 0,06..0,18
    lmWall(host, x, y, c, s, 0.0f, 0.0f, 20.0f, 1.75f);
    lmWall(host, x, y, c, s, 14.0f, 1.0f, 2.2f, 1.2f);
}

// =====================================================================
// 3. Ueberfuehrung (24 Boxen): Fahrbahndecke Mitte z = 4,6 m
// (Unterkante 4,35 m Durchfahrt), vier Betonpfeiler, Widerlager,
// gestaffelte Rampen, massive Bruestungen mit Stahlhandlauf,
// gruen-gelbes Wegweiserportal und Warnbalken an den Widerlagern.
// =====================================================================
static void lmBuildOverpass(HesepeLmHost *host, float x, float y, float yaw) {
    float c = (float)cos((double)yaw);
    float s = (float)sin((double)yaw);
    if (host == NULL) return;
    lmBox(host, x, y, c, s, yaw, 0.0f, 0.0f, LM_DECK_Z, 0.0f,
          18.0f, 4.5f, 0.25f, 52, 54, 58, 0);           // Decke 4,35..4,85
    lmBox(host, x, y, c, s, yaw, 0.0f, -4.1f, 4.87f, 0.0f,
          17.5f, 0.15f, 0.02f, 235, 235, 230, 0);       // Randlinie sued
    lmBox(host, x, y, c, s, yaw, 0.0f, 4.1f, 4.87f, 0.0f,
          17.5f, 0.15f, 0.02f, 235, 235, 230, 0);       // Randlinie nord
    lmBox(host, x, y, c, s, yaw, 0.0f, -4.35f, 5.35f, 0.0f,
          18.0f, 0.25f, 0.5f, 168, 168, 162, 0);        // Brustung sued 4,85..5,85
    lmBox(host, x, y, c, s, yaw, 0.0f, 4.35f, 5.35f, 0.0f,
          18.0f, 0.25f, 0.5f, 168, 168, 162, 0);        // Brustung nord
    lmBox(host, x, y, c, s, yaw, -6.0f, -2.8f, 2.175f, 0.0f,
          0.9f, 0.9f, 2.175f, 150, 150, 146, 0);        // Pfeiler 1 0..4,35
    lmBox(host, x, y, c, s, yaw, -6.0f, 2.8f, 2.175f, 0.0f,
          0.9f, 0.9f, 2.175f, 150, 150, 146, 0);        // Pfeiler 2
    lmBox(host, x, y, c, s, yaw, 6.0f, -2.8f, 2.175f, 0.0f,
          0.9f, 0.9f, 2.175f, 150, 150, 146, 0);        // Pfeiler 3
    lmBox(host, x, y, c, s, yaw, 6.0f, 2.8f, 2.175f, 0.0f,
          0.9f, 0.9f, 2.175f, 150, 150, 146, 0);        // Pfeiler 4
    lmBox(host, x, y, c, s, yaw, -16.5f, 0.0f, 2.175f, 0.0f,
          2.5f, 4.5f, 2.175f, 158, 158, 152, 0);        // Widerlager west
    lmBox(host, x, y, c, s, yaw, 16.5f, 0.0f, 2.175f, 0.0f,
          2.5f, 4.5f, 2.175f, 158, 158, 152, 0);        // Widerlager ost 0..4,35
    lmBox(host, x, y, c, s, yaw, -20.5f, 0.0f, 2.425f, 0.0f,
          1.5f, 4.3f, 2.425f, 140, 134, 120, 0);        // Rampe west oben 0..4,85
    lmBox(host, x, y, c, s, yaw, -23.0f, 0.0f, 1.2f, 0.0f,
          1.0f, 4.3f, 1.2f, 140, 134, 120, 0);          // Rampe west unten 0..2,4
    lmBox(host, x, y, c, s, yaw, 20.5f, 0.0f, 2.425f, 0.0f,
          1.5f, 4.3f, 2.425f, 140, 134, 120, 0);        // Rampe ost oben
    lmBox(host, x, y, c, s, yaw, 23.0f, 0.0f, 1.2f, 0.0f,
          1.0f, 4.3f, 1.2f, 140, 134, 120, 0);          // Rampe ost unten
    lmBox(host, x, y, c, s, yaw, 0.0f, -4.35f, 6.0f, 0.0f,
          18.0f, 0.08f, 0.08f, 150, 158, 166, 0);       // Stahlhandlauf sued
    lmBox(host, x, y, c, s, yaw, 0.0f, 4.35f, 6.0f, 0.0f,
          18.0f, 0.08f, 0.08f, 150, 158, 166, 0);       // Stahlhandlauf nord
    lmBox(host, x, y, c, s, yaw, 0.0f, -4.2f, 6.0f, 0.0f,
          0.18f, 0.18f, 1.15f, 120, 126, 134, 0);       // Portalpfosten sued 4,85..7,15
    lmBox(host, x, y, c, s, yaw, 0.0f, 4.2f, 6.0f, 0.0f,
          0.18f, 0.18f, 1.15f, 120, 126, 134, 0);       // Portalpfosten nord
    lmBox(host, x, y, c, s, yaw, 0.0f, 0.0f, 7.15f, 0.0f,
          0.18f, 4.5f, 0.18f, 120, 126, 134, 0);        // Portalbalken 6,97..7,33
    lmBox(host, x, y, c, s, yaw, 0.0f, 0.0f, 6.55f, 0.0f,
          0.1f, 3.4f, 0.55f, 20, 130, 70, 0);           // Wegweiserschild gruen
    lmBox(host, x, y, c, s, yaw, 0.0f, 0.0f, 6.08f, 0.0f,
          0.11f, 3.4f, 0.18f, 240, 200, 40, 0);         // Schildband gelb
    lmBox(host, x, y, c, s, yaw, -13.9f, 0.0f, 2.0f, 0.0f,
          0.06f, 3.0f, 0.5f, 240, 200, 40, 0);          // Warnbalken west
    lmBox(host, x, y, c, s, yaw, 13.9f, 0.0f, 2.0f, 0.0f,
          0.06f, 3.0f, 0.5f, 240, 200, 40, 0);          // Warnbalken ost
    lmWall(host, x, y, c, s, -6.0f, -2.8f, 0.9f, 0.9f);
    lmWall(host, x, y, c, s, -6.0f, 2.8f, 0.9f, 0.9f);
    lmWall(host, x, y, c, s, 6.0f, -2.8f, 0.9f, 0.9f);
    lmWall(host, x, y, c, s, 6.0f, 2.8f, 0.9f, 0.9f);
    lmWall(host, x, y, c, s, -16.5f, 0.0f, 2.5f, 4.5f);
    lmWall(host, x, y, c, s, 16.5f, 0.0f, 2.5f, 4.5f);
}

// =====================================================================
// 4. Gewerbehalle (18 Boxen): breite Halle, signalrotes Dachband
// und Vordach als Erkennungszeichen, verglaste Front (leuchtet
// abends), Wagenunterstand, zwei Parkplatz-Lichtmasten.
// =====================================================================
static void lmBuildMarketHall(HesepeLmHost *host, float x, float y, float yaw) {
    float c = (float)cos((double)yaw);
    float s = (float)sin((double)yaw);
    if (host == NULL) return;
    lmBox(host, x, y, c, s, yaw, 0.0f, 2.0f, 4.25f, 0.0f,
          16.0f, 7.0f, 4.25f, 202, 202, 198, 0);        // Halle 0..8,5
    lmBox(host, x, y, c, s, yaw, 0.0f, 2.0f, 8.75f, 0.0f,
          16.6f, 7.6f, 0.25f, 215, 30, 35, 0);          // Rotes Dachband 8,5..9
    lmBox(host, x, y, c, s, yaw, 0.0f, 2.0f, 9.3f, 0.0f,
          15.2f, 6.6f, 0.3f, 96, 98, 104, 0);           // Dachfeld 9..9,6
    lmBox(host, x, y, c, s, yaw, 0.0f, -5.08f, 7.2f, 0.0f,
          16.2f, 0.14f, 0.7f, 215, 30, 35, 0);          // Rotes Frontband sued
    lmBox(host, x, y, c, s, yaw, 0.0f, -6.6f, 6.2f, 0.0f,
          10.0f, 1.6f, 0.12f, 185, 28, 32, 0);          // Vordach rot 6,08..6,32
    lmBox(host, x, y, c, s, yaw, -9.0f, -7.8f, 3.04f, 0.0f,
          0.12f, 0.12f, 3.04f, 120, 126, 134, 0);       // Vordachstuetze west
    lmBox(host, x, y, c, s, yaw, 9.0f, -7.8f, 3.04f, 0.0f,
          0.12f, 0.12f, 3.04f, 120, 126, 134, 0);       // Vordachstuetze ost
    lmBox(host, x, y, c, s, yaw, 0.0f, -5.06f, 3.2f, 0.0f,
          9.0f, 0.08f, 3.2f, 140, 200, 220, 1);         // Glasfront leuchtet
    lmBox(host, x, y, c, s, yaw, 0.0f, -5.12f, 1.6f, 0.0f,
          2.2f, 0.06f, 1.6f, 40, 60, 80, 0);            // Eingangstueren
    lmBox(host, x, y, c, s, yaw, -16.06f, 2.0f, 5.5f, 0.0f,
          0.08f, 5.0f, 1.2f, 140, 200, 220, 1);         // Seitenfenster west
    lmBox(host, x, y, c, s, yaw, 16.06f, 2.0f, 5.5f, 0.0f,
          0.08f, 5.0f, 1.2f, 140, 200, 220, 1);         // Seitenfenster ost
    lmBox(host, x, y, c, s, yaw, -11.0f, -7.5f, 1.5f, 0.0f,
          2.5f, 1.1f, 1.5f, 120, 140, 150, 0);          // Wagenunterstand 0..3
    lmBox(host, x, y, c, s, yaw, -11.0f, -7.5f, 3.3f, 0.0f,
          2.9f, 1.4f, 0.15f, 96, 98, 104, 0);           // Unterstand Dach 3,15..3,45
    lmBox(host, x, y, c, s, yaw, -11.0f, -7.5f, 0.55f, 0.0f,
          2.2f, 0.5f, 0.55f, 180, 185, 190, 0);         // Wagenreihe
    lmBox(host, x, y, c, s, yaw, -14.0f, -11.0f, 3.0f, 0.0f,
          0.12f, 0.12f, 3.0f, 90, 96, 104, 0);          // Lichtmast west 0..6
    lmBox(host, x, y, c, s, yaw, -14.0f, -11.0f, 6.15f, 0.0f,
          0.6f, 0.3f, 0.15f, 255, 226, 170, 1);         // Lichtmast Kopf west
    lmBox(host, x, y, c, s, yaw, 14.0f, -11.0f, 3.0f, 0.0f,
          0.12f, 0.12f, 3.0f, 90, 96, 104, 0);          // Lichtmast ost
    lmBox(host, x, y, c, s, yaw, 14.0f, -11.0f, 6.15f, 0.0f,
          0.6f, 0.3f, 0.15f, 255, 226, 170, 1);         // Lichtmast Kopf ost
    lmWall(host, x, y, c, s, 0.0f, 2.0f, 16.0f, 7.0f);
    lmWall(host, x, y, c, s, -11.0f, -7.5f, 2.5f, 1.1f);
}

// =====================================================================
// 5. Behoerdenpforte (16 Boxen): Pfoertnerhaus, rot-weiss gestreifte
// Schranke in drei Feldern, Zaunsaeulen und -felder, blaues
// Eingangsschild und Bushaltestellen-Unterstand.
// =====================================================================
static void lmBuildLabGate(HesepeLmHost *host, float x, float y, float yaw) {
    float c = (float)cos((double)yaw);
    float s = (float)sin((double)yaw);
    if (host == NULL) return;
    lmBox(host, x, y, c, s, yaw, -6.5f, -3.5f, 1.6f, 0.0f,
          2.2f, 1.8f, 1.6f, 230, 224, 205, 0);          // Pfoertnerhaus 0..3,2
    lmBox(host, x, y, c, s, yaw, -6.5f, -3.5f, 3.45f, 0.0f,
          2.6f, 2.2f, 0.25f, 120, 64, 52, 0);           // Hausdach 3,2..3,7
    lmBox(host, x, y, c, s, yaw, -4.22f, -3.5f, 1.9f, 0.0f,
          0.06f, 1.2f, 0.7f, 255, 226, 170, 1);          // Hausfenster leuchtet
    lmBox(host, x, y, c, s, yaw, 3.8f, 0.0f, 0.55f, 0.0f,
          0.35f, 0.35f, 0.55f, 200, 44, 44, 0);          // Schrankenkasten 0..1,1
    lmBox(host, x, y, c, s, yaw, 3.17f, 0.0f, 1.0f, 0.0f,
          0.63f, 0.09f, 0.14f, 240, 240, 238, 0);        // Schranke Feld 3 weiss
    lmBox(host, x, y, c, s, yaw, 1.9f, 0.0f, 1.0f, 0.0f,
          0.63f, 0.09f, 0.14f, 215, 35, 35, 0);          // Schranke Feld 2 rot
    lmBox(host, x, y, c, s, yaw, 0.63f, 0.0f, 1.0f, 0.0f,
          0.63f, 0.09f, 0.14f, 240, 240, 238, 0);        // Schranke Feld 1 weiss
    lmBox(host, x, y, c, s, yaw, -4.5f, 0.0f, 0.9f, 0.0f,
          0.3f, 0.3f, 0.9f, 150, 150, 146, 0);           // Zaunsaeule west 0..1,8
    lmBox(host, x, y, c, s, yaw, 4.5f, 0.0f, 0.9f, 0.0f,
          0.3f, 0.3f, 0.9f, 150, 150, 146, 0);           // Zaunsaeule ost
    lmBox(host, x, y, c, s, yaw, -12.0f, 0.0f, 0.7f, 0.0f,
          7.5f, 0.12f, 0.7f, 92, 112, 96, 0);            // Zaunfeld west 0..1,4
    lmBox(host, x, y, c, s, yaw, 12.0f, 0.0f, 0.7f, 0.0f,
          7.5f, 0.12f, 0.7f, 92, 112, 96, 0);            // Zaunfeld ost
    lmBox(host, x, y, c, s, yaw, -5.5f, -0.2f, 1.75f, 0.0f,
          1.6f, 0.08f, 0.45f, 25, 75, 175, 0);           // Blaues Eingangsschild 1,3..2,2
    lmBox(host, x, y, c, s, yaw, -5.5f, -0.2f, 0.65f, 0.0f,
          0.09f, 0.09f, 0.65f, 110, 118, 128, 0);        // Schildpfosten 0..1,3
    lmBox(host, x, y, c, s, yaw, 10.0f, -4.5f, 1.25f, 0.0f,
          2.2f, 0.9f, 1.25f, 150, 175, 185, 0);          // Haltestellenhaus 0..2,5
    lmBox(host, x, y, c, s, yaw, 10.0f, -4.5f, 2.65f, 0.0f,
          2.6f, 1.3f, 0.15f, 84, 80, 78, 0);             // Haltestellendach 2,5..2,8
    lmBox(host, x, y, c, s, yaw, 7.2f, -4.5f, 1.5f, 0.0f,
          0.09f, 0.09f, 1.5f, 120, 120, 125, 0);         // Haltestellenpfosten 0..3
    lmWall(host, x, y, c, s, -6.5f, -3.5f, 2.2f, 1.8f);
    lmWall(host, x, y, c, s, 10.0f, -4.5f, 2.2f, 0.9f);
    lmWall(host, x, y, c, s, -4.5f, 0.0f, 0.3f, 0.3f);
    lmWall(host, x, y, c, s, 4.5f, 0.0f, 0.3f, 0.3f);
    lmWall(host, x, y, c, s, -12.0f, 0.0f, 7.5f, 0.12f);
    lmWall(host, x, y, c, s, 12.0f, 0.0f, 7.5f, 0.12f);
}

#endif // GTA_HESEPE_LANDMARKS_H

