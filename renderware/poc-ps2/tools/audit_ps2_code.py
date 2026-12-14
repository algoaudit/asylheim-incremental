#!/usr/bin/env python3
# Statische Pruefung von main_ps2.cpp / compat.cpp / Makefile fuer PS2.
# Nur lesend, keine Aenderungen. Aufruf:
#   python tools/audit_ps2_code.py [--json ausgabe.json]
# Rueckgabewert 1 nur bei Stufe HIGH, sonst 0.
import argparse
import json
import re
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent


def read(name):
    p = ROOT / name
    return p.read_text(encoding="utf-8", errors="replace").splitlines() if p.exists() else []


def find(lines, pattern):
    hits = []
    for i, line in enumerate(lines, 1):
        if re.search(pattern, line):
            hits.append((i, line.strip()))
    return hits


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--json", default="")
    args = ap.parse_args()
    main_lines = read("main_ps2.cpp")
    compat_lines = read("compat.cpp")
    make_lines = read("Makefile")
    findings = []
    data = {"files": {}, "findings": findings}

    def add(level, area, msg, where=""):
        findings.append({"level": level, "area": area, "msg": msg, "where": where})

    data["files"]["main_ps2.cpp"] = len(main_lines)
    data["files"]["compat.cpp"] = len(compat_lines)

    # ---- 1. IOP-Module: Familie aus compat.cpp + Makefile bestimmen.
    compat_text = "\n".join(compat_lines)
    make_text = "\n".join(make_lines)
    rom = sorted(set(re.findall(r"rom0:([A-Za-z0-9]+)", compat_text)))
    data["rom0_modules"] = rom
    has_sio = "SIO2MAN" in rom
    has_xpad = "XPADMAN" in rom
    has_xsio = "XSIO2MAN" in rom
    has_mcman = "MCMAN" in rom
    has_xmcman = "XMCMAN" in rom
    if has_sio and "PADMAN" in rom:
        add("INFO", "iop", "Boot: rom0:SIO2MAN + rom0:PADMAN (compat.cpp).", ",".join(rom))
    if has_xsio or has_xpad:
        add("HIGH", "iop", "XSIO2MAN/XPADMAN im Boot gefunden: X-Familie noetig.", ",".join(rom))
    else:
        add("INFO", "iop", "Keine XSIO2MAN/XPADMAN-Ladung im Boot (kein X).", ",".join(rom))
    if not has_mcman and not has_xmcman:
        add("MEDIUM", "iop", "Boot laedt keine MC-Module; memcard-Modul laedt sie selbst (ganze Familie).")
    if has_mcman and has_xmcman:
        add("HIGH", "iop", "MCMAN und XMCMAN beide im Boot: Familienmischung.")
    if "sio2man.irx" in make_text:
        add("INFO", "iop", "Makefile bettet sio2man.irx/padman.irx als Rueckfall ein.")
    libs = re.search(r"^LIBS\s*:=.*", make_text, re.M)
    libline = libs.group(0) if libs else ""
    data["make_libs"] = libline
    if "-lmc" in libline:
        add("INFO", "iop", "Makefile LIBS enthaelt -lmc.")
    else:
        add("MEDIUM", "iop", "Makefile LIBS ohne -lmc: mcInit/mcGetInfo nicht verlinkt.", libline)
    add("INFO", "iop", "Passende MC-Familie zum Boot: " + ("XMCMAN/XMCSERV + MC_TYPE_XMC" if (has_xsio or has_xpad) else "MCMAN/MCSERV + MC_TYPE_MC") + ".")

    # ---- 2. Pufferkapazitaeten und Schutzmuster.
    caps = {}
    for i, line in enumerate(main_lines, 1):
        m = re.search(r"(cpuBoxes|wallCols|obstacles|allAtomics|cpuMeshes|signQuads|gifPkt|penalties|npcs)\s*\[([^\]]+)\]", line)
        if m and "static" in line:
            caps.setdefault(m.group(1), (m.group(2), i))
    data["caps"] = {k: v[0] for k, v in caps.items()}
    guards = {
        "cpuBoxes": r"numCpuBoxes\s*>=\s*3072",
        "wallCols": r"numWallCols\s*>=\s*256",
        "obstacles": r"numObstacles\s*<\s*80",
        "allAtomics": r"numAtomics\s*<\s*3072",
        "npcs": r"numNpcs\s*>=\s*kMaxNpcs",
        "penalties": r"penaltyCount\s*>=\s*kMaxPenalties",
    }
    for name, pat in guards.items():
        if find(main_lines, pat):
            add("INFO", "puffer", name + ": Wachstumsgrenze vorhanden.", name + "=" + caps.get(name, ("?", 0))[0])
        elif name in caps:
            add("MEDIUM", "puffer", name + ": kein klares Grenzmuuster gefunden.", name)
    if find(main_lines, r"pktDropped"):
        add("INFO", "puffer", "gifPkt: Paketzaehler pktDropped schuetzt den DMA-Puffer (196608 qword).")
    else:
        add("MEDIUM", "puffer", "gifPkt: kein pktDropped-Zaehler gefunden.")
    for gone in ("hudQuads", "pktBuf"):
        if find(main_lines, gone):
            add("INFO", "puffer", gone + ": Name vorhanden.")
        else:
            add("INFO", "puffer", gone + ": Name nicht vorhanden (jetzt gifPkt / Zeichenschicht).")
    mesh_named = [l for l in main_lines if "cpuMeshes" in l and "320" in l]
    if mesh_named:
        add("INFO", "puffer", "cpuMeshes[320] im Code benannt; Grenze ueber numCpuMeshes-Zaehler pruefen.")

    # CheckpointState: Feldgroesse gegen Schleifengrenze (bekannter Fall armed).
    armed_m = None
    for i, line in enumerate(main_lines, 1):
        m = re.search(r"\barmed\[(\d+)\]", line)
        if m and "bool" in line:
            armed_m = (int(m.group(1)), i)
    kmax_m = re.search(r"kMaxNpcs\s*=\s*(\d+)", "\n".join(main_lines))
    kmax = int(kmax_m.group(1)) if kmax_m else None
    if armed_m and kmax:
        if armed_m[0] < kmax:
            add("HIGH", "puffer", "CheckpointState.armed[%d] kleiner als kMaxNpcs=%d: saveCheckpoint-Schleife schreibt ausserhalb." % (armed_m[0], kmax), "main_ps2.cpp:%d" % armed_m[1])
        else:
            add("INFO", "puffer", "CheckpointState.armed[%d] deckt kMaxNpcs=%d ab." % (armed_m[0], kmax), "main_ps2.cpp:%d" % armed_m[1])
        data["checkpoint_armed"] = armed_m[0]
        data["kMaxNpcs"] = kmax

    # ---- 3. Zeichenpuffer: snprintf-Groessen, strcpy-Ziele.
    sn = find(main_lines, r"\bsnprintf\s*\(")
    sizeof_sn = [h for h in sn if "sizeof(" in h[1]]
    lit_sn = [h for h in sn if "sizeof(" not in h[1]]
    add("INFO" if not lit_sn else "MEDIUM", "zeichen", "snprintf: %d Aufrufe, %d mit sizeof(), %d ohne." % (len(sn), len(sizeof_sn), len(lit_sn)))
    for ln, txt in lit_sn[:6]:
        add("INFO", "zeichen", "snprintf ohne sizeof() (feste Zahl): " + txt[:80], "main_ps2.cpp:%d" % ln)
    strcpy_hits = find(main_lines, r"\bstrcpy\s*\(")
    virt = [h for h in strcpy_hits if '"' not in h[1]]
    add("INFO" if not virt else "MEDIUM", "zeichen", "strcpy: %d Aufrufe, %d mit Variable als Quelle (Zielgroessen pruefen)." % (len(strcpy_hits), len(virt)))
    for ln, txt in virt[:10]:
        add("MEDIUM", "zeichen", "strcpy mit Variablenquelle: " + txt[:80], "main_ps2.cpp:%d" % ln)
    if find(main_lines, r"\bstrcat\s*\("):
        add("MEDIUM", "zeichen", "strcat gefunden: Zielgroesse von Hand pruefen.")
    if find(main_lines, r"\bsprintf\s*\([^,]*,[^)]*\)") and not find(main_lines, r"\bsnprintf\s*\("):
        add("HIGH", "zeichen", "sprintf ohne snprintf-Schutz.")

    # ---- 4. C++98 / ee-g++ 3.2.3 Fallen.
    banned = [
        (r"\bnullptr\b", "nullptr"),
        (r"\bconstexpr\b", "constexpr"),
        (r"\bnoexcept\b", "noexcept"),
        (r"\bdecltype\b", "decltype"),
        (r"\bstd::", "std:: (Namespace in diesem Code unueblich)"),
        (r"\bauto\s+\w+\s*=", "auto-Variablen"),
        (r"for\s*\([^)]*:[^)]*\)", "bereichsbasierte for-Schleife"),
        (r"\[\[", "Attribute [[...]]"),
        (r"\bordered_map\b|\bundorded_", "unordered-Container"),
    ]
    for pat, label in banned:
        hits = find(main_lines, pat)
        if hits:
            add("HIGH", "cpp98", label + " gefunden (%d)." % len(hits), "erste Zeile %d" % hits[0][0])
    if find(main_lines, r"catch\s*\("):
        add("INFO", "cpp98", "catch gefunden; Bau nutzt -fno-exceptions, Fehlerweg pruefen.")
    data["cpp98_clean"] = not any(f["area"] == "cpp98" and f["level"] == "HIGH" for f in findings)
    if data["cpp98_clean"]:
        add("INFO", "cpp98", "Keine C++11-Muster (nullptr/constexpr/auto/for-Bereich) gefunden; ee-g++ 3.2.3-Grundlage ok.")

    # ---- 5. Knopfbelegung je Funktion (Kontext-Trennung).
    buttons = {}
    func = "?"
    fn_re = re.compile(r"^(?:static\s+)?(?:void|int|bool|float|unsigned int|uint32|char)\s+(\w+)\s*\(")
    for i, line in enumerate(main_lines, 1):
        m = fn_re.match(line.strip())
        if m:
            func = m.group(1)
        for b in re.findall(r"sk::(PAD\w+)", line):
            buttons.setdefault(func, {})
            buttons[func].setdefault(b, []).append(i)
    data["buttons_by_function"] = {f: sorted(v.keys()) for f, v in buttons.items() if f in ("updateGame", "updateMainMenu", "updateBulliDriving", "updateRouletteEvent")}
    for f in ("updateGame", "updateMainMenu", "updateBulliDriving", "updateRouletteEvent"):
        if f in buttons:
            add("INFO", "knopf", f + ": " + ", ".join(sorted(buttons[f].keys())) + ".")
    # Bekannte Ueberlagerungen von Hand benannt (Zustaende schliessen sich aus).
    add("INFO", "knopf", "DREIECK: Pause->Hauptmenue, Fuss: Bulli ein/aus, Nachladen, Seminar, Ruelette-Einsatz; je nach Zustand und Naehe, Guard-Kette bei updateGame.")
    add("INFO", "knopf", "KREUZ: Bulli Gas(halten)+Tanken/Laden(druecken), Roulette drehen, Inventar benutzen, Modal bestaetigen; crossUsed sperrt Mehrfachaktion.")
    add("INFO", "knopf", "VIERECK: Bulli Bremse(halten)+Abladen(druecken, nur Stillstand), Personalwahl im Pause-Tab 0; Tab 1 nutzt D-Pad/KREUZ.")
    add("INFO", "knopf", "KREIS: Pause schliesst, Kanal abbrechen, Modal zurueck, Ruelette-Abwehr; Pause-/Modalzweig kehrt vorher zurueck.")
    add("MEDIUM", "knopf", "Zielen (R1 halten) prueft drivingBulli nicht ausdruecklich; Fahren nutzt R1 nicht, Zielwarnung kann beim Fahren erscheinen.")

    # ---- 6. Divisionen, Wurzeln, Audio-/Ausgabehaeufigkeit.
    # Kommentar- und Zeichenkettenrest entfernen, sonst zaehlen
    # Pfade und Prozentangaben in Texten als Division.
    def code_only(line):
        line = re.sub(r'"(?:\\.|[^"\\])*"', '""', line)
        line = re.sub(r"'(?:\\.|[^'\\])'", "0", line)
        cut = line.find("//")
        return line[:cut] if cut >= 0 else line

    div_hits = []
    for i, line in enumerate(main_lines, 1):
        code = code_only(line)
        for m in re.finditer(r"[0-9A-Za-z_\)\]]\s*/\s*([A-Za-z_][\w\[\]\.]*)", code):
            denom = m.group(1)
            if re.match(r"^\d", denom):
                continue
            div_hits.append((i, denom, code.strip()[:90]))
    uniq = {}
    for ln, d, t in div_hits:
        uniq.setdefault(d, []).append(ln)
    data["var_denominators"] = {k: v[:5] for k, v in sorted(uniq.items())}
    add("INFO", "leistung", "Divisionen mit Namen als Nenner (ohne Kommentar/Text): %d Stellen, Nenner: %s." % (len(div_hits), ", ".join(sorted(uniq.keys())[:18])))
    for ln, d, t in div_hits[:8]:
        add("INFO", "leistung", "Division durch %s pruefen (Null-Guard in Naehe?): %s" % (d, t), "main_ps2.cpp:%d" % ln)
    mod_hits = [(i, l) for i, l in enumerate(main_lines, 1) if re.search(r"[\w\)\]]\s*%\s*[\w\(]", code_only(l))]
    add("INFO", "leistung", "Rest-Operator als Rechnung an %d Zeilen (Rest meist Menueauswahl)." % len(mod_hits))
    for label, pat in (("sqrtf", r"\bsqrtf\s*\("), ("sinf/cosf", r"\b(?:sinf|cosf)\s*\("), ("atan2f", r"\batan2f\s*\("), ("printf", r"\bprintf\s*\("), ("fflush", r"\bfflush\s*\("), ("sfxPlay", r"\bsfxPlay\s*\("), ("audioTone", r"\baudioTone\s*\("), ("showMsg", r"\bshowMsg\s*\(")):
        n = len(find(main_lines, pat))
        data.setdefault("counts", {})[label] = n
        add("INFO", "leistung", "%s: %d Aufrufstellen im Quelltext." % (label, n))
    if find(main_lines, r"elapsed\s*-\s*stepSfxAt\s*>=\s*0\.24"):
        add("INFO", "leistung", "Schrittton ist auf 0,24 s begrenzt (updateGame).")
    if find(main_lines, r"elapsed\s*-\s*pitchLogAt\s*>=\s*0\.25"):
        add("INFO", "leistung", "Blickhoehen-Protokoll ist auf 4 Zeilen/s begrenzt.")

    # ---- 7. gta_memcard_save.h selbst pruefen, wenn vorhanden.
    mc_lines = read("gta_memcard_save.h")
    if mc_lines:
        mc = "\n".join(mc_lines)
        data["files"]["gta_memcard_save.h"] = len(mc_lines)
        for token, label in (('"ASYL"', "Magic ASYL"), ("GTA_MC_VERSION = 2", "Version 2"), ("gtaMcCrc32", "CRC32"), ('"mc0:/ASYLHEIM/SAVE.DAT"', "MC0-Pfad")):
            add("INFO" if token in mc else "HIGH", "memcard", label + (": vorhanden." if token in mc else ": FEHLT."))
        for token, label in (("rom0:MCMAN", "MCMAN"), ("rom0:MCSERV", "MCSERV"), ("rom0:XMCMAN", "XMCMAN"), ("rom0:XMCSERV", "XMCSERV")):
            if token in mc:
                add("INFO", "memcard", "Modulpfad " + label + " im Kopf.")
        if "mcGetInfo" in mc and mc.index("mcGetInfo") < mc.index("fopen(GTA_MC_PS2_PATH"):
            add("INFO", "memcard", "mcGetInfo-Gate steht vor dem ersten mc0-fopen.")
        else:
            add("MEDIUM", "memcard", "Reihenfolge mcGetInfo vor fopen nicht klar erkennbar.")
        if "GTA_MC_ST_NO_CARD" in mc and "GTA_MC_OK_RAM" in mc:
            add("INFO", "memcard", "RAM-Rueckfall (NO_CARD + OK_RAM) im Kopf vorhanden.")
        for bad in ("nullptr", "constexpr", "std::", "auto "):
            if bad in mc:
                add("HIGH", "memcard", "C++98-verdaechtiges Muster im Kopf: " + bad)

    print("PS2 statische Pruefung: main_ps2.cpp=%d Zeilen compat.cpp=%d Zeilen" % (len(main_lines), len(compat_lines)))
    print("rom0-Module: " + ", ".join(rom))
    print("Makefile LIBS: " + (libline or "-"))
    print("")
    print("%-7s %-9s %s" % ("Stufe", "Bereich", "Befund"))
    for f in findings:
        where = ("  [" + f["where"] + "]") if f["where"] else ""
        print("%-7s %-9s %s%s" % (f["level"], f["area"], f["msg"], where))
    high = sum(1 for f in findings if f["level"] == "HIGH")
    med = sum(1 for f in findings if f["level"] == "MEDIUM")
    print("")
    print("Ergebnis: HIGH=%d MEDIUM=%d INFO=%d" % (high, med, len(findings) - high - med))
    if args.json:
        Path(args.json).write_text(json.dumps(data, indent=1, ensure_ascii=False), encoding="utf-8")
    return 1 if high else 0


if __name__ == "__main__":
    sys.exit(main())
