// gta_razor.h - Rasiermesser-Ritzen (Chunk 2, Teil 2A ohne Geister).
// Reine Regeln in C++98 ohne Engine-Abhaengigkeit (Muster wie
// gta_substance.h / gta_combat_expansion.h): Schnitte zaehlen
// (gesamt + Session-Fenster 120 s), Blutung stapelt bis 3, Tremor
// waechst mit der Session und klingt in Ruhe ab, Narben entstehen,
// wenn Schnitte aus dem Session-Fenster fallen. Der Adapter in
// main_ps2.cpp bzw. der Web-Block RAZOR-LOGIK ueber die Animation
// (0,9-s-Kanal), HP-Abzug ueber hurtPlayer, Toasts, Zeugen in 4 m,
// Dusche (waescht die Blutspur) und Save-Felder; diese Datei kennt
// weder Positionen noch Geld. HP-Deckel: Ritzen allein laesst nie
// weniger als 8 HP Restleben (Spielbarkeit). Andockpunkte fuer
// spaetere Geister: cuts / Session-Fenster (jeder 3. Schnitt) und
// die Flags in RazorFlags.
#ifndef GTA_RAZOR_H
#define GTA_RAZOR_H

#include <stddef.h>
#include <string.h>

static const float kRazorChanSek = 0.9f;        // Halte-Kanal je Schnitt
static const float kRazorCutDmg = 6.0f;         // Sofort-Schaden je Schnitt
static const float kRazorBleedSek = 8.0f;       // Blutungsdauer je Stapel
static const float kRazorBleedDps = 1.5f;       // HP/s je Stapel
static const int kRazorBleedMaxStacks = 3;
static const float kRazorFloorHp = 8.0f;        // nie unter 8 HP durch Ritzen allein
static const float kRazorCdSek = 1.2f;          // Cooldown zwischen Schnitten
static const float kRazorSessionSek = 120.0f;   // Session-Fenster (Schnitte)
static const float kRazorTremorDecayPerSec = 0.01f;
static const int kRazorPrice = 15;              // EUR (Baumarkt / Nahversorger)
static const float kRazorPickupRespawnSek = 240.0f;
static const int kRazorRingSize = 24;           // Session-Zeitstempel (Ring)

struct RazorState {
    int cuts;          // Schnitte gesamt (Save)
    int scar;          // alte Schnitte ausserhalb des Fensters (Save)
    int bleedStacks;   // 0..3 (Save)
    float bleedT;      // Rest-Blutungszeit (Save)
    float tremor;      // 0..1 (Save)
    int bloodDirty;    // Blutspur ungesaeubert: Beschwerde droht (Save)
    float now;         // interne Uhr (s)
    float cdT;         // Schnitt-Cooldown (s)
    float cutAt[24];   // Session-Zeitstempel (Ring, -1e9 = leer)
    int cutScarred[24];// 1 = als Narbe gezaehlt
    int cutN;          // belegte Ringplaetze
    int cutHead;       // naechster freier Ringplatz
    int tremorNoted;   // Tremor-Warnung diese Session schon gezeigt
    int doctorNoted;   // Arzt-Hinweis schon gezeigt
    unsigned int rng;
};

struct RazorFlags {
    float cutDmg;      // tatsaechlicher HP-Abzug dieses Schnitts (Deckel)
    int session;       // Schnitte im 120-s-Fenster nach dem Tick/Schnitt
    float bleedDps;    // laufende Blutung HP/s (0 = keine)
    int cdBlocked;     // Schnitt wegen Cooldown abgelehnt
    int tremorWarn;    // Tremor > 0,5 neu erkannt (einmal je Session)
    int doctorNote;    // viele Schnitte: Arzt-Hinweis (einmalig)
};

static float razorClampf(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

static void razorReset(RazorState *s, unsigned int seed) {
    if (s == NULL) return;
    memset(s, 0, sizeof(*s));
    s->rng = seed != 0u ? seed : 0x2545F491u;
    for (int i = 0; i < kRazorRingSize; i++) s->cutAt[i] = -1.0e9f;
}

// Save-Staende klemmen (alte Staende -> 0, Ueberlauf -> Deckel).
static void razorClampState(RazorState *s) {
    if (s == NULL) return;
    if (s->cuts < 0) s->cuts = 0;
    if (s->cuts > 999999) s->cuts = 999999;
    if (s->scar < 0) s->scar = 0;
    if (s->scar > 999999) s->scar = 999999;
    s->bleedT = razorClampf(s->bleedT, 0.0f, kRazorBleedSek);
    if (s->bleedStacks < 0) s->bleedStacks = 0;
    if (s->bleedStacks > kRazorBleedMaxStacks) s->bleedStacks = kRazorBleedMaxStacks;
    if (s->bleedT <= 0.0f) s->bleedStacks = 0;
    s->tremor = razorClampf(s->tremor, 0.0f, 1.0f);
    if (s->bloodDirty != 0 && s->bloodDirty != 1) s->bloodDirty = 0;
    s->cdT = razorClampf(s->cdT, 0.0f, kRazorCdSek);
    if (!(s->now > 0.0f)) s->now = 0.0f;
    if (s->cutN < 0) s->cutN = 0;
    if (s->cutN > kRazorRingSize) s->cutN = kRazorRingSize;
    if (s->cutHead < 0 || s->cutHead >= kRazorRingSize) s->cutHead = 0;
    for (int i = 0; i < kRazorRingSize; i++) {
        if (s->cutAt[i] > s->now + kRazorSessionSek) s->cutAt[i] = s->now;
        if (s->cutScarred[i] != 0 && s->cutScarred[i] != 1) s->cutScarred[i] = 0;
    }
    if (s->tremorNoted != 0 && s->tremorNoted != 1) s->tremorNoted = 0;
    if (s->doctorNoted != 0 && s->doctorNoted != 1) s->doctorNoted = 0;
    if (s->rng == 0u) s->rng = 0x2545F491u;
}

static int razorSessionNow(const RazorState *s) {
    if (s == NULL) return 0;
    int n = 0;
    for (int i = 0; i < kRazorRingSize; i++) {
        float ts = s->cutAt[i];
        if (ts > -1.0e8f && s->now - ts <= kRazorSessionSek) n++;
    }
    return n;
}

static int razorRollPct(RazorState *s) {
    if (s == NULL) return 0;
    s->rng = s->rng * 1664525u + 1013904223u;
    return (int)((s->rng >> 16) % 100u);
}

// Schnitt ausfuehren (Adapter-Kanalende). hp = aktuelle Spieler-HP;
// der Schaden wird auf den 8-HP-Deckel geklemmt, der Schnitt zaehlt
// auch am Deckel. Rueckgabe 1 = Schnitt sitzt, 0 = Cooldown blockt.
static int razorCut(RazorState *s, float hp, RazorFlags *fl) {
    RazorFlags local;
    if (fl == NULL) fl = &local;
    memset(fl, 0, sizeof(*fl));
    if (s == NULL) return 0;
    if (s->cdT > 0.0f) { fl->cdBlocked = 1; return 0; }
    float room = hp - kRazorFloorHp;
    if (room < 0.0f) room = 0.0f;
    fl->cutDmg = room < kRazorCutDmg ? room : kRazorCutDmg;
    s->cuts++;
    s->cutAt[s->cutHead] = s->now;
    s->cutScarred[s->cutHead] = 0;
    s->cutHead = (s->cutHead + 1) % kRazorRingSize;
    if (s->cutN < kRazorRingSize) s->cutN++;
    s->bleedStacks += 1;
    if (s->bleedStacks > kRazorBleedMaxStacks) s->bleedStacks = kRazorBleedMaxStacks;
    s->bleedT = kRazorBleedSek;
    s->cdT = kRazorCdSek;
    int sess = razorSessionNow(s);
    fl->session = sess;
    float target = sess * 0.25f;
    s->tremor = target > 1.0f ? 1.0f : target;
    if (s->tremor > 0.5f && !s->tremorNoted) { fl->tremorWarn = 1; s->tremorNoted = 1; }
    if (s->cuts >= 8 && !s->doctorNoted) { fl->doctorNote = 1; s->doctorNoted = 1; }
    fl->bleedDps = (float)s->bleedStacks * kRazorBleedDps;
    return 1;
}

// Verbandskasten: Blutung sofort gestoppt (Verbrauch im Adapter).
static void razorStopBleed(RazorState *s) {
    if (s == NULL) return;
    s->bleedStacks = 0;
    s->bleedT = 0.0f;
}

// Dusche: Blutspur gewaschen (Beschwerde-Risiko weg, Spur im Bild weg).
static int razorWash(RazorState *s) {
    if (s == NULL) return 0;
    int was = s->bloodDirty;
    s->bloodDirty = 0;
    return was;
}

// Zeugenwurf (Adapter meldet nur, ob ein Zeuge in 4 m steht):
// Treffer markiert die Blutspur bis zur Dusche.
static int razorTryWitness(RazorState *s) {
    if (s == NULL) return 0;
    if (razorRollPct(s) < 25) { s->bloodDirty = 1; return 1; }
    return 0;
}

static void razorTick(RazorState *s, float dt, RazorFlags *fl) {
    RazorFlags local;
    if (fl == NULL) fl = &local;
    memset(fl, 0, sizeof(*fl));
    if (s == NULL || dt <= 0.0f) return;
    s->now += dt;
    if (s->cdT > 0.0f) { s->cdT -= dt; if (s->cdT < 0.0f) s->cdT = 0.0f; }
    if (s->bleedT > 0.0f) {
        s->bleedT -= dt;
        if (s->bleedT <= 0.0f) { s->bleedT = 0.0f; s->bleedStacks = 0; }
    }
    // Narben: Schnitte ausserhalb des Fensters einmal zaehlen.
    for (int i = 0; i < kRazorRingSize; i++) {
        float ts = s->cutAt[i];
        if (ts > -1.0e8f && !s->cutScarred[i] && s->now - ts > kRazorSessionSek) {
            s->cutScarred[i] = 1;
            s->scar++;
        }
    }
    int sess = razorSessionNow(s);
    fl->session = sess;
    if (sess > 0) {
        float target = sess * 0.25f;
        s->tremor = target > 1.0f ? 1.0f : target;
    } else {
        s->tremor -= kRazorTremorDecayPerSec * dt;
        if (s->tremor < 0.0f) s->tremor = 0.0f;
    }
    if (s->tremor > 0.5f && !s->tremorNoted) { fl->tremorWarn = 1; s->tremorNoted = 1; }
    if (s->tremor <= 0.5f) s->tremorNoted = 0;
    if (s->cuts >= 8 && !s->doctorNoted) { fl->doctorNote = 1; s->doctorNoted = 1; }
    if (s->cuts < 8) s->doctorNoted = 0;
    fl->bleedDps = (s->bleedStacks > 0 && s->bleedT > 0.0f)
        ? (float)s->bleedStacks * kRazorBleedDps : 0.0f;
}

// Eskalations-Zynismus: Mut ab 3 Schnitten, Roulette-Ruhe ab 8.
static float razorMeleeFactor(const RazorState *s) {
    return (s != NULL && s->cuts >= 3) ? 1.10f : 1.0f;
}
static int razorRouletteDelta(const RazorState *s) {
    return (s != NULL && s->cuts >= 8) ? -10 : 0;
}
// Tremor-Wirkungen als Multiplikatoren neben Entzug/Substanz.
static float razorChannelFactor(const RazorState *s) {
    if (s == NULL) return 1.0f;
    return 1.0f - s->tremor * 0.15f;
}
static float razorAimFactor(const RazorState *s) {
    if (s == NULL) return 1.0f;
    return 1.0f - s->tremor * 0.25f;
}
static float razorJitterFactor(const RazorState *s) {
    if (s == NULL) return 1.0f;
    return 1.0f + s->tremor * 0.6f;
}

// Selbsttest (deterministisch): Schnittzahlen, 8-HP-Deckel,
// Blutungs-Deckel 3, Cooldown, Tremor-Raster und -Abbau, Narben,
// Zeugenwurf-Gitter, Eskalations-Schwellen und Save-Klemmung.
static void razorSelfTest(int *pass, int *fail) {
    RazorState s;
    RazorFlags fl;
#define RAZOR_CHECK(cond) do { if (cond) (*pass)++; else (*fail)++; } while (0)
    razorReset(&s, 1u);
    RAZOR_CHECK(razorCut(&s, 100.0f, &fl) == 1 && fl.cutDmg == 6.0f);
    RAZOR_CHECK(s.cuts == 1 && s.bleedStacks == 1 && s.bleedT == kRazorBleedSek);
    RAZOR_CHECK(s.tremor == 0.25f && fl.session == 1);
    RAZOR_CHECK(razorCut(&s, 94.0f, &fl) == 0 && fl.cdBlocked == 1 && s.cuts == 1);
    razorTick(&s, 1.2f, &fl);
    RAZOR_CHECK(razorCut(&s, 94.0f, &fl) == 1 && s.bleedStacks == 2 && s.tremor == 0.5f);
    razorTick(&s, 1.2f, &fl);
    RAZOR_CHECK(razorCut(&s, 88.0f, &fl) == 1 && s.bleedStacks == 3);
    RAZOR_CHECK(fl.tremorWarn == 1 && s.tremor == 0.75f);
    razorTick(&s, 1.2f, &fl);
    RAZOR_CHECK(razorCut(&s, 82.0f, &fl) == 1 && s.bleedStacks == 3 && s.cuts == 4);
    RAZOR_CHECK(s.tremor == 1.0f && fl.tremorWarn == 0);
    razorTick(&s, 4.0f, &fl);
    RAZOR_CHECK(s.bleedT == kRazorBleedSek - 4.0f && fl.bleedDps == 4.5f);
    razorTick(&s, 4.0f, &fl);
    RAZOR_CHECK(s.bleedT == 0.0f && s.bleedStacks == 0 && fl.bleedDps == 0.0f);
    razorReset(&s, 2u);
    RAZOR_CHECK(razorCut(&s, 10.0f, &fl) == 1 && fl.cutDmg == 2.0f);
    razorTick(&s, 1.2f, &fl);
    RAZOR_CHECK(razorCut(&s, 8.0f, &fl) == 1 && fl.cutDmg == 0.0f && s.cuts == 2);
    razorReset(&s, 3u);
    razorCut(&s, 100.0f, &fl);
    razorTick(&s, 0.5f, &fl);
    RAZOR_CHECK(fl.session == 1 && s.scar == 0 && s.tremor == 0.25f);
    razorTick(&s, 119.5f, &fl);
    RAZOR_CHECK(fl.session == 1 && s.scar == 0 && s.tremor == 0.25f);
    razorTick(&s, 1.0f, &fl);
    RAZOR_CHECK(fl.session == 0 && s.scar == 1);
    RAZOR_CHECK(s.tremor > 0.0f && s.tremor < 0.25f);
    razorTick(&s, 100.0f, &fl);
    RAZOR_CHECK(s.tremor == 0.0f);
    razorReset(&s, 4u);
    s.tremor = 1.0f;
    razorTick(&s, 50.0f, &fl);
    RAZOR_CHECK(s.tremor > 0.499f && s.tremor < 0.501f);
    razorReset(&s, 5u);
    razorCut(&s, 100.0f, &fl);
    razorStopBleed(&s);
    RAZOR_CHECK(s.bleedStacks == 0 && s.bleedT == 0.0f);
    RAZOR_CHECK(razorWash(&s) == 0);
    s.bloodDirty = 1;
    RAZOR_CHECK(razorWash(&s) == 1 && s.bloodDirty == 0);
    razorReset(&s, 777u);
    {
        int cnt = 0;
        for (int i = 0; i < 200; i++) if (razorTryWitness(&s)) cnt++;
        RAZOR_CHECK(cnt == 61 && s.bloodDirty == 1);
    }
    razorReset(&s, 6u);
    for (int i = 0; i < 8; i++) {
        razorCut(&s, 100.0f, &fl);
        if (i < 7) razorTick(&s, 1.2f, &fl);
    }
    RAZOR_CHECK(s.cuts == 8);
    RAZOR_CHECK(razorMeleeFactor(&s) == 1.10f && razorRouletteDelta(&s) == -10);
    razorReset(&s, 6u);
    razorCut(&s, 100.0f, &fl);
    razorTick(&s, 1.2f, &fl);
    razorCut(&s, 100.0f, &fl);
    RAZOR_CHECK(razorMeleeFactor(&s) == 1.0f && razorRouletteDelta(&s) == 0);
    razorTick(&s, 1.2f, &fl);
    razorCut(&s, 100.0f, &fl);
    RAZOR_CHECK(s.cuts == 3 && razorMeleeFactor(&s) == 1.10f);
    razorReset(&s, 7u);
    RAZOR_CHECK(razorChannelFactor(&s) == 1.0f && razorAimFactor(&s) == 1.0f);
    RAZOR_CHECK(razorJitterFactor(&s) == 1.0f);
    s.tremor = 0.5f;
    RAZOR_CHECK(razorChannelFactor(&s) > 0.924f && razorChannelFactor(&s) < 0.926f);
    RAZOR_CHECK(razorAimFactor(&s) == 0.875f);
    RAZOR_CHECK(razorJitterFactor(&s) > 1.299f && razorJitterFactor(&s) < 1.301f);
    s.tremor = 1.0f;
    RAZOR_CHECK(razorChannelFactor(&s) > 0.849f && razorChannelFactor(&s) < 0.851f);
    RAZOR_CHECK(razorAimFactor(&s) == 0.75f);
    RAZOR_CHECK(razorJitterFactor(&s) > 1.599f && razorJitterFactor(&s) < 1.601f);
    razorReset(&s, 8u);
    s.cuts = -5; s.scar = -1; s.tremor = 2.0f; s.bleedT = 99.0f;
    s.bleedStacks = 9; s.bloodDirty = 7; s.cutN = 99; s.cdT = -2.0f;
    razorClampState(&s);
    RAZOR_CHECK(s.cuts == 0 && s.scar == 0 && s.tremor == 1.0f);
    RAZOR_CHECK(s.bleedT == kRazorBleedSek && s.bleedStacks == 3 && s.bloodDirty == 0);
    RAZOR_CHECK(s.cutN == kRazorRingSize && s.cdT == 0.0f);
#undef RAZOR_CHECK
}

#endif // GTA_RAZOR_H
