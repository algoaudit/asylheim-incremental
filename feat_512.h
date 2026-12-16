// feat_512.h - Menue/HUD-Ordnung (Paket 512, Spur H, Basis V21).
// Neue Logik als eigenes Modul mit wenigen Ankern in pV21_main.cpp:
//   1) Meldungswarteschlange (FIFO, Tiefe 4) statt Ueberschreiben:
//      showMsg() ohne Modal reiht ein, wenn schon eine Karte laeuft;
//      Ablaeufe werden nacheinander gezeigt, nie uebereinander.
//   2) Textumbruch mit Ellipse fuer die Meldungskarte: lange Zeilen
//      brechen am Wort um oder werden sauber gekuerzt; die Zeichnung
//      im Hauptcode sichert die Endbreite mit Fit ab (kein Ueberlauf).
//   3) Feste HUD-Zonen auf 640x448 (PAL-Rand 16): Meldungskarte links
//      oben (16/16/372 breit, endet x=388), Geldkapsel rechts ab
//      x=444, Fahndungsleiste darunter (y=104), Comic-Kasten rechts
//      unten (y=160). Toast/Banner oben mittig verdrängen die Kapsel
//      fuer ihre Anzeigezeit (Anker in drawHud), Radio-Banner und
//      Dirty-Leiste/Fahndung sind gegeneinander verriegelt.
//   4) Hauptmenue-Grundverlauf in 128 feinen Stufen (a 5 px, Alpha-
//      schritt <= 2) statt 20 Baender a 18 px: keine Streifen mehr.
// Reine Logik zuerst (ohne GS, mit H512_PURE_ONLY host-testbar),
// Zeichnung danach ueber Vorwaertsdeklarationen der Hauptschicht.
#ifndef FEAT_512_H
#define FEAT_512_H
#include <string.h>
#include <stdio.h> // printf der 512q-Zeilen (Schlange, dito Hauptschicht)

// ---- HUD-Zonen (640x448, PAL-Rand 16: x 16..624, y 16..432) --------------
static const float kH512MsgX = 16.0f;
static const float kH512MsgY = 16.0f;
static const float kH512MsgW = 372.0f;    // endet x=388; Kapsel ab x=444
static const float kH512WantY = 104.0f;   // Kapsel 16..100 + 4 px Rand
static const float kH512Comic1X = 452.0f; // unter der Dirty-Leiste
static const float kH512Comic1Y = 160.0f; // Dirty 134..154, +6 px Rand
static const float kH512Comic1W = 170.0f;
static const float kH512Comic1H = 95.0f;

// ---- Meldungskandidat und Warteschlange ----------------------------------
#define H512_QCAP 4
#define H512_QLINES 4
struct H512Msg {
    char lines[H512_QLINES][44];
    int count;
    int r, g, b;
    float ttl;   // Anzeigedauer in Sekunden (Spielzeit)
    float born;  // gameClock beim Angebot (Frischhalte-Pruefung)
};
static H512Msg h512Queue[H512_QCAP];
static int h512QHead = 0;   // aeltestes Element
static int h512QCount = 0;  // belegte Plaetze
static float h512LastOfferT = -100.0f;
static char h512LastOfferKey[48] = "";

// UTF-8-Ende sauber machen: keine halbe Mehrbyte-Zeichenkette stehen lassen.
static void h512TrimUtf8End512(char *s, int n) {
    while (n > 0) {
        unsigned char c = (unsigned char)s[n - 1];
        if ((c & 0x80) == 0) break;          // ASCII: ok
        if ((c & 0xc0) == 0x80) { n--; continue; } // loses Fortsetzungsbyte: weg
        n--; break;                          // Fuehrungsbyte am Ende: weg
    }
    s[n] = 0;
}
// Zeile in ein 44er-Feld kopieren (max. 43 Bytes, wie msgLines im Hauptcode).
static void h512CopyLine512(char *dst, const char *src) {
    int n = 0;
    if (src) {
        while (src[n] && n < 43) { dst[n] = src[n]; n++; }
    }
    dst[n] = 0;
    h512TrimUtf8End512(dst, n);
}
// Kandidat aus den showMsg-Zeilen bauen (leere Zeilen fallen weg, wie bisher).
// ttl <= 0 wird 3 s (wie der alte Warteplatz); Ausfuehrung prueft der Aufrufer.
static void h512Build512(H512Msg *m, const char *l1, const char *l2,
                         const char *l3, const char *l4,
                         int r, int g, int b, float ttl, float now) {
    const char *src[H512_QLINES];
    int i;
    src[0] = l1; src[1] = l2; src[2] = l3; src[3] = l4;
    m->count = 0; m->r = r; m->g = g; m->b = b;
    m->ttl = ttl > 0.0f ? ttl : 3.0f;
    m->born = now;
    for (i = 0; i < H512_QLINES; i++) {
        if (!src[i] || !src[i][0]) continue;
        if (m->count >= H512_QLINES) break;
        h512CopyLine512(m->lines[m->count], src[i]);
        if (m->lines[m->count][0]) m->count++;
    }
}
static bool h512Same512(const H512Msg *a, const H512Msg *b) {
    int i;
    if (!a || !b || a->count != b->count) return false;
    if (a->r != b->r || a->g != b->g || a->b != b->b) return false;
    for (i = 0; i < a->count; i++)
        if (strcmp(a->lines[i], b->lines[i]) != 0) return false;
    return true;
}
// Einreihen (FIFO). Doppelte Angebote innerhalb 1 s und gleiche
// Nachbarn am Schlange-Ende werden verworfen. Bei voller Schlange
// faellt das aelteste Element heraus (die neueste Info gewinnt).
static void h512Push512(const H512Msg *m) {
    char key[48];
    int kn = 0, i;
    H512Msg copy;
    if (!m || m->count <= 0) return;
    copy = *m;
    if (copy.ttl < 1.8f) copy.ttl = 1.8f;   // keine unlesbaren Blitze
    if (copy.ttl > 12.0f) copy.ttl = 12.0f;
    for (i = 0; m->lines[0][i] && kn < 44; i++) key[kn++] = m->lines[0][i];
    key[kn++] = (char)('0' + (m->count & 7));
    key[kn] = 0;
    if (m->born - h512LastOfferT < 1.0f && strcmp(key, h512LastOfferKey) == 0)
        return; // gleiches Angebot im selben Sekundenbruchteil: einmal reicht
    strcpy(h512LastOfferKey, key);
    h512LastOfferT = m->born;
    if (h512QCount > 0) {
        const H512Msg *tail = &h512Queue[(h512QHead + h512QCount - 1) % H512_QCAP];
        if (h512Same512(tail, &copy)) return;
    }
    if (h512QCount >= H512_QCAP) { // voll: aeltestes Element faellt heraus
        h512QHead = (h512QHead + 1) % H512_QCAP;
        h512QCount--;
    }
    h512Queue[(h512QHead + h512QCount) % H512_QCAP] = copy;
    h512QCount++;
    printf("512q push t=%.1f q=%d ttl=%.1f line0=%s\n",
           (double)copy.born, h512QCount, (double)copy.ttl, copy.lines[0]);
    fflush(stdout);
}
// Naechste Meldung holen. Veraltete Eintraege (aelter als 25 s) fallen
// weg, auch ohne Anzeigechance. Liefert false, wenn nichts bereitliegt
// oder canShow (kein Modal/Banner/Pause, Karte frei) nicht gilt.
static bool h512Next512(float now, bool canShow, H512Msg *out) {
    while (h512QCount > 0) {
        H512Msg *front = &h512Queue[h512QHead];
        if (now - front->born <= 25.0f) break;
        h512QHead = (h512QHead + 1) % H512_QCAP;
        h512QCount--;
    }
    if (!canShow || !out || h512QCount <= 0) return false;
    *out = h512Queue[h512QHead];
    h512QHead = (h512QHead + 1) % H512_QCAP;
    h512QCount--;
    return true;
}
static void h512Clear512(void) {
    h512QHead = 0;
    h512QCount = 0;
    h512LastOfferKey[0] = 0;
    h512LastOfferT = -100.0f;
}

// ---- Textumbruch mit Ellipse ---------------------------------------------
typedef float (*H512MeasureFn)(const char *text, float scale);
// src auf dst kuerzen, bis es bei scale in maxW passt; gekuerzt wird
// mit "..." geschlossen (UTF-8-sicher). Bleibt nur "...", aufhoeren.
static void h512Ellipsize512(const char *src, char *dst, float maxW,
                             float scale, H512MeasureFn measure) {
    int n = 0;
    if (!src) src = "";
    if (!measure) { dst[0] = 0; return; }
    while (src[n] && n < 60) { dst[n] = src[n]; n++; }
    dst[n] = 0;
    h512TrimUtf8End512(dst, n);
    n = (int)strlen(dst);
    while (n > 3 && measure(dst, scale) > maxW) {
        n--;
        if (n > 0 && ((unsigned char)dst[n] & 0xc0) == 0x80) {
            // Mitte einer Mehrbyte-Zeichenkette: ganz herausnehmen
            while (n > 0 && ((unsigned char)dst[n] & 0xc0) == 0x80) n--;
            if (n > 0) n--;
        }
        dst[n] = 0;
    }
    n = (int)strlen(dst);
    if (n >= 3 && strcmp(src, dst) != 0) {
        dst[n - 3] = '.'; dst[n - 2] = '.'; dst[n - 1] = '.'; dst[n] = 0;
    }
}
// Eine Meldungszeile fuer die Karte umbrechen. Rueckgabe 1 oder 2.
// Passt die Zeile bei baseScale, bleibt sie einszeilig. Sonst Umbruch
// am letzten passenden Leerzeichen; Reste, die bei baseScale nicht
// passen, oder einzelne lange Woerter werden bei 0.62 gekuerzt. Die
// Zeichnung sichert die Breite danach mit Fit ab.
static int h512Wrap512(const char *src, float maxW, float baseScale,
                       H512MeasureFn measure, char *o1, char *o2) {
    char tmp[64];
    int n = 0, i, best = -1;
    if (!src) src = "";
    if (!o1 || !o2 || !measure) return 0;
    o1[0] = 0; o2[0] = 0;
    while (src[n] && n < 60) { tmp[n] = src[n]; n++; }
    tmp[n] = 0;
    h512TrimUtf8End512(tmp, n);
    if (measure(tmp, baseScale) <= maxW) { strcpy(o1, tmp); return 1; }
    n = (int)strlen(tmp);
    for (i = 1; i < n; i++) {
        if (tmp[i] != ' ') continue;
        tmp[i] = 0;
        if (measure(tmp, baseScale) <= maxW) best = i;
        tmp[i] = ' ';
    }
    if (best > 0) {
        char rest[64];
        int rn = 0, j = best + 1;
        while (j < n && tmp[j] == ' ') j++;      // Rest vor dem Kuerzen sichern
        while (j + rn < n && rn < 60) { rest[rn] = tmp[j + rn]; rn++; }
        rest[rn] = 0;
        h512TrimUtf8End512(rest, rn);
        tmp[best] = 0;
        strcpy(o1, tmp);
        if (measure(rest, baseScale) <= maxW) { strcpy(o2, rest); return 2; }
        h512Ellipsize512(rest, o2, maxW, 0.62f, measure);
        return 2;
    }
    if (measure(tmp, 0.62f) <= maxW) { strcpy(o1, tmp); return 1; }
    h512Ellipsize512(tmp, o1, maxW, 0.62f, measure);
    return 1;
}

#ifndef H512_PURE_ONLY
// Zeichnung im Hauptmenue: dunkle Abdeckung wie bisher, Verlauf aber
// in 128 Stufen a 5 px mit Alphaschritt hoechstens 2 (238 -> 24).
// Vorher 20 Baender a 18 px mit Schritt 11: sichtbare Streifen.
static void emitScreenQuadA(qword_t **pq, float x, float y, float w, float h,
                            int r, int g, int b, int a);
static void h512MenuGradient512(qword_t **q) {
    int i;
    for (i = 0; i < 128; i++) {
        int a = 238 - (214 * i + 63) / 127;
        emitScreenQuadA(q, (float)(i * 5), 0.0f, 5.0f, 448.0f,
                        11, 18, 31, a);
    }
}
#endif // H512_PURE_ONLY
#endif // FEAT_512_H
