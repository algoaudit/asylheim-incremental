#!/usr/bin/env python3
"""PS2-Trophaeen-Verdrahtung fuer main_ps2.cpp (ankerbasiert, idempotent).

Verdrahtet gta_trophies_toast.h (10 Bramsche-Hesepe-Trophaeen +
goldene Toast-Karte, 1:1 aus wt-83 kopiert) in main_ps2.cpp:

  1. #include "gta_trophies_toast.h" direkt hinter gta_hud_street_life.h,
     damit alle tr*-Funktionen im ganzen Hauptfile bekannt sind.
  2. Vorwaerts-Deklaration trFrameHook(float) bei den anderen Fwd-Hooks.
  3. Aufruf trFrameHook(dt) im Live-Pfad von updateGame (direkt hinter
     hslTick; Hauptmenue/Pause/Fail sind dort schon raus). Die Hook-
     Definition haelt bei offenem Modal oder Fotomodus still.
  4. Alle 10 Live-Trigger je Spielbild (Definition bei hcFrameHook):
       TR_ERSTER_TAG        dayNumber >= 1
       TR_B68_SCHNELLFAHRER drivingBulli && hslKmh(bulliSpeed) >= 80
       TR_WELTENTDECKER     trRecordZone(wm1ZoneAtIndex(px, py)) == 1
                            (6 Aussenzonen 0..5, nur draussen)
       TR_MUSTERHEIM_RUF90  ruf >= 90
       TR_EIGENHEIM         privHausStufe >= 1
       TR_VOLL_AUSBAU       heimExpMask == 0xF
       TR_BAHNHOF_KURIER    hcDoneCount() >= 1 (erster Auftrag erledigt)
       TR_AUFTRAGS_SERIE_X3 hcStreakCount() >= 3
       TR_NACHTSCHICHT      drivingBulli && nightAmt > 0.5 (ca. 20-6 Uhr)
       TR_KASSENKROESUS     geld >= 2500
     Bei sfxOut == 1 (bzw. zoneDone == 1) spielt die Fanfare
     SFX_UPGRADE; danach trTick(dt) je Spielbild.
  5. trDrawToast(gtaMapHookRectA, gtaMapHookText, q) im Spiel-HUD von
     drawHud - nie im Hauptmenue, Fotomodus, Pause oder Weltkarte.
  6. Checkpoint: Feld trTrophyMask in CheckpointState + Save/Laden
     ueber trGetMask/trSetMask (Zonenmaske + Queue bleiben Sitzung).
     Die Memcard v2 (gta_memcard_save.h) bleibt unveraendert, damit
     alte Spielstaende kompatibel laden.

Aufruf:
  python apply_ps2_trophies.py [--target PFAD] [--dry-run]

Ohne --target ist das Ziel ../main_ps2.cpp neben diesem Skript.
--dry-run schreibt nichts und endet mit 0. Erneuter Lauf ohne
Aenderungen meldet 0 Einfuegungen und fasst die Datei nicht an.
Fehlt ein Anker (oder steht er doppelt), bricht das Skript mit
Exit 2 ab, statt falsch zu patchen. Zeilenenden (CRLF/LF) und
Nicht-UTF8-Bytes der Zieldatei bleiben erhalten.
"""
import argparse
import sys
from pathlib import Path

INCLUDE_LINE = (
    '#include "gta_trophies_toast.h" // GTA-TROPHIES HOOK: '
    '10 Bramsche-Hesepe-Trophaeen + goldene Toast-Karte '
    '(tools/apply_ps2_trophies.py)'
)
ANCHOR_INCLUDE = (
    '#include "gta_hud_street_life.h" // GTA-HUD-STREET HOOK: '
    'Strassenname + Bulli-Tacho (C++98, dateistatisch)'
)
ANCHOR_FWD = (
    'static void hcFrameHook(float dt, unsigned int pressed, '
    'float elapsed); // WAVE4-HC HOOK fwd'
)
FWD_LINE = (
    'static void trFrameHook(float dt); // GTA-TROPHIES HOOK fwd: '
    '10 Live-Trigger + trTick (Def. bei hcFrameHook)'
)
ANCHOR_CALL = (
    '    hslTick(dt, drivingBulli ? bulliX : playerX, '
    'drivingBulli ? bulliY : playerY, portalInterior); '
    '// GTA-HUD-STREET HOOK'
)
CALL_LINE = (
    '    trFrameHook(dt); // GTA-TROPHIES HOOK: je Spielbild '
    '(Live-Pfad; Hauptmenue/Pause oben schon raus)'
)
ANCHOR_STRUCT = '    bool kotComplaintDone;'
STRUCT_LINE = (
    '    unsigned int trTrophyMask; // GTA-TROPHIES HOOK: '
    '10-Bit-Maske (trGetMask/trSetMask)'
)
ANCHOR_SAVE = '    checkpoint.heimExpMask = heimExpMask; // GTA-HEIM-EXPANSION HOOK'
SAVE_LINE = '    checkpoint.trTrophyMask = trGetMask(); // GTA-TROPHIES HOOK'
ANCHOR_LOAD = (
    '    heimExpMask = heimExpMaskClean(checkpoint.heimExpMask); '
    '// GTA-HEIM-EXPANSION HOOK'
)
LOAD_LINE = (
    '    trSetMask(checkpoint.trTrophyMask); // GTA-TROPHIES HOOK: '
    'Maske laden (Zonen/Queue bleiben Sitzung)'
)
ANCHOR_DEF = 'static void hcFrameHook(float dt, unsigned int pressed, float elapsed) {'
ANCHOR_DRAW = '    } // GTA-HUD-STREET HOOK: Strasse + Bulli-Tacho nur im Spiel-HUD'

DEF_BLOCK = '''// GTA-TROPHIES HOOK: 10 Live-Trigger je Spielbild + Toast-Uhr.
// Live-Pfad in updateGame (Hauptmenue/Pause/Modal schon raus; im
// Fotomodus steht die Uhr still). Jede Freischaltung spielt genau
// einmal die Fanfare SFX_UPGRADE (sfxOut==1 aus trUnlock).
static void trFrameHook(float dt) {
    int sfxOut;
    float px;
    float py;
    int zoneDone;
    if (msgModal || gpcPhotoActive(&g_gpc)) return; // Modal/Foto: Stand haelt
    px = drivingBulli ? bulliX : playerX;
    py = drivingBulli ? bulliY : playerY;
    // TR_ERSTER_TAG: Tag >= 1 erreicht.
    sfxOut = 0;
    if (dayNumber >= 1) trUnlock(TR_ERSTER_TAG, &sfxOut);
    if (sfxOut == 1) sfxPlay(SFX_UPGRADE);
    // TR_B68_SCHNELLFAHRER: Bulli >= 80 km/h (B68/B218, hslKmh 0..95).
    sfxOut = 0;
    if (drivingBulli && hslKmh(bulliSpeed) >= 80) trUnlock(TR_B68_SCHNELLFAHRER, &sfxOut);
    if (sfxOut == 1) sfxPlay(SFX_UPGRADE);
    // TR_WELTENTDECKER: alle 6 Aussenzonen (wm1ZoneAtIndex 0..5).
    zoneDone = 0;
    if (portalInterior < 0) zoneDone = trRecordZone(wm1ZoneAtIndex(px, py));
    if (zoneDone == 1) sfxPlay(SFX_UPGRADE);
    // TR_MUSTERHEIM_RUF90: Ruf >= 90.
    sfxOut = 0;
    if (ruf >= 90) trUnlock(TR_MUSTERHEIM_RUF90, &sfxOut);
    if (sfxOut == 1) sfxPlay(SFX_UPGRADE);
    // TR_EIGENHEIM: Privathaus ab Stufe 1.
    sfxOut = 0;
    if (privHausStufe >= 1) trUnlock(TR_EIGENHEIM, &sfxOut);
    if (sfxOut == 1) sfxPlay(SFX_UPGRADE);
    // TR_VOLL_AUSBAU: alle 4 Heim-Ausbaustufen (heimExpMask == 0xF).
    sfxOut = 0;
    if (heimExpMask == 0xFu) trUnlock(TR_VOLL_AUSBAU, &sfxOut);
    if (sfxOut == 1) sfxPlay(SFX_UPGRADE);
    // TR_BAHNHOF_KURIER: erster Hesepe-Auftrag erledigt (Bahnhof-POI).
    sfxOut = 0;
    if (hcDoneCount() >= 1) trUnlock(TR_BAHNHOF_KURIER, &sfxOut);
    if (sfxOut == 1) sfxPlay(SFX_UPGRADE);
    // TR_AUFTRAGS_SERIE_X3: 3 Bulli-Auftraege in Folge (Serie >= 3).
    sfxOut = 0;
    if (hcStreakCount() >= 3) trUnlock(TR_AUFTRAGS_SERIE_X3, &sfxOut);
    if (sfxOut == 1) sfxPlay(SFX_UPGRADE);
    // TR_NACHTSCHICHT: nachts im Bulli (nightAmt > 0.5, ca. 20-6 Uhr).
    sfxOut = 0;
    if (drivingBulli && nightAmt > 0.5f) trUnlock(TR_NACHTSCHICHT, &sfxOut);
    if (sfxOut == 1) sfxPlay(SFX_UPGRADE);
    // TR_KASSENKROESUS: Geld >= 2500 EUR.
    sfxOut = 0;
    if (geld >= 2500) trUnlock(TR_KASSENKROESUS, &sfxOut);
    if (sfxOut == 1) sfxPlay(SFX_UPGRADE);
    trTick(dt);
}
'''

DRAW_BLOCK = '''    if (gameState == GS_PLAY && !pauseOpen && !msgModal && !gpcPhotoActive(&g_gpc) && !gtaMapIsOpen(&gtaMapState)) {
        trDrawToast(gtaMapHookRectA, gtaMapHookText, q); // GTA-TROPHIES HOOK: nur Spiel-HUD (nie Menue/Foto/Pause/Weltkarte)
    }
'''

# (Name, Marker-schon-da, Ankerzeile, Einfuege-Position, Textzeilen)
OPS = [
    ("include", '#include "gta_trophies_toast.h"', ANCHOR_INCLUDE,
     "after", [INCLUDE_LINE]),
    ("fwd-decl", "static void trFrameHook(float dt);", ANCHOR_FWD,
     "after", [FWD_LINE]),
    ("call", "trFrameHook(dt);", ANCHOR_CALL,
     "after", [CALL_LINE]),
    ("checkpoint-field", "unsigned int trTrophyMask;", ANCHOR_STRUCT,
     "after", [STRUCT_LINE]),
    ("checkpoint-save", "checkpoint.trTrophyMask = trGetMask();",
     ANCHOR_SAVE, "after", [SAVE_LINE]),
    ("checkpoint-load", "trSetMask(checkpoint.trTrophyMask);",
     ANCHOR_LOAD, "after", [LOAD_LINE]),
    ("frame-hook-def", "static void trFrameHook(float dt) {",
     ANCHOR_DEF, "before", DEF_BLOCK.rstrip("\n").split("\n") + [""]),
    ("draw-toast", "trDrawToast(gtaMapHookRectA, gtaMapHookText, q)",
     ANCHOR_DRAW, "after", DRAW_BLOCK.rstrip("\n").split("\n")),
]


def fail(msg):
    print("ANKER-FEHLER: " + msg, file=sys.stderr)
    raise SystemExit(2)


def patch_lines(lines, dry_run):
    """Fuegt fehlende Bloecke ein (In-place) und meldet je Operation."""
    text = "\n".join(lines)
    inserted_ops = 0
    inserted_lines = 0
    for name, marker, anchor, where, block in OPS:
        if marker in text:
            print("already  %-18s (%s)" % (name, marker[:48]))
            continue
        hits = [i for i, line in enumerate(lines) if line == anchor]
        if len(hits) != 1:
            fail("%s: Anker %dx statt 1x: %r" % (name, len(hits), anchor[:90]))
        idx = hits[0]
        at = idx + 1 if where == "after" else idx
        lines[at:at] = block
        text = "\n".join(lines)
        inserted_ops += 1
        inserted_lines += len(block)
        verb = "would insert" if dry_run else "insert"
        print("%s %-18s %s Ankerzeile %d (%d Zeile(n))"
              % (verb, name, where, idx + 1, len(block)))
    return inserted_ops, inserted_lines


def main(argv=None):
    parser = argparse.ArgumentParser(
        description="Verdrahtet gta_trophies_toast.h in main_ps2.cpp "
                    "(idempotent, ankerbasiert).")
    parser.add_argument("--target", default=None,
                        help="Zieldatei (Standard: ../main_ps2.cpp "
                             "neben diesem Skript)")
    parser.add_argument("--dry-run", action="store_true",
                        help="nur berichten, nichts schreiben (Exit 0)")
    args = parser.parse_args(argv)

    if args.target:
        target = Path(args.target)
    else:
        target = Path(__file__).resolve().parent.parent / "main_ps2.cpp"
    if not target.is_file():
        fail("Zieldatei fehlt: %s" % target)
    raw = target.read_bytes()
    crlf = b"\r\n" in raw
    text = raw.decode("utf-8", errors="surrogateescape")
    text = text.replace("\r\n", "\n")
    lines = text.split("\n")
    print("target: %s" % target)
    print("newline: %s, lines: %d" % ("CRLF" if crlf else "LF", len(lines)))
    if not (target.parent / "gta_trophies_toast.h").is_file():
        print("WARNUNG: gta_trophies_toast.h fehlt neben der Zieldatei "
              "(Include wuerde im Build fehlen)", file=sys.stderr)

    inserted_ops, inserted_lines = patch_lines(lines, args.dry_run)
    if args.dry_run:
        print("dry-run: %d Block/Bloecke, %d Zeile(n) wuerden eingefuegt "
              "(nichts geschrieben)" % (inserted_ops, inserted_lines))
        return 0
    if inserted_ops == 0:
        print("done: bereits verdrahtet, 0 Aenderungen (Datei unangetastet)")
        return 0
    out = "\n".join(lines)
    if crlf:
        out = out.replace("\n", "\r\n")
    target.write_bytes(out.encode("utf-8", errors="surrogateescape"))
    print("done: %d Block/Bloecke, %d Zeile(n) eingefuegt"
          % (inserted_ops, inserted_lines))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
