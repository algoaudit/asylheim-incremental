#!/usr/bin/env python3
"""PS2-Fotomodus-Politur in main_ps2.cpp verdrahten (C++98).

Verdrahtet das fertige Modul gta_ps2_photo_polish.h anker-basiert
und 100 % idempotent in die Engine, ohne bestehende Hooks zu
aendern. Vier Schritte, jeder mit eindeutigem Marker
"// GTA-PHOTO-POLISH HOOK" (jede eingefuegte Zeile traegt ihn):

  1. #include "gta_ps2_photo_polish.h" im oberen Header-Block
     direkt hinter der gpcEnsureInit-Zeile (nach
     gta_photo_cheats.h, dessen R3-Fotomodus die Politur nutzt).
  2. Eingabe in updateGame direkt vor gpcFeedPressed: der
     R3-Umschalter oben bleibt unveraendert; ein Vorher/Nachher-
     Vergleich des Fotomodus loest ppOnEnter (echte Zeit/Wetter
     sichern, Rahmen REIN + Licht LIVE als Start) beim Oeffnen
     und ppOnExit (exakt gesichertes Paar zurueck) beim Schliessen
     aus. Im Fotomodus wendet ppStepInput je Bild die Licht-
     vorschau (VIERECK = Rahmen 0/1/2, L1/R1 = Licht 0..4) auf
     dayClock/weatherState an; prevDayClock wird mitgezogen, damit
     die Vorschau keinen Tageswechsel-Fehlalarm ausloest. Die drei
     Vorschau-Tasten werden aus der Cheat-Maske entfernt (sie
     gehoeren im Fotomodus der Vorschau, nicht den Kombos). Ein
     Log-Zeile + Bedienungsklick meldet Rahmen-/Lichtwechsel,
     weil die Vorschau bewusst HUD-frei bleibt.
  3. Host-Adapter ppQuadSink/ppTextSink vor drawHud:
     PpQuadFn -> emitScreenQuadA, PpTextFn -> drawUiText.
  4. Draw im Fotomodus-Block von drawHud vor der Modus-Notice:
     ppDraw mit Strasse (hslCurrentStreet) und dayClock (steht in
     der Vorschau auf der Preset-Zeit). Rahmen-Modus 0 (REIN,
     Start beim Oeffnen) zeichnet 0 Quads - das bisherige
     HUD-freie Verhalten bleibt byte-genau erhalten; die Notice
     liegt danach obenauf und bleibt lesbar.

Jeder Schritt ist an einem exakten, einmalig vorkommenden Anker-
text festgemacht. Bereits eingesetzte Schritte werden uebersprungen
(zweiter Lauf = 0 Aenderungen). Fehlt ein Anker oder ist er nicht
eindeutig (anderer Quellstand), bricht das Skript mit Exit 1 ab
und schreibt nichts (kein Halb-Patch).
Datei wird als Latin-1-Bytes gelesen/geschrieben; die vorhandene
Zeilenendungs-Art (CRLF/LF) wird uebernommen, damit kein
vorhandenes Byte kippt.

Aufruf:
  python apply_ps2_photo_polish.py [--target PFAD] --dry-run
  python apply_ps2_photo_polish.py [--target PFAD] --apply
Ohne --apply ist --dry-run der sichere Vorbehalt (Exit 0).
--write wird als Alias fuer --apply akzeptiert (Stil der
Schwester-Skripte). Standardziel ist ../main_ps2.cpp relativ zu
diesem Skript.
"""
import argparse
import hashlib
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
DEFAULT_TARGET = HERE.parent / "main_ps2.cpp"

MARKER = "// GTA-PHOTO-POLISH HOOK"

# (Name, Probe, Anker, Einfuegezeilen, Lage "after"/"before")
STEPS = [
    ("1 Include gta_ps2_photo_polish.h",
     '#include "gta_ps2_photo_polish.h"',
     "static void gpcEnsureInit() { if (!g_gpcReady) {"
     " gpcInit(&g_gpc); g_gpcReady = true; } }",
     ['#include "gta_ps2_photo_polish.h" ' + MARKER +
      ": Postkarten-/Sucher-Rahmen + Live-Lichtvorschau (nur Fotomodus)"],
     "after"),
    ("2 Eingabe: Enter/Step/Exit + Cheat-Masken-Schutz",
     "ppOnEnter(dayClock, weatherState);",
     "        int gpcCheat = gpcFeedPressed(&g_gpc, gpcMask);",
     ["        { " + MARKER +
      ": Fotomodus-Politur (Eintritt, Vorschau, Austritt)",
      "            static bool ppWasPhoto = false; " + MARKER +
      ": Fotomodus-Stand vom letzten Bild",
      "            static bool ppReady = false; " + MARKER +
      ": ppInit nur einmal",
      "            if (!ppReady) { ppInit(); ppReady = true; } " +
      MARKER,
      "            bool ppNowPhoto = gpcPhotoActive(&g_gpc); " + MARKER,
      "            int ppPrevFrame = ppFrameMode(); " + MARKER +
      ": Wechsel-Klick unten",
      "            int ppPrevLight = ppLightPreset(); " + MARKER,
      "            bool ppSqEdge = (pressed & (uint32)sk::PADSQUARE)"
      " != 0 && !drivingBulli; " + MARKER +
      ": VIERECK = Rahmen",
      "            bool ppL1Edge = (pressed & (uint32)sk::PADL1)"
      " != 0 && !drivingBulli; " + MARKER + ": L1 = Licht zurueck",
      "            bool ppR1Edge = (pressed & (uint32)sk::PADR1)"
      " != 0 && !drivingBulli; " + MARKER + ": R1 = Licht vor",
      "            if (ppNowPhoto && !ppWasPhoto) { " + MARKER +
      ": R3 hat den Fotomodus geoeffnet",
      "                ppOnEnter(dayClock, weatherState); " + MARKER +
      ": echte Zeit/Wetter sichern, Start REIN + LIVE",
      "                float ppHour = dayClock; " + MARKER,
      "                int ppWeather = weatherState; " + MARKER,
      "                ppStepInput(ppSqEdge, ppL1Edge, ppR1Edge,"
      " &ppHour, &ppWeather); " + MARKER,
      "                dayClock = ppHour; " + MARKER +
      ": Vorschau wirkt (LIVE = unveraendert)",
      "                weatherState = ppWeather; " + MARKER,
      "                prevDayClock = dayClock; " + MARKER +
      ": kein Tageswechsel-Fehlalarm",
      "            } else if (!ppNowPhoto && ppWasPhoto) { " + MARKER +
      ": R3 zu, echte Zeit sofort zurueck",
      "                ppOnExit(&dayClock, &weatherState); " + MARKER +
      ": exakt gesichertes Paar (kein Cheat)",
      "                prevDayClock = dayClock; " + MARKER,
      "            } else if (ppNowPhoto) { " + MARKER +
      ": Vorschau je Bild anwenden",
      "                float ppHour2 = dayClock; " + MARKER,
      "                int ppWeather2 = weatherState; " + MARKER,
      "                ppStepInput(ppSqEdge, ppL1Edge, ppR1Edge,"
      " &ppHour2, &ppWeather2); " + MARKER,
      "                dayClock = ppHour2; " + MARKER,
      "                weatherState = ppWeather2; " + MARKER,
      "                prevDayClock = dayClock; " + MARKER,
      "                if (ppFrameMode() != ppPrevFrame"
      " || ppLightPreset() != ppPrevLight) { " + MARKER,
      "                    printf(\"photo polish frame=%s light=%s\\n\","
      " ppFrameName(), ppLightName()); " + MARKER,
      "                    fflush(stdout); " + MARKER,
      "                    audioTone(0); " + MARKER +
      ": Klick als Rueckmeldung (Vorschau bleibt HUD-frei)",
      "                } " + MARKER,
      "            } " + MARKER,
      "            ppWasPhoto = ppNowPhoto; " + MARKER,
      "            if (ppIsActive()) " + MARKER +
      ": Vorschau-Tasten gehoeren der Vorschau, nicht den Cheats",
      "                gpcMask &= ~((1u << GPC_BTN_SQUARE)"
      " | (1u << GPC_BTN_L1) | (1u << GPC_BTN_R1)); " + MARKER,
      "        } " + MARKER],
     "before"),
    ("3 Host-Adapter ppQuadSink/ppTextSink",
     "static void ppQuadSink(void *ctx",
     "static void drawHud(qword_t **q) {",
     ["// Host-Adapter fuer ppDraw: Quad alpha (emitScreenQuadA),"
      " Text linkbuendig (drawUiText). " + MARKER,
      "static void ppQuadSink(void *ctx, float x, float y, float w,"
      " float h, " + MARKER,
      "                        int r, int g, int b, int a) { " + MARKER,
      "    emitScreenQuadA((qword_t **)ctx, x, y, w, h, r, g, b, a); "
      + MARKER,
      "} " + MARKER,
      "static float ppTextSink(void *ctx, float x, float y,"
      " const char *text, " + MARKER,
      "                        int r, int g, int b, float scale) { "
      + MARKER,
      "    return drawUiText((qword_t **)ctx, x, y, text, r, g, b,"
      " scale); " + MARKER,
      "} " + MARKER],
     "before"),
    ("4 Draw im Fotomodus-Block (vor der Notice)",
     "ppDraw(ppQuadSink, q, ppTextSink, q,",
     "        const char *nt = gpcNoticeText(&g_gpc);",
     ["        { " + MARKER +
      ": Rahmen im Fotomodus (REIN = 0 Quads wie bisher)",
      "            const char *ppStreet = hslCurrentStreet(); " +
      MARKER + ": Strasse unter dem Spieler",
      "            ppDraw(ppQuadSink, q, ppTextSink, q, ppStreet,"
      " dayClock); " + MARKER +
      ": Vorschau-Zeit steht in der Zeile",
      "        } " + MARKER],
     "before"),
]

# Schritte rueckwaerts in Dokumentreihenfolge anwenden, damit die
# Zeilennummern der frueheren Anker im Bericht stabil bleiben.
APPLY_ORDER = [3, 2, 1, 0]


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
        description="PS2-Fotomodus-Politur (Postkarte/Sucher + "
                    "Live-Lichtvorschau) in main_ps2.cpp verdrahten "
                    "(idempotent).")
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

    header = target.parent / "gta_ps2_photo_polish.h"
    if not header.is_file():
        print("[WARN] %s fehlt neben dem Ziel; vor dem Bau "
              "gta_ps2_photo_polish.h 1:1 nach poc-ps2/ kopieren."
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
