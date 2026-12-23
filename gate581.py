# -*- coding: utf-8 -*-
"""581 ABBA-Gates gegen V76: Ship RKKR + Fahrt RKKR (lokal_lauf) und
Profil EE300 RKKR (slot_lauf, ISOs aus Roh-Stages). Beide Arme WORLD569.PAK
(581 aendert keine PAK). Tags 581g-* / 581prof*.
Aufruf: python -X utf8 gate581.py [shipfahrt|profil|alle]"""
import json, os, pathlib, shutil, subprocess, sys, time

sys.path.insert(0, r"C:\Users\arnje\AppData\Local\Temp\asylheim-patches\_git")
import release

TEMP = pathlib.Path(os.environ["TEMP"])
ARB = TEMP / "asylheim-patches" / "581-innenraeume-hd"
EMU = pathlib.Path(r"G:\Arnold\VS-Code\Asylheim-PS2\emulator")
QA = pathlib.Path(r"G:\Arnold\VS-Code\Asylheim-PS2\arbeit\lokal-qa")
PAK569 = pathlib.Path(r"G:\Arnold\VS-Code\Asylheim-PS2\arbeit\569\gen\WORLD569.PAK")
ISO_DIR = ARB / "iso"
INI = pathlib.Path(r"C:\Users\arnje\AppData\Local\Temp\asylheim-patches\566-haeuser\ini\PCSX2-566-PROFIL.ini")
LOG = ARB / "gate581.log"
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
           "--stage", str(STAGE[arm]), "--type", typ, "--tag", tag, "--pak", str(PAK569)]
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
           "--tag", tag, "--spur", "581", "--", befehl]
    log("STARTE slot", tag, befehl[:150])
    r = subprocess.run(cmd, capture_output=True, text=True)
    out = ((r.stdout or "") + (r.stderr or "")).strip()
    log("START rc=%d %s" % (r.returncode, out.splitlines()[-1] if out else ""))
    if r.returncode != 0:
        log("FEHLER slot start", tag, out[-800:]); return None
    return warte(tag)

def stage(ref, dstname, rawn):
    dst = ARB / dstname
    if not (dst / "pV76.mk").exists():
        raw = ARB / rawn
        frisch(raw)
        release.export_stage(ref, "V76", raw)
        log("EXPORT OK", ref)
        frisch(dst)
        shutil.copytree(raw, dst, ignore=shutil.ignore_patterns("*.elf", "*.pak", "*.iso", "build", "__pycache__", ".git"))
        shutil.copyfile(PAK569, dst / "world505.pak")
    return dst

def shipfahrt():
    STAGE["R"] = stage("rel/V76", "stage581Rg76", "581-rawRg76")
    STAGE["K"] = stage("paket/581-innenraeume-hd", "stage581Kg76", "581-rawKg76")
    for tag, typ, arm in [("581g-gsR1", "ship", "R"), ("581g-gsK1", "ship", "K"),
                          ("581g-gsK2", "ship", "K"), ("581g-gsR2", "ship", "R"),
                          ("581g-gfR1", "fahrt", "R"), ("581g-gfK1", "fahrt", "K"),
                          ("581g-gfK2", "fahrt", "K"), ("581g-gfR2", "fahrt", "R")]:
        lokal(tag, typ, arm)
    log("SHIPFAHRT581 FERTIG")

def profil():
    ISO_DIR.mkdir(parents=True, exist_ok=True)
    raw = {"R": ARB / "581-rawRg76", "K": ARB / "581-rawKg76"}
    iso = {}
    for arm in ("R", "K"):
        ziel = ISO_DIR / ("disc581%s.iso" % arm); iso[arm] = ziel
        if ziel.exists() and ziel.stat().st_size > 100000000:
            log("SKIP iso vorhanden:", ziel); continue
        befehl = "bash %s %s %s %s %s %s" % (mnt(ARB / "iso_build581.sh"), mnt(raw[arm]), mnt(PAK569), mnt(ziel), "581-isobau" + arm, "pV76")
        d = slot("581-isobau" + arm, befehl)
        log("ISO", arm, "fertig=", ziel.exists(), "summary=", bool(d))
    zaehler = {"R": 0, "K": 0}
    for arm in "RKKR":
        zaehler[arm] += 1
        tag = "581prof%s%d" % (arm, zaehler[arm])
        if (QA / tag / "summary.json").exists():
            log("SKIP vorhanden:", tag); continue
        befehl = "bash %s %s %s %s" % (mnt(ARB / "ship581.sh"), mnt(iso[arm]), mnt(INI), tag)
        d = slot(tag, befehl)
        log("PROF FERTIG", tag, bool(d))
    log("PROFIL581 FERTIG")

def main():
    was = sys.argv[1] if len(sys.argv) > 1 else "alle"
    if was in ("shipfahrt", "alle"):
        shipfahrt()
    if was in ("profil", "alle"):
        profil()
    log("GATE581 FERTIG")

if __name__ == "__main__":
    main()
