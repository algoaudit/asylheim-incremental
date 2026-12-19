"""569 generator patch: world553c.py -> world569.py.
Strip plan stays 553c cut-union; adds sampled skirt records (Pattern 51) at
exposed/stepped strip edges (long edges flat top, end edges sloped top via col.blue dz).
Run: python -X utf8 gen569_patch.py (writes G:\\...\\arbeit\\569\\gen\\world569.py)
"""
import pathlib, shutil
SRC = pathlib.Path(r"G:\Arnold\VS-Code\Asylheim-PS2\arbeit\553c\gen\world553c.py")
DST_DIR = pathlib.Path(r"G:\Arnold\VS-Code\Asylheim-PS2\arbeit\569\gen")
DST_DIR.mkdir(parents=True, exist_ok=True)
snap = DST_DIR / "477-hesepe"
if not snap.exists():
    shutil.copytree(pathlib.Path(r"G:\Arnold\VS-Code\Asylheim-PS2\arbeit\553c\gen\477-hesepe"), snap)
lines = SRC.read_text(encoding="utf-8").split("\n")
i0 = next(i for i, l in enumerate(lines) if l.startswith("    for cx, cy, ll, ww in strips(local, 2.4):"))
i1 = next(i for i, l in enumerate(lines) if l.startswith("    _go553c = _gapstat553c"))
i2 = next(i for i, l in enumerate(lines) if "houses_gap_new553c" in l)
print("replacing lines", i0 + 1, "..", i1, "; gap end", i2 + 1)
new_block = '''    _strips569 = []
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
            for _x0, _x1 in _merged:
                _strips569.append((sa, sb, _x0, _x1, za, zb))
                _rects_new553c.append((_x0, _x1, sa, sb))
'''
emit_block = '''    _sk569 = False  # 569: strips + skirts (Pattern 51) sampled along exposed/stepped edges
    def _subs569(_line):
        _L = _line.length; _d = 0.0
        while _d < _L:
            _d1 = min(_L, _d + 0.6)
            yield (_line.interpolate(_d), _line.interpolate(_d1), _d1 - _d)
            _d = _d1
    def _adj569(_qx, _qy, _ey):
        for _sa2, _sb2, _ax0, _ax1, _za2, _zb2 in _strips569:
            if _sa2 - 0.01 <= _qy <= _sb2 + 0.01 and _ax0 - 0.01 <= _qx <= _ax1 + 0.01:
                _ty = min(max(_ey, _sa2), _sb2)
                return _za2 + (_zb2 - _za2) * ((_ty - _sa2) / (_sb2 - _sa2) if _sb2 > _sa2 else 0.0)
        return None
    def _rot569(_lx, _ly):
        _dx, _dy = _lx - x, _ly - y
        return (x + math.cos(a) * _dx - math.sin(a) * _dy, y + math.sin(a) * _dx + math.cos(a) * _dy)
    _conc569 = False  # 569: reflex vertex in footprint ring?
    _pts569 = list(local.exterior.coords)[:-1]
    if len(_pts569) >= 3:
        _area569 = 0.0
        for _i569 in range(len(_pts569)):
            _x1, _y1 = _pts569[_i569]; _x2, _y2 = _pts569[(_i569 + 1) % len(_pts569)]
            _area569 += _x1 * _y2 - _x2 * _y1
        _sgn569 = 1.0 if _area569 > 0 else -1.0
        _refl569 = []
        for _i569 in range(len(_pts569)):
            _ax, _ay = _pts569[_i569 - 1]; _bx, _by = _pts569[_i569]; _cx, _cy = _pts569[(_i569 + 1) % len(_pts569)]
            if ((_bx - _ax) * (_cy - _by) - (_by - _ay) * (_cx - _bx)) * _sgn569 < -0.01:
                _conc569 = True; _refl569.append((_bx, _by))
    _minsa569 = min((_s[0] for _s in _strips569), default=0.0); _maxsb569 = max((_s[1] for _s in _strips569), default=0.0)
    for sa, sb, _x0, _x1, za, zb in _strips569:
        _osa569, _osb569 = sa, sb
        # 569: eave rows extended 0.5 m past the wall line at constant edge height (closes corner wedges under the eave)
        if sa <= _minsa569 + 0.01: sa -= 0.5
        if sb >= _maxsb569 - 0.01: sb += 0.5
        if zb - za > 3.1: zb = za + 3.1
        elif zb - za < -3.1: zb = za - 3.1
        encb = int(round((zb - za) * 40)) & 255
        colr = (seed | ((oid % 4) << 4), encg, encb)
        mcx, mcy = (_x0 + _x1) / 2, (sa + sb) / 2
        dx, dy = mcx - x, mcy - y
        wx = x + math.cos(a) * dx - math.sin(a) * dy; wy = y + math.sin(a) * dx + math.cos(a) * dy
        box(wx, wy, (za + zb) / 2, _x1 - _x0, sb - sa, 0.18, colr, rooftex, rooftex, a, pattern=49, home=home)
        stats['roof505'] += 1
        # 569: aprons under strip long edges in concave houses (Pattern 51) block see-through wedges at wall kinks
        for _ey569, _ez569, _ang569 in ((_osa569, za, a + math.pi), (_osb569, zb, a + 2 * math.pi)):
            if not _conc569 or _ez569 <= h + 0.05: continue
            _seg569 = S.LineString([(_x0, _ey569), (_x1, _ey569)])
            for _sp569 in parts(_seg569.intersection(local), 'LineString'):
                if _sp569.length < 0.8: continue
                _sm569 = _sp569.interpolate(0.5, normalized=True)
                if local.exterior.distance(_sm569) <= 0.15: continue
                if _refl569 and min(math.hypot(_sm569.x - _rx569, _sm569.y - _ry569) for _rx569, _ry569 in _refl569) > 3.5: continue
                _wx569, _wy569 = _rot569(_sm569.x, _sm569.y)
                _zt569 = _ez569 + 0.02; _zb569 = h - 0.05
                box(_wx569, _wy569, (_zt569 + _zb569) / 2, _sp569.length, 0.26, _zt569 - _zb569,
                    (min(255, int(round(rise * 40))), encg, 0), rooftex, mat, _ang569, pattern=51, home=home)
                stats['skirt569'] += 1; _sk569 = True
        # 569: keine Langkanten-Schuerzen (Profil global stetig; Zaehlung 100420 Faelle, 0 loechrig)
        for _xe569, _sgnx569, _angx569, _x1side569 in ((_x1, 1.0, a - math.pi / 2, True), (_x0, -1.0, a + math.pi / 2, False)):
            if (za + zb) / 2 <= h + 0.30: continue
            _segx569 = S.LineString([(_xe569, sa), (_xe569, sb)])
            for _spx569 in parts(_segx569.intersection(local), 'LineString'):
                for _p069, _p169, _ln569 in _subs569(_spx569):
                    if _ln569 < 0.25: continue
                    _mx569, _my569 = (_p069.x + _p169.x) / 2, (_p069.y + _p169.y) / 2
                    if not local.contains(S.Point(_mx569 + _sgnx569 * 0.3, _my569)): continue
                    _own569 = za + (zb - za) * ((_my569 - sa) / (sb - sa) if sb > sa else 0.0)
                    _adj = _adj569(_mx569 + _sgnx569 * 0.3, _my569, _my569)
                    if _adj is not None and abs(_adj - _own569) <= 0.12: continue
                    _y069, _y169 = min(_p069.y, _p169.y), max(_p069.y, _p169.y)
                    _za_sub = za + (zb - za) * ((_y069 - sa) / (sb - sa) if sb > sa else 0.0)
                    _zb_sub = za + (zb - za) * ((_y169 - sa) / (sb - sa) if sb > sa else 0.0)
                    _topm569 = (_za_sub + _zb_sub) / 2
                    if _topm569 <= h + 0.30: continue
                    _dzx569 = (_za_sub - _zb_sub) if _x1side569 else (_zb_sub - _za_sub)
                    _wx569, _wy569 = _rot569(_mx569, _my569)
                    _zt569 = _topm569 + 0.02; _zb569 = h - 0.05
                    box(_wx569, _wy569, (_zt569 + _zb569) / 2, _ln569, 0.26, _zt569 - _zb569,
                        (min(255, int(round(rise * 40))), encg, int(round(_dzx569 * 40)) & 255), rooftex, mat, _angx569, pattern=51, home=home)
                    stats['skirt569'] += 1; _sk569 = True
    if _sk569: stats['houses_skirt569'] += 1
'''
out = lines[:i0] + new_block.split("\n") + lines[i1:i2 + 1] + emit_block.split("\n") + lines[i2 + 1:]
txt = "\n".join(out)
for a_, b_, cnt in [("WORLD553C.PAK", "WORLD569.PAK", 3), ("stats553c.json", "stats569.json", 1), ("features553c.bin", "features569.bin", 2)]:
    assert txt.count(a_) == cnt, (a_, txt.count(a_))
    txt = txt.replace(a_, b_)
(DST_DIR / "world569.py").write_text(txt, encoding="utf-8", newline="\n")
print("written", DST_DIR / "world569.py", len(txt))
