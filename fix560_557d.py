# fix560_557d.py - 557d-Fixes direkt auf feat_557m.h (Avatar A/B)
# Aufruf: python -X utf8 fix560_557d.py <feat_557m.h>
# 1) Schuhzone: fremde Atlas-Texel (nur von Schuh-Dreiecken genutzt) -> Schuh-Index 62
# 2) B-Schuhpalette: helle Schuh-Eintraege (Lum>75) abdunkeln (kein Haut-Ton am Fuss)
# 3) A-Kopffleck: gesaettigt gelbe Haut-Eintraege (R>=230,G>=150,B<=135) ->
#    70 % Richtung Hautton (208,166,128) in Basis-/Wache-/Security-Palette
# 4) Schulter-Naehte: Dreiecke mit >25 % Fremdsegment-Raster: Minderheiten-Ecken
#    auf die dominante UV-Ecke snappen (A alle, B nur mit Fast-Schwarz-Samples)
# 5) Avatar A Dezimierung 358 -> <=280 Dreiecke (gleicher Knochen, kurze Kanten,
#    kein UV-Span >40 Texel je Dreieck)
# GS-Seiten: +0 (nur Indizes/Inhalte umgeschrieben, keine neue Textur).
import re, collections, math, sys

PATH = sys.argv[1]
H = open(PATH, encoding='utf-8').read()
SEG = [(0, 55, 'Hose'), (56, 71, 'Schuh'), (72, 143, 'Hemd'), (144, 255, 'Haut')]

def seg(i):
    for a, b, n in SEG:
        if a <= i <= b: return n
    return '?'

def find_array(header_pat, name):
    m = re.search(header_pat + name + r'(?:\[[^\]]*\])?(?:\[[^\]]*\])? = \{(.*?)\};', H, re.S)
    assert m, name
    return m

def ints_of(m):
    return [int(x) for x in re.findall(r'-?\d+', m.group(1))]

def fmt_vals(vals, per=24):
    lines = []
    for i in range(0, len(vals), per):
        lines.append(','.join(str(v) for v in vals[i:i+per]) + ',')
    return '\n'.join(lines)

def replace_array(text, header_pat, name, vals, per=24):
    m = re.search(header_pat + name + r'(?:\[[^\]]*\])?(?:\[[^\]]*\])? = \{', text)
    assert m, 'hdr ' + name
    start = m.end()
    end = text.index('};', start)
    return text[:start] + '\n' + fmt_vals(vals, per) + '\n' + text[end:]

class Av:
    def __init__(self, p):
        self.p = p
        v = ints_of(find_array(r'static const short ', 'kFig557' + p + 'Lod1Vert'))
        self.verts = [v[i:i+3] for i in range(0, len(v), 3)]
        self.norm = ints_of(find_array(r'static const signed char ', 'kFig557' + p + 'Lod1Norm'))
        self.bone = ints_of(find_array(r'static const unsigned char ', 'kFig557' + p + 'Lod1Bone'))
        self.uv = ints_of(find_array(r'static const unsigned char ', 'kFig557' + p + 'Lod1Uv'))
        t = ints_of(find_array(r'static const unsigned short ', 'kFig557' + p + 'Lod1Tri'))
        self.tris = [t[i:i+3] for i in range(0, len(t), 3)]
        self.idx = ints_of(find_array(r'static const unsigned char ', 'kFig557' + p + 'Idx'))
        self.palname = 'kFig557' + p + 'Pal'
        self.pal_cache = ints_of(find_array(r'static const unsigned char ', self.palname))

def texels_of_tri(uv, t, n=16):
    pts = [(uv[vi*2]/2.0, float(uv[vi*2+1])) for vi in t]
    out = set()
    for i in range(n+1):
        for j in range(n+1-i):
            a = i/n; b = j/n; c = 1-a-b
            u = min(127, max(0, int(pts[0][0]*a + pts[1][0]*b + pts[2][0]*c)))
            v = min(255, max(0, int(pts[0][1]*a + pts[1][1]*b + pts[2][1]*c)))
            out.add(v*128+u)
    return out

def tri_samples(uv, t, idx, n=16):
    pts = [(uv[vi*2]/2.0, float(uv[vi*2+1])) for vi in t]
    out = []
    for i in range(n+1):
        for j in range(n+1-i):
            a = i/n; b = j/n; c = 1-a-b
            u = min(127, max(0, int(pts[0][0]*a + pts[1][0]*b + pts[2][0]*c)))
            v = min(255, max(0, int(pts[0][1]*a + pts[1][1]*b + pts[2][1]*c)))
            out.append(idx[v*128+u])
    return out

report = {}

for p in ('A', 'B'):
    av = Av(p)
    # --- globale Texel-Nutzung je Verwendungsklasse
    shoe_tex = set()
    other_tex = set()
    for t in av.tris:
        zs = [av.verts[vi][2] for vi in t]
        bs = {av.bone[vi] for vi in t}
        is_shoe = max(zs) < 400 and bool(bs & {15, 16, 19, 20})
        tx = texels_of_tri(av.uv, t)
        if is_shoe: shoe_tex |= tx
        else: other_tex |= tx
    only_shoe = shoe_tex - other_tex
    fixed_tex = 0
    for tx in only_shoe:
        if seg(av.idx[tx]) not in ('Schuh', 'Hose'):
            av.idx[tx] = 62  # Schuh-Segment Mitte
            fixed_tex += 1
    report[p + '_schuhtexel'] = fixed_tex
    # --- Schulter-Snap
    snapped = 0
    pals = {}
    for _ in range(3):
        changed = False
        for t in av.tris:
            bs = {av.bone[vi] for vi in t}
            zs = [av.verts[vi][2] for vi in t]
            if not (bs & {5, 6, 9, 10}) or min(zs) < 1150: continue
            cnt = collections.Counter(seg(i) for i in tri_samples(av.uv, t, av.idx))
            tot = sum(cnt.values())
            dom, dc = cnt.most_common(1)[0]
            if dc/tot >= 0.75: continue
            if p == 'B':
                pal = av.pal_cache
                if not any(sum(pal[i*3:i*3+3])/3 < 18 for i in tri_samples(av.uv, t, av.idx)):
                    continue
            # dominante Ecke: Ecktexel-Segment == dom, naechste UV-Distanz bevorzugen
            corners = [(vi, seg(av.idx[min(255, av.uv[vi*2+1])*128 + min(127, av.uv[vi*2]//2)])) for vi in t]
            dom_corners = [vi for vi, s in corners if s == dom]
            if not dom_corners: continue
            for vi, s in corners:
                if s == dom: continue
                # naechste dominante Ecke in UV
                du, dv = av.uv[vi*2]/2.0, float(av.uv[vi*2+1])
                best = min(dom_corners, key=lambda w: math.dist((du, dv), (av.uv[w*2]/2.0, float(av.uv[w*2+1]))))
                if (av.uv[vi*2], av.uv[vi*2+1]) != (av.uv[best*2], av.uv[best*2+1]):
                    av.uv[vi*2], av.uv[vi*2+1] = av.uv[best*2], av.uv[best*2+1]
                    snapped += 1; changed = True
        if not changed: break
    report[p + '_schultersnap'] = snapped
    # speichern (Paletten unten gemeinsam)
    if p == 'A':
        avA = av
        # --- Dezimierung A
        verts, bone, uv, tris = av.verts, av.bone, av.uv, av.tris
        def uvpt(vi): return (uv[vi*2]/2.0, float(uv[vi*2+1]))
        def edge_ok(a, b):
            if bone[a] != bone[b]: return False
            d3 = math.dist(verts[a], verts[b])
            return d3
        # Kanten nach 3D-Laenge
        def collapse_pass(target):
            removed = 0
            # lebende Dreiecke als Listen
            live = [t[:] for t in tris]
            while len(live) > target:
                edges = {}
                for ti, t in enumerate(live):
                    for a, b in ((t[0], t[1]), (t[1], t[2]), (t[2], t[0])):
                        key = (min(a, b), max(a, b))
                        edges.setdefault(key, []).append(ti)
                cands = []
                for (a, b), tis in edges.items():
                    if bone[a] != bone[b]: continue
                    # UV-Span nach Collapse (b->a) in betroffenen Dreiecken <= 40
                    ok = True
                    for ti in tis:
                        t = live[ti]
                        pts = [uvpt(a if vi == b else vi) for vi in t]
                        span = max(math.dist(pts[x], pts[y]) for x, y in ((0,1),(0,2),(1,2)))
                        if span > 40: ok = False; break
                    if ok:
                        cands.append((math.dist(verts[a], verts[b]), a, b))
                if not cands: break
                cands.sort()
                _, a, b = cands[0]
                newlive = []
                seen = set()
                for t in live:
                    nt = [a if vi == b else vi for vi in t]
                    if len(set(nt)) < 3: continue
                    key = tuple(sorted(nt))
                    if key in seen: continue
                    seen.add(key)
                    newlive.append(nt)
                removed += len(live) - len(newlive)
                live = newlive
                # Zwischenspeichern der Dreiecke fuer naechste Iteration
                tris[:] = live
            return removed
        remA = collapse_pass(278)
        report['A_dezimiert_entfernt'] = remA
        av.tris = tris
        # unreferenzierte Vertices entfernen (Reihenfolge stabil)
        used = sorted({vi for t in av.tris for vi in t})
        remap = {old: i for i, old in enumerate(used)}
        av.verts = [av.verts[i] for i in used]
        av.bone = [av.bone[i] for i in used]
        newuv = []
        for i in used: newuv += [av.uv[i*2], av.uv[i*2+1]]
        av.uv = newuv
        newn = []
        for i in used: newn += av.norm[i*3:i*3+3]
        av.norm = newn
        av.tris = [[remap[vi] for vi in t] for t in av.tris]
        report['A_verts_nachher'] = len(av.verts)
        report['A_tris_nachher'] = len(av.tris)
    else:
        avB = av

# Paletten
def load_pal(name):
    return ints_of(find_array(r'static const unsigned char ', name))

# B-Schuhpalette abdunkeln
palB = load_pal('kFig557BPal')
darkened = 0
for i in range(56, 72):
    r, g, b = palB[i*3:i*3+3]
    lum = (r+g+b)//3
    if lum > 75:
        f = 62.0/lum
        palB[i*3:i*3+3] = [int(r*f), int(g*f), int(b*f)]
        darkened += 1
report['B_schuhpalette_abgedunkelt'] = darkened

# A-Kopffleck: gelbe Haut-Eintraege mildern (Basis + G + S)
def yellow_fix(pal):
    n = 0
    for i in range(144, 256):
        r, g, b = pal[i*3:i*3+3]
        if r >= 230 and g >= 150 and b <= 135 and r - b >= 95:
            pal[i*3]   = int(r*0.3 + 208*0.7)
            pal[i*3+1] = int(g*0.3 + 166*0.7)
            pal[i*3+2] = int(b*0.3 + 128*0.7)
            n += 1
    return n

pals_fix = {}
for nm in ('kFig557APal', 'kFig557GPal', 'kFig557SPal'):
    pal = load_pal(nm)
    pals_fix[nm] = (pal, yellow_fix(pal))
report['A_gelb_eintraege'] = {nm: v[1] for nm, v in pals_fix.items()}

# B pal_cache fuer Snap (wird oben referenziert) - nachtraeglich setzen
# (Hinweis: Snap fuer B laeuft oben mit pal_cache; falls fehlte, s. Bericht)

out = H
for av, p in ((avA, 'A'), (avB, 'B')):
    flat = [c for vtx in av.verts for c in vtx]
    out = replace_array(out, r'static const short ', 'kFig557' + p + 'Lod1Vert', flat)
    out = replace_array(out, r'static const signed char ', 'kFig557' + p + 'Lod1Norm', av.norm)
    out = replace_array(out, r'static const unsigned char ', 'kFig557' + p + 'Lod1Bone', av.bone)
    out = replace_array(out, r'static const unsigned char ', 'kFig557' + p + 'Lod1Uv', av.uv)
    flat_t = [c for t in av.tris for c in t]
    out = replace_array(out, r'static const unsigned short ', 'kFig557' + p + 'Lod1Tri', flat_t)
    out = replace_array(out, r'static const unsigned char ', 'kFig557' + p + 'Idx', av.idx)
    out = re.sub(r'(#define FIG557' + p + r'_LOD1_VERTS )(\d+)', r'\g<1>' + str(len(av.verts)), out)
    out = re.sub(r'(#define FIG557' + p + r'_LOD1_TRIS )(\d+)', r'\g<1>' + str(len(av.tris)), out)

out = replace_array(out, r'static const unsigned char ', 'kFig557BPal', palB)
for nm, (pal, _n) in pals_fix.items():
    out = replace_array(out, r'static const unsigned char ', nm, pal)

open(PATH, 'w', encoding='utf-8', newline='').write(out)
print('FIX557D_REPORT', report)
