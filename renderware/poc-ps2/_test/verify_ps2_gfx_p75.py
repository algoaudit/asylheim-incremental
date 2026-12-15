#!/usr/bin/env python3
"""Verify: PS2-Grafik Pfeiler 75 Mosterei mit Kelter.

Prueft gta_ps2_gfx_mosterei_p75.h (genau 45 statische
Boxen = 12 Presshaus/Kelter + 6 Annahme + 9 Obstkisten
+ 6 Faesser + 4 Lager + 4 Zaun + 4 Hoflicht,
0 wallCols, 0 neue Texturen, Licht nur glow) gegen den
strengen 1:1-Massstab (Spieler 1,75 m): alle Soll-Hoehen
je Gruppe, Kompilat mit g++ (-std=c++98 -Wall -Wextra
-Werror -pedantic -O2, 0 Warnungen) zeilengleich zur
Tabelle, endliche Koordinaten, Lage suedwestlich
(PS2 x<0, y<0), harter Abstand >= 4,5 m jeder Box-Kante
zu jeder Gleis- und Strassenachse aus hesepe_real_data.h
(Strassen >= 4,5 m, Gleis >= 5,5 m) und aus village_data.h
(OSM-Strassen >= 4,5 m, Gebaeude >= 3 m), 0 3D-Ueber-
lappung und >= 3 m Abstand zu allen Gebaeuden beider
Datensaetze, >= 25 m zu Pfeiler-Mittelpunkten aller
gescannten Bestands-Header (keine festen Nachbarn),
ausserhalb der Hallen-Ausschlusszone, Klammerbilanz und
Anker der main_ps2.cpp-Snippets (Include/Adapter/Aufruf)
sowie Vorschau (Topdown + Hoehenprofil, Temp-Datei).

Laufvarianten: (a) Patch-Ordner - Header und Snippets
liegen in renderware/poc-ps2/, die Bestands-Daten und
main_ps2.cpp kommen aus dem Vorlage-Baum
(%TEMP%/asylheim-wt/wt-ship11 oder Umgebungsvariable
ASYLHEIM_WT_POC auf dessen renderware/poc-ps2).
(b) Integriert im Baum - alles liegt lokal in einem
poc-ps2; dann werden zusaetzlich Reihenfolge und
Einbau in main_ps2.cpp direkt geprueft.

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
LOCAL_POC = HERE.parent                         # poc-ps2 (Patch oder Baum)
HEADER = LOCAL_POC / "gta_ps2_gfx_mosterei_p75.h"
SNIPPETS = LOCAL_POC / "main_ps2.cpp.p75-snippets.txt"


def find_poc():
    """Baum-poc-ps2 mit Real-Daten und Hauptdatei finden."""
    cands = []
    env = os.environ.get("ASYLHEIM_WT_POC")
    if env:
        cands.append(Path(env))
    cands.append(LOCAL_POC)
    tmp = os.environ.get("TEMP")
    if tmp:
        cands.append(Path(tmp) / "asylheim-wt" / "wt-ship11"
                     / "renderware" / "poc-ps2")
    for c in cands:
        if (c / "hesepe_real_data.h").is_file() and \
                (c / "main_ps2.cpp").is_file():
            return c
    return LOCAL_POC


POC = find_poc()
MAIN = POC / "main_ps2.cpp"
REAL = POC / "hesepe_real_data.h"
VILLAGE = POC / "village_data.h"
INTEGRATED = (MAIN.is_file()
              and 'gta_ps2_gfx_mosterei_p75.h' in MAIN.read_bytes()
              .decode("latin-1", "ignore"))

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
    for m in re.finditer(r"\{(P75_KIND_\w+),\s*(P75_PART_\w+),\s*([^}]+)\}", src):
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
#include "gta_ps2_gfx_mosterei_p75.h"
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
    P75State st;
    P75Host host;
    const P75Def *one = 0;
    host.addBox = mockAdd;
    host.ctx = 0;
    printf("COUNT %d %d\n", p75BoxCount(), P75_BOX_COUNT);
    {
        int builtNow = p75Build(&st, &host);
        printf("BUILD %d %d %d\n", builtNow, mockCalls, st.builtBoxes);
    }
    printf("DEF %d %d %d\n", p75BoxDef(-1, &one), p75BoxDef(45, &one),
           p75BoxDef(0, &one));
    for (i = 0; i < P75_BOX_COUNT; i++) {
        const P75Def *d = &kP75Mosterei[i];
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
    src = Path(tmpdir) / "p75_tu.cpp"
    exe = Path(tmpdir) / "p75_tu.exe"
    src.write_text(TU, encoding="latin-1")
    includes = []
    for inc in (str(LOCAL_POC), str(POC)):
        if inc not in includes:
            includes += ["-I", inc]
    cmd = [gxx, "-std=c++98", "-Wall", "-Wextra", "-Werror",
           "-pedantic", "-O2"] + includes + [str(src), "-o", str(exe)]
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


def parse_osm_roads():
    if not VILLAGE.is_file():
        return None
    src = read(VILLAGE)
    m = re.search(r"kOsmRoadSegs\[\]\s*=\s*\{(.*?)\};", src, re.S)
    if not m:
        return None
    segs = []
    for mm in re.finditer(r"\{\s*(-?[\d\.-]+)f?,\s*(-?[\d\.-]+)f?,\s*"
                          r"(-?[\d\.-]+)f?,\s*(-?[\d\.-]+)f?,\s*(\d+)\s*\}",
                          m.group(1)):
        segs.append((0, float(mm.group(1)), float(mm.group(2)),
                     float(mm.group(3)), float(mm.group(4)), 0))
    return segs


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


def parse_village_buildings():
    if not VILLAGE.is_file():
        return None
    src = read(VILLAGE)
    m = re.search(r"kVillageBuildings\[\]\s*=\s*\{(.*?)\n\};", src, re.S)
    if not m:
        return None
    out = []
    for line in m.group(1).splitlines():
        line = line.strip().rstrip(",")
        if not line.startswith("{"):
            continue
        vals = split_top(line[1:-1] if line.endswith("}") else line[1:])
        if len(vals) < 20:
            continue
        try:
            x, y = float(vals[2].rstrip("f")), float(vals[3].rstrip("f"))
            w, d = float(vals[4].rstrip("f")), float(vals[5].rstrip("f"))
            yaw = float(vals[18].rstrip("f"))
            hoehe = float(vals[19].rstrip("f"))
        except ValueError:
            continue
        c = abs(math.cos(yaw))
        s = abs(math.sin(yaw))
        ex = (c * w + s * d) / 2.0
        ey = (s * w + c * d) / 2.0
        out.append((x - ex, x + ex, y - ey, y + ey, 0.0, max(hoehe, 3.0)))
    return out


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
    """Alle Bestands-Boxen mappendefinierter Tabellen + Punkte.

    Scannt den Baum-poc-ps2 (POC) live; keine festen Nachbarn.
    Der eigene Header wird per Dateiname ausgeschlossen.
    """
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


def sweep_footprint(rects):
    """Roh-Sweep: Zahlenpaar-Mitte im eigenen Fussabdruck (live abgeleitet)."""
    fx0 = min(rc[0] for rc in rects); fx1 = max(rc[1] for rc in rects)
    fy0 = min(rc[2] for rc in rects); fy1 = max(rc[3] for rc in rects)
    hits = []
    for path in sorted(POC.glob("gta_ps2_gfx_*.h")) + \
            sorted(POC.glob("gta_hesepe_*.h")):
        if path.name == HEADER.name:
            continue
        src = read(path)
        for rm in re.finditer(r"\{[^{}]*\}", src, re.S):
            nums = [num_of(tok, {}) for tok in split_top(rm.group(0)[1:-1])]
            for a, b in zip(nums, nums[1:]):
                if a is None or b is None:
                    continue
                if (fx0 <= a <= fx1 and fy0 <= b <= fy1) or \
                   (fy0 <= a <= fy1 and fx0 <= b <= fx1):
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
    o3, o4 = orient(p3, p1, p4), orient(p3, p2, p4)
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


def geometry_checks(rows, roads, buildings, osm_roads, vil_buildings,
                    pboxes, ppoints, sweep):
    check(len(rows) == 45, "Genau 45 Boxen (P75_BOX_COUNT)",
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
    check(groups == [12, 6, 9, 6, 4, 4, 4],
          "Gruppen 12+6+9+6+4+4+4", "gruppen=%s" % groups)
    glow_n = sum(1 for r in rows if r["glow"] == 1)
    check(glow_n == 3, "3 Leuchtflaechen (Schild + 2 Leuchten, glow=1)",
          "glow=%d" % glow_n)
    check(all(r["x"] < 0 and r["y"] < 0 for r in rows),
          "Lage suedwestlich: alle Box-Mitten PS2 x<0 und y<0")

    A, B, Cc, D, E, F, G = range(7)
    # Presshaus: Waende 0..3.6, Dachstufen bis First 5.4, Sturz, Kelter.
    ok = (zr(rows, A, 0, 0.0, 0.15) and zr(rows, A, 1, 0.0, 3.6)
          and zr(rows, A, 2, 0.0, 3.6) and zr(rows, A, 3, 0.0, 3.6)
          and zr(rows, A, 4, 3.6, 3.95) and zr(rows, A, 5, 3.95, 4.65)
          and zr(rows, A, 6, 4.65, 5.4) and zr(rows, A, 7, 2.8, 3.6)
          and zr(rows, A, 8, 0.15, 0.95) and zr(rows, A, 9, 0.95, 2.15)
          and zr(rows, A, 10, 2.15, 3.05) and zr(rows, A, 11, 3.05, 3.45))
    amax = max(z1(r) for r in rows if r["kind"] == A)
    check(ok and near(amax, 5.4),
          "Kelter-Presshaus 1:1 (Waende 0..3,6, First 5,4, Kelter bis 3,45)",
          "first=%.2f" % amax)
    # Annahme: Buehne 0..0.35, Dach 3..3.3, Pfosten 0.35..3, Theke, Schild.
    ok = (zr(rows, B, 0, 0.0, 0.35) and zr(rows, B, 1, 3.0, 3.3)
          and zr(rows, B, 4, 0.35, 1.35))
    posts = [one(rows, B, p) for p in (2, 3)]
    ok = ok and all(p is not None and near(z0(p), 0.35)
                    and near(z1(p), 3.0) for p in posts)
    sign = one(rows, B, 5)
    ok = ok and sign is not None and sign["glow"] == 1 \
        and sign["tex"] == -1 and near(z0(sign), 2.3) \
        and near(z1(sign), 3.0)
    check(ok, "Apfelannahme 1:1 (Buehne/Vordach/Pfosten/Theke/Schild glow)")
    # Obstkisten: 3 Stapel je 3 Schichten beruehrend, Aepfel-Farben verschieden.
    crates = [r for r in rows if r["kind"] == Cc]
    centres = sorted(set((r["x"], r["y"]) for r in crates))
    ok = len(centres) == 3
    apple_cols = set()
    for (cx, cy) in centres:
        lay = sorted([r for r in crates if near(r["x"], cx)
                      and near(r["y"], cy)], key=z0)
        ok = ok and len(lay) == 3
        ok = ok and near(z1(lay[0]), z0(lay[1])) \
            and near(z1(lay[1]), z0(lay[2]))
        ok = ok and lay[0]["part"] == 0 and lay[1]["part"] == 1 \
            and lay[2]["part"] == 2
        ok = ok and lay[1]["hx"] < lay[0]["hx"]
        apple_cols.add((lay[2]["r"], lay[2]["g"], lay[2]["b"]))
    # Stapel 1 steht auf der Buehne (Unterkante 0,35), andere auf Boden 0.
    lows = sorted(z0(r) for r in crates if r["part"] == 0)
    ok = ok and near(lows[0], 0.0) and near(lows[1], 0.0) \
        and near(lows[2], 0.35)
    check(ok and len(apple_cols) == 3,
          "3 Obstkistenstapel 1:1 (2 Kisten + Aepfel, Farben rot/gelb/rotgelb)",
          "aepfel=%s" % sorted(apple_cols))
    # Faesser: 3 Koerper 0..1.25 mit Deckeln 1.25..1.37, eine Reihe.
    bodies = [r for r in rows if r["kind"] == D and r["part"] == 0]
    lids = [r for r in rows if r["kind"] == D and r["part"] == 1]
    ok = len(bodies) == 3 and len(lids) == 3
    ok = ok and all(near(z0(r), 0.0) and near(z1(r), 1.25) for r in bodies)
    ok = ok and all(near(z0(r), 1.25) and near(z1(r), 1.37) for r in lids)
    ok = ok and len(set(r["y"] for r in bodies)) == 1
    ok = ok and len(set(r["x"] for r in bodies)) == 3
    pairs = all(any(near(br["x"], lr["x"]) and near(br["y"], lr["y"])
                    for lr in lids) for br in bodies)
    check(ok and pairs, "3 Faesser 1:1 (Koerper 0..1,25, Deckel bis 1,37, Reihe)")
    # Lager: Koerper 0..2.8, Dach 2.8..3.05, Tuer 0..2, Fenster ohne glow.
    ok = (zr(rows, E, 0, 0.0, 2.8) and zr(rows, E, 1, 2.8, 3.05)
          and zr(rows, E, 2, 0.0, 2.0) and zr(rows, E, 3, 1.25, 2.15))
    win = one(rows, E, 3)
    ok = ok and win is not None and win["glow"] == 0 and win["tex"] == -1
    check(ok, "Lageranbau 1:1 (Koerper 0..2,80, Dach 3,05, Tuer/Fenster flach)")
    # Zaun+Tor: alle 0..1.5, Tor (part 1) gruen.
    fences = [r for r in rows if r["kind"] == F]
    gate = one(rows, F, 1)
    ok = len(fences) == 4 and all(near(z0(r), 0.0) and near(z1(r), 1.5)
                                  for r in fences)
    ok = ok and gate is not None and (gate["r"], gate["g"], gate["b"]) == (52, 110, 80)
    check(ok, "Zaun+Tor 1:1 (Holz 0..1,50, Tor gruen)")
    # Hoflicht: 2 Masten 0..3.2 + Koepfe glow 3.2..3.42.
    posts_l = [r for r in rows if r["kind"] == G and r["part"] == 0]
    heads = [r for r in rows if r["kind"] == G and r["part"] == 1]
    ok = len(posts_l) == 2 and len(heads) == 2
    ok = ok and all(near(z0(p), 0.0) and near(z1(p), 3.2) for p in posts_l)
    ok = ok and all(near(z0(h), 3.2) and near(z1(h), 3.42)
                    and h["glow"] == 1 for h in heads)
    ok = ok and all(any(near(p["x"], h["x"]) and near(p["y"], h["y"])
                        for h in heads) for p in posts_l)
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
    check(not bad_in, "Eigene 45 Boxen volumendisjunkt",
          "treffer=%s" % bad_in[:5])

    # Harter Abstand zu allen Achsen (Real-Strassen >=4,5, Gleis Typ 5 >=5,5).
    check(len(roads) >= 100, "Achsen-Segmente aus Real-Daten gelesen",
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

    d_all, who_all = mindist([s for s in roads if s[0] != 5])
    check(d_all >= 4.5,
          "Abstand zu Real-Strassenachsen >= 4,5 m (Kante, alle Nicht-Gleis)",
          "min=%.3f m box=%s segtyp=%s" % (d_all, who_all[0],
                                           who_all[1][0]))
    gleis = [s for s in roads if s[0] == 5]
    d_gl, who_gl = mindist(gleis)
    check(d_gl >= 5.5,
          "Abstand zur Gleisachse Typ 5 >= 5,5 m",
          "min=%.3f m box=%s" % (d_gl, who_gl[0]))

    # OSM-Strassen aus village_data.h (falls vorhanden).
    if osm_roads is not None:
        d_osm, who_osm = mindist(osm_roads)
        check(len(osm_roads) >= 100 and d_osm >= 4.5,
              "Abstand zu OSM-Strassenachsen >= 4,5 m (Kante)",
              "seg=%d min=%.3f m box=%s" % (len(osm_roads), d_osm, who_osm[0]))
    else:
        check(True, "village_data.h/OSM-Strassen nicht vorhanden, uebersprungen")

    # Gebaeude Real-Daten: 0 3D-Overlap, Abstand >= 3 m zu Waenden.
    check(len(buildings) >= 100, "Gebaeude aus Real-Daten gelesen",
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

    # Village-Gebaeude: >= 3 m Abstand (2D, yaw-konservativ).
    if vil_buildings is not None:
        gap_v = 1e18
        for rc in rects:
            for gb in vil_buildings:
                gap_v = min(gap_v, gap2d(rc, gb))
        check(len(vil_buildings) >= 500 and gap_v >= 3.0,
              ">= 3 m Abstand zu allen Village-Gebaeuden",
              "geb=%d min_abstand=%.2f m" % (len(vil_buildings), gap_v))
    else:
        check(True, "village_data.h/Gebaeude nicht vorhanden, uebersprungen")

    # Pfeiler: 0 3D-Overlap mit allen gescannten Bestands-Boxen (live).
    check(len(pboxes) >= 1000, "Bestands-Scan vollstaendig",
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
          "Roh-Sweep: kein Bestands-Code mit Mitte im eigenen Fussabdruck",
          "treffer=%s" % sweep[:5])

    # Hallen-Ausschlusszone und Pfeiler-Mittelpunkte (>= 25 m, live).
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


# ---------------------------------------------------------------- Main/Snip
def strip_code(src):
    src = re.sub(r"""//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*'""", " ", src, flags=re.S)
    return src


def snippet_checks():
    check(SNIPPETS.is_file(), "Snippet-Datei vorhanden",
          str(SNIPPETS))
    if not SNIPPETS.is_file():
        return
    src = SNIPPETS.read_bytes().decode("latin-1")
    check(src.count('#include "gta_ps2_gfx_mosterei_p75.h"') == 1,
          "Snippet: Include mosterei_p75 genau einmal")
    check("// GTA-PS2-GFX-P75-MOSTEREI HOOK" in src,
          "Snippet: Marker GTA-PS2-GFX-P75-MOSTEREI gesetzt")
    check(src.count("static void p75BootHook() {") == 1,
          "Snippet: p75BootHook Definition genau einmal")
    check("numCpuBoxes + P75_BOX_COUNT + 2 > MAX_CPU_BOXES" in src,
          "Snippet: Pool-Wache MAX_CPU_BOXES im Adapter")
    check("    p75BootHook();" in src,
          "Snippet: Boot-Aufruf vorhanden")
    # Adapter-Block extrahieren (zwischen Adapter-Marker und Snippet-3-Trennlinie).
    parts = src.split("GTA-PS2-GFX-P75-MOSTEREI HOOK: Mosterei (Adapter)", 1)
    blk = ""
    if len(parts) > 1:
        blk = parts[1].split("----------------------------------------------------", 1)[0]
    blk_code = re.sub(r"//[^\n]*", "", blk)
    blk_code = re.sub(r'"(?:\\.|[^"\\])*"', '""', blk_code)
    bal_ok = all(blk_code.count(a) == blk_code.count(b)
                 for a, b in (("{", "}"), ("[", "]"), ("(", ")")))
    check("wallCols" not in blk_code and "appendCpuBox" in blk_code
          and "texTop" in blk_code and "texSide" in blk_code
          and ".glow" in blk_code and bal_ok,
          "Snippet-Adapter: 0 wallCols (Code), appendCpuBox, texTop/texSide/glow, Klammern balanciert")
    check("PointLight" not in blk_code,
          "Snippet-Adapter: 0 PointLights (Code)")
    # Header-Code: keine PointLights, keine Wandkollisionen im Code.
    hcode = strip_code(read(HEADER))
    check("PointLight" not in hcode and "wallCol" not in hcode,
          "Header-Code: 0 PointLights, 0 wallCols")

    if not MAIN.is_file():
        check(False, "main_ps2.cpp im Baum-POC gefunden", str(MAIN))
        return
    msrc = MAIN.read_bytes().decode("latin-1")
    inc_anchor = '#include "gta_ps2_gfx_saegewerk_p72.h"'
    adp_anchor = "// ---- GTA-PS2-GFX-P71-REITSTALL HOOK: Reitstall (Adapter) ----"
    call_anchor = "p72BootHook(); // GTA-PS2-GFX-P72-SAEGEWERK HOOK"
    if INTEGRATED:
        ii = msrc.find('#include "gta_ps2_gfx_mosterei_p75.h"')
        ia = msrc.find(inc_anchor)
        check(msrc.count('#include "gta_ps2_gfx_mosterei_p75.h"') == 1
              and 0 <= ia < ii,
              "Integriert: Include nach SAEGEWERK_P72 genau einmal")
        ba = msrc.find("// ---- GTA-PS2-GFX-P75-MOSTEREI HOOK: Mosterei (Adapter) ----")
        p72a = msrc.find("// ---- GTA-PS2-GFX-P72-SAEGEWERK HOOK: Saegewerk (Adapter) ----")
        p71a = msrc.find(adp_anchor)
        check(0 <= p72a < ba < p71a,
              "Integriert: Adapter zwischen P72- und P71-Adapter")
        bi = msrc.find("    p75BootHook();")
        pi = msrc.find("playerCpuStart = numCpuBoxes;")
        si = msrc.find("\n    boxSpatialBootHook(); // GTA-PS2-BOX-SPATIAL-TURBO")
        check(0 <= bi < pi and 0 <= bi < si,
              "Integriert: p75BootHook() VOR playerCpuStart und Raumgitter",
              "call=%d player=%d spatial=%d" % (bi, pi, si))
        code = strip_code(msrc)
        check(code.count("{") == code.count("}")
              and code.count("[") == code.count("]")
              and code.count("(") == code.count(")"),
              "Integriert: Klammerbilanz main_ps2.cpp")
    else:
        check(msrc.count(inc_anchor) == 1,
              "Snippet-Anker: SAEGEWERK-Include genau einmal in main_ps2.cpp")
        check(msrc.count(adp_anchor) == 1,
              "Snippet-Anker: P71-Adapter-Kopf genau einmal")
        check(msrc.count(call_anchor) == 1,
              "Snippet-Anker: p72BootHook-Aufruf genau einmal")
        check("gta_ps2_gfx_mosterei_p75.h" not in msrc,
              "Snippet-Modus: main_ps2.cpp noch ohne P75 (Integrator traegt ein)")


# ---------------------------------------------------------------- Preview
def render_preview(rows, roads, buildings, tmpdir):
    from PIL import Image, ImageDraw, ImageFont
    rects = [aabb(r) for r in rows]
    fx0 = min(rc[0] for rc in rects); fx1 = max(rc[1] for rc in rects)
    fy0 = min(rc[2] for rc in rects); fy1 = max(rc[3] for rc in rects)
    pad = 14.0
    x0, x1, y0, y1 = fx0 - pad, fx1 + pad, fy0 - pad, fy1 + pad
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
        wdt = max(2, int(wid * 11))
        if typ == 5:
            d.line([px(sx1), py(sy1), px(sx2), py(sy2)],
                   fill=(64, 66, 70), width=wdt)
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
    d.text((px(fx0 + 1), py(fy1 - 1)), "PRESSHAUS/KELTER",
           fill=(255, 240, 180), font=big)
    d.text((L0 + 6, T1 + 8), "Mosterei Mitte (-235,-235), suedwestlich",
           fill=(230, 230, 230), font=small)
    R0, R1, RT, RB = 672, 1388, 96, 824
    py0, py1, pz1 = y0, y1, 6.0

    def qx(yy):
        return R0 + (yy - py0) / (py1 - py0) * (R1 - R0)

    def qz(z):
        return RB - z / pz1 * (RB - RT)

    d.rectangle([R0, RT, R1, RB], fill=(30, 36, 44),
                outline=(200, 200, 200))
    d.text((R0 + 6, RT - 20), "HOEHENPROFIL entlang y (z gestreckt)",
           fill=(255, 255, 255), font=big)
    d.line([R0, qz(0), R1, qz(0)], fill=(150, 138, 105), width=3)
    for zl, lab in ((1.75, "Spieler 1,75 m"), (3.6, "3,60 m Wand"),
                    (5.4, "5,40 m First")):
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
    d.text((R0 + 6, 40), "PFEILER 75: MOSTEREI",
           fill=(255, 255, 255), font=big)
    d.text((R0 + 6, 62), "45 Boxen (12/6/9/6/4/4/4), 1:1, Spieler 1,75 m",
           fill=(200, 200, 200), font=font)
    out = Path(tmpdir) / "p75_preview.png"
    img.save(str(out))
    return out, img.size


def main():
    check(HEADER.is_file(), "Header vorhanden", str(HEADER))
    if not HEADER.is_file():
        print("GESAMT: 0/1 PASS, 1 FAIL")
        return 1
    src, macros, src_rows = parse_header()
    check(macros.get("P75_BOX_COUNT") == 45,
          "P75_BOX_COUNT == 45", "macro=%s" % macros.get("P75_BOX_COUNT"))
    roads = parse_roads() if REAL.is_file() else []
    check(len(roads) > 0, "Real-Daten gelesen (Baum-POC)",
          "poc=%s" % POC)
    buildings = parse_buildings() if REAL.is_file() else []
    osm_roads = parse_osm_roads()
    vil_buildings = parse_village_buildings()
    pboxes, ppoints = scan_pillars()
    with tempfile.TemporaryDirectory() as tmp:
        dump = compile_and_dump(tmp)
        if dump is not None:
            head, rows = dump
            check(head[0] == "COUNT 45 45"
                  and head[1] == "BUILD 45 45 45"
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
            rects = [aabb(r) for r in rows]
            sweep = sweep_footprint(rects)
            geometry_checks(rows, roads, buildings, osm_roads,
                            vil_buildings, pboxes, ppoints, sweep)
            try:
                prev, size = render_preview(rows, roads, buildings, tmp)
                magic = prev.read_bytes()[:8]
                check(magic.startswith(b"\x89PNG") and size == (1400, 880)
                      and prev.stat().st_size > 8000,
                      "2D-Vorschau gerendert (1400x880 PNG, Temp)",
                      "size=%s bytes=%d" % (size, prev.stat().st_size))
            except ImportError as exc:
                check(False, "2D-Vorschau: PIL fehlt", str(exc))
    snippet_checks()
    print("GESAMT: %d/%d PASS, %d FAIL"
          % (CHECKS[0] - len(FAILURES), CHECKS[0], len(FAILURES)))
    if FAILURES:
        for f in FAILURES:
            print("  FAIL: " + f)
    return 1 if FAILURES else 0


if __name__ == "__main__":
    sys.exit(main())
