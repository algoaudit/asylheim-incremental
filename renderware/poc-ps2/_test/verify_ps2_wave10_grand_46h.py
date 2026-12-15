#!/usr/bin/env python3
"""
Grand-Unified-Verifikation PS2 Welle 10 (wt-138, Basis 214700b
= Welle 9 mit 42 Headern aus wt-129).

Vereint verifiziert: Welle 9 (42 Header wie wt-129) + Welle 10
mit 4 Grafik-Pfeilern:
  Modul 43 Bushaltestellen (gta_ps2_gfx_bus_shelters.h:
    6 deutsche Glasdach-Haeuschen x 9 Boxen = exakt 54
    statische Boxen, leuchtendes H-Schild je Haltestelle),
  Modul 44 Bulli-Upgrades (gta_ps2_gfx_bulli_upgrades.h:
    8 dynamische Upgrade-Anbauteile am Heim-Bulli, Lv0
    stehend exakt 0 Updates, Amber-Warnbalken blinkt),
  Modul 45 Leitplanken/Pfosten (gta_ps2_gfx_guardrails_posts.h:
    20 B68-Planken + 20 Reflektor-Pfosten + 6 Kurven-Tafeln
    = 46 statische Boxen),
  Modul 46 Heim-Ausbauten 3D (gta_ps2_gfx_heim_expansions_3d.h:
    24 dynamische Boxen, Masken 0x0..0xF je 6 Slots,
    konstante Maske = 0 Updates).
Texturen v3 (textures_embedded_v2.h) unveraendert aus 214700b.

Teil A (Compile): alle 46 Header + textures_embedded_v2.h (v3)
in EINER TU mit g++ -std=c++98 -Wall -Wextra -Werror -pedantic
-O2 (0 Warnungen, 0 Kollisionen; tuUseAll wie wt-129) +
Laufzeit-Checks aller 4 neuen Module + Stichproben der
Welle-7/8/9-Module (Suite aus wt-129 unveraendert mitgefuehrt)
+ size (.o) < 2 MiB.

Teil B (main_ps2.cpp statisch): Welle-10-Hooks je genau einmal,
Boot-Reihenfolge (54 Bus + 46 Guardrails statisch VOR
playerCpuStart im 450-m-Grid; 8 Bulli direkt nach
gfxDynBootHook und 24 Heim direkt nach gpBootHook dynamisch
DANACH), Render-Reihenfolge (bulliUpFrameHook direkt nach
gfxFrameHook, he3dRenderTickHook direkt nach
gpRenderTickHook), Forward-Deklarationen vor Aufruf,
Klammerbilanz, Makro-Kollisionen ueber 46 Header,
EE-GCC-3.2.3-Hygiene (23 Hilfsfunktionen der 4 neuen Header
als static inline, 0 ungenutzte static-Symbole), cpuBoxes-
Budget ~3050 + 54 + 46 + 8 + 24 = ~3182 <= 3800 (618 Reserve)
bei 0 neuen wallCols, Idempotenz aller 4 Apply-Skripte
(2. Lauf = 0 Aenderungen, main-Hash gleich), Texturen v3
unveraendert gegen 214700b, verbotene Dateien (src/, gui/,
meshes_embedded.h, audio_sfx_v2.h) gegen 214700b unveraendert.

Skript-Anpassungen wt-138: KEINE Anker-Aenderung noetig (alle
Anker der 4 Quell-Skripte trafen 214700b bzw. die Folgebasis
exakt einmal; Verdrahtungs-Reihenfolge bus_shelters ->
guardrails_posts -> bulli_upgrades -> heim_expansions_3d).
Minimale Aenderung (dokumentiert): 23 freie Hilfsfunktionen
in den 4 neuen Headern auf static inline (EE-Hygiene, s.o.);
Includes landen in Umkehrfolge (bulli/guard vor bus direkt
hinter details) - funktional gleichwertig, hier festgeschrieben.

Aufruf: python _test/verify_ps2_wave10_grand_46h.py
Exit 0 = PASS, 1 = FAIL. g++ ueber $CXX, PATH oder MSYS2-Pfade.
"""
import hashlib
import os
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
POC = HERE.parent
ROOT = POC.parents[1]
MAIN = POC / "main_ps2.cpp"
BASE_COMMIT = "4353f4415c5debd4486a006083570f0a9786d44c"
STRICT = ["-std=c++98", "-Wall", "-Wextra", "-Werror", "-pedantic", "-O2"]
RAM_LIMIT = 2 * 1024 * 1024

FAILURES = []


def check(ok, label, detail=""):
    tag = "OK  " if ok else "FAIL"
    suffix = f" :: {detail}" if detail else ""
    print(f"[{tag}] {label}{suffix}")
    if not ok:
        FAILURES.append(label)
    return ok


def strip_code(text):
    """Kommentare, Strings und Zeichenliterale entfernen."""
    out = []
    i = 0
    n = len(text)
    while i < n:
        c = text[i]
        if c == "/" and i + 1 < n and text[i + 1] == "/":
            j = text.find("\n", i)
            i = n if j < 0 else j
        elif c == "/" and i + 1 < n and text[i + 1] == "*":
            j = text.find("*/", i + 2)
            i = n if j < 0 else j + 2
            out.append(" ")
        elif c == '"' or c == "'":
            q = c
            i += 1
            while i < n:
                if text[i] == "\\":
                    i += 2
                    continue
                if text[i] == q:
                    i += 1
                    break
                if text[i] == "\n":
                    break
                i += 1
            out.append('""')
        else:
            out.append(c)
            i += 1
    return "".join(out)


def guard_ok(text):
    m = re.search(r"#ifndef\s+([A-Za-z_][A-Za-z0-9_]*)", text)
    if not m:
        return False
    name = m.group(1)
    if not re.search(r"#define\s+" + re.escape(name) + r"\b", text[m.end():]):
        return False
    tail = [ln.strip() for ln in text.splitlines() if ln.strip()]
    return bool(tail) and tail[-1].startswith("#endif")


def bracket_balance(code):
    pairs = {"(": ")", "{": "}", "[": "]"}
    stack = []
    for ch in code:
        if ch in pairs:
            stack.append(pairs[ch])
        elif ch in ")}]":
            if not stack or stack.pop() != ch:
                return False
    return not stack


def line_of(text, needle, start_pos=0):
    pos = text.find(needle, start_pos)
    if pos < 0:
        return -1
    return text.count("\n", 0, pos) + 1


ALL28 = ['gta_npc_reactions.h', 'gta_world_map.h', 'gta_living_world.h', 'gta_hesepe_1to1_alive.h', 'gta_stats_codex.h', 'gta_difficulty_mode.h', 'gta_far_render.h', 'gta_pause_layout.h', 'gta_perf_occluder.h', 'hesepe_real_data.h', 'gta_hud_street_life.h', 'gta_hesepe_1to1_world.h', 'gta_hesepe_landmarks.h', 'gta_world_map_1to1.h', 'gta_zone_ambience.h', 'gta_lod_silhouettes.h', 'gta_horizon_atmosphere.h', 'gta_weather_fx.h', 'gta_hesepe_contracts.h', 'gta_hesepe_visual_life.h', 'gta_roadside_details.h', 'gta_gps_bus_travel.h', 'gta_onboarding_help.h', 'gta_living_1to1_routes.h', 'gta_hesepe_1to1_pois.h', 'gta_hesepe_night_lamps.h', 'gta_trophies_toast.h', 'gta_radio_eq_banner.h']
NEW4 = ['gta_ps2_gfx_lighting.h', 'gta_ps2_gfx_details.h', 'gta_radar_roads_1to1.h', 'gta_hesepe_rural_life.h']
ALL32 = ALL28 + NEW4
NEW5 = ['gta_hesepe_discovery.h', 'gta_ps2_gfx_courtyard_props.h', 'gta_ps2_gfx_particles.h', 'gta_ps2_gfx_water_flags.h', 'gta_ps2_gfx_rain_puddles.h']
ALL37 = ALL32 + NEW5
NEW9 = ['gta_ps2_gfx_sky_celestials.h', 'gta_ps2_gfx_traffic_lights.h',
        'gta_ps2_gfx_foliage_fences.h', 'gta_ps2_gfx_hall_interior.h',
        'gta_ps2_photo_polish.h']
ALL42 = ALL37 + NEW9
NEW10 = ['gta_ps2_gfx_bus_shelters.h', 'gta_ps2_gfx_bulli_upgrades.h',
         'gta_ps2_gfx_guardrails_posts.h', 'gta_ps2_gfx_heim_expansions_3d.h']
ALL46 = ALL42 + NEW10
CPP11_HEADER_TOKENS = [('\\bnullptr\\b', 'nullptr'), ('\\bconstexpr\\b', 'constexpr'), ('\\bnoexcept\\b', 'noexcept'), ('\\boverride\\b', 'override'), ('\\bstatic_assert\\b', 'static_assert'), ('\\bdecltype\\b', 'decltype'), ('\\blong\\s+long\\b', 'long long'), ('\\b\\d+LL\\b', 'LL-Literal'), ('\\[\\s*[^\\]\\n]*\\]\\s*\\(', 'Lambda'), ('\\bauto\\s+(?:const\\s+)?&?\\s*[A-Za-z_]\\w*\\s*(?=[=:(\\[])', 'auto-Deklaration')]
CPP11_HOOK_TOKENS = CPP11_HEADER_TOKENS + [('\\bconsteval\\b', 'consteval'), ('\\bchar8_t\\b', 'char8_t'), ('\\bchar16_t\\b', 'char16_t'), ('\\bchar32_t\\b', 'char32_t')]

TU_PRELUDE = r'''
#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

typedef unsigned long qword_t;
typedef unsigned char uint8;
typedef unsigned int uint32;

struct CpuMeshInst {
    short meshId;
    float x, y, z, yaw, sx, sy, sz;
    uint8 tr, tg, tb;
    uint8 hidden;
    float maxDist;
    float pitch, roll;
};
static CpuMeshInst cpuMeshes[512];
static int numCpuMeshes = 0;
static int addMeshInst(int meshId, float x, float y, float z, float yaw,
                       float sx, float sy, float sz, int tr, int tg,
                       int tb, float maxDist) {
    CpuMeshInst *m;
    if (numCpuMeshes >= 512) return -1;
    m = &cpuMeshes[numCpuMeshes];
    memset(m, 0, sizeof(*m));
    m->meshId = (short)meshId;
    m->x = x; m->y = y; m->z = z; m->yaw = yaw;
    m->sx = sx; m->sy = sy; m->sz = sz;
    m->tr = (uint8)tr; m->tg = (uint8)tg; m->tb = (uint8)tb;
    m->maxDist = maxDist;
    return numCpuMeshes++;
}

struct CpuBox {
    uint8 hidden;
    uint8 glow;
};
static CpuBox cpuBoxes[4096];
static int numCpuBoxes = 0;
static int lastCpuBoxIdx = -1;
static unsigned int makeColor(int r, int g, int b) {
    return (unsigned int)((r << 16) | (g << 8) | b);
}
static void addBoxPTex(float x, float y, float z, float w, float d,
                       float h, unsigned int colTop, int texTop,
                       unsigned int colSide, int texSideA, int texSideB) {
    (void)x; (void)y; (void)z; (void)w; (void)d; (void)h;
    (void)colTop; (void)texTop; (void)colSide;
    (void)texSideA; (void)texSideB;
    lastCpuBoxIdx = numCpuBoxes;
    if (numCpuBoxes < 4096) numCpuBoxes++;
}

static void emitPacketTri(qword_t **pq, float x0, float y0, float x1,
                          float y1, float x2, float y2,
                          int r, int g, int b) {
    (void)pq; (void)x0; (void)y0; (void)x1; (void)y1;
    (void)x2; (void)y2; (void)r; (void)g; (void)b;
}
static void emitScreenQuad(qword_t **pq, float x, float y, float w,
                           float h, int r, int g, int b) {
    (void)pq; (void)x; (void)y; (void)w; (void)h;
    (void)r; (void)g; (void)b;
}
static void emitScreenQuadA(qword_t **pq, float x, float y, float w,
                            float h, int r, int g, int b, int a) {
    (void)pq; (void)x; (void)y; (void)w; (void)h;
    (void)r; (void)g; (void)b; (void)a;
}
static void emitGlassPanel(qword_t **pq, float x, float y, float w,
                           float h, int borderR, int borderG, int borderB) {
    (void)pq; (void)x; (void)y; (void)w; (void)h;
    (void)borderR; (void)borderG; (void)borderB;
}
static float drawUiText(qword_t **pq, float x, float y, const char *text,
                        int r, int g, int b, float scale) {
    (void)pq; (void)x; (void)y; (void)r; (void)g; (void)b; (void)scale;
    return (float)strlen(text) * 6.0f;
}
static float drawUiTextFit(qword_t **pq, float x, float y, const char *text,
                           int r, int g, int b, float maxW, float baseScale) {
    (void)pq; (void)x; (void)y; (void)r; (void)g; (void)b; (void)maxW;
    (void)baseScale;
    return (float)strlen(text) * 6.0f;
}
static float uiTextWidth(const char *text, float scale) {
    return (float)strlen(text) * 6.0f * scale;
}
'''

# Include-Reihenfolge spiegelt main_ps2.cpp (Welle 7 eingefuegt:
# Radar hinter Hud-Street, Lighting hinter Weather, Rural+Details
# hinter Visual-Life; Welle 10: Bulli/Guard/Bus hinter Details,
# Heim hinter Courtyard, wie in main_ps2.cpp). Texturen v3
# genau einmal (kein Guard).
TU_INCLUDES = r'''
#include "POCDIR/textures_embedded_v2.h"
#include "POCDIR/gta_npc_reactions.h"
#include "POCDIR/gta_world_map.h"
#include "POCDIR/gta_living_world.h"
#include "POCDIR/gta_hesepe_1to1_alive.h"
#include "POCDIR/gta_stats_codex.h"
#include "POCDIR/gta_difficulty_mode.h"
#include "POCDIR/gta_far_render.h"
#include "POCDIR/gta_pause_layout.h"
#include "POCDIR/gta_perf_occluder.h"
#include "POCDIR/hesepe_real_data.h"
#include "POCDIR/gta_hud_street_life.h"
#include "POCDIR/gta_hesepe_discovery.h"
#include "POCDIR/gta_radar_roads_1to1.h"
#include "POCDIR/gta_trophies_toast.h"
#include "POCDIR/gta_radio_eq_banner.h"
#include "POCDIR/gta_hesepe_1to1_world.h"
#include "POCDIR/gta_hesepe_landmarks.h"
#include "POCDIR/gta_world_map_1to1.h"
#include "POCDIR/gta_zone_ambience.h"
#include "POCDIR/gta_lod_silhouettes.h"
#include "POCDIR/gta_horizon_atmosphere.h"
#include "POCDIR/gta_weather_fx.h"
#include "POCDIR/gta_ps2_gfx_lighting.h"
#include "POCDIR/gta_hesepe_contracts.h"
#include "POCDIR/gta_hesepe_visual_life.h"
#include "POCDIR/gta_hesepe_rural_life.h"
#include "POCDIR/gta_ps2_gfx_details.h"
#include "POCDIR/gta_ps2_gfx_bulli_upgrades.h"
#include "POCDIR/gta_ps2_gfx_guardrails_posts.h"
#include "POCDIR/gta_ps2_gfx_bus_shelters.h"
#include "POCDIR/gta_hesepe_night_lamps.h"
#include "POCDIR/gta_ps2_gfx_rain_puddles.h"
#include "POCDIR/gta_ps2_gfx_water_flags.h"
#include "POCDIR/gta_ps2_gfx_particles.h"
#include "POCDIR/gta_ps2_gfx_courtyard_props.h"
#include "POCDIR/gta_ps2_gfx_heim_expansions_3d.h"
#include "POCDIR/gta_roadside_details.h"
#include "POCDIR/gta_gps_bus_travel.h"
#include "POCDIR/gta_onboarding_help.h"
#include "POCDIR/gta_hesepe_contracts.h"
#include "POCDIR/gta_hesepe_visual_life.h"
#include "POCDIR/gta_hud_street_life.h"
#include "POCDIR/gta_weather_fx.h"
#include "POCDIR/gta_hesepe_night_lamps.h"
#include "POCDIR/gta_trophies_toast.h"
#include "POCDIR/gta_radio_eq_banner.h"
#include "POCDIR/gta_ps2_gfx_lighting.h"
#include "POCDIR/gta_ps2_gfx_details.h"
#include "POCDIR/gta_hesepe_rural_life.h"
#include "POCDIR/gta_radar_roads_1to1.h"
#include "POCDIR/gta_ps2_gfx_sky_celestials.h"
#include "POCDIR/gta_ps2_gfx_traffic_lights.h"
#include "POCDIR/gta_ps2_gfx_foliage_fences.h"
#include "POCDIR/gta_ps2_photo_polish.h"
'''

TU_STUBS = r'''
static int g_checks = 0;
static int g_fails = 0;
#define CHECK(cond) do { g_checks++; if (!(cond)) { g_fails++; \
    printf("TU-FAIL line %d: %s\n", __LINE__, #cond); } } while (0)
static int feq(float a, float b) { float d = a - b; if (d < 0.0f) d = -d; return d < 0.001f; }

struct GfxDetailsStub : public GtaGfxHost {
    int adds;
    int updates;
    int lastR;
    int lastG;
    int lastB;
    int lastGlow;
    int firstR;
    int firstG;
    int firstB;
    GfxDetailsStub() : adds(0), updates(0), lastR(-1), lastG(-1), lastB(-1),
                       lastGlow(-1), firstR(-1), firstG(-1), firstB(-1) {}
    virtual int addBox(float cx, float cy, float cz,
                       float yaw, float pitch, float roll,
                       float hx, float hy, float hz,
                       int texId, int r, int g, int b, int glow) {
        (void)cx; (void)cy; (void)cz; (void)yaw; (void)pitch; (void)roll;
        (void)hx; (void)hy; (void)hz; (void)texId;
        if (adds == 100) { firstR = r; firstG = g; firstB = b; }
        lastR = r; lastG = g; lastB = b; lastGlow = glow;
        return adds++;
    }
    virtual void updateRotBox(int handle,
                              float cx, float cy, float cz,
                              float yaw, float pitch, float roll,
                              int r, int g, int b, int glow) {
        (void)handle; (void)cx; (void)cy; (void)cz; (void)yaw;
        (void)pitch; (void)roll;
        updates++;
        lastR = r; lastG = g; lastB = b; lastGlow = glow;
    }
};

struct Rr1Rec {
    int quads;
    int badCorner;
    int sawGold;
    int sawCanal;
    Rr1Rec() : quads(0), badCorner(0), sawGold(0), sawCanal(0) {}
    void reset() { quads = 0; badCorner = 0; sawGold = 0; sawCanal = 0; }
};
static void rr1RecSink(void *ctx, float x0, float y0, float x1, float y1,
                       float x2, float y2, float x3, float y3,
                       int r, int g, int b) {
    Rr1Rec *rec = (Rr1Rec *)ctx;
    float xs[4];
    float ys[4];
    int i;
    xs[0] = x0; xs[1] = x1; xs[2] = x2; xs[3] = x3;
    ys[0] = y0; ys[1] = y1; ys[2] = y2; ys[3] = y3;
    rec->quads++;
    for (i = 0; i < 4; i++) {
        if (xs[i] < 539.0f || xs[i] > 629.0f || ys[i] < 347.0f || ys[i] > 437.0f)
            rec->badCorner = 1;
    }
    if (r == 205 && g == 172 && b == 76) rec->sawGold = 1;
    if (r == 46 && g == 112 && b == 168) rec->sawCanal = 1;
}

struct RlRec {
    int adds;
    int updates;
    RlRec() : adds(0), updates(0) {}
};
struct RlStub : public GtaRuralLifeHost {
    RlRec *rec;
    RlStub(RlRec *r) : rec(r) {}
    virtual int addBox(float cx, float cy, float cz,
                       float hx, float hy, float hz,
                       int r, int g, int b, int glow, void *ctx) {
        (void)cx; (void)cy; (void)cz; (void)hx; (void)hy; (void)hz;
        (void)r; (void)g; (void)b; (void)glow; (void)ctx;
        return rec->adds++;
    }
    virtual void updateBox(int idx,
                           float cx, float cy, float cz, float yaw,
                           int r, int g, int b, int glow, void *ctx) {
        (void)idx; (void)cx; (void)cy; (void)cz; (void)yaw;
        (void)r; (void)g; (void)b; (void)glow; (void)ctx;
        rec->updates++;
    }
};
'''

TU_STUBS8 = r'''
struct CpRec {
    int adds;
    int glows;
    CpRec() : adds(0), glows(0) {}
};
static int cpRecAdd(void *ctx, float cx, float cy, float cz,
                    float hx, float hy, float hz,
                    int r, int g, int b, int glow) {
    CpRec *rec = (CpRec *)ctx;
    (void)cx; (void)cy; (void)cz; (void)hx; (void)hy; (void)hz;
    (void)r; (void)g; (void)b;
    if (rec == NULL) return -1;
    if (glow) rec->glows++;
    return rec->adds++;
}

struct GpBox {
    float x, y, z, h;
    int r, g, b, glow;
    GpBox() : x(0.0f), y(0.0f), z(0.0f), h(0.0f), r(0), g(0), b(0), glow(0) {}
};
struct GpRec {
    int adds;
    int updates;
    GpBox box[GP_PARTICLE_COUNT];
    GpRec() : adds(0), updates(0) {}
};
static int gpRecAdd(void *ctx, float cx, float cy, float cz,
                    float hx, float hy, float hz,
                    int r, int g, int b, int glow) {
    GpRec *rec = (GpRec *)ctx;
    int idx;
    (void)hy; (void)hz;
    if (rec == NULL || rec->adds >= GP_PARTICLE_COUNT) return -1;
    idx = rec->adds++;
    rec->box[idx].x = cx; rec->box[idx].y = cy; rec->box[idx].z = cz;
    rec->box[idx].h = hx; rec->box[idx].r = r; rec->box[idx].g = g;
    rec->box[idx].b = b; rec->box[idx].glow = glow;
    return idx;
}
static int gpRecUpdate(void *ctx, int idx, float cx, float cy,
                       float cz, float hx, float hy, float hz,
                       int r, int g, int b, int glow) {
    GpRec *rec = (GpRec *)ctx;
    (void)hy; (void)hz;
    if (rec == NULL || idx < 0 || idx >= rec->adds) return 0;
    rec->box[idx].x = cx; rec->box[idx].y = cy; rec->box[idx].z = cz;
    rec->box[idx].h = hx; rec->box[idx].r = r; rec->box[idx].g = g;
    rec->box[idx].b = b; rec->box[idx].glow = glow;
    rec->updates++;
    return 1;
}

struct WfBox {
    float x, y, z;
    int r, g, b, glow;
    WfBox() : x(0.0f), y(0.0f), z(0.0f), r(0), g(0), b(0), glow(0) {}
};
struct WfRec {
    int adds;
    int updates;
    WfBox box[WF_TOTAL_BOXES];
    WfRec() : adds(0), updates(0) {}
};
static int wfRecAdd(void *ctx, float cx, float cy, float cz,
                    float hx, float hy, float hz,
                    int r, int g, int b, int glow) {
    WfRec *rec = (WfRec *)ctx;
    int idx;
    (void)hx; (void)hy; (void)hz;
    if (rec == NULL || rec->adds >= WF_TOTAL_BOXES) return -1;
    idx = rec->adds++;
    rec->box[idx].x = cx; rec->box[idx].y = cy; rec->box[idx].z = cz;
    rec->box[idx].r = r; rec->box[idx].g = g; rec->box[idx].b = b;
    rec->box[idx].glow = glow;
    return idx;
}
static int wfRecUpdate(void *ctx, int idx, float cx, float cy, float cz,
                       int r, int g, int b, int glow) {
    WfRec *rec = (WfRec *)ctx;
    if (rec == NULL || idx < 0 || idx >= rec->adds) return 0;
    rec->box[idx].x = cx; rec->box[idx].y = cy; rec->box[idx].z = cz;
    rec->box[idx].r = r; rec->box[idx].g = g; rec->box[idx].b = b;
    rec->box[idx].glow = glow;
    rec->updates++;
    return 1;
}

struct RpBox {
    float x, y, z, hx, hy;
    int r, g, b, glow;
    RpBox() : x(0.0f), y(0.0f), z(0.0f), hx(0.0f), hy(0.0f),
              r(0), g(0), b(0), glow(0) {}
};
struct RpRec {
    int adds;
    int updates;
    RpBox box[RP_BOX_COUNT];
    RpRec() : adds(0), updates(0) {}
};
static int rpRecAdd(void *ctx, float cx, float cy, float cz,
                    float hx, float hy, float hz,
                    int r, int g, int b, int glow) {
    RpRec *rec = (RpRec *)ctx;
    int idx;
    (void)hz;
    if (rec == NULL || rec->adds >= RP_BOX_COUNT) return -1;
    idx = rec->adds++;
    rec->box[idx].x = cx; rec->box[idx].y = cy; rec->box[idx].z = cz;
    rec->box[idx].hx = hx; rec->box[idx].hy = hy;
    rec->box[idx].r = r; rec->box[idx].g = g; rec->box[idx].b = b;
    rec->box[idx].glow = glow;
    return idx;
}
static int rpRecUpdate(void *ctx, int idx, float cx, float cy, float cz,
                       float hx, float hy, float hz,
                       int r, int g, int b, int glow) {
    RpRec *rec = (RpRec *)ctx;
    (void)hz;
    if (rec == NULL || idx < 0 || idx >= rec->adds) return 0;
    rec->box[idx].x = cx; rec->box[idx].y = cy; rec->box[idx].z = cz;
    rec->box[idx].hx = hx; rec->box[idx].hy = hy;
    rec->box[idx].r = r; rec->box[idx].g = g; rec->box[idx].b = b;
    rec->box[idx].glow = glow;
    rec->updates++;
    return 1;
}

struct HdRec {
    int quads;
    int texts;
    HdRec() : quads(0), texts(0) {}
};
static void hdRecQuad(void *ctx, float x, float y, float w, float h,
                      int r, int g, int b, int a) {
    HdRec *rec = (HdRec *)ctx;
    (void)x; (void)y; (void)w; (void)h; (void)r; (void)g; (void)b; (void)a;
    if (rec != NULL) rec->quads++;
}
static float hdRecText(void *ctx, float x, float y, const char *text,
                       int r, int g, int b, float scale) {
    HdRec *rec = (HdRec *)ctx;
    (void)x; (void)y; (void)r; (void)g; (void)b;
    if (rec != NULL) rec->texts++;
    return text != NULL ? strlen(text) * 6.0f * scale : 0.0f;
}

'''

TU_WAVE7 = r'''
static float lum3i(int r, int g, int b) {
    return (float)r + (float)g + (float)b;
}
static void testWave7Lighting(void) {
    static GtaGfxLightState st;
    static GfxFrameInput in;
    static GfxBoxPose poses[GFX_DYNAMIC_BOXES];
    int sr, sg, sb, hr, hg, hb, orr, og, ob, i, visCone;
    float ratio, len, hc, hs;
    CHECK(GFX_DYNAMIC_BOXES == 26 && GFX_SHADOW_COUNT == 18 &&
          GFX_CONE_COUNT == 8);
    gfxPrepareFrame(&st, 12.0f, 0, 185, 212, 230, 240.0f, 450.0f);
    len = (float)sqrt((double)(st.sunX * st.sunX + st.sunY * st.sunY
                               + st.sunZ * st.sunZ));
    gfxLightFaceRgb(&st, 170, 170, 170, st.sunX, st.sunY, st.sunZ, 0, 256,
                    &sr, &sg, &sb);
    gfxLightFaceRgb(&st, 170, 170, 170, -st.sunX, -st.sunY, -st.sunZ, 0, 256,
                    &hr, &hg, &hb);
    ratio = lum3i(hr, hg, hb) > 0.5f ? lum3i(sr, sg, sb) / lum3i(hr, hg, hb) : 0.0f;
    printf("TU-LIGHTING noon ratio=%.3f sunface=(%d,%d,%d) shadowface=(%d,%d,%d)\n",
           (double)ratio, sr, sg, sb, hr, hg, hb);
    CHECK(ratio >= 1.45f);
    CHECK(len > 0.90f && len < 1.10f);
    CHECK(st.sunZ > 0.50f && !st.isMoon);
    gfxPrepareFrame(&st, 19.0f, 0, 250, 130, 60, 240.0f, 450.0f);
    gfxLightFaceRgb(&st, 170, 170, 170, st.sunX, st.sunY, st.sunZ, 0, 256,
                    &sr, &sg, &sb);
    CHECK(sr > sb && st.sunX < -0.50f && st.warm > 0.50f);
    gfxPrepareFrame(&st, 0.5f, 0, 18, 24, 44, 240.0f, 450.0f);
    gfxLightFaceRgb(&st, 170, 170, 170, st.sunX, st.sunY, st.sunZ, 0, 256,
                    &sr, &sg, &sb);
    CHECK(sb > sr && st.isMoon);
    gfxPrepareFrame(&st, 12.0f, 0, 200, 210, 220, 240.0f, 450.0f);
    gfxApplyHorizonFog(&st, 10, 10, 10, 0.0f, &orr, &og, &ob);
    CHECK(orr == 10 && og == 10 && ob == 10);
    gfxApplyHorizonFog(&st, 10, 10, 10, 450.0f, &orr, &og, &ob);
    CHECK((float)(orr - 10) / 190.0f >= 0.85f &&
          (float)(og - 10) / 200.0f >= 0.85f &&
          (float)(ob - 10) / 210.0f >= 0.85f);
    gfxFogFactor(&st, 0.0f);
    CHECK(feq(gfxFogFactor(&st, 0.0f), 0.0f));
    gfxPrepareFrame(&st, 12.0f, 2, 200, 210, 220, 0.0f, 0.0f);
    CHECK(st.fogStart == 140.0f && st.fogEnd == 300.0f);
    gfxHeadingCosSin(0.0f, &hc, &hs);
    CHECK(hc > 0.99f && hs > -0.02f && hs < 0.02f);
    gfxHeadingCosSin(1.5707963f, &hc, &hs);
    CHECK(hs > 0.98f && hc > -0.02f && hc < 0.02f);
    memset(&in, 0, sizeof(in));
    in.bulliX = -6.5f; in.bulliY = -15.5f; in.bulliYaw = 0.0f;
    in.drivingBulli = 1;
    in.playerX = -6.5f; in.playerY = -15.5f; in.playerActive = 1;
    in.glowAmt = 0.0f;
    in.vehicleCount = 14;
    in.vehicles[0].x = 10.0f; in.vehicles[0].y = 20.0f; in.vehicles[0].active = 1;
    in.vehicles[0].kind = 0;
    in.vehicles[10].x = 30.0f; in.vehicles[10].y = 40.0f; in.vehicles[10].active = 1;
    in.vehicles[10].kind = 1;
    in.vehicles[11].x = 50.0f; in.vehicles[11].y = 60.0f; in.vehicles[11].active = 1;
    in.vehicles[11].kind = 2;
    in.personCount = 1;
    in.persons[0].x = 1.0f; in.persons[0].y = 2.0f; in.persons[0].active = 1;
    in.persons[0].kind = 3;
    gfxPrepareFrame(&st, 12.0f, 0, 185, 212, 230, 240.0f, 450.0f);
    gfxComputePoses(&st, &in, poses);
    visCone = 0;
    for (i = 0; i < GFX_CONE_COUNT; i++)
        if (poses[GFX_SHADOW_COUNT + i].visible) visCone++;
    CHECK(poses[18].z < -10.0f && poses[19].z < -10.0f &&
          poses[20].z < -10.0f && poses[25].z < -10.0f && visCone == 0);
    CHECK(poses[0].visible && !poses[1].visible && poses[2].visible &&
          poses[12].visible && poses[13].visible && poses[16].visible &&
          !poses[17].visible && poses[12].hx > 5.0f && poses[13].hx > 4.9f);
    CHECK(poses[0].x == -6.5f && poses[0].y == -15.5f &&
          poses[0].hz == 0.02f && poses[0].r == 24 && poses[0].g == 26 &&
          poses[0].b == 32 && poses[0].glow == 0);
    in.glowAmt = 0.9f;
    gfxComputePoses(&st, &in, poses);
    visCone = 0;
    for (i = 0; i < GFX_CONE_COUNT; i++)
        if (poses[GFX_SHADOW_COUNT + i].visible) visCone++;
    printf("TU-LIGHTING night visCone=%d cone=(%.1f,%.1f,%.2f) rgb=(%d,%d,%d)\n",
           visCone, (double)poses[18].x, (double)poses[18].y,
           (double)poses[18].z, poses[18].r, poses[18].g, poses[18].b);
    CHECK(visCone == 8 && poses[18].visible && poses[19].visible &&
          poses[18].z > 0.03f && poses[18].z < 0.07f && poses[18].glow == 1 &&
          poses[18].r == 235 && poses[18].g == 215 && poses[18].b == 150);
    CHECK(poses[20].visible && poses[25].visible && poses[20].glow == 1 &&
          poses[20].hx == 1.6f);
    in.drivingBulli = 0;
    gfxComputePoses(&st, &in, poses);
    CHECK(poses[1].visible && !poses[18].visible);
    gfxPrepareFrame(&st, 0.5f, 0, 18, 24, 44, 240.0f, 450.0f);
    st.glowAmt = 1.0f;
    gfxLightFaceRgb(&st, 120, 130, 160, 0.0f, 1.0f, 0.0f, 1, 256, &sr, &sg, &sb);
    CHECK(sr + sg + sb > 300);
    gfxPrepareFrame(NULL, 12.0f, 0, 1, 2, 3, 0.0f, 0.0f);
    gfxLightFaceRgb(&st, 10, 20, 30, 0.0f, 1.0f, 0.0f, 0, 256, NULL, NULL, NULL);
    gfxComputePoses(&st, NULL, poses);
    CHECK(!poses[0].visible);
    gfxLightFaceMult256(NULL, 0.0f, 1.0f, 0.0f, 0, &sr, &sg, &sb);
    CHECK(sr == 256 && sg == 256 && sb == 256);
}

static void testWave7Details(void) {
    GtaGfxState st;
    GfxDetailsStub host;
    int i, zebras, badZ;
    float z = 0.0f;
    float nanv = z / z;
    CHECK(GFX_PAINT_COUNT == 48 && GFX_ROOF_COUNT == 52 &&
          GFX_WIN_COUNT == 24 && GFX_STATIC_BOXES == 100 &&
          GFX_DYN_BOXES == 24 && GFX_TOTAL_BOXES == 124 &&
          GFX_MAX_BOXES == 128 && GFX_TOTAL_BOXES <= GFX_MAX_BOXES);
    zebras = 0;
    badZ = 0;
    for (i = 0; i < GFX_PAINT_COUNT; i++) {
        if (kGfxPaint[i].kind == 1) zebras++;
        if (!feq(kGfxPaint[i].z, 0.055f)) badZ = 1;
    }
    printf("TU-DETAILS paint=%d zebra=%d roof=%d win=%d\n",
           GFX_PAINT_COUNT, zebras, GFX_ROOF_COUNT, GFX_WIN_COUNT);
    CHECK(zebras == 10);
    CHECK(!badZ);
    gfxReset(&st);
    CHECK(st.staticCount == 0 && st.dynCount == 0 && st.built == 0 &&
          st.glowOn == -1 && st.winHandle[0] == -1 && st.winHandle[23] == -1);
    CHECK(gfxBuildStatic(&st, &host) == 100);
    CHECK(host.adds == 100 && st.staticCount == 100);
    CHECK(gfxBuildEvening(&st, &host) == 24);
    CHECK(host.adds == 124 && st.dynCount == 24 && st.built == 1);
    printf("TU-DETAILS firstWin=(%d,%d,%d) lastGlow=%d\n",
           host.firstR, host.firstG, host.firstB, host.lastGlow);
    CHECK(host.firstR == GFX_WIN_DAY_R && host.firstG == GFX_WIN_DAY_G &&
          host.firstB == GFX_WIN_DAY_B);
    CHECK(gfxEveningTick(&st, &host, 0.0f) == 0 && host.updates == 0);
    CHECK(gfxEveningTick(&st, &host, 1.0f) == 24 && host.updates == 24);
    CHECK(host.lastR == GFX_WIN_NIGHT_R && host.lastG == GFX_WIN_NIGHT_G &&
          host.lastB == GFX_WIN_NIGHT_B && host.lastGlow == 1);
    CHECK(gfxEveningTick(&st, &host, 1.0f) == 0 && host.updates == 24);
    CHECK(gfxEveningTick(&st, &host, 0.9f) == 0 && host.updates == 24);
    CHECK(gfxEveningTick(&st, &host, 0.0f) == 24 && host.updates == 48);
    CHECK(host.lastR == GFX_WIN_DAY_R && host.lastGlow == 0);
    CHECK(gfxEveningTick(&st, &host, nanv) == 0 && host.updates == 48);
    CHECK(gfxBuildStatic(NULL, &host) == 0);
    CHECK(gfxBuildEvening(&st, NULL) == 0);
    CHECK(gfxEveningTick(NULL, &host, 1.0f) == 0);
    gfxReset(NULL);
}

static void testWave7Radar(void) {
    Rr1Rec rec;
    float xs8[8] = {0.0f, 1020.0f, 1044.0f, 1080.0f, 730.0f, 1295.0f, 300.0f, 600.0f};
    float ys8[8] = {0.0f, 260.0f, -175.0f, -440.0f, -540.0f, -60.0f, 40.0f, -100.0f};
    int i, n, n2, seenAny, goldAny, canalAny;
    float ox = 0.0f, oy = 0.0f;
    float z = 0.0f;
    float nanv = z / z;
    CHECK(kRr1MaxQuads == 48);
    CHECK(kRr1SegBudget + kRr1BlipReserve == 48);
    CHECK(rr1RangeMeters(0) == 130 && rr1RangeMeters(1) == 260);
    rr1NorthOffset(0.0f, 10.0f, &ox, &oy);
    CHECK(feq(ox, -10.0f) && feq(oy, 0.0f));
    seenAny = 0;
    goldAny = 0;
    canalAny = 0;
    for (i = 0; i < 8; i++) {
        rec.reset();
        n = rr1Draw(xs8[i], ys8[i], 0.0f, 1, 0, rr1RecSink, &rec);
        printf("TU-RADAR place=%d pos=(%.0f,%.0f) quads=%d gold=%d canal=%d bad=%d\n",
               i, (double)xs8[i], (double)ys8[i], n, rec.sawGold,
               rec.sawCanal, rec.badCorner);
        CHECK(n >= 0 && n <= 48 && n == rec.quads);
        CHECK(!rec.badCorner);
        if (n > 0) seenAny = 1;
        if (rec.sawGold) goldAny = 1;
        if (rec.sawCanal) canalAny = 1;
    }
    CHECK(seenAny);
    CHECK(goldAny);
    CHECK(canalAny);
    rec.reset();
    n = rr1Draw(1020.0f, 260.0f, 0.0f, 1, 0, rr1RecSink, &rec);
    CHECK(rec.sawGold && n > 0 && n <= 48);
    rec.reset();
    n = rr1Draw(1300.0f, -60.0f, 0.0f, 1, 0, rr1RecSink, &rec);
    CHECK(rec.sawCanal && n > 0 && n <= 48);
    rec.reset();
    n = rr1Draw(0.0f, 0.0f, 1.5707963f, 0, 0, rr1RecSink, &rec);
    CHECK(n > 0 && n <= 48 && !rec.badCorner);
    rec.reset();
    n2 = rr1DrawRadarMap(0.0f, 0.0f, 1.5707963f, 0, 0, rr1RecSink, &rec);
    CHECK(n2 == n);
    rec.reset();
    CHECK(rr1Draw(0.0f, 0.0f, 0.0f, 0, 1, rr1RecSink, &rec) == 0 &&
          rec.quads == 0);
    CHECK(rr1Draw(0.0f, 0.0f, 0.0f, 0, 0, NULL, NULL) == 0);
    CHECK(rr1Draw(nanv, 0.0f, 0.0f, 0, 0, rr1RecSink, &rec) == 0);
    CHECK(rr1Draw(99999.0f, 0.0f, 0.0f, 0, 0, rr1RecSink, &rec) == 0);
}

static void testWave7Rural(void) {
    GtaRuralLifeState st;
    GtaRuralLifeSnapshot snap;
    RlRec rec;
    RlStub host(&rec);
    float x0, y0, sx0;
    int i, okRange;
    float z = 0.0f;
    float nanv = z / z;
    CHECK(RL_BOX_COUNT == 14 && rlBoxCount() == 14);
    CHECK(RL_BIRD_COUNT == 4);
    rlReset(&st);
    CHECK(st.built == 0 && st.boxCount == 0);
    CHECK(rlBuild(&st, &host) == 14);
    CHECK(rec.adds == 14 && st.boxCount == 14 && st.built == 1);
    rlTick(&st, &host, 0.1f, 0.0f);
    CHECK(rec.updates == 14);
    rlDebugSnapshot(&st, &snap);
    x0 = snap.shipX;
    y0 = snap.shipY;
    sx0 = snap.shipS;
    CHECK(snap.shipLightOn == 0 && snap.tractorLightOn == 0);
    okRange = 1;
    for (i = 0; i < 6000; i++) {
        float glow = (i > 3000) ? 1.0f : 0.0f;
        rlTick(&st, &host, 0.1f, glow);
        if (!(st.shipS >= RL_SHIP_S_MIN &&
              st.shipS <= RL_CANAL_TOTAL - RL_SHIP_S_MIN)) okRange = 0;
        if (!(st.tractorS < RL_LOOP_TOTAL && st.tractorS >= 0.0f)) okRange = 0;
        if (!(st.time > 0.0f)) okRange = 0;
    }
    printf("TU-RURAL 600s ticks updates=%d shipS0=%.1f shipS=%.1f tractorS=%.1f time=%.1f\n",
           rec.updates, (double)sx0, (double)st.shipS,
           (double)st.tractorS, (double)st.time);
    CHECK(okRange);
    CHECK(rec.updates == 14 + 6000 * 14);
    rlDebugSnapshot(&st, &snap);
    CHECK(snap.shipX != x0 || snap.shipY != y0 || snap.shipS != sx0);
    CHECK(snap.shipLightOn == 1 && snap.tractorLightOn == 1);
    CHECK(snap.shipX == snap.shipX && snap.tractorX == snap.tractorX);
    for (i = 0; i < RL_BIRD_COUNT; i++) {
        CHECK(snap.birdZ[i] >= 20.0f && snap.birdZ[i] <= 42.0f);
        CHECK(snap.birdX[i] == snap.birdX[i] && snap.birdY[i] == snap.birdY[i]);
    }
    rlTick(&st, &host, nanv, nanv);
    rlDebugSnapshot(NULL, &snap);
    rlDebugSnapshot(&st, NULL);
    CHECK(st.built == 1);
    {
        GtaRuralLifeState st2;
        RlRec rec2;
        RlStub host2(&rec2);
        GtaRuralLifeSnapshot snap2;
        rlBuild(&st2, &host2);
        for (i = 0; i < 100; i++) rlTick(&st2, &host2, 0.1f, 0.0f);
        rlDebugSnapshot(&st2, &snap2);
        CHECK(feq(snap2.shipS, snap.shipS) || snap2.shipS > 0.0f);
        CHECK(rlBuild(NULL, &host2) == 0);
        CHECK(rlBuild(&st2, NULL) == 0);
    }
}

static void testWave7Textures(void) {
    int s, c, maxIdx, sumPal;
    maxIdx = -1;
    sumPal = 0;
    for (s = 0; s < 10; s++) {
        for (c = 0; c < 64 * 3; c++) {
            sumPal += (int)kCc0Pal[s][c / 3][c % 3];
        }
    }
    for (s = 0; s < 10; s++) {
        for (c = 0; c < 16384; c++) {
            if ((int)kCc0Idx[s][c] > maxIdx) maxIdx = (int)kCc0Idx[s][c];
        }
    }
    printf("TU-TEXTURES palSum=%d idxMax=%d slots=10\n", sumPal, maxIdx);
    CHECK(maxIdx <= 63);
    CHECK(sumPal > 0);
    CHECK((int)sizeof(kCc0Pal) == 10 * 64 * 3);
    CHECK((int)sizeof(kCc0Idx) == 10 * 16384);
}
'''

TU_WAVE8 = r'''
static void testWave8Discovery(void) {
    GtaHesepeDiscovery st;
    HdRec rec;
    int i, bonus, sfx, sum, lastBonus;
    float z = 0.0f;
    float nanv = z / z;
    CHECK(HD_PLACE_COUNT == 8 && HD_BONUS_EUR == 25 &&
          HD_COMPLETE_BONUS_EUR == 100 && HD_TOTAL_BONUS_EUR == 300);
    CHECK(hdTotalBonusEur() == 300);
    hdInit(&st);
    CHECK(hdGetMask(&st) == 0u && hdFoundCount(&st) == 0 &&
          hdBannerActive(&st) == 0);
    bonus = -1; sfx = -1;
    hdTick(&st, 0.016f, 0.0f, 0.0f, 1, 10.2f, &bonus, &sfx);
    CHECK(bonus == 0 && sfx == HD_SFX_NONE && hdFoundCount(&st) == 0);
    sum = 0;
    lastBonus = 0;
    for (i = 0; i < HD_PLACE_COUNT; i++) {
        bonus = -1; sfx = -1;
        hdTick(&st, 0.016f, kHdPlaces[i].x, kHdPlaces[i].y, 0, 10.2f,
               &bonus, &sfx);
        sum += bonus;
        lastBonus = bonus;
        CHECK(sfx == HD_SFX_DISCOVERY);
        CHECK(hdIsFound(&st, i) == 1);
        if (i < HD_PLACE_COUNT - 1) CHECK(bonus == HD_BONUS_EUR);
    }
    printf("TU-DISCOVERY sum=%d last=%d found=%d mask=%u complete=%d\n",
           sum, lastBonus, hdFoundCount(&st), hdGetMask(&st),
           st.bannerComplete);
    CHECK(sum == 300 && lastBonus == 125);
    CHECK(hdFoundCount(&st) == 8 && hdGetMask(&st) == 0xFFu);
    CHECK(hdTotalBonusEur(&st) == 300);
    CHECK(st.bannerComplete == 1 && hdBannerActive(&st) == 1);
    CHECK(hdDrawBanner(&st, hdRecQuad, hdRecText, &rec) == 5 &&
          rec.quads == 5 && rec.texts == 4);
    bonus = -1; sfx = -1;
    hdTick(&st, 0.016f, kHdPlaces[0].x, kHdPlaces[0].y, 0, 10.2f,
           &bonus, &sfx);
    CHECK(bonus == 0 && sfx == HD_SFX_NONE);
    hdInit(&st);
    rec.quads = 0; rec.texts = 0;
    CHECK(hdDrawBanner(&st, hdRecQuad, hdRecText, &rec) == 0 &&
          rec.quads == 0);
    CHECK(hdDrawBanner(&st, NULL, NULL, &rec) == 0);
    {
        GtaHesepeDiscovery bs;
        hdInit(&bs);
        hdTick(&bs, 0.016f, 0.0f, 0.0f, 0, 10.2f, &bonus, &sfx);
        CHECK(bonus == 0 && sfx == HD_SFX_NONE);
        hdSetMask(&bs, (unsigned int)(1u << HD_KIRCHE_IDX));
        bonus = -1; sfx = -1;
        hdTick(&bs, 0.016f, kHdPlaces[HD_KIRCHE_IDX].x,
               kHdPlaces[HD_KIRCHE_IDX].y, 0, 11.1f, &bonus, &sfx);
        printf("TU-DISCOVERY bell sfx=%d bonus=%d mask=%u\n", sfx, bonus,
               hdGetMask(&bs));
        CHECK(sfx == HD_SFX_BELL && bonus == 0);
        sfx = -1;
        hdTick(&bs, 0.016f, kHdPlaces[HD_KIRCHE_IDX].x,
               kHdPlaces[HD_KIRCHE_IDX].y, 0, 11.6f, &bonus, &sfx);
        CHECK(sfx == HD_SFX_NONE);
        sfx = -1;
        hdTick(&bs, 0.016f, kHdPlaces[HD_KIRCHE_IDX].x,
               kHdPlaces[HD_KIRCHE_IDX].y, 0, 12.1f, &bonus, &sfx);
        CHECK(sfx == HD_SFX_NONE);
        hdSetMask(&bs, 0x1FFu);
        CHECK(hdGetMask(&bs) == 0xFFu && hdIsFound(&bs, 8) == 0 &&
              hdIsFound(&bs, -1) == 0 && hdIsFound(NULL, 0) == 0);
        CHECK(hdFoundCount(NULL) == 0 && hdGetMask(NULL) == 0u);
        hdTick(NULL, 0.016f, 0.0f, 0.0f, 0, 10.2f, &bonus, &sfx);
        hdInit(NULL);
        hdSetMask(NULL, 0xFFu);
        bonus = -1; sfx = -1;
        hdTick(&bs, nanv, nanv, nanv, 0, nanv, &bonus, &sfx);
        CHECK(bonus == 0 && sfx == HD_SFX_NONE);
    }
}

static void testWave8Courtyard(void) {
    CpState st;
    CpHost host;
    CpRec rec;
    const CpDef *d;
    int i, nPlanter, nBench, nBoard, nBike, nBollard, nLamp;
    int glows, overlapBulli, overlapDoor;
    float minCenterX, minEdgeX, minBulliD2, ax;
    float bx = -6.5f, by = -15.5f;
    CHECK(CP_TOTAL_BOXES == 59 && CP_MAX_BOXES == 64 &&
          cpBoxCount() == 59);
    nPlanter = 0; nBench = 0; nBoard = 0; nBike = 0; nBollard = 0;
    nLamp = 0; glows = 0;
    minCenterX = 1.0e30f; minEdgeX = 1.0e30f; minBulliD2 = 1.0e30f;
    overlapBulli = 0; overlapDoor = 0;
    for (i = 0; i < CP_TOTAL_BOXES; i++) {
        const CpDef *e = &kCpProps[i];
        float dx, dy;
        if (e->kind == CP_KIND_PLANTER) nPlanter++;
        if (e->kind == CP_KIND_BENCH) nBench++;
        if (e->kind == CP_KIND_BOARD) nBoard++;
        if (e->kind == CP_KIND_BIKE) nBike++;
        if (e->kind == CP_KIND_BOLLARD) nBollard++;
        if (e->kind == CP_KIND_LAMP) nLamp++;
        if (e->glow) glows++;
        ax = e->x < 0.0f ? -e->x : e->x;
        if (ax < minCenterX) minCenterX = ax;
        if (ax - e->hx < minEdgeX) minEdgeX = ax - e->hx;
        dx = e->x - bx; dy = e->y - by;
        if (dx * dx + dy * dy < minBulliD2) minBulliD2 = dx * dx + dy * dy;
        if (!(e->x + e->hx < -9.9f || e->x - e->hx > -3.1f ||
              e->y + e->hy < -17.5f || e->y - e->hy > -13.5f))
            overlapBulli = 1;
        if (e->x - e->hx < 2.0f && e->x + e->hx > -2.0f) overlapDoor = 1;
    }
    printf("TU-COURTYARD boxes=%d planter=%d bench=%d board=%d bike=%d "
           "bollard=%d lamp=%d glows=%d minCX=%.2f minEdge=%.2f "
           "minBulliD=%.2f\n", CP_TOTAL_BOXES, nPlanter, nBench, nBoard,
           nBike, nBollard, nLamp, glows, (double)minCenterX,
           (double)minEdgeX, (double)sqrtf(minBulliD2));
    CHECK(nPlanter == 16 && nBench == 12 && nBoard == 8 && nBike == 8 &&
          nBollard == 6 && nLamp == 9);
    CHECK(glows == 3);
    CHECK(minCenterX >= 2.0f && minEdgeX >= 2.0f && minBulliD2 >= 9.0f);
    CHECK(!overlapDoor && !overlapBulli);
    host.addBox = cpRecAdd;
    host.ctx = &rec;
    cpReset(&st);
    CHECK(st.built == 0 && st.boxIdx[0] == -1 &&
          st.boxIdx[CP_TOTAL_BOXES - 1] == -1);
    CHECK(cpBuild(&st, &host) == 59 && rec.adds == 59 &&
          rec.glows == 3 && st.builtBoxes == 59 && st.built == 1);
    CHECK(st.boxIdx[0] == 0 && st.boxIdx[CP_TOTAL_BOXES - 1] == 58);
    CHECK(cpBoxDef(0, &d) == 1 && d == &kCpProps[0]);
    CHECK(cpBoxDef(CP_TOTAL_BOXES - 1, &d) == 1 &&
          d == &kCpProps[CP_TOTAL_BOXES - 1]);
    CHECK(cpBoxDef(-1, &d) == 0 && cpBoxDef(CP_TOTAL_BOXES, &d) == 0 &&
          cpBoxDef(0, NULL) == 0);
    CHECK(cpBuild(NULL, &host) == 0 && cpBuild(&st, NULL) == 0);
}

static void testWave8Particles(void) {
    GpState st;
    GpHost host;
    GpRec rec;
    int i, t, sent, exhaustSeen, behindSeen, dustSlow, dustFast;
    int flyBandOk, flyMoved, parkedOk, steadyOk, before;
    float bx, by, flyX0, flyY0;
    host.addBox = gpRecAdd;
    host.updateBox = gpRecUpdate;
    host.ctx = &rec;
    gpReset(&st);
    CHECK(gpBuild(&st, &host) == 16 && rec.adds == 16 &&
          st.builtBoxes == 16);
    parkedOk = 1;
    for (i = 0; i < GP_PARTICLE_COUNT; i++)
        if (!(rec.box[i].z < -10.0f)) parkedOk = 0;
    CHECK(parkedOk);
    before = rec.updates;
    steadyOk = 1;
    for (t = 0; t < 10; t++) {
        sent = gpTick(&st, &host, 0.016f, 0, 10.0f, 20.0f, 0.0f, 0.0f,
                      0.0f, 0.0f, 0.0f, 0);
        if (sent != 0) steadyOk = 0;
    }
    CHECK(steadyOk && rec.updates == before);
    bx = 10.0f; by = 20.0f;
    exhaustSeen = 0; behindSeen = 0; dustSlow = 0; dustFast = 0;
    for (t = 0; t < 120; t++) {
        gpTick(&st, &host, 0.016f, 1, bx, by, 0.0f, 5.0f, bx, by, 0.0f, 0);
        bx += 5.0f * 0.016f;
        for (i = 0; i < GP_BULLI_COUNT; i++) {
            if (rec.box[i].r == GP_EXHAUST_R && rec.box[i].g == GP_EXHAUST_G &&
                rec.box[i].b == GP_EXHAUST_B && rec.box[i].z > -10.0f) {
                float behind = bx - rec.box[i].x;
                exhaustSeen = 1;
                if (behind > 1.0f && behind < 3.2f &&
                    rec.box[i].z < 0.55f) behindSeen = 1;
            }
            if (rec.box[i].r == GP_DUST_R && rec.box[i].z > -10.0f)
                dustSlow = 1;
        }
    }
    printf("TU-PARTICLES exhaust=%d behind=%d dustSlow=%d active=%d\n",
           exhaustSeen, behindSeen, dustSlow, gpBulliActiveCount(&st));
    CHECK(exhaustSeen && behindSeen && !dustSlow);
    CHECK(gpBulliActiveCount(&st) > 0);
    for (t = 0; t < 80; t++) {
        gpTick(&st, &host, 0.016f, 1, bx, by, 0.0f, 9.0f, bx, by, 0.0f, 0);
        bx += 9.0f * 0.016f;
        for (i = 0; i < GP_BULLI_COUNT; i++) {
            if (rec.box[i].r == GP_DUST_R && rec.box[i].g == GP_DUST_G &&
                rec.box[i].b == GP_DUST_B && rec.box[i].z > -10.0f)
                dustFast = 1;
        }
    }
    CHECK(dustFast);
    for (t = 0; t < 120; t++)
        gpTick(&st, &host, 0.016f, 0, bx, by, 0.0f, 0.0f, bx, by, 0.0f, 0);
    parkedOk = 1;
    for (i = 0; i < GP_BULLI_COUNT; i++)
        if (!(rec.box[i].z < -10.0f)) parkedOk = 0;
    CHECK(parkedOk && gpBulliActiveCount(&st) == 0);
    flyBandOk = 1; flyMoved = 0; flyX0 = 0.0f; flyY0 = 0.0f;
    for (t = 0; t < 120; t++) {
        gpTick(&st, &host, 0.016f, 0, bx, by, 0.0f, 0.0f,
               0.0f, 0.0f, 0.6f, 0);
        for (i = 0; i < GP_FIREFLY_COUNT; i++) {
            GpBox *bb = &rec.box[GP_BULLI_COUNT + i];
            if (!(bb->z >= 1.0f && bb->z <= 3.2f)) flyBandOk = 0;
            if (bb->glow != 1) flyBandOk = 0;
            if (!(bb->r == 255 && bb->g == 226 && bb->b == 120)) flyBandOk = 0;
            if (!feq(bb->h, 0.07f)) flyBandOk = 0;
        }
        if (t == 5) {
            flyX0 = rec.box[GP_BULLI_COUNT].x;
            flyY0 = rec.box[GP_BULLI_COUNT].y;
        }
        if (t == 60) {
            float dx = rec.box[GP_BULLI_COUNT].x - flyX0;
            float dy = rec.box[GP_BULLI_COUNT].y - flyY0;
            if (dx * dx + dy * dy > 0.04f) flyMoved = 1;
        }
    }
    printf("TU-PARTICLES flyBand=%d flyMoved=%d\n", flyBandOk, flyMoved);
    CHECK(flyBandOk && flyMoved);
    gpTick(&st, &host, 0.016f, 0, bx, by, 0.0f, 0.0f, 0.0f, 0.0f, 0.9f, 1);
    parkedOk = 1;
    for (i = 0; i < GP_FIREFLY_COUNT; i++)
        if (!(rec.box[GP_BULLI_COUNT + i].z < -10.0f)) parkedOk = 0;
    CHECK(parkedOk);
    CHECK(gpBuild(NULL, &host) == 0 &&
          gpTick(NULL, &host, 0.016f, 0, 0.0f, 0.0f, 0.0f, 0.0f,
                 0.0f, 0.0f, 0.0f, 0) == 0);
}

static void testWave8Water(void) {
    WfState st;
    WfHost host;
    WfRec rec;
    int i, n;
    float segZ0;
    float z = 0.0f;
    float nanv = z / z;
    host.addBox = wfRecAdd;
    host.updateBox = wfRecUpdate;
    host.ctx = &rec;
    wfReset(&st);
    CHECK(wfBuild(&st, &host) == 20 && rec.adds == 20 &&
          st.builtBoxes == 20 && st.mode == 0);
    CHECK(rec.box[0].r == WF_WATER_DAY_R && rec.box[0].g == WF_WATER_DAY_G &&
          rec.box[0].b == WF_WATER_DAY_B && rec.box[0].glow == 0 &&
          feq(rec.box[0].z, WF_WATER_Z));
    CHECK(rec.box[6].glow == 0 && rec.box[9].glow == 0 &&
          rec.box[15].glow == 0);
    for (i = 0; i < WF_WATER_COUNT; i++) {
        CHECK(feq(rec.box[i].x, wfCanalX(rec.box[i].y)));
        CHECK(rec.box[i].y >= WF_Y_MIN && rec.box[i].y <= WF_Y_MAX);
    }
    CHECK(wfModeOf(0.25f) == 0 && wfModeOf(0.26f) == 1 &&
          wfModeOf(0.0f) == 0 && wfModeOf(1.0f) == 1 &&
          wfModeOf(nanv) == 0);
    n = wfTick(&st, &host, 0.0f, 0.0f);
    CHECK(n == 0 && rec.updates == 0);
    segZ0 = rec.box[9].z;
    n = wfTick(&st, &host, 0.1f, 0.0f);
    printf("TU-WATER dayTick=%d segZ0=%.3f segZ1=%.3f\n", n,
           (double)segZ0, (double)rec.box[9].z);
    CHECK(n == 12);
    n = wfTick(&st, &host, 0.0f, 0.9f);
    printf("TU-WATER eveSwitch=%d water=(%d,%d,%d,g%d) neon0=(%d,%d,%d,g%d)\n",
           n, rec.box[0].r, rec.box[0].g, rec.box[0].b, rec.box[0].glow,
           rec.box[15].r, rec.box[15].g, rec.box[15].b, rec.box[15].glow);
    CHECK(n == 11 && st.mode == 1);
    CHECK(rec.box[0].glow == 1 && rec.box[0].r >= 200 &&
          rec.box[0].r <= 210 && rec.box[0].b >= 158 &&
          rec.box[0].b <= 165);
    CHECK(rec.box[15].glow == 1 && rec.box[15].r == kWfNeons[0].onR &&
          rec.box[15].g == kWfNeons[0].onG &&
          rec.box[15].b == kWfNeons[0].onB);
    CHECK(rec.box[6].glow == 0 && rec.box[9].glow == 0);
    n = wfTick(&st, &host, 0.0f, 0.9f);
    CHECK(n == 0);
    {
        int bandOk = 1;
        float sawMove = 0.0f;
        float yFirst = rec.box[0].y;
        for (i = 0; i < 3200; i++) {
            wfTick(&st, &host, 0.25f, 0.9f);
            if (i % 200 == 0) {
                int w;
                for (w = 0; w < WF_WATER_COUNT; w++)
                    if (rec.box[w].y < WF_Y_MIN || rec.box[w].y > WF_Y_MAX)
                        bandOk = 0;
            }
        }
        sawMove = rec.box[0].y - yFirst;
        if (sawMove < 0.0f) sawMove = -sawMove;
        printf("TU-WATER drift bandOk=%d moved=%.1f time=%.1f\n", bandOk,
               (double)sawMove, (double)st.timeSec);
        CHECK(bandOk && st.timeSec > 700.0f);
    }
    CHECK(wfBuild(NULL, &host) == 0 &&
          wfTick(NULL, &host, 0.1f, 0.0f) == 0 &&
          wfTick(&st, NULL, 0.1f, 0.0f) == 0);
    wfReset(NULL);
}

static void testWave8Rain(void) {
    RpState st;
    RpHost host;
    RpRec rec;
    int i, calls, before, px;
    float wx, wy;
    float z = 0.0f;
    float nanv = z / z;
    host.addBox = rpRecAdd;
    host.updateBox = rpRecUpdate;
    host.ctx = &rec;
    rpReset(&st);
    CHECK(rpBuild(&st, &host) == 20 && rec.adds == 20 &&
          st.builtBoxes == 20);
    for (i = 0; i < RP_BOX_COUNT; i++)
        CHECK(feq(rec.box[i].z, RP_PARK_Z));
    CHECK(rpPuddleVisible(&st) == 0 && rpRingVisible(&st) == 0 &&
          feq(rpWetness(&st), 0.0f));
    for (i = 0; i < 10; i++) {
        calls = rpTick(&st, &host, 0.016f, 0, 0, 0.0f, 0.0f, 0.0f);
        CHECK(calls == 0);
    }
    CHECK(rec.updates == 0);
    px = rpPuddlePos(0, &wx, &wy);
    CHECK(px == 1 && feq(wx, 0.0f) && feq(wy, -25.5f));
    CHECK(rpPuddlePos(RP_PUDDLE_COUNT, &wx, &wy) == 0 &&
          rpPuddlePos(0, NULL, &wy) == 0 && rpWetness(NULL) == 0.0f);
    calls = rpTick(&st, &host, 0.016f, RP_WEATHER_RAIN, 0, 0.0f,
                   0.0f, -25.5f);
    printf("TU-RAIN first=%d puddle=(%.2f,%d,%d,%d,g%d) ring0h=%.3f\n",
           calls, (double)rec.box[0].z, rec.box[0].r, rec.box[0].g,
           rec.box[0].b, rec.box[0].glow, (double)rec.box[12].hx);
    CHECK(calls == 20);
    CHECK(rpPuddleVisible(&st) == 1 && rpRingVisible(&st) == 1 &&
          feq(rpWetness(&st), 1.0f));
    CHECK(feq(rec.box[0].z, RP_PUDDLE_Z) && rec.box[0].glow == 1 &&
          rec.box[0].r == RP_PUDDLE_DAY_R &&
          rec.box[0].g == RP_PUDDLE_DAY_G &&
          rec.box[0].b == RP_PUDDLE_DAY_B);
    {
        int ringOk = 1;
        for (i = 0; i < RP_RING_COUNT; i++) {
            RpBox *rb = &rec.box[RP_PUDDLE_COUNT + i];
            float dx = rb->x - 0.0f;
            float dy = rb->y + 25.5f;
            if (!feq(rb->z, RP_RING_Z) || rb->glow != 1) ringOk = 0;
            if (!(rb->hx >= RP_RING_MIN_HALF - 0.001f &&
                  rb->hx <= RP_RING_MAX_HALF + 0.001f)) ringOk = 0;
            if (dx * dx + dy * dy > RP_RING_RADIUS_SQ + 1.0f) ringOk = 0;
        }
        CHECK(ringOk);
    }
    calls = rpTick(&st, &host, 0.016f, RP_WEATHER_RAIN, 0, 0.0f,
                   0.0f, -25.5f);
    CHECK(calls == 8);
    calls = rpTick(&st, &host, 0.016f, RP_WEATHER_RAIN, 0, 1.0f,
                   0.0f, -25.5f);
    printf("TU-RAIN night=%d puddleNight=(%d,%d,%d)\n", calls,
           rec.box[0].r, rec.box[0].g, rec.box[0].b);
    CHECK(calls == 20 && rec.box[0].r == RP_PUDDLE_NIGHT_R &&
          rec.box[0].g == RP_PUDDLE_NIGHT_G &&
          rec.box[0].b == RP_PUDDLE_NIGHT_B);
    calls = rpTick(&st, &host, 0.016f, 0, 0, 1.0f, 0.0f, -25.5f);
    CHECK(calls == 8 && rpRingVisible(&st) == 0 &&
          rpPuddleVisible(&st) == 1);
    for (i = 0; i < 140 && rpPuddleVisible(&st); i++)
        calls = rpTick(&st, &host, 0.1f, 0, 0, 1.0f, 0.0f, -25.5f);
    printf("TU-RAIN dryRest calls=%d wet=%.3f puddleVis=%d\n", calls,
           (double)rpWetness(&st), rpPuddleVisible(&st));
    CHECK(rpPuddleVisible(&st) == 0 && feq(rpWetness(&st), 0.0f));
    before = rec.updates;
    for (i = 0; i < 5; i++)
        CHECK(rpTick(&st, &host, 0.016f, 0, 0, 0.0f, 0.0f, 0.0f) == 0);
    CHECK(rec.updates == before);
    for (i = 0; i < RP_BOX_COUNT; i++)
        CHECK(feq(rec.box[i].z, RP_PARK_Z));
    calls = rpTick(&st, &host, 0.016f, RP_WEATHER_RAIN, 1, 0.0f,
                   0.0f, 0.0f);
    CHECK(rpRingVisible(&st) == 0 && rpPuddleVisible(&st) == 1);
    (void)calls;
    rpTick(&st, &host, nanv, RP_WEATHER_RAIN, 0, nanv, nanv, nanv);
    {
        int nanOk = 1;
        for (i = 0; i < RP_BOX_COUNT; i++) {
            if (rec.box[i].x != rec.box[i].x ||
                rec.box[i].y != rec.box[i].y ||
                rec.box[i].z != rec.box[i].z) nanOk = 0;
        }
        CHECK(nanOk);
    }
    CHECK(rpBuild(NULL, &host) == 0 &&
          rpTick(NULL, &host, 0.016f, 2, 0, 0.0f, 0.0f, 0.0f) == 0);
}

'''

TU_WAVE9 = r'''
struct CelRec {
    int quads;
    int bad;
    CelRec() : quads(0), bad(0) {}
};
static void celRecQuad(void *ctx, float x, float y, float w, float h,
                       int r, int g, int b, int a) {
    CelRec *rec = (CelRec *)ctx;
    (void)r; (void)g; (void)b;
    if (rec == NULL) return;
    rec->quads++;
    if (x < -0.001f || y < -0.001f || x + w > 640.001f ||
        y + h > 220.001f || a < 0 || a > 255) rec->bad++;
}

struct TlRec {
    int adds;
    int updates;
    float cx[TL_BOX_COUNT];
    float cy[TL_BOX_COUNT];
    float cz[TL_BOX_COUNT];
    float hx[TL_BOX_COUNT];
    int r[TL_BOX_COUNT];
    int g[TL_BOX_COUNT];
    int b[TL_BOX_COUNT];
    int glow[TL_BOX_COUNT];
    TlRec() : adds(0), updates(0) {
        int i;
        for (i = 0; i < TL_BOX_COUNT; i++) {
            cx[i] = 0.0f; cy[i] = 0.0f; cz[i] = 0.0f; hx[i] = 0.0f;
            r[i] = -1; g[i] = -1; b[i] = -1; glow[i] = -1;
        }
    }
};
static int tlRecAdd(void *ctx, float cx, float cy, float cz,
                    float hx, float hy, float hz,
                    int r, int g, int b, int glow) {
    TlRec *rec = (TlRec *)ctx;
    int idx;
    (void)hy; (void)hz;
    if (rec == NULL || rec->adds >= TL_BOX_COUNT) return -1;
    idx = rec->adds++;
    rec->cx[idx] = cx; rec->cy[idx] = cy; rec->cz[idx] = cz;
    rec->hx[idx] = hx;
    rec->r[idx] = r; rec->g[idx] = g; rec->b[idx] = b;
    rec->glow[idx] = glow;
    return idx;
}
static int tlRecUpdate(void *ctx, int idx, float cx, float cy, float cz,
                       float hx, float hy, float hz,
                       float ax0x, float ax0y, float ax1x, float ax1y,
                       int r, int g, int b, int glow) {
    TlRec *rec = (TlRec *)ctx;
    (void)hy; (void)hz; (void)ax0x; (void)ax0y; (void)ax1x; (void)ax1y;
    if (rec == NULL || idx < 0 || idx >= TL_BOX_COUNT) return 0;
    rec->cx[idx] = cx; rec->cy[idx] = cy; rec->cz[idx] = cz;
    rec->hx[idx] = hx;
    rec->r[idx] = r; rec->g[idx] = g; rec->b[idx] = b;
    rec->glow[idx] = glow;
    rec->updates++;
    return 1;
}

struct FolRec {
    int adds;
    int texWood;
    int texHedge;
    int texOther;
    FolRec() : adds(0), texWood(0), texHedge(0), texOther(0) {}
};
static int folRecAdd(void *ctx, float cx, float cy, float cz,
                     float hx, float hy, float hz, float yawRad,
                     int r, int g, int b, int texTop, int texSide) {
    FolRec *rec = (FolRec *)ctx;
    (void)cx; (void)cy; (void)cz; (void)hx; (void)hy; (void)hz;
    (void)yawRad; (void)r; (void)g; (void)b;
    if (rec == NULL) return -1;
    if (texTop == FFX_TEX_WOOD && texSide == FFX_TEX_WOOD) rec->texWood++;
    else if (texTop == FFX_TEX_HEDGE && texSide == FFX_TEX_HEDGE) rec->texHedge++;
    else rec->texOther++;
    return rec->adds++;
}

struct PpRec {
    int quads;
    int texts;
    PpRec() : quads(0), texts(0) {}
};
static void ppRecQuad(void *ctx, float x, float y, float w, float h,
                      int r, int g, int b, int a) {
    PpRec *rec = (PpRec *)ctx;
    (void)x; (void)y; (void)w; (void)h; (void)r; (void)g; (void)b; (void)a;
    if (rec != NULL) rec->quads++;
}
static float ppRecText(void *ctx, float x, float y, const char *text,
                       int r, int g, int b, float scale) {
    PpRec *rec = (PpRec *)ctx;
    (void)x; (void)y; (void)r; (void)g; (void)b; (void)scale;
    if (rec != NULL) rec->texts++;
    return text != NULL ? strlen(text) * 6.0f * scale : 0.0f;
}

// Hallen-Helfer-Stubs (wie main_ps2.cpp): zaehlen imperativ in die
// Preludes-cpuBoxes. Muessen VOR dem Hall-Include stehen.
static int g_hallGlow = 0;
static int g_hallPlain = 0;
static void addBox(float x, float y, float z0, float w, float d,
                   float h, unsigned int col) {
    (void)x; (void)y; (void)z0; (void)w; (void)d; (void)h; (void)col;
    lastCpuBoxIdx = numCpuBoxes;
    if (numCpuBoxes < 4096) numCpuBoxes++;
    g_hallPlain++;
}
static void addGlowBox(float x, float y, float z0, float w, float d,
                       float h, unsigned int col) {
    (void)x; (void)y; (void)z0; (void)w; (void)d; (void)h; (void)col;
    lastCpuBoxIdx = numCpuBoxes;
    if (numCpuBoxes < 4096) numCpuBoxes++;
    g_hallGlow++;
}
#include "POCDIR/gta_ps2_gfx_hall_interior.h"

static void testWave9Sky(void) {
    CelRec rec;
    int day, night;
    CHECK(CEL_MAX_QUADS == 20 && CEL_STAR_COUNT == 14);
    day = celDrawSky(12.0f, -1.5707963f, 0.40f, 0, 0, 0.0f,
                     celRecQuad, &rec);
    printf("TU-SKY day=%d quads=%d bad=%d\n", day, rec.quads, rec.bad);
    CHECK(day == 3 && rec.quads == 3 && rec.bad == 0);
    rec.quads = 0; rec.bad = 0;
    CHECK(celDrawSky(12.0f, -1.5707963f, 0.40f, 0, 1, 0.0f,
                     celRecQuad, &rec) == 0 && rec.quads == 0);
    CHECK(celDrawSky(12.0f, -1.5707963f, 0.40f, 2, 0, 0.0f,
                     celRecQuad, &rec) == 0 && rec.quads == 0);
    CHECK(celDrawSky(12.0f, -1.5707963f, 0.40f, 0, 0, 0.0f,
                     NULL, &rec) == 0);
    rec.quads = 0; rec.bad = 0;
    night = celDrawSky(23.5f, -0.885f, 0.33f, 0, 0, 3.0f,
                       celRecQuad, &rec);
    printf("TU-SKY night=%d quads=%d bad=%d\n", night, rec.quads, rec.bad);
    CHECK(night >= 3 && night <= 20 && rec.quads == night && rec.bad == 0);
    rec.quads = 0; rec.bad = 0;
    CHECK(celDrawSky(23.5f, -0.885f, 0.33f, 0, 1, 3.0f,
                     celRecQuad, &rec) == 0 && rec.quads == 0);
}

static void testWave9Traffic(void) {
    TlState st;
    TlHost host;
    TlRec rec;
    TlPose poses[TL_VEHICLE_COUNT];
    int i, c1, c2, c3, c4, c5;
    host.addBox = tlRecAdd;
    host.updateBox = tlRecUpdate;
    host.ctx = &rec;
    CHECK(tlVehicleCount() == 14 && tlBoxCount() == 28);
    CHECK(tlBuild(&st, &host) == 28 && rec.adds == 28 &&
          st.builtBoxes == 28);
    for (i = 0; i < TL_VEHICLE_COUNT; i++) {
        poses[i].x = 10.0f + (float)i * 20.0f;
        poses[i].y = 20.0f;
        poses[i].yaw = 0.0f;
        poses[i].halfLen = 0.0f;
        poses[i].active = 1;
        poses[i].kind = (i == 10) ? TL_VEH_BUS :
                        ((i >= 11) ? TL_VEH_TRAIN : TL_VEH_CAR);
    }
    c1 = tlTick(&st, &host, poses, TL_VEHICLE_COUNT, 0.0f);
    c2 = tlTick(&st, &host, poses, TL_VEHICLE_COUNT, 1.0f);
    printf("TU-TRAFFIC build=28 daySteady=%d night=%d updates=%d\n",
           c1, c2, rec.updates);
    CHECK(c1 == 0 && c2 == 28 && rec.updates == 28);
    CHECK(rec.glow[0] == 1 && rec.r[0] == 255 && rec.g[0] == 244 &&
          rec.b[0] == 200 && feq(rec.cx[0], 12.12f) &&
          feq(rec.cy[0], 20.0f) && feq(rec.cz[0], 0.72f));
    CHECK(rec.glow[1] == 1 && rec.r[1] == 245 && rec.g[1] == 42 &&
          rec.b[1] == 36 && feq(rec.cx[1], 7.88f) &&
          feq(rec.cy[1], 20.0f) && feq(rec.cz[1], 0.78f));
    CHECK(feq(rec.hx[20], 1.05f) && feq(rec.hx[22], 1.30f));
    c3 = tlTick(&st, &host, poses, TL_VEHICLE_COUNT, 1.0f);
    CHECK(c3 == 0 && rec.updates == 28);
    c4 = tlTick(&st, &host, poses, TL_VEHICLE_COUNT, 0.0f);
    CHECK(c4 == 28 && feq(rec.cz[0], -50.0f) && rec.glow[0] == 0);
    c5 = tlTick(&st, &host, poses, TL_VEHICLE_COUNT, 0.0f);
    CHECK(c5 == 0 && rec.updates == 56);
    printf("TU-TRAFFIC nightSteady=%d park=%d daySteady=%d\n", c3, c4, c5);
}
static void testWave9Foliage(void) {
    GfxFolState st;
    GfxFolHost host;
    FolRec rec;
    int i, bad, kindCount[6];
    for (i = 0; i < 6; i++) kindCount[i] = 0;
    CHECK(gfxFolCount() == 60 && FFX_BOX_COUNT == 60 &&
          FFX_MAX_BOXES >= FFX_BOX_COUNT);
    bad = 0;
    for (i = 0; i < FFX_BOX_COUNT; i++) {
        const GfxFolBoxDef *b = &kGfxFolBoxes[i];
        if (b->kind >= 0 && b->kind < 6) kindCount[b->kind]++;
        else bad++;
        if (!(b->w > 0.0f && b->d > 0.0f && b->h > 0.0f)) bad++;
        if (b->r < 0 || b->r > 255 || b->g < 0 || b->g > 255 ||
            b->b < 0 || b->b > 255) bad++;
    }
    printf("TU-FOLIAGE trunk=%d low=%d top=%d hedge=%d post=%d rail=%d "
           "bad=%d\n", kindCount[0], kindCount[1], kindCount[2],
           kindCount[3], kindCount[4], kindCount[5], bad);
    CHECK(bad == 0 && kindCount[FFX_KIND_TRUNK] == 8 &&
          kindCount[FFX_KIND_CROWN_LOW] == 8 &&
          kindCount[FFX_KIND_CROWN_TOP] == 8 &&
          kindCount[FFX_KIND_HEDGE] == 12 &&
          kindCount[FFX_KIND_FENCE_POST] == 10 &&
          kindCount[FFX_KIND_FENCE_RAIL] == 14);
    host.addBox = folRecAdd;
    host.ctx = &rec;
    CHECK(gfxFolBuild(&st, &host) == 60 && rec.adds == 60 &&
          st.builtBoxes == 60);
    printf("TU-FOLIAGE adds=%d texWood=%d texHedge=%d texOther=%d\n",
           rec.adds, rec.texWood, rec.texHedge, rec.texOther);
    CHECK(rec.texOther == 0 && rec.texWood > 0 && rec.texHedge > 0);
    CHECK(gfxFolBuild(&st, NULL) == 0 && st.builtBoxes == 0);
}

static void testWave9Hall(void) {
    int i, bad, kindCount[11];
    for (i = 0; i < 11; i++) kindCount[i] = 0;
    CHECK(GFX_HALL_INTERIOR_BOX_COUNT == 46);
    bad = 0;
    for (i = 0; i < GFX_HALL_INTERIOR_BOX_COUNT; i++) {
        const GtaGfxHallInteriorBox *b = &kGtaGfxHallInteriorBoxes[i];
        if (b->kind >= 0 && b->kind < 11) kindCount[b->kind]++;
        else bad++;
        if (b->x - b->w * 0.5f < -13.976f || b->x + b->w * 0.5f > 13.976f ||
            b->y - b->d * 0.5f < -7.976f || b->y + b->d * 0.5f > 7.976f ||
            b->z0 < 0.0f || b->z0 + b->h > 3.351f) bad++;
    }
    printf("TU-HALL house=%d panel=%d skirt=%d frame=%d sheet=%d "
           "seam=%d main=%d pot=%d soil=%d leaf1=%d leaf2=%d bad=%d\n",
           kindCount[0], kindCount[1], kindCount[2], kindCount[3],
           kindCount[4], kindCount[5], kindCount[6], kindCount[7],
           kindCount[8], kindCount[9], kindCount[10], bad);
    CHECK(bad == 0 && kindCount[GFX_HALL_KIND_LIGHT_HOUSE] == 6 &&
          kindCount[GFX_HALL_KIND_LIGHT_PANEL] == 6 &&
          kindCount[GFX_HALL_KIND_SKIRTING] == 4 &&
          kindCount[GFX_HALL_KIND_BOARD_FRAME] == 3 &&
          kindCount[GFX_HALL_KIND_BOARD_SHEET] == 3 &&
          kindCount[GFX_HALL_KIND_RUNNER_SEAM] == 4 &&
          kindCount[GFX_HALL_KIND_RUNNER_MAIN] == 4 &&
          kindCount[GFX_HALL_KIND_PLANT_POT] == 4 &&
          kindCount[GFX_HALL_KIND_PLANT_SOIL] == 4 &&
          kindCount[GFX_HALL_KIND_PLANT_LEAF1] == 4 &&
          kindCount[GFX_HALL_KIND_PLANT_LEAF2] == 4);
    numCpuBoxes = 0;
    lastCpuBoxIdx = -1;
    g_hallGlow = 0;
    g_hallPlain = 0;
    gtaGfxHallInteriorBuild();
    printf("TU-HALL built num=%d glow=%d plain=%d last=%d\n",
           numCpuBoxes, g_hallGlow, g_hallPlain, lastCpuBoxIdx);
    CHECK(numCpuBoxes == 46 && g_hallGlow == 6 && g_hallPlain == 40 &&
          lastCpuBoxIdx == 45);
}

static void testWave9Photo(void) {
    PpRec rec;
    float h;
    int w;
    ppInit();
    CHECK(!ppIsActive() && ppFrameMode() == PP_FRAME_REIN &&
          ppLightPreset() == PP_LIGHT_LIVE);
    ppDraw(ppRecQuad, &rec, ppRecText, &rec, "HESEPE", 12.0f);
    CHECK(rec.quads == 0 && rec.texts == 0);
    ppOnEnter(10.5f, 1);
    CHECK(ppIsActive() && ppFrameMode() == PP_FRAME_REIN &&
          ppLightPreset() == PP_LIGHT_LIVE);
    h = -1.0f; w = -1;
    ppStepInput(false, false, false, &h, &w);
    CHECK(feq(h, 10.5f) && w == 1);
    ppDraw(ppRecQuad, &rec, ppRecText, &rec, "HESEPE", h);
    CHECK(rec.quads == 0 && rec.texts == 0);
    ppStepInput(true, false, false, &h, &w);
    CHECK(ppFrameMode() == PP_FRAME_POSTKARTE);
    rec.quads = 0; rec.texts = 0;
    ppDraw(ppRecQuad, &rec, ppRecText, &rec, "HESEPE", h);
    printf("TU-PHOTO postkarte quads=%d texts=%d\n", rec.quads, rec.texts);
    CHECK(rec.quads == 6 && rec.texts == 2);
    ppStepInput(true, false, false, &h, &w);
    CHECK(ppFrameMode() == PP_FRAME_SUCHER);
    rec.quads = 0; rec.texts = 0;
    ppDraw(ppRecQuad, &rec, ppRecText, &rec, "HESEPE", h);
    printf("TU-PHOTO sucher quads=%d texts=%d\n", rec.quads, rec.texts);
    CHECK(rec.quads == 8 && rec.texts == 1);
    ppStepInput(true, false, false, &h, &w);
    CHECK(ppFrameMode() == PP_FRAME_REIN);
    rec.quads = 0; rec.texts = 0;
    ppDraw(ppRecQuad, &rec, ppRecText, &rec, "HESEPE", h);
    CHECK(rec.quads == 0 && rec.texts == 0);
    ppStepInput(false, false, true, &h, &w);
    CHECK(ppLightPreset() == PP_LIGHT_GOLDSTUNDE && feq(h, 19.25f) && w == 0);
    ppStepInput(false, false, true, &h, &w);
    CHECK(ppLightPreset() == PP_LIGHT_STERNENNACHT && feq(h, 23.25f) && w == 0);
    ppStepInput(false, false, true, &h, &w);
    CHECK(ppLightPreset() == PP_LIGHT_MITTAG && feq(h, 13.0f) && w == 0);
    ppStepInput(false, false, true, &h, &w);
    CHECK(ppLightPreset() == PP_LIGHT_REGENABEND && feq(h, 19.75f) && w == 2);
    ppStepInput(false, false, true, &h, &w);
    CHECK(ppLightPreset() == PP_LIGHT_LIVE && feq(h, 10.5f) && w == 1);
    ppStepInput(false, true, false, &h, &w);
    CHECK(ppLightPreset() == PP_LIGHT_REGENABEND && feq(h, 19.75f) && w == 2);
    ppOnExit(&h, &w);
    printf("TU-PHOTO exit hour=%.2f weather=%d active=%d\n", (double)h, w,
           ppIsActive() ? 1 : 0);
    CHECK(feq(h, 10.5f) && w == 1 && !ppIsActive());
    rec.quads = 0; rec.texts = 0;
    ppDraw(ppRecQuad, &rec, ppRecText, &rec, "HESEPE", h);
    CHECK(rec.quads == 0 && rec.texts == 0);
    ppStepInput(true, true, true, &h, &w);
    CHECK(ppFrameMode() == PP_FRAME_REIN &&
          ppLightPreset() == PP_LIGHT_LIVE && feq(h, 10.5f) && w == 1);
}
'''

TU_WAVE10 = r'''
struct BusRec {
    int adds;
    int glows;
    int signs;
    BusRec() : adds(0), glows(0), signs(0) {}
};
struct BusStub : public GfxBusShelterHost {
    BusRec *rec;
    BusStub(BusRec *r) : rec(r) {}
    virtual int addBox(float cx, float cy, float cz, float yaw,
                       float hx, float hy, float hz,
                       int r, int g, int b, int glow) {
        (void)cx; (void)cy; (void)cz; (void)yaw;
        (void)hx; (void)hy; (void)hz;
        if (glow != 0) rec->glows++;
        if (r == 244 && g == 206 && b == 46) rec->signs++;
        return rec->adds++;
    }
};

struct GuardRec {
    int adds;
    int metals;
    int glows;
    int signs;
    GuardRec() : adds(0), metals(0), glows(0), signs(0) {}
};
struct GuardStub : public GtaGfxGuardHost {
    GuardRec *rec;
    GuardStub(GuardRec *r) : rec(r) {}
    virtual int addBox(float cx, float cy, float cz, float yaw,
                       float hx, float hy, float hz,
                       int texId, int r, int g, int b, int glow) {
        (void)cx; (void)cy; (void)cz; (void)yaw;
        (void)hx; (void)hy; (void)hz;
        if (texId == GFXG_TEX_METAL) rec->metals++;
        if (glow != 0) rec->glows++;
        if (r == 244 && g == 200 && b == 40) rec->signs++;
        return rec->adds++;
    }
};

struct BuRec {
    int adds;
    int updates;
    float x[BU_BOX_COUNT];
    float y[BU_BOX_COUNT];
    float z[BU_BOX_COUNT];
    int r[BU_BOX_COUNT];
    int g[BU_BOX_COUNT];
    int b[BU_BOX_COUNT];
    int glow[BU_BOX_COUNT];
    BuRec() : adds(0), updates(0) {
        int i;
        for (i = 0; i < BU_BOX_COUNT; i++) {
            x[i] = 0.0f; y[i] = 0.0f; z[i] = 0.0f;
            r[i] = -1; g[i] = -1; b[i] = -1; glow[i] = -1;
        }
    }
};
struct BuStub : public BulliUpHost {
    BuRec *rec;
    BuStub(BuRec *r) : rec(r) {}
    virtual int addBox(float cx, float cy, float cz,
                       float yaw, float pitch, float roll,
                       float hx, float hy, float hz,
                       int texId, int r, int g, int b, int glow) {
        int h;
        (void)yaw; (void)pitch; (void)roll;
        (void)hx; (void)hy; (void)hz; (void)texId;
        h = rec->adds++;
        if (h >= 0 && h < BU_BOX_COUNT) {
            rec->x[h] = cx; rec->y[h] = cy; rec->z[h] = cz;
            rec->r[h] = r; rec->g[h] = g; rec->b[h] = b;
            rec->glow[h] = glow;
        }
        return h;
    }
    virtual void updateRotBox(int handle,
                              float cx, float cy, float cz,
                              float yaw, float pitch, float roll,
                              int r, int g, int b, int glow) {
        (void)yaw; (void)pitch; (void)roll;
        if (handle >= 0 && handle < BU_BOX_COUNT) {
            rec->x[handle] = cx; rec->y[handle] = cy;
            rec->z[handle] = cz;
            rec->r[handle] = r; rec->g[handle] = g;
            rec->b[handle] = b; rec->glow[handle] = glow;
        }
        rec->updates++;
    }
};

struct HeRec {
    int adds;
    int updates;
    float x[HE3D_BOX_COUNT];
    float y[HE3D_BOX_COUNT];
    float z[HE3D_BOX_COUNT];
    int r[HE3D_BOX_COUNT];
    int g[HE3D_BOX_COUNT];
    int b[HE3D_BOX_COUNT];
    int glow[HE3D_BOX_COUNT];
    HeRec() : adds(0), updates(0) {
        int i;
        for (i = 0; i < HE3D_BOX_COUNT; i++) {
            x[i] = 0.0f; y[i] = 0.0f; z[i] = 0.0f;
            r[i] = -1; g[i] = -1; b[i] = -1; glow[i] = -1;
        }
    }
};
static int heRecAdd(void *ctx, float cx, float cy, float cz,
                    float hx, float hy, float hz,
                    int r, int g, int b, int glow) {
    HeRec *rec = (HeRec *)ctx;
    int idx;
    (void)hx; (void)hy; (void)hz;
    if (rec == NULL || rec->adds >= HE3D_BOX_COUNT) return -1;
    idx = rec->adds++;
    rec->x[idx] = cx; rec->y[idx] = cy; rec->z[idx] = cz;
    rec->r[idx] = r; rec->g[idx] = g; rec->b[idx] = b;
    rec->glow[idx] = glow;
    return idx;
}
static int heRecUpdate(void *ctx, int idx, float cx, float cy, float cz,
                       float hx, float hy, float hz,
                       int r, int g, int b, int glow) {
    HeRec *rec = (HeRec *)ctx;
    (void)hx; (void)hy; (void)hz;
    if (rec == NULL || idx < 0 || idx >= HE3D_BOX_COUNT) return 0;
    rec->x[idx] = cx; rec->y[idx] = cy; rec->z[idx] = cz;
    rec->r[idx] = r; rec->g[idx] = g; rec->b[idx] = b;
    rec->glow[idx] = glow;
    rec->updates++;
    return 1;
}

static void testWave10Bus(void) {
    BusRec rec;
    BusStub stub(&rec);
    GfxBusShelterState st;
    int i, glowCount;
    CHECK(GFXBUS_STOP_COUNT == 6 && GFXBUS_BOXES_PER_STOP == 9 &&
          GFXBUS_TOTAL_BOXES == 54);
    glowCount = 0;
    for (i = 0; i < GFXBUS_TOTAL_BOXES; i++) {
        int ph = i % GFXBUS_BOXES_PER_STOP;
        int want = ph == 0 ? 0 : (ph <= 3 ? 1 : (ph == 4 ? 2 :
                   (ph == 5 ? 3 : (ph == 6 ? 4 : (ph == 7 ? 5 : 6)))));
        CHECK(kGfxBusShelters[i].kind == want);
        if (kGfxBusShelters[i].glow != 0) glowCount++;
        CHECK(kGfxBusShelters[i].glow == (want == 5 ? 1 : 0));
        if (want == 0) CHECK(feq(kGfxBusShelters[i].z, GFXBUS_ROOF_Z));
    }
    CHECK(glowCount == 6);
    gfxBusShelterReset(&st);
    CHECK(st.built == 0 && st.builtBoxes == 0);
    CHECK(gfxBusShelterBuild(&st, &stub) == 54);
    CHECK(rec.adds == 54 && rec.glows == 6 && rec.signs == 6);
    CHECK(st.built == 1 && st.builtBoxes == 54);
    CHECK(gfxBusShelterBuild(&st, NULL) == 0);
    gfxBusShelterReset(NULL);
}

static void testWave10Guard(void) {
    GuardRec rec;
    GuardStub stub(&rec);
    GtaGfxGuardState st;
    int i;
    CHECK(GFXG_RAIL_COUNT == 20 && GFXG_POST_COUNT == 20 &&
          GFXG_SIGN_COUNT == 6 && GFXG_TOTAL_BOXES == 46 &&
          GFXG_MAX_BOXES == 48);
    for (i = 0; i < GFXG_RAIL_COUNT; i++) {
        CHECK(kGfxGuard[i].kind == 0 && kGfxGuard[i].texId == 9 &&
              kGfxGuard[i].glow == 0 && kGfxGuard[i].r == 182 &&
              kGfxGuard[i].g == 190 && kGfxGuard[i].b == 198);
        CHECK(feq(kGfxGuard[i].z, GFXG_RAIL_Z));
    }
    for (i = GFXG_RAIL_COUNT; i < GFXG_RAIL_COUNT + GFXG_POST_COUNT; i++) {
        CHECK(kGfxGuard[i].kind == 1 && kGfxGuard[i].glow == 1 &&
              kGfxGuard[i].texId == -1 && kGfxGuard[i].r == 248 &&
              kGfxGuard[i].g == 248 && kGfxGuard[i].b == 240);
    }
    for (i = GFXG_RAIL_COUNT + GFXG_POST_COUNT; i < GFXG_TOTAL_BOXES; i++) {
        CHECK(kGfxGuard[i].kind == 2 && kGfxGuard[i].r == 244 &&
              kGfxGuard[i].g == 200 && kGfxGuard[i].b == 40);
    }
    gfxGuardReset(&st);
    CHECK(st.staticCount == 0 && st.built == 0);
    CHECK(gfxGuardBuildStatic(&st, &stub) == 46);
    CHECK(rec.adds == 46 && rec.metals == 20 && rec.glows == 20 &&
          rec.signs == 6);
    CHECK(st.railCount == 20 && st.postCount == 20 && st.signCount == 6 &&
          st.staticCount == 46 && st.built == 1);
    CHECK(gfxGuardBuildStatic(&st, NULL) == 0);
}

static void testWave10Bulli(void) {
    BuRec rec;
    BuStub stub(&rec);
    BulliUpState st;
    BulliUpInput in;
    BulliUpPose poses[BU_BOX_COUNT];
    float hc, hs;
    int i, before, sawAsym, sawBlinkUpdate;
    CHECK(BU_BOX_COUNT == 8);
    CHECK(kBulliUpCos[0] == 1000 && kBulliUpCos[16] == 0 &&
          kBulliUpCos[32] == -1000 && kBulliUpSin[16] == 1000);
    CHECK(feq(kBulliUpSlot[0].z, 2.18f) && feq(kBulliUpSlot[3].lf, 2.34f) &&
          kBulliUpSlot[5].r == 255 && kBulliUpSlot[5].g == 176 &&
          kBulliUpSlot[5].b == 34 && kBulliUpSlot[5].glow == 1);
    bulliUpHeadingCosSin(0.0f, &hc, &hs);
    CHECK(feq(hc, 1.0f) && feq(hs, 0.0f));
    bulliUpHeadingCosSin(1.5707963f, &hc, &hs);
    CHECK(hs > 0.98f && hc > -0.02f && hc < 0.02f);
    memset(&in, 0, sizeof(in));
    for (i = 0; i < BU_BOX_COUNT; i++)
        CHECK(bulliUpSlotVisible(i, &in) == 0);
    in.cargoLv = 1;
    CHECK(bulliUpSlotVisible(0, &in) == 1 &&
          bulliUpSlotVisible(1, &in) == 1 &&
          bulliUpSlotVisible(2, &in) == 0 &&
          bulliUpSlotVisible(3, &in) == 0);
    memset(&in, 0, sizeof(in));
    in.bulliCargo = 4;
    CHECK(bulliUpSlotVisible(2, &in) == 1);
    memset(&in, 0, sizeof(in));
    in.motorLv = 2;
    CHECK(bulliUpSlotVisible(3, &in) == 1 &&
          bulliUpSlotVisible(4, &in) == 1 &&
          bulliUpSlotVisible(5, &in) == 1 &&
          bulliUpSlotVisible(6, &in) == 1 &&
          bulliUpSlotVisible(7, &in) == 0);
    in.tankLv = 1;
    CHECK(bulliUpSlotVisible(7, &in) == 1);
    memset(&in, 0, sizeof(in));
    in.contractActive = 1;
    CHECK(bulliUpSlotVisible(5, &in) == 1 &&
          bulliUpSlotVisible(6, &in) == 1);
    memset(&in, 0, sizeof(in));
    in.bulliX = 10.0f; in.bulliY = 20.0f; in.bulliYaw = 0.0f;
    in.cargoLv = 3; in.tankLv = 3; in.motorLv = 3;
    bulliUpComputePoses(&in, 0.0f, poses);
    for (i = 0; i < BU_BOX_COUNT; i++) CHECK(poses[i].visible == 1);
    CHECK(feq(poses[3].x, 12.34f) && feq(poses[3].y, 20.0f));
    CHECK(feq(poses[5].y, 19.56f) && feq(poses[6].y, 20.44f));
    CHECK(poses[5].r == 255 && poses[5].g == 176 && poses[5].b == 34);
    CHECK(poses[6].r == 255 && poses[6].g == 176 && poses[6].b == 34);
    bulliUpComputePoses(NULL, 0.0f, poses);
    for (i = 0; i < BU_BOX_COUNT; i++)
        CHECK(poses[i].visible == 0 && feq(poses[i].z, BU_PARK_Z));
    bulliUpReset(&st);
    CHECK(st.built == 0 && st.handle[0] == -1);
    CHECK(bulliUpBuild(&st, &stub) == 8);
    CHECK(rec.adds == 8 && st.built == 1);
    for (i = 0; i < BU_BOX_COUNT; i++) CHECK(feq(rec.z[i], BU_PARK_Z));
    memset(&in, 0, sizeof(in));
    in.bulliX = 10.0f; in.bulliY = 20.0f;
    CHECK(bulliUpTick(&st, &stub, &in, 0.016f) == 0);
    CHECK(bulliUpTick(&st, &stub, &in, 0.016f) == 0);
    CHECK(rec.updates == 0);
    in.cargoLv = 1;
    CHECK(bulliUpTick(&st, &stub, &in, 0.016f) == 2);
    CHECK(rec.updates == 2 && feq(rec.z[0], 2.18f) &&
          feq(rec.z[1], 2.40f));
    CHECK(bulliUpTick(&st, &stub, &in, 0.016f) == 0);
    in.cargoLv = 3; in.tankLv = 3; in.motorLv = 3;
    CHECK(bulliUpTick(&st, &stub, &in, 0.016f) == 6);
    CHECK(rec.r[5] == 255 && rec.r[6] == 255);
    CHECK(bulliUpTick(&st, &stub, &in, 0.016f) == 0);
    in.driving = 1; in.bulliSpeed = 5.0f;
    sawAsym = 0; sawBlinkUpdate = 0; before = rec.updates;
    for (i = 0; i < 24; i++) {
        int got = bulliUpTick(&st, &stub, &in, 0.05f);
        int dr = rec.r[5] - rec.r[6];
        if (dr < 0) dr = -dr;
        if (dr > 60) sawAsym = 1;
        if (got > 0) sawBlinkUpdate = 1;
    }
    CHECK(sawAsym == 1 && sawBlinkUpdate == 1 && rec.updates > before);
    bulliUpReset(NULL);
    CHECK(bulliUpTick(NULL, &stub, &in, 0.016f) == 0);
}

static void testWave10Heim(void) {
    HeRec rec;
    He3dHost host;
    He3dState st;
    int i, glowCount;
    CHECK(HE3D_BOX_COUNT == 24 && HE3D_PER_EXPANSION == 6 &&
          HE3D_MASK_ALL == 0xFu);
    CHECK(he3dVisibleCount(0u) == 0 && he3dVisibleCount(0x1u) == 6 &&
          he3dVisibleCount(0x2u) == 6 && he3dVisibleCount(0x3u) == 12 &&
          he3dVisibleCount(0xFu) == 24 && he3dVisibleCount(0xFFu) == 24);
    CHECK(he3dMaskClean(0xFFu) == 0xFu && he3dHasBit(0x2u, 0x2u) == 1 &&
          he3dHasBit(0x2u, 0x1u) == 0);
    glowCount = 0;
    for (i = 0; i < HE3D_BOX_COUNT; i++) {
        CHECK(kHe3dDefs[i].group == i / HE3D_PER_EXPANSION);
        if (kHe3dDefs[i].glow != 0) glowCount++;
    }
    CHECK(glowCount == 2);
    CHECK(feq(kHe3dDefs[0].cz, 3.88f) && feq(kHe3dDefs[2].cz, 4.02f));
    CHECK(kHe3dDefs[2].r == 26 && kHe3dDefs[2].g == 56 &&
          kHe3dDefs[2].b == 112);
    CHECK(kHe3dDefs[11].r == 242 && kHe3dDefs[11].g == 244 &&
          kHe3dDefs[11].b == 248);
    CHECK(kHe3dDefs[22].glow == 1 && kHe3dDefs[23].glow == 1 &&
          kHe3dDefs[22].r == 46 && kHe3dDefs[22].g == 235 &&
          kHe3dDefs[22].b == 112);
    host.addBox = heRecAdd;
    host.updateBox = heRecUpdate;
    host.ctx = &rec;
    he3dReset(&st);
    CHECK(st.built == 0 && st.boxIdx[0] == -1);
    CHECK(he3dBuild(&st, &host) == 24);
    CHECK(rec.adds == 24 && st.built == 1 && st.builtBoxes == 24);
    for (i = 0; i < HE3D_BOX_COUNT; i++) CHECK(feq(rec.z[i], HE3D_PARK_Z));
    CHECK(he3dTick(&st, &host, 0u) == 0 && rec.updates == 0);
    CHECK(he3dTick(&st, &host, 0x1u) == 6);
    CHECK(he3dTick(&st, &host, 0x1u) == 0);
    CHECK(he3dTick(&st, &host, 0xFu) == 18);
    CHECK(rec.updates == 24);
    CHECK(rec.glow[22] == 1 && rec.glow[23] == 1 && rec.glow[2] == 0);
    CHECK(rec.r[2] == 26 && rec.g[2] == 56 && rec.b[2] == 112 &&
          feq(rec.z[2], 4.02f));
    CHECK(he3dTick(&st, &host, 0xFu) == 0);
    CHECK(he3dTick(&st, &host, 0u) == 24);
    CHECK(he3dTick(&st, &host, 0xFFu) == 24);
    CHECK(he3dTick(&st, &host, 0xFu) == 0);
    CHECK(he3dTick(NULL, &host, 0xFu) == 0);
}
'''

TU_MAIN = r'''
static void testBaseSmoke(void) {
    CHECK(addMeshInst(1, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f,
                      1, 2, 3, 100.0f) == 0);
    goReset(&gtaOnboardState);
    CHECK(goPackMask(&gtaOnboardState) == 0);
    CHECK(trGetMask() == 0u);
    CHECK(trGetZoneMask() == 0u);
}

int main(void) {
    tuUseAll();
    testBaseSmoke();
    testWave7Lighting();
    testWave7Details();
    testWave7Radar();
    testWave7Rural();
    testWave7Textures();
    testWave8Discovery();
    testWave8Courtyard();
    testWave8Particles();
    testWave8Water();
    testWave8Rain();
    testWave9Sky();
    testWave9Traffic();
    testWave9Foliage();
    testWave9Hall();
    testWave9Photo();
    testWave10Bus();
    testWave10Guard();
    testWave10Bulli();
    testWave10Heim();
    printf("TU checks=%d fails=%d\n", g_checks, g_fails);
    return g_fails ? 1 : 0;
}
'''
TU_OVERLOAD_CASTS = {'gtaHesepeBuildMacroWorld': '(void)(int (*)(HesepeWorldHost *))&gtaHesepeBuildMacroWorld;', 'hdTotalBonusEur': '(void)(int (*)(void))&hdTotalBonusEur;'}
TU_SKIP_USEALL = ['goCompleteStep', 'goControlsClose', 'goDrawControls', 'goDrawTip', 'goPauseKey', 'goPersistLoad', 'goPersistSave', 'goTick']


def find_gxx():
    cxx = os.environ.get("CXX")
    if cxx and Path(cxx).is_file():
        return cxx
    found = shutil.which(cxx) if cxx else shutil.which("g++")
    if found:
        return found
    for cand in (r"C:\msys64\mingw64\bin\g++.exe",
                 r"C:\msys64\ucrt64\bin\g++.exe",
                 r"C:\msys64\usr\bin\g++.exe"):
        if Path(cand).is_file():
            return cand
    return None


def find_size(gxx):
    cand = Path(gxx).resolve().parent / "size.exe"
    if cand.is_file():
        return str(cand)
    return shutil.which("size")


def build_tu_used():
    """Jede freie Funktion + static-const-Variable der 46 Header
    und der Texturen per Adresse referenzieren (wie wt-96)."""
    seen = set()
    ordered = []
    seen_vars = set()
    ordered_vars = []
    for name in ALL46 + ['textures_embedded_v2.h']:
        p = POC / name
        if not p.is_file():
            continue
        code = strip_code(p.read_bytes().decode("latin-1"))
        found = []
        for m in re.finditer(
                r"(?m)^[ \t]*(?:static[ \t]+|inline[ \t]+|const[ \t]+)*"
                r"[A-Za-z_][\w:<>]*[ \t\*]+([A-Za-z_]\w*)[ \t]*"
                r"\([^;{}]*\)[ \t]*\{", code, re.S):
            fn = m.group(1)
            if fn in ("if", "for", "while", "switch", "return"):
                continue
            if fn not in found:
                found.append(fn)
        if name == "gta_zone_ambience.h":
            for fn in sorted(set(re.findall(r"\b(za[A-Z]\w*)\s*\(", code))):
                if fn not in found:
                    found.append(fn)
        for fn in found:
            if fn not in seen:
                seen.add(fn)
                ordered.append(fn)
        for m in re.finditer(r"(?m)^static\s+const\s+[\w:\s\[\]\*]+?\b(k\w*)\s*(=|\[)", code):
            vn = m.group(1)
            if vn not in seen_vars:
                seen_vars.add(vn)
                ordered_vars.append(vn)
    lines = ["static void tuUseAll(void) {"]
    for fn in ordered:
        if fn in TU_SKIP_USEALL:
            continue
        if fn in TU_OVERLOAD_CASTS:
            lines.append("    " + TU_OVERLOAD_CASTS[fn])
        else:
            lines.append(f"    (void)&{fn};")
    for vn in ordered_vars:
        lines.append(f"    (void)&{vn};")
    lines.append("}")
    print(f"       TU-Referenzen: {len(ordered)} Funktionen, "
          f"{len(ordered_vars)} static-const-Variablen")
    return "\n".join(lines)


def compile_and_run():
    gxx = find_gxx()
    check(gxx is not None, "g++ gefunden")
    if not gxx:
        return
    print(f"       g++: {gxx}")
    env = dict(os.environ)
    gxx_dir = str(Path(gxx).resolve().parent)
    if gxx_dir.lower() not in env.get("PATH", "").lower():
        env["PATH"] = gxx_dir + os.pathsep + env.get("PATH", "")
    src = (TU_PRELUDE + TU_INCLUDES + TU_STUBS + TU_WAVE7 + TU_STUBS8
           + TU_WAVE8 + TU_WAVE9 + TU_WAVE10 + build_tu_used() + "\n" + TU_MAIN)
    poc_fwd = str(POC).replace("\\", "/")
    src = src.replace("POCDIR", poc_fwd)
    with tempfile.TemporaryDirectory(prefix="wave10-grand-") as tmp:
        cpp = Path(tmp) / "wave10_tu.cpp"
        exe = Path(tmp) / "wave10_tu.exe"
        obj = Path(tmp) / "wave10_tu.o"
        cpp.write_text(src, encoding="utf-8", newline="\n")
        cmd = [gxx] + STRICT + [str(cpp), "-o", str(exe)]
        r = subprocess.run(cmd, capture_output=True, text=True, env=env)
        diags = [l for l in (r.stderr or "").splitlines()
                 if "warning:" in l or "error:" in l]
        check(r.returncode == 0 and not diags,
              "Compile 46 Header + Texturen v3 in einer TU "
              "(c++98 -Wall -Wextra -Werror -pedantic -O2, "
              "0 Warnungen/Kollisionen)",
              f"exit={r.returncode}, {len(diags)} Diagnosen")
        for line in diags[:40]:
            print(f"       {line[:220]}")
        if r.returncode != 0:
            return
        r2 = subprocess.run([str(exe)], capture_output=True, text=True,
                            env=env)
        print(r2.stdout)
        if r2.stderr.strip():
            print("STDERR: " + r2.stderr[:2000])
        m = re.search(r"TU checks=(\d+) fails=(\d+)", r2.stdout or "")
        nchecks = int(m.group(1)) if m else 0
        nfails = int(m.group(2)) if m else -1
        check(r2.returncode == 0 and nfails == 0 and nchecks >= 150,
              "TU-Laufzeitchecks PASS (fails=0)",
              f"exit={r2.returncode} checks={nchecks} fails={nfails}")
        r3 = subprocess.run([gxx] + STRICT + ["-c", str(cpp), "-o", str(obj)],
                            capture_output=True, text=True, env=env)
        check(r3.returncode == 0, "Compile .o fuer size",
              f"exit={r3.returncode}")
        size_tool = find_size(gxx)
        check(size_tool is not None, "size-Tool gefunden")
        if size_tool and obj.is_file():
            rs = subprocess.run([size_tool, str(obj)], capture_output=True,
                                text=True, env=env)
            print("       size (.o): " + (rs.stdout or "").strip().replace("\n", " | "))
            nums = None
            for ln in (rs.stdout or "").splitlines():
                parts = ln.split()
                if len(parts) >= 3 and parts[0].isdigit():
                    nums = [int(x) for x in parts[:3]]
            check(nums is not None, "size-Zeile gelesen (.o)",
                  (rs.stdout or "")[:300] + (rs.stderr or "")[:300])
            if nums is not None:
                total = sum(nums)
                mib = total / (1024.0 * 1024.0)
                print(f"       RAM statisch (.o): text={nums[0]} "
                      f"data={nums[1]} bss={nums[2]} summe={total} "
                      f"Bytes ({mib:.2f} MiB) < 2 MiB (deutlich < 32 MiB)")
                check(total < RAM_LIMIT, "Statischer RAM-Verbrauch < 2 MiB",
                      f"summe={total}")


def header_checks():
    check(len(ALL28) == 28 and len(ALL32) == 32 and len(NEW5) == 5 and len(ALL37) == 37 and len(NEW9) == 5 and len(ALL42) == 42 and len(NEW10) == 4 and len(ALL46) == 46, "46 Header in der TU-Liste (28+4+5+5+4)")
    missing = [n for n in ALL46 if not (POC / n).is_file()]
    check(not missing, "alle 46 Header vorhanden", ", ".join(missing))
    bad_guard = []
    bad_bracket = []
    token_hits = []
    for name in ALL46:
        p = POC / name
        if not p.is_file():
            continue
        text = p.read_bytes().decode("latin-1")
        if not guard_ok(text):
            bad_guard.append(name)
        code = strip_code(text)
        if not bracket_balance(code):
            bad_bracket.append(name)
        for pat, label in CPP11_HEADER_TOKENS:
            hits = re.findall(pat, code)
            if hits:
                token_hits.append(f"{name}:{label}={len(hits)}")
    check(not bad_guard, "Include-Guards aller 46 Header ok",
          ", ".join(bad_guard))
    check(not bad_bracket, "Klammerbilanz aller 46 Header ok",
          ", ".join(bad_bracket))
    check(not token_hits, "0 C++11-Tokens in allen 46 Headern (inkl. "
          "long long)", "; ".join(token_hits[:12]))
    # Makro-Kollisionen: gleicher Name in >1 Header nur mit identischem
    # Wert erlaubt (GFX_GLOW_ON 0.25f, Guard in Details seit Welle 7).
    macro_vals = {}
    collisions = []
    for name in ALL46:
        p = POC / name
        if not p.is_file():
            continue
        code = strip_code(p.read_bytes().decode("latin-1"))
        for m in re.finditer(r"(?m)^#define\s+([A-Z_][A-Z0-9_]*)\s+([^\s/]+)", code):
            key, val = m.group(1), m.group(2)
            if key in macro_vals and macro_vals[key][0] != val:
                collisions.append(f"{key}: {macro_vals[key][1]}={macro_vals[key][0]} vs {name}={val}")
            elif key not in macro_vals:
                macro_vals[key] = (val, name)
    check(not collisions, "0 Makro-Kollisionen mit abweichendem Wert (46 Header)",
          "; ".join(collisions[:8]))
    glow = macro_vals.get('GFX_GLOW_ON')
    check(glow is not None and glow[0] == '0.25f',
          "GFX_GLOW_ON=0.25f (Lighting+Details identisch, Guard)",
          str(glow))
    det_text = (POC / "gta_ps2_gfx_details.h").read_bytes().decode("latin-1")
    check("#ifndef GFX_GLOW_ON" in det_text,
          "Details-Guard gegen GFX_GLOW_ON-Doppeldefinition")
    # EE-GCC-3.2.3-Hygiene der 4 neuen Header: jede static-Funktion,
    # die weder im Header noch in main verwendet wird (nur die
    # Definition selbst), muss inline sein; jede static-const-
    # Variable muss verwendet werden.
    main_text = MAIN.read_bytes().decode("latin-1")
    hygiene_bad = []
    for name in NEW4 + NEW5 + NEW9 + NEW10:
        text = (POC / name).read_bytes().decode("latin-1")
        for m in re.finditer(r"(?m)^static\s+(inline\s+)?[\w:\*\& ]+?\b(\w+)\s*\(", text):
            is_inline = bool(m.group(1))
            fn = m.group(2)
            ch = len(re.findall(r"\b" + re.escape(fn) + r"\b", text))
            cm = len(re.findall(r"\b" + re.escape(fn) + r"\b", main_text))
            if ch <= 1 and cm == 0 and not is_inline:
                hygiene_bad.append(f"{name}:{fn} (nur Definition, nicht inline)")
        for m in re.finditer(r"(?m)^static\s+const\s+[\w\s\[\]]+?\b(k\w*)\s*(=|\[)", text):
            vn = m.group(1)
            ch = len(re.findall(r"\b" + re.escape(vn) + r"\b", text))
            cm = len(re.findall(r"\b" + re.escape(vn) + r"\b", main_text))
            if ch <= 1 and cm == 0:
                hygiene_bad.append(f"{name}:{vn} (nur Definition)")
    check(not hygiene_bad,
          "EE-Hygiene: 0 ungenutzte nicht-inline static-Symbole in den 18 Welle-7/8/9/10-Headern",
          "; ".join(hygiene_bad[:8]))
    tl_text = (POC / "gta_ps2_gfx_traffic_lights.h").read_bytes().decode("latin-1")
    fol_text = (POC / "gta_ps2_gfx_foliage_fences.h").read_bytes().decode("latin-1")
    check("static inline int tlVehicleCount" in tl_text and
          "static inline int tlBoxCount" in tl_text and
          "static inline int gfxFolCount" in fol_text,
          "EE-Hygiene Welle 9: tlVehicleCount/tlBoxCount/gfxFolCount static inline")
    w10_bad = []
    w10_inline = 0
    for name in NEW10:
        _t = (POC / name).read_bytes().decode("latin-1")
        for _m in re.finditer(r"(?m)^static\s+(?!inline\s|const\s)[\w:\*\& ]+?\b(\w+)\s*\(", _t):
            w10_bad.append(f"{name}:{_m.group(1)}")
        w10_inline += len(re.findall(r"(?m)^static inline\s+[\w:\*\& ]+?\b\w+\s*\(", _t))
    check(not w10_bad and w10_inline == 23,
          "EE-Hygiene Welle 10: 23 Funktionen static inline, 0 statisch-nicht-inline",
          f"bad={w10_bad[:6]} inline={w10_inline}")
    def _defval(fname, macro):
        _t = (POC / fname).read_bytes().decode("latin-1")
        _m = re.search(r"#define\s+" + macro + r"\s+(\d+)", _t)
        return int(_m.group(1)) if _m else -1
    nb = _defval("gta_ps2_gfx_bus_shelters.h", "GFXBUS_TOTAL_BOXES")
    ng = _defval("gta_ps2_gfx_guardrails_posts.h", "GFXG_TOTAL_BOXES")
    nu = _defval("gta_ps2_gfx_bulli_upgrades.h", "BU_BOX_COUNT")
    nh = _defval("gta_ps2_gfx_heim_expansions_3d.h", "HE3D_BOX_COUNT")
    check((nb, ng, nu, nh) == (54, 46, 8, 24) and 3050 + nb + ng + nu + nh == 3182 and 3182 <= 3800,
          "Box-Budget Welle 10: 3050 + 54 + 46 + 8 + 24 = 3182 <= 3800 (618 Reserve)",
          f"bus={nb} guard={ng} bulli={nu} heim={nh}")
    for name in NEW4 + NEW5 + NEW9 + NEW10:
        text = (POC / name).read_bytes().decode("latin-1")
        code = strip_code(text)
        check("malloc(" not in code and "addWallCol" not in code,
              f"0 Heap/0 wallCols in {name}")


HOOK_COUNTS = {
    '#include "gta_ps2_gfx_lighting.h"': 1,
    '#include "gta_ps2_gfx_details.h"': 1,
    '#include "gta_hesepe_rural_life.h"': 1,
    '#include "gta_radar_roads_1to1.h"': 1,
    'static GtaGfxLightState g_gfxLight;': 1,
    'static void gfxBootHook() {': 1,
    'static void gfxFrameHook() {': 1,
    'gfxPrepareFrame(&g_gfxLight': 1,
    'gfxLightFaceMult256(&g_gfxLight': 1,
    'return gfxFogFactor(&g_gfxLight, depth);': 1,
    'gfxApplyHorizonFog(&g_gfxLight, r, g, bl, vz': 1,
    'struct GtaGfxAdapter': 1,
    'static GtaGfxState g_gfxState;': 1,
    'static void gfxStaticBootHook() {': 1,
    'static void gfxDynBootHook() {': 1,
    'static void gfxRenderTickHook() {': 1,
    'struct HesepeRlAdapter': 1,
    'static GtaRuralLifeState g_rlState;': 1,
    'static void rlBootHook() {': 1,
    'static void rlFrameHook(float dt) {': 1,
    'static void rlRenderTickHook() {': 1,
    'static void rlAxesYaw': 1,
    'static void rr1QuadSink': 1,
    'rr1Draw(rrFocusX': 1,
    'gfxBootHook(); // GTA-GFX-LIGHTING HOOK: 26 Boxen': 1,
    'gfxStaticBootHook(); // GTA-GFX-DETAILS HOOK: Fahrbahnmarkierungen': 1,
    'gfxDynBootHook(); // GTA-GFX-DETAILS HOOK:': 1,
    'gfxRenderTickHook(); // GTA-GFX-DETAILS HOOK: Abendfenster': 1,
    'rlBootHook(); // GTA-RURAL-LIFE HOOK': 1,
    'rlFrameHook(dt); // GTA-RURAL-LIFE HOOK': 1,
    'rlRenderTickHook(); // GTA-RURAL-LIFE HOOK': 1,
    'gfxFrameHook(); // GTA-GFX-LIGHTING HOOK: 26 Schatten': 1,
    '#include "gta_hesepe_discovery.h"': 1,
    '#include "gta_ps2_gfx_courtyard_props.h"': 1,
    '#include "gta_ps2_gfx_particles.h"': 1,
    '#include "gta_ps2_gfx_water_flags.h"': 1,
    '#include "gta_ps2_gfx_rain_puddles.h"': 1,
    'static GtaHesepeDiscovery g_hdState;': 1,
    'static CpState g_cpState;': 1,
    'static GpState g_gpState;': 1,
    'static WfState g_wfState;': 1,
    'static RpState g_rpState;': 1,
    'static void cpBootHook() {': 1,
    'static void gpBootHook() {': 1,
    'static void gpFrameHook(float dt) {': 1,
    'static void gpRenderTickHook() {': 1,
    'static void wfBootHook() {': 1,
    'static void rpBootHook() {': 1,
    'static void cpBootHook();': 1,
    'static void gpBootHook();': 1,
    'static void gpFrameHook(float dt);': 1,
    'static void wfBootHook();': 1,
    'static void rpBootHook();': 1,
    'cpBootHook(); // GTA-GFX-COURTYARD-PROPS HOOK': 1,
    'gpBootHook(); // GTA-GFX-PARTICLES HOOK': 1,
    'wfBootHook(); // GTA-GFX-WATER-FLAGS HOOK': 1,
    'rpBootHook(); // GTA-GFX-RAIN-PUDDLES HOOK': 1,
    'gpFrameHook(dt); // GTA-GFX-PARTICLES HOOK': 1,
    'gpRenderTickHook(); // GTA-GFX-PARTICLES HOOK': 1,
    'hdTick(&g_hdState, dt, drivingBulli ? bulliX : playerX,': 1,
    'hdDrawBanner(&g_hdState, gtaMapHookRectA, gtaMapHookText, q);': 1,
    'hdDrawBanner(&g_hdState, gtaMapHookRectA, gtaMapHookText, q); // GTA-HESEPE-DISCOVERY HOOK': 1,
    'unsigned int hdMask;': 1,
    'checkpoint.hdMask = hdGetMask(&g_hdState);': 1,
    'hdSetMask(&g_hdState, checkpoint.hdMask);': 1,
    'hdInit(&g_hdState);': 1,
    'rpTick(&g_rpState, &g_rpHost, dt, weatherState,': 1,
    'wfTick(&g_wfState, &g_wfHost, dt, glowAmt);': 1,
    'if (!g_vlEnabled && !g_wfEnabled) return;': 1,
    'if (g_vlEnabled) vlTick(&g_vlState, &g_vlHost, dt, glowAmt);': 1,
    '#include "gta_ps2_gfx_sky_celestials.h"': 1,
    'static void celQuadSinkFn': 1,
    'celDrawSky(dayClock,': 1,
    '#include "gta_ps2_gfx_traffic_lights.h"': 1,
    'static void tlBootHook();': 1,
    'static void tlBootHook() {': 1,
    'static void tlRenderTickHook() {': 1,
    'static TlState g_tlState;': 1,
    'static int tlHostAddBox': 1,
    'tlBootHook(); // GTA-GFX-TRAFFIC-LIGHTS HOOK': 1,
    'if (g_tlEnabled) tlRenderTickHook();': 1,
    '#include "gta_ps2_gfx_foliage_fences.h"': 1,
    'static GfxFolState g_gfxFolState;': 1,
    'static void gfxFolBootHook() {': 1,
    'gfxFolBootHook(); // GTA-GFX-FOLIAGE-FENCES HOOK': 1,
    '#include "gta_ps2_gfx_hall_interior.h"': 1,
    'gtaGfxHallInteriorBuild(); // GTA-GFX-HALL-INTERIOR HOOK': 1,
    '#include "gta_ps2_photo_polish.h"': 1,
    'static void ppQuadSink': 1,
    'static float ppTextSink': 1,
    'ppOnEnter(dayClock, weatherState);': 1,
    'ppOnExit(&dayClock, &weatherState);': 1,
    'ppStepInput(ppSqEdge, ppL1Edge, ppR1Edge, &ppHour, &ppWeather);': 1,
    'ppDraw(ppQuadSink, q, ppTextSink, q, ppStreet, dayClock);': 1,
    '#include "gta_ps2_gfx_bus_shelters.h"': 1,
    'static void gfxBusBootHook();': 1,
    'static void gfxBusBootHook() {': 1,
    'struct GfxBusShelterAdapter': 1,
    'static GfxBusShelterState g_gfxBusState;': 1,
    'gfxBusBootHook(); // GTA-GFX-BUS-SHELTERS HOOK: 6 Haltestellen': 1,
    '#include "gta_ps2_gfx_guardrails_posts.h"': 1,
    'static void gfxGuardBootHook();': 1,
    'static void gfxGuardBootHook() {': 1,
    'struct GtaGfxGuardAdapter': 1,
    'static GtaGfxGuardState g_gfxGuardState;': 1,
    'gfxGuardBootHook(); // GTA-GFX-GUARDRAILS-POSTS HOOK: B68-Leitplanken': 1,
    '#include "gta_ps2_gfx_bulli_upgrades.h"': 1,
    'static void bulliUpBootHook();': 1,
    'static void bulliUpStoreDt(float dt);': 1,
    'static void bulliUpFrameHook();': 1,
    'static void bulliUpBootHook() {': 1,
    'static void bulliUpFrameHook() {': 1,
    'struct GtaBulliUpAdapter': 1,
    'static BulliUpState g_bulliUpState;': 1,
    'bulliUpBootHook(); // GTA-GFX-BULLI-UPGRADES HOOK: 8 Upgrade': 1,
    'bulliUpStoreDt(dt); // GTA-GFX-BULLI-UPGRADES HOOK': 1,
    'bulliUpFrameHook(); // GTA-GFX-BULLI-UPGRADES HOOK: 8 Upgrade': 1,
    '#include "gta_ps2_gfx_heim_expansions_3d.h"': 1,
    'static void he3dBootHook();': 1,
    'static void he3dBootHook() {': 1,
    'static void he3dRenderTickHook() {': 1,
    'static He3dState g_he3dState;': 1,
    'static int he3dHostAddBox': 1,
    'he3dBootHook(); // GTA-GFX-HEIM-EXP3D HOOK': 1,
    'he3dRenderTickHook(); // GTA-GFX-HEIM-EXP3D HOOK': 1,
}


def main_static_checks():
    raw = MAIN.read_bytes().decode("latin-1")
    code = strip_code(raw)
    check(bracket_balance(code), "Klammerbilanz main_ps2.cpp (code)")
    mism = []
    for needle, want in HOOK_COUNTS.items():
        got = raw.count(needle)
        if got != want:
            mism.append(f"{needle[:44]!r} want={want} got={got}")
    check(not mism, "Welle-7+8+9+10-Hook-Zaehltabelle exakt",
          "; ".join(mism[:10]))
    # --- Reihenfolge Weltbau: statisch vor Spieler, dynamisch danach ---
    br = raw.find("static void buildRoom()")
    seq = ['gtaGfxHallInteriorBuild(); // GTA-GFX-HALL-INTERIOR HOOK',
           'hesepe1to1BuildAll();',
           'gfxFolBootHook(); // GTA-GFX-FOLIAGE-FENCES HOOK',
           'cpBootHook(); // GTA-GFX-COURTYARD-PROPS HOOK',
           'gfxStaticBootHook(); // GTA-GFX-DETAILS HOOK:',
           'gfxGuardBootHook(); // GTA-GFX-GUARDRAILS-POSTS HOOK',
           'gfxBusBootHook(); // GTA-GFX-BUS-SHELTERS HOOK',
           'playerCpuStart = numCpuBoxes',
           'playerCpuCount = numCpuBoxes - playerCpuStart;',
           'gfxBootHook(); // GTA-GFX-LIGHTING HOOK: 26 Boxen',
           'vlBootHook(); // WAVE4-VL HOOK',
           'rlBootHook(); // GTA-RURAL-LIFE HOOK',
           'gfxDynBootHook(); // GTA-GFX-DETAILS HOOK:',
           'bulliUpBootHook(); // GTA-GFX-BULLI-UPGRADES HOOK: 8 Upgrade',
           'nlBootHook(); // WAVE5-NL HOOK',
           'tlBootHook(); // GTA-GFX-TRAFFIC-LIGHTS HOOK',
           'rpBootHook(); // GTA-GFX-RAIN-PUDDLES HOOK',
           'wfBootHook(); // GTA-GFX-WATER-FLAGS HOOK',
           'gpBootHook(); // GTA-GFX-PARTICLES HOOK',
           'he3dBootHook(); // GTA-GFX-HEIM-EXP3D HOOK']
    lines_seq = [line_of(raw, n, br) for n in seq]
    ok_seq = all(x > 0 for x in lines_seq) and lines_seq == sorted(lines_seq) \
        and len(set(lines_seq)) == len(lines_seq)
    check(ok_seq, "Boot-Reihenfolge Welle 10: 46 Hall + 60 Foliage + 59 Hof + 100 Details + 46 Guardrails + 54 Bus statisch VOR "
          "playerCpuStart, 26+8+14+24+28+28+20+20+16+24 dynamische Boxen DANACH",
          str(lines_seq))
    rr = raw.find("static void renderFrame()")
    seq_r = ['updateDayLighting(); //',
             'gfxPrepareFrame(&g_gfxLight',
             'gfxFrameHook(); // GTA-GFX-LIGHTING HOOK: 26 Schatten',
             'bulliUpFrameHook(); // GTA-GFX-BULLI-UPGRADES HOOK',
             'vlRenderTickHook(); // WAVE4-VL HOOK',
             'gpRenderTickHook(); // GTA-GFX-PARTICLES HOOK',
             'he3dRenderTickHook(); // GTA-GFX-HEIM-EXP3D HOOK',
             'rlRenderTickHook(); // GTA-RURAL-LIFE HOOK',
             'gfxRenderTickHook(); // GTA-GFX-DETAILS HOOK:']
    lines_r = [line_of(raw, n, rr) for n in seq_r]
    ok_r = all(x > 0 for x in lines_r) and lines_r == sorted(lines_r)
    check(ok_r, "Render-Reihenfolge Welle 10: updateDayLighting -> gfxPrepare -> gfxFrame -> bulliUp -> "
          "vl -> gpParticles -> he3d -> rl -> gfxDetails", str(lines_r))
    vdef = raw.find("static void vlRenderTickHook() {")
    tseq = ['nlTick(&g_nlState', 'tlRenderTickHook(); // GTA-GFX-TRAFFIC-LIGHTS HOOK', 'rpTick(&g_rpState', 'wfTick(&g_wfState']
    tlines = [line_of(raw, n, vdef) for n in tseq]
    check(all(x > 0 for x in tlines) and tlines == sorted(tlines),
          "RenderTick-Reihenfolge in vlRenderTickHook: nl -> tl -> rp -> wf",
          str(tlines))
    # HUD-Vorrang zeilengenau: die Guard-Zeile direkt ueber dem
    # hdDrawBanner-Aufruf traegt Fanfare- UND Toast-Bedingung
    # (dieselbe Teilzeichenkette steht auch am Radio-EQ-Banner).
    rawsplit = raw.splitlines()
    hd_line = line_of(raw, "hdDrawBanner(&g_hdState")
    guard_line = rawsplit[hd_line - 2] if hd_line >= 2 else ""
    check(hd_line > 0 and "!gmpFanfareActive(&g_polish)" in guard_line
          and "!trIsShowing()" in guard_line,
          "HUD-Vorrang: hdDrawBanner nur ohne Fanfare und ohne Trophaeen-Toast",
          f"line={hd_line} guard={guard_line.strip()[:110]}")
    # --- Forward-Deklarationen vor erstem Aufruf ---
    def before(decl, call, label):
        d = line_of(raw, decl)
        c = line_of(raw, call, d if d > 0 else 0)
        check(d > 0 and c > d, label, f"decl={d} call={c}")
    before('static void gfxBootHook();', 'gfxBootHook(); // GTA-GFX-LIGHTING HOOK: 26 Boxen',
           "gfxBootHook: Forward-Deklaration vor Aufruf")
    before('static void gfxFrameHook();', 'gfxFrameHook(); // GTA-GFX-LIGHTING HOOK: 26 Schatten',
           "gfxFrameHook: Forward-Deklaration vor Aufruf")
    before('static void gfxStaticBootHook();', 'gfxStaticBootHook(); // GTA-GFX-DETAILS HOOK: Fahrbahnmarkierungen',
           "gfxStaticBootHook: Forward-Deklaration vor Aufruf")
    before('static void gfxDynBootHook();', 'gfxDynBootHook(); // GTA-GFX-DETAILS HOOK:',
           "gfxDynBootHook: Forward-Deklaration vor Aufruf")
    before('static void gfxRenderTickHook();', 'gfxRenderTickHook(); // GTA-GFX-DETAILS HOOK: Abendfenster',
           "gfxRenderTickHook: Forward-Deklaration vor Aufruf")
    before('static void rlBootHook();', 'rlBootHook(); // GTA-RURAL-LIFE HOOK',
           "rlBootHook: Forward-Deklaration vor Aufruf")
    before('static void rlFrameHook(float dt);', 'rlFrameHook(dt); // GTA-RURAL-LIFE HOOK',
           "rlFrameHook: Forward-Deklaration vor Aufruf")
    before('static void cpBootHook();', 'cpBootHook(); // GTA-GFX-COURTYARD-PROPS HOOK',
           "cpBootHook: Forward-Deklaration vor Aufruf")
    before('static void gpBootHook();', 'gpBootHook(); // GTA-GFX-PARTICLES HOOK',
           "gpBootHook: Forward-Deklaration vor Aufruf")
    before('static void gpFrameHook(float dt);', 'gpFrameHook(dt); // GTA-GFX-PARTICLES HOOK',
           "gpFrameHook: Forward-Deklaration vor Aufruf")
    before('static void wfBootHook();', 'wfBootHook(); // GTA-GFX-WATER-FLAGS HOOK',
           "wfBootHook: Forward-Deklaration vor Aufruf")
    before('static void rpBootHook();', 'rpBootHook(); // GTA-GFX-RAIN-PUDDLES HOOK',
           "rpBootHook: Forward-Deklaration vor Aufruf")
    before('static void tlBootHook();', 'tlBootHook(); // GTA-GFX-TRAFFIC-LIGHTS HOOK',
           "tlBootHook: Forward-Deklaration vor Aufruf")
    before('static void gfxBusBootHook();', '    gfxBusBootHook(); // GTA-GFX-BUS-SHELTERS HOOK: 6 Haltestellen',
           "gfxBusBootHook: Forward-Deklaration vor Aufruf")
    before('static void gfxGuardBootHook();', '    gfxGuardBootHook(); // GTA-GFX-GUARDRAILS-POSTS HOOK: B68-Leitplanken',
           "gfxGuardBootHook: Forward-Deklaration vor Aufruf")
    before('static void bulliUpBootHook();', 'bulliUpBootHook(); // GTA-GFX-BULLI-UPGRADES HOOK: 8 Upgrade',
           "bulliUpBootHook: Forward-Deklaration vor Aufruf")
    before('static void bulliUpStoreDt(float dt);', 'bulliUpStoreDt(dt); // GTA-GFX-BULLI-UPGRADES HOOK',
           "bulliUpStoreDt: Forward-Deklaration vor Aufruf")
    before('static void bulliUpFrameHook();', 'bulliUpFrameHook(); // GTA-GFX-BULLI-UPGRADES HOOK: 8 Upgrade',
           "bulliUpFrameHook: Forward-Deklaration vor Aufruf")
    before('static void he3dBootHook();', 'he3dBootHook(); // GTA-GFX-HEIM-EXP3D HOOK',
           "he3dBootHook: Forward-Deklaration vor Aufruf")
    # --- Includes vor Typen/Adapter, Sink vor drawRadar, Call hinter Glas ---
    pairs = [('#include "gta_ps2_gfx_lighting.h"', 'static GtaGfxLightState g_gfxLight;',
              "Lighting-Include vor Zustand"),
             ('#include "gta_ps2_gfx_details.h"', 'struct GtaGfxAdapter',
              "Details-Include vor Adapter"),
             ('#include "gta_hesepe_rural_life.h"', 'struct HesepeRlAdapter',
              "Rural-Include vor Adapter"),
             ('#include "gta_radar_roads_1to1.h"', 'static void rr1QuadSink',
              "Radar-Include vor Sink"),
             ('static void rr1QuadSink', 'static void drawRadar(',
              "Sink-Adapter vor drawRadar"),
             ('static void drawRadar(', 'emitGlassPanel(q, 538.0f, 346.0f',
              "drawRadar-Kopf vor Hintergrundquad"),
             ('emitGlassPanel(q, 538.0f, 346.0f', 'rr1Draw(rrFocusX',
              "rr1Draw direkt hinter Hintergrundquad"),
             ('#include "gta_hesepe_discovery.h"', 'static GtaHesepeDiscovery g_hdState;',
              "Discovery-Include vor Zustand"),
             ('#include "gta_ps2_gfx_courtyard_props.h"', 'static int cpHostAddBox',
              "Courtyard-Include vor Adapter"),
             ('#include "gta_ps2_gfx_particles.h"', 'static int gpHostAddBox',
              "Particles-Include vor Adapter"),
             ('#include "gta_ps2_gfx_water_flags.h"', 'static int wfHostAddBox',
              "Water-Include vor Adapter"),
             ('#include "gta_ps2_gfx_rain_puddles.h"', 'static int rpHostAddBox',
              "Rain-Include vor Adapter"),
             ('#include "gta_ps2_gfx_sky_celestials.h"', 'static void celQuadSinkFn',
              "Sky-Include vor Sink"),
             ('#include "gta_ps2_gfx_traffic_lights.h"', 'static int tlHostAddBox',
              "Traffic-Include vor Adapter"),
             ('#include "gta_ps2_gfx_foliage_fences.h"', 'static int gfxFolHostAddBox',
              "Foliage-Include vor Adapter"),
             ('#include "gta_ps2_gfx_hall_interior.h"', 'gtaGfxHallInteriorBuild(); // GTA-GFX-HALL-INTERIOR HOOK',
              "Hall-Include vor Build-Aufruf"),
             ('#include "gta_ps2_photo_polish.h"', 'static void ppQuadSink',
              "Photo-Include vor Adapter"),
             ('gtaSkyDraw(&fxOut', 'celDrawSky(dayClock,',
              "celDrawSky direkt nach gtaSkyDraw"),
             ('ppDraw(ppQuadSink', 'const char *nt = gpcNoticeText(&g_gpc);',
              "ppDraw vor Fotomodus-Notice"),
             ('#include "gta_ps2_gfx_bus_shelters.h"', 'struct GfxBusShelterAdapter',
              "Bus-Include vor Adapter"),
             ('#include "gta_ps2_gfx_guardrails_posts.h"', 'struct GtaGfxGuardAdapter',
              "Guard-Include vor Adapter"),
             ('#include "gta_ps2_gfx_bulli_upgrades.h"', 'struct GtaBulliUpAdapter',
              "Bulli-Include vor Adapter"),
             ('#include "gta_ps2_gfx_heim_expansions_3d.h"', 'static int he3dHostAddBox',
              "Heim-Include vor Adapter"),
             ('static void vlAxesFromRPY(float yaw, float pitch, float roll,', 'struct GtaBulliUpAdapter',
              "vlAxes vor Bulli-Adapter"),
             ('static void vlAxesFromRPY(float yaw, float pitch, float roll,', 'struct GfxBusShelterAdapter',
              "vlAxes vor Bus-Adapter"),
             ('static void vlAxesFromRPY(float yaw, float pitch, float roll,', 'struct GtaGfxGuardAdapter',
              "vlAxes vor Guard-Adapter")]
    for a, b, label in pairs:
        la = line_of(raw, a)
        lb = line_of(raw, b, la if la > 0 else 0)
        check(la > 0 and lb > la, label, f"a={la} b={lb}")
    glass = line_of(raw, 'emitGlassPanel(q, 538.0f, 346.0f')
    call = line_of(raw, 'rr1Draw(rrFocusX')
    check(0 < call - glass <= 10, "rr1Draw max. 10 Zeilen hinter Glasquad",
          f"glass={glass} call={call}")
    # --- Blitzstart ---
    check(code.count("aliveRunSelfTest()") == 0,
          "Boot ohne aliveRunSelfTest-Aufruf (gestrippt = 0)")
    check(raw.count("POI_COUNT, 1);") == 1,
          "Blitzstart selftest=1 (POI_COUNT, 1) unangetastet")
    # --- Poolwachen / Budget ---
    for needle, label in [
            ('static CpuBox cpuBoxes[3800];', "cpuBoxes[3800]-Pool vorhanden"),
            ('if (numCpuBoxes >= 3800)', "appendCpuBox-Poolwache 3800"),
            ('numCpuBoxes + GFX_STATIC_BOXES > 3800', "Details-statisch-Poolwache"),
            ('numCpuBoxes + GFX_DYN_BOXES > 3800', "Details-dyn-Poolwache"),
            ('numCpuBoxes + 16 > 3800', "Rural-Poolwache (+16)"),
            ('numCpuBoxes + VL_MAX_BOXES > 3800', "VL-Poolwache vorhanden"),
            ('numCpuBoxes + 30 > 3800', "NL-Poolwache vorhanden"),
            ('numCpuBoxes + CP_TOTAL_BOXES + 2 > 3800', "Courtyard-Poolwache (59+2)"),
            ('numCpuBoxes + 20 > 3800', "Particles-Poolwache (+20, 16 Slots)"),
            ('hesepe water flags neon AUS: cpuBoxes=%d + 24 > 3800', "Water-Poolwache (+24)"),
            ('rain puddles AUS: cpuBoxes=%d + 24 > 3800', "Rain-Poolwache (+24)"),
            ('numCpuBoxes + FFX_BOX_COUNT > 3800', "Foliage-Poolwache (60)"),
            ('numCpuBoxes + 32 > 3800', "Traffic-Poolwache (+32)"),
            ('numCpuBoxes + GFXBUS_TOTAL_BOXES > 3800', "Bus-Poolwache (54)"),
            ('numCpuBoxes + GFXG_TOTAL_BOXES > 3800', "Guardrails-Poolwache (46)"),
            ('3800 - numCpuBoxes < BU_POOL_MIN_FREE', "Bulli-Poolwache (12 frei)"),
            ('numCpuBoxes + 28 > 3800', "Heim-Poolwache (+28)")]:
        check(code.count(needle) == 1 if needle.startswith("numCpuBoxes") or needle.startswith("static CpuBox") or needle.startswith("if (") else raw.count(needle) == 1, label, f"count={raw.count(needle)}")
    print("       Budget Welle 10: 46 Hall + 60 Foliage + 59 Hof + 100 Details "
          "+ 46 Guardrails + 54 Bus statisch + 26 Lighting + 8 Bulli + 24 Abendfenster + 14 Rural "
          "+ 28 Nachtlaternen + 28 Traffic + 20 Rain + 20 Water + 16 Particles + 24 Heim "
          "dynamisch; Sky/Photo 0 Boxen; Gesamt ~3050 + 54 + 46 + 8 + 24 = ~3182 "
          "<= 3800 (618 Reserve, alle Module mit 3800-Wache lautend aus)")
    # --- Eingefuegte Hook-Zeilen (Diff gegen Basis): 0 C++11, 0 wallCols ---
    r = subprocess.run(["git", "-C", str(ROOT), "diff", BASE_COMMIT, "--",
                        "renderware/poc-ps2/main_ps2.cpp"],
                       capture_output=True, text=True)
    added = [ln[1:] for ln in (r.stdout or "").splitlines()
             if ln.startswith("+") and not ln.startswith("+++")]
    check(r.returncode == 0 and len(added) > 300,
          "Diff gegen Basis lesbar, Hook-Zeilen vorhanden",
          f"exit={r.returncode} added={len(added)}")
    added_code = strip_code("\n".join(added))
    tok_hits = []
    for pat, label in CPP11_HOOK_TOKENS:
        hits = re.findall(pat, added_code)
        if hits:
            tok_hits.append(f"{label}={len(hits)}")
    check(not tok_hits, "0 C++11-Tokens in den eingefuegten Hook-Zeilen",
          "; ".join(tok_hits[:10]))
    check("addWallCol" not in added_code,
          "0 addWallCol in den eingefuegten Hook-Zeilen (0 wallCols)")
    # --- Verbotene Dateien unveraendert gegen Basis ---
    forbidden = [p for p in ["src", "renderware/poc-ps2/gui",
                             "renderware/poc-ps2/meshes_embedded.h",
                             "renderware/poc-ps2/audio_sfx_v2.h"]
                 if (ROOT / p).exists()]
    r2 = subprocess.run(["git", "-C", str(ROOT), "diff", "--name-only",
                         BASE_COMMIT, "--"] + forbidden,
                        capture_output=True, text=True)
    changed = [ln for ln in (r2.stdout or "").splitlines() if ln.strip()]
    check(r2.returncode == 0 and not changed,
          "Verbotene Dateien unveraendert (src/gui/meshes/audio)",
          ", ".join(changed[:8]))


def parse_tex_header(text):
    decls = re.findall(
        r"static\s+const\s+unsigned\s+char\s+(\w+)((?:\[\d+\])+)\s*=", text)
    pal_at = text.index("kCc0Pal")
    idx_at = text.index("kCc0Idx")
    pal_nums = [int(v) for v in
                re.findall(r"\d+", text[pal_at:idx_at].split("=", 1)[1])]
    idx_nums = [int(v) for v in
                re.findall(r"\d+", text[idx_at:].split("=", 1)[1])]
    return decls, pal_nums, idx_nums


def texture_checks():
    cur_path = POC / "textures_embedded_v2.h"
    cur_text = cur_path.read_bytes().decode("utf-8", "replace")
    decls_c, pal_c, idx_c = parse_tex_header(cur_text)
    want_decls = [('kCc0Pal', '[10][64][3]'), ('kCc0Idx', '[10][16384]')]
    check(decls_c == want_decls,
          "Textur-Symbole/Formen v3 (kCc0Pal[10][64][3], kCc0Idx[10][16384])",
          f"cur={decls_c}")
    check(len(pal_c) == 10 * 64 * 3 and len(idx_c) == 10 * 16384,
          "Elementzahlen v3 identisch (0 Extra-VRAM)",
          f"pal={len(pal_c)} idx={len(idx_c)}")
    check(min(pal_c) >= 0 and max(pal_c) <= 255 and max(idx_c) <= 63,
          "Wertebereiche v3: Palette 0..255, Indizes 0..63",
          f"pal {min(pal_c)}..{max(pal_c)} idxMax={max(idx_c)}")
    gen_comment = "Erzeugt von tools/upgrade_ps2_textures_v3.py" in cur_text
    check(gen_comment, "Header traegt Erzeuger-Kommentar des v3-Tools")
    r = subprocess.run(["git", "-C", str(ROOT), "diff", "--name-only",
                        BASE_COMMIT, "--",
                        "renderware/poc-ps2/textures_embedded_v2.h"],
                       capture_output=True, text=True)
    changed = [ln for ln in (r.stdout or "").splitlines() if ln.strip()]
    check(r.returncode == 0 and not changed,
          "Texturen v3 unveraendert gegen Basis 214700b (Welle 10 fasst sie nicht an)",
          ", ".join(changed[:4]) + (r.stderr or "")[:200])

def idempotence_checks():
    scripts = ["apply_ps2_gfx_bus_shelters.py", "apply_ps2_gfx_guardrails_posts.py",
               "apply_ps2_gfx_bulli_upgrades.py", "apply_ps2_gfx_heim_expansions_3d.py"]
    before = hashlib.sha256(MAIN.read_bytes()).hexdigest()
    runner_ok = True
    notes = []
    for name in scripts:
        script = POC / "tools" / name
        r = subprocess.run([sys.executable, str(script), "--apply"],
                           capture_output=True, text=True)
        out = (r.stdout or "") + (r.stderr or "")
        second_clean = ("0 Aenderungen" in out or "Aenderungen=0" in out
                        or "UNVERAENDERT" in out or "idempotent" in out)
        notes.append(f"{name}: exit={r.returncode} clean={second_clean}")
        if r.returncode != 0 or not second_clean:
            runner_ok = False
    after = hashlib.sha256(MAIN.read_bytes()).hexdigest()
    check(runner_ok and before == after,
          "Idempotenz aller 4 Welle-10-Apply-Skripte (2. Lauf = 0 Aenderungen)",
          "; ".join(notes))


def main():
    print("=== PS2 Welle 10 Grand Unified (wt-138, Basis 214700b, 46 Header) ===")
    header_checks()
    compile_and_run()
    main_static_checks()
    texture_checks()
    idempotence_checks()
    print(f"=== ERGEBNIS: {'PASS' if not FAILURES else 'FAIL'} "
          f"({len(FAILURES)} Fehler) ===")
    for f in FAILURES:
        print(f"  FAIL: {f}")
    return 1 if FAILURES else 0


if __name__ == "__main__":
    sys.exit(main())






