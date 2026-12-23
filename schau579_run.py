# -*- coding: utf-8 -*-
"""579 Pin-Lauf-Treiber (slot_lauf): Stage bauen oder Modus-Lauf starten.

Aufruf:
  python -X utf8 schau579_run.py build <dump|paar>
  python -X utf8 schau579_run.py run <DUMP|R|K> <tag> <dump|paar>
Basis: Branch-HEAD 579 (579-rawK76-Export), PAK WORLD569.PAK.
Von schau570_run.py abgeleitet (pV66->pV76, Modi DUMP/R/K, spur 579).
"""
import json
import os
import pathlib
import shutil
import subprocess
import sys

EMU = pathlib.Path(r"G:\Arnold\VS-Code\Asylheim-PS2\emulator")
TEMP = pathlib.Path(os.environ["TEMP"])
TOOL_DIR = TEMP / "asylheim-patches" / "521-schaufenster"
sys.path.insert(0, str(TOOL_DIR))
import make_schau521  # noqa: E402

ARB = TEMP / "asylheim-patches" / "579-boden-strassen-hd"
SRC = ARB / "579-rawK76"
PAK = pathlib.Path(r"G:\Arnold\VS-Code\Asylheim-PS2\arbeit\569\gen\WORLD569.PAK")
SH = ARB / "schau579.sh"

def mnt(p):
    s = str(p).replace("\\", "/")
    return f"/mnt/{s[0].lower()}" + s[2:]

def inject_579_hook(proof_text: str) -> str:
    """Stage-Kopie: QA_TXDIR nach HOME-Aufbau einspeisen (wie 570)."""
    helper = '''

def _inject579(home):
    """579: Texturpaket ins isolierte HOME kopieren."""
    import shutil as _sh
    txdir = os.environ.get("QA_TXDIR", "")
    if txdir and os.path.isdir(txdir):
        dst = os.path.join(home, ".config", "PCSX2", "textures")
        _sh.copytree(txdir, dst, dirs_exist_ok=True)


'''
    anchor = "def patch_ini_text(text):"
    assert anchor in proof_text
    proof_text = proof_text.replace(anchor, helper + anchor, 1)
    call_anchor = "home = prepare_isolated_home("
    assert call_anchor in proof_text
    idx = proof_text.index(call_anchor) + len(call_anchor) - 1
    depth = 0
    pos = idx
    while pos < len(proof_text):
        ch = proof_text[pos]
        if ch == "(":
            depth += 1
        elif ch == ")":
            depth -= 1
            if depth == 0:
                break
        pos += 1
    assert depth == 0, "prepare-Aufruf nicht geschlossen gefunden"
    end = proof_text.index("\n", pos)
    proof_text = proof_text[: end + 1] + "    _inject579(home)\n" + proof_text[end + 1:]
    return proof_text

def build(welche: str) -> int:
    stage = ARB / f"stage579-{welche}"
    list_path = ARB / ("pins579dump.json" if welche == "dump" else "pins579.json")
    if stage.exists():
        def _rm(func, path, exc):
            os.chmod(path, 0o600)
            func(path)
        shutil.rmtree(stage, onexc=_rm)
    stage.mkdir(parents=True)
    shutil.copytree(
        SRC, stage, dirs_exist_ok=True,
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
    proof = inject_579_hook(proof)
    (stage / "p521proof.py").write_text(proof, encoding="utf-8", newline="\n")
    print(f"STAGE OK {stage} ({len(motive)} Motive)")
    return 0

def run(mode: str, tag: str, welche: str) -> int:
    assert PAK.is_file(), PAK
    stage = ARB / f"stage579-{welche}"
    assert stage.is_dir(), stage
    cmd = [
        "python", "-X", "utf8", str(EMU / "starte_lauf.py"), "slot_lauf",
        "--tag", tag, "--spur", "579", "--",
        f"bash {mnt(SH)} {mnt(stage)} {mnt(PAK)} {tag} {mode}",
    ]
    print("STARTE:", " ".join(cmd), flush=True)
    r = subprocess.run(cmd, capture_output=True, text=True)
    print((r.stdout or "")[-2000:])
    print((r.stderr or "")[-2000:])
    print("RC", r.returncode)
    return r.returncode

def main() -> int:
    if sys.argv[1] == "build":
        return build(sys.argv[2])
    return run(sys.argv[2], sys.argv[3], sys.argv[4])

if __name__ == "__main__":
    sys.exit(main())
