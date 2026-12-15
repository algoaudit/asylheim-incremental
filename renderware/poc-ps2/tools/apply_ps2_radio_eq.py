#!/usr/bin/env python3
"""Bulli-Radio-EQ-Banner in main_ps2.cpp verdrahten (PS2, C++98).

Verdrahtet das fertige Modul gta_radio_eq_banner.h (wt-85) anker-
basiert und 100 % idempotent in die Engine, ohne bestehende Hooks
zu aendern. Sechs Schritte, jeder mit eindeutigem Marker
"// GTA-RADIO-EQ HOOK" (jede eingefuegte Zeile traegt den Marker):

  1. #include "gta_radio_eq_banner.h" im oberen Header-Block direkt
     hinter gta_hud_street_life.h (nach gta_anim_radio.h).
  2. R1 im Bulli (updateBulliDriving): nach gaRadioCycle() folgt
     rebTrigger(gaMode) - das EQ-Banner zeigt den neuen Sender.
  3. Einsteigen (DREIECK am Bulli): drivingBulli wird true gesetzt;
     mit aktivem Radio (gaRadioMode > 0) startet rebTrigger das
     Banner. Der Anker ist der 3-Zeilen-Block drivingBulli=true /
     goCompleteStep(2) / sfxPlay(12); die Zeile wird dahinter
     eingefuegt, damit der Polish-Anker ONBOARD-BULLIENTER
     (wt-79/wt-86) zusammenhaengend bleibt (wt-96-Wechselwirkung).
     Aussteigen erledigt rebTick (Schritt 4): Faellt
     drivingBulli weg, beendet rebTick(dt, drivingBulli) das
     Banner sofort und sauber.
  4. Tick: rebTick(dt, drivingBulli) direkt hinter dem Aufruf von
     updateBulliDriving im Live-Pfad von updateGame. Hauptmenue,
     Pause/Weltkarte und Fail sind oben schon zurueckgekehrt; der
     Tick laeuft nur im Spiel. Weil er hinter updateBulliDriving
     steht, greift das Aussteigen noch im selben Bild.
  5. Host-Adapter rebQuadSink/rebTextSink vor drawHud:
     RebQuadFn -> emitScreenQuad (opak, wie der Karten-Grund;
     die Blende rechnet das Modul selbst gegen die Grundfarbe),
     RebTextFn -> drawUiText (linkbuendig, Laufweite kFontAdv).
  6. Draw: rebDraw(rebQuadSink, rebTextSink, q) in drawHud direkt
     vor der Roulette-Zeile, nur im Spiel-HUD:
       !photoMode   = !gpcPhotoActive(&g_gpc)   (Fotomodus)
       !pauseMenu   = !pauseOpen                (START-Pause)
       !worldMapOpen= !gtaMapIsOpen(&gtaMapState) (Weltkarte)
       !mainMenu    = gameState == GS_PLAY      (Hauptmenue/Fail aus)
     und nur ohne aktive Fanfare (!gmpFanfareActive(&g_polish)) und
     ohne sichtbaren Trophaeen-Toast (!trIsShowing(), Welle 6):
     Die Fanfare-Karte (150,64,340x48) ueberschneidet die EQ-Karte
     (180,100,280x36) um y=100..112, die Toast-Karte (180,54,280x42)
     liegt direkt darueber - Fanfare/Toast haben Vorrang, damit
     oben mittig niemals zwei Karten ueberlappen.

Jeder Schritt ist an einem exakten, einmalig vorkommenden Anker-
text festgemacht. Bereits eingesetzte Schritte werden uebersprungen
(zweiter Lauf = 0 Aenderungen). Fehlt ein Anker oder ist er nicht
eindeutig (anderer Quellstand, z. B. spaetere Welle), bricht das
Skript mit Exit 1 ab und schreibt nichts (kein Halb-Patch).
Datei wird als Latin-1-Bytes gelesen/geschrieben; die vorhandene
Zeilenendungs-Art (CRLF/LF) wird uebernommen, damit kein
vorhandenes Byte kippt.

Aufruf:
  python apply_ps2_radio_eq.py [--target PFAD] --dry-run
  python apply_ps2_radio_eq.py [--target PFAD] --apply
Ohne --apply ist --dry-run der sichere Vorbehalt (Exit 0).
--write wird als Alias fuer --apply akzeptiert (Stil der
Schwester-Skripte apply_ps2_hud_street.py / apply_ps2_weather_fx.py).
Standardziel ist ../main_ps2.cpp relativ zu diesem Skript.
"""
import argparse
import hashlib
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
DEFAULT_TARGET = HERE.parent / "main_ps2.cpp"

MARKER = "// GTA-RADIO-EQ HOOK"

# (Name, Probe, Anker, Einfuegezeilen, Lage "after"/"before")
STEPS = [
    ("1 Include gta_radio_eq_banner.h",
     '#include "gta_radio_eq_banner.h"',
     '#include "gta_hud_street_life.h" // GTA-HUD-STREET HOOK:'
     ' Strassenname + Bulli-Tacho (C++98, dateistatisch)',
     ['#include "gta_radio_eq_banner.h" ' + MARKER +
      ': Bulli-Radio-EQ-Banner (C++98, dateistatisch)'],
     "after"),
    ("2 R1-Senderwechsel rebTrigger",
     "rebTrigger(gaMode);",
     "            int gaMode = gaRadioCycle();",
     ["            rebTrigger(gaMode); " + MARKER +
      ": EQ-Banner zum Senderwechsel"],
     "after"),
    ("3 Einsteigen rebTrigger",
     "rebTrigger(gaRadioMode);",
     "            drivingBulli = true;\n"
     "            goCompleteStep(2); // GTA-ONBOARDING HOOK: Schritt 2 Bulli-Einstieg\n"
     "            sfxPlay(12);",
     ["            if (gaRadioMode > 0) rebTrigger(gaRadioMode); " +
      MARKER + ": Banner beim Einsteigen mit aktivem Radio (nach sfxPlay: Polish-Anker ONBOARD-BULLIENTER bleibt zusammenhaengend)"],
     "after"),
    ("4 rebTick im Live-Pfad",
     "rebTick(dt, drivingBulli)",
     "    if (drivingBulli) updateBulliDriving(dt, buttons, pressed,"
     " elapsed);",
     ["    rebTick(dt, drivingBulli); " + MARKER +
      ": !drivingBulli beendet das Banner sofort"],
     "after"),
    ("5 Host-Adapter rebQuadSink/rebTextSink",
     "static void rebQuadSink(void *ctx",
     "static void drawHud(qword_t **q) {",
     ["// Host-Adapter fuer rebDraw: Quad opak (Blende im Modul),"
      " Text linkbuendig. " + MARKER,
      "static void rebQuadSink(void *ctx, float x, float y, float w,"
      " float h, " + MARKER,
      "                        int r, int g, int b) { " + MARKER,
      "    emitScreenQuad((qword_t **)ctx, x, y, w, h, r, g, b); "
      + MARKER,
      "} " + MARKER,
      "static void rebTextSink(void *ctx, float x, float y,"
      " const char *text, " + MARKER,
      "                        int r, int g, int b, float scale) { "
      + MARKER,
      "    drawUiText((qword_t **)ctx, x, y, text, r, g, b, scale); "
      + MARKER,
      "} " + MARKER],
     "before"),
    ("6 rebDraw im HUD (Fanfare-/Toast-Vorrang)",
     "rebDraw(rebQuadSink, rebTextSink, q);",
     "    if (gameState == GS_PLAY && !pauseOpen && rouletteActive"
     " && !rouletteScuffleActive",
     ["    if (gameState == GS_PLAY && !pauseOpen"
      " && !gpcPhotoActive(&g_gpc) " + MARKER,
      "        && !gtaMapIsOpen(&gtaMapState)"
      " && !gmpFanfareActive(&g_polish) && !trIsShowing()) { " + MARKER,
      "        rebDraw(rebQuadSink, rebTextSink, q); " + MARKER +
      ": Fanfare/Toast haben Vorrang, nichts ueberlappt",
      "    } " + MARKER +
      ": nie im Foto-/Pause-/Karten-/Menue-HUD"],
     "before"),
]

# Schritte rueckwaerts in Dokumentreihenfolge anwenden, damit die
# Zeilennummern der frueheren Anker im Bericht stabil bleiben.
APPLY_ORDER = [5, 4, 2, 3, 1, 0]


class AnchorError(Exception):
    pass


def line_no(text, pos):
    return text.count("\n", 0, pos) + 1


def insert_after_line(text, anchor, block, eol):
    pos = text.index(anchor)
    nl = text.find("\n", pos)
    if nl < 0:
        return text + eol + block, line_no(text, pos)
    return text[:nl + 1] + block + eol + text[nl + 1:], line_no(text, pos)


def insert_before_line(text, anchor, block, eol):
    pos = text.index(anchor)
    start = text.rfind("\n", 0, pos)
    start = 0 if start < 0 else start + 1
    return text[:start] + block + eol + text[start:], line_no(text, pos)


def patch_text(text, eol):
    """Alle Schritte anwenden; (neuer_text, anzahl, bericht)."""
    entries = []
    changed = 0
    for idx in APPLY_ORDER:
        name, probe, anchor, lines, mode = STEPS[idx]
        if probe in text:
            entries.append((idx, "[SKIP] %s: bereits vorhanden"
                                   " (idempotent)" % name))
            continue
        count = text.count(anchor)
        if count != 1:
            raise AnchorError(
                "%s: Anker %d-mal gefunden (genau 1 noetig): %r"
                % (name, count, anchor[:80]))
        block = eol.join(lines)
        if mode == "after":
            text, ln = insert_after_line(text, anchor, block, eol)
        else:
            text, ln = insert_before_line(text, anchor, block, eol)
        changed += 1
        entries.append((idx, "[OK] %s an Zeile %d eingefuegt "
                             "(Anker: %s)" % (name, ln, mode)))
    entries.sort(key=lambda e: e[0])
    return text, [msg for _, msg in entries], changed


def main(argv=None):
    parser = argparse.ArgumentParser(
        description="Bulli-Radio-EQ-Banner in main_ps2.cpp "
                    "verdrahten (idempotent).")
    parser.add_argument("--target", default=str(DEFAULT_TARGET),
                        help="Ziel-cxx (Standard: ../main_ps2.cpp)")
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--dry-run", action="store_true",
                      help="nur berichten, nichts schreiben (Exit 0)")
    mode.add_argument("--apply", action="store_true",
                      help="Einfuegungen in die Zieldatei schreiben")
    mode.add_argument("--write", action="store_true",
                      help="Alias fuer --apply (Schwester-Skripte)")
    args = parser.parse_args(argv)
    apply = args.apply or args.write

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

    print("ZIEL %s" % target)
    for line in report:
        print(line)

    header = target.parent / "gta_radio_eq_banner.h"
    if not header.is_file():
        print("[WARN] %s fehlt neben dem Ziel; vor dem Bau "
              "gta_radio_eq_banner.h 1:1 nach poc-ps2/ kopieren."
              % header)

    out_raw = new_text.encode("latin-1")
    digest = hashlib.sha256(out_raw).hexdigest()
    if not apply:
        print("[DRY-RUN] %d Schritt(e) wuerde(n) geaendert; "
              "nichts geschrieben. sha256=%s" % (changed, digest))
        print("ERGEBNIS Aenderungen=%d geschrieben=0" % changed)
        return 0

    written = 0
    if changed:
        target.write_bytes(out_raw)
        written = 1
    print("[APPLY] sha256=%s" % digest)
    print("ERGEBNIS Aenderungen=%d geschrieben=%d" % (changed, written))
    return 0


if __name__ == "__main__":
    sys.exit(main())
