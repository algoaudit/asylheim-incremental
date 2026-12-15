// gta_pause_layout.h -- pixelgenaues Pause-Layout-Raster (640x448).
// Eigenstaendig, C++98, kein Heap, kein STL. Nur lesen des alten Panels
// in main_ps2.cpp (drawPauseMenu/pauseOpen-Block): dort Panel
// x=85..555, y=6..442, Text x+16, Zeilenabstand 12..24 px, die letzte
// "Zeit ..." Zeile stiess unten an den Rahmen. Dieses Raster legt alles
// in den sicheren PS2-Overscan-Bereich x=36..604, y=28..420 und haelt
// jeden Strukturabstand bei >= 8 px, das Inhalts-Padding bei 12 px.
// Alle Boxen sind halboffen: [x0,x1) x [y0,y1), Breite = x1-x0.
// Schrift-Nennmass: 8 px Zeichenbreite, 8 px Zeilenhoehe (Inhalt/Fuss);
// Kopfzeile 16 px. Bei 8 px passen 62 Zeichen in die Inhaltsbreite:
// Text-X ab 60, Maxbreite 62*8=496 px, Inhalt endet bei 580.
//
// Vertikal (alle Angaben y, halboffen):
//   Rahmen   36..412 (8 px zum Safe-Rand 28..420)
//   Kopf     44..68   (8 px Rahmen-Padding oben)
//   Tab-Leiste 76..100 (8 px Abstand)
//   Inhalt   108..364 (8 px Abstand, 12 px Innen-Padding oben/unten)
//   Fuss     372..404 (8 px Abstand, 8 px Rahmen-Padding unten)
// Zeilen: erste Zeile y=120, Abstand 16, Hoehe 8, 15 Zeilen,
// letzte Zeile 344..352, unten 12 px Ruhe bis zum Inhalt-Ende.
#ifndef ASYLHEIM_GTA_PAUSE_LAYOUT_H
#define ASYLHEIM_GTA_PAUSE_LAYOUT_H

enum {
    PAUSE_LAYOUT_SCREEN_W = 640,
    PAUSE_LAYOUT_SCREEN_H = 448,
    PAUSE_LAYOUT_SAFE_X0 = 36,
    PAUSE_LAYOUT_SAFE_Y0 = 28,
    PAUSE_LAYOUT_SAFE_X1 = 604,
    PAUSE_LAYOUT_SAFE_Y1 = 420,
    PAUSE_LAYOUT_FRAME_X0 = 44,
    PAUSE_LAYOUT_FRAME_Y0 = 36,
    PAUSE_LAYOUT_FRAME_X1 = 596,
    PAUSE_LAYOUT_FRAME_Y1 = 412,
    PAUSE_LAYOUT_INNER_X0 = 60,
    PAUSE_LAYOUT_INNER_X1 = 580,
    PAUSE_LAYOUT_HEADER_Y0 = 44,
    PAUSE_LAYOUT_HEADER_Y1 = 68,
    PAUSE_LAYOUT_TABBAR_Y0 = 76,
    PAUSE_LAYOUT_TABBAR_Y1 = 100,
    PAUSE_LAYOUT_CONTENT_Y0 = 108,
    PAUSE_LAYOUT_CONTENT_Y1 = 364,
    PAUSE_LAYOUT_FOOTER_Y0 = 372,
    PAUSE_LAYOUT_FOOTER_Y1 = 404,
    PAUSE_LAYOUT_GAP = 8,
    PAUSE_LAYOUT_CONTENT_PAD = 12,
    PAUSE_LAYOUT_ROW_H = 8,
    PAUSE_LAYOUT_ROW_PITCH = 16,
    PAUSE_LAYOUT_MAX_ROWS = 15,
    PAUSE_LAYOUT_CHAR_W = 8,
    PAUSE_LAYOUT_MAX_CHARS = 62,
    PAUSE_LAYOUT_TAB_COUNT = 3,
    PAUSE_LAYOUT_BAR_H = 6,
    PAUSE_LAYOUT_FOOTER_LINE_H = 8,
    PAUSE_LAYOUT_FOOTER_LINE_PITCH = 16
};

struct PauseLayoutBox {
    int x0;
    int y0;
    int x1;
    int y1;
};

static const PauseLayoutBox kPauseSafeBox =
    {PAUSE_LAYOUT_SAFE_X0, PAUSE_LAYOUT_SAFE_Y0,
     PAUSE_LAYOUT_SAFE_X1, PAUSE_LAYOUT_SAFE_Y1};
static const PauseLayoutBox kPauseFrameBox =
    {PAUSE_LAYOUT_FRAME_X0, PAUSE_LAYOUT_FRAME_Y0,
     PAUSE_LAYOUT_FRAME_X1, PAUSE_LAYOUT_FRAME_Y1};
static const PauseLayoutBox kPauseHeaderBox =
    {PAUSE_LAYOUT_INNER_X0, PAUSE_LAYOUT_HEADER_Y0,
     PAUSE_LAYOUT_INNER_X1, PAUSE_LAYOUT_HEADER_Y1};
static const PauseLayoutBox kPauseTabBarBox =
    {PAUSE_LAYOUT_INNER_X0, PAUSE_LAYOUT_TABBAR_Y0,
     PAUSE_LAYOUT_INNER_X1, PAUSE_LAYOUT_TABBAR_Y1};
static const PauseLayoutBox kPauseTab0Box =
    {PAUSE_LAYOUT_INNER_X0, PAUSE_LAYOUT_TABBAR_Y0, 228,
     PAUSE_LAYOUT_TABBAR_Y1};
static const PauseLayoutBox kPauseTab1Box =
    {236, PAUSE_LAYOUT_TABBAR_Y0, 404, PAUSE_LAYOUT_TABBAR_Y1};
static const PauseLayoutBox kPauseTab2Box =
    {412, PAUSE_LAYOUT_TABBAR_Y0, PAUSE_LAYOUT_INNER_X1,
     PAUSE_LAYOUT_TABBAR_Y1};
static const PauseLayoutBox kPauseContentBox =
    {PAUSE_LAYOUT_INNER_X0, PAUSE_LAYOUT_CONTENT_Y0,
     PAUSE_LAYOUT_INNER_X1, PAUSE_LAYOUT_CONTENT_Y1};
static const PauseLayoutBox kPauseFooterBox =
    {PAUSE_LAYOUT_INNER_X0, PAUSE_LAYOUT_FOOTER_Y0,
     PAUSE_LAYOUT_INNER_X1, PAUSE_LAYOUT_FOOTER_Y1};
static const PauseLayoutBox kPauseFooterLine0Box =
    {68, 374, 572, 382};
static const PauseLayoutBox kPauseFooterLine1Box =
    {68, 390, 572, 398};
// Balken-Spalten ueber dem ganzen Zeilenbereich (120..352), mit je
// 8 px Abstand: Beschriftung 60..172, Spur 180..492, Wert 500..580.
static const PauseLayoutBox kPauseBarLabelBox =
    {PAUSE_LAYOUT_INNER_X0, 120, 172, 352};
static const PauseLayoutBox kPauseBarTrackBox =
    {180, 120, 492, 352};
static const PauseLayoutBox kPauseBarValueBox =
    {500, 120, PAUSE_LAYOUT_INNER_X1, 352};

static int pauseLayoutBoxW(const PauseLayoutBox *b) {
    return b ? (b->x1 - b->x0) : 0;
}
static int pauseLayoutBoxH(const PauseLayoutBox *b) {
    return b ? (b->y1 - b->y0) : 0;
}
static int pauseLayoutBoxInside(const PauseLayoutBox *inner,
                                const PauseLayoutBox *outer) {
    if (!inner || !outer) return 0;
    return inner->x0 >= outer->x0 && inner->y0 >= outer->y0 &&
           inner->x1 <= outer->x1 && inner->y1 <= outer->y1;
}
static int pauseLayoutBoxesOverlap(const PauseLayoutBox *a,
                                   const PauseLayoutBox *b) {
    if (!a || !b) return 0;
    return a->x0 < b->x1 && b->x0 < a->x1 &&
           a->y0 < b->y1 && b->y0 < a->y1;
}
static int pauseLayoutTextLen(const char *s) {
    int n = 0;
    if (!s) return 0;
    while (s[n] != '\0') n++;
    return n;
}
static int pauseLayoutRowY(int rowIndex) {
    if (rowIndex < 0 || rowIndex >= PAUSE_LAYOUT_MAX_ROWS) return -1;
    return PAUSE_LAYOUT_CONTENT_Y0 + PAUSE_LAYOUT_CONTENT_PAD +
           rowIndex * PAUSE_LAYOUT_ROW_PITCH;
}
static int pauseLayoutFits(int y, int lineH) {
    int top = PAUSE_LAYOUT_CONTENT_Y0 + PAUSE_LAYOUT_CONTENT_PAD;
    int bottom = top + (PAUSE_LAYOUT_MAX_ROWS - 1) *
               PAUSE_LAYOUT_ROW_PITCH + PAUSE_LAYOUT_ROW_H;
    if (y < top || lineH <= 0) return 0;
    return (y + lineH <= bottom) ? 1 : 0;
}
static PauseLayoutBox pauseLayoutRowBox(int rowIndex) {
    PauseLayoutBox b;
    int y = pauseLayoutRowY(rowIndex);
    b.x0 = PAUSE_LAYOUT_INNER_X0;
    b.y0 = y;
    b.x1 = PAUSE_LAYOUT_INNER_X1;
    b.y1 = (y < 0) ? y : (y + PAUSE_LAYOUT_ROW_H);
    return b;
}
static PauseLayoutBox pauseLayoutBarTrackBox(int rowIndex) {
    PauseLayoutBox b;
    int y = pauseLayoutRowY(rowIndex);
    b.x0 = kPauseBarTrackBox.x0;
    b.y0 = (y < 0) ? y : (y + 1);
    b.x1 = kPauseBarTrackBox.x1;
    b.y1 = (y < 0) ? y : (y + 1 + PAUSE_LAYOUT_BAR_H);
    return b;
}
static const PauseLayoutBox *pauseLayoutTabBox(int tab) {
    if (tab == 0) return &kPauseTab0Box;
    if (tab == 1) return &kPauseTab1Box;
    if (tab == 2) return &kPauseTab2Box;
    return 0;
}
static const char *pauseLayoutTabLabel(int tab) {
    if (tab == 0) return "UEBERSICHT";
    if (tab == 1) return "BEDARF & WELT";
    if (tab == 2) return "STATISTIK & HILFE";
    return "";
}
static const char *pauseLayoutFooterLine(int line) {
    if (line == 0) return "SELECT: WELTKARTE | R3: STEUERUNG";
    if (line == 1) return "KREUZ: SPEICHERN | START: WEITER";
    return "";
}

// --- Formatter: nie Abschneiden. Rueckgabe ist die Zeilenlaenge oder
// -1 (Nullzeiger, Puffer zu klein, oder mehr als 62 Zeichen). Bei -1
// steht im Puffer nur die leere Zeichenkette.
static int pauseLayoutAppend(char *buf, int cap, int len, const char *s) {
    int i = 0;
    if (!buf || cap <= 0) return -1;
    if (len < 0 || len >= cap) len = 0;
    if (!s) s = "";
    while (s[i] != '\0') {
        if (len + 1 >= cap) { buf[0] = '\0'; return -1; }
        buf[len] = s[i];
        len++;
        i++;
    }
    buf[len] = '\0';
    return len;
}
static int pauseLayoutAppendInt(char *buf, int cap, int len, int value) {
    char tmp[12];
    int n = 0;
    unsigned int v = 0;
    int neg = 0;
    if (!buf || cap <= 0) return -1;
    if (value < 0) { neg = 1; v = (unsigned int)(-(value + 1)) + 1u; }
    else v = (unsigned int)value;
    if (v == 0u) tmp[n++] = '0';
    while (v > 0u) {
        tmp[n] = (char)('0' + (int)(v % 10u));
        n++;
        v /= 10u;
    }
    if (neg) {
        if (len + 1 >= cap) { buf[0] = '\0'; return -1; }
        buf[len] = '-';
        len++;
    }
    while (n > 0) {
        n--;
        if (len + 1 >= cap) { buf[0] = '\0'; return -1; }
        buf[len] = tmp[n];
        len++;
    }
    buf[len] = '\0';
    return len;
}
static int pauseLayoutFinishLine(char *buf, int cap, int len) {
    if (!buf || cap <= 0) return -1;
    if (len < 0 || len > PAUSE_LAYOUT_MAX_CHARS || len >= cap) {
        buf[0] = '\0';
        return -1;
    }
    buf[len] = '\0';
    return len;
}
static int pauseLayoutCopyLine(char *buf, int cap, const char *src) {
    int len = 0;
    if (!buf || cap <= 0 || !src) {
        if (buf && cap > 0) buf[0] = '\0';
        return -1;
    }
    buf[0] = '\0';
    len = pauseLayoutAppend(buf, cap, len, src);
    return pauseLayoutFinishLine(buf, cap, len);
}
static int pauseLayoutFormatKV(char *buf, int cap, const char *label,
                               int value, const char *suffix) {
    int len = 0;
    if (!buf || cap <= 0 || !label) {
        if (buf && cap > 0) buf[0] = '\0';
        return -1;
    }
    buf[0] = '\0';
    if (label[0] != '\0') {
        len = pauseLayoutAppend(buf, cap, len, label);
        if (len < 0) return -1;
        len = pauseLayoutAppend(buf, cap, len, " ");
        if (len < 0) return -1;
    }
    len = pauseLayoutAppendInt(buf, cap, len, value);
    if (len < 0) return -1;
    if (suffix && suffix[0] != '\0') {
        len = pauseLayoutAppend(buf, cap, len, " ");
        if (len < 0) return -1;
        len = pauseLayoutAppend(buf, cap, len, suffix);
        if (len < 0) return -1;
    }
    return pauseLayoutFinishLine(buf, cap, len);
}
static int pauseLayoutFormatTime(char *buf, int cap, int totalSeconds) {
    int len = 0;
    int mins = 0;
    int secs = 0;
    if (!buf || cap <= 0) return -1;
    if (totalSeconds < 0) totalSeconds = 0;
    mins = totalSeconds / 60;
    secs = totalSeconds % 60;
    buf[0] = '\0';
    len = pauseLayoutAppend(buf, cap, len, "Zeit ");
    if (len < 0) return -1;
    len = pauseLayoutAppendInt(buf, cap, len, mins);
    if (len < 0) return -1;
    len = pauseLayoutAppend(buf, cap, len, ":");
    if (len < 0) return -1;
    if (secs < 10) {
        len = pauseLayoutAppend(buf, cap, len, "0");
        if (len < 0) return -1;
    }
    len = pauseLayoutAppendInt(buf, cap, len, secs);
    if (len < 0) return -1;
    return pauseLayoutFinishLine(buf, cap, len);
}
static int pauseLayoutFormatTitle(char *buf, int cap, int tab) {
    int len = 0;
    if (!buf || cap <= 0) return -1;
    buf[0] = '\0';
    len = pauseLayoutAppend(buf, cap, len, "PAUSE - ");
    if (len < 0) return -1;
    len = pauseLayoutAppend(buf, cap, len, pauseLayoutTabLabel(tab));
    if (len < 0) return -1;
    return pauseLayoutFinishLine(buf, cap, len);
}
static int pauseLayoutTextFits(const char *text) {
    int n = pauseLayoutTextLen(text);
    if (!text) return 0;
    return (n <= PAUSE_LAYOUT_MAX_CHARS) ? 1 : 0;
}

// Beispieizeilen je Tab und Zeile (Wirt ersetzt sie durch echte Werte).
// Balken-Zeilen tragen nur den Namen; die Prozentwerte liefert
// pauseLayoutExampleBarValue. Jede Zeile bleibt <= 62 Zeichen.
static const char *pauseLayoutExampleLine(int tab, int row) {
    if (tab == 0) {
        if (row == 0) return "Rang BRUDER . Punkte 1250";
        if (row == 1) return "Umsatz 5000 EUR . Geld 800 . Ruf 70";
        if (row == 2) return "Bewohner 12 . Betreuer 3 . Woche 2";
        if (row == 3) return "Essence 3.8* . Landkreis-Bewertung";
        if (row == 4) return "BEDARF (PYRAMIDE) . Schnitt 68";
        if (row == 5) return "Ruhe";
        if (row == 6) return "Essen";
        if (row == 7) return "Sauberkeit";
        if (row == 8) return "Arbeit";
        if (row == 9) return "Musik";
        if (row == 10) return "Kontakt";
        if (row == 11) return "Anerkennung";
        if (row == 12) return "Missionen 4/10 . Erledigt: Aufnahme";
        if (row == 13) return "Personal K1 P0 S1 A2 . +120 EUR/m";
        if (row == 14) return "Zeit 0:00 . Wohlstand 250 . Haus Lv1";
    }
    if (tab == 1) {
        if (row == 0) return "BEDARF (PYRAMIDE) . Schnitt 68";
        if (row == 1) return "Ruhe";
        if (row == 2) return "Essen";
        if (row == 3) return "Sauberkeit";
        if (row == 4) return "Arbeit";
        if (row == 5) return "Musik";
        if (row == 6) return "Kontakt";
        if (row == 7) return "Anerkennung";
        if (row == 8) return "WELT: Bramsche-Hesepe . Halle Nord";
        if (row == 9) return "SELECT: Weltkarte . R1: Tab weiter";
        if (row == 10) return "Bulli: Tank 80% . Fracht 2/6";
        if (row == 11) return "Ausbau Heimat 2/4 . +90 EUR/M";
        if (row == 12) return "Wohlstand 250 . Landkreis-Bonus";
        if (row == 13) return "Ziel: Bank . 120 m Nordost";
        if (row == 14) return "Zeit 0:00 . Woche 2 . Tag 3";
    }
    if (tab == 2) {
        if (row == 0) return "STATISTIK . Spielzeit 1:24 Std.";
        if (row == 1) return "Umsatz gesamt 12500 EUR . Geld 800";
        if (row == 2) return "Missionen 4/10 . Meilensteine 3/10";
        if (row == 3) return "Schwierigkeitsgrad: Normal";
        if (row == 4) return "Essence 3.8* . Bewertungen 2";
        if (row == 5) return "4.0* Alles sauber . (T+01:05)";
        if (row == 6) return "3.0* Essen kalt . (T+00:42)";
        if (row == 7) return "STEUERUNG";
        if (row == 8) return "Kreuz=Aktion . Kreis=Papiere";
        if (row == 9) return "Viereck=Liefern . Dreieck=Upg/Bulli";
        if (row == 10) return "L1/R1=Tab . START=Weiter . Kreis=Zurueck";
        if (row == 11) return "R3: Steuerungshilfe . SELECT: Karte";
        if (row == 12) return "Hilfe: Ziele im HUD-Pfeil folgen";
        if (row == 13) return "Speichern: KREUZ im Pause-Menue";
        if (row == 14) return "Zeit 0:00 . Viel Erfolg, Chef!";
    }
    return "";
}
static int pauseLayoutRowIsBar(int tab, int row) {
    if (tab == 0 && row >= 5 && row <= 11) return 1;
    if (tab == 1 && row >= 1 && row <= 7) return 1;
    return 0;
}
static int pauseLayoutExampleBarValue(int tab, int row) {
    static const int vals[7] = {72, 66, 80, 58, 64, 61, 70};
    int idx = -1;
    if (tab == 0 && row >= 5 && row <= 11) idx = row - 5;
    if (tab == 1 && row >= 1 && row <= 7) idx = row - 1;
    if (idx < 0 || idx >= 7) return -1;
    return vals[idx];
}
static int pauseLayoutClampPct(int pct) {
    if (pct < 0) return 0;
    if (pct > 100) return 100;
    return pct;
}

// --- Zeichen-Rueckrufe des Wirtes (main_ps2.cpp verdrahtet emitScreen-
// Quad/drawUiText). scale100: 100 = Skala 1.0.
typedef void (*PauseLayoutQuadFn)(void *user, int x0, int y0, int x1,
                                  int y1, int r, int g, int b, int a);
typedef void (*PauseLayoutTextFn)(void *user, int x, int y,
                                  const char *text, int r, int g, int b,
                                  int scale100);
struct PauseLayoutDraw {
    PauseLayoutQuadFn quad;
    PauseLayoutTextFn text;
    void *user;
};
static void pauseLayoutQuad(const PauseLayoutDraw *d, const PauseLayoutBox *b,
                            int r, int g, int bl, int a) {
    if (!d || !d->quad || !b) return;
    if (b->x1 <= b->x0 || b->y1 <= b->y0) return;
    d->quad(d->user, b->x0, b->y0, b->x1, b->y1, r, g, bl, a);
}
static void pauseLayoutBorder(const PauseLayoutDraw *d,
                              const PauseLayoutBox *b, int r, int g, int bl,
                              int a) {
    PauseLayoutBox t;
    PauseLayoutBox bo;
    PauseLayoutBox l;
    PauseLayoutBox ri;
    if (!d || !b) return;
    t.x0 = b->x0; t.y0 = b->y0; t.x1 = b->x1; t.y1 = b->y0 + 2;
    bo.x0 = b->x0; bo.y0 = b->y1 - 2; bo.x1 = b->x1; bo.y1 = b->y1;
    l.x0 = b->x0; l.y0 = b->y0; l.x1 = b->x0 + 2; l.y1 = b->y1;
    ri.x0 = b->x1 - 2; ri.y0 = b->y0; ri.x1 = b->x1; ri.y1 = b->y1;
    pauseLayoutQuad(d, &t, r, g, bl, a);
    pauseLayoutQuad(d, &bo, r, g, bl, a);
    pauseLayoutQuad(d, &l, r, g, bl, a);
    pauseLayoutQuad(d, &ri, r, g, bl, a);
}
static void pauseLayoutText(const PauseLayoutDraw *d, int x, int y,
                            const char *text, int r, int g, int b,
                            int scale100) {
    if (!d || !d->text || !text) return;
    d->text(d->user, x, y, text, r, g, b, scale100);
}
static int pauseRenderBarRow(const PauseLayoutDraw *d, int rowIndex,
                             const char *label, int pct) {
    int y = pauseLayoutRowY(rowIndex);
    PauseLayoutBox track;
    PauseLayoutBox fill;
    char val[24];
    int p = pauseLayoutClampPct(pct);
    int w = 0;
    if (!d || !d->quad || !d->text || y < 0 || !label) return 0;
    if (!pauseLayoutFits(y, PAUSE_LAYOUT_ROW_H)) return 0;
    track = pauseLayoutBarTrackBox(rowIndex);
    pauseLayoutText(d, kPauseBarLabelBox.x0, y, label, 200, 220, 255, 75);
    pauseLayoutQuad(d, &track, 40, 50, 66, 180);
    w = (pauseLayoutBoxW(&track) * p) / 100;
    if (w > 0) {
        fill.x0 = track.x0; fill.y0 = track.y0;
        fill.x1 = track.x0 + w; fill.y1 = track.y1;
        if (p < 35) pauseLayoutQuad(d, &fill, 255, 90, 70, 255);
        else if (p < 55) pauseLayoutQuad(d, &fill, 255, 190, 120, 255);
        else pauseLayoutQuad(d, &fill, 90, 220, 120, 255);
    }
    val[0] = '\0';
    if (pauseLayoutFormatKV(val, (int)sizeof(val), "", p, "/100") >= 0) {
        pauseLayoutText(d, kPauseBarValueBox.x0, y, val, 200, 220, 255, 75);
    }
    return 1;
}
static int pauseRenderFrame(const PauseLayoutDraw *d, int activeTab) {
    char title[64];
    int tab = 0;
    int i = 0;
    if (!d || !d->quad || !d->text) return 0;
    if (activeTab >= 0 && activeTab < PAUSE_LAYOUT_TAB_COUNT) tab = activeTab;
    pauseLayoutQuad(d, &kPauseFrameBox, 16, 18, 24, 205);
    pauseLayoutBorder(d, &kPauseFrameBox, 255, 210, 90, 255);
    pauseLayoutQuad(d, &kPauseContentBox, 24, 26, 34, 220);
    pauseLayoutQuad(d, &kPauseFooterBox, 20, 22, 30, 230);
    pauseLayoutQuad(d, &kPauseTabBarBox, 28, 30, 40, 220);
    for (i = 0; i < PAUSE_LAYOUT_TAB_COUNT; i++) {
        const PauseLayoutBox *tb = pauseLayoutTabBox(i);
        const char *label = pauseLayoutTabLabel(i);
        int tx = 0;
        if (!tb) continue;
        if (i == tab) pauseLayoutQuad(d, tb, 255, 210, 90, 255);
        else pauseLayoutQuad(d, tb, 52, 56, 72, 255);
        tx = tb->x0 + (pauseLayoutBoxW(tb) -
                       pauseLayoutTextLen(label) * PAUSE_LAYOUT_CHAR_W) / 2;
        if (i == tab) pauseLayoutText(d, tx, tb->y0 + 7, label, 24, 22, 16, 100);
        else pauseLayoutText(d, tx, tb->y0 + 7, label, 200, 200, 200, 100);
    }
    title[0] = '\0';
    if (pauseLayoutFormatTitle(title, (int)sizeof(title), tab) >= 0) {
        pauseLayoutText(d, kPauseHeaderBox.x0 + 8, kPauseHeaderBox.y0 + 4,
                        title, 255, 210, 90, 135);
    }
    pauseLayoutText(d, kPauseHeaderBox.x1 - 8 - 5 * PAUSE_LAYOUT_CHAR_W,
                    kPauseHeaderBox.y0 + 7, "L1/R1", 170, 230, 255, 100);
    pauseLayoutText(d, kPauseFooterLine0Box.x0, kPauseFooterLine0Box.y0,
                    pauseLayoutFooterLine(0), 170, 230, 255, 100);
    pauseLayoutText(d, kPauseFooterLine1Box.x0, kPauseFooterLine1Box.y0,
                    pauseLayoutFooterLine(1), 170, 230, 190, 100);
    return 1;
}

#endif
