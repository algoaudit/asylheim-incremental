# -*- coding: utf-8 -*-
"""582: R/K-Roh-Exporte + Gate-Stages (pin q0, WORLD569) aus den Branches."""
import glob, os, pathlib, shutil, sys
sys.path.insert(0, r"C:\Users\arnje\AppData\Local\Temp\asylheim-patches\_git")
import release

ARB = pathlib.Path(os.environ["TEMP"]) / "asylheim-patches" / "582-aussen-props-hd"
PAK569 = pathlib.Path(r"G:\Arnold\VS-Code\Asylheim-PS2\arbeit\569\gen\WORLD569.PAK")
LOG = ARB / "mkstage582.log"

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

def pin_q(stage_dir, q):
    mains = [pathlib.Path(p) for p in glob.glob(str(stage_dir / "*_main.cpp"))]
    main = max(mains, key=lambda p: p.stat().st_size)
    t = main.read_bytes().decode("utf-8", "surrogateescape")
    alt_init = "static int s_qualityLevel = 0;"
    assert t.count(alt_init) == 1, (main, t.count(alt_init))
    t = t.replace(alt_init, "static int s_qualityLevel = %d; // 582 SCHAU-PIN" % q, 1)
    for alt in ("if (++s_qualityOverFrames >= 30", "if (++s_qualityUnderFrames >= 300"):
        assert t.count(alt) == 1, alt
        t = t.replace(alt, "if (false && " + alt[4:], 1)
    main.write_bytes(t.encode("utf-8", "surrogateescape"))
    log("PIN q=%d ->" % q, main.name)

def stage(ref, rawn):
    raw = ARB / rawn
    frisch(raw)
    release.export_stage(ref, "V76", raw)
    log("EXPORT OK", ref, "->", rawn)
    return raw

if __name__ == "__main__":
    # Nur Roh-Exporte fuer schau582_run (build kopiert daraus die Paar-Stages).
    # Gate-Stages (stage582Rg76/Kg76, ohne Pin) legt gate582.py selbst an.
    stage("rel/V76", "582-rawR76")
    stage("paket/582-aussen-props-hd", "582-rawK76")
    log("MKSTAGE582 FERTIG")
