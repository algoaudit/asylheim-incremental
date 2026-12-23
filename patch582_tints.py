# -*- coding: utf-8 -*-
"""582: Instance-Tints der Aussen-Props auf neutral ~128 + Briefkasten
(CPU-Boxen am Torweg) durch MAILBOX519-Mesh ersetzen. Beide Mains
identisch (582-Zeilen disjunkt zu 581-Tint-Zeilen) + feat_519b Tonnen-
palette. Aufruf: python -X utf8 patch582_tints.py [worktree-pfad]"""
import sys
from pathlib import Path

WT = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(__file__).with_name(WT) if False else Path(__file__).parent

N128 = "128, 128, 128"

def patch_main(p):
    raw = p.read_bytes()
    crlf = b"\r\n" in raw
    t = raw.decode("utf-8", errors="surrogateescape")
    n0 = t
    # TRASH_BIN-Tints (nur Tonnen-Zeilen, per Mesh-Kontext verankert)
    reps = [
        # Hof-Baenke aussen: blauer Tint 85/115/200
        ("1.4f, 1.4f, 1.3f, 85, 115, 200, 58.0f", "1.4f, 1.4f, 1.3f, 128, 128, 128, 58.0f"),
        # LAB522 Halle
        ("MESH_TRASH_BIN, 1.85f, -6.35f, 0.0f, 0.0f, 1.5f, 1.5f, 1.4f, 155, 105, 65, 30.0f",
         "MESH_TRASH_BIN, 1.85f, -6.35f, 0.0f, 0.0f, 1.5f, 1.5f, 1.4f, 128, 128, 128, 30.0f"),
        # LAB522 Werkstatt: gelber Tint
        ("MESH_TRASH_BIN, 2.4f, 6.1f, 0.0f, 0.0f, 1.5f, 1.5f, 1.4f, 240, 200, 70, 30.0f",
         "MESH_TRASH_BIN, 2.4f, 6.1f, 0.0f, 0.0f, 1.5f, 1.5f, 1.4f, 128, 128, 128, 30.0f"),
        # LAB522 aussen: Mint-Gruen
        ("MESH_TRASH_BIN, 2.9f, -9.3f, 0.0f, 0.5f, 1.5f, 1.5f, 1.4f, 100, 140, 100, 58.0f",
         "MESH_TRASH_BIN, 2.9f, -9.3f, 0.0f, 0.5f, 1.5f, 1.5f, 1.4f, 128, 128, 128, 58.0f"),
    ]
    for a, b in reps:
        c = t.count(a)
        assert c == 1, (p.name, a[:60], c)
        t = t.replace(a, b)
    # HYDRANT x2 (Tints nur in Hydrant-Zeilen)
    c = t.count("1.6f, 1.6f, 1.15f, 200, 150, 145, 58.0f")
    assert c == 2, (p.name, "hydrant", c)
    t = t.replace("1.6f, 1.6f, 1.15f, 200, 150, 145, 58.0f", "1.6f, 1.6f, 1.15f, 128, 128, 128, 58.0f")
    # UTILITY_BOX x2
    for a, b in [("1.2f, 1.2f, 1.0f, 185, 165, 110, 58.0f", "1.2f, 1.2f, 1.0f, 128, 128, 128, 58.0f"),
                 ("1.4f, 1.4f, 1.0f, 155, 160, 155, 58.0f", "1.4f, 1.4f, 1.0f, 128, 128, 128, 58.0f")]:
        c = t.count(a)
        assert c == 1, (p.name, a[:50], c)
        t = t.replace(a, b)
    # CONE x3 (gleiche Zeile 3x per Loop-Konstanten)
    c = t.count("1.3f, 1.3f, 1.3f, 215, 140, 105, 58.0f")
    assert c == 3, (p.name, "cone", c)
    t = t.replace("1.3f, 1.3f, 1.3f, 215, 140, 105, 58.0f", "1.3f, 1.3f, 1.3f, 128, 128, 128, 58.0f")
    # Briefkasten am Torweg: CPU-Boxen -> MAILBOX519-Mesh (Slot nach -Y:
    # CPU-Schlitz lag bei y-20.42, Mesh-Front +Y -> yaw pi)
    old = ("addBox(1.9f, -20.2f, 0.0f, 0.14f, 0.14f, 1.1f, makeColor(70, 74, 78));\r\n"
           "        addBox(1.9f, -20.2f, 0.85f, 0.55f, 0.4f, 0.45f, makeColor(190, 40, 36));\r\n"
           "        addBox(1.9f, -20.42f, 1.12f, 0.4f, 0.06f, 0.07f, makeColor(30, 30, 32));")
    new = ("addMeshInst(MESH_MAILBOX519, 1.9f, -20.2f, 0.0f, 3.14159f, 1.0f, 1.0f, 1.0f, 128, 128, 128, 30.0f); // 582 Briefkasten-Mesh statt CPU-Klotz (Front -Y wie Schlitz alt)")
    if crlf:
        assert t.count(old) == 1, (p.name, "mailbox-cpu", t.count(old))
        t = t.replace(old, new)
    else:
        old_lf = old.replace("\r\n", "\n")
        assert t.count(old_lf) == 1, (p.name, "mailbox-cpu-lf", t.count(old_lf))
        t = t.replace(old_lf, new)
    assert t != n0
    p.write_bytes(t.encode("utf-8", errors="surrogateescape"))
    print("patched", p.name, "bytes", len(raw), "->", p.stat().st_size)

def patch_519b(p):
    raw = p.read_bytes()
    t = raw.decode("utf-8", errors="surrogateescape")
    a = "{{125,125,125},{85,115,200},{155,105,65},{240,200,70}}"
    b = "{{128,128,128},{122,124,122},{132,130,128},{126,126,126}}"
    assert t.count(a) == 1, ("519b palette", t.count(a))
    t = t.replace(a, b)
    p.write_bytes(t.encode("utf-8", errors="surrogateescape"))
    print("patched", p.name)

if __name__ == "__main__":
    patch_main(WT / "play469_main.cpp")
    patch_main(WT / "pV30r_main.cpp")
    patch_519b(WT / "feat_519b.h")
    print("PATCH582 OK")
