# -*- coding: utf-8 -*-
"""582 Pin-Lauf-Treiber (slot_lauf): Schau-Stage je Arm bauen + Modus R laufen.

Aufruf:
  python -X utf8 schau582_run.py build <R|K>
  python -X utf8 schau582_run.py run <tag> <R|K>
R und K sind reine Code-Arme (V76-Export vs 582-Branch-Export), beide mit
INI-Modus R (ohne Texturersatz). Basis PAK WORLD569.PAK wie V76/579.
Von schau579_run.py abgeleitet (SRC je Arm, kein TXDIR-Hook noetig).
"""
import json, os, pathlib, shutil, subprocess, sys

EMU = pathlib.Path(r"G:\Arnold\VS-Code\Asylheim-PS2\emulator")
TEMP = pathlib.Path(os.environ["TEMP"])
TOOL_DIR = TEMP / "asylheim-patches" / "521-schaufenster"
sys.path.insert(0, str(TOOL_DIR))
import make_schau521  # noqa: E402

ARB = TEMP / "asylheim-patches" / "582-aussen-props-hd"
PAK = pathlib.Path(r"G:\Arnold\VS-Code\Asylheim-PS2\arbeit\569\gen\WORLD569.PAK")
SH = ARB / "schau582.sh"

def mnt(p):
    s = str(p).replace("\\", "/")
    return "/mnt/" + s[0].lower() + s[2:]

def src_of(arm):
    return ARB / ("582-rawR76" if arm == "R" else "582-rawK76")

def build(arm):
    stage = ARB / ("stage582-paar" + arm)
    list_path = ARB / "pins582.json"
    if stage.exists():
        def _rm(func, path, exc):
            os.chmod(path, 0o600); func(path)
        shutil.rmtree(stage, onexc=_rm)
    stage.mkdir(parents=True)
    shutil.copytree(
        src_of(arm), stage, dirs_exist_ok=True,
        ignore=shutil.ignore_patterns("*.elf", "*.pak", "*.iso", "build", "__pycache__", ".git"),
    )
    motive = make_schau521.normalisiere(json.loads(list_path.read_text(encoding="utf-8")))
    main_src = (stage / "pV76_main.cpp").read_text(encoding="utf-8")
    mk_src = (stage / "pV76.mk").read_text(encoding="utf-8")
    (stage / "schau521_motifs.h").write_text(make_schau521.motifs_header(motive), encoding="utf-8", newline="\n")
    (stage / "p521schau_main.cpp").write_text(make_schau521.apply_schau(main_src), encoding="utf-8", newline="\n")
    (stage / "p521schau.mk").write_text(make_schau521.schau_mk(mk_src, "pV76"), encoding="utf-8", newline="\n")
    shutil.copyfile(TOOL_DIR / "schau521.h", stage / "schau521.h")
    proof_src = (EMU / "scripts" / "qa_iso_visual_proof.py").read_text(encoding="utf-8")
    proof = make_schau521.patch_proof_lokal(proof_src, len(motive))
    (stage / "p521proof.py").write_text(proof, encoding="utf-8", newline="\n")
    print("STAGE OK %s Arm %s (%d Motive)" % (stage, arm, len(motive)))
    return 0

def run(tag, arm):
    assert PAK.is_file(), PAK
    stage = ARB / ("stage582-paar" + arm)
    assert stage.is_dir(), stage
    cmd = [
        "python", "-X", "utf8", str(EMU / "starte_lauf.py"), "slot_lauf",
        "--tag", tag, "--spur", "582", "--",
        "bash %s %s %s %s R" % (mnt(SH), mnt(stage), mnt(PAK), tag),
    ]
    print("STARTE:", " ".join(cmd), flush=True)
    r = subprocess.run(cmd, capture_output=True, text=True)
    print((r.stdout or "")[-2000:])
    print((r.stderr or "")[-2000:])
    print("RC", r.returncode)
    return r.returncode

def main():
    if sys.argv[1] == "build":
        return build(sys.argv[2])
    return run(sys.argv[2], sys.argv[3])

if __name__ == "__main__":
    sys.exit(main())
