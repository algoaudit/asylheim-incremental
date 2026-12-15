#!/usr/bin/env python3
"""PS2-GFX-FOLIAGE-FENCES-Verdrahtung fuer main_ps2.cpp (Pfeiler 10).

Verbindet gta_ps2_gfx_foliage_fences.h (8 dreiteilige Allee-
Laubbaeume = 24 Boxen, 12 Wallhecken, 24 Holz-Weidezaun-
Elemente; zusammen exakt 60 Boxen, Decke 64, 0 Wandkollisio-
nen, 0 Kosten je Bild) mit der Engine, ohne bestehende Hooks
zu aendern:

  1. #include "gta_ps2_gfx_foliage_fences.h" hinter der
     Nachtlaternen-Einbindung (Welle 5)
  2. Adapter-Block vor hesepe1to1BuildAll():
     gfxFolHostAddBox -> appendCpuBox mit gedrehten Achsen
     (kein librw-Atomic, Muster 0, glow 0, Textur je Flaeche),
     Pool-Wache fuer cpuBoxes[3800] und gfxFolBootHook()
  3. gfxFolBootHook() direkt nach hesepe1to1BuildAll() beim
     Weltbau, also VOR dem Spieler-Block (playerCpuStart wird
     erst spaeter gesetzt): alle 60 Boxen liegen im statischen
     Bereich und werden vom 450-m-Far-Render-Raster
     (gta_far_render.h) automatisch miterfasst.

Jeder Schritt ist an einem exakten Ankertext festgemacht und
idempotent: Ein bereits eingesetzter Schritt wird uebersprungen
(zweiter Lauf = 0 Aenderungen). Fehlt ein Anker oder ist er
nicht eindeutig (anderer Quellstand, z. B. Welle 7), bricht das
Skript laut ab (Exit 1), statt halb zu patchen. Die Datei wird
als Latin-1-Bytes gelesen/geschrieben und die vorhandene
Zeilenendungs-Art (CRLF/LF) wird uebernommen, damit kein
vorhandenes Byte kippt.

Aufruf:
  python apply_ps2_gfx_foliage_fences.py [--dry-run|--apply] [--target PFAD]

Ohne --apply (oder mit --dry-run) wird nur der Bericht
gedruckt und nichts geschrieben; --dry-run endet mit 0.
Standardziel ist ../main_ps2.cpp relativ zu diesem Skript.
"""
import argparse
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
DEFAULT_TARGET = HERE.parent / "main_ps2.cpp"

MARKER = "// GTA-GFX-FOLIAGE-FENCES HOOK"

ANCHOR_INCLUDE = ('#include "gta_hesepe_night_lamps.h" // WAVE5-NL HOOK: '
                  '28 Abend-/Nacht-Laternen (Adapter unten)')
INSERT_INCLUDE = ('#include "gta_ps2_gfx_foliage_fences.h" '
                  '// GTA-GFX-FOLIAGE-FENCES HOOK: Pfeiler 10 '
                  'Allee-Baeume/Wallhecken/Weidezaeune (60 Boxen, '
                  'Adapter unten)')
MARK_INCLUDE = '#include "gta_ps2_gfx_foliage_fences.h"'

ANCHOR_ADAPTER = "static void hesepe1to1BuildAll(void) {"
MARK_ADAPTER = "static void gfxFolBootHook()"

ADAPTER_BLOCK = r"""// ---- GTA-GFX-FOLIAGE-FENCES HOOK: Pfeiler 10 (Adapter) ----
// 8 dreiteilige Allee-Baeume, 12 Wallhecken und 24 Holz-
// Weidezaun-Elemente aus gta_ps2_gfx_foliage_fences.h: je
// Tabelleneintrag genau eine appendCpuBox mit yaw-gedrehten
// Achsen (kein librw-Atomic), Muster 0, glow 0, Textur je
// Flaeche aus der Tabelle (TEX_WOOD/TEX_HEDGE), 0 Wandkolli-
// sionen. Boot-Reihenfolge: gfxFolBootHook laeuft beim
// Weltbau direkt nach hesepe1to1BuildAll(), also vor dem
// Spieler-Block; alle 60 Boxen liegen unter playerCpuStart
// im statischen Bereich und damit im 450-m-Far-Render-
// Raster. Pool-Wache: ohne 60 freie Plaetze in cpuBoxes[3800]
// bleibt die Bepflanzung aus (kein Ueberlauf; appendCpuBox
// waecht mit). Nach dem Bau kostet die Bepflanzung 0 je Bild.
static int gfxFolHostAddBox(void *ctx, float cx, float cy, float cz,
                            float hx, float hy, float hz, float yawRad,
                            int r, int g, int b, int texTop, int texSide) {
    float cen[3];
    float ax0[3];
    float ax1[3];
    float ax2[3] = {0.0f, 0.0f, 1.0f};
    float cyaw = cosf(yawRad);
    float syaw = sinf(yawRad);
    int ci;
    (void)ctx;
    cen[0] = cx; cen[1] = cy; cen[2] = cz;
    ax0[0] = cyaw; ax0[1] = syaw; ax0[2] = 0.0f;
    ax1[0] = -syaw; ax1[1] = cyaw; ax1[2] = 0.0f;
    ci = appendCpuBox(cen, ax0, ax1, ax2, hx, hy, hz, 0.0f,
                      makeColor(r, g, b));
    if (ci < 0) return -1;
    cpuBoxes[ci].texTop = texTop;
    cpuBoxes[ci].texSide = texSide;
    return ci;
}
static GfxFolState g_gfxFolState;
static GfxFolHost g_gfxFolHost;
static int g_gfxFolEnabled = 0;
static void gfxFolBootHook() {
    int before = numCpuBoxes;
    int built;
    if (numCpuBoxes + FFX_BOX_COUNT > 3800) {
        printf("ps2 gfx foliage fences AUS: cpuBoxes=%d + %d > 3800\n",
               numCpuBoxes, FFX_BOX_COUNT);
        fflush(stdout);
        return;
    }
    g_gfxFolHost.addBox = gfxFolHostAddBox;
    g_gfxFolHost.ctx = 0;
    built = gfxFolBuild(&g_gfxFolState, &g_gfxFolHost);
    if (built != FFX_BOX_COUNT) {
        printf("ps2 gfx foliage fences AUS: nur %d boxen gebaut\n",
               g_gfxFolState.builtBoxes);
        fflush(stdout);
        return;
    }
    g_gfxFolEnabled = 1;
    printf("ps2 gfx foliage fences ready boxes=%d cpu_boxes=%d first=%d\n",
           g_gfxFolState.builtBoxes, numCpuBoxes, before);
    fflush(stdout);
}
"""

ANCHOR_CALL = "    hesepe1to1BuildAll();"
INSERT_CALL = ("    gfxFolBootHook(); // GTA-GFX-FOLIAGE-FENCES HOOK: "
               "Pfeiler 10 vor Spieler-Block (Far-Render-Raster)")
MARK_CALL = "gfxFolBootHook(); // GTA-GFX-FOLIAGE-FENCES HOOK"

# (Name, Marker, Anker, Einfuegeblock, Lage: "after"/"before")
STEPS = [
    ("1 Include gta_ps2_gfx_foliage_fences.h", MARK_INCLUDE,
     ANCHOR_INCLUDE, INSERT_INCLUDE, "after"),
    ("2 Adapter-Block + gfxFolBootHook", MARK_ADAPTER,
     ANCHOR_ADAPTER, ADAPTER_BLOCK.rstrip("\n"), "before"),
    ("3 Boot-Aufruf nach hesepe1to1BuildAll", MARK_CALL,
     ANCHOR_CALL, INSERT_CALL, "after"),
]


class AnchorError(Exception):
    pass


def patch_text(text):
    """Wendet alle Schritte an; gibt (neuer Text, Bericht, Aenderungen)."""
    report = []
    changed = 0
    for name, marker, anchor, block, mode in STEPS:
        if marker in text:
            report.append("[SKIP] %s: bereits vorhanden (idempotent)" % name)
            continue
        count = text.count(anchor)
        if count != 1:
            raise AnchorError(
                "%s: Anker %d-mal gefunden (genau 1 noetig): %r"
                % (name, count, anchor[:80]))
        if mode == "after":
            text = text.replace(anchor, anchor + "\n" + block, 1)
        else:
            text = text.replace(anchor, block + "\n" + anchor, 1)
        changed += 1
        report.append("[OK] %s: eingefuegt" % name)
    return text, report, changed


def main(argv=None):
    parser = argparse.ArgumentParser(
        description="PS2-GFX-FOLIAGE-FENCES in main_ps2.cpp verdrahten "
                    "(idempotent).")
    parser.add_argument("--dry-run", action="store_true",
                        help="nur berichten, nichts schreiben (Exit 0)")
    parser.add_argument("--apply", "--write", dest="write",
                        action="store_true",
                        help="Aenderungen in die Zieldatei schreiben")
    parser.add_argument("--target", default=str(DEFAULT_TARGET),
                        help="Ziel-cxx (Standard: ../main_ps2.cpp)")
    args = parser.parse_args(argv)
    if args.dry_run and args.write:
        parser.error("--dry-run und --apply schliessen sich aus")

    target = Path(args.target)
    if not target.is_file():
        print("[FEHLER] Zieldatei fehlt: %s" % target)
        return 1

    raw = target.read_bytes()
    crlf = b"\r\n" in raw
    text = raw.decode("latin-1").replace("\r\n", "\n")
    try:
        new_text, report, changed = patch_text(text)
    except AnchorError as exc:
        print("[FEHLER] %s" % exc)
        print("[ABBRUCH] Nichts geschrieben (kein Halb-Patch).")
        return 1

    for line in report:
        print(line)

    header = target.parent / "gta_ps2_gfx_foliage_fences.h"
    if not header.is_file():
        print("[WARN] %s fehlt neben dem Ziel; vor dem Bau "
              "gta_ps2_gfx_foliage_fences.h 1:1 nach poc-ps2/ "
              "kopieren." % header)

    if args.dry_run or not args.write:
        print("[DRY-RUN] %d Schritt(e) wuerde(n) geaendert; "
              "nichts geschrieben." % changed)
        return 0

    if changed:
        out = new_text.replace("\n", "\r\n") if crlf else new_text
        target.write_bytes(out.encode("latin-1"))
        print("[WRITE] %s: %d Schritt(e) geschrieben." % (target, changed))
    else:
        print("[WRITE] %s: 0 Aenderungen (bereits verdrahtet, "
              "idempotent)." % target)
    return 0


if __name__ == "__main__":
    sys.exit(main())
