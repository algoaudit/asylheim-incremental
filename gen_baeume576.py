# gen_baeume576.py - Spur 576: Hochpolygon-Baeume/Buesche/Hecken (V73-Basis).
# Erzeugt: Atlas-Textur (256x256 PSMT8, Palette) aus CC0-Rinde (Poly Haven,
# s. assets_quellen/576/.QUELLE.txt) + prozeduralen Blatt-/Nadelkarten,
# sowie 12 neue Meshes (3 Laub nah/mittel, 2 Nadel nah/mittel, Busch nah/mittel)
# als Anhang an play469_meshes_embedded.h (IDs 181..192, append-only).
# Aufruf (Worktree-Root): 576-venv python -I -X utf8 gen_baeume576.py [--check]
import math
import pathlib
import random
import struct
import sys

WT = pathlib.Path(__file__).resolve().parent
SRC = pathlib.Path(r"G:\Arnold\VS-Code\Asylheim-PS2\assets_quellen\576")
PREV = pathlib.Path(r"C:\Users\arnje\AppData\Local\Temp\asylheim-patches\576-baeume-hd\prev")
HDR = WT / "play469_meshes_embedded.h"
CHECK = "--check" in sys.argv

from PIL import Image, ImageDraw  # noqa: E402

# ---------------- Atlas: 256x256, Regionen ----------------
# (0,0)128 Eichenrinde, (128,0)128 Pinienrinde, (0,128)128 Blattkarte+Alpha,
# (128,128)128x64 Nadelkarte+Alpha, (128,192)128x64 Blatt dicht (opak, Mittel-LOD)
REG = {"oakbark": (0, 0, 128, 128), "pinebark": (128, 0, 128, 128),
       "leaf": (0, 128, 128, 128), "needle": (128, 128, 128, 64),
       "dense": (128, 192, 128, 64)}
PAL_BUDGET = {"oakbark": 56, "pinebark": 40, "leaf": 64, "needle": 40, "dense": 32}
TRANSPARENT = 0


def bark_crop(path, box=(700, 500, 1500, 1300)):
    im = Image.open(path).convert("RGB")
    w, h = im.size
    bw, bh = box[2] - box[0], box[3] - box[1]
    x = min(max(box[0], 0), w - bw)
    y = min(max(box[1], 0), h - bh)
    return im.crop((x, y, x + bw, y + bh)).resize((128, 128), Image.LANCZOS)


def leaf_sprite(rng, base, tip, w=7, h=13):
    sp = Image.new("RGBA", (max(w, h) * 2, max(w, h) * 2), (0, 0, 0, 0))
    d = ImageDraw.Draw(sp)
    cx, cy = sp.size[0] // 2, sp.size[1] // 2
    col = tuple(int(base[i] + (tip[i] - base[i]) * rng.random()) for i in range(3))
    d.ellipse([cx - w // 2, cy - h // 2, cx + w // 2, cy + h // 2], fill=col + (255,))
    d.line([cx, cy - h // 2, cx, cy + h // 2], fill=tuple(min(255, c + 40) for c in col) + (255,))
    return sp.rotate(rng.uniform(0, 360), expand=False, resample=Image.BICUBIC)


def make_leaf_card(seed, dense=False):
    rng = random.Random(seed)
    im = Image.new("RGBA", (128, 128), (0, 0, 0, 0))
    dark, lite = (38, 62, 30), (118, 168, 78)
    if dense:
        dark, lite = (34, 56, 28), (102, 148, 70)
    n = 520 if dense else 250
    for _ in range(n):
        # Mitte dicht, Rand lueckiger (ausser dense: voll)
        while True:
            x, y = rng.uniform(0, 128), rng.uniform(0, 128)
            dx, dy = (x - 64) / 64.0, (y - 64) / 64.0
            if dense or rng.random() > dx * dx + dy * dy - 0.15:
                break
        sp = leaf_sprite(rng, dark, lite, rng.randint(8, 12), rng.randint(11, 16))
        im.alpha_composite(sp, (int(x - sp.size[0] // 2), int(y - sp.size[1] // 2)))
    # wenige Zweigstriche
    d = ImageDraw.Draw(im)
    for _ in range(7):
        x0, y0 = rng.uniform(10, 118), rng.uniform(20, 120)
        d.line([x0, y0, x0 + rng.uniform(-14, 14), y0 + rng.uniform(-20, -6)],
               fill=(74, 56, 38, 200), width=2)
    return im


def make_needle_card(seed):
    rng = random.Random(seed)
    im = Image.new("RGBA", (128, 64), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    for tx in (18, 46, 74, 102):
        d.line([tx, 64, tx + rng.uniform(-6, 6), 6], fill=(70, 52, 36, 255), width=2)
    cols = [(38, 70, 40), (52, 92, 50), (68, 112, 58), (88, 132, 66)]
    for _ in range(950):
        x = rng.uniform(0, 128)
        y0 = rng.uniform(4, 60)
        ang = rng.uniform(-0.9, 0.9)
        ln = rng.uniform(10, 26)
        c = rng.choice(cols)
        d.line([x, y0, x + math.sin(ang) * ln, y0 - math.cos(ang) * ln * 0.4],
               fill=c + (255,), width=1)
    return im


def build_atlas():
    atlas = Image.new("RGBA", (256, 256), (0, 0, 0, 0))
    atlas.paste(bark_crop(SRC / "bark_brown_02" / "bark_brown_02_diff_2k.jpg").convert("RGBA"), (0, 0))
    atlas.paste(bark_crop(SRC / "pine_bark" / "pine_bark_diff_2k.jpg", (400, 700, 1200, 1500)).convert("RGBA"), (128, 0))
    atlas.paste(make_leaf_card(5761), (0, 128))
    atlas.paste(make_needle_card(5762), (128, 128))
    atlas.paste(make_leaf_card(5763, dense=True).resize((128, 64), Image.LANCZOS), (128, 192))
    return atlas


def quantize_regions(atlas):
    """Palette: Index 0 = transparent. Je Region eigener Bereich."""
    pal = [(0, 0, 0, 0)]
    idx_canvas = Image.new("P", (256, 256), 0)
    ranges = {}
    for name, (x, y, w, h) in REG.items():
        crop = atlas.crop((x, y, x + w, y + h)).convert("RGB")
        budget = PAL_BUDGET[name]
        q = crop.quantize(colors=budget, method=Image.MEDIANCUT)
        qp = (q.getpalette() or [])[: budget * 3]
        qp = qp + [0] * (budget * 3 - len(qp))
        start = len(pal)
        for i in range(budget):
            r, g, b = qp[i * 3:i * 3 + 3]
            pal.append((r, g, b, 255))
        ranges[name] = (start, budget)
        # Indizes einsetzen; Alpha aus Original uebernehmen (0 -> TRANSPARENT)
        alpha = atlas.crop((x, y, x + w, y + h)).split()[3]
        px_q = q.load()
        px_a = alpha.load()
        px_c = idx_canvas.load()
        for yy in range(h):
            for xx in range(w):
                px_c[x + xx, y + yy] = TRANSPARENT if px_a[xx, yy] < 96 else start + px_q[xx, yy]
    flat = []
    for _ in range(256):
        flat += [0, 0, 0]
    for i, (r, g, b, a) in enumerate(pal[:256]):
        flat[i * 3:i * 3 + 3] = [r, g, b]
    return pal, idx_canvas, flat, ranges


# ---------------- Geometrie ----------------
class Mesh:
    def __init__(self, name):
        self.name = name
        self.v = []          # (x,y,z) Meter
        self.t = []          # (a,b,c, kind) kind: 'oakbark'|'pinebark'|'leaf'|'needle'|'dense'
        self.tcol = []       # (r,g,b) je Dreieck (Tint)
        self.tuv = []        # je Quad 4 UV-Ecken (Reihenfolge wie card/tube)

    def vert(self, p):
        self.v.append(p)
        return len(self.v) - 1

    def tri(self, a, b, c, kind, col):
        self.t.append((a, b, c, kind))
        self.tcol.append(col)

    def quad(self, a, b, c, d, kind, col):
        self.tri(a, b, c, kind, col)
        self.tri(a, c, d, kind, col)


def basis(d):
    up = (0.0, 0.0, 1.0) if abs(d[2]) < 0.9 else (1.0, 0.0, 0.0)
    u = norm(cross(d, up))
    v = cross(d, u)
    return u, v


def norm(v):
    l = math.sqrt(sum(x * x for x in v)) or 1.0
    return tuple(x / l for x in v)


def cross(a, b):
    return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])


def addv(a, b, s=1.0):
    return tuple(a[i] + b[i] * s for i in range(3))


def tube(mesh, p0, p1, r0, r1, sides, kind, col, u_repeat=1.0, v0=0.0, v1=1.0):
    """Konisches Segment; UV 0..1 je Region (Umlauf mit Naht-Doppelvertex)."""
    d = norm((p1[0] - p0[0], p1[1] - p0[1], p1[2] - p0[2]))
    u, v = basis(d)
    rings = []
    for c, r in ((p0, r0), (p1, r1)):
        ring = []
        for k in range(sides + 1):  # +1: Nahtvertex mit u=1
            a = 2 * math.pi * k / sides
            p = tuple(c[i] + (u[i] * math.cos(a) + v[i] * math.sin(a)) * r for i in range(3))
            ring.append((mesh.vert(p), k / sides))
        rings.append(ring)
    for k in range(sides):
        k2 = k + 1
        a = mesh.vert(mesh.v[rings[0][k][0]])
        b = mesh.vert(mesh.v[rings[0][k2][0]])
        cc = mesh.vert(mesh.v[rings[1][k2][0]])
        dd = mesh.vert(mesh.v[rings[1][k][0]])
        mesh.tuv.append(((rings[0][k][1], v0), (rings[0][k2][1], v0),
                         (rings[1][k2][1], v1), (rings[1][k][1], v1)))
        mesh.quad(a, b, cc, dd, kind, col)
    return rings


def branch(mesh, pts, radii, sides, kind, col, u_repeat=1.0):
    """Polylinie als Tube; Quads mit UV-Liste parallel zu mesh.t."""
    for i in range(len(pts) - 1):
        tube(mesh, pts[i], pts[i + 1], radii[i], radii[i + 1], sides, kind, col,
             u_repeat, i * 0.5, (i + 1) * 0.5)


def card(mesh, center, size, normal_dir, kind, col, rng, aspect=1.0):
    n = norm(normal_dir)
    u, v = basis(n)
    rot = rng.uniform(0, math.pi)
    cu, cv = math.cos(rot), math.sin(rot)
    ax = addv(u, v, 0.0)
    ax = tuple(u[i] * cu + v[i] * cv for i in range(3))
    ay = cross(n, ax)
    hx, hy = size * 0.5, size * 0.5 * aspect
    corners = []
    for sx, sy in ((-1, -1), (1, -1), (1, 1), (-1, 1)):
        p = tuple(center[i] + ax[i] * sx * hx + ay[i] * sy * hy for i in range(3))
        corners.append(mesh.vert(p))
    mesh.tuv.append(((0, 0), (1, 0), (1, 1), (0, 1)))
    mesh.quad(corners[0], corners[1], corners[2], corners[3], kind, col)


def shade_col(col, f):
    return tuple(max(0, min(255, int(c * f))) for c in col)


def build_deciduous(name, seed, trunk_h, trunk_r, crown_c, crown_r, n_branch,
                    n_cards, detail, bark_kind="oakbark", bark_tint=(215, 200, 180)):
    rng = random.Random(seed)
    m = Mesh(name)
    sides = 8 if detail else 6
    # Stamm mit Wurzelansatz: Ringe (z, radius)
    rings_pts = [(0.0, trunk_r * 1.7), (0.18, trunk_r * 1.35), (0.75, trunk_r),
                 (trunk_h * 0.55, trunk_r * 0.72), (trunk_h, trunk_r * 0.5)]
    if not detail:
        rings_pts = [(0.0, trunk_r * 1.6), (0.7, trunk_r), (trunk_h, trunk_r * 0.5)]
    top = (0.0, 0.0, trunk_h)
    for i in range(len(rings_pts) - 1):
        z0, r0 = rings_pts[i]
        z1, r1 = rings_pts[i + 1]
        col = shade_col(bark_tint, 0.9 + 0.08 * rng.random())
        tube(m, (0, 0, z0), (0, 0, z1), r0, r1, sides, bark_kind, col, 1.0,
             i / max(1, len(rings_pts) - 1), (i + 1) / max(1, len(rings_pts) - 1))
    ends = []
    for b in range(n_branch):
        az = 2 * math.pi * b / n_branch + rng.uniform(-0.3, 0.3)
        el = rng.uniform(0.55, 1.0)  # Neigung ueber Horizontale
        start = (0.0, 0.0, trunk_h * rng.uniform(0.85, 1.0))
        mid = (math.cos(az) * crown_r[0] * 0.45, math.sin(az) * crown_r[1] * 0.45,
               start[2] + math.tan(el) * crown_r[0] * 0.3)
        end = (math.cos(az) * crown_r[0] * rng.uniform(0.75, 1.0),
               math.sin(az) * crown_r[1] * rng.uniform(0.75, 1.0),
               crown_c[2] + rng.uniform(-crown_r[2] * 0.35, crown_r[2] * 0.5))
        r0 = trunk_r * rng.uniform(0.42, 0.55)
        col = shade_col(bark_tint, rng.uniform(0.62, 0.8))
        branch(m, [start, mid, end], [r0, r0 * 0.55, r0 * 0.3], 5 if detail else 4,
               bark_kind, col, 1.0)
        ends.append(end)
        if detail and b % 2 == 0:  # feiner Zweig
            e2 = (end[0] + rng.uniform(-0.5, 0.5), end[1] + rng.uniform(-0.5, 0.5),
                  end[2] + rng.uniform(0.2, 0.6))
            branch(m, [mid, e2], [r0 * 0.4, r0 * 0.15], 4, bark_kind,
                   shade_col(col, 0.8), 1.0)
            ends.append(e2)
    # Kronen-Karten: Punkte in Ellipsoid-Schaale um Enden + Zentrum
    kind = "leaf" if detail else "dense"
    centres = ends + [crown_c]
    for i in range(n_cards):
        c = rng.choice(centres)
        while True:
            p = tuple(c[k] + rng.uniform(-1, 1) * crown_r[k] * 0.55 for k in range(3))
            q = sum(((p[k] - crown_c[k]) / (crown_r[k] * 1.05)) ** 2 for k in range(3))
            if q < 1.15:
                break
        depth = sum(((p[k] - crown_c[k]) / crown_r[k]) ** 2 for k in range(3))
        f = 0.62 + 0.5 * min(1.0, depth)  # aussen hell, innen dunkel
        col = shade_col((235, 245, 220), f)
        nd = tuple(p[k] - crown_c[k] + rng.uniform(-0.4, 0.4) for k in range(3))
        card(m, p, rng.uniform(1.0, 1.5) if detail else rng.uniform(1.3, 1.8),
             nd, kind, col, rng)
    return m


def build_conifer(name, seed, trunk_h, crown_base, crown_top, rmax, detail,
                  umbrella=False):
    rng = random.Random(seed)
    m = Mesh(name)
    sides = 8 if detail else 6
    rbase = 0.30 if umbrella else 0.24
    tube(m, (0, 0, 0.0), (0, 0, crown_base), rbase * 1.6, rbase, sides,
         "pinebark", (205, 185, 165), 1.0, 0.0, 0.45)
    tube(m, (0, 0, crown_base), (0, 0, crown_top), rbase, 0.035, 6,
         "pinebark", (190, 170, 150), 1.0, 0.45, 1.0)
    nring = 11 if detail else 8
    per = 10 if detail else 9  # 576-TOR Karten je Ring (p99)
    kind = "needle" if detail else "dense"
    for ri in range(nring):
        f = ri / max(1, nring - 1)
        z = crown_base + (crown_top - crown_base) * f
        if umbrella:
            r = rmax * (0.55 + 0.45 * math.sin(min(1.0, f * 1.6) * math.pi * 0.5)) * (1.0 - f * 0.55)
        else:
            r = rmax * (1.0 - f) ** 0.8 + 0.18
        droop = 0.55 if umbrella else 0.8
        for k in range(per):
            az = 2 * math.pi * k / per + ri * 0.37 + rng.uniform(-0.12, 0.12)
            dirv = (math.cos(az), math.sin(az), -droop * rng.uniform(0.7, 1.1))
            cen = tuple((math.cos(az) * r * 0.62, math.sin(az) * r * 0.62,
                         z - droop * r * 0.35 + rng.uniform(-0.08, 0.08))) if False else \
                (math.cos(az) * r * 0.62, math.sin(az) * r * 0.62, z - droop * r * 0.35)
            cdef = shade_col((225, 240, 210), rng.uniform(0.55, 1.05) * (1.0 - f * 0.25))
            card(m, cen, r * rng.uniform(1.15, 1.45) if detail else r * 1.5,
                 (dirv[0] * 0.4, dirv[1] * 0.4, 1.0), kind, cdef, rng,
                 aspect=0.62 if detail else 0.85)
            if detail and ri % 3 == 0:  # kurzer Aststummel je 3. Karte
                end = (math.cos(az) * r * 0.45, math.sin(az) * r * 0.45, z - 0.05)
                branch(m, [(0, 0, z), end], [0.05, 0.02], 4, "pinebark",
                       (150, 135, 115), 0.6)
    # Spitze: aufrechte Karten
    for k in range(4 if detail else 3):
        az = rng.uniform(0, 2 * math.pi)
        card(m, (math.cos(az) * 0.16, math.sin(az) * 0.16, crown_top + 0.10),
             0.5, (math.cos(az) * 0.7, math.sin(az) * 0.7, 0.7), kind,
             (235, 245, 220), rng, aspect=1.3)
    return m


def build_bush(name, seed, detail):
    rng = random.Random(seed)
    m = Mesh(name)
    kind = "leaf" if detail else "dense"
    for b in range(7 if detail else 5):
        az = 2 * math.pi * b / 7 + rng.uniform(-0.3, 0.3)
        end = (math.cos(az) * rng.uniform(0.2, 0.42), math.sin(az) * rng.uniform(0.2, 0.42),
               rng.uniform(0.3, 0.62))
        branch(m, [(0, 0, 0.02), end], [0.055, 0.02], 5 if detail else 4,
               "oakbark", (165, 150, 130), 0.5)
    n = 75 if detail else 40  # 576-TOR
    for _ in range(n):
        az = rng.uniform(0, 2 * math.pi)
        rr = rng.uniform(0.15, 0.6)
        p = (math.cos(az) * rr, math.sin(az) * rr, rng.uniform(0.25, 0.85) - rr * 0.35)
        f = 0.6 + 0.55 * (p[2] / 0.85)
        card(m, p, rng.uniform(0.62, 0.95) if detail else rng.uniform(0.85, 1.2),
             (p[0], p[1], 0.8), kind, shade_col((232, 242, 218), f), rng)
    return m


MESH_SPECS = [
    # id, name, kind-key fuer LOD-Dispatch
    (181, "TREE576_A", "decidA"),
    (182, "TREE576_B", "decidB"),
    (183, "TREE576_C", "decidC"),
    (184, "TREE576_A_MID", "decidA"),
    (185, "TREE576_B_MID", "decidB"),
    (186, "TREE576_C_MID", "decidC"),
    (187, "NADEL576_A", "coneA"),
    (188, "NADEL576_B", "coneB"),
    (189, "NADEL576_A_MID", "coneA"),
    (190, "NADEL576_B_MID", "coneB"),
    (191, "BUSCH576", "bush"),
    (192, "BUSCH576_MID", "bush"),
]
TEX_TREE576_ID = 29  # wird in beiden TEX-Zweigen (FIG550 an/aus) auf 29 fixiert


def build_meshes():
    out = {}
    out[181] = build_deciduous("A", 101, 2.7, 0.20, (0, 0, 3.9), (2.0, 2.0, 1.5), 7, 135, True)  # 576-TOR Karten (p99)
    out[182] = build_deciduous("B", 202, 3.3, 0.14, (0, 0, 4.3), (1.35, 1.35, 1.5), 6, 120, True,
                               bark_tint=(242, 238, 225))
    out[183] = build_deciduous("C", 303, 3.0, 0.18, (0, 0, 4.4), (1.8, 1.8, 1.7), 8, 135, True)
    out[184] = build_deciduous("A", 104, 2.7, 0.20, (0, 0, 3.9), (2.0, 2.0, 1.5), 6, 60, False)  # 576-TOR3 Mittel-Karten
    out[185] = build_deciduous("B", 205, 3.3, 0.14, (0, 0, 4.3), (1.35, 1.35, 1.5), 5, 55, False,
                               bark_tint=(242, 238, 225))
    out[186] = build_deciduous("C", 306, 3.0, 0.18, (0, 0, 4.4), (1.8, 1.8, 1.7), 7, 60, False)
    out[187] = build_conifer("NA", 401, 5.6, 1.1, 5.3, 1.75, True)
    out[188] = build_conifer("NB", 402, 5.2, 2.6, 5.0, 2.0, True, umbrella=True)
    out[189] = build_conifer("NA", 404, 5.6, 1.1, 5.3, 1.75, False)
    out[190] = build_conifer("NB", 405, 5.2, 2.6, 5.0, 2.0, False, umbrella=True)
    out[191] = build_bush("BU", 501, True)
    out[192] = build_bush("BU", 502, False)
    return out


def face_normal(m, tri):
    a, b, c = (m.v[tri[0]], m.v[tri[1]], m.v[tri[2]])
    n = cross((b[0] - a[0], b[1] - a[1], b[2] - a[2]), (c[0] - a[0], c[1] - a[1], c[2] - a[2]))
    return norm(n)


def uv_for(kind, quad_uv, ranges):
    """quad_uv: ((u0,v0),(u1,v0),(u1,v1),(u0,v1)) in 0..1 (v kommt aus tube/card)."""
    x0, y0, w, h = REG[kind]
    inset = 1.5
    out = []
    for (u, v) in quad_uv:
        px = x0 + inset + u * (w - 2 * inset)
        py = y0 + inset + v * (h - 2 * inset)
        out.append((px, py))
    return out


def mesh_bounds(m):
    zs = [p[2] for p in m.v]
    r = 0.0
    hz = (max(zs) + min(zs)) * 0.5
    for p in m.v:
        d = math.sqrt(p[0] ** 2 + p[1] ** 2 + (p[2] - hz) ** 2)
        r = max(r, d)
    return r, (max(zs) - min(zs)) * 0.5, max(zs)


def fmt_tri(a, b, c, n, col):
    ni = [max(-127, min(127, int(round(x * 127)))) for x in n]
    return "    {%d, %d, %d, %d, %d, %d, %d, %d, %d},\n" % (
        a, b, c, ni[0], ni[1], ni[2], col[0], col[1], col[2])


def find_array_close(text, start_marker):
    i = text.find(start_marker)
    assert i >= 0, start_marker
    j = text.find("\n};", i)
    assert j > i, start_marker
    return j + 1  # Index des '}' - Einfuegepunkt davor (letzte Zeile + \n)


def count_array_entries(text, start_marker):
    i = text.find(start_marker)
    j = text.find("\n};", i)
    seg = text[i:j]
    return seg


def emit_header(meshes, pal_flat, idx_img, ranges):
    raw = HDR.read_bytes()
    has_bom = raw.startswith(b"\xef\xbb\xbf")
    text = raw.decode("cp1252")
    assert "MESH_TREE576_A" not in text, "576 bereits eingearbeitet"
    assert not has_bom
    # Basis-Zaehler = Eintraege in den Arrays (NICHT letzte Def-Zeile:
    # Defs-Reihenfolge != Array-Reihenfolge; Anhang steht am Array-Ende)
    import re as _re
    def _array_count(marker, pat):
        i0 = text.find(marker)
        assert i0 >= 0, marker
        i1 = text.find("\n};", i0)
        assert i1 > i0, marker
        return len(_re.findall(pat, text[i0:i1]))
    v_base = _array_count("g_ps2MeshVerts[]", r"\{\s*-?\d+,\s*-?\d+,\s*-?\d+\s*\}")
    t_base = _array_count("g_ps2MeshTris[]", r"\{\s*-?\d+,\s*-?\d+,\s*-?\d+,\s*-?\d+,\s*-?\d+,\s*-?\d+,\s*-?\d+,\s*-?\d+,\s*-?\d+\s*\}")
    di = text.find("g_ps2Meshes[MESH_COUNT]")
    dseg = text[di:text.find("\n};", di)]
    groups = _re.findall(r"\{[^}]*\}", dseg)[1:]
    assert len(groups) == 180, len(groups)  # Eintraege 1..180 (Gruppe 0 spannt { + Eintrag 0)
    # Vertices/Triangles anhaengen (vor schliessendem }; der Arrays)
    v_lines, t_lines, uv_shorts, tex_bytes = [], [], [], []
    def_lines, tri_off = [], []
    voff, toff = v_base, t_base
    stats = []
    for mid, name, _key in MESH_SPECS:
        m = meshes[mid]
        for p in m.v:
            v_lines.append("    {%d, %d, %d},\n" % (
                int(round(p[0] * 1000)), int(round(p[1] * 1000)), int(round(p[2] * 1000))))
        tri_off.append(toff - t_base)
        qi = 0
        for ti, tri in enumerate(m.t):
            quad_uv = m.tuv[qi]
            if ti % 2 == 0:
                a, b, c = tri[0], tri[1], tri[2]
                uvs = [quad_uv[0], quad_uv[1], quad_uv[2]]
            else:
                a, b, c = tri[0], tri[1], tri[2]
                uvs = [quad_uv[0], quad_uv[2], quad_uv[3]]
                qi += 1
            n = face_normal(m, tri)
            col = m.tcol[ti]
            t_lines.append(fmt_tri(a, b, c, n, col))
            for (u, v) in uvs:
                x0, y0, w, h = REG[tri[3]]
                px = int(round(x0 + 1.5 + u * (w - 3.0)))
                py = int(round(y0 + 1.5 + v * (h - 3.0)))
                uv_shorts += [px, py]
            tex_bytes.append(TEX_TREE576_ID)
        rad, halfz, _zmax = mesh_bounds(m)
        def_lines.append("    {%d, %d, %d, %d, %.4ff, %.4ff},\n" % (
            voff, len(m.v), toff, len(m.t), rad, halfz))
        stats.append((mid, name, len(m.v), len(m.t), rad, halfz))
        voff += len(m.v)
        toff += len(m.t)
    nl0 = "\r\n" if "\r\n" in text else "\n"

    def insert_append(text, marker, joined):
        joined = joined.replace("\n", nl0)
        pos = find_array_close(text, marker)
        before = text[:pos].rstrip()
        prefix = "" if before.endswith(",") else "," + nl0
        return text[:pos] + prefix + joined + text[pos:]

    # Einfuegen: Verts
    text = insert_append(text, "g_ps2MeshVerts[]", "".join(v_lines))
    text = insert_append(text, "g_ps2MeshTris[]", "".join(t_lines))
    text = insert_append(text, "g_ps2Meshes[MESH_COUNT]", "".join(def_lines))
    # Enum: IDs 181..192 + COUNT
    old_enum = "    MESH_COUNT = 181\r\n"
    if old_enum not in text:
        old_enum = "    MESH_COUNT = 181\n"
    assert old_enum in text
    nl = "\r\n" if "\r\n" in text else "\n"
    add_enum = "".join("    MESH_%s = %d, // 576 %s\n" % (name, mid, key)
                       for mid, name, key in MESH_SPECS)
    add_enum = add_enum.replace("\n", nl)
    text = text.replace(old_enum, add_enum + "    MESH_COUNT = 193," + nl, 1)
    # Neue Arrays vor finalem #endif
    pal_rgba = []
    for i in range(256):
        r, g, b = pal_flat[i * 3:i * 3 + 3] if i * 3 + 2 < len(pal_flat) else (0, 0, 0)
        a = 0 if i == 0 else 255
        pal_rgba += [r, g, b, a]
    pal_txt = ",".join(str(x) for x in pal_rgba)
    idx_bytes = idx_img.tobytes()
    def wrap_bytes(vals, per=32):
        lines = []
        for i in range(0, len(vals), per):
            lines.append(",".join(str(x) for x in vals[i:i + per]) + ",")
        return "\n".join(lines)
    tex_txt = wrap_bytes(tex_bytes)
    uv_txt = wrap_bytes(uv_shorts)
    trioff_txt = ",".join(str(x) for x in tri_off) + "," + str(len(tex_bytes))
    block = (
        "// 576: Baum-Texturen/UVs (gen_baeume576.py). Atlas 256x256 PSMT8:\r\n"
        "// oakbark(0,0) pinebark(128,0) leaf+Alpha(0,128) needle(128,128,128x64) dense(128,192,128x64).\r\n"
        "static const unsigned char g_baum576Pal[1024] = {%s};\r\n" % pal_txt
        + "static const unsigned char g_baum576Idx[65536] = {\n%s};\n" % wrap_bytes(list(idx_bytes))
        + "// je Dreieck der 576-Meshes in Reihenfolge 181..192: TEX_TREE576 oder 255 (untexturiert)\n"
        + "static const unsigned char g_tree576Tex[%d] = {\n%s};\n" % (len(tex_bytes), tex_txt)
        + "// je Dreieck 6 UV-Shorts (Atlas-Pixel 0..256, Basis 256 wie 566)\n"
        + "static const short g_tree576Uv[%d] = {\n%s};\n" % (len(uv_shorts), uv_txt)
        + "// Tri-Start je Mesh 181..192 (+Sentinel)\n"
        + "static const int g_tree576TriOff[13] = {%s};\n" % trioff_txt
    ).replace("\r\n", "\n").replace("\n", nl)
    endif = text.rfind("#endif")
    assert endif > 0
    text = text[:endif] + block + text[endif:]
    HDR.write_bytes(text.encode("cp1252"))
    return stats, voff - v_base, toff - t_base


def preview(meshes, atlas_rgba):
    PREV.mkdir(parents=True, exist_ok=True)
    atlas_rgba.convert("RGB").save(PREV / "atlas576.png")
    for mid, name, _k in MESH_SPECS:
        m = meshes[mid]
        S = 900
        im = Image.new("RGB", (S, S), (24, 24, 28))
        dr = ImageDraw.Draw(im)
        zs = [p[2] for p in m.v]
        zmax = max(zs) or 1.0
        xmax = max(abs(p[0]) for p in m.v) or 1.0
        scale = (S * 0.44) / max(zmax, xmax * 2.0)
        cx, base = S // 2, S * 0.92
        # einfache Painter-Sortierung
        tris = []
        for ti, tri in enumerate(m.t):
            pts = [(cx + m.v[tri[0]][0] * scale, base - m.v[tri[0]][2] * scale),
                   (cx + m.v[tri[1]][0] * scale, base - m.v[tri[1]][2] * scale),
                   (cx + m.v[tri[2]][0] * scale, base - m.v[tri[2]][2] * scale)]
            depth = sum(m.v[i][1] for i in tri[:3]) / 3
            tris.append((depth, pts, m.tcol[ti]))
        for _d, pts, col in sorted(tris, key=lambda x: x[0]):
            dr.polygon(pts, fill=col, outline=(10, 10, 10))
        im.save(PREV / ("mesh_%s.png" % name))


def main():
    atlas = build_atlas()
    pal, idx_img, pal_flat, ranges = quantize_regions(atlas)
    print("palette entries used:", len(pal), "ranges:", ranges)
    meshes = build_meshes()
    for mid, name, _k in MESH_SPECS:
        m = meshes[mid]
        rad, halfz, zmax = mesh_bounds(m)
        print("%3d %-14s verts=%4d tris=%4d radius=%.2f halfZ=%.2f zmax=%.2f" %
              (mid, name, len(m.v), len(m.t), rad, halfz, zmax))
        assert len(m.tuv) * 2 == len(m.t), (name, len(m.tuv), len(m.t))
    preview(meshes, atlas)
    print("preview:", PREV)
    if CHECK:
        print("CHECK ok (Header unveraendert)")
        return 0
    stats, nv, nt = emit_header(meshes, pal_flat, idx_img, ranges)
    print("appended verts=%d tris=%d" % (nv, nt))
    print("header written:", HDR)
    return 0


if __name__ == "__main__":
    sys.exit(main())
