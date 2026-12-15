// Portiert auf PS2 aktive Linie 3dc39e2 (Paket wt-146): Funktionen
// static inline (EE GCC 3.2.3, C++98), sonst unveraendert zur f4972c4-Fassung.
// gta_trophies_toast.h -- GTA-style golden trophy toasts for the
// Bramsche-Hesepe milestones. Stand-alone C++98, zero heap, no STL:
// the caller in main_ps2.cpp polls the game state (day, Bulli speed,
// Ruf, money, home expansion, ...) and calls trUnlock() once per
// milestone; this file only keeps the 10-bit trophy mask (stored in
// the checkpoint via trGetMask/trSetMask), a 6-bit zone-visit mask,
// one showing toast card plus a 4-slot FIFO queue of waiting cards
// (never two cards at once), and the slide/hold/slide-out clock over
// 3.6 s. Drawing goes through host callbacks (quad + text), so the
// module stays independent of the PS2 graphics layer.
// Card rest rect on the 640x448 frame: x=180..460, y=54..96 (280x42),
// centered at the top and clear of the GPS pill (y=10..38 above it,
// 16 px gap) and of the top-left / top-right HUD boxes (those end at
// x<=170 and start at x>=470). Even while sliding (14 px drop from
// y=40) the card stays below the pill, so it never overlaps the HUD.
#ifndef GTA_TROPHIES_TOAST_H
#define GTA_TROPHIES_TOAST_H

#include <stddef.h>

enum TrTrophyIdx {
    TR_ERSTER_TAG = 0,        // day >= 1
    TR_B68_SCHNELLFAHRER,     // Bulli >= 80 km/h on B68/B218
    TR_WELTENTDECKER,         // all 6 outer zones visited once
    TR_MUSTERHEIM_RUF90,      // Ruf >= 90
    TR_EIGENHEIM,             // private house level >= 1
    TR_VOLL_AUSBAU,           // all 4 home expansions active
    TR_BAHNHOF_KURIER,        // first Hesepe order / station POI done
    TR_AUFTRAGS_SERIE_X3,     // 3 successes in a row
    TR_NACHTSCHICHT,          // driving the Bulli at night
    TR_KASSENKROESUS,         // money >= 2500 EUR
    TR_TROPHY_COUNT = 10
};

enum {
    TR_ZONE_COUNT = 6,        // outer zones tracked for TR_WELTENTDECKER
    TR_QUEUE_CAP = 4          // waiting toasts, excluding the showing card
};

static const unsigned int kTrMaskAll = 0x3FFu;   // bits 0..9
static const unsigned int kTrZoneAll = 0x3Fu;    // bits 0..5

// Card geometry (640x448 frame) and animation timings in seconds.
static const float kTrCardX = 180.0f;
static const float kTrCardY = 54.0f;
static const float kTrCardW = 280.0f;
static const float kTrCardH = 42.0f;
static const float kTrSlidePx = 14.0f;      // drop-in distance (y starts at 40)
static const float kTrSlideIn = 0.45f;
static const float kTrHoldEnd = 3.0f;
static const float kTrSlideOut = 0.6f;
static const float kTrTotal = 3.6f;         // slide-in + hold + slide-out

typedef void (*TrQuadFn)(void *ctx, float x, float y, float w, float h,
                         int r, int g, int b, int a);
typedef float (*TrTextFn)(void *ctx, float x, float y, const char *text,
                          int r, int g, int b, float scale);

static const char *kTrName[TR_TROPHY_COUNT] = {
    "ERSTER TAG IM LAB",
    "B68-SCHNELLFAHRER",
    "WELTENTDECKER HESEPE",
    "MUSTERHEIM RUF 90+",
    "EIGENHEIM IN HESEPE",
    "VOLL-AUSBAU 4/4",
    "BAHNHOF-KURIER",
    "AUFTRAGS-SERIE X3",
    "NACHTSCHICHT-FAHRER",
    "KASSENKROESUS 2500 EUR"
};

static const char *kTrHint[TR_TROPHY_COUNT] = {
    "TAG 1 IM LAB ERREICHT",
    "80 KMH AUF B68 ODER B218",
    "ALLE 6 AUSSENZONEN BESUCHT",
    "RUF 90 ODER MEHR",
    "PRIVATHAUS AB STUFE 1",
    "ALLE 4 HEIM-AUSBAUTEN AKTIV",
    "BAHNHOF-AUFTRAG ERLEDIGT",
    "3 ERFOLGE IN FOLGE",
    "NACHTS IM BULLI UNTERWEGS",
    "2500 EUR IN DER KASSE"
};

// Live state. main_ps2.cpp persists only trTrophyMask in the checkpoint;
// the zone mask and the toast queue are session state.
static unsigned int trTrophyMask = 0u;
static unsigned int trZoneMask = 0u;
static int trPending[TR_QUEUE_CAP];
static int trPendingCount = 0;   // queued cards behind the showing one
static int trShowing = -1;       // trophy index on the card, -1 = idle
static float trAge = 0.0f;       // seconds since the showing card appeared

static inline unsigned int trMaskClean(unsigned int mask) {
    return mask & kTrMaskAll;
}

static inline int trCountBits(unsigned int mask) {
    int c = 0;
    int i;
    for (i = 0; i < TR_TROPHY_COUNT; i++)
        if ((mask & (1u << i)) != 0u) c++;
    return c;
}

static inline int trHas(int idx) {
    if (idx < 0 || idx >= TR_TROPHY_COUNT) return 0;
    return (trTrophyMask & (1u << idx)) != 0u;
}

static inline const char * trTrophyName(int idx) {
    if (idx < 0 || idx >= TR_TROPHY_COUNT) return NULL;
    return kTrName[idx];
}

static inline const char * trTrophyHint(int idx) {
    if (idx < 0 || idx >= TR_TROPHY_COUNT) return NULL;
    return kTrHint[idx];
}

// Back to a fresh session: no trophies, no visited zones, no card.
static inline void trInit(void) {
    int i;
    trTrophyMask = 0u;
    trZoneMask = 0u;
    for (i = 0; i < TR_QUEUE_CAP; i++) trPending[i] = -1;
    trPendingCount = 0;
    trShowing = -1;
    trAge = 0.0f;
}

// Load the checkpoint mask (bits above 9 are dropped). Any showing or
// waiting card is discarded so no stale toast survives a load; the
// session zone mask is left untouched.
static inline void trSetMask(unsigned int mask) {
    int i;
    trTrophyMask = trMaskClean(mask);
    for (i = 0; i < TR_QUEUE_CAP; i++) trPending[i] = -1;
    trPendingCount = 0;
    trShowing = -1;
    trAge = 0.0f;
}

static inline unsigned int trGetMask(void) {
    return trTrophyMask;
}

static inline int trUnlockedCount(void) {
    return trCountBits(trTrophyMask);
}

static inline unsigned int trGetZoneMask(void) {
    return trZoneMask;
}

static inline int trZoneCount(void) {
    int c = 0;
    int i;
    for (i = 0; i < TR_ZONE_COUNT; i++)
        if ((trZoneMask & (1u << i)) != 0u) c++;
    return c;
}

// Show idx now when idle, else append it to the 4-slot FIFO queue.
// Returns 1 when the card was taken (shown or queued), 0 when the
// queue is full and the card is dropped (the trophy bit stays set).
static inline int trEnqueue(int idx) {
    if (trShowing < 0) {
        trShowing = idx;
        trAge = 0.0f;
        return 1;
    }
    if (trPendingCount >= TR_QUEUE_CAP) return 0;
    trPending[trPendingCount] = idx;
    trPendingCount++;
    return 1;
}

// Move the oldest waiting card onto the screen. Caller guarantees a
// non-empty queue. Returns the new showing index.
static inline int trPromoteNext(void) {
    int i;
    trShowing = trPending[0];
    for (i = 1; i < trPendingCount; i++) trPending[i - 1] = trPending[i];
    trPendingCount--;
    if (trPendingCount > 0) trPending[trPendingCount] = -1;
    return trShowing;
}

// Record one visited outer zone (0..5). Zones outside that range are
// ignored. The first time all 6 zones are complete,
// TR_WELTENTDECKER is unlocked like trUnlock would (bit set, card
// shown or queued). Returns 1 only for that completing call, else 0.
static inline int trRecordZone(int zoneIdx) {
    unsigned int bit;
    if (zoneIdx < 0 || zoneIdx >= TR_ZONE_COUNT) return 0;
    bit = 1u << zoneIdx;
    if ((trZoneMask & bit) != 0u) return 0;
    trZoneMask |= bit;
    if (trZoneMask == kTrZoneAll && !trHas(TR_WELTENTDECKER)) {
        trTrophyMask |= (1u << TR_WELTENTDECKER);
        trEnqueue(TR_WELTENTDECKER);
        return 1;
    }
    return 0;
}

// Unlock trophy idx exactly once. Returns 1 on the first unlock (the
// bit is set and the card shown or queued) and 0 when the trophy was
// already unlocked or idx is out of range; mask and queue stay
// unchanged then. *sfxOut (when non-NULL) receives 1 exactly on a
// first unlock, for the fanfare. A first unlock whose card finds the
// queue full still returns 1 and plays the fanfare.
static inline int trUnlock(int idx, int *sfxOut) {
    unsigned int bit;
    if (sfxOut != NULL) *sfxOut = 0;
    if (idx < 0 || idx >= TR_TROPHY_COUNT) return 0;
    bit = 1u << idx;
    if ((trTrophyMask & bit) != 0u) return 0;
    trTrophyMask |= bit;
    trEnqueue(idx);
    if (sfxOut != NULL) *sfxOut = 1;
    return 1;
}

static inline int trCurrentIndex(void) {
    return trShowing;
}

static inline int trQueueCount(void) {
    return trPendingCount;
}

static inline int trIsShowing(void) {
    return trShowing >= 0 ? 1 : 0;
}

static inline float trClamp01(float t) {
    if (t < 0.0f) return 0.0f;
    if (t > 1.0f) return 1.0f;
    return t;
}

static inline float trEaseOutCubic(float t) {
    float u = 1.0f - trClamp01(t);
    return 1.0f - u * u * u;
}

static inline float trEaseInCubic(float t) {
    float u = trClamp01(t);
    return u * u * u;
}

// Visibility envelope 0..1 for a card age in seconds: ease-out over
// the first kTrSlideIn seconds, full hold until kTrHoldEnd, ease-in
// fade over the last kTrSlideOut seconds of the 3.6 s cycle.
static inline float trEnvelopeAt(float age) {
    float t;
    if (age <= 0.0f) return 0.0f;
    if (age < kTrSlideIn) return trEaseOutCubic(age / kTrSlideIn);
    if (age <= kTrHoldEnd) return 1.0f;
    if (age >= kTrTotal) return 0.0f;
    t = (age - kTrHoldEnd) / kTrSlideOut;
    return 1.0f - trEaseInCubic(t);
}

// Vertical offset in px from the rest rect (negative = above rest):
// drops in from kTrSlidePx above the rest position, holds at 0, then
// rises back by the same amount. The card top therefore stays at
// y >= kTrCardY - kTrSlidePx = 40, below the GPS pill (ends at y=38).
static inline float trOffsetYAt(float age) {
    float t;
    if (age <= 0.0f) return -kTrSlidePx;
    if (age < kTrSlideIn) {
        t = age / kTrSlideIn;
        return -kTrSlidePx * (1.0f - trEaseOutCubic(t));
    }
    if (age <= kTrHoldEnd) return 0.0f;
    if (age >= kTrTotal) return -kTrSlidePx;
    t = (age - kTrHoldEnd) / kTrSlideOut;
    return -kTrSlidePx * trEaseInCubic(t);
}

// Advance the showing card by dt seconds (real frame dt; dt <= 0 is
// ignored). When a card finishes its 3.6 s cycle the next queued card
// takes over seamlessly and leftover dt carries into it; a large dt
// can step through several cards. Excess time past the last card is
// discarded.
static inline void trTick(float dt) {
    if (dt <= 0.0f) return;
    if (trShowing < 0) {
        if (trPendingCount > 0) {
            trPromoteNext();
            trAge = 0.0f;
        }
        return;
    }
    trAge += dt;
    while (trShowing >= 0 && trAge >= kTrTotal) {
        if (trPendingCount > 0) {
            trPromoteNext();
            trAge -= kTrTotal;
        } else {
            trShowing = -1;
            trAge = 0.0f;
        }
    }
}

// Summary line for HUD/menus, pure ASCII: "TROPHAEEN: 4/10".
// Returns the written length excluding the NUL, or -1 when buf is
// NULL, cap <= 0, or the text did not fit (buf then holds a
// NUL-terminated truncation of cap-1 chars, when writable).
static inline int trFormatSummary(char *buf, int cap) {
    static const char kPrefix[] = "TROPHAEEN: ";
    char full[20]; // prefix (11) + "10/10" + NUL fits with room to spare
    int count = trUnlockedCount();
    int pos = 0;
    int len;
    int i;
    const char *p = kPrefix;
    while (p[pos] != '\0') {
        full[pos] = p[pos];
        pos++;
    }
    if (count >= 10) {
        full[pos] = (char)('0' + count / 10);
        pos++;
    }
    full[pos] = (char)('0' + count % 10);
    pos++;
    full[pos] = '/';
    pos++;
    full[pos] = '1';
    pos++;
    full[pos] = '0';
    pos++;
    full[pos] = '\0';
    len = pos;
    if (buf == NULL || cap <= 0) return -1;
    for (i = 0; i < cap - 1 && full[i] != '\0'; i++) buf[i] = full[i];
    buf[i] = '\0';
    if (len > cap - 1) return -1;
    return len;
}

// Mix a text colour toward the card background by the envelope, so
// text fades with the frame (the text callback has no alpha).
static inline void trFadeColor(float env, int r, int g, int b,
                        int *or_, int *og, int *ob) {
    float inv = 1.0f - env;
    *or_ = (int)((float)r * env + 24.0f * inv + 0.5f);
    *og = (int)((float)g * env + 19.0f * inv + 0.5f);
    *ob = (int)((float)b * env + 11.0f * inv + 0.5f);
}

// Draw the showing toast card: gold frame, dark inner card, medal
// block on the left, trophy name + hint text, and the "N/10" counter
// at the top right. No-op while idle (or fully faded at age 0 / 3.6).
// A NULL quad or text callback skips only its own half of the card.
// At rest the outer frame is exactly x=180, y=54, w=280, h=42.
static inline void trDrawToast(TrQuadFn qfn, TrTextFn tfn, void *ctx) {
    float y;
    float env;
    int alpha;
    int count;
    int r, g, b;
    char counter[6];
    const char *name;
    const char *hint;
    if (trShowing < 0 || trShowing >= TR_TROPHY_COUNT) return;
    if (qfn == NULL && tfn == NULL) return;
    env = trEnvelopeAt(trAge);
    alpha = (int)(255.0f * env + 0.5f);
    if (alpha <= 0) return;
    if (alpha > 255) alpha = 255;
    y = kTrCardY + trOffsetYAt(trAge);
    name = kTrName[trShowing];
    hint = kTrHint[trShowing];
    count = trUnlockedCount();
    if (qfn != NULL) {
        qfn(ctx, kTrCardX, y, kTrCardW, kTrCardH, 206, 162, 58, alpha);
        qfn(ctx, kTrCardX + 2.0f, y + 2.0f, kTrCardW - 4.0f, kTrCardH - 4.0f,
            24, 19, 11, alpha);
        qfn(ctx, kTrCardX + 2.0f, y + 2.0f, kTrCardW - 4.0f, 2.0f,
            255, 214, 110, alpha);
        qfn(ctx, kTrCardX + 9.0f, y + 9.0f, 24.0f, 24.0f,
            146, 112, 38, alpha);
        qfn(ctx, kTrCardX + 14.0f, y + 14.0f, 14.0f, 14.0f,
            255, 214, 110, alpha);
        qfn(ctx, kTrCardX + 2.0f, y + kTrCardH - 3.0f, kTrCardW - 4.0f, 1.0f,
            120, 94, 40, alpha);
    }
    if (tfn != NULL) {
        trFadeColor(env, 255, 210, 90, &r, &g, &b);
        tfn(ctx, kTrCardX + 42.0f, y + 6.0f, name, r, g, b, 1.05f);
        trFadeColor(env, 214, 208, 192, &r, &g, &b);
        tfn(ctx, kTrCardX + 42.0f, y + 24.0f, hint, r, g, b, 0.72f);
        if (count >= 10) {
            counter[0] = '1';
            counter[1] = '0';
            counter[2] = '/';
            counter[3] = '1';
            counter[4] = '0';
            counter[5] = '\0';
        } else {
            counter[0] = (char)('0' + count);
            counter[1] = '/';
            counter[2] = '1';
            counter[3] = '0';
            counter[4] = '\0';
        }
        trFadeColor(env, 255, 210, 90, &r, &g, &b);
        tfn(ctx, kTrCardX + kTrCardW - 40.0f, y + 6.0f, counter, r, g, b,
            0.85f);
    }
}

#endif // GTA_TROPHIES_TOAST_H
