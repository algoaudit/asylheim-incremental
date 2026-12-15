#!/usr/bin/env python3
"""PS2-WEATHER-FX Patch fuer main_ps2.cpp (PS2-Fassung Asylheim).

Verdrahtet das Bildschirmraum-Modul gta_weather_fx.h (fahrtwindab-
haengige Regenstreifen + sanftes Wetterleuchten, hartes Budget:
hoechstens 25 Alpha-Quads je Bild, GS-Alpha <= 44, 0 Quads im
Innenraum) sauber in die Engine, ohne bestehende Hooks zu aendern:

  1. #include "gta_weather_fx.h" hinter gta_horizon_atmosphere.h
  2. Wetter-FX-Stand (GtaWeatherFxState gWfxState + wfxEnsureInit)
     hinter g_bulliFeel (vor updateGame/drawHud sichtbar)
  3. wfxTick(&gWfxState, dt, weatherState, fabsf(bulliSpeed),
     isIndoorOrPortal) je Spielbild im Live-Pfad von updateGame
     (Hauptmenue/Pause/Weltkarte sind oben schon zurueckgekehrt,
     also laeuft der Tick nur bei paused == 0)
  4. wfxQuadSink-Adapter (WfxQuadFn -> emitScreenQuadA) vor drawHud
  5. wfxDraw(&gWfxState, glowAmt, wfxQuadSink, q) im HUD/Screen-Pass
     (nur draussen: GS_PLAY, kein Pause/Weltkarte, kein Modal,
     portalInterior < 0, nicht in der Halle, Regenwetter; der
     Fotomodus kehrt oben schon zurueck und bleibt frei von Regen)

Jeder Schritt ist an einem exakten Ankertext festgemacht und
idempotent: Ein bereits eingesetzter Schritt wird uebersprungen
(zweiter Lauf = 0 Aenderungen). Fehlt ein Anker oder ist er nicht
eindeutig (anderer Quellstand), bricht das Skript laut ab, statt
halb zu patchen. Ohne --write (oder mit --dry-run) wird nur der
Bericht gedruckt und nichts geschrieben; --dry-run endet mit 0.
Die Datei wird als Latin-1-Bytes gelesen/geschrieben und die
vorhandene Zeilenendungs-Art (CRLF/LF) wird uebernommen, damit
kein vorhandenes Byte kippt.

Aufruf:
  python apply_ps2_weather_fx.py [--dry-run|--write] [--target PFAD]
Kein --write = Trockenlauf. Standardziel ist ../main_ps2.cpp
relativ zu diesem Skript.
"""
import argparse
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
DEFAULT_TARGET = HERE.parent / "main_ps2.cpp"

MARK_INCLUDE = '#include "gta_weather_fx.h"'
ANCHOR_INCLUDE = ('#include "gta_horizon_atmosphere.h" // WAVE2-HORIZON HOOK: '
                  '6-Stuetzstellen-Tageskurve, Nebel 140..450 m, 32 Himmelsbaender')
INSERT_INCLUDE = [
    '#include "gta_weather_fx.h" // PS2-WEATHER-FX HOOK: Fahrtwind-Regenstreifen + Wetterleuchten (max. 25 Quads, Alpha <= 44, nur draussen)',
]

MARK_STATE = 'static GtaWeatherFxState gWfxState;'
ANCHOR_STATE = 'static GtaBulliFeel::BulliFeelState g_bulliFeel;'
INSERT_STATE = [
    '// PS2-WEATHER-FX HOOK: Wetter-FX-Stand (Tick in updateGame, Draw in drawHud).',
    'static GtaWeatherFxState gWfxState;',
    'static void wfxEnsureInit() { if (!gWfxState.started) wfxInit(&gWfxState); }',
]

MARK_TICK = 'wfxTick(&gWfxState'
ANCHOR_TICK = '    gtaRoadsideCrossUpdate(gameClock); // GTA-ROADSIDE HOOK: Bahnuebergang-Blinken je Bild'
INSERT_TICK = [
    '    {   // PS2-WEATHER-FX HOOK: Fahrtwind-Regen + Wetterleuchten je Spielbild',
    '        // (nur Live-Pfad: Hauptmenue/Pause/Weltkarte sind oben zurueck).',
    '        int isIndoorOrPortal = (playerInHall() || portalInterior >= 0) ? 1 : 0;',
    '        wfxEnsureInit();',
    '        gWfxState.portalInterior = portalInterior;',
    '        wfxTick(&gWfxState, dt, weatherState, fabsf(bulliSpeed), isIndoorOrPortal);',
    '    }',
]

MARK_SINK = 'static void wfxQuadSink'
ANCHOR_SINK = 'static void drawHud(qword_t **q) {'
INSERT_SINK = [
    '// PS2-WEATHER-FX HOOK: Screen-Quad-Sink fuer wfxDraw (Alpha <= 44).',
    'static void wfxQuadSink(void *ctx, float x, float y, float w, float h,',
    '                        int r, int g, int b, int a) {',
    '    emitScreenQuadA((qword_t **)ctx, x, y, w, h, r, g, b, a);',
    '}',
]

MARK_DRAW = 'wfxDraw(&gWfxState'
ANCHOR_DRAW = '    char tbuf[72];'
INSERT_DRAW = [
    '    if (gameState == GS_PLAY && !pauseOpen && !msgModal',
    '        && portalInterior < 0 && !playerInHall() && weatherState == 2) {',
    '        // PS2-WEATHER-FX HOOK: nur draussen, nie Hauptmenue/Pause/',
    '        // Weltkarte/Innenraum (Fotomodus kehrt oben schon zurueck).',
    '        wfxEnsureInit();',
    '        gWfxState.portalInterior = portalInterior;',
    '        wfxDraw(&gWfxState, glowAmt, wfxQuadSink, q);',
    '    }',
]

# (Name, Marker, Anker, Einfuegezeilen, Lage: "after"/"before")
STEPS = [
    ("1 Include gta_weather_fx.h", MARK_INCLUDE, ANCHOR_INCLUDE, INSERT_INCLUDE, "after"),
    ("2 Zustand gWfxState", MARK_STATE, ANCHOR_STATE, INSERT_STATE, "after"),
    ("3 wfxTick je Spielbild", MARK_TICK, ANCHOR_TICK, INSERT_TICK, "after"),
    ("4 wfxQuadSink-Adapter", MARK_SINK, ANCHOR_SINK, INSERT_SINK, "before"),
    ("5 wfxDraw im HUD-Pass", MARK_DRAW, ANCHOR_DRAW, INSERT_DRAW, "before"),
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
        description="PS2-WEATHER-FX in main_ps2.cpp verdrahten (idempotent).")
    parser.add_argument("--dry-run", action="store_true",
                        help="nur berichten, nichts schreiben (Exit 0)")
    parser.add_argument("--write", action="store_true",
                        help="Aenderungen in die Zieldatei schreiben")
    parser.add_argument("--target", default=str(DEFAULT_TARGET),
                        help="Ziel-cxx (Standard: ../main_ps2.cpp)")
    args = parser.parse_args(argv)
    if args.dry_run and args.write:
        parser.error("--dry-run und --write schliessen sich aus")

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

    header = target.parent / "gta_weather_fx.h"
    if not header.is_file():
        print("[WARN] %s fehlt neben dem Ziel; vor dem Bau "
              "gta_weather_fx.h 1:1 nach poc-ps2/ kopieren." % header)

    if args.dry_run or not args.write:
        print("[DRY-RUN] %d Schritt(e) wuerde(n) geaendert; "
              "nichts geschrieben." % changed)
        return 0

    if changed:
        target.write_bytes(new_text.encode("latin-1"))
        print("[WRITE] %s: %d Schritt(e) geschrieben." % (target, changed))
    else:
        print("[WRITE] %s: 0 Aenderungen (bereits verdrahtet, "
              "idempotent)." % target)
    return 0


if __name__ == "__main__":
    sys.exit(main())
