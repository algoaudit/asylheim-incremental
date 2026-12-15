#!/usr/bin/env python3
"""GTA-GFX-BULLI-UPGRADES Patch fuer main_ps2.cpp (PS2-Fassung Asylheim).

Verdrahtet das Modul gta_ps2_gfx_bulli_upgrades.h (PS2-Grafik-
Pfeiler 13: sichtbare 3D-Upgrade-Anbauteile am Heim-Bulli -
Dachgepaecktraeger + 2 Vorratskisten, Chrom-Bullbar + Twin-
Auspuff, Amber-Dachwarnbalken, seitlicher Zusatz-Reservetank;
genau 8 dynamische Boxen, 0 wallCols, 0 Heap/STL, 0 Laufzeit-
Winkelfunktionen per 64er-LUT) sauber in die Engine, ohne
bestehende Hooks zu aendern (Basis 557cad9, Welle 7/8):

  1. #include "gta_ps2_gfx_bulli_upgrades.h" hinter
     gta_ps2_gfx_details.h (reine Logik, keine Host-Globale)
  2. Vorwaerts-Deklarationen von bulliUpBootHook /
     bulliUpStoreDt / bulliUpFrameHook neben den
     GFX-LIGHTING-Deklarationen (g_gfxLight)
  3. bulliUpBootHook() beim Weltaufbau direkt nach
     gfxDynBootHook(): die 8 Boxen im dynamischen Pool ab
     playerCpuStart (Pool-Wache: ohne 12 freie Plaetze in
     cpuBoxes[3800] bleibt das Modul aus)
  4. GtaBulliUpAdapter (Host -> appendCpuBox via
     vlAxesFromRPY, Park-z -50 = hidden) + Zustand
     g_bulliUpState + Boot-/Frame-Hooks vor dem
     GFX-DETAILS-Adapter (engl. nach vlAxesFromRPY)
  5. bulliUpStoreDt(dt) in updateGame direkt nach
     vlFrameHook(dt): dt fuer das Warnbalken-Blinken merken
  6. bulliUpFrameHook() im Renderer direkt nach gfxFrameHook():
     die 8 Anbauteile aus bulliX/Y/Yaw + bulliCargoLv/
     bulliTankLv/bulliMotorLv/bulliCargo/hcIsActive poseieren
     (Dirty-Flag: 0 Host-Calls im Beharrungszustand)

Jeder Schritt ist an einem exakten Ankertext festgemacht und
idempotent: Ein bereits eingesetzter Schritt wird uebersprungen
(zweiter Lauf = 0 Aenderungen). Fehlt ein Anker oder ist er nicht
eindeutig (anderer Quellstand), bricht das Skript laut ab, statt
halb zu patchen. Ohne --apply (oder mit --dry-run) wird nur der
Bericht gedruckt und nichts geschrieben; --dry-run endet mit 0.
Die Datei wird als Latin-1-Bytes gelesen/geschrieben und die
vorhandene Zeilenendungs-Art (CRLF/LF) wird uebernommen, damit
kein vorhandenes Byte kippt.

Aufruf:
  python apply_ps2_gfx_bulli_upgrades.py [--dry-run|--apply] [--target PFAD]
Kein --apply = Trockenlauf. Standardziel ist ../main_ps2.cpp
relativ zu diesem Skript.
"""
import argparse
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
DEFAULT_TARGET = HERE.parent / "main_ps2.cpp"

MARK_INCLUDE = 'gta_ps2_gfx_bulli_upgrades.h'
ANCHOR_INCLUDE = ('#include "gta_ps2_gfx_details.h" // GTA-GFX-DETAILS HOOK: '
                  'Strassenmarkierungen/Zebrastreifen/Dachdetails/Abendfenster (124 Boxen, 0 wallCols)')
INSERT_INCLUDE = [
    '#include "gta_ps2_gfx_bulli_upgrades.h" // GTA-GFX-BULLI-UPGRADES HOOK: Sichtbare 3D-Upgrade-Anbauteile am Heim-Bulli (8 Boxen, 0 wallCols)',
]

MARK_FWD = 'static void bulliUpBootHook();'
ANCHOR_FWD = 'static void gfxFrameHook(); // GTA-GFX-LIGHTING HOOK (Definition vor renderFrame)'
INSERT_FWD = [
    'static void bulliUpBootHook(); // GTA-GFX-BULLI-UPGRADES HOOK (Definition vor renderFrame)',
    'static void bulliUpStoreDt(float dt); // GTA-GFX-BULLI-UPGRADES HOOK: dt fuer Warnbalken merken',
    'static void bulliUpFrameHook(); // GTA-GFX-BULLI-UPGRADES HOOK (Definition vor renderFrame)',
]

MARK_BOOT = '    bulliUpBootHook(); // GTA-GFX-BULLI-UPGRADES HOOK'
ANCHOR_BOOT = '    gfxDynBootHook(); // GTA-GFX-DETAILS HOOK: 24 Abendfenster im dynamischen Bereich (ab playerCpuStart)'
INSERT_BOOT = [
    '    bulliUpBootHook(); // GTA-GFX-BULLI-UPGRADES HOOK: 8 Upgrade-Anbauteile im dynamischen Bereich (ab playerCpuStart)',
]

MARK_ADAPTER = 'struct GtaBulliUpAdapter'
ANCHOR_ADAPTER = '// ---- GTA-GFX-DETAILS HOOK: PS2-Grafik-Pfeiler 2 (Fahrbahn/Daecker/Abendfenster) ----'
INSERT_ADAPTER = [
    '// ---- GTA-GFX-BULLI-UPGRADES HOOK: PS2-Grafik-Pfeiler 13 (Heim-Bulli-Anbauteile) ----',
    '// Host wie Visual Life/GFX-Details: addBox -> appendCpuBox (Handle =',
    '// CpuBox-Index), updateRotBox setzt Mittelpunkt/Achsen/Farbe aus',
    '// R = Rz(yaw)*Ry(pitch)*Rx(roll) neu (vlAxesFromRPY oben, pitch/roll',
    '// der Anbauteile immer 0; Halbmasse vom addBox). Park-z <= -49 gilt',
    '// als versteckt (hidden), sonst sichtbar. 0 wallCols: alle Teile',
    '// sitzen am Bulli bzw. auf seinem Dach.',
    '// Reihenfolge: bulliUpBootHook laeuft beim Weltbau direkt nach',
    '// gfxDynBootHook, also nach dem Spieler-Block (playerCpuStart/',
    '// playerCpuCount stehen bereits). Alle 8 Boxen liegen im',
    '// dynamischen Bereich und folgen bulliX/bulliY/bulliYaw je Bild',
    '// (bulliUpFrameHook im Renderer nach gfxFrameHook; Dirty-Flag im',
    '// Modul: 0 Host-Calls, wenn kein Upgrade verbaut ist und der',
    '// Bulli steht). Pool-Wache: ohne 12 freie Plaetze in',
    '// cpuBoxes[3800] bleibt das Modul aus (kein Ueberlauf).',
    'struct GtaBulliUpAdapter : public BulliUpHost {',
    '    virtual int addBox(float cx, float cy, float cz,',
    '                       float yaw, float pitch, float roll,',
    '                       float hx, float hy, float hz,',
    '                       int texId, int r, int g, int b, int glow) {',
    '        float ax0[3], ax1[3], ax2[3];',
    '        float cen[3];',
    '        int ci;',
    '        vlAxesFromRPY(yaw, pitch, roll, ax0, ax1, ax2);',
    '        cen[0] = cx; cen[1] = cy; cen[2] = cz;',
    '        ci = appendCpuBox(cen, ax0, ax1, ax2, hx, hy, hz, 0.0f,',
    '                          makeColor(r, g, b));',
    '        if (ci < 0) return -1;',
    '        cpuBoxes[ci].texTop = texId;',
    '        cpuBoxes[ci].texSide = texId;',
    '        if (glow) cpuBoxes[ci].glow = 1;',
    '        cpuBoxes[ci].hidden = (cz <= -49.0f) ? 1 : 0; // GTA-GFX-BULLI-UPGRADES HOOK: Park-z = aus',
    '        return ci;',
    '    }',
    '    virtual void updateRotBox(int handle,',
    '                              float cx, float cy, float cz,',
    '                              float yaw, float pitch, float roll,',
    '                              int r, int g, int b, int glow) {',
    '        float ax0[3], ax1[3], ax2[3];',
    '        CpuBox *box;',
    '        if (handle < 0 || handle >= numCpuBoxes) return;',
    '        box = &cpuBoxes[handle];',
    '        vlAxesFromRPY(yaw, pitch, roll, ax0, ax1, ax2);',
    '        box->cen[0] = cx; box->cen[1] = cy; box->cen[2] = cz;',
    '        memcpy(box->ax0, ax0, sizeof(box->ax0));',
    '        memcpy(box->ax1, ax1, sizeof(box->ax1));',
    '        memcpy(box->ax2, ax2, sizeof(box->ax2));',
    '        box->col = makeColor(r, g, b);',
    '        box->colB = box->col;',
    '        box->glow = glow ? 1 : 0;',
    '        box->hidden = (cz <= -49.0f) ? 1 : 0; // GTA-GFX-BULLI-UPGRADES HOOK: Park-z = aus',
    '    }',
    '};',
    'static BulliUpState g_bulliUpState;',
    'static GtaBulliUpAdapter g_bulliUpHost;',
    'static int g_bulliUpEnabled = 0;',
    'static float g_bulliUpDt = 0.0f;',
    'static void bulliUpStoreDt(float dt) {',
    '    g_bulliUpDt = dt; // GTA-GFX-BULLI-UPGRADES HOOK',
    '}',
    'static void bulliUpBootHook() {',
    '    int before = numCpuBoxes;',
    '    int dynStart = (playerCpuStart >= 0) ? playerCpuStart + playerCpuCount : 0;',
    '    if (3800 - numCpuBoxes < BU_POOL_MIN_FREE) { // GTA-GFX-BULLI-UPGRADES HOOK: Pool-Wache 12 frei',
    '        printf("ps2 gfx bulli AUS: cpuBoxes=%d + %d > 3800\\n",',
    '               numCpuBoxes, BU_POOL_MIN_FREE);',
    '        fflush(stdout);',
    '        return;',
    '    }',
    '    int made = bulliUpBuild(&g_bulliUpState, &g_bulliUpHost);',
    '    if (made != BU_BOX_COUNT) {',
    '        printf("ps2 gfx bulli AUS: nur %d boxen gebaut\\n", made);',
    '        fflush(stdout);',
    '        return;',
    '    }',
    '    g_bulliUpEnabled = 1;',
    '    printf("ps2 gfx bulli ready boxen=%d cpu_boxes=%d dyn_start=%d first=%d\\n",',
    '           BU_BOX_COUNT, numCpuBoxes, dynStart, before);',
    '    fflush(stdout);',
    '}',
    'static void bulliUpFrameHook() {',
    '    BulliUpInput in;',
    '    if (!g_bulliUpEnabled) return;',
    '    memset(&in, 0, sizeof(in));',
    '    in.bulliX = bulliX; in.bulliY = bulliY; in.bulliYaw = bulliYaw;',
    '    in.bulliSpeed = bulliSpeed;',
    '    in.driving = drivingBulli ? 1 : 0;',
    '    in.cargoLv = bulliCargoLv; in.tankLv = bulliTankLv; in.motorLv = bulliMotorLv;',
    '    in.bulliCargo = bulliCargo;',
    '    in.contractActive = hcIsActive() ? 1 : 0; // GTA-GFX-BULLI-UPGRADES HOOK',
    '    bulliUpTick(&g_bulliUpState, &g_bulliUpHost, &in, g_bulliUpDt);',
    '}',
]

MARK_DT = '    bulliUpStoreDt(dt); // GTA-GFX-BULLI-UPGRADES HOOK'
ANCHOR_DT = '    vlFrameHook(dt); // WAVE4-VL HOOK: dt fuer vlTick im Renderer merken'
INSERT_DT = [
    '    bulliUpStoreDt(dt); // GTA-GFX-BULLI-UPGRADES HOOK: dt fuer Warnbalken-Blinken merken',
]

MARK_TICK = '    bulliUpFrameHook(); // GTA-GFX-BULLI-UPGRADES HOOK'
ANCHOR_TICK = '    gfxFrameHook(); // GTA-GFX-LIGHTING HOOK: 26 Schatten-/Lichtboxen poseieren'
INSERT_TICK = [
    '    bulliUpFrameHook(); // GTA-GFX-BULLI-UPGRADES HOOK: 8 Upgrade-Anbauteile poseieren (0 Calls steady)',
]

# (Name, Marker, Anker, Einfuegezeilen, Lage: "after"/"before")
STEPS = [
    ("1 Include gta_ps2_gfx_bulli_upgrades.h", MARK_INCLUDE, ANCHOR_INCLUDE, INSERT_INCLUDE, "after"),
    ("2 Vorwaerts-Deklarationen", MARK_FWD, ANCHOR_FWD, INSERT_FWD, "after"),
    ("3 bulliUpBootHook nach gfxDynBootHook", MARK_BOOT, ANCHOR_BOOT, INSERT_BOOT, "after"),
    ("4 GtaBulliUpAdapter + Boot/Frame-Hooks", MARK_ADAPTER, ANCHOR_ADAPTER, INSERT_ADAPTER, "before"),
    ("5 bulliUpStoreDt nach vlFrameHook", MARK_DT, ANCHOR_DT, INSERT_DT, "after"),
    ("6 bulliUpFrameHook nach gfxFrameHook", MARK_TICK, ANCHOR_TICK, INSERT_TICK, "after"),
]

POOL_MARK = "cpuBoxes[3800]"


class AnchorError(Exception):
    pass


def patch_text(text, eol):
    """Wendet alle Schritte an; gibt (neuer Text, Bericht, Aenderungen)."""
    if POOL_MARK not in text:
        raise AnchorError("Pool cpuBoxes[3800] nicht gefunden; falscher Quellstand.")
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
        description="PS2-GFX-BULLI-UPGRADES (Pfeiler 13) in main_ps2.cpp verdrahten (idempotent).")
    parser.add_argument("--dry-run", action="store_true",
                        help="nur berichten, nichts schreiben (Exit 0)")
    parser.add_argument("--apply", action="store_true",
                        help="Aenderungen in die Zieldatei schreiben")
    parser.add_argument("--write", action="store_true",
                        help="Alias fuer --apply (Kompatibilitaet)")
    parser.add_argument("--target", default=str(DEFAULT_TARGET),
                        help="Ziel-cxx (Standard: ../main_ps2.cpp)")
    args = parser.parse_args(argv)
    apply = args.apply or args.write
    if args.dry_run and apply:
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

    header = target.parent / "gta_ps2_gfx_bulli_upgrades.h"
    if not header.is_file():
        print("[WARN] %s fehlt neben dem Ziel; vor dem Bau "
              "gta_ps2_gfx_bulli_upgrades.h 1:1 nach poc-ps2/ kopieren." % header)

    if args.dry_run or not apply:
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
