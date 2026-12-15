#!/usr/bin/env python3
"""PS2-Grafik-Pfeiler-4-Verdrahtung fuer main_ps2.cpp (wt-107).

Verbindet gta_ps2_gfx_particles.h (16 dynamische Slots:
Bulli-Auspuff/Bremsstaub Slots 0..7, Abend-Gluehwuermchen
Slots 8..15, 0 wallCols) mit der Engine, ohne bestehende
Hooks zu aendern (Basis 04a52ed, PS2 Welle 6):

  1. Include hinter gta_hesepe_night_lamps.h (Welle 5)
  2. Vorwaertsdeklarationen gpBootHook()/gpFrameHook()
     hinter nlBootHook()
  3. Adapter-Block vor vlRenderTickHook():
     gpHostAddBox/gpHostUpdateBox -> appendCpuBox bzw.
     direkte cpuBoxes-Felder, gpBootHook mit Pool-Wache
     (>= 20 freie Plaetze in cpuBoxes[3800], Start erst
     ab playerCpuStart), gpFrameHook merkt dt,
     gpRenderTickHook -> gpTick mit glowAmt/portalInterior
  4. gpBootHook() direkt nach nlBootHook() beim Weltbau
  5. gpFrameHook(dt) direkt nach vlFrameHook(dt)
  6. gpRenderTickHook() direkt nach vlRenderTickHook()
     im Renderer (nach updateDayLighting, vor Box-Emit)

Marker je Schritt: // GTA-GFX-PARTICLES HOOK
Jeder Schritt ist an einem exakten Ankertext festgemacht
und idempotent: ein zweiter Lauf aendert 0 Zeichen.
Fehlt ein Anker (anderer Quellstand), bricht das Skript
laut ab (Exit 1), statt halb zu patchen. Die Datei wird
als Latin-1 gelesen/geschrieben und ihr CRLF/LF-Stil
bleibt 1:1 erhalten.

Aufruf:
  python apply_ps2_gfx_particles.py [--dry-run] [--apply]
                                    [--target PFAD]

Ohne --dry-run wird gepatcht (--apply ist die explizite
Schreibform, --write ein Alias); mit --dry-run wird nur
berichtet (Exit 0, Datei unveraendert). Standardziel ist
../main_ps2.cpp relativ zu diesem Skript.
"""
import argparse
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
DEFAULT_TARGET = HERE.parent / "main_ps2.cpp"

MARKER = "// GTA-GFX-PARTICLES HOOK"

INCLUDE_LINE = ('#include "gta_ps2_gfx_particles.h" '
                '// GTA-GFX-PARTICLES HOOK: Bulli-Staub & '
                'Abend-Gluehwuermchen (Adapter unten)')
ANCHOR_INCLUDE = ('#include "gta_hesepe_night_lamps.h" '
                  '// WAVE5-NL HOOK: 28 Abend-/Nacht-Laternen '
                  '(Adapter unten)')
MARK_INCLUDE = '#include "gta_ps2_gfx_particles.h"'

ANCHOR_FWD = ("static void nlBootHook();          // WAVE5-NL HOOK: "
              "Nachtlaternen-Boxen beim Weltbau (Adapter unten)")
GP_FWD = ("static void gpBootHook();          // GTA-GFX-PARTICLES HOOK: "
          "Partikel-Boxen beim Weltbau (Adapter unten)\n"
          "static void gpFrameHook(float dt); // GTA-GFX-PARTICLES HOOK: "
          "dt fuer gpTick im Renderer merken")
MARK_FWD = "static void gpBootHook();"

ANCHOR_BOOT = ("    nlBootHook(); // WAVE5-NL HOOK: direkt nach "
               "vlBootHook -> dynamischer Bereich")
CALL_BOOT = ("\n    gpBootHook(); // GTA-GFX-PARTICLES HOOK: direkt "
             "nach nlBootHook -> dynamischer Bereich")
MARK_BOOT = "    gpBootHook(); // GTA-GFX-PARTICLES HOOK"

ANCHOR_FRAME = ("    vlFrameHook(dt); // WAVE4-VL HOOK: dt fuer "
                "vlTick im Renderer merken")
CALL_FRAME = ("\n    gpFrameHook(dt); // GTA-GFX-PARTICLES HOOK: "
              "dt fuer gpTick im Renderer merken")
MARK_FRAME = "    gpFrameHook(dt); // GTA-GFX-PARTICLES HOOK"

ANCHOR_RENDER = ("    vlRenderTickHook(); // WAVE4-VL HOOK: Rotoren/"
                 "Gluehen mit aktuellem glowAmt, vor Box-Emit")
CALL_RENDER = ("\n    gpRenderTickHook(); // GTA-GFX-PARTICLES HOOK: "
               "Bulli-Staub/Gluehwuermchen mit aktuellem glowAmt")
MARK_RENDER = "    gpRenderTickHook(); // GTA-GFX-PARTICLES HOOK"

ANCHOR_BLOCK = "static void vlRenderTickHook() {"
MARK_BLOCK = "GTA-GFX-PARTICLES HOOK: Bulli-Auspuff-/Staub-Partikel (Adapter)"

ADAPTER_BLOCK = r"""// ---- GTA-GFX-PARTICLES HOOK: Bulli-Auspuff-/Staub-Partikel (Adapter) ----
// 16 leichte dynamische Partikel-Boxen aus
// gta_ps2_gfx_particles.h ueber appendCpuBox (kein librw-Atomic,
// keine Textur), 0 wallCols, im Stillstand 0 Host-Aufrufe
// (Dirty-Flag je Slot im Modul). Boot-Reihenfolge: gpBootHook
// laeuft beim Weltbau direkt nach nlBootHook, also nach dem
// Spieler-Block (playerCpuStart/playerCpuCount stehen bereits);
// alle 16 Boxen liegen damit im dynamischen Bereich und werden
// jeden Frame frisch gezeichnet. Pool-Wache: ohne 20 freie
// Plaetze in cpuBoxes[3800] bleibt die Partikelwelt aus.
// Tick: gpRenderTickHook laeuft im Renderer direkt nach
// vlRenderTickHook (glowAmt dieses Bildes, vor Box-Emit);
// dt kommt ueber gpFrameHook aus updateGame.
static int gpHostAddBox(void *ctx, float cx, float cy, float cz,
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
static int gpHostUpdateBox(void *ctx, int idx, float cx, float cy,
                           float cz, float hx, float hy, float hz,
                           int r, int g, int b, int glow) {
    CpuBox *box;
    (void)ctx;
    if (idx < 0 || idx >= numCpuBoxes) return 0;
    box = &cpuBoxes[idx];
    box->cen[0] = cx; box->cen[1] = cy; box->cen[2] = cz;
    box->hx = hx; box->hy = hy; box->hz = hz;
    box->rad = sqrtf(hx * hx + hy * hy + hz * hz);
    box->col = makeColor(r, g, b);
    box->colB = box->col;
    box->glow = glow ? 1 : 0;
    return 1;
}
static GpState g_gpState;
static GpHost g_gpHost;
static int g_gpEnabled = 0;
static float g_gpLastDt = 0.0f;
static void gpBootHook() {
    int before = numCpuBoxes;
    int dynStart = (playerCpuStart >= 0) ? playerCpuStart + playerCpuCount : 0;
    if (numCpuBoxes + 20 > 3800) {
        printf("ps2 gfx particles AUS: cpuBoxes=%d + 20 > 3800\n",
               numCpuBoxes);
        fflush(stdout);
        return;
    }
    if (before < dynStart) {
        printf("ps2 gfx particles AUS: start=%d < dyn_start=%d\n",
               before, dynStart);
        fflush(stdout);
        return;
    }
    g_gpHost.addBox = gpHostAddBox;
    g_gpHost.updateBox = gpHostUpdateBox;
    g_gpHost.ctx = 0;
    if (gpBuild(&g_gpState, &g_gpHost) != GP_PARTICLE_COUNT) {
        printf("ps2 gfx particles AUS: nur %d boxen gebaut\n",
               g_gpState.builtBoxes);
        fflush(stdout);
        return;
    }
    g_gpEnabled = 1;
    printf("ps2 gfx particles ready boxes=%d cpu_boxes=%d dyn_start=%d first=%d\n",
           g_gpState.builtBoxes, numCpuBoxes, dynStart, before);
    fflush(stdout);
}
static void gpFrameHook(float dt) {
    // Nur dt merken: gpTick laeuft im Renderer direkt nach
    // vlRenderTickHook, damit glowAmt den Stand dieses Bildes hat.
    if (!g_gpEnabled) return;
    g_gpLastDt = dt;
}
static void gpRenderTickHook() {
    float dt;
    float cx;
    float cy;
    if (!g_gpEnabled) return;
    dt = g_gpLastDt;
    g_gpLastDt = 0.0f; // verbraucht wie bei vlTick
    cx = drivingBulli ? bulliX : playerX;
    cy = drivingBulli ? bulliY : playerY;
    gpTick(&g_gpState, &g_gpHost, dt, drivingBulli ? 1 : 0,
           bulliX, bulliY, bulliYaw, bulliSpeed, cx, cy,
           glowAmt, portalInterior >= 0 ? 1 : 0); // GTA-GFX-PARTICLES HOOK
}
"""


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
    """Alle sechs Schritte in der Reihenfolge anwenden (Bericht inklusive)."""
    report = []
    src = patch_step(
        src, ANCHOR_INCLUDE, ANCHOR_INCLUDE + "\n" + INCLUDE_LINE,
        MARK_INCLUDE, "Include gfx_particles.h", report)
    src = patch_step(
        src, ANCHOR_FWD, ANCHOR_FWD + "\n" + GP_FWD,
        MARK_FWD, "Vorwaertsdeklarationen gpBootHook/gpFrameHook", report)
    src = patch_step(
        src, ANCHOR_BLOCK, ADAPTER_BLOCK + "\n" + ANCHOR_BLOCK,
        MARK_BLOCK, "Adapter-Block (Host-Callbacks + Boot/Tick)", report)
    src = patch_step(
        src, ANCHOR_BOOT, ANCHOR_BOOT + CALL_BOOT,
        MARK_BOOT, "Boot-Aufruf nach nlBootHook", report)
    src = patch_step(
        src, ANCHOR_FRAME, ANCHOR_FRAME + CALL_FRAME,
        MARK_FRAME, "dt-Aufruf nach vlFrameHook", report)
    src = patch_step(
        src, ANCHOR_RENDER, ANCHOR_RENDER + CALL_RENDER,
        MARK_RENDER, "Tick-Aufruf nach vlRenderTickHook", report)
    return src, report


def main(argv):
    parser = argparse.ArgumentParser(
        description="PS2-Grafik-Pfeiler-4-Verdrahtung fuer main_ps2.cpp")
    parser.add_argument("--dry-run", action="store_true",
                        help="nur berichten, nichts schreiben (Exit 0)")
    parser.add_argument("--apply", action="store_true",
                        help="explizit schreiben (Standard ohne --dry-run)")
    parser.add_argument("--write", action="store_true",
                        help="Alias fuer --apply")
    parser.add_argument("--target", default=None,
                        help="Zieldatei (Standard: ../main_ps2.cpp)")
    args = parser.parse_args(argv)
    write_mode = args.apply or args.write or not args.dry_run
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

    print("PS2-GFX-PARTICLES Patch " + ("WRITE" if write_mode else "DRY-RUN"))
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
