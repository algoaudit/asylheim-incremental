import re, collections, sys
PATH = sys.argv[1]
H = open(PATH, encoding='utf-8').read()
SEG = [(0, 55, 'Hose'), (56, 71, 'Schuh'), (72, 143, 'Hemd'), (144, 255, 'Haut')]
def seg(i):
    for a, b, n in SEG:
        if a <= i <= b: return n
    return '?'
def arr(pat, name):
    m = re.search(pat + name + r'(?:\[[^\]]*\])?(?:\[[^\]]*\])? = \{(.*?)\};', H, re.S)
    return m, [int(x) for x in re.findall(r'-?\d+', m.group(1))]
_, v = arr(r'static const short ', 'kFig557ALod1Vert')
verts = [v[i:i+3] for i in range(0, len(v), 3)]
_, bone = arr(r'static const unsigned char ', 'kFig557ALod1Bone')
_, uv = arr(r'static const unsigned char ', 'kFig557ALod1Uv')
_, idx = arr(r'static const unsigned char ', 'kFig557AIdx')
_, tri = arr(r'static const unsigned short ', 'kFig557ALod1Tri')
tris = [tri[i:i+3] for i in range(0, len(tri), 3)]
_, spal = arr(r'static const unsigned char ', 'kFig557SPal')

def texels(t, n=16):
    pts = [(uv[vi*2]/2.0, float(uv[vi*2+1])) for vi in t]
    out = set()
    for i in range(n+1):
        for j in range(n+1-i):
            a = i/n; b = j/n; c = 1-a-b
            u = min(127, max(0, int(pts[0][0]*a + pts[1][0]*b + pts[2][0]*c)))
            vv = min(255, max(0, int(pts[0][1]*a + pts[1][1]*b + pts[2][1]*c)))
            out.add(vv*128+u)
    return out

# Schuhzone: Texel, die NUR Schuh-Dreiecke nutzen und nicht dunkles Schuh-Segment sind
shoe_tex = set(); other_tex = set()
for t in tris:
    zs = [verts[vi][2] for vi in t]
    bs = {bone[vi] for vi in t}
    is_shoe = max(zs) < 400 and bool(bs & {15, 16, 19, 20})
    if is_shoe: shoe_tex |= texels(t)
    else: other_tex |= texels(t)
only_shoe = shoe_tex - other_tex
changed_shoe = []
for tx in only_shoe:
    i = idx[tx]
    lum = sum(spal[i*3:i*3+3])//3
    if seg(i) != 'Schuh' or lum > 70:
        changed_shoe.append((tx, i, seg(i), tuple(spal[i*3:i*3+3])))
        idx[tx] = 62
print("Schuh-Texel umgeschrieben:", len(changed_shoe))
for c in changed_shoe[:16]: print(" ", c)

# Schlaefen-/Ohrzone Kopf: Dreiecke an den Kopfseiten (Schwerpunkt |x|>55,
# z>1550) mit >18 % Hell-Samples (Index>=240): diese Texel -> 210 (Hautton).
def tri_idx_samples(t, n=14):
    pts = [(uv[vi*2]/2.0, float(uv[vi*2+1])) for vi in t]
    out = []
    for i in range(n+1):
        for j in range(n+1-i):
            a = i/n; b = j/n; c = 1-a-b
            u = min(127, max(0, int(pts[0][0]*a + pts[1][0]*b + pts[2][0]*c)))
            vv = min(255, max(0, int(pts[0][1]*a + pts[1][1]*b + pts[2][1]*c)))
            out.append(vv*128+u)
    return out

temple_tex = set()
for t in tris:
    if any(bone[vi] != 4 for vi in t): continue
    cx = sum(verts[vi][0] for vi in t)/3; cz = sum(verts[vi][2] for vi in t)/3
    if abs(cx) < 55 or cz < 1550: continue
    txs = tri_idx_samples(t)
    bright = [tx for tx in txs if idx[tx] >= 240]
    if len(bright)/len(txs) > 0.18:
        temple_tex |= set(bright)
changed_t = 0
for tx in temple_tex:
    if idx[tx] >= 240:
        idx[tx] = 210
        changed_t += 1
print("Schlaefen-Texel auf 210:", changed_t, "Tris-Texelpool", len(temple_tex))

lines = []
for i in range(0, len(idx), 24):
    lines.append(','.join(str(x) for x in idx[i:i+24]) + ',')
m = re.search(r'static const unsigned char kFig557AIdx(?:\[[^\]]*\])? = \{', H)
s = m.end(); e = H.index('};', s)
out = H[:s] + '\n' + '\n'.join(lines) + '\n' + H[e:]
open(PATH, 'w', encoding='utf-8', newline='').write(out)
print("FIX557D2_OK")
