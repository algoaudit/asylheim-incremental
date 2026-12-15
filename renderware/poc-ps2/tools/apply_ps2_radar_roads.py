#!/usr/bin/env python3
"""GTA-RADAR-ROADS Patch fuer main_ps2.cpp (PS2-Fassung Asylheim).

Verdrahtet das fertige PS2-GTA-Strassen-/Kanal-Radar-Modul
gta_radar_roads_1to1.h (rr1Draw: echte Bramsche-Hesepe-Strassen
B68/B218 gold, Stichkanal blau, RB18 silber, Dorf hellgrau, hart
gedeckelt auf 48 Quads) sauber in drawRadar():

  1. #include "gta_radar_roads_1to1.h" direkt hinter der
     gta_hud_street_life.h-Zeile im oberen Header-Block (nach
     hesepe_real_data.h / gta_hud_street_life.h).
  2. rr1QuadSink-Adapter vor drawRadar: 4-Ecken-Quad -> zwei
     emitPacketTri-Dreiecke wie radarQuad (p0,p1,p2 + p0,p2,p3).
     GS-Alpha 110/128 wird als Farbblendung gegen die dunkle
     Glasfuellung (13,17,26) simuliert, weil emitPacketTri fest
     Alpha 0x80 schreibt.
  3. rr1Draw-Aufruf in drawRadar DIREKT nach dem dunklen
     Radar-Hintergrundquad (emitGlassPanel 538/346/92x92) und VOR
     Mittelkreuz, Bulli-Dot, Ziel-Marker, Spieler-Pfeil und
     Nord-Pip - die Strassen liegen damit unter allen Spielmarkern.
     Fokus wie gebrieft: im Bulli (bulliX, bulliY, bulliYaw),
     sonst (playerX, playerY, playerYaw); drivingBulli als 1/0;
     inInterior = playerInHall() oder portalInterior >= 0 (LAB-
     Halle + Portal-Dimensionen suppressen die Aussenkarte, am
     Hof/LAB-Campus ausserhalb der Hallen-Rechtecks bleibt sie an).

Jeder Schritt ist zeilenbasiert an einem kurzen, eindeutigen
Anker-Substring festgemacht (kommentar-/Wave6-tolerant) und
idempotent: Ein bereits eingesetzter Schritt wird uebersprungen
(zweiter Lauf = 0 Aenderungen). Fehlt ein Anker oder ist er nicht
eindeutig (anderer Quellstand), bricht das Skript laut ab, statt
halb zu patchen. Ohne --apply (oder mit --dry-run) wird nur der
Bericht gedruckt und nichts geschrieben; --dry-run endet mit 0.
Die Datei wird als Latin-1-Bytes gelesen/geschrieben und die
vorhandene Zeilenendungs-Art (CRLF/LF) wird uebernommen, damit
kein vorhandenes Byte kippt.

Aufruf:
  python apply_ps2_radar_roads.py [--dry-run|--apply|--write] [--target PFAD]
Kein --apply = Trockenlauf. Standardziel ist ../main_ps2.cpp
relativ zu diesem Skript.
"""
import argparse
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
DEFAULT_TARGET = HERE.parent / "main_ps2.cpp"

MARK_INCLUDE = '#include "gta_radar_roads_1to1.h"'
ANCHOR_INCLUDE = '#include "gta_hud_street_life.h"'
INSERT_INCLUDE = [
    '#include "gta_radar_roads_1to1.h" // GTA-RADAR-ROADS HOOK: rotierendes 1:1-Hesepe-Strassen-/Kanal-Radar (rr1Draw, max. 48 Quads)',
]

MARK_SINK = 'static void rr1QuadSink'
ANCHOR_SINK = 'static void drawRadar(qword_t **q) {'
INSERT_SINK = [
    '// GTA-RADAR-ROADS HOOK: 4-Ecken-Quad-Sink fuer rr1Draw -> emitPacketTri',
    '// (zwei Dreiecke p0,p1,p2 + p0,p2,p3 wie radarQuad). GS-Alpha 110/128',
    '// wird gegen die dunkle Glasfuellung (13,17,26) geblendet, weil',
    '// emitPacketTri fest Alpha 0x80 schreibt.',
    'static void rr1QuadSink(void *ctx, float x0, float y0, float x1, float y1,',
    '                        float x2, float y2, float x3, float y3,',
    '                        int r, int g, int b) {',
    '    qword_t **pq = (qword_t **)ctx;',
    '    int rr = (r * 110 + 13 * 18) / 128;',
    '    int gg = (g * 110 + 17 * 18) / 128;',
    '    int bb = (b * 110 + 26 * 18) / 128;',
    '    emitPacketTri(pq, x0, y0, x1, y1, x2, y2, rr, gg, bb);',
    '    emitPacketTri(pq, x0, y0, x2, y2, x3, y3, rr, gg, bb);',
    '}',
]

MARK_CALL = 'rr1Draw(rrFocusX'
ANCHOR_CALL = 'emitGlassPanel(q, 538.0f, 346.0f'
INSERT_CALL = [
    '    {   // GTA-RADAR-ROADS HOOK: echte Hesepe-Strassen/Kanal/Bahn unter',
    '        // allen Markern (nach Radar-Hintergrund, vor Spieler-Pfeil/N-Pip).',
    '        float rrFocusX = drivingBulli ? bulliX : playerX;',
    '        float rrFocusY = drivingBulli ? bulliY : playerY;',
    '        float rrFocusYaw = drivingBulli ? bulliYaw : playerYaw;',
    '        int rrInInterior = (playerInHall() || portalInterior >= 0) ? 1 : 0;',
    '        rr1Draw(rrFocusX, rrFocusY, rrFocusYaw, drivingBulli ? 1 : 0, rrInInterior, rr1QuadSink, q);',
    '    }',
]

# (Name, Marker, Anker-Substring, Einfuegezeilen, Lage: "after"/"before")
STEPS = [
    ("1 Include gta_radar_roads_1to1.h", MARK_INCLUDE, ANCHOR_INCLUDE, INSERT_INCLUDE, "after"),
    ("2 rr1QuadSink-Adapter", MARK_SINK, ANCHOR_SINK, INSERT_SINK, "before"),
    ("3 rr1Draw nach Radar-Hintergrundquad", MARK_CALL, ANCHOR_CALL, INSERT_CALL, "after"),
]


class AnchorError(Exception):
    pass


def patch_lines(lines):
    """Wendet alle Schritte zeilenbasiert an; (neue Zeilen, Bericht, Aenderungen)."""
    report = []
    changed = 0
    for name, marker, anchor, insert, mode in STEPS:
        if any(marker in line for line in lines):
            report.append("[SKIP] %s: bereits vorhanden (idempotent)" % name)
            continue
        hits = [i for i, line in enumerate(lines) if anchor in line]
        if len(hits) != 1:
            raise AnchorError(
                "%s: Anker %d-mal gefunden (genau 1 Zeile noetig): %r"
                % (name, len(hits), anchor[:80]))
        at = hits[0] + 1 if mode == "after" else hits[0]
        lines[at:at] = insert
        changed += 1
        report.append("[OK] %s: eingefuegt" % name)
    return lines, report, changed


def main(argv=None):
    parser = argparse.ArgumentParser(
        description="GTA-RADAR-ROADS in main_ps2.cpp verdrahten (idempotent).")
    parser.add_argument("--dry-run", action="store_true",
                        help="nur berichten, nichts schreiben (Exit 0)")
    parser.add_argument("--apply", "--write", action="store_true",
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
    lines = text.split(eol)
    try:
        new_lines, report, changed = patch_lines(list(lines))
    except AnchorError as exc:
        print("[FEHLER] %s" % exc)
        print("[ABBRUCH] Nichts geschrieben (kein Halb-Patch).")
        return 1

    for line in report:
        print(line)

    header = target.parent / "gta_radar_roads_1to1.h"
    if not header.is_file():
        print("[WARN] %s fehlt neben dem Ziel; vor dem Bau "
              "gta_radar_roads_1to1.h 1:1 nach poc-ps2/ kopieren." % header)

    if args.dry_run or not args.apply:
        print("[DRY-RUN] %d Schritt(e) wuerde(n) geaendert; "
              "nichts geschrieben." % changed)
        return 0

    if changed:
        target.write_bytes(eol.join(new_lines).encode("latin-1"))
        print("[WRITE] %s: %d Schritt(e) geschrieben." % (target, changed))
    else:
        print("[WRITE] %s: 0 Aenderungen (bereits verdrahtet, "
              "idempotent)." % target)
    return 0


if __name__ == "__main__":
    sys.exit(main())
