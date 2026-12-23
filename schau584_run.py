# -*- coding: utf-8 -*-
"""584 Pin-Lauf-Treiber (slot_lauf): Schau-Stage je Arm bauen + Modus R laufen.

Aufruf:
  python -X utf8 schau582_run.py build <R|K>
  python -X utf8 schau582_run.py run <tag> <R|K>
R und K sind reine Code-Arme (V79-Export vs 584-Branch-Export), beide mit
INI-Modus R (ohne Texturersatz). Basis PAK WORLD572P.PAK wie V79.
Von schau582_run.py abgeleitet (pV79, WORLD572P).
"""
import json, os, pathlib, shutil, subprocess, sys

EMU = pathlib.Path(r"G:\Arnold\VS-Code\Asylheim-PS2\emulator")
TEMP = pathlib.Path(os.environ["TEMP"])
TOOL_DIR = TEMP / "asylheim-patches" / "521-schaufenster"
sys.path.insert(0, str(TOOL_DIR))
import make_schau521  # noqa: E402

ARB = TEMP / "asylheim-patches" / "584-hof-architektur-hd"
PAK = pathlib.Path(r"G:\Arnold\VS-Code\Asylheim-PS2\arbeit\572p\gen\WORLD572P.PAK")
SH = ARB / "schau584.sh"

def mnt(p):
    s = str(p).replace("\\", "/")
    return "/mnt/" + s[0].lower() + s[2:]

def src_of(arm):
    return ARB / ("584-rawR79" if arm == "R" else "584-rawK79")

def build(arm, list_path=None):
    stage = ARB / ("stage584-paar" + arm)
    list_path = pathlib.Path(list_path) if list_path else ARB / "pins584.json"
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
    main_src = (stage / "pV79_main.cpp").read_text(encoding="utf-8")
    mk_src = (stage / "pV79.mk").read_text(encoding="utf-8")
    (stage / "schau521_motifs.h").write_text(make_schau521.motifs_header(motive), encoding="utf-8", newline="\n")
    (stage / "p521schau_main.cpp").write_text(make_schau521.apply_schau(main_src), encoding="utf-8", newline="\n")
    (stage / "p521schau.mk").write_text(make_schau521.schau_mk(mk_src, "pV79"), encoding="utf-8", newline="\n")
    shutil.copyfile(TOOL_DIR / "schau521.h", stage / "schau521.h")
    proof_src = (EMU / "scripts" / "qa_iso_visual_proof.py").read_text(encoding="utf-8")
    proof = make_schau521.patch_proof_lokal(proof_src, len(motive))
    (stage / "p521proof.py").write_text(proof, encoding="utf-8", newline="\n")
    print("STAGE OK %s Arm %s (%d Motive)" % (stage, arm, len(motive)))
    return 0

def run(tag, arm):
    assert PAK.is_file(), PAK
    stage = ARB / ("stage584-paar" + arm)
    assert stage.is_dir(), stage
    cmd = [
        "python", "-X", "utf8", str(EMU / "starte_lauf.py"), "slot_lauf",
        "--tag", tag, "--spur", "584", "--",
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
        pins = pathlib.Path(sys.argv[3]) if len(sys.argv) > 3 else PINS584
        return build(sys.argv[2], pins)
    return run(sys.argv[2], sys.argv[3])

if __name__ == "__main__":
    sys.exit(main())
