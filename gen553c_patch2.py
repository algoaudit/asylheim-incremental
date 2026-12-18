"""553c generator patch 2 on world553c.py: pattern-50 apex at the ridge
crossing of the end edge; apex offset along the edge encoded in the
record glow byte (128 = midpoint, scale hx/127 per step, sign along
box ax0 = -(edge direction lx1->lx2)). Loader reads it in drawGable.
"""
import pathlib

GEN = pathlib.Path(r"G:\Arnold\VS-Code\Asylheim-PS2\arbeit\553c\gen\world553c.py")
text = GEN.read_text(encoding="utf-8")


def rep(old, new, count=1):
    global text
    n = text.count(old)
    assert n == count, f"anchor count {n} != {count} :: {old[:90]!r}"
    text = text.replace(old, new)


rep("""                profm553c = prof(my553c - y)
                if profm553c <= basez + 0.10: continue""",
"""                _r1 = ly1 - y; _r2 = ly2 - y
                if (_r1 <= 0 <= _r2) or (_r2 <= 0 <= _r1):
                    _t553c = 0.0 if _r1 == _r2 else (0.0 - _r1) / (_r2 - _r1)
                else:
                    _t553c = 0.0 if abs(_r1) < abs(_r2) else 1.0
                _ay553c = ly1 + (ly2 - ly1) * _t553c
                profm553c = prof(_ay553c - y)
                if profm553c <= basez + 0.10: continue
                _ax553c = lx1 + (lx2 - lx1) * _t553c
                _off553c = ((_ax553c - mx553c) * (lx2 - lx1) + (_ay553c - my553c) * (ly2 - ly1)) / gl
                _glow553c = max(0, min(255, int(round(128 - 127 * _off553c / (gl / 2)))))""")

rep("""                box(wx, wy, (basez + profm553c) / 2, gl, 0.26, profm553c - basez, cole, rooftex, mat, gang, pattern=50, home=home)""",
"""                box(wx, wy, (basez + profm553c) / 2, gl, 0.26, profm553c - basez, cole, rooftex, mat, gang, pattern=50, glow=_glow553c, home=home)""")

GEN.write_text(text, encoding="utf-8")
print("GEN553C PATCH2 OK")
