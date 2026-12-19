"""569i: untextured box fog gates open at 40 m (fogFactorMesh 40/25).
Strip clusters are untextured box faces (plate sides / texTop=-1
tops) at 45-80 m, gated by kFogStart=80 in bfog prepass,
emitBoxFlatQuad456 and emitViewTriFlat/pushTriView. Diagnostic
kFogStart=0 moved them to horizon colour; textured paths keep
the 80 m gate. fogFactorMesh: start 40 m, full fog at 65 m."""
import pathlib
WT = pathlib.Path(r"G:\Arnold\VS-Code\Asylheim-PS2\worktrees\569")
ANCHOR = ("    return f >= 1.0f ? kFogMax : f*f*(3.0f-2.0f*f); // RONNIE58-V58: Smoothstep wie V58 (Parallel-Linie linear verworfen)\r\n"
          "}\r\n")
ADD = ANCHOR + ("static inline float fogFactorMesh(float depth) { // 569i: Untexturiert-Nebel ab 40 m, Vollnebel 65 m\r\n"
                "    if (depth <= 40.0f) return 0.0f;\r\n"
                "    float f = (depth - 40.0f) * (1.0f / 25.0f);\r\n"
                "    return f >= 1.0f ? 1.0f : f*f*(3.0f-2.0f*f);\r\n"
                "}\r\n")
pairs = [
    ("        if (vz <= kFogStart) {\r\n            t->cv[k][0] = ur; t->cv[k][1] = ug; t->cv[k][2] = ub;\r\n",
     "        if (vz <= 40.0f) { // 569i\r\n            t->cv[k][0] = ur; t->cv[k][1] = ug; t->cv[k][2] = ub;\r\n"),
    ("if (vz > kFogStart) { bfog[i] = fogFactor(vz); anyBoxFog = true; }",
     "if (vz > 40.0f) { bfog[i] = fogFactorMesh(vz); anyBoxFog = true; } // 569i"),
    ("for (int k = 0; k < 4; k++) chz[k] = vs[k][2] > kFogStart ? fogFactor(vs[k][2]) : 0.0f;",
     "for (int k = 0; k < 4; k++) chz[k] = vs[k][2] > 40.0f ? fogFactorMesh(vs[k][2]) : 0.0f; // 569i"),
]
for name in ("play469_main.cpp", "pV30r_main.cpp"):
    p = WT / name
    raw = p.read_bytes().decode("utf-8")
    assert raw.count(ANCHOR) == 1, (name, "anchor", raw.count(ANCHOR))
    raw = raw.replace(ANCHOR, ADD)
    for old, new in pairs:
        assert raw.count(old) == 1, (name, old[:50], raw.count(old))
        raw = raw.replace(old, new)
    old_hz = "float hz = fogFactor(vz);"
    assert raw.count(old_hz) == 2, (name, "hz", raw.count(old_hz))
    raw = raw.replace(old_hz, "float hz = fogFactorMesh(vz); // 569i")
    p.write_bytes(raw.encode("utf-8"))
    print(name, "569i ok")
print("patch569i applied")
