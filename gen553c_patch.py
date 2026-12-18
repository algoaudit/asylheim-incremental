"""553c generator patch on world553c.py (copy of world553b.py):
1. Roof strip (pattern 49) plan intervals from the union of polygon
   intersections at row bottom/centre/top lines (cluster-merged),
   closing diagonal-edge plan gaps at gable ends and L inner corners.
2. Gable triangles (pattern 50) also at inner wing ends (long
   across-roof edges away from local minx/maxx); apex height follows
   the roof profile at the edge midpoint instead of the ridge peak.
3. Per-building plan-gap statistics (before/after) via shapely.
Output names 553b->553c (WORLD553C.PAK, stats553c.json, features553c.bin).
"""
import pathlib

GEN = pathlib.Path(r"G:\Arnold\VS-Code\Asylheim-PS2\arbeit\553c\gen\world553c.py")
text = GEN.read_text(encoding="utf-8")


def rep(old, new, count=1):
    global text
    n = text.count(old)
    assert n == count, f"anchor count {n} != {count} :: {old[:90]!r}"
    text = text.replace(old, new)


rep('Output WORLD505.PAK', 'Output WORLD553C.PAK')
rep("Path('stats553b.json')", "Path('stats553c.json')")
rep("with open('WORLD553B.PAK', 'wb') as f:", "with open('WORLD553C.PAK', 'wb') as f:")
rep("hashlib.sha256(Path('WORLD553B.PAK').read_bytes())", "hashlib.sha256(Path('WORLD553C.PAK').read_bytes())")
rep("features553b.bin", "features553c.bin", count=2)

rep("""    local = rotate(poly, -a, origin=(x, y), use_radians=True)
    for cx, cy, ll, ww in strips(local, 2.4):
        va, vb = cy - ww / 2, cy + ww / 2
        spans = [(va, vb)] if (flat or va >= y or vb <= y) else [(va, y), (y, vb)]
        for sa, sb in spans:
            if sb - sa < 0.05: continue
            za, zb = prof(sa - y), prof(sb - y)
            dz = zb - za
            if dz > 3.1: dz = 3.1; zb = za + dz
            elif dz < -3.1: dz = -3.1; zb = za + dz
            encb = int(round(dz * 40)) & 255
            colr = (seed | ((oid % 4) << 4), encg, encb)
            mcx, mcy = cx, (sa + sb) / 2
            dx, dy = mcx - x, mcy - y
            wx = x + math.cos(a) * dx - math.sin(a) * dy; wy = y + math.sin(a) * dx + math.cos(a) * dy
            box(wx, wy, (za + zb) / 2, ll + 0.6, sb - sa, 0.18, colr, rooftex, rooftex, a, pattern=49, home=home)
            stats['roof505'] += 1""",
"""    local = rotate(poly, -a, origin=(x, y), use_radians=True)
    def _gapstat553c(rects553c):
        if not rects553c: return poly.area
        cov = unary_union([S.box(x0, s0, x1, s1) for x0, x1, s0, s1 in rects553c])
        return max(0.0, poly.area - local.intersection(cov).area)
    _rects_old553c = []; _rects_new553c = []
    for cx, cy, ll, ww in strips(local, 2.4):
        va, vb = cy - ww / 2, cy + ww / 2
        spans = [(va, vb)] if (flat or va >= y or vb <= y) else [(va, y), (y, vb)]
        for sa, sb in spans:
            if sb - sa < 0.05: continue
            _rects_old553c.append((cx - (ll + 0.6) / 2, cx + (ll + 0.6) / 2, sa, sb))
        # 553c: union of polygon cuts at band bottom/centre/top (cluster-merged)
        _ivs = []
        for _ly in (va + 0.02, cy, vb - 0.02):
            for _ln in parts(local.intersection(S.LineString([(local.bounds[0] - 1.0, _ly), (local.bounds[2] + 1.0, _ly)])), 'LineString'):
                _l0, _, _h0, _ = _ln.bounds
                _ivs.append((_l0 - 0.3, _h0 + 0.3))
        _ivs.sort()
        _merged = []
        for _lo, _hi in _ivs:
            if _merged and _lo <= _merged[-1][1] + 0.61:
                if _hi > _merged[-1][1]: _merged[-1] = (_merged[-1][0], _hi)
            else:
                _merged.append((_lo, _hi))
        for sa, sb in spans:
            if sb - sa < 0.05: continue
            za, zb = prof(sa - y), prof(sb - y)
            dz = zb - za
            if dz > 3.1: dz = 3.1; zb = za + dz
            elif dz < -3.1: dz = -3.1; zb = za + dz
            encb = int(round(dz * 40)) & 255
            colr = (seed | ((oid % 4) << 4), encg, encb)
            for _x0, _x1 in _merged:
                mcx, mcy = (_x0 + _x1) / 2, (sa + sb) / 2
                dx, dy = mcx - x, mcy - y
                wx = x + math.cos(a) * dx - math.sin(a) * dy; wy = y + math.sin(a) * dx + math.cos(a) * dy
                box(wx, wy, (za + zb) / 2, _x1 - _x0, sb - sa, 0.18, colr, rooftex, rooftex, a, pattern=49, home=home)
                stats['roof505'] += 1
                _rects_new553c.append((_x0, _x1, sa, sb))
    _go553c = _gapstat553c(_rects_old553c); _gn553c = _gapstat553c(_rects_new553c)
    stats['gap_old_sum553c'] += _go553c; stats['gap_new_sum553c'] += _gn553c
    if _go553c > 0.3: stats['houses_gap_old553c'] += 1
    if _gn553c > 0.3: stats['houses_gap_new553c'] += 1""")

rep("""    if not flat:  # 553b W7.2: gable triangles (pattern 50) close both roof ends
        prof0 = prof(0.0); basez = h - 0.05
        if prof0 > basez + 0.10:
            lring = list(local.exterior.coords)
            minx = min(p2[0] for p2 in lring); maxx = max(p2[0] for p2 in lring)
            for (lx1, ly1), (lx2, ly2) in zip(lring, lring[1:]):
                gl = math.hypot(lx2 - lx1, ly2 - ly1)
                mx553c = (lx1 + lx2) / 2
                endl553c = abs(mx553c - minx) < 1.4 or abs(mx553c - maxx) < 1.4
                if not endl553c or abs(lx2 - lx1) > 0.75 * gl: continue
                if gl < 0.35: continue""",
"""    if not flat:  # 553b W7.2 + 553c: gables also at inner wing ends, apex at profile(mid)
        basez = h - 0.05
        if prof(0.0) > basez + 0.10:
            lring = list(local.exterior.coords)
            minx = min(p2[0] for p2 in lring); maxx = max(p2[0] for p2 in lring)
            for (lx1, ly1), (lx2, ly2) in zip(lring, lring[1:]):
                gl = math.hypot(lx2 - lx1, ly2 - ly1)
                mx553c = (lx1 + lx2) / 2; my553c = (ly1 + ly2) / 2
                endl553c = abs(mx553c - minx) < 1.4 or abs(mx553c - maxx) < 1.4
                inner553c = gl >= 0.35 * w and abs(ly2 - ly1) >= 0.6 * gl and abs(lx2 - lx1) <= 0.75 * gl
                if not (endl553c or inner553c) or abs(lx2 - lx1) > 0.75 * gl: continue
                if gl < 0.35: continue
                profm553c = prof(my553c - y)
                if profm553c <= basez + 0.10: continue""")

rep("""                box(wx, wy, (basez + prof0) / 2, gl, 0.26, prof0 - basez, cole, rooftex, mat, gang, pattern=50, home=home)
                stats['gable553c'] += 1""",
"""                box(wx, wy, (basez + profm553c) / 2, gl, 0.26, profm553c - basez, cole, rooftex, mat, gang, pattern=50, home=home)
                stats['gable553c'] += 1
                if not endl553c: stats['gable_inner553c'] += 1""")

GEN.write_text(text, encoding="utf-8")
print("GEN553C PATCH OK")
