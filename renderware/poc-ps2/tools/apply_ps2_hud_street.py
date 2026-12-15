#!/usr/bin/env python3
"""GTA-Strassennamen- & Bulli-Tacho-HUD in main_ps2.cpp verdrahten.

Ankergestuetzte, idempotente 3-fach-Einfuegung fuer
gta_hud_street_life.h (wt-72, dateistatischer Zustand):

  1. #include "gta_hud_street_life.h" direkt hinter
     #include "hesepe_real_data.h" (WT-86-Anpassung gegenueber wt-78:
     gta_radar_hud.h steht erst weit unten und wuerde hslTick in
     updateGame undeklariert lassen; der Header inkludiert
     hesepe_real_data.h selbst, Guard macht es sicher).
  2. hslTick(dt, drivingBulli ? bulliX : playerX,
            drivingBulli ? bulliY : playerY, portalInterior)
     direkt nach gtaHudUpdate(...) - Tick laeuft nur in GS_PLAY
     ohne Pause (die Stelle steht hinter dem Pause-Ruecksprung).
     Der Header kennt kein &gHslState: der Zustand ist dateistatisch
     (hslInit/hslCurStreet/hslChangeT), Signatur hslTick(dt,x,y,portal).
  3. hslDrawHud(...) in drawHud direkt nach livingWorldHudHook(q),
     nur im aktiven Spiel-HUD: gameState == GS_PLAY && !pauseOpen
     (Hauptmenue kehrt oben in drawHud zurueck, Weltkarte existiert
     nur unter pauseOpen) && !gpcPhotoActive(&g_gpc) (Fotomodus
     kehrt ebenfalls frueher zurueck, Guard ist doppelt sicher)
     && !gtaMapIsOpen(&gtaMapState). Gezeichnet wird ueber die
     vorhandenen Host-Callbacks gtaMapHookRectA (emitScreenQuadA) und
     gtaMapHookText (drawUiText, linksbuendig wie HslTextFn fordert;
     lwHudText waere rechtsbuendig und falsch). Gang kommt aus dem
     Host-Virtual-Gang g_bulliFeel.gear (gleiche Baender wie
     hslGearUpdate), Tempo aus bulliSpeed (m/s).

Verwendung:
  python apply_ps2_hud_street.py [--target PFAD] --dry-run
  python apply_ps2_hud_street.py [--target PFAD] --write
Ohne --write/--dry-run ist --dry-run der sichere Vorbehalt.
Idempotent: bereits vorhandene Einfuegungen werden uebersprungen,
ein zweiter Lauf meldet Aenderungen=0 und schreibt nichts Neues.
Fehlt ein Anker (und die Einfuegung fehlt auch), bricht das Skript
mit Exit 1 ab und schreibt nichts.
"""
import argparse
import hashlib
import sys
from pathlib import Path

MARKER = "GTA-HUD-STREET HOOK"

INCLUDE_ANCHOR = ('#include "hesepe_real_data.h" // HESEPE-1TO1 HOOK: '
                  '1600-m-Tabellen Bramsche-Hesepe (BT-33)')
TICK_ANCHOR = "gtaHudUpdate(dt, geld, ruf);"
DRAW_ANCHOR = "livingWorldHudHook(q);"

INSERT_INCLUDE = ('#include "gta_hud_street_life.h" // ' + MARKER +
                  ": Strassenname + Bulli-Tacho (C++98, dateistatisch)")
INSERT_TICK = ("    hslTick(dt, drivingBulli ? bulliX : playerX,"
               " drivingBulli ? bulliY : playerY, portalInterior); // " +
               MARKER)
INSERT_DRAW_BLOCK = (
    "    if (gameState == GS_PLAY && !pauseOpen"
    " && !gpcPhotoActive(&g_gpc) && !gtaMapIsOpen(&gtaMapState)) {",
    "        HslDraw hslDraw;",
    "        hslDraw.ctx = q;",
    "        hslDraw.quad = gtaMapHookRectA;",
    "        hslDraw.text = gtaMapHookText;",
    "        hslDrawHud(&hslDraw, drivingBulli ? 1 : 0, bulliSpeed,"
    " g_bulliFeel.gear);",
    "    } // " + MARKER + ": Strasse + Bulli-Tacho nur im Spiel-HUD",
)

DONE_INCLUDE = '#include "gta_hud_street_life.h"'
DONE_TICK = "hslTick(dt, drivingBulli ? bulliX : playerX"
DONE_DRAW = "hslDrawHud(&hslDraw"


def line_no(text, pos):
    return text.count("\n", 0, pos) + 1


def insert_after_line(text, anchor, new_lines, eol):
    """Neue Zeilen direkt hinter der Zeile mit Anker einfuegen."""
    pos = text.index(anchor)
    nl = text.find("\n", pos)
    block = "".join(line + eol for line in new_lines)
    if nl < 0:
        return text + eol + block, line_no(text, pos)
    return text[:nl + 1] + block + text[nl + 1:], line_no(text, pos)


def patch_text(text, eol):
    """Gibt (neuer_text, anzahl_einfuegungen, fehlerliste) zurueck.

    Reihenfolge: draw und tick vor include einfuegen, damit die
    Zeilennummern der frueheren Anker im Bericht stabil bleiben.
    Jede Einfuegung wird einzeln auf Idempotenz geprueft.
    """
    errors = []
    changes = 0
    report = []

    def once(label, anchor, done_probe, new_lines):
        nonlocal text, changes
        if done_probe in text:
            report.append("ANKER %s BEREITS VORHANDEN" % label)
            return
        count = text.count(anchor)
        if count != 1:
            errors.append("%s: Anker %d-mal gefunden (1 erwartet): %r"
                          % (label, count, anchor))
            return
        text, ln = insert_after_line(text, anchor, new_lines, eol)
        changes += 1
        report.append("ANKER %s OK (Zeile %d)" % (label, ln))

    # WT-86: Include muss direkt hinter hesepe_real_data.h stehen,
    # damit hslTick in updateGame bereits deklariert ist; once()
    # prueft den Anker auf genau 1 Treffer.
    if text.find(INCLUDE_ANCHOR) < 0 and DONE_INCLUDE not in text:
        errors.append("include: hesepe_real_data.h-Anker fehlt: %r"
                      % INCLUDE_ANCHOR)
    once("draw", DRAW_ANCHOR, DONE_DRAW, list(INSERT_DRAW_BLOCK))
    once("tick", TICK_ANCHOR, DONE_TICK, [INSERT_TICK])
    once("include", INCLUDE_ANCHOR, DONE_INCLUDE, [INSERT_INCLUDE])
    return text, changes, errors, report


def main(argv=None):
    parser = argparse.ArgumentParser(
        description="GTA-HUD-Street in main_ps2.cpp verdrahten")
    parser.add_argument("--target", default=None,
                        help="main_ps2.cpp (Standard: poc-ps2/main_ps2.cpp)")
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--dry-run", action="store_true",
                      help="nur Bericht, nichts schreiben (Standard)")
    mode.add_argument("--write", action="store_true",
                      help="Einfuegungen in die Zieldatei schreiben")
    args = parser.parse_args(argv)

    if args.target:
        target = Path(args.target)
    else:
        target = (Path(__file__).resolve().parent.parent
                  / "main_ps2.cpp")
    if not target.is_file():
        print("FEHLER Zieldatei fehlt: %s" % target)
        return 1

    raw = target.read_bytes()
    # surrogateescape: fremde Bytes (Alt-Kommentare) bleiben 1:1 erhalten.
    text = raw.decode("utf-8", errors="surrogateescape")
    eol = "\r\n" if b"\r\n" in raw else "\n"
    new_text, changes, errors, report = patch_text(text, eol)

    print("ZIEL %s" % target)
    for line in report:
        print(line)
    if errors:
        for err in errors:
            print("FEHLER %s" % err)
        print("ERGEBNIS Aenderungen=0 geschrieben=0")
        return 1

    out_raw = new_text.encode("utf-8", errors="surrogateescape")
    digest = hashlib.sha256(out_raw).hexdigest()
    written = 0
    if args.write and changes > 0:
        target.write_bytes(out_raw)
        written = 1
    elif args.write and changes == 0:
        written = 0
    label = "SCHREIBEN" if args.write else "DRY-RUN"
    print("%s Aenderungen=%d sha256=%s" % (label, changes, digest))
    print("ERGEBNIS Aenderungen=%d geschrieben=%d" % (changes, written))
    return 0


if __name__ == "__main__":
    sys.exit(main())

