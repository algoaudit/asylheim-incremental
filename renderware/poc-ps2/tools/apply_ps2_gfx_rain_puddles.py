#!/usr/bin/env python3
"""PS2-Grafik-Pfeiler-7-Verdrahtung fuer main_ps2.cpp (wt-112).

Verbindet gta_ps2_gfx_rain_puddles.h (12 glaenzende Regen-
Pfuetzen auf dem Asphalt + 8 animierte Regentropfen-Ringe,
exakt 20 dynamische Boxen, 0 Wandkollisionen) mit der Engine,
ohne bestehende Hooks zu aendern:

  1. Include hinter gta_hesepe_night_lamps.h (Welle 5)
  2. Vorwaertsdeklaration rpBootHook() hinter nlBootHook()
  3. Adapter-Block vor vlRenderTickHook():
     rpHostAddBox -> appendCpuBox (kein librw-Atomic),
     rpHostUpdateBox setzt Mittelpunkt/Halbmassen/Farbe/glow,
     rpBootHook mit Pool-Wache (24 freie Plaetze in
     cpuBoxes[3800]) und Dynamikbereichs-Wache
  4. rpBootHook() direkt nach nlBootHook() beim Weltbau
     (Spieler-Block steht schon: alle 20 Boxen ab
     playerCpuStart -> immer live gezeichnet)
  5. rpTick(...) direkt nach nlTick(...) im Renderer mit
     weatherState, portalInterior, glowAmt und Fokus
     (Bulli beim Fahren, sonst Spieler) - 0 Host-Calls im
     Beharrungszustand bei Trockenheit

Jeder Schritt ist an einem exakten Ankertext festgemacht und
idempotent: Ein bereits eingesetzter Schritt wird uebersprungen,
ein zweiter Lauf aendert 0 Zeichen. Fehlt ein Anker (anderer
Quellstand, z. B. nicht Basis 0c6fc64), bricht das Skript laut
ab (Exit 1), statt halb zu patchen. Die Datei wird als Latin-1
gelesen/geschrieben und ihr CRLF/LF-Stil bleibt 1:1 erhalten.

Aufruf:
  python apply_ps2_gfx_rain_puddles.py [--dry-run] [--apply]
                                       [--target PFAD]

Ohne --dry-run wird gepatcht (--apply ist derselbe Modus und
wird nur zur Klarheit akzeptiert); mit --dry-run wird nur der
Bericht gedruckt (Exit 0, Datei unveraendert). Standardziel
ist ../main_ps2.cpp relativ zu diesem Skript.
"""
import argparse
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
DEFAULT_TARGET = HERE.parent / "main_ps2.cpp"

INCLUDE_LINE = ('#include "gta_ps2_gfx_rain_puddles.h" '
                '// GTA-GFX-RAIN-PUDDLES HOOK: Glanz-Pfuetzen '
                '& Tropfenringe (Adapter unten)')
ANCHOR_INCLUDE = ('#include "gta_hesepe_night_lamps.h" // WAVE5-NL '
                  'HOOK: 28 Abend-/Nacht-Laternen (Adapter unten)')
MARK_INCLUDE = '#include "gta_ps2_gfx_rain_puddles.h"'

ANCHOR_FWD = ("static void nlBootHook();          // WAVE5-NL HOOK: "
              "Nachtlaternen-Boxen beim Weltbau (Adapter unten)")
RP_FWD = ("static void rpBootHook();          "
          "// GTA-GFX-RAIN-PUDDLES HOOK: Pfuetzen-Boxen beim "
          "Weltbau (Adapter unten)")
MARK_FWD = "static void rpBootHook();"

ANCHOR_BOOT = ("    nlBootHook(); // WAVE5-NL HOOK: direkt nach "
               "vlBootHook -> dynamischer Bereich")
CALL_BOOT = ("\n    rpBootHook(); // GTA-GFX-RAIN-PUDDLES HOOK: "
             "direkt nach nlBootHook -> dynamischer Bereich")
MARK_BOOT = "    rpBootHook(); // GTA-GFX-RAIN-PUDDLES HOOK"

ANCHOR_BLOCK = "static void vlRenderTickHook() {"
MARK_BLOCK = "GTA-GFX-RAIN-PUDDLES HOOK: Glanz-Pfuetzen & Tropfenringe (Adapter)"

ADAPTER_BLOCK = r"""// ---- GTA-GFX-RAIN-PUDDLES HOOK: Glanz-Pfuetzen & Tropfenringe (Adapter) ----
// 12 glaenzende Regen-Pfuetzen auf dem Asphalt (LAB-Hof, Im
// Rehhagen, B68) plus 8 animierte Regentropfen-Ringe um den
// Spieler/Bulli aus gta_ps2_gfx_rain_puddles.h: genau 20
// appendCpuBox (kein librw-Atomic, keine Textur), 0
// Wandkollisionen, bei Trockenheit alle geparkt (z = -50 m)
// und im Beharrungszustand 0 Host-Aufrufe (rpTick vergleicht
// nur Sichtbarkeit und quantisierte Nachtstufe).
// Boot-Reihenfolge: rpBootHook laeuft beim Weltbau direkt
// nach nlBootHook, also nach dem Spieler-Block
// (playerCpuStart/playerCpuCount stehen bereits). Alle 20
// Boxen liegen damit im dynamischen Bereich (Index >=
// playerCpuStart + playerCpuCount) und werden vom Renderer
// jeden Frame frisch gezeichnet.
// Pool-Wache: ohne 24 freie Plaetze in cpuBoxes[3800] bleibt
// der Regen-Glanz aus (kein Ueberlauf; appendCpuBox waecht mit).
// Tick: rpTick laeuft im vlRenderTickHook direkt nach nlTick
// mit weatherState, portalInterior, glowAmt dieses Bildes
// (nach updateDayLighting, vor Emit); Fokus ist der Bulli
// beim Fahren, sonst der Spieler.
static int rpHostAddBox(void *ctx, float cx, float cy, float cz,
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
static int rpHostUpdateBox(void *ctx, int idx,
                           float cx, float cy, float cz,
                           float hx, float hy, float hz,
                           int r, int g, int b, int glow) {
    CpuBox *box;
    (void)ctx;
    if (idx < 0 || idx >= numCpuBoxes) return 0;
    box = &cpuBoxes[idx];
    box->cen[0] = cx; box->cen[1] = cy; box->cen[2] = cz;
    box->hx = hx; box->hy = hy; box->hz = hz;
    box->col = makeColor(r, g, b);
    box->colB = box->col;
    box->glow = glow ? 1 : 0;
    box->rad = sqrtf(hx * hx + hy * hy + hz * hz);
    return 1;
}
static RpState g_rpState;
static RpHost g_rpHost;
static int g_rpEnabled = 0;
static void rpBootHook() {
    int before = numCpuBoxes;
    int dynStart = (playerCpuStart >= 0) ? playerCpuStart + playerCpuCount : 0;
    if (numCpuBoxes + 24 > 3800) {
        printf("rain puddles AUS: cpuBoxes=%d + 24 > 3800\n",
               numCpuBoxes);
        fflush(stdout);
        return;
    }
    if (before < dynStart) {
        printf("rain puddles AUS: start=%d < dyn_start=%d\n",
               before, dynStart);
        fflush(stdout);
        return;
    }
    g_rpHost.addBox = rpHostAddBox;
    g_rpHost.updateBox = rpHostUpdateBox;
    g_rpHost.ctx = 0;
    if (rpBuild(&g_rpState, &g_rpHost) != RP_BOX_COUNT) {
        printf("rain puddles AUS: nur %d boxen gebaut\n",
               g_rpState.builtBoxes);
        fflush(stdout);
        return;
    }
    g_rpEnabled = 1;
    printf("rain puddles ready boxes=%d cpu_boxes=%d dyn_start=%d first=%d\n",
           g_rpState.builtBoxes, numCpuBoxes, dynStart, before);
    fflush(stdout);
}
"""

ANCHOR_TICK = ("    if (g_nlEnabled) nlTick(&g_nlState, &g_nlHost, "
               "glowAmt); // WAVE5-NL HOOK: 0 Host-Calls bei "
               "konstantem glowAmt")
CALL_TICK = ("\n    if (g_rpEnabled) rpTick(&g_rpState, &g_rpHost, "
             "dt, weatherState,\n"
             "                            (portalInterior >= 0) ? 1 : 0, "
             "glowAmt,\n"
             "                            drivingBulli ? bulliX : playerX,\n"
             "                            drivingBulli ? bulliY : playerY); "
             "// GTA-GFX-RAIN-PUDDLES HOOK: 0 Calls bei Trockenheit")
MARK_TICK = "rpTick(&g_rpState, &g_rpHost, dt, weatherState,"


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
        MARK_INCLUDE, "Include gfx_rain_puddles.h", report)
    src = patch_step(
        src, ANCHOR_FWD, ANCHOR_FWD + "\n" + RP_FWD,
        MARK_FWD, "Vorwaertsdeklaration rpBootHook", report)
    src = patch_step(
        src, ANCHOR_BLOCK, ADAPTER_BLOCK + "\n" + ANCHOR_BLOCK,
        MARK_BLOCK, "Adapter-Block (Host-Callbacks + rpBootHook)", report)
    src = patch_step(
        src, ANCHOR_BOOT, ANCHOR_BOOT + CALL_BOOT,
        MARK_BOOT, "Boot-Aufruf nach nlBootHook", report)
    src = patch_step(
        src, ANCHOR_TICK, ANCHOR_TICK + CALL_TICK,
        MARK_TICK, "Tick-Aufruf nach nlTick", report)
    return src, report


def main(argv):
    parser = argparse.ArgumentParser(
        description="PS2-Grafik-Pfeiler-7-Verdrahtung fuer main_ps2.cpp")
    parser.add_argument("--dry-run", action="store_true",
                        help="nur berichten, nichts schreiben (Exit 0)")
    parser.add_argument("--apply", action="store_true",
                        help="schreiben (Standard ohne --dry-run)")
    parser.add_argument("--target", default=None,
                        help="Zieldatei (Standard: ../main_ps2.cpp)")
    parser.add_argument("--write", action="store_true",
                        help="explizit schreiben (wie --apply)")
    args = parser.parse_args(argv)
    write_mode = (args.apply or args.write or not args.dry_run)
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

    print("PS2-GFX-RAIN-PUDDLES Patch "
          + ("WRITE" if write_mode else "DRY-RUN"))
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
