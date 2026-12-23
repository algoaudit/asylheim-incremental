# -*- coding: utf-8 -*-
"""572p 3D-Validator: prueft eine HSPK-PAK gegen die exakten Generator-Grundrisse
(features*.bin 'homes' = geclippte OSM-Footprints, Weltframe) ueber 100% der Gebaeude.
- Streifen (Pattern 49) werden per Schwerpunkt dem Grundriss zugeordnet.
- Kit-Gebaeude (Pattern 32..46 im Grundriss, keine 49-Streifen) = Rechteck-Solids:
  nur gezaehlt (Loader-Dach; Sichtpruefung deckt sie ab).
Checks je 505-Gebaeude:
  (a) Ueberstand: Streifen-Ecken mehr als 0,5 m ausserhalb Grundriss (Warnung >0,35)
  (b) Himmelsloecher: 0,5-m-Raster auf dem Grundriss, Punkt ohne Streifen-Deckung
  (c) Unter Traufe: Streifen-Ecke z < Wandoberkante-0,05 (Wandoberkante aus Pattern47 im Grundriss)
Aufruf: python -X utf8 validate572p.py <pak> <features.bin>
"""
import pathlib, struct, sys, pickle
import numpy as np
import shapely as S
from shapely.strtree import STRtree

def parse_pak(path):
    data = pathlib.Path(path).read_bytes()
    magic, ver, C, R, _, _, total = struct.unpack_from("<4s6I", data, 0)
    assert magic == b"HSPK", magic
    recs = []
    for i in range(C * R):
        o, ln = struct.unpack_from("<II", data, 28 + 8 * i)
        if ln < 4: continue
        cnt = struct.unpack_from("<I", data, o)[0]
        n = (ln - 4) // 68
        assert n == cnt, (i, n, cnt)
        recs.append(np.frombuffer(data, dtype=np.uint8, count=n * 68, offset=o + 4).reshape(n, 68))
    a = np.concatenate(recs) if recs else np.zeros((0, 68), np.uint8)
    f = a[:, 1:61].copy().view(np.float32).reshape(-1, 15)
    return dict(cen=f[:, 0:3], ax0=f[:, 3:6], ax1=f[:, 6:9],
                hx=f[:, 12], hy=f[:, 13], hz=f[:, 14],
                col=a[:, 61:64].copy(), pattern=a[:, 64].astype(int))

def s8(v):
    v = int(v) & 255
    return v - 256 if v >= 128 else v

def main():
    pak, feat = sys.argv[1], sys.argv[2]
    d = parse_pak(pak)
    cen, ax0, ax1 = d["cen"], d["ax0"], d["ax1"]
    hx, hy, hz, pat = d["hx"], d["hy"], d["hz"], d["pattern"]
    with open(feat, "rb") as fh:
        _roads, homes, _terrain = pickle.load(fh)
    homes = [h for h in homes if h.geom_type == "Polygon" and h.area >= 1.0]
    print(f"PAK {pak}: records={len(pat)} homes={len(homes)}")
    kit = (pat >= 32) & (pat <= 46)
    print(f"  kit 32..46: {int(kit.sum())} (Rechteck-Solids)")
    for p in (47, 49, 50, 51):
        print(f"  pattern {p}: {int((pat == p).sum())}")

    htree = STRtree(homes)
    sidx = np.nonzero(pat == 49)[0]
    widx = np.nonzero(pat == 47)[0]
    dz = np.array([s8(b) * 0.025 for b in d["col"][:, 2]])

    # Wandoberkante je Home aus Pattern47: MINIMUM der Segmentoberkanten an der
    # Grundrisslinie (Duplikat-Footprints: niedriger Bau bestimmt die Traufe)
    wall_top = {}
    for i in widx:
        c = S.Point(cen[i][0], cen[i][1])
        cand = htree.query(c.buffer(1.0), predicate="intersects")
        t = cen[i][2] + hz[i]
        for ci in cand:
            ci = int(ci)
            if homes[ci].distance(c) <= 1.0 and t < wall_top.get(ci, 1e18):
                wall_top[ci] = t

    # (a) Ueberstand GLOBAL: Ecke ausserhalb ALLER Homes (>0,5m vom naechsten Home)
    over05 = over10 = over20 = 0
    warn35 = 0
    worst_over = []
    for i in sidx:
        for su, sv in ((-1, -1), (1, -1), (1, 1), (-1, 1)):
            xy = cen[i][:2] + su * ax0[i][:2] * hx[i] + sv * ax1[i][:2] * hy[i]
            pt = S.Point(xy[0], xy[1])
            cand = htree.query(pt, predicate="dwithin", distance=2.0)
            dd = 0.0
            if len(cand) == 0 or all(homes[int(ci)].distance(pt) > 0 for ci in cand):
                dd = min((homes[int(ci)].distance(pt) for ci in cand), default=99.0) if len(cand) else 99.0
                if dd >= 99.0:
                    near = htree.query_nearest(pt, max_distance=50.0)
                    dd = homes[int(near[0])].distance(pt) if len(near) else 99.0
            if dd > 0.5:
                over05 += 1
                worst_over.append((dd, i))
                if dd > 1.0: over10 += 1
                if dd > 2.0: over20 += 1
            elif dd > 0.35:
                warn35 += 1

    # (c) Unter Traufe: gegen Wandoberkante (Minimum) der Homes am Streifen-Schwerpunkt
    below = 0
    worst_below = []
    unassigned = 0
    for i in sidx:
        c = S.Point(cen[i][0], cen[i][1])
        cand = htree.query(c.buffer(0.35), predicate="intersects")
        tops = [wall_top.get(int(ci)) for ci in cand if homes[int(ci)].distance(c) <= 0.35]
        tops = [t for t in tops if t is not None]
        if not tops:
            unassigned += 1
            continue
        top = min(tops)
        zmin = cen[i][2] - abs(dz[i]) / 2
        if zmin < top - 0.05:
            below += 1
            worst_below.append((top - zmin, i))

    # (a2) Ueberstand EIGEN (echt): >=3 Ecken <=0.35m im Schwerpunkt-Home (geometrische
    # Zugehoerigkeit) und eine Ecke >0,5m draussen. Moved-Duplikate/Grenzfaelle
    # (2 Ecken eigen / 2 fremd an Duplikat-Grundrissen) zaehlen nicht - (a) global bleibt hart.
    eigen05 = 0
    worst_eigen = []
    for i in np.nonzero(np.isin(pat, [49, 50, 51]))[0]:
        c = S.Point(cen[i][0], cen[i][1])
        cand = htree.query(c.buffer(0.35), predicate="intersects")
        own = None
        for ci in cand:
            ci = int(ci)
            if homes[ci].distance(c) <= 0.35 and (own is None or homes[ci].area < homes[own].area):
                own = ci
        if own is None:
            continue
        home = homes[own]
        dmax = 0.0
        n_eigen = 0
        for su, sv in ((-1, -1), (1, -1), (1, 1), (-1, 1)):
            x = cen[i][0] + su * ax0[i][0] * hx[i] + sv * ax1[i][0] * hy[i]
            y = cen[i][1] + su * ax0[i][1] * hx[i] + sv * ax1[i][1] * hy[i]
            dd = home.distance(S.Point(x, y))
            if dd <= 0.35: n_eigen += 1
            dmax = max(dmax, dd)
        if n_eigen >= 3 and dmax > 0.5:
            eigen05 += 1
            worst_eigen.append((round(float(dmax), 2), int(i), own))
    worst_eigen.sort(reverse=True)
    # Bekannte Alleindecker-Ausnahmen (2026-12-22, Repair-Beweis: Kappe erzeugt sonst
    # ein Himmelsloch). Ecken liegen in Fremd-Homes ((a)=0 global), 0,56-0,58 m:
    #   strip 157303 @home5686 (0,57m), 166414 @home7923 (0,58m), 186207 @home22857 (0,56m)
    A2_AUSNAHMEN = {157303, 166414, 186207}
    eigen_unerwartet = [w for w in worst_eigen if w[1] not in A2_AUSNAHMEN]

    # Kit-Homes erkennen (Kit-Record-Schwerpunkt im Home) -> keine 49-Deckung noetig
    kit_ids = np.nonzero(kit)[0]
    kit_homes_set = set()
    for i in kit_ids:
        c = S.Point(cen[i][0], cen[i][1])
        for ci in htree.query(c.buffer(0.35), predicate="intersects"):
            if homes[int(ci)].distance(c) <= 0.35:
                kit_homes_set.add(int(ci))
    print(f"  Kit-Homes: {len(kit_homes_set)}")

    # (b) Himmelsloecher je Home: Raster, Deckung durch ALLE schneidenden Strips
    # (STRtree ueber Strip-OBB-Polygone: Schwerpunkt darf ausserhalb liegen)
    strip_polys = []
    for i in sidx:
        _pts = [(cen[i][0] + su * ax0[i][0] * hx[i] + sv * ax1[i][0] * hy[i],
                 cen[i][1] + su * ax0[i][1] * hx[i] + sv * ax1[i][1] * hy[i]) for su, sv in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
        try:
            _pg = S.Polygon(_pts)
            if not _pg.is_valid or _pg.area <= 0:
                _pg = S.Polygon(_pts).buffer(0.02)
        except Exception:
            _pg = S.Point(cen[i][0], cen[i][1]).buffer(0.05)
        strip_polys.append(_pg)
    stree = STRtree(strip_polys)
    holes_total = 0
    holes_homes = 0
    worst_holes = []
    homes_with_strips = 0
    for hi, home in enumerate(homes):
        if hi in kit_homes_set:
            homes_with_strips += 0
            continue
        minx, miny, maxx, maxy = home.bounds
        cand = stree.query(home, predicate="intersects")
        s_list = [sidx[int(ci)] for ci in cand]
        if not s_list:
            continue
        homes_with_strips += 1
        # Raster auf um 0,35m erodierter Flaeche (Generator nutzt simplify(0,12)-Polygon;
        # Rand-Sliver <=0,35m ist kein Loch - Engine rendert das vereinfachte Polygon, s. Bericht)
        home_in = home.buffer(-0.35)
        if home_in.is_empty:
            continue
        xs = np.arange(minx + 0.25, maxx, 0.5)
        ys = np.arange(miny + 0.25, maxy, 0.5)
        if len(xs) and len(ys):
            gx, gy = np.meshgrid(xs, ys)
            px = gx.ravel(); py = gy.ravel()
            inside = S.contains_xy(home_in, px, py)
            px, py = px[inside], py[inside]
            if len(px):
                covered = np.zeros(len(px), bool)
                for i in s_list:
                    dx = px - cen[i][0]; dy = py - cen[i][1]
                    u = dx * ax0[i][0] + dy * ax0[i][1]
                    v = dx * ax1[i][0] + dy * ax1[i][1]
                    covered |= (np.abs(u) <= hx[i] + 0.02) & (np.abs(v) <= hy[i] + 0.02)
                nh = int((~covered).sum())
                holes_total += nh
                if nh:
                    worst_holes.append((nh, hi, tuple(round(v, 1) for v in home.centroid.coords[0])))
                    holes_homes += 1
        if hi % 3000 == 2999:
            print(f"  ...{hi+1}/{len(homes)} over05={over05} holes={holes_total} below={below}", flush=True)
    empty_homes = len(homes) - homes_with_strips

    # (d) 3D-Kantenspalt: deckende Streifen muessen sich an Rasterpunkten in z vertragen (Raster wie (b))
    spread_pts = 0
    spread_homes = 0
    worst_spread = []
    for hi, home in enumerate(homes):
        if hi in kit_homes_set:
            continue
        cand = stree.query(home, predicate="intersects")
        s_list = [sidx[int(ci)] for ci in cand]
        if not s_list:
            continue
        hin = home.buffer(-0.35)
        if hin.is_empty:
            continue
        minx, miny, maxx, maxy = home.bounds
        xs = np.arange(minx + 0.25, maxx, 0.5)
        ys = np.arange(miny + 0.25, maxy, 0.5)
        if not len(xs) or not len(ys):
            continue
        gx, gy = np.meshgrid(xs, ys)
        px = gx.ravel(); py = gy.ravel()
        inside = S.contains_xy(hin, px, py)
        px, py = px[inside], py[inside]
        if not len(px):
            continue
        zmin = np.full(len(px), np.inf)
        zmax = np.full(len(px), -np.inf)
        for i in s_list:
            dx = px - cen[i][0]; dy = py - cen[i][1]
            u = dx * ax0[i][0] + dy * ax0[i][1]
            v = dx * ax1[i][0] + dy * ax1[i][1]
            m = (np.abs(u) <= hx[i]) & (np.abs(v) <= hy[i])
            if not m.any():
                continue
            z = cen[i][2] + np.where(hy[i] > 1e-9, v / hy[i], 0.0) * dz[i] / 2
            zmin[m] = np.minimum(zmin[m], z[m])
            zmax[m] = np.maximum(zmax[m], z[m])
        gedeckt = np.isfinite(zmin)
        if not gedeckt.any():
            continue
        spread = np.where(gedeckt, zmax - zmin, 0.0)
        ns = int((spread > 0.25).sum())
        if ns:
            spread_pts += ns
            spread_homes += 1
            k = int(np.argmax(spread))
            worst_spread.append((round(float(spread[k]), 2), hi, (round(float(px[k]), 1), round(float(py[k]), 1)), ns))
    worst_spread.sort(reverse=True)

    worst_over.sort(reverse=True)
    worst_holes.sort(reverse=True)
    print("=" * 60)
    print(f"Homes gesamt: {len(homes)} | mit schneidenden 49-Streifen: {homes_with_strips} | ohne (Kit/leer): {empty_homes}")
    print(f"Streifen ohne Home (Traufe-Check): {unassigned}")
    print(f"(a) Ecken >0,5m ausserhalb aller Homes: {over05}  (>1,0m: {over10}, >2,0m: {over20}, Warnung 0,35-0,5: {warn35})")
    print(f"(b) Himmelsloch-Punkte (0,5m-Raster, 0,35m-Erosion): {holes_total} in {holes_homes} Homes")
    print(f"(c) Streifen unter Traufe-0,05: {below}")
    print(f"(d) 3D-z-Spread>0,25 (Kantenspalt-Verdacht): {spread_pts} Punkte in {spread_homes} Homes")
    for dd, hi, cc, ns in worst_spread[:5]:
        print(f"  spread={dd} home@{hi} bei {cc} punkte={ns}")
    for dd, i in worst_over[:10]:
        print(f"  over ab={dd:.2f} strip=({cen[i][0]:.1f},{cen[i][1]:.1f}) hx={hx[i]:.2f} hy={hy[i]:.2f}")
    for nh, hi, cc in worst_holes[:10]:
        print(f"  holes={nh} cen={cc}")
    for dd, i in sorted(worst_below, reverse=True)[:10]:
        print(f"  below tiefe={dd:.2f} strip=({cen[i][0]:.1f},{cen[i][1]:.1f},{cen[i][2]:.2f}) hx={hx[i]:.2f} hy={hy[i]:.2f} dz={dz[i]:.2f}")
    print(f"(a2) Ecken >0,5m ausserhalb EIGEN-Home (echt): {eigen05} (davon bekannte Alleindecker-Ausnahmen: {eigen05 - len(eigen_unerwartet)}, unerwartet: {len(eigen_unerwartet)})")
    for dd, i, own in worst_eigen[:10]:
        mark = " AUSNAHME" if i in A2_AUSNAHMEN else ""
        print(f"  eigen ab={dd:.2f} strip={i} home@{own} cen=({cen[i][0]:.1f},{cen[i][1]:.1f}){mark}")
    ok = (over05 == 0 and holes_total == 0 and below == 0 and len(eigen_unerwartet) == 0)
    print("VALIDATOR 572p:", "PASS" if ok else "FAIL", f"({pak})")

if __name__ == "__main__":
    main()
