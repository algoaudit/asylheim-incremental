#!/usr/bin/env python3
"""Verify: PS2-Grafik Pfeiler 74 Imkerei.

Prueft gta_ps2_gfx_imkerei_p74.h (genau 46 statische Boxen
= 7 Haus + 20 Stoecke + 6 Regal + 3 Traenke + 3 Schleuder
+ 3 Zaun + 4 Leuchten, 0 wallCols, 0 neue Texturen) gegen
den strengen 1:1-Massstab (Spieler 1,75 m): Soll-Hoehen je
Gruppe, Kompilat mit g++ (-std=c++98 -Wall -Wextra -Werror
-pedantic -O2, 0 Warnungen) zeilengleich zur Tabelle,
Adapter-Snippet kompiliert mit Stubs und baut genau 46
Boxen, Standort Nordost (PS2 x/y positiv), harter Abstand
>= 4,5 m jeder Box-Kante zu jeder Strassenachse aus
hesepe_real_data.h und village_data.h (Gleis Typ 5
>= 5,5 m), >= 3 m zu allen Gebaeuden beider Tabellen,
>= 25 m zu allen Bestands-Pfeiler-Mittelpunkten (live aus
allen Headern gescannt, keine festen Nachbarn), keine
3D-Ueberlappung mit Bestands-Boxen, eigener Footprint
sauber (0 Volumen-Ueberlappung), ausserhalb der
Hallen-Ausschlusszone.

Dateilage: eigenstaendig. HEADER/SNIPPETS werden relativ
zu diesem Skript gesucht (poc-ps2/_test -> poc-ps2);
fehlen die Datentabellen dort, wird der
wt-ship11-Arbeitsbaum unter %TEMP% als Datenquelle
genommen (nur lesend). Umgebungsvariable
ASYLHEIM_POC_PS2 ueberschreibt die Datenquelle.

Exit 0 = alles gruen, 1 = mindestens ein Fehler.
"""
import math
import os
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent            # .../poc-ps2/_test
CANDIDATES = []
if os.environ.get("ASYLHEIM_POC_PS2"):
    CANDIDATES.append(Path(os.environ["ASYLHEIM_POC_PS2"]))
CANDIDATES.append(HERE.parent)
CANDIDATES.append(Path(os.environ.get("TEMP", "")) /
                  "asylheim-wt" / "wt-ship11" / "renderware" / "poc-ps2")
CANDIDATES.append(Path(os.environ.get("TEMP", "")) /
                  "asylheim-wt" / "wt-ship12" / "renderware" / "poc-ps2")


def find_poc(name):
    for c in CANDIDATES:
        if (c / name).is_file():
            return c
    return None


POC = find_poc("gta_ps2_gfx_imkerei_p74.h") or CANDIDATES[1]
DATA_POC = find_poc("hesepe_real_data.h") or POC
HEADER = POC / "gta_ps2_gfx_imkerei_p74.h"
SNIPPETS = POC / "main_ps2_p74_snippets.txt"
MAIN = DATA_POC / "main_ps2.cpp"
REAL = DATA_POC / "hesepe_real_data.h"
VILLAGE = DATA_POC / "village_data.h"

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
    for m in re.finditer(r"\{(P74_KIND_\w+),\s*(P74_PART_\w+),\s*([^}]+)\}", src):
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
    env = shutil.which("g++")
    if env:
        return env
    for p in (r"C:\msys64\mingw64\bin\g++.exe",
              r"C:\msys64\ucrt64\bin\g++.exe",
              r"C:\msys64\usr\bin\g++.exe"):
        if Path(p).is_file():
            return p
    return None


TU = r'''
#include <stdio.h>
#include "gta_ps2_gfx_imkerei_p74.h"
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
    P74State st;
    P74Host host;
    const P74Def *one = 0;
    host.addBox = mockAdd;
    host.ctx = 0;
    printf("COUNT %d %d\n", p74BoxCount(), P74_BOX_COUNT);
    {
        int builtNow = p74Build(&st, &host);
        printf("BUILD %d %d %d\n", builtNow, mockCalls, st.builtBoxes);
    }
    printf("DEF %d %d %d\n", p74BoxDef(-1, &one), p74BoxDef(46, &one),
           p74BoxDef(0, &one));
    for (i = 0; i < P74_BOX_COUNT; i++) {
        const P74Def *d = &kP74Imkerei[i];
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
    src = Path(tmpdir) / "p74_tu.cpp"
    exe = Path(tmpdir) / "p74_tu.exe"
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
    q = subprocess.run([str(exe)], capture_output=True, text=True, env=env)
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


def parse_village():
    if not VILLAGE.is_file():
        return [], []
    src = read(VILLAGE)
    buildings = []
    if "kVillageBuildings[] = {" in src:
        block = src.split("kVillageBuildings[] = {", 1)[1].split(
            "kNumVillageBuildings", 1)[0]
        for rm in re.finditer(r"\{[^{}]*\}", block, re.S):
            vals = split_top(rm.group(0)[1:-1])
            if len(vals) < 20:
                continue
            try:
                x = float(vals[2].rstrip("f")); y = float(vals[3].rstrip("f"))
                w = float(vals[4].rstrip("f")); d = float(vals[5].rstrip("f"))
                yaw = float(vals[18].rstrip("f"))
                hoehe = float(vals[19].rstrip("f"))
            except ValueError:
                continue
            c = abs(math.cos(yaw)); s = abs(math.sin(yaw))
            ex = (c * w + s * d) / 2.0
            ey = (s * w + c * d) / 2.0
            buildings.append((x - ex, x + ex, y - ey, y + ey, 0.0,
                              hoehe if hoehe > 0 else 6.0))
    roads = []
    if "kOsmRoadSegs[] = {" in src:
        block = src.split("kOsmRoadSegs[] = {", 1)[1].split(
            "kNumOsmRoadSegs", 1)[0]
        for rm in re.finditer(r"\{([^{}]+)\}", block):
            f = [x.strip().rstrip("f") for x in rm.group(1).split(",")]
            if len(f) < 5:
                continue
            try:
                roads.append((0, float(f[0]), float(f[1]),
                              float(f[2]), float(f[3]), 0))
            except ValueError:
                continue
    return buildings, roads


def scan_pillars():
    """Alle Bestands-Boxen aller Grafik-Header live scannen."""
    boxes = []
    points = []
    files = sorted(DATA_POC.glob("gta_ps2_gfx_*.h")) + \
        sorted(DATA_POC.glob("gta_hesepe_*.h"))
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
                hx = get("hx"); hy = get("hy"); hz = get("hz")
                if None in (cz, hx, hy, hz):
                    points.append((path.name, x, y))
                else:
                    boxes.append((path.name,
                                  (x - hx, x + hx, y - hy, y + hy,
                                   cz - hz, cz + hz)))
    return boxes, points


def aabb(row):
    return (row["x"] - row["hx"], row["x"] + row["hx"],
            row["y"] - row["hy"], row["y"] + row["hy"],
            row["cz"] - row["hz"], row["cz"] + row["hz"])


def overlap3d(a, b):
    return not (a[1] <= b[0] or b[1] <= a[0] or a[3] <= b[2] or
                b[3] <= a[2] or a[5] <= b[4] or b[5] <= a[4])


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


def seg_seg_dist(x1, y1, x2, y2, qx1, qy1, qx2, qy2):
    if seg_intersect((x1, y1), (x2, y2), (qx1, qy1), (qx2, qy2)):
        return 0.0
    return min(pt_seg(x1, y1, qx1, qy1, qx2, qy2),
               pt_seg(x2, y2, qx1, qy1, qx2, qy2),
               pt_seg(qx1, qy1, x1, y1, x2, y2),
               pt_seg(qx2, qy2, x1, y1, x2, y2))


def seg_rect_dist(seg, r):
    x1, y1, x2, y2 = seg[1], seg[2], seg[3], seg[4]
    for (px, py) in ((x1, y1), (x2, y2)):
        if r[0] <= px <= r[1] and r[2] <= py <= r[3]:
            return 0.0
    edges = ((r[0], r[2], r[1], r[2]), (r[1], r[2], r[1], r[3]),
             (r[1], r[3], r[0], r[3]), (r[0], r[3], r[0], r[2]))
    return min(seg_seg_dist(x1, y1, x2, y2, ex1, ey1, ex2, ey2)
               for (ex1, ey1, ex2, ey2) in edges)


def pt_rect_dist(px, py, r):
    return math.hypot(max(r[0] - px, 0.0, px - r[1]),
                      max(r[2] - py, 0.0, py - r[3]))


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


def geometry_checks(rows, roads, buildings, vroads, vbuildings,
                    pboxes, ppoints):
    check(len(rows) == 46, "Genau 46 Boxen (P74_BOX_COUNT)",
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
    groups = [sum(1 for r in rows if r["kind"] == k) for k in range(7)]
    check(groups == [7, 20, 6, 3, 3, 3, 4],
          "Gruppen 7+20+6+3+3+3+4", "gruppen=%s" % groups)
    glow_n = sum(1 for r in rows if r["glow"] == 1)
    check(glow_n == 3, "3 Leuchtflaechen (Schild + 2 Leuchten, glow=1)",
          "glow=%d" % glow_n)
    check(all(r["x"] > 0 and r["y"] > 0 for r in rows),
          "Nordost: alle Boxen PS2 x>0 und y>0")
    check(all(z0(r) >= -1e-6 for r in rows),
          "Boden: keine Box unter z=0 (PS2-Bodenflaeche)")

    A, B, C, D, E, F, G = range(7)
    ok = (zr(rows, A, 0, 0.0, 0.15) and zr(rows, A, 1, 0.15, 3.0)
          and zr(rows, A, 2, 0.15, 3.0) and zr(rows, A, 3, 0.15, 3.0)
          and zr(rows, A, 4, 3.0, 3.6) and zr(rows, A, 5, 3.6, 4.3))
    sign = one(rows, A, 6)
    ok = ok and sign is not None and sign["glow"] == 1 \
        and sign["tex"] == -1 and near(z0(sign), 2.35) \
        and near(z1(sign), 3.05)
    check(ok, "Schleuderhaus 1:1 (Waende bis 3,0, First 4,3, Schild glow)")

    ok = True
    lows = []
    for part, lo, hi in ((0, 0.0, 0.5), (1, 0.5, 1.02), (2, 1.02, 1.46),
                         (3, 1.46, 1.66), (4, 0.5, 0.62)):
        lay = [r for r in rows if r["kind"] == B and r["part"] == part]
        ok = ok and len(lay) == 4 and all(near(z0(r), lo)
                                          and near(z1(r), hi) for r in lay)
        if part == 1:
            lows = [(r["r"], r["g"], r["b"]) for r in lay]
    ok = ok and len(set(lows)) == 4
    check(ok, "4 farbige Bienenstoecke 1:1 (Stand/Koerper/Deckel/Flugbrett, "
              "4 verschiedene Stockfarben)", "farben=%s" % (lows,))

    ok = (zr(rows, C, 0, 0.0, 2.0) and zr(rows, C, 1, 0.0, 2.0)
          and zr(rows, C, 2, 0.4, 0.6) and zr(rows, C, 3, 1.2, 1.4)
          and zr(rows, C, 4, 0.6, 1.2) and zr(rows, C, 5, 1.4, 2.0))
    combs = [one(rows, C, 4), one(rows, C, 5)]
    ok = ok and all(c is not None and c["r"] > 200 and 150 < c["g"] < 220
                    and c["b"] < 110 for c in combs)
    check(ok, "Wabenregal 1:1 (Seiten 0..2,0, Bretter, bernstein-Waben)")

    water = one(rows, D, 1)
    ok = (zr(rows, D, 0, 0.25, 0.62) and zr(rows, D, 2, 0.0, 0.25)
          and water is not None and near(z0(water), 0.62)
          and near(z1(water), 0.74) and water["tex"] == -1
          and water["glow"] == 0 and water["b"] > water["r"])
    check(ok, "Bienen-Tranke 1:1 (Stuetze/Koerper/Wasser 0,62..0,74 blau)")

    ok = (zr(rows, E, 0, 0.0, 1.2) and zr(rows, E, 1, 1.2, 1.36)
          and zr(rows, E, 2, 1.36, 1.5))
    check(ok, "Honigschleuder 1:1 (Trommel 0..1,2, Deckel, Kurbel bis 1,5)")

    fences = [r for r in rows if r["kind"] == F]
    gate = one(rows, F, 1)
    ok = len(fences) == 3 and all(near(z0(r), 0.0) and near(z1(r), 1.6)
                                  for r in fences)
    ok = ok and gate is not None \
        and (gate["r"], gate["g"], gate["b"]) == (52, 96, 150)
    check(ok, "Zaun+Tor 1:1 (0..1,60, Tor blau)")

    posts = [r for r in rows if r["kind"] == G and r["part"] == 0]
    heads = [r for r in rows if r["kind"] == G and r["part"] == 1]
    ok = len(posts) == 2 and len(heads) == 2
    ok = ok and all(near(z0(p), 0.0) and near(z1(p), 3.2) for p in posts)
    ok = ok and all(near(z0(h), 3.2) and near(z1(h), 3.42)
                    and h["glow"] == 1 for h in heads)
    check(ok, "2 Leuchten 1:1 (Mast 0..3,20, Kopf 3,20..3,42 glow)")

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

    rects = [aabb(r) for r in rows]

    def mindist(segs):
        best, who = 1e18, None
        for i, rc in enumerate(rects):
            for s in segs:
                d = seg_rect_dist(s, rc)
                if d < best:
                    best, who = d, (i, s)
        return best, who

    check(len(roads) > 0, "Achsen-Segmente aus Real-Daten gelesen",
          "seg=%d" % len(roads))
    d_all, who_all = mindist([s for s in roads if s[0] != 5])
    check(d_all >= 4.5,
          "Abstand zu Real-Strassenachsen >= 4,5 m (Kante)",
          "min=%.3f m box=%s segtyp=%s" % (d_all, who_all[0],
                                          who_all[1][0]))
    gleis = [s for s in roads if s[0] == 5]
    if gleis:
        d_gl, who_gl = mindist(gleis)
        check(d_gl >= 5.5, "Abstand zur Gleisachse Typ 5 >= 5,5 m",
              "min=%.3f m box=%s" % (d_gl, who_gl[0]))
    if vroads:
        d_v, who_v = mindist(vroads)
        check(d_v >= 4.5,
              "Abstand zu OSM-Strassenachsen >= 4,5 m (Kante)",
              "min=%.3f m box=%s segs=%d" % (d_v, who_v[0], len(vroads)))

    def building_check(blds, label):
        gap_b = 1e18
        bad_b = []
        for i, rc in enumerate(rects):
            for gb in blds:
                if overlap3d(rc, gb):
                    bad_b.append(i)
                gap_b = min(gap_b, gap2d((rc[0], rc[1], rc[2], rc[3]),
                                         (gb[0], gb[1], gb[2], gb[3])))
        check(not bad_b and gap_b >= 3.0,
              "0 Ueberlappung, >= 3 m Abstand zu allen Gebaeuden (%s)"
              % label,
              "treffer=%s min_abstand=%.2f m geb=%d"
              % (sorted(set(bad_b))[:6], gap_b, len(blds)))
        return gap_b

    if buildings:
        building_check(buildings, "Real-Daten")
    if vbuildings:
        building_check(vbuildings, "Village/OSM")

    check(len(pboxes) > 500, "Bestands-Scan vollstaendig (live)",
          "boxen=%d punkte=%d" % (len(pboxes), len(ppoints)))
    bad_p = []
    for i, rc in enumerate(rects):
        for (fname, ob) in pboxes:
            if overlap3d(rc, ob):
                bad_p.append((i, fname))
                break
    check(not bad_p, "0 Ueberlappung mit allen Bestands-Pfeilerboxen",
          "treffer=%s" % bad_p[:5])
    if ppoints:
        pmin = 1e18
        for (_, px, py) in ppoints:
            for rc in rects:
                pmin = min(pmin, pt_rect_dist(px, py, rc))
        check(pmin > 1.0, "Dynamik-Punkte bleiben fern vom Bauplatz",
              "min=%.2f m ueber %d Punkte" % (pmin, len(ppoints)))

    fx0 = min(rc[0] for rc in rects); fx1 = max(rc[1] for rc in rects)
    fy0 = min(rc[2] for rc in rects); fy1 = max(rc[3] for rc in rects)
    outside = (fx1 <= -45.0 or fx0 >= 45.0 or fy1 <= -45.0 or fy0 >= 45.0)
    check(outside, "Footprint ausserhalb Hallen-Ausschluss x[-45,45] "
          "y[-45,45]", "footprint x[%.1f,%.1f] y[%.1f,%.1f]"
          % (fx0, fx1, fy0, fy1))

    groups_c = {}
    for (fname, ob) in pboxes:
        groups_c.setdefault(fname, []).append(ob)
    cmin, cwho = 1e18, None
    for fname, obs in groups_c.items():
        cx_c = (min(o[0] for o in obs) + max(o[1] for o in obs)) / 2.0
        cy_c = (min(o[2] for o in obs) + max(o[3] for o in obs)) / 2.0
        for rc in rects:
            d = pt_rect_dist(cx_c, cy_c, rc)
            if d < cmin:
                cmin, cwho = d, fname
    check(cmin >= 25.0,
          ">= 25 m zu allen Bestands-Pfeiler-Mittelpunkten (Kante, live)",
          "min=%.2f m zu %s" % (cmin, cwho))

    # Roh-Sweep am eigenen Footprint (Fenster live abgeleitet).
    wx0, wx1 = fx0 - 6.0, fx1 + 6.0
    wy0, wy1 = fy0 - 6.0, fy1 + 6.0
    hits = []
    for (fname, ob) in pboxes:
        ccx = (ob[0] + ob[1]) / 2.0
        ccy = (ob[2] + ob[3]) / 2.0
        if wx0 <= ccx <= wx1 and wy0 <= ccy <= wy1:
            hits.append((fname, round(ccx, 1), round(ccy, 1)))
    check(not hits, "Roh-Sweep: keine fremde Box-Mitte im Baufeld",
          "fenster x[%.1f,%.1f] y[%.1f,%.1f] treffer=%s"
          % (wx0, wx1, wy0, wy1, hits[:5]))


# ---------------------------------------------------------------- Snippets
def snippet_section(text, name):
    a = "--- SNIPPET %s START ---" % name
    b = "--- SNIPPET %s END ---" % name
    if a not in text or b not in text:
        return None
    return text.split(a, 1)[1].split(b, 1)[0].strip("\r\n")


def strip_comments(src):
    src = re.sub(r"""//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*'""", " ", src, flags=re.S)
    return src


ADAPTER_TU_HEAD = r'''
#include <stdio.h>
#include "gta_ps2_gfx_imkerei_p74.h"
#define MAX_CPU_BOXES 4096
struct P74StubBox { int texTop; int texSide; int glow; };
static struct P74StubBox cpuBoxes[4096];
static int numCpuBoxes = 0;
static int playerCpuStart = -1;
static int makeColor(int r, int g, int b) { return (r << 16) | (g << 8) | b; }
static int appendCpuBox(float *cen, float *ax0, float *ax1, float *ax2,
                        float hx, float hy, float hz, float yaw, int col) {
    (void)cen; (void)ax0; (void)ax1; (void)ax2; (void)hx; (void)hy;
    (void)hz; (void)yaw; (void)col;
    if (numCpuBoxes >= 4096) return -1;
    return numCpuBoxes++;
}
'''

ADAPTER_TU_TAIL = r'''
int main(void) {
    int before;
    p74BootHook();
    printf("RUN1 enabled=%d built=%d boxes=%d firstTex=%d glow=%d\n",
           g_p74Enabled, g_p74State.builtBoxes, numCpuBoxes,
           numCpuBoxes > 0 ? cpuBoxes[0].texTop : -9,
           numCpuBoxes > 0 ? cpuBoxes[0].glow : -9);
    before = numCpuBoxes;
    playerCpuStart = 0;
    p74BootHook();
    printf("RUN2 boxes_delta=%d\n", numCpuBoxes - before);
    return 0;
}
'''


def snippet_checks(tmpdir):
    if SNIPPETS.is_file():
        text = read(SNIPPETS)
        inc = snippet_section(text, "INCLUDE")
        adapter = snippet_section(text, "ADAPTER")
        call = snippet_section(text, "CALL")
        check(inc is not None and inc.count(
            '#include "gta_ps2_gfx_imkerei_p74.h"') == 1,
            "Snippet INCLUDE genau eine Zeile")
        check(adapter is not None and call is not None
              and call.strip().startswith("p74BootHook();"),
              "Snippet ADAPTER und CALL vorhanden")
        if adapter is None:
            return
        code = strip_comments(adapter)
        check("wallCols" not in code and "appendCpuBox" in code
              and "texTop" in code and "texSide" in code
              and ".glow" in code,
              "Adapter: 0 wallCols, appendCpuBox, texTop/texSide/glow")
        check(code.count("(") == code.count(")")
              and code.count("{") == code.count("}"),
              "Adapter Klammerbilanz () und {} = 0")
        check("numCpuBoxes + P74_BOX_COUNT + 2 > MAX_CPU_BOXES" in code
              and "playerCpuStart >= 0" in code,
              "Adapter: Pool- und Statik-Wache vorhanden")
        check("GTA-PS2-GFX-P74-IMKEREI HOOK" in text,
              "Marker GTA-PS2-GFX-P74-IMKEREI in Snippets")
        # Adapter mit Stubs kompilieren und ausfuehren.
        gxx = find_gxx()
        if not check(gxx is not None, "g++ fuer Adapter-Test gefunden"):
            return
        src = Path(tmpdir) / "p74_adapter_tu.cpp"
        exe = Path(tmpdir) / "p74_adapter_tu.exe"
        src.write_text(ADAPTER_TU_HEAD + adapter + ADAPTER_TU_TAIL,
                       encoding="latin-1")
        cmd = [gxx, "-std=c++98", "-Wall", "-Wextra", "-Werror",
               "-pedantic", "-O2", "-I", str(POC), str(src), "-o", str(exe)]
        env = dict(os.environ)
        env["PATH"] = str(Path(gxx).resolve().parent) + os.pathsep + \
            env.get("PATH", "")
        p = subprocess.run(cmd, capture_output=True, text=True, env=env)
        check(p.returncode == 0 and p.stdout == "" and p.stderr == "",
              "Adapter-Snippet kompiliert (Stubs, 0 Warnungen)",
              ("rc=%d err=%r" % (p.returncode, p.stderr[:400])))
        if p.returncode != 0:
            return
        q = subprocess.run([str(exe)], capture_output=True, text=True,
                           env=env)
        out = q.stdout
        check(q.returncode == 0 and "RUN1 enabled=1 built=46 boxes=46" in out
              and "RUN2 boxes_delta=0" in out,
              "Adapter baut 46 Boxen, Statik-Wache blockiert spaet",
              out.strip().replace(chr(10), " | ")[:300])
        return
    # Integrierter Stand: main_ps2.cpp der Datenquelle pruefen.
    if not check(MAIN.is_file(), "Snippets oder main_ps2.cpp vorhanden"):
        return
    src = read(MAIN)
    code = strip_comments(src)
    check(code.count("{") == code.count("}")
          and code.count("(") == code.count(")"),
          "main_ps2.cpp Klammerbilanz absolut")
    check(src.count('#include "gta_ps2_gfx_imkerei_p74.h"') == 1,
          "Include imkerei_p74 genau einmal (main)")
    check("static void p74BootHook() {" in src,
          "p74BootHook Definition vorhanden (main)")
    si = code.find("\n    boxSpatialBootHook();")
    bi = code.find("\n    p74BootHook();")
    pi = code.find("playerCpuStart = numCpuBoxes;")
    check(0 <= bi < pi and 0 <= bi < si,
          "p74BootHook() VOR Spieler-Block und Raumgitter (main)",
          "call=%d player=%d spatial=%d" % (bi, pi, si))


def main():
    if not check(HEADER.is_file(), "Header vorhanden", str(HEADER)):
        print("GESAMT: %d/%d PASS, %d FAIL"
              % (CHECKS[0] - len(FAILURES), CHECKS[0], len(FAILURES)))
        return 1
    src, macros, src_rows = parse_header()
    check("C:\\Users" not in src and "wt-ship" not in src,
          "Header ohne absolute Fremdpade")
    roads = parse_roads() if REAL.is_file() else []
    buildings = parse_buildings() if REAL.is_file() else []
    vbuildings, vroads = parse_village()
    check(bool(vbuildings) and bool(vroads),
          "Village-Daten gelesen (live)",
          "geb=%d segs=%d" % (len(vbuildings), len(vroads)))
    pboxes, ppoints = scan_pillars()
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
            geometry_checks(rows, roads, buildings, vroads, vbuildings,
                            pboxes, ppoints)
        snippet_checks(tmp)
    print("GESAMT: %d/%d PASS, %d FAIL"
          % (CHECKS[0] - len(FAILURES), CHECKS[0], len(FAILURES)))
    if FAILURES:
        for f in FAILURES:
            print("  FAIL: " + f)
    return 1 if FAILURES else 0


if __name__ == "__main__":
    sys.exit(main())



