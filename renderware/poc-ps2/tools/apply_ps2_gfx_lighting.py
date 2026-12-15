#!/usr/bin/env python3
"""GTA-GFX-LIGHTING Patch fuer main_ps2.cpp (PS2-Fassung Asylheim).

Verdrahtet das Grafik-Modul gta_ps2_gfx_lighting.h (64er-LUT-
Sonne, echte 3-Seiten-Beleuchtung, Horizont-Distanznebel,
18 Boden-Kontaktschatten + 8 Nacht-Lichtkegel = 26 dynamische
CpuBoxen, 0 wallCols) sauber in die Engine:

  1. #include "gta_ps2_gfx_lighting.h" hinter gta_weather_fx.h
  2. Zustand g_gfxLight + Hook-Vorabdeklarationen hinter
     g_bulliFeel (vor Weltbau und Renderer sichtbar)
  3. gfxBootHook() nach playerCpuStart/playerCpuCount: legt die
     26 Boxen im dynamischen Pool ab playerCpuStart an
     (Waecher cpuBoxes[3800] in appendCpuBox), geparkt z -50
  4. gfxBootHook/gfxFrameHook Definitionen vor renderFrame
     (Frame-Hook liest Bulli/Spieler, g_alive-Slots 0..13 und
     die 2 naechsten Bewohner und poseiert ueber poseWeaponBox)
  5. gfxPrepareFrame + daySunDir-Sync + gfxFrameHook je Bild in
     renderFrame direkt nach updateDayLighting (Meshes teilen
     damit die LUT-Sonne statt der Laufzeit-Winkelfunktionen)
  6. emitCpuBox: alte Flaechenformel durch
     gfxLightFaceMult256/gfxLightFaceRgb ersetzt (3-Seiten-
     Sonne/Himmel/Schatten, Musterpfad nutzt dieselben Tints)
  7. fogFactor delegiert an gfxFogFactor (Horizontnebel-Stand
     aus gfxPrepareFrame, Range = dynFogStart/dynFogEnd)
  8. emitViewTriFlat blendet ueber gfxApplyHorizonFog

Jeder Schritt ist an einem exakten Ankertext festgemacht und
idempotent: Ein bereits eingesetzter Schritt wird uebersprungen
(zweiter Lauf = 0 Aenderungen). Fehlt ein Anker oder ist er nicht
eindeutig (anderer Quellstand, z. B. Wave 6), bricht das Skript
laut ab, statt halb zu patchen. Ohne --apply (oder mit
--dry-run) wird nur der Bericht gedruckt; --dry-run endet mit 0.
Die Datei wird als Latin-1-Bytes gelesen/geschrieben und die
vorhandene Zeilenendungs-Art (CRLF/LF) wird uebernommen.

Aufruf:
  python apply_ps2_gfx_lighting.py [--dry-run|--apply|--write]
      [--target PFAD]
Kein --apply/--write = Trockenlauf. Standardziel ist
../main_ps2.cpp relativ zu diesem Skript.
"""
import argparse
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
DEFAULT_TARGET = HERE.parent / "main_ps2.cpp"

MARK_HOOK = "// GTA-GFX-LIGHTING HOOK"

ANCHOR_INCLUDE = ('#include "gta_weather_fx.h" // PS2-WEATHER-FX HOOK: '
                  'Fahrtwind-Regenstreifen + Wetterleuchten '
                  '(max. 25 Quads, Alpha <= 44, nur draussen)')
INSERT_INCLUDE = [
    '#include "gta_ps2_gfx_lighting.h" // GTA-GFX-LIGHTING HOOK: LUT-Sonne, 3-Seiten-Shading, Kontaktschatten + Lichtkegel (26 Boxen)',
]

ANCHOR_STATE = 'static GtaBulliFeel::BulliFeelState g_bulliFeel;'
INSERT_STATE = [
    '// GTA-GFX-LIGHTING HOOK: LUT-Sonnenstand + 26 dynamische Schatten-/Lichtboxen (Boot/Frame unten).',
    'static GtaGfxLightState g_gfxLight;',
    'static void gfxBootHook(); // GTA-GFX-LIGHTING HOOK (Definition vor renderFrame)',
    'static void gfxFrameHook(); // GTA-GFX-LIGHTING HOOK (Definition vor renderFrame)',
]

ANCHOR_BOOT = '    playerCpuCount = numCpuBoxes - playerCpuStart;'
INSERT_BOOT = [
    '    gfxBootHook(); // GTA-GFX-LIGHTING HOOK: 26 Boxen im dynamischen Pool ab playerCpuStart anlegen (0 wallCols)',
]

ANCHOR_DEFS = 'static void renderFrame() {'
INSERT_DEFS = [
    '// GTA-GFX-LIGHTING HOOK: Boot/Frame der 26 dynamischen Schatten- und',
    '// Lichtkegel-Boxen. Boot legt sie EINMALIG hinter dem Spieler-Block in',
    '// den dynamischen Pool (appendCpuBox-Wache cpuBoxes[3800]); der Frame-',
    '// Hook poseiert sie O(1) je Bild aus Bulli/Spieler/Alive-Slots/Bewohnern.',
    '// Inaktive Boxen werden versteckt UND auf z -50 geparkt (nie sichtbar).',
    'static void gfxBootHook() {',
    '    if (g_gfxLight.boxesReady) return;',
    '    float cen[3] = {0.0f, 0.0f, -50.0f};',
    '    float ax0[3] = {1, 0, 0}, ax1[3] = {0, 1, 0}, ax2[3] = {0, 0, 1};',
    '    int i;',
    '    for (i = 0; i < GFX_SHADOW_COUNT; i++) {',
    '        float hx = 2.10f, hy = 0.95f;',
    '        if (i == 0) { hx = 2.30f; hy = 1.05f; }',
    '        else if (i == 1 || i >= 16) { hx = 0.42f; hy = 0.42f; }',
    '        else if (i == 12) { hx = 5.20f; hy = 1.25f; }',
    '        else if (i >= 13 && i <= 15) { hx = 5.00f; hy = 1.30f; }',
    '        int idx = appendCpuBox(cen, ax0, ax1, ax2, hx, hy, 0.02f, 0.0f,',
    '                               makeColor(24, 26, 32));',
    '        g_gfxLight.shadowCpu[i] = idx;',
    '        if (idx >= 0) { cpuBoxes[idx].glow = 0; cpuBoxes[idx].hidden = 1; }',
    '    }',
    '    for (i = 0; i < GFX_CONE_COUNT; i++) {',
    '        bool head = (i < 2);',
    '        float hx = head ? 2.30f : 1.60f;',
    '        float hy = head ? 0.34f : 1.60f;',
    '        RGBA col = head ? makeColor(235, 215, 150) : makeColor(235, 196, 120);',
    '        int idx = appendCpuBox(cen, ax0, ax1, ax2, hx, hy,',
    '                               head ? 0.03f : 0.02f, 0.0f, col);',
    '        g_gfxLight.coneCpu[i] = idx;',
    '        if (idx >= 0) { cpuBoxes[idx].glow = 1; cpuBoxes[idx].hidden = 1; }',
    '    }',
    '    g_gfxLight.boxesReady = (g_gfxLight.shadowCpu[0] >= 0) ? 1 : 0;',
    '}',
    'static void gfxFrameHook() {',
    '    GfxFrameInput in;',
    '    GfxBoxPose poses[GFX_DYNAMIC_BOXES];',
    '    int i, n, best1, best2;',
    '    float bd1, bd2;',
    '    memset(&in, 0, sizeof(in));',
    '    in.bulliX = bulliX; in.bulliY = bulliY; in.bulliYaw = bulliYaw;',
    '    in.drivingBulli = drivingBulli ? 1 : 0;',
    '    in.playerX = playerX; in.playerY = playerY; in.playerActive = 1;',
    '    in.glowAmt = glowAmt;',
    '    in.vehicleCount = aliveEnabled ? ALIVE_SLOT_COUNT : 0;',
    '    for (i = 0; i < ALIVE_SLOT_COUNT; i++) {',
    '        in.vehicles[i].x = g_alive.slots[i].x;',
    '        in.vehicles[i].y = g_alive.slots[i].y;',
    '        in.vehicles[i].yaw = g_alive.slots[i].yaw;',
    '        in.vehicles[i].active = (!g_alive.slots[i].hidden) ? 1 : 0;',
    '        in.vehicles[i].kind = (i == ALIVE_BUS_SLOT) ? 1',
    '            : ((i >= ALIVE_TRAIN_FIRST_SLOT) ? 2 : 0);',
    '    }',
    '    best1 = -1; best2 = -1; bd1 = 1e30f; bd2 = 1e30f;',
    '    for (i = 0; i < numNpcs; i++) {',
    '        float dx, dy, d2;',
    '        if (npcs[i].kind != NPC_RESIDENT || !npcs[i].joined || npcs[i].dead) continue;',
    '        dx = npcs[i].curX - playerX; dy = npcs[i].curY - playerY;',
    '        d2 = dx * dx + dy * dy;',
    '        if (d2 < bd1) { best2 = best1; bd2 = bd1; best1 = i; bd1 = d2; }',
    '        else if (d2 < bd2) { best2 = i; bd2 = d2; }',
    '    }',
    '    n = 0;',
    '    if (best1 >= 0) {',
    '        in.persons[n].x = npcs[best1].curX; in.persons[n].y = npcs[best1].curY;',
    '        in.persons[n].yaw = npcs[best1].yaw; in.persons[n].active = 1;',
    '        in.persons[n].kind = 3; n++;',
    '    }',
    '    if (best2 >= 0) {',
    '        in.persons[n].x = npcs[best2].curX; in.persons[n].y = npcs[best2].curY;',
    '        in.persons[n].yaw = npcs[best2].yaw; in.persons[n].active = 1;',
    '        in.persons[n].kind = 3; n++;',
    '    }',
    '    in.personCount = n;',
    '    gfxComputePoses(&g_gfxLight, &in, poses);',
    '    for (i = 0; i < GFX_DYNAMIC_BOXES; i++) {',
    '        int idx = (i < GFX_SHADOW_COUNT) ? g_gfxLight.shadowCpu[i]',
    '            : g_gfxLight.coneCpu[i - GFX_SHADOW_COUNT];',
    '        const GfxBoxPose *p = &poses[i];',
    '        CpuBox *b;',
    '        if (idx < 0 || idx >= numCpuBoxes) continue;',
    '        b = &cpuBoxes[idx];',
    '        b->col = makeColor(p->r, p->g, p->b);',
    '        b->colB = b->col;',
    '        b->glow = p->glow;',
    '        if (p->visible) {',
    '            poseWeaponBox(idx, p->x, p->y, p->z, p->yaw, p->hx, p->hy, p->hz, true);',
    '        } else {',
    '            poseWeaponBox(idx, p->x, p->y, p->z, p->yaw, p->hx, p->hy, p->hz, false);',
    '            b->cen[0] = p->x; b->cen[1] = p->y; b->cen[2] = -50.0f; // GTA-GFX-LIGHTING HOOK: geparkt',
    '        }',
    '    }',
    '}',
]

ANCHOR_PREP = '    updateDayLighting(); // Tagesphase fuer Himmel, Nebel und Lichtton'
INSERT_PREP = [
    '    gfxPrepareFrame(&g_gfxLight, dayClock, weatherState, horR, horG, horB, dynFogStart, dynFogEnd); // GTA-GFX-LIGHTING HOOK: LUT-Sonne + Horizontnebel je Bild',
    '    g_gfxLight.glowAmt = glowAmt; // GTA-GFX-LIGHTING HOOK: echte Atmosphaeren-Glut fuer Fenster/Lampen',
    '    daySunDir[0] = g_gfxLight.sunX; daySunDir[1] = g_gfxLight.sunY; daySunDir[2] = g_gfxLight.sunZ; // GTA-GFX-LIGHTING HOOK: Meshes teilen die LUT-Sonne',
    '    gfxFrameHook(); // GTA-GFX-LIGHTING HOOK: 26 Schatten-/Lichtboxen poseieren',
]

OLD_SUNPTR_LINES = ['    const float *sun = daySunDir;']
NEW_SUNPTR_LINES = [
    '    // GTA-GFX-LIGHTING HOOK: daySunDir wird je Bild aus der LUT in renderFrame gesetzt.',
]

OLD_EMIT_LINES = [
    '        float nd = nw[0] * sun[0] + nw[1] * sun[1] + nw[2] * sun[2];',
    '        if (nd < 0) nd = 0;',
    '        float shade = (dayAmb + daySunI * 0.40f * nd) * objVary;',
    '        if (nw[2] < -0.7f) shade *= 0.72f;',
    '        else if (nw[2] > 0.7f) shade *= 1.06f;',
    '        float lr = dayLightR, lg = dayLightG, lb = dayLightB;',
    '        if (b->glow && glowAmt > 0.02f) {',
    '            float gm = glowAmt;',
    '            lr += (1.22f - lr) * gm;',
    '            lg += (1.05f - lg) * gm;',
    '            lb += (0.78f - lb) * gm;',
    '            shade += (0.95f - shade) * gm;',
    '        }',
    '        int r = (int)(b->col.red * shade * lr);',
    '        int g = (int)(b->col.green * shade * lg);',
    '        int bl = (int)(b->col.blue * shade * lb);',
]
NEW_EMIT_LINES = [
    '        // GTA-GFX-LIGHTING HOOK: 3-Seiten-Sonne/Himmel/Schatten (LUT, Ganzzahl-Tints)',
    '        int gmr, gmg, gmb;',
    '        gfxLightFaceMult256(&g_gfxLight, nw[0], nw[1], nw[2], b->glow, &gmr, &gmg, &gmb);',
    '        { int ov256 = (int)(objVary * 256.0f + 0.5f); gmr = (gmr * ov256) >> 8; gmg = (gmg * ov256) >> 8; gmb = (gmb * ov256) >> 8; }',
    '        float shade = 1.0f;',
    '        float lr = (float)gmr / 256.0f, lg = (float)gmg / 256.0f, lb = (float)gmb / 256.0f;',
    '        int r, g, bl;',
    '        gfxLightFaceRgb(&g_gfxLight, b->col.red, b->col.green, b->col.blue, nw[0], nw[1], nw[2], b->glow, (int)(objVary * 256.0f + 0.5f), &r, &g, &bl);',
]

OLD_FOG_LINES = [
    'static inline float fogFactor(float depth) {',
    '    if (depth <= kFogStart) return 0.0f;',
    '    float f = (depth - kFogStart) * (kFogMax / kFogSpan);',
    '    return f > kFogMax ? kFogMax : f;',
    '}',
]
NEW_FOG_LINES = [
    'static inline float fogFactor(float depth) {',
    '    // GTA-GFX-LIGHTING HOOK: Horizontnebel-Stand aus gfxPrepareFrame (je Bild gesetzt)',
    '    return gfxFogFactor(&g_gfxLight, depth);',
    '}',
]

OLD_FLATFOG_LINES = [
    '        } else {',
    '            float hz = fogFactor(vz);',
    '            float omh = 1.0f - hz;',
    '            int fr = (int)(r * omh + horR * hz);',
    '            int fg = (int)(g * omh + horG * hz);',
    '            int fb = (int)(bl * omh + horB * hz);',
    '            t->cv[k][0] = (uint8)(fr < 0 ? 0 : (fr > 255 ? 255 : fr));',
    '            t->cv[k][1] = (uint8)(fg < 0 ? 0 : (fg > 255 ? 255 : fg));',
    '            t->cv[k][2] = (uint8)(fb < 0 ? 0 : (fb > 255 ? 255 : fb));',
    '        }',
]
NEW_FLATFOG_LINES = [
    '        } else {',
    '            int fr, fg, fb;',
    '            gfxApplyHorizonFog(&g_gfxLight, r, g, bl, vz, &fr, &fg, &fb); // GTA-GFX-LIGHTING HOOK: sanfter Horizontblend',
    '            t->cv[k][0] = (uint8)(fr < 0 ? 0 : (fr > 255 ? 255 : fr));',
    '            t->cv[k][1] = (uint8)(fg < 0 ? 0 : (fg > 255 ? 255 : fg));',
    '            t->cv[k][2] = (uint8)(fb < 0 ? 0 : (fb > 255 ? 255 : fb));',
    '        }',
]

# (Name, Marker, Ankerzeilen, neue Zeilen, Lage: after/before/replace)
STEPS = [
    ("1 Include gta_ps2_gfx_lighting.h", MARK_HOOK + ': LUT-Sonne',
     [ANCHOR_INCLUDE], INSERT_INCLUDE, "after"),
    ("2 Zustand g_gfxLight + Vorabdeklarationen",
     'static GtaGfxLightState g_gfxLight;',
     [ANCHOR_STATE], INSERT_STATE, "after"),
    ("3 gfxBootHook-Aufruf nach Spieler-Block",
     '    gfxBootHook(); ' + MARK_HOOK + ': 26 Boxen',
     [ANCHOR_BOOT], INSERT_BOOT, "after"),
    ("4 gfxBootHook/gfxFrameHook Definitionen",
     'static void gfxBootHook() {',
     [ANCHOR_DEFS], INSERT_DEFS, "before"),
    ("5 gfxPrepareFrame + Frame-Hook in renderFrame",
     'gfxPrepareFrame(&g_gfxLight',
     [ANCHOR_PREP], INSERT_PREP, "after"),
    ("6 daySunDir-Zeiger in emitCpuBox ersetzen",
     'daySunDir wird je Bild aus der LUT',
     OLD_SUNPTR_LINES, NEW_SUNPTR_LINES, "replace"),
    ("7 3-Seiten-Shading in emitCpuBox",
     'gfxLightFaceMult256(&g_gfxLight',
     OLD_EMIT_LINES, NEW_EMIT_LINES, "replace"),
    ("8 fogFactor an gfxFogFactor delegieren",
     'return gfxFogFactor(&g_gfxLight, depth);',
     OLD_FOG_LINES, NEW_FOG_LINES, "replace"),
    ("9 Horizontblend in emitViewTriFlat",
     'gfxApplyHorizonFog(&g_gfxLight, r, g, bl, vz',
     OLD_FLATFOG_LINES, NEW_FLATFOG_LINES, "replace"),
]


class AnchorError(Exception):
    pass


def patch_text(text, eol):
    """Wendet alle Schritte an; gibt (neuer Text, Bericht, Aenderungen)."""
    report = []
    changed = 0
    for name, marker, anchor_lines, new_lines, mode in STEPS:
        if marker in text:
            report.append("[SKIP] %s: bereits vorhanden (idempotent)" % name)
            continue
        anchor = eol.join(anchor_lines)
        count = text.count(anchor)
        if count != 1:
            raise AnchorError(
                "%s: Anker %d-mal gefunden (genau 1 noetig): %r"
                % (name, count, anchor[:80]))
        block = eol.join(new_lines)
        if mode == "after":
            text = text.replace(anchor, anchor + eol + block, 1)
        elif mode == "before":
            text = text.replace(anchor, block + eol + anchor, 1)
        else:
            text = text.replace(anchor, block, 1)
        changed += 1
        report.append("[OK] %s: eingefuegt" % name)
    return text, report, changed


def main(argv=None):
    parser = argparse.ArgumentParser(
        description="GTA-GFX-LIGHTING in main_ps2.cpp verdrahten (idempotent).")
    parser.add_argument("--dry-run", action="store_true",
                        help="nur berichten, nichts schreiben (Exit 0)")
    parser.add_argument("--apply", "--write", action="store_true",
                        dest="apply",
                        help="Aenderungen in die Zieldatei schreiben")
    parser.add_argument("--target", default=str(DEFAULT_TARGET),
                        help="Ziel-cxx (Standard: ../main_ps2.cpp)")
    args = parser.parse_args(argv)
    if args.dry_run and args.apply:
        parser.error("--dry-run und --apply schliessen sich aus")

    target = Path(args.target)
    if not target.is_file():
        print("[FEHLER] Zieldatei fehlt: %s" % target)
        return 1

    text = target.read_bytes().decode("latin-1")
    eol = "\r\n" if "\r\n" in text else "\n"
    try:
        new_text, report, changed = patch_text(text, eol)
    except AnchorError as exc:
        print("[FEHLER] %s" % exc)
        print("[ABBRUCH] Nichts geschrieben (kein Halb-Patch).")
        return 1

    for line in report:
        print(line)

    header = target.parent / "gta_ps2_gfx_lighting.h"
    if not header.is_file():
        print("[WARN] %s fehlt neben dem Ziel; vor dem Bau "
              "gta_ps2_gfx_lighting.h 1:1 nach poc-ps2/ kopieren." % header)

    if args.dry_run or not args.apply:
        print("[DRY-RUN] %d Schritt(e) wuerde(n) geaendert; "
              "nichts geschrieben." % changed)
        return 0

    if changed:
        target.write_bytes(new_text.encode("latin-1"))
        print("[WRITE] %s: %d Schritt(e) geschrieben." % (target, changed))
    else:
        print("[WRITE] %s: 0 Aenderungen (bereits verdrahtet, "
              "idempotent)." % target)
    return 0


if __name__ == "__main__":
    sys.exit(main())
