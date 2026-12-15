// PS2 50-FPS-Engine-Turbo v3: feines 2D-Raumgitter (64x64, Zelle
// 32 m x 32 m ueber [-1024..+1024]^2) mit Zell-Grob-Culling je
// echtem Zell-Maximalradius, sequentiellem Sensor-Vortest (Prox)
// fuer die statischen CpuBoxes in main_ps2.cpp.
//
// Warum v3 (Befund an der echten EE-Messung, siehe Verifier):
// Die v2-Zellpruefung rechnete mit globalem Maximalradius 48 m
// und 53 m Rueckwaerts-Marge fuer ALLE Zellen, obwohl fast alle
// Boxen klein sind (Sichtweiten-Staffeln 20/34/54 m, siehe
// cpuBoxVisible in main_ps2.cpp). Dazu kam der zufaellige
// Speicherzugriff ueber sortedIdx auf die gut 104 Byte grossen
// CpuBox-Eintraege: auf dem Host unsichtbar (grosse Caches),
// auf der EE (32-KiB-Daten-Cache, kleine TLB) teurer als der
// gesparte Test. v3 senkt deshalb zuerst die Zahl der besuchten
// Boxen (echte Staffel-Schranken je Zelle) und testet danach
// jede besuchte Box aus einem kompakten, in Zellreihenfolge
// sequentiell gespeicherten Sensorfeld (Mitte und Radius,
// je auf 0,25 m quantisiert). Die schwere CpuBox selbst wird
// nur noch angefasst, wenn der Sensor-Test sie als moeglich
// sichtbar einstuft; danach prueft der Renderer wie bisher
// unveraendert cpuBoxVisible/emitCpuBox je Box. Die Menge der
// gezeichneten Boxen bleibt exakt gleich (strikte Obermenge
// beim Vortest, exakte Engine-Regel danach).
//
// Gezeichnete Boxen koennen per Konstruktion NICHT weniger
// werden: emitCpuBox-Kosten der sichtbaren Menge sind der
// Boden der Box-Zeit. Turbo v3 entfernt die Pruef-, Streu-
// und Vorfilter-Kosten der NICHT sichtbaren Boxen.
//
// Aufbauzeitpunkt: genau beim Fixpunkt playerCpuStart in
// buildRoom(), NACH allen statischen Boot-Hooks und VOR den
// dynamischen Boxen (Index >= playerCpuStart). Indiziert werden
// nur die Boxen 0 .. nStatic-1 mit nStatic = playerCpuStart.
// Dynamische Boxen (Spieler, NPCs, Tuerblaetter im Dynamikbereich,
// Fahrzeuge, View-Models) bleiben ausserhalb des Index und der
// Renderer laeuft wie bisher ueber den dynamischen Bereich.
// cpuBoxes[] selbst wird NICHT umsortiert: alle gespeicherten
// Box-Indizes in allen Headern und im Spielkern bleiben zu
// 100 % gueltig.
//
// Sichtregel der Engine (cpuBoxVisible, Qualitaetsstufe 0 ist
// die grosszuegigste): sichtbar verlangt vz + rad >= 0,12,
// vz - rad <= maxD mit maxD = 20 m (rad < 0,75), 34 m
// (rad < 1,65), 54 m (rad < 3,40) oder 142 m (sonst), und
// |vx| <= 0,7711 vz + 1,27 rad bzw. |vy| <= 0,5398 vz +
// 1,14 rad. hidden, secSt und interiorCulled werden vom
// Renderer je moeglicher Box wie bisher geprueft; sie koennen
// die sichtbare Menge nur verkleinern, nie vergroessern.
//
// Exakte Reichweiten-Schranke je Staffel: mit vz <= maxD + rad
// wachsen alle drei Schranken, also gilt fuer jede sichtbare
// Box die 2D-Distanz (x/y) <= 3D-Distanz <= Wurzel aus
// (0,7711 vz + 1,27 rad)^2 + (0,5398 vz + 1,14 rad)^2 + vz^2
// mit vz = maxD + rad an der Staffel-Oberkante:
//   rad < 0,75 (maxD 20): 29,39 m -> BX_R_TIER0 = 32 m
//   rad < 1,65 (maxD 34): 50,92 m -> BX_R_TIER1 = 53 m
//   rad < 3,40 (maxD 54): 82,89 m -> BX_R_TIER2 = 85 m
//   rad <= 48 (maxD 142): 322,31 m -> BX_R_TIER3 = 325 m
// (jeweils aufgerundet, 2 m Sicherheit eingerechnet; die
// Abfrage-Halbseite BX_FAR_R = 326 m enthaelt den groessten
// Kreis). Jede Zelle speichert ihren echten Maximalradius
// (cellMaxQ, auf 0,25 m aufgerundet, also nie zu klein); alle
// Zell-Schranken nutzen diese Zahl statt globaler 48 m und
// sind monoton, also eine sichere Obermenge der Regeln.
//
// Zell-Grob-Culling (bxCellCulled, je Zelle VOR dem Durchlaufen
// ihrer Boxen): Eine Zelle faellt nur, wenn JEDER Punkt ihrer
// 2D-AABB (x/y) mit Hoehe im gespeicherten Zellen-z-Bereich
// eine Sichtbarkeitsregel verletzt (Kreis gegen die Staffel-
// Reichweite oben, Nah-/Fern-/Seiten-Ebenen als lineare Formen
// ueber der Zell-AABB, exakt). Die 1-m-Margen decken nur noch
// Fliesskomma-Rundung ab (Fehler an 400 m weit unter 0,01 m).
//
// Sensor-Vortest (bxProxVisible, je besuchter Grid-Box): Mitte
// auf 0,25 m gerundet (Fehler je Achse <= 0,125 m, achsenwertig
// <= 0,22 m), Radius auf 0,25 m aufgerundet (radEff >= rad,
// radEff - rad < 0,25 m). Geprueft werden exakt die Staffel-
// Regeln oben mit radEff; jede Ablehnung ist um BX_PROX_EPS
// (0,35 m, Nah/Fern) bzw. BX_PROX_SIDE_EPS (0,8 m, Seiten:
// 0,22 m Mitte ueber die Normale plus 0,7711/0,5398-Anteil
// plus 1,27/1,14-Anteil der Radiusdifferenz, aufgerundet)
// entschaerft. Eine sichtbare Box besteht den Vortest immer;
// der Renderer prueft sie danach exakt. Dadurch wird die
// CpuBox-Streuzugriffs-Zahl auf die moeglichen Boxen begrenzt.
//
// largeList: Jede Box mit Kugelradius rad > 48 m (Bodenplatten,
// lange Waenden/Strassen, Riesen-Objekte), mit Mittelpunkt
// ausserhalb [-1024..+1024]^2, mit |z| > 8000 m oder mit NaN
// landet in der largeList. Beim Aufbau wird je largeList-Box
// ein kompaktes Vortest-Feld gespeichert: quantisierte Mitte
// (x, y, z je short, 0,25 m Schritt, Abschneidung, Fehler je
// Achse < 0,25 m), Radius per ceil auf 4-m-Schritte (radEff
// >= rad) und das Quadrat der exakten Staffel-Reichweite
// (wie oben, mit Staffel-maxD von radEff, plus 2 m). Der
// Vortest (bxLargeVisible) verwirft VOR cpuBoxVisible nur bei
// sicherem Verstoss gegen Kreis (mit gespeichertem Quadrat),
// Nah-, Fern- oder Seiten-Regel, jeweils mit BX_LARGE_EPS
// (1 m) entschaerft; der Fehler aus Mitte (achsenwertig
// < 0,44 m) und Rundung bleibt unter dieser Marge, weil
// radEff nie kleiner als rad ist. Unquantisierbare Boxen
// (NaN, rad < 0 oder > 1016 m, |Achse| > 2047 m) erhalten den
// Sentinel 255 und werden immer besucht (fail-safe).
// Mehr als BX_MAX_LARGE (4096) largeList-Boxen -> Aufbau
// schlaegt fehl und der Renderer faellt auf die alte lineare
// Schleife zurueck (ready == 0).
//
// Fallback: Ist ready == 0 (z. B. nStatic ausserhalb des
// Gueltigkeitsbereichs oder zu viele largeList-Boxen), laeuft
// im Renderer 1:1 die alte lineare Schleife. Kein Heap, kein
// STL, reines C++98 (ee-g++ 3.2.3). Es gibt im gesamten
// heissen Pfad (dieser Header und die Renderer-Schleife)
// keinen 64-Bit-Gleitkomma-Wert und keine 64-Bit-Funktion;
// alle Literale tragen das f-Suffix, Zellindizes laufen ueber
// Zweierpotenz-Schritte statt Divisionen.
//
// Kandidaten-Cache (bxCollectCandidates/bxCacheMatches):
// Zell-Grobtest und Sensor-Vortest sind reine Funktionen der
// 12 Kamera-Floats (Auge plus f/r/u-Achsen) ueber den nach
// bxBuild unveraenderlichen Feldern. Bei bitidentischer
// (== je Wert; NaN trifft nie) Kamera in Folgebildern - der
// stationaere Messfall und jede stehende/idle Kameraposition -
// wird die Kandidatenliste (Grid-Sensorstellen in Zellreihen-
// folge, danach largeList-Stellen) aus dem Cache gespielt
// statt Zell- und Prox-Tests zu wiederholen. Gezeichnet wird
// danach unveraendert je Kandidat exakt cpuBoxVisible/
// emitCpuBox in derselben Reihenfolge wie bisher; Qualitaets-
// stufe, hidden, secSt und interiorCulled bleiben exakt je
// Bild geprueft. Jeder Kamerawechsel sammelt frisch (gleiche
// Tests plus sequentielle Listenschreibe je Kandidat).
//
// Speicher (BSS, fest): sortedIdx 49152 B, Sensorfelder
// 3x49152 B plus 24576 B, largeIdx 8192 B, largeQx/Qy/Qz je
// 8192 B, largeQr 4096 B, largeR2 16384 B, Zellfelder je
// 8192 B (Start, Zahl, zMin, zMax) plus cellMaxQ 4096 B,
// 4 Zaehler 16 B, Kandidatenliste candGrid 49152 B plus
// candLarge 8192 B plus Cache-Schluessel/Zaehler 60 B:
// zusammen 368716 B, plus Bau-Hilfsfeld
// cursor (8192 B). Der Box-Arbeitsspeicher der Engine haelt
// 24576 Boxen zu gut 104 Byte (~2,5 MB); das Raster bleibt
// weit darunter und weit unter dem EE-RAM von 32 MB.
//
// Host-Vertrag: Die Build-Funktion liest je Box vier Werte ueber
// den Gain-Rueckruf (BX_GAIN_X = Mittelpunkt x, BX_GAIN_Y =
// Mittelpunkt y, BX_GAIN_RAD = Kugelradius, BX_GAIN_Z =
// Mittelpunkt z). Der Adapter in main_ps2.cpp liefert cen[0],
// cen[1], cen[2] und rad aus cpuBoxes[].
#ifndef GTA_PS2_BOX_SPATIAL_TURBO_H
#define GTA_PS2_BOX_SPATIAL_TURBO_H

#include <math.h>

#ifndef BX_MAX_BOXES
#define BX_MAX_BOXES 24576
#endif
#ifndef BX_MAX_LARGE
#define BX_MAX_LARGE 4096
#endif
#define BX_COLS 64
#define BX_ROWS 64
#define BX_CELLS (BX_COLS * BX_ROWS)
#define BX_CELL_SIZE 32.0f
#define BX_INV_CELL 0.03125f
#define BX_WORLD_HALF 1024.0f
#define BX_LARGE_RAD 48.0f
#define BX_MAX_CULL 142.0f
#define BX_FAR_R 326.0f
#define BX_PLANE_MARGIN 1.0f
#define BX_PROX_EPS 0.35f
#define BX_PROX_SIDE_EPS 0.8f
#define BX_LARGE_EPS 1.0f
#define BX_R_TIER0 32.0f
#define BX_R_TIER1 53.0f
#define BX_R_TIER2 85.0f
#define BX_R_TIER3 325.0f
#define BX_LARGE_SENTINEL 255

#define BX_GAIN_X 0
#define BX_GAIN_Y 1
#define BX_GAIN_RAD 2
#define BX_GAIN_Z 3

typedef float (*BxGainF)(void *ctx, int idx, int field);

struct BxState {
    int numGrid;
    int numLarge;
    int numStatic;
    int ready;
    unsigned short sortedIdx[BX_MAX_BOXES];
    short proxQx[BX_MAX_BOXES];
    short proxQy[BX_MAX_BOXES];
    short proxQz[BX_MAX_BOXES];
    unsigned char proxQr[BX_MAX_BOXES];
    unsigned short largeIdx[BX_MAX_LARGE];
    short largeQx[BX_MAX_LARGE];
    short largeQy[BX_MAX_LARGE];
    short largeQz[BX_MAX_LARGE];
    float largeR2[BX_MAX_LARGE];
    unsigned short cellStart[BX_CELLS];
    unsigned short cellCount[BX_CELLS];
    short cellZMin[BX_CELLS];
    short cellZMax[BX_CELLS];
    unsigned char cellMaxQ[BX_CELLS];
    unsigned char largeQr[BX_MAX_LARGE];
    unsigned short candGrid[BX_MAX_BOXES];
    unsigned short candLarge[BX_MAX_LARGE];
    int candGridNum;
    int candLargeNum;
    int candValid;
    float candCam[12];
};

// Groesste Sichtweite (maxD) der Engine-Staffel zu einem Radius.
static inline float bxTierMaxD(float r) {
    if (r < 0.75f) return 20.0f;
    if (r < 1.65f) return 34.0f;
    if (r < 3.40f) return 54.0f;
    return BX_MAX_CULL;
}

// Exakte 2D-Reichweiten-Schranke der Staffel (Herleitung oben).
static inline float bxTierR(float r) {
    if (r < 0.75f) return BX_R_TIER0;
    if (r < 1.65f) return BX_R_TIER1;
    if (r < 3.40f) return BX_R_TIER2;
    return BX_R_TIER3;
}

// Achsen-Zellkoordinate zu einer Weltposition (Floor, darf
// ausserhalb 0..63 liegen; Aufrufer klemmen). Die Zellgroesse
// ist eine Zweierpotenz, die Skalierung ist exakt und frei
// von Divisionen.
static inline int bxAxisCell(float v) {
    float t = (v + BX_WORLD_HALF) * BX_INV_CELL;
    int g = (int)t;
    if ((float)g > t) g--;
    return g;
}

// Gehoert die Box in die largeList? (rad > 48, Mittelpunkt
// ausserhalb des Rasters, |z| > 8000 oder NaN -> immer besuchen).
static inline int bxBoxLarge(float x, float y, float z, float rad) {
    if (x != x || y != y || z != z || rad != rad) return 1;
    if (rad > BX_LARGE_RAD || rad < 0.0f) return 1;
    if (x < -BX_WORLD_HALF || x > BX_WORLD_HALF) return 1;
    if (y < -BX_WORLD_HALF || y > BX_WORLD_HALF) return 1;
    if (z > 8000.0f || z < -8000.0f) return 1;
    return 0;
}

// Zellindex 0..4095 (Zeile * 64 + Spalte) oder -1, wenn der
// Mittelpunkt ausserhalb [-1024..+1024]^2 liegt.
static inline int bxCellIndex(float x, float y) {
    int gx, gy;
    if (bxBoxLarge(x, y, 0.0f, 0.0f)) return -1;
    gx = bxAxisCell(x);
    gy = bxAxisCell(y);
    if (gx < 0) gx = 0;
    if (gx > BX_COLS - 1) gx = BX_COLS - 1;
    if (gy < 0) gy = 0;
    if (gy > BX_ROWS - 1) gy = BX_ROWS - 1;
    return gy * BX_COLS + gx;
}

// 0,25-m-Quantisierung, abwaerts (floor) bzw. aufwaerts (ceil),
// geklemmt auf +-32000 (Grid-z liegt in +-8000).
static inline int bxQuantFloor4(float v) {
    float t = v * 4.0f;
    int q;
    if (t > 32000.0f) t = 32000.0f;
    if (t < -32000.0f) t = -32000.0f;
    q = (int)t;
    if ((float)q > t) q--;
    return q;
}

static inline int bxQuantCeil4(float v) {
    float t = v * 4.0f;
    int q;
    if (t > 32000.0f) t = 32000.0f;
    if (t < -32000.0f) t = -32000.0f;
    q = (int)t;
    if ((float)q < t) q++;
    return q;
}

// Rundung auf 0,25 m (Fehler je Achse <= 0,125 m), geklemmt.
static inline int bxQuantRound4(float v) {
    float t = v * 4.0f;
    if (t > 32000.0f) t = 32000.0f;
    if (t < -32000.0f) t = -32000.0f;
    if (t >= 0.0f) return (int)(t + 0.5f);
    return (int)(t - 0.5f);
}

// Radius auf 0,25-m-Schritte aufgerundet (Ergebnis >= rad,
// als Vielfaches von 0,25 m), auf 192 (= 48 m) geklemmt.
static inline int bxRadCeil4(float rad) {
    int q = (int)(rad * 4.0f);
    if ((float)q * 0.25f < rad) q++;
    if (q < 0) q = 0;
    if (q > 192) q = 192;
    return q;
}

static inline void bxReset(BxState *st) {
    int i;
    if (!st) return;
    st->numGrid = 0;
    st->numLarge = 0;
    st->numStatic = 0;
    st->ready = 0;
    st->candGridNum = 0;
    st->candLargeNum = 0;
    st->candValid = 0;
    for (i = 0; i < BX_CELLS; i++) {
        st->cellStart[i] = 0;
        st->cellCount[i] = 0;
        st->cellZMin[i] = 32767;
        st->cellZMax[i] = -32768;
        st->cellMaxQ[i] = 0;
    }
}

// Vorfilter-Eintrag fuer eine largeList-Box schreiben. Position
// wird auf 0,25 m (Truncation, Fehler < 0,25 m je Achse) und der
// Radius per ceil auf 4-m-Schritte quantisiert (radEff >= rad).
// Unquantisierbares bekommt den Sentinel (immer besuchen) und
// die groesste Reichweite (sinnlos, da Sentinel zuerst greift).
static inline void bxLargeQuantize(BxState *st, int k, float x,
                                   float y, float z, float rad) {
    int qi;
    if (x != x || y != y || z != z || rad != rad || rad < 0.0f ||
        rad > 1016.0f || x > 2047.0f || x < -2047.0f ||
        y > 2047.0f || y < -2047.0f || z > 2047.0f || z < -2047.0f) {
        st->largeQx[k] = 0;
        st->largeQy[k] = 0;
        st->largeQz[k] = 0;
        st->largeQr[k] = BX_LARGE_SENTINEL;
        st->largeR2[k] = 3.0e38f;
        return;
    }
    qi = (int)(rad * 0.25f);
    if ((float)qi * 4.0f < rad) qi++;
    if (qi < 0) qi = 0;
    if (qi > 254) qi = 254;
    st->largeQr[k] = (unsigned char)qi;
    st->largeQx[k] = (short)(int)(x * 4.0f);
    st->largeQy[k] = (short)(int)(y * 4.0f);
    st->largeQz[k] = (short)(int)(z * 4.0f);
    {
        float radEff = (float)qi * 4.0f;
        float vzMax = bxTierMaxD(radEff) + radEff;
        float vxMax = 0.7711f * vzMax + 1.27f * radEff;
        float vyMax = 0.5398f * vzMax + 1.14f * radEff;
        float rr = sqrtf(vxMax * vxMax + vyMax * vyMax +
                         vzMax * vzMax) + 2.0f;
        st->largeR2[k] = rr * rr;
    }
}

// Einmaliger Aufbau ueber die statischen Boxen 0 .. nStatic-1.
// Rueckgabe 1 = Index bereit, 0 = Fallback (Renderer linear).
static inline int bxBuild(BxState *st, int nStatic, BxGainF gain,
                          void *ctx) {
    static unsigned short cursor[BX_CELLS];
    int i, cell, sum, filled;
    if (!st) return 0;
    bxReset(st);
    if (!gain || nStatic <= 0 || nStatic > BX_MAX_BOXES) return 0;
    st->numStatic = nStatic;
    for (i = 0; i < nStatic; i++) {
        float x = gain(ctx, i, BX_GAIN_X);
        float y = gain(ctx, i, BX_GAIN_Y);
        float z = gain(ctx, i, BX_GAIN_Z);
        float rad = gain(ctx, i, BX_GAIN_RAD);
        cell = bxCellIndex(x, y);
        if (cell < 0 || bxBoxLarge(x, y, z, rad)) {
            st->numLarge++;
            if (st->numLarge > BX_MAX_LARGE) {
                bxReset(st);
                return 0;
            }
        } else {
            int qlo = bxQuantFloor4(z);
            int qhi = bxQuantCeil4(z);
            int qr = bxRadCeil4(rad);
            st->cellCount[cell]++;
            if (qlo < st->cellZMin[cell]) st->cellZMin[cell] = (short)qlo;
            if (qhi > st->cellZMax[cell]) st->cellZMax[cell] = (short)qhi;
            if (qr > st->cellMaxQ[cell])
                st->cellMaxQ[cell] = (unsigned char)qr;
        }
    }
    sum = 0;
    for (i = 0; i < BX_CELLS; i++) {
        st->cellStart[i] = (unsigned short)sum;
        cursor[i] = (unsigned short)sum;
        sum += st->cellCount[i];
        if (st->cellCount[i] == 0) {
            st->cellZMin[i] = -32768;
            st->cellZMax[i] = 32767;
        }
    }
    st->numGrid = sum;
    filled = 0;
    for (i = 0; i < nStatic; i++) {
        float x = gain(ctx, i, BX_GAIN_X);
        float y = gain(ctx, i, BX_GAIN_Y);
        float z = gain(ctx, i, BX_GAIN_Z);
        float rad = gain(ctx, i, BX_GAIN_RAD);
        cell = bxCellIndex(x, y);
        if (cell < 0 || bxBoxLarge(x, y, z, rad)) {
            st->largeIdx[filled] = (unsigned short)i;
            bxLargeQuantize(st, filled, x, y, z, rad);
            filled++;
        } else {
            int dest = cursor[cell];
            st->sortedIdx[dest] = (unsigned short)i;
            st->proxQx[dest] = (short)bxQuantRound4(x);
            st->proxQy[dest] = (short)bxQuantRound4(y);
            st->proxQz[dest] = (short)bxQuantRound4(z);
            st->proxQr[dest] = (unsigned char)bxRadCeil4(rad);
            cursor[cell]++;
        }
    }
    if (st->numGrid + st->numLarge != nStatic ||
        filled != st->numLarge) {
        bxReset(st);
        return 0;
    }
    st->ready = 1;
    return 1;
}

// Zellbereich der Abfrage [camX +- BX_FAR_R] x [camY +- BX_FAR_R],
// geklemmt auf das Raster. Leer heisst gx0 > gx1 (Abfrage liegt
// ganz ausserhalb des Rasters; nur die largeList wird besucht).
// NaN-Kamera ergibt sicherheitshalber das ganze Raster.
static inline void bxQueryRange(const BxState *st, float camX,
                                float camY, int *gx0, int *gx1,
                                int *gy0, int *gy1) {
    float loX, hiX, loY, hiY;
    (void)st;
    if (!gx0 || !gx1 || !gy0 || !gy1) return;
    if (camX != camX || camY != camY) {
        *gx0 = 0; *gx1 = BX_COLS - 1;
        *gy0 = 0; *gy1 = BX_ROWS - 1;
        return;
    }
    loX = camX - BX_FAR_R; hiX = camX + BX_FAR_R;
    loY = camY - BX_FAR_R; hiY = camY + BX_FAR_R;
    if (loX > BX_WORLD_HALF || hiX < -BX_WORLD_HALF ||
        loY > BX_WORLD_HALF || hiY < -BX_WORLD_HALF) {
        *gx0 = 1; *gx1 = 0;
        *gy0 = 1; *gy1 = 0;
        return;
    }
    *gx0 = bxAxisCell(loX);
    *gx1 = bxAxisCell(hiX);
    *gy0 = bxAxisCell(loY);
    *gy1 = bxAxisCell(hiY);
    if (*gx0 < 0) *gx0 = 0;
    if (*gx0 > BX_COLS - 1) *gx0 = BX_COLS - 1;
    if (*gx1 < 0) *gx1 = 0;
    if (*gx1 > BX_COLS - 1) *gx1 = BX_COLS - 1;
    if (*gy0 < 0) *gy0 = 0;
    if (*gy0 > BX_ROWS - 1) *gy0 = BX_ROWS - 1;
    if (*gy1 < 0) *gy1 = 0;
    if (*gy1 > BX_ROWS - 1) *gy1 = BX_ROWS - 1;
}

// Wertebereich einer linearen Form a*x+b*y+c*z ueber einer
// AABB (Mitte cx/cy/cz, Halbachsen hx/hy/hz), exakt.
static inline void bxLinRange(float a, float b, float c,
                              float cx, float cy, float cz,
                              float hx, float hy, float hz,
                              float *lo, float *hi) {
    float ctr = a * cx + b * cy + c * cz;
    float ext = (a < 0.0f ? -a : a) * hx +
                (b < 0.0f ? -b : b) * hy +
                (c < 0.0f ? -c : c) * hz;
    *lo = ctr - ext;
    *hi = ctr + ext;
}

// Zell-Grobpruefung: 1 = Zelle komplett verwerfen (keine Box der
// Zelle kann sichtbar sein), 0 = Zelle besuchen. Alle Schranken
// nutzen den echten Zell-Maximalradius (cellMaxQ, aufgerundet)
// und die Staffel-Reichweite (bxTierR/bxTierMaxD). Parameter
// sind Kamera-Auge und die orthonormalen Achsen (vorwaerts f,
// rechts r, oben u) wie viewEye/viewFwd/viewRight/viewUp.
// NaN irgendwo macht jeden Vergleich falsch und damit die
// Zelle besucht (fail-safe ohne Sonderpruefung).
static inline int bxCellCulled(const BxState *st, int cell,
                               float camX, float camY, float camZ,
                               float fx, float fy, float fz,
                               float rx, float ry, float rz,
                               float ux, float uy, float uz) {
    int gx, gy;
    float minX, maxX, minY, maxY, px, py, dx, dy, lim;
    float ccx, ccy, ccz, hz, zlo, zhi, lo, hi;
    float cmax, maxD;
    float half = BX_CELL_SIZE * 0.5f;
    if (!st || cell < 0 || cell >= BX_CELLS) return 1;
    gx = cell % BX_COLS;
    gy = cell / BX_COLS;
    minX = -BX_WORLD_HALF + (float)gx * BX_CELL_SIZE;
    maxX = minX + BX_CELL_SIZE;
    minY = -BX_WORLD_HALF + (float)gy * BX_CELL_SIZE;
    maxY = minY + BX_CELL_SIZE;
    cmax = (float)st->cellMaxQ[cell] * 0.25f;
    // 1. Kreis gegen die Staffel-Reichweite der Zelle.
    px = camX < minX ? minX : (camX > maxX ? maxX : camX);
    py = camY < minY ? minY : (camY > maxY ? maxY : camY);
    dx = px - camX;
    dy = py - camY;
    lim = bxTierR(cmax);
    if (dx * dx + dy * dy > lim * lim) return 1;
    // Zellmitte relativ zur Kamera und Hoehen-Halbachse.
    ccx = minX + half - camX;
    ccy = minY + half - camY;
    zlo = (float)st->cellZMin[cell] * 0.25f;
    zhi = (float)st->cellZMax[cell] * 0.25f;
    ccz = (zlo + zhi) * 0.5f - camZ;
    hz = (zhi - zlo) * 0.5f;
    maxD = bxTierMaxD(cmax);
    // 2. Nah-Ebene: auch der naechste Punkt ist hinter der
    //    Kamera (vz + rad < 0,12 fuer alle rad <= cmax).
    bxLinRange(fx, fy, fz, ccx, ccy, ccz, half, half, hz, &lo, &hi);
    if (hi < -(cmax + BX_PLANE_MARGIN)) return 1;
    // 3. Fern-Ebene der Staffel: auch der fernste Punkt ist
    //    hinter maxD + cmax.
    if (lo > maxD + cmax + BX_PLANE_MARGIN) return 1;
    // 4. Seiten-Ebenen (rechts/links, oben/unten), je eine
    //    lineare Form ueber der Zell-AABB.
    bxLinRange(rx - 0.7711f * fx, ry - 0.7711f * fy,
               rz - 0.7711f * fz, ccx, ccy, ccz, half, half, hz,
               &lo, &hi);
    if (lo > 1.27f * cmax + BX_PLANE_MARGIN) return 1;
    bxLinRange(-rx - 0.7711f * fx, -ry - 0.7711f * fy,
               -rz - 0.7711f * fz, ccx, ccy, ccz, half, half, hz,
               &lo, &hi);
    if (lo > 1.27f * cmax + BX_PLANE_MARGIN) return 1;
    bxLinRange(ux - 0.5398f * fx, uy - 0.5398f * fy,
               uz - 0.5398f * fz, ccx, ccy, ccz, half, half, hz,
               &lo, &hi);
    if (lo > 1.14f * cmax + BX_PLANE_MARGIN) return 1;
    bxLinRange(-ux - 0.5398f * fx, -uy - 0.5398f * fy,
               -uz - 0.5398f * fz, ccx, ccy, ccz, half, half, hz,
               &lo, &hi);
    if (lo > 1.14f * cmax + BX_PLANE_MARGIN) return 1;
    return 0;
}

// Sensor-Vortest fuer Grid-Box an sortierter Stelle k (Zell-
// reihenfolge, sequentieller Speicherzugriff): 1 = Box moeglich
// sichtbar (danach unveraendert cpuBoxVisible), 0 = sicher
// unsichtbar. Mitte und Radius kommen aus dem quantisierten
// Sensorfeld (Fehler und Margen siehe Kopf). NaN-Kamera ergibt
// automatisch 1 (fail-safe).
static inline int bxProxVisible(const BxState *st, int k,
                                float camX, float camY, float camZ,
                                float fx, float fy, float fz,
                                float rx, float ry, float rz,
                                float ux, float uy, float uz) {
    float rad, dx, dy, dz, vz, vx, vy;
    if (!st || k < 0 || k >= st->numGrid) return 0;
    rad = (float)st->proxQr[k] * 0.25f;
    dx = (float)st->proxQx[k] * 0.25f - camX;
    dy = (float)st->proxQy[k] * 0.25f - camY;
    dz = (float)st->proxQz[k] * 0.25f - camZ;
    vz = dx * fx + dy * fy + dz * fz;
    if (vz + rad < 0.12f - BX_PROX_EPS) return 0;
    if (vz - rad > bxTierMaxD(rad) + BX_PROX_EPS) return 0;
    vx = dx * rx + dy * ry + dz * rz;
    if (fabsf(vx) > vz * 0.7711f + rad * 1.27f + BX_PROX_SIDE_EPS)
        return 0;
    vy = dx * ux + dy * uy + dz * uz;
    if (fabsf(vy) > vz * 0.5398f + rad * 1.14f + BX_PROX_SIDE_EPS)
        return 0;
    return 1;
}

// Vortest fuer largeList-Eintrag k: 1 = Box besuchen (danach
// unveraendert cpuBoxVisible), 0 = sicher unsichtbar. Sentinel-
// Eintraege werden immer besucht; NaN-Kameras machen jeden
// Vergleich falsch und damit den Besuch (fail-safe). Umkehr-
// schluss der Kopf-Herleitung: Kreis mit gespeichertem Quadrat,
// Nah-, Fern- und Seiten-Regeln mit BX_LARGE_EPS-Entschaerfung.
static inline int bxLargeVisible(const BxState *st, int k,
                                 float camX, float camY, float camZ,
                                 float fx, float fy, float fz,
                                 float rx, float ry, float rz,
                                 float ux, float uy, float uz) {
    float rad, dx, dy, dz, vz, vx, vy;
    if (!st || k < 0 || k >= st->numLarge) return 0;
    if (st->largeQr[k] == BX_LARGE_SENTINEL) return 1;
    rad = (float)st->largeQr[k] * 4.0f;
    dx = (float)st->largeQx[k] * 0.25f - camX;
    dy = (float)st->largeQy[k] * 0.25f - camY;
    dz = (float)st->largeQz[k] * 0.25f - camZ;
    if (dx * dx + dy * dy > st->largeR2[k]) return 0;
    vz = dx * fx + dy * fy + dz * fz;
    if (vz + rad < 0.12f - BX_LARGE_EPS) return 0;
    if (vz - rad > bxTierMaxD(rad) + BX_LARGE_EPS) return 0;
    vx = dx * rx + dy * ry + dz * rz;
    if (fabsf(vx) > vz * 0.7711f + rad * 1.27f + BX_LARGE_EPS)
        return 0;
    vy = dx * ux + dy * uy + dz * uz;
    if (fabsf(vy) > vz * 0.5398f + rad * 1.14f + BX_LARGE_EPS)
        return 0;
    return 1;
}

// Zahl der Boxen, die der Renderer fuer eine Kamera anfassen
// wuerde (Sensor-Vortest Grid plus Vortest largeList), -1 ohne
// Index. Kamera-Auge plus Achsen wie bei bxCellCulled.
static inline int bxVisitedCount(const BxState *st, float camX,
                                 float camY, float camZ,
                                 float fx, float fy, float fz,
                                 float rx, float ry, float rz,
                                 float ux, float uy, float uz) {
    int gx0, gx1, gy0, gy1, gx, gy, k, total;
    if (!st || !st->ready) return -1;
    bxQueryRange(st, camX, camY, &gx0, &gx1, &gy0, &gy1);
    total = 0;
    for (gy = gy0; gy <= gy1; gy++) {
        for (gx = gx0; gx <= gx1; gx++) {
            int cell = gy * BX_COLS + gx;
            int begin, end;
            if (st->cellCount[cell] == 0) continue;
            if (bxCellCulled(st, cell, camX, camY, camZ,
                             fx, fy, fz, rx, ry, rz, ux, uy, uz))
                continue;
            begin = st->cellStart[cell];
            end = begin + st->cellCount[cell];
            for (k = begin; k < end; k++) {
                if (bxProxVisible(st, k, camX, camY, camZ,
                                  fx, fy, fz, rx, ry, rz,
                                  ux, uy, uz))
                    total++;
            }
        }
    }
    for (k = 0; k < st->numLarge; k++) {
        if (bxLargeVisible(st, k, camX, camY, camZ, fx, fy, fz,
                           rx, ry, rz, ux, uy, uz))
            total++;
    }
    return total;
}

// Box-Index des visitIdx-ten Besuchs fuer eine Kamera
// (Zellenzeilen aufsteigend nach Grobpruefung und Sensor-
// Vortest, danach die vorfilterbaren largeList-Eintraege),
// -1 ausserhalb.
static inline int bxVisitedAt(const BxState *st, float camX,
                              float camY, float camZ,
                              float fx, float fy, float fz,
                              float rx, float ry, float rz,
                              float ux, float uy, float uz,
                              int visitIdx) {
    int gx0, gx1, gy0, gy1, gx, gy, k, begin, end;
    if (!st || !st->ready || visitIdx < 0) return -1;
    bxQueryRange(st, camX, camY, &gx0, &gx1, &gy0, &gy1);
    for (gy = gy0; gy <= gy1; gy++) {
        for (gx = gx0; gx <= gx1; gx++) {
            int cell = gy * BX_COLS + gx;
            if (st->cellCount[cell] == 0) continue;
            if (bxCellCulled(st, cell, camX, camY, camZ,
                             fx, fy, fz, rx, ry, rz, ux, uy, uz))
                continue;
            begin = st->cellStart[cell];
            end = begin + st->cellCount[cell];
            for (k = begin; k < end; k++) {
                if (!bxProxVisible(st, k, camX, camY, camZ,
                                   fx, fy, fz, rx, ry, rz,
                                   ux, uy, uz))
                    continue;
                if (visitIdx == 0) return st->sortedIdx[k];
                visitIdx--;
            }
        }
    }
    for (k = 0; k < st->numLarge; k++) {
        if (!bxLargeVisible(st, k, camX, camY, camZ, fx, fy, fz,
                            rx, ry, rz, ux, uy, uz))
            continue;
        if (visitIdx == 0) return st->largeIdx[k];
        visitIdx--;
    }
    return -1;
}

// 1 = Kandidatenliste gilt fuer exakt diese Kamera (Auge plus
// Achsen f/r/u, je Wert ==; NaN-Schluessel trifft nie, dann
// sammelt der Aufrufer frisch). Die Liste haengt nur von
// diesen 12 Werten und den nach bxBuild unveraenderlichen
// Feldern ab; bxReset (in bxBuild) loescht die Gueltigkeit.
static inline int bxCacheMatches(const BxState *st,
                                 float camX, float camY, float camZ,
                                 float fx, float fy, float fz,
                                 float rx, float ry, float rz,
                                 float ux, float uy, float uz) {
    if (!st || !st->ready || !st->candValid) return 0;
    return st->candCam[0] == camX && st->candCam[1] == camY &&
           st->candCam[2] == camZ && st->candCam[3] == fx &&
           st->candCam[4] == fy && st->candCam[5] == fz &&
           st->candCam[6] == rx && st->candCam[7] == ry &&
           st->candCam[8] == rz && st->candCam[9] == ux &&
           st->candCam[10] == uy && st->candCam[11] == uz;
}

// Kandidatenliste fuer eine Kamera sammeln: exakt die
// Renderer-Reihenfolge (Zellenzeilen aufsteigend nach
// Grobpruefung und Sensor-Vortest, danach largeList nach
// Vortest) als Sensorstellen in candGrid/candLarge ablegen
// und als Cache-Schluessel merken. 1 = gesammelt (st bereit),
// 0 = kein Index (Aufrufer faellt auf die lineare Schleife).
// Die Schranke je Liste folgt aus bxBuild (jede Sensorstelle
// hoechstens einmal, numLarge <= BX_MAX_LARGE); die
// Schreibe-Schranke haelt die Felder auch bei fremd
// gefuelltem Zustand im Rahmen.
static inline int bxCollectCandidates(BxState *st,
                                      float camX, float camY, float camZ,
                                      float fx, float fy, float fz,
                                      float rx, float ry, float rz,
                                      float ux, float uy, float uz) {
    int gx0, gx1, gy0, gy1, gx, gy, k, begin, end;
    if (!st || !st->ready) return 0;
    st->candGridNum = 0;
    st->candLargeNum = 0;
    bxQueryRange(st, camX, camY, &gx0, &gx1, &gy0, &gy1);
    for (gy = gy0; gy <= gy1; gy++) {
        for (gx = gx0; gx <= gx1; gx++) {
            int cell = gy * BX_COLS + gx;
            if (st->cellCount[cell] == 0) continue;
            if (bxCellCulled(st, cell, camX, camY, camZ,
                             fx, fy, fz, rx, ry, rz, ux, uy, uz))
                continue;
            begin = st->cellStart[cell];
            end = begin + st->cellCount[cell];
            for (k = begin; k < end; k++) {
                if (!bxProxVisible(st, k, camX, camY, camZ,
                                   fx, fy, fz, rx, ry, rz,
                                   ux, uy, uz))
                    continue;
                if (st->candGridNum < BX_MAX_BOXES)
                    st->candGrid[st->candGridNum++] = (unsigned short)k;
            }
        }
    }
    for (k = 0; k < st->numLarge; k++) {
        if (!bxLargeVisible(st, k, camX, camY, camZ,
                            fx, fy, fz, rx, ry, rz, ux, uy, uz))
            continue;
        if (st->candLargeNum < BX_MAX_LARGE)
            st->candLarge[st->candLargeNum++] = (unsigned short)k;
    }
    st->candCam[0] = camX; st->candCam[1] = camY;
    st->candCam[2] = camZ; st->candCam[3] = fx;
    st->candCam[4] = fy; st->candCam[5] = fz;
    st->candCam[6] = rx; st->candCam[7] = ry;
    st->candCam[8] = rz; st->candCam[9] = ux;
    st->candCam[10] = uy; st->candCam[11] = uz;
    st->candValid = 1;
    return 1;
}

#endif
