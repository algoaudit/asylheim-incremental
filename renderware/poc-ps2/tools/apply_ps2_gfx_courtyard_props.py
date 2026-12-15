#!/usr/bin/env python3
"""PS2-Grafik Pfeiler 6: LAB-Hof-Props-Verdrahtung (wt-110).

Verbindet gta_ps2_gfx_courtyard_props.h (59 statische Boxen:
4 Pflanzkuebel, 3 Baenke, 2 Info-Tafeln, 2 Fahrradstaender,
6 Poller, 3 Hof-Laternen; 0 wallCols) mit der Engine, ohne
bestehende Hooks zu aendern:

  1. Include hinter gta_hesepe_night_lamps.h (Welle 5)
  2. Vorwaertsdeklaration cpBootHook() hinter nlBootHook()
  3. Adapter-Block vor vlRenderTickHook():
     cpHostAddBox -> appendCpuBox (kein librw-Atomic),
     cpBootHook mit Pool-Wache (59+2 freie Plaetze in
     cpuBoxes[3800]) und Statik-Wache (bricht ab, wenn der
     Spieler-Block schon steht)
  4. cpBootHook() direkt nach hesepe1to1BuildAll() beim
     Weltbau, also VOR dem Spieler-Block: alle 59 Boxen
     liegen im statischen Bereich (< playerCpuStart) und
     landen im gta_far_render-Grid (450-m-Sicht, Kegel- und
     Distanz-Culling), 0 Laufzeit-CPU-Kosten, kein Tick.

Jeder Schritt ist an einem exakten Ankertext festgemacht und
idempotent: Ein bereits eingesetzter Schritt wird uebersprungen,
ein zweiter Lauf aendert 0 Zeichen. Fehlt ein Anker (anderer
Quellstand), bricht das Skript laut ab (Exit 1), statt halb zu
patchen. Die Datei wird als Latin-1 gelesen/geschrieben und
ihr CRLF/LF-Stil bleibt 1:1 erhalten.

Aufruf:
  python apply_ps2_gfx_courtyard_props.py [--dry-run] [--target PFAD]

Ohne --dry-run wird gepatcht; mit --dry-run wird nur der Bericht
gedruckt (Exit 0, Datei unveraendert). Standardziel ist
../main_ps2.cpp relativ zu diesem Skript.
"""
import argparse
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
DEFAULT_TARGET = HERE.parent / "main_ps2.cpp"

MARKER = "// GTA-GFX-COURTYARD-PROPS HOOK"

INCLUDE_LINE = ('#include "gta_ps2_gfx_courtyard_props.h" '
                '// GTA-GFX-COURTYARD-PROPS HOOK: LAB-Hof-Props '
                '(Adapter unten)')
ANCHOR_INCLUDE = ('#include "gta_hesepe_night_lamps.h" // WAVE5-NL HOOK: '
                  '28 Abend-/Nacht-Laternen (Adapter unten)')
MARK_INCLUDE = '#include "gta_ps2_gfx_courtyard_props.h"'

ANCHOR_FWD = ("static void nlBootHook();          // WAVE5-NL HOOK: "
              "Nachtlaternen-Boxen beim Weltbau (Adapter unten)")
CP_FWD = ("static void cpBootHook();          // "
          "GTA-GFX-COURTYARD-PROPS HOOK: Hof-Props statisch vor "
          "Spieler-Block (Adapter unten)")
MARK_FWD = "static void cpBootHook();"

ANCHOR_BLOCK = "static void vlRenderTickHook() {"
MARK_BLOCK = "GTA-GFX-COURTYARD-PROPS HOOK: LAB-Hof-Props (Adapter)"

ADAPTER_BLOCK = r"""// ---- GTA-GFX-COURTYARD-PROPS HOOK: LAB-Hof-Props (Adapter) ----
// 59 statische Boxen aus gta_ps2_gfx_courtyard_props.h rund um
// den LAB-Haupteingang: je Eintrag genau eine appendCpuBox
// (kein librw-Atomic, keine Textur), 0 wallCols, kein Tick und
// keine Updates (0 Laufzeit-CPU-Kosten). Boot-Reihenfolge:
// cpBootHook laeuft beim Weltbau direkt nach
// hesepe1to1BuildAll, also VOR dem Spieler-Block
// (playerCpuStart/playerCpuCount stehen noch nicht). Alle 59
// Boxen liegen damit im statischen Bereich (Index <
// playerCpuStart) und werden vom gta_far_render-Grid ab
// 450 m Sichtweite gekegelt, gedistanziert und gecullt.
// Pool-Wache: ohne 59+2 freie Plaetze in cpuBoxes[3800]
// bleibt der Hof leer (kein Ueberlauf; appendCpuBox waecht
// mit). Statik-Wache: steht der Spieler-Block schon, bricht
// der Hook ab, statt doch dynamisch zu landen.
static int cpHostAddBox(void *ctx, float cx, float cy, float cz,
                        float hx, float hy, float hz,
                        int r, int g, int b, int glow) {
    float cen[3];
    float ax0[3] = {1.0f, 0.0f, 0.0f};
    float ax1[3] = {0.0f, 1.0f, 0.0f};
    float ax2[3] = {0.0f, 0.0f, 1.0f};
    int ci;
    (void)ctx;
    cen[0] = cx; cen[1] = cy; cen[2] = cz;
    ci = appendCpuBox(cen, ax0, ax1, ax2, hx, hy, hz, 0.0f,
                      makeColor(r, g, b));
    if (ci < 0) return -1;
    cpuBoxes[ci].texTop = -1;
    cpuBoxes[ci].texSide = -1;
    cpuBoxes[ci].glow = glow ? 1 : 0;
    return ci;
}
static CpState g_cpState;
static CpHost g_cpHost;
static int g_cpEnabled = 0;
static void cpBootHook() {
    int before = numCpuBoxes;
    if (playerCpuStart >= 0) {
        printf("courtyard props AUS: spieler-block steht schon (start=%d)\n",
               playerCpuStart);
        fflush(stdout);
        return;
    }
    if (numCpuBoxes + CP_TOTAL_BOXES + 2 > 3800) {
        printf("courtyard props AUS: cpuBoxes=%d + %d + 2 > 3800\n",
               numCpuBoxes, CP_TOTAL_BOXES);
        fflush(stdout);
        return;
    }
    g_cpHost.addBox = cpHostAddBox;
    g_cpHost.ctx = 0;
    if (cpBuild(&g_cpState, &g_cpHost) != CP_TOTAL_BOXES) {
        printf("courtyard props AUS: nur %d boxen gebaut\n",
               g_cpState.builtBoxes);
        fflush(stdout);
        return;
    }
    g_cpEnabled = 1;
    printf("courtyard props ready boxes=%d cpu_boxes=%d first=%d statisch_vor_spieler=1\n",
           g_cpState.builtBoxes, numCpuBoxes, before);
    fflush(stdout);
}
"""

ANCHOR_BOOT = "    hesepe1to1BuildAll();"
CALL_BOOT = ("\n    cpBootHook(); // GTA-GFX-COURTYARD-PROPS HOOK: "
             "statisch vor Spieler-Block -> far_render-Grid")
MARK_BOOT = "    cpBootHook(); // GTA-GFX-COURTYARD-PROPS HOOK"


def patch_step(src, anchor, replacement, marker, label, report):
    """Einen Anker einmal ersetzen; schon gesetzte Schritte uebersprungen."""
    if marker in src:
        report.append("SKIP  " + label + " (schon drin)")
        return src
    if src.count(anchor) != 1:
        raise SystemExit(
            "ANKER FEHLT: " + label + ": " + repr(anchor[:80]) +
            " (Treffer=%d) - Quellstand weicht ab, haendisch pruefen"
            % src.count(anchor))
    report.append("SETZE " + label)
    return src.replace(anchor, replacement, 1)


def build_patched(src):
    """Alle vier Schritte in der Reihenfolge anwenden (Bericht inklusive)."""
    report = []
    src = patch_step(
        src, ANCHOR_INCLUDE, ANCHOR_INCLUDE + "\n" + INCLUDE_LINE,
        MARK_INCLUDE, "Include courtyard_props.h", report)
    src = patch_step(
        src, ANCHOR_FWD, ANCHOR_FWD + "\n" + CP_FWD,
        MARK_FWD, "Vorwaertsdeklaration cpBootHook", report)
    src = patch_step(
        src, ANCHOR_BLOCK, ADAPTER_BLOCK + "\n" + ANCHOR_BLOCK,
        MARK_BLOCK, "Adapter-Block (Host-Callback + cpBootHook)", report)
    src = patch_step(
        src, ANCHOR_BOOT, ANCHOR_BOOT + CALL_BOOT,
        MARK_BOOT, "Boot-Aufruf nach hesepe1to1BuildAll", report)
    return src, report


def main(argv):
    parser = argparse.ArgumentParser(
        description="PS2 LAB-Hof-Props-Verdrahtung fuer main_ps2.cpp")
    parser.add_argument("--dry-run", action="store_true",
                        help="nur berichten, nichts schreiben (Exit 0)")
    parser.add_argument("--target", default=None,
                        help="Zieldatei (Standard: ../main_ps2.cpp)")
    parser.add_argument("--write", action="store_true",
                        help="explizit schreiben (Standard ohne --dry-run)")
    parser.add_argument("--apply", action="store_true",
                        help="Alias fuer explizites Schreiben")
    args = parser.parse_args(argv)
    write_mode = args.write or args.apply or not args.dry_run
    if args.dry_run:
        write_mode = False
    target = Path(args.target) if args.target else DEFAULT_TARGET
    if not target.is_file():
        raise SystemExit("DATEI FEHLT: " + str(target))
    # Latin-1 + Zeilenenden: Bytes und CRLF/LF-Stil der Datei bleiben
    # 1:1 erhalten (kein UTF-8-Ersatz, kein Umbau der ganzen Datei).
    raw = target.read_bytes()
    crlf = b"\r\n" in raw
    src = raw.decode("latin-1").replace("\r\n", "\n")
    patched, report = build_patched(src)
    changed = patched != src

    print("PS2-HOF-PROPS Patch " + ("WRITE" if write_mode else "DRY-RUN"))
    print("Ziel: " + str(target))
    for line in report:
        print("  " + line)
    if write_mode and changed:
        out = patched.replace("\n", "\r\n") if crlf else patched
        target.write_bytes(out.encode("latin-1"))
        print("GESCHRIEBEN: +%d Zeichen" % (len(patched) - len(src)))
    elif write_mode:
        print("UNVERAENDERT: alle Schritte waren schon gesetzt "
              "(idempotent, 0 Aenderungen)")
    else:
        print("NICHT GESCHRIEBEN (Dry-Run); ausstehende Schritte: %d"
              % sum(1 for ln in report if ln.startswith("SETZE")))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
