# -*- coding: utf-8 -*-
"""gen583_fahrzeuge.py - 5 geschlossene GTA-IV-PS2-Fahrzeuge (Spur 583, Basis V78 d9086bc).

Baut je Archetyp EINE wasserdichte Einzel-Karosserie (geschlossene Volumina:
Loft-Huelle + Kabine + 4 gebackene 3D-Raeder + Detailboxen), Vertex-Farben
je Dreieck (Ps2MeshTri-rgb), 0 GS-Texturen. Achsen wie play469_meshes_embedded.h:
Millimeter-shorts in der Zieldatei, X rechts, Y vorn, Z oben, Basis z=0.

Aufruf:
  python -X utf8 gen583_fahrzeuge.py [--preview PFAD] [--apply HEADER]
Ohne --apply: nur bauen, validieren, Vorschau rendern (nichts an Ruehren).
"""
import math, pathlib, sys
from collections import defaultdict

# ---------- Farben (Dreieck-rgb, vor Licht/Tint; Tint-neutral = /128) ----------
GLAS_LO = (26, 36, 50)
GLAS_HI = (58, 74, 94)
GLAS_FRONT = (66, 84, 106)
REIFEN = (24, 24, 27)
FELGE = (178, 184, 190)
FELGE_D = (105, 110, 116)
NABE = (62, 64, 68)
PLASTIK = (30, 31, 34)
CHROM = (188, 194, 200)
SCHEIN = (238, 230, 188)
BLINKER = (242, 150, 38)
RUECK = (188, 34, 28)
KENNZ = (228, 231, 233)
EU_BLAU = (38, 68, 162)
POLIBLAU = (30, 70, 168)
BALKEN_BLAU = (42, 82, 205)
BALKEN_WEISS = (222, 227, 232)
AUSPUFF = (95, 97, 100)
SCHATTENRAD = (14, 14, 16)  # Radkasten-Scheibe hinterm Rad


def dunkler(c, f):
    return tuple(max(0, min(255, int(round(v * f)))) for v in c)


def heller(c, f):
    return tuple(max(0, min(255, int(round(v * f)))) for v in c)


def vsub(a, b):
    return (a[0] - b[0], a[1] - b[1], a[2] - b[2])


def vcross(a, b):
    return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])


def vdot(a, b):
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]


# ---------- Builder ----------
class Mesh:
    def __init__(self, name):
        self.name = name
        self.verts = []          # (x,y,z) Meter
        self._idx = {}
        self.tris = []           # (a,b,c,(r,g,b))
        self.parts = []          # (name, center, tri_start, tri_end)

    def v(self, p):
        key = (round(p[0] * 1000), round(p[1] * 1000), round(p[2] * 1000))
        i = self._idx.get(key)
        if i is None:
            i = len(self.verts)
            self._idx[key] = i
            self.verts.append((key[0] / 1000.0, key[1] / 1000.0, key[2] / 1000.0))
        return i

    def tri(self, a, b, c, col):
        self.tris.append((a, b, c, col))

    def quad(self, a, b, c, d, col):
        self.tri(a, b, c, col)
        self.tri(a, c, d, col)

    def part_start(self, name, center):
        self.parts.append((name, center, len(self.tris)))
        return len(self.parts) - 1

    def part_end(self, pi):
        n, c, s = self.parts[pi]
        self.parts[pi] = (n, c, s, len(self.tris))

    # ---- Loft: Ringe von hinten (y klein) nach vorn; Profil CCW von unten-links ----
    def loft(self, name, center, rings, profils, strip_cols, cap_rear, cap_front):
        """rings: y-Liste; profils: je Ring [(x,z),...] (offene Kette, unten offen);
        strip_cols[j][i]: Farbe Stueck j (Ring j->j+1), Segment i (letzter = Unterboden)."""
        pi = self.part_start(name, center)
        ring_idx = []
        for j, y in enumerate(rings):
            ring_idx.append([self.v((x, y, z)) for (x, z) in profils[j]])
        n = len(profils[0])
        for j in range(len(rings) - 1):
            for i in range(n):
                i2 = (i + 1) % n
                a, b = ring_idx[j][i], ring_idx[j][i2]
                c, d = ring_idx[j + 1][i2], ring_idx[j + 1][i]
                self.quad(a, b, c, d, strip_cols[j][i])
        # Heckkappe (Ring 0, Normal -Y): (C, p[i+1], p[i])
        cz = sum(p[1] for p in profils[0]) / n
        cx = sum(p[0] for p in profils[0]) / n
        cc = self.v((cx, rings[0], cz))
        for i in range(n):
            i2 = (i + 1) % n
            self.tri(cc, ring_idx[0][i2], ring_idx[0][i], cap_rear)
        # Frontkappe (letzter Ring, Normal +Y): (C, p[i], p[i+1])
        cz = sum(p[1] for p in profils[-1]) / n
        cx = sum(p[0] for p in profils[-1]) / n
        cc = self.v((cx, rings[-1], cz))
        for i in range(n):
            i2 = (i + 1) % n
            self.tri(cc, ring_idx[-1][i], ring_idx[-1][i2], cap_front)
        self.part_end(pi)

    # ---- Box (optional rotiert): rot=(rx,ry,rz) Radiant, Reihenfolge Rz*Ry*Rx ----
    def box(self, center, size, col, name="box", rot=(0.0, 0.0, 0.0)):
        pi = self.part_start(name, center)
        hx, hy, hz = size[0] / 2, size[1] / 2, size[2] / 2
        corners = [(-hx, -hy, -hz), (hx, -hy, -hz), (hx, hy, -hz), (-hx, hy, -hz),
                   (-hx, -hy, hz), (hx, -hy, hz), (hx, hy, hz), (-hx, hy, hz)]
        rx, ry, rz = rot
        def rotp(p):
            x, y, z = p
            y, z = y * math.cos(rx) - z * math.sin(rx), y * math.sin(rx) + z * math.cos(rx)
            x, z = x * math.cos(ry) + z * math.sin(ry), -x * math.sin(ry) + z * math.cos(ry)
            x, y = x * math.cos(rz) - y * math.sin(rz), x * math.sin(rz) + y * math.cos(rz)
            return (center[0] + x, center[1] + y, center[2] + z)
        C = [self.v(rotp(c)) for c in corners]
        self.quad(C[0], C[3], C[2], C[1], col)  # unten (-Z), Zyklus von unten gesehen
        self.quad(C[4], C[5], C[6], C[7], col)  # oben (+Z)
        self.quad(C[2], C[3], C[7], C[6], col)  # vorn (+Y)
        self.quad(C[0], C[1], C[5], C[4], col)  # hinten (-Y)
        self.quad(C[0], C[4], C[7], C[3], col)  # links (-X)
        self.quad(C[1], C[2], C[6], C[5], col)  # rechts (+X)
        self.part_end(pi)

    # ---- Rad (Zylinder um X-Achse) + Radkasten-Scheibe ----
    def _kreis(self, cx, cy, cz, r, n, xoff=0.0):
        pts = []
        for k in range(n):
            a = 2 * math.pi * k / n + (math.pi / n if n % 2 == 1 else 0.0)  # ungerade n: Punkt exakt unten (z=cz-r)
            pts.append(self.v((cx + xoff, cy + r * math.sin(a), cz + r * math.cos(a))))
        return pts

    def wheel(self, cx, cy, cz, R, W, side, speichen=True, n=12):
        """side +1 = rechts (aussen +X), -1 = links. Reifen+Felge+Nabe als ein geschlossenes Volumen."""
        pi = self.part_start("rad", (cx, cy, cz))
        xo, xi = cx + side * W / 2, cx - side * W / 2  # aussen / innen
        out = self._kreis(xo, cy, cz, R, n)
        inn = self._kreis(xi, cy, cz, R, n)
        rim = self._kreis(xo, cy, cz, R * 0.62, n)
        hub = self._kreis(xo + side * 0.028, cy, cz, R * 0.20, n)
        co = self.v((xo + side * 0.028, cy, cz))
        ci = self.v((xi, cy, cz))
        for k in range(n):
            k1 = (k + 1) % n
            if side > 0:
                self.quad(out[k], out[k1], inn[k1], inn[k], REIFEN)   # Laufflaeche
                self.quad(out[k], rim[k], rim[k1], out[k1], REIFEN)   # Seitenwand aussen
                self.quad(rim[k], hub[k], hub[k1], rim[k1], FELGE)     # Felgenkonus aussen
                self.tri(hub[k], co, hub[k1], NABE)                    # Nabendeckel
                self.tri(inn[k], inn[k1], ci, REIFEN)                  # Innenflaeche
            else:
                self.quad(out[k], inn[k], inn[k1], out[k1], REIFEN)
                self.quad(out[k], out[k1], rim[k1], rim[k], REIFEN)
                self.quad(rim[k], rim[k1], hub[k1], hub[k], FELGE)
                self.tri(hub[k], hub[k1], co, NABE)
                self.tri(inn[k], ci, inn[k1], REIFEN)
        self.part_end(pi)
        if speichen:
            for s in range(5):
                a = 2 * math.pi * s / 5 + 0.35
                ctr = (xo + side * 0.010, cy + R * 0.36 * math.sin(a), cz + R * 0.36 * math.cos(a))
                self.box(ctr, (0.026, R * 0.16, R * 0.52), FELGE_D, name="speiche", rot=(-a, 0, 0))

    def arch_disc(self, cx, cy, cz, Rw, W, side, n=8):
        """Dunkle Scheibe (Radkasten): ellipsisch, Unterkante bei z=0.01 (cz=Rw), Seiten Rw+0.045."""
        pi = self.part_start("radkasten", (cx, cy, cz))
        xo, xi = cx + side * W / 2, cx - side * W / 2
        def _ell(x):
            pts = []
            for k in range(n):
                a = 2 * math.pi * k / n + (math.pi / n if n % 2 == 1 else 0.0)
                pts.append(self.v((x, cy + (Rw + 0.045) * math.sin(a), cz + (Rw - 0.01) * math.cos(a))))
            return pts
        out = _ell(xo)
        inn = _ell(xi)
        co = self.v((xo, cy, cz))
        ci = self.v((xi, cy, cz))
        for k in range(n):
            k1 = (k + 1) % n
            if side > 0:
                self.quad(out[k], out[k1], inn[k1], inn[k], SCHATTENRAD)
                self.tri(out[k], co, out[k1], SCHATTENRAD)
                self.tri(inn[k], inn[k1], ci, SCHATTENRAD)
            else:
                self.quad(out[k], inn[k], inn[k1], out[k1], SCHATTENRAD)
                self.tri(out[k], out[k1], co, SCHATTENRAD)
                self.tri(inn[k], ci, inn[k1], SCHATTENRAD)
        self.part_end(pi)


def hull_profil(w, wtop, zbot, ztop, cham=0.10):
    """6-Punkte-Profil: [untere Seiten, Fase, Dachkante] je Seite + offene Unterseite."""
    zs = ztop - cham
    return [(-w, zbot), (-w, zs), (-wtop, ztop), (wtop, ztop), (w, zs), (w, zbot)]


def cabin_profil(wb, wt, zbot, zmid, ztop):
    return [(-wb, zbot), (-wb, zmid), (-wt, ztop), (wt, ztop), (wb, zmid), (wb, zbot)]


def arch_profil(w, zbot, zmid, ztop):
    """8-Punkte-Profil mit gewolbtem Dach (BW-Plane)."""
    return [(-w, zbot), (-w, zmid), (-w * 0.80, ztop - 0.16), (-w * 0.42, ztop),
            (w * 0.42, ztop), (w * 0.80, ztop - 0.16), (w, zmid), (w, zbot)]


def add_wheels(m, axle_f, axle_r, R, W, outer_x, speichen=False, n=9, arch_n=7):
    for (yy, side) in ((axle_f, 1), (axle_f, -1), (axle_r, 1), (axle_r, -1)):
        m.arch_disc(side * (outer_x - 0.020), yy, R, R, 0.030, side, n=arch_n)
        m.wheel(side * (outer_x - W / 2), yy, R, R, W, side, speichen=speichen, n=n)


def kennzeichen(m, x, y, z, seite, w=0.44, h=0.11):
    """Weisses Kennzeichen an Front (+1) oder Heck (-1), EU-Streifen links (Fahrtrichtung)."""
    m.box((x, y, z), (w, 0.035, h), KENNZ, name="kennzeichen")
    m.box((x - w / 2 + 0.045, y + seite * 0.012, z), (0.07, 0.035, h * 0.8), EU_BLAU, name="eu-streifen")


def spiegel(m, x, y, z, farbe, gross=1.0):
    s = 1 if x >= 0 else -1
    m.box((x - s * 0.07 * gross, y, z - 0.05), (0.16 * gross, 0.045, 0.11 * gross), farbe, name="spiegelarm")
    m.box((x, y, z), (0.07 * gross, 0.10 * gross, 0.20 * gross), farbe, name="spiegel")


def limo_bau(name, lack, polizei=False):
    """Stufenheck-Limousine (Polizei = gleiche Huelle + Blaulicht/Blaulichtbinde)."""
    m = Mesh(name)
    lack_d = dunkler(lack, 0.80)
    rings = [-2.325, -1.15, 0.55, 1.35, 2.05, 2.325]
    profs = [hull_profil(0.90, 0.86, 0.22, 0.92),
             hull_profil(0.95, 0.91, 0.22, 0.97), hull_profil(0.95, 0.91, 0.22, 0.95),
             hull_profil(0.94, 0.89, 0.22, 0.88), hull_profil(0.92, 0.84, 0.22, 0.80),
             hull_profil(0.86, 0.78, 0.22, 0.72)]
    cols = []
    for j in range(len(rings) - 1):
        cols.append([lack_d, lack, lack, lack, lack_d, PLASTIK])
    m.loft("huelle", (0, 0, 0.60), rings, profs, cols, lack, lack)
    # Kabine: Heckscheibe (Streifen 0), Dach (1,2), Windschutz (3)
    crings = [-1.55, -0.95, 0.35, 1.05]
    cprofs = [cabin_profil(0.80, 0.74, 0.88, 0.98, 1.04),
              cabin_profil(0.82, 0.72, 0.88, 1.16, 1.40),
              cabin_profil(0.82, 0.72, 0.88, 1.16, 1.42),
              cabin_profil(0.80, 0.70, 0.88, 0.94, 1.00)]
    ccols = [[GLAS_LO, GLAS_HI, GLAS_FRONT, GLAS_HI, GLAS_LO, PLASTIK],
             [GLAS_LO, GLAS_HI, lack, GLAS_HI, GLAS_LO, PLASTIK],
             [GLAS_LO, GLAS_HI, GLAS_FRONT, GLAS_HI, GLAS_LO, PLASTIK]]
    m.loft("kabine", (0, -0.25, 1.15), crings, cprofs, ccols, lack_d, lack_d)
    # Saeulen: A (schraeg), B (senkrecht), C (breit, schraeg)
    for s in (1, -1):
        m.box((s * 0.815, 0.70, 1.21), (0.05, 0.80, 0.075), lack, name="a-saeule", rot=(-0.54, 0, 0))
        m.box((s * 0.835, -0.18, 1.17), (0.045, 0.075, 0.52), lack_d, name="b-saeule")
        m.box((s * 0.815, -1.25, 1.22), (0.05, 0.62, 0.075), lack, name="c-saeule", rot=(0.54, 0, 0))
        spiegel(m, s * 1.00, 0.98, 1.10, lack)
        # Tuergriffe + Zierleiste (583-Overlayfix: +2 cm aussen gegen Diagonal-Schnitte)
        m.box((s * 0.978, 0.42, 0.90), (0.025, 0.17, 0.035), PLASTIK, name="griff")
        if not polizei:
            m.box((s * 0.978, -0.52, 0.90), (0.025, 0.17, 0.035), PLASTIK, name="griff")
            m.box((s * 0.975, 0.05, 0.80), (0.020, 3.55, 0.045), CHROM, name="zierleiste")
        if polizei:
            m.box((s * 0.980, 0.0, 0.60), (0.025, 4.15, 0.24), POLIBLAU, name="polizei-binde")
    # Stossstangen, Grill, Leuchten, Kennzeichen (583-Overlayfix: voellig ausserhalb
    # der Front-/Heckkappe (Ebene y=+-2,325) mit 5 mm Luft — keine Faecher-Schnitte)
    m.box((0, 2.405, 0.44), (1.76, 0.15, 0.22), PLASTIK, name="stossstange-v")
    m.box((0, -2.405, 0.46), (1.78, 0.15, 0.22), PLASTIK, name="stossstange-h")
    m.box((0, 2.36, 0.64), (0.66, 0.045, 0.15), PLASTIK, name="kuehlergrill")
    for s in (1, -1):
        m.box((s * 0.62, 2.36, 0.73), (0.36, 0.06, 0.13), SCHEIN, name="scheinwerfer")
        m.box((s * 0.855, 2.355, 0.71), (0.15, 0.05, 0.10), BLINKER, name="blinker")
        m.box((s * 0.60, -2.355, 0.81), (0.38, 0.05, 0.12), RUECK, name="ruecklicht")
    kennzeichen(m, 0, 2.50, 0.44, 1)
    kennzeichen(m, 0, -2.42, 0.70, -1)
    if polizei:
        # Blaulichtbalken: Basis dunkel, blau-weiss-blau segmentiert
        m.box((0, -0.30, 1.455), (1.32, 0.30, 0.045), PLASTIK, name="balkenbasis")
        m.box((-0.44, -0.30, 1.52), (0.56, 0.26, 0.10), BALKEN_BLAU, name="balken-blau")
        m.box((0.44, -0.30, 1.52), (0.56, 0.26, 0.10), BALKEN_BLAU, name="balken-blau")
        m.box((0, -0.30, 1.52), (0.30, 0.26, 0.10), BALKEN_WEISS, name="balken-weiss")
    add_wheels(m, 1.416, -1.202, 0.305, 0.24, 0.985)
    return m


def klein_bau(name, lack):
    """Steilheck-Kleinwagen/Kombi (2-Box)."""
    m = Mesh(name)
    lack_d = dunkler(lack, 0.80)
    rings = [-2.075, -1.70, -0.60, 0.60, 1.45, 2.075]
    profs = [hull_profil(0.86, 0.82, 0.22, 0.95), hull_profil(0.925, 0.88, 0.22, 1.00),
             hull_profil(0.925, 0.88, 0.22, 1.02), hull_profil(0.925, 0.88, 0.22, 1.00),
             hull_profil(0.91, 0.86, 0.22, 0.90), hull_profil(0.85, 0.78, 0.22, 0.80)]
    cols = [[lack_d, lack, lack, lack, lack_d, PLASTIK] for _ in range(len(rings) - 1)]
    m.loft("huelle", (0, 0, 0.62), rings, profs, cols, lack, lack)
    crings = [-1.80, -1.52, 0.32, 1.02]
    cprofs = [cabin_profil(0.76, 0.70, 0.92, 1.04, 1.08),
              cabin_profil(0.78, 0.68, 0.92, 1.22, 1.40),
              cabin_profil(0.78, 0.68, 0.92, 1.22, 1.46),
              cabin_profil(0.76, 0.66, 0.92, 1.02, 1.06)]
    ccols = [[GLAS_LO, GLAS_HI, GLAS_FRONT, GLAS_HI, GLAS_LO, PLASTIK],
             [GLAS_LO, GLAS_HI, lack, GLAS_HI, GLAS_LO, PLASTIK],
             [GLAS_LO, GLAS_HI, GLAS_FRONT, GLAS_HI, GLAS_LO, PLASTIK]]
    m.loft("kabine", (0, -0.35, 1.18), crings, cprofs, ccols, lack_d, lack_d)
    for s in (1, -1):
        m.box((s * 0.775, 0.67, 1.26), (0.05, 0.80, 0.075), lack, name="a-saeule", rot=(-0.52, 0, 0))
        m.box((s * 0.795, -0.35, 1.20), (0.045, 0.075, 0.50), lack_d, name="b-saeule")
        m.box((s * 0.780, -1.66, 1.24), (0.05, 0.42, 0.075), lack, name="c-saeule", rot=(0.85, 0, 0))
        spiegel(m, s * 0.97, 0.95, 1.12, lack, gross=0.9)
        m.box((s * 0.955, 0.30, 0.92), (0.025, 0.16, 0.035), PLASTIK, name="griff")
        m.box((s * 0.955, -0.65, 0.92), (0.025, 0.16, 0.035), PLASTIK, name="griff")
    # Heck-Spoilerlippe + Leuchten (583-Overlayfix: +2,5 cm aussen)
    m.box((0, -1.60, 1.44), (1.28, 0.12, 0.05), lack_d, name="heckspoiler", rot=(0.18, 0, 0))
    m.box((0, 2.155, 0.46), (1.68, 0.14, 0.21), PLASTIK, name="stossstange-v")
    m.box((0, -2.155, 0.48), (1.70, 0.14, 0.21), PLASTIK, name="stossstange-h")
    m.box((0, 2.11, 0.66), (0.58, 0.045, 0.14), PLASTIK, name="kuehlergrill")
    for s in (1, -1):
        m.box((s * 0.56, 2.115, 0.81), (0.34, 0.06, 0.13), SCHEIN, name="scheinwerfer")
        m.box((s * 0.80, 2.105, 0.79), (0.13, 0.05, 0.10), BLINKER, name="blinker")
        m.box((s * 0.60, -2.105, 0.94), (0.20, 0.05, 0.34), RUECK, name="ruecklicht")
    kennzeichen(m, 0, 2.25, 0.46, 1)
    kennzeichen(m, 0, -2.14, 0.66, -1, w=0.42)
    add_wheels(m, 1.25, -1.32, 0.30, 0.23, 0.960)
    return m


def bulli_bau(name, lack):
    """Heim-Bulli / Transporter: geschlossener Kastenwagen, schraeges Frontglas, Heckklappe."""
    m = Mesh(name)
    lack_d = dunkler(lack, 0.82)
    lack_u = dunkler(lack, 0.68)  # untere Zweifarb-Zone
    # 583-Frontfix: Windschutzbasis vor (1.90->2.20, unten 1.45), kurze flache Haube
    # (2.20->2.475, Kante 1.25); Glas nur auf den Top-Segmenten (2,3) — die
    # Seitenfasen (1,4) bleiben Lack = A-Saeulen/Vorderkante in Karosseriefarbe.
    rings = [-2.475, 0.80, 1.50, 1.90, 2.20, 2.475]
    profs = [hull_profil(0.98, 0.96, 0.24, 2.00, 0.08),
             hull_profil(1.025, 1.00, 0.24, 2.08, 0.08), hull_profil(1.02, 0.99, 0.24, 2.04, 0.08),
             hull_profil(1.00, 0.94, 0.24, 1.92, 0.07), hull_profil(0.97, 0.90, 0.24, 1.45, 0.07),
             hull_profil(0.92, 0.84, 0.24, 1.25, 0.07)]
    cols = [[lack_d, lack, lack, lack, lack_u, PLASTIK] for _ in range(2)]
    cols.append([lack_d, lack, GLAS_HI, GLAS_FRONT, lack, PLASTIK])
    cols.append([lack_d, lack, GLAS_HI, GLAS_FRONT, lack, PLASTIK])
    cols.append([lack_d, lack, lack, lack, lack_u, PLASTIK])
    m.loft("huelle", (0, 0, 1.15), rings, profs, cols, lack, lack)
    for s in (1, -1):
        # Windschutz-Saeulen (in Lack) entlang der Scheibenstaender (583-Frontfix)
        m.box((s * 0.965, 2.02, 1.70), (0.06, 0.62, 0.09), lack, name="a-saeule", rot=(-1.0, 0, 0))
        # Fahrerhaus-Seitenscheibe + Ladefenster-Band (zwei Toene: Himmel oben hell)
        # 583-Overlayfix: +2 cm aussen, Vorderkante vor der Schulterfase gekuerzt
        m.box((s * 1.052, -0.185, 1.55), (0.030, 3.27, 0.32), GLAS_LO, name="seitenfenster-u")
        m.box((s * 1.052, -0.185, 1.82), (0.030, 3.27, 0.24), GLAS_HI, name="seitenfenster-o")
        m.box((s * 1.060, -0.20, 1.68), (0.030, 0.10, 0.56), lack, name="fenstersteg")
        # Tuergriffe vorn + Schaukasten-Schiene (rechte Seite Schiebetuer)
        m.box((s * 1.052, 0.95, 1.28), (0.025, 0.17, 0.035), PLASTIK, name="griff")
        m.box((s * 1.052, 0.45, 1.28), (0.025, 0.17, 0.035), PLASTIK, name="griff")
        # Zier-/Sickenleiste unten
        m.box((s * 1.052, -0.10, 0.66), (0.025, 4.30, 0.09), lack_d, name="sickenleiste")
        spiegel(m, s * 1.14, 1.85, 1.62, lack_d, gross=1.25)
        # Dachreling
    # Front: Grill, Scheinwerfer + Blinker, Stossstange, Kennzeichen (583-Overlayfix: +2,5 cm)
    m.box((0, 2.51, 0.90), (0.86, 0.05, 0.20), PLASTIK, name="kuehlergrill")
    for s in (1, -1):
        m.box((s * 0.68, 2.51, 0.94), (0.42, 0.06, 0.16), SCHEIN, name="scheinwerfer")
        m.box((s * 0.945, 2.505, 0.92), (0.13, 0.05, 0.12), BLINKER, name="blinker")
    m.box((0, 2.56, 0.48), (1.96, 0.16, 0.26), PLASTIK, name="stossstange-v")
    kennzeichen(m, 0, 2.66, 0.48, 1)
    # Heck: geschlossene Klappe mit Scheibe (zwei Toene, 2 cm Spalt), Mittelnaht
    # endet unter der Scheibe, Leuchten senkrecht, Tritt (583-Overlayfix: voellig
    # ausserhalb der Heckkappe Ebene y=-2,475 mit 5 mm Luft, Scheibe 9 cm tief)
    m.box((0, -2.525, 1.845), (1.58, 0.09, 0.29), GLAS_HI, name="heckscheibe-o")
    m.box((0, -2.525, 1.565), (1.58, 0.09, 0.23), GLAS_LO, name="heckscheibe-u")
    m.box((0, -2.50, 0.92), (0.035, 0.040, 1.03), dunkler(lack, 0.55), name="klappennaht")
    m.box((0, -2.54, 1.30), (0.34, 0.035, 0.045), PLASTIK, name="klappengriff")
    for s in (1, -1):
        m.box((s * 0.90, -2.525, 1.02), (0.15, 0.045, 0.34), RUECK, name="ruecklicht")
        m.box((s * 0.90, -2.525, 0.78), (0.15, 0.045, 0.12), BLINKER, name="rueckblinker")
    m.box((0, -2.56, 0.46), (1.92, 0.16, 0.24), PLASTIK, name="stossstange-h")
    kennzeichen(m, 0, -2.54, 0.66, -1)
    add_wheels(m, 1.50, -1.55, 0.33, 0.26, 1.060, speichen=False, arch_n=6)
    return m


def bw_bau(name, lack):
    """BW-Lkw: geschlossenes Fahrerhaus + Pritsche mit gewolbter Plane, Spriegeln, Gelaenderaedern."""
    m = Mesh(name)
    lack_d = dunkler(lack, 0.76)
    # Fahrerhaus-Loft (y 0.55..2.32), Windschutz = oberer Streifen 2
    rings = [0.55, 1.95, 2.20, 2.32]
    profs = [hull_profil(1.00, 0.96, 0.38, 1.95, 0.07),
             hull_profil(1.00, 0.93, 0.38, 1.84, 0.07), hull_profil(0.96, 0.88, 0.38, 1.52, 0.07),
             hull_profil(0.93, 0.84, 0.38, 1.30, 0.07)]
    cols = [[lack_d, lack, lack, lack, lack_d, PLASTIK] for _ in range(1)]
    cols.append([lack_d, GLAS_HI, GLAS_FRONT, GLAS_FRONT, GLAS_HI, PLASTIK])
    cols.append([lack_d, lack, lack, lack, lack_d, PLASTIK])
    m.loft("fahrerhaus", (0, 1.45, 1.15), rings, profs, cols, lack_d, lack)
    # Pritsche/Chassis
    m.box((0, -1.02, 0.62), (1.95, 3.05, 0.20), dunkler(lack, 0.62), name="pritsche")
    # Planenaufbau (gewolbt), Segmente alle Plane-Farbe, Unterseite dunkel
    prings = [-2.55, -2.28, 0.80]
    pprofs = [arch_profil(0.99, 0.70, 1.55, 2.38), arch_profil(1.02, 0.70, 1.58, 2.45),
              arch_profil(0.99, 0.70, 1.55, 2.38)]
    pcols = [[lack, lack, lack, lack, lack, lack, lack, dunkler(lack, 0.55)] for _ in range(2)]
    m.loft("plane", (0, -0.95, 1.55), prings, pprofs, pcols, lack_d, lack_d)
    # Spriegel-Gurte: Seiten + Dach je Position
    for yy in (0.55, -2.05):
        for s in (1, -1):
            m.box((s * 1.048, yy, 1.52), (0.025, 0.09, 1.72), dunkler(lack, 0.58), name="spriegel-seite")
    # Fahrerhaus-Details (583-Overlayfix: +2 cm aussen)
    for s in (1, -1):
        m.box((s * 1.052, 1.72, 1.72), (0.030, 0.66, 0.46), GLAS_LO, name="seitenfenster-u")
        m.box((s * 1.052, 1.72, 1.92), (0.030, 0.66, 0.12), GLAS_HI, name="seitenfenster-o")
        m.box((s * 0.945, 2.07, 1.68), (0.06, 0.45, 0.08), lack, name="a-saeule", rot=(-0.91, 0, 0))
        spiegel(m, s * 1.20, 2.08, 1.78, lack_d, gross=1.3)
        # Staukasten/Cantinen unter der Pritsche
    m.box((0.90, 0.42, 1.55), (0.13, 0.13, 1.85), PLASTIK, name="auspuffkamin")
    # Front: Grill, Scheinwerfer, Blinker, Stossstange (583-Overlayfix: +2,5 cm aussen)
    m.box((0, 2.37, 1.08), (0.92, 0.05, 0.30), PLASTIK, name="kuehlergrill")
    for s in (1, -1):
        m.box((s * 0.70, 2.365, 1.02), (0.30, 0.05, 0.18), SCHEIN, name="scheinwerfer")
        m.box((s * 0.72, 2.365, 0.82), (0.22, 0.05, 0.09), BLINKER, name="blinker")
    m.box((0, 2.41, 0.62), (1.92, 0.17, 0.26), dunkler(lack, 0.60), name="stossstange-v")
    kennzeichen(m, 0, 2.52, 0.62, 1)
    # Heck: Rueckleuchten, Unterfahrschutz, Schmutzfaenger (583-Overlayfix: +2,5 cm aussen)
    for s in (1, -1):
        m.box((s * 0.86, -2.61, 0.98), (0.18, 0.045, 0.26), RUECK, name="ruecklicht")
        m.box((s * 0.86, -2.61, 0.80), (0.18, 0.045, 0.12), BLINKER, name="rueckblinker")
    m.box((0, -2.605, 0.48), (1.88, 0.09, 0.17), dunkler(lack, 0.55), name="unterfahrschutz")
    kennzeichen(m, 0, -2.625, 0.72, -1, w=0.40)
    add_wheels(m, 1.55, -1.35, 0.42, 0.34, 1.075, speichen=False, n=10)
    return m


ARCHETYPEN = [
    ("MESH_CAR583_BULLI", "Bulli/Transporter", lambda: bulli_bau("bulli", (188, 194, 200))),
    ("MESH_CAR583_POLIZEI", "Polizei", lambda: limo_bau("polizei", (206, 213, 221), polizei=True)),
    ("MESH_CAR583_LIMO", "Limousine", lambda: limo_bau("limo", (150, 150, 150))),
    ("MESH_CAR583_KLEIN", "Klein/Kombi", lambda: klein_bau("klein", (150, 150, 150))),
    ("MESH_CAR583_BW", "BW-Lkw", lambda: bw_bau("bw", (108, 118, 80))),
]


def tri_geom(m, t):
    a, b, c = m.verts[t[0]], m.verts[t[1]], m.verts[t[2]]
    n = vcross(vsub(b, a), vsub(c, a))
    ln = math.sqrt(vdot(n, n))
    ctr = ((a[0] + b[0] + c[0]) / 3, (a[1] + b[1] + c[1]) / 3, (a[2] + b[2] + c[2]) / 3)
    return n, ln, ctr


def validiere(m):
    fehler = []
    # degeneriert
    deg = 0
    for t in m.tris:
        _, ln, _ = tri_geom(m, t)
        if ln < 1e-7:
            deg += 1
    if deg:
        fehler.append("%d degenerierte Tris" % deg)
    # Kanten: ungerichtet genau 2, gerichtet konsistent
    undir = defaultdict(int)
    dirn = defaultdict(int)
    for (a, b, c, _) in m.tris:
        for (u, w) in ((a, b), (b, c), (c, a)):
            undir[(min(u, w), max(u, w))] += 1
            dirn[(u, w)] += 1
    schlecht = [e for e, n in undir.items() if n != 2]
    if schlecht:
        fehler.append("%d Kanten !=2 benutzt (Beispiele %s)" % (len(schlecht), schlecht[:5]))
    inkons = [e for e, n in dirn.items() if n != 1 or dirn.get((e[1], e[0]), 0) != 1]
    if inkons:
        fehler.append("%d gerichtete Kanten inkonsistent" % len(inkons))
    # Normalen nach aussen je Teil (Punkt: Schwerpunkt-Teilzentrum)
    auswaerts = []
    for (name, center, s, e) in [(p[0], p[1], p[2], p[3]) for p in m.parts]:
        for ti in range(s, e):
            n, ln, ctr = tri_geom(m, m.tris[ti])
            if ln < 1e-12:
                continue
            d = vdot(n, vsub(ctr, center))
            if d <= 0:
                auswaerts.append((name, ti, round(d, 6)))
    if auswaerts:
        fehler.append("%d Tris mit Innen-Normale (Beispiele %s)" % (len(auswaerts), auswaerts[:6]))
    xs = [v[0] for v in m.verts]; ys = [v[1] for v in m.verts]; zs = [v[2] for v in m.verts]
    bbox = (min(xs), max(ys) - min(ys), max(zs))  # (xMin, Laenge Y, Hoehe)
    if abs(min(zs)) > 0.002:
        fehler.append("min z = %.3f (Raeder muessen bei 0 stehen)" % min(zs))
    return fehler, (max(xs) - min(xs), max(ys) - min(ys), max(zs), min(zs))


def rendere_vorschau(meshes, pfad):
    # Z-gepufferte Software-Rasterung wie die GS im Spiel (kein Painter-Undo:
    # aufgesetzte Boxen vor der Kappe werden sonst von Kappe-Faecher-Dreiecken
    # uebermalt, obwohl sie davor liegen). Perspektivisch korrektes 1/z.
    import numpy as np
    from PIL import Image, ImageDraw
    sonne = (-0.42, -0.38, 0.82)
    sl = math.sqrt(vdot(sonne, sonne))
    sonne = (sonne[0] / sl, sonne[1] / sl, sonne[2] / sl)
    ansichten = [("3/4 vorn", (5.2, 6.4, 3.4)), ("Seite", (9.5, 0.0, 2.2)), ("3/4 hinten", (-5.2, -6.4, 3.4))]
    cw, ch = 620, 430
    bg = (196, 200, 204)
    img = Image.new("RGB", (cw * 3, ch * len(meshes)), bg)
    dr = ImageDraw.Draw(img)
    for ri, (enum, label, m) in enumerate(meshes):
        for ci, (vname, eye) in enumerate(ansichten):
            ox, oy = ci * cw, ri * ch
            ziel = (0, 0, 0.85)
            fw = vsub(ziel, eye); fl = math.sqrt(vdot(fw, fw)); fw = (fw[0] / fl, fw[1] / fl, fw[2] / fl)
            rt = vcross(fw, (0, 0, 1))
            if vdot(rt, rt) < 1e-9:
                rt = (1, 0, 0)
            rl = math.sqrt(vdot(rt, rt)); rt = (rt[0] / rl, rt[1] / rl, rt[2] / rl)
            up = vcross(rt, fw)
            F = 780.0
            def proj(p):
                d = vsub(p, eye)
                z = vdot(d, fw)
                if z < 0.1:
                    return None
                return (cw / 2 + F * vdot(d, rt) / z, ch / 2 - F * vdot(d, up) / z, z)
            farb = np.full((ch, cw, 3), bg, dtype=np.uint8)
            tiefe = np.full((ch, cw), -1.0, dtype=np.float64)  # 1/z, groesser = naeher
            for t in m.tris:
                n, ln, ctr = tri_geom(m, t)
                if ln < 1e-12:
                    continue
                nn = (n[0] / ln, n[1] / ln, n[2] / ln)
                zum_eye = vsub(eye, ctr)
                if vdot(nn, zum_eye) <= 0:
                    continue  # Backface wie im Spiel
                pts = [proj(m.verts[t[0]]), proj(m.verts[t[1]]), proj(m.verts[t[2]])]
                if any(p is None for p in pts):
                    continue
                licht = 0.58 + 0.50 * max(0.0, vdot(nn, sonne))
                rgb = np.array([max(0, min(255, int(round(c * licht)))) for c in t[3]], dtype=np.uint8)
                (x0, y0, z0), (x1, y1, z1), (x2, y2, z2) = pts
                den = (y1 - y2) * (x0 - x2) + (x2 - x1) * (y0 - y2)
                if abs(den) < 1e-9:
                    continue
                bx0 = max(0, int(math.floor(min(x0, x1, x2)))); bx1 = min(cw - 1, int(math.ceil(max(x0, x1, x2))))
                by0 = max(0, int(math.floor(min(y0, y1, y2)))); by1 = min(ch - 1, int(math.ceil(max(y0, y1, y2))))
                if bx1 < bx0 or by1 < by0:
                    continue
                gx, gy = np.meshgrid(np.arange(bx0, bx1 + 1, dtype=np.float64),
                                     np.arange(by0, by1 + 1, dtype=np.float64))
                w0 = ((y1 - y2) * (gx - x2) + (x2 - x1) * (gy - y2)) / den
                w1 = ((y2 - y0) * (gx - x2) + (x0 - x2) * (gy - y2)) / den
                w2 = 1.0 - w0 - w1
                mask = (w0 >= -0.002) & (w1 >= -0.002) & (w2 >= -0.002)
                if not mask.any():
                    continue
                winv = w0 / z0 + w1 / z1 + w2 / z2
                sub_d = tiefe[by0:by1 + 1, bx0:bx1 + 1]
                neu = mask & (winv >= sub_d)
                if not neu.any():
                    continue
                sub_d[neu] = winv[neu]
                sub_f = farb[by0:by1 + 1, bx0:bx1 + 1]
                sub_f[neu] = rgb
            img.paste(Image.fromarray(farb), (ox, oy))
            dr.rectangle([ox, oy, ox + cw - 1, oy + ch - 1], outline=(120, 124, 128))
            dr.text((ox + 10, oy + 8), "%s - %s" % (label, vname), fill=(30, 30, 30))
            dr.line([ox + 60, oy + ch - 42, ox + cw - 60, oy + ch - 42], fill=(110, 114, 118))
    img.save(str(pfad))
    return pfad


def serien(m):
    """(verts_mm, tris9) fuer den Header."""
    verts = [(round(x * 1000), round(y * 1000), round(z * 1000)) for (x, y, z) in m.verts]
    tris = []
    for (a, b, c, col) in m.tris:
        n, ln, _ = tri_geom(m, (a, b, c, col))
        if ln < 1e-12:
            nn = (0, 0, 127)
        else:
            nn = tuple(max(-127, min(127, int(round(v / ln * 127)))) for v in n)
        tris.append((a, b, c, nn[0], nn[1], nn[2], col[0], col[1], col[2]))
    return verts, tris


def anwenden(header_pfad, meshes):
    p = pathlib.Path(header_pfad)
    roh = p.read_bytes()
    assert not roh.startswith(b"\xef\xbb\xbf")
    t = roh.decode("utf-8")
    assert "MESH_CAR583_BULLI" not in t, "Header schon gepatcht (Enum vorhanden) - Abbruch"
    assert "\n" not in t.replace("\r\n", ""), "LF-only Zeilen im Header"
    # 1) Enum: neue IDs vor MESH_COUNT, COUNT 193 -> 198
    enum_alt = "    MESH_COUNT = 193,"
    assert t.count(enum_alt) == 1
    enum_neu = ("    MESH_CAR583_BULLI = 193, // 583: ein geschlossenes Ziel-Mesh je Archetyp (gen583_fahrzeuge.py)\r\n"
                "    MESH_CAR583_POLIZEI = 194, // 583\r\n"
                "    MESH_CAR583_LIMO = 195, // 583\r\n"
                "    MESH_CAR583_KLEIN = 196, // 583\r\n"
                "    MESH_CAR583_BW = 197, // 583\r\n"
                "    MESH_COUNT = 198,")
    t = t.replace(enum_alt, enum_neu, 1)
    # 2) Verts/Tri-Blöcke ans Array-Ende haengen
    daten = []
    voff = toff = None  # V82: aus letztem Def berechnet (s. u.)
    # Altzahlen aus den Defs gegenpruefen (letzter Def-Eintrag, nur innerhalb des Def-Arrays)
    import re as _re
    _di = t.index("g_ps2Meshes[MESH_COUNT]")
    _dj = t.index("\r\n};", _di)
    dm = _re.findall(r"\{(\d+),\s*(\d+),\s*(\d+),\s*(\d+),", t[_di:_dj])
    assert len(dm) == 193, len(dm)
    last_v = int(dm[-1][0]) + int(dm[-1][1]); last_t = int(dm[-1][2]) + int(dm[-1][3])
    voff, toff = last_v, last_t  # V82: Splice-Start hinter allen Alt-IDs
    alle_verts, alle_tris, defs = [], [], []
    for (enum, label, m) in meshes:
        verts, tris = serien(m)
        xs = [v[0] / 1000 for v in verts]; ys = [v[1] / 1000 for v in verts]; zs = [v[2] / 1000 for v in verts]
        h = max(zs); cz = h / 2
        rad = max(math.sqrt((x) ** 2 + (y) ** 2 + (z - cz) ** 2) for (x, y, z) in zip(xs, ys, zs))
        defs.append((voff, len(verts), toff, len(tris), rad, cz))
        alle_verts.extend(verts); alle_tris.extend(tris)
        voff += len(verts); toff += len(tris)
    def fmt_verts(vs):
        zeilen = []
        for i in range(0, len(vs), 6):
            zeilen.append(", ".join("{%d, %d, %d}" % v for v in vs[i:i + 6]) + ",")
        return "\r\n".join(zeilen) + "\r\n"
    def fmt_tris(ts):
        zeilen = []
        for i in range(0, len(ts), 4):
            zeilen.append(", ".join("{%d, %d, %d, %d, %d, %d, %d, %d, %d}" % tt for tt in ts[i:i + 4]) + ",")
        return "\r\n".join(zeilen) + "\r\n"
    # Verts: vor "};\r\nstatic const Ps2MeshTri" einfuegen (letztes Komma existiert)
    vm = "};\r\nstatic const Ps2MeshTri g_ps2MeshTris[]"
    assert t.count(vm) == 1, t.count(vm)
    t = t.replace(vm, fmt_verts(alle_verts) + vm, 1)
    # Tris: vor schliessender Klammer der Tri-Liste (vor "static const Ps2MeshDef g_ps2Meshes")
    tm = "};\r\nstatic const Ps2MeshDef g_ps2Meshes[MESH_COUNT]"
    assert t.count(tm) == 1, t.count(tm)
    t = t.replace(tm, fmt_tris(alle_tris) + tm, 1)
    # 3) Defs: ans Ende von g_ps2Meshes (vor dessen schliessender Klammer, NICHT Dateiende)
    def_zeilen = ",\r\n".join("    {%d, %d, %d, %d, %.4ff, %.4ff}" % d for d in defs)
    idx = t.index("\r\n};", t.index("g_ps2Meshes[MESH_COUNT]"))
    t = t[:idx] + ",\r\n" + def_zeilen + t[idx:]
    p.write_bytes(t.encode("utf-8"))
    return defs


def main():
    import argparse, os
    ap = argparse.ArgumentParser()
    ap.add_argument("--preview", default=None)
    ap.add_argument("--apply", default=None)
    args = ap.parse_args()
    meshes = []
    fehler_gesamt = 0
    for enum, label, bau in ARCHETYPEN:
        m = bau()
        fehler, bbox = validiere(m)
        # Normale (gespeichert) gegen Geometrie pruefen
        bad = 0
        verts, tris = serien(m)
        import types as _types
        _MM = _types.SimpleNamespace(verts=[(x / 1000.0, y / 1000.0, z / 1000.0) for (x, y, z) in verts])  # gerundete mm-Verts wie in der Zieldatei
        for tt in tris:
            n, ln, _ = tri_geom(_MM, (tt[0], tt[1], tt[2], tt[6:9]))
            if ln < 1e-12:
                continue
            gn = (n[0] / ln, n[1] / ln, n[2] / ln)
            sn = (tt[3], tt[4], tt[5])
            sl2 = math.sqrt(sn[0] ** 2 + sn[1] ** 2 + sn[2] ** 2) or 1.0
            sn = (sn[0] / sl2, sn[1] / sl2, sn[2] / sl2)
            if vdot(gn, sn) < 0.998:
                bad += 1
        print("%s %-18s Tris=%4d Verts=%4d BBox B=%.2f L=%.2f H=%.2f zmin=%.3f BadN=%d" %
              (enum, label, len(m.tris), len(m.verts), bbox[0], bbox[1], bbox[2], bbox[3], bad))
        for f in fehler:
            print("  FEHLER:", f)
        if bad:
            print("  FEHLER: %d gespeicherte Normalen falsch" % bad)
            fehler_gesamt += 1
        fehler_gesamt += len(fehler)
        if not (550 <= len(m.tris) <= 900):
            print("  WARNUNG: Tri-Zahl ausserhalb 550..900")
        meshes.append((enum, label, m))
    anteil = sum(len(m.tris) for _, _, m in meshes)
    print("Summe Tris=%d EE-Abschaetzung=%.1f KB (Verts 6B + Tris 12B je Eintrag, lokal-Indizes)" %
          (anteil, sum(len(m.verts) * 6 + len(m.tris) * 12 for _, _, m in meshes) / 1024.0))
    prev = args.preview or str(pathlib.Path(os.environ.get("TEMP", ".")) / "asylheim-patches" / "583-autos-gta4" / "preview_583.png")
    rendere_vorschau(meshes, prev)
    print("VORSCHAU:", prev)
    if args.apply:
        if fehler_gesamt:
            print("ANWENDEN ABGEBROCHEN: %d Validierungsfehler" % fehler_gesamt)
            return 2
        defs = anwenden(args.apply, meshes)
        print("ANGEWENDET auf", args.apply, "Defs:", defs)
    return 1 if fehler_gesamt else 0


if __name__ == "__main__":
    sys.exit(main())
