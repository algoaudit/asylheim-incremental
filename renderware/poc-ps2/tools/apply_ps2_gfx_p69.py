#!/usr/bin/env python3
"""PS2-Grafik Pfeiler 69: Ziegelei.

Verbindet gta_ps2_gfx_ziegelei_p69.h (46 statische Boxen:
7 Ofenhalle, 4 Schornstein, 11 Ziegelstapel/Tongrube,
11 Trockengestell/Gleis/Wagen, 3 Buerohuette, 6 Zaun/Tor,
4 Hofleuchten; 0 wallCols, 0 neue Texturen) mit der
Engine, ohne bestehende Hooks zu aendern. Platzierung
nach dem Muster von Pfeiler 68 (dessen Vorgaenger-Anker
war der Stellwerk-Block): hier ist der Vorgaenger der
Freibad-Block aus Pfeiler 68.

  1. Include hinter gta_ps2_gfx_freibad_p68.h
  2. Adapter-Block vor dem Freibad-Adapter:
     p69HostAddBox -> appendCpuBox (kein librw-Atomic),
     p69BootHook mit Pool-Wache (46+2 freie Plaetze in
     cpuBoxes[MAX_CPU_BOXES]) und Statik-Wache (bricht ab,
     wenn der Spieler-Block schon steht)
  3. p69BootHook() direkt nach p68BootHook() beim Weltbau,
     also VOR dem Spieler-Block (playerCpuStart) und vor
     dem Raumgitter (boxSpatialBootHook): alle 46 Boxen
     liegen im statischen Bereich und landen im
     gta_far_render-Grid, 0 Laufzeit-CPU-Kosten, kein Tick.

Marker: // GTA-PS2-GFX-P69-ZIEGELEI HOOK

Jeder Schritt ist an einem exakten Ankertext festgemacht
und idempotent: Ein bereits eingesetzter Schritt wird
uebersprungen, ein zweiter Lauf aendert 0 Zeichen. Fehlt
ein Anker (anderer Quellstand), bricht das Skript laut ab
(Exit 1), statt halb zu patchen. Die Datei wird als
Latin-1 gelesen/geschrieben. Bestehende Zeilen bleiben
bytegenau stehen (auch einzelne LF-Zeilen in sonst CRLF-
gepraegter Datei); eingefuegte Zeilen nutzen das in der
Datei dominante Zeilenende. Alle Schritte sind reine
Einfuegungen: 0 geloescht, Klammer-Delta 0.

Aufruf:
  python apply_ps2_gfx_p69.py [--dry-run] [--apply]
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

MARKER = "// GTA-PS2-GFX-P69-ZIEGELEI HOOK"

INCLUDE_LINE = ('#include "gta_ps2_gfx_ziegelei_p69.h" '
                '// GTA-PS2-GFX-P69-ZIEGELEI HOOK: '
                'Ofenhalle/Schornstein/Ziegelstapel/Tongrube/'
                'Trockengestell/Gleis/Buerohuette/Zaun/Leuchten '
                'Pfeiler 69 (Adapter unten)')
ANCHOR_INCLUDE = ('#include "gta_ps2_gfx_freibad_p68.h" '
                  '// GTA-PS2-GFX-P68-FREIBAD HOOK: '
                  'Becken/Startbloecke/Turm/Kabinen/Dusche/Zaun/'
                  'Leuchten Pfeiler 68 (Adapter unten)')
MARK_INCLUDE = '#include "gta_ps2_gfx_ziegelei_p69.h"'

ANCHOR_BLOCK = ("// ---- GTA-PS2-GFX-P68-FREIBAD HOOK: "
                "Freibad (Adapter) ----")
MARK_BLOCK = "GTA-PS2-GFX-P69-ZIEGELEI HOOK: Ziegelei (Adapter)"

ADAPTER_BLOCK = r"""// ---- GTA-PS2-GFX-P69-ZIEGELEI HOOK: Ziegelei (Adapter) ----
// 46 statische Boxen aus gta_ps2_gfx_ziegelei_p69.h
// (Ofenhalle mit offener Front und Giebeldach bis
// 6,50 m, verjuengter Rundschornstein bis 12,00 m mit
// Ring, 3 gestufte Ziegelstapel, Tongrube mit Erdwaellen
// und heller Tonflaeche, 2 Trockengestelle, schmal-
// spuriges Kipploren-Gleis mit Wagen, kleine Buero-
// huette mit Tuer, Zaun mit Tor und 2 Hofleuchten):
// je Eintrag genau eine appendCpuBox (kein
// librw-Atomic), Textur und Leuchtflag wie im Header,
// 0 Wandkollisionen, kein Tick und keine Updates
// (0 Laufzeit-CPU-Kosten). Boot-Reihenfolge: p69BootHook
// laeuft in portBuildDressing beim Weltbau, also VOR dem
// Spieler-Block (playerCpuStart/playerCpuCount stehen
// noch nicht) und vor dem Raumgitter
// (boxSpatialBootHook). Alle 46 Boxen liegen damit im
// statischen Bereich (Index < playerCpuStart) und werden
// vom gta_far_render-Grid gedistanziert und gecullt.
// Pool-Wache: ohne 46+2 freie Plaetze in
// cpuBoxes[MAX_CPU_BOXES] bleibt die Anlage aus (kein
// Ueberlauf; appendCpuBox waecht mit). Statik-Wache:
// steht der Spieler-Block schon, bricht der Hook ab,
// statt doch dynamisch zu landen.
static int p69HostAddBox(void *ctx, float cx, float cy, float cz,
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
static P69State g_p69State;
static P69Host g_p69Host;
static int g_p69Enabled = 0;
static void p69BootHook() {
    int before = numCpuBoxes;
    if (playerCpuStart >= 0) {
        printf("ziegelei AUS: spieler-block steht schon (start=%d)\n",
               playerCpuStart);
        fflush(stdout);
        return;
    }
    if (numCpuBoxes + P69_BOX_COUNT + 2 > MAX_CPU_BOXES) {
        printf("ziegelei AUS: cpuBoxes=%d + %d + 2 > %d\n",
               numCpuBoxes, P69_BOX_COUNT, MAX_CPU_BOXES);
        fflush(stdout);
        return;
    }
    g_p69Host.addBox = p69HostAddBox;
    g_p69Host.ctx = 0;
    if (p69Build(&g_p69State, &g_p69Host) != P69_BOX_COUNT) {
        printf("ziegelei AUS: nur %d boxen gebaut\n",
               g_p69State.builtBoxes);
        fflush(stdout);
        return;
    }
    g_p69Enabled = 1;
    printf("ps2 gfx ziegelei ready boxen=%d cpu_boxes=%d first=%d statisch_vor_spieler=1\n",
           g_p69State.builtBoxes, numCpuBoxes, before);
    fflush(stdout);
}
"""

ANCHOR_BOOT = ("    p68BootHook(); // GTA-PS2-GFX-P68-FREIBAD "
               "HOOK: 46 Boxen statisch vor Spieler-Block -> "
               "far_render-Grid")
CALL_BOOT = ("\n    p69BootHook(); " + MARKER +
             ": 46 Boxen statisch vor Spieler-Block -> "
             "far_render-Grid")
MARK_BOOT = "    p69BootHook(); " + MARKER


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


def build_patched(src, eol="\n"):
    """Alle drei Schritte in der Reihenfolge anwenden (Bericht inklusive)."""
    report = []
    block_e = ADAPTER_BLOCK.replace("\n", eol)
    call_e = CALL_BOOT.replace("\n", eol)
    src = patch_step(
        src, ANCHOR_INCLUDE, ANCHOR_INCLUDE + eol + INCLUDE_LINE,
        MARK_INCLUDE, "Include ziegelei_p69.h", report)
    src = patch_step(
        src, ANCHOR_BLOCK, block_e + eol + ANCHOR_BLOCK,
        MARK_BLOCK, "Adapter-Block (Host-Callback + p69BootHook)", report)
    src = patch_step(
        src, ANCHOR_BOOT, ANCHOR_BOOT + call_e,
        MARK_BOOT, "Boot-Aufruf nach p68BootHook", report)
    return src, report


def main(argv):
    parser = argparse.ArgumentParser(
        description="PS2 Ziegelei fuer main_ps2.cpp")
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
    # Latin-1 ohne Umbau: Der Text bleibt roh (CRLF/LF je Zeile
    # erhalten); nur Einfuegungen bekommen das dominante Ende.
    raw = target.read_bytes()
    src = raw.decode("latin-1")
    n_crlf = src.count("\r\n")
    n_lone = src.count("\n") - n_crlf
    eol = "\r\n" if n_crlf >= n_lone else "\n"
    patched, report = build_patched(src, eol)
    changed = patched != src

    print("PS2-ZIEGELEI Patch " + ("WRITE" if write_mode else "DRY-RUN"))
    print("Ziel: " + str(target))
    for line in report:
        print("  " + line)
    if write_mode and changed:
        target.write_bytes(patched.encode("latin-1"))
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
