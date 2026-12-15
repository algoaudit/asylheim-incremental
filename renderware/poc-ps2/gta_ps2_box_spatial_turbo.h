// PS2 50-FPS-Engine-Turbo: grobes 2D-Raumgitter (Spatial Chunk /
// Cell Bucketing) fuer die statischen CpuBoxes in main_ps2.cpp.
//
// Idee: Der Box-Render-Durchlauf prueft heute JEDEN statischen
// Kasten (gut 9.000) je Bild, obwohl nur Boxen in Sichtweite der
// Kamera je sichtbar werden koennen. Dieses Modul sortiert die
// statischen Boxen einmalig beim Weltaufbau in ein festes
// 16x16-Raster (Zelle 128 m x 128 m ueber [-1024..+1024]^2) und
// der Renderer besucht danach je Bild nur die Zellen um die
// Kamera plus eine largeList (siehe unten). cpuBoxes[] selbst
// wird NICHT umsortiert: alle gespeicherten Box-Indizes in allen
// Headern und im Spielkern bleiben zu 100 % gueltig.
//
// Aufbauzeitpunkt: genau beim Fixpunkt playerCpuStart in
// buildRoom(), NACH allen statischen Boot-Hooks und VOR den
// dynamischen Boxen (Index >= playerCpuStart). Indiziert werden
// nur die Boxen 0 .. nStatic-1 mit nStatic = playerCpuStart.
// Dynamische Boxen (Spieler, NPCs, Tuerblaetter im Dynamikbereich,
// Fahrzeuge, View-Models) bleiben ausserhalb des Index und der
// Renderer laeuft wie bisher ueber den dynamischen Bereich.
//
// largeList: Jede Box mit Kugelradius rad > 48 m (Bodenplatten,
// Riesen-Objekte) oder mit Mittelpunkt ausserhalb
// [-1024..+1024]^2 (aeusserer OSM-Ring, Ausreisser) landet in der
// largeList und wird JEDES Bild besucht. So kann keine grosse
// oder ferne Box uebersehen werden. NaN-Werte fallen ebenfalls
// in die largeList (fail-safe: immer besuchen).
//
// Sichtbarkeits-Beweis (strikte Obermenge, 0 fehlende Boxen):
// cpuBoxVisible() in main_ps2.cpp verwirft eine Box nur ueber
// hidden, secSt == 2 (Abschnitt aus), Naehe/Ferne
// (vz - rad > maxD, maxD hoechstens kCullZ = 142), Seitenflaechen
// (|vx| > vz*0,7711 + rad*1,27 bzw. |vy| > vz*0,5398 + rad*1,14)
// und interiorCulled(). Der Raumindex darf daher nur Boxen
// auslassen, die ueber die Distanz-/Frustum-Regeln sicher
// fallen. Fuer Grid-Boxen gilt rad <= 48, also vz <= 142 + 48
// = 190 und damit |vx| <= 0,7711*190 + 1,27*48 = 207,5 m sowie
// |vy| <= 0,5398*190 + 1,14*48 = 157,3 m. Die Basis
// (viewRight, viewUp, viewFwd) ist orthonormal, die
// Mittelpunkt-Distanz in 3D ist also hoechstens
// sqrt(207,5^2 + 157,3^2 + 190^2) = 322,4 m; jede Achse dx, dy
// liegt damit unter 322,4 m (Fuer vz < 0 fallen die Schranken,
// das Maximum liegt bei vz = 190). Die Abfrage nutzt
// BX_FAR_R = 210 m (= 142 + 48 + 20 m Sicherheit) und besucht
// jede Zelle, deren AABB das Quadrat
// [camX-210, camX+210] x [camY-210, camY+210] schneidet. Eine
// Box, deren Mittelpunkt eine Achse hoeher als 210 + 128 = 338 m
// von der Kamera liegt, kann nicht sichtbar sein (338 > 324
// inkl. Gleitkomma-Spielraum); der Rest der Puffer deckt die
// kleinen Laufzeit-Bewegungen statischer Boxen innerhalb der
// Hallen (Tuerblaetter am Scharnier, Roulette-Props) ab, deren
// Sichtweite ohnehin unter 80 m liegt. secSt und hidden werden
// vom Renderer wie bisher je besuchter Box geprueft; sie koennen
// die sichtbare Menge nur verkleinern, nie vergroessern.
//
// Fallback: Ist ready == 0 (z. B. nStatic ausserhalb des
// Gueltigkeitsbereichs), laeuft im Renderer 1:1 die alte lineare
// Schleife. Kein Heap, kein STL, reines C++98 (ee-g++ 3.2.3).
//
// Speicher (BSS, fest): sortedIdx und largeIdx je
// BX_MAX_BOXES * 2 Byte = je 48 KiB, cellStart/cellCount je
// 512 Byte, 4 Zaehler = 16 Byte, plus das Bau-Hilfsfeld cursor
// (512 Byte): zusammen 97,5 KiB < 160 KiB.
//
// Host-Vertrag: Die Build-Funktion liest je Box drei Werte ueber
// den Gain-Rueckruf (BX_GAIN_X = Mittelpunkt x, BX_GAIN_Y =
// Mittelpunkt y, BX_GAIN_RAD = Kugelradius). Der Adapter in
// main_ps2.cpp liefert cen[0], cen[1] und rad aus cpuBoxes[].
#ifndef GTA_PS2_BOX_SPATIAL_TURBO_H
#define GTA_PS2_BOX_SPATIAL_TURBO_H

#ifndef BX_MAX_BOXES
#define BX_MAX_BOXES 24576
#endif
#define BX_COLS 16
#define BX_ROWS 16
#define BX_CELLS (BX_COLS * BX_ROWS)
#define BX_CELL_SIZE 128.0f
#define BX_WORLD_HALF 1024.0f
#define BX_LARGE_RAD 48.0f
#define BX_MAX_CULL 142.0f
#define BX_FAR_R 210.0f

#define BX_GAIN_X 0
#define BX_GAIN_Y 1
#define BX_GAIN_RAD 2

typedef float (*BxGainF)(void *ctx, int idx, int field);

struct BxState {
    unsigned short sortedIdx[BX_MAX_BOXES];
    unsigned short largeIdx[BX_MAX_BOXES];
    unsigned short cellStart[BX_CELLS];
    unsigned short cellCount[BX_CELLS];
    int numGrid;
    int numLarge;
    int numStatic;
    int ready;
};

// Achsen-Zellkoordinate zu einer Weltposition (Floor, darf
// ausserhalb 0..15 liegen; Aufrufer klemmen).
static inline int bxAxisCell(float v) {
    float t = (v + BX_WORLD_HALF) / BX_CELL_SIZE;
    int g = (int)t;
    if ((float)g > t) g--;
    return g;
}

// Gehoert die Box in die largeList? (rad > 48, Mittelpunkt
// ausserhalb des Rasters oder NaN -> immer besuchen).
static inline int bxBoxLarge(float x, float y, float rad) {
    if (x != x || y != y || rad != rad) return 1;
    if (rad > BX_LARGE_RAD || rad < 0.0f) return 1;
    if (x < -BX_WORLD_HALF || x > BX_WORLD_HALF) return 1;
    if (y < -BX_WORLD_HALF || y > BX_WORLD_HALF) return 1;
    return 0;
}

// Zellindex 0..255 (Zeile * 16 + Spalte) oder -1, wenn der
// Mittelpunkt ausserhalb [-1024..+1024]^2 liegt.
static inline int bxCellIndex(float x, float y) {
    int gx, gy;
    if (bxBoxLarge(x, y, 0.0f)) return -1;
    gx = bxAxisCell(x);
    gy = bxAxisCell(y);
    if (gx < 0) gx = 0;
    if (gx > BX_COLS - 1) gx = BX_COLS - 1;
    if (gy < 0) gy = 0;
    if (gy > BX_ROWS - 1) gy = BX_ROWS - 1;
    return gy * BX_COLS + gx;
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
    }
}

// Einmaliger Aufbau ueber die statischen Boxen 0 .. nStatic-1.
// Rueckgabe 1 = Index bereit, 0 = Fallback (Renderer linear).
static inline int bxBuild(BxState *st, int nStatic, BxGainF gain,
                          void *ctx) {
    static unsigned short cursor[BX_CELLS];
    int i, cell, sum;
    if (!st) return 0;
    bxReset(st);
    if (!gain || nStatic <= 0 || nStatic > BX_MAX_BOXES) return 0;
    st->numStatic = nStatic;
    for (i = 0; i < nStatic; i++) {
        float x = gain(ctx, i, BX_GAIN_X);
        float y = gain(ctx, i, BX_GAIN_Y);
        float rad = gain(ctx, i, BX_GAIN_RAD);
        cell = bxCellIndex(x, y);
        if (cell < 0 || bxBoxLarge(x, y, rad)) {
            st->largeIdx[st->numLarge] = (unsigned short)i;
            st->numLarge++;
        } else {
            st->cellCount[cell]++;
        }
    }
    sum = 0;
    for (i = 0; i < BX_CELLS; i++) {
        st->cellStart[i] = (unsigned short)sum;
        cursor[i] = (unsigned short)sum;
        sum += st->cellCount[i];
    }
    st->numGrid = sum;
    for (i = 0; i < nStatic; i++) {
        float x = gain(ctx, i, BX_GAIN_X);
        float y = gain(ctx, i, BX_GAIN_Y);
        float rad = gain(ctx, i, BX_GAIN_RAD);
        cell = bxCellIndex(x, y);
        if (cell < 0 || bxBoxLarge(x, y, rad)) continue;
        st->sortedIdx[cursor[cell]] = (unsigned short)i;
        cursor[cell]++;
    }
    if (st->numGrid + st->numLarge != nStatic) {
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

// Zahl der besuchten statischen Boxen fuer eine Kamera
// (Zellen in der Abfrage + largeList), -1 ohne Index.
static inline int bxVisitedCount(const BxState *st, float camX,
                                 float camY) {
    int gx0, gx1, gy0, gy1, gx, gy, total;
    if (!st || !st->ready) return -1;
    bxQueryRange(st, camX, camY, &gx0, &gx1, &gy0, &gy1);
    total = st->numLarge;
    for (gy = gy0; gy <= gy1; gy++) {
        for (gx = gx0; gx <= gx1; gx++) {
            total += st->cellCount[gy * BX_COLS + gx];
        }
    }
    return total;
}

// Box-Index des visitIdx-ten Besuchs fuer eine Kamera
// (Zellenzeilen aufsteigend, danach largeList), -1 ausserhalb.
static inline int bxVisitedAt(const BxState *st, float camX,
                              float camY, int visitIdx) {
    int gx0, gx1, gy0, gy1, gx, gy, k, begin, end;
    if (!st || !st->ready || visitIdx < 0) return -1;
    bxQueryRange(st, camX, camY, &gx0, &gx1, &gy0, &gy1);
    for (gy = gy0; gy <= gy1; gy++) {
        for (gx = gx0; gx <= gx1; gx++) {
            int cell = gy * BX_COLS + gx;
            begin = st->cellStart[cell];
            end = begin + st->cellCount[cell];
            for (k = begin; k < end; k++) {
                if (visitIdx == 0) return st->sortedIdx[k];
                visitIdx--;
            }
        }
    }
    if (visitIdx < st->numLarge) return st->largeIdx[visitIdx];
    return -1;
}

#endif
