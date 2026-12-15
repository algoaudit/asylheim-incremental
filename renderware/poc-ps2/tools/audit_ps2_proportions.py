#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Automatischer Architektur- und Proportions-Waechter fuer die PS2-Welt.

Prueft alle PS2-Quellen (main_ps2.cpp, village_data.h und alle
gta_ps2_*.h) gegen echte menschliche Referenzmasse. Referenz ist
der Spieler mit PLAYER_H = 1,75 m (Bulli-Hoehe 2,15 m); alle
Soll-Werte unten sind echte deutsche Strassen- und Bau-Masse:

  LAB-Halle:          Decke >= 5,80 m, niedrigste Innen-Trennwand
                      >= 2,40 m (Alarm bei 50-cm-Stummelwaenden),
                      physische Tuer >= 2,45 m, Solardach ueber
                      der Hallendecke.
  Dorf/Gewerbe/OSM:   Laden-wallH >= 5,00 m, Wohnhaus/Bank
                      >= 6,50 m, Kirchturm >= 22,00 m,
                      Laden-Tueren >= 2,45 m.
  Ausstattung/Umwelt: Bushaltestellen-Dach >= 2,65 m,
                      Ortsschilder >= 2,80 m, Leitpfosten
                      >= 0,95 m, Baeume >= 8,00 m,
                      Strassenlaternen >= 6,40 m.

Status je Pruefung: PASS (Ist >= Soll), WARN (Ist >= 90 % des
Soll, also knapp darunter) oder FAIL (deutlich darunter oder
keine Daten gefunden). --strict macht schon WARN zum Fehler
(Exit-Code 1); ohne --strict ist der Exit-Code immer 0 und der
Bericht reine Anzeige. --json gibt nur maschinenlesbares JSON
aus. --self-test baut synthetische Gut/Schlecht-Baeume in einem
Temp-Verzeichnis und beweist, dass der Waechter korrekte Masse
als PASS und die alten bc807fb-Masse (3,0-m-Gebaeude, 1,70-m-
Tueren, 0,50-m-Trennwaende) als FAIL erkennt.

Nur Python-Standardbibliothek. Aufruf:
  python audit_ps2_proportions.py [--root <poc-ps2-Ordner oder
      Repo-Wurzel>] [--json] [--strict] [--self-test]
Ohne --root wird der Ordner ueber dieser tools/-Mappe genommen.
"""

import argparse
import json
import re
import sys
import tempfile
from pathlib import Path

PLAYER_H = 1.75
BULLI_H = 2.15

WARN_FRACTION = 0.90


def resolve_poc(root):
    """Root darf poc-ps2-Ordner, Repo-Wurzel oder Teilbaum sein."""
    root = Path(root)
    for cand in (root, root / "renderware" / "poc-ps2", root / "poc-ps2"):
        if (cand / "main_ps2.cpp").exists() or (cand / "village_data.h").exists():
            return cand
    return root


def read_file(poc, name):
    path = poc / name
    if not path.exists():
        return ""
    return path.read_text(encoding="utf-8", errors="replace")


def fnum(token):
    token = token.strip()
    if token.endswith("f"):
        token = token[:-1]
    try:
        return float(token)
    except ValueError:
        return None


def split_args(inner):
    """Top-Level-Kommas einer Argumentliste (String-sicher)."""
    parts = []
    depth = 0
    in_str = False
    cur = []
    i = 0
    while i < len(inner):
        ch = inner[i]
        if in_str:
            cur.append(ch)
            if ch == "\\" and i + 1 < len(inner):
                cur.append(inner[i + 1])
                i += 2
                continue
            if ch == '"':
                in_str = False
        elif ch == '"':
            in_str = True
            cur.append(ch)
        elif ch in "([{":
            depth += 1
            cur.append(ch)
        elif ch in ")]}":
            depth -= 1
            cur.append(ch)
        elif ch == "," and depth == 0:
            parts.append("".join(cur).strip())
            cur = []
        else:
            cur.append(ch)
        i += 1
    parts.append("".join(cur).strip())
    return parts


def find_calls(text, name, start=0, end=None):
    """Alle Aufrufe name(...) als Argument-Teile (Klammer-balanciert)."""
    if end is None:
        end = len(text)
    out = []
    for m in re.finditer(r"\b" + re.escape(name) + r"\s*\(", text[start:end]):
        open_idx = start + m.end() - 1
        depth = 0
        in_str = False
        i = open_idx
        while i < end:
            ch = text[i]
            if in_str:
                if ch == "\\":
                    i += 2
                    continue
                if ch == '"':
                    in_str = False
            elif ch == '"':
                in_str = True
            elif ch == "(":
                depth += 1
            elif ch == ")":
                depth -= 1
                if depth == 0:
                    out.append(split_args(text[open_idx + 1:i]))
                    break
            i += 1
    return out


def table_rows(text):
    """Alle {...}-Zeilen einer Tabelle als Feld-Listen."""
    rows = []
    for m in re.finditer(r"\{[^{}]*\}", text, re.S):
        rows.append(split_args(m.group(0)[1:-1]))
    return rows


def status_min(ist, soll):
    if ist is None:
        return "FAIL"
    if ist >= soll:
        return "PASS"
    if ist >= soll * WARN_FRACTION:
        return "WARN"
    return "FAIL"


def status_range(ist, lo, hi):
    if ist is None:
        return "FAIL"
    if lo <= ist <= hi:
        return "PASS"
    if lo - ist <= 0.15 or ist - hi <= 0.15:
        return "WARN"
    return "FAIL"


def check(cid, group, label, soll, ist, source, detail):
    if isinstance(soll, dict) and "range" in soll:
        status = status_range(ist, soll["range"][0], soll["range"][1])
    elif isinstance(soll, dict) and "min_m" in soll:
        status = status_min(ist, soll["min_m"])
    else:  # bool-artige Pruefung: Status wird vom Aufrufer gesetzt
        status = soll.pop("_status") if "_status" in soll else "FAIL"
    return {
        "id": cid,
        "group": group,
        "label": label,
        "soll": soll,
        "ist_m": (round(ist, 4) if ist is not None else None),
        "status": status,
        "source": source,
        "detail": detail,
    }


def run_audit(root):
    """Alle Pruefungen gegen einen poc-ps2-Ordner (oder Teilbaum)."""
    poc = resolve_poc(root)
    main = read_file(poc, "main_ps2.cpp")
    village = read_file(poc, "village_data.h")
    bus = read_file(poc, "gta_ps2_gfx_bus_shelters.h")
    charm = read_file(poc, "gta_ps2_gfx_village_charm.h")
    guard = read_file(poc, "gta_ps2_gfx_guardrails_posts.h")
    foliage = read_file(poc, "gta_ps2_gfx_foliage_fences.h")
    hallhdr = read_file(poc, "gta_ps2_gfx_hall_interior.h")
    heim3d = read_file(poc, "gta_ps2_gfx_heim_expansions_3d.h")
    lamps = read_file(poc, "gta_hesepe_night_lamps.h")

    scanned = []
    for name in ("main_ps2.cpp", "village_data.h"):
        if (poc / name).exists():
            scanned.append(name)
    scanned += sorted(p.name for p in poc.glob("gta_ps2_*.h")) if poc.exists() else []
    if (poc / "gta_hesepe_night_lamps.h").exists():
        scanned.append("gta_hesepe_night_lamps.h")

    checks = []

    # --- LAB-Halle -------------------------------------------------
    ceiling = None
    ceiling_src = "main_ps2.cpp buildRoom Querbalken"
    m = re.search(r"addBox\(0,\s*-6\.0f\s*\+\s*\(float\)bi\s*\*\s*3\.0f,\s*([0-9.]+)f", main)
    if m:
        ceiling = float(m.group(1))
    else:
        m = re.search(r"Querbalken-Unterseite z\s*=\s*([0-9]+(?:[.,][0-9]+)?)\s*m", hallhdr)
        if m:
            ceiling = float(m.group(1).replace(",", "."))
            ceiling_src = "gta_ps2_gfx_hall_interior.h Kopfkommentar"
    checks.append(check(
        "hall_ceiling", "LAB-Halle", "Deckenhoehe (Querbalken-Unterseite)",
        {"min_m": 5.8}, ceiling, ceiling_src,
        "Soll >= 5,80 m bei 1,75-m-Spieler; Ist = Binder-Unterkante."))

    part_min = None
    part_detail = "keine Room-dividers in buildRoom gefunden"
    div_idx = main.find("Room dividers")
    if div_idx >= 0:
        heights = []
        for args in find_calls(main, "addWallBoxPTex", div_idx, div_idx + 1600):
            if len(args) >= 5:
                h = fnum(args[4])
                if h is not None:
                    heights.append(h)
        if heights:
            part_min = min(heights)
            part_detail = "Trennwand-Hoehen: " + ", ".join("%.2f" % h for h in heights)
    checks.append(check(
        "hall_partition_min", "LAB-Halle", "niedrigste Innen-Trennwand",
        {"min_m": 2.4}, part_min, "main_ps2.cpp buildRoom Room dividers",
        part_detail + " (Alarm bei 50-cm-Stummelwaenden!)."))

    hall_door = None
    for args in find_calls(main, "registerDoor"):
        if args and args[0].strip().strip('"') == "heim-halle" and len(args) > 8:
            v = fnum(args[8])
            if v is not None:
                hall_door = v if hall_door is None else min(hall_door, v)
    checks.append(check(
        "hall_door", "LAB-Halle", "physische Tuerhoehe (LAB-Halle)",
        {"min_m": 2.45}, hall_door, 'main_ps2.cpp registerDoor "heim-halle"',
        "Blatthoehe args[8] der Hallen-Doppeltuer."))

    # --- Dorf/Gewerbe/OSM-Gebaeude ---------------------------------
    # Laden/Bank-wh: alt ein Wert fuer alle Typen, seit 1:1-Skala je
    # Typ gestaffelt (typ0 = Bank, typ1..3 = Laeden). Beide Formen
    # lesen; die Schwellen bleiben unveraendert.
    shop_wh = None
    bank_wh = None
    wh_is_typ0 = False
    wh_m = re.search(r"const float wh\s*=\s*([^;]+);", main)
    if wh_m:
        wh_rhs = wh_m.group(1)
        wh_nums = [float(x) for x in re.findall(r"([0-9.]+)f\b", wh_rhs)]
        if wh_nums:
            if "b->typ == 0" in wh_rhs and len(wh_nums) >= 2:
                wh_is_typ0 = True
                bank_wh = wh_nums[0]
                shop_wh = min(wh_nums[1:])
            else:
                shop_wh = wh_nums[0]
                bank_wh = shop_wh
    checks.append(check(
        "shop_wallh", "Dorf/Gewerbe/OSM", "Laden-wallH",
        {"min_m": 5.0}, shop_wh, "main_ps2.cpp const float wh",
        "Begehbare Laeden Typ 1..3 (Ist = niedrigster Laden-Typ); bc807fb-Ist war 3,0 m."))

    house_ist = shop_wh
    haus_detail = ""
    wallh_m = re.search(r"float wallH\s*=\s*isKirche\s*\?\s*([^;]+);", main)
    if wallh_m:
        wrhs = wallh_m.group(1)
        wnums = [float(x) for x in re.findall(r"([0-9.]+)f\b", wrhs)]
        mh = re.search(r'!strcmp\(b->id, "haus1"\) \? ([0-9.]+)f', wrhs)
        ms = re.search(r'!strcmp\(b->id, "schule"\) \? ([0-9.]+)f', wrhs)
        if len(wnums) >= 3 and mh:
            kirche_w = wnums[0]
            haus1_w = float(mh.group(1))
            schule_w = float(ms.group(1)) if ms else None
            if wh_is_typ0 and schule_w is not None and bank_wh is not None:
                house_ist = min(bank_wh, haus1_w, schule_w)
                haus_detail = ("Bank typ0 %.2f m, haus1 %.2f m, Schule %.2f m "
                               "(Kirche-Nave %.2f m separat; Bahnhof und Laeden "
                               "typ1-3 im Laden-Massstab)"
                               % (bank_wh, haus1_w, schule_w, kirche_w))
            else:
                house_w = wnums[-1]
                vals = [v for v in (shop_wh, haus1_w, house_w) if v is not None]
                house_ist = min(vals) if vals else None
                haus_detail = "haus1 %.2f m, Wohnhaus %.2f m (Kirche-Nave %.2f m separat Turm-Pruefung)" % (haus1_w, house_w, kirche_w)
    osm_vals = []
    for parts in table_rows(village):
        if len(parts) == 20 and parts[1] == "7":
            v = fnum(parts[19])
            if v is not None and v > 0.5:
                osm_vals.append(v)
    if osm_vals:
        haus_detail += "; OSM-hoehe min %.2f m (%d Haeuser, Detail)" % (min(osm_vals), len(osm_vals))
    checks.append(check(
        "house_bank_wallh", "Dorf/Gewerbe/OSM", "Wohnhaus/Bank wallH",
        {"min_m": 6.5}, house_ist, "main_ps2.cpp wallH-Ternaer + Laden-wh",
        haus_detail or "keine wallH-Zuweisungen gefunden."))

    tower_top = None
    t_idx = main.find("Kirchturm mit Spitzhelm")
    if t_idx >= 0:
        t_end = main.find("R12: Strebepfeiler", t_idx)
        if t_end < 0:
            t_end = t_idx + 3000
        tops = []
        for args in find_calls(main, "addBox", t_idx, t_end):
            if len(args) >= 6 and args[0].strip() == "tx2":
                z0, hz = fnum(args[2]), fnum(args[5])
                if z0 is not None and hz is not None:
                    tops.append(z0 + hz)
        if tops:
            tower_top = max(tops)
    checks.append(check(
        "church_tower", "Dorf/Gewerbe/OSM", "Kirchturm (inkl. Kreuz)",
        {"min_m": 22.0}, tower_top, "main_ps2.cpp Kirchturm addBox(tx2,...)",
        "Oberste Turm-Boxenoberkante; bc807fb-Ist war ~10,12 m."))

    shop_door = None
    shop_door_n = 0
    for args in find_calls(main, "registerDoor"):
        if args and "b->id" in args[0] and len(args) > 8:
            v = fnum(args[8])
            if v is not None:
                shop_door_n += 1
                shop_door = v if shop_door is None else min(shop_door, v)
    checks.append(check(
        "shop_doors", "Dorf/Gewerbe/OSM", "Laden-Tueren (Blatthoehe)",
        {"min_m": 2.45}, shop_door, "main_ps2.cpp registerDoor(b->id,...)",
        "%d b->id-Tueren; bc807fb-Ist war 2,05 m (Halle 1,70 m)." % shop_door_n))

    # --- Ausstattung & Umwelt --------------------------------------
    roof_bottoms = []
    for parts in table_rows(bus):
        if len(parts) == 12 and parts[11] == "0":
            z, hz = fnum(parts[2]), fnum(parts[6])
            if z is not None and hz is not None:
                roof_bottoms.append(z - hz)
    checks.append(check(
        "bus_shelter_roof", "Ausstattung & Umwelt", "Bushaltestellen-Dach (Unterkante)",
        {"min_m": 2.65}, (min(roof_bottoms) if roof_bottoms else None),
        "gta_ps2_gfx_bus_shelters.h kind=0 (Dach)",
        "%d Daecher; Kopffreiheit ueber 1,75-m-Spieler pruefen." % len(roof_bottoms)))

    sign_tops = []
    for parts in table_rows(charm):
        if len(parts) >= 8 and parts[1] == "VC_PART_SIGN_PANEL":
            cz, hz = fnum(parts[4]), fnum(parts[7])
            if cz is not None and hz is not None:
                sign_tops.append(cz + hz)
    checks.append(check(
        "town_sign_height", "Ausstattung & Umwelt", "Ortsschilder (Tafel-Oberkante)",
        {"min_m": 2.80}, (min(sign_tops) if sign_tops else None),
        "gta_ps2_gfx_village_charm.h VC_PART_SIGN_PANEL",
        "%d Tafeln HESEPE/STADT BRAMSCHE." % len(sign_tops)))

    post_hs = []
    for parts in table_rows(guard):
        if len(parts) == 13 and parts[12] == "1":
            hz = fnum(parts[6])
            if hz is not None:
                post_hs.append(2.0 * hz)
    checks.append(check(
        "delineator_post", "Ausstattung & Umwelt", "Leitpfosten (Reflektor)",
        {"min_m": 0.95}, (min(post_hs) if post_hs else None),
        "gta_ps2_gfx_guardrails_posts.h kind=1",
        "%d Pfosten; Hoehe = 2*hz." % len(post_hs)))

    tree_tops = []
    for parts in table_rows(foliage):
        if parts and parts[-1] == "FFX_KIND_CROWN_TOP" and len(parts) >= 6:
            z0, h = fnum(parts[2]), fnum(parts[5])
            if z0 is not None and h is not None:
                tree_tops.append(z0 + h)
    checks.append(check(
        "trees", "Ausstattung & Umwelt", "Baeume (Kronenoberkante)",
        {"min_m": 8.0}, (min(tree_tops) if tree_tops else None),
        "gta_ps2_gfx_foliage_fences.h FFX_KIND_CROWN_TOP",
        "%d Oberkronen; Ist = niedrigste Baumspitze." % len(tree_tops)))

    lamp_top = None
    mz = re.search(r"#define NL_HEAD_Z ([0-9.]+)f", lamps)
    mh = re.search(r"#define NL_HEAD_HZ ([0-9.]+)f", lamps)
    if mz and mh:
        lamp_top = float(mz.group(1)) + float(mh.group(1))
    checks.append(check(
        "street_lamps", "Ausstattung & Umwelt", "Strassenlaternen (Leuchtkopf-Oberkante)",
        {"min_m": 6.4}, lamp_top, "gta_hesepe_night_lamps.h NL_HEAD_Z/HZ",
        "Leuchtkopf-Oberkante = NL_HEAD_Z + NL_HEAD_HZ."))

    # Solardach muss ueber der Hallendecke liegen (bool-artig).
    solar_bottoms = []
    for parts in table_rows(heim3d):
        if len(parts) >= 9 and parts[1] == "HE3D_PART_SOLAR_MODULE":
            cz, hz = fnum(parts[5]), fnum(parts[8])
            if cz is not None and hz is not None:
                solar_bottoms.append(cz - hz)
    solar_ist = min(solar_bottoms) if solar_bottoms else None
    if solar_ist is not None and ceiling is not None and solar_ist > ceiling:
        solar_status, solar_note = "PASS", "Solar-Unterkante ueber Hallendecke."
    elif solar_ist is None:
        solar_status, solar_note = "FAIL", "keine Solarmodule gefunden."
    else:
        solar_status = "FAIL"
        solar_note = "Solarmodule NICHT ueber der Hallendecke!"
    solar_soll = {"_status": solar_status,
                  "above_ceiling_m": ceiling,
                  "text": ("> Decke %.2f m" % ceiling if ceiling is not None else "> Decke")}
    checks.append(check(
        "hall_solar_above_ceiling", "LAB-Halle", "Solardach ueber Hallendecke",
        solar_soll, solar_ist, "gta_ps2_gfx_heim_expansions_3d.h HE3D_PART_SOLAR_MODULE",
        solar_note))

    # --- Zusaetzliche wt-176-Prop-Pruefungen -----------------------
    rail_tops = []
    curve_czs = []
    for parts in table_rows(guard):
        if len(parts) == 13 and parts[12] == "0":
            z, hz = fnum(parts[2]), fnum(parts[6])
            if z is not None and hz is not None:
                rail_tops.append(z + hz)
        elif len(parts) == 13 and parts[12] == "2":
            z = fnum(parts[2])
            if z is not None:
                curve_czs.append(z)
    checks.append(check(
        "guardrail_top", "Ausstattung & Umwelt", "Leitplanke (Oberkante, Zusatz)",
        {"min_m": 0.90}, (max(rail_tops) if rail_tops else None),
        "gta_ps2_gfx_guardrails_posts.h kind=0",
        "%d Planken; deutsche Normhoehe ~0,90 m." % len(rail_tops)))
    checks.append(check(
        "curve_sign_height", "Ausstattung & Umwelt", "Kurven-Richtungstafeln Mitte (Zusatz)",
        {"range": [2.15, 2.55]}, (min(curve_czs) if curve_czs else None),
        "gta_ps2_gfx_guardrails_posts.h kind=2",
        "%d Tafeln; Soll 2,15..2,55 m (ueber PKW-Dach)." % len(curve_czs)))

    column_tops = []
    dhl_tops = []
    for parts in table_rows(charm):
        if len(parts) >= 8 and parts[1] == "VC_PART_FOUNT_COLUMN":
            cz, hz = fnum(parts[4]), fnum(parts[7])
            if cz is not None and hz is not None:
                column_tops.append(cz + hz)
        if len(parts) >= 8 and parts[2].startswith("838"):
            cz, hz = fnum(parts[4]), fnum(parts[7])
            if cz is not None and hz is not None:
                dhl_tops.append(cz + hz)
    checks.append(check(
        "fountain_column", "Ausstattung & Umwelt", "Brunnensaeule bis (Zusatz)",
        {"min_m": 2.45}, (min(column_tops) if column_tops else None),
        "gta_ps2_gfx_village_charm.h VC_PART_FOUNT_COLUMN",
        "Dorfbrunnen Kirchplatz; Soll-Oberkante 2,45 m."))
    checks.append(check(
        "dhl_station_height", "Ausstattung & Umwelt", "DHL-Paketstation gesamt (Zusatz)",
        {"range": [2.25, 2.25]}, (max(dhl_tops) if dhl_tops else None),
        "gta_ps2_gfx_village_charm.h Post-Punkte x=838",
        "Gesamthoehe Soll exakt 2,25 m."))

    # Reihenfolge: LAB, Dorf, Ausstattung (Solar zur LAB-Gruppe).
    order = {"LAB-Halle": 0, "Dorf/Gewerbe/OSM": 1, "Ausstattung & Umwelt": 2}
    checks.sort(key=lambda c: order.get(c["group"], 9))  # stabil: Reihenfolge je Gruppe bleibt
    summary = {"pass": 0, "warn": 0, "fail": 0}
    for c in checks:
        summary[c["status"].lower()] += 1
    return {
        "tool": "audit_ps2_proportions.py",
        "player_h_m": PLAYER_H,
        "bulli_h_m": BULLI_H,
        "root": str(poc),
        "files_scanned": scanned,
        "checks": checks,
        "summary": summary,
    }


def soll_text(soll):
    if "min_m" in soll:
        return ">= %.2f m" % soll["min_m"]
    if "range" in soll:
        lo, hi = soll["range"]
        return ("%.2f m" % lo) if lo == hi else ("%.2f..%.2f m" % (lo, hi))
    return soll.get("text", "?")


def print_table(report):
    print("PS2-PROPORTIONS-AUDIT  Referenz: Spieler %.2f m, Bulli %.2f m"
          % (report["player_h_m"], report["bulli_h_m"]))
    print("Root: %s  Dateien: %d" % (report["root"], len(report["files_scanned"])))
    print("-" * 118)
    print("%-20s %-38s %9s %16s %-6s %s" % ("Gruppe", "Pruefung", "Ist", "Soll", "Status", "Quelle"))
    print("-" * 118)
    for c in report["checks"]:
        ist = ("%.2f m" % c["ist_m"]) if c["ist_m"] is not None else "---"
        print("%-20s %-38s %9s %16s %-6s %s"
              % (c["group"], c["label"], ist, soll_text(c["soll"]), c["status"], c["source"]))
        if c["status"] != "PASS":
            print("%-20s   -> %s" % ("", c["detail"]))
    s = report["summary"]
    print("-" * 118)
    verdict = "PASS" if s["fail"] == 0 and s["warn"] == 0 else ("WARN" if s["fail"] == 0 else "FAIL")
    print("ERGEBNIS: %s  (PASS %d, WARN %d, FAIL %d von %d Pruefungen)"
          % (verdict, s["pass"], s["warn"], s["fail"], len(report["checks"])))


# --- Self-Test: synthetische Gut/Schlecht-Baeume --------------------

def _fixture_files(v):
    main = (
        'static void buildRoom() {\n'
        '    registerDoor("heim-halle", -1.7f, -8.15f, 1.0f, 0.0f, 0.0f, 1.0f,\n'
        '                 1.7f, %.2ff, 0, makeColor(96, 70, 44), makeColor(255, 214, 140));\n'
        '    // Room dividers (web walls, shortened for 1.5 m door gaps).\n'
        '    addWallBoxPTex(-9.35f, 0.8f, 9.5f, 0.25f, %.2ff, wallCol, 7, wallColB, TEX_PLASTER);\n'
        '    addWallBoxPTex(-3.1f, 4.4f, 0.25f, 7.0f, %.2ff, wallCol, 7, wallColB, TEX_PLASTER);\n'
        '    for (int bi = 0; bi < 5; bi++)\n'
        '        addBox(0, -6.0f + (float)bi * 3.0f, %.2ff, 28.4f, 0.24f, 0.24f, makeColor(96, 74, 48));\n'
        '}\n'
        'static void buildVillageBuilding(const VillageBuilding *b) {\n'
        '    float wallH = isKirche ? %.2ff : (!strcmp(b->id, "haus1") ? %.2ff : %.2ff);\n'
        '    if (isKirche) { // Kirchturm mit Spitzhelm + Kreuz (NE-Ecke)\n'
        '        addBox(tx2, ty2, 0, 1.7f, 1.7f, 6.0f, makeColor(196, 188, 168));\n'
        '        addBox(tx2, ty2, %.2ff, 0.09f, 0.09f, 0.95f, makeColor(216, 178, 92));\n'
        '    // R12: Strebepfeiler an den Laengsseiten\n'
        '    registerDoor(b->id, x - gap * 0.5f, doorY, 1.0f, 0.0f, 0.0f, -foB2,\n'
        '                 gap, %.2ff, 0, makeColor(58, 48, 38), makeColor(255, 196, 105));\n'
        '    const float wh = %.2ff, wt = 0.35f, gap = 1.8f;\n'
        '}\n'
    ) % (v["hall_door"], v["partition"], v["partition"], v["ceiling"],
         v["kirche_wall"], v["haus1_wall"], v["house_wall"],
         v["tower_cross_z0"], v["shop_door"], v["shop_wall"])
    bus = (
        "static const GfxBusShelterBox kGfxBusShelters[9] = {\n"
        "    {12.500f, -18.000f, %.3ff, 1.571f, 2.200f, 0.900f, %.3ff, 140, 170, 192, 0, 0},\n"
        "    {11.550f, -15.550f, 1.650f, 1.571f, 0.050f, 0.050f, 1.650f, 150, 165, 45, 0, 4},\n"
        "};\n" % (v["bus_roof_cz"], v["bus_roof_hz"]))
    charm = (
        "static const VcDef kVcProps[8] = {\n"
        "    {VC_KIND_SIGN, VC_PART_SIGN_PANEL, 888.00f, 120.00f, %.3ff, 1.60f, 0.06f, %.3ff, 246, 206, 36, VC_TEX_FLAT, 0},\n"
        "    {VC_KIND_FOUNTAIN, VC_PART_FOUNT_COLUMN, 1045.00f, -196.00f, %.3ff, 0.38f, 0.38f, %.3ff, 172, 158, 134, VC_TEX_STONE, 0},\n"
        "    {VC_KIND_POST, VC_PART_POST_TOP, 838.00f, -532.00f, %.3ff, 1.25f, 0.65f, %.3ff, 60, 62, 66, VC_TEX_FLAT, 0},\n"
        "};\n" % (v["sign_cz"], v["sign_hz"], v["column_cz"], v["column_hz"],
                   v["dhl_top_cz"], v["dhl_top_hz"]))
    guard = (
        "static const GfxGuardBox kGfxGuard[3] = {\n"
        "    {784.634f, -355.385f, %.3ff, -1.841f, 15.000f, 0.150f, %.3ff, 182, 190, 198, 9, 0, 0},\n"
        "    {66.740f, -39.489f, %.3ff, 0.291f, 0.090f, 0.090f, %.3ff, 248, 248, 240, -1, 1, 1},\n"
        "    {853.222f, 163.638f, %.3ff, 1.610f, 0.800f, 0.060f, 0.200f, 244, 200, 40, -1, 0, 2},\n"
        "};\n" % (v["rail_cz"], v["rail_hz"], v["post_cz"], v["post_hz"], v["curve_cz"]))
    foliage = (
        "static const GfxFolBoxDef kGfxFolBoxes[1] = {\n"
        "    {177.11f, 4.11f, %.2ff, 2.30f, 2.30f, %.2ff, 19.86f, 68, 128, 54, FFX_TEX_HEDGE, FFX_KIND_CROWN_TOP},\n"
        "};\n" % (v["tree_z0"], v["tree_h"]))
    heim3d = (
        "static const He3dDef kHe3dDefs[1] = {\n"
        "    {HE3D_GROUP_SOLAR, HE3D_PART_SOLAR_MODULE, HE3D_BIT_SOLARDACH,\n"
        "     -6.0f, 3.0f, %.3ff, 2.2f, 1.4f, 0.07f, HE3D_SOLAR_R, HE3D_SOLAR_G, HE3D_SOLAR_B, 0},\n"
        "};\n" % v["solar_cz"])
    lamps = ("#define NL_HEAD_Z %.2ff\n#define NL_HEAD_HZ %.2ff\n"
             % (v["lamp_cz"], v["lamp_hz"]))
    village = (
        "struct VillageBuilding { const char *id; int typ; float x, y, w, d;\n"
        "    float hoehe; };\n"
        "static const VillageBuilding kVillageBuildings[1] = {\n"
        "    {\"osm1\", 7, 100.0f, 100.0f, 8.0f, 6.0f, 0, 200, 200, 200, 1, 2, 3,\n"
        "     0, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, %.2ff},\n};\n" % v["osm_hoehe"])
    return {
        "main_ps2.cpp": main,
        "village_data.h": village,
        "gta_ps2_gfx_bus_shelters.h": bus,
        "gta_ps2_gfx_village_charm.h": charm,
        "gta_ps2_gfx_guardrails_posts.h": guard,
        "gta_ps2_gfx_foliage_fences.h": foliage,
        "gta_ps2_gfx_hall_interior.h": "// synthetisch\n",
        "gta_ps2_gfx_heim_expansions_3d.h": heim3d,
        "gta_hesepe_night_lamps.h": lamps,
    }


_GOOD = {
    "hall_door": 2.50, "partition": 2.60, "ceiling": 5.90,
    "kirche_wall": 6.80, "haus1_wall": 6.80, "house_wall": 7.00,
    "tower_cross_z0": 24.05, "shop_door": 2.50, "shop_wall": 6.80,
    "bus_roof_cz": 2.800, "bus_roof_hz": 0.050,
    "sign_cz": 2.700, "sign_hz": 0.450,
    "column_cz": 1.575, "column_hz": 0.875,
    "dhl_top_cz": 2.150, "dhl_top_hz": 0.100,
    "rail_cz": 0.780, "rail_hz": 0.120,
    "post_cz": 0.525, "post_hz": 0.525, "curve_cz": 2.350,
    "tree_z0": 5.00, "tree_h": 3.50,
    "solar_cz": 6.200, "lamp_cz": 6.300, "lamp_hz": 0.300,
    "osm_hoehe": 7.00,
}
_BAD = {
    "hall_door": 1.70, "partition": 0.50, "ceiling": 3.35,
    "kirche_wall": 4.20, "haus1_wall": 2.80, "house_wall": 3.20,
    "tower_cross_z0": 9.17, "shop_door": 2.05, "shop_wall": 3.00,
    "bus_roof_cz": 2.550, "bus_roof_hz": 0.060,
    "sign_cz": 1.900, "sign_hz": 0.600,
    "column_cz": 1.250, "column_hz": 0.550,
    "dhl_top_cz": 1.330, "dhl_top_hz": 0.100,
    "rail_cz": 0.720, "rail_hz": 0.160,
    "post_cz": 0.450, "post_hz": 0.450, "curve_cz": 1.550,
    "tree_z0": 4.80, "tree_h": 1.70,
    "solar_cz": 3.000, "lamp_cz": 5.600, "lamp_hz": 0.220,
    "osm_hoehe": 3.00,
}


def _self_test():
    failures = []

    def expect(cond, msg):
        if not cond:
            failures.append(msg)
        return cond

    with tempfile.TemporaryDirectory(prefix="ps2-audit-selftest-") as tmp:
        for tag, vals in (("good", _GOOD), ("bad", _BAD)):
            d = Path(tmp) / tag
            d.mkdir()
            for name, content in _fixture_files(vals).items():
                (d / name).write_text(content, encoding="utf-8")
        good = {c["id"]: c for c in run_audit(Path(tmp) / "good")["checks"]}
        bad = {c["id"]: c for c in run_audit(Path(tmp) / "bad")["checks"]}

    for cid, c in sorted(good.items()):
        expect(c["status"] == "PASS",
               "good/%s sollte PASS sein, ist %s (Ist %s)" % (cid, c["status"], c["ist_m"]))
    expect(abs(bad["hall_partition_min"]["ist_m"] - 0.50) < 1e-9
           and bad["hall_partition_min"]["status"] == "FAIL",
           "bad/hall_partition_min muss 0,50 m FAIL erkennen")
    expect(abs(bad["hall_door"]["ist_m"] - 1.70) < 1e-9
           and bad["hall_door"]["status"] == "FAIL",
           "bad/hall_door muss 1,70 m FAIL erkennen")
    expect(abs(bad["shop_wallh"]["ist_m"] - 3.00) < 1e-9
           and bad["shop_wallh"]["status"] == "FAIL",
           "bad/shop_wallh muss 3,00 m FAIL erkennen")
    expect(abs(bad["house_bank_wallh"]["ist_m"] - 2.80) < 1e-9
           and bad["house_bank_wallh"]["status"] == "FAIL",
           "bad/house_bank_wallh muss 2,80 m FAIL erkennen")
    expect(bad["church_tower"]["status"] == "FAIL"
           and abs(bad["church_tower"]["ist_m"] - 10.12) < 1e-9,
           "bad/church_tower muss ~10,12 m FAIL erkennen")
    expect(bad["shop_doors"]["status"] == "FAIL",
           "bad/shop_doors muss FAIL erkennen")
    expect(bad["bus_shelter_roof"]["status"] != "PASS"
           and abs(bad["bus_shelter_roof"]["ist_m"] - 2.49) < 1e-9,
           "bad/bus_shelter_roof muss 2,49 m als nicht-PASS erkennen")
    expect(bad["town_sign_height"]["status"] == "FAIL",
           "bad/town_sign_height muss FAIL erkennen")
    expect(bad["delineator_post"]["status"] != "PASS",
           "bad/delineator_post muss 0,90 m als nicht-PASS erkennen")
    expect(bad["trees"]["status"] == "FAIL" and bad["street_lamps"]["status"] != "PASS",
           "bad/trees+street_lamps muessen nicht-PASS sein")
    expect(bad["hall_solar_above_ceiling"]["status"] == "FAIL",
           "bad/hall_solar muss FAIL erkennen (Solar unter Decke)")
    return failures


def main(argv=None):
    parser = argparse.ArgumentParser(
        description="PS2 Architektur- und Proportions-Waechter (Referenz Spieler 1,75 m).")
    parser.add_argument("--root", default=None,
                        help="poc-ps2-Ordner oder Repo-Wurzel (Default: Ordner ueber tools/)")
    parser.add_argument("--json", action="store_true",
                        help="nur JSON ausgeben (keine Tabelle)")
    parser.add_argument("--strict", action="store_true",
                        help="Exit 1, wenn eine Pruefung nicht PASS ist")
    parser.add_argument("--self-test", action="store_true",
                        help="synthetische Gut/Schlecht-Baeume pruefen")
    args = parser.parse_args(argv)

    if args.self_test:
        failures = _self_test()
        if args.json:
            print(json.dumps({"self_test": True, "pass": not failures,
                              "failures": failures}, indent=2))
        elif failures:
            print("SELF-TEST FAIL: %d Fehler" % len(failures))
            for f in failures:
                print("  - " + f)
        else:
            print("SELF-TEST PASS: Gut-Baum komplett PASS, Schlecht-Baum "
                  "(0,50-m-Trennwaende, 3,0-m-Laeden, 1,70-m-Hallentuer) korrekt FAIL.")
        return 1 if failures else 0

    root = args.root or str(Path(__file__).resolve().parent.parent)
    report = run_audit(root)
    if args.json:
        print(json.dumps(report, indent=2, ensure_ascii=False))
    else:
        print_table(report)
    if args.strict and (report["summary"]["fail"] or report["summary"]["warn"]):
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())


