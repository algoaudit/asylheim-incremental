"""569g: fog span 60 -> 30 (full fog at 110 m instead of 140 m).
Mid-distance surfaces at 100-150 m were only partially fogged
(hz 0.26-1.0), leaving saturated texel patches at the horizon
strip (ortssued (400,198) (92,156,90)). Steeper span dissolves
them in every fog path (adapter, mesh, untextured) consistently.
Zwischenmessung Spanne 40: Streifen-Zaehler 743->536 (Spanne 30: 440)."""
import pathlib
WT = pathlib.Path(r"G:\Arnold\VS-Code\Asylheim-PS2\worktrees\569")
OLD = "static const float kFogSpan = 60.0f; // 80 m -> 140 m Vollnebel (RONNIE58-V58)\r\n"
NEW = "static const float kFogSpan = 30.0f; // 80 m -> 110 m Vollnebel (569: Mittelstreifen aufloesen)\r\n"
for name in ("play469_main.cpp", "pV30r_main.cpp"):
    p = WT / name
    raw = p.read_bytes().decode("utf-8")
    assert raw.count(OLD) == 1, (name, raw.count(OLD))
    raw = raw.replace(OLD, NEW)
    p.write_bytes(raw.encode("utf-8"))
    print(name, "569g ok")
print("patch569g applied")
