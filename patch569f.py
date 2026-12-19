"""569f: cache hor*texAvgInv per frame in goldVals506 (adapter cost cut)."""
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

HORTEX = ("static float horTex569[20][3]; // 569: hor x 128/Texturmittel, je Bild in goldVals506 gefuellt\r\n"
          "static int horTexKey569R = -1, horTexKey569G = -1, horTexKey569B = -1;\r\n")
ANCHOR_DECL = "static float gold506v, fogMul506v, lift506v;\r\n"
REFRESH = ("    if (horR != horTexKey569R || horG != horTexKey569G || horB != horTexKey569B) { // 569: einmal je Horizontwert\r\n"
           "        horTexKey569R = horR; horTexKey569G = horG; horTexKey569B = horB;\r\n"
           "        for (int t = 0; t < 20; t++) {\r\n"
           "            horTex569[t][0] = (float)horR * texAvgInv569[t][0];\r\n"
           "            horTex569[t][1] = (float)horG * texAvgInv569[t][1];\r\n"
           "            horTex569[t][2] = (float)horB * texAvgInv569[t][2];\r\n"
           "        }\r\n"
           "    }\r\n")
ANCHOR_OUT = "    *gold = gold506v; *fogMul = fogMul506v; *lift = lift506v;\r\n"

for name in ("play469_main.cpp", "pV30r_main.cpp"):
    p = WT / name
    raw = p.read_bytes().decode("utf-8")
    old_t = table(20)
    assert raw.count(old_t) == 1, (name, "table20", raw.count(old_t))
    raw = raw.replace(old_t, "")
    assert raw.count(ANCHOR_DECL) == 1, (name, "decl")
    raw = raw.replace(ANCHOR_DECL, old_t + HORTEX + ANCHOR_DECL)
    assert raw.count(ANCHOR_OUT) == 1, (name, "out")
    raw = raw.replace(ANCHOR_OUT, REFRESH + ANCHOR_OUT)
    for ch, nm in ((0, "horR"), (1, "horG"), (2, "horB")):
        old = f"(float){nm} * texAvgInv569[tex][{ch}] * hz"
        assert raw.count(old) == 2, (name, old, raw.count(old))
        raw = raw.replace(old, f"horTex569[tex][{ch}] * hz")
    p.write_bytes(raw.encode("utf-8"))
    print(name, "569f ok")
print("patch569f applied")
