// Portiert auf PS2 aktive Linie 3dc39e2 (Paket wt-146): Funktionen
// static inline (EE GCC 3.2.3, C++98), sonst unveraendert zur f4972c4-Fassung.
#ifndef GTA_PS2_PHOTO_POLISH_H
#define GTA_PS2_PHOTO_POLISH_H
// PS2 photo-mode polish: postcard / viewfinder frames plus a live
// light preview for the R3 photo mode (gta_photo_cheats.h).
// Pure C++98, no heap, no STL, no runtime trigonometry: frame
// geometry is constant rectangles and the clock text is built with
// plain integer steps. Zero cost in normal play: the host only
// calls ppStepInput while the photo mode is on, and ppDraw emits
// nothing in frame mode 0 (the plain, HUD-free look). State is
// file-static, one photo session at a time (like the street HUD).
//
// Frame modes (SQUARE edge in photo mode cycles 0 -> 1 -> 2 -> 0;
// entering the photo mode always starts at 0 REIN):
//   0 REIN       no quads at all, previous photo behaviour
//   1 POSTKARTE  24 px cinema bars top/bottom, 1 px gold border,
//                caption bottom left, "PS2 EDITION" bottom right
//                (6 quads + 2 texts)
//   2 SUCHER     four gold corner brackets on the safe-area rect
//                44..596 x 36..412 plus the caption line
//                (8 quads + 1 text)
// Light presets (L1/R1 edges in photo mode cycle 0..4, wrapping):
//   0 LIVE         real game hour and weather
//   1 GOLDSTUNDE   19:15, clear
//   2 STERNENNACHT 23:15, clear
//   3 MITTAG       13:00, clear
//   4 REGENABEND   19:45, rain
// Weather ids match the game: 0 clear, 1 cloudy, 2 rain. The host
// writes the effective hour/weather into its day clock while the
// photo mode is on; ppOnExit hands back the exact pair saved by
// ppOnEnter, so leaving the photo mode restores the real daylight
// exactly (preview only, never a cheat).

// Frame modes.
enum PpFrameMode {
    PP_FRAME_REIN = 0,
    PP_FRAME_POSTKARTE = 1,
    PP_FRAME_SUCHER = 2,
    PP_FRAME_COUNT = 3
};

// Light preview presets.
enum PpLightPreset {
    PP_LIGHT_LIVE = 0,
    PP_LIGHT_GOLDSTUNDE = 1,
    PP_LIGHT_STERNENNACHT = 2,
    PP_LIGHT_MITTAG = 3,
    PP_LIGHT_REGENABEND = 4,
    PP_LIGHT_COUNT = 5
};

// Screen and frame geometry (640x448, origin top left).
static const float kPpScrW = 640.0f;
static const float kPpScrH = 448.0f;
static const float kPpBarH = 24.0f;      // postcard cinema bars
static const float kPpFrameX0 = 44.0f;   // viewfinder safe-area rect
static const float kPpFrameY0 = 36.0f;
static const float kPpFrameX1 = 596.0f;
static const float kPpFrameY1 = 412.0f;
static const float kPpCornerArm = 28.0f; // viewfinder bracket arm
static const float kPpCornerTh = 2.0f;   // viewfinder bracket thickness

// Preset table indexed by PpLightPreset (index 0 = LIVE is unused:
// LIVE always reads the saved real pair). Weather: 0 clear, 2 rain.
static const float kPpPresetHour[PP_LIGHT_COUNT] = {
    0.0f, 19.25f, 23.25f, 13.0f, 19.75f
};
static const int kPpPresetWeather[PP_LIGHT_COUNT] = {
    0, 0, 0, 0, 2
};
static const char *kPpLightName[PP_LIGHT_COUNT] = {
    "LIVE", "GOLDSTUNDE", "STERNENNACHT", "MITTAG", "REGENABEND"
};
static const char *kPpFrameName[PP_FRAME_COUNT] = {
    "REIN", "POSTKARTE", "SUCHER"
};

// Host callbacks: alpha quad (emitScreenQuadA) and atlas text
// (drawUiText, left edge, returns the consumed width).
typedef void (*PpQuadFn)(void *ctx, float x, float y, float w, float h,
                         int r, int g, int b, int a);
typedef float (*PpTextFn)(void *ctx, float x, float y, const char *text,
                          int r, int g, int b, float scale);

struct GtaPs2PhotoPolish {
    bool started;   // ppInit has run
    bool active;    // photo session running (saved pair is valid)
    int frameMode;  // PpFrameMode
    int lightPreset; // PpLightPreset
    float realHour; // game hour saved on enter (verbatim copy)
    int realWeather; // game weather saved on enter (verbatim copy)
};
static GtaPs2PhotoPolish g_ppState;

static inline void ppInit(void) {
    g_ppState.started = true;
    g_ppState.active = false;
    g_ppState.frameMode = PP_FRAME_REIN;
    g_ppState.lightPreset = PP_LIGHT_LIVE;
    g_ppState.realHour = 0.0f;
    g_ppState.realWeather = 0;
}

static inline void ppEnsureStarted(void) {
    if (!g_ppState.started) ppInit();
}

static inline bool ppIsActive(void) { return g_ppState.active; }
static inline int ppFrameMode(void) { return g_ppState.frameMode; }
static inline int ppLightPreset(void) { return g_ppState.lightPreset; }

static inline const char * ppLightName(void) {
    int p = g_ppState.lightPreset;
    if (p < 0 || p >= PP_LIGHT_COUNT) p = PP_LIGHT_LIVE;
    return kPpLightName[p];
}

static inline const char * ppFrameName(void) {
    int m = g_ppState.frameMode;
    if (m < 0 || m >= PP_FRAME_COUNT) m = PP_FRAME_REIN;
    return kPpFrameName[m];
}

// Effective pair for the current state: the saved real pair while
// inactive or on LIVE, otherwise the preset table entry.
static inline float ppEffectiveHour(void) {
    int p = g_ppState.lightPreset;
    if (!g_ppState.active || p == PP_LIGHT_LIVE) return g_ppState.realHour;
    if (p < 0 || p >= PP_LIGHT_COUNT) return g_ppState.realHour;
    return kPpPresetHour[p];
}

static inline int ppEffectiveWeather(void) {
    int p = g_ppState.lightPreset;
    if (!g_ppState.active || p == PP_LIGHT_LIVE) return g_ppState.realWeather;
    if (p < 0 || p >= PP_LIGHT_COUNT) return g_ppState.realWeather;
    return kPpPresetWeather[p];
}

// Photo mode switched on: save the real pair verbatim and start
// clean (REIN frame, LIVE light), whatever the last session left.
static inline void ppOnEnter(float realHour, int realWeather) {
    ppEnsureStarted();
    g_ppState.realHour = realHour;
    g_ppState.realWeather = realWeather;
    g_ppState.active = true;
    g_ppState.frameMode = PP_FRAME_REIN;
    g_ppState.lightPreset = PP_LIGHT_LIVE;
}

// Photo mode switched off: hand the saved pair back unchanged and
// reset for the next session. Null outputs are skipped. An exit
// without a preceding enter (photo mode inactive, e.g. the first
// R3 toggle out of the initial third-person camera) is a no-op:
// nothing was saved, so the host clock must stay untouched.
static inline void ppOnExit(float *outHour, int *outWeather) {
    ppEnsureStarted();
    if (!g_ppState.active) return;
    if (outHour != 0) *outHour = g_ppState.realHour;
    if (outWeather != 0) *outWeather = g_ppState.realWeather;
    g_ppState.active = false;
    g_ppState.frameMode = PP_FRAME_REIN;
    g_ppState.lightPreset = PP_LIGHT_LIVE;
}

// One frame of photo-mode input edges. SQUARE cycles the frame
// mode, L1 steps the light preset back, R1 steps it forward (both
// wrap). While inactive nothing cycles. The effective pair is
// always written to the outputs (when given), so the host can
// apply it to its day clock each photo frame.
static inline void ppStepInput(bool squareEdge, bool l1Edge, bool r1Edge,
                        float *outHour, int *outWeather) {
    ppEnsureStarted();
    if (g_ppState.active) {
        if (squareEdge)
            g_ppState.frameMode = (g_ppState.frameMode + 1) % PP_FRAME_COUNT;
        if (l1Edge)
            g_ppState.lightPreset =
                (g_ppState.lightPreset + PP_LIGHT_COUNT - 1) % PP_LIGHT_COUNT;
        if (r1Edge)
            g_ppState.lightPreset =
                (g_ppState.lightPreset + 1) % PP_LIGHT_COUNT;
    }
    if (outHour != 0) *outHour = ppEffectiveHour();
    if (outWeather != 0) *outWeather = ppEffectiveWeather();
}

// "HH:MM" for a game hour, wrapped into 0..24 by plain steps.
// buf must hold at least 6 chars.
static inline void ppFormatTime(float hour, char *buf) {
    float h = hour;
    int hh;
    int mm;
    while (h < 0.0f) h += 24.0f;
    while (h >= 24.0f) h -= 24.0f;
    hh = (int)h;
    mm = (int)((h - (float)hh) * 60.0f + 0.5f);
    if (mm >= 60) {
        mm -= 60;
        hh++;
        if (hh >= 24) hh -= 24;
    }
    buf[0] = (char)('0' + (hh / 10));
    buf[1] = (char)('0' + (hh % 10));
    buf[2] = ':';
    buf[3] = (char)('0' + (mm / 10));
    buf[4] = (char)('0' + (mm % 10));
    buf[5] = '\0';
}

// Caption "BRAMSCHE-HESEPE . <street> . HH:MM" with bounds; a
// missing street falls back to "HESEPE", a long one is cut short
// so the time tail always fits.
static inline void ppBuildCaption(const char *streetName, float hour,
                           char *buf, int bufSize) {
    const char *prefix = "BRAMSCHE-HESEPE . ";
    const char *street = "HESEPE";
    char tim[6];
    int pos = 0;
    int i;
    if (buf == 0 || bufSize < 16) return;
    if (streetName != 0 && streetName[0] != '\0') street = streetName;
    ppFormatTime(hour, tim);
    for (i = 0; prefix[i] != '\0' && pos < bufSize - 1; i++)
        buf[pos++] = prefix[i];
    for (i = 0; street[i] != '\0' && pos < bufSize - 9; i++)
        buf[pos++] = street[i]; // keep room for " . HH:MM" + NUL
    buf[pos++] = ' ';
    buf[pos++] = '.';
    buf[pos++] = ' ';
    for (i = 0; i < 5; i++) buf[pos++] = tim[i];
    buf[pos] = '\0';
}

// Draw the active frame. Inactive or REIN: zero quads, zero texts
// (the plain photo look is untouched). Null callbacks are skipped.
static inline void ppDraw(PpQuadFn quadFn, void *qCtx, PpTextFn textFn, void *tCtx,
                   const char *streetName, float hour) {
    char caption[64];
    if (!g_ppState.active || g_ppState.frameMode == PP_FRAME_REIN) return;
    if (g_ppState.frameMode < 0 || g_ppState.frameMode >= PP_FRAME_COUNT)
        return;
    ppBuildCaption(streetName, hour, caption, (int)sizeof(caption));
    if (g_ppState.frameMode == PP_FRAME_POSTKARTE) {
        if (quadFn != 0) {
            // Cinema bars (24 px) plus a 1 px gold border between
            // them: 6 quads, all inside the 640x448 screen.
            quadFn(qCtx, 0.0f, 0.0f, kPpScrW, kPpBarH, 8, 8, 10, 210);
            quadFn(qCtx, 0.0f, kPpScrH - kPpBarH, kPpScrW, kPpBarH,
                   8, 8, 10, 210);
            quadFn(qCtx, 0.0f, kPpBarH, kPpScrW, 1.0f, 255, 210, 90, 230);
            quadFn(qCtx, 0.0f, kPpScrH - kPpBarH - 1.0f, kPpScrW, 1.0f,
                   255, 210, 90, 230);
            quadFn(qCtx, 0.0f, kPpBarH, 1.0f, kPpScrH - 2.0f * kPpBarH,
                   255, 210, 90, 230);
            quadFn(qCtx, kPpScrW - 1.0f, kPpBarH, 1.0f,
                   kPpScrH - 2.0f * kPpBarH, 255, 210, 90, 230);
        }
        if (textFn != 0) {
            textFn(tCtx, 12.0f, kPpScrH - 18.0f, caption,
                   250, 240, 220, 0.7f);
            textFn(tCtx, 536.0f, kPpScrH - 18.0f, "PS2 EDITION",
                   255, 210, 90, 0.7f);
        }
        return;
    }
    // SUCHER: four gold corner brackets (8 quads) on the safe-area
    // rect, caption line inside the bottom edge.
    if (quadFn != 0) {
        float x0 = kPpFrameX0, y0 = kPpFrameY0;
        float x1 = kPpFrameX1, y1 = kPpFrameY1;
        float arm = kPpCornerArm, th = kPpCornerTh;
        quadFn(qCtx, x0, y0, arm, th, 255, 210, 90, 220);              // TL h
        quadFn(qCtx, x0, y0, th, arm, 255, 210, 90, 220);              // TL v
        quadFn(qCtx, x1 - arm, y0, arm, th, 255, 210, 90, 220);        // TR h
        quadFn(qCtx, x1 - th, y0, th, arm, 255, 210, 90, 220);         // TR v
        quadFn(qCtx, x0, y1 - th, arm, th, 255, 210, 90, 220);         // BL h
        quadFn(qCtx, x0, y1 - arm, th, arm, 255, 210, 90, 220);        // BL v
        quadFn(qCtx, x1 - arm, y1 - th, arm, th, 255, 210, 90, 220);   // BR h
        quadFn(qCtx, x1 - th, y1 - arm, th, arm, 255, 210, 90, 220);   // BR v
    }
    if (textFn != 0) {
        textFn(tCtx, kPpFrameX0 + 8.0f, kPpFrameY1 - 20.0f, caption,
               250, 240, 220, 0.7f);
    }
}

#endif // GTA_PS2_PHOTO_POLISH_H
