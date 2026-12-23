# -*- coding: utf-8 -*-
"""581: realistische Innenmoebel-Meshes (DESK/CHAIR/BED/COMPUTER/BENCH/TABLE/
POT/LAMP_FLOOR/SHELF) in play469_meshes_embedded.h ersetzen.

Alte Meshes: Story-Boxen fast einfarbig Orange (Vertex 229,153,100) x
Instance-Tint >128 = Neon-Block. Neue Meshes: gleiche BBox (mm, Z-up,
Basis z=0, Front-Richtung wie alt), mehrteilige Box-/Zylinder-Geometrie
mit echten Teilfarben (Holz/Metall/Stoff/Blanket/Display), Instance-Tint
danach neutral ~128 (_patch581_tints.py). Verts/Tris werden gespleisst,
g_ps2Meshes-Offets neu gerechnet; alle anderen Meshes unveraendert
(Auxiliar-Arrays 539/566/576 sind Subset-segmentiert, id<28 unberuehrt).

Aufruf: python -X utf8 gen_furniture581.py [kopf-pfad]
"""
import math, re, sys
from pathlib import Path

H = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(__file__).with_name("play469_meshes_embedded.h")
TARGETS = {12: "BED", 13: "DESK", 14: "CHAIR", 15: "COMPUTER", 21: "SHELF",
           22: "BENCH", 23: "TABLE", 24: "CRATE", 25: "POT", 27: "LAMP_FLOOR"}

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
        # P Index: u-Vorzeichen*4 + v*2 + w (0=-,1=+), Reihenfolge der
        # Schleifen: su aussen, sv, sw innen -> 0:--- 1:--+ 2:-+- 3:-++
        # 4:+-- 5:+-+ 6:++- 7:+++ ; Flaechen zyklisch, Richtung per
        # Normalen-Soll (want) geprueft (Renderer cullt ueber i8-Normale).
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
        quad(0, 1, 3, 2, neg(u)); quad(4, 5, 7, 6, u)      # -u / +u
        quad(0, 1, 5, 4, neg(v)); quad(2, 3, 7, 6, v)      # -v / +v
        quad(0, 2, 6, 4, neg(w)); quad(1, 3, 7, 5, w)      # -w / +w
    def cyl_z(self, cx, cy, z0, z1, r0, r1, col, seg=10, cap0=True, cap1=True, inward=False):
        bot = [(cx + r0*math.cos(2*math.pi*i/seg), cy + r0*math.sin(2*math.pi*i/seg), z0) for i in range(seg)]
        top = [(cx + r1*math.cos(2*math.pi*i/seg), cy + r1*math.sin(2*math.pi*i/seg), z1) for i in range(seg)]
        for i in range(seg):
            j = (i + 1) % seg
            if not inward:
                self.tri3(bot[i], bot[j], top[j], col); self.tri3(bot[i], top[j], top[i], col)
            else:
                self.tri3(bot[i], top[j], bot[j], col); self.tri3(bot[i], top[i], top[j], col)
        if cap1 and not inward:
            for i in range(seg):
                j = (i + 1) % seg
                self.tri3((cx, cy, z1), top[i], top[j], col)
        if cap0 and not inward:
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

WOOD_L = (188, 148, 98); WOOD_M = (168, 124, 78); WOOD_D = (128, 90, 52)
WOOD_XD = (112, 78, 44); MET_D = (50, 52, 56); MET_M = (112, 116, 120)
MET_L = (185, 189, 193); PLAST = (42, 44, 48); PLAST2 = (58, 62, 66)

def build_desk(b):
    # BBox x+-726 y+-388 z0..760, Front +Y (Schubladen vorn rechts)
    b.box(0, 0, 736, 726, 388, 24, WOOD_L)                 # Tischplatte (Ueberstand)
    b.box(0, 0, 700, 690, 352, 24, WOOD_D)                 # Platten-Unterbau/Schattenkante
    b.box(-702, 0, 356, 24, 388, 356, WOOD_M)              # linke Seitenwange
    b.box(528, 0, 356, 198, 388, 356, WOOD_M)              # rechter Schubladenkorpus
    b.box(-174, -364, 430, 504, 24, 282, WOOD_D)           # Rueckwand Kniebereich
    b.box(-174, 352, 55, 504, 36, 55, WOOD_M)              # Front-Sockel unter Kniefrei
    for cz, hz, col in ((630, 64, (182, 142, 92)), (470, 64, (182, 142, 92)), (250, 110, (176, 136, 88))):
        b.box(528, 394, cz, 180, 6, hz, col)               # Schubladenfronten +Y
        b.box(528, 406, cz, 55, 6, 10, MET_L)              # Griff
    b.box(-430, 120, 764, 150, 105, 4, (242, 240, 232))    # Papierstapel
    yaw = math.radians(12)
    b.box_axes((-420, 132, 770), (math.cos(yaw), math.sin(yaw), 0), (-math.sin(yaw), math.cos(yaw), 0), (0, 0, 1), 140, 95, 2, (248, 246, 240))
    b.box(-560, -210, 766, 120, 160, 6, (154, 98, 76))     # Aktenordner/-mappe
    b.box(-560, -210, 773, 60, 40, 2, (235, 232, 224))     # Etikett
    b.box(-260, 235, 768, 190, 62, 8, (48, 50, 54))        # Tastatur
    b.box(-260, 235, 777, 178, 52, 2, (105, 109, 114))     # Tastenfeld
    b.cyl_z(-600, 240, 760, 855, 42, 46, (96, 116, 138), seg=8)  # Becher
    b.box(-654, 240, 808, 6, 14, 28, (96, 116, 138))       # Becherhenkel

def build_chair(b):
    # BBox x+-181 y+-181 z0..850, Lehne -Y
    fab = (94, 100, 110)
    for sx in (-150, 150):
        for sy in (-150, 150):
            b.box(sx, sy, 220, 18, 18, 220, WOOD_D)        # schlanke Beine
    b.box(0, -150, 150, 150, 12, 16, WOOD_D)               # Querstreben
    b.box(0, 150, 150, 150, 12, 16, WOOD_D)
    b.box(-150, 0, 150, 12, 150, 16, WOOD_D)
    b.box(150, 0, 150, 12, 150, 16, WOOD_D)
    b.box(0, 0, 452, 181, 181, 24, WOOD_M)                 # Sitzrahmen
    b.box(0, 6, 482, 168, 172, 14, fab)                    # Sitzpolster Stoff
    for sx in (-163, 163):
        b.box(sx, -163, 668, 18, 18, 182, WOOD_M)          # Lehnenpfosten
    b.box(0, -163, 600, 163, 14, 34, WOOD_L)               # Lehnenlatten
    b.box(0, -163, 715, 163, 14, 34, WOOD_L)
    b.box(0, -163, 815, 181, 18, 35, WOOD_M)               # Oberkante

def build_bed(b):
    # BBox x+-533 y+-1050 z0..700, Kopfende -Y
    b.box(-505, 0, 250, 28, 1050, 70, WOOD_D)              # Seitenrahmen
    b.box(505, 0, 250, 28, 1050, 70, WOOD_D)
    b.box(-505, 0, 302, 30, 1050, 16, WOOD_M)
    b.box(505, 0, 302, 30, 1050, 16, WOOD_M)
    for sx in (-470, 470):
        for sy in (-950, 950):
            b.box(sx, sy, 90, 45, 45, 90, WOOD_XD)         # Beine
    b.box(0, 0, 335, 490, 980, 18, WOOD_D)                 # Lattenrost-Deck
    b.box(0, 1028, 340, 533, 22, 180, WOOD_M)              # Fussbrett
    b.box(0, 1028, 512, 533, 26, 22, WOOD_D)               # Fussleiste oben
    for sx in (-495, 495):
        b.box(sx, -1028, 440, 38, 22, 260, WOOD_M)         # Kopfpfosten
    for cz in (360, 490, 620):
        b.box(0, -1028, cz, 490, 18, 44, WOOD_L)           # Kopflattten (Spalten offen)
    b.box(0, 20, 430, 500, 960, 85, (232, 228, 218))       # Matratze
    b.box(0, 430, 532, 512, 560, 34, (108, 128, 142))      # Decke Fussbereich
    b.cyl_x(-512, 512, -135, 556, 28, (92, 112, 126))      # umgeschlagene Deckekante
    b.box(0, -760, 555, 330, 170, 55, (240, 236, 226))     # Kopfkissen

def build_computer(b):
    # BBox x+-280 y+-74 z0..420, Display +Y leicht gekippt (wie alt: n=(0,126,18))
    b.box(0, -5, 13, 200, 62, 13, (52, 56, 60))            # Standfuss
    b.box(0, -5, 30, 170, 50, 8, PLAST2)                   # Fuss-Oberteil
    b.box(0, -8, 90, 40, 20, 68, PLAST2)                   # Hals
    tau = math.radians(10)
    u = (1, 0, 0); v = (0, -math.sin(tau), math.cos(tau)); w = (0, math.cos(tau), math.sin(tau))
    C = (0, 0, 262)
    def at(dx, dy, dw):
        return tuple(C[i] + dx*u[i] + dy*v[i] + dw*w[i] for i in range(3))
    b.box_axes(C, u, v, w, 280, 150, 17, PLAST)            # Rahmen/Bezel
    b.box_axes(at(0, 0, -21), u, v, w, 258, 130, 4, (54, 58, 62))   # Rueckpanel
    b.box_axes(at(0, 0, 19), u, v, w, 250, 132, 3, (88, 112, 124))  # Display matt
    b.box_axes(at(0, 112, 23), u, v, w, 250, 16, 2, (150, 170, 166))  # Titelleiste
    b.box_axes(at(-198, 0, 23), u, v, w, 44, 112, 2, (66, 88, 100))   # Seitenleiste
    for dy, hu in ((58, 120), (6, 165), (-46, 95)):
        b.box_axes(at(-60 + 0, dy, 23), u, v, w, hu, 8, 2, (142, 162, 160))  # Textzeilen
    b.box_axes(at(238, -138, 19), u, v, w, 8, 4, 2, (110, 190, 120))  # Betriebs-LED

def build_bench(b):
    # BBox x+-220 y+-121 z0..531, Lehne -Y
    for cy in (-78, 0, 78):
        b.box(0, cy, 475, 220, 33, 16, (172, 130, 80))     # Sitzlatten mit Fugen
    for sx in (-150, 150):
        b.box(sx, 0, 445, 20, 100, 14, MET_D)              # Sitzauflage Metall
    for sx in (-200, 200):
        b.box(sx, 95, 225, 20, 20, 225, MET_D)             # Vorderbeine
        b.box(sx, -110, 265, 20, 22, 265, MET_D)           # Hinterbeine/Lehnenpfosten
        b.box(sx, 0, 140, 16, 100, 18, MET_D)              # Seitenstrebe
    b.box(0, 95, 60, 200, 14, 16, MET_D)                   # Fussstange
    b.box(0, -110, 512, 220, 16, 30, (172, 130, 80))       # Lehnenlatten
    b.box(0, -110, 415, 220, 16, 30, (172, 130, 80))

def build_table(b):
    # BBox x+-966 y+-513 z0..750
    b.box(0, 0, 725, 966, 513, 25, (184, 144, 94))         # Tischplatte
    b.box(0, 0, 672, 880, 430, 32, WOOD_D)                 # Zarge (eingesetzt)
    for sx in (-850, 850):
        for sy in (-400, 400):
            b.box(sx, sy, 350, 35, 35, 350, WOOD_XD)       # schlanke Beine
    for sx in (-850, 850):
        b.box(sx, 0, 140, 24, 400, 30, WOOD_D)             # Seitenstreben
    b.box(0, -400, 140, 850, 24, 30, WOOD_D)               # Rueckstrebe

def build_pot(b):
    # Topfpflanze: Terrakotta-Topf + Erde + Faecheuer-Blattwedel (statt 2 Wuerfel)
    terra = (172, 98, 64); terra_d = (150, 84, 54)
    b.cyl_z(0, 0, 0, 18, 70, 70, terra_d, seg=10)          # Untersatzrand
    b.cyl_z(0, 0, 18, 185, 72, 84, terra, seg=10, cap1=False)   # Topfkoerper offen
    b.cyl_z(0, 0, 185, 222, 92, 92, terra_d, seg=10, cap0=False, cap1=False)  # Randwulst
    b.cyl_z(0, 0, 190, 216, 88, 88, (70, 54, 38), seg=10)  # Erde (fuellt Randwulst)
    b.cyl_z(0, 0, 216, 300, 9, 7, (84, 102, 60), seg=6, cap0=False)  # Stengel
    greens = [(62, 110, 52), (74, 128, 58), (52, 96, 48)]
    leaves = []
    for i in range(3):                                     # aufrechte Mittelblaetter
        leaves.append((i * 120 + 40, 15, 300 - i * 15))
    for i in range(7):                                     # Faecheuer aussen
        leaves.append((i * 51 + 18, 36 + (i % 3) * 6, 205 + (i % 2) * 22))
    for k, (az, el, ln) in enumerate(leaves):
        a, e = math.radians(az), math.radians(el)
        d = (math.sin(e)*math.cos(a), math.sin(e)*math.sin(a), math.cos(e))
        base = (d[0]*18, d[1]*18, 232)
        cen = tuple(base[i] + d[i]*(ln/2 - 14) for i in range(3))
        u = (-math.sin(a), math.cos(a), 0)
        w = (u[1]*d[2]-u[2]*d[1], u[2]*d[0]-u[0]*d[2], u[0]*d[1]-u[1]*d[0])
        hwdt = 19 if k >= 3 else 16
        b.box_axes(cen, u, d, w, hwdt, ln/2, 3, greens[k % 3])

def build_lamp(b):
    # Stehlampe: runder Fuss, schlanker Holm, konischer Schirm warm
    b.cyl_z(0, 0, 0, 22, 125, 125, MET_D, seg=10)          # Bodenplatte
    b.cyl_z(0, 0, 22, 40, 95, 95, (66, 68, 72), seg=10)    # Fusskuppel
    b.cyl_z(0, 0, 40, 1400, 13, 13, MET_D, seg=8, cap0=False, cap1=False)  # Holm
    cream = (234, 210, 162)
    b.cyl_z(0, 0, 1245, 1575, 150, 108, cream, seg=10, cap0=False, cap1=False)  # Schirm aussen
    b.cyl_z(0, 0, 1252, 1568, 146, 104, (214, 184, 132), seg=10, cap0=False, cap1=False, inward=True)  # Schirm innen
    b.cyl_z(0, 0, 1575, 1592, 108, 108, cream, seg=10)     # Schirm-Deckel
    b.cyl_z(0, 0, 1290, 1370, 26, 26, (255, 232, 172), seg=8)  # Gluehbirne

def build_shelf(b):
    # Regal: Seitenteile + 5 Boeden offen (beidseitig), Buecher/Kisten/Glaeser
    pal = [(140, 84, 66), (96, 118, 96), (104, 122, 142), (158, 138, 92), (122, 100, 124), (168, 120, 74)]
    for sx in (-390, 390):
        b.box(sx, 0, 900, 19, 256, 900, WOOD_M)            # Seiten
    for cz, hz in ((25, 25), (455, 15), (885, 15), (1315, 15), (1785, 15)):
        b.box(0, 0, cz, 409, 256, hz, WOOD_L if cz > 100 else WOOD_D)  # Boeden
    for sx in (-200, 200):
        b.box(sx, -246, 900, 25, 10, 900, WOOD_D)          # Rueckstreben (offen)
    def bookrow(x0, surface, n, seed=0):
        x = x0
        for i in range(n):
            wdt = 40 + ((i * 7 + seed) % 3) * 12
            hgt = 220 + ((i * 11 + seed) % 3) * 28
            b.box(x + wdt/2, -10, surface + hgt/2, wdt/2, 170, hgt/2, pal[(i + seed) % 6])
            x += wdt + 4
        return x
    bookrow(-365, 470, 8, 0)                               # Regal 1: Buecher
    b.box(215, -20, 565, 110, 180, 95, (176, 150, 110))    # Archivkiste
    b.box(215, -20, 668, 114, 184, 8, (160, 136, 96))      # Kastendeckel
    for gx in (-300, -185, -70):                           # Regal 2: Glaeser/Töpfe
        b.cyl_z(gx, -40, 900, 1012, 38, 34, pal[abs(gx) % 6], seg=8)
        b.cyl_z(gx, -40, 1012, 1024, 36, 36, WOOD_D, seg=8)
    bookrow(60, 900, 5, 2)
    bookrow(-365, 1330, 9, 4)                              # Regal 3: Buecher
    b.box(280, -30, 1425, 85, 170, 95, (110, 124, 138))    # Lagerbox
    b.box(280, -30, 1528, 89, 174, 8, (96, 110, 124))
    b.box(-220, -20, 145, 150, 180, 95, (176, 150, 110))   # Bodenregal: Kiste
    b.box(160, -20, 125, 170, 150, 75, (156, 84, 66))      # Werkzeugkasten
    b.box(160, -20, 206, 80, 20, 8, MET_D)                 # Kastengriff

def build_crate(b):
    # Holzkiste offen: Eckpfosten + Latten mit Fugen + Rand + Boden (Box 416x416x550)
    for sx in (-190, 190):
        for sy in (-190, 190):
            b.box(sx, sy, 275, 18, 18, 275, (140, 104, 60))
    shades = [(176, 138, 88), (164, 126, 80)]
    for k, cz in enumerate((60, 190, 320, 450)):
        col = shades[k % 2]
        b.box(0, -200, cz, 208, 8, 52, col)
        b.box(0, 200, cz, 208, 8, 52, col)
        b.box(-200, 0, cz, 8, 208, 52, col)
        b.box(200, 0, cz, 8, 208, 52, col)
    b.box(0, -196, 534, 208, 12, 16, (140, 104, 60))
    b.box(0, 196, 534, 208, 12, 16, (140, 104, 60))
    b.box(-196, 0, 534, 12, 196, 16, (140, 104, 60))
    b.box(196, 0, 534, 12, 196, 16, (140, 104, 60))
    b.box(0, -202, 275, 20, 8, 240, (140, 104, 60))
    b.box(0, 202, 275, 20, 8, 240, (140, 104, 60))
    b.box(0, 0, 20, 208, 208, 20, (110, 84, 50))

BUILDERS = {"BED": build_bed, "DESK": build_desk, "CHAIR": build_chair,
            "COMPUTER": build_computer, "SHELF": build_shelf, "BENCH": build_bench,
            "TABLE": build_table, "CRATE": build_crate, "POT": build_pot, "LAMP_FLOOR": build_lamp}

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
    # --- Defs + Alt-Zahlen lesen
    md = re.search(r"g_ps2Meshes\[MESH_COUNT\]\s*=\s*\{(.*?)\};", t, re.S)
    defs = [tuple(map(int, g[:4])) for g in re.findall(r"\{\s*(-?\d+),\s*(-?\d+),\s*(-?\d+),\s*(-?\d+),", md.group(1))]
    orig_rh = [(g[4], g[5]) for g in re.findall(r"\{\s*(-?\d+),\s*(-?\d+),\s*(-?\d+),\s*(-?\d+),\s*([\d.]+)f?,\s*([\d.]+)f?\s*\}", md.group(1))]
    assert len(defs) == len(orig_rh), (len(defs), len(orig_rh))
    # --- Keine fremde Ueberlappung mit Ziel-Ranges (Alias-Sicherheit)
    for vi in (0, 1):
        tr = [(defs[i][vi*2], defs[i][vi*2] + defs[i][vi*2+1]) for i in TARGETS]
        for i in range(len(defs)):
            if i in TARGETS:
                continue
            a, b = defs[i][vi*2], defs[i][vi*2] + defs[i][vi*2+1]
            for x, y in tr:
                assert not (a < y and x < b), ("overlap", i, vi)
    # --- Neue Meshes bauen
    built = {}
    for i in sorted(TARGETS):
        b = B()
        BUILDERS[TARGETS[i]](b)
        zmax = max(v[2] for v in b.v)
        rad = max(math.sqrt(v[0]**2 + v[1]**2 + (v[2]-zmax/2)**2) for v in b.v) / 1000.0
        built[i] = (b, rad, zmax / 2000.0)
        print("%s id%d alt v%d t%d -> neu v%d t%d bbox x[%d,%d] y[%d,%d] z[%d,%d] rad %.4f" % (
            TARGETS[i], i, defs[i][1], defs[i][3], len(b.v), len(b.t),
            min(v[0] for v in b.v), max(v[0] for v in b.v), min(v[1] for v in b.v), max(v[1] for v in b.v),
            min(v[2] for v in b.v), zmax, rad))
    dv = sum(len(built[i][0].v) - defs[i][1] for i in TARGETS)
    dt = sum(len(built[i][0].t) - defs[i][3] for i in TARGETS)
    # --- Eintrags-Spleiss in Verts/Tris (nur Ziel-Slices, Rest bytegleich)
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
    # --- Defs: Offsets per Array-Position verschieben, nur geaenderte Eintraege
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
