// Portiert auf PS2 aktive Linie 3dc39e2 (Paket wt-146): Funktionen
// static inline (EE GCC 3.2.3, C++98), sonst unveraendert zur f4972c4-Fassung.
// gta_hesepe_discovery.h - Erkundungs-Belohnung fuer die echte
// 1:1-Welt Bramsche-Hesepe (hesepe_real_data.h, Ursprung (0,0) =
// Hallenmittelpunkt, x Ost, y Nord): acht markante Orte zum
// Abklappern, je +25 EUR bei Erstbetreten, +100 EUR Komplettbonus
// bei 8 von 8 (gesamt 300 EUR), dazu der Kirchturm-Glockenschlag
// zur vollen Stunde im Ortskern.
//
// Reine Regeln in C++98 (ee-g++ 3.2.3): kein Heap, keine STL,
// keine Laufzeit-Winkelfunktionen, nur feste Tabellen und ein
// kleiner Zustandsblock. Alle Texte sind reines ASCII fuer den
// PS2-Bitmap-Font. Meldung und Ton laufen ueber Rueckgabewerte
// (Bonus-EUR und SFX-Art), das Zeichnen ueber Wirts-Callbacks
// (HdQuadFn/HdTextFn wie in gta_living_world.h).
//
// ORTE (Weltkoordinaten exakt aus hesepe_real_data.h):
//   0 LAB HESEPE TOR     (11,-46)    NamedPoi "Halt Im Rehhagen
//      LAB": Ausfahrt suedlich der Halle auf den Rehhagen-Weg.
//      47,5 m vom Hallenmittelpunkt - der Spawn im Innenraum
//      liegt ausserhalb des 35-m-Radius (doppelt geschuetzt,
//      zusaetzlich sperrt inInterior jede Entdeckung).
//   1 IM REHHAGEN        (285,-38)   NamedPoi "Halt Rehhagen
//      Mitte" an der Dorfstrasse Im Rehhagen.
//   2 SONDERPOSTEN B68   (1020,300)  Gewerbe-Bau Rolle 6 (Zeile
//      296 der Datentabelle), rotes Dach an der B68.
//   3 B68/B218 BRUECKE   (730,-540)  NamedPoi "Bruecke B68
//      Anschluss" = Verkehrsknoten 8, die 2-Ohr-Anschlussstelle
//      von B68, B218 und der Oberschleife.
//   4 HESEPE KIRCHE      (1062,-175) Bau Rolle 9 (Zeile 311):
//      Kirchenschiff mit 24-m-Turm im Ortskern, Glockenmitte.
//   5 BAHNHOF HESEPE     (1080,-440) Bau Rolle 8 (Zeile 316):
//      Stationshaus westlich des Gleises; Bahnuebergang Ostland
//      (1147,-457) liegt 69 m oestlich, RB18-Bahnsteig daneben.
//   6 STICHKANAL-UFER    (1252,-965) NamedPoi "Stichkanal" am
//      Westufer des Stichkanals (Mittellandkanal, Suedost-Ecke).
//   7 WINDPARK HESEPE    (-140,-680) Westturm des Windparks
//      (34-m-Turm, Feld suedwestlich; Anlage aus
//      gta_hesepe_visual_life.h, gegen die 1:1-Daten geprueft).
// Entdeckungsradien 35..55 m, paarweise ohne Ueberlappung
// (kleinster Abstand: Kirche-Bahnhof 266 m).
//
// EINBAU (Host, je Bild):
//   hdTick(&st, dt, px, py, inInnenraum, spielStunde, &bonus, &sfx);
//   bonus ans Geldkonto, sfx 1 = Entdeckungs-Jingle,
//   sfx 2 = Kirchenglocke. Banner mit hdDrawBanner(...) zeichnen
//   (Adapter: emitScreenQuadA + drawUiText). Fortschritt als
//   Maske sichern: hdGetMask / hdSetMask (0..0xFF).
#ifndef GTA_HESEPE_DISCOVERY_H
#define GTA_HESEPE_DISCOVERY_H

#include <stddef.h>

#define HD_PLACE_COUNT 8
#define HD_KIRCHE_IDX 4
#define HD_BONUS_EUR 25
#define HD_COMPLETE_BONUS_EUR 100
#define HD_TOTAL_BONUS_EUR 300
#define HD_BANNER_SEC 3.4f
#define HD_BANNER_X 180.0f
#define HD_BANNER_Y 58.0f
#define HD_BANNER_W 280.0f
#define HD_BANNER_H 34.0f
#define HD_BELL_RADIUS_M 260.0f
#define HD_BELL_COOLDOWN_SEC 5.0f
#define HD_SFX_NONE 0
#define HD_SFX_DISCOVERY 1
#define HD_SFX_BELL 2

struct HdPlace {
    const char *name;
    float x;
    float y;
    float radius;
};

static const HdPlace kHdPlaces[HD_PLACE_COUNT] = {
    {"LAB HESEPE TOR",   11.0f,    -46.0f, 35.0f},
    {"IM REHHAGEN",     285.0f,    -38.0f, 45.0f},
    {"SONDERPOSTEN B68", 1020.0f, 300.0f, 50.0f},
    {"B68/B218 BRUECKE", 730.0f, -540.0f, 55.0f},
    {"HESEPE KIRCHE",   1062.0f, -175.0f, 45.0f},
    {"BAHNHOF HESEPE",  1080.0f, -440.0f, 50.0f},
    {"STICHKANAL-UFER", 1252.0f, -965.0f, 40.0f},
    {"WINDPARK HESEPE", -140.0f, -680.0f, 45.0f}
};

typedef void (*HdQuadFn)(void *ctx, float x, float y, float w, float h,
                         int r, int g, int b, int a);
typedef float (*HdTextFn)(void *ctx, float x, float y, const char *text,
                          int r, int g, int b, float scale);

struct GtaHesepeDiscovery {
    unsigned int mask;
    float bannerT;
    float bannerAge;
    int bannerComplete;
    char bannerTitle[40];
    char bannerLine[32];
    int lastHour;
    int hourInit;
    float bellCd;
};

static inline float hdClampf(float v, float lo, float hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static inline int hdFinite(float v) {
    return (v == v && v < 1.0e30f && v > -1.0e30f) ? 1 : 0;
}

static inline void hdClearStr(char *dst, int cap) {
    if (dst == NULL || cap <= 0) return;
    dst[0] = '\0';
}

static inline void hdAppendStr(char *dst, int cap, const char *src) {
    int n = 0;
    int i = 0;
    if (dst == NULL || cap <= 0 || src == NULL) return;
    while (n < cap - 1 && dst[n] != '\0') n++;
    while (src[i] != '\0' && n < cap - 1) {
        dst[n] = src[i];
        n++;
        i++;
    }
    dst[n] = '\0';
}

static inline void hdAppendInt(char *dst, int cap, int v) {
    char tmp[12];
    int n = 0;
    int neg = 0;
    unsigned int u;
    if (dst == NULL || cap <= 0) return;
    if (v < 0) {
        neg = 1;
        u = (unsigned int)(-(v + 1)) + 1u;
    } else {
        u = (unsigned int)v;
    }
    if (u == 0u) tmp[n++] = '0';
    while (u > 0u) {
        tmp[n++] = (char)('0' + (int)(u % 10u));
        u /= 10u;
    }
    if (neg) hdAppendStr(dst, cap, "-");
    while (n > 0) {
        char ch[2];
        n--;
        ch[0] = tmp[n];
        ch[1] = '\0';
        hdAppendStr(dst, cap, ch);
    }
}

static inline void hdInit(GtaHesepeDiscovery *s) {
    if (s == NULL) return;
    s->mask = 0u;
    s->bannerT = 0.0f;
    s->bannerAge = 0.0f;
    s->bannerComplete = 0;
    hdClearStr(s->bannerTitle, (int)sizeof(s->bannerTitle));
    hdClearStr(s->bannerLine, (int)sizeof(s->bannerLine));
    s->lastHour = -1;
    s->hourInit = 0;
    s->bellCd = 0.0f;
}

static inline void hdSetMask(GtaHesepeDiscovery *s, unsigned int mask) {
    if (s == NULL) return;
    s->mask = mask & 0xFFu;
}

static inline unsigned int hdGetMask(const GtaHesepeDiscovery *s) {
    if (s == NULL) return 0u;
    return s->mask & 0xFFu;
}

static inline int hdFoundCount(const GtaHesepeDiscovery *s) {
    unsigned int m;
    int n = 0;
    int i;
    if (s == NULL) return 0;
    m = s->mask & 0xFFu;
    for (i = 0; i < HD_PLACE_COUNT; i++) {
        if ((m & (1u << i)) != 0u) n++;
    }
    return n;
}

static inline int hdIsFound(const GtaHesepeDiscovery *s, int idx) {
    if (s == NULL || idx < 0 || idx >= HD_PLACE_COUNT) return 0;
    return ((s->mask & (1u << idx)) != 0u) ? 1 : 0;
}

static inline int hdTotalBonusEur(void) {
    return HD_TOTAL_BONUS_EUR;
}

static inline int hdTotalBonusEur(const GtaHesepeDiscovery *s) {
    int n = hdFoundCount(s);
    int sum = n * HD_BONUS_EUR;
    if (n >= HD_PLACE_COUNT) sum += HD_COMPLETE_BONUS_EUR;
    return sum;
}

static inline void hdShowBanner(GtaHesepeDiscovery *s, int idx, int count,
                         int bonusEur) {
    hdClearStr(s->bannerTitle, (int)sizeof(s->bannerTitle));
    hdClearStr(s->bannerLine, (int)sizeof(s->bannerLine));
    if (count >= HD_PLACE_COUNT) {
        s->bannerComplete = 1;
        hdAppendStr(s->bannerTitle, (int)sizeof(s->bannerTitle),
                    "GANZ HESEPE ENTDECKT!");
    } else {
        s->bannerComplete = 0;
        hdAppendStr(s->bannerTitle, (int)sizeof(s->bannerTitle),
                    "ORT ENTDECKT: ");
        if (idx >= 0 && idx < HD_PLACE_COUNT) {
            hdAppendStr(s->bannerTitle, (int)sizeof(s->bannerTitle),
                        kHdPlaces[idx].name);
        }
    }
    hdAppendStr(s->bannerLine, (int)sizeof(s->bannerLine), "+");
    hdAppendInt(s->bannerLine, (int)sizeof(s->bannerLine), bonusEur);
    hdAppendStr(s->bannerLine, (int)sizeof(s->bannerLine), " EUR - ");
    hdAppendInt(s->bannerLine, (int)sizeof(s->bannerLine), count);
    hdAppendStr(s->bannerLine, (int)sizeof(s->bannerLine), "/8 ORTE");
    s->bannerT = HD_BANNER_SEC;
    s->bannerAge = 0.0f;
}

// Ein Bildschritt: Banner + Glocken-Cooldown altern lassen,
// Stunde merken (erster Schritt setzt nur die Startstunde, ohne
// Schlag), draussen Orte pruefen und bei Stundenschlag in
// 260 m um die Kirche die Glocke melden. dt wird auf 0..0,1 s
// geklemmt; unendliche oder NaN-Werte fallen sicher auf 0 bzw.
// "keine Pruefung" zurueck. outBonusEur/outSfxKind duerfen NULL
// sein; gesetzte Zeiger erhalten je Schritt frische 0-Werte.
static inline void hdTick(GtaHesepeDiscovery *s, float dt, float px, float py,
                   int inInterior, float gameHour,
                   int *outBonusEur, int *outSfxKind) {
    float step;
    int hourChanged = 0;
    int i;
    if (outBonusEur != NULL) *outBonusEur = 0;
    if (outSfxKind != NULL) *outSfxKind = HD_SFX_NONE;
    if (s == NULL) return;
    step = dt;
    if (!hdFinite(step) || step < 0.0f) step = 0.0f;
    if (step > 0.1f) step = 0.1f;
    if (s->bannerT > 0.0f) {
        s->bannerAge += step;
        s->bannerT -= step;
        if (s->bannerT < 0.0f) {
            s->bannerT = 0.0f;
            s->bannerAge = 0.0f;
        }
    }
    if (s->bellCd > 0.0f) {
        s->bellCd -= step;
        if (s->bellCd < 0.0f) s->bellCd = 0.0f;
    }
    if (hdFinite(gameHour)) {
        float gh = gameHour;
        int hour;
        while (gh < 0.0f) gh += 24.0f;
        while (gh >= 24.0f) gh -= 24.0f;
        hour = (int)gh;
        if (!s->hourInit) {
            s->hourInit = 1;
            s->lastHour = hour;
        } else if (hour != s->lastHour) {
            hourChanged = 1;
            s->lastHour = hour;
        }
    }
    if (inInterior == 0 && hdFinite(px) && hdFinite(py)) {
        int foundNow = 0;
        int lastIdx = -1;
        for (i = 0; i < HD_PLACE_COUNT; i++) {
            unsigned int bit = 1u << i;
            if ((s->mask & bit) == 0u) {
                float dx = px - kHdPlaces[i].x;
                float dy = py - kHdPlaces[i].y;
                float r = kHdPlaces[i].radius;
                if (dx * dx + dy * dy <= r * r) {
                    s->mask |= bit;
                    foundNow++;
                    lastIdx = i;
                }
            }
        }
        if (foundNow > 0) {
            int cnt = hdFoundCount(s);
            int bonus = foundNow * HD_BONUS_EUR;
            if (cnt >= HD_PLACE_COUNT) bonus += HD_COMPLETE_BONUS_EUR;
            if (outBonusEur != NULL) *outBonusEur += bonus;
            if (outSfxKind != NULL) *outSfxKind = HD_SFX_DISCOVERY;
            hdShowBanner(s, lastIdx, cnt, bonus);
        }
        if (hourChanged && s->bellCd <= 0.0f &&
            (outSfxKind == NULL || *outSfxKind == HD_SFX_NONE)) {
            float dx = px - kHdPlaces[HD_KIRCHE_IDX].x;
            float dy = py - kHdPlaces[HD_KIRCHE_IDX].y;
            float r = HD_BELL_RADIUS_M;
            if (dx * dx + dy * dy <= r * r) {
                if (outSfxKind != NULL) *outSfxKind = HD_SFX_BELL;
                s->bellCd = HD_BELL_COOLDOWN_SEC;
            }
        }
    }
}

static inline int hdBannerActive(const GtaHesepeDiscovery *s) {
    if (s == NULL) return 0;
    return (s->bannerT > 0.0f) ? 1 : 0;
}

static inline float hdBannerAlpha(const GtaHesepeDiscovery *s) {
    float aIn;
    float aOut;
    if (s == NULL || s->bannerT <= 0.0f) return 0.0f;
    aIn = 0.30f + 0.70f * hdClampf(s->bannerAge / 0.4f, 0.0f, 1.0f);
    aOut = hdClampf(s->bannerT / 0.5f, 0.0f, 1.0f);
    return (aIn < aOut) ? aIn : aOut;
}

// Entdeckungs-Banner zeichnen: zentrierte dunkelblaue Karte
// (x 180..460, y 58..92) mit Goldrand - sauber unter der
// GPS-Pille (y 10..34) und ueber dem Radio-Banner (y 100..136).
// Max. 5 Quads; bei ruhendem Banner oder fehlendem Quad-Senker
// kommt die 0 zurueck und es faellt kein einziges Quad.
// Rueckgabe = Zahl der Quad-Aufrufe.
static inline int hdDrawBanner(const GtaHesepeDiscovery *s, HdQuadFn quadFn,
                        HdTextFn textFn, void *user) {
    float alpha;
    int bgA;
    int goldA;
    int dimA;
    int n = 0;
    if (s == NULL || quadFn == NULL) return 0;
    alpha = hdBannerAlpha(s);
    if (alpha <= 0.01f || !hdBannerActive(s)) return 0;
    bgA = (int)(205.0f * alpha + 0.5f);
    goldA = (int)(240.0f * alpha + 0.5f);
    dimA = (int)(170.0f * alpha + 0.5f);
    quadFn(user, HD_BANNER_X, HD_BANNER_Y, HD_BANNER_W, HD_BANNER_H,
           10, 16, 38, bgA);
    n++;
    quadFn(user, HD_BANNER_X, HD_BANNER_Y, HD_BANNER_W, 2.0f,
           214, 178, 84, goldA);
    n++;
    quadFn(user, HD_BANNER_X, HD_BANNER_Y + HD_BANNER_H - 2.0f,
           HD_BANNER_W, 2.0f, 214, 178, 84, goldA);
    n++;
    quadFn(user, HD_BANNER_X, HD_BANNER_Y, 1.0f, HD_BANNER_H,
           150, 124, 58, dimA);
    n++;
    quadFn(user, HD_BANNER_X + HD_BANNER_W - 1.0f, HD_BANNER_Y, 1.0f,
           HD_BANNER_H, 150, 124, 58, dimA);
    n++;
    if (textFn != NULL) {
        int tx = (int)(HD_BANNER_X + 13.0f);
        int ty1 = (int)(HD_BANNER_Y + 6.0f);
        int ty2 = (int)(HD_BANNER_Y + 21.0f);
        textFn(user, (float)(tx + 1), (float)(ty1 + 1),
               s->bannerTitle, 5, 5, 9, 1.0f);
        textFn(user, (float)tx, (float)ty1,
               s->bannerTitle, 255, 214, 95, 1.0f);
        textFn(user, (float)(tx + 1), (float)(ty2 + 1),
               s->bannerLine, 5, 5, 9, 0.8f);
        textFn(user, (float)tx, (float)ty2,
               s->bannerLine, 205, 218, 240, 0.8f);
    }
    return n;
}

#endif // GTA_HESEPE_DISCOVERY_H
