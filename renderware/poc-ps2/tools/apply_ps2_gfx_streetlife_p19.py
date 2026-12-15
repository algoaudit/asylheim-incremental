#!/usr/bin/env python3
"""PS2-Grafik Pfeiler 19: Strassenleben (wt-148).

Verbindet gta_ps2_gfx_streetlife_p19.h (genau 48 statische
Boxen: 16 Granit-Bordsteine, 12 Schildteile, 12 Schaufenster-
und Markisenteile, 8 Hof-/Dorfteile; 0 neue Wandkollisionen) mit der
Engine, ohne bestehende Hooks zu aendern:

  1. Include hinter gta_ps2_gfx_hero_polish.h
  2. Adapter-Block vor portBuildDressing():
     p19HostAddBox -> appendCpuBox (kein librw-Atomic),
     p19BootHook mit Pool-Wache (48+2 freie Plaetze in
     cpuBoxes[MAX_CPU_BOXES]) und Statik-Wache (bricht ab,
     wenn der Spieler-Block schon steht)
  3. p19BootHook() am Ende von portBuildDressing(), also
     im Weltaufbau VOR dem Spieler-Block (playerCpuStart):
     alle 48 Boxen liegen im statischen Bereich und landen
     im gta_far_render-Grid, 0 Laufzeit-CPU-Kosten, kein Tick.

Marker: // GTA-PS2-GFX-P19-STREETLIFE HOOK

Jeder Schritt ist an einem exakten Ankertext festgemacht
und idempotent: Ein bereits eingesetzter Schritt wird
uebersprungen, ein zweiter Lauf aendert 0 Zeichen. Fehlt
ein Anker (anderer Quellstand), bricht das Skript laut ab
(Exit 1), statt halb zu patchen. Die Datei wird als
Latin-1 gelesen/geschrieben und ihr CRLF/LF-Stil bleibt
1:1 erhalten.

Aufruf:
  python apply_ps2_gfx_streetlife_p19.py [--dry-run] [--apply]
                                         [--target PFAD]

Ohne --dry-run wird gepatcht; mit --dry-run wird nur der
Bericht gedruckt (Exit 0, Datei unveraendert).
Standardziel ist ../main_ps2.cpp relativ zu diesem Skript.
"""
import argparse
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
DEFAULT_TARGET = HERE.parent / "main_ps2.cpp"

MARKER = "// GTA-PS2-GFX-P19-STREETLIFE HOOK"

INCLUDE_LINE = ('#include "gta_ps2_gfx_streetlife_p19.h" '
                '// GTA-PS2-GFX-P19-STREETLIFE HOOK: Strassenleben '
                'Pfeiler 19 (Adapter unten)')
ANCHOR_INCLUDE = ('#include "gta_ps2_gfx_hero_polish.h" // PORT-DRESSING '
                  '// Anti-Aliased-Schrift 256x128, proportional '
                  '(tools/gen_ps2_font.py)')
MARK_INCLUDE = '#include "gta_ps2_gfx_streetlife_p19.h"'

ANCHOR_BLOCK = "static void portBuildDressing() {"
MARK_BLOCK = "GTA-PS2-GFX-P19-STREETLIFE HOOK: Strassenleben (Adapter)"

ADAPTER_BLOCK = r"""// ---- GTA-PS2-GFX-P19-STREETLIFE HOOK: Strassenleben (Adapter) ----
// 48 statische Boxen aus gta_ps2_gfx_streetlife_p19.h
// (16 Granit-Bordsteine, 6 Verkehrs- und Wegweiser-Schilder,
// 6 Schaufenster mit Markisen, 2 Stromkaesten und 2
// Sitzgruppen): je Eintrag genau eine appendCpuBox (kein
// librw-Atomic), Textur und Leuchtflag wie im Header, 0
// Wandkollisionen, kein Tick und keine Updates (0 Laufzeit-CPU-
// Kosten). Boot-Reihenfolge: p19BootHook laeuft am Ende
// von portBuildDressing beim Weltbau, also VOR dem
// Spieler-Block (playerCpuStart/playerCpuCount stehen noch
// nicht). Alle 48 Boxen liegen damit im statischen Bereich
// (Index < playerCpuStart) und werden vom gta_far_render-
// Grid gedistanziert und gecullt.
// Pool-Wache: ohne 48+2 freie Plaetze in
// cpuBoxes[MAX_CPU_BOXES] bleibt das Strassenleben aus
// (kein Ueberlauf; appendCpuBox waecht mit). Statik-Wache:
// steht der Spieler-Block schon, bricht der Hook ab, statt
// doch dynamisch zu landen.
static int p19HostAddBox(void *ctx, float cx, float cy, float cz,
                         float hx, float hy, float hz,
                         int texId, int r, int g, int b, int glow) {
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
    cpuBoxes[ci].texTop = texId;
    cpuBoxes[ci].texSide = texId;
    cpuBoxes[ci].glow = glow ? 1 : 0;
    return ci;
}
static P19State g_p19State;
static P19Host g_p19Host;
static int g_p19Enabled = 0;
static void p19BootHook() {
    int before = numCpuBoxes;
    if (playerCpuStart >= 0) {
        printf("p19 streetlife AUS: spieler-block steht schon (start=%d)\n",
               playerCpuStart);
        fflush(stdout);
        return;
    }
    if (numCpuBoxes + P19_BOX_COUNT + 2 > MAX_CPU_BOXES) {
        printf("p19 streetlife AUS: cpuBoxes=%d + %d + 2 > %d\n",
               numCpuBoxes, P19_BOX_COUNT, MAX_CPU_BOXES);
        fflush(stdout);
        return;
    }
    g_p19Host.addBox = p19HostAddBox;
    g_p19Host.ctx = 0;
    if (p19Build(&g_p19State, &g_p19Host) != P19_BOX_COUNT) {
        printf("p19 streetlife AUS: nur %d boxen gebaut\n",
               g_p19State.builtBoxes);
        fflush(stdout);
        return;
    }
    g_p19Enabled = 1;
    printf("ps2 gfx p19 streetlife ready boxen=%d cpu_boxes=%d first=%d statisch_vor_spieler=1\n",
           g_p19State.builtBoxes, numCpuBoxes, before);
    fflush(stdout);
}
"""

ANCHOR_CALL = ("               g_portHpState.builtBoxes, numCpuBoxes, before);\n"
               "    fflush(stdout);\n"
               "}")
REPL_CALL = ("               g_portHpState.builtBoxes, numCpuBoxes, before);\n"
             "    p19BootHook(); " + MARKER + ": 48 Boxen statisch vor "
             "Spieler-Block -> far_render-Grid\n"
             "    fflush(stdout);\n"
             "}")
MARK_CALL = "    p19BootHook(); " + MARKER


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
    """Alle drei Schritte in der Reihenfolge anwenden (Bericht inklusive)."""
    report = []
    src = patch_step(
        src, ANCHOR_INCLUDE, ANCHOR_INCLUDE + "\n" + INCLUDE_LINE,
        MARK_INCLUDE, "Include streetlife_p19.h", report)
    src = patch_step(
        src, ANCHOR_BLOCK, ADAPTER_BLOCK + ANCHOR_BLOCK,
        MARK_BLOCK, "Adapter-Block (Host-Callback + p19BootHook)", report)
    src = patch_step(
        src, ANCHOR_CALL, REPL_CALL,
        MARK_CALL, "Boot-Aufruf in portBuildDressing", report)
    return src, report


def main(argv):
    parser = argparse.ArgumentParser(
        description="PS2 Strassenleben Pfeiler 19 fuer main_ps2.cpp")
    parser.add_argument("--dry-run", action="store_true",
                        help="nur berichten, nichts schreiben (Exit 0)")
    parser.add_argument("--apply", action="store_true",
                        help="Alias fuer explizites Schreiben")
    parser.add_argument("--write", action="store_true",
                        help="explizit schreiben (Standard ohne --dry-run)")
    parser.add_argument("--target", default=None,
                        help="Zieldatei (Standard: ../main_ps2.cpp)")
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

    print("PS2-P19-STREETLIFE Patch " + ("WRITE" if write_mode else "DRY-RUN"))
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
