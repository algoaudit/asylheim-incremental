# -*- coding: utf-8 -*-
# gen574_header.py - 574b: fig574{P,A,B,F}.json (+ atlas574A/B, clut574*.json)
#   -> feat_574_lod0.cpp/.h (HD=lod0, MID=lod1, flach wie 565), feat_574.h (Beam/Werk-Paletten),
#   Paletten/Indizes in feat_565.h ersetzt (A/B/G/S neu gebacken).
# Extras (bind-space, rigid): A Kappe+Abzeichen (Knochen 4/3), B Krawatte (Knochen 3),
#   je HD+MID ans Mesh-Ende angehaengt; Solid-UV-Bloecke aus den Atlas-Indizes gesucht.
# Aufruf: python -X utf8 -I gen574_header.py <arb> <worktree>   (arb = Berichtsordner mit JSONs)
import json, math, pathlib, re, sys

ARB = pathlib.Path(sys.argv[1])
WT = pathlib.Path(sys.argv[2])


def load_fig(tag):
    d = json.loads((ARB / ("fig574%s.json" % tag)).read_text(encoding="utf-8"))
    out = {}
    for key in ("lod0", "lod1"):
        verts, norms, bones, uvs, slots, mats_all, tris = [], [], [], [], [], None, []
        for mi, m in enumerate(d[key]):
            base = len(verts)
            verts += m["verts"]; norms += m["normals"]; bones += m["bones"]
            uvs += m["uvs"]; slots += m["slot_of_vert"]
            if mats_all is None:
                mats_all = m["mat_of_vert"]
            for t in m["tris"]:
                tris.append([t[0] + base, t[1] + base, t[2] + base])
        hsl = {i for i, n in enumerate(mats_all) if "head" in str(n).lower() or "opacity" in str(n).lower()}
        gs = []
        for (u, vv), slot in zip(uvs, slots):
            va = vv * 0.5 + (0.5 if slot in hsl else 0.0)
            gs.append([max(0, min(255, round(u * 255))), max(0, min(255, round((1.0 - va) * 255)))])
        out[key] = {"verts": verts, "normals": norms, "bones": bones, "uv": gs, "tris": tris}
    return out


def norm_i8(n):
    ln = math.sqrt(sum(c * c for c in n)) or 1.0
    return [max(-127, min(127, round(c / ln * 127))) for c in n]


def orient(tris, verts, norms):
    out = []
    for a, b, c in tris:
        pa, pb, pc = verts[a], verts[b], verts[c]
        ux, uy, uz = pb[0] - pa[0], pb[1] - pa[1], pb[2] - pa[2]
        vx, vy, vz = pc[0] - pa[0], pc[1] - pa[1], pc[2] - pa[2]
        gx, gy, gz = uy * vz - uz * vy, uz * vx - ux * vz, ux * vy - uy * vx
        mx = norms[a][0] + norms[b][0] + norms[c][0]
        my = norms[a][1] + norms[b][1] + norms[c][1]
        mz = norms[a][2] + norms[b][2] + norms[c][2]
        if gx * mx + gy * my + gz * mz < 0:
            b, c = c, b
        out.append([a, b, c])
    return out


def cap_extra(verts, bones):
    hi = [i for i, bn in enumerate(bones) if bn == 4]
    xs = [verts[i][0] for i in hi]; ys = [verts[i][1] for i in hi]; zs = [verts[i][2] for i in hi]
    cx = (min(xs) + max(xs)) / 2.0; cy = (min(ys) + max(ys)) / 2.0; cz = (min(zs) + max(zs)) / 2.0
    rx = (max(xs) - min(xs)) / 2.0 + 7.0; ry = (max(ys) - min(ys)) / 2.0 + 7.0; rz = (max(zs) - min(zs)) / 2.0 + 5.0
    ev, en, eb, et = [], [], [], []
    def addv(p, n):
        ev.append(p); en.append(norm_i8(n)); eb.append(4)
        return len(ev) - 1
    top = addv([cx, cy, cz + rz], [0.0, 0.0, 1.0])
    rings = []
    SEG = 14
    for a in (0.30, 0.62, 0.92, 1.18, 1.40):
        ring = []
        for j in range(SEG):
            t = j * 2.0 * math.pi / SEG
            p = [cx + rx * math.sin(a) * math.cos(t), cy + ry * math.sin(a) * math.sin(t), cz + rz * math.cos(a)]
            n = [(p[0] - cx) / (rx * rx), (p[1] - cy) / (ry * ry), (p[2] - cz) / (rz * rz)]
            ring.append(addv(p, n))
        rings.append(ring)
    for j in range(SEG):
        et.append([top, rings[0][j], rings[0][(j + 1) % SEG]])
    for r in range(len(rings) - 1):
        for j in range(SEG):
            j2 = (j + 1) % SEG
            et.append([rings[r][j], rings[r + 1][j], rings[r + 1][j2]])
            et.append([rings[r][j], rings[r + 1][j2], rings[r][j2]])
    rim_y = cy + ry * math.sin(1.40); rim_z = cz + rz * math.cos(1.40)
    bL = addv([cx - 34, rim_y - 6, rim_z + 2], [0.0, 0.15, 1.0])
    bR = addv([cx + 34, rim_y - 6, rim_z + 2], [0.0, 0.15, 1.0])
    tL = addv([cx - 27, rim_y + 54, rim_z - 4], [0.0, 0.15, 1.0])
    tR = addv([cx + 27, rim_y + 54, rim_z - 4], [0.0, 0.15, 1.0])
    tL2 = addv([cx - 27, rim_y + 54, rim_z - 9], [0.0, -0.15, -1.0])
    tR2 = addv([cx + 27, rim_y + 54, rim_z - 9], [0.0, -0.15, -1.0])
    bL2 = addv([cx - 34, rim_y - 6, rim_z - 3], [0.0, -0.15, -1.0])
    bR2 = addv([cx + 34, rim_y - 6, rim_z - 3], [0.0, -0.15, -1.0])
    et += [[bL, bR, tR], [bL, tR, tL], [bL2, tR2, bR2], [bL2, tL2, tR2],
           [bL, tL, tL2], [bL, tL2, bL2], [bR, tR2, tR], [bR, bR2, tR2],
           [tL, tR, tR2], [tL, tR2, tL2]]
    return ev, en, eb, orient(et, ev, en)


def badge_extra(verts, bones):
    ci = [i for i, bn in enumerate(bones) if bn == 3]
    ymax = max(verts[i][1] for i in ci)
    cand = [i for i in ci if verts[i][1] > ymax - 20.0 and -75.0 <= verts[i][0] <= -12.0]
    assert cand, "badge: keine Brustverts"
    cx = sum(verts[i][0] for i in cand) / len(cand)
    cz = sum(verts[i][2] for i in cand) / len(cand)
    cy = max(verts[i][1] for i in cand) + 6.0
    ev = [[cx - 11, cy, cz - 8], [cx + 11, cy, cz - 8], [cx + 11, cy, cz + 8], [cx - 11, cy, cz + 8]]
    en = [norm_i8([0.0, 1.0, 0.12])] * 4
    return ev, en, [3] * 4, orient([[0, 1, 2], [0, 2, 3]], ev, en)


def tie_extra(verts, bones):
    levels = [(1460.0, 17.0), (1370.0, 18.0), (1285.0, 16.0), (1210.0, 13.0)]
    def front_y(z):
        for (xw, dz) in ((30.0, 50.0), (45.0, 70.0), (70.0, 100.0)):
            cand = [verts[i][1] for i, bn in enumerate(bones) if bn in (2, 3) and abs(verts[i][0]) < xw and abs(verts[i][2] - z) < dz]
            if cand:
                return max(cand) + 6.0
        raise AssertionError("krawatte: keine Brustfront z=%s" % z)
    ev, en, eb, et = [], [], [], []
    def addv(p, n):
        ev.append(p); en.append(norm_i8(n)); eb.append(3)
        return len(ev) - 1
    front, back = [], []
    for (z, hw) in levels:
        y = front_y(z)
        front.append((addv([-hw, y, z], [0.0, 1.0, 0.0]), addv([hw, y, z], [0.0, 1.0, 0.0])))
        back.append((addv([-hw, y - 7.0, z], [0.0, -1.0, 0.0]), addv([hw, y - 7.0, z], [0.0, -1.0, 0.0])))
    ya = front_y(1175.0)
    apex = addv([0.0, ya, 1170.0], [0.0, 1.0, 0.0])
    apexb = addv([0.0, ya - 7.0, 1170.0], [0.0, -1.0, 0.0])
    for k in range(len(levels) - 1):
        (fl0, fr0), (fl1, fr1) = front[k], front[k + 1]
        (bl0, br0), (bl1, br1) = back[k], back[k + 1]
        et += [[fl0, fr0, fr1], [fl0, fr1, fl1], [bl0, br1, br0], [bl0, bl1, br1],
               [fl0, bl0, bl1], [fl0, bl1, fl1], [fr0, fr1, br1], [fr0, br1, br0]]
    (fl3, fr3), (bl3, br3) = front[-1], back[-1]
    et += [[fl3, fr3, apex], [bl3, apexb, br3], [fl3, apex, apexb], [fl3, apexb, bl3],
           [fr3, br3, apexb], [fr3, apexb, apex]]
    return ev, en, eb, orient(et, ev, en)


def find_block(atlas, seg_lo, seg_hi, pal_view, pref, lum_lo, lum_hi):
    # 14x14-Block (Blender-Raum, idx 128x256): >=80% Texel im Segment, Mittel-Farbe
    # (Sicht-Palette) im Luminanz-Band nahe pref, Streuung klein. Zentrum = UV.
    idx = atlas["idx_blender_rows"]
    W = 128
    best = None
    for half in (0, 1):
        for by in range(half * 128, half * 128 + 115, 2):
            for bx in range(0, 115, 2):
                nseg = 0
                sr = sg = sb = 0
                for yy in range(by, by + 14):
                    row = yy * W
                    for xx in range(bx, bx + 14):
                        pi = idx[row + xx]
                        if seg_lo <= pi <= seg_hi:
                            nseg += 1
                        c = pal_view[pi]
                        sr += c[0]; sg += c[1]; sb += c[2]
                if nseg < 0.80 * 196:
                    continue
                mean = (sr / 196.0, sg / 196.0, sb / 196.0)
                lum = 0.299 * mean[0] + 0.587 * mean[1] + 0.114 * mean[2]
                if not (lum_lo <= lum <= lum_hi):
                    continue
                var = 0.0
                for yy in range(by, by + 14):
                    row = yy * W
                    for xx in range(bx, bx + 14):
                        c = pal_view[idx[row + xx]]
                        var += sum((c[k] - mean[k]) ** 2 for k in range(3))
                var /= 196.0
                dist = sum((mean[k] - pref[k]) ** 2 for k in range(3))
                score = dist + var * 0.5
                if best is None or score < best[0]:
                    best = (score, bx + 7, by + 7, [round(x) for x in mean], round(var))
    assert best is not None, "kein Solid-Block gefunden"
    _, bx, by, c, var = best
    u8 = round(((bx + 0.5) / 128.0) * 255)
    v8 = round((1.0 - (by + 0.5) / 256.0) * 255)
    print("BLOCK texel", bx, by, "mittel", c, "var", var, "uv8", u8, v8)
    return [u8, v8]


def atlas_from_header(path, pname, iname, W, H):
    t = path.read_bytes().decode("utf-8", "surrogateescape")
    def vals_of(name):
        m = re.search(r"static const unsigned char " + name + r"(?:\[[^\]]*\])?(?:\[[^\]]*\])? = \{(.*?)\};", t, re.S)
        assert m, name
        return [int(x) for x in re.findall(r"-?\d+", m.group(1))]
    pal, idx = vals_of(pname), vals_of(iname)
    assert len(idx) == W * H and len(pal) == 768, (pname, len(pal), iname, len(idx))
    pix = [tuple(pal[idx[i] * 3:idx[i] * 3 + 3]) for i in range(W * H)]
    return {"W": W, "H": H, "pix": pix, "mode": "header"}


def atlas_from_json(A):
    W, H = 128, 256
    pix = [tuple(c) for c in A["pal"]]
    idx = A["idx_blender_rows"]
    grid = [pix[idx[i]] for i in range(W * H)]
    return {"W": W, "H": H, "pix": grid, "mode": "blender"}


def texel_uv8(atl, u8, v8):
    W, H = atl["W"], atl["H"]
    if atl["mode"] == "header":
        gx = max(0, min(W - 1, round(u8 * (W - 1) / 255.0)))
        gy = max(0, min(H - 1, round(v8 * (H - 1) / 255.0)))
    else:
        gx = max(0, min(W - 1, round(u8 * (W - 1) / 255.0)))
        gy = max(0, min(H - 1, round((255 - v8) * (H - 1) / 255.0)))
    return gx, gy


def uv8_from_texel(atl, gx, gy):
    W, H = atl["W"], atl["H"]
    u8 = round(gx * 255.0 / max(W - 1, 1))
    if atl["mode"] == "header":
        v8 = round(gy * 255.0 / max(H - 1, 1))
    else:
        v8 = round(255 - gy * 255.0 / max(H - 1, 1))
    return [max(0, min(255, u8)), max(0, min(255, v8))]


def lum_of(c):
    return 0.299 * c[0] + 0.587 * c[1] + 0.114 * c[2]


def fix_uvs(mesh, atl, hair_mode, seam_limit=105):
    """574b Nachfix: (a) Haar-Flecken (Hauttexel in Haarzone: Oberkopf/Seiten/
    Hinterkopf ueber der Haarlinie, Modi dark=P/A, brown=F, grey=B),
    (b) tiefschwarze Nahttexel an Schultern/Oberarmen -> naechste passende Texel."""
    verts, norms, bones, uvs = mesh["verts"], mesh["normals"], mesh["bones"], mesh["uv"]
    W, H = atl["W"], atl["H"]
    def rgb_at(u8, v8):
        gx, gy = texel_uv8(atl, u8, v8)
        return atl["pix"][gy * W + gx]
    def skin_like(c):
        return c[0] > 105 and c[0] > c[2] + 14 and lum_of(c) > 68
    def hair_pred(cc):
        if hair_mode == "dark":
            return lum_of(cc) < 62 and cc[0] < 115
        if hair_mode == "brown":
            return lum_of(cc) < 120 and cc[0] < 175 and cc[0] - cc[2] < 48 and not skin_like(cc)
        return not skin_like(cc) and lum_of(cc) > 65  # grey: entsaettigtes Haar
    def solid_block_uv(pred, head_half):
        # Bester 14x14-Block (meiste pred-Texel) in Kopf- bzw. Koerperhaelfte.
        # Mip-sicher: Blockzentrum statt Einzeltexel (sonst Bilinear-Mischung).
        # Halbseiten je nach Modus: header (GS-Array) Kopf=gy<H/2, blender Kopf=gy>=H/2.
        best = None
        if atl["mode"] == "header":
            y0, y1 = (0, H // 2) if head_half else (H // 2, H)
        else:
            y0, y1 = (H // 2, H) if head_half else (0, H // 2)
        for by in range(y0, y1 - 14, 2):
            for bx in range(0, W - 14, 2):
                n = 0
                for yy in range(by, by + 14):
                    base = yy * W
                    for xx in range(bx, bx + 14):
                        if pred(atl["pix"][base + xx]):
                            n += 1
                if best is None or n > best[0]:
                    best = (n, bx + 7, by + 7)
        if best is None or best[0] < 0.60 * 196:
            return None
        return uv8_from_texel(atl, best[1], best[2])
    def hair_block_uv():
        return solid_block_uv(hair_pred, True)
    def fabric_block_uv():
        return solid_block_uv(lambda cc: 60 < lum_of(cc) < 215, False)
    def nearest(u8, v8, pred, maxr):
        gx0, gy0 = texel_uv8(atl, u8, v8)
        half = gy0 // (H // 2)
        for r in range(1, maxr + 1):
            ring = []
            for dx in range(-r, r + 1):
                ring.append((dx, -r)); ring.append((dx, r))
            for dy in range(-r + 1, r):
                ring.append((-r, dy)); ring.append((r, dy))
            for dx, dy in ring:
                gx, gy = gx0 + dx, gy0 + dy
                if not (0 <= gx < W and 0 <= gy < H) or gy // (H // 2) != half:
                    continue
                if pred(atl["pix"][gy * W + gx]):
                    return uv8_from_texel(atl, gx, gy)
        return None
    nfix = [0, 0]
    cz = rz = None
    block_uv = None
    fabric_block = None  # Naehte: naechste Stofftexel (Block waere oft Hautflaeche)
    # Fallback-UV: ein echter Hemd-Texel (Torso-Vert mit lum~145), falls die
    # Naechste-Suche im dunklen Nahtgebiet keinen Stofftexel findet.
    seam_fallback = None
    best_fb = None
    for i in range(len(verts)):
        # Nur Torso-Verts mit graeulichem Stoffton (kein Haut-Texel als Fallback)
        if bones[i] in (2, 3, 5) and 1150.0 < verts[i][2] < 1450.0:
            cc = rgb_at(uvs[i][0], uvs[i][1])
            ll = lum_of(cc)
            if 110.0 < ll < 185.0 and abs(cc[0] - cc[1]) < 28 and abs(cc[1] - cc[2]) < 32 and (best_fb is None or abs(ll - 145.0) < best_fb):
                best_fb = abs(ll - 145.0)
                seam_fallback = list(uvs[i])
    if hair_mode:
        hi = [i for i, bn in enumerate(bones) if bn == 4]
        zs = [verts[i][2] for i in hi]
        cz = (min(zs) + max(zs)) / 2.0; rz = (max(zs) - min(zs)) / 2.0
        block_uv = hair_block_uv()
    for i in range(len(verts)):
        u8, v8 = uvs[i]
        c = rgb_at(u8, v8)
        if hair_mode and bones[i] == 4 and skin_like(c):
            nz = (verts[i][2] - cz) / rz if rz else 0.0
            nx, ny = norms[i][0], norms[i][1]
            haarzone = (nz > 0.30 or (nz > -0.30 and ny < -0.55)
                        or (nz > 0.05 and ny < 0.55)
                        or (abs(nx) > 0.8 and nz > -0.25 and ny < 0.55 and abs(verts[i][0]) < 97.0))
            if haarzone:
                nu = block_uv or nearest(u8, v8, hair_pred, 90)
                if nu:
                    uvs[i] = nu; nfix[0] += 1; continue
        # Nahtflecke (Kragen/Schulter, dunkelbraun): auf hellen Stofftexel (lum>95)
        # statt naechsten Grauton — sonst bleibt der Fleck als lum~72-Texel stehen.
        ll = lum_of(c)
        if bones[i] in (1, 2, 3, 5, 6, 7, 9, 10, 11) and verts[i][2] > 1120.0 and (
                ll < 28 or (abs(verts[i][0]) > 30.0 and ll < 45)
                or (verts[i][2] > 1200.0 and abs(verts[i][0]) > 28.0 and ll < seam_limit)
                or (verts[i][2] <= 1400.0 and abs(verts[i][0]) > 180.0 and ll < 85)):
            # Zielhelligkeit: helle Oberteile auf echten Hemdstoff (130+),
            # sonst bleibt der Schattenstreifen (lum~100) als Fleck stehen.
            ziel_min = 150 if seam_limit > 110 else (130 if seam_limit > 60 else 95)
            nu = nearest(u8, v8, lambda cc, zm=ziel_min: zm < lum_of(cc) < 210, 90) or seam_fallback
            if nu:
                uvs[i] = nu; nfix[1] += 1
    # Interior-Naht: Dreiecke, deren UV-Flaeche eine dunkle Atlas-Nahtlinie
    # (lum<95, z.B. Kragennaht gy~188) ueberspannt, obwohl alle Verts hell
    # sind. Ihre Verts auf hellen Stoff ziehen (nur helle Oberteile).
    n_innen = 0
    if seam_limit > 110:
        markiert = set()
        for a, b, c3 in mesh["tris"]:
            va, vb, vc = verts[a], verts[b], verts[c3]
            cz3 = (va[2] + vb[2] + vc[2]) / 3.0
            cy3 = (va[1] + vb[1] + vc[1]) / 3.0
            cx3 = (va[0] + vb[0] + vc[0]) / 3.0
            if not (1150.0 < cz3 < 1550.0 and cy3 > 0.0 and abs(cx3) > 60.0):
                continue
            pa, pb, pc = uvs[a], uvs[b], uvs[c3]
            pts = [pa, pb, pc,
                   [(pa[0] + pb[0]) / 2, (pa[1] + pb[1]) / 2],
                   [(pb[0] + pc[0]) / 2, (pb[1] + pc[1]) / 2],
                   [(pa[0] + pc[0]) / 2, (pa[1] + pc[1]) / 2],
                   [(pa[0] + pb[0] + pc[0]) / 3, (pa[1] + pb[1] + pc[1]) / 3]]
            if any(lum_of(rgb_at(int(round(px)), int(round(py)))) < 95 for px, py in pts):
                markiert.update((a, b, c3))
        for i in markiert:
            nu = nearest(uvs[i][0], uvs[i][1], lambda cc: 150 < lum_of(cc) < 210, 90) or seam_fallback
            if nu and list(nu) != list(uvs[i]):
                uvs[i] = list(nu); n_innen += 1
    print("UVFIX haare %d naehte %d innen %d" % (nfix[0], nfix[1], n_innen))


def fmt_flat(vals, per=24):
    return "\r\n".join(",".join(str(v) for v in vals[i:i + per]) + "," for i in range(0, len(vals), per))


def emit_mesh(lines_cpp, lines_h, tag, tier, mesh, atlas_blocks, atl, hair_mode):
    # Naht-Aufhellgrenze je Avatar: helle Oberteile (P/F) 105, dunkle
    # Kleidung (A Uniform, B Anzug-Jacke) nur echte Flecke (45).
    seam_by_tag = {"P": 120, "F": 120, "B": 45, "A": 45}
    fix_uvs(mesh, atl, hair_mode, seam_by_tag.get(tag, 105))
    P = "kFig574%s%s" % (tag, tier)
    verts = [[round(v[0]), round(v[1]), round(v[2])] for v in mesh["verts"]]
    # Smooth-Normalen aus der Haupt-Geometrie (area-gewichtet): Blender-
    # Vertex-Normalen an der Aermelnaht sind haerter als die Flaechennormalen.
    sn = [[0.0, 0.0, 0.0] for _ in mesh["verts"]]
    for a, b, c in mesh["tris"]:
        ax, ay, az = mesh["verts"][a]; bx, by, bz = mesh["verts"][b]; cx, cy, cz = mesh["verts"][c]
        e1 = (bx - ax, by - ay, bz - az); e2 = (cx - ax, cy - ay, cz - az)
        fnx = e1[1] * e2[2] - e1[2] * e2[1]; fny = e1[2] * e2[0] - e1[0] * e2[2]; fnz = e1[0] * e2[1] - e1[1] * e2[0]
        for vi in (a, b, c):
            sn[vi][0] += fnx; sn[vi][1] += fny; sn[vi][2] += fnz
    norms = []
    for i, nv in enumerate(sn):
        ll = math.sqrt(nv[0] * nv[0] + nv[1] * nv[1] + nv[2] * nv[2])
        if ll < 1e-9:
            norms.append(norm_i8(mesh["normals"][i]))
        else:
            norms.append(norm_i8((nv[0] / ll, nv[1] / ll, nv[2] / ll)))
    bones = list(mesh["bones"])
    uvs = [list(u) for u in mesh["uv"]]
    tris = [list(t) for t in mesh["tris"]]
    extras = {}
    nmain_t = len(tris)
    if tag == "A":
        for name, fn, blk in (("CAP", cap_extra, atlas_blocks["cap"]), ("BADGE", badge_extra, atlas_blocks["badge"])):
            ev, en, eb, et = fn(mesh["verts"], mesh["bones"])
            off_v = len(verts)
            off_t = len(tris)
            verts += [[round(v[0]), round(v[1]), round(v[2])] for v in ev]
            norms += en; bones += eb
            uvs += [list(blk)] * len(ev)
            tris += [[a + off_v, b + off_v, c + off_v] for a, b, c in et]
            extras[name] = (off_t, len(et))
    if tag == "B":
        ev, en, eb, et = tie_extra(mesh["verts"], mesh["bones"])
        off_v = len(verts); off_t = len(tris)
        verts += [[round(v[0]), round(v[1]), round(v[2])] for v in ev]
        norms += en; bones += eb
        uvs += [list(atlas_blocks["tie"])] * len(ev)
        tris += [[a + off_v, b + off_v, c + off_v] for a, b, c in et]
        extras["TIE"] = (off_t, len(et))
    assert len(verts) <= 2040, (tag, tier, len(verts))
    assert all(0 <= b <= 20 for b in bones)
    assert all(0 <= a < len(verts) for t in tris for a in t)
    lines_cpp.append("const short %sVert[][3] = {" % P)
    lines_cpp.append(fmt_flat([c for v in verts for c in v]))
    lines_cpp.append("};")
    lines_cpp.append("const signed char %sNorm[] = {" % P)
    lines_cpp.append(fmt_flat([c for n in norms for c in n]))
    lines_cpp.append("};")
    lines_cpp.append("const unsigned char %sBone[] = {" % P)
    lines_cpp.append(fmt_flat(bones))
    lines_cpp.append("};")
    lines_cpp.append("const unsigned char %sUv[] = {" % P)
    lines_cpp.append(fmt_flat([c for u in uvs for c in u]))
    lines_cpp.append("};")
    lines_cpp.append("const unsigned short %sTri[][3] = {" % P)
    lines_cpp.append(fmt_flat([c for t in tris for c in t]))
    lines_cpp.append("};")
    lines_h.append("extern const short %sVert[][3];" % P)
    lines_h.append("extern const signed char %sNorm[];" % P)
    lines_h.append("extern const unsigned char %sBone[];" % P)
    lines_h.append("extern const unsigned char %sUv[];" % P)
    lines_h.append("extern const unsigned short %sTri[][3];" % P)
    K = "FIG574%s_%s" % (tag, tier.upper())
    lines_h.append("#define %s_VERTS %d" % (K, len(verts)))
    lines_h.append("#define %s_TRIS %d" % (K, len(tris)))
    lines_h.append("#define %s_MAINTRIS %d" % (K, nmain_t))
    for name, (off_t, n_t) in extras.items():
        lines_h.append("#define %s_%s_OFF %d" % (K, name, off_t))
        lines_h.append("#define %s_%s_N %d" % (K, name, n_t))
    head = sum(1 for t in tris[:nmain_t] if all(bones[a] == 4 for a in t))
    print(tag, tier, "verts", len(verts), "tris", len(tris), "main", nmain_t, "kopf", head, "extras", extras)
    return len(verts), len(tris)


def pal_block(name, pal):
    flat = [c for rgb in pal for c in rgb]
    assert len(flat) == 768, (name, len(flat))
    return "static const unsigned char %s[256*3] = {\r\n%s\r\n};" % (name, fmt_flat(flat))


def idx_block(name, idxrows):
    W = 128
    assert len(idxrows) == W * 256, (name, len(idxrows))
    rows_top = []
    for r in range(255, -1, -1):
        rows_top += idxrows[r * W:(r + 1) * W]
    return "static const unsigned char %s[%d*256] = {\r\n%s\r\n};" % (name, W, fmt_flat(rows_top))


def replace_block(text, name, newblock):
    m = re.search(r"static const [^=]*" + re.escape(name) + r"(?:\[[^\]]*\])?(?:\[[^\]]*\])? = \{", text)
    assert m, name
    e = text.index("};", m.end()) + 2
    return text[:m.start()] + newblock + text[e:]


def main():
    atlasA = json.loads((ARB / "atlas574A.json").read_text(encoding="utf-8"))
    atlasB = json.loads((ARB / "atlas574B.json").read_text(encoding="utf-8"))
    clutG = json.loads((ARB / "clut574G.json").read_text(encoding="utf-8"))["pal"]
    clutBEAM = json.loads((ARB / "clut574BEAM.json").read_text(encoding="utf-8"))["pal"]
    blocksA = {
        "cap": find_block(atlasA, 72, 143, clutG, (54, 76, 132), 55, 130),
        "badge": find_block(atlasA, 144, 255, atlasA["pal"], (205, 185, 160), 150, 225),
    }
    blocksB = {"tie": find_block(atlasB, 144, 255, atlasB["pal"], (42, 30, 22), 8, 75)}

    lines_cpp = [
        "// feat_574_lod0.cpp - 574b HD/MID-Geometrien (Rocketbox MIT, gen574_convert.py)",
        "// HD=2300 / MID=900 Dreiecke je Avatar, rigid ein Knochen je Vertex (21er-Skelett).",
        '#include "feat_574_lod0_data.h"',
        "",
    ]
    lines_h = [
        "// feat_574_lod0_data.h - 574b Deklarationen + Zaeher (gen574_header.py)",
        "#ifndef FEAT_574_LOD0_DATA_H",
        "#define FEAT_574_LOD0_DATA_H",
    ]
    atl_by_tag = {
        "P": atlas_from_header(WT / "feat_550.h", "kFig550Pal", "kFig550Idx", 256, 256),
        "A": atlas_from_json(atlasA),
        "B": atlas_from_json(atlasB),
        "F": atlas_from_header(WT / "feat_557f.h", "kFig557FPal", "kFig557FIdx", 256, 256),
    }
    hair_by_tag = {"P": "dark", "A": "dark", "B": "grey", "F": "brown"}
    figs = {t: load_fig(t) for t in "PABF"}
    for tag in "PABF":
        blobs = blocksA if tag == "A" else (blocksB if tag == "B" else {})
        emit_mesh(lines_cpp, lines_h, tag, "Hd", figs[tag]["lod0"], blobs, atl_by_tag[tag], hair_by_tag[tag])
        emit_mesh(lines_cpp, lines_h, tag, "Mid", figs[tag]["lod1"], blobs, atl_by_tag[tag], hair_by_tag[tag])
    lines_h.append("#endif")
    (WT / "feat_574_lod0.cpp").write_bytes(("\r\n".join(lines_cpp) + "\r\n").encode("utf-8"))
    (WT / "feat_574_lod0_data.h").write_bytes(("\r\n".join(lines_h) + "\r\n").encode("utf-8"))
    print("TU OK", (WT / "feat_574_lod0.cpp").stat().st_size)

    # feat_574.h: Beamter-/Arbeiter-Paletten auf B-Indexdaten
    clutWORK = json.loads((ARB / "clut574WORK.json").read_text(encoding="utf-8"))["pal"]
    hdr574 = [
        "// feat_574.h - 574b Uniform-Paletten auf B-Indexdaten (gen574_clut.py, shareTex-TEX_FIG557B)",
        "#ifndef FEAT_574_H",
        "#define FEAT_574_H",
        pal_block("kFig574BeamPal", clutBEAM),
        pal_block("kFig574WorkPal", clutWORK),
        "#endif",
    ]
    (WT / "feat_574.h").write_bytes(("\r\n".join(hdr574) + "\r\n").encode("utf-8"))
    print("FEAT574 OK")

    # feat_565.h: A/B-Paletten+Indizes + G/S neu (neugebackene Atlanten)
    H = (WT / "feat_565.h").read_bytes().decode("utf-8", "surrogateescape")
    clutS = json.loads((ARB / "clut574S.json").read_text(encoding="utf-8"))["pal"]
    for name, blk in (
        ("kFig557APal", pal_block("kFig557APal", atlasA["pal"])),
        ("kFig557AIdx", idx_block("kFig557AIdx", atlasA["idx_blender_rows"])),
        ("kFig557BPal", pal_block("kFig557BPal", atlasB["pal"])),
        ("kFig557BIdx", idx_block("kFig557BIdx", atlasB["idx_blender_rows"])),
        ("kFig557GPal", pal_block("kFig557GPal", clutG)),
        ("kFig557SPal", pal_block("kFig557SPal", clutS)),
    ):
        H = replace_block(H, name, blk)
        print("565 ersetzt", name)
    assert ",," not in H
    (WT / "feat_565.h").write_bytes(H.encode("utf-8", "surrogateescape"))
    print("FEAT565 OK")


main()
