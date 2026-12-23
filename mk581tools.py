# -*- coding: utf-8 -*-
"""581: Shell-Werkzeuge aus 579 ableiten (schau/iso_build/ship + INIs)."""
import pathlib

ARB = pathlib.Path(r"C:\Users\arnje\AppData\Local\Temp\asylheim-patches\581-innenraeume-hd")
SRC = pathlib.Path(r"C:\Users\arnje\AppData\Local\Temp\asylheim-patches\579-boden-strassen-hd")

def derive(srcname, dstname, repl):
    sh = (SRC / srcname).read_text(encoding="utf-8", errors="replace")
    for a, b in repl:
        assert a in sh, (srcname, a[:70])
        sh = sh.replace(a, b)
    assert "579" not in sh, [l for l in sh.splitlines() if "579" in l][:5]
    (ARB / dstname).write_bytes(sh.replace("\r\n", "\n").encode("utf-8"))
    print(dstname, len(sh))

derive("schau579.sh", "schau581.sh", [
    ("T579=/mnt/c/Users/arnje/AppData/Local/Temp/asylheim-patches/579-boden-strassen-hd",
     "T581=/mnt/c/Users/arnje/AppData/Local/Temp/asylheim-patches/581-innenraeume-hd"),
    ("$T579/", "$T581/"),
    ("stage-579$$", "stage-581$$"),
    ("579 Pin-Lauf", "581 Pin-Lauf"),
    ("PCSX2-579-DUMP.ini", "PCSX2-581-DUMP.ini"),
    ("PCSX2-579-R.ini", "PCSX2-581-R.ini"),
    ("PCSX2-579-K.ini", "PCSX2-581-K.ini"),
    ("hdliefer579", "hdliefer581"),
    ("disc579", "disc581"),
    ("SCHAU579_DONE", "SCHAU581_DONE"),
    ("579 arbeit", "581 arbeit"),
])
derive("iso_build579.sh", "iso_build581.sh", [
    ("stage-579$$", "stage-581$$"),
    ("disc579", "disc581"),
])
derive("ship579.sh", "ship581.sh", [
    ("SHIP579", "SHIP581"),
])
for mode in ["DUMP", "R", "K"]:
    t = (SRC / f"PCSX2-579-{mode}.ini").read_text(encoding="utf-8", errors="replace")
    t = t.replace("PCSX2-579", "PCSX2-581")
    (ARB / f"PCSX2-581-{mode}.ini").write_text(t, encoding="utf-8", newline="\n")
    print("ini", mode, len(t))
print("MK581TOOLS OK")
