import re, sys
PATH = sys.argv[1]
H = open(PATH, encoding='utf-8').read()

def get(pat, name):
    m = re.search(pat + name + r'(?:\[[^\]]*\])?(?:\[[^\]]*\])? = \{(.*?)\};', H, re.S)
    return m, [int(x) for x in re.findall(r'-?\d+', m.group(1))]

def put(text, pat, name, vals):
    m = re.search(pat + name + r'(?:\[[^\]]*\])?(?:\[[^\]]*\])? = \{', text)
    s = m.end(); e = text.index('};', s)
    lines = []
    for i in range(0, len(vals), 24):
        lines.append(','.join(str(x) for x in vals[i:i+24]) + ',')
    return text[:s] + '\n' + '\n'.join(lines) + '\n' + text[e:]

_, v = get(r'static const short ', 'kFig557ALod1Vert')
_, norm = get(r'static const signed char ', 'kFig557ALod1Norm')
_, bone = get(r'static const unsigned char ', 'kFig557ALod1Bone')
_, uv = get(r'static const unsigned char ', 'kFig557ALod1Uv')
_, tri = get(r'static const unsigned short ', 'kFig557ALod1Tri')
tris = [tri[i:i+3] for i in range(0, len(tri), 3)]
nv = len(v)//3
SRC = 126
uses = [t for t in tris if SRC in t]
print("Vertex", SRC, "pos", v[SRC*3:SRC*3+3], "bone", bone[SRC], "uv jetzt", uv[SRC*2:SRC*2+2], "Tris", uses)
# Neue Ecke: gleiche Position/Knochen/Normale, Hemd-UV (Texel 40,199 -> UV8 80,199)
newi = nv
v += v[SRC*3:SRC*3+3]
norm += norm[SRC*3:SRC*3+3]
bone += [bone[SRC]]
uv[SRC*2], uv[SRC*2+1] = 62, 123          # Haut-Ziel (Texel 31,123)
uv += [80, 199]                            # neue Ecke: Hemd-Ziel (Texel 40,199)
# Hemd-Dreieck [131,130,126] auf neue Ecke umhaengen (sein UV war zuvor Ziel des zweiten Snaps)
for t in tris:
    if t == [131, 130, SRC]:
        for k in range(3):
            if t[k] == SRC: t[k] = newi
flat = [c for t in tris for c in t]
out = H
out = put(out, r'static const short ', 'kFig557ALod1Vert', v)
out = put(out, r'static const signed char ', 'kFig557ALod1Norm', norm)
out = put(out, r'static const unsigned char ', 'kFig557ALod1Bone', bone)
out = put(out, r'static const unsigned char ', 'kFig557ALod1Uv', uv)
out = put(out, r'static const unsigned short ', 'kFig557ALod1Tri', flat)
out = re.sub(r'(#define FIG557A_LOD1_VERTS )(\d+)', r'\g<1>' + str(nv+1), out)
open(PATH, 'w', encoding='utf-8', newline='').write(out)
print("SPLIT_OK neue Ecke", newi, "verts", nv+1, "tris", len(tris))
