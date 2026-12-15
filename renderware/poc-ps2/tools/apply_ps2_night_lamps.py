#!/usr/bin/env python3
"""PS2-Nachtlaternen-Verdrahtung fuer main_ps2.cpp (Welle 5, wt-87).

Verbindet gta_hesepe_night_lamps.h (28 warmgoldene Abend-/
Nacht-Strassenlaternen ueber ganz Bramsche-Hesepe, 28 Boxen,
0 wallCols) mit der Engine, ohne bestehende Hooks zu aendern:

  1. Include hinter gta_hesepe_visual_life.h (Welle 4)
  2. Vorwaertsdeklaration nlBootHook() hinter vlFrameHook()
  3. Adapter-Block vor vlRenderTickHook():
     nlHostAddBox -> appendCpuBox (kein librw-Atomic),
     nlHostUpdateGlowBox -> col/colB/glow in O(1),
     nlBootHook mit Pool-Wache (30 freie Plaetze in
     cpuBoxes[3800]) und Dynamikbereichs-Wache
  4. nlBootHook() direkt nach vlBootHook() beim Weltbau
     (Spieler-Block steht schon: alle 28 Boxen ab
     playerCpuStart -> immer live gezeichnet)
  5. nlTick(&g_nlState, &g_nlHost, glowAmt) direkt nach
     vlTick(...) im Renderer (0 Host-Calls bei konstantem
     glowAmt, Beharrungszustand)

Jeder Schritt ist an einem exakten Ankertext festgemacht und
idempotent: Ein bereits eingesetzter Schritt wird uebersprungen,
ein zweiter Lauf aendert 0 Zeichen. Fehlt ein Anker (anderer
Quellstand), bricht das Skript laut ab (Exit 1), statt halb zu
patchen. Die Datei wird als Latin-1 gelesen/geschrieben und
ihr CRLF/LF-Stil bleibt 1:1 erhalten.

Aufruf:
  python apply_ps2_night_lamps.py [--dry-run] [--target PFAD]

Ohne --dry-run wird gepatcht; mit --dry-run wird nur der Bericht
gedruckt (Exit 0, Datei unveraendert). Standardziel ist
../main_ps2.cpp relativ zu diesem Skript.
"""
import argparse
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
DEFAULT_TARGET = HERE.parent / "main_ps2.cpp"

INCLUDE_LINE = ('#include "gta_hesepe_night_lamps.h" // WAVE5-NL HOOK: '
                '28 Abend-/Nacht-Laternen (Adapter unten)')
ANCHOR_INCLUDE = ('#include "gta_hesepe_visual_life.h" // WAVE4-VL HOOK: '
                  'Windraeder/B68-Portal/Wahrzeichen-Gluehen (Adapter unten)')
MARK_INCLUDE = '#include "gta_hesepe_night_lamps.h"'

ANCHOR_FWD = ("static void vlFrameHook(float dt); // WAVE4-VL HOOK: "
              "dt fuer vlTick im Renderer merken")
NL_FWD = ("static void nlBootHook();          // WAVE5-NL HOOK: "
          "Nachtlaternen-Boxen beim Weltbau (Adapter unten)")
MARK_FWD = "static void nlBootHook();"

ANCHOR_BOOT = ("    vlBootHook(); // WAVE4-VL HOOK: nach Spieler-Block "
               "-> dynamischer Bereich")
CALL_BOOT = "\n    nlBootHook(); // WAVE5-NL HOOK: direkt nach vlBootHook -> dynamischer Bereich"
MARK_BOOT = "    nlBootHook(); // WAVE5-NL HOOK"

ANCHOR_BLOCK = "static void vlRenderTickHook() {"
MARK_BLOCK = "WAVE5-NL HOOK: Abend-/Nacht-Strassenlaternen (Adapter)"

ADAPTER_BLOCK = r"""// ---- WAVE5-NL HOOK: Abend-/Nacht-Strassenlaternen (Adapter) ----
// 28 warmgoldene Leuchtkoepfe aus gta_hesepe_night_lamps.h ueber
// ganz Bramsche-Hesepe: je Laterne genau eine appendCpuBox (kein
// librw-Atomic, keine Textur), 0 wallCols (Masten sind Bestand),
// im Beharrungszustand 0 Host-Aufrufe (nlTick vergleicht nur die
// quantisierte Farbe; bei konstantem glowAmt kein updateGlowBox).
// Boot-Reihenfolge: nlBootHook laeuft beim Weltbau direkt nach
// vlBootHook, also nach dem Spieler-Block (playerCpuStart/
// playerCpuCount stehen bereits). Alle 28 Boxen liegen damit im
// dynamischen Bereich (Index >= playerCpuStart + playerCpuCount)
// und werden vom Renderer jeden Frame frisch gezeichnet.
// Pool-Wache: ohne 30 freie Plaetze in cpuBoxes[3800] bleibt die
// Nachtbeleuchtung aus (kein Ueberlauf; appendCpuBox waecht mit).
// Tick: nlTick laeuft im vlRenderTickHook direkt nach vlTick mit
// dem glowAmt dieses Bildes (nach updateDayLighting, vor Emit).
static int nlHostAddBox(void *ctx, float cx, float cy, float cz,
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
static int nlHostUpdateGlowBox(void *ctx, int idx, int r, int g, int b,
                               int glow) {
    CpuBox *box;
    (void)ctx;
    if (idx < 0 || idx >= numCpuBoxes) return 0;
    box = &cpuBoxes[idx];
    box->col = makeColor(r, g, b);
    box->colB = box->col;
    box->glow = glow ? 1 : 0;
    return 1;
}
static NlState g_nlState;
static NlHost g_nlHost;
static int g_nlEnabled = 0;
static void nlBootHook() {
    int before = numCpuBoxes;
    int dynStart = (playerCpuStart >= 0) ? playerCpuStart + playerCpuCount : 0;
    if (numCpuBoxes + 30 > 3800) {
        printf("hesepe night lamps AUS: cpuBoxes=%d + 30 > 3800\n",
               numCpuBoxes);
        fflush(stdout);
        return;
    }
    if (before < dynStart) {
        printf("hesepe night lamps AUS: start=%d < dyn_start=%d\n",
               before, dynStart);
        fflush(stdout);
        return;
    }
    g_nlHost.addBox = nlHostAddBox;
    g_nlHost.updateGlowBox = nlHostUpdateGlowBox;
    g_nlHost.ctx = 0;
    if (nlBuild(&g_nlState, &g_nlHost) != NL_LAMP_COUNT) {
        printf("hesepe night lamps AUS: nur %d boxen gebaut\n",
               g_nlState.builtBoxes);
        fflush(stdout);
        return;
    }
    g_nlEnabled = 1;
    printf("hesepe night lamps ready boxes=%d cpu_boxes=%d dyn_start=%d first=%d\n",
           g_nlState.builtBoxes, numCpuBoxes, dynStart, before);
    fflush(stdout);
}
"""

ANCHOR_TICK = "    vlTick(&g_vlState, &g_vlHost, dt, glowAmt); // WAVE4-VL HOOK"
CALL_TICK = ("\n    if (g_nlEnabled) nlTick(&g_nlState, &g_nlHost, glowAmt);"
             " // WAVE5-NL HOOK: 0 Host-Calls bei konstantem glowAmt")
MARK_TICK = "nlTick(&g_nlState, &g_nlHost, glowAmt); // WAVE5-NL HOOK"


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
    """Alle fuenf Schritte in der Reihenfolge anwenden (Bericht inklusive)."""
    report = []
    src = patch_step(
        src, ANCHOR_INCLUDE, ANCHOR_INCLUDE + "\n" + INCLUDE_LINE,
        MARK_INCLUDE, "Include night_lamps.h", report)
    src = patch_step(
        src, ANCHOR_FWD, ANCHOR_FWD + "\n" + NL_FWD,
        MARK_FWD, "Vorwaertsdeklaration nlBootHook", report)
    src = patch_step(
        src, ANCHOR_BLOCK, ADAPTER_BLOCK + "\n" + ANCHOR_BLOCK,
        MARK_BLOCK, "Adapter-Block (Host-Callbacks + nlBootHook)", report)
    src = patch_step(
        src, ANCHOR_BOOT, ANCHOR_BOOT + CALL_BOOT,
        MARK_BOOT, "Boot-Aufruf nach vlBootHook", report)
    src = patch_step(
        src, ANCHOR_TICK, ANCHOR_TICK + CALL_TICK,
        MARK_TICK, "Tick-Aufruf nach vlTick", report)
    return src, report


def main(argv):
    parser = argparse.ArgumentParser(
        description="PS2-Nachtlaternen-Verdrahtung fuer main_ps2.cpp")
    parser.add_argument("--dry-run", action="store_true",
                        help="nur berichten, nichts schreiben (Exit 0)")
    parser.add_argument("--target", default=None,
                        help="Zieldatei (Standard: ../main_ps2.cpp)")
    parser.add_argument("--write", action="store_true",
                        help="explizit schreiben (Standard ohne --dry-run)")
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

    print("PS2-NACHTLATERNEN Patch " + ("WRITE" if write_mode else "DRY-RUN"))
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

