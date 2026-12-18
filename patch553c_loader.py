"""553c loader patch (both mains, byte-exact CRLF):
drawGable (pattern 50): apex u-position from the record glow byte
(128 = edge midpoint, +/-127 = edge ends scaled by hx), instead of
always at the box centre. Lets the generator place the gable apex at
the ridge crossing so both slopes meet the roof planes exactly.
"""
import pathlib

WT = pathlib.Path(r"G:\Arnold\VS-Code\Asylheim-PS2\worktrees\553c")
OLD1 = "        gpt(0.0f,b->hy,b->cen[2]+b->hz,C);"
NEW1 = "        float apexU553c=((int)b->glow-128)*b->hx/127.0f; // 553c: Giebelspitze an der Firstkreuzung (Generator kodiert Offset in glow)\r\n        gpt(apexU553c,b->hy,b->cen[2]+b->hz,C);"
OLD2 = "        float uvA[2]={-b->hx/tile,-z0/tile},uvB[2]={b->hx/tile,-z0/tile},uvC[2]={0.0f,-(b->cen[2]+b->hz)/tile};"
NEW2 = "        float uvA[2]={-b->hx/tile,-z0/tile},uvB[2]={b->hx/tile,-z0/tile},uvC[2]={apexU553c/tile,-(b->cen[2]+b->hz)/tile};"

for name in ("play469_main.cpp", "pV30r_main.cpp"):
    p = WT / name
    raw = p.read_bytes()
    text = raw.decode("utf-8")
    for old, new in ((OLD1, NEW1), (OLD2, NEW2)):
        n = text.count(old)
        assert n == 1, f"{name}: anchor count {n} :: {old[:60]!r}"
        text = text.replace(old, new)
    p.write_bytes(text.encode("utf-8"))
    print(f"{name}: PATCH553C OK")
