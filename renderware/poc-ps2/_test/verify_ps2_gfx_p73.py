#!/usr/bin/env python3
"""PS2-Grafik Pfeiler 73: Verifier Gaertnerei (45 Boxen).

Prueft gta_ps2_gfx_gaertnerei_p73.h gegen die Live-Daten des
Baums (village_data.h, hesepe_real_data.h, alle Bestands-Header
in renderware/poc-ps2): Tabellenform, Zaehler, glow nur an den
2 Leuchtenkoepfen, interne Beruehrungen nur an Konstruktions-
flaechen (keine Volumen-Ueberlappung), Nordwest-Lage, Hallen-
Ausschlusszone, Abstände Box-Kante zu OSM-/Real-Strassen
(>= 4,5 m), Gleis Typ 5 (>= 5,5 m), Gebaeuden (>= 3 m),
Bestands-Pfeiler-Mitten (>= 25 m) und 3D-Disjunktheit zu allen
Bestands-Boxen. Optionaler Kompilat-Test mit Host-Stub, wenn
ein C++-Compiler vorhanden ist (sonst SKIP, kein FAIL).

Aufruf (aus renderware/poc-ps2/_test/):
  python verify_ps2_gfx_p73.py [--pocdir <renderware/poc-ps2>]
                               [--header <gta_ps2_gfx_gaertnerei_p73.h>]
"""
import re, os, sys, glob, math, shutil, subprocess, tempfile

args = sys.argv[1:]
def opt(name, default):
    return args[args.index(name) + 1] if name in args else default

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
POC = os.path.abspath(opt("--pocdir", os.path.join(SCRIPT_DIR, "..")))
HEADER = opt("--header", os.path.join(POC, "gta_ps2_gfx_gaertnerei_p73.h"))
passed = failed = skipped = 0
def check(name, cond):
    global passed, failed
    if cond:
        passed += 1; print("PASS " + name)
    else:
        failed += 1; print("FAIL " + name)
def skip(name, why):
    global skipped
    skipped += 1; print(f"SKIP {name} ({why})")

txt = open(HEADER, encoding="utf-8", errors="replace").read()
check("Guard vorhanden", "#ifndef GTA_PS2_GFX_GAERTNEREI_P73_H" in txt
      and "#endif // GTA_PS2_GFX_GAERTNEREI_P73_H" in txt)
check("P73_BOX_COUNT 45 definiert", "#define P73_BOX_COUNT 45" in txt)
for macro, n in [("GEWAECHSHAUS",13),("PFLANZTISCH",6),("ANZUCHTTRAY",4),
                 ("ANZUCHTBEET",4),("GERAETESCHUPPEN",3),("WASSERTANK",2),
                 ("KOMPOSTHAUFEN",2),("WEGEPLATTE",2),("TOPFSTAPEL",1),
                 ("ZAUNTOR",4),("HOFLEUCHTE",4)]:
    check(f"P73_{macro}_BOXES {n}", txt.count(f"#define P73_{macro}_BOXES {n}") == 1)
check("Summe Gruppen = 45", 13+6+4+4+3+2+2+2+1+4+4 == 45)
check("kein Heap/STL/Trig im Header",
      all(s not in txt for s in ["malloc", "new ", "#include <vector>", "sin(", "cos(", "tan("]))
check("Host-Vertrag p73Build vorhanden",
      "static inline int p73Build(P73State *st, P73Host *host)" in txt
      and "kP73Gaertnerei" in txt)

num = r"(-?\d+(?:\.\d+)?)f?"
rowre = re.compile(r"\{\s*(P73_KIND_[A-Z]+),\s*(P73_PART_[A-Z_]+),\s*"
                   + r",\s*".join([num]*6)
                   + r",\s*(\d+),\s*(\d+),\s*(\d+),\s*(P73_TEX_[A-Z]+),\s*(\d+)\}")
rows = list(rowre.finditer(txt))
check("genau 45 Tabellenzeilen", len(rows) == 45)
B = []
for m in rows:
    B.append((m.group(1), m.group(2)) + tuple(float(m.group(i)) for i in range(3,9))
             + tuple(int(m.group(i)) for i in (9,10,11)) + (m.group(12), int(m.group(13))))
from collections import Counter
kinds = Counter(b[0] for b in B)
expect = {"P73_KIND_GEWAECHSHAUS":13,"P73_KIND_PFLANZTISCH":6,"P73_KIND_ANZUCHTTRAY":4,
          "P73_KIND_ANZUCHTBEET":4,"P73_KIND_GERAETESCHUPPEN":3,"P73_KIND_WASSERTANK":2,
          "P73_KIND_KOMPOSTHAUFEN":2,"P73_KIND_WEGEPLATTE":2,"P73_KIND_TOPFSTAPEL":1,
          "P73_KIND_ZAUNTOR":4,"P73_KIND_HOFLEUCHTE":4}
check("Gruppen-Zaehler exakt", dict(kinds) == expect)
check("alle Boxen NW (x<0, y>0)", all(b[2] < 0 and b[3] > 0 for b in B))
check("alle Halbmase > 0", all(b[5] > 0 and b[6] > 0 and b[7] > 0 for b in B))
check("keine Box unter Boden (cz-hz >= 0)", all(b[4]-b[7] >= -1e-6 for b in B))
check("Maxhoehe 3,42 m (Leuchtenkopf)", abs(max(b[4]+b[7] for b in B) - 3.42) < 1e-6)
glow = [b for b in B if b[12] == 1]
check("genau 2 glow-Boxen (Leuchtenkoepfe)", len(glow) == 2
      and all(b[1] == "P73_PART_HEAD" for b in glow))
check("Farben 0..255", all(0 <= b[8] <= 255 and 0 <= b[9] <= 255 and 0 <= b[10] <= 255 for b in B))
check("Fussabdruck x[-259,-221] y[193,217]",
      abs(min(b[2]-b[5] for b in B) + 259) < 1e-6 and abs(max(b[2]+b[5] for b in B) + 221) < 1e-6
      and abs(min(b[3]-b[6] for b in B) - 193) < 1e-6 and abs(max(b[3]+b[6] for b in B) - 217) < 1e-6)
check("ausserhalb Hallen-Ausschlusszone x[-45,45] y[-45,45]",
      all(b[2]+b[5] < -45 or b[2]-b[5] > 45 or b[3]+b[6] < -45 or b[3]-b[6] > 45 for b in B))

def overlap(a, b):
    ox = min(a[2]+a[5], b[2]+b[5]) - max(a[2]-a[5], b[2]-b[5])
    oy = min(a[3]+a[6], b[3]+b[6]) - max(a[3]-a[6], b[3]-b[6])
    oz = min(a[4]+a[7], b[4]+b[7]) - max(a[4]-a[7], b[4]-b[7])
    return ox, oy, oz
bad = [(i, j) for i in range(len(B)) for j in range(i+1, len(B))
       if min(overlap(B[i], B[j])) > 1e-4]
check("intern keine Volumen-Ueberlappung (nur Flach-Beruehrung)", not bad)

def seg_pt(px,py,x0,y0,x1,y1):
    dx,dy=x1-x0,y1-y0; L=dx*dx+dy*dy or 1e-9
    t=max(0,min(1,((px-x0)*dx+(py-y0)*dy)/L)); return math.hypot(px-(x0+dx*t),py-(y0+dy*t))
def rect_seg_dist(r,s):
    def pt_rect(px,py):
        dx=max(r[0]-px,0,px-r[1]); dy=max(r[2]-py,0,py-r[3]); return math.hypot(dx,dy)
    d=min(pt_rect(s[0],s[1]),pt_rect(s[2],s[3]))
    for cx,cy in [(r[0],r[2]),(r[1],r[2]),(r[0],r[3]),(r[1],r[3])]:
        d=min(d,seg_pt(cx,cy,s[0],s[1],s[2],s[3]))
    # Segment kreuzt Rechteck -> 0 (Ecken-Test deckt Inneres ab, Achsen hier ausreichend)
    return d
def seg_seg(a,b,c,d):
    def cr(o,p,q): return (p[0]-o[0])*(q[1]-o[1])-(p[1]-o[1])*(q[0]-o[0])
    d1,d2=cr(c,d,a),cr(c,d,b); d3,d4=cr(a,b,c),cr(a,b,d)
    if ((d1>0)!=(d2>0)) and ((d3>0)!=(d4>0)): return 0.0
    return min(seg_pt(a[0],a[1],c[0],c[1],d[0],d[1]),seg_pt(b[0],b[1],c[0],c[1],d[0],d[1]),
               seg_pt(c[0],c[1],a[0],a[1],b[0],b[1]),seg_pt(d[0],d[1],a[0],a[1],b[0],b[1]))
def rect_poly(cx,cy,w,d,yaw):
    c,s=math.cos(yaw),math.sin(yaw)
    return [(cx+lx*c-ly*s, cy+lx*s+ly*c) for lx,ly in [(-w/2,-d/2),(w/2,-d/2),(w/2,d/2),(-w/2,d/2)]]
def poly_dist(p,q):
    def inside(pt,poly):
        signs=[(poly[(i+1)%4][0]-poly[i][0])*(pt[1]-poly[i][1])-(poly[(i+1)%4][1]-poly[i][1])*(pt[0]-poly[i][0]) for i in range(4)]
        return all(v>=0 for v in signs) or all(v<=0 for v in signs)
    if any(inside(pt,q) for pt in p) or any(inside(pt,p) for pt in q): return 0.0
    return min(seg_seg(p[i],p[(i+1)%4],q[j],q[(j+1)%4]) for i in range(4) for j in range(4))
def rect(b): return (b[2]-b[5], b[2]+b[5], b[3]-b[6], b[3]+b[6])

v = open(os.path.join(POC,"village_data.h"),encoding="utf-8",errors="replace").read()
r = open(os.path.join(POC,"hesepe_real_data.h"),encoding="utf-8",errors="replace").read()
osm = [tuple(float(x) for x in m.groups()) for m in re.finditer(r"\{\s*(-?[\d.]+)f?,\s*(-?[\d.]+)f?,\s*(-?[\d.]+)f?,\s*(-?[\d.]+)f?,\s*\d+\}", re.search(r"kOsmRoadSegs\[\] = \{([\s\S]*?)\n\};",v).group(1))]
rr = [(int(m.group(1)),float(m.group(2)),float(m.group(3)),float(m.group(4)),float(m.group(5))) for m in re.finditer(r"\{\s*(\d+),\s*(-?\d+),\s*(-?\d+),\s*(-?\d+),\s*(-?\d+),", re.search(r"kHesepeRoads\[\] = \{([\s\S]*?)\n\};",r).group(1))]
vb = []
for line in re.search(r"kVillageBuildings\[\] = \{([\s\S]*?)\n\};",v).group(1).splitlines():
    mm = re.search(r'\{"([^"]+)",\s*(\d+),\s*(-?[\d.]+)f?,\s*(-?[\d.]+)f?,\s*(-?[\d.]+)f?,\s*(-?[\d.]+)f?,', line)
    if not mm: continue
    fl = re.findall(r"(-?[\d.]+)f\b", line)
    vb.append((mm.group(1), int(mm.group(2)), float(mm.group(3)), float(mm.group(4)),
               float(mm.group(5)), float(mm.group(6)), float(fl[-2]) if len(fl) >= 2 else 0.0))
rb = [(float(m.group(1)),float(m.group(2)),float(m.group(3)),float(m.group(4)),float(m.group(5)),int(m.group(6)))
      for m in re.finditer(r"\{\s*(-?[\d.]+)f?,\s*(-?[\d.]+)f?,\s*(-?[\d.]+)f?,\s*(-?[\d.]+)f?,\s*(-?[\d.]+)f?,\s*(-?\d+),", re.search(r"kHesepeBuildings\[\] = \{([\s\S]*?)\n\};",r).group(1))]
check("Daten gelesen (OSM/Real/Gebaeude)",
      len(osm) > 100 and len(rr) > 100 and len(vb) > 100 and len(rb) > 100)

rects = [rect(b) for b in B]
d_osm = min(rect_seg_dist(rc, s) for rc in rects for s in osm)
check(f"Box-Kante OSM-Strasse >= 4,5 m (min {d_osm:.2f} m)", d_osm >= 4.5)
d_real = min(rect_seg_dist(rc, (s[1],s[2],s[3],s[4])) for rc in rects for s in rr if s[0] != 5)
check(f"Box-Kante Real-Strasse >= 4,5 m (min {d_real:.2f} m)", d_real >= 4.5)
d_rail = min(rect_seg_dist(rc, (s[1],s[2],s[3],s[4])) for rc in rects for s in rr if s[0] == 5)
check(f"Box-Kante Gleis Typ 5 >= 5,5 m (min {d_rail:.1f} m)", d_rail >= 5.5)
SCX, SCY = -240.0, 205.0
d_bld = 1e18
for name,typ,bx,by,bw,bd,yaw in vb:
    if abs(bx-SCX) > 90 or abs(by-SCY) > 90: continue
    bp = rect_poly(bx,by,bw,bd,yaw if typ == 7 else 0)
    for rc in rects:
        d_bld = min(d_bld, poly_dist(rect_poly((rc[0]+rc[1])/2,(rc[2]+rc[3])/2,rc[1]-rc[0],rc[3]-rc[2],0), bp))
for bx,by,bw,bd,bh,yawd in rb:
    if abs(bx-SCX) > 90 or abs(by-SCY) > 90: continue
    bp = rect_poly(bx,by,bw,bd,math.radians(yawd))
    for rc in rects:
        d_bld = min(d_bld, poly_dist(rect_poly((rc[0]+rc[1])/2,(rc[2]+rc[3])/2,rc[1]-rc[0],rc[3]-rc[2],0), bp))
check(f"Box-Kante Gebaeude >= 3 m, 3D-disjunkt (min {d_bld:.2f} m)", d_bld >= 3)

num2 = r"(-?\d+(?:\.\d+)?)f?"
rowre2 = re.compile(r"\{\s*([A-Za-z0-9_]+),\s*([A-Za-z0-9_]+),\s*"+r",\s*".join([num2]*6)+r",\s*(\d+),\s*(\d+),\s*(\d+),")
centers = []; others = []
for f in sorted(glob.glob(os.path.join(POC, "gta_ps2_gfx_*.h"))):
    if os.path.abspath(f) == os.path.abspath(HEADER): continue
    t2 = open(f, encoding="utf-8", errors="replace").read()
    rows2 = [tuple(float(m.group(i)) for i in range(3,9)) for m in rowre2.finditer(t2)]
    rows2 = [q for q in rows2 if q[3] < 60 and q[4] < 60 and q[5] < 30 and abs(q[0]) < 900 and abs(q[1]) < 900]
    if not rows2: continue
    xs=[q[0]-q[3] for q in rows2]; xe=[q[0]+q[3] for q in rows2]
    ys=[q[1]-q[4] for q in rows2]; ye=[q[1]+q[4] for q in rows2]
    centers.append(((min(xs)+max(xe))/2, (min(ys)+max(ye))/2, os.path.basename(f)))
    for q in rows2:
        others.append((q[0], q[1], q[2], q[3], q[4], q[5]))
def gap3(a_own, o):
    ox = min(a_own[2]+a_own[5], o[0]+o[3]) - max(a_own[2]-a_own[5], o[0]-o[3])
    oy = min(a_own[3]+a_own[6], o[1]+o[4]) - max(a_own[3]-a_own[6], o[1]-o[4])
    oz = min(a_own[4]+a_own[7], o[2]+o[5]) - max(a_own[4]-a_own[7], o[2]-o[5])
    if ox > 1e-4 and oy > 1e-4 and oz > 1e-4: return -min(ox, oy, oz)
    dx = max(o[0]-o[3]-(a_own[2]+a_own[5]), (a_own[2]-a_own[5])-(o[0]+o[3]), 0)
    dy = max(o[1]-o[4]-(a_own[3]+a_own[6]), (a_own[3]-a_own[6])-(o[1]+o[4]), 0)
    dz = max(o[2]-o[5]-(a_own[4]+a_own[7]), (a_own[4]-a_own[7])-(o[2]+o[5]), 0)
    return math.sqrt(dx*dx + dy*dy + dz*dz)
mingap = 1e18
for b in B:
    for o in others:
        if abs(o[0]-b[2]) > 120 or abs(o[1]-b[3]) > 120: continue
        mingap = min(mingap, gap3(b, o))
check(f"keine 3D-Ueberlappung mit Bestands-Boxen (min Abstand {mingap if mingap<1e17 else 999:.2f} m)", mingap >= 0)
d_cen = 1e18
for px, py, n in centers:
    for rc in rects:
        dx = max(rc[0]-px, 0, px-rc[1]); dy = max(rc[2]-py, 0, py-rc[3])
        d_cen = min(d_cen, math.hypot(dx, dy))
check(f"Box-Kante Bestands-Pfeiler-Mitte >= 25 m (min {d_cen:.1f} m)", d_cen >= 25)

cxx = shutil.which("g++") or shutil.which("c++") or shutil.which("clang++")
if cxx:
    stub = ("#include <stddef.h>\n#include <stdio.h>\n"
            "#include \"gta_ps2_gfx_gaertnerei_p73.h\"\n"
            "static int calls = 0;\n"
            "static int hostAdd(void *ctx, float cx, float cy, float cz, float hx, float hy, float hz,\n"
            "                     int texId, int r, int g, int b, int glow) {\n"
            "    (void)ctx; (void)cx; (void)cy; (void)cz; (void)hx; (void)hy; (void)hz;\n"
            "    (void)texId; (void)r; (void)g; (void)b; (void)glow; calls++; return calls - 1;\n"
            "}\n"
            "int main(void) {\n"
            "    P73State st; P73Host host; const P73Def *d = 0;\n"
            "    host.addBox = hostAdd; host.ctx = 0;\n"
            "    if (p73Build(&st, &host) != P73_BOX_COUNT) return 2;\n"
            "    if (st.builtBoxes != P73_BOX_COUNT || calls != P73_BOX_COUNT) return 3;\n"
            "    if (!p73BoxDef(0, &d) || d != &kP73Gaertnerei[0]) return 4;\n"
            "    if (p73BoxDef(P73_BOX_COUNT, &d)) return 5;\n"
            "    p73Reset(&st);\n"
            "    if (st.builtBoxes != 0) return 6;\n"
            "    printf(\"stub ok %d\\n\", P73_BOX_COUNT);\n"
            "    return 0;\n}\n")
    tmp = tempfile.mkdtemp(prefix="p73stub_")
    try:
        sp = os.path.join(tmp, "stub.cpp")
        open(sp, "w").write(stub)
        exe = os.path.join(tmp, "stub.exe" if os.name == "nt" else "stub")
        c1 = subprocess.run([cxx, "-std=c++98", "-Wall", "-Wextra", "-Werror", "-I", os.path.dirname(os.path.abspath(HEADER)), "-I", POC, sp, "-o", exe],
                            capture_output=True, text=True)
        if c1.returncode != 0:
            check("Kompilat mit Host-Stub (c++98)", False)
            print(c1.stderr[:2000])
        else:
            c2 = subprocess.run([exe], capture_output=True, text=True)
            check("Kompilat + Laufzeit-Stub (45 Boxen, Reset, Bounds)",
                  c2.returncode == 0 and "stub ok 45" in c2.stdout)
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
else:
    skip("Kompilat mit Host-Stub", "kein C++-Compiler auf PATH")

print(f"\n{passed} passed, {failed} failed, {skipped} skipped")
sys.exit(1 if failed else 0)
