# -*- coding: utf-8 -*-
"""584 ABBA-Gates gegen V79: Ship RKKR + Fahrt RKKR (lokal_lauf) und
Profil EE300 RKKR (slot_lauf, ISOs aus Roh-Stages). Beide Arme WORLD572P.PAK
(584 aendert keine PAK). Tags 584g-* / 584prof*.
Aufruf: python -X utf8 gate584.py [shipfahrt|profil|alle]"""
import json, os, pathlib, shutil, subprocess, sys, time

sys.path.insert(0, r"C:\Users\arnje\AppData\Local\Temp\asylheim-patches\_git")
import release

TEMP = pathlib.Path(os.environ["TEMP"])
ARB = TEMP / "asylheim-patches" / "584-hof-architektur-hd"
EMU = pathlib.Path(r"G:\Arnold\VS-Code\Asylheim-PS2\emulator")
QA = pathlib.Path(r"G:\Arnold\VS-Code\Asylheim-PS2\arbeit\lokal-qa")
PAK = pathlib.Path(r"G:\Arnold\VS-Code\Asylheim-PS2\arbeit\572p\gen\WORLD572P.PAK")
ISO_DIR = ARB / "iso"
INI = pathlib.Path(r"C:\Users\arnje\AppData\Local\Temp\asylheim-patches\566-haeuser\ini\PCSX2-566-PROFIL.ini")
LOG = ARB / "gate584.log"
STAGE = {}

def log(*a):
    s = " ".join(str(x) for x in a)
    print(s, flush=True)
    with open(LOG, "a", encoding="utf-8") as f:
        f.write(s + "\n")

def frisch(p):
    p = pathlib.Path(p)
    if p.exists():
        def _rm(func, path, exc):
            os.chmod(path, 0o600); func(path)
        shutil.rmtree(p, onexc=_rm)

def mnt(p):
    s = str(p).replace("\\", "/")
    return "/mnt/" + s[0].lower() + s[2:]

def warte(tag, timeout_s=3600):
    p = QA / tag / "summary.json"; t0 = time.time()
    while time.time() - t0 < timeout_s:
        if p.exists():
            try:
                return json.loads(p.read_text(encoding="utf-8"))
            except Exception:
                pass
        time.sleep(60)
    return None

def lokal(tag, typ, arm):
    if (QA / tag / "summary.json").exists():
        d = json.loads((QA / tag / "summary.json").read_text(encoding="utf-8"))
        log("SKIP vorhanden:", tag, d.get("verdict")); return
    cmd = ["python", "-X", "utf8", str(EMU / "starte_lauf.py"), "lokal_lauf",
           "--stage", str(STAGE[arm]), "--type", typ, "--tag", tag, "--pak", str(PAK)]
    log("STARTE", tag, typ, arm)
    r = subprocess.run(cmd, capture_output=True, text=True)
    out = ((r.stdout or "") + (r.stderr or "")).strip()
    log("START rc=%d %s" % (r.returncode, out.splitlines()[-1] if out else ""))
    if r.returncode != 0:
        log("FEHLER start", tag, out[-800:]); return
    d = warte(tag)
    log("FERTIG", tag, "verdict=%s" % (d.get("verdict") if d else None))

def slot(tag, befehl):
    cmd = ["python", "-X", "utf8", str(EMU / "starte_lauf.py"), "slot_lauf",
           "--tag", tag, "--spur", "584", "--", befehl]
    log("STARTE slot", tag, befehl[:150])
    r = subprocess.run(cmd, capture_output=True, text=True)
    out = ((r.stdout or "") + (r.stderr or "")).strip()
    log("START rc=%d %s" % (r.returncode, out.splitlines()[-1] if out else ""))
    if r.returncode != 0:
        log("FEHLER slot start", tag, out[-800:]); return None
    return warte(tag)

def stage(ref, dstname, rawn):
    dst = ARB / dstname
    if not (dst / "pV79.mk").exists():
        raw = ARB / rawn
        frisch(raw)
        release.export_stage(ref, "V79", raw)
        log("EXPORT OK", ref)
        frisch(dst)
        shutil.copytree(raw, dst, ignore=shutil.ignore_patterns("*.elf", "*.pak", "*.iso", "build", "__pycache__", ".git"))
        shutil.copyfile(PAK, dst / "world505.pak")
    return dst

def shipfahrt():
    STAGE["R"] = stage("rel/V79", "stage584Rg79", "584-rawRg79")
    STAGE["K"] = stage("paket/584-hof-architektur-hd", "stage584Kg79", "584-rawKg79")
    for tag, typ, arm in [("584g-gsR1", "ship", "R"), ("584g-gsK1", "ship", "K"),
                          ("584g-gsK2", "ship", "K"), ("584g-gsR2", "ship", "R"),
                          ("584g-gfR1", "fahrt", "R"), ("584g-gfK1", "fahrt", "K"),
                          ("584g-gfK2", "fahrt", "K"), ("584g-gfR2", "fahrt", "R")]:
        lokal(tag, typ, arm)
    log("SHIPFAHRT584 FERTIG")

def profil():
    ISO_DIR.mkdir(parents=True, exist_ok=True)
    # Stage-Dirs (ggf. aus shipfahrt vorhanden) als ISO-Quelle; sonst anlegen.
    raw = {"R": stage("rel/V79", "stage584Rg79", "584-rawRg79"),
           "K": stage("paket/584-hof-architektur-hd", "stage584Kg79", "584-rawKg79")}
    iso = {}
    for arm in ("R", "K"):
        ziel = ISO_DIR / ("disc584%s.iso" % arm); iso[arm] = ziel
        if ziel.exists() and ziel.stat().st_size > 100000000:
            log("SKIP iso vorhanden:", ziel); continue
        befehl = "bash %s %s %s %s %s %s" % (mnt(ARB / "iso_build584.sh"), mnt(raw[arm]), mnt(PAK), mnt(ziel), "584-isobau" + arm, "pV79")
        d = slot("584-isobau" + arm, befehl)
        log("ISO", arm, "fertig=", ziel.exists(), "summary=", bool(d))
    zaehler = {"R": 0, "K": 0}
    for arm in "RKKR":
        zaehler[arm] += 1
        tag = "584prof%s%d" % (arm, zaehler[arm])
        if (QA / tag / "summary.json").exists():
            log("SKIP vorhanden:", tag); continue
        befehl = "bash %s %s %s %s" % (mnt(ARB / "ship584.sh"), mnt(iso[arm]), mnt(INI), tag)
        d = slot(tag, befehl)
        log("PROF FERTIG", tag, bool(d))
    log("PROFIL584 FERTIG")

def main():
    was = sys.argv[1] if len(sys.argv) > 1 else "alle"
    if was in ("shipfahrt", "alle"):
        shipfahrt()
    if was in ("profil", "alle"):
        profil()
    log("GATE584 FERTIG")

if __name__ == "__main__":
    main()
