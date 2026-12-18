"""553c generator patch 3 on world553c.py: pattern-50 wedge triangles
also at step edges (edges touching a concave vertex: offset eaves at
L inner corners), apex at the higher-profile end. Closes the sky slit
above stepped eaves where two roof planes meet at different heights.
"""
import pathlib

GEN = pathlib.Path(r"G:\Arnold\VS-Code\Asylheim-PS2\arbeit\553c\gen\world553c.py")
text = GEN.read_text(encoding="utf-8")


def rep(old, new, count=1):
    global text
    n = text.count(old)
    assert n == count, f"anchor count {n} != {count} :: {old[:90]!r}"
    text = text.replace(old, new)


rep("""            lring = list(local.exterior.coords)
            minx = min(p2[0] for p2 in lring); maxx = max(p2[0] for p2 in lring)
            for (lx1, ly1), (lx2, ly2) in zip(lring, lring[1:]):""",
"""            lring = list(local.exterior.coords)
            minx = min(p2[0] for p2 in lring); maxx = max(p2[0] for p2 in lring)
            _np553c = len(lring) - 1
            _conc553c = []
            for _vi in range(_np553c):
                _px, _py = lring[_vi - 1]; _cx2, _cy2 = lring[_vi]; _nx2, _ny2 = lring[(_vi + 1) % _np553c]
                _conc553c.append((_cx2 - _px) * (_ny2 - _cy2) - (_cy2 - _py) * (_nx2 - _cx2) < -0.01)
            for _ei553c, ((lx1, ly1), (lx2, ly2)) in enumerate(zip(lring, lring[1:])):""")

rep("""                inner553c = gl >= 0.35 * w and abs(ly2 - ly1) >= 0.6 * gl and abs(lx2 - lx1) <= 0.75 * gl
                if not (endl553c or inner553c) or abs(lx2 - lx1) > 0.75 * gl: continue""",
"""                inner553c = gl >= 0.35 * w and abs(ly2 - ly1) >= 0.6 * gl and abs(lx2 - lx1) <= 0.75 * gl
                step553c = abs(lx2 - lx1) <= 0.75 * gl and (_conc553c[_ei553c % _np553c] or _conc553c[(_ei553c + 1) % _np553c])
                if not (endl553c or inner553c or step553c) or abs(lx2 - lx1) > 0.75 * gl: continue""")

rep("""                if profm553c <= basez + 0.10: continue""",
"""                if profm553c <= basez + (0.10 if (endl553c or inner553c) else 0.30): continue""")

rep("""                stats['gable553c'] += 1
                if not endl553c: stats['gable_inner553c'] += 1""",
"""                stats['gable553c'] += 1
                if not endl553c and not inner553c: stats['gable_step553c'] += 1
                elif not endl553c: stats['gable_inner553c'] += 1""")

GEN.write_text(text, encoding="utf-8")
print("GEN553C PATCH3 OK")
