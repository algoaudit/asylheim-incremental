#!/usr/bin/env python3
"""Verify: PS2-Grafik Pfeiler 18 Nahbereichs-Veredelung (wt-142).

Prueft gta_ps2_gfx_hero_polish.h (genau 36 statische Boxen =
10 Park + 9 Container + 8 Schilder + 9 Hof/Dach, 0 wallCols),
kompiliert ihn mit MSYS2-g++ (-std=c++98 -Wall -Wextra
-Werror -pedantic -O2) zusammen mit hesepe_real_data.h,
haelt den Strassenabstand zu allen 154 Segmenten fuer die
Gruppen B/C/D ein (>= 4,2 m; Gruppe A sind flache Hof-
Linien), laesst Tuerkorridor und Bulli-Start frei, kollidiert
nicht mit den Solardach-Modulen aus
gta_ps2_gfx_heim_expansions_3d.h (wt-133) noch mit den
LAB-Dachboxen aus gta_ps2_gfx_details.h, prueft die
Klammerbilanz von main_ps2.cpp, den Boot-Hook VOR
playerCpuStart, --dry-run und die Idempotenz des Apply-
Skripts (2. Lauf = 0 Diff) und rendert die 2-teilige
Vorschau _preview/ps2_gfx_hero_polish_preview.png.

Exit 0 = alles gruen, 1 = mindestens ein Fehler.
"""
import hashlib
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
WT = POC.parent.parent                          # Worktree-Wurzel
HEADER = POC / "gta_ps2_gfx_hero_polish.h"
MAIN = POC / "main_ps2.cpp"
APPLY = POC / "tools" / "apply_ps2_gfx_hero_polish.py"
REAL = POC / "hesepe_real_data.h"
DETAILS = POC / "gta_ps2_gfx_details.h"
PREVIEW = POC / "_preview" / "ps2_gfx_hero_polish_preview.png"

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


# ---------------------------------------------------------------- Header
def parse_header():
    src = read(HEADER)
    macros = {}
    for m in re.finditer(r"#define\s+(HP_\w+)\s+(-?\d+)\b", src):
        macros[m.group(1)] = int(m.group(2))
    rows = []
    for m in re.finditer(r"\{(HP_KIND_\w+),\s*(HP_PART_\w+),\s*([^}]+)\}", src):
        f = [x.strip() for x in m.group(3).split(",")]
        rows.append({
            "kind": macros[m.group(1)], "part": macros[m.group(2)],
            "x": float(f[0].rstrip("f")), "y": float(f[1].rstrip("f")),
            "cz": float(f[2].rstrip("f")), "hx": float(f[3].rstrip("f")),
            "hy": float(f[4].rstrip("f")), "hz": float(f[5].rstrip("f")),
            "r": int(f[6]), "g": int(f[7]), "b": int(f[8]),
            "glow": int(f[9]),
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
#include "gta_ps2_gfx_hero_polish.h"
static int mockCalls = 0;
static int mockAdd(void *ctx, float cx, float cy, float cz,
                   float hx, float hy, float hz,
                   int r, int g, int b, int glow) {
    (void)ctx; (void)cx; (void)cy; (void)cz; (void)hx; (void)hy;
    (void)hz; (void)r; (void)g; (void)b; (void)glow;
    mockCalls++;
    return mockCalls - 1;
}
int main(void) {
    int i;
    HpState st;
    HpHost host;
    const HpDef *one = 0;
    host.addBox = mockAdd;
    host.ctx = 0;
    printf("COUNT %d %d\n", hpBoxCount(), HP_BOX_COUNT);
    {
        int builtNow = hpBuild(&st, &host);
        printf("BUILD %d %d %d\n", builtNow, mockCalls, st.builtBoxes);
    }
    printf("DEF %d %d %d\n", hpBoxDef(-1, &one), hpBoxDef(36, &one),
           hpBoxDef(0, &one));
    for (i = 0; i < HP_BOX_COUNT; i++) {
        const HpDef *d = &kHpProps[i];
        printf("%d %d %.4f %.4f %.4f %.4f %.4f %.4f %d %d %d %d\n",
               d->kind, d->part, d->x, d->y, d->cz, d->hx, d->hy,
               d->hz, d->r, d->g, d->b, d->glow);
    }
    return 0;
}
'''


def compile_and_dump(tmpdir):
    gxx = find_gxx()
    if not check(gxx is not None, "MSYS2-g++ gefunden"):
        return None
    src = Path(tmpdir) / "hp_tu.cpp"
    exe = Path(tmpdir) / "hp_tu.exe"
    src.write_text(TU, encoding="latin-1")
    cmd = [gxx, "-std=c++98", "-Wall", "-Wextra", "-Werror",
           "-pedantic", "-O2", "-I", str(POC), str(src), "-o", str(exe)]
    # MSYS2-g++ braucht sein bin-Verzeichnis im PATH (cc1plus/DLLs),
    # sonst bricht der Treiber lautlos mit Exit 1 ab.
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
                     "glow": int(f[11])})
    return head, rows


# ---------------------------------------------------------------- Geo
def parse_roads():
    src = read(REAL)
    block = src.split("kHesepeRoads[] = {", 1)[1].split("kNumHesepeRoads", 1)[0]
    roads = []
    for m in re.finditer(r"\{(\d+),\s*(-?\d+),\s*(-?\d+),\s*(-?\d+),"
                         r"\s*(-?\d+),", block):
        roads.append(tuple(int(x) for x in m.groups()))
    return roads


def dseg(px, py, x1, y1, x2, y2):
    dx, dy = x2 - x1, y2 - y1
    L = dx * dx + dy * dy
    t = 0.0 if L == 0 else max(0.0, min(1.0, ((px - x1) * dx +
                                             (py - y1) * dy) / L))
    return math.hypot(px - (x1 + t * dx), py - (y1 + t * dy))


def road_dist(px, py, roads):
    return min(dseg(px, py, r[1], r[2], r[3], r[4]) for r in roads)


def aabb(row):
    return (row["x"] - row["hx"], row["x"] + row["hx"],
            row["y"] - row["hy"], row["y"] + row["hy"],
            row["cz"] - row["hz"], row["cz"] + row["hz"])


def overlap2d(a, b):
    return not (a[1] <= b[0] or b[1] <= a[0] or a[3] <= b[2] or
                b[3] <= a[2])


HALL = (-14.2, 14.2, -8.2, 8.2)
DOOR = (-2.0, 2.0, -24.0, -8.15)
VAN = (-8.9, -4.1, -16.5, -14.5)
VAN_M = (-9.9, -3.1, -17.5, -13.5)
# Solardach aus wt-133 gta_ps2_gfx_heim_expansions_3d.h (Slots 0..5):
# 4 Module (x=+-6, y=+-3, cz=4.02, hx=2.2, hy=1.4, hz=0.07) +
# 2 Schienen (x=0, y=+-3, cz=3.88, hx=7.5, hy=0.12, hz=0.06).
SOLAR = [(-8.2, -3.8, 1.6, 4.4, 3.95, 4.09),
         (3.8, 8.2, 1.6, 4.4, 3.95, 4.09),
         (-8.2, -3.8, -4.4, -1.6, 3.95, 4.09),
         (3.8, 8.2, -4.4, -1.6, 3.95, 4.09),
         (-7.5, 7.5, 2.88, 3.12, 3.82, 3.94),
         (-7.5, 7.5, -3.12, -2.88, 3.82, 3.94)]
# LAB-Dachboxen aus gta_ps2_gfx_details.h (yaw 0): First + 2 Schornsteine.
LABROOF = [(-9.372, 9.372, -0.45, 0.45, 7.1, 8.0),
           (7.302, 8.602, -0.65, 0.65, 7.1, 9.5),
           (-8.602, -7.302, -0.65, 0.65, 7.1, 9.5)]


def overlap3d(a, b):
    return (overlap2d(a, b) and not (a[5] <= b[4] or b[5] <= a[4]))


def geometry_checks(rows, roads):
    park = [r for r in rows if r["kind"] == 0]
    cont = [r for r in rows if r["kind"] == 1]
    sign = [r for r in rows if r["kind"] == 2]
    yard = [r for r in rows if r["kind"] in (3, 4, 5)]

    check(len(park) == 10 and len(cont) == 9 and len(sign) == 8
          and len(yard) == 9,
          "Gruppen 10+9+8+9",
          "park=%d cont=%d sign=%d yard=%d" % (len(park), len(cont),
                                               len(sign), len(yard)))

    # Gruppe A: flach cz=0.035, weiss, ausserhalb der Halle.
    ok_a = all(abs(r["cz"] - 0.035) < 1e-6 and abs(r["hz"] - 0.018) < 1e-6
               and (r["r"], r["g"], r["b"]) == (232, 234, 238)
               and not overlap2d(aabb(r)[:4], HALL) for r in park)
    check(ok_a, "Gruppe A flach (z=0,035), weiss, ausserhalb Halle")

    # Gruppe B: 3x (Korpus/Dach/Einwurf) bei y=-20,8.
    ok_b = True
    for i in range(3):
        trio = cont[3 * i:3 * i + 3]
        if [t["part"] for t in trio] != [0, 1, 2]:
            ok_b = False
        if len(set((t["x"], t["y"]) for t in trio)) != 2:
            ok_b = False
        if any(t["y"] != -20.8 for t in trio[:2]):
            ok_b = False
    bodies = [cont[3 * i] for i in range(3)]
    ok_b = ok_b and [b["x"] for b in bodies] == [27.0, 29.6, 32.2]
    ok_b = ok_b and [(b["r"], b["g"], b["b"]) for b in bodies] == [
        (122, 84, 48), (44, 106, 62), (230, 230, 226)]
    check(ok_b, "Gruppe B 3 Container Braun/Gruen/Weiss je 3 Teile")

    # Gruppe C: 4 Pfosten+Tafeln an den Kreuzungen, weiss/grau.
    want = {(0.0, -68.0), (896.0, 168.0), (880.0, -608.0), (1053.0, -27.0)}
    got = set()
    ok_c = True
    for i in range(0, 8, 2):
        post, plate = sign[i], sign[i + 1]
        if (post["part"], plate["part"]) != (0, 1):
            ok_c = False
        if (post["x"], post["y"]) != (plate["x"], plate["y"]):
            ok_c = False
        if (plate["r"], plate["g"], plate["b"]) != (240, 240, 238):
            ok_c = False
        if (post["r"], post["g"], post["b"]) != (92, 96, 100):
            ok_c = False
        got.add((plate["x"], plate["y"]))
    check(ok_c and got == want, "Gruppe C 4 Schilder an Kreuzungen",
          "orte=%s" % sorted(got))

    # Gruppe D: 2 Holzstapel x2, Schuppen x2, Dach x3 (2 Vents+Antenne).
    wood = [r for r in rows if r["kind"] == 3]
    shed = [r for r in rows if r["kind"] == 4]
    roof = [r for r in rows if r["kind"] == 5]
    ok_d = (len(wood) == 4 and len(shed) == 2 and len(roof) == 3
            and [r["part"] for r in roof].count(0) == 2
            and [r["part"] for r in roof].count(1) == 1
            and wood[0]["x"] == wood[1]["x"] and wood[0]["y"] == wood[1]["y"]
            and wood[2]["x"] == wood[3]["x"] and wood[2]["y"] == wood[3]["y"]
            and shed[0]["x"] == shed[1]["x"] and shed[0]["y"] == shed[1]["y"])
    check(ok_d, "Gruppe D Holz x2 x2 + Schuppen x2 + Dach 2 Vents + Antenne")

    # Strassenabstand B/C/D (Mitte) + Schilder (Ecken) >= 4,2 m.
    mind = 1e9
    for r in cont + sign + yard:
        mind = min(mind, road_dist(r["x"], r["y"], roads))
    check(mind >= 4.2, "Strassenabstand B/C/D >= 4,2 m (Mitte)",
          "min=%.2f m ueber %d Segmente" % (mind, len(roads)))
    corner_min = 1e9
    for r in sign:
        for sx in (-1, 1):
            for sy in (-1, 1):
                corner_min = min(corner_min, road_dist(
                    r["x"] + sx * r["hx"], r["y"] + sy * r["hy"], roads))
    check(corner_min >= 4.2, "Schilder Ecken >= 4,2 m",
          "min=%.2f m" % corner_min)

    # Tuerkorridor frei (alle Boxen, Fussabdruck).
    bad_door = [i for i, r in enumerate(rows)
                if overlap2d(aabb(r)[:4], DOOR)]
    check(not bad_door, "LAB-Tuerkorridor frei", "treffer=%s" % bad_door)

    # Bulli-Start frei: keine Mitte im Van, keine erhoehte Box im Van+Rand.
    bad_c = [i for i, r in enumerate(rows)
             if VAN[0] <= r["x"] <= VAN[1] and VAN[2] <= r["y"] <= VAN[3]]
    bad_e = [i for i, r in enumerate(rows)
             if r["cz"] - r["hz"] > 0.1 and overlap2d(aabb(r)[:4], VAN_M)]
    check(not bad_c and not bad_e, "Bulli-Start frei",
          "mitten=%s erhoeht=%s" % (bad_c, bad_e))
    # A0..A3 mind. 0,4 m Fussabdruck-Abstand zum Van.
    def sep(a, b):
        dx = max(b[0] - a[1], a[0] - b[1], 0.0)
        dy = max(b[2] - a[3], a[2] - b[3], 0.0)
        return math.hypot(dx, dy)
    gap = min(sep(aabb(r)[:4], VAN) for r in park[:4])
    check(gap >= 0.4, "Bulli-Parkstriche >= 0,4 m vom Van", "min=%.2f" % gap)

    # Kein 3D-Overlap mit Solardach-Modulen / LAB-Dachboxen.
    bad_s = [i for i, r in enumerate(rows)
             if any(overlap3d(aabb(r), s) for s in SOLAR)]
    bad_r = [i for i, r in enumerate(rows)
             if r["kind"] == 5 and any(overlap3d(aabb(r), s)
                                       for s in LABROOF)]
    check(not bad_s and not bad_r, "Keine Kollision Solardach/LAB-Dach",
          "solar=%s labroof=%s" % (bad_s, bad_r))


# ---------------------------------------------------------------- Main
def strip_code(src):
    src = re.sub(r"/\*.*?\*/", "", src, flags=re.S)
    src = re.sub(r"//[^\n]*", "", src)
    src = re.sub(r'"(?:\\.|[^"\\])*"', '""', src)
    src = re.sub(r"'(?:\\.|[^'\\])'", "''", src)
    return src


def get_pristine_main():
    for ref in ("origin/main", "HEAD"):
        p = subprocess.run(["git", "-C", str(WT), "show",
                            ref + ":renderware/poc-ps2/main_ps2.cpp"],
                           capture_output=True)
        if p.returncode == 0 and p.stdout:
            return p.stdout.decode("latin-1")
    return None


def main_checks():
    src = read(MAIN)
    code = strip_code(src)
    for a, b in (("{", "}"), ("[", "]")):
        check(code.count(a) == code.count(b),
              "Klammerbilanz %s%s" % (a, b),
              "%d vs %d" % (code.count(a), code.count(b)))
    # ()-Bilanz: Die Basis-Datei enthaelt schon vor dem Patch eine
    # ungleiche ()-Zahl in Kommentaren/Strings (Altlast). Geprueft
    # wird deshalb: Die Bilanz-Differenz () bleibt gegenueber der
    # pristine Basis unveraendert, und der Adapter-Block selbst
    # ist in sich ausgeglichen.
    pristine = get_pristine_main()
    if pristine is not None:
        pcode = strip_code(pristine)
        bal = code.count("(") - code.count(")")
        pbal = pcode.count("(") - pcode.count(")")
        check(bal == pbal, "Klammerbilanz () wie Basis (Delta 0)",
              "patch=%d basis=%d" % (bal, pbal))
    else:
        check(code.count("(") == code.count(")"),
              "Klammerbilanz () absolut",
              "%d vs %d" % (code.count("("), code.count(")")))
    check(src.count('#include "gta_ps2_gfx_hero_polish.h"') == 1,
          "Include hero_polish genau einmal")
    check("// GTA-PS2-GFX-HERO-POLISH HOOK" in src,
          "Marker GTA-PS2-GFX-HERO-POLISH HOOK gesetzt")
    check("static void hpBootHook() {" in src
          and "static void hpBootHook();" in src,
          "hpBootHook Deklaration + Definition")
    check("numCpuBoxes + HP_BOX_COUNT + 2 > 3800" in src,
          "Pool-Wache cpuBoxes[3800] im Adapter")
    block = src.split("GTA-PS2-GFX-HERO-POLISH HOOK: Nahdetails "
                      "(Adapter)", 1)
    blk = block[1].split("static void vlRenderTickHook", 1)[0] \
        if len(block) > 1 else ""
    blk_code = re.sub(r"//[^\n]*", "", blk)
    blk_bal = blk_code.count("(") - blk_code.count(")")
    check("wallCols" not in blk_code and "appendCpuBox" in blk_code
          and blk_bal == 0,
          "Adapter: 0 wallCols (Code), appendCpuBox, ()-Bilanz 0")
    bi = src.find("    hpBootHook();")
    pi = src.find("playerCpuStart = numCpuBoxes;")
    check(0 <= bi < pi, "hpBootHook() VOR playerCpuStart",
          "call=%d player=%d" % (bi, pi))


def apply_checks(tmpdir):
    if not check(APPLY.is_file(), "Apply-Skript vorhanden"):
        return
    pristine = None
    for ref in ("origin/main", "HEAD"):
        p = subprocess.run(["git", "-C", str(WT), "show",
                            ref + ":renderware/poc-ps2/main_ps2.cpp"],
                           capture_output=True)
        if p.returncode == 0 and p.stdout:
            pristine = p.stdout
            break
    target = Path(tmpdir) / "main_copy.cpp"
    if pristine is not None:
        target.write_bytes(pristine)
        mode = "git-pristine"
    else:
        shutil.copyfile(MAIN, target)
        mode = "current (fallback)"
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
    check(p.returncode == 0, "apply --apply auf Kopie Exit 0",
          p.stdout.strip().splitlines()[-1] if p.stdout else "")
    p2 = run("--apply")
    check(p2.returncode == 0 and digest() == h1,
          "apply idempotent: 2. Lauf = 0 Diff")
    p3 = run("--dry-run")
    check(p3.returncode == 0 and digest() == h1,
          "--dry-run nach Apply unveraendert")


# ---------------------------------------------------------------- Preview
def render_preview(rows, roads):
    from PIL import Image, ImageDraw, ImageFont
    W, H = 1400, 780
    img = Image.new("RGB", (W, H), (24, 28, 32))
    d = ImageDraw.Draw(img)
    try:
        font = ImageFont.load_default()
        big = ImageFont.load_default(size=17)
    except TypeError:
        font = ImageFont.load_default()
        big = font
    # Links: LAB-Campus-Draufsicht, x [-34..40], y [-30..24]
    x0, x1, y0, y1 = -34.0, 40.0, -30.0, 24.0
    L0, L1, T0, T1 = 8, 688, 34, 772

    def px(x):
        return L0 + (x - x0) / (x1 - x0) * (L1 - L0)

    def py(y):
        return T1 - (y - y0) / (y1 - y0) * (T1 - T0)

    d.rectangle([L0, T0, L1, T1], fill=(86, 104, 72), outline=(200, 200, 200))
    for r in roads:
        if max(r[1], r[3]) < x0 or min(r[1], r[3]) > x1 or \
           max(r[2], r[4]) < y0 or min(r[2], r[4]) > y1:
            continue
        d.line([px(r[1]), py(r[2]), px(r[3]), py(r[4])],
               fill=(70, 72, 76), width=5)
    # Halle + First + Solar + Schornsteine
    d.rectangle([px(-14.2), py(8.2), px(14.2), py(-8.2)],
                fill=(150, 140, 120), outline=(40, 40, 40), width=2)
    d.line([px(-14.2), py(0), px(14.2), py(0)], fill=(110, 96, 76), width=3)
    d.text((px(-4.0), py(7.4)), "LAB-HALLE", fill=(20, 20, 20), font=big)
    for sx in (-6.0, 6.0):
        for sy in (-3.0, 3.0):
            d.rectangle([px(sx - 2.2), py(sy + 1.4), px(sx + 2.2),
                         py(sy - 1.4)], fill=(26, 56, 112),
                        outline=(190, 220, 255))
    for sx in (-7.952, 7.952):
        d.rectangle([px(sx - .65), py(.65), px(sx + .65), py(-.65)],
                    fill=(146, 90, 70), outline=(30, 30, 30))
    # Tuerkorridor + Hauptweg
    d.rectangle([px(-1.8), py(-8.2), px(1.8), py(-24)],
                fill=(170, 160, 140))
    d.rectangle([px(-.6), py(-8.2), px(.6), py(-8.2)], fill=(90, 60, 30))
    d.text((px(2.2), py(-13)), "TUER", fill=(255, 240, 180), font=font)
    # Bulli
    d.rectangle([px(-8.9), py(-14.5), px(-4.1), py(-16.5)],
                fill=(214, 120, 40), outline=(255, 220, 150), width=2)
    d.text((px(-8.7), py(-15.2)), "BULLI", fill=(255, 255, 255), font=font)
    for r in rows:
        if r["kind"] == 0:
            d.rectangle([px(r["x"] - r["hx"]), py(r["y"] + r["hy"]),
                         px(r["x"] + r["hx"]), py(r["y"] - r["hy"])],
                        fill=(232, 234, 238))
        elif r["kind"] == 1 and r["part"] == 0:
            d.rectangle([px(r["x"] - r["hx"]), py(r["y"] + r["hy"]),
                         px(r["x"] + r["hx"]), py(r["y"] - r["hy"])],
                        fill=(r["r"], r["g"], r["b"]),
                        outline=(255, 255, 255), width=2)
            lab = "BR" if r["x"] < 28 else ("GR" if r["x"] < 31 else "WE")
            d.text((px(r["x"] - r["hx"]), py(r["y"] - r["hy"] - 1.6)), lab,
                   fill=(255, 255, 255), font=font)
        elif r["kind"] == 3 and r["part"] == 0:
            d.rectangle([px(r["x"] - r["hx"]), py(r["y"] + r["hy"]),
                         px(r["x"] + r["hx"]), py(r["y"] - r["hy"])],
                        fill=(132, 94, 54), outline=(255, 230, 170))
        elif r["kind"] == 4 and r["part"] == 0:
            d.rectangle([px(r["x"] - r["hx"]), py(r["y"] + r["hy"]),
                         px(r["x"] + r["hx"]), py(r["y"] - r["hy"])],
                        fill=(88, 102, 76), outline=(255, 255, 255))
        elif r["kind"] == 5:
            cx, cy = px(r["x"]), py(r["y"])
            col = (255, 90, 220) if r["part"] == 1 else (210, 215, 220)
            d.rectangle([cx - 6, cy - 6, cx + 6, cy + 6], outline=col,
                        width=3)
            if r["part"] == 1:
                d.line([cx - 9, cy, cx + 9, cy], fill=col, width=2)
    d.text((L0 + 8, 10), "LAB-CAMPUS DRAUFSICHT: Parkbuchten, "
                         "Glascontainer, Holz/Schuppen, Dachdetails",
           fill=(240, 240, 240), font=big)
    d.text((L0 + 8, T1 - 22),
           "Weiss=Parkstriche A, BR/GR/WE=Container B, "
           "Magenta-Antenne + Silber=Vents",
           fill=(240, 240, 240), font=font)

    # Rechts oben: 4 Strassenschilder (Ansicht schematisch)
    R0, R1 = 704, 1392
    d.rectangle([R0, 34, R1, 380], fill=(52, 66, 84),
                outline=(200, 200, 200))
    d.text((R0 + 8, 10), "STRASSENSCHILDER (4x Pfosten+Tafel)",
           fill=(240, 240, 240), font=big)
    labels = ["Im Rehhagen / LAB-Zufahrt (0,-68)",
              "Im Rehhagen / B68 (896,168)",
              "Bahnhofstr. / Ortskern (880,-608)",
              "Kirchplatz (1053,-27)"]
    for i, lab in enumerate(labels):
        cx = R0 + 60 + i * 170
        gy = 320
        d.rectangle([cx - 52, gy - 118, cx + 52, gy - 78],
                    fill=(240, 240, 238), outline=(20, 20, 20), width=2)
        for k in range(2):
            d.rectangle([cx - 40, gy - 108 + k * 14, cx + 40,
                         gy - 100 + k * 14], fill=(40, 44, 60))
        d.rectangle([cx - 4, gy - 78, cx + 4, gy], fill=(92, 96, 100))
        d.line([R0 + 8, gy, R1 - 8, gy], fill=(200, 200, 200), width=2)
        words = lab.split(" (")
        for j, wline in enumerate(words):
            d.text((cx - 58, gy + 8 + j * 14), wline, fill=(235, 235, 235),
                   font=font)
    # Rechts unten: Hof-Nahansicht (Container/Holz/Schuppen flach)
    d.rectangle([R0, 410, R1, 772], fill=(96, 110, 88),
                outline=(200, 200, 200))
    d.text((R0 + 8, 386), "HOF-NAHANSICHT: Container, Holz, Schuppen",
           fill=(240, 240, 240), font=big)
    gy = 700
    d.line([R0 + 8, gy, R1 - 8, gy], fill=(230, 230, 230), width=3)
    conts = [((122, 84, 48), "BRAUN"), ((44, 106, 62), "GRUEN"),
             ((230, 230, 226), "WEISS")]
    for i, (col, lab) in enumerate(conts):
        cx = R0 + 90 + i * 150
        d.rectangle([cx - 55, gy - 95, cx + 55, gy], fill=col,
                    outline=(20, 20, 20), width=2)
        d.rectangle([cx - 58, gy - 108, cx + 58, gy - 95],
                    fill=(col[0] * 3 // 4, col[1] * 3 // 4,
                          col[2] * 3 // 4))
        d.rectangle([cx - 16, gy - 62, cx + 16, gy - 38],
                    fill=(25, 28, 26))
        d.text((cx - 30, gy + 8), lab, fill=(240, 240, 240), font=font)
    # Holzstapel + Schuppen
    cx = R0 + 500
    d.rectangle([cx - 60, gy - 52, cx + 60, gy], fill=(132, 94, 54),
                outline=(20, 20, 20), width=2)
    d.rectangle([cx - 64, gy - 62, cx + 64, gy - 52], fill=(96, 68, 40))
    for k in range(5):
        d.line([cx - 60, gy - 12 - k * 10, cx + 60, gy - 12 - k * 10],
               fill=(96, 68, 40), width=2)
    d.text((cx - 42, gy + 8), "KAMINHOLZ", fill=(240, 240, 240), font=font)
    cx = R1 - 75
    d.rectangle([cx - 55, gy - 105, cx + 55, gy], fill=(88, 102, 76),
                outline=(20, 20, 20), width=2)
    d.rectangle([cx - 62, gy - 120, cx + 62, gy - 105], fill=(60, 68, 56))
    d.text((cx - 34, gy + 8), "SCHUPPEN", fill=(240, 240, 240), font=font)
    d.text((R0 + 8, 736), "Parkstriche A flach am Boden (z=0,035), "
                          "3 Besucherbuchten Ost-Hof",
           fill=(240, 240, 240), font=font)
    PREVIEW.parent.mkdir(parents=True, exist_ok=True)
    img.save(PREVIEW)
    return PREVIEW


def main():
    roads = parse_roads()
    check(len(roads) == 154, "154 Strassensegmente geparst",
          "n=%d" % len(roads))
    src, macros, hrows = parse_header()
    check(HEADER.is_file(), "Header vorhanden")
    check(macros.get("HP_BOX_COUNT") == 36, "HP_BOX_COUNT = 36",
          "wert=%s" % macros.get("HP_BOX_COUNT"))
    check("wallCols" not in src, "Header: 0 wallCols")
    check("long long" not in src and "sinf(" not in src
          and "cosf(" not in src, "Header: kein long long / sinf / cosf")
    check(not re.search(r"#include\s*<(vector|string|map|list|memory)>",
                        src), "Header: kein STL-Include")
    for fn in ("hpBoxCount", "hpBoxDef", "hpReset", "hpBuild"):
        check(re.search(r"static inline \w+ " + fn + r"\(", src) is not None,
              "Funktion static inline: " + fn)
    check(len(hrows) == 36, "Header-Tabelle = 36 Zeilen",
          "n=%d" % len(hrows))

    with tempfile.TemporaryDirectory() as td:
        got = compile_and_dump(td)
        if got:
            head, crows = got
            check(head[0] == "COUNT 36 36", "hpBoxCount()=36", head[0])
            check(head[1] == "BUILD 36 36 36",
                  "hpBuild mock: 36 Host-Calls, 36 gebaut", head[1])
            check(head[2] == "DEF 0 0 1", "hpBoxDef Grenzen",
                  head[2])
            same = len(crows) == len(hrows) == 36
            if same:
                for a, b in zip(hrows, crows):
                    for k in ("kind", "part", "r", "g", "b", "glow"):
                        if a[k] != b[k]:
                            same = False
                    for k in ("x", "y", "cz", "hx", "hy", "hz"):
                        if abs(a[k] - b[k]) > 1e-4:
                            same = False
            check(same, "Kompilat == Header-Tabelle (36 Boxen)")
            if len(crows) == 36:
                geometry_checks(crows, roads)
        main_checks()
        apply_checks(td)

    if len(hrows) == 36 and not FAILURES:
        render_preview(hrows, roads)
        ok = PREVIEW.is_file() and PREVIEW.stat().st_size > 10000
        check(ok, "Preview gerendert", str(PREVIEW))
    else:
        print("SKIP  Preview (erst alle Checks gruen)")

    print("----")
    print("CHECKS=%d FAIL=%d" % (CHECKS[0], len(FAILURES)))
    for f in FAILURES:
        print("FEHLER: " + f)
    return 1 if FAILURES else 0


if __name__ == "__main__":
    sys.exit(main())
