#ifndef GTA_PHOTO_CHEATS_H
#define GTA_PHOTO_CHEATS_H
// GTA: San Andreas PS2-style photo mode + classic button cheats.
// Pure C++98 state machine, no STL, no game dependencies: the game feeds
// pressed-button edges (main_ps2 maps its pad bits onto GPC_BTN_* masks)
// and applies the returned cheat effect itself. Zero geometry, zero cost
// off the beaten path: one ring buffer of the last 12 presses, six-entry
// sequence compare per press, float timers ticked per frame.

#include <stddef.h>

// Button ids in feed order: several buttons pressed in the same frame are
// fed in exactly this order, so a chord reads as a fixed sequence.
enum GpcButton {
    GPC_BTN_L1 = 0,
    GPC_BTN_L2,
    GPC_BTN_R1,
    GPC_BTN_R2,
    GPC_BTN_UP,
    GPC_BTN_DOWN,
    GPC_BTN_LEFT,
    GPC_BTN_RIGHT,
    GPC_BTN_CIRCLE,
    GPC_BTN_SQUARE,
    GPC_BTN_CROSS,
    GPC_BTN_TRIANGLE,
    GPC_BTN_COUNT
};

enum GpcCheat {
    GPC_CHEAT_NONE = -1,
    GPC_CHEAT_NOTGROSCHEN = 0, // L1 L2 R1 R2 UP DOWN   -> +150 EUR
    GPC_CHEAT_MUSTER_RUF,      // R1 R1 KREIS R2 UP DOWN -> +15 Ruf
    GPC_CHEAT_VOLLTANK,        // L1 R1 VIERECK R1 LEFT R2 -> Bulli voll
    GPC_CHEAT_SONNENSCHEIN,    // R2 L1 KREIS RIGHT L1 R1 -> klarer Morgen
    GPC_CHEAT_AUSDAUER,        // L1 L1 R1 R1 KREIS KREIS -> 30 s Sprint
    GPC_CHEAT_COUNT
};

#define GPC_HISTORY_LEN 12
#define GPC_SEQ_LEN 6
#define GPC_NOTICE_SECONDS 2.0f
#define GPC_BANNER_SECONDS 2.5f

struct GtaPhotoCheats {
    int history[GPC_HISTORY_LEN]; // ring buffer, oldest entry first
    int histHead;                 // next write slot
    int histLen;                  // 0..GPC_HISTORY_LEN valid entries
    bool photoMode;               // HUD hidden while true
    float noticeT;                // seconds left of the mode notice
    bool noticeIsOn;              // notice text of the last toggle
    float bannerT;                // seconds left of the cheat banner
    int bannerCheat;              // GpcCheat shown in the banner
    float cooldown[GPC_CHEAT_COUNT];
    int lastCheat;                // most recent trigger or GPC_CHEAT_NONE
};

// The five classic sequences (KREIS = CIRCLE, VIERECK = SQUARE).
static const int kGpcSeq[GPC_CHEAT_COUNT][GPC_SEQ_LEN] = {
    {GPC_BTN_L1, GPC_BTN_L2, GPC_BTN_R1, GPC_BTN_R2, GPC_BTN_UP,  GPC_BTN_DOWN},
    {GPC_BTN_R1, GPC_BTN_R1, GPC_BTN_CIRCLE, GPC_BTN_R2, GPC_BTN_UP,  GPC_BTN_DOWN},
    {GPC_BTN_L1, GPC_BTN_R1, GPC_BTN_SQUARE, GPC_BTN_R1, GPC_BTN_LEFT, GPC_BTN_R2},
    {GPC_BTN_R2, GPC_BTN_L1, GPC_BTN_CIRCLE, GPC_BTN_RIGHT, GPC_BTN_L1, GPC_BTN_R1},
    {GPC_BTN_L1, GPC_BTN_L1, GPC_BTN_R1, GPC_BTN_R1, GPC_BTN_CIRCLE, GPC_BTN_CIRCLE}
};

static const char *kGpcCheatName[GPC_CHEAT_COUNT] = {
    "NOTGROSCHEN", "MUSTER-RUF", "VOLLTANK", "SONNENSCHEIN", "VOLL-AUSDAUER"
};

// Anti-spam cooldown per cheat in seconds. NOTGROSCHEN pays cash, so it
// waits longest; the rest only guard against accidental repeats.
static const float kGpcCooldown[GPC_CHEAT_COUNT] = {
    15.0f, 5.0f, 5.0f, 5.0f, 5.0f
};

static void gpcClearHistory(GtaPhotoCheats *s) {
    s->histHead = 0;
    s->histLen = 0;
}

static void gpcInit(GtaPhotoCheats *s) {
    int i;
    for (i = 0; i < GPC_HISTORY_LEN; i++) s->history[i] = 0;
    gpcClearHistory(s);
    s->photoMode = false;
    s->noticeT = 0.0f;
    s->noticeIsOn = false;
    s->bannerT = 0.0f;
    s->bannerCheat = GPC_CHEAT_NONE;
    for (i = 0; i < GPC_CHEAT_COUNT; i++) s->cooldown[i] = 0.0f;
    s->lastCheat = GPC_CHEAT_NONE;
}

// Entry i of the buffered presses, 0 = oldest still kept.
static int gpcHistGet(const GtaPhotoCheats *s, int i) {
    int idx = s->histHead - s->histLen + i;
    idx %= GPC_HISTORY_LEN;
    if (idx < 0) idx += GPC_HISTORY_LEN;
    return s->history[idx];
}

static void gpcAppend(GtaPhotoCheats *s, int btn) {
    s->history[s->histHead] = btn;
    s->histHead = (s->histHead + 1) % GPC_HISTORY_LEN;
    if (s->histLen < GPC_HISTORY_LEN) s->histLen++;
}

// The cheat whose sequence ends exactly at the newest press, or NONE.
static int gpcCheckSequences(const GtaPhotoCheats *s) {
    int c, j;
    if (s->histLen < GPC_SEQ_LEN) return GPC_CHEAT_NONE;
    for (c = 0; c < GPC_CHEAT_COUNT; c++) {
        bool match = true;
        for (j = 0; j < GPC_SEQ_LEN; j++) {
            if (gpcHistGet(s, s->histLen - GPC_SEQ_LEN + j)
                != kGpcSeq[c][j]) {
                match = false;
                break;
            }
        }
        if (match) return c;
    }
    return GPC_CHEAT_NONE;
}

// Feed one frame of newly pressed buttons (edge mask over GPC_BTN_*).
// Returns the triggered GpcCheat or GPC_CHEAT_NONE. A completed sequence
// always clears the buffer, also while its cooldown still runs, so every
// trigger needs a freshly entered combo; at most one cheat per frame.
static int gpcFeedPressed(GtaPhotoCheats *s, unsigned int pressedMask) {
    int b;
    for (b = 0; b < GPC_BTN_COUNT; b++) {
        int cheat;
        if ((pressedMask & (1u << (unsigned int)b)) == 0u) continue;
        gpcAppend(s, b);
        cheat = gpcCheckSequences(s);
        if (cheat == GPC_CHEAT_NONE) continue;
        gpcClearHistory(s);
        if (s->cooldown[cheat] > 0.0f) return GPC_CHEAT_NONE;
        s->cooldown[cheat] = kGpcCooldown[cheat];
        s->bannerT = GPC_BANNER_SECONDS;
        s->bannerCheat = cheat;
        s->lastCheat = cheat;
        return cheat;
    }
    return GPC_CHEAT_NONE;
}

// Advance all timers by dt seconds (call once per frame in normal play).
static void gpcTick(GtaPhotoCheats *s, float dt) {
    int i;
    if (dt < 0.0f) dt = 0.0f;
    for (i = 0; i < GPC_CHEAT_COUNT; i++) {
        if (s->cooldown[i] > 0.0f) {
            s->cooldown[i] -= dt;
            if (s->cooldown[i] < 0.0f) s->cooldown[i] = 0.0f;
        }
    }
    if (s->noticeT > 0.0f) {
        s->noticeT -= dt;
        if (s->noticeT < 0.0f) s->noticeT = 0.0f;
    }
    if (s->bannerT > 0.0f) {
        s->bannerT -= dt;
        if (s->bannerT < 0.0f) s->bannerT = 0.0f;
    }
}

// R3 edge while on foot: toggles the HUD-free photo mode and starts the
// two-second notice. Refused while driving (R3 is the horn there) or
// while a menu, pause or modal dialog owns the pad. Returns true when
// the mode actually flipped, so the caller can keep R3 from also firing
// whatever on-foot action shares the button.
static bool gpcTogglePhoto(GtaPhotoCheats *s, bool onFoot, bool blocked) {
    if (!onFoot || blocked) return false;
    s->photoMode = !s->photoMode;
    s->noticeIsOn = s->photoMode;
    s->noticeT = GPC_NOTICE_SECONDS;
    return true;
}

static bool gpcPhotoActive(const GtaPhotoCheats *s) {
    return s->photoMode;
}

// Current mode notice, NULL while no notice is showing.
static const char *gpcNoticeText(const GtaPhotoCheats *s) {
    if (s->noticeT <= 0.0f) return NULL;
    return s->noticeIsOn ? "FOTOMODUS AN (R3 AUS)" : "FOTOMODUS AUS";
}

static bool gpcBannerActive(const GtaPhotoCheats *s) {
    return s->bannerT > 0.0f && s->bannerCheat >= 0;
}

// Display name of the cheat in the banner, NULL while it is hidden.
static const char *gpcBannerCheatName(const GtaPhotoCheats *s) {
    if (!gpcBannerActive(s)) return NULL;
    return kGpcCheatName[s->bannerCheat];
}

#endif // GTA_PHOTO_CHEATS_H
