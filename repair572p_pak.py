# -*- coding: utf-8 -*-
"""572p-Repair-Post-Pass auf WORLD572P.PAK (nach dem Generator-Lauf).

Einzelne pat49/50/51-Records ragen mit einer Ecke ueber ihr EIGENES Grundriss-
Polygon hinaus (sichtbare fliegende Dachspitzen). Zwei Stufen, sequentiell
mit Live-Deckungsschutz (Validator-(b)-Raster je geschnittenem Home):

Stufe 1 (globaler Schutz): alle Kandidaten mit Schwerpunkt daheim und
Ecke >0.35m draussen werden entlang u (ax0) auf <=0.35m gekappt; die Grenze
darf keinen Rasterpunkt mit Deckungszahl 1 (Live-Zaehhlung) verlieren.
Stufe 2 (echt): nur Strips mit >=3 Ecken im Eigen-Home (geometrische
Zugehoerigkeit), die Stufe 1 als Allein-Decker stehen liess, werden mit
Eigen-Raster-Schutz gekappt; bleiben sie Allein-Decker, sind sie dokumentierte
Generator-Reste (konkave Ecke: Rechteck-Quad kann nicht ohne Ueberhang decken).

Moved-Duplikate (Ecken geschlossen im Fremd-Home) und Grenzfaelle (2 Ecken
eigen / 2 fremd an Duplikat-Grundrissen) bleiben unangetastet; Validator (a)
global bleibt das harte Tor (0 Ecken >0,5m ausserhalb ALLER Homes).
Keine Loeschungen. Ergebnis-SHA wird geloggt (fuer BERICHT_572p.md).
"""
import pathlib, pickle, struct, sys
import numpy as np
import shapely as S
from shapely.strtree import STRtree

sys.path.insert(0, str(pathlib.Path(__file__).parent))
from validate572p import parse_pak

GEN = pathlib.Path(r"G:\Arnold\VS-Code\Asylheim-PS2\arbeit\572p\gen")
SRC = GEN / "WORLD572P.PAK"
FEAT = GEN / "features572p.bin"
TOL = 0.35

d = parse_pak(str(SRC))
cen, pat, ax0, ax1, hx, hy = d["cen"], d["pattern"], d["ax0"], d["ax1"], d["hx"], d["hy"]
data = SRC.read_bytes()
magic, ver, C, R, _, _, total = struct.unpack_from("<4s6I", data, 0)
secs_raw = []
for si in range(C * R):
    o, ln = struct.unpack_from("<II", data, 28 + 8 * si)
    if ln < 4:
        secs_raw.append(None); continue
    n = (ln - 4) // 68
    secs_raw.append([bytearray(data[o + 4 + 68 * k: o + 4 + 68 * (k + 1)]) for k in range(n)])
flat = [r for s in secs_raw if s for r in s]
assert len(flat) == len(pat)
glow = np.array([r[65] for r in flat], dtype=int)
w_cen = cen.copy()
w_hx = hx.copy()

with open(FEAT, "rb") as fh:
    _r, homes_all, _t = pickle.load(fh)
homes = [h for h in homes_all if h.geom_type == "Polygon" and h.area >= 1.0]
htree = STRtree(homes)

sidx49 = np.nonzero(pat == 49)[0]
strip_polys49 = []
for i in sidx49:
    pts = [(cen[i][0] + su * ax0[i][0] * hx[i] + sv * ax1[i][0] * hy[i],
            cen[i][1] + su * ax0[i][1] * hx[i] + sv * ax1[i][1] * hy[i]) for su, sv in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
    try:
        pg = S.Polygon(pts)
        if not pg.is_valid or pg.area <= 0:
            pg = S.Polygon(pts).buffer(0.02)
    except Exception:
        pg = S.Point(cen[i][0], cen[i][1]).buffer(0.05)
    strip_polys49.append(pg)
stree49 = STRtree(strip_polys49)
poly49_by_idx = {int(sidx49[k]): strip_polys49[k] for k in range(len(sidx49))}


def eigen_home(cc):
    c = S.Point(cc[0], cc[1])
    best = None
    for ci in htree.query(c.buffer(0.35), predicate="intersects"):
        ci = int(ci)
        if homes[ci].distance(c) <= 0.35 and (best is None or homes[ci].area < homes[best].area):
            best = ci
    return best


def ecken(i, cc, u):
    return [S.Point(cc[0] + ax0[i][0] * u + ax1[i][0] * sv * hy[i],
                    cc[1] + ax0[i][1] * u + ax1[i][1] * sv * hy[i]) for sv in (1, -1)]


def max_dist(i, home, cc, u):
    return max(home.distance(p) for p in ecken(i, cc, u))


raster_cache = {}
def raster(home_id):
    if home_id in raster_cache:
        return raster_cache[home_id]
    home = homes[home_id]
    hin = home.buffer(-0.35)
    if hin.is_empty:
        raster_cache[home_id] = (np.array([]), np.array([]))
        return raster_cache[home_id]
    minx, miny, maxx, maxy = home.bounds
    xs = np.arange(minx + 0.25, maxx, 0.5); ys = np.arange(miny + 0.25, maxy, 0.5)
    if not len(xs) or not len(ys):
        raster_cache[home_id] = (np.array([]), np.array([]))
        return raster_cache[home_id]
    gx, gy = np.meshgrid(xs, ys)
    px0 = gx.ravel(); py0 = gy.ravel()
    inside = S.contains_xy(hin, px0, py0)
    raster_cache[home_id] = (px0[inside], py0[inside])
    return raster_cache[home_id]


def deckzahl(home_id):
    home = homes[home_id]
    px, py = raster(home_id)
    dz_ = np.zeros(len(px), dtype=int)
    if not len(px):
        return dz_
    for j in [sidx49[int(ci)] for ci in stree49.query(home, predicate="intersects")]:
        dx = px - w_cen[j][0]; dy = py - w_cen[j][1]
        u = dx * ax0[j][0] + dy * ax0[j][1]
        v = dx * ax1[j][0] + dy * ax1[j][1]
        dz_ += ((np.abs(u) <= w_hx[j] + 0.02) & (np.abs(v) <= hy[j] + 0.02)).astype(int)
    return dz_


def kappe(i, own, ecken_min_bed, schutz_homes):
    """Bisektions-Kappung mit Schutz ueber schutz_homes (Raster-Allein-Punkte).
    Rueckgabe 'gekappt' | 'rest' | 'moved'."""
    home = homes[own]
    cc = w_cen[i].copy()
    hh = float(w_hx[i])
    ds = [home.distance(p) for p in ecken(i, cc, -hh) + ecken(i, cc, hh)]
    if ecken_min_bed == "echt":
        if sum(1 for dd in ds if dd <= TOL) < 3:
            return "moved"
    else:
        if min(ds) > TOL:
            return "moved"
    u0, u1 = -hh, hh
    if max_dist(i, home, cc, u0) > TOL:
        lo, hi_ = u0, hh
        for _ in range(40):
            mid = (lo + hi_) / 2
            if max_dist(i, home, cc, mid) <= TOL: hi_ = mid
            else: lo = mid
        u0 = hi_
    if max_dist(i, home, cc, u1) > TOL:
        lo, hi_ = -hh, u1
        for _ in range(40):
            mid = (lo + hi_) / 2
            if max_dist(i, home, cc, mid) <= TOL: lo = mid
            else: hi_ = mid
        u1 = lo
    if pat[i] == 49:
        for dh in schutz_homes:
            px, py = raster(dh)
            if not len(px):
                continue
            dz_ = deckzahl(dh)
            allein = dz_ == 1
            if not allein.any():
                continue
            dx = px - cc[0]; dy = py - cc[1]
            u = dx * ax0[i][0] + dy * ax0[i][1]
            v = dx * ax1[i][0] + dy * ax1[i][1]
            dieser = allein & (np.abs(u) <= hh + 0.02) & (np.abs(v) <= hy[i] + 0.02)
            if dieser.any():
                uu = u[dieser]
                u0 = min(u0, float(uu.min()))
                u1 = max(u1, float(uu.max()))
    if u1 - u0 < 0.5:
        return "rest"
    if max(max_dist(i, home, cc, u0), max_dist(i, home, cc, u1)) > 0.5:
        return "rest"
    du = (u0 + u1) / 2.0
    ncen = np.array([cc[0] + ax0[i][0] * du, cc[1] + ax0[i][1] * du, cc[2]])
    nhx = (u1 - u0) / 2.0
    w_cen[i] = ncen
    w_hx[i] = nhx
    rec = flat[i]
    struct.pack_into("<f", rec, 1, float(ncen[0]))
    struct.pack_into("<f", rec, 5, float(ncen[1]))
    struct.pack_into("<f", rec, 49, float(nhx))
    if pat[i] == 50 and hx[i] > 1e-9:
        apexU = ((int(glow[i]) - 128) * hx[i] / 127.0) - du
        g = 128 + int(round(127.0 * apexU / nhx)) if nhx > 1e-9 else 128
        rec[65] = max(1, min(255, g))
    return "gekappt"


# Kandidaten Stufe 1 (globaler Schutz) + Stufe 2 (echt, >=3 Ecken eigen)
cand1 = []
cand2 = []
for i in range(len(pat)):
    if pat[i] not in (49, 50, 51):
        continue
    own = eigen_home(cen[i])
    if own is None:
        continue
    home = homes[own]
    ds = [home.distance(p) for p in ecken(i, cen[i], -hx[i]) + ecken(i, cen[i], hx[i])]
    if max(ds) <= TOL:
        continue
    cand1.append((i, own))
    if sum(1 for dd in ds if dd <= TOL) >= 3:
        cand2.append((i, own))
print("Stufe1-Kandidaten:", len(cand1), "Stufe2-Kandidaten:", len(cand2), flush=True)

stats = {"gekappt": 0, "rest": 0, "moved": 0}
rest_list = []
for (i, own) in cand1:
    if pat[i] == 49:
        pg = poly49_by_idx[int(i)]
        schutz = [int(ci) for ci in htree.query(pg, predicate="intersects")]
    else:
        schutz = [own]
    r = kappe(i, own, "dmin", schutz)
    stats[r if r in stats else "rest"] += 1
    if r == "rest":
        rest_list.append((int(i), own))
for (i, own) in cand2:
    # nur noch offene (in Stufe 1 als rest stehengebliebene) erneut versuchen
    if (i, own) not in rest_list:
        continue
    if pat[i] == 49:
        pg = poly49_by_idx[int(i)]
        schutz = [int(ci) for ci in htree.query(pg, predicate="intersects")]
    else:
        schutz = [own]
    r = kappe(i, own, "echt", schutz)
    stats[r if r in stats else "rest"] += 1
print(f"REPAIR: gekappt={stats['gekappt']} rest={stats['rest']} moved_uebersprungen={stats['moved']}")
print("Rest-Strips Stufe2:", [(i, own) for (i, own) in rest_list][:20])

out = bytearray(data[:28 + 8 * C * R])
for si, s in enumerate(secs_raw):
    if s is None:
        struct.pack_into("<II", out, 28 + 8 * si, 0, 0)
        continue
    body = b"".join(bytes(r) for r in s)
    sec = struct.pack("<I", len(s)) + body
    struct.pack_into("<II", out, 28 + 8 * si, len(out), len(sec))
    out += sec
struct.pack_into("<I", out, 24, len(out))
SRC.write_bytes(bytes(out))
import hashlib
print("geschrieben", SRC, len(out), "sha256", hashlib.sha256(bytes(out)).hexdigest())
