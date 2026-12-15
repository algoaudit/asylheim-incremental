// PS2 50-FPS-Engine-Turbo v2: feines 2D-Raumgitter (32x32, Zelle
// 64 m x 64 m ueber [-1024..+1024]^2) mit Zell-Grob-Culling fuer
// die statischen CpuBoxes in main_ps2.cpp.
//
// Idee: Der Box-Render-Durchlauf prueft heute JEDEN statischen
// Kasten (gut 9.000) je Bild. Dieses Modul sortiert die
// statischen Boxen einmalig beim Weltaufbau in ein festes Raster
// und der Renderer besucht danach je Bild nur noch Zellen, die
// die Grobpruefung bestehen, plus vorfilterbare largeList-Boxen.
// cpuBoxes[] selbst wird NICHT umsortiert: alle gespeicherten
// Box-Indizes in allen Headern und im Spielkern bleiben zu
// 100 % gueltig.
//
// Aufbauzeitpunkt: genau beim Fixpunkt playerCpuStart in
// buildRoom(), NACH allen statischen Boot-Hooks und VOR den
// dynamischen Boxen (Index >= playerCpuStart). Indiziert werden
// nur die Boxen 0 .. nStatic-1 mit nStatic = playerCpuStart.
// Dynamische Boxen (Spieler, NPCs, Tuerblaetter im Dynamikbereich,
// Fahrzeuge, View-Models) bleiben ausserhalb des Index und der
// Renderer laeuft wie bisher ueber den dynamischen Bereich.
//
// Zell-Grob-Culling (bxCellCulled, je Zelle VOR dem Durchlaufen
// ihrer Boxen): Eine Zelle faellt nur, wenn JEDER Punkt ihrer
// 2D-AABB (x/y) mit Hoehe im gespeicherten Zellen-z-Bereich eine
// Sichtbarkeitsregel verletzt:
//   1. Kreis: naechster Punkt der Zell-AABB zur Kamera > FAR_R
//      (210 m + 2 m Sicherheitsmarge). Eine Referenz-Box mit
//      2D-Distanz <= 210 m liegt in einer Zelle mit Abstand
//      <= 210 m und wird nie verworfen.
//   2. Nah-Ebene (Rueckwaerts-Halbebene): max vz ueber die Zelle
//      < -(48 + 5) m. Sichtbar verlangt vz + rad >= 0,12, also
//      vz >= -rad >= -48 (Grid-Radien). Die Marge deckt den
//      Maximalradius plus 5 m Sicherheit ab (>= 18 m fuer
//      Weitwinkel plus Naehe). Zellen komplett hinter der Kamera
//      fallen mit 1 Check statt hunderter Boxen.
//   3. Fern-Ebene: min vz ueber die Zelle > 142 + 48 + 5 m.
//   4. Seiten-Ebenen: min von (-vx - 0,7711 vz) bzw.
//      (vx - 0,7711 vz) > 1,27*48 + 5 m und die vertikalen
//      Pendants mit 0,5398 / 1,14*48 + 5 m.
// Die Zonen-z-Raeume je Zelle werden beim Aufbau floor/ceil auf
// 0,25 m quantisiert gespeichert und umfassen daher sicher alle
// Mittelpunkte der Zelle; die Ebenentests sind lineare Formen
// ueber der Zell-AABB (Mitte +/- halbe Achsen), also exakt.
//
// largeList: Jede Box mit Kugelradius rad > 48 m (Bodenplatten,
// lange Waenden/Strassen, Riesen-Objekte), mit Mittelpunkt
// ausserhalb [-1024..+1024]^2, mit |z| > 8000 m oder mit NaN
// landet in der largeList. Beim Aufbau wird je largeList-Box
// ein kompaktes Vorfilter-Tripel gespeichert: quantisierter
// Mittelpunkt (x, y, z je short, 0,25 m Schritt) und ceil-
// quantisierter Radius (uchar, 4 m Schritt, effektiv
// radEff >= rad). bxLargeVisible verwirft VOR cpuBoxVisible:
//   - |dx| oder |dy| > 210 + radEff + 2, oder dx*dx + dy*dy >
//     (210 + radEff + 2)^2  -> weit weg, sofort uebersprungen;
//   - vz < -radEff - 5 m -> hinter der Kamera, uebersprungen.
// Quantisierungsfehler (<= 0,25 m je Achse) und die Radien-
// Aufruendung sind durch die Margen abgedeckt. Unquantisierbare
// Boxen (NaN, rad < 0 oder > 1016 m, |Achse| > 2047 m) erhalten
// den Sentinel 255 und werden immer besucht (fail-safe).
// Mehr als BX_MAX_LARGE (4096) largeList-Boxen -> Aufbau schlaegt
// fehl und der Renderer faellt auf die alte lineare Schleife
// zurueck (ready == 0).
//
// Sichtbarkeits-Beweis (strikte Obermenge der Referenzmenge
// {inFrustum && 2D-Distanz <= BX_FAR_R}, 0 fehlende Boxen):
// cpuBoxVisible() in main_ps2.cpp verwirft eine Box nur ueber
// hidden, secSt == 2, Naehe/Ferne (vz + rad < 0,12 bzw.
// vz - rad > maxD, maxD hoechstens 142), Seitenflaechen
// (|vx| > vz*0,7711 + rad*1,27 bzw. |vy| > vz*0,5398 + rad*1,14)
// und interiorCulled(). hidden/secSt/interiorCulled werden vom
// Renderer je besuchter Box wie bisher geprueft; sie koennen
// die sichtbare Menge nur verkleinern, nie vergroessern.
// Fuer Grid-Boxen (rad <= 48) ueberdecken die Zell-Ebenen die
// Frustum-Regeln exakt (Punkt 2-4 oben): sie verwerfen eine
// Zelle nur, wenn kein Punkt der Zelle die Regel erfuellt.
// Die Kreispruefung nutzt die definierte Fern-Schranke
// BX_FAR_R: eine Referenz-Box (Distanz <= 210 m) kann nie in
// einer verworfenen Zelle liegen. Fuer largeList-Boxen gilt:
// Distanz <= 210 m impliziert gemessene Distanz <=
// 210 + 0,35 m < 210 + radEff + 2 (Vorfilter besteht), und
// inFrustum impliziert vz >= -rad >= -radEff, gemessen
// >= -radEff - 0,44 > -radEff - 5 (Vorfilter besteht).
// Sentinel-Boxen werden immer besucht. Damit besucht Turbo v2
// JEDE Box der Referenzmenge (100 % Recall, 0 fehlende Boxen).
//
// Fallback: Ist ready == 0 (z. B. nStatic ausserhalb des
// Gueltigkeitsbereichs oder zu viele largeList-Boxen), laeuft
// im Renderer 1:1 die alte lineare Schleife. Kein Heap, kein
// STL, reines C++98 (ee-g++ 3.2.3).
//
// Speicher (BSS, fest): sortedIdx 24576*2 = 49152 B, largeIdx
// 4096*2 = 8192 B, largeQx/Qy/Qz je 8192 B, largeQr 4096 B,
// cellStart/cellCount je 2048 B, cellZMin/cellZMax je 2048 B,
// 4 Zaehler = 16 B, plus das Bau-Hilfsfeld cursor (2048 B):
// zusammen rund 90 KiB < 160 KiB.
//
// Host-Vertrag: Die Build-Funktion liest je Box vier Werte ueber
// den Gain-Rueckruf (BX_GAIN_X = Mittelpunkt x, BX_GAIN_Y =
// Mittelpunkt y, BX_GAIN_RAD = Kugelradius, BX_GAIN_Z =
// Mittelpunkt z). Der Adapter in main_ps2.cpp liefert cen[0],
// cen[1], cen[2] und rad aus cpuBoxes[].
#ifndef GTA_PS2_BOX_SPATIAL_TURBO_H
#define GTA_PS2_BOX_SPATIAL_TURBO_H

#ifndef BX_MAX_BOXES
#define BX_MAX_BOXES 24576
#endif
#ifndef BX_MAX_LARGE
#define BX_MAX_LARGE 4096
#endif
#define BX_COLS 32
#define BX_ROWS 32
#define BX_CELLS (BX_COLS * BX_ROWS)
#define BX_CELL_SIZE 64.0f
#define BX_WORLD_HALF 1024.0f
#define BX_LARGE_RAD 48.0f
#define BX_MAX_CULL 142.0f
#define BX_FAR_R 210.0f
#define BX_FAR_MARGIN 2.0f
#define BX_PLANE_MARGIN 5.0f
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
    unsigned short largeIdx[BX_MAX_LARGE];
    short largeQx[BX_MAX_LARGE];
    short largeQy[BX_MAX_LARGE];
    short largeQz[BX_MAX_LARGE];
    unsigned short cellStart[BX_CELLS];
    unsigned short cellCount[BX_CELLS];
    short cellZMin[BX_CELLS];
    short cellZMax[BX_CELLS];
    unsigned char largeQr[BX_MAX_LARGE];
};

// Achsen-Zellkoordinate zu einer Weltposition (Floor, darf
// ausserhalb 0..31 liegen; Aufrufer klemmen).
static inline int bxAxisCell(float v) {
    float t = (v + BX_WORLD_HALF) / BX_CELL_SIZE;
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

// Zellindex 0..1023 (Zeile * 32 + Spalte) oder -1, wenn der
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

static inline void bxReset(BxState *st) {
    int i;
    if (!st) return;
    st->numGrid = 0;
    st->numLarge = 0;
    st->numStatic = 0;
    st->ready = 0;
    for (i = 0; i < BX_CELLS; i++) {
        st->cellStart[i] = 0;
        st->cellCount[i] = 0;
        st->cellZMin[i] = 32767;
        st->cellZMax[i] = -32768;
    }
}

// Vorfilter-Eintrag fuer eine largeList-Box schreiben. Position
// wird auf 0,25 m (Truncation, Fehler < 0,25 m je Achse) und der
// Radius per ceil auf 4-m-Schritte quantisiert (radEff >= rad).
// Unquantisierbares bekommt den Sentinel (immer besuchen).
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
            st->cellCount[cell]++;
            if (qlo < st->cellZMin[cell]) st->cellZMin[cell] = (short)qlo;
            if (qhi > st->cellZMax[cell]) st->cellZMax[cell] = (short)qhi;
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
            st->sortedIdx[cursor[cell]] = (unsigned short)i;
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
// Zelle kann zur Referenzmenge gehoeren), 0 = Zelle besuchen.
// Parameter sind Kamera-Auge und die orthonormalen Achsen
// (vorwaerts f, rechts r, oben u) wie viewEye/viewFwd/viewRight/
// viewUp. NaN irgendwo -> immer besuchen (fail-safe).
static inline int bxCellCulled(const BxState *st, int cell,
                               float camX, float camY, float camZ,
                               float fx, float fy, float fz,
                               float rx, float ry, float rz,
                               float ux, float uy, float uz) {
    int gx, gy;
    float minX, maxX, minY, maxY, px, py, dx, dy, lim;
    float ccx, ccy, ccz, hz, zlo, zhi, lo, hi;
    float half = BX_CELL_SIZE * 0.5f;
    if (!st || cell < 0 || cell >= BX_CELLS) return 1;
    if (camX != camX || camY != camY || camZ != camZ ||
        fx != fx || fy != fy || fz != fz ||
        rx != rx || ry != ry || rz != rz ||
        ux != ux || uy != uy || uz != uz) return 0;
    gx = cell % BX_COLS;
    gy = cell / BX_COLS;
    minX = -BX_WORLD_HALF + (float)gx * BX_CELL_SIZE;
    maxX = minX + BX_CELL_SIZE;
    minY = -BX_WORLD_HALF + (float)gy * BX_CELL_SIZE;
    maxY = minY + BX_CELL_SIZE;
    // 1. Kreis gegen farR: naechster AABB-Punkt zur Kamera.
    px = camX < minX ? minX : (camX > maxX ? maxX : camX);
    py = camY < minY ? minY : (camY > maxY ? maxY : camY);
    dx = px - camX;
    dy = py - camY;
    lim = BX_FAR_R + BX_FAR_MARGIN;
    if (dx * dx + dy * dy > lim * lim) return 1;
    // Zellmitte relativ zur Kamera und Hoehen-Halbachse.
    ccx = minX + half - camX;
    ccy = minY + half - camY;
    zlo = (float)st->cellZMin[cell] * 0.25f;
    zhi = (float)st->cellZMax[cell] * 0.25f;
    ccz = (zlo + zhi) * 0.5f - camZ;
    hz = (zhi - zlo) * 0.5f;
    // 2. Nah-Ebene: auch der naechste Punkt ist hinter der
    //    Kamera (vz + rad < 0,12 fuer alle rad <= 48).
    bxLinRange(fx, fy, fz, ccx, ccy, ccz, half, half, hz, &lo, &hi);
    if (hi < -(BX_LARGE_RAD + BX_PLANE_MARGIN)) return 1;
    // 3. Fern-Ebene: auch der fernste Punkt ist hinter maxD.
    if (lo > BX_MAX_CULL + BX_LARGE_RAD + BX_PLANE_MARGIN) return 1;
    // 4. Seiten-Ebenen (rechts/links, oben/unten), je eine
    //    lineare Form ueber der Zell-AABB.
    bxLinRange(rx - 0.7711f * fx, ry - 0.7711f * fy,
               rz - 0.7711f * fz, ccx, ccy, ccz, half, half, hz,
               &lo, &hi);
    if (lo > 1.27f * BX_LARGE_RAD + BX_PLANE_MARGIN) return 1;
    bxLinRange(-rx - 0.7711f * fx, -ry - 0.7711f * fy,
               -rz - 0.7711f * fz, ccx, ccy, ccz, half, half, hz,
               &lo, &hi);
    if (lo > 1.27f * BX_LARGE_RAD + BX_PLANE_MARGIN) return 1;
    bxLinRange(ux - 0.5398f * fx, uy - 0.5398f * fy,
               uz - 0.5398f * fz, ccx, ccy, ccz, half, half, hz,
               &lo, &hi);
    if (lo > 1.14f * BX_LARGE_RAD + BX_PLANE_MARGIN) return 1;
    bxLinRange(-ux - 0.5398f * fx, -uy - 0.5398f * fy,
               -uz - 0.5398f * fz, ccx, ccy, ccz, half, half, hz,
               &lo, &hi);
    if (lo > 1.14f * BX_LARGE_RAD + BX_PLANE_MARGIN) return 1;
    return 0;
}

// Large-Vorfilter fuer largeList-Eintrag k: 1 = Box besuchen
// (danach unveraendert cpuBoxVisible), 0 = sofort ueberspringen.
// Sentinel-Eintraege und NaN-Kameras werden immer besucht.
static inline int bxLargeVisible(const BxState *st, int k,
                                 float camX, float camY, float camZ,
                                 float fx, float fy, float fz) {
    float rad, dx, dy, lim, vz;
    if (!st || k < 0 || k >= st->numLarge) return 0;
    if (st->largeQr[k] == BX_LARGE_SENTINEL) return 1;
    if (camX != camX || camY != camY || camZ != camZ ||
        fx != fx || fy != fy || fz != fz) return 1;
    rad = (float)st->largeQr[k] * 4.0f;
    dx = (float)st->largeQx[k] * 0.25f - camX;
    dy = (float)st->largeQy[k] * 0.25f - camY;
    lim = BX_FAR_R + rad + BX_FAR_MARGIN;
    if (dx > lim || dx < -lim || dy > lim || dy < -lim) return 0;
    if (dx * dx + dy * dy > lim * lim) return 0;
    vz = fx * dx + fy * dy +
         fz * ((float)st->largeQz[k] * 0.25f - camZ);
    if (vz < -rad - BX_PLANE_MARGIN) return 0;
    return 1;
}

// Zahl der besuchten statischen Boxen fuer eine Kamera
// (Zellen in der Abfrage nach Grobpruefung + vorfilterbare
// largeList), -1 ohne Index. Kamera-Auge plus Achsen wie bei
// bxCellCulled.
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
            if (st->cellCount[cell] == 0) continue;
            if (bxCellCulled(st, cell, camX, camY, camZ,
                             fx, fy, fz, rx, ry, rz, ux, uy, uz))
                continue;
            total += st->cellCount[cell];
        }
    }
    for (k = 0; k < st->numLarge; k++) {
        if (bxLargeVisible(st, k, camX, camY, camZ, fx, fy, fz))
            total++;
    }
    return total;
}

// Box-Index des visitIdx-ten Besuchs fuer eine Kamera
// (Zellenzeilen aufsteigend nach Grobpruefung, danach die
// vorfilterbaren largeList-Eintraege), -1 ausserhalb.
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
                if (visitIdx == 0) return st->sortedIdx[k];
                visitIdx--;
            }
        }
    }
    for (k = 0; k < st->numLarge; k++) {
        if (!bxLargeVisible(st, k, camX, camY, camZ, fx, fy, fz))
            continue;
        if (visitIdx == 0) return st->largeIdx[k];
        visitIdx--;
    }
    return -1;
}

#endif
