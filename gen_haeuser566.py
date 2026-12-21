# -*- coding: utf-8 -*-
"""566: modellierte Haeuser A/B (Nah+Mittel) parametrisch erzeugen.

Nativer Mesh-Raum wie MESH_HOUSE_A_HD / _B_HD (mm, +Y = Front, z=0 Boden):
  A: Waende 7500 x 5660, Traufe 2690, First 4740, Schornstein x+2200 (Klinker/Rotdach)
  B: Waende 7370 x 4180, Traufe 3004, First 4440, Schornstein x-2400 (Putz/Graubraun)
Geschlossene Huelle: Sockel, Waende mit echten Oeffnungen (Laibung),
Fensterbaenke/Rahmen/Sprossen, Tuernische+Stufe, Dach mit Ueberstand
(Soffitte/Faszie), Regenrinne+Fallrohr, Schornstein mit Kopf.
Farbe je Dreieck aus CC0-Diffuse gebacken (assets_quellen/570), durch
Instanz-Tint 1.28 geteilt (Body-Emitter multipliziert m->tr/128).

Aufruf (venv568-Python): python -X utf8 -I gen_haeuser566.py
             [--out <jsondir>] [--embed <worktree>]
"""
import json, math, os, sys, glob

TINT = 1.28
ASSETS = r"G:\Arnold\VS-Code\Asylheim-PS2\assets_quellen\570"
TEMP566 = r"C:\Users\arnje\AppData\Local\Temp\asylheim-patches\566-haeuser"

def finde(asset, muster):
    hits = sorted(glob.glob(os.path.join(ASSETS, asset, muster)))
    assert hits, asset
    return hits[0]

def lade(asset, muster):
    from PIL import Image
    p = finde(asset, muster)
    print("Textur:", asset, os.path.basename(p))
    return Image.open(p).convert("RGB")

TEX = {
    "brick":   lade("brick_wall_001", "*brick_wall_001_diff*.jpg"),
    "plaster": lade("plastered_wall_03", "*plastered_wall_03_diff*.jpg"),
    "roofA":   lade("clay_roof_tiles_02", "*clay_roof_tiles_02_diff*.jpg"),
    "roofB":   lade("grey_roof_tiles", "*_diff*.jpg"),
}

def probe(im, u, v):
    w, h = im.size
    x = (u - math.floor(u)) * (w - 1); y = (1.0 - (v - math.floor(v))) * (h - 1)
    x0, y0 = int(x), int(y)
    x1, y1 = min(x0 + 1, w - 1), min(y0 + 1, h - 1)
    fx, fy = x - x0, y - y0
    px = im.load()
    acc = [0.0, 0.0, 0.0]
    for xx, yy, ww in ((x0, y0, (1-fx)*(1-fy)), (x1, y0, fx*(1-fy)), (x0, y1, (1-fx)*fy), (x1, y1, fx*fy)):
        c = px[int(xx), int(yy)]
        for i in range(3):
            acc[i] += c[i] * ww
    return acc

def tex_mittel(im, uv, faktor=1.0):
    (u0, v0), (u1, v1) = uv
    acc = [0.0, 0.0, 0.0]
    n = 3
    for i in range(n):
        for j in range(n):
            c = probe(im, u0 + (u1-u0)*(i+0.5)/n, v0 + (v1-v0)*(j+0.5)/n)
            for k in range(3):
                acc[k] += c[k] / (n*n)
    return tuple(max(0, min(255, int(round(acc[k] * faktor / TINT)))) for k in range(3))

def flach(rgb, faktor=1.0):
    return tuple(max(0, min(255, int(round(c * faktor / TINT)))) for c in rgb)

class Builder:
    def __init__(self):
        self.verts = []          # mm-Tripel
        self.schluessel = {}
        self.tris = []           # [ia,ib,ic, r,g,b] (Normalen beim Export)
    def vid(self, p):
        k = (int(round(p[0])), int(round(p[1])), int(round(p[2])))
        if k not in self.schluessel:
            self.schluessel[k] = len(self.verts)
            self.verts.append(list(k))
        return self.schluessel[k]
    def tri(self, a, b, c, col, mat=255, uv=None):
        ia, ib, ic = self.vid(a), self.vid(b), self.vid(c)
        if len({ia, ib, ic}) < 3:
            return
        if uv is None: uv = [(0.0, 0.0), (0.0, 0.0), (0.0, 0.0)]
        self.tris.append([ia, ib, ic, col[0], col[1], col[2], mat,
                          uv[0][0], uv[0][1], uv[1][0], uv[1][1], uv[2][0], uv[2][1]])
    def quad(self, p, col, mat=255, uvs=None):
        """p: 4 Punkte CCW von aussen gesehen. uvs: 4 (u,v) zu p (566v5)."""
        if uvs is None:
            self.tri(p[0], p[1], p[2], col, mat)
            self.tri(p[0], p[2], p[3], col, mat)
        else:
            self.tri(p[0], p[1], p[2], col, mat, [uvs[0], uvs[1], uvs[2]])
            self.tri(p[0], p[2], p[3], col, mat, [uvs[0], uvs[2], uvs[3]])
    def box(self, cx, cy, z0, z1, hx, hy, col_seite, col_oben=None, col_unten=None, mat=255, tile=2.4):
        x0, x1, y0, y1 = cx-hx, cx+hx, cy-hy, cy+hy
        co = col_oben if col_oben is not None else col_seite
        cu = col_unten if col_unten is not None else col_seite
        def uvxy(p): return (p[0]/1000.0/tile, p[1]/1000.0/tile)
        def uvxz(p): return (p[0]/1000.0/tile, -p[2]/1000.0/tile)
        def uvyz(p): return (p[1]/1000.0/tile, -p[2]/1000.0/tile)
        def Q(pts, col, uvf):
            self.quad(pts, col, mat, [uvf(p) for p in pts] if mat != 255 else None)
        Q([(x0,y0,z1),(x1,y0,z1),(x1,y1,z1),(x0,y1,z1)], co, uvxy)        # oben +Z
        Q([(x1,y0,z0),(x0,y0,z0),(x0,y1,z0),(x1,y1,z0)], cu, uvxy)        # unten -Z
        Q([(x0,y1,z0),(x1,y1,z0),(x1,y1,z1),(x0,y1,z1)], col_seite, uvxz) # +Y
        Q([(x1,y0,z0),(x0,y0,z0),(x0,y0,z1),(x1,y0,z1)], col_seite, uvxz) # -Y
        Q([(x1,y0,z0),(x1,y1,z0),(x1,y1,z1),(x1,y0,z1)], col_seite, uvyz) # +X
        Q([(x0,y1,z0),(x0,y0,z0),(x0,y1,z1),(x0,y0,z1)], col_seite, uvyz) # -X
    def export(self):
        tris = []
        for ia, ib, ic, r, g, b, mat, u0, v0, u1, v1, u2, v2 in self.tris:
            pa, pb, pc = self.verts[ia], self.verts[ib], self.verts[ic]
            ax, ay, az = pb[0]-pa[0], pb[1]-pa[1], pb[2]-pa[2]
            bx, by, bz = pc[0]-pa[0], pc[1]-pa[1], pc[2]-pa[2]
            nx, ny, nz = ay*bz-az*by, az*bx-ax*bz, ax*by-ay*bx
            ln = math.sqrt(nx*nx + ny*ny + nz*nz) or 1.0
            def s256(x): return max(-32768, min(32767, int(round(x*256))))
            tris.append([ia, ib, ic,
                         max(-127, min(127, int(round(nx/ln*127)))),
                         max(-127, min(127, int(round(ny/ln*127)))),
                         max(-127, min(127, int(round(nz/ln*127)))),
                         r, g, b, mat, s256(u0), s256(v0), s256(u1), s256(v1), s256(u2), s256(v2)])
        bb = [[min(v[i] for v in self.verts), max(v[i] for v in self.verts)] for i in range(3)]
        return {"verts": self.verts, "tris": tris,
                "meta": {"verts": len(self.verts), "tris": len(tris), "bbox_mm": bb}}

# ---------- Wandrahler (a = Achse entlang Wand, off = Austritt nach aussen) ----------
class Wand:
    def __init__(self, name, ea, eo, ebene, vflip, hflip):
        self.name, self.ea, self.eo, self.ebene = name, ea, eo, ebene
        self.vflip, self.hflip = vflip, hflip  # ebene: Abstand Wandmitte->Wandflaeche (mm)
    def P(self, a, z, off):
        # ea/eo sind Einheitsvektoren (nur eine Komponente je Achse gesetzt)
        return (self.ea[0]*a + self.eo[0]*(self.ebene+off),
                self.ea[1]*a + self.eo[1]*(self.ebene+off),
                z)
    def quad_az(self, b, a0, a1, z0, z1, off, col, mat=255, tile=2.4, uv4=None):
        pts = [self.P(a0, z0, off), self.P(a1, z0, off), self.P(a1, z1, off), self.P(a0, z1, off)]
        if uv4 is not None: uvs = list(uv4)
        elif mat != 255: uvs = [(a0/1000.0/tile, -z0/1000.0/tile), (a1/1000.0/tile, -z0/1000.0/tile),
                                (a1/1000.0/tile, -z1/1000.0/tile), (a0/1000.0/tile, -z1/1000.0/tile)]
        else: uvs = None
        if self.vflip:
            pts = pts[::-1]
            if uvs is not None: uvs = uvs[::-1]
        b.quad(pts, col, mat, uvs)
    def quad_az_punkte(self, b, pts_az_off, col, mat=255, tile=2.4):
        pts = [self.P(a, z, o) for (a, z, o) in pts_az_off]
        uvs = [(a/1000.0/tile, -z/1000.0/tile) for (a, z, o) in pts_az_off] if mat != 255 else None
        if self.vflip:
            pts = pts[::-1]
            if uvs is not None: uvs = uvs[::-1]
        b.quad(pts, col, mat, uvs)
    def hquad(self, b, a0, a1, z, off0, off1, col):
        pts = [self.P(a0, z, off0), self.P(a1, z, off0), self.P(a1, z, off1), self.P(a0, z, off1)]
        if self.hflip: pts = pts[::-1]
        b.quad(pts, col)

def wand_col(tex, a0, a1, z0, z1, tile, faktor=1.0):
    return tex_mittel(tex, ((a0/tile, z0/tile), (a1/tile, z1/tile)), faktor)

def oeffnung(b, w, op, nah, tex, tile, seedv, wallmat=255, tilewelt=2.4):
    gmat = 10 if nah else 255  # 566v5e: Glas nur Nah texturiert, Mittel flach
    guv = [(135/256, 57.5/512), (186/256, 57.5/512), (186/256, 7.5/512), (135/256, 7.5/512)] if nah else None
    a0, a1, z0, z1, kind = op["a0"], op["a1"], op["z0"], op["z1"], op["kind"]
    tiefe = 140 if nah else 70
    jamb = wand_col(tex, a0, a1, z0, z1, tile, 0.80)
    # Laibungen: links (+a), rechts (-a), oben (-z), unten/Fensterbank-Unterseite (+z)
    b_ord = []
    def jamb_quad(p0, p1, p2, p3, umkehren, doppelt=False):
        pts = [p0, p1, p2, p3]
        if umkehren != w.vflip: pts = pts[::-1]
        b.quad(pts, jamb)
        if doppelt: b.quad(pts[::-1], jamb)  # 566 v4: kein Durchblick (Rueckseite)
    jamb_quad(w.P(a0,z0,0), w.P(a0,z1,0), w.P(a0,z1,-tiefe), w.P(a0,z0,-tiefe), False, (kind == "door" or nah))   # links (566v5b: Nah-Fenster beidseitig, kein Laibungs-Durchblick)
    jamb_quad(w.P(a1,z0,0), w.P(a1,z1,0), w.P(a1,z1,-tiefe), w.P(a1,z0,-tiefe), True, (kind == "door" or nah))    # rechts
    jamb_quad(w.P(a0,z1,0), w.P(a1,z1,0), w.P(a1,z1,-tiefe), w.P(a0,z1,-tiefe), False, (kind == "door" or nah))   # oben
    if kind == "win" and nah:
        jamb_quad(w.P(a0,z0,0), w.P(a1,z0,0), w.P(a1,z0,-tiefe), w.P(a0,z0,-tiefe), True, nah) # unten
    # Glas / Tuerblatt in der Tiefe
    if kind == "win":
        hv = ((a0*7 + z0*13 + seedv*29) % 21) - 10
        glas = flach((92+hv, 118+hv, 142+hv))
        # Glas 45 mm ueberdeckend groesser als die Oeffnung (hinter der Wandebene):
        # kein Durchblick-Spalt an den Laibungen, gleiche Dreieckszahl
        w.quad_az(b, a0-90, a1+90, z0-90, z1+90, -tiefe, glas, mat=gmat, uv4=guv)
        if nah:
            fr = 75; proud = 25
            fc = flach((215, 210, 200))
            w.quad_az(b, a0-fr, a1+fr, z1, z1+fr, proud, fc)
            w.quad_az(b, a0-fr, a1+fr, z0-fr, z0, proud, fc)
            w.quad_az(b, a0-fr, a0, z0, z1, proud, fc)
            w.quad_az(b, a1, a1+fr, z0, z1, proud, fc)
            mc = (a0+a1)/2; mz = z1 - 0.31*(z1-z0)  # 566v5d: auf Textur-Horizontalsprosse (join y21-23)
            w.quad_az(b, mc-45, mc+45, z0, z1, -tiefe+18, fc)          # Vertikalsprosse (Texturbreite)
            w.quad_az(b, a0, a1, mz-35, mz+35, -tiefe+18, fc)          # Horizontalsprosse
            # Fensterbank als Kasten (Bodenfront) bzw. Frontquad (Mittel gestaffelt)
            sill = flach((168, 162, 152))
            cxw = (w.ea[0]*mc + w.eo[0]*(w.ebene+15), w.ea[1]*mc + w.eo[1]*(w.ebene+15))
            hx = (w.ea[0] != 0) * ((a1-a0)/2 + 45); hy = (w.ea[1] != 0) * ((a1-a0)/2 + 45)
            dx = (w.eo[0] != 0) * 80; dy = (w.eo[1] != 0) * 80
            b.box(cxw[0], cxw[1], z0-72, z0-4, hx+dx, hy+dy, sill)
        else:
            fr = 60; proud = 12
            fc = flach((205, 200, 190))
            w.quad_az(b, a0-fr, a1+fr, z0-fr, z0, proud, fc)
            mc = (a0+a1)/2
            if w.name == "front":
                w.quad_az(b, mc-40, mc+40, z0, z1, -tiefe+14, fc)
            w.quad_az(b, a0-30, a1+30, z0-70, z0, 30, flach((160, 154, 144)))
    else: # Tuer
        tuer = flach((98, 86, 70))
        w.quad_az(b, a0-90, a1+90, z0-90, z1+90, -tiefe, tuer)
        if nah:
            dunkel = flach((52, 44, 38))
            mc = (a0+a1)/2
            w.quad_az(b, mc-260, mc-235, z0+150, z1-250, -tiefe+8, dunkel)
            w.quad_az(b, mc+235, mc+260, z0+150, z1-250, -tiefe+8, dunkel)
            w.quad_az(b, a0+180, a1-180, z1-560, z1-300, -tiefe+8, flach((118, 140, 165)), mat=gmat, uv4=guv) # Tuerfenster: Kit-Schildzelle 0
            w.quad_az(b, a1-260, a1-170, 980, 1100, -tiefe+14, flach((190, 160, 90)))   # Griff
        # Stufe vor der Tuer
        stone = flach((158, 152, 142))
        mc = (a0+a1)/2
        if nah:
            cxw = (w.ea[0]*mc + w.eo[0]*(w.ebene+210), w.ea[1]*mc + w.eo[1]*(w.ebene+210))
            hx = (w.ea[0] != 0) * ((a1-a0)/2 + 120); hy = (w.ea[1] != 0) * ((a1-a0)/2 + 120)
            dx = (w.eo[0] != 0) * 300; dy = (w.eo[1] != 0) * 300
            b.box(cxw[0], cxw[1], -10, 115, hx+dx, hy+dy, stone)
        else:
            w.hquad(b, a0-120, a1+120, 115, 510, -90, stone)
            w.quad_az(b, a0-120, a1+120, -10, 115, 510, stone)

def wand_feld(b, w, a0, a1, z0, z1, off, tex, tile, teil, wallmat=255, tilewelt=2.4):
    """Wandfeld in Zellen <= teil mm zerlegen (Texturvariation je Zelle)."""
    na = max(1, int(math.ceil((a1 - a0) / teil)))
    nz = max(1, int(math.ceil((z1 - z0) / teil)))
    for i in range(na):
        for j in range(nz):
            aa0 = a0 + (a1 - a0) * i / na; aa1 = a0 + (a1 - a0) * (i + 1) / na
            zz0 = z0 + (z1 - z0) * j / nz; zz1 = z0 + (z1 - z0) * (j + 1) / nz
            w.quad_az(b, aa0, aa1, zz0, zz1, off, wand_col(tex, aa0, aa1, zz0, zz1, tile), mat=wallmat, tile=tilewelt)

def wand_rechteck(b, w, a0, a1, z0, z1, op_liste, nah, tex, tile, seedv, wallmat=255, tilewelt=2.4):
    """Wand-Rechteck mit Oeffnungen: Spaltenzerlegung an allen Oeffnungskanten
    (deckt auch gestapelte Fenster gleicher a-Lage korrekt ab)."""
    ops = sorted(op_liste, key=lambda o: (o["a0"], o["z0"]))
    teil = 1200 if nah else 2600
    emittiert = []
    breaks = sorted(set([a0, a1] + [o["a0"] for o in ops] + [o["a1"] for o in ops]))
    for bi in range(len(breaks) - 1):
        x0, x1 = breaks[bi], breaks[bi + 1]
        if x1 - x0 < 1:
            continue
        deck = sorted([o for o in ops if o["a0"] <= x0 and o["a1"] >= x1], key=lambda o: o["z0"])
        cur = z0
        for o in deck:
            if o["z0"] > cur:
                wand_feld(b, w, x0, x1, cur, o["z0"], 0, tex, tile, teil, wallmat, tilewelt)
                emittiert.append((x0, x1, cur, o["z0"]))
            cur = max(cur, o["z1"])
        if cur < z1:
            wand_feld(b, w, x0, x1, cur, z1, 0, tex, tile, teil, wallmat, tilewelt)
            emittiert.append((x0, x1, cur, z1))
    for o in ops:
        ac, zc = (o["a0"] + o["a1"]) / 2, (o["z0"] + o["z1"]) / 2
        for (rx0, rx1, rz0, rz1) in emittiert:
            assert not (rx0 + 20 < ac < rx1 - 20 and rz0 + 20 < zc < rz1 - 20), \
                ("Wandfeld deckt Oeffnung", w.name, o)
        oeffnung(b, w, o, nah, tex, tile, seedv, wallmat, tilewelt)
    # Sockel (nur am Erdboden-Rechteck z0==0): Streifen ausserhalb der Tueren
    if z0 == 0:
        pl = flach((112, 104, 96)); pld = flach((92, 86, 78))
        segs = []; cur = a0
        for o in ops:
            if o["kind"] == "door":
                if o["a0"] > cur: segs.append((cur, o["a0"]-140))
                cur = max(cur, o["a1"]+140)
        if cur < a1: segs.append((cur, a1))
        for (s0, s1) in segs:
            if s1 - s0 < 120: continue
            w.quad_az(b, s0, s1, -20, 360, 60, pl)
            w.hquad(b, s0, s1, 360, 60, -15, pld)
    if nah and z1 > 1500: # Gesimsband oben (nur Nah)
        gc = wand_col(tex, a0, a1, z1-170, z1-90, tile, 0.88)
        w.quad_az(b, a0, a1, z1-170, z1-90, 35, gc, mat=wallmat, tile=tilewelt)
        w.hquad(b, a0, a1, z1-90, 35, -10, gc)

def giebelwand(b, w, L, eaveH, peakH, ops_rect, attic, nah, tex, tile, seedv, wallmat=255, tilewelt=2.4):
    wand_rechteck(b, w, -L/2, L/2, 0, eaveH, ops_rect, nah, tex, tile, seedv, wallmat, tilewelt)
    def hw(z): return (L/2) * (peakH - z) / max(peakH - eaveH, 1)
    if attic is None:
        if nah:
            # Giebeldreieck in 2 Haelften (Texturvariation, degenerierte Quads = Dreiecke)
            w.quad_az_punkte(b, [(-hw(eaveH), eaveH, 0), (0, eaveH, 0),
                                 (0, peakH, 0), (0, peakH, 0)], wand_col(tex, -L/2, 0, eaveH, peakH, tile), mat=wallmat, tile=tilewelt)
            w.quad_az_punkte(b, [(0, eaveH, 0), (hw(eaveH), eaveH, 0),
                                 (0, peakH, 0), (0, peakH, 0)], wand_col(tex, 0, L/2, eaveH, peakH, tile), mat=wallmat, tile=tilewelt)
        else:
            w.quad_az_punkte(b, [(-hw(eaveH), eaveH, 0), (hw(eaveH), eaveH, 0),
                                 (0, peakH, 0), (0, peakH, 0)], wand_col(tex, -L/2, L/2, eaveH, peakH, tile), mat=wallmat, tile=tilewelt)
        return
    az0, az1, aa0, aa1 = attic["z0"], attic["z1"], attic["a0"], attic["a1"]
    if nah:
        w.quad_az_punkte(b, [(-hw(eaveH), eaveH, 0), (0, eaveH, 0),
                             (0, az0, 0), (-hw(az0), az0, 0)], wand_col(tex, -L/2, 0, eaveH, az0, tile), mat=wallmat, tile=tilewelt)
        w.quad_az_punkte(b, [(0, eaveH, 0), (hw(eaveH), eaveH, 0),
                             (hw(az0), az0, 0), (0, az0, 0)], wand_col(tex, 0, L/2, eaveH, az0, tile), mat=wallmat, tile=tilewelt)
    else:
        w.quad_az_punkte(b, [(-hw(eaveH), eaveH, 0), (hw(eaveH), eaveH, 0),
                             (hw(az0), az0, 0), (-hw(az0), az0, 0)], wand_col(tex, -L/2, L/2, eaveH, az0, tile), mat=wallmat, tile=tilewelt)
    lc = wand_col(tex, -L/2, aa0, az0, az1, tile); rc = wand_col(tex, aa1, L/2, az0, az1, tile)
    w.quad_az_punkte(b, [(-hw(az0), az0, 0), (aa0, az0, 0), (aa0, az1, 0), (-hw(az1), az1, 0)], lc, mat=wallmat, tile=tilewelt)
    w.quad_az_punkte(b, [(aa1, az0, 0), (hw(az0), az0, 0), (hw(az1), az1, 0), (aa1, az1, 0)], rc, mat=wallmat, tile=tilewelt)
    w.quad_az_punkte(b, [(aa0, az1, 0), (0, az1, 0),
                         (0, peakH, 0), (0, peakH, 0)], wand_col(tex, aa0, 0, az1, peakH, tile), mat=wallmat, tile=tilewelt)
    w.quad_az_punkte(b, [(0, az1, 0), (aa1, az1, 0),
                         (0, peakH, 0), (0, peakH, 0)], wand_col(tex, 0, aa1, az1, peakH, tile), mat=wallmat, tile=tilewelt)
    oeffnung(b, w, attic, nah, tex, tile, seedv, wallmat, tilewelt)

# ---------- Dach, Rinne, Schornstein ----------
def dach(b, cfg, nah, rooftex, rooffaktor):
    rx = cfg["roofX"]; ey = cfg["eaveY"]
    zt, zr = cfg["eaveTopZ"], cfg["ridgeTopZ"]
    zb, zrb = cfg["eaveBotZ"], cfg["ridgeBotZ"]
    tile = 2600
    def rcol(x0, x1, y0, y1, f=1.0):
        return tex_mittel(rooftex, ((x0/tile, y0/tile), (x1/tile, y1/tile)), rooffaktor*f)
    soff = flach((96, 86, 74)); fasz = flach((110, 100, 88))
    for s in (1, -1):
        # Oberseite in Zellen (Texturvariation je Zelle)
        nxk = 3 if nah else 1; nsk = 2 if nah else 1
        def pkt(fx, fs):
            return (-rx + 2*rx*fx, s*ey*(1.0-fs), zt + (zr-zt)*fs)
        slopeLen = math.hypot(ey, zr-zt)
        def ruv(fx, fs): return (2*rx*fx/1000.0, (1.0-fs)*slopeLen/1000.0) if nah else (0.0, 0.0)  # 566v5e
        for i in range(nxk):
            for j in range(nsk):
                x0 = -rx + 2*rx*i/nxk; x1 = -rx + 2*rx*(i+1)/nxk
                col = tex_mittel(rooftex, ((x0/tile, j/nsk*1.4), (x1/tile, (j+1)/nsk*1.4)), rooffaktor)
                p00, p10 = pkt(i/nxk, j/nsk), pkt((i+1)/nxk, j/nsk)
                p01, p11 = pkt(i/nxk, (j+1)/nsk), pkt((i+1)/nxk, (j+1)/nsk)
                if s > 0:
                    b.quad([p10, p00, p01, p11], col, mat=(4 if nah else 255),
                           uvs=[ruv((i+1)/nxk, j/nsk), ruv(i/nxk, j/nsk), ruv(i/nxk, (j+1)/nsk), ruv((i+1)/nxk, (j+1)/nsk)])
                else:
                    b.quad([p00, p10, p11, p01], col, mat=(4 if nah else 255),
                           uvs=[ruv(i/nxk, j/nsk), ruv((i+1)/nxk, j/nsk), ruv((i+1)/nxk, (j+1)/nsk), ruv(i/nxk, (j+1)/nsk)])
        # Unterseite (Soffitte am Ortgang sichtbar)
        b.quad([(-rx, 0, zrb), (rx, 0, zrb), (rx, s*ey, zb), (-rx, s*ey, zb)] if s < 0
               else [(rx, 0, zrb), (-rx, 0, zrb), (-rx, s*ey, zb), (rx, s*ey, zb)], soff)
        # Trauffaszie (aussen vertikal an der Traufkante)
        b.quad([(rx, s*ey, zb-40), (-rx, s*ey, zb-40), (-rx, s*ey, zt), (rx, s*ey, zt)] if s > 0
               else [(-rx, s*ey, zb-40), (rx, s*ey, zb-40), (rx, s*ey, zt), (-rx, s*ey, zt)], fasz)
        # Traufsoffitte (horizontal Wand -> Faszie)
        wy = s * cfg["wallY"]
        b.quad([(-rx, wy, zb+30), (-rx, s*ey, zb-40), (rx, s*ey, zb-40), (rx, wy, zb+30)] if s > 0
               else [(rx, wy, zb+30), (rx, s*ey, zb-40), (-rx, s*ey, zb-40), (-rx, wy, zb+30)], soff)
        # Regenrinne (Nah: U-Profil, Mittel: halbe Schale als 2 Flaechen)
        met = flach((118, 122, 126))
        yin = s*(ey-330); yout = s*(ey-210); zlo = zb-120; zhi = zb+20
        if nah:
            b.quad([(rx, yin, zlo), (-rx, yin, zlo), (-rx, yout, zlo), (rx, yout, zlo)] if s > 0
                   else [(-rx, yin, zlo), (rx, yin, zlo), (rx, yout, zlo), (-rx, yout, zlo)], met)
            b.quad([(rx, yout, zlo), (-rx, yout, zlo), (-rx, yout, zhi), (rx, yout, zhi)] if s > 0
                   else [(-rx, yout, zlo), (rx, yout, zlo), (rx, yout, zhi), (-rx, yout, zhi)], met)
            b.quad([(-rx, yin, zlo), (-rx, yin, zhi), (rx, yin, zhi), (rx, yin, zlo)] if s > 0
                   else [(rx, yin, zlo), (rx, yin, zhi), (-rx, yin, zhi), (-rx, yin, zlo)], met)
        else:
            _rg = [(-rx, yin, zb-60), (rx, yin, zb-60), (rx, yout, zlo), (-rx, yout, zlo)]
            b.quad(_rg if s > 0 else _rg[::-1], met)  # 572 G3: Rueckseite umgekehrt
    # Ortgang-Faszien an beiden Giebeln (Band entlang der Schraege)
    for sx in (1, -1):
        x = sx*rx
        for s in (1, -1):
            _og = [(x, s*ey, zt), (x, 0, zr), (x, 0, zr-150), (x, s*ey, zt-150)] if sx > 0 else [(x, 0, zr), (x, s*ey, zt), (x, s*ey, zt-150), (x, 0, zr-150)]
            b.quad(_og if s > 0 else _og[::-1], fasz)  # 572 G2: Rueckseite wie Vorderseite gewickelt (nx-Vorzeichen)
    # Firstkappe (Nah: Vollkasten, Mittel: 3 Flaechen)
    if nah:
        b.box(0, 0, zr-70, zr+55, rx, 95, rcol(-rx, rx, 0, 200, 0.72))
    else:
        rc = rcol(-rx, rx, 0, 200, 0.72)
        b.quad([(-rx, -95, zr+55), (rx, -95, zr+55), (rx, 95, zr+55), (-rx, 95, zr+55)], rc)
        b.quad([(rx, 95, zr-70), (-rx, 95, zr-70), (-rx, 95, zr+55), (rx, 95, zr+55)], rc)
        b.quad([(-rx, -95, zr-70), (rx, -95, zr-70), (rx, -95, zr+55), (-rx, -95, zr+55)], rc)
    # Schornstein
    cx = cfg["chimX"]; top = cfg["chimTopZ"]
    stack = tex_mittel(TEX["brick"], (((cx-330)/3000, 0), ((cx+330)/3000, 1.4)), 0.95)
    b.box(cx, 0, zr-950, top-90, 330, 330, stack, mat=(5 if nah else 255), tile=2.4)
    b.box(cx, 0, top-90, top, 385, 385, flach((165, 160, 150)))
    b.quad([(cx-190, -190, top+3), (cx+190, -190, top+3), (cx+190, 190, top+3), (cx-190, 190, top+3)],
           flach((40, 38, 36)))
    # Fallrohr an der Front-Ecke (in die Wand eingelassen)
    px = cfg["wallX"] - 190; py = cfg["wallY"] + 40
    met = flach((122, 126, 130)); h = 55
    b.quad([(px+h, py+h, 120), (px-h, py+h, 120), (px-h, py+h, zb-120), (px+h, py+h, zb-120)], met)  # vorn +Y
    b.quad([(px-h, py-h, 120), (px+h, py-h, 120), (px+h, py-h, zb-120), (px-h, py-h, zb-120)], met)  # Ruecken zur Wand
    b.quad([(px-h, py+h, 120), (px-h, py-h, 120), (px-h, py-h, zb-120), (px-h, py+h, zb-120)], met)  # links -X
    b.quad([(px+h, py-h, 120), (px+h, py+h, 120), (px+h, py+h, zb-120), (px+h, py-h, zb-120)], met)  # rechts +X

# ---------- Dach Typ C (566f: Walmdach, Firstsegment ridgeHalfX) ----------
def dach_hip(b, cfg, nah, rooftex, rooffaktor):
    rx = cfg["roofX"]; ey = cfg["eaveY"]
    zt, zr = cfg["eaveTopZ"], cfg["ridgeTopZ"]
    zb, zrb = cfg["eaveBotZ"], cfg["ridgeBotZ"]
    rh = cfg["ridgeHalfX"]
    tile = 2600
    def rcol(x0, x1, y0, y1, f=1.0):
        return tex_mittel(rooftex, ((x0/tile, y0/tile), (x1/tile, y1/tile)), rooffaktor*f)
    soff = flach((96, 86, 74)); fasz = flach((110, 100, 88))
    slopeLen = math.hypot(ey, zr-zt)
    def ruv(fx, fs): return (2*rx*fx/1000.0, (1.0-fs)*slopeLen/1000.0) if nah else (0.0, 0.0)
    nxk = 3 if nah else 1; nsk = 2 if nah else 1
    # Front-/Rueckseite: Trapeze Traufe (volle Breite) -> Firstsegment
    for s in (1, -1):
        def pkt(fx, fs):
            bx_, by_, bz_ = -rx + 2*rx*fx, s*ey, zt
            tx_, ty_, tz_ = -rh + 2*rh*fx, 0.0, zr
            return (bx_ + (tx_-bx_)*fs, by_ + (ty_-by_)*fs, bz_ + (tz_-bz_)*fs)
        for i in range(nxk):
            for j in range(nsk):
                x0 = -rx + 2*rx*i/nxk; x1 = -rx + 2*rx*(i+1)/nxk
                col = tex_mittel(rooftex, ((x0/tile, j/nsk*1.4), (x1/tile, (j+1)/nsk*1.4)), rooffaktor)
                p00, p10 = pkt(i/nxk, j/nsk), pkt((i+1)/nxk, j/nsk)
                p01, p11 = pkt(i/nxk, (j+1)/nsk), pkt((i+1)/nxk, (j+1)/nsk)
                if s > 0:
                    b.quad([p10, p00, p01, p11], col, mat=(4 if nah else 255),
                           uvs=[ruv((i+1)/nxk, j/nsk), ruv(i/nxk, j/nsk), ruv(i/nxk, (j+1)/nsk), ruv((i+1)/nxk, (j+1)/nsk)])
                else:
                    b.quad([p00, p10, p11, p01], col, mat=(4 if nah else 255),
                           uvs=[ruv(i/nxk, j/nsk), ruv((i+1)/nxk, j/nsk), ruv((i+1)/nxk, (j+1)/nsk), ruv(i/nxk, (j+1)/nsk)])
    # Giebelseiten: Dreiecke Traufkante (+-ey) -> Firstende
    for sx in (1, -1):
        def spkt(fy, fs):
            bx_, by_, bz_ = sx*rx, -ey + 2*ey*fy, zt
            tx_, ty_, tz_ = sx*rh, 0.0, zr
            return (bx_ + (tx_-bx_)*fs, by_ + (ty_-by_)*fs, bz_ + (tz_-bz_)*fs)
        def suv(fy, fs): return (2*ey*fy/1000.0, (1.0-fs)*slopeLen/1000.0) if nah else (0.0, 0.0)
        for j in range(nsk):
            for i in range(2):  # 572 G4 volle Hip-Breite auch mittel (vorher halbes Dreieck offen)
                fy0, fy1 = i/2.0, (i+1)/2.0
                col = tex_mittel(rooftex, ((fy0*2*ey/tile, j/nsk*1.4), (fy1*2*ey/tile, (j+1)/nsk*1.4)), rooffaktor)
                p00, p10 = spkt(fy0, j/nsk), spkt(fy1, j/nsk)
                p01, p11 = spkt(fy0, (j+1)/nsk), spkt(fy1, (j+1)/nsk)
                if sx > 0:
                    b.quad([p00, p10, p11, p01], col, mat=(4 if nah else 255),
                           uvs=[suv(fy0, j/nsk), suv(fy1, j/nsk), suv(fy1, (j+1)/nsk), suv(fy0, (j+1)/nsk)])
                else:
                    b.quad([p10, p00, p01, p11], col, mat=(4 if nah else 255),
                           uvs=[suv(fy1, j/nsk), suv(fy0, j/nsk), suv(fy0, (j+1)/nsk), suv(fy1, (j+1)/nsk)])
    # Unterseiten (Soffitte unter den Dachflaechen)
    for s in (1, -1):
        b.quad([(-rh, 0, zrb), (rh, 0, zrb), (rx, s*ey, zb), (-rx, s*ey, zb)] if s < 0
               else [(rh, 0, zrb), (-rh, 0, zrb), (-rx, s*ey, zb), (rx, s*ey, zb)], soff)
    for sx in (1, -1):
        pts = [(sx*rh, 0, zrb), (sx*rx, -ey, zb), (sx*rx, ey, zb), (sx*rh, 0, zrb)]
        b.quad(pts[::-1] if sx > 0 else pts, soff)  # 572 G1: Ost-Hip-Unterseite war nach oben gewickelt
    # Trauffaszien vorn/hinten + Giebelseiten (vertikale Baender an der Traufkante)
    for s in (1, -1):
        b.quad([(rx, s*ey, zb-40), (-rx, s*ey, zb-40), (-rx, s*ey, zt), (rx, s*ey, zt)] if s > 0
               else [(-rx, s*ey, zb-40), (rx, s*ey, zb-40), (rx, s*ey, zt), (-rx, s*ey, zt)], fasz)
    for sx in (1, -1):
        pts = [(sx*rx, -ey, zb-40), (sx*rx, ey, zb-40), (sx*rx, ey, zt), (sx*rx, -ey, zt)]
        b.quad(pts if sx > 0 else pts[::-1], fasz)
    # Traufsoffitten (horizontal Wand -> Faszie) vorn/hinten + Seiten
    for s in (1, -1):
        wy = s * cfg["wallY"]
        b.quad([(-rx, wy, zb+30), (-rx, s*ey, zb-40), (rx, s*ey, zb-40), (rx, wy, zb+30)] if s > 0
               else [(rx, wy, zb+30), (rx, s*ey, zb-40), (-rx, s*ey, zb-40), (-rx, wy, zb+30)], soff)
    for sx in (1, -1):
        wx = sx * cfg["wallX"]
        pts = [(wx, -ey, zb+30), (sx*rx, -ey, zb-40), (sx*rx, ey, zb-40), (wx, ey, zb+30)]
        b.quad(pts[::-1] if sx > 0 else pts, soff)
    # Regenrinnen vorn/hinten (wie A)
    met = flach((118, 122, 126))
    for s in (1, -1):
        yin = s*(ey-330); yout = s*(ey-210); zlo = zb-120; zhi = zb+20
        if nah:
            b.quad([(rx, yin, zlo), (-rx, yin, zlo), (-rx, yout, zlo), (rx, yout, zlo)] if s > 0
                   else [(-rx, yin, zlo), (rx, yin, zlo), (rx, yout, zlo), (-rx, yout, zlo)], met)
            b.quad([(rx, yout, zlo), (-rx, yout, zlo), (-rx, yout, zhi), (rx, yout, zhi)] if s > 0
                   else [(-rx, yout, zlo), (rx, yout, zlo), (rx, yout, zhi), (-rx, yout, zhi)], met)
            b.quad([(-rx, yin, zlo), (-rx, yin, zhi), (rx, yin, zhi), (rx, yin, zlo)] if s > 0
                   else [(rx, yin, zlo), (rx, yin, zhi), (-rx, yin, zhi), (-rx, yin, zlo)], met)
        else:
            _rg = [(-rx, yin, zb-60), (rx, yin, zb-60), (rx, yout, zlo), (-rx, yout, zlo)]
            b.quad(_rg if s > 0 else _rg[::-1], met)  # 572 G3: Rueckseite umgekehrt
    # Walmdach-Gratbaender (Ecke Traufe -> Firstende, wie Ortgang bei A)
    for sx in (1, -1):
        for s in (1, -1):
            _gb = [(sx*rx, s*ey, zt), (sx*rh, 0, zr), (sx*rh, 0, zr-150), (sx*rx, s*ey, zt-150)] if sx > 0 else [(sx*rh, 0, zr), (sx*rx, s*ey, zt), (sx*rx, s*ey, zt-150), (sx*rh, 0, zr-150)]
            b.quad(_gb if s > 0 else _gb[::-1], fasz)  # 572 G2: Rueckseite wie Vorderseite
    # Firstkappe ueber dem Firstsegment
    if nah:
        b.box(0, 0, zr-70, zr+55, rh, 95, rcol(-rh, rh, 0, 200, 0.72))
    else:
        rc = rcol(-rh, rh, 0, 200, 0.72)
        b.quad([(-rh, -95, zr+55), (rh, -95, zr+55), (rh, 95, zr+55), (-rh, 95, zr+55)], rc)
        b.quad([(rh, 95, zr-70), (-rh, 95, zr-70), (-rh, 95, zr+55), (rh, 95, zr+55)], rc)
        b.quad([(-rh, -95, zr-70), (rh, -95, zr-70), (rh, -95, zr+55), (-rh, -95, zr+55)], rc)
    # Schornstein am First (Mitte, durch beide Flaechen gestapelt)
    cx = cfg["chimX"]; top = cfg["chimTopZ"]
    stack = tex_mittel(TEX["brick"], (((cx-330)/3000, 0), ((cx+330)/3000, 1.4)), 0.95)
    b.box(cx, 0, zr-950, top-90, 330, 330, stack, mat=(5 if nah else 255), tile=2.4)
    b.box(cx, 0, top-90, top, 385, 385, flach((165, 160, 150)))
    b.quad([(cx-190, -190, top+3), (cx+190, -190, top+3), (cx+190, 190, top+3), (cx-190, 190, top+3)],
           flach((40, 38, 36)))
    # Fallrohr an der Front-Ecke (in die Wand eingelassen, wie A)
    px = cfg["wallX"] - 190; py = cfg["wallY"] + 40
    met2 = flach((122, 126, 130)); h = 55
    b.quad([(px+h, py+h, 120), (px-h, py+h, 120), (px-h, py+h, zb-120), (px+h, py+h, zb-120)], met2)
    b.quad([(px-h, py-h, 120), (px+h, py-h, 120), (px+h, py-h, zb-120), (px-h, py-h, zb-120)], met2)
    b.quad([(px-h, py+h, 120), (px-h, py-h, 120), (px-h, py-h, zb-120), (px-h, py+h, zb-120)], met2)
    b.quad([(px+h, py-h, 120), (px+h, py+h, 120), (px+h, py+h, zb-120), (px+h, py-h, zb-120)], met2)

# ---------- Hausmontage ----------
def pruefe_ops_ueberlappung(ops, name):
    """566v8-Guard: erweiterte Oeffnungen (Blatt/Glas +-90mm) duerfen sich
    weder in a noch in z ueberlappen (sonst Tuer-im-Fenster / Glas-Doppel)."""
    for i in range(len(ops)):
        for j in range(i + 1, len(ops)):
            a, b = ops[i], ops[j]
            a_ov = min(a["a1"], b["a1"]) - max(a["a0"], b["a0"]) > -180
            z_ov = min(a["z1"], b["z1"]) - max(a["z0"], b["z0"]) > -180
            assert not (a_ov and z_ov), (name, a, b)

def haus(typ, nah):
    if typ == "A":
        cfg = dict(W=7500, D=5660, wallX=3750, wallY=2830, eaveH=2690, peakH=4600,
                   roofX=4050, eaveY=3210, eaveTopZ=2540, ridgeTopZ=4740, eaveBotZ=2430, ridgeBotZ=4630,
                   chimX=2200, chimTopZ=4810)
        tex, tile, rooftex, rf = TEX["brick"], 3000, TEX["roofA"], 0.85
        wallmat, tilewelt = (5, 2.4) if nah else (255, 2.4)  # 566v5e: Mittelband flach (Ship-ABBA), Nah TEX_BRICK 2,4 m
        front_ops = [dict(a0=250, a1=1450, z0=0, z1=2270, kind="door"),
                     dict(a0=-3210, a1=-1870, z0=850, z1=2220, kind="win"),  # 566v8: Paar 140mm auseinander (Mauerstueck statt Doppelpfosten, Rahmenlücke 290mm)
                     dict(a0=-1430, a1=-90, z0=850, z1=2220, kind="win"),
                     dict(a0=1630, a1=2970, z0=850, z1=2220, kind="win")]
        back_ops = [dict(a0=-2400, a1=-1200, z0=0, z1=2270, kind="door"),
                    dict(a0=-800, a1=540, z0=850, z1=2220, kind="win"),
                    dict(a0=1230, a1=2570, z0=850, z1=2220, kind="win")]
        side_ops = [dict(a0=-600, a1=600, z0=950, z1=2150, kind="win")]
        attic = dict(a0=-300, a1=300, z0=3050, z1=3650, kind="win")
        seedv = 3
    elif typ == "C":  # 566f: Walmdach-Ziegel (Kit-Variante hip seed%3==0, 28 Haeuser), Grundriss/Oeffnungen wie A
        cfg = dict(W=7500, D=5660, wallX=3750, wallY=2830, eaveH=2690, peakH=4600,
                   roofX=4050, eaveY=3210, eaveTopZ=2540, ridgeTopZ=4740, eaveBotZ=2430, ridgeBotZ=4630,
                   chimX=0, chimTopZ=4810, ridgeHalfX=840)
        tex, tile, rooftex, rf = TEX["brick"], 3000, TEX["roofA"], 0.85
        wallmat, tilewelt = (5, 2.4) if nah else (255, 2.4)
        front_ops = [dict(a0=250, a1=1450, z0=0, z1=2270, kind="door"),
                     dict(a0=-3210, a1=-1870, z0=850, z1=2220, kind="win"),
                     dict(a0=-1430, a1=-90, z0=850, z1=2220, kind="win"),
                     dict(a0=1630, a1=2970, z0=850, z1=2220, kind="win")]
        back_ops = [dict(a0=-2400, a1=-1200, z0=0, z1=2270, kind="door"),
                    dict(a0=-800, a1=540, z0=850, z1=2220, kind="win"),
                    dict(a0=1230, a1=2570, z0=850, z1=2220, kind="win")]
        side_ops = [dict(a0=-600, a1=600, z0=950, z1=2150, kind="win")]
        attic = None  # Walmdach: kein Giebel/Dachfenster
        seedv = 5
    else:
        cfg = dict(W=7370, D=4180, wallX=3685, wallY=2090, eaveH=3004, peakH=4310,
                   roofX=3985, eaveY=2396, eaveTopZ=2920, ridgeTopZ=4440, eaveBotZ=2810, ridgeBotZ=4330,
                   chimX=-2400, chimTopZ=4510)
        tex, tile, rooftex, rf = TEX["plaster"], 3000, TEX["roofB"], 0.85
        wallmat, tilewelt = (1, 2.6) if nah else (255, 2.6)  # 566v5e: Mittelband flach, Nah TEX_PLASTER 2,6 m
        front_ops = [dict(a0=1600, a1=2800, z0=0, z1=2100, kind="door"),  # 566v8: Tuer 2,10m (vorher 2,27m + Blattueberstand 90mm im OG-Fenster)
                     dict(a0=-2870, a1=-1530, z0=615, z1=1485, kind="win"),
                     dict(a0=-270, a1=1070, z0=615, z1=1485, kind="win"),
                     dict(a0=-2870, a1=-1530, z0=1915, z1=2785, kind="win"),
                     dict(a0=-270, a1=1070, z0=1915, z1=2785, kind="win"),
                     dict(a0=1530, a1=2870, z0=2320, z1=2820, kind="win")]  # 566v8: OG-Fenster ueber der Tuer frei ueber dem Sturz (vorher z0=1915: Ueberlappung)
        back_ops = [dict(a0=-2170, a1=-830, z0=615, z1=1485, kind="win"),
                    dict(a0=830, a1=2170, z0=615, z1=1485, kind="win"),
                    dict(a0=-2170, a1=-830, z0=1915, z1=2785, kind="win"),
                    dict(a0=830, a1=2170, z0=1915, z1=2785, kind="win")]
        side_ops = [dict(a0=-600, a1=600, z0=700, z1=1950, kind="win"),
                    dict(a0=-500, a1=500, z0=2150, z1=2900, kind="win")]
        attic = dict(a0=-350, a1=350, z0=3300, z1=3950, kind="win")
        seedv = 7
    pruefe_ops_ueberlappung(front_ops, typ + " front")
    pruefe_ops_ueberlappung(back_ops, typ + " back")
    pruefe_ops_ueberlappung(side_ops, typ + " side")
    b = Builder()
    wf = Wand("front", (1, 0), (0, 1), cfg["wallY"], True, False)
    wb = Wand("back", (1, 0), (0, -1), cfg["wallY"], False, True)
    wr = Wand("right", (0, 1), (1, 0), cfg["wallX"], False, True)
    wl = Wand("left", (0, 1), (-1, 0), cfg["wallX"], True, False)
    wand_rechteck(b, wf, -cfg["W"]/2, cfg["W"]/2, 0, cfg["eaveH"], front_ops, nah, tex, tile, seedv, wallmat, tilewelt)
    wand_rechteck(b, wb, -cfg["W"]/2, cfg["W"]/2, 0, cfg["eaveH"], back_ops, nah, tex, tile, seedv, wallmat, tilewelt)
    if typ == "C":
        wand_rechteck(b, wr, -cfg["D"]/2, cfg["D"]/2, 0, cfg["eaveH"], side_ops, nah, tex, tile, seedv, wallmat, tilewelt)
        wand_rechteck(b, wl, -cfg["D"]/2, cfg["D"]/2, 0, cfg["eaveH"], side_ops, nah, tex, tile, seedv, wallmat, tilewelt)
        dach_hip(b, cfg, nah, rooftex, rf)
    else:
        giebelwand(b, wr, cfg["D"], cfg["eaveH"], cfg["peakH"], side_ops, attic if nah else None, nah, tex, tile, seedv, wallmat, tilewelt)
        giebelwand(b, wl, cfg["D"], cfg["eaveH"], cfg["peakH"], side_ops, attic if nah else None, nah, tex, tile, seedv, wallmat, tilewelt)
        dach(b, cfg, nah, rooftex, rf)
    # 566v5: B-Vordach entfaellt (lag vor dem Obergeschossfenster, kreuzung K3)
    return b.export()

def komponenten(daten):
    """Weld-Komponenten (Union-Find ueber geteilte Vertices) + schwebende Teile."""
    n = len(daten["verts"]); parent = list(range(n))
    def find(x):
        while parent[x] != x:
            parent[x] = parent[parent[x]]; x = parent[x]
        return x
    def union(a, b):
        ra, rb = find(a), find(b)
        if ra != rb: parent[ra] = rb
    for t in daten["tris"]:
        union(t[0], t[1]); union(t[1], t[2])
    # Komponenten je Vertex-Gruppe
    gruppen = {}
    for i in range(n):
        gruppen.setdefault(find(i), []).append(i)
    tri_komp = {}
    for t in daten["tris"]:
        tri_komp[find(t[0])] = tri_komp.get(find(t[0]), 0) + 1
    # Abstand Kleinkomponente -> Dreiecke anderer Komponenten (Punkt-Dreieck)
    def punkt_dreieck(p, a, b, c):
        def sub(u, v): return (u[0]-v[0], u[1]-v[1], u[2]-v[2])
        def dot(u, v): return u[0]*v[0] + u[1]*v[1] + u[2]*v[2]
        ab, ac, ap = sub(b, a), sub(c, a), sub(p, a)
        d1, d2 = dot(ab, ap), dot(ac, ap)
        if d1 <= 0 and d2 <= 0: q = a
        else:
            bp = sub(p, b); d3, d4 = dot(ab, bp), dot(ac, bp)
            if d3 >= 0 and d4 <= d3: q = b
            else:
                vc = d1*d4 - d3*d2
                if vc <= 0 and d1 >= 0 and d3 <= 0:
                    v = d1/(d1-d3) if (d1-d3) != 0 else 0
                    q = (a[0]+v*ab[0], a[1]+v*ab[1], a[2]+v*ab[2])
                else:
                    cp = sub(p, c); d5, d6 = dot(ab, cp), dot(ac, cp)
                    if d6 >= 0 and d5 <= d6: q = c
                    else:
                        vb = d5*d2 - d1*d6
                        if vb <= 0 and d2 >= 0 and d6 <= 0:
                            wgt = d2/(d2-d6) if (d2-d6) != 0 else 0
                            q = (a[0]+wgt*ac[0], a[1]+wgt*ac[1], a[2]+wgt*ac[2])
                        else:
                            va = d3*d6 - d5*d4
                            if va <= 0 and (d4-d3) >= 0 and (d5-d6) >= 0:
                                wgt = (d4-d3)/((d4-d3)+(d5-d6)) if ((d4-d3)+(d5-d6)) != 0 else 0
                                q = (b[0]+wgt*(c[0]-b[0]), b[1]+wgt*(c[1]-b[1]), b[2]+wgt*(c[2]-b[2]))
                            else:
                                den = 1.0/(va+vb+vc) if (va+vb+vc) != 0 else 0
                                v2, w2 = vb*den, vc*den
                                q = (a[0]+ab[0]*v2+ac[0]*w2, a[1]+ab[1]*v2+ac[1]*w2, a[2]+ab[2]*v2+ac[2]*w2)
        return math.dist(p, q)
    info = []
    for root, idxs in gruppen.items():
        info.append((tri_komp.get(root, 0), len(idxs)))
    info.sort(reverse=True)
    schwebend = 0; schwebend_details = []
    haupt_root = max(gruppen, key=lambda r: tri_komp.get(r, 0))
    hv = [daten["verts"][i] for i in gruppen[haupt_root]]
    hb = [(min(v[k] for v in hv), max(v[k] for v in hv)) for k in range(3)]
    def bbox_gap(idxs):
        gap = 0.0
        for k in range(3):
            lo = min(daten["verts"][i][k] for i in idxs); hi = max(daten["verts"][i][k] for i in idxs)
            d = max(hb[k][0]-hi, lo-hb[k][1], 0)
            gap = max(gap, d)
        return gap
    for root, idxs in gruppen.items():
        if tri_komp.get(root, 0) > 30: continue
        if bbox_gap(idxs) <= 30: continue  # BBox beruehrt Huelle (eingelassenes Bauteil)
        best = 1e18
        for i in idxs:
            p = daten["verts"][i]
            for t in daten["tris"]:
                if find(t[0]) == root: continue
                a, b2, c = daten["verts"][t[0]], daten["verts"][t[1]], daten["verts"][t[2]]
                d = punkt_dreieck(p, a, b2, c)
                if d < best: best = d
                if best <= 30: break
            if best <= 30: break
        if best > 30:
            schwebend += 1; schwebend_details.append((tri_komp.get(root, 0), round(best, 1)))
    lang = 0
    for t in daten["tris"]:
        p = [daten["verts"][t[i]] for i in range(3)]
        for a in range(3):
            q = p[(a+1) % 3]
            if math.dist(p[a], q) > 1600: lang += 1; break
    return {"komponenten": info, "schwebend_klein": schwebend,
            "schwebend_details": schwebend_details, "langkanten_gt1600": lang}

def main():
    outdir = TEMP566
    for a in sys.argv[1:]:
        if a.startswith("--out="): outdir = a[6:]
    os.makedirs(outdir, exist_ok=True)
    mittel = {}
    for typ in ("A", "B", "C"):
        for nah, suffix in ((True, ""), (False, "_mid")):
            daten = haus(typ, nah)
            name = "HOUSE566_" + typ + suffix
            meta = daten["meta"]
            lim = 1200 if nah else 400
            assert meta["tris"] <= lim, (name, meta)
            assert meta["verts"] <= 2048, (name, meta)
            qa = komponenten(daten)
            # Farbmittel (gebackene Tri-Farben) fuer Proxy-Tabelle
            mr = sum(t[6] for t in daten["tris"]) // max(len(daten["tris"]), 1)
            mg = sum(t[7] for t in daten["tris"]) // max(len(daten["tris"]), 1)
            mb = sum(t[8] for t in daten["tris"]) // max(len(daten["tris"]), 1)
            mittel[name] = [mr, mg, mb]
            print(f"{name}: V={meta['verts']} T={meta['tris']} BBox={meta['bbox_mm']}")
            print(f"  Komponenten(Tri): {[t for t, v in qa['komponenten']]} schwebend={qa['schwebend_klein']} {qa['schwebend_details']} lang>1600={qa['langkanten_gt1600']} Mittel=({mr},{mg},{mb})")
            with open(os.path.join(outdir, name + ".json"), "w", encoding="utf-8") as f:
                json.dump(daten, f)
    with open(os.path.join(outdir, "mittel566.json"), "w", encoding="utf-8") as f:
        json.dump(mittel, f)
    print("OK", outdir)

if __name__ == "__main__":
    main()


