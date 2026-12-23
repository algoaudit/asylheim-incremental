# -*- coding: utf-8 -*-
"""582: realistische Aussen-Props (TRASH_BIN/HYDRANT/UTILITY_BOX/GRASS519/
BOLLARD519/MAILBOX519) in play469_meshes_embedded.h ersetzen.

Alte Meshes: TRASH_BIN Grau-Mono x farbige Instance-Tints (85/115/200,
240/200/70, 100/140/100) = Neon-Toenne; HYDRANT Mono-Lachs (203,108,86)
x Tint (200,150,145) = Orange-Blob; UTILITY_BOX Mono-Hellgrau x warmer
Tint; GRASS519 Kenney-Blob (32 Tris) = Kristalle; MAILBOX519/BOLLARD519
Grundformen. Neue Meshes: gleiche BBox (mm, Z-up, Basis z=0), mehrteilige
Geometrie mit echten Teilfarben (gedaempft), Instance-Tints danach
neutral ~128 (_patch582_tints.py). Chirurgischer Splice wie 581
(gen_furniture581.py): nur Ziel-Slices + Defs, alle anderen Meshes
bytegleich; Aux-Arrays 539 betreffen nur Auto-IDs (49-105), unberuehrt.
DISJUNKT zu 581: keine der 581-IDs (12,13,14,15,21,22,23,24,25,27).

Aufruf: python -X utf8 gen_props582.py [kopf-pfad]
"""
import math, re, sys
from pathlib import Path

H = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(__file__).with_name("play469_meshes_embedded.h")
TARGETS = {26: "TRASH_BIN", 29: "HYDRANT", 35: "UTILITY_BOX",
           76: "GRASS519", 79: "BOLLARD519", 81: "MAILBOX519"}
# alte BBoxen (mm) zur Kontrolle: (xmin,xmax,ymin,ymax,zmax)
OLDBOX = {26: (-177, 177, -177, 177, 650), 29: (-101, 112, -123, 146, 709),
          35: (-479, 501, -391, 435, 1098), 76: (-446, 446, -446, 446, 550),
          79: (-95, 95, -95, 95, 880), 81: (-300, 300, -170, 170, 1410)}

def q8(v):
    return max(-127, min(127, int(round(v))))

class B:
    def __init__(self):
        self.v = []
        self.idx = {}
        self.t = []
    def vert(self, p):
        p = tuple(int(round(x)) for x in p)
        if p not in self.idx:
            self.idx[p] = len(self.v)
            self.v.append(p)
        return self.idx[p]
    def tri(self, a, b, c, col):
        pa, pb, pc = self.v[a], self.v[b], self.v[c]
        ux, uy, uz = pb[0]-pa[0], pb[1]-pa[1], pb[2]-pa[2]
        vx, vy, vz = pc[0]-pa[0], pc[1]-pa[1], pc[2]-pa[2]
        nx, ny, nz = uy*vz-uz*vy, uz*vx-ux*vz, ux*vy-uy*vx
        L = math.sqrt(nx*nx+ny*ny+nz*nz)
        if L < 1e-6:
            return
        s = 127.0 / L
        self.t.append((a, b, c, q8(nx*s), q8(ny*s), q8(nz*s), col[0], col[1], col[2]))
    def tri3(self, p1, p2, p3, col):
        a, b, c = self.vert(p1), self.vert(p2), self.vert(p3)
        self.tri(a, b, c, col)
    def box(self, cx, cy, cz, hx, hy, hz, col):
        self.box_axes((cx, cy, cz), (1, 0, 0), (0, 1, 0), (0, 0, 1), hx, hy, hz, col)
    def box_axes(self, cen, u, v, w, hu, hv, hw, col):
        P = []
        for su in (-1, 1):
            for sv in (-1, 1):
                for sw in (-1, 1):
                    P.append(tuple(cen[i] + su*hu*u[i] + sv*hv*v[i] + sw*hw*w[i] for i in range(3)))
        def quad(p1, p2, p3, p4, want):
            i1, i2, i3, i4 = (self.vert(P[p]) for p in (p1, p2, p3, p4))
            pa, pb, pc = P[p1], P[p2], P[p3]
            ux, uy, uz = pb[0]-pa[0], pb[1]-pa[1], pb[2]-pa[2]
            vx, vy, vz = pc[0]-pa[0], pc[1]-pa[1], pc[2]-pa[2]
            nx, ny, nz = uy*vz-uz*vy, uz*vx-ux*vz, ux*vy-uy*vx
            if nx*want[0] + ny*want[1] + nz*want[2] >= 0:
                self.tri(i1, i2, i3, col); self.tri(i1, i3, i4, col)
            else:
                self.tri(i1, i3, i2, col); self.tri(i1, i4, i3, col)
        neg = lambda a: tuple(-x for x in a)
        quad(0, 1, 3, 2, neg(u)); quad(4, 5, 7, 6, u)
        quad(0, 1, 5, 4, neg(v)); quad(2, 3, 7, 6, v)
        quad(0, 2, 6, 4, neg(w)); quad(1, 3, 7, 5, w)
    def cyl_z(self, cx, cy, z0, z1, r0, r1, col, seg=10, cap0=True, cap1=True, phase=0.0):
        bot = [(cx + r0*math.cos(phase+2*math.pi*i/seg), cy + r0*math.sin(phase+2*math.pi*i/seg), z0) for i in range(seg)]
        top = [(cx + r1*math.cos(phase+2*math.pi*i/seg), cy + r1*math.sin(phase+2*math.pi*i/seg), z1) for i in range(seg)]
        for i in range(seg):
            j = (i + 1) % seg
            self.tri3(bot[i], bot[j], top[j], col); self.tri3(bot[i], top[j], top[i], col)
        if cap1:
            for i in range(seg):
                j = (i + 1) % seg
                self.tri3((cx, cy, z1), top[i], top[j], col)
        if cap0:
            for i in range(seg):
                j = (i + 1) % seg
                self.tri3((cx, cy, z0), bot[j], bot[i], col)
    def cyl_x(self, x0, x1, cy, cz, r, col, seg=10):
        a = [(x0, cy + r*math.cos(2*math.pi*i/seg), cz + r*math.sin(2*math.pi*i/seg)) for i in range(seg)]
        b = [(x1, cy + r*math.cos(2*math.pi*i/seg), cz + r*math.sin(2*math.pi*i/seg)) for i in range(seg)]
        for i in range(seg):
            j = (i + 1) % seg
            self.tri3(a[i], a[j], b[j], col); self.tri3(a[i], b[j], b[i], col)
            self.tri3((x0, cy, cz), a[j], a[i], col)
            self.tri3((x1, cy, cz), b[i], b[j], col)
    def cyl_y(self, y0, y1, cx, cz, r, col, seg=10):
        a = [(cx + r*math.cos(2*math.pi*i/seg), y0, cz + r*math.sin(2*math.pi*i/seg)) for i in range(seg)]
        b = [(cx + r*math.cos(2*math.pi*i/seg), y1, cz + r*math.sin(2*math.pi*i/seg)) for i in range(seg)]
        for i in range(seg):
            j = (i + 1) % seg
            self.tri3(a[i], b[j], b[i], col); self.tri3(a[i], a[j], b[j], col)
            self.tri3((cx, y0, cz), a[i], a[j], col)
            self.tri3((cx, y1, cz), b[j], b[i], col)

def build_trash(b):
    # 2-Rad-Muelltonne gedeckt: Korpus anthrazit, Rippen, Deckel+Lippe,
    # Griffbuegel hinten, 2 Raeder + Achse. BBox x+-177 y+-177 z0..650
    body = (74, 78, 74); body_d = (62, 66, 62); lid = (94, 98, 94)
    met = (150, 154, 156); rubber = (28, 28, 30); hub = (118, 122, 126)
    b.box(0, 0, 340, 160, 160, 220, body)                    # Korpus z120..560
    b.box(0, 0, 140, 150, 152, 28, body_d)                   # untere Schuerze
    for rx in (-100, 0, 100):                                # Front-Rippen +Y
        b.box(rx, 163, 340, 16, 4, 200, body_d)
    for sx in (-163, 163):                                   # Seiten-Rippen
        b.box(sx, 0, 340, 4, 16, 200, body_d)
        b.box(sx, -80, 340, 4, 16, 200, body_d)
    b.box(0, -148, 95, 150, 22, 75, body_d)                  # Rueck-Unterbau (Radbereich)
    b.box(0, 0, 566, 170, 170, 12, body_d)                   # Deckel-Lippe/Uebergang
    b.box(0, 4, 600, 177, 173, 28, lid)                      # Deckel z572..628
    b.box(0, -60, 632, 120, 80, 8, (104, 108, 104))          # Deckel-Steg oben
    b.cyl_x(-118, 118, -164, 612, 12, met, seg=8)            # Griffbuegel hinten
    for sx in (-118, 118):
        b.box(sx, -158, 596, 13, 14, 26, body_d)             # Griffhalter
    b.cyl_x(-127, 127, -97, 82, 11, met, seg=8)              # Achse
    for sx in (-110, 110):
        b.cyl_x(sx-17, sx+17, -97, 82, 80, rubber, seg=12)   # Raeder
        b.cyl_x(sx-20, sx+20, -97, 82, 30, hub, seg=8)       # Naben
    b.box(0, 150, 95, 130, 20, 30, body_d)                   # vordere Fussleiste

def build_hydrant(b):
    # Ueberflurhydrant: Sockelflansch, Schaft satt-rot, Flanschring,
    # Haube kegel, Seitenkappen Silber + Frontkappe, Obermutter.
    # BBox x[-101,112] y[-123,146] z0..709, Mitte (5,11)
    red = (184, 50, 42); red_d = (152, 40, 34); red_l = (198, 62, 52)
    sil = (166, 170, 174); sil_d = (128, 132, 136); cx, cy = 5, 11
    b.cyl_z(cx, cy, 0, 30, 100, 100, red_d, seg=12)          # Bodenflansch
    b.cyl_z(cx, cy, 30, 52, 84, 84, red, seg=12)             # Sockelring
    b.cyl_z(cx, cy, 52, 430, 76, 70, red, seg=12, cap0=False)  # Schaft
    b.cyl_z(cx, cy, 430, 466, 92, 92, red_d, seg=12)         # Flanschring
    b.cyl_z(cx, cy, 466, 560, 70, 62, red_l, seg=12, cap0=False)  # Oberkoerper
    b.cyl_z(cx, cy, 560, 652, 62, 20, red, seg=12, cap0=False)    # Haube Kegel
    b.cyl_z(cx, cy, 652, 678, 20, 20, red_d, seg=8)          # Haubenkragen
    b.box(cx, cy, 692, 17, 17, 14, sil_d)                    # Obermutter
    b.cyl_x(58, 112, cy, 380, 30, sil, seg=10)               # Seitenkappe rechts
    b.cyl_x(-101, -48, cy, 380, 30, sil, seg=10)             # Seitenkappe links
    b.cyl_x(104, 112, cy, 380, 34, sil_d, seg=10)            # Kappenrand r
    b.cyl_x(-101, -93, cy, 380, 34, sil_d, seg=10)           # Kappenrand l
    b.cyl_y(52, 146, cx, 380, 32, sil, seg=10)               # Frontkappe +Y
    b.cyl_y(136, 146, cx, 380, 36, sil_d, seg=10)            # Front-Kappenrand
    b.cyl_z(cx, cy, 118, 138, 78, 78, red_d, seg=12, cap0=False, cap1=False)  # Zierring unten
    b.box(cx, cy+72, 380, 12, 10, 12, sil_d)                 # Front-Nippel

def build_utility(b):
    # Stromkasten: Betonsockel, Korpus graugruen, Dachlippe, 2 Tueren
    # mit Schloss/Griff, Lueftungsschlitze seitlich, Warnschild.
    # BBox x[-479,501] y[-391,435] z0..1098
    cab = (142, 146, 140); cab_d = (122, 126, 120); door = (132, 136, 130)
    conc = (118, 116, 110); met = (150, 154, 156); dark = (52, 54, 52)
    b.box(11, 22, 55, 460, 380, 55, conc)                    # Betonsockel
    b.box(11, 22, 580, 465, 385, 470, cab)                   # Korpus z110..1050
    b.box(11, 22, 1062, 479, 405, 13, cab_d)                 # Dachlippe
    b.box(-118, 410, 580, 105, 6, 430, door)                 # Tuer links +Y
    b.box(145, 410, 580, 122, 6, 430, door)                  # Tuer rechts +Y
    b.box(11, 413, 580, 5, 4, 430, cab_d)                    # Tuerspalte Mitte
    for sx in (-215, 240):                                   # Scharniere
        for cz in (280, 880):
            b.box(sx, 414, cz, 16, 5, 60, dark)
    b.cyl_z(-14, 418, 540, 640, 9, 9, met, seg=6)            # Tuergriff l
    b.cyl_z(36, 418, 540, 640, 9, 9, met, seg=6)             # Tuergriff r
    b.box(11, 416, 660, 20, 4, 26, dark)                     # Schloss
    for k, cz in enumerate((300, 360, 420)):                 # Lueftung -X
        b.box(-458, 22, cz, 6, 240, 16, dark)
    b.box(-160, 416, 950, 85, 4, 110, (206, 172, 62))        # Warnschild gelb
    b.box(-160, 418, 950, 60, 2, 70, dark)                   # Schildmitte dunkel
    b.cyl_y(330, 420, -260, 130, 26, dark, seg=8)            # Kabeleinlass vorn
    b.cyl_y(330, 420, 250, 130, 26, dark, seg=8)

def build_grass(b):
    # Graspolster: flache Grasnarbe + 18 Blatt-Karten gefaechert
    # (statt Kenney-Blob). BBox x+-446 y+-446 z0..550
    greens = [(86, 120, 58), (102, 138, 66), (70, 102, 48), (94, 128, 62)]
    b.cyl_z(0, 0, 0, 26, 150, 175, (66, 82, 46), seg=10)     # Narbe
    blades = []
    for i in range(3):                                       # aufrecht Mitte
        blades.append((i*120+30, 13, 535))
    for i in range(8):                                       # Mittelring
        blades.append((i*45+12, 27, 470 - (i % 3)*30))
    for i in range(7):                                       # Aussenring
        blades.append((i*51+24, 42, 410 - (i % 2)*40))
    for k, (az, el, ln) in enumerate(blades):
        a, e = math.radians(az), math.radians(el)
        d = (math.sin(e)*math.cos(a), math.sin(e)*math.sin(a), math.cos(e))
        rb = 55 + (k % 4)*22
        base = (d[0]*rb, d[1]*rb, 16)
        cen = tuple(base[i] + d[i]*(ln/2) for i in range(3))
        u = (-math.sin(a), math.cos(a), 0)
        w = (u[1]*d[2]-u[2]*d[1], u[2]*d[0]-u[0]*d[2], u[0]*d[1]-u[1]*d[0])
        hwdt = 17 if k < 11 else 19
        b.box_axes(cen, u, d, w, hwdt, ln/2, 3, greens[k % 4])

def build_bollard(b):
    # Poller: Bodenflansch, Schaft anthrazit, Weissband, Kugelkappe.
    # BBox x+-95 y+-95 z0..880
    dark = (54, 58, 64); dark_d = (42, 46, 52); band = (234, 234, 228)
    b.cyl_z(0, 0, 0, 34, 92, 92, dark_d, seg=12)             # Flansch
    b.cyl_z(0, 0, 34, 120, 74, 68, dark, seg=12, cap0=False)  # Sockelring
    b.cyl_z(0, 0, 120, 640, 62, 56, dark, seg=12, cap0=False)  # Schaft
    b.cyl_z(0, 0, 640, 725, 59, 58, band, seg=12, cap0=False, cap1=False)  # Reflexband
    b.cyl_z(0, 0, 725, 800, 56, 50, dark, seg=12, cap0=False)  # Hals
    b.cyl_z(0, 0, 800, 880, 50, 10, dark, seg=12, cap0=False)  # Kugelkappe

def build_mailbox(b):
    # Standbriefkasten: Bodenflansch, Pfosten, Korpus Postgelb gedaempft,
    # Regenklappe schraeg vorn, Einwurfschlitz dunkel, weisses Schild.
    # BBox x+-300 y+-170 z0..1410, Front (Schlitz/Schild) +Y
    post = (108, 112, 116); post_d = (78, 82, 86)
    yel = (226, 170, 52); yel_d = (202, 150, 44); yel_l = (238, 184, 64)
    slot = (36, 34, 28); white = (238, 238, 230); met = (158, 162, 166)
    b.box(0, 0, 14, 150, 115, 14, post_d)                    # Bodenflansch
    b.box(0, 0, 400, 42, 42, 390, post)                      # Pfosten
    b.box(0, 0, 760, 55, 55, 45, post_d)                     # Pfosten-Kragen
    b.box(0, 0, 1015, 268, 152, 295, yel)                    # Korpus z720..1310
    b.box(0, -156, 1015, 252, 6, 260, yel_d)                 # Rueckpanel -Y
    b.box(-272, 0, 1015, 6, 140, 260, yel_d)                 # Seitenpanel l
    b.box(272, 0, 1015, 6, 140, 260, yel_d)                  # Seitenpanel r
    b.box(0, 0, 1322, 295, 168, 16, yel_d)                   # Deckplatte
    tau = math.radians(28)
    u = (1, 0, 0); v = (0, math.cos(tau), -math.sin(tau)); w = (0, math.sin(tau), math.cos(tau))
    b.box_axes((0, 88, 1306), u, v, w, 295, 82, 11, yel_l)  # Regenklappe schraeg
    b.box(0, 154, 1145, 198, 6, 27, slot)                    # Einwurfschlitz
    b.box(0, 156, 1182, 198, 5, 11, met)                     # Schlitzklappe Metall
    b.box(0, 154, 975, 108, 5, 72, white)                    # Info-Schild weiss
    b.box(0, 157, 992, 78, 2, 9, post_d)                     # Schildzeilen
    b.box(0, 157, 968, 78, 2, 9, post_d)
    b.box(0, 154, 830, 180, 5, 16, yel_d)                    # Zierleiste/Tuerkante
    b.cyl_y(140, 168, 0, 1090, 13, post_d, seg=8)            # Schlossnippel

BUILDERS = {"TRASH_BIN": build_trash, "HYDRANT": build_hydrant,
            "UTILITY_BOX": build_utility, "GRASS519": build_grass,
            "BOLLARD519": build_bollard, "MAILBOX519": build_mailbox}

def _seg_spans(t, pat):
    m = re.search(pat, t)
    start = m.end()
    end = t.index("\n};", start)
    seg = t[start:end]
    spans = [mm.span() for mm in re.finditer(r"\{[^{}]*\}", seg)]
    return m, start, end, seg, spans

def main():
    raw = H.read_bytes()
    crlf = b"\r\n" in raw[:200000]
    nl = "\r\n" if crlf else "\n"
    sep = "," + nl + "    "
    t = raw.decode("utf-8", errors="surrogateescape")
    md = re.search(r"g_ps2Meshes\[MESH_COUNT\]\s*=\s*\{(.*?)\};", t, re.S)
    defs = [tuple(map(int, g[:4])) for g in re.findall(r"\{\s*(-?\d+),\s*(-?\d+),\s*(-?\d+),\s*(-?\d+),", md.group(1))]
    orig_rh = [(g[4], g[5]) for g in re.findall(r"\{\s*(-?\d+),\s*(-?\d+),\s*(-?\d+),\s*(-?\d+),\s*([\d.]+)f?,\s*([\d.]+)f?\s*\}", md.group(1))]
    assert len(defs) == len(orig_rh), (len(defs), len(orig_rh))
    for vi in (0, 1):
        tr = [(defs[i][vi*2], defs[i][vi*2] + defs[i][vi*2+1]) for i in TARGETS]
        for i in range(len(defs)):
            if i in TARGETS:
                continue
            a, bb = defs[i][vi*2], defs[i][vi*2] + defs[i][vi*2+1]
            for x, y in tr:
                assert not (a < y and x < bb), ("overlap", i, vi)
    built = {}
    for i in sorted(TARGETS):
        b = B()
        BUILDERS[TARGETS[i]](b)
        zmax = max(v[2] for v in b.v)
        rad = max(math.sqrt(v[0]**2 + v[1]**2 + (v[2]-zmax/2)**2) for v in b.v) / 1000.0
        built[i] = (b, rad, zmax / 2000.0)
        eb = OLDBOX[i]
        nb = (min(v[0] for v in b.v), max(v[0] for v in b.v), min(v[1] for v in b.v),
              max(v[1] for v in b.v), max(v[2] for v in b.v))
        ok = (nb[0] >= eb[0]-2 and nb[1] <= eb[1]+2 and nb[2] >= eb[2]-2 and
              nb[3] <= eb[3]+2 and nb[4] <= eb[4]+2)
        print("%s id%d alt v%d t%d -> neu v%d t%d bbox x[%d,%d] y[%d,%d] z[%d,%d] rad %.4f BBoxOK=%s %s" % (
            TARGETS[i], i, defs[i][1], defs[i][3], len(b.v), len(b.t),
            nb[0], nb[1], nb[2], nb[3], min(v[2] for v in b.v), nb[4], rad, ok,
            "" if ok else "ALT=%s" % (eb,)))
        assert ok, TARGETS[i]
    dv = sum(len(built[i][0].v) - defs[i][1] for i in TARGETS)
    dt = sum(len(built[i][0].t) - defs[i][3] for i in TARGETS)
    def splice(t, pat, fmt, get):
        _, start, end, seg, spans = _seg_spans(t, pat)
        reps = []
        for i, (b, rad, hz) in built.items():
            vo = defs[i][0] if get == "v" else defs[i][2]
            cnt = defs[i][1] if get == "v" else defs[i][3]
            texts = [fmt % e for e in (b.v if get == "v" else b.t)]
            reps.append((vo, cnt, texts))
        for vo, cnt, texts in sorted(reps, reverse=True):
            s, e = spans[vo][0], spans[vo+cnt-1][1]
            seg = seg[:s] + sep.join(texts) + seg[e:]
        return t[:start] + seg + t[end:]
    t = splice(t, r"g_ps2MeshVerts\[\]\s*=\s*\{", "{%d, %d, %d}", "v")
    t = splice(t, r"g_ps2MeshTris\[\]\s*=\s*\{", "{%d, %d, %d, %d, %d, %d, %d, %d, %d}", "t")
    def shift(off, vi):
        s = 0
        for i in TARGETS:
            o = defs[i][vi*2]; c = defs[i][vi*2+1]; nb = built[i][0]
            d = (len(nb.v) - c) if vi == 0 else (len(nb.t) - c)
            if o + c <= off:
                s += d
        return off + s
    _, start, end, seg, spans = _seg_spans(t, r"g_ps2Meshes\[MESH_COUNT\]\s*=\s*\{")
    assert len(spans) == len(defs), (len(spans), len(defs))
    for i in range(len(defs)-1, -1, -1):
        vo, vc, to, tc = defs[i]
        nvo, nto = shift(vo, 0), shift(to, 1)
        if i in TARGETS:
            b, rad, hz = built[i]
            nvc, ntc = len(b.v), len(b.t)
            rtxt, htxt = "%.4f" % rad, "%.4f" % hz
        else:
            nvc, ntc = vc, tc
            rtxt, htxt = "%.4f" % float(orig_rh[i][0]), "%.4f" % float(orig_rh[i][1])
        if (nvo, nvc, nto, ntc, rtxt, htxt) != (vo, vc, to, tc, orig_rh[i][0], orig_rh[i][1]):
            s, e = spans[i]
            seg = seg[:s] + ("{%d, %d, %d, %d, %sf, %sf}" % (nvo, nvc, nto, ntc, rtxt, htxt)) + seg[e:]
    t = t[:start] + seg + t[end:]
    out = t.encode("utf-8", errors="surrogateescape")
    H.write_bytes(out)
    print("delta verts %+d tris %+d | bytes alt %d neu %d (EE ~%+d B Mesh-Daten)" %
          (dv, dt, len(raw), len(out), dv*6 + dt*12))

if __name__ == "__main__":
    main()
