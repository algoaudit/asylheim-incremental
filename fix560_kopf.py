# fix560_kopf.py - 557d Kopffleck: hellste Haut-Eintraege 248..255 in den drei
# A-Paletten (Basis/Wache/Security) um 16 % abdunkeln + leicht entsaettigen.
# Aufruf: python -X utf8 fix560_kopf.py <feat_557m.h>
# Reihenfolge der 557d-Hostschritte (aus V57-feat_557m.h):
# fix560_557d.py -> fix560_kopf.py -> fix560_tri124.py -> fix560_split126.py
# -> fix560_tri124.py -> fix560_557d.py (idempotent, nur Snap nachzieht).
import re, sys
p = sys.argv[1]
H = open(p, encoding='utf-8').read()

def repl_pal(H, nm):
    m = re.search(r'static const unsigned char ' + nm + r'(?:\[[^\]]*\])? = \{', H)
    s = m.end(); e = H.index('};', s)
    vals = [int(x) for x in re.findall(r'\d+', H[s:e])]
    for i in range(248, 256):
        r, g, b = vals[i*3:i*3+3]
        vals[i*3]   = int(r * 0.84 + 19)
        vals[i*3+1] = int(g * 0.84 + 15)
        vals[i*3+2] = int(b * 0.84 + 12)
    lines = []
    for i in range(0, len(vals), 24):
        lines.append(','.join(str(v) for v in vals[i:i+24]) + ',')
    return H[:s] + '\n' + '\n'.join(lines) + '\n' + H[e:]

for nm in ('kFig557APal', 'kFig557GPal', 'kFig557SPal'):
    H = repl_pal(H, nm)
open(p, 'w', encoding='utf-8', newline='').write(H)
print('KOPF_OK Eintraege 248-255 in A/G/S gedaempft')
