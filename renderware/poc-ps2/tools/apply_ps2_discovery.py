#!/usr/bin/env python3
"""PS2-Entdeckung (8 Orte + Kirchturm-Glocke) in main_ps2.cpp verdrahten.

Ankergestuetzte, idempotente Einfuegungen fuer
gta_hesepe_discovery.h (wt-100, Zustand g_hdState):

  1. include: #include "gta_hesepe_discovery.h" +
     static GtaHesepeDiscovery g_hdState; direkt hinter
     #include "gta_hud_street_life.h" (oberer Header-Block,
     der seinerseits hinter hesepe_real_data.h steht).
  2. tick: hdTick(...) in updateGame direkt hinter hslTick(...)
     (Live-Pfad: Pause kehrt oben zurueck). Fokus ist
     drivingBulli ? bulliX : playerX (wie hslTick), innen ist
     (playerInHall() || portalInterior >= 0) wie beim
     Weather-FX-Block, Spielstunde ist dayClock (0..24).
     bonusEur > 0: geld += bonusEur (exakt, ohne Multiplikatoren;
     dazu totalEarned/incrEarned/gainShown wie beim Cheat-Geld),
     beschriftetes Popup ueber gtaHudSpawnLabeled (das ist die
     vorhandene Popup-API; ein gtaPopAdd existiert nicht) und
     sfxPlay(SFX_UPGRADE). sfxKind == 2 (HD_SFX_BELL): der
     Kirchenglocken-Ton ist sfxPlay(AMB_KIND_BELL) aus
     gta_ambient_sfx.h (AMB_KIND_BELL = 21, vorhandener
     Glockensample-Pfad ueber audioEnqueue; ein
     gtaAmbTriggerBell existiert nicht).
  3. draw: hdDrawBanner(...) in drawHud direkt hinter dem
     HUD-Street-Block, nur im Spiel-HUD:
     gameState == GS_PLAY && !pauseOpen && !gpcPhotoActive(&g_gpc)
     && !gtaMapIsOpen(&gtaMapState) && !gmpFanfareActive(&g_polish)
     && !trIsShowing() (HUD-Vorrang Welle 8: Fanfare und
     Trophaeen-Toast unterdruecken das Banner; Fanfare liegt
     auf y 64..112, Entdeckungs-Banner auf y 58..92). Gezeichnet
     wird ueber die
     vorhandenen Host-Adapter gtaMapHookRectA (emitScreenQuadA)
     und gtaMapHookText (drawUiText); die echte Signatur des
     Headers ist hdDrawBanner(s, quadFn, textFn, user).
  4. checkpoint: neues Feld hdMask in CheckpointState (Ende,
     hinter kotComplaintDone); saveCheckpoint schreibt
     checkpoint.hdMask = hdGetMask(&g_hdState); loadCheckpoint
     macht hdInit(&g_hdState) (Neustart/Init: Banner und
     Stunden-Gedaechtnis ruhig) + hdSetMask(..., checkpoint.hdMask).
     Das ist nur der RAM-Checkpoint: das Memcard-Format ASYL v2
     (gta_memcard_save.h, explizite Feldliste) bleibt byte-
     kompatibel unveraendert, alte Staende laden mit Maske 0.

Verwendung:
  python apply_ps2_discovery.py [--target PFAD] --dry-run
  python apply_ps2_discovery.py [--target PFAD] (--apply | --write)
Ohne --apply/--write ist --dry-run der sichere Vorbehalt.
Idempotent: bereits vorhandene Einfuegungen werden uebersprungen,
ein zweiter Lauf meldet Aenderungen=0 und schreibt nichts Neues.
Fehlt ein Anker (und die Einfuegung fehlt auch), bricht das Skript
mit Exit 1 ab und schreibt nichts. Jeder Anker wird gegen die
Basis 444b56b und gegen Welle 6 (f553779) geprueft; Ersatzanker
greifen nur, wenn der Hauptanker fehlt.
"""
import argparse
import hashlib
import sys
from pathlib import Path

MARKER = "// GTA-HESEPE-DISCOVERY HOOK"

INSERT_INCLUDE = [
    '#include "gta_hesepe_discovery.h" ' + MARKER +
    ": 8-Orte-Entdeckung & Kirchturm-Glocke (C++98)",
    "static GtaHesepeDiscovery g_hdState; " + MARKER +
    ": Entdeckungs-Stand (Maske im Checkpoint)",
]
INSERT_TICK = [
    "    {   " + MARKER +
    ": 8-Orte-Entdeckung + Kirchturm-Glocke je Live-Bild",
    "        int isIndoorOrPortal = (playerInHall() || portalInterior >= 0) ? 1 : 0;",
    "        int bonusEur = 0;",
    "        int sfxKind = 0;",
    "        hdTick(&g_hdState, dt, drivingBulli ? bulliX : playerX,",
    "               drivingBulli ? bulliY : playerY, isIndoorOrPortal ? 1 : 0,",
    "               dayClock, &bonusEur, &sfxKind);",
    "        if (bonusEur > 0) {",
    "            geld += bonusEur;",
    "            totalEarned += bonusEur; incrEarned += bonusEur;",
    "            gainShown = bonusEur; gainTtl = 1.6f;",
    '            gtaHudSpawnLabeled("ENTDECKT", bonusEur, 0, geld, ruf);',
    "            sfxPlay(SFX_UPGRADE);",
    "        }",
    "        if (sfxKind == 2) sfxPlay(AMB_KIND_BELL); " + MARKER +
    ": Kirchenglocke zur vollen Stunde (HD_SFX_BELL)",
    "    }",
]
INSERT_DRAW = [
    "    if (gameState == GS_PLAY && !pauseOpen && !gpcPhotoActive(&g_gpc)",
    "        && !gtaMapIsOpen(&gtaMapState) && !gmpFanfareActive(&g_polish) && !trIsShowing()) {",
    "        hdDrawBanner(&g_hdState, gtaMapHookRectA, gtaMapHookText, q); " +
    MARKER + ": Entdeckungs-Banner nur im Spiel-HUD",
    "    }",
]
INSERT_STRUCT = [
    "    unsigned int hdMask; " + MARKER +
    ": 8-Orte-Maske (RAM-Checkpoint; Memcard v2 unveraendert)",
]
INSERT_SAVE = [
    "    checkpoint.hdMask = hdGetMask(&g_hdState); " + MARKER +
    ": Entdeckungen sichern",
]
INSERT_LOAD = [
    "    hdInit(&g_hdState); " + MARKER +
    ": Neustart/Init (Banner/Uhr ruhig)",
    "    hdSetMask(&g_hdState, checkpoint.hdMask); " + MARKER +
    ": Entdeckungen laden",
]

# (Label, Fertig-Sonde, [(Anker, "after"|"before")], Einfuegezeilen)
# Reihenfolge: von unten nach oben, Zeilennummern im Bericht stabil.
SITES = [
    ("draw", "hdDrawBanner(&g_hdState, gtaMapHookRectA, gtaMapHookText, q);",
     [("} // GTA-HUD-STREET HOOK: Strasse + Bulli-Tacho nur im Spiel-HUD",
       "after"),
      ("aliveHudHook(q); // HESEPE-ALIVE HOOK: POI-Promptzeile", "before")],
     INSERT_DRAW),
    ("tick", "hdTick(&g_hdState, dt, drivingBulli ? bulliX : playerX,",
     [("hslTick(dt, drivingBulli ? bulliX : playerX,", "after"),
      ("gtaHudUpdate(dt, geld, ruf);", "after")],
     INSERT_TICK),
    ("load", "hdSetMask(&g_hdState, checkpoint.hdMask);",
     [("kotComplaintDone = checkpoint.kotComplaintDone;", "after"),
      ("kotSpawnT = checkpoint.kotSpawnT;", "after")],
     INSERT_LOAD),
    ("save", "checkpoint.hdMask = hdGetMask(&g_hdState);",
     [("checkpoint.kotComplaintDone = kotComplaintDone;", "after"),
      ("checkpoint.kotSpawnT = kotSpawnT;", "after")],
     INSERT_SAVE),
    ("struct", "unsigned int hdMask;",
     [("    bool kotComplaintDone;", "after"),
      ("    bool kotActive;", "after")],
     INSERT_STRUCT),
    ("include", '#include "gta_hesepe_discovery.h"',
     [('#include "gta_hud_street_life.h"', "after"),
      ('#include "hesepe_real_data.h"', "after")],
     INSERT_INCLUDE),
]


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


def insert_before_line(text, anchor, new_lines, eol):
    """Neue Zeilen direkt vor der Zeile mit Anker einfuegen."""
    pos = text.index(anchor)
    start = text.rfind("\n", 0, pos)
    start = 0 if start < 0 else start + 1
    block = "".join(line + eol for line in new_lines)
    return text[:start] + block + text[start:], line_no(text, pos)


def patch_text(text, eol):
    """Gibt (neuer_text, anzahl_einfuegungen, fehlerliste, bericht) zurueck."""
    errors = []
    changes = 0
    report = []
    for label, probe, candidates, new_lines in SITES:
        if probe in text:
            report.append("ANKER %s BEREITS VORHANDEN" % label)
            continue
        chosen = None
        ambiguous = []
        missing = []
        for anchor, where in candidates:
            count = text.count(anchor)
            if count == 1:
                chosen = (anchor, where)
                break
            if count > 1:
                ambiguous.append("%r %d-mal" % (anchor, count))
            else:
                missing.append(anchor)
        if chosen is None:
            if ambiguous:
                errors.append("%s: Anker mehrdeutig: %s"
                              % (label, ", ".join(ambiguous)))
            else:
                errors.append("%s: kein Anker gefunden: %r"
                              % (label, missing))
            continue
        anchor, where = chosen
        if where == "before":
            text, ln = insert_before_line(text, anchor, new_lines, eol)
        else:
            text, ln = insert_after_line(text, anchor, new_lines, eol)
        changes += 1
        report.append("ANKER %s OK (Zeile %d)" % (label, ln))
    return text, changes, errors, report


def main(argv=None):
    parser = argparse.ArgumentParser(
        description="PS2-Entdeckung in main_ps2.cpp verdrahten")
    parser.add_argument("--target", default=None,
                        help="main_ps2.cpp (Standard: poc-ps2/main_ps2.cpp)")
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--dry-run", action="store_true",
                      help="nur Bericht, nichts schreiben (Standard)")
    mode.add_argument("--apply", action="store_true",
                      help="Einfuegungen in die Zieldatei schreiben")
    mode.add_argument("--write", action="store_true",
                      help="wie --apply (Alias)")
    args = parser.parse_args(argv)
    do_write = args.apply or args.write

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
    if do_write and changes > 0:
        target.write_bytes(out_raw)
        written = 1
    label = "SCHREIBEN" if do_write else "DRY-RUN"
    print("%s Aenderungen=%d sha256=%s" % (label, changes, digest))
    print("ERGEBNIS Aenderungen=%d geschrieben=%d" % (changes, written))
    return 0


if __name__ == "__main__":
    sys.exit(main())
