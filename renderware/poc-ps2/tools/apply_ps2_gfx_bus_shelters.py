#!/usr/bin/env python3
"""GTA-GFX-BUS-SHELTERS Patch fuer main_ps2.cpp (PS2-Fassung Asylheim).

Verdrahtet das Modul gta_ps2_gfx_bus_shelters.h (PS2-Grafik-
Pfeiler 12: 6 detaillierte deutsche Glasdach-Bushaltestellen-
Haeuschen an allen 6 Bramsche-Hesepe-Schnellreise-Haltestellen,
je 9 Boxen = exakt 54 statische Boxen, 0 wallCols, 0 Heap/STL,
0 Laufzeit-CPU-Kosten) sauber in die Engine, ohne bestehende
Hooks zu aendern:

  1. #include "gta_ps2_gfx_bus_shelters.h" hinter
     gta_ps2_gfx_details.h
  2. Vorwaerts-Deklaration gfxBusBootHook() neben
     gfxStaticBootHook()
  3. gfxBusBootHook() beim Weltaufbau direkt nach
     gfxStaticBootHook(): die 54 statischen Boxen landen VOR
     dem Spieler-Block (Index < playerCpuStart), also im
     gta_far_render-Spatial-Grid und werden bis 450 m sauber
     gerendert/gecullt
  4. GfxBusShelterAdapter (Host -> appendCpuBox, Achsen aus
     vlAxesFromRPY(yaw, 0, 0) wie beim GFX-Details-Adapter,
     nur beim einmaligen Weltbau) + Zustand g_gfxBusState +
     Pool-Wache gegen cpuBoxes[3800] vor gta_radar_hud.h

Jeder Schritt ist an einem exakten Ankertext festgemacht und
idempotent: Ein bereits eingesetzter Schritt wird uebersprungen
(zweiter Lauf = 0 Aenderungen). Fehlt ein Anker oder ist er nicht
eindeutig (anderer Quellstand), bricht das Skript laut ab, statt
halb zu patchen. Ohne --apply (oder mit --dry-run) wird nur der
Bericht gedruckt und nichts geschrieben; --dry-run endet mit 0.
Die Datei wird als Latin-1-Bytes gelesen/geschrieben und die
vorhandene Zeilenendungs-Art (CRLF/LF) wird uebernommen, damit
kein vorhandenes Byte kippt. Kompatibel zum Quellstand 557cad9
(Grafik-Master Welle 7) und zu Welle 8.

Aufruf:
  python apply_ps2_gfx_bus_shelters.py [--dry-run|--apply] [--target PFAD]
Kein --apply = Trockenlauf. Standardziel ist ../main_ps2.cpp
relativ zu diesem Skript.
"""
import argparse
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
DEFAULT_TARGET = HERE.parent / "main_ps2.cpp"

MARK_INCLUDE = '#include "gta_ps2_gfx_bus_shelters.h"'
ANCHOR_INCLUDE = ('#include "gta_ps2_gfx_details.h" // GTA-GFX-DETAILS HOOK: '
                  'Strassenmarkierungen/Zebrastreifen/Dachdetails/Abendfenster (124 Boxen, 0 wallCols)')
INSERT_INCLUDE = [
    '#include "gta_ps2_gfx_bus_shelters.h" // GTA-GFX-BUS-SHELTERS HOOK: 6 Glasdach-Bushaltestellen-Haeuschen mit H-Schild (54 Boxen, 0 wallCols)',
]

MARK_FWD = 'static void gfxBusBootHook();'
ANCHOR_FWD = 'static void gfxStaticBootHook(); // GTA-GFX-DETAILS HOOK: 100 statische Boxen beim Weltbau (Grid)'
INSERT_FWD = [
    'static void gfxBusBootHook(); // GTA-GFX-BUS-SHELTERS HOOK: 54 statische Boxen beim Weltbau (Grid)',
]

MARK_STATIC = '    gfxBusBootHook(); // GTA-GFX-BUS-SHELTERS HOOK'
ANCHOR_STATIC = '    gfxStaticBootHook(); // GTA-GFX-DETAILS HOOK: Fahrbahnmarkierungen + Dachdetails vor Spieler-Block (statisches Grid, 450 m)'
INSERT_STATIC = [
    '    gfxBusBootHook(); // GTA-GFX-BUS-SHELTERS HOOK: 6 Haltestellen-Haeuschen vor Spieler-Block (statisches Grid, 450 m)',
]

MARK_ADAPTER = 'struct GfxBusShelterAdapter'
ANCHOR_ADAPTER = '#include "gta_radar_hud.h" // GTA-RADAR-HUD HOOK: Bezel/N-Pip/Wegpfeil/Popups/Ausdauer'
INSERT_ADAPTER = [
    '// ---- GTA-GFX-BUS-SHELTERS HOOK: PS2-Grafik-Pfeiler 12 (Haltestellen-Haeuschen) ----',
    '// Host wie GFX-Details: addBox -> appendCpuBox (Handle = CpuBox-Index),',
    '// Achsen aus vlAxesFromRPY(yaw, 0, 0) oben wiederverwendet. 0 wallCols:',
    '// die Haeuschen stehen mit Abstand neben den Fahrbahnen und werden',
    '// nie als Wandkollision gemeldet. Kein Tick: rein statisch, nach dem',
    '// einmaligen Aufbau 0 Laufzeit-Kosten. Reihenfolge: gfxBusBootHook',
    '// laeuft beim Weltbau direkt nach gfxStaticBootHook VOR dem',
    '// Spieler-Block (Index < playerCpuStart, statisches',
    '// gta_far_render-Grid bis 450 m).',
    '// Pool-Wache: ohne GFXBUS_TOTAL_BOXES freie Plaetze in cpuBoxes[3800]',
    '// bleibt das Modul aus (kein Ueberlauf).',
    'struct GfxBusShelterAdapter : public GfxBusShelterHost {',
    '    virtual int addBox(float cx, float cy, float cz, float yaw,',
    '                       float hx, float hy, float hz,',
    '                       int r, int g, int b, int glow) {',
    '        float ax0[3], ax1[3], ax2[3];',
    '        float cen[3];',
    '        int ci;',
    '        vlAxesFromRPY(yaw, 0.0f, 0.0f, ax0, ax1, ax2);',
    '        cen[0] = cx; cen[1] = cy; cen[2] = cz;',
    '        ci = appendCpuBox(cen, ax0, ax1, ax2, hx, hy, hz, 0.0f,',
    '                          makeColor(r, g, b));',
    '        if (ci < 0) return -1;',
    '        cpuBoxes[ci].texTop = -1;',
    '        cpuBoxes[ci].texSide = -1;',
    '        if (glow) cpuBoxes[ci].glow = 1;',
    '        return ci;',
    '    }',
    '};',
    'static GfxBusShelterState g_gfxBusState;',
    'static GfxBusShelterAdapter g_gfxBusHost;',
    'static int g_gfxBusEnabled = 0;',
    'static void gfxBusBootHook() {',
    '    int before = numCpuBoxes;',
    '    if (numCpuBoxes + GFXBUS_TOTAL_BOXES > 3800) {',
    '        printf("ps2 gfx bus shelters AUS: cpuBoxes=%d + %d > 3800\\n",',
    '               numCpuBoxes, GFXBUS_TOTAL_BOXES);',
    '        fflush(stdout);',
    '        return;',
    '    }',
    '    gfxBusShelterReset(&g_gfxBusState);',
    '    if (gfxBusShelterBuild(&g_gfxBusState, &g_gfxBusHost) != GFXBUS_TOTAL_BOXES) {',
    '        printf("ps2 gfx bus shelters AUS: nur %d boxen gebaut\\n",',
    '               g_gfxBusState.builtBoxes);',
    '        fflush(stdout);',
    '        return;',
    '    }',
    '    g_gfxBusEnabled = 1;',
    '    printf("ps2 gfx bus shelters ready boxen=%d cpu_boxes=%d first=%d\\n",',
    '           g_gfxBusState.builtBoxes, numCpuBoxes, before);',
    '    fflush(stdout);',
    '}',
]

# (Name, Marker, Anker, Einfuegezeilen, Lage: "after"/"before")
STEPS = [
    ("1 Include gta_ps2_gfx_bus_shelters.h", MARK_INCLUDE, ANCHOR_INCLUDE, INSERT_INCLUDE, "after"),
    ("2 Vorwaerts-Deklaration gfxBusBootHook", MARK_FWD, ANCHOR_FWD, INSERT_FWD, "after"),
    ("3 gfxBusBootHook beim Weltbau", MARK_STATIC, ANCHOR_STATIC, INSERT_STATIC, "after"),
    ("4 GfxBusShelterAdapter + Boot-Hook", MARK_ADAPTER, ANCHOR_ADAPTER, INSERT_ADAPTER, "before"),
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
        description="PS2-GFX-BUS-SHELTERS (Pfeiler 12) in main_ps2.cpp verdrahten (idempotent).")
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

    header = target.parent / "gta_ps2_gfx_bus_shelters.h"
    if not header.is_file():
        print("[WARN] %s fehlt neben dem Ziel; vor dem Bau "
              "gta_ps2_gfx_bus_shelters.h 1:1 nach poc-ps2/ kopieren." % header)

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
