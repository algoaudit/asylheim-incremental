#!/usr/bin/env python3
"""PS2-Grafik-Pfeiler 8: Himmels-Koerper-Verdrahtung fuer main_ps2.cpp.

Verbindet gta_ps2_gfx_sky_celestials.h (3-fach geschichteter
Sonnen-Gold-Halo am Tag, Silber-Mond-Halo + 14 funkelnde Sterne in
der Nacht, max. 20 Screen-Quads, 0 Weltboxen) mit der Engine, ohne
bestehende Hooks zu aendern:

  1. Include hinter gta_horizon_atmosphere.h (WAVE2-HORIZON)
  2. Adapter celQuadSinkFn direkt vor emitSky (gleiche Senke wie
     der GTA-SKY-FX-Layer: emitScreenQuadA, Alpha auf 128 geklemmt)
  3. Aufruf in emitSky direkt nach gtaSkyDraw(...): hinter den
     32 Himmelsbaendern und den bestehenden Sonnen-/Mondscheiben,
     vor der 3D-Szene. Blickrichtung aus viewFwd (Yaw per atan2,
     Pitch per asin wie beim Sky-FX-Layer), Innenraum aus
     playerInHall()/portalInterior, animTime = gameClock.

Jeder Schritt ist an einem exakten Ankertext festgemacht und
idempotent: Ein bereits eingesetzter Schritt wird uebersprungen,
ein zweiter Lauf aendert 0 Zeichen. Fehlt ein Anker (anderer
Quellstand), bricht das Skript laut ab (Exit 1), statt halb zu
patchen. Die Datei wird als Latin-1 gelesen/geschrieben und ihr
CRLF/LF-Stil bleibt 1:1 erhalten.

Aufruf:
  python apply_ps2_gfx_sky_celestials.py [--dry-run] [--apply]
                                         [--target PFAD]

Ohne --dry-run wird gepatcht; --dry-run schreibt nie.
Standardziel ist ../main_ps2.cpp relativ zu diesem Skript.
"""
import argparse
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
DEFAULT_TARGET = HERE.parent / "main_ps2.cpp"

MARKER = "// GTA-GFX-SKY-CELESTIALS HOOK"

INCLUDE_LINE = ('#include "gta_ps2_gfx_sky_celestials.h" '
                + MARKER + ": 3-fach Sonnen-Gold-Halo, Mond-Silber-Halo "
                "+ 14 funkelnde Nachtsterne (max. 20 Quads)")
ANCHOR_INCLUDE = ('#include "gta_horizon_atmosphere.h" // WAVE2-HORIZON HOOK: '
                  '6-Stuetzstellen-Tageskurve, Nebel 140..450 m, '
                  '32 Himmelsbaender')
MARK_INCLUDE = '#include "gta_ps2_gfx_sky_celestials.h"'

ANCHOR_EMITSKY = "static void emitSky(qword_t **pq) {"
ADAPTER_BLOCK = (
    "static void celQuadSinkFn(void *ctx, float x, float y, float w, float h,\n"
    "                          int r, int g, int b, int a) { " + MARKER
    + ": Senke fuer celDrawSky (wie GTA-SKY-FX, Alpha <= 128)\n"
    "    emitScreenQuadA((qword_t **)ctx, x, y, w, h, r, g, b,\n"
    "                    a < 0 ? 0 : (a > 128 ? 128 : a));\n"
    "}\n")
MARK_ADAPTER = "static void celQuadSinkFn(void *ctx"

ANCHOR_CALL = ("            gtaSkyDraw(&fxOut, &fxIn, viewEye, gtaFwd, "
               "gtaRight, gtaUp, gameClock);")
CALL_TEXT = ("\n            celDrawSky(dayClock,"
             "\n                       atan2f(viewFwd[1], viewFwd[0]),"
             "\n                       asinf(gtaPitch),"
             "\n                       weatherState,"
             "\n                       (playerInHall() || portalInterior >= 0) ? 1 : 0,"
             "\n                       gameClock, celQuadSinkFn, (void *)pq); "
             + MARKER + ": Sonnen-/Mond-Glanz hinter 32 Baendern + Scheiben, "
             "vor der 3D-Szene (max. 20 Quads)")
# Der Marker steht am Ende des Aufrufs; als Idempotenz-Marke dient der
# Aufruf selbst (kommt im Basisstand kein einziges Mal vor).
MARK_CALL = "celDrawSky(dayClock,"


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
        MARK_INCLUDE, "Include gta_ps2_gfx_sky_celestials.h", report)
    src = patch_step(
        src, ANCHOR_EMITSKY, ADAPTER_BLOCK + ANCHOR_EMITSKY,
        MARK_ADAPTER, "Adapter celQuadSinkFn vor emitSky", report)
    src = patch_step(
        src, ANCHOR_CALL, ANCHOR_CALL + CALL_TEXT,
        MARK_CALL, "Aufruf celDrawSky nach gtaSkyDraw", report)
    return src, report


def main(argv):
    parser = argparse.ArgumentParser(
        description="PS2-Pfeiler-8-Himmels-Verdrahtung fuer main_ps2.cpp")
    parser.add_argument("--dry-run", action="store_true",
                        help="nur berichten, nichts schreiben (Exit 0)")
    parser.add_argument("--apply", action="store_true",
                        help="explizit schreiben (Standard ohne --dry-run)")
    parser.add_argument("--write", action="store_true",
                        help="Alias zu --apply")
    parser.add_argument("--target", default=None,
                        help="Zieldatei (Standard: ../main_ps2.cpp)")
    args = parser.parse_args(argv)
    write_mode = not args.dry_run  # --apply/--write bestaetigen nur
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

    print("PS2-GFX-SKY-CELESTIALS Patch " + ("WRITE" if write_mode else "DRY-RUN"))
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
    print("Marker: " + MARKER)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
