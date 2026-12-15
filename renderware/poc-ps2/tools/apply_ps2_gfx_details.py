#!/usr/bin/env python3
"""GTA-GFX-DETAILS Patch fuer main_ps2.cpp (PS2-Fassung Asylheim).

Verdrahtet das Modul gta_ps2_gfx_details.h (PS2-Grafik-Pfeiler 2:
gestrichelte Mittellinien Im Rehhagen + B68-Kernbereich, 2 deutsche
Zebrastreifen, Dachfirst-/Schornstein-/Vordach-Details an den
zentralen Bramsche-Hesepe-Gebaeuden und 24 beleuchtete Abend-
Fensterbaender; gesamt 124 Boxen <= 128, 0 wallCols, 0 Heap/STL,
0 Laufzeit-sin/cos) sauber in die Engine, ohne bestehende Hooks
zu aendern:

  1. #include "gta_ps2_gfx_details.h" hinter gta_hesepe_visual_life.h
  2. Vorwaerts-Deklarationen der drei Boot-/Tick-Hooks neben
     vlBootHook/vlFrameHook
  3. gfxStaticBootHook() beim Weltaufbau direkt nach
     hesepe1to1BuildAll(): die 100 statischen Boxen (48 Fahrbahn
     + 52 Daecker) landen VOR dem Spieler-Block (Index <
     playerCpuStart), also im gta_far_render-Spatial-Grid und
     werden bis 450 m sauber gerendert/gecullt
  4. gfxDynBootHook() direkt nach vlBootHook(): die 24 Abend-
     fenster im dynamischen Pool ab playerCpuStart
  5. GtaGfxAdapter (Host -> appendCpuBox, Wiederverwendung von
     vlAxesFromRPY) + Zustand g_gfxState + Boot-/Tick-Hooks mit
     Pool-Wache gegen cpuBoxes[3800] (ohne freie Plaetze bleibt
     das Modul aus statt zu ueberlaufen) vor gta_radar_hud.h
  6. gfxRenderTickHook() im Renderer direkt nach
     vlRenderTickHook(): Daemmerungs-Umschaltung der Fenster mit
     aktuellem glowAmt (O(1)-Dirty-Flag, 0 Host-Calls bei
     konstantem Tag/Nacht-Stand)

Jeder Schritt ist an einem exakten Ankertext festgemacht und
idempotent: Ein bereits eingesetzter Schritt wird uebersprungen
(zweiter Lauf = 0 Aenderungen). Fehlt ein Anker oder ist er nicht
eindeutig (anderer Quellstand), bricht das Skript laut ab, statt
halb zu patchen. Ohne --apply (oder mit --dry-run) wird nur der
Bericht gedruckt und nichts geschrieben; --dry-run endet mit 0.
Die Datei wird als Latin-1-Bytes gelesen/geschrieben und die
vorhandene Zeilenendungs-Art (CRLF/LF) wird uebernommen, damit
kein vorhandenes Byte kippt.

Aufruf:
  python apply_ps2_gfx_details.py [--dry-run|--apply] [--target PFAD]
Kein --apply = Trockenlauf. Standardziel ist ../main_ps2.cpp
relativ zu diesem Skript.
"""
import argparse
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
DEFAULT_TARGET = HERE.parent / "main_ps2.cpp"

MARK_INCLUDE = '#include "gta_ps2_gfx_details.h"'
ANCHOR_INCLUDE = ('#include "gta_hesepe_visual_life.h" // WAVE4-VL HOOK: '
                  'Windraeder/B68-Portal/Wahrzeichen-Gluehen (Adapter unten)')
INSERT_INCLUDE = [
    '#include "gta_ps2_gfx_details.h" // GTA-GFX-DETAILS HOOK: Strassenmarkierungen/Zebrastreifen/Dachdetails/Abendfenster (124 Boxen, 0 wallCols)',
]

MARK_FWD = 'static void gfxStaticBootHook();'
ANCHOR_FWD = 'static void vlFrameHook(float dt); // WAVE4-VL HOOK: dt fuer vlTick im Renderer merken'
INSERT_FWD = [
    'static void gfxStaticBootHook(); // GTA-GFX-DETAILS HOOK: 100 statische Boxen beim Weltbau (Grid)',
    'static void gfxDynBootHook();    // GTA-GFX-DETAILS HOOK: 24 Abendfenster nach vlBootHook (dynamisch)',
    'static void gfxRenderTickHook(); // GTA-GFX-DETAILS HOOK: Daemmerung im Renderer mit glowAmt',
]

MARK_STATIC = '    gfxStaticBootHook(); // GTA-GFX-DETAILS HOOK'
ANCHOR_STATIC = '    hesepe1to1BuildAll();'
INSERT_STATIC = [
    '    gfxStaticBootHook(); // GTA-GFX-DETAILS HOOK: Fahrbahnmarkierungen + Dachdetails vor Spieler-Block (statisches Grid, 450 m)',
]

MARK_DYN = 'gfxDynBootHook(); // GTA-GFX-DETAILS HOOK'
ANCHOR_DYN = '    vlBootHook(); // WAVE4-VL HOOK: nach Spieler-Block -> dynamischer Bereich'
INSERT_DYN = [
    '    gfxDynBootHook(); // GTA-GFX-DETAILS HOOK: 24 Abendfenster im dynamischen Bereich (ab playerCpuStart)',
]

MARK_ADAPTER = 'struct GtaGfxAdapter'
ANCHOR_ADAPTER = '#include "gta_radar_hud.h" // GTA-RADAR-HUD HOOK: Bezel/N-Pip/Wegpfeil/Popups/Ausdauer'
INSERT_ADAPTER = [
    '// ---- GTA-GFX-DETAILS HOOK: PS2-Grafik-Pfeiler 2 (Fahrbahn/Daecker/Abendfenster) ----',
    '// Host wie Visual Life: addBox -> appendCpuBox (Handle = CpuBox-Index),',
    '// updateRotBox setzt Mittelpunkt/Achsen/Farbe aus R = Rz(yaw)*Ry(pitch)*Rx(roll)',
    '// neu (vlAxesFromRPY oben wiederverwendet; Halbmasse vom addBox). 0 wallCols:',
    '// Markierungen sind flache Boeden, Dachboxen sitzen auf Daechern/Fassaden.',
    '// Reihenfolge: gfxStaticBootHook laeuft beim Weltbau VOR dem Spieler-Block',
    '// (Index < playerCpuStart, statisches gta_far_render-Grid bis 450 m),',
    '// gfxDynBootHook danach im dynamischen Bereich ab playerCpuStart.',
    '// Pool-Wache: ohne GFX_STATIC_BOXES/GFX_DYN_BOXES freie Plaetze in',
    '// cpuBoxes[3800] bleibt das Modul aus (kein Ueberlauf).',
    'struct GtaGfxAdapter : public GtaGfxHost {',
    '    virtual int addBox(float cx, float cy, float cz,',
    '                       float yaw, float pitch, float roll,',
    '                       float hx, float hy, float hz,',
    '                       int texId, int r, int g, int b, int glow) {',
    '        float ax0[3], ax1[3], ax2[3];',
    '        float cen[3];',
    '        int ci;',
    '        vlAxesFromRPY(yaw, pitch, roll, ax0, ax1, ax2);',
    '        cen[0] = cx; cen[1] = cy; cen[2] = cz;',
    '        ci = appendCpuBox(cen, ax0, ax1, ax2, hx, hy, hz, 0.0f,',
    '                          makeColor(r, g, b));',
    '        if (ci < 0) return -1;',
    '        cpuBoxes[ci].texTop = texId;',
    '        cpuBoxes[ci].texSide = texId;',
    '        if (glow) cpuBoxes[ci].glow = 1;',
    '        return ci;',
    '    }',
    '    virtual void updateRotBox(int handle,',
    '                              float cx, float cy, float cz,',
    '                              float yaw, float pitch, float roll,',
    '                              int r, int g, int b, int glow) {',
    '        float ax0[3], ax1[3], ax2[3];',
    '        CpuBox *box;',
    '        if (handle < 0 || handle >= numCpuBoxes) return;',
    '        box = &cpuBoxes[handle];',
    '        vlAxesFromRPY(yaw, pitch, roll, ax0, ax1, ax2);',
    '        box->cen[0] = cx; box->cen[1] = cy; box->cen[2] = cz;',
    '        memcpy(box->ax0, ax0, sizeof(box->ax0));',
    '        memcpy(box->ax1, ax1, sizeof(box->ax1));',
    '        memcpy(box->ax2, ax2, sizeof(box->ax2));',
    '        box->col = makeColor(r, g, b);',
    '        box->colB = box->col;',
    '        box->glow = glow ? 1 : 0;',
    '    }',
    '};',
    'static GtaGfxState g_gfxState;',
    'static GtaGfxAdapter g_gfxHost;',
    'static int g_gfxStaticEnabled = 0;',
    'static int g_gfxDynEnabled = 0;',
    'static void gfxStaticBootHook() {',
    '    int before = numCpuBoxes;',
    '    if (numCpuBoxes + GFX_STATIC_BOXES > 3800) {',
    '        printf("ps2 gfx details AUS (statisch): cpuBoxes=%d + %d > 3800\\n",',
    '               numCpuBoxes, GFX_STATIC_BOXES);',
    '        fflush(stdout);',
    '        return;',
    '    }',
    '    gfxReset(&g_gfxState);',
    '    if (gfxBuildStatic(&g_gfxState, &g_gfxHost) != GFX_STATIC_BOXES) {',
    '        printf("ps2 gfx details AUS (statisch): nur %d boxen gebaut\\n",',
    '               g_gfxState.staticCount);',
    '        fflush(stdout);',
    '        return;',
    '    }',
    '    g_gfxStaticEnabled = 1;',
    '    printf("ps2 gfx details ready statisch=%d cpu_boxes=%d first=%d\\n",',
    '           g_gfxState.staticCount, numCpuBoxes, before);',
    '    fflush(stdout);',
    '}',
    'static void gfxDynBootHook() {',
    '    int before = numCpuBoxes;',
    '    int dynStart = (playerCpuStart >= 0) ? playerCpuStart + playerCpuCount : 0;',
    '    if (!g_gfxStaticEnabled) return;',
    '    if (numCpuBoxes + GFX_DYN_BOXES > 3800) {',
    '        printf("ps2 gfx details AUS (abendfenster): cpuBoxes=%d + %d > 3800\\n",',
    '               numCpuBoxes, GFX_DYN_BOXES);',
    '        fflush(stdout);',
    '        return;',
    '    }',
    '    if (gfxBuildEvening(&g_gfxState, &g_gfxHost) != GFX_DYN_BOXES) {',
    '        printf("ps2 gfx details AUS (abendfenster): nur %d boxen gebaut\\n",',
    '               g_gfxState.dynCount);',
    '        fflush(stdout);',
    '        return;',
    '    }',
    '    g_gfxDynEnabled = 1;',
    '    printf("ps2 gfx details ready abendfenster=%d cpu_boxes=%d dyn_start=%d first=%d\\n",',
    '           g_gfxState.dynCount, numCpuBoxes, dynStart, before);',
    '    fflush(stdout);',
    '}',
    'static void gfxRenderTickHook() {',
    '    if (!g_gfxDynEnabled) return;',
    '    gfxEveningTick(&g_gfxState, &g_gfxHost, glowAmt); // GTA-GFX-DETAILS HOOK',
    '}',
]

MARK_TICK = '    gfxRenderTickHook(); // GTA-GFX-DETAILS HOOK'
ANCHOR_TICK = '    vlRenderTickHook(); // WAVE4-VL HOOK: Rotoren/Gluehen mit aktuellem glowAmt, vor Box-Emit'
INSERT_TICK = [
    '    gfxRenderTickHook(); // GTA-GFX-DETAILS HOOK: Abendfenster mit glowAmt umschalten (0 Calls steady)',
]

# (Name, Marker, Anker, Einfuegezeilen, Lage: "after"/"before")
STEPS = [
    ("1 Include gta_ps2_gfx_details.h", MARK_INCLUDE, ANCHOR_INCLUDE, INSERT_INCLUDE, "after"),
    ("2 Vorwaerts-Deklarationen", MARK_FWD, ANCHOR_FWD, INSERT_FWD, "after"),
    ("3 gfxStaticBootHook beim Weltbau", MARK_STATIC, ANCHOR_STATIC, INSERT_STATIC, "after"),
    ("4 gfxDynBootHook nach vlBootHook", MARK_DYN, ANCHOR_DYN, INSERT_DYN, "after"),
    ("5 GtaGfxAdapter + Boot/Tick-Hooks", MARK_ADAPTER, ANCHOR_ADAPTER, INSERT_ADAPTER, "before"),
    ("6 gfxRenderTickHook im Renderer", MARK_TICK, ANCHOR_TICK, INSERT_TICK, "after"),
]

POOL_MARK = "cpuBoxes[3800]"


class AnchorError(Exception):
    pass


def patch_text(text, eol):
    """Wendet alle Schritte an; gibt (neuer Text, Bericht, Aenderungen)."""
    if POOL_MARK not in text:
        raise AnchorError("Pool cpuBoxes[3800] nicht gefunden; falscher Quellstand.")
    report = []
    changed = 0
    for name, marker, anchor, lines, mode in STEPS:
        if marker in text:
            report.append("[SKIP] %s: bereits vorhanden (idempotent)" % name)
            continue
        count = text.count(anchor)
        if count != 1:
            raise AnchorError(
                "%s: Anker %d-mal gefunden (genau 1 noetig): %r"
                % (name, count, anchor[:80]))
        block = eol.join(lines)
        if mode == "after":
            text = text.replace(anchor, anchor + eol + block, 1)
        else:
            text = text.replace(anchor, block + eol + anchor, 1)
        changed += 1
        report.append("[OK] %s: eingefuegt" % name)
    return text, report, changed


def main(argv=None):
    parser = argparse.ArgumentParser(
        description="PS2-GFX-DETAILS (Pfeiler 2) in main_ps2.cpp verdrahten (idempotent).")
    parser.add_argument("--dry-run", action="store_true",
                        help="nur berichten, nichts schreiben (Exit 0)")
    parser.add_argument("--apply", action="store_true",
                        help="Aenderungen in die Zieldatei schreiben")
    parser.add_argument("--write", action="store_true",
                        help="Alias fuer --apply (Kompatibilitaet)")
    parser.add_argument("--target", default=str(DEFAULT_TARGET),
                        help="Ziel-cxx (Standard: ../main_ps2.cpp)")
    args = parser.parse_args(argv)
    apply = args.apply or args.write
    if args.dry_run and apply:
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

    header = target.parent / "gta_ps2_gfx_details.h"
    if not header.is_file():
        print("[WARN] %s fehlt neben dem Ziel; vor dem Bau "
              "gta_ps2_gfx_details.h 1:1 nach poc-ps2/ kopieren." % header)

    if args.dry_run or not apply:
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
