#!/usr/bin/env python3
"""Verify: PS2-Grafik Pfeiler 71 Reitstall.

Prueft gta_ps2_gfx_reitstall_p71.h (genau 46
statische Boxen = 12 Stallgebaeude + 12
Paddock/Corral-Zaun + 9 Reitplatz + 13
Hof/Leuchten, 0 wallCols, 0 neue Texturen)
gegen den strengen 1:1-Massstab (Spieler
1,75 m): alle Soll-Hoehen je Gruppe,
Kompilat mit g++ (-std=c++98 -Wall -Wextra
-Werror -pedantic -O2, 0 Warnungen)
zeilengleich zur Tabelle, endliche
Koordinaten, harter Abstand >= 4,5 m jeder
Box-Kante zu jeder Strassenachse und
>= 5,5 m zur Gleisachse Typ 5 aus
hesepe_real_data.h, >= 3 m zu allen
Gebaeuden von dort, 0 3D-Ueberlappung mit
allen gescannten Bestands-Boxen aller
Grafik-Header, >= 25 m zu den Mittelpunkten
aller Bestands-Pfeiler (Datei-Zentroiden),
Footprint ausserhalb der Hallen-Ausschluss-
zone x[-45..45] y[-45..45], Klammerbilanz
und additive-only Einfuegung in
main_ps2.cpp, Boot-Hook VOR Spieler-Block
und vor Raumgitter, Idempotenz des
Apply-Skripts, Vorschau-bild und
Proportions-Audit (17/17, strict).

Exit 0 = alles gruen, 1 = mindestens ein Fehler.
"""

import hashlib
import importlib.util
import json
import math
import os
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent          # .../_test
POC = HERE.parent                               # .../poc-ps2
HEADER = POC / "gta_ps2_gfx_reitstall_p71.h"
MAIN = POC / "main_ps2.cpp"
APPLY = POC / "tools" / "apply_ps2_gfx_p71.py"
REAL = POC / "hesepe_real_data.h"
AUDIT = POC / "tools" / "audit_ps2_proportions.py"
PREVIEW = POC / "_preview" / "ps2_gfx_p71_reitstall_preview.png"

FAILURES = []
CHECKS = [0]


def check(cond, label, detail=""):
    CHECKS[0] += 1
    if cond:
        print("PASS  " + label + ("  " + detail if detail else ""))
    else:
        FAILURES.append(label + ("  " + detail if detail else ""))
        print("FAIL  " + label + ("  " + detail if detail else ""))
    return cond


def read(p):
    return p.read_text(encoding="latin-1")


def near(a, b, tol=1e-3):
    return abs(a - b) <= tol


# ---------------------------------------------------------------- Header
def parse_header():
    src = read(HEADER)
    macros = {}
    for m in re.finditer(r"#define\s+(\w+)\s+\(?(-?\d+)\)?", src):
        macros[m.group(1)] = int(m.group(2))
    rows = []
    for m in re.finditer(r"\{(P71_KIND_\w+),\s*(P71_PART_\w+),\s*([^}]+)\}", src):
        f = [x.strip() for x in m.group(3).split(",")]
        rows.append({
            "kind": macros[m.group(1)], "part": macros[m.group(2)],
            "x": float(f[0].rstrip("f")), "y": float(f[1].rstrip("f")),
            "cz": float(f[2].rstrip("f")), "hx": float(f[3].rstrip("f")),
            "hy": float(f[4].rstrip("f")), "hz": float(f[5].rstrip("f")),
            "r": int(f[6]), "g": int(f[7]), "b": int(f[8]),
            "tex": macros[f[9]], "glow": int(f[10]),
        })
    return src, macros, rows


def find_gxx():
    cands = []
    env = shutil.which("g++")
    if env:
        cands.append(env)
    for p in (r"C:\msys64\mingw64\bin\g++.exe",
              r"C:\msys64\ucrt64\bin\g++.exe",
              r"C:\msys64\usr\bin\g++.exe"):
        cands.append(p)
    for c in cands:
        if c and Path(c).is_file():
            return c
    return None


TU = r'''
#include <stdio.h>
#include "hesepe_real_data.h"
#include "gta_ps2_gfx_reitstall_p71.h"
static int mockCalls = 0;
static int mockAdd(void *ctx, float cx, float cy, float cz,
                   float hx, float hy, float hz,
                   int texId, int r, int g, int b, int glow) {
    (void)ctx; (void)cx; (void)cy; (void)cz; (void)hx; (void)hy;
    (void)hz; (void)texId; (void)r; (void)g; (void)b; (void)glow;
    mockCalls++;
    return mockCalls - 1;
}
int main(void) {
    int i;
    P71State st;
    P71Host host;
    const P71Def *one = 0;
    host.addBox = mockAdd;
    host.ctx = 0;
    printf("COUNT %d %d\n", p71BoxCount(), P71_BOX_COUNT);
    {
        int builtNow = p71Build(&st, &host);
        printf("BUILD %d %d %d\n", builtNow, mockCalls, st.builtBoxes);
    }
    printf("DEF %d %d %d\n", p71BoxDef(-1, &one), p71BoxDef(46, &one),
           p71BoxDef(0, &one));
    for (i = 0; i < P71_BOX_COUNT; i++) {
        const P71Def *d = &kP71Reitstall[i];
        printf("%d %d %.4f %.4f %.4f %.4f %.4f %.4f %d %d %d %d %d\n",
               d->kind, d->part, d->x, d->y, d->cz, d->hx, d->hy,
               d->hz, d->r, d->g, d->b, d->texId, d->glow);
    }
    return 0;
}
'''


def compile_and_dump(tmpdir):
    gxx = find_gxx()
    if not check(gxx is not None, "g++ gefunden"):
        return None
    src = Path(tmpdir) / "p71_tu.cpp"
    exe = Path(tmpdir) / "p71_tu.exe"
    src.write_text(TU, encoding="latin-1")
    cmd = [gxx, "-std=c++98", "-Wall", "-Wextra", "-Werror",
           "-pedantic", "-O2", "-I", str(POC), str(src), "-o", str(exe)]
    env = dict(os.environ)
    env["PATH"] = str(Path(gxx).resolve().parent) + os.pathsep + \
        env.get("PATH", "")
    p = subprocess.run(cmd, capture_output=True, text=True, env=env)
    check(p.returncode == 0 and p.stdout == "" and p.stderr == "",
          "g++ -std=c++98 -Wall -Wextra -Werror -pedantic -O2 (0 Warnungen)",
          ("rc=%d out=%r err=%r" % (p.returncode, p.stdout[:200],
                                    p.stderr[:400])))
    if p.returncode != 0:
        return None
    q = subprocess.run([str(exe)], capture_output=True, text=True,
                       env=env)
    if not check(q.returncode == 0, "Kompilat laeuft", q.stderr[:200]):
        return None
    lines = q.stdout.strip().splitlines()
    head = lines[:3]
    rows = []
    for ln in lines[3:]:
        f = ln.split()
        rows.append({"kind": int(f[0]), "part": int(f[1]),
                     "x": float(f[2]), "y": float(f[3]),
                     "cz": float(f[4]), "hx": float(f[5]),
                     "hy": float(f[6]), "hz": float(f[7]),
                     "r": int(f[8]), "g": int(f[9]), "b": int(f[10]),
                     "tex": int(f[11]), "glow": int(f[12])})
    return head, rows


# ---------------------------------------------------------------- Geo
def parse_roads():
    src = read(REAL)
    block = src.split("kHesepeRoads[] = {", 1)[1].split("kNumHesepeRoads", 1)[0]
    roads = []
    for m in re.finditer(r"\{(\d+),\s*(-?\d+),\s*(-?\d+),\s*(-?\d+),"
                         r"\s*(-?\d+),\s*(\d+),", block):
        roads.append(tuple(int(x) for x in m.groups()))
    return roads


def parse_buildings():
    src = read(REAL)
    block = src.split("kHesepeBuildings[] = {", 1)[1].split(
        "kNumHesepeBuildings", 1)[0]
    out = []
    for m in re.finditer(r"\{([^}]+)\}", block):
        f = [x.strip().rstrip("f") for x in m.group(1).split(",")]
        if len(f) < 6:
            continue
        try:
            x, y, w, d, h, yaw = (float(f[0]), float(f[1]), float(f[2]),
                                  float(f[3]), float(f[4]), float(f[5]))
        except ValueError:
            continue
        c = abs(math.cos(math.radians(yaw)))
        s = abs(math.sin(math.radians(yaw)))
        ex = (c * w + s * d) / 2.0
        ey = (s * w + c * d) / 2.0
        out.append((x - ex, x + ex, y - ey, y + ey, 0.0, h))
    return out


def split_top(inner):
    parts, depth, in_str, cur = [], 0, False, []
    i = 0
    while i < len(inner):
        ch = inner[i]
        if in_str:
            cur.append(ch)
            if ch == "\\" and i + 1 < len(inner):
                cur.append(inner[i + 1]); i += 2; continue
            if ch == '"':
                in_str = False
        elif ch == '"':
            in_str = True; cur.append(ch)
        elif ch in "([{":
            depth += 1; cur.append(ch)
        elif ch in ")]}":
            depth -= 1; cur.append(ch)
        elif ch == "," and depth == 0:
            parts.append("".join(cur).strip()); cur = []
        else:
            cur.append(ch)
        i += 1
    parts.append("".join(cur).strip())
    return parts


def num_of(tok, macros):
    tok = tok.strip()
    if tok in macros:
        return float(macros[tok])
    t = tok.rstrip("fF")
    try:
        return float(t)
    except ValueError:
        return None


def scan_pillars():
    """Alle Bestands-Boxen mappendefinierter Tabellen + Punkte."""
    boxes = []
    points = []
    files = sorted(POC.glob("gta_ps2_gfx_*.h")) + \
        sorted(POC.glob("gta_hesepe_*.h"))
    for path in files:
        if path.name == HEADER.name:
            continue
        src = read(path)
        macros = {}
        for m in re.finditer(r"#define\s+(\w+)\s+\(?(-?\d+(?:\.\d+)?)\)?", src):
            try:
                macros[m.group(1)] = float(m.group(2))
            except ValueError:
                pass
        structs = {}
        for m in re.finditer(r"struct\s+(\w+)\s*\{(.*?)\};", src, re.S):
            fields = []
            for line in m.group(2).splitlines():
                line = re.sub(r"//.*", "", line).strip()
                if not line or line.startswith("#"):
                    continue
                for decl in line.rstrip(";").split(","):
                    mm = re.search(r"([A-Za-z_]\w*)\s*(?:\[\d*\])?$",
                                   decl.strip())
                    if mm:
                        fields.append(mm.group(1))
            structs[m.group(1)] = fields
        for m in re.finditer(r"static\s+const\s+(\w+)\s+\w+\s*"
                             r"(?:\[[^\]]*\])?\s*=\s*\{", src):
            fields = structs.get(m.group(1))
            if not fields:
                continue
            start = m.end()
            depth, i = 1, start
            while i < len(src) and depth:
                if src[i] == "{":
                    depth += 1
                elif src[i] == "}":
                    depth -= 1
                i += 1
            body = src[start:i - 1]
            for rm in re.finditer(r"\{[^{}]*\}", body, re.S):
                vals = split_top(rm.group(0)[1:-1])
                if len(vals) != len(fields):
                    continue
                d = dict(zip(fields, vals))

                def get(*names):
                    for n in names:
                        if n in d:
                            v = num_of(d[n], macros)
                            if v is not None:
                                return v
                    return None

                x = get("x", "cx")
                y = get("y", "cy")
                if x is None or y is None:
                    continue
                cz = get("cz", "z")
                hx = get("hx")
                hy = get("hy")
                hz = get("hz")
                if None in (cz, hx, hy, hz):
                    points.append((path.name, x, y))
                else:
                    boxes.append((path.name,
                                  (x - hx, x + hx, y - hy, y + hy,
                                   cz - hz, cz + hz)))
    return boxes, points


def sweep_site_window():
    """Roh-Sweep: Zahlenpaar im Baufeld in fremden Headern."""
    hits = []
    for path in sorted(POC.glob("gta_ps2_gfx_*.h")) + \
            sorted(POC.glob("gta_hesepe_*.h")):
        if path.name == HEADER.name:
            continue
        src = read(path)
        for rm in re.finditer(r"\{[^{}]*\}", src, re.S):
            nums = []
            for tok in split_top(rm.group(0)[1:-1]):
                v = num_of(tok, {})
                nums.append(v)
            for a, b in zip(nums, nums[1:]):
                if a is None or b is None:
                    continue
                if (-160.0 <= a <= -120.0 and -192.0 <= b <= -164.0) or \
                   (-160.0 <= b <= -120.0 and -192.0 <= a <= -164.0):
                    hits.append((path.name, a, b))
                    break
    return hits


def aabb(row):
    return (row["x"] - row["hx"], row["x"] + row["hx"],
            row["y"] - row["hy"], row["y"] + row["hy"],
            row["cz"] - row["hz"], row["cz"] + row["hz"])


def overlap2d(a, b):
    return not (a[1] <= b[0] or b[1] <= a[0] or a[3] <= b[2] or
                b[3] <= a[2])


def overlap3d(a, b):
    return overlap2d(a, b) and not (a[5] <= b[4] or b[5] <= a[4])


def gap2d(a, b):
    dx = max(b[0] - a[1], a[0] - b[1], 0.0)
    dy = max(b[2] - a[3], a[2] - b[3], 0.0)
    return math.hypot(dx, dy)


def pt_seg(px, py, x1, y1, x2, y2):
    dx, dy = x2 - x1, y2 - y1
    L = dx * dx + dy * dy
    t = 0.0 if L == 0 else max(0.0, min(1.0, ((px - x1) * dx +
                                             (py - y1) * dy) / L))
    return math.hypot(px - (x1 + t * dx), py - (y1 + t * dy))


def seg_intersect(p1, p2, p3, p4):
    def orient(a, b, c):
        v = (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0])
        if abs(v) < 1e-12:
            return 0
        return 1 if v > 0 else -1

    def on(a, b, c):
        return (min(a[0], c[0]) - 1e-9 <= b[0] <= max(a[0], c[0]) + 1e-9
                and min(a[1], c[1]) - 1e-9 <= b[1] <= max(a[1], c[1]) + 1e-9)

    o1, o2 = orient(p1, p2, p3), orient(p1, p2, p4)
    o3, o4 = orient(p3, p4, p1), orient(p3, p4, p2)
    if o1 != o2 and o3 != o4:
        return True
    return ((o1 == 0 and on(p1, p3, p2)) or (o2 == 0 and on(p1, p4, p2))
            or (o3 == 0 and on(p3, p1, p4)) or (o4 == 0 and on(p3, p2, p4)))


def seg_seg(px1, py1, px2, py2, qx1, qy1, qx2, qy2):
    if seg_intersect((px1, py1), (px2, py2), (qx1, qy1), (qx2, qy2)):
        return 0.0
    return min(pt_seg(px1, py1, qx1, qy1, qx2, qy2),
               pt_seg(px2, py2, qx1, qy1, qx2, qy2),
               pt_seg(qx1, qy1, px1, py1, px2, py2),
               pt_seg(qx2, qy2, px1, py1, px2, py2))


def seg_rect_dist(seg, r):
    _, x1, y1, x2, y2 = seg[0], seg[1], seg[2], seg[3], seg[4]
    for (px, py) in ((x1, y1), (x2, y2)):
        if r[0] <= px <= r[1] and r[2] <= py <= r[3]:
            return 0.0
    edges = ((r[0], r[2], r[1], r[2]), (r[1], r[2], r[1], r[3]),
             (r[1], r[3], r[0], r[3]), (r[0], r[3], r[0], r[2]))
    return min(seg_seg(x1, y1, x2, y2, ex1, ey1, ex2, ey2)
               for (ex1, ey1, ex2, ey2) in edges)


def pt_rect_dist(px, py, r):
    dx = max(r[0] - px, 0.0, px - r[1])
    dy = max(r[2] - py, 0.0, py - r[3])
    return math.hypot(dx, dy)


def z0(r):
    return r["cz"] - r["hz"]


def z1(r):
    return r["cz"] + r["hz"]


def one(rows, kind, part):
    hit = [r for r in rows if r["kind"] == kind and r["part"] == part]
    return hit[0] if len(hit) == 1 else None


def zr(rows, kind, part, lo, hi):
    r = one(rows, kind, part)
    return r is not None and near(z0(r), lo) and near(z1(r), hi)


def geometry_checks(rows, roads, buildings, pboxes, ppoints, sweep):
    check(len(rows) == 46, "Genau 46 Boxen (P71_BOX_COUNT)",
          "tab=%d" % len(rows))
    finite = all(math.isfinite(r[k]) for r in rows
                 for k in ("x", "y", "cz", "hx", "hy", "hz"))
    halves = all(r["hx"] > 0 and r["hy"] > 0 and r["hz"] > 0 for r in rows)
    cols = all(0 <= r["r"] <= 255 and 0 <= r["g"] <= 255
               and 0 <= r["b"] <= 255 for r in rows)
    check(finite and halves and cols,
          "Endliche Masse, Halbmase > 0, Farben 0..255")
    check(all(r["tex"] in (0, 3, 9, -1) for r in rows),
          "Nur Bestand-Texturen (0/3/9/flach), 0 neue Texturen",
          "tex=%s" % sorted(set(r["tex"] for r in rows)))
    groups = [sum(1 for r in rows if r["kind"] == k) for k in range(4)]
    check(groups == [12, 12, 9, 13], "Gruppen 12+12+9+13",
          "gruppen=%s" % groups)
    glow_n = sum(1 for r in rows if r["glow"] == 1)
    check(glow_n == 2, "2 Leuchtflaechen (glow=1)", "glow=%d" % glow_n)

    A, B, C, D = 0, 1, 2, 3
    # Stall: Waende 0..3,40, Dach 3,40..4,40 + First bis 5,20,
    # Heubodenklappe 2,20..3,20, offene Boxtuer, Heuballen.
    ok = all(zr(rows, A, p, 0.0, 3.40) for p in (0, 1, 2, 3, 4, 5, 6))
    ok = ok and zr(rows, A, 7, 3.40, 4.40) and zr(rows, A, 8, 4.40, 5.20)
    ok = ok and zr(rows, A, 9, 2.20, 3.20) and zr(rows, A, 10, 0.10, 2.00)
    ok = ok and zr(rows, A, 11, 0.0, 0.90)
    # 3 offene Boxtore: Frontsegmente lassen 3 Luecken je 2,20 m.
    fronts = sorted(
        (one(rows, A, p) for p in (3, 4, 5, 6)),
        key=lambda r: r["x"] if r else 0.0)
    gaps_ok = len(fronts) == 4 and all(f is not None for f in fronts)
    if gaps_ok:
        edges = []
        for f in fronts:
            edges.append((round(f["x"] - f["hx"], 2),
                          round(f["x"] + f["hx"], 2)))
        gaps_ok = edges == [(-146.70, -144.70), (-142.50, -141.10),
                            (-138.90, -137.50), (-135.30, -133.30)]
        widths = [round(edges[i + 1][0] - edges[i][1], 2)
                  for i in range(3)]
        gaps_ok = gaps_ok and widths == [2.20, 2.20, 2.20]
    check(ok and gaps_ok,
          "Stall 1:1 (Waende 0..3,40, 3 Boxtore je 2,20 m offen, "
          "Dach/First bis 5,20, Heubodenklappe, Heuballen)",
          "frontkanten=%s" % (
              [(round(f["x"] - f["hx"], 2), round(f["x"] + f["hx"], 2))
               for f in fronts] if len(fronts) == 4 else fronts))
    # Paddock: 2-lagige Schienen, Pfosten 0..1,36, Corral-Schienen.
    ok = True
    for p in (0, 2, 4):
        ok = ok and zr(rows, B, p, 1.15, 1.29)
    for p in (1, 3, 5):
        ok = ok and zr(rows, B, p, 0.55, 0.69)
    for p in (6, 7, 8):
        ok = ok and zr(rows, B, p, 0.0, 1.36)
    for p in (9, 10, 11):
        ok = ok and zr(rows, B, p, 1.00, 1.14)
    check(ok, "Paddock/Corral 1:1 (Schienen oben 1,15..1,29, "
              "unten 0,55..0,69, Pfosten 0..1,36, "
              "Corral 1,00..1,14)")
    # Reitplatz: Platte 0..0,12, Bretter 0,12..0,32, Staender
    # 0,12..1,52, Stangen 1,18..1,30 und 0,62..0,74.
    ok = zr(rows, C, 0, 0.0, 0.12)
    for p in (1, 2, 3, 4):
        ok = ok and zr(rows, C, p, 0.12, 0.32)
    for p in (5, 6):
        ok = ok and zr(rows, C, p, 0.12, 1.52)
    ok = ok and zr(rows, C, 7, 1.18, 1.30) and zr(rows, C, 8, 0.62, 0.74)
    stds = [one(rows, C, p) for p in (5, 6)]
    ok = ok and all(s is not None and near(s["x"], -154.0)
                    for s in stds)
    borders = [one(rows, C, p) for p in (1, 2, 3, 4)]
    ok = ok and all(b is not None and b["r"] >= 240 and b["g"] >= 240
                    and b["b"] >= 238 for b in borders)
    check(ok, "Reitplatz/Sprung 1:1 (Platte 0..0,12, weisse "
              "Bretter 0,12..0,32, Staender 0,12..1,52, "
              "2 Stangen zwischen den Staendern)")
    # Hof: Aufstiegshilfe gestuft, 2 Traenken, Schuppen, Mist,
    # 2 Leuchten Mast 0..3,00 + Kopf 3,00..3,22 glow.
    ok = zr(rows, D, 0, 0.0, 0.44) and zr(rows, D, 1, 0.44, 0.78)
    for p in (2, 3):
        ok = ok and zr(rows, D, p, 0.0, 0.50)
    ok = ok and zr(rows, D, 4, 0.0, 2.20) and zr(rows, D, 5, 2.20, 2.40)
    ok = ok and zr(rows, D, 6, 0.15, 1.85)
    ok = ok and zr(rows, D, 7, 0.0, 0.50) and zr(rows, D, 8, 0.50, 0.96)
    posts = [r for r in rows if r["kind"] == D and r["part"] == 9]
    heads = [r for r in rows if r["kind"] == D and r["part"] == 10]
    ok = ok and len(posts) == 2 and len(heads) == 2
    ok = ok and all(near(z0(p), 0.0) and near(z1(p), 3.00)
                    for p in posts)
    ok = ok and all(near(z0(h), 3.00) and near(z1(h), 3.22)
                    and h["glow"] == 1 for h in heads)
    check(ok, "Hof 1:1 (Aufstiegshilfe 0..0,44..0,78, 2 Traenken "
              "0..0,50, Schuppen bis 2,40, Mist 0..0,50..0,96, "
              "2 Leuchten Mast 0..3,00 Kopf 3,00..3,22 glow)")

    # Intra-Disjunktheit (Beruehren erlaubt, Volumen-Overlap nicht).
    bad_in = []
    for i in range(len(rows)):
        for j in range(i + 1, len(rows)):
            a, b = aabb(rows[i]), aabb(rows[j])
            ax = min(a[1], b[1]) - max(a[0], b[0])
            ay = min(a[3], b[3]) - max(a[2], b[2])
            az = min(a[5], b[5]) - max(a[4], b[4])
            if ax > 2e-4 and ay > 2e-4 and az > 2e-4:
                bad_in.append((i, j))
    check(not bad_in, "Eigene 46 Boxen volumendisjunkt",
          "treffer=%s" % bad_in[:5])

    # Harter Abstand zu allen Achsen (Strassen + Gleis Typ 5).
    check(len(roads) == 154, "154 Achsen-Segmente aus Real-Daten",
          "seg=%d" % len(roads))
    rects = [aabb(r) for r in rows]

    def mindist(segs):
        best, who = 1e18, None
        for i, rc in enumerate(rects):
            for s in segs:
                d = seg_rect_dist(s, rc)
                if d < best:
                    best, who = d, (i, s)
        return best, who

    d_all, who_all = mindist(roads)
    check(d_all >= 4.5,
          "Abstand zu Strassenachsen >= 4,5 m (Kante, alle 154)",
          "min=%.3f m box=%s segtyp=%s" % (d_all, who_all[0],
                                           who_all[1][0]))
    gleis = [s for s in roads if s[0] == 5]
    d_gl, who_gl = mindist(gleis)
    check(d_gl >= 5.5,
          "Abstand zur Gleisachse Typ 5 >= 5,5 m",
          "min=%.3f m box=%s" % (d_gl, who_gl[0]))

    # Gebaeude: 0 3D-Overlap (yaw-konservativ), Abstand >= 3 m.
    check(len(buildings) == 219, "219 Gebaeude aus Real-Daten",
          "geb=%d" % len(buildings))
    bad_b, gap_b = [], 1e18
    for i, rc in enumerate(rects):
        for gb in buildings:
            if overlap3d(rc, gb):
                bad_b.append(i)
            gap_b = min(gap_b, gap2d(rc, gb))
    check(not bad_b and gap_b >= 3.0,
          "0 Ueberlappung und >= 3 m Abstand zu allen Gebaeuden",
          "treffer=%s min_abstand=%.2f m" % (sorted(set(bad_b))[:6], gap_b))

    # Pfeiler: 0 3D-Overlap mit allen gescannten Bestands-Boxen.
    check(len(pboxes) >= 1200, "Bestands-Scan vollstaendig",
          "boxen=%d punkte=%d" % (len(pboxes), len(ppoints)))
    bad_p = []
    for i, rc in enumerate(rects):
        for (fname, ob) in pboxes:
            if overlap3d(rc, ob):
                bad_p.append((i, fname))
                break
    check(not bad_p, "0 Ueberlappung mit allen Bestands-Pfeilerboxen",
          "treffer=%s" % bad_p[:5])
    pmin = 1e18
    for (_, px, py) in ppoints:
        for rc in rects:
            pmin = min(pmin, pt_rect_dist(px, py, rc))
    check(pmin > 1.0, "Dynamik-Punkte bleiben fern vom Bauplatz",
          "min=%.2f m ueber %d Punkte" % (pmin, len(ppoints)))
    check(not sweep,
          "Roh-Sweep: kein Bestands-Code im Baufeld x[-160..-120] "
          "y[-192..-164]", "treffer=%s" % sweep[:5])

    # Pfeiler-Zentren (Datei-Zentroiden der Bestands-Header):
    # >= 25 m vom Bauplatz-Mittelpunkt und von jeder Box-Kante.
    from collections import defaultdict
    by_file = defaultdict(list)
    for (fname, ob) in pboxes:
        by_file[fname].append(((ob[0] + ob[1]) / 2.0,
                               (ob[2] + ob[3]) / 2.0))
    centers = []
    for fname in sorted(by_file):
        pts = by_file[fname]
        centers.append((fname,
                        sum(p[0] for p in pts) / len(pts),
                        sum(p[1] for p in pts) / len(pts)))
    site_cx = sum(r["x"] for r in rows) / len(rows)
    site_cy = sum(r["y"] for r in rows) / len(rows)
    d_center = min(math.hypot(site_cx - x, site_cy - y)
                   for (_, x, y) in centers)
    d_edge = 1e18
    who_edge = None
    for (fname, x, y) in centers:
        for i, rc in enumerate(rects):
            d = pt_rect_dist(x, y, rc)
            if d < d_edge:
                d_edge, who_edge = d, (fname, i)
    check(d_center >= 25.0 and d_edge >= 25.0,
          ">= 25 m zu allen Pfeiler-Zentren (P1-P68)",
          "zentrum=%.2f m kante=%.2f m (%s box=%d) ueber %d Zentren"
          % (d_center, d_edge, who_edge[0], who_edge[1], len(centers)))
    print("INFO  Bauplatz-Mitte=(%.2f,%.2f) min_strasse=%.3f m "
          "min_gleis=%.3f m min_gebaeude=%.2f m "
          "min_pfeilerzentrum=%.2f m min_pfeilerkante=%.2f m"
          % (site_cx, site_cy, d_all, d_gl, gap_b, d_center, d_edge))

    # Hallen-Ausschlusszone: jede Box ausserhalb x[-45,45] y[-45,45].
    hall = (-45.0, 45.0, -45.0, 45.0, 0.0, 1e9)
    bad_h = [i for i, rc in enumerate(rects) if overlap2d(rc, hall)]
    check(not bad_h, "Footprint ausserhalb Hallen-Ausschlusszone",
          "treffer=%s" % bad_h[:5])


# ---------------------------------------------------------------- Main
def strip_code(src):
    # Zaehl-Lexik in einem Durchlauf: Kommentare, Strings, Zeichen-
    # und Roh-Strings werden leer ersetzt, Klammern darin zaehlen nie.
    out = []
    i, n = 0, len(src)
    while i < n:
        ch = src[i]
        nxt = src[i + 1] if i + 1 < n else ""
        if ch == "R" and nxt == '"':
            j = i + 2
            while j < n and src[j] != "(" and src[j] not in ' \t\r\n"':
                j += 1
            if j < n and src[j] == "(":
                end = ")" + src[i + 2:j] + '"'
                k = src.find(end, j + 1)
                out.append(" ")
                i = n if k < 0 else k + len(end)
                continue
        if ch == "/" and nxt == "/":
            i += 2
            while i < n:
                c = src[i]
                if c == "\n":
                    break
                if c == "\\" and i + 1 < n and src[i + 1] == "\n":
                    i += 2
                    continue
                if c == "\\" and i + 2 < n and src[
                        i + 1] == "\r" and src[i + 2] == "\n":
                    i += 3
                    continue
                i += 1
            out.append(" ")
            continue
        if ch == "/" and nxt == "*":
            j = src.find("*/", i + 2)
            seg = src[i:] if j < 0 else src[i:j + 2]
            out.append(" ")
            out.append("\n" * seg.count("\n"))
            i = n if j < 0 else j + 2
            continue
        if ch == '"':
            i += 1
            while i < n:
                c = src[i]
                if c == "\\":
                    i += 2
                    continue
                if c == '"':
                    i += 1
                    break
                if c == "\n":
                    break
                i += 1
            out.append(" ")
            continue
        if ch == "'":
            prev = src[i - 1] if i > 0 else ""
            nxtc = src[i + 1] if i + 1 < n else ""
            if prev.isdigit() and nxtc.isdigit():
                out.append(ch)
                i += 1
                continue
            j = i + 1
            ok = False
            while j < n:
                c = src[j]
                if c == "\\":
                    j += 2
                    continue
                if c == "'":
                    ok = True
                    j += 1
                    break
                if c == "\n":
                    break
                j += 1
            if ok:
                out.append(" ")
                i = j
                continue
            out.append(ch)
            i += 1
            continue
        out.append(ch)
        i += 1
    return "".join(out)


def load_apply():
    spec = importlib.util.spec_from_file_location(
        "apply_ps2_gfx_p71", str(APPLY))
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def own_segments(app, eol):
    return (eol + app.INCLUDE_LINE,
            app.ADAPTER_BLOCK.replace("\n", eol) + eol,
            app.CALL_BOOT.replace("\n", eol))


def derive_base(src):
    # Basis strikt aus dem Live-Stand: exakt die drei eigenen
    # Segmente des Apply-Skripts herausloesen (je genau einmal).
    app = load_apply()
    n_crlf = src.count("\r\n")
    eols = ("\r\n", "\n") if n_crlf >= (src.count("\n") - n_crlf) \
        else ("\n", "\r\n")
    for eol in eols:
        segs = own_segments(app, eol)
        if tuple(src.count(s) for s in segs) == (1, 1, 1):
            base = src
            for seg in segs:
                base = base.replace(seg, "", 1)
            return base, segs
    return None, own_segments(app, eols[0])


def is_subsequence(needle_lines, hay_lines):
    it = iter(hay_lines)
    for ln in needle_lines:
        for hl in it:
            if hl == ln:
                break
        else:
            return False
    return True


def main_checks():
    # Binaer lesen: Die Basisdatei mischt CRLF mit Einzelfaellen,
    # Textmodus wuerde Zeilen in String-Literalen falsch zerlegen.
    src = MAIN.read_bytes().decode("latin-1")
    code = strip_code(src)
    for a, b in (("{", "}"), ("[", "]")):
        check(code.count(a) == code.count(b),
              "Klammerbilanz %s%s" % (a, b),
              "%d vs %d" % (code.count(a), code.count(b)))
    pristine, segs = derive_base(src)
    seg_counts = [src.count(s) for s in segs]
    check(pristine is not None and seg_counts == [1, 1, 1],
          "Eigene Segmente exakt je einmal isoliert",
          "treffer=%s" % seg_counts)
    if pristine is not None:
        pcode = strip_code(pristine)
        bal = code.count("(") - code.count(")")
        pbal = pcode.count("(") - pcode.count(")")
        check(bal == pbal, "Klammerbilanz () wie Basis (Delta 0)",
              "patch=%d basis=%d" % (bal, pbal))
        plines = pristine.split("\n")
        slines = src.split("\n")
        check(is_subsequence(plines, slines),
              "Nur additive Einfuegungen (0 geloescht)",
              "basis=%d zeilen, patch=%d zeilen"
              % (len(plines), len(slines)))
    else:
        check(False, "Klammerbilanz () wie Basis (Delta 0)",
              "Basis-Isolierung fehlgeschlagen")
        check(False, "Nur additive Einfuegungen (0 geloescht)",
              "Basis-Isolierung fehlgeschlagen")
    check(src.count('#include "gta_ps2_gfx_reitstall_p71.h"') == 1,
          "Include reitstall_p71 genau einmal")
    check("// GTA-PS2-GFX-P71-REITSTALL HOOK" in src,
          "Marker GTA-PS2-GFX-P71-REITSTALL gesetzt")
    check("static void p71BootHook() {" in src,
          "p71BootHook Definition vorhanden")
    check("numCpuBoxes + P71_BOX_COUNT + 2 > MAX_CPU_BOXES" in src,
          "Pool-Wache MAX_CPU_BOXES im Adapter")
    parts = src.split("GTA-PS2-GFX-P71-REITSTALL HOOK: "
                      "Reitstall (Adapter)", 1)
    blk = parts[1].split("// ---- GTA-PS2-GFX-P67-WINDMUEHLE", 1)[0] \
        if len(parts) > 1 else ""
    blk_code = strip_code(blk)
    blk_bal = blk_code.count("(") - blk_code.count(")")
    check("wallCols" not in blk_code and "appendCpuBox" in blk_code
          and "texTop" in blk_code and blk_bal == 0,
          "Adapter: 0 wallCols (Code), appendCpuBox, texTop, ()-Bilanz 0")
    bi = src.find("    p71BootHook();")
    pi = src.find("playerCpuStart = numCpuBoxes;")
    si = src.find("\n    boxSpatialBootHook(); // GTA-PS2-BOX-SPATIAL-TURBO")
    check(0 <= bi < pi, "p71BootHook() VOR playerCpuStart",
          "call=%d player=%d" % (bi, pi))
    check(0 <= bi < si, "p71BootHook() VOR boxSpatialBootHook",
          "call=%d spatial=%d" % (bi, si))


def apply_checks(tmpdir):
    if not check(APPLY.is_file(), "Apply-Skript vorhanden"):
        return
    live_bytes = MAIN.read_bytes()
    live_text = live_bytes.decode("latin-1")
    pristine_text, segs = derive_base(live_text)
    if pristine_text is None:
        check(False, "Basis aus Live-Stand isoliert (eigene Segmente)",
              "treffer=%s" % [live_text.count(s) for s in segs])
        return
    pristine = pristine_text.encode("latin-1")
    target = Path(tmpdir) / "main_copy.cpp"
    target.write_bytes(pristine)
    mode = "rekonstruierte Basis"
    def run(*a):
        return subprocess.run([sys.executable, str(APPLY),
                               "--target", str(target)] + list(a),
                              capture_output=True, text=True)
    def digest():
        return hashlib.sha256(target.read_bytes()).hexdigest()
    h0 = digest()
    p = run("--dry-run")
    check(p.returncode == 0 and digest() == h0 and "DRY-RUN" in p.stdout,
          "apply --dry-run schreibt nichts (%s)" % mode)
    p = run("--apply")
    h1 = digest()
    check(p.returncode == 0 and h1 != h0,
          "apply --apply auf Kopie Exit 0 und schreibt",
          p.stdout.strip().splitlines()[-1] if p.stdout else "")
    txt = target.read_bytes().decode("latin-1")
    check(txt.count('#include "gta_ps2_gfx_reitstall_p71.h"') == 1
          and "static void p71BootHook() {" in txt
          and "    p71BootHook();" in txt,
          "Kopie traegt Include, Adapter und Boot-Aufruf")
    plines = pristine.decode("latin-1").split("\n")
    slines = txt.split("\n")
    check(is_subsequence(plines, slines),
          "Apply-Kopie: 0 geloescht, nur Einfuegungen",
          "basis=%d patch=%d" % (len(plines), len(slines)))
    applied_base, _asegs = derive_base(txt)
    check(applied_base is not None and applied_base == pristine_text,
          "Apply stellt Basis bytegetreu wieder her (Inverse)")
    app = load_apply()
    adjacent = (live_text.count(app.ANCHOR_INCLUDE + segs[0]) == 1
                and live_text.count(segs[1] + app.ANCHOR_BLOCK) == 1
                and live_text.count(app.ANCHOR_BOOT + segs[2]) == 1)
    check(not adjacent or target.read_bytes() == live_bytes,
          "Isoliert ankeradjazent: Apply bytegleich zum Original")
    p2 = run("--apply")
    check(p2.returncode == 0 and digest() == h1,
          "apply idempotent: 2. Lauf = 0 Diff")
    p3 = run("--dry-run")
    check(p3.returncode == 0 and digest() == h1,
          "--dry-run nach Apply unveraendert")
    q = subprocess.run([sys.executable, str(APPLY), "--dry-run"],
                       capture_output=True, text=True)
    check(q.returncode == 0 and "SKIP" in q.stdout,
          "Reale main_ps2.cpp: alle Schritte schon gesetzt (SKIP)",
          q.stdout.strip().splitlines()[-1] if q.stdout else "")


# ---------------------------------------------------------------- Preview
def render_preview(rows, roads, buildings):
    from PIL import Image, ImageDraw, ImageFont
    W, H = 1400, 880
    img = Image.new("RGB", (W, H), (24, 28, 32))
    d = ImageDraw.Draw(img)
    try:
        font = ImageFont.load_default()
        big = ImageFont.load_default(size=17)
        small = ImageFont.load_default(size=13)
    except TypeError:
        font = ImageFont.load_default()
        big = font
        small = font
    # Links: Draufsicht, x [-168..-112], y [-198..-158].
    x0, x1, y0, y1 = -168.0, -112.0, -198.0, -158.0
    L0, L1, T0, T1 = 12, 652, 56, 844

    def px(x):
        return L0 + (x - x0) / (x1 - x0) * (L1 - L0)

    def py(y):
        return T1 - (y - y0) / (y1 - y0) * (T1 - T0)

    d.rectangle([L0, T0, L1, T1], fill=(86, 104, 72),
                outline=(200, 200, 200))
    d.text((L0 + 6, T0 - 20), "DRAUFSICHT (x Ost, y Nord)",
           fill=(255, 255, 255), font=big)
    for s in roads:
        typ, sx1, sy1, sx2, sy2, wid = s[0], s[1], s[2], s[3], s[4], s[5]
        if max(sx1, sx2) < x0 or min(sx1, sx2) > x1 or \
           max(sy1, sy2) < y0 or min(sy1, sy2) > y1:
            continue
        wdt = max(2, int(wid * 11.4))
        if typ == 5:
            d.line([px(sx1), py(sy1), px(sx2), py(sy2)],
                   fill=(64, 66, 70), width=wdt)
            ln = math.hypot(sx2 - sx1, sy2 - sy1) or 1.0
            nx, ny = -(sy2 - sy1) / ln * 0.72, (sx2 - sx1) / ln * 0.72
            for sgn in (-1, 1):
                d.line([px(sx1 + sgn * nx), py(sy1 + sgn * ny),
                        px(sx2 + sgn * nx), py(sy2 + sgn * ny)],
                       fill=(185, 190, 196), width=3)
        elif typ in (0, 1, 3, 4):
            d.line([px(sx1), py(sy1), px(sx2), py(sy2)],
                   fill=(96, 98, 102), width=wdt)
    for gb in buildings:
        if gb[1] < x0 or gb[0] > x1 or gb[3] < y0 or gb[2] > y1:
            continue
        bx0, bx1 = max(px(gb[0]), L0), min(px(gb[1]), L1)
        by0, by1 = max(py(gb[3]), T0), min(py(gb[2]), T1)
        if bx1 > bx0 and by1 > by0:
            d.rectangle([bx0, by0, bx1, by1],
                        fill=(128, 120, 108), outline=(35, 35, 35),
                        width=2)
    for r in rows:
        col = (r["r"], r["g"], r["b"])
        if r["glow"] == 1:
            cc = tuple(min(255, int(c * 0.55 + 115)) for c in col)
            cxp, cyp = px(r["x"]), py(r["y"])
            d.ellipse([cxp - 9, cyp - 9, cxp + 9, cyp + 9], fill=cc)
            col = cc
        d.rectangle([px(r["x"] - r["hx"]), py(r["y"] + r["hy"]),
                     px(r["x"] + r["hx"]), py(r["y"] - r["hy"])],
                    fill=col, outline=(18, 18, 18), width=1)
    d.text((px(-147.5), py(-164.5)), "STALL",
           fill=(255, 240, 180), font=big)
    d.text((px(-147.5), py(-179.0)), "PADDOCK",
           fill=(255, 240, 180), font=big)
    d.text((px(-129.5), py(-170.5)), "CORRAL",
           fill=(255, 240, 180), font=big)
    d.text((px(-159.0), py(-186.0)), "REITPLATZ",
           fill=(255, 240, 180), font=big)
    d.text((px(-129.5), py(-184.5)), "SCHUPPEN",
           fill=(255, 240, 180), font=font)
    d.text((px(-158.0), py(-168.5)), "MIST",
           fill=(255, 240, 180), font=font)
    d.text((L0 + 6, T1 + 8), "Freiflaeche suedwestlich der Halle",
           fill=(230, 230, 230), font=small)
    # Rechts: Hoehenprofil entlang y (z gestreckt).
    R0, R1, RT, RB = 672, 1388, 96, 824
    py0, py1, pz1 = -198.0, -158.0, 6.0

    def qx(y):
        return R0 + (y - py0) / (py1 - py0) * (R1 - R0)

    def qz(z):
        return RB - z / pz1 * (RB - RT)

    d.rectangle([R0, RT, R1, RB], fill=(30, 36, 44),
                outline=(200, 200, 200))
    d.text((R0 + 6, RT - 20), "HOEHENPROFIL entlang y (z gestreckt)",
           fill=(255, 255, 255), font=big)
    d.line([R0, qz(0), R1, qz(0)], fill=(150, 138, 105), width=3)
    for zl, lab in ((1.75, "Spieler 1,75 m"), (3.4, "3,40 m Wand"),
                    (5.2, "5,20 m First")):
        d.line([R0, qz(zl), R1, qz(zl)], fill=(210, 180, 70), width=1)
        d.text((R0 + 8, qz(zl) - 16), lab, fill=(210, 180, 70), font=font)
    for r in rows:
        col = (r["r"], r["g"], r["b"])
        outl = (18, 18, 18)
        if r["glow"] == 1:
            outl = (255, 210, 60)
        d.rectangle([qx(r["y"] - r["hy"]), qz(z1(r)),
                     qx(r["y"] + r["hy"]), qz(z0(r))],
                    fill=col, outline=outl, width=2 if r["glow"] else 1)
    for yy, lab in ((-169.0, "Stall"), (-176.0, "Paddock"),
                    (-187.0, "Reitplatz")):
        d.line([qx(yy), RB, qx(yy), RB + 22], fill=(200, 200, 200),
               width=2)
        d.text((qx(yy) - 34, RB + 26), lab, fill=(230, 230, 230),
               font=font)
    d.text((R0 + 6, 40), "PFEILER 71: REITSTALL",
           fill=(255, 255, 255), font=big)
    d.text((R0 + 6, 62), "46 Boxen (12/12/9/13), 1:1, Spieler 1,75 m",
           fill=(200, 200, 200), font=font)
    PREVIEW.parent.mkdir(parents=True, exist_ok=True)
    img.save(str(PREVIEW))
    return img.size


# ---------------------------------------------------------------- Rest
def audit_check():
    p = subprocess.run([sys.executable, str(AUDIT), "--root", str(POC),
                        "--strict", "--json"],
                       capture_output=True, text=True)
    ok = False
    detail = "rc=%d" % p.returncode
    if p.returncode == 0:
        try:
            data = json.loads(p.stdout)
            s = data.get("summary", {})
            ok = s.get("pass") == 17 and s.get("warn") == 0 \
                and s.get("fail") == 0
            detail = "summary=%s" % s
        except ValueError:
            detail = "kein JSON: %r" % p.stdout[-200:]
    else:
        detail += " err=%r" % (p.stderr[-300:] or p.stdout[-300:])
    check(ok, "Proportions-Audit strict 17/17 PASS", detail)


def forbidden_check(main_src):
    pats = ["l" + "oc-", "w" + "t-"]
    parts = main_src.split("GTA-PS2-GFX-P71-REITSTALL HOOK: "
                           "Reitstall (Adapter)", 1)
    adapter = parts[1].split("// ---- GTA-PS2-GFX-P67-WINDMUEHLE",
                             1)[0] if len(parts) > 1 else ""
    targets = {"header": read(HEADER), "apply": read(APPLY),
               "verifier": Path(__file__).resolve().read_text(
                   encoding="latin-1"),
               "main-adapter": adapter}
    bad = []
    for name, txt in targets.items():
        low = txt.lower()
        for pat in pats:
            if pat in low:
                bad.append(name + ":" + pat)
    check(not bad, "Keine Fremd-/Internverweise in Code und Kommentaren",
          "treffer=%s" % bad)


def main():
    src, macros, src_rows = parse_header()
    roads = parse_roads()
    buildings = parse_buildings()
    pboxes, ppoints = scan_pillars()
    sweep = sweep_site_window()
    with tempfile.TemporaryDirectory() as tmp:
        dump = compile_and_dump(tmp)
        if dump is not None:
            head, rows = dump
            check(head[0] == "COUNT 46 46"
                  and head[1] == "BUILD 46 46 46"
                  and head[2] == "DEF 0 0 1",
                  "Host-Vertrag: COUNT/BUILD/DEF exakt",
                  " | ".join(head))
            same = len(rows) == len(src_rows)
            if same:
                for a, b in zip(src_rows, rows):
                    for k in ("kind", "part", "r", "g", "b", "tex", "glow"):
                        if a[k] != b[k]:
                            same = False
                    for k in ("x", "y", "cz", "hx", "hy", "hz"):
                        if not near(a[k], b[k]):
                            same = False
            check(same, "Kompilat deckt Quelltabelle zeilengenau",
                  "quellen=%d kompilat=%d" % (len(src_rows), len(rows)))
            geometry_checks(rows, roads, buildings, pboxes, ppoints, sweep)
            size = render_preview(rows, roads, buildings)
            magic = PREVIEW.read_bytes()[:8]
            check(magic.startswith(b"\x89PNG") and size == (1400, 880)
                  and PREVIEW.stat().st_size > 10000,
                  "2D-Vorschau gerendert (1400x880 PNG)",
                  "size=%s bytes=%d" % (size, PREVIEW.stat().st_size))
        apply_checks(tmp)
    main_checks()
    audit_check()
    forbidden_check(read(MAIN))
    print("GESAMT: %d/%d PASS, %d FAIL"
          % (CHECKS[0] - len(FAILURES), CHECKS[0], len(FAILURES)))
    if FAILURES:
        for f in FAILURES:
            print("  FAIL: " + f)
    return 1 if FAILURES else 0


if __name__ == "__main__":
    sys.exit(main())

