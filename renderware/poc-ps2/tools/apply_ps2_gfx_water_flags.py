#!/usr/bin/env python3
"""PS2-Grafik-Pfeiler-5-Verdrahtung fuer main_ps2.cpp (wt-108).

Verbindet gta_ps2_gfx_water_flags.h (6 animierte
Stichkanal-Glanzstreifen, 3 Fahnenmasten mit 6 wehenden
Fahnensegmenten am LAB-Tor und vor dem Sonderpostenmarkt sowie
5 Abend-Leuchtreklamen an den Dorflaeden; exakt 20 Boxen,
0 Wandkollisionen) mit der Engine, ohne bestehende Hooks zu
aendern:

  1. Include hinter gta_hesepe_night_lamps.h (Welle 5)
  2. Vorwaertsdeklaration wfBootHook() hinter nlBootHook()
  3. Adapter-Block vor vlRenderTickHook():
     wfHostAddBox -> appendCpuBox (kein librw-Atomic),
     wfHostUpdateBox -> cen/col/colB/glow in O(1),
     wfBootHook mit Pool-Wache (24 freie Plaetze in
     cpuBoxes[3800]) und Dynamikbereichs-Wache
  4. wfBootHook() direkt nach nlBootHook() beim Weltbau
     (Spieler-Block steht schon: alle 20 Boxen ab
     playerCpuStart -> immer live gezeichnet)
  5. wfTick(...) direkt nach nlTick(...) im Renderer
     (dt und glowAmt dieses Bildes; 0 Host-Calls bei dt=0
     und unveraendertem Modus)
  6. vlRenderTickHook laeuft auch bei abgeschaltetem Visual
     Life weiter, solange die Wasserglanz-Boxen aktiv sind
     (vlTick selbst bleibt sauber abgeschaltet)

Jeder Schritt ist an einem exakten Ankertext festgemacht und
idempotent: Ein bereits eingesetzter Schritt wird uebersprungen,
ein zweiter Lauf aendert 0 Zeichen. Fehlt ein Anker (anderer
Quellstand), bricht das Skript laut ab (Exit 1), statt halb zu
patchen. Die Datei wird als Latin-1 gelesen/geschrieben und
ihr CRLF/LF-Stil bleibt 1:1 erhalten.

Aufruf:
  python apply_ps2_gfx_water_flags.py [--dry-run]
                                     [--apply] [--target PFAD]

Ohne --dry-run wird gepatcht (--apply ist die explizite
Schreibform, auch mit --target; ohne --target ist das
Standardziel ../main_ps2.cpp relativ zu diesem Skript);
mit --dry-run wird nur der Bericht gedruckt (Exit 0, Datei
unveraendert, Dry-Run gewinnt gegen --apply).
"""
import argparse
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
DEFAULT_TARGET = HERE.parent / "main_ps2.cpp"

INCLUDE_LINE = ('#include "gta_ps2_gfx_water_flags.h" '
                '// GTA-GFX-WATER-FLAGS HOOK: '
                'Stichkanal-Wasserglanz/Fahnenmasten/'
                'Leuchtreklame (Adapter unten)')
ANCHOR_INCLUDE = ('#include "gta_hesepe_night_lamps.h" // WAVE5-NL '
                  'HOOK: 28 Abend-/Nacht-Laternen (Adapter unten)')
MARK_INCLUDE = '#include "gta_ps2_gfx_water_flags.h"'

ANCHOR_FWD = ("static void nlBootHook();          // WAVE5-NL HOOK: "
              "Nachtlaternen-Boxen beim Weltbau (Adapter unten)")
WF_FWD = ("static void wfBootHook();          // "
          "GTA-GFX-WATER-FLAGS HOOK: Wasserglanz/Fahnen/Reklame "
          "beim Weltbau (Adapter unten)")
MARK_FWD = "static void wfBootHook();"

ANCHOR_BOOT = ("    nlBootHook(); // WAVE5-NL HOOK: direkt nach "
               "vlBootHook -> dynamischer Bereich")
CALL_BOOT = ("\n    wfBootHook(); // GTA-GFX-WATER-FLAGS HOOK: "
             "direkt nach nlBootHook -> dynamischer Bereich")
MARK_BOOT = "    wfBootHook(); // GTA-GFX-WATER-FLAGS HOOK"

ANCHOR_BLOCK = "static void vlRenderTickHook() {"
MARK_BLOCK = "GTA-GFX-WATER-FLAGS HOOK: Adapter"

ADAPTER_BLOCK = r"""// ---- GTA-GFX-WATER-FLAGS HOOK: Adapter ----
// 20 Boxen aus gta_ps2_gfx_water_flags.h: 6 animierte
// Stichkanal-Glanzstreifen (driften/flimmern per LUT), 3
// Fahnenmasten mit 6 wehenden Fahnensegmenten am LAB-Tor und
// vor dem Sonderpostenmarkt sowie 5 Abend-Leuchtreklame-Balken
// an den Dorflaeden. Nur appendCpuBox (kein librw-Atomic, keine
// Textur), 0 Wandkollisionen (Wasser/Hof/Fassadenabstand).
// Boot-Reihenfolge: wfBootHook laeuft beim Weltbau direkt nach
// nlBootHook, also nach dem Spieler-Block (playerCpuStart/
// playerCpuCount stehen bereits). Alle 20 Boxen liegen damit im
// dynamischen Bereich (Index >= playerCpuStart + playerCpuCount)
// und werden vom Renderer jeden Frame frisch gezeichnet.
// Pool-Wache: ohne 24 freie Plaetze in cpuBoxes[3800] bleibt die
// Grafik-Ergaenzung aus (kein Ueberlauf; appendCpuBox waecht mit).
// Tick: wfTick laeuft im vlRenderTickHook direkt nach nlTick mit
// dt und dem glowAmt dieses Bildes (nach updateDayLighting,
// vor Emit); bei dt=0 und unveraendertem Modus 0 Host-Aufrufe.
static int wfHostAddBox(void *ctx, float cx, float cy, float cz,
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
static int wfHostUpdateBox(void *ctx, int idx,
                           float cx, float cy, float cz,
                           int r, int g, int b, int glow) {
    CpuBox *box;
    (void)ctx;
    if (idx < 0 || idx >= numCpuBoxes) return 0;
    box = &cpuBoxes[idx];
    box->cen[0] = cx; box->cen[1] = cy; box->cen[2] = cz;
    box->col = makeColor(r, g, b);
    box->colB = box->col;
    box->glow = glow ? 1 : 0;
    return 1;
}
static WfState g_wfState;
static WfHost g_wfHost;
static int g_wfEnabled = 0;
static void wfBootHook() {
    int before = numCpuBoxes;
    int dynStart = (playerCpuStart >= 0) ? playerCpuStart + playerCpuCount : 0;
    if (numCpuBoxes + 24 > 3800) {
        printf("hesepe water flags neon AUS: cpuBoxes=%d + 24 > 3800\n",
               numCpuBoxes);
        fflush(stdout);
        return;
    }
    if (before < dynStart) {
        printf("hesepe water flags neon AUS: start=%d < dyn_start=%d\n",
               before, dynStart);
        fflush(stdout);
        return;
    }
    g_wfHost.addBox = wfHostAddBox;
    g_wfHost.updateBox = wfHostUpdateBox;
    g_wfHost.ctx = 0;
    if (wfBuild(&g_wfState, &g_wfHost) != WF_TOTAL_BOXES) {
        printf("hesepe water flags neon AUS: nur %d boxen gebaut\n",
               g_wfState.builtBoxes);
        fflush(stdout);
        return;
    }
    g_wfEnabled = 1;
    printf("hesepe water flags neon ready boxes=%d cpu_boxes=%d dyn_start=%d first=%d\n",
           g_wfState.builtBoxes, numCpuBoxes, dynStart, before);
    fflush(stdout);
}
"""

ANCHOR_TICK = ("    if (g_nlEnabled) nlTick(&g_nlState, &g_nlHost, "
               "glowAmt); // WAVE5-NL HOOK: 0 Host-Calls bei "
               "konstantem glowAmt")
CALL_TICK = ("\n    if (g_wfEnabled) wfTick(&g_wfState, &g_wfHost, "
             "dt, glowAmt); // GTA-GFX-WATER-FLAGS HOOK: "
             "Wasserglanz/Fahnen/Reklame mit glowAmt")
MARK_TICK = "wfTick(&g_wfState, &g_wfHost, dt, glowAmt);"

ANCHOR_RT = ("    float dt;\n    if (!g_vlEnabled) return;\n"
             "    dt = g_vlLastDt;")
REPL_RT = ("    float dt;\n    if (!g_vlEnabled && !g_wfEnabled) "
           "return;\n    dt = g_vlLastDt;")
MARK_RT = "if (!g_vlEnabled && !g_wfEnabled) return;"

ANCHOR_VLTICK = ("    vlTick(&g_vlState, &g_vlHost, dt, glowAmt); "
                 "// WAVE4-VL HOOK")
REPL_VLTICK = ("    if (g_vlEnabled) vlTick(&g_vlState, &g_vlHost, "
               "dt, glowAmt); // WAVE4-VL HOOK")
MARK_VLTICK = "if (g_vlEnabled) vlTick(&g_vlState, &g_vlHost, dt, glowAmt);"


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
    """Alle Schritte in der Reihenfolge anwenden (Bericht inklusive)."""
    report = []
    src = patch_step(
        src, ANCHOR_INCLUDE, ANCHOR_INCLUDE + "\n" + INCLUDE_LINE,
        MARK_INCLUDE, "Include gfx_water_flags.h", report)
    src = patch_step(
        src, ANCHOR_FWD, ANCHOR_FWD + "\n" + WF_FWD,
        MARK_FWD, "Vorwaertsdeklaration wfBootHook", report)
    src = patch_step(
        src, ANCHOR_BLOCK, ADAPTER_BLOCK + "\n" + ANCHOR_BLOCK,
        MARK_BLOCK, "Adapter-Block (Host-Callbacks + wfBootHook)", report)
    src = patch_step(
        src, ANCHOR_BOOT, ANCHOR_BOOT + CALL_BOOT,
        MARK_BOOT, "Boot-Aufruf nach nlBootHook", report)
    src = patch_step(
        src, ANCHOR_TICK, ANCHOR_TICK + CALL_TICK,
        MARK_TICK, "Tick-Aufruf nach nlTick", report)
    src = patch_step(
        src, ANCHOR_RT, REPL_RT,
        MARK_RT, "RenderTick laeuft auch ohne Visual Life", report)
    src = patch_step(
        src, ANCHOR_VLTICK, REPL_VLTICK,
        MARK_VLTICK, "vlTick sauber abgeschaltet halten", report)
    return src, report


def main(argv):
    parser = argparse.ArgumentParser(
        description="PS2-Grafik-Pfeiler-5-Verdrahtung fuer main_ps2.cpp")
    parser.add_argument("--dry-run", action="store_true",
                        help="nur berichten, nichts schreiben (Exit 0)")
    parser.add_argument("--target", default=None,
                        help="Zieldatei (Standard: ../main_ps2.cpp)")
    parser.add_argument("--apply", "--write", dest="write",
                        action="store_true",
                        help="explizit schreiben (Standard ohne "
                             "--dry-run); mit --target kombinierbar")
    args = parser.parse_args(argv)
    write_mode = args.write or not args.dry_run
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

    print("PS2-GFX-WATER-FLAGS Patch " +
          ("WRITE" if write_mode else "DRY-RUN"))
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
