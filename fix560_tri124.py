import re, collections, math, sys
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
_, uv = arr(r'static const unsigned char ', 'kFig557ALod1Uv')
_, bone = arr(r'static const unsigned char ', 'kFig557ALod1Bone')
_, idx = arr(r'static const unsigned char ', 'kFig557AIdx')
_, tri = arr(r'static const unsigned short ', 'kFig557ALod1Tri')
tris = [tri[i:i+3] for i in range(0, len(tri), 3)]
v = arr(r'static const short ', 'kFig557ALod1Vert')[1]
verts = [v[i:i+3] for i in range(0, len(v), 3)]

def samples(t, n=16):
    pts = [(uv[vi*2]/2.0, float(uv[vi*2+1])) for vi in t]
    out = []
    for i in range(n+1):
        for j in range(n+1-i):
            a = i/n; b = j/n; c = 1-a-b
            u = min(127, max(0, int(pts[0][0]*a + pts[1][0]*b + pts[2][0]*c)))
            vv = min(255, max(0, int(pts[0][1]*a + pts[1][1]*b + pts[2][1]*c)))
            out.append((u, vv, idx[vv*128+u]))
    return out

fixed = 0
for t in tris:
    bs = {bone[vi] for vi in t}
    zs = [verts[vi][2] for vi in t]
    if not (bs & {5, 6, 9, 10}) or min(zs) < 1150: continue
    smp = samples(t)
    cnt = collections.Counter(seg(i) for _, _, i in smp)
    tot = sum(cnt.values())
    dom, dc = cnt.most_common(1)[0]
    if dc/tot >= 0.75: continue
    cu = sum(u for u, _, _ in smp)/len(smp); cv = sum(vv for _, vv, _ in smp)/len(smp)
    cand = [(math.dist((u, vv), (cu, cv)), u, vv) for u, vv, i in smp if seg(i) == dom]
    if not cand: continue
    cand.sort()
    _, tu, tv = cand[0]
    # Ecke am weitesten von Zieltexel auf Zieltexel snappen (UV8: u0=2*texel)
    def dist_corner(vi):
        return math.dist((uv[vi*2]/2.0, float(uv[vi*2+1])), (tu, tv))
    far = max(t, key=dist_corner)
    if dist_corner(far) < 4: continue
    uv[far*2] = min(255, tu*2); uv[far*2+1] = tv
    fixed += 1
    print("tri", t, "dom", dom, "ecke", far, "-> texel", tu, tv)
print("behobene Dreiecke:", fixed)
# UV-Array zurueckschreiben
m = re.search(r'static const unsigned char kFig557ALod1Uv(?:\[[^\]]*\])? = \{', H)
s = m.end(); e = H.index('};', s)
lines = []
for i in range(0, len(uv), 24):
    lines.append(','.join(str(x) for x in uv[i:i+24]) + ',')
out = H[:s] + '\n' + '\n'.join(lines) + '\n' + H[e:]
open(PATH, 'w', encoding='utf-8', newline='').write(out)
print("FIX_OK")
