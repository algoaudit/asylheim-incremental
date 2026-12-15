// PS2-EE Fast-Path fuer emitCpuBox in main_ps2.cpp: Backface-Vorab-
// auswahl der sichtbaren Flaechen im Box-Raum, bevor auch nur eine
// Ecke transformiert oder projiziert wird.
//
// Mathematik (exakt die Regel des Originals, nur umgeformt):
// Das Original verwirft eine Flaeche f in emitCpuBox mit
//   dot(nv, vc[fq0]) >= 0,
// wobei nv die in den Sichtraum gedrehte Flaechennormale
// (nw = Vorzeichen * Boxachse der Flaeche) und vc[fq0] die
// Sichtraum-Ecke der Flaeche (Ecke minus Auge) ist. Sichtraum-
// basis (viewRight/viewUp/viewFwd) und Boxachsen (ax0/ax1/ax2)
// sind per Konstruktion orthonormal (Identitaet, Yaw-, Pitch-,
// Swing-Rotationen mit cosf/sinf, normierte Kamera-Basis), also
// erhaelt das Skalarprodukt beim Drehen seinen Wert:
//   dot(nv, vc[fq0]) = dot(nw, Ecke - Auge).
// Die Ecke liegt auf der Flaeche, ihr Versatz zum Boxzentrum ist
// entlang der Flaechenachse genau Vorzeichen * Halbmass h, also
//   dot(nw, Ecke - Auge) = h - Vorzeichen * camLocal,
// mit camLocal = dot(Auge - Zentrum, Boxachse) je Achse. Sichtbar
// (Wert < 0) heisst damit exakt:
//   +Flaeche: camLocal >  h
//   -Flaeche: camLocal < -h
// Gleichheit wird im Original verworfen (>= 0) und hier durch die
// strikten Vergleiche ebenfalls verworfen. Langsam-Pfad und
// Textur-Pfad pruefen zusaetzlich dot(nv, Ecke) in pushTriView /
// pushTriViewTex; der Grenzfall-Abstand unten stellt sicher, dass
// die Maske nur mit Sicherheitsmarge entscheidet: liegt camLocal
// naeher als die Marge an einer Schwelle (oder ist ein Wert NaN),
// faellt der Aufrufer auf den Originaltest zurueck.
//
// Kamera im Boxinneren (|camLocal| <= h auf allen Achsen, bei
// positiven Halbmassen): keine Flaeche erfuellt die Bedingung,
// die Maske ist 0. Das Original verwirft dann alle 6 Flaechen
// (dot = h - Vorzeichen*camLocal >= 0 je Paar), zeichnet also
// ebenfalls 0 Dreiecke. Der Fast-Path darf hier sofort
// zurueckkehren, vor jeder Projektion und Division.
//
// Von den 6 Flaechen sind so hoechstens 3 sichtbar (je Achse
// hoechstens eine Seite, ausser bei negativen Halbmassen, wo die
// Formeln mit dem vorzeichenbehafteten h weiter exakt gelten).
// Nur Ecken sichtbarer Flaechen werden transformiert, per
// Add/Sub vom Zentrum statt Mul mit +1.0f/-1.0f: Mul mit +-1 ist
// exakt und die Reihenfolge (cv +- v0) +- v1 +- v2 bleibt die
// des Originals, die Ecken sind bitgenau dieselben. Eine
// Delta-Kette ab Ecke 0 wurde verworfen: die Neuordnung der
// Additionen weicht bei grossen Boxen (z.B. 125-m-Bodenplatte)
// mit Ecke nahe der Nahflaeche um viele Bildpunkte ab, weil
// grosse Mittelwerte durch kleine Differenzen laufen.
#ifndef GTA_PS2_EMITBOX_FAST_H
#define GTA_PS2_EMITBOX_FAST_H

#include <cmath>

static inline float ps2EmitBoxAbsf(float x) {
    return fabsf(x);
}

// Ergebnis von ps2EmitBoxMask: Bits 0..5 Flaechenmaske in der
// Reihenfolge von faces[] in emitCpuBox (f0 = +Z, f1 = -Z,
// f2 = +X, f3 = -X, f4 = +Y, f5 = -Y; Bit gesetzt = Flaeche kann
// sichtbar sein, Original-Dottest < 0), Bit 6 = Grenzfall:
// Abstand zu einer Flaechenebene unter der Rundungsmarge oder
// NaN, der Aufrufer nimmt dann den Originalpfad (alle Ecken,
// Dottest je Flaeche). Die Marge deckt die Rundungsdifferenz
// zwischen Boxraum- und Sichtraum-Skalarprodukt um Groessen-
// ordnungen ab und waechst mit Abstand und Halbmass. Ein
// Durchlauf je Achse: dp = camL - h, dm = camL + h; die
// Plus-Flaeche ist sichtbar bei dp > 0, die Minus-Flaeche bei
// dm < 0 (strikt, wie der Originaltest bei Gleichheit verwirft).
static inline int ps2EmitBoxMask(float camL0, float camL1, float camL2,
                                 float hx, float hy, float hz) {
    int m = 0;
    float e, dp, dm;
    e = 0.001f + 0.0001f * (ps2EmitBoxAbsf(camL0) + ps2EmitBoxAbsf(hx));
    dp = camL0 - hx; dm = camL0 + hx;
    m |= (dp > 0.0f) ? 4 : 0;
    m |= (dm < 0.0f) ? 8 : 0;
    m |= ((ps2EmitBoxAbsf(dp) < e) | (ps2EmitBoxAbsf(dm) < e)
          | (dp != dp)) ? 64 : 0;
    e = 0.001f + 0.0001f * (ps2EmitBoxAbsf(camL1) + ps2EmitBoxAbsf(hy));
    dp = camL1 - hy; dm = camL1 + hy;
    m |= (dp > 0.0f) ? 16 : 0;
    m |= (dm < 0.0f) ? 32 : 0;
    m |= ((ps2EmitBoxAbsf(dp) < e) | (ps2EmitBoxAbsf(dm) < e)
          | (dp != dp)) ? 64 : 0;
    e = 0.001f + 0.0001f * (ps2EmitBoxAbsf(camL2) + ps2EmitBoxAbsf(hz));
    dp = camL2 - hz; dm = camL2 + hz;
    m |= (dp > 0.0f) ? 1 : 0;
    m |= (dm < 0.0f) ? 2 : 0;
    m |= ((ps2EmitBoxAbsf(dp) < e) | (ps2EmitBoxAbsf(dm) < e)
          | (dp != dp)) ? 64 : 0;
    return m;
}

// Bit i = Ecke i wird fuer eine sichtbare Flaeche gebraucht.
// Eckenbits: Bit 0 = +X-Vorzeichen, Bit 1 = +Y, Bit 2 = +Z.
// Flaechenecken aus faces[]:
// f0 {4,5,7,6} = 0xF0, f1 {0,1,3,2} = 0x0F, f2 {1,3,7,5} = 0xAA,
// f3 {0,2,6,4} = 0x55, f4 {2,3,7,6} = 0xCC, f5 {0,4,5,1} = 0x33.
static inline int ps2EmitBoxCornerMask(int faceMask) {
    static const unsigned char tab[64] = {
        0x00, 0xF0, 0x0F, 0xFF, 0xAA, 0xFA, 0xAF, 0xFF,
        0x55, 0xF5, 0x5F, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
        0xCC, 0xFC, 0xCF, 0xFF, 0xEE, 0xFE, 0xEF, 0xFF,
        0xDD, 0xFD, 0xDF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
        0x33, 0xF3, 0x3F, 0xFF, 0xBB, 0xFB, 0xBF, 0xFF,
        0x77, 0xF7, 0x7F, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
        0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
        0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
    return tab[faceMask & 63];
}

#endif
