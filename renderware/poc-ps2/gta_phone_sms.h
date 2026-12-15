// gta_phone_sms.h - Non-blocking smartphone SMS card + Landkreis ticker.
// GTA-style bottom-left message card: slides in from the left edge,
// holds 3.15 s, slides out after 4.2 s total. Pure C++98, no STL.
// Rendering goes through two callbacks (quad + text) so the module
// stays independent of the PS2 graphics layer and host-testable.
#ifndef GTA_PHONE_SMS_H
#define GTA_PHONE_SMS_H

#include <string.h>

#define GTA_SMS_COUNT       8
#define GTA_SMS_SENDER_LEN  24
#define GTA_SMS_TEXT_LEN    37

#define GTA_SMS_CARD_X      14.0f
#define GTA_SMS_CARD_Y      352.0f
#define GTA_SMS_CARD_W      244.0f
#define GTA_SMS_CARD_H      60.0f

#define GTA_SMS_SLIDE_IN    0.45f
#define GTA_SMS_HOLD_END    3.6f
#define GTA_SMS_SLIDE_OUT   0.6f
#define GTA_SMS_TOTAL       4.2f

#define GTA_SMS_FROM_LANDKREIS  "LANDKREIS OSNABRUECK"
#define GTA_SMS_FROM_HANNEL     "HANNEL-OHRE"
#define GTA_SMS_FROM_EISENCODE  "HERR EISENCODE"
#define GTA_SMS_FROM_HEIMTEAM   "HEIM-TEAM"

typedef struct GtaSmsMsg {
    char sender[GTA_SMS_SENDER_LEN];
    char text[GTA_SMS_TEXT_LEN];
    int read;
} GtaSmsMsg;

typedef struct GtaSmsInbox {
    GtaSmsMsg msgs[GTA_SMS_COUNT];
    int head;    // next ring write slot (0..7)
    int count;   // valid entries (0..8)
    int unread;  // entries with read == 0
    int shown;   // ring slot on the card, or -1
    float age;   // seconds since the shown card appeared
} GtaSmsInbox;

typedef void (*GtaSmsQuadFn)(float x, float y, float w, float h,
                             int r, int g, int b, int a);
typedef float (*GtaSmsTextFn)(float x, float y, const char *text,
                              int r, int g, int b, float scale);
typedef float (*GtaSmsMeasureFn)(const char *text, float scale);

typedef struct GtaSmsDrawCtx {
    GtaSmsQuadFn quad;
    GtaSmsTextFn text;
    GtaSmsMeasureFn measure; // NULL: fall back to base scale (no fit)
} GtaSmsDrawCtx;

// Copy with hard truncation; bytes outside printable ASCII become '?'.
static void gtaSmsCopy(char *dst, const char *src, int cap) {
    int i = 0;
    if (!dst || cap <= 0) return;
    if (src) {
        while (i < cap - 1 && src[i] != '\0') {
            unsigned char c = (unsigned char)src[i];
            dst[i] = (c >= 32 && c <= 126) ? (char)c : '?';
            i++;
        }
    }
    dst[i] = '\0';
}

static void gtaSmsInit(GtaSmsInbox *inbox) {
    int i;
    if (!inbox) return;
    for (i = 0; i < GTA_SMS_COUNT; i++) {
        inbox->msgs[i].sender[0] = '\0';
        inbox->msgs[i].text[0] = '\0';
        inbox->msgs[i].read = 1;
    }
    inbox->head = 0;
    inbox->count = 0;
    inbox->unread = 0;
    inbox->shown = -1;
    inbox->age = 0.0f;
}

// Oldest unread slot other than `skip`, scanning ring order, or -1.
static int gtaSmsNextUnread(const GtaSmsInbox *inbox, int skip) {
    int k;
    if (!inbox || inbox->count <= 0) return -1;
    for (k = 0; k < inbox->count; k++) {
        int idx = (inbox->head - inbox->count + k) % GTA_SMS_COUNT;
        if (idx < 0) idx += GTA_SMS_COUNT;
        if (idx == skip) continue;
        if (!inbox->msgs[idx].read) return idx;
    }
    return -1;
}

static int gtaSmsPending(const GtaSmsInbox *inbox) {
    int p;
    if (!inbox) return 0;
    p = inbox->unread;
    if (inbox->shown >= 0 && !inbox->msgs[inbox->shown].read) p--;
    return p < 0 ? 0 : p;
}

// Store one SMS in the ring. Returns 1 when the card starts showing
// right away (caller plays the phone ping), else 0 (queued behind).
static int gtaSmsPush(GtaSmsInbox *inbox, const char *sender,
                      const char *text) {
    int idx;
    if (!inbox) return 0;
    idx = inbox->head;
    gtaSmsCopy(inbox->msgs[idx].sender, sender, GTA_SMS_SENDER_LEN);
    gtaSmsCopy(inbox->msgs[idx].text, text, GTA_SMS_TEXT_LEN);
    if (!inbox->msgs[idx].read) inbox->unread--;
    inbox->msgs[idx].read = 0;
    inbox->unread++;
    inbox->head = (idx + 1) % GTA_SMS_COUNT;
    if (inbox->count < GTA_SMS_COUNT) inbox->count++;
    if (inbox->shown < 0) {
        inbox->shown = idx;
        inbox->age = 0.0f;
        return 1;
    }
    if (idx == inbox->shown) inbox->age = 0.0f; // shown slot overwritten
    return 0;
}

static void gtaSmsFinishShown(GtaSmsInbox *inbox) {
    int shown = inbox->shown;
    int next;
    if (shown >= 0 && !inbox->msgs[shown].read) {
        inbox->msgs[shown].read = 1;
        inbox->unread--;
    }
    inbox->shown = -1;
    inbox->age = 0.0f;
    next = gtaSmsNextUnread(inbox, -1);
    if (next >= 0) {
        inbox->shown = next;
        inbox->age = 0.0f;
    }
}

// Advance the card clock (real frame dt). One card per 4.2 s cycle;
// further SMS wait in the ring and follow seamlessly.
static void gtaSmsUpdate(GtaSmsInbox *inbox, float dt) {
    if (!inbox || dt <= 0.0f) return;
    if (inbox->shown < 0) {
        int next = gtaSmsNextUnread(inbox, -1);
        if (next >= 0) {
            inbox->shown = next;
            inbox->age = 0.0f;
        }
        return;
    }
    inbox->age += dt;
    if (inbox->age >= GTA_SMS_TOTAL) gtaSmsFinishShown(inbox);
}

// Current card left edge for a given age (slide in, hold, slide out).
static float gtaSmsCardXAt(float age) {
    float t;
    if (age < GTA_SMS_SLIDE_IN) {
        float u;
        t = age / GTA_SMS_SLIDE_IN;
        if (t < 0.0f) t = 0.0f;
        if (t > 1.0f) t = 1.0f;
        u = 1.0f - t;
        return GTA_SMS_CARD_X - GTA_SMS_CARD_W * u * u * u; // ease-out
    }
    if (age > GTA_SMS_HOLD_END) {
        t = (age - GTA_SMS_HOLD_END) / GTA_SMS_SLIDE_OUT;
        if (t < 0.0f) t = 0.0f;
        if (t > 1.0f) t = 1.0f;
        return GTA_SMS_CARD_X - GTA_SMS_CARD_W * t * t; // ease-in out
    }
    return GTA_SMS_CARD_X;
}

static int gtaSmsVisible(const GtaSmsInbox *inbox) {
    return inbox && inbox->shown >= 0 && inbox->age < GTA_SMS_TOTAL;
}

// Sender accent colour (card border, top bar, sender line).
static void gtaSmsSenderColor(const char *sender, int *r, int *g, int *b) {
    *r = 235; *g = 238; *b = 242;
    if (!sender) return;
    if (strncmp(sender, "LANDKREIS", 9) == 0) { *r = 255; *g = 180; *b = 90; }
    else if (strncmp(sender, "HANNEL", 6) == 0) { *r = 130; *g = 230; *b = 155; }
    else if (strncmp(sender, "HERR", 4) == 0) { *r = 200; *g = 160; *b = 255; }
    else if (strncmp(sender, "HEIM", 4) == 0) { *r = 110; *g = 200; *b = 255; }
}

// Fit scale like the HUD text fit: shrink uniformly on overflow.
static float gtaSmsFitScale(GtaSmsDrawCtx *ctx, const char *text,
                            float baseScale, float maxW) {
    float w;
    if (!ctx || !ctx->measure || !text) return baseScale;
    w = ctx->measure(text, baseScale);
    if (w > maxW && w > 0.0f) return baseScale * maxW / w;
    return baseScale;
}

// Draw the SMS card (dark glass + sender accent). No-op while hidden.
static void gtaSmsRender(GtaSmsInbox *inbox, GtaSmsDrawCtx *ctx) {
    float x, y, sc;
    int r, g, b, pending;
    const GtaSmsMsg *m;
    if (!gtaSmsVisible(inbox) || !ctx || !ctx->quad || !ctx->text) return;
    m = &inbox->msgs[inbox->shown];
    x = gtaSmsCardXAt(inbox->age);
    y = GTA_SMS_CARD_Y;
    gtaSmsSenderColor(m->sender, &r, &g, &b);
    ctx->quad(x, y, GTA_SMS_CARD_W, GTA_SMS_CARD_H, 13, 17, 26, 205);
    ctx->quad(x, y, GTA_SMS_CARD_W, 3.0f, r, g, b, 255);
    ctx->quad(x, y, GTA_SMS_CARD_W, 1.0f, r, g, b, 200);
    ctx->quad(x, y + GTA_SMS_CARD_H - 1.0f, GTA_SMS_CARD_W, 1.0f, r, g, b, 200);
    ctx->quad(x, y, 1.0f, GTA_SMS_CARD_H, r, g, b, 200);
    ctx->quad(x + GTA_SMS_CARD_W - 1.0f, y, 1.0f, GTA_SMS_CARD_H, r, g, b, 200);
    sc = gtaSmsFitScale(ctx, m->sender, 0.85f, GTA_SMS_CARD_W - 44.0f);
    ctx->text(x + 10.0f, y + 8.0f, m->sender, r, g, b, sc);
    sc = gtaSmsFitScale(ctx, m->text, 0.95f, GTA_SMS_CARD_W - 20.0f);
    ctx->text(x + 10.0f, y + 28.0f, m->text, 240, 242, 245, sc);
    pending = gtaSmsPending(inbox);
    if (pending > 0) {
        char badge[3];
        float bx = x + GTA_SMS_CARD_W - 30.0f;
        badge[0] = pending >= 10 ? '9' : (char)('0' + pending);
        badge[1] = pending >= 10 ? '+' : '\0';
        badge[2] = '\0';
        ctx->quad(bx, y + 7.0f, 20.0f, 14.0f, 220, 55, 60, 255);
        ctx->text(bx + 4.0f, y + 9.0f, badge, 255, 255, 255, 0.85f);
    }
}

// True when text fits the PS2 phone line (36 printable ASCII chars max).
static int gtaSmsTextOk(const char *text) {
    int i = 0;
    if (!text) return 0;
    while (text[i] != '\0') {
        unsigned char c = (unsigned char)text[i];
        if (c < 32 || c > 126) return 0;
        i++;
        if (i > 36) return 0;
    }
    return i > 0;
}

#endif // GTA_PHONE_SMS_H
