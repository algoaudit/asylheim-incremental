#!/usr/bin/env python3
"""PS2-Grafik-Pfeiler-15-Verdrahtung fuer main_ps2.cpp (wt-133).

Verbindet gta_ps2_gfx_heim_expansions_3d.h (sichtbare 3D-Heim-
Ausbaustufen auf dem LAB-Campus: Solardach, Sprachkurs-Pavillon,
Gemeinschaftsgarten, Wallbox; exakt 24 dynamische Boxen,
0 Wandkollisionen) mit der Engine, ohne bestehende Hooks zu
aendern:

  1. Include hinter gta_ps2_gfx_courtyard_props.h (Welle 8)
  2. Vorwaertsdeklaration he3dBootHook() hinter cpBootHook()
  3. Adapter-Block vor vlRenderTickHook():
     he3dHostAddBox -> appendCpuBox (kein librw-Atomic),
     he3dHostUpdateBox setzt Mittelpunkt/Halbmassen/Farbe/glow,
     he3dBootHook mit Pool-Wache (>= 28 freie Plaetze in
     cpuBoxes[3800]) und Dynamikbereichs-Wache
  4. he3dBootHook() direkt nach gpBootHook() beim Weltbau
     (Spieler-Block steht schon: alle 24 Boxen ab
     playerCpuStart -> immer live gezeichnet)
  5. he3dRenderTickHook() direkt nach gpRenderTickHook() im
     Renderer: he3dTick mit heimExpMask - 0 Host-Calls, solange
     die Maske unveraendert bleibt (lastMask-Dirty im Modul)

Jeder Schritt ist an einem exakten Ankertext festgemacht und
idempotent: Ein bereits eingesetzter Schritt wird uebersprungen,
ein zweiter Lauf aendert 0 Zeichen. Fehlt ein Anker (anderer
Quellstand, z. B. nicht Basis 2071481 / Welle 8), bricht das
Skript laut ab (Exit 1), statt halb zu patchen. Die Datei wird
als Latin-1 gelesen/geschrieben und ihr CRLF/LF-Stil bleibt
1:1 erhalten.

Aufruf:
  python apply_ps2_gfx_heim_expansions_3d.py [--dry-run] [--apply]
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

INCLUDE_LINE = ('#include "gta_ps2_gfx_heim_expansions_3d.h" '
                '// GTA-GFX-HEIM-EXP3D HOOK: Sichtbare 3D-Heim-'
                'Ausbauten (Solardach/Sprachkurs/Garten/Wallbox, '
                '24 Boxen, Adapter unten)')
ANCHOR_INCLUDE = ('#include "gta_ps2_gfx_courtyard_props.h" '
                  '// GTA-GFX-COURTYARD-PROPS HOOK: LAB-Hof-Props '
                  '(Adapter unten)')
MARK_INCLUDE = '#include "gta_ps2_gfx_heim_expansions_3d.h"'

ANCHOR_FWD = ("static void cpBootHook();          "
              "// GTA-GFX-COURTYARD-PROPS HOOK: Hof-Props statisch "
              "vor Spieler-Block (Adapter unten)")
HE3D_FWD = ("static void he3dBootHook();        "
            "// GTA-GFX-HEIM-EXP3D HOOK: 24 Heim-Ausbau-Boxen "
            "beim Weltbau (Adapter unten)")
MARK_FWD = "static void he3dBootHook();"

ANCHOR_BOOT = ("    gpBootHook(); // GTA-GFX-PARTICLES HOOK: "
               "direkt nach nlBootHook -> dynamischer Bereich")
CALL_BOOT = ("\n    he3dBootHook(); // GTA-GFX-HEIM-EXP3D HOOK: "
             "direkt nach gpBootHook -> dynamischer Bereich")
MARK_BOOT = "    he3dBootHook(); // GTA-GFX-HEIM-EXP3D HOOK"

ANCHOR_BLOCK = "static void vlRenderTickHook() {"
MARK_BLOCK = "GTA-GFX-HEIM-EXP3D HOOK: Sichtbare 3D-Heim-Ausbaustufen (Adapter)"

ADAPTER_BLOCK = r"""// ---- GTA-GFX-HEIM-EXP3D HOOK: Sichtbare 3D-Heim-Ausbaustufen (Adapter) ----
// Die 4 gekauften Heim-Ausbaustufen aus gta_heim_expansion.h
// (heimExpMask Bits 0..3) werden als echte 3D-Geometrie auf dem
// LAB-Campus sichtbar: Solardach auf der LAB-Halle, offener
// Sprachkurs-Pavillon auf dem Ost-Hof, Hochbeete auf dem
// West-Hof und eine leuchtende Wallbox neben dem Bulli-
// Parkplatz. Genau 24 appendCpuBox (kein librw-Atomic, keine
// Textur), 0 Wandkollisionen (Dach, Hofraeume westlich/oestlich
// der Halle und 4,1 m westlich der Bulli-Mitte blockieren weder
// Tuer-Korridor noch Bulli-Spawn). Abgeschaltete Ausbauten
// parken auf z = -50 m; solange heimExpMask unveraendert
// bleibt, kostet der Tick exakt 0 Host-Aufrufe (Dirty-Maske im
// Modul).
// Boot-Reihenfolge: he3dBootHook laeuft beim Weltbau direkt
// nach gpBootHook, also nach dem Spieler-Block
// (playerCpuStart/playerCpuCount stehen bereits). Alle 24
// Boxen liegen damit im dynamischen Bereich (Index >=
// playerCpuStart + playerCpuCount) und werden vom Renderer
// jeden Frame frisch gezeichnet.
// Pool-Wache: ohne 28 freie Plaetze in cpuBoxes[3800] bleibt
// die Ausbau-Welt aus (kein Ueberlauf; appendCpuBox waecht mit).
// Tick: he3dRenderTickHook laeuft im Renderer direkt nach
// gpRenderTickHook (vor Box-Emit) und meldet heimExpMask an
// he3dTick; ein Bitwechsel baut den Ausbau im selben Frame auf.
static int he3dHostAddBox(void *ctx, float cx, float cy, float cz,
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
static int he3dHostUpdateBox(void *ctx, int idx,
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
static He3dState g_he3dState;
static He3dHost g_he3dHost;
static int g_he3dEnabled = 0;
static void he3dBootHook() {
    int before = numCpuBoxes;
    int dynStart = (playerCpuStart >= 0) ? playerCpuStart + playerCpuCount : 0;
    if (numCpuBoxes + 28 > 3800) {
        printf("heim expansions 3d AUS: cpuBoxes=%d + 28 > 3800\n",
               numCpuBoxes);
        fflush(stdout);
        return;
    }
    if (before < dynStart) {
        printf("heim expansions 3d AUS: start=%d < dyn_start=%d\n",
               before, dynStart);
        fflush(stdout);
        return;
    }
    g_he3dHost.addBox = he3dHostAddBox;
    g_he3dHost.updateBox = he3dHostUpdateBox;
    g_he3dHost.ctx = 0;
    if (he3dBuild(&g_he3dState, &g_he3dHost) != HE3D_BOX_COUNT) {
        printf("heim expansions 3d AUS: nur %d boxen gebaut\n",
               g_he3dState.builtBoxes);
        fflush(stdout);
        return;
    }
    g_he3dEnabled = 1;
    printf("heim expansions 3d ready boxes=%d cpu_boxes=%d dyn_start=%d first=%d\n",
           g_he3dState.builtBoxes, numCpuBoxes, dynStart, before);
    fflush(stdout);
}
static void he3dRenderTickHook() {
    if (!g_he3dEnabled) return;
    he3dTick(&g_he3dState, &g_he3dHost, heimExpMask); // GTA-GFX-HEIM-EXP3D HOOK: 0 Calls bei konstanter Maske
}
"""

ANCHOR_TICK = ("    gpRenderTickHook(); // GTA-GFX-PARTICLES HOOK: "
               "Bulli-Staub/Gluehwuermchen mit aktuellem glowAmt")
CALL_TICK = ("\n    he3dRenderTickHook(); // GTA-GFX-HEIM-EXP3D HOOK: "
             "Heim-Ausbaustufen mit heimExpMask (0 Calls steady)")
MARK_TICK = "he3dRenderTickHook(); // GTA-GFX-HEIM-EXP3D HOOK"


def patch_step(src, anchor, replacement, marker, label, report):
    """Einen Anker einmal ersetzen; schon gesetzte Schritte ueberspringen."""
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
        MARK_INCLUDE, "Include gfx_heim_expansions_3d.h", report)
    src = patch_step(
        src, ANCHOR_FWD, ANCHOR_FWD + "\n" + HE3D_FWD,
        MARK_FWD, "Vorwaertsdeklaration he3dBootHook", report)
    src = patch_step(
        src, ANCHOR_BLOCK, ADAPTER_BLOCK + "\n" + ANCHOR_BLOCK,
        MARK_BLOCK, "Adapter-Block (Host-Callbacks + he3dBootHook)", report)
    src = patch_step(
        src, ANCHOR_BOOT, ANCHOR_BOOT + CALL_BOOT,
        MARK_BOOT, "Boot-Aufruf nach gpBootHook", report)
    src = patch_step(
        src, ANCHOR_TICK, ANCHOR_TICK + CALL_TICK,
        MARK_TICK, "Render-Tick nach gpRenderTickHook", report)
    return src, report


def main(argv):
    parser = argparse.ArgumentParser(
        description="PS2-Grafik-Pfeiler-15-Verdrahtung fuer main_ps2.cpp")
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

    print("PS2-GFX-HEIM-EXP3D Patch "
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
