"""509w: Fahrzeug-Meshes in drei Stufen (play469_meshes_embedded.h).

Start ist der V46-Header (Release-Karosserien 509s, mit V46-Masstabelle
im Code). Nah-Stufe (49-55) bleibt UNVERAENDERT (Release-Meshes bis
~17 m). Mittel-Stufe (85-91, ~990 Tris):
Kantenkollaps mit Farb-/Normalen-/Abweichungsschutz, Flip-Schutz,
Mindestwinkel, Rand-Pinnen, Farb-Ueberlebensgarantie; eigene Vertex-
Segmente (angehaengt), IDs 85-91 vor MESH_COUNT=92. Tueren (59-72):
wie 509v auf <=38 dezimiert. Raeder (56-58): prozeduraler 10-Eck-
Zylinder mit Felgenscheibe, 60 Dreiecke (509v-Stand, Probe-verglichen).
Alle uebrigen Meshes bleiben unveraendert.
Aufruf: python -X utf8 build_meshes509w.py [header-pfad]

539b: Bake-Schritt (bake539 unten) -- Prelight-Faktoren je Vertex fuer
Auto-Meshes (49-55, 59-72, 85-91, 92-105) + geglaettete Karosserie-
normalen; neues Array g_ps2MeshVertCols im Header. Laeuft auch als
Nur-Bake auf 92/106-Def-Headern (509w-Segmente unveraendert, nur
Tri-Normalen + VC-Array neu).
"""
import math
import re
import sys
from collections import Counter, defaultdict

P = sys.argv[1] if len(sys.argv) > 1 else "play469_meshes_embedded.h"
txt = open(P, encoding="utf-8", newline="").read()
assert "\r" not in txt, "LF erwartet"

vi = txt.index("static const Ps2MeshVert g_ps2MeshVerts[]")
ti = txt.index("static const Ps2MeshTri g_ps2MeshTris[]")
di = txt.index("static const Ps2MeshDef g_ps2Meshes[MESH_COUNT]")
vend = txt.index("};", vi)
tend = txt.index("};", ti)
dend = txt.index("};", di)

verts = [(int(a), int(b), int(c)) for a, b, c in re.findall(r"\{(-?\d+),\s*(-?\d+),\s*(-?\d+)\}", txt[vi:vend])]
tris_old = [tuple(int(x) for x in m) for m in re.findall(r"\{(-?\d+),\s*(-?\d+),\s*(-?\d+),\s*(-?\d+),\s*(-?\d+),\s*(-?\d+),\s*(-?\d+),\s*(-?\d+),\s*(-?\d+)\}", txt[ti:tend])]
defs = []
for m in re.finditer(r"\{(\d+),\s*(\d+),\s*(\d+),\s*(\d+),\s*([\d.]+f?),\s*([\d.]+f?)\}", txt[di:dend]):
    defs.append([int(m[1]), int(m[2]), int(m[3]), int(m[4]), m[5], m[6]])
# 539b: 85 = V46-Ausgang (voller Lauf unten), 92/106 = 509w-/509y-
# Ergebnis (Nur-Bake-Zweig nach bake539). Pruefung im jeweiligen Zweig.
print("verts=%d tris=%d" % (len(verts), len(tris_old)))

MID_TGT = {49: 990, 50: 990, 51: 990, 52: 990, 53: 990, 54: 990, 55: 1100}
DOOR_TGT = 38


def sub(a, b):
    return (a[0] - b[0], a[1] - b[1], a[2] - b[2])


def cross(a, b):
    return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])


def tri_normal(p, q, r):
    n = cross(sub(q, p), sub(r, p))
    ln = math.sqrt(n[0] * n[0] + n[1] * n[1] + n[2] * n[2])
    if ln < 1e-9:
        return None, 0.0
    return (n[0] / ln, n[1] / ln, n[2] / ln), ln * 0.5


# --- 539b Auto-Prelight-Bake -------------------------------------------------
# Je Vertex ein RGB-Faktor (Byte, 255 = neutral) aus Flaechen-AO ueber
# geglaettete Stuetznormalen: Himmelsanteil (Normalen-Z), Konkavitaet
# (Normalenstreuung der Inzidenzflaechen), Hoehe (Unterkante dunkler)
# und Radhaus-Zone. Gebacken werden nur Nicht-Flach-Gruppen; Fenster,
# Glas, Lichter und Reifen bleiben Faktor 255 (flach, harte Kanten).
# Geteilt genutzte Vertices (Bas- + Park-Tueren) werden ueber die
# Vereinigung ihrer Dreiecke gebacken. Die Stuetznormalen sind die
# geglaetteten Karosserienormalen des Bakes selbst; die gespeicherten
# Tri-Normalen bleiben original (Glatt-Schreiben verworfen, s. u.).
FLAT539 = {(30, 28, 26), (2, 2, 2), (0, 0, 0), (5, 5, 5), (30, 30, 34),
           (52, 70, 92), (28, 38, 50), (204, 204, 204), (216, 240, 255)}
BAKE539 = list(range(49, 56)) + list(range(85, 92)) + list(range(59, 73)) + list(range(92, 106))


def _unit539(v):
    ln = math.sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2])
    if ln < 1e-9:
        return None
    return (v[0] / ln, v[1] / ln, v[2] / ln)


def bake539(vlist, tlist, dlist, smooth=False):
    # smooth=False (539b-Befund): Tri-Normalen NICHT zurueckschreiben.
    # Emit nutzt dieselbe Normale fuer Backface-Culling und Sonne;
    # geglaettete Normalen liessen im Ship-Fenster ~25 % mehr Dreiecke
    # durchs Culling (Frame 1: 2203 statt 1785) -- verworfen. Die
    # Stuetznormalen oben (AO-Faktor) bleiben geglaettet.
    vc = [(255, 255, 255)] * len(vlist)
    newt = [list(t) for t in tlist]
    groups539 = {}
    for mid in BAKE539:
        if mid >= len(dlist):
            continue
        d = dlist[mid]
        groups539.setdefault((d[0], d[1]), []).append(mid)
    baked_verts = 0
    fac_sum = 0.0
    fac_min, fac_max = 1.0, 0.0
    for (vOff, vCnt), mids in groups539.items():
        gtis = []
        for mid in mids:
            d = dlist[mid]
            gtis.extend(range(d[2], d[2] + d[3]))
        v2t = {}
        for gi in gtis:
            t = tlist[gi]
            for k in t[:3]:
                v2t.setdefault(k, []).append(gi)
        zs = [vlist[vOff + k][2] for k in range(vCnt)]
        zMin, zMax = min(zs), max(zs)
        xMax = max(abs(vlist[vOff + k][0]) for k in range(vCnt)) or 1
        zSpan = float(zMax - zMin) or 1.0
        for gv in range(vOff, vOff + vCnt):
            inc = [gi for gi in v2t.get(gv, ()) if tuple(tlist[gi][6:9]) not in FLAT539]
            if not inc:
                continue
            acc = [0.0, 0.0, 0.0]
            cnt = 0
            for gi in inc:
                t = tlist[gi]
                n, _a = tri_normal(vlist[t[0]], vlist[t[1]], vlist[t[2]])
                if n is None:
                    n = _unit539((float(t[3]), float(t[4]), float(t[5])))
                if n is None:
                    continue
                acc[0] += n[0]; acc[1] += n[1]; acc[2] += n[2]
                cnt += 1
            if cnt == 0:
                continue
            ln = math.sqrt(acc[0] * acc[0] + acc[1] * acc[1] + acc[2] * acc[2])
            nz = acc[2] / ln if ln > 1e-9 else 0.0
            ratio = ln / cnt
            sky = 0.90 + 0.10 * nz
            conc = 0.82 + 0.18 * ratio
            zRel = (vlist[gv][2] - zMin) / zSpan
            hgt = 0.85 + 0.15 * zRel
            arch = 0.86 if (abs(vlist[gv][0]) >= 0.72 * xMax and zRel <= 0.30) else 1.0
            f = sky * conc * hgt * arch
            f = 0.42 if f < 0.42 else (1.0 if f > 1.0 else f)
            b = int(round(f * 255.0))
            vc[gv] = (b, b, b)
            baked_verts += 1
            fac_sum += f
            fac_min = min(fac_min, f); fac_max = max(fac_max, f)
    smoothed = 0
    for mid in (BAKE539 if smooth else ()):
        if mid >= len(dlist):
            continue
        d = dlist[mid]
        edge2t = {}
        for gi in range(d[2], d[2] + d[3]):
            t = tlist[gi]
            for e in ((t[0], t[1]), (t[1], t[2]), (t[2], t[0])):
                edge2t.setdefault(tuple(sorted(e)), []).append(gi)
        for gi in range(d[2], d[2] + d[3]):
            t = tlist[gi]
            if tuple(t[6:9]) in FLAT539:
                continue
            n0 = _unit539((float(t[3]), float(t[4]), float(t[5])))
            if n0 is None:
                continue
            acc = [n0[0], n0[1], n0[2]]
            nb = 0
            for e in ((t[0], t[1]), (t[1], t[2]), (t[2], t[0])):
                for gj in edge2t.get(tuple(sorted(e)), ()):
                    if gj == gi:
                        continue
                    tj = tlist[gj]
                    if tuple(tj[6:9]) != tuple(t[6:9]):
                        continue
                    nj = _unit539((float(tj[3]), float(tj[4]), float(tj[5])))
                    if nj is None:
                        continue
                    if n0[0] * nj[0] + n0[1] * nj[1] + n0[2] * nj[2] <= 0.707:
                        continue
                    acc[0] += nj[0]; acc[1] += nj[1]; acc[2] += nj[2]
                    nb += 1
            if nb == 0:
                continue
            na = _unit539(tuple(acc))
            if na is None or na[0] * n0[0] + na[1] * n0[1] + na[2] * n0[2] <= 0.86:
                continue
            newt[gi][3] = max(-127, min(127, int(round(na[0] * 127))))
            newt[gi][4] = max(-127, min(127, int(round(na[1] * 127))))
            newt[gi][5] = max(-127, min(127, int(round(na[2] * 127))))
            smoothed += 1
    print("539b-Bake: %d Verts gebacken (Faktor %.3f..%.3f, Mittel %.3f), %d Tri-Normalen geglaettet" % (
        baked_verts, fac_min, fac_max, (fac_sum / baked_verts if baked_verts else 1.0), smoothed))
    return vc, [tuple(t) for t in newt]


def _vc_block539(vc, dlist):
    # Kompakt: ein Faktor-Byte je Vertex der gebackenen Bereiche
    # (geteilte Bereiche einmal), Offset je Mesh-Id. Haelt das ELF
    # klein (539b-Befund: 96-KB-Vollarray kippte Ship-Kosten, s. Bericht).
    offs = []
    facs = []
    stored = {}
    for mid in range(len(dlist)):
        if mid not in BAKE539:
            offs.append(0)
            continue
        d = dlist[mid]
        key = (d[0], d[1])
        if key not in stored:
            stored[key] = len(facs)
            for gv in range(d[0], d[0] + d[1]):
                facs.append(vc[gv][0])
        offs.append(stored[key])
    flines = []
    for i in range(0, len(facs), 16):
        flines.append("    " + ", ".join(str(b) for b in facs[i:i + 16]) + ",")
    olines = []
    for i in range(0, len(offs), 16):
        olines.append("    " + ", ".join(str(o) for o in offs[i:i + 16]) + ",")
    return ("// 539b Auto-Prelight: Faktor (255 = neutral/flach) je gebackenem Vertex,\n"
            "// kompakt je Mesh-Bereich; Offset je Mesh-Id (Bake: build_meshes509w.py).\n"
            "static const unsigned char g_ps2MeshVertFactors539[] = {\n" + "\n".join(flines) + "\n};\n"
            "static const unsigned short g_ps2MeshVertOff539[MESH_COUNT] = {\n" + "\n".join(olines) + "\n};\n")


if len(defs) != 85:
    # Nur-Bake auf 509w-/509y-Header: Segmente/Defs byte-gleich lassen,
    # nur geaenderte Tri-Zeilen (Normalen) + VC-Array neu schreiben.
    assert len(defs) in (92, 106), len(defs)
    vc539, tris539 = bake539(verts, tris_old, defs)
    tri_idx539 = 0
    out_lines539 = []
    tri_re539 = r"\{(-?\d+),\s*(-?\d+),\s*(-?\d+),\s*(-?\d+),\s*(-?\d+),\s*(-?\d+),\s*(-?\d+),\s*(-?\d+),\s*(-?\d+)\}"
    for line539 in txt[ti:tend + 3].split("\n"):
        found539 = re.findall(tri_re539, line539)
        if not found539:
            out_lines539.append(line539)
            continue
        idxs539 = list(range(tri_idx539, tri_idx539 + len(found539)))
        tri_idx539 += len(found539)
        if all(tris539[i] == tris_old[i] for i in idxs539):
            out_lines539.append(line539)
        else:
            out_lines539.append("    " + ", ".join("{%d, %d, %d, %d, %d, %d, %d, %d, %d}" % tris539[i] for i in idxs539) + ",")
    assert tri_idx539 == len(tris_old), tri_idx539
    # VC-Array ans Ende (nach den Defs): alle bestehenden Array-Adressen
    # bleiben wie in der Referenz (Layout-Fix, s. 539b-Befund im Bericht).
    new_txt539 = txt[:ti] + "\n".join(out_lines539) + txt[tend + 3:dend + 3] + _vc_block539(vc539, defs) + txt[dend + 3:]
    open(P, "w", encoding="utf-8", newline="").write(new_txt539)
    print("539b-Nur-Bake geschrieben: %d bytes; CR=%d" % (len(new_txt539), new_txt539.count(chr(13))))
    raise SystemExit(0)


def decimate(vseg, seg_tris, target, label):
    """vseg: lokale Vertex-Positionen (float-Tripel ok), seg_tris: (a,b,c,r,g,b) lokal.
    Gibt (neue Positionen je lokalem Index, verbliebene Tris (a,b,c,r,g,b)) zurueck."""
    pos = [tuple(float(x) for x in v) for v in vseg]
    tris = [[a, b, c, r, g, bl] for (a, b, c, r, g, bl) in seg_tris if len({a, b, c}) == 3]  # 509w: degenerierte Quell-Dreiecke (V46) raus
    alive = [True] * len(tris)
    v_alive = [True] * len(pos)
    col_count = Counter((t[3], t[4], t[5]) for t in tris)
    rem_col = Counter(col_count)  # lebende Dreiecke je Farbe (Haerte-Garantie unten)
    # Garantie nur fuer klar getrennte Farben (Abstand >45 zu jeder anderen):
    # feine Abstufungen duerfen ineinander aufgehen, Lichter/Glas nicht.
    uniq_cols = list(col_count)
    protected = set()
    for i2, c2 in enumerate(uniq_cols):
        if all(math.dist(c2, o2) > 45 for j2, o2 in enumerate(uniq_cols) if j2 != i2):
            protected.add(c2)
    count = len(tris)

    def build_index():
        v2t = defaultdict(set)
        edges = {}
        for i, t in enumerate(tris):
            if not alive[i]:
                continue
            for k in range(3):
                v2t[t[k]].add(i)
            for k in range(3):
                e = tuple(sorted((t[k], t[(k + 1) % 3])))
                edges.setdefault(e, []).append(i)
        return v2t, edges

    def edge_cost(u, v, inc, edges, color_w, boundary_factor):
        p, q = pos[u], pos[v]
        L = math.dist(p, q)
        if L < 1e-6:
            return -1.0
        nors = []
        cols = []
        for i in inc:
            t = tris[i]
            n, _ = tri_normal(pos[t[0]], pos[t[1]], pos[t[2]])
            if n is None:
                return -1.0
            nors.append(n)
            cols.append((t[3], t[4], t[5]))
        spread_n = 0.0
        for i in range(len(nors)):
            for j in range(i + 1, len(nors)):
                d = nors[i][0] * nors[j][0] + nors[i][1] * nors[j][1] + nors[i][2] * nors[j][2]
                spread_n = max(spread_n, 1.0 - d)
        spread_c = 0.0
        for i in range(len(cols)):
            for j in range(i + 1, len(cols)):
                d = math.dist(cols[i], cols[j])
                spread_c = max(spread_c, d)
        # Ebenen-Abweichung der Zielposition (haelt die Flaeche ruhig/sauber)
        mid = tuple((p[k] + q[k]) * 0.5 for k in range(3))
        dev = 0.0
        for idx2, i in enumerate(inc):
            t = tris[i]
            n = nors[idx2]
            p0 = pos[t[0]]
            dev += abs((mid[0] - p0[0]) * n[0] + (mid[1] - p0[1]) * n[1] + (mid[2] - p0[2]) * n[2])
        dev /= max(len(inc), 1)
        cost = L * (1.0 + 10.0 * spread_n + color_w * spread_c / 25.0) + 3.0 * dev
        if any(col_count[c] < 200 for c in cols):
            cost *= 300.0  # seltene Farben (Lichter/Glas-Details) schuetzen
        if len(inc) == 1:
            cost *= boundary_factor  # Randkante: erst spaet kollabieren
        # Radhaus-Zone (tief, aussen) mild schuetzen
        for w in (pos[u], pos[v]):
            if abs(w[0]) > 550 and w[2] < 380:
                cost *= 1.8
                break
        return cost

    def try_collapse(u, v, inc, v2t, dot_min=0.10, area_min=9.0, bset=frozenset(), endpoints=True):
        affected = set()
        for i in v2t.get(u, set()) | v2t.get(v, set()):
            if alive[i]:
                affected.add(i)
        # Haerte-Garantie: nie die letzte Flaeche einer getrennten Farbe loeschen
        kills = Counter(tuple(tris[i][3:]) for i in affected if u in tris[i][:3] and v in tris[i][:3])
        if any(c in protected and rem_col[c] - n < 1 for c, n in kills.items()):
            return False
        # Zielpositionen: Mitte, sonst Endpunkte (loest festsitzende Tueren).
        # Rand-Punkte (Silhouette: Radhaeuser/Fenster-/Bodenränder) festpinnen:
        # ein Rand-Vertex wandert nie in die Mitte, hoechstens auf den Partner.
        mid = tuple((pos[u][k] + pos[v][k]) * 0.5 for k in range(3))
        if u in bset and v in bset:
            cands = [pos[u], pos[v]]
        elif u in bset:
            cands = [pos[u]]
        elif v in bset:
            cands = [pos[v]]
        elif endpoints:
            cands = [mid, pos[u], pos[v]]
        else:
            cands = [mid]
        for cand in cands:
            ok = True
            for i in affected:
                t = tris[i]
                if u in t[:3] and v in t[:3]:
                    continue  # verschwindet ohnehin
                n_old, _ = tri_normal(pos[t[0]], pos[t[1]], pos[t[2]])
                np_ = [cand if x in (u, v) else pos[x] for x in t[:3]]
                n_new, area = tri_normal(np_[0], np_[1], np_[2])
                if n_new is None or area < area_min:
                    ok = False
                    break
                # Mindestwinkel: keine Nadel-Dreiecke (zerfranste Kanten)
                angs_ok = True
                for vi in range(3):
                    e1 = sub(np_[(vi + 1) % 3], np_[vi])
                    e2 = sub(np_[(vi + 2) % 3], np_[vi])
                    l1 = math.sqrt(sum(x * x for x in e1)); l2 = math.sqrt(sum(x * x for x in e2))
                    if l1 < 1e-6 or l2 < 1e-6:
                        angs_ok = False; break
                    cs = sum(e1[k] * e2[k] for k in range(3)) / (l1 * l2)
                    if cs > 0.978 or cs < -0.978:
                        angs_ok = False; break
                if not angs_ok:
                    ok = False
                    break
                if n_old is not None:
                    d = n_new[0] * n_old[0] + n_new[1] * n_old[1] + n_new[2] * n_old[2]
                    if d < dot_min:
                        ok = False
                        break
            if not ok:
                continue
            # ausfuehren: u stirbt, v traegt die Zielposition; v2t frisch halten
            for i in affected:
                for x in set(tris[i][:3]):
                    v2t[x].discard(i)
            for i in affected:
                t = tris[i]
                if u in t[:3] and v in t[:3]:
                    alive[i] = False
                else:
                    tris[i] = [v if x == u else x for x in t[:3]] + t[3:]
                    for x in set(tris[i][:3]):
                        v2t[x].add(i)
            pos[v] = cand
            v_alive[u] = False
            for c, n in kills.items():
                rem_col[c] -= n
            return True
        return False

    def collapse_loop(color_w, bf, dot_min, area_min, pin=False, maxlen=1e18, endpoints=True):
        nonlocal count
        while count > target:
            v2t, edges = build_index()
            bset = set()
            if pin:
                for e2, inc2 in edges.items():
                    if len(inc2) == 1:
                        bset.add(e2[0]); bset.add(e2[1])
            cand = []
            for (u, v), inc in edges.items():
                if not (v_alive[u] and v_alive[v]):
                    continue
                if pin and (u in bset or v in bset) and math.dist(pos[u], pos[v]) > maxlen:
                    continue
                if not pin and math.dist(pos[u], pos[v]) > maxlen:
                    continue
                c = edge_cost(u, v, inc, edges, color_w, bf)
                if c >= 0:
                    cand.append((c, u, v))
            if not cand:
                break
            cand.sort()
            progressed = False
            gone = set()
            for c, u, v in cand:
                if count <= target:
                    break
                if u in gone or v in gone or not (v_alive[u] and v_alive[v]):
                    continue
                # inzidente Dreiecke frisch
                inc_now = [i for i in (v2t.get(u, set()) | v2t.get(v, set())) if alive[i]]
                drop = sum(1 for i in inc_now if u in tris[i][:3] and v in tris[i][:3])
                if drop == 0:
                    continue  # kein Gewinn
                before = count
                if try_collapse(u, v, inc_now, v2t, dot_min, area_min, bset, endpoints):
                    count = sum(1 for a in alive if a)
                    progressed = True
                    gone.add(u)
                    if count >= before:
                        pass
            if not progressed:
                break

    def flip_unlock():
        """Diagonalen-Flip in Vierecken gleicher Farbe (entsperrt festsitzende Netze)."""
        v2t, edges = build_index()
        for (u, v), inc in list(edges.items()):
            if len(inc) != 2:
                continue
            i1, i2 = inc
            t1, t2 = tris[i1], tris[i2]
            if t1[3:] != t2[3:]:
                continue  # nur gleiche Farbe flippen
            a = [x for x in t1[:3] if x not in (u, v)]
            b = [x for x in t2[:3] if x not in (u, v)]
            if len(a) != 1 or len(b) != 1:
                continue
            a, b = a[0], b[0]
            if a == b or tuple(sorted((a, b))) in edges:
                continue
            n1, _ = tri_normal(pos[t1[0]], pos[t1[1]], pos[t1[2]])
            n2, _ = tri_normal(pos[t2[0]], pos[t2[1]], pos[t2[2]])
            if n1 is None or n2 is None:
                continue
            avg = tuple(n1[k] + n2[k] for k in range(3))
            la = math.sqrt(sum(x * x for x in avg))
            if la < 1e-6:
                continue
            avg = tuple(x / la for x in avg)
            ok = True
            new_tris = []
            for (x, y, z) in ((a, b, u), (a, b, v)):
                nn, ar = tri_normal(pos[x], pos[y], pos[z])
                if nn is None or ar < 9.0:
                    ok = False
                    break
                if nn[0] * avg[0] + nn[1] * avg[1] + nn[2] * avg[2] < 0:
                    x, y = y, x
                    nn, ar = tri_normal(pos[x], pos[y], pos[z])
                if nn[0] * avg[0] + nn[1] * avg[1] + nn[2] * avg[2] < 0.35:
                    ok = False
                    break
                new_tris.append([x, y, z])
            if not ok:
                continue
            tris[i1] = new_tris[0] + t1[3:]
            tris[i2] = new_tris[1] + t2[3:]
            return True
        return False

    for phase, cw, bf, dm, am, pin, maxlen, ep in ((0, 1.0, 5.0, 0.10, 9.0, True, 260.0, False), (1, 0.35, 3.0, 0.02, 9.0, True, 380.0, False), (2, 0.10, 1.5, 0.0, 4.0, True, 420.0, True)):
        collapse_loop(cw, bf, dm, am, pin, maxlen, ep)
        print("  %s Phase %d: %d Tris (Ziel %d)" % (label, phase, count, target))
        if count <= target:
            break
    rounds = 0
    while count > target and rounds < 80:
        rounds += 1
        if not flip_unlock():
            break
        collapse_loop(0.10, 1.0, 0.0, 4.0)

    def vertex_remove():
        """Entfernt einen Innen-Vertex (gleiche Farbe ringsum) und fuellt das Loch
        per Ohr-Clipping in der Projektion auf die Ring-Normale (Newell)."""
        nonlocal count
        v2t, edges = build_index()
        for v in range(len(pos)):
            if not v_alive[v]:
                continue
            inc = [i for i in v2t.get(v, set()) if alive[i]]
            if not (3 <= len(inc) <= 10):
                continue
            if any(len(edges[tuple(sorted((v, x)))]) != 2 for t in [tris[i] for i in inc] for x in t[:3] if x != v):
                continue
            # Farbe je Fuell-Dreieck: naechstes Fan-Dreieck (Centroid)
            fan_cents = []
            for i in inc:
                t = tris[i]
                fan_cents.append((tuple(sum(pos[t[k]][d] for k in range(3)) / 3.0 for d in range(3)), tuple(t[3:])))
            # Ring-Reihenfolge aus den Fan-Dreiecken
            link = {}
            ok = True
            for i in inc:
                others = [x for x in tris[i][:3] if x != v]
                if len(others) != 2:
                    ok = False
                    break
                a, b = others
                link.setdefault(a, []).append(b)
                link.setdefault(b, []).append(a)
            if not ok or len(link) != len(inc) or any(len(x) != 2 for x in link.values()):
                continue
            start = next(iter(link))
            loop = [start]
            prev, cur = None, start
            for _ in range(len(link)):
                nxts = [x for x in link[cur] if x != prev]
                if not nxts:
                    break
                nxt = nxts[0]
                if nxt == start:
                    break
                loop.append(nxt)
                prev, cur = cur, nxt
            if len(loop) != len(link) or len(loop) < 4:
                continue
            # Newell-Normale des Rings
            N = [0.0, 0.0, 0.0]
            for k in range(len(loop)):
                p, q = pos[loop[k]], pos[loop[(k + 1) % len(loop)]]
                N[0] += (p[1] - q[1]) * (p[2] + q[2])
                N[1] += (p[2] - q[2]) * (p[0] + q[0])
                N[2] += (p[0] - q[0]) * (p[1] + q[1])
            ln = math.sqrt(sum(x * x for x in N))
            if ln < 1e-6:
                continue
            N = tuple(x / ln for x in N)
            # Projektionsbasis
            ref = (1.0, 0.0, 0.0) if abs(N[0]) < 0.9 else (0.0, 1.0, 0.0)
            U = cross(N, ref)
            lu = math.sqrt(sum(x * x for x in U))
            U = tuple(x / lu for x in U)
            W = cross(N, U)
            pts2 = []
            for x in loop:
                p = pos[x]
                pts2.append((p[0] * U[0] + p[1] * U[1] + p[2] * U[2],
                             p[0] * W[0] + p[1] * W[1] + p[2] * W[2]))
            def cross2(a, b, c):
                return (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0])
            area2 = sum(pts2[k][0] * pts2[(k + 1) % len(pts2)][1] - pts2[(k + 1) % len(pts2)][0] * pts2[k][1] for k in range(len(pts2)))
            if abs(area2) < 1e-6:
                continue
            sgn = 1.0 if area2 > 0 else -1.0

            def in_tri(p, a, b, c):
                d1 = cross2(a, b, p) * sgn
                d2 = cross2(b, c, p) * sgn
                d3 = cross2(c, a, p) * sgn
                return d1 > 0 and d2 > 0 and d3 > 0

            idx = list(range(len(loop)))
            new_local = []
            guard = 0
            while len(idx) > 3 and guard < 200:
                guard += 1
                clipped = False
                for ii in range(len(idx)):
                    i0, i1, i2 = idx[ii - 1], idx[ii], idx[(ii + 1) % len(idx)]
                    a, b, c = pts2[i0], pts2[i1], pts2[i2]
                    if cross2(a, b, c) * sgn <= 0:
                        continue
                    if any(in_tri(pts2[j], a, b, c) for j in idx if j not in (i0, i1, i2)):
                        continue
                    new_local.append((loop[i0], loop[i1], loop[i2]))
                    idx.pop(ii)
                    clipped = True
                    break
                if not clipped:
                    break
            if len(idx) != 3:
                continue
            new_local.append((loop[idx[0]], loop[idx[1]], loop[idx[2]]))
            if len(new_local) != len(loop) - 2:
                continue
            # 3D-Guete: Flaeche + Normale nicht gekippt gegen Fan-Mittel
            fan_n = [0.0, 0.0, 0.0]
            for i in inc:
                nn, _ = tri_normal(pos[tris[i][0]], pos[tris[i][1]], pos[tris[i][2]])
                if nn:
                    for k in range(3):
                        fan_n[k] += nn[k]
            lf = math.sqrt(sum(x * x for x in fan_n))
            if lf < 1e-6:
                continue
            fan_n = tuple(x / lf for x in fan_n)
            good = True
            for (x, y, z) in new_local:
                nn, ar = tri_normal(pos[x], pos[y], pos[z])
                if nn is None or ar < 4.0 or (nn[0] * fan_n[0] + nn[1] * fan_n[1] + nn[2] * fan_n[2]) < 0.0:
                    good = False
                    break
            if not good:
                continue
            kills_vr = Counter(tuple(tris[i][3:]) for i in inc)
            if any(c in protected and rem_col[c] - n < 1 for c, n in kills_vr.items()):
                continue
            for i in inc:
                alive[i] = False
            for (x, y, z) in new_local:
                # Winding an Fan-Mittel ausrichten
                nn, _ = tri_normal(pos[x], pos[y], pos[z])
                if nn and (nn[0] * fan_n[0] + nn[1] * fan_n[1] + nn[2] * fan_n[2]) < 0:
                    y, z = z, y
                cen = tuple(sum(pos[q][d] for q in (x, y, z)) / 3.0 for d in range(3))
                col = min(fan_cents, key=lambda fc: math.dist(cen, fc[0]))[1]
                tris.append([x, y, z, col[0], col[1], col[2]])
                alive.append(True)
                rem_col[col] += 1
            for c, n in kills_vr.items():
                rem_col[c] -= n
            v_alive[v] = False
            count = sum(1 for a2 in alive if a2)
            return True
        return False

    vr_rounds = 0
    while count > target and vr_rounds < 40:
        vr_rounds += 1
        if not vertex_remove():
            break
        collapse_loop(0.10, 1.0, 0.0, 4.0)
    if count > target:
        print("  %s Flip-Runden: %d Tris (Ziel %d)" % (label, count, target))
    out_tris = [tuple(tris[i]) for i in range(len(tris)) if alive[i] and len(set(tris[i][:3])) == 3]
    return pos, out_tris


def make_wheel(variant):
    """10-Eck-Rad, Achse X, Radius 500, Halbbreite 150. 60 Dreiecke."""
    N = 10
    R = 500
    verts_w = []
    ring_r, ring_l, rim_ring = [], [], []
    for k in range(N):
        a = 2.0 * math.pi * k / N
        y, z = int(round(R * math.cos(a))), int(round(R * math.sin(a)))
        ring_r.append(len(verts_w)); verts_w.append((150, y, z))
        ring_l.append(len(verts_w)); verts_w.append((-150, y, z))
        rim_ring.append(len(verts_w)); verts_w.append((150, int(round(330 * math.cos(a))), int(round(330 * math.sin(a)))))
    hub_o = len(verts_w); verts_w.append((150, 0, 0))
    hub_i = len(verts_w); verts_w.append((-150, 0, 0))
    C_TREAD = (28, 28, 30)
    C_SIDE = (60, 60, 64)
    C_RIM = (168, 171, 176) if variant != 2 else (202, 204, 208)
    C_RIM_D = (84, 86, 90)
    C_IN = (40, 40, 43)
    tris_w = []

    def add(a, b, c, col, outward):
        pa, pb, pc = verts_w[a], verts_w[b], verts_w[c]
        n, area = tri_normal(pa, pb, pc)
        assert n is not None and area > 0
        cen = tuple((pa[k] + pb[k] + pc[k]) / 3.0 for k in range(3))
        if n[0] * outward[0] + n[1] * outward[1] + n[2] * outward[2] < 0:
            b, c = c, b
        tris_w.append((a, b, c) + col)

    for k in range(N):
        k2 = (k + 1) % N
        am = 2.0 * math.pi * (k + 0.5) / N
        outw = (0.0, math.cos(am), math.sin(am))
        add(ring_r[k], ring_r[k2], ring_l[k2], C_TREAD, outw)
        add(ring_r[k], ring_l[k2], ring_l[k], C_TREAD, outw)
        add(ring_r[k], rim_ring[k], rim_ring[k2], C_SIDE, (1.0, 0.0, 0.0))
        add(ring_r[k], rim_ring[k2], ring_r[k2], C_SIDE, (1.0, 0.0, 0.0))
        rim_col = C_RIM_D if (variant == 0 and k % 2 == 0) else C_RIM
        add(rim_ring[k], rim_ring[k2], hub_o, rim_col, (1.0, 0.0, 0.0))
        add(ring_l[k2], ring_l[k], hub_i, C_IN, (-1.0, 0.0, 0.0))
    assert len(tris_w) == 60, len(tris_w)
    return verts_w, tris_w


new_verts_all = list(verts)
new_tris = []
new_defs = []
mid_defs = []
t_cursor = 0
report = []
for mid, d in enumerate(defs):
    vOff, vCnt, tOff, tCnt = d[0], d[1], d[2], d[3]
    seg = tris_old[tOff:tOff + tCnt]
    if 49 <= mid <= 55:
        # Nah-Stufe: Original-Segment unveraendert durchreichen.
        new_defs.append([vOff, vCnt, t_cursor, tCnt, d[4], d[5]])
        new_tris.extend(seg)
        t_cursor += tCnt
        report.append((mid, tCnt, tCnt))
        # Mittel-Stufe: Dezimation auf ~990, eigene Vertices angehaengt.
        vseg = verts[vOff:vOff + vCnt]
        tris_loc = [(t[0] - vOff, t[1] - vOff, t[2] - vOff, t[6], t[7], t[8]) for t in seg]
        label = "Mitte %d" % mid
        pos, out_tris = decimate(vseg, tris_loc, MID_TGT[mid], label)
        base2 = len(new_verts_all)
        new_verts_all.extend(tuple(int(round(x)) for x in p) for p in pos)
        mtris = []
        degen = 0
        for (a, b, c, r, g, bl) in out_tris:
            pa, pb, pc = (tuple(float(x) for x in new_verts_all[base2 + a]),
                          tuple(float(x) for x in new_verts_all[base2 + b]),
                          tuple(float(x) for x in new_verts_all[base2 + c]))
            n, area = tri_normal(pa, pb, pc)
            if n is None or area <= 0.5:
                degen += 1
                continue
            nx, ny, nz = (max(-127, min(127, int(round(n[0] * 127)))),
                          max(-127, min(127, int(round(n[1] * 127)))),
                          max(-127, min(127, int(round(n[2] * 127)))))
            mtris.append((base2 + a, base2 + b, base2 + c, nx, ny, nz, r, g, bl))
        print("Mesh %d (Mitte): %d -> %d Tris (Splitter: %d)" % (mid, tCnt, len(mtris), degen))
        assert len(mtris) <= MID_TGT[mid] + 5, (mid, len(mtris))
        mid_defs.append([base2, vCnt, t_cursor, len(mtris), d[4], d[5]])
        new_tris.extend(mtris)
        t_cursor += len(mtris)
        report.append((85 + (mid - 49), tCnt, len(mtris)))
    elif 59 <= mid <= 72:
        target = DOOR_TGT
        vseg = verts[vOff:vOff + vCnt]
        tris_loc = [(t[0] - vOff, t[1] - vOff, t[2] - vOff, t[6], t[7], t[8]) for t in seg]
        label = "Mesh %d" % mid
        pos, out_tris = decimate(vseg, tris_loc, target, label)
        # Positionen (gerundet) in die eigenen Vert-Slots zurueckschreiben
        for li in range(vCnt):
            new_verts_all[vOff + li] = tuple(int(round(x)) for x in pos[li])
        global_tris = []
        degen = 0
        for (a, b, c, r, g, bl) in out_tris:
            pa, pb, pc = (tuple(float(x) for x in new_verts_all[vOff + a]),
                          tuple(float(x) for x in new_verts_all[vOff + b]),
                          tuple(float(x) for x in new_verts_all[vOff + c]))
            n, area = tri_normal(pa, pb, pc)
            if n is None or area <= 0.5:
                degen += 1  # Rundungs-Splitter (<1 mm), unsichtbar; faellt weg
                continue
            nx, ny, nz = (max(-127, min(127, int(round(n[0] * 127)))),
                          max(-127, min(127, int(round(n[1] * 127)))),
                          max(-127, min(127, int(round(n[2] * 127)))))
            global_tris.append((vOff + a, vOff + b, vOff + c, nx, ny, nz, r, g, bl))
        report.append((mid, tCnt, len(global_tris)))
        print("Mesh %d: %d -> %d Tris (Splitter verworfen: %d)" % (mid, tCnt, len(global_tris), degen))
        assert len(global_tris) <= (700 if mid <= 55 else 55), (mid, len(global_tris))  # 509w: V46-Klein-Tueren klemmen bei 50 (Deckel 55)
        new_defs.append([vOff, vCnt, t_cursor, len(global_tris), d[4], d[5]])
        new_tris.extend(global_tris)
        t_cursor += len(global_tris)
    elif 56 <= mid <= 58:
        wv, wt = make_wheel(mid - 56)
        base = len(new_verts_all)
        new_verts_all.extend(wv)
        global_tris = []
        for (a, b, c, r, g, bl) in wt:
            pa, pb, pc = (tuple(float(x) for x in wv[a]), tuple(float(x) for x in wv[b]), tuple(float(x) for x in wv[c]))
            n, area = tri_normal(pa, pb, pc)
            nx, ny, nz = (max(-127, min(127, int(round(n[0] * 127)))),
                          max(-127, min(127, int(round(n[1] * 127)))),
                          max(-127, min(127, int(round(n[2] * 127)))))
            global_tris.append((base + a, base + b, base + c, nx, ny, nz, r, g, bl))
        report.append((mid, tCnt, len(global_tris)))
        print("Mesh %d (Rad neu): %d -> %d Tris" % (mid, tCnt, len(global_tris)))
        new_defs.append([base, len(wv), t_cursor, len(global_tris), d[4], d[5]])
        new_tris.extend(global_tris)
        t_cursor += len(global_tris)
    else:
        new_defs.append([vOff, vCnt, t_cursor, tCnt, d[4], d[5]])
        new_tris.extend(seg)
        t_cursor += tCnt

new_defs.extend(mid_defs)
assert len(new_defs) == 92, len(new_defs)
for mid, d in enumerate(new_defs):
    vOff, vCnt = d[0], d[1]
    for t in new_tris[d[2]:d[2] + d[3]]:
        assert vOff <= t[0] < vOff + vCnt and vOff <= t[1] < vOff + vCnt and vOff <= t[2] < vOff + vCnt, (mid, t)
assert sum(d[3] for d in new_defs) == len(new_tris)

vc539, new_tris = bake539(new_verts_all, new_tris, new_defs)
vc_block539 = _vc_block539(vc539, new_defs)

vlines = []
for i in range(0, len(new_verts_all), 6):
    chunk = new_verts_all[i:i + 6]
    vlines.append("    " + ", ".join("{%d, %d, %d}" % v for v in chunk) + ",")
verts_block = "static const Ps2MeshVert g_ps2MeshVerts[] = {\n" + "\n".join(vlines) + "\n};\n"

tlines = []
for i in range(0, len(new_tris), 6):
    chunk = new_tris[i:i + 6]
    tlines.append("    " + ", ".join("{%d, %d, %d, %d, %d, %d, %d, %d, %d}" % t for t in chunk) + ",")
tris_block = "static const Ps2MeshTri g_ps2MeshTris[] = {\n" + "\n".join(tlines) + "\n};\n"

def_lines = []
for d in new_defs:
    def_lines.append(f"    {{{d[0]}, {d[1]}, {d[2]}, {d[3]}, {d[4]}, {d[5]}}},")
defs_block = "static const Ps2MeshDef g_ps2Meshes[MESH_COUNT] = {\n" + "\n".join(def_lines) + "\n};\n"

new_txt = txt[:vi] + verts_block + txt[vend + 3:ti] + tris_block + txt[tend + 3:di] + defs_block + vc_block539 + txt[dend + 3:]
ENUM_OLD = "    MESH_KNIFE526 = 84,\n    MESH_COUNT = 85"
ENUM_NEW = ("    MESH_KNIFE526 = 84,\n"
            "    MESH_CAR2_KLEIN_MID = 85,\n"
            "    MESH_CAR2_LIMO_MID = 86,\n"
            "    MESH_CAR2_KOMBI_MID = 87,\n"
            "    MESH_CAR2_TRANS_MID = 88,\n"
            "    MESH_CAR2_BULLI_MID = 89,\n"
            "    MESH_CAR2_POLIZEI_MID = 90,\n"
            "    MESH_CAR2_BW_MID = 91,\n"
            "    MESH_COUNT = 92")
assert new_txt.count(ENUM_OLD) == 1, "Enum-Anker"
new_txt = new_txt.replace(ENUM_OLD, ENUM_NEW)
open(P, "w", encoding="utf-8", newline="").write(new_txt)
print("geschrieben: %d bytes; CR=%d" % (len(new_txt), new_txt.count(chr(13))))
print("Summe vorher/nachher:")
for mid, alt, neu in report:
    print("  %2d: %5d -> %4d" % (mid, alt, neu))
