"""569e: extend texAvgInv569 to TEX_ROAD478 (18) + TEX_FIELD478 (19)."""
import pathlib

WT = pathlib.Path(r"G:\Arnold\VS-Code\Asylheim-PS2\worktrees\569")
AVG = {0:(144,133,120), 1:(156,149,130), 2:(81,78,82), 3:(148,99,56), 4:(0,0,0),
       5:(142,102,80), 6:(104,93,68), 7:(164,156,139), 8:(44,66,35), 9:(107,112,104),
       10:(0,0,0), 11:(0,0,0), 12:(0,0,0), 13:(0,0,0), 14:(116,94,72),
       15:(0,0,0), 16:(0,0,0), 17:(0,0,0), 18:(84,81,85), 19:(110,98,81)}

def table(n):
    rows = []
    for t in range(n):
        a = AVG[t]
        rows.append("{" + ",".join(("0.0f" if v == 0 else f"{128.0/v:.6f}f") for v in a) + "}")
    return (f"static const float texAvgInv569[{n}][3] = {{ // 569: 128/Texturmittel je TEX-ID (CC0-Basis); 0 = Alt-Formel\r\n"
            + ",\r\n".join("    " + r for r in rows) + "};\r\n")

for name in ("play469_main.cpp", "pV30r_main.cpp"):
    p = WT / name
    raw = p.read_bytes().decode("utf-8")
    old_t = table(15)
    assert raw.count(old_t) == 1, (name, "table15", raw.count(old_t))
    raw = raw.replace(old_t, table(20))
    old_b = "tex < 15 && texAvgInv569[tex][0]"
    assert raw.count(old_b) == 2, (name, "bounds", raw.count(old_b))
    raw = raw.replace(old_b, "tex < 20 && texAvgInv569[tex][0]")
    p.write_bytes(raw.encode("utf-8"))
    print(name, "569e ok")
print("patch569e applied")
