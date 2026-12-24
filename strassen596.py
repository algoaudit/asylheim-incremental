# -*- coding: utf-8 -*-
"""596 Validator (strassen596.py, Spur 596): Hindernisse (Gebaeude/Hecken/Laternen/Autos aus Code+Tabellen)
gegen ECHTE OSM-Fahrbahnen (region.json.gz, kl<=3 + LAB/Bahnhof-Service kl4 nah POI).
Zusatz: 596-Tuer/Schaufenster-Zonen (Laternen vor Shop-Fronten = 0).
Aufruf: python -X utf8 validate596.py [worktree]
Exit 1 wenn Treffer."""
import json, gzip, math, re, sys, pathlib
from pyproj import Transformer
import shapely as S
from shapely.strtree import STRtree
WT = pathlib.Path(sys.argv[1]) if len(sys.argv) > 1 else pathlib.Path(r"G:\Arnold\VS-Code\Asylheim-PS2\worktrees\596-p0-hesepe-satellit-karte")
project = Transformer.from_crs(4326, '+proj=aeqd +lat_0=52.4430929 +lon_0=7.962409 +ellps=WGS84 +units=m', always_xy=True).transform
def xy(gs): return list(zip(*project([g['lon'] for g in gs], [g['lat'] for g in gs])))
def roadtype(k):
    for i, ls in enumerate(('motorway trunk primary','secondary tertiary','residential unclassified living_street road','service busway','track')):
        if (k or '').split('_')[0] in ls.split(): return i
    return 5
WIDTH = [7.5, 6.5, 5.5, 3.5, 2.75, 1.8, 3.0]
def num(x, default):
    m = re.match(r'^([0-9]+(?:[.,][0-9]+)?)\s*m?$', str(x))
    return float(m.group(1).replace(',', '.')) if m else default
d = json.load(gzip.open(r"G:\Arnold\VS-Code\Asylheim-PS2\arbeit\569\gen\477-hesepe\region.json.gz"))
segs = []
for w in d['elements']:
    t = w.get('tags', {}); geom = w.get('geometry') or []
    if w.get('type') == 'relation' or len(geom) < 2 or 'highway' not in t: continue
    if w['id'] == 178084026: continue  # Feuerwehr-Hofschleife an der Westwand (522d-Bestand, Zufahrt, keine Durchgangsfahrbahn)
    if t.get('access') in ('private','no') or t.get('motor_vehicle') == 'no': continue
    kl = roadtype(t.get('highway',''))
    if kl > 4: continue
    width = max(.5, min(30, num(t.get('width'), WIDTH[kl])))
    if kl <= 4: width = max(width, 2.3)
    # kl4 nur im LAB-/Bahnhof-Umfeld (Zufahrten), sonst Feldwege draussen lassen
    ln = S.LineString(xy(geom))
    if kl == 4 and not (ln.distance(S.Point(-832,563)) < 350 or ln.distance(S.Point(330,-400)) < 350):
        continue
    segs.append((kl, width, ln, t.get('name','')))
tree = STRtree([s[2] for s in segs])
def road_area(poly):
    tot = 0.0
    for ix in tree.query(poly.buffer(2)):
        kl, wdt, ln, nm = segs[ix]
        tot += poly.intersection(ln.buffer(wdt/2)).area
    return tot
def road_dist(poly):
    best = 1e9
    for ix in tree.query(poly.buffer(30)):
        kl, wdt, ln, nm = segs[ix]
        best = min(best, poly.exterior.distance(ln) - wdt/2 if hasattr(poly,'exterior') else ln.distance(poly) - wdt/2)
        best = min(best, ln.distance(poly) - wdt/2)
    return best

vd = (WT/'play469_village_data.h').read_text(encoding='utf-8', errors='replace')
main = (WT/'play469_main.cpp').read_text(encoding='utf-8', errors='replace')
blds = []
yaw_of = {}
for line in vd.splitlines():
    m = re.match(r'\s*\{"([a-z0-9_]+)",\s*(\d+),\s*(-?[\d.]+)f,\s*(-?[\d.]+)f,\s*(-?[\d.]+)f,\s*(-?[\d.]+)f,\s*(\d),', line)
    if m:
        blds.append((m.group(1), int(m.group(2)), float(m.group(3)), float(m.group(4)), float(m.group(5)), float(m.group(6)), int(m.group(7))))
        mm = re.search(r',\s*(-?[\d.]+)f,\s*(-?[\d.]+)f\}\s*,', line)
        yaw_of[m.group(1)] = float(mm.group(1)) if mm else 0.0
def rot_poly(x, y, w, dd, yaw):
    if yaw == 0.0: return S.box(x-w/2, y-dd/2, x+w/2, y+dd/2)
    c, s = math.cos(yaw), math.sin(yaw); pts = []
    for du, dv in ((1,1),(1,-1),(-1,-1),(-1,1)):
        u, v = du*w/2, dv*dd/2; pts.append((x + c*u - s*v, y + s*u + c*v))
    return S.Polygon(pts)

fails = []
def hit(name, kind, poly, margin=0.0):
    a = road_area(poly.buffer(margin) if margin else poly)
    if a > 0.05:
        fails.append((name, kind, round(a,2))); print(f"  TREFFER {kind:8s} {name:28s} Fahrbahn {a:.2f} m2")
    return a

print(f"Segmente echt: {len(segs)}, Gebaeude: {len(blds)}")
print("== Gebaeude auf Fahrbahn (yaw-korrekt, >0.05m2) ==")
for bid, typ, x, y, w, dd, tn in blds:
    if typ == 7: continue
    if bid == 'feuerwehr':
        # 522d4-Builder ignoriert die Tabellenzeile (outlets476-KSK-Haus,
        # Frame522d4 (83.837,-284.102) A=-0.4454, Fluegel u -10.7..10.7,
        # v 0..17.4). Geprueft wird der echte Fluegel (Ecken aus Frame-pt).
        import math as _m
        _c, _s = _m.cos(-0.4454), _m.sin(-0.4454)
        _pts = []
        for _u, _v in ((-10.7,0.0),(10.7,0.0),(10.7,17.4),(-10.7,17.4)):
            _pts.append((83.837 + _c*_u - _s*_v, -284.102 + _s*_u + _c*_v))
        hit('geb_feuerwehr_fluegel', 'geb', S.Polygon(_pts))
        continue
    hit('geb_'+bid, 'geb', rot_poly(x, y, w, dd, yaw_of.get(bid,0.0)))

print("== Fronthecken auf Fahrbahn ==")
GAP = [(-2.1,2.1),(38.8,41.2),(48.8,51.2),(-48.1,-45.9),(-31.9,-28.1),(36.1,39.9)]
for bid, typ, x, y, w, dd, tn in blds:
    if typ != 4 or bid in ('kirche','schule','bahnhof','feuerwehr','sportheim') or yaw_of.get(bid,0.0) != 0.0: continue
    if y > -20 or y < -54: continue
    fd = 1.0 if tn else -1.0; hoff = 0.12 if y < -47 else 0.75
    hy = y + fd*(dd*0.5+hoff)
    for (a,b) in [(x-w*0.5-0.4, x-0.95),(x+0.95, x+w*0.5+0.4)]:
        cuts = sorted([a,b]+[g for lo,hi in GAP for g in (lo,hi) if a<g<b])
        for i in range(len(cuts)-1):
            mid=(cuts[i]+cuts[i+1])/2
            if any(lo<mid<hi for lo,hi in GAP): continue
            if cuts[i+1]-cuts[i] < 0.25: continue
            hit(f'hecke_{bid}', 'hecke', S.box(cuts[i], hy-0.175, cuts[i+1], hy+0.175))

print("== Laternen (lampXY-Tabellen aus main) ==")
lamps = []
for nm in ('lampXY','lampXY2','lampXY3','lampX4'):
    for m in re.finditer(nm+r'\[\d+\]\[[^\]]*\]\s*=\s*\{(.*?)\};', main, re.S):
        for pm in re.finditer(r'\{(-?[\d.]+)f?,\s*(-?[\d.]+)f?', m.group(1)):
            lamps.append((f"{nm}@{pm.group(0)}", float(pm.group(1)), float(pm.group(2))))
print(f"  Laternen gefunden: {len(lamps)}")
for nm, lx, ly in lamps:
    hit(nm, 'laterne', S.box(lx-0.18, ly-0.18, lx+0.18, ly+0.18))

print("== Parkautos (makeCar + Tank-Limo) ==")
cars = []
for m in re.finditer(r'makeCar\((-?[\d.]+)f?,\s*(-?[\d.]+)f?', main):
    cars.append((f"makeCar@{m.group(1)},{m.group(2)}", float(m.group(1)), float(m.group(2)), 4.85, 2.0))
print(f"  Autos gefunden: {len(cars)}")
for nm, cx, cy, w, dd in cars:
    hit(nm, 'auto', S.box(cx-w/2, cy-dd/2, cx+w/2, cy+dd/2))
lm = re.search(r'int limo559 = addMeshInst\(kCar559NearA\[0\],\s*(-?[\d.]+)f?,\s*(-?[\d.]+)f?,\s*(-?[\d.]+)f?,\s*(-?[\d.]+)f?', main)
if lm:
    _x, _y, _yaw = float(lm.group(1)), float(lm.group(2)), float(lm.group(4))
    _c, _s = math.cos(_yaw), math.sin(_yaw); _pts = []
    for _du, _dv in ((2.42,0.98),(2.42,-0.98),(-2.42,-0.98),(-2.42,0.98)):
        _pts.append((_x + _c*_du - _s*_dv, _y + _s*_du + _c*_dv))
    hit('tank_limo', 'auto', S.Polygon(_pts))
    print(f"  Tank-Limo geprueft bei ({lm.group(1)},{lm.group(2)}) yaw={_yaw}")

print("== Gebaeude gegen Gebaeude (Ueberlappung) ==")
_core = [(bid, typ, x, y, w, dd) for bid, typ, x, y, w, dd, tn in blds if typ != 7]
for _i in range(len(_core)):
    for _j in range(_i + 1, len(_core)):
        (b1, _t1, x1, y1, w1, d1), (b2, _t2, x2, y2, w2, d2) = _core[_i], _core[_j]
        if abs(x1 - x2) > (w1 + w2) / 2 + 1 or abs(y1 - y2) > (d1 + d2) / 2 + 1: continue
        _a = rot_poly(x1, y1, w1, d1, yaw_of.get(b1, 0.0)); _b = rot_poly(x2, y2, w2, d2, yaw_of.get(b2, 0.0))
        _inter = _a.intersection(_b).area
        if _inter > 0.05:
            fails.append((f'geb_{b1}Xgeb_{b2}', 'ueberlapp', round(_inter, 2))); print(f"  UEBERLAPP {b1} x {b2}: {_inter:.2f} m2")

print("== Heimzaun (y=-14.5) gegen Gebaeude ==")
fences = []
for m in re.finditer(r'addBoxPTex\((-?[\d.]+)(?:f)?,\s*(-?[\d.]+)f?,\s*-0\.15f,\s*([\d.]+)(?:f)?,\s*0\.08f,\s*2\.35f,\s*fenceCol', main):
    fences.append((float(m.group(1)), float(m.group(2)), float(m.group(3))))
print(f"  Zaunsegmente gefunden: {len(fences)}")
for bid, typ, x, y, w, dd, tn in blds:
    if typ == 7: continue
    bpoly = rot_poly(x, y, w, dd, yaw_of.get(bid, 0.0))
    for fx, fy, fw in fences:
        fpoly = S.box(fx-fw/2, fy-0.04, fx+fw/2, fy+0.04)
        inter = bpoly.intersection(fpoly).area
        if inter > 0.05:
            fails.append((f'zaun_{bid}', 'zaun', round(inter, 2))); print(f"  ZAUN durch Gebaeude {bid}: {inter:.2f} m2")

print("== 596-Tuer-/Schaufenster-Zonen: Laternen vor Shop-Fronten ==")
shops = [(b[0],b[2],b[3],b[4],b[5],b[6]) for b in blds if b[1] < 4]
for bid,x,y,w,dd,tn in shops:
    fy = y + (dd/2 if tn else -dd/2); fd = 1 if tn else -1
    zone = S.box(x-w/2-0.5, min(fy, fy+fd*2.6), x+w/2+0.5, max(fy, fy+fd*2.6))
    dw = S.box(x-w*0.3-0.9, min(fy, fy+fd*2.6), x-w*0.3+0.9, max(fy, fy+fd*2.6))
    ew = S.box(x+w*0.3-0.9, min(fy, fy+fd*2.6), x+w*0.3+0.9, max(fy, fy+fd*2.6))
    dd_ = S.box(x-1.3, min(fy, fy+fd*2.6), x+1.3, max(fy, fy+fd*2.6))
    for nm, lx, ly in lamps:
        p = S.Point(lx, ly)
        if dw.contains(p): fails.append((f"laterne {nm}",'fenster',bid)); print(f"  SCHAUFENSTER {bid} West: {nm} ({lx},{ly})")
        if ew.contains(p): fails.append((f"laterne {nm}",'fenster',bid)); print(f"  SCHAUFENSTER {bid} Ost: {nm} ({lx},{ly})")
        if dd_.contains(p): fails.append((f"laterne {nm}",'tuer',bid)); print(f"  TUER {bid}: {nm} ({lx},{ly})")

print(f"\nVALIDATE596: {len(fails)} Treffer -> {'FEHLER' if fails else 'OK (0)'}")
sys.exit(1 if fails else 0)
