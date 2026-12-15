#!/usr/bin/env python3
"""PS2-GFX-HALL-INTERIOR Verdrahtung fuer main_ps2.cpp (idempotent).

Verdrahtet gta_ps2_gfx_hall_interior.h (Pfeiler 11: 46 Boxen,
0 wallCols) in die Engine, ohne bestehende Hooks zu aendern:

  1. #include "gta_ps2_gfx_hall_interior.h" hinter der Einbindung von
     gta_roadside_details.h (dort sind makeColor/addBox/addGlowBox,
     cpuBoxes, numCpuBoxes und lastCpuBoxIdx schon definiert).
  2. Aufruf gtaGfxHallInteriorBuild() in buildRoom() direkt hinter
     gtaPortalDecorBuild() und damit vor dem Spieler-Block
     (buildingPlayer). Die Boxen laufen ueber addBox/addGlowBox in
     appendCpuBox und landen automatisch im gta_far_render-Grid.

Jeder Schritt ist an einem exakten Ankertext festgemacht und
idempotent: Ein bereits eingesetzter Schritt wird uebersprungen
(zweiter Lauf = 0 Aenderungen). Fehlt ein Anker oder ist er nicht
eindeutig (anderer Quellstand, z. B. eine neuere Welle), bricht das
Skript laut ab, statt halb zu patchen. Ohne --apply wird nur der
Bericht gedruckt und nichts geschrieben; --dry-run endet mit 0.

Die Datei wird als Latin-1-Bytes gelesen/geschrieben und die
vorhandene Zeilenendungs-Art (CRLF/LF) wird uebernommen, damit
kein vorhandenes Byte kippt.

Aufruf:
  python apply_ps2_gfx_hall_interior.py [--dry-run|--apply] [--target PFAD]
Kein --apply = Trockenlauf. --write ist ein Alias fuer --apply.
Standardziel ist ../main_ps2.cpp relativ zu diesem Skript.
"""
import argparse
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
DEFAULT_TARGET = HERE.parent / "main_ps2.cpp"

MARK_INCLUDE = '#include "gta_ps2_gfx_hall_interior.h"'
ANCHOR_INCLUDE = ('#include "gta_roadside_details.h" // GTA-ROADSIDE HOOK: '
                  'Ortsschilder/Wolken/Bahnuebergang (braucht '
                  'makeColor/addBoxPTex oben)')
INSERT_INCLUDE = [
    '#include "gta_ps2_gfx_hall_interior.h" // GTA-GFX-HALL-INTERIOR HOOK: '
    'LAB-Hallen-Innenraum (Deckenleuchten, Bodenlaeufer, Aushaenge & '
    'Eckpflanzen, 46 Boxen, 0 wallCols; tools/'
    'apply_ps2_gfx_hall_interior.py)',
]

MARK_CALL = 'gtaGfxHallInteriorBuild();'
ANCHOR_CALL = ('    gtaPortalDecorBuild(); // GTA-PORTAL-DECOR HOOK: '
               'Innen-Dekor der 5 Portal-Raeume')
INSERT_CALL = [
    '    gtaGfxHallInteriorBuild(); // GTA-GFX-HALL-INTERIOR HOOK: '
    'LAB-Hallen-Innenraum vor dem Spieler-Block (46 Boxen, 0 wallCols)',
]

# (Name, Marker, Anker, Einfuegezeilen, Lage: "after"/"before")
STEPS = [
    ("1 Include gta_ps2_gfx_hall_interior.h", MARK_INCLUDE,
     ANCHOR_INCLUDE, INSERT_INCLUDE, "after"),
    ("2 Aufruf gtaGfxHallInteriorBuild() in buildRoom()", MARK_CALL,
     ANCHOR_CALL, INSERT_CALL, "after"),
]


class AnchorError(Exception):
    pass


def patch_text(text, eol):
    """Wendet alle Schritte an; gibt (neuer Text, Bericht, Aenderungen)."""
    report = []
    changed = 0
    for name, marker, anchor, lines, mode in STEPS:
        if marker in text:
            report.append("[SKIP] %s: bereits vorhanden (idempotent)" % name)
            continue
        count = text.count(anchor)
        if count != 1:
            raise AnchorError(
                "%s: Anker %d-mal gefunden (genau 1 noetig): %r"
                % (name, count, anchor[:80]))
        block = eol.join(lines)
        if mode == "after":
            text = text.replace(anchor, anchor + eol + block, 1)
        else:
            text = text.replace(anchor, block + eol + anchor, 1)
        changed += 1
        report.append("[OK] %s: eingefuegt" % name)
    return text, report, changed


def main(argv=None):
    parser = argparse.ArgumentParser(
        description="PS2-GFX-HALL-INTERIOR in main_ps2.cpp verdrahten "
                    "(idempotent).")
    parser.add_argument("--dry-run", action="store_true",
                        help="nur berichten, nichts schreiben (Exit 0)")
    parser.add_argument("--apply", "--write", action="store_true",
                        dest="apply",
                        help="Aenderungen in die Zieldatei schreiben")
    parser.add_argument("--target", default=str(DEFAULT_TARGET),
                        help="Ziel-cxx (Standard: ../main_ps2.cpp)")
    args = parser.parse_args(argv)
    if args.dry_run and args.apply:
        parser.error("--dry-run und --apply schliessen sich aus")

    target = Path(args.target)
    if not target.is_file():
        print("[FEHLER] Zieldatei fehlt: %s" % target)
        return 1

    text = target.read_bytes().decode("latin-1")
    eol = "\r\n" if "\r\n" in text else "\n"
    try:
        new_text, report, changed = patch_text(text, eol)
    except AnchorError as exc:
        print("[FEHLER] %s" % exc)
        print("[ABBRUCH] Nichts geschrieben (kein Halb-Patch).")
        return 1

    for line in report:
        print(line)

    header = target.parent / "gta_ps2_gfx_hall_interior.h"
    if not header.is_file():
        print("[WARN] %s fehlt neben dem Ziel; vor dem Bau "
              "gta_ps2_gfx_hall_interior.h nach poc-ps2/ kopieren."
              % header)

    if args.dry_run or not args.apply:
        print("[DRY-RUN] %d Schritt(e) wuerde(n) geaendert; "
              "nichts geschrieben." % changed)
        return 0

    if changed:
        target.write_bytes(new_text.encode("latin-1"))
        print("[APPLY] %s: %d Schritt(e) geschrieben." % (target, changed))
    else:
        print("[APPLY] %s: 0 Aenderungen (bereits verdrahtet, "
              "idempotent)." % target)
    return 0


if __name__ == "__main__":
    sys.exit(main())
