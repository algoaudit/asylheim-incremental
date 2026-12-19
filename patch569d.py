"""569d: Horizontband fix — textured fog adapter against texture average.
Fog branch (pushTriViewTex + emitBoxTexQuad456Q): multiplier lerps from the
flat multiplier (lit/base) to hor/texAvg, so hz=1 lands on the horizon colour
on average instead of texel*hor/base. Clamp 255 only on the adapter path.
Byte-exact CRLF replacements, both mains, each asserted exactly once."""
import pathlib

WT = pathlib.Path(r"G:\Arnold\VS-Code\Asylheim-PS2\worktrees\569")
AVG = {0:(144,133,120), 1:(156,149,130), 2:(81,78,82), 3:(148,99,56), 4:(0,0,0),
       5:(142,102,80), 6:(104,93,68), 7:(164,156,139), 8:(44,66,35), 9:(107,112,104),
       10:(0,0,0), 11:(0,0,0), 12:(0,0,0), 13:(0,0,0), 14:(116,94,72)}
rows = []
for t in range(15):
    a = AVG[t]
    rows.append("{" + ",".join(("0.0f" if v == 0 else f"{128.0/v:.6f}f") for v in a) + "}")
TABLE = ("static const float texAvgInv569[15][3] = { // 569: 128/Texturmittel je TEX-ID (CC0-Basis); 0 = Alt-Formel\r\n"
         + ",\r\n".join("    " + r for r in rows) + "};\r\n")
ANCHOR_OLD = "static InvBase506 invBaseCache506[32];\r\n"
ANCHOR_NEW = ANCHOR_OLD + TABLE

def fogblock(ind):
    body = [
        "float hz = fogFactor(vz) * fogMul;",
        "int mr, mg, mb;",
        "int lim569 = 160;",
        "if (tex >= 0 && tex < 15 && texAvgInv569[tex][0] > 0.0f) { // 569: Ziel Horizont ueber Texturmittel",
        "    float omh = 1.0f - hz;",
        "    float fr = baseR > 0 ? (float)r * invBaseR : 128.0f;",
        "    float fg = baseG > 0 ? (float)g * invBaseG : 128.0f;",
        "    float fb = baseB > 0 ? (float)bl * invBaseB : 128.0f;",
        "    mr = (int)(fr * omh + (float)horR * texAvgInv569[tex][0] * hz + 0.5f);",
        "    mg = (int)(fg * omh + (float)horG * texAvgInv569[tex][1] * hz + 0.5f);",
        "    mb = (int)(fb * omh + (float)horB * texAvgInv569[tex][2] * hz + 0.5f);",
        "    lim569 = 255;",
        "} else {",
        "    float omh = 1.0f - hz;",
        "    float hr = r * omh + horR * hz;",
        "    float hg = g * omh + horG * hz;",
        "    float hb = bl * omh + horB * hz;",
        "    mr = baseR > 0 ? (int)(hr * invBaseR) : 128;",
        "    mg = baseG > 0 ? (int)(hg * invBaseG) : 128;",
        "    mb = baseB > 0 ? (int)(hb * invBaseB) : 128;",
        "}",
    ]
    return "".join(ind + ln + "\r\n" for ln in body)

def fogold(ind):
    body = [
        "float hz = fogFactor(vz) * fogMul;",
        "float omh = 1.0f - hz;",
        "float hr = r * omh + horR * hz;",
        "float hg = g * omh + horG * hz;",
        "float hb = bl * omh + horB * hz;",
        "int mr = baseR > 0 ? (int)(hr * invBaseR) : 128;",
        "int mg = baseG > 0 ? (int)(hg * invBaseG) : 128;",
        "int mb = baseB > 0 ? (int)(hb * invBaseB) : 128;",
    ]
    return "".join(ind + ln + "\r\n" for ln in body)

CLAMP_TEX_OLD = (
    "                t->cv[k][0] = (uint8)(mr < 20 ? 20 : (mr > 160 ? 160 : mr)); // 569c: Klemme bleibt 160 (255 = Mauve-Platten, 564-Befund; Horizontband kommt aus Adapter-Basis)\r\n"
    "                t->cv[k][1] = (uint8)(mg < 20 ? 20 : (mg > 160 ? 160 : mg));\r\n"
    "                t->cv[k][2] = (uint8)(mb < 20 ? 20 : (mb > 160 ? 160 : mb));\r\n")
CLAMP_TEX_NEW = (
    "                t->cv[k][0] = (uint8)(mr < 20 ? 20 : (mr > lim569 ? lim569 : mr)); // 569: Adapter-Pfad 255, sonst 160\r\n"
    "                t->cv[k][1] = (uint8)(mg < 20 ? 20 : (mg > lim569 ? lim569 : mg));\r\n"
    "                t->cv[k][2] = (uint8)(mb < 20 ? 20 : (mb > lim569 ? lim569 : mb));\r\n")
CLAMP_Q_OLD = (
    "            ccv[k][0] = (uint8)(mr < 20 ? 20 : (mr > 160 ? 160 : mr)); // 569c: s. Klemme oben\r\n"
    "            ccv[k][1] = (uint8)(mg < 20 ? 20 : (mg > 160 ? 160 : mg));\r\n"
    "            ccv[k][2] = (uint8)(mb < 20 ? 20 : (mb > 160 ? 160 : mb));\r\n")
CLAMP_Q_NEW = (
    "            ccv[k][0] = (uint8)(mr < 20 ? 20 : (mr > lim569 ? lim569 : mr)); // 569: s. Klemme oben\r\n"
    "            ccv[k][1] = (uint8)(mg < 20 ? 20 : (mg > lim569 ? lim569 : mg));\r\n"
    "            ccv[k][2] = (uint8)(mb < 20 ? 20 : (mb > lim569 ? lim569 : mb));\r\n")

for name in ("play469_main.cpp", "pV30r_main.cpp"):
    p = WT / name
    raw = p.read_bytes().decode("utf-8")
    pairs = [
        (ANCHOR_OLD, ANCHOR_NEW),
        (fogold(" " * 16), fogblock(" " * 16)),
        (CLAMP_TEX_OLD, CLAMP_TEX_NEW),
        (fogold(" " * 12), fogblock(" " * 12)),
        (CLAMP_Q_OLD, CLAMP_Q_NEW),
    ]
    for old, new in pairs:
        n = raw.count(old)
        assert n == 1, (name, old[:60].replace("\r", "\\r").replace("\n", "\\n"), n)
        raw = raw.replace(old, new)
    p.write_bytes(raw.encode("utf-8"))
    print(name, "569d ok")
print("patch569d applied")
