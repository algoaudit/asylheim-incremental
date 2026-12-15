// Portiert auf PS2 aktive Linie 3dc39e2 (Paket wt-146): Funktionen
// static inline (EE GCC 3.2.3, C++98), sonst unveraendert zur f4972c4-Fassung.
// GTA-PS2 Bulli-Radio-Banner mit 6 animierten Equalizer-Balken.
// Schlankes C++98-Modul (Zero Heap, kein STL) fuer den Senderwechsel
// per R1: Beim Umschalten blendet eine Karte oben mittig den
// Sendernamen (wie gaRadioName in gta_anim_radio.h) plus
// Frequenz-Unterzeile ein und aus (3,2 s). Die sechs EQ-Balken
// laufen rhythmisch ueber eine kleine 64er-Sinus-Tabelle (LUT)
// statt teurer Laufzeit-Sinusfunktionen auf dem PS2-EE.
//
// Sender-Modi (identisch zu gta_anim_radio.h / gaRadioCycle):
//   0 = RADIO AUS            Unterzeile "STUMM"
//   1 = HESEPE LO-FI FM      Unterzeile "98.4 MHZ . LO-FI BEATS"
//   2 = BRAMSCHE DORF-FUNK   Unterzeile "102.6 MHZ . DORF-FUNK"
//   3 = NACHTSCHICHT SYNTH   Unterzeile "107.1 MHZ . NACHT-SYNTH"
// gta_anim_radio.h definiert keine Senderfarben; die Akzentfarben
// hier folgen der Host-Radiofarbe (Amber 255/190/90 beim Sender 1)
// und den Nacht-/Fun-Farben der HUD-Palette (Gruen/Violett).
//
// Karte: x=180..460, y=100..136 auf 640x448 (unter der GPS-Pille
// 216..424 x 10..34 mit 66 px Abstand, frei vom Radar x=536..632
// und vom Top-Right-HUD x=480..632). 280 px Kartenbreite, damit
// auch "NACHTSCHICHT SYNTH" (175,8 px bei Skala 0,95 ab x+68)
// mit >30 px rechtem Innenabstand in die Karte passt.
// Integrationsnotiz: Die Fanfare-Karte des Hosts
// (150,64,340x48, endet bei y=112) ueberschneidet die obersten
// 12 px, wenn beide zeitgleich laufen; der Host muss dann eines
// der beiden Banner unterdruecken (Fanfare hat Vorrang).
//
// Einbindung in main_ps2.cpp (nur Haken, Logik hier):
//   - bei R1 im Bulli: rebTrigger(gaRadioCycle())
//   - je Bildfolge: rebTick(dt, drivingBulli ? 1 : 0)
//   - HUD-Zeichnung: rebDraw(rebHostQuad, rebHostText, q)
//     mit Host-Adaptern auf emitScreenQuad / drawUiText.
// Frame 640x448. Quads je aktivem Banner: 10 (Karte, Akzentleiste,
// EQ-Flaeche, EQ-Basislinie, 6 Balken) -- Limit 14.
#ifndef GTA_RADIO_EQ_BANNER_H
#define GTA_RADIO_EQ_BANNER_H

// Host-Zeichenhelfer (vom Aufrufer vor dem Include bereitstellen
// oder als Adapter uebergeben): Rechteck-Quad und Skaliert-Text.
typedef void (*RebQuadFn)(void *ctx, float x, float y, float w, float h,
                          int r, int g, int b);
typedef void (*RebTextFn)(void *ctx, float x, float y, const char *text,
                          int r, int g, int b, float scale);

// ---- Festlegungen (alle Angaben in 640x448-Bildpunkten) ----------------
static const float rebCardX = 180.0f;
static const float rebCardY = 100.0f;
static const float rebCardW = 280.0f;
static const float rebCardH = 36.0f;
static const float rebDuration = 3.2f;   // s Banner-Lebensdauer
static const float rebFadeIn = 0.30f;    // s Einblendzeit
static const float rebFadeOut = 0.50f;   // s Ausblendzeit am Ende
static const int rebMaxQuads = 14;       // hartes Quad-Limit
static const int rebEqBars = 6;
static const int rebEqMaxH = 18;         // px hoehe bei Pegel 1
static const int rebEqMinH = 2;          // px Mindesthoehe (auch AUS)

// 64er-Sinus-Tabelle (Werte 0..255, volle Periode 2*pi): zwei
// Nachschlage-Schritte je Balken statt Laufzeit-Sinus.
static const unsigned char rebSin64[64] = {
    128, 140, 153, 165, 177, 188, 199, 209,
    218, 226, 234, 240, 245, 250, 253, 254,
    255, 254, 253, 250, 245, 240, 234, 226,
    218, 209, 199, 188, 177, 165, 153, 140,
    128, 116, 103, 91, 79, 68, 57, 47,
    38, 30, 22, 16, 11, 6, 3, 2,
    1, 2, 3, 6, 11, 16, 22, 30,
    38, 47, 57, 68, 79, 91, 103, 116
};

// Pegel-Rhythmus je Balken: Frequenz (LUT-Zyklen/s) + Phasenversatz
// (Eintraege der 64er-Tabelle). Alle Frequenzen mal 10 s ergeben
// ganze Zyklen, so dass der 10-s-Wrap der Eq-Zeit nahtlos ist.
static const float rebEqFreq[6] = {2.0f, 3.0f, 1.6f, 2.5f, 3.8f, 2.2f};
static const int rebEqPhaseIdx[6] = {0, 13, 27, 41, 7, 33};

// ---- Zustand (wenige skalare Felder, kein Heap) ------------------------
static int rebModeNow = 0;       // 0 aus, 1..3 Sender (wie gaRadioMode)
static float rebLeft = 0.0f;     // Restsekunden des Banners
static float rebEqT = 0.0f;      // Eq-Zeit (s), Wrap bei 10 s

static inline float rebClampf(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

static inline int rebClampMode(int mode) {
    if (mode < 0) return 0;
    if (mode > 3) return 3;
    return mode;
}

// ---- Sendertexte (Namen exakt wie gaRadioName / gaRadioShort) ---------
static inline const char * rebStationName(int mode) {
    switch (rebClampMode(mode)) {
    case 1: return "HESEPE LO-FI FM";
    case 2: return "BRAMSCHE DORF-FUNK";
    case 3: return "NACHTSCHICHT SYNTH";
    default: return "RADIO AUS";
    }
}

static inline const char * rebStationSub(int mode) {
    switch (rebClampMode(mode)) {
    case 1: return "98.4 MHZ . LO-FI BEATS";
    case 2: return "102.6 MHZ . DORF-FUNK";
    case 3: return "107.1 MHZ . NACHT-SYNTH";
    default: return "STUMM";
    }
}

// Akzentfarbe je Sender (Sender 1 = Host-Amber fuer BULLI-RADIO).
static inline void rebStationColor(int mode, int *r, int *g, int *b) {
    switch (rebClampMode(mode)) {
    case 1: *r = 255; *g = 190; *b = 90; break;
    case 2: *r = 120; *g = 255; *b = 150; break;
    case 3: *r = 175; *g = 140; *b = 255; break;
    default: *r = 140; *g = 140; *b = 150; break;
    }
}

// Farbe mit Deckkraft alpha zur Karten-Grundfarbe (12,14,22) mischen.
static inline void rebFadeColor(int r, int g, int b, float alpha,
                         int *or_, int *og, int *ob) {
    float a = rebClampf(alpha, 0.0f, 1.0f);
    *or_ = (int)((float)r * a + 12.0f * (1.0f - a) + 0.5f);
    *og = (int)((float)g * a + 14.0f * (1.0f - a) + 0.5f);
    *ob = (int)((float)b * a + 22.0f * (1.0f - a) + 0.5f);
}

// ---- Ausloesen und Fortschreiben ---------------------------------------
// Senderwechsel anzeigen: startet das 3,2-s-Banner mit dem neuen
// Sender (Modus wird wie in gaRadioSetMode auf 0..3 geklemmt).
static inline void rebTrigger(int stationMode) {
    rebModeNow = rebClampMode(stationMode);
    rebLeft = rebDuration;
    rebEqT = 0.0f;
}

static inline void rebReset(void) {
    rebModeNow = 0;
    rebLeft = 0.0f;
    rebEqT = 0.0f;
}

static inline int rebActive(void) {
    return rebLeft > 0.0f ? 1 : 0;
}

static inline int rebCurrentMode(void) {
    return rebModeNow;
}

// Deckkraft 0..1: 0,30 s einblenden, 0,50 s vor Ende ausblenden.
static inline float rebAlpha(void) {
    float age, aIn, aOut, a;
    if (rebLeft <= 0.0f) return 0.0f;
    age = rebDuration - rebLeft;
    aIn = rebClampf(age / rebFadeIn, 0.0f, 1.0f);
    aOut = rebClampf(rebLeft / rebFadeOut, 0.0f, 1.0f);
    a = aIn < aOut ? aIn : aOut;
    return rebClampf(a, 0.0f, 1.0f);
}

// Eq-Pegel 0..1 je Balken aus der 64er-Tabelle (deterministisch aus
// der Eq-Zeit). Ohne Sender (Modus 0) bleibt jeder Balken flach.
static inline float rebEqLevel01(int bar) {
    int idx;
    if (bar < 0 || bar >= rebEqBars) return 0.0f;
    if (rebModeNow <= 0) return 0.0f;
    idx = (int)(rebEqT * rebEqFreq[bar] * 64.0f) + rebEqPhaseIdx[bar];
    idx &= 63;
    return (float)rebSin64[idx] / 255.0f;
}

static inline float rebEqBarHeight(int bar) {
    float lvl = rebEqLevel01(bar);
    return (float)rebEqMinH
        + lvl * (float)(rebEqMaxH - rebEqMinH);
}

// Balkenfarbe: klassischer Pegel-Verlauf (Gruen/Amber/Rot) zu 65 %
// mit der Sender-Akzentfarbe zu 35 % gemischt, dann ausgeblendet.
// Modus 0: neutrales Grau, Pegelunabhaengig.
static inline void rebEqColor(int bar, float alpha, int *r, int *g, int *b) {
    float lvl, t;
    int ar, ag, ab, gr, gg, gb;
    rebStationColor(rebModeNow, &ar, &ag, &ab);
    if (rebModeNow <= 0) {
        rebFadeColor(120, 120, 128, alpha, r, g, b);
        return;
    }
    lvl = rebClampf(rebEqLevel01(bar), 0.0f, 1.0f);
    if (lvl < 0.5f) {
        t = lvl * 2.0f;
        gr = (int)(90.0f + (255.0f - 90.0f) * t + 0.5f);
        gg = (int)(240.0f + (200.0f - 240.0f) * t + 0.5f);
        gb = (int)(130.0f + (80.0f - 130.0f) * t + 0.5f);
    } else {
        t = (lvl - 0.5f) * 2.0f;
        gr = 255;
        gg = (int)(200.0f + (90.0f - 200.0f) * t + 0.5f);
        gb = (int)(80.0f + (70.0f - 80.0f) * t + 0.5f);
    }
    gr = (int)((float)gr * 0.65f + (float)ar * 0.35f + 0.5f);
    gg = (int)((float)gg * 0.65f + (float)ag * 0.35f + 0.5f);
    gb = (int)((float)gb * 0.65f + (float)ab * 0.35f + 0.5f);
    rebFadeColor(gr, gg, gb, alpha, r, g, b);
}

// Je Bildfolge fortschreiben. Steigt der Spieler aus dem Bulli
// (drivingBulli == 0), verschwindet das Banner sofort und sauber.
// Die Eq-Zeit laeuft nur mit aktivem Sender weiter.
static inline void rebTick(float dt, int drivingBulli) {
    if (dt < 0.0f) dt = 0.0f;
    if (dt > 0.5f) dt = 0.5f;
    if (!drivingBulli) {
        rebLeft = 0.0f;
        return;
    }
    if (rebLeft > 0.0f) {
        rebLeft -= dt;
        if (rebLeft < 0.0f) rebLeft = 0.0f;
    }
    if (rebModeNow > 0) {
        rebEqT += dt;
        if (rebEqT >= 10.0f) rebEqT -= 10.0f;
    }
}

// ---- Zeichnen -----------------------------------------------------------
// Karte bei (180,100) mit 280x36 px: EQ-Block links (Flache bei
// x=190..238, Balkenbasis y=130), Sendernamen und Unterzeile rechts
// daneben ab x=248. Rueckgabe = Zahl der gezeichneten Quads
// (0 wenn kein Banner aktiv oder kein Quad-Callback gegeben).
static inline int rebDraw(RebQuadFn qfn, RebTextFn tfn, void *ctx) {
    float alpha;
    int ar, ag, ab, sr, sg, sb, tr, tg, tb;
    int count = 0;
    int i;
    if (!rebActive()) return 0;
    alpha = rebAlpha();
    rebStationColor(rebModeNow, &ar, &ag, &ab);

    if (qfn != 0) {
        // 1: Karten-Grund (konstantes Dunkelblau, Basis der Blende).
        qfn(ctx, rebCardX, rebCardY, rebCardW, rebCardH, 12, 14, 22);
        count++;
        // 2: Akzentleiste oben in Senderfarbe (ausgeblendet).
        rebFadeColor(ar, ag, ab, alpha, &sr, &sg, &sb);
        qfn(ctx, rebCardX, rebCardY, rebCardW, 3.0f, sr, sg, sb);
        count++;
        // 3: Eq-Flaeche hinter den Balken (etwas heller als Grund).
        qfn(ctx, rebCardX + 10.0f, rebCardY + 8.0f, 48.0f, 24.0f,
            18, 20, 30);
        count++;
        // 4: Basislinie unter den Balken in Senderfarbe (halb so
        // stark geblendet, damit die Balkenbasis lesbar bleibt).
        rebFadeColor(ar, ag, ab, alpha * 0.5f, &sr, &sg, &sb);
        qfn(ctx, rebCardX + 12.0f, rebCardY + 30.0f, 44.0f, 2.0f,
            sr, sg, sb);
        count++;
        // 5..10: die sechs Eq-Balken (5 px breit, 2 px Luecke,
        // Basislinie bei Karten-y+30, Hoehe 2..18 px nach Pegel).
        for (i = 0; i < rebEqBars; i++) {
            int br, bg, bb;
            float h = rebEqBarHeight(i);
            float bx = rebCardX + 14.0f + (float)i * 7.0f;
            float by = rebCardY + 30.0f - h;
            rebEqColor(i, alpha, &br, &bg, &bb);
            qfn(ctx, bx, by, 5.0f, h, br, bg, bb);
            count++;
        }
    }

    if (tfn != 0) {
        // Sendernamen in Akzentfarbe, Unterzeile/Frequenz in hellem
        // Grau-Weiss; beide ueber die Karten-Grundfarbe ausgeblendet.
        rebFadeColor(ar, ag, ab, alpha, &tr, &tg, &tb);
        tfn(ctx, rebCardX + 68.0f, rebCardY + 6.0f,
            rebStationName(rebModeNow), tr, tg, tb, 0.95f);
        rebFadeColor(200, 205, 220, alpha, &tr, &tg, &tb);
        tfn(ctx, rebCardX + 68.0f, rebCardY + 21.0f,
            rebStationSub(rebModeNow), tr, tg, tb, 0.75f);
    }
    return count;
}

#endif // GTA_RADIO_EQ_BANNER_H
