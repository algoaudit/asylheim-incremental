#!/usr/bin/env python3
"""Verify: PS2-Grafik Pfeiler 80 Freilichtbuehne.

Prueft gta_ps2_gfx_freilichtbuehne_p80.h (genau 42
statische Boxen = 8 Buehne + 3 Vorhang + 4 Kulisse
+ 8 Sitzreihen + 6 Scheinwerfer + 5 Kassenhaus
+ 4 Zaun + 4 Leuchten, 0 wallCols, 0 neue Texturen,
8 glow-Flaechen) gegen den strengen 1:1-Massstab
(Spieler 1,75 m): alle Soll-Hoehen je Gruppe,
Kompilat mit g++ (-std=c++98 -Wall -Wextra -Werror
-pedantic -O2, 0 Warnungen) zeilengleich zur Tabelle,
endliche Koordinaten, harter Abstand >= 4,5 m jeder
Box-Kante zu jeder Strassenachse aus hesepe_real_data.h
und village_data.h (kOsmRoadSegs), >= 5,5 m zur
Gleisachse Typ 5, 0 3D-Ueberlappung und >= 3 m Abstand
zu allen Gebaeuden beider Tabellen, >= 25 m zu
Pfeiler-Mittelpunkten, Abstand der Fussabdruck-Kante
zu beiden Koordinatenachsen > 30 m, ausserhalb der
Hallen-Ausschlusszone, 0 Ueberlappung mit allen
gescannten Bestands-Boxen, Klammerbilanz und additive
Snippet-Integration in main_ps2.cpp (Include, Adapter,
Boot-Aufruf VOR Spieler-Block und vor Raumgitter;
im integrierten Baum wird die echte main_ps2.cpp
direkt geprueft, sonst eine Kopie mit den Snippets
aus main_ps2_p80_snippets.txt). Keine festen
Nachbarn: alle Nachbarzahlen kommen live aus den
Bestands-Headern und Datentabellen.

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

HERE = Path(__file__).resolve().parent          # .../_test
POC = HERE.parent                               # .../poc-ps2
HEADER = POC / "gta_ps2_gfx_freilichtbuehne_p80.h"
MAIN = POC / "main_ps2.cpp"
SNIPPETS = POC / "main_ps2_p80_snippets.txt"
REAL = POC / "hesepe_real_data.h"
VILLAGE = POC / "village_data.h"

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
    for m in re.finditer(r"\{(P80_KIND_\w+),\s*(P80_PART_\w+),\s*([^}]+)\}", src):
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
#include "gta_ps2_gfx_freilichtbuehne_p80.h"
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
    P80State st;
    P80Host host;
    const P80Def *one = 0;
    host.addBox = mockAdd;
    host.ctx = 0;
    printf("COUNT %d %d\n", p80BoxCount(), P80_BOX_COUNT);
    {
        int builtNow = p80Build(&st, &host);
        printf("BUILD %d %d %d\n", builtNow, mockCalls, st.builtBoxes);
    }
    printf("DEF %d %d %d\n", p80BoxDef(-1, &one), p80BoxDef(42, &one),
           p80BoxDef(0, &one));
    for (i = 0; i < P80_BOX_COUNT; i++) {
        const P80Def *d = &kP80Freilichtbuehne[i];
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
    src = Path(tmpdir) / "p80_tu.cpp"
    exe = Path(tmpdir) / "p80_tu.exe"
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


def parse_osm_roads():
    src = read(VILLAGE)
    block = src.split("kOsmRoadSegs[] = {", 1)[1].split(
        "kNumOsmRoadSegs", 1)[0]
    roads = []
    for m in re.finditer(r"\{(-?[\d.]+)f?,\s*(-?[\d.]+)f?,\s*"
                         r"(-?[\d.]+)f?,\s*(-?[\d.]+)f?,\s*(\d+)\}", block):
        x1, y1, x2, y2, kl = m.groups()
        roads.append((int(kl), float(x1), float(y1),
                      float(x2), float(y2), 0))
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


def parse_village_buildings():
    src = read(VILLAGE)
    block = src.split("kVillageBuildings[] = {", 1)[1].split(
        "kNumVillageBuildings", 1)[0]
    out = []
    for m in re.finditer(r"\{[^{}]*\}", block):
        inner = m.group(0)
        parts, cur, inq = [], "", False
        for ch in inner:
            if ch == '"':
                inq = not inq
                cur += ch
            elif ch == "," and not inq:
                parts.append(cur.strip()); cur = ""
            else:
                cur += ch
        parts.append(cur.strip())
        if len(parts) < 20:
            continue
        try:
            x = float(parts[2].rstrip("f"))
            y = float(parts[3].rstrip("f"))
            w = float(parts[4].rstrip("f"))
            d = float(parts[5].rstrip("f"))
            yaw = float(parts[18].rstrip("f"))
            hoehe = float(parts[19].rstrip("f}"))
        except ValueError:
            continue
        h = hoehe if hoehe > 0 else 3.5
        c = abs(math.cos(yaw))
        sn = abs(math.sin(yaw))
        ex = (c * w + sn * d) / 2.0
        ey = (sn * w + c * d) / 2.0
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
                if (50.0 <= a <= 90.0 and -164.0 <= b <= -132.0) or \
                   (50.0 <= b <= 90.0 and -164.0 <= a <= -132.0):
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


def geometry_checks(rows, roads, oro, buildings, vbuildings,
                    pboxes, ppoints, sweep):
    check(len(rows) == 42, "Genau 42 Boxen (P80_BOX_COUNT)",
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
    groups = [sum(1 for r in rows if r["kind"] == k) for k in range(8)]
    check(groups == [8, 3, 4, 8, 6, 5, 4, 4],
          "Gruppen 8+3+4+8+6+5+4+4", "gruppen=%s" % groups)
    glow_n = sum(1 for r in rows if r["glow"] == 1)
    check(glow_n == 8,
          "8 Leuchtflaechen (2 Mastkoepfe, 2 Portal-Spots, Fenster, "
          "Schild, 2 Hofleuchten, glow=1)", "glow=%d" % glow_n)

    A, B, C, D, E, F, G, H = range(8)
    # Buehne: Plinthe 0..0.25, Koerper .25..1.10, Vortritt
    # 0..0.70, Stufen 0..0.35, Pfosten .25..4.50 (auf der
    # Plinthe), Balken 4.50..4.95.
    ok = (zr(rows, A, 0, 0.0, 0.25) and zr(rows, A, 1, 0.25, 1.1)
          and zr(rows, A, 2, 0.0, 0.7) and zr(rows, A, 3, 0.0, 0.35)
          and zr(rows, A, 7, 0.0, 0.35) and zr(rows, A, 6, 4.5, 4.95))
    posts = [one(rows, A, 4), one(rows, A, 5)]
    ok = ok and all(p is not None and near(z0(p), 0.25)
                    and near(z1(p), 4.5) for p in posts)
    amax = max(z1(r) for r in rows if r["kind"] == A)
    plinth, body = one(rows, A, 0), one(rows, A, 1)
    beam = one(rows, A, 6)
    ok = ok and plinth["hx"] > body["hx"] and beam["hx"] > body["hx"]
    check(ok and near(amax, 4.95),
          "Buehne 1:1 (Podest bis 1,10, Portalbalken bis 4,95)",
          "max=%.2f" % amax)
    # Vorhang: Bahnen 1.10..4.50 rot flach, Behang 3.90..4.50.
    ok = True
    for part in (0, 1):
        cur = one(rows, B, part)
        ok = ok and cur is not None and near(z0(cur), 1.1) \
            and near(z1(cur), 4.5) and cur["glow"] == 0 \
            and cur["tex"] == -1 \
            and (cur["r"], cur["g"], cur["b"]) == (138, 32, 42)
    val = one(rows, B, 2)
    ok = ok and val is not None and near(z0(val), 3.9) \
        and near(z1(val), 4.5) \
        and (val["r"], val["g"], val["b"]) == (118, 26, 36)
    check(ok, "Vorhang 1:1 (2 Bahnen rot 1,10..4,50, Behang oben)")
    # Kulisse: Himmel 1.10..4.90, Huegel 1.10..2.00, Seiten
    # 1.10..3.60, alle flach (bemalt, kein glow).
    ok = (zr(rows, C, 0, 1.1, 4.9) and zr(rows, C, 1, 1.1, 2.0)
          and zr(rows, C, 2, 1.1, 3.6) and zr(rows, C, 3, 1.1, 3.6))
    ok = ok and all(r["tex"] == -1 and r["glow"] == 0
                    for r in rows if r["kind"] == C)
    sky = one(rows, C, 0)
    ok = ok and sky is not None \
        and (sky["r"], sky["g"], sky["b"]) == (168, 196, 224)
    check(ok, "Kulisse 1:1 (Himmel bis 4,90, Huegel/Seiten bemalt, kein glow)")
    # Sitzreihen: je y ein Unterbau (ab 0) + Bankbrett,
    # Oberkanten von der Buehne weg 0,45/0,90/1,35/1,80.
    bases = sorted((r for r in rows if r["kind"] == D and r["part"] == 0),
                   key=lambda r: -r["y"])
    tops = sorted((r for r in rows if r["kind"] == D and r["part"] == 1),
                  key=lambda r: -r["y"])
    ok = len(bases) == 4 and len(tops) == 4
    want_base = [(0.0, 0.3), (0.0, 0.75), (0.0, 1.2), (0.0, 1.65)]
    want_top = [(0.3, 0.45), (0.75, 0.9), (1.2, 1.35), (1.65, 1.8)]
    for base, top, (blo, bhi), (tlo, thi) in zip(bases, tops,
                                                 want_base, want_top):
        ok = ok and near(base["y"], top["y"]) \
            and near(z0(base), blo) and near(z1(base), bhi) \
            and near(z0(top), tlo) and near(z1(top), thi)
    check(ok, "4 Sitzreihen 1:1 (offen, Bankbretter 0,45..1,80 gestaffelt)")
    # Scheinwerfer: 2 Masten 0..4.30 + Koepfe glow 4.30..4.60,
    # 2 Portal-Spots glow 3.30..3.60.
    ok = zr(rows, E, 0, 0.0, 4.3) and zr(rows, E, 2, 0.0, 4.3)
    for part in (1, 3):
        head = one(rows, E, part)
        ok = ok and head is not None and head["glow"] == 1 \
            and head["tex"] == -1 and near(z0(head), 4.3) \
            and near(z1(head), 4.6)
    for part in (4, 5):
        spot = one(rows, E, part)
        ok = ok and spot is not None and spot["glow"] == 1 \
            and spot["tex"] == -1 and near(z0(spot), 3.3) \
            and near(z1(spot), 3.6)
    check(ok, "Scheinwerfer 1:1 (Masten/Koepfe bis 4,60, Portal-Spots glow)")
    # Kassenhaus: Koerper 0..2.60, Dach 2.60..2.90, Fenster
    # glow 1.25..2.15, Schild glow 2.30..2.55, Tuer blau.
    ok = zr(rows, F, 0, 0.0, 2.6) and zr(rows, F, 1, 2.6, 2.9) \
        and zr(rows, F, 4, 0.0, 2.0)
    win = one(rows, F, 2)
    sign = one(rows, F, 3)
    door = one(rows, F, 4)
    ok = ok and win is not None and win["glow"] == 1 \
        and near(z0(win), 1.25) and near(z1(win), 2.15) \
        and sign is not None and sign["glow"] == 1 \
        and near(z0(sign), 2.3) and near(z1(sign), 2.55) \
        and door is not None \
        and (door["r"], door["g"], door["b"]) == (52, 96, 150)
    check(ok, "Kassenhaus 1:1 (Koerper/Dach bis 2,90, Fenster+Schild glow)")
    # Zaun+Tor: alle 0..1.60, offene Torluecke 5,00 m im
    # Suedzaun vor dem Kassenfenster (Ostsegment bleibt).
    fences = [r for r in rows if r["kind"] == G]
    ok = len(fences) == 4 and all(near(z0(r), 0.0) and near(z1(r), 1.6)
                                  for r in fences)
    fsw, fse = one(rows, G, 0), one(rows, G, 1)
    ok = ok and fsw is not None and fse is not None \
        and near(fse["x"] - fse["hx"] - (fsw["x"] + fsw["hx"]), 5.0)
    check(ok, "Zaun+Tor 1:1 (0..1,60, Torluecke 5,00 m offen)")
    # Leuchten: 2 Masten 0..3.20 + Koepfe glow 3.20..3.42.
    posts = [r for r in rows if r["kind"] == H and r["part"] == 0]
    heads = [r for r in rows if r["kind"] == H and r["part"] == 1]
    ok = len(posts) == 2 and len(heads) == 2
    ok = ok and all(near(z0(p), 0.0) and near(z1(p), 3.2) for p in posts)
    ok = ok and all(near(z0(h), 3.2) and near(z1(h), 3.42)
                    and h["glow"] == 1 for h in heads)
    check(ok, "2 Hofleuchten 1:1 (Mast 0..3,20, Kopf 3,20..3,42 glow)")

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
    check(not bad_in, "Eigene 42 Boxen volumendisjunkt",
          "treffer=%s" % bad_in[:5])

    # Harte Abstaende zu allen Achsen (Real/OSM >= 4,5, Gleis Typ 5 >= 5,5).
    check(len(roads) >= 100, "Real-Achsen gelesen", "seg=%d" % len(roads))
    check(len(oro) >= 500, "OSM-Achsen gelesen", "seg=%d" % len(oro))
    rects = [aabb(r) for r in rows]

    def mindist(segs):
        best, who = 1e18, None
        for i, rc in enumerate(rects):
            for s in segs:
                d = seg_rect_dist(s, rc)
                if d < best:
                    best, who = d, (i, s)
        return best, who

    d_all, who_all = mindist([s for s in roads if s[0] != 5])
    check(d_all >= 4.5,
          "Abstand zu Real-Strassenachsen >= 4,5 m (Kante, alle Nicht-Gleis)",
          "min=%.3f m box=%s segtyp=%s" % (d_all, who_all[0],
                                           who_all[1][0]))
    d_osm, who_osm = mindist(oro)
    check(d_osm >= 4.5,
          "Abstand zu OSM-Strassenachsen >= 4,5 m (Kante, alle Klassen)",
          "min=%.3f m box=%s klasse=%s" % (d_osm, who_osm[0],
                                           who_osm[1][0]))
    gleis = [s for s in roads if s[0] == 5]
    d_gl, who_gl = mindist(gleis)
    check(d_gl >= 5.5,
          "Abstand zur Gleisachse Typ 5 >= 5,5 m",
          "min=%.3f m box=%s" % (d_gl, who_gl[0]))

    # Gebaeude beider Tabellen: 0 3D-Overlap, Abstand >= 3 m.
    check(len(buildings) >= 100, "Real-Gebaeude gelesen",
          "geb=%d" % len(buildings))
    bad_b, gap_b = [], 1e18
    for i, rc in enumerate(rects):
        for gb in buildings:
            if overlap3d(rc, gb):
                bad_b.append(i)
            gap_b = min(gap_b, gap2d(rc, gb))
    check(not bad_b and gap_b >= 3.0,
          "0 Ueberlappung, >= 3 m Abstand zu allen Real-Gebaeuden",
          "treffer=%s min_abstand=%.2f m" % (sorted(set(bad_b))[:6], gap_b))
    check(len(vbuildings) >= 500, "Village-Gebaeude gelesen",
          "geb=%d" % len(vbuildings))
    bad_v, gap_v = [], 1e18
    for i, rc in enumerate(rects):
        for gb in vbuildings:
            if overlap3d(rc, gb):
                bad_v.append(i)
            gap_v = min(gap_v, gap2d(rc, gb))
    check(not bad_v and gap_v >= 3.0,
          "0 Ueberlappung, >= 3 m Abstand zu allen Village-Gebaeuden",
          "treffer=%s min_abstand=%.2f m" % (sorted(set(bad_v))[:6], gap_v))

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
          "Roh-Sweep: kein Bestands-Code im Baufeld x[50..90] "
          "y[-164..-132]", "treffer=%s" % sweep[:5])

    # Achsen-Abstand > 30 m, Hallen-Ausschlusszone und
    # Pfeiler-Mittelpunkte (>= 25 m).
    fx0 = min(rc[0] for rc in rects); fx1 = max(rc[1] for rc in rects)
    fy0 = min(rc[2] for rc in rects); fy1 = max(rc[3] for rc in rects)
    check(fx0 > 30.0 and fy1 < -30.0,
          "Abstand zu beiden Achsen > 30 m (Footprint-Kante: "
          "x-min=%.2f zur y-Achse, |y-max|=%.2f zur x-Achse)"
          % (fx0, abs(fy1)),
          "footprint x[%.1f,%.1f] y[%.1f,%.1f]" % (fx0, fx1, fy0, fy1))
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
          ">= 25 m zu allen Bestands-Pfeiler-Mittelpunkten (Kante)",
          "min=%.2f m zu %s" % (cmin, cwho))
    check(fx0 > 0 and fy1 < 0,
          "Suedost-Lage: Footprint x>0 und y<0 (PS2)",
          "x[%.1f,%.1f] y[%.1f,%.1f]" % (fx0, fx1, fy0, fy1))


# ---------------------------------------------------------------- Main
def strip_code(src):
    src = re.sub(r"/\*.*?\*/", "", src, flags=re.S)
    src = re.sub(r"//[^\n]*", "", src)
    src = re.sub(r'"(?:\\.|[^"\\])*"', '""', src)
    src = re.sub(r"'(?:\\.|[^'\\])'", "''", src)
    return src


def is_subsequence(needle_lines, hay_lines):
    it = iter(hay_lines)
    for ln in needle_lines:
        for hl in it:
            if hl == ln:
                break
        else:
            return False
    return True


def snippet_sections():
    txt = read(SNIPPETS)
    marks = ["//[[P80-INCLUDE]]", "//[[P80-ADAPTER]]",
             "//[[P80-CALL]]", "//[[P80-END]]"]
    tokens = []
    pos = 0
    while pos < len(txt):
        nxt, which, at = None, None, -1
        for m in marks:
            i = txt.find(m, pos)
            if i >= 0 and (at < 0 or i < at):
                nxt, which, at = m, m, i
        if nxt is None:
            break
        tokens.append((which, at))
        pos = at + len(which)
    want = [marks[0], marks[3], marks[1], marks[3], marks[2], marks[3]]
    ok = [t[0] for t in tokens] == want \
        and txt.count(marks[0]) == 1 and txt.count(marks[1]) == 1 \
        and txt.count(marks[2]) == 1 and txt.count(marks[3]) == 3
    check(ok, "Snippet-Datei: Include/Adapter/Call je mit eigenem "
          "//[[P80-END]] getrennt, in Reihenfolge",
          "token=%s" % [t[0] for t in tokens])
    if not ok:
        return None
    p = [t[1] for t in tokens]
    ln = [len(t[0]) for t in tokens]
    return {
        "include": txt[p[0] + ln[0]:p[1]].strip("\n"),
        "adapter": txt[p[2] + ln[2]:p[3]].strip("\n"),
        "call": txt[p[4] + ln[4]:p[5]].strip("\n"),
    }


def build_augmented(secs):
    """Snippets in eine main_ps2.cpp-Kopie einfuegen (nur Kopie)."""
    lines = MAIN.read_bytes().decode("latin-1").split("\n")
    out = []
    done_include = done_adapter = done_call = False
    for ln in lines:
        if not done_include and '#include "gta_ps2_gfx_toepferei_p76.h"' in ln:
            out.append(ln)
            out.extend(secs["include"].split("\n"))
            done_include = True
            continue
        if not done_call and "p76BootHook();" in ln:
            out.append(ln)
            out.extend(secs["call"].split("\n"))
            done_call = True
            continue
        if not done_adapter and ln.startswith(
                "// ---- GTA-PS2-GFX-P67-WINDMUEHLE HOOK: Windmuehle (Adapter)"):
            out.extend(secs["adapter"].split("\n"))
            done_adapter = True
        out.append(ln)
    return out, (done_include, done_adapter, done_call)


def main_checks():
    check(MAIN.is_file(), "main_ps2.cpp vorhanden (Basis oder integriert)")
    if not MAIN.is_file():
        return "", ""
    base = MAIN.read_bytes().decode("latin-1")
    if '#include "gta_ps2_gfx_freilichtbuehne_p80.h"' in base:
        check(SNIPPETS.is_file(),
              "Snippet-Datei vorhanden (Doku zur Integration)")
        src, mode = base, "integriert (echte main_ps2.cpp)"
    else:
        secs = snippet_sections()
        check(secs is not None and all(secs[k].strip() for k in secs),
              "Snippet-Abschnitte nicht leer")
        if secs is None:
            return "", ""
        aug_lines, done = build_augmented(secs)
        check(all(done), "Snippet-Anker in Basis gefunden "
              "(Include nach P76, Adapter vor P67, Ruf nach p76)",
              "ank=%s" % (done,))
        check(is_subsequence(base.split("\n"), aug_lines),
              "Snippet-Kopie: 0 geloescht, nur Einfuegungen",
              "basis=%d zeilen, kopie=%d zeilen"
              % (len(base.split("\n")), len(aug_lines)))
        src = "\n".join(aug_lines)
        mode = "Snippet-Kopie"
    print("INFO  main_checks Modus: " + mode)
    code = strip_code(src)
    for a, b in (("{", "}"), ("[", "]")):
        check(code.count(a) == code.count(b),
              "Klammerbilanz %s%s (%s)" % (a, b, mode),
              "%d vs %d" % (code.count(a), code.count(b)))
    # ()-Bilanz: Die Basis selbst hat Delta -1 (Strings/Kommentare
    # gestrippt), also Delta-Gleichheit Ziel vs. Ziel ohne P80-
    # Abschnitte statt Absolutbilanz fordern.
    def paren_delta(s):
        c = strip_code(s)
        return c.count("(") - c.count(")")

    def without_p80(s):
        out, in_adapter = [], False
        for ln in s.split("\n"):
            if ln.startswith("// ---- GTA-PS2-GFX-P80-FREILICHTBUEHNE HOOK:"):
                in_adapter = True
                continue
            if in_adapter and ln.startswith("// ---- GTA-PS2-GFX-"):
                in_adapter = False
            if in_adapter:
                continue
            if '#include "gta_ps2_gfx_freilichtbuehne_p80.h"' in ln:
                continue
            if "p80BootHook(); //" in ln:
                continue
            out.append(ln)
        return "\n".join(out)

    bal = paren_delta(src)
    pbal = paren_delta(without_p80(src))
    check(bal == pbal, "Klammerbilanz () wie Basis ohne P80 (Delta gleich)",
          "ziel=%d basis=%d" % (bal, pbal))
    check(src.count('#include "gta_ps2_gfx_freilichtbuehne_p80.h"') == 1,
          "Include freilichtbuehne_p80 genau einmal")
    check("// GTA-PS2-GFX-P80-FREILICHTBUEHNE HOOK" in src,
          "Marker GTA-PS2-GFX-P80-FREILICHTBUEHNE gesetzt")
    check("static void p80BootHook() {" in src,
          "p80BootHook Definition vorhanden")
    check("numCpuBoxes + P80_BOX_COUNT + 2 > MAX_CPU_BOXES" in src,
          "Pool-Wache MAX_CPU_BOXES im Adapter")
    parts = src.split("GTA-PS2-GFX-P80-FREILICHTBUEHNE HOOK: "
                      "Freilichtbuehne (Adapter)", 1)
    blk = parts[1].split("// ---- GTA-PS2-GFX-P67-WINDMUEHLE", 1)[0] \
        if len(parts) > 1 else ""
    blk_code = re.sub(r"//[^\n]*", "", blk)
    blk_bal = blk_code.count("(") - blk_code.count(")")
    check("wallCols" not in blk_code and "appendCpuBox" in blk_code
          and "texTop" in blk_code and blk_bal == 0,
          "Adapter: 0 wallCols (Code), appendCpuBox, texTop, ()-Bilanz 0")
    bi = src.find("    p80BootHook();")
    check(src.count("    p80BootHook();") == 1,
          "Boot-Aufruf p80BootHook() genau einmal")
    pi = src.find("playerCpuStart = numCpuBoxes;")
    si = src.find("\n    boxSpatialBootHook(); // GTA-PS2-BOX-SPATIAL-TURBO")
    check(0 <= bi < pi, "p80BootHook() VOR playerCpuStart",
          "call=%d player=%d" % (bi, pi))
    check(0 <= bi < si, "p80BootHook() VOR boxSpatialBootHook",
          "call=%d spatial=%d" % (bi, si))
    return src, blk


def forbidden_check(adapter):
    pats = ["l" + "oc-", "w" + "t-"]
    targets = {"header": read(HEADER),
               "verifier": Path(__file__).resolve().read_text(
                   encoding="latin-1"),
               "adapter": adapter}
    if SNIPPETS.is_file():
        targets["snippets"] = read(SNIPPETS)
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
    oro = parse_osm_roads()
    buildings = parse_buildings()
    vbuildings = parse_village_buildings()
    pboxes, ppoints = scan_pillars()
    sweep = sweep_site_window()
    with tempfile.TemporaryDirectory() as tmp:
        dump = compile_and_dump(tmp)
        if dump is not None:
            head, rows = dump
            check(head[0] == "COUNT 42 42"
                  and head[1] == "BUILD 42 42 42"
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
            check(same, "Kompilat deckt Quelltabelle zeilengleich",
                  "quellen=%d kompilat=%d" % (len(src_rows), len(rows)))
            geometry_checks(rows, roads, oro, buildings, vbuildings,
                            pboxes, ppoints, sweep)
    _src, blk = main_checks()
    forbidden_check(blk)
    print("GESAMT: %d/%d PASS, %d FAIL"
          % (CHECKS[0] - len(FAILURES), CHECKS[0], len(FAILURES)))
    if FAILURES:
        for f in FAILURES:
            print("  FAIL: " + f)
    return 1 if FAILURES else 0


if __name__ == "__main__":
    sys.exit(main())
