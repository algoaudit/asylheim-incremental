# -*- coding: utf-8 -*-
"""582: Shell-Werkzeuge aus 581 ableiten (schau/iso_build/ship + INIs)."""
import pathlib

ARB = pathlib.Path(r"C:\Users\arnje\AppData\Local\Temp\asylheim-patches\582-aussen-props-hd")
SRC = pathlib.Path(r"C:\Users\arnje\AppData\Local\Temp\asylheim-patches\581-innenraeume-hd")

def derive(srcname, dstname):
    sh = (SRC / srcname).read_text(encoding="utf-8", errors="replace")
    sh = sh.replace("581-innenraeume-hd", "582-aussen-props-hd").replace("581", "582")
    (ARB / dstname).write_bytes(sh.replace("\r\n", "\n").encode("utf-8"))
    print(dstname, len(sh))

derive("schau581.sh", "schau582.sh")
derive("iso_build581.sh", "iso_build582.sh")
derive("ship581.sh", "ship582.sh")
for mode in ["DUMP", "R", "K"]:
    t = (SRC / f"PCSX2-581-{mode}.ini").read_text(encoding="utf-8", errors="replace")
    t = t.replace("581", "582")
    (ARB / f"PCSX2-582-{mode}.ini").write_text(t, encoding="utf-8", newline="\n")
    print("ini", mode, len(t))
print("MK582TOOLS OK")
