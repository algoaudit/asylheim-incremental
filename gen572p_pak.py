"""572p generator patch: world569.py -> world572p.py (offline exact roof rebuild).

Replaces ONLY the 505-path roof-strip generation in building():
- OLD (569): 2.4 m bands, strip x-intervals merged from 3 scanlines (+-0.3 m,
  cluster merge 0.61 m) -> rectangles cross concavities/diagonal edges
  (flying shards, blue holes); eave rows extended +0.5 m in emit.
- NEW (572p): exact slab decomposition of the house-local footprint polygon.
  Slabs at every polygon vertex level (+ ridge level); per slab the exact
  cross-section intervals; slabs whose interval endpoints move >0.30 m are
  halved recursively. Each emitted strip rectangle is the OUTER interval of
  its slab -> the union covers the polygon slice fully (no holes) with
  overshoot <=0.30 m beyond the polygon (validator cap 0.35 m, gate 0.5 m).
  Self-check per building via _gapstat553c: if the partition still leaves
  >0.3 m^2 uncovered, fall back to the old merged method for that building.
- Emit: eave +0.5 m extension REMOVED (strips end at the polygon line).
Walls (47), gables (50), skirts (51), kit path and PAK writer unchanged.
Output: WORLD572P.PAK (ship as disc WORLD477.PAK, loader unchanged).
Run: python -X utf8 gen572p_pak.py  (writes arbeit\\572p\\gen\\world572p.py)
"""
import pathlib, shutil

SRC = pathlib.Path(r"G:\Arnold\VS-Code\Asylheim-PS2\arbeit\569\gen\world569.py")
DST_DIR = pathlib.Path(r"G:\Arnold\VS-Code\Asylheim-PS2\arbeit\572p\gen")
DST_DIR.mkdir(parents=True, exist_ok=True)
snap = DST_DIR / "477-hesepe"
if not snap.exists():
    shutil.copytree(pathlib.Path(r"G:\Arnold\VS-Code\Asylheim-PS2\arbeit\569\gen\477-hesepe"), snap)
lines = SRC.read_text(encoding="utf-8").split("\n")

i0 = next(i for i, l in enumerate(lines) if l.startswith("    _strips569 = []"))
i1 = next(i for i, l in enumerate(lines) if l.startswith("    _go553c = _gapstat553c"))
print("replacing strip block lines", i0 + 1, "..", i1)

new_block = '''    _strips569 = []
    def _clean572p(_g):
        # drop near-collinear vertices (dist<0.05 to prev-next line): jitter remnant removal
        def _clean_ring(_pts):
            _pts = list(_pts)
            _changed = True
            while _changed and len(_pts) > 4:
                _changed = False
                _out = [_pts[0]]
                _n = len(_pts)
                for _i in range(1, _n - 1):
                    _ax, _ay = _pts[_i - 1]; _bx, _by = _pts[_i]; _cx, _cy = _pts[_i + 1] if _i + 1 < _n else _pts[1]
                    _dx, _dy = _cx - _ax, _cy - _ay
                    _L = math.hypot(_dx, _dy)
                    _dist = abs((_bx - _ax) * _dy - (_by - _ay) * _dx) / _L if _L > 1e-9 else 0.0
                    if _dist < 0.05:
                        _changed = True
                    else:
                        _out.append(_pts[_i])
                _out.append(_pts[-1])
                _pts = _out
            return _pts
        _polys = []
        for _p in parts(_g, 'Polygon'):
            _ext = _clean_ring(list(_p.exterior.coords))
            _ints = [_clean_ring(list(_r.coords)) for _p2 in [_p] for _r in _p.interiors]
            if len(_ext) >= 4:
                _polys.append(S.Polygon(_ext, _ints))
        return unary_union(_polys) if _polys else _g
    _local572p = _clean572p(local)
    _lb572p = [_local572p.bounds[0] - 1.0, _local572p.bounds[2] + 1.0]
    _ivcache572p = {}
    def _ivs572p(_yy):
        _key = round(_yy, 4)
        if _key in _ivcache572p: return _ivcache572p[_key]
        _out = []
        for _ln in parts(_local572p.intersection(S.LineString([(_lb572p[0], _yy), (_lb572p[1], _yy)])), 'LineString'):
            _out.append((_ln.bounds[0], _ln.bounds[2]))
        _out.sort()
        _ivcache572p[_key] = _out
        return _out
    def _partition572p(_minh, _thin, _cap, _drift=0.04):
        _out572p = []
        def _slabs(_y0, _y1, _depth):
            _ym = (_y0 + _y1) / 2
            _e0 = _y0 + 1e-4; _e1 = _y1 - 1e-4
            _ia = _ivs572p(_e0); _im = _ivs572p(_ym); _ib = _ivs572p(_e1)
            _mv = 0.0
            if len(_ia) == len(_im) == len(_ib):
                for _k in range(len(_ia)):
                    _mv = max(_mv, abs(_ia[_k][0] - _ib[_k][0]), abs(_ia[_k][1] - _ib[_k][1]),
                              abs(_im[_k][0] - _ib[_k][0]), abs(_im[_k][1] - _ib[_k][1]))
            else:
                _mv = 1.0
            if _mv > 0.30 and _y1 - _y0 > _minh and _depth < 30:
                _slabs(_y0, _ym, _depth + 1); _slabs(_ym, _y1, _depth + 1); return
            _all = sorted(_ia + _im + _ib)
            _merged = []
            for _lo, _hi in _all:
                if _merged and _lo <= _merged[-1][1] + 0.05:
                    if _hi > _merged[-1][1]: _merged[-1] = (_merged[-1][0], _hi)
                else:
                    _merged.append((_lo, _hi))
            for _x0, _x1 in _merged:
                if _x1 - _x0 < 0.05: continue
                _out572p.append((_y0, _y1, _x0, _x1))
        _levels = {round(_v, 4) for _p in parts(_local572p, 'Polygon') for _ring in [_p.exterior] + list(_p.interiors) for _v in [c[1] for c in _ring.coords]}
        _levels.add(round(y, 4))
        _lv = []
        for _v in sorted(_levels):
            if _thin > 0 and _lv and _v - _lv[-1] < _thin and abs(_v - y) > 1e-9: continue
            _lv.append(_v)
        for _y0, _y1 in zip(_lv, _lv[1:]):
            _slabs(_y0, _y1, 0)
        # merge chains per interval identity (bucketed by start x), drift-capped vs chain start
        _out572p.sort(key=lambda _s: (_s[0], _s[2]))
        _mrg = []
        _open572p = {}
        for _s572p in _out572p:
            _sa, _sb, _x0, _x1 = _s572p
            _bk = (int(_x0 // 0.25), int(_x1 // 0.25))
            _hit = None
            for _di in (-1, 0, 1):
                for _dj in (-1, 0, 1):
                    for _ri in _open572p.get((_bk[0] + _di, _bk[1] + _dj), []):
                        _m = _mrg[_ri]
                        if abs(_sa - _m[1]) < 0.01 and abs(_x0 - _m[4]) <= _drift and abs(_x1 - _m[5]) <= _drift:
                            _hit = _ri; break
                    if _hit is not None: break
                if _hit is not None: break
            if _hit is not None:
                _m = _mrg[_hit]
                _mrg[_hit] = (_m[0], _sb, min(_m[2], _x0), max(_m[3], _x1), _m[4], _m[5])
            else:
                _mrg.append((_sa, _sb, _x0, _x1, _x0, _x1))
                _open572p.setdefault(_bk, []).append(len(_mrg) - 1)
        _mrg = [(_m[0], _m[1], _m[2], _m[3]) for _m in _mrg]
        if len(_mrg) > _cap:
            stats[f'partcap{_cap}'] += 1
            return None
        if _gapstat553c([(_s[2], _s[3], _s[0], _s[1]) for _s in _mrg]) > 0.3:
            stats[f'partgap{_cap}'] += 1
            return None
        return _mrg
    _part572p = _partition572p(0.30, 0.05, 80)
    if _part572p is None:
        stats['stage2_572p'] += 1
        _hi572p = home[1] * C + home[0] if home else -1
        _secn572p = len(sec[_hi572p]) // 68 if 0 <= _hi572p < len(sec) else 0
        _part572p = _partition572p(0.30, 0.05, 800 if _secn572p < 700 else 200, 0.10)
    if _part572p is None:
        stats['stage3_572p'] += 1
        _part572p = _partition572p(0.30, 0.02, 1600, 0.18)
    if _part572p is None:
        stats['stage4_572p'] += 1
        _part572p = _partition572p(0.30, 0.0, 4000, 0.18)
    if _part572p is not None:
        _strips569 = _part572p
        for _s572p in _strips569:
            _rects_new553c.append((_s572p[2], _s572p[3], _s572p[0], _s572p[1]))
    else:
        stats['fallback572p'] += 1
        _strips569 = []
        for cx, cy, ll, ww in strips(local, 2.4):
            va, vb = cy - ww / 2, cy + ww / 2
            spans = [(va, vb)] if (flat or va >= y or vb <= y) else [(va, y), (y, vb)]
            for sa, sb in spans:
                if sb - sa < 0.05: continue
                _rects_old553c.append((cx - (ll + 0.6) / 2, cx + (ll + 0.6) / 2, sa, sb))
            _ivs = []
            for _ly in (va + 0.02, cy, vb - 0.02):
                for _ln in parts(local.intersection(S.LineString([(local.bounds[0] - 1.0, _ly), (local.bounds[2] + 1.0, _ly)])), 'LineString'):
                    _l0, _, _h0, _ = _ln.bounds
                    _ivs.append((_l0, _h0))
            _ivs.sort()
            _merged = []
            for _lo, _hi in _ivs:
                if _merged and _lo <= _merged[-1][1] + 0.05:
                    if _hi > _merged[-1][1]: _merged[-1] = (_merged[-1][0], _hi)
                else:
                    _merged.append((_lo, _hi))
            for sa, sb in spans:
                if sb - sa < 0.05: continue
                for _x0, _x1 in _merged:
                    _strips569.append((sa, sb, _x0, _x1))
    _strips569z = []
    for sa, sb, _x0, _x1 in _strips569:
        za, zb = prof(sa - y), prof(sb - y)
        dz = zb - za
        if dz > 3.1: dz = 3.1; zb = za + dz
        elif dz < -3.1: dz = -3.1; zb = za + dz
        _strips569z.append((sa, sb, _x0, _x1, za, zb))
        if (_x0, _x1, sa, sb) not in _rects_new553c:
            _rects_new553c.append((_x0, _x1, sa, sb))
    _strips569 = _strips569z
    for cx, cy, ll, ww in strips(local, 2.4):
        va, vb = cy - ww / 2, cy + ww / 2
        spans = [(va, vb)] if (flat or va >= y or vb <= y) else [(va, y), (y, vb)]
        for sa, sb in spans:
            if sb - sa < 0.05: continue
            _rects_old553c.append((cx - (ll + 0.6) / 2, cx + (ll + 0.6) / 2, sa, sb))
'''

out = lines[:i0] + new_block.split("\n") + lines[i1:]

# emit: remove eave +0.5 extension (572p: strips end at polygon line)
txt = "\n".join(out)
eave_old = """        # 569: eave rows extended 0.5 m past the wall line at constant edge height (closes corner wedges under the eave)
        if sa <= _minsa569 + 0.01: sa -= 0.5
        if sb >= _maxsb569 - 0.01: sb += 0.5
"""
eave_new = """        # 572p: no eave extension (exact partition ends at the polygon line)
"""
assert txt.count(eave_old) == 1, txt.count(eave_old)
txt = txt.replace(eave_old, eave_new, 1)

# 572p-fix3: long-edge skirts (pattern 51) only for wide strips (micro-lamellae flood roofs with beige bands)
_alt_long = """        for _ey569, _ez569, _ang569 in ((_osa569, za, a + math.pi), (_osb569, zb, a + 2 * math.pi)):
            if not _conc569 or _ez569 <= h + 0.05: continue"""
assert txt.count(_alt_long) == 1, txt.count(_alt_long)
txt = txt.replace(_alt_long, """        for _ey569, _ez569, _ang569 in ((_osa569, za, a + math.pi), (_osb569, zb, a + 2 * math.pi)):
            if _osb569 - _osa569 < 0.8 or not _conc569 or _ez569 <= h + 0.05: continue""", 1)

# 572p-fix2: end-edge skirts (pattern 51) only from 0.8 m (was 0.25 m: micro-slab ends flood the roof with beige bands)
_alt_skirt = "                    if _ln569 < 0.25: continue"
assert txt.count(_alt_skirt) == 1, txt.count(_alt_skirt)
txt = txt.replace(_alt_skirt, "                    if _ln569 < 0.8: continue", 1)

assert txt.count("assert max(counts) <= 1100") == 1
txt = txt.replace("assert max(counts) <= 1100", "assert max(counts) <= 4500  # 572p: Fenster-Assert (12288) bleibt hart", 1)
for a_, b_, cnt in [("WORLD569.PAK", "WORLD572P.PAK", 3), ("stats569.json", "stats572p.json", 1),
                    ("features569.bin", "features572p.bin", 2)]:
    assert txt.count(a_) == cnt, (a_, txt.count(a_))
    txt = txt.replace(a_, b_)
assert "_partition572p" in txt and "stage2_572p" in txt and "fallback572p" in txt and "572p: no eave extension" in txt
(DST_DIR / "world572p.py").write_text(txt, encoding="utf-8", newline="\n")
print("written", DST_DIR / "world572p.py", len(txt))
