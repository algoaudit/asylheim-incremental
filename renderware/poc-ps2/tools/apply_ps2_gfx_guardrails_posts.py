#!/usr/bin/env python3
"""GTA-GFX-GUARDRAILS-POSTS Patch fuer main_ps2.cpp (PS2-Fassung).

Verdrahtet das Modul gta_ps2_gfx_guardrails_posts.h
(PS2-Grafik-Pfeiler 14: 20 verzinkte B68-Stahl-Leitplanken an
der B68-Bruecke / B68-B218-Anschlussstelle, 20 deutsche
Leitpfosten mit Reflektor-Kappen entlang Im Rehhagen und
6 gelb-schwarze Kurven-Richtungstafeln; gesamt 46 Boxen
<= 48, 0 wallCols, 0 Heap/STL, 0 Laufzeit-CPU-Kosten) sauber
in die Engine, ohne bestehende Hooks zu aendern:

  1. #include "gta_ps2_gfx_guardrails_posts.h" hinter
     gta_ps2_gfx_details.h
  2. Vorwaerts-Deklaration gfxGuardBootHook() neben den
     GFX-DETAILS-Hooks
  3. gfxGuardBootHook() beim Weltaufbau direkt nach
     gfxStaticBootHook(): die 46 statischen Boxen landen
     VOR dem Spieler-Block (Index < playerCpuStart), also
     im gta_far_render-Spatial-Grid (450 m)
  4. GtaGfxGuardAdapter (Host -> appendCpuBox, Wieder-
     verwendung von vlAxesFromRPY) + Zustand + Boot-Hook
     mit Pool-Wache gegen cpuBoxes[3800] vor
     gta_radar_hud.h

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
  python apply_ps2_gfx_guardrails_posts.py [--dry-run|--apply] [--target PFAD]
Kein --apply = Trockenlauf. Standardziel ist ../main_ps2.cpp
relativ zu diesem Skript.
"""
import argparse
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
DEFAULT_TARGET = HERE.parent / "main_ps2.cpp"

MARK_INCLUDE = '#include "gta_ps2_gfx_guardrails_posts.h"'
ANCHOR_INCLUDE = ('#include "gta_ps2_gfx_details.h" // GTA-GFX-DETAILS HOOK: '
                  'Strassenmarkierungen/Zebrastreifen/Dachdetails/Abendfenster (124 Boxen, 0 wallCols)')
INSERT_INCLUDE = [
    '#include "gta_ps2_gfx_guardrails_posts.h" // GTA-GFX-GUARDRAILS-POSTS HOOK: B68-Leitplanken/Reflektor-Leitpfosten/Kurven-Tafeln (46 Boxen)',
]

MARK_FWD = 'static void gfxGuardBootHook();'
ANCHOR_FWD = 'static void gfxRenderTickHook(); // GTA-GFX-DETAILS HOOK: Daemmerung im Renderer mit glowAmt'
INSERT_FWD = [
    'static void gfxGuardBootHook(); // GTA-GFX-GUARDRAILS-POSTS HOOK: 46 statische Boxen beim Weltbau (Grid)',
]

MARK_STATIC = '    gfxGuardBootHook(); // GTA-GFX-GUARDRAILS-POSTS HOOK: B68-Leitplanken'
ANCHOR_STATIC = '    gfxStaticBootHook(); // GTA-GFX-DETAILS HOOK: Fahrbahnmarkierungen + Dachdetails vor Spieler-Block (statisches Grid, 450 m)'
INSERT_STATIC = [
    '    gfxGuardBootHook(); // GTA-GFX-GUARDRAILS-POSTS HOOK: B68-Leitplanken + Reflektor-Pfosten vor Spieler-Block (statisches Grid, 450 m)',
]

MARK_ADAPTER = 'struct GtaGfxGuardAdapter'
ANCHOR_ADAPTER = '#include "gta_radar_hud.h" // GTA-RADAR-HUD HOOK: Bezel/N-Pip/Wegpfeil/Popups/Ausdauer'
INSERT_ADAPTER = [
    '// ---- GTA-GFX-GUARDRAILS-POSTS HOOK: PS2-Grafik-Pfeiler 14 (Leitplanken/Pfosten/Tafeln) ----',
    '// Host: addBox -> appendCpuBox (Handle = CpuBox-Index), Achsen aus',
    '// R = Rz(yaw) (vlAxesFromRPY oben wiederverwendet). 0 wallCols: alle',
    '// Boxen stehen am Fahrbahnrand. Reihenfolge: gfxGuardBootHook laeuft',
    '// beim Weltbau VOR dem Spieler-Block (Index < playerCpuStart,',
    '// statisches gta_far_render-Grid bis 450 m). Pool-Wache: ohne',
    '// GFXG_TOTAL_BOXES freie Plaetze in cpuBoxes[3800] bleibt das Modul',
    '// aus (kein Ueberlauf).',
    'struct GtaGfxGuardAdapter : public GtaGfxGuardHost {',
    '    virtual int addBox(float cx, float cy, float cz,',
    '                       float yaw,',
    '                       float hx, float hy, float hz,',
    '                       int texId, int r, int g, int b, int glow) {',
    '        float ax0[3], ax1[3], ax2[3];',
    '        float cen[3];',
    '        int ci;',
    '        vlAxesFromRPY(yaw, 0.0f, 0.0f, ax0, ax1, ax2);',
    '        cen[0] = cx; cen[1] = cy; cen[2] = cz;',
    '        ci = appendCpuBox(cen, ax0, ax1, ax2, hx, hy, hz, 0.0f,',
    '                          makeColor(r, g, b));',
    '        if (ci < 0) return -1;',
    '        cpuBoxes[ci].texTop = texId;',
    '        cpuBoxes[ci].texSide = texId;',
    '        if (glow) cpuBoxes[ci].glow = 1;',
    '        return ci;',
    '    }',
    '};',
    'static GtaGfxGuardState g_gfxGuardState;',
    'static GtaGfxGuardAdapter g_gfxGuardHost;',
    'static int g_gfxGuardEnabled = 0;',
    'static void gfxGuardBootHook() {',
    '    int before = numCpuBoxes;',
    '    if (numCpuBoxes + GFXG_TOTAL_BOXES > 3800) {',
    '        printf("ps2 gfx guardrails AUS: cpuBoxes=%d + %d > 3800\\n",',
    '               numCpuBoxes, GFXG_TOTAL_BOXES);',
    '        fflush(stdout);',
    '        return;',
    '    }',
    '    gfxGuardReset(&g_gfxGuardState);',
    '    if (gfxGuardBuildStatic(&g_gfxGuardState, &g_gfxGuardHost) != GFXG_TOTAL_BOXES) {',
    '        printf("ps2 gfx guardrails AUS: nur %d boxen gebaut\\n",',
    '               g_gfxGuardState.staticCount);',
    '        fflush(stdout);',
    '        return;',
    '    }',
    '    g_gfxGuardEnabled = 1;',
    '    printf("ps2 gfx guardrails ready planken=%d pfosten=%d tafeln=%d cpu_boxes=%d first=%d\\n",',
    '           g_gfxGuardState.railCount, g_gfxGuardState.postCount,',
    '           g_gfxGuardState.signCount, numCpuBoxes, before);',
    '    fflush(stdout);',
    '}',
]

# (Name, Marker, Anker, Einfuegezeilen, Lage: "after"/"before")
STEPS = [
    ("1 Include gta_ps2_gfx_guardrails_posts.h", MARK_INCLUDE, ANCHOR_INCLUDE, INSERT_INCLUDE, "after"),
    ("2 Vorwaerts-Deklaration gfxGuardBootHook", MARK_FWD, ANCHOR_FWD, INSERT_FWD, "after"),
    ("3 gfxGuardBootHook beim Weltbau", MARK_STATIC, ANCHOR_STATIC, INSERT_STATIC, "after"),
    ("4 GtaGfxGuardAdapter + Boot-Hook", MARK_ADAPTER, ANCHOR_ADAPTER, INSERT_ADAPTER, "before"),
]

POOL_MARK = "cpuBoxes[3800]"


class AnchorError(Exception):
    pass


def patch_text(text):
    """Wendet alle Schritte an; gibt (neuer Text, Bericht, Aenderungen)."""
    eol = "\r\n" if "\r\n" in text else "\n"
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
        description="PS2-GFX-GUARDRAILS-POSTS (Pfeiler 14) in main_ps2.cpp verdrahten (idempotent).")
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
    try:
        new_text, report, changed = patch_text(text)
    except AnchorError as exc:
        print("[FEHLER] %s" % exc)
        print("[ABBRUCH] Nichts geschrieben (kein Halb-Patch).")
        return 1

    for line in report:
        print(line)

    header = target.parent / "gta_ps2_gfx_guardrails_posts.h"
    if not header.is_file():
        print("[WARN] %s fehlt neben dem Ziel; vor dem Bau "
              "gta_ps2_gfx_guardrails_posts.h 1:1 nach poc-ps2/ kopieren." % header)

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
