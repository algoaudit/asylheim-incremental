"""569c: revert fog clamp 255->160 (mauve ground shift measured, band is adapter-base path).
Both mains, byte-exact. The 569 comment lines are kept as revert note.
"""
import pathlib
WT = pathlib.Path(r"G:\Arnold\VS-Code\Asylheim-PS2\worktrees\569")
pairs = [
    ("t->cv[k][0] = (uint8)(mr < 20 ? 20 : (mr > 255 ? 255 : mr)); // 569: Klemme 160 frisst B-Kanal im Vollnebel (sattgruenes Horizontband)",
     "t->cv[k][0] = (uint8)(mr < 20 ? 20 : (mr > 160 ? 160 : mr)); // 569c: Klemme bleibt 160 (255 = Mauve-Platten, 564-Befund; Horizontband kommt aus Adapter-Basis)",
     1),
    ("t->cv[k][1] = (uint8)(mg < 20 ? 20 : (mg > 255 ? 255 : mg));", "t->cv[k][1] = (uint8)(mg < 20 ? 20 : (mg > 160 ? 160 : mg));", 1),
    ("t->cv[k][2] = (uint8)(mb < 20 ? 20 : (mb > 255 ? 255 : mb));", "t->cv[k][2] = (uint8)(mb < 20 ? 20 : (mb > 160 ? 160 : mb));", 1),
    ("ccv[k][0] = (uint8)(mr < 20 ? 20 : (mr > 255 ? 255 : mr)); // 569: s. Klemme oben",
     "ccv[k][0] = (uint8)(mr < 20 ? 20 : (mr > 160 ? 160 : mr)); // 569c: s. Klemme oben", 1),
    ("ccv[k][1] = (uint8)(mg < 20 ? 20 : (mg > 255 ? 255 : mg));", "ccv[k][1] = (uint8)(mg < 20 ? 20 : (mg > 160 ? 160 : mg));", 1),
    ("ccv[k][2] = (uint8)(mb < 20 ? 20 : (mb > 255 ? 255 : mb));", "ccv[k][2] = (uint8)(mb < 20 ? 20 : (mb > 160 ? 160 : mb));", 1),
]
for name in ["play469_main.cpp", "pV30r_main.cpp"]:
    p = WT / name
    raw = p.read_bytes()
    for old, new, cnt in pairs:
        o, n = old.encode(), new.encode()
        assert raw.count(o) == cnt, (name, old[:50], raw.count(o))
        raw = raw.replace(o, n)
    p.write_bytes(raw)
    print(name, "ok")
print("PATCH569C OK")
