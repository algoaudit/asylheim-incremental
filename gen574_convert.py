# convert550.py - Rocketbox FBX -> JSON (Zwischenformat fuer feat_550.h)
# Blender 4.4 headless, nur Import/Export von Daten. Aufruf:
# blender -b --factory-startup --python convert550.py -- avatar.fbx walk.fbx run.fbx idle.fbx out.json workdir
# Schritte: Avatar laden, Knochen-Teilmenge + Hierarchie, Vorwaerts aus
# Fuss/Zehen-Knochen, Dezimierung LOD0/LOD1 (Vertexgruppen per Naechst-
# Nachbar vom Original uebernommen, dominant = rigid), Clips als
# Eltern-relative Orts+Quaternionen bei 15 Hz gebacken, Farbtexturen als
# PNG in workdir. Koordinaten danach: x=rechts, y=vor, z=hoch (mm).
import bpy, bmesh, sys, os, json, math
from array import array
from mathutils import Matrix, Vector, Quaternion

argv = sys.argv[sys.argv.index("--") + 1:]
AVATAR, OUTJSON, WORKDIR = argv[0], argv[1], argv[2]
TRIS_HD = int(argv[3]) if len(argv) > 3 else 2150  # v2: 2150 statt 2300 (Vertex-Deckel 2040 im Main-Scratch; Opacity-Projektion spaltet Verts)
TRIS_MID = int(argv[4]) if len(argv) > 4 else 900
os.makedirs(WORKDIR, exist_ok=True)

def norm(s):
    return "".join(ch for ch in s.lower() if ch.isalnum())

# Knochen-Teilmenge: (Schluessel, Suchmuster-Substring nah an normiertem Namen)
WANTED = [
    ("root", ["root", "hips", "pelvis", "bip01"]),
    ("spine", ["spine"]),
    ("chest", ["chest", "spine1", "spine2", "upperchest"]),
    ("neck", ["neck"]),
    ("head", ["head"]),
    ("clavL", ["lclavicle", "lclav", "leftclavicle", "lshoulder"]),
    ("armL", ["lupperarm", "larm", "leftarm"]),
    ("foreL", ["lforearm", "llowerarm", "leftforearm"]),
    ("handL", ["lhand", "lefthand", "lwrist", "leftwrist"]),
    ("clavR", ["rclavicle", "rclav", "rightclavicle", "rshoulder"]),
    ("armR", ["rupperarm", "rarm", "rightarm"]),
    ("foreR", ["rforearm", "rlowerarm", "rightforearm"]),
    ("handR", ["rhand", "righthand", "rwrist", "rightwrist"]),
    ("thighL", ["lthigh", "lupleg", "leftupleg", "lleg"]),
    ("calfL", ["lcalf", "llowerleg", "lshin", "leftleg", "leftcalf", "leftshin"]),
    ("footL", ["lfoot", "leftfoot"]),
    ("toeL", ["ltoe", "ltoes", "lefttoe", "lefttoes"]),
    ("thighR", ["rthigh", "rupleg", "rightupleg", "rleg"]),
    ("calfR", ["rcalf", "rlowerleg", "rshin", "rightleg", "rightcalf", "rightshin"]),
    ("footR", ["rfoot", "rightfoot"]),
    ("toeR", ["rtoe", "rtoes", "righttoe", "righttoes"]),
]
PARENT_HINT = {  # Fallback-Eltern, falls Hierarchie-Kette nicht in Teilmenge liegt
    "spine": "root", "chest": "spine", "neck": "chest", "head": "neck",
    "clavL": "chest", "armL": "clavL", "foreL": "armL", "handL": "foreL",
    "clavR": "chest", "armR": "clavR", "foreR": "armR", "handR": "foreR",
    "thighL": "root", "calfL": "thighL", "footL": "calfL", "toeL": "footL",
    "thighR": "root", "calfR": "thighR", "footR": "calfR", "toeR": "footR",
}

def pick_bones(arm):
    names = [b.name for b in arm.data.bones]
    picked = {}
    for key, pats in WANTED:
        for p in pats:
            hits = [n for n in names if p in norm(n)]
            # Finger/Zehen-Reste vermeiden: exakte Laengen bevorzugen
            if key.startswith(("handL", "handR")):
                hits = [n for n in hits if "finger" not in norm(n) and "thumb" not in norm(n)]
            if hits:
                hits.sort(key=lambda n: (len(norm(n)), n))
                picked[key] = hits[0]
                break
    return picked

def basis_from_forward(fwd):
    up = Vector((0, 0, 1))
    f = Vector((fwd.x, fwd.y, 0.0)); f.normalize()
    r = f.cross(up); r.normalize()          # rechts (s. Bericht)
    u = r.cross(f)
    return r, f, u

def main():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=AVATAR)
    arm = next(o for o in bpy.data.objects if o.type == "ARMATURE")
    meshes = [o for o in bpy.data.objects if o.type == "MESH"]
    print("CONV550 meshes:", [(m.name, len(m.data.polygons)) for m in meshes])
    print("CONV550 bones total:", len(arm.data.bones),
          [b.name for b in arm.data.bones][:40])

    picked = pick_bones(arm)
    missing = [k for k, _ in WANTED if k not in picked]
    print("CONV550 picked:", picked, "missing:", missing)
    # Hierarchie ueber echte Eltern kollabieren
    key_by_name = {v: k for k, v in picked.items()}
    parents = {}
    for key, bname in picked.items():
        b = arm.data.bones[bname]
        p = b.parent
        while p is not None and p.name not in key_by_name:
            p = p.parent
        parents[key] = key_by_name[p.name] if p else PARENT_HINT.get(key)
    order = [k for k, _ in WANTED]

    # Ruhe-Weltmatrizen im ARMATURE-Raum (cm). Objekt-Transform (FBX-0,01)
    # bewusst weglassen: Pose-Matrizen der Clips sind ebenfalls Armature-Raum,
    # nur so bleiben lokale und Welt-Translationen in derselben Einheit.
    rest_world = {}
    for key, bname in picked.items():
        rest_world[key] = arm.data.bones[bname].matrix_local.copy()
    arm_inv = arm.matrix_world.inverted()

    # Vorwaerts: Fuss->Zehen (Mittel L/R), sonst Brust-Normale ignorieren
    fl = rest_world["footL"].translation; tl = rest_world["toeL"].translation
    fr = rest_world["footR"].translation; tr = rest_world["toeR"].translation
    fwd = (tl - fl) + (tr - fr)
    Rr, Fw, Up = basis_from_forward(fwd)
    # Zeilen = Basisvektoren: p_game = B * p_blender mit B-Zeilen r/f/u
    B = Matrix(((Rr.x, Rr.y, Rr.z), (Fw.x, Fw.y, Fw.z), (Up.x, Up.y, Up.z)))
    print("CONV550 fwd(blender):", tuple(round(v, 3) for v in fwd), "picked root:", picked.get("root"))

    # Hoehe + Skalierung auf 1800 mm (Mesh-BBox im Armature-Raum, cm)
    zmin = 1e9; zmax = -1e9
    for ob in meshes:
        m2a = arm_inv @ ob.matrix_world
        for v in ob.data.vertices:
            wz = (m2a @ v.co).z
            zmin = min(zmin, wz); zmax = max(zmax, wz)
    height_m = (zmax - zmin)
    scale = 1800.0 / max(height_m, 0.1)  # Blender-Einheiten (FBX oft Meter) -> mm

    def to_game_mat(m, ground=True):
        # M_game = B * M * B^-1 (Rotationsteil), Translation separat in mm.
        # Bodenversatz (zmin) nur fuer Weltmatrizen, NICHT fuer lokale.
        rot = B @ m.to_3x3() @ B.transposed()
        t = B @ m.translation
        zo = zmin * scale if ground else 0.0
        return rot, Vector((t.x * scale, t.y * scale, t.z * scale - zo))

    # ---- Farbtexturen exportieren (Material -> Bild); FBX-Bildpfade fehlen
    # oft -> die TGA-Dateien liegen neben dem Avatar (../Textures) und werden
    # direkt geladen. Fehler beim Speichern einzelner Knotenbilder sind egal.
    tex_files = {}
    for ob in meshes:
        for m in ob.data.materials:
            if not m or not m.use_nodes:
                continue
            for nd in m.node_tree.nodes:
                if nd.type == "TEX_IMAGE" and nd.image:
                    img = nd.image
                    safe = "".join(c if c.isalnum() or c in "._" else "_" for c in (m.name + "_" + img.name))
                    path = os.path.join(WORKDIR, safe + ".png")
                    try:
                        if not img.has_data:
                            img.filepath_raw = path
                            img.reload()
                        img.filepath_raw = path
                        img.save()
                        tex_files[m.name] = (safe + ".png", img.size[0], img.size[1])
                        print("CONV550 tex:", m.name, "->", safe + ".png", tuple(img.size))
                    except Exception as e:
                        print("CONV550 tex skip:", m.name, e)

    # ---- Atlas 256x256 PSMT8: Koerper oben (Blender-v .5..1), Kopf unten
    def find_img(sub):
        for im in bpy.data.images:
            if sub in im.name.lower() and im.has_data:
                return im
        return None
    def body_head_images():
        # Direkt aus ../Textures laden (FBX-Knotenbilder sind Platzhalter)
        texdir = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(AVATAR))), "Textures")
        out = []
        for sub in ("body_color", "head_color"):
            im = find_img(sub)
            if im is None:
                for fn in sorted(os.listdir(texdir)) if os.path.isdir(texdir) else []:
                    if sub in fn.lower():
                        im = bpy.data.images.load(os.path.join(texdir, fn))
                        break
            out.append(im)
        return out[0], out[1]
    def box_sample(img, out_w, out_h):
        # gibt RGB-Liste Zeile 0 = UNTEN (Blender-Reihenfolge) zurueck
        W, H = img.size
        px = img.pixels[:]  # RGBA float, Zeile 0 unten
        out = []
        for oy in range(out_h):
            y0 = int(oy * H / out_h); y1 = max(y0 + 1, int((oy + 1) * H / out_h))
            for ox in range(out_w):
                x0 = int(ox * W / out_w); x1 = max(x0 + 1, int((ox + 1) * W / out_w))
                r = g = bb = 0.0; n = 0
                for yy in range(y0, y1, 2):
                    base = (yy * W) * 4
                    for xx in range(x0, x1, 2):
                        i = base + xx * 4
                        r += px[i]; g += px[i + 1]; bb += px[i + 2]; n += 1
                out.append((int(r / n * 255 + 0.5), int(g / n * 255 + 0.5), int(bb / n * 255 + 0.5)))
        return out
    def median_cut(pixels, colors=256):
        boxes = [pixels]
        while len(boxes) < colors:
            bi = max(range(len(boxes)), key=lambda i: (len(boxes[i]),
                      max(max(c[ch] for c in boxes[i]) - min(c[ch] for c in boxes[i]) for ch in range(3))))
            box = boxes.pop(bi)
            if not box:
                boxes.append(box); break
            ch = max(range(3), key=lambda c: max(p[c] for p in box) - min(p[c] for p in box))
            box.sort(key=lambda c: c[ch])
            boxes.append(box[:len(box) // 2]); boxes.append(box[len(box) // 2:])
        pal = []
        for b in boxes:
            if b:
                pal.append(tuple(int(sum(c[ch] for c in b) / len(b) + 0.5) for ch in range(3)))
        while len(pal) < 256:
            pal.append(pal[-1] if pal else (128, 128, 128))
        return pal[:256]
    atlas_idx = None; atlas_pal = None
    bimg, himg = body_head_images()
    if False:  # 550b: Atlas host-seitig neu gebaut
        body_px = box_sample(bimg, 256, 128)   # Blender-Zeilen unten->oben
        head_px = box_sample(himg, 256, 128)
        all_px = body_px + head_px             # unten: Koerper, oben: Kopf (Blender)
        atlas_pal = median_cut(all_px)
        atlas_idx = []
        for p in all_px:
            best, bd = 0, 1 << 30
            for i, q in enumerate(atlas_pal):
                d = (p[0] - q[0]) ** 2 + (p[1] - q[1]) ** 2 + (p[2] - q[2]) ** 2
                if d < bd:
                    bd = d; best = i
            atlas_idx.append(best)
        # Vorschau-PNG (Blender-Reihenfolge: Zeile 0 unten)
        prev = bpy.data.images.new("atlas550_prev", 256, 256)
        pp = []
        for i, ci in enumerate(atlas_idx):
            r, g, bb = atlas_pal[ci]
            pp += [r / 255.0, g / 255.0, bb / 255.0, 1.0]
        prev.pixels = pp
        prev.filepath_raw = os.path.join(WORKDIR, "atlas550.png")
        prev.save()
        print("CONV550 atlas gebaut, body:", bimg.name, tuple(bimg.size), "head:", himg.name, tuple(himg.size))

    # ---- Netz: Original-Vertex -> dominanter Knochen (Schluessel-Index)
    key_index = {k: i for i, k in enumerate(order)}
    meshes_data = []
    for ob in meshes:
        me = ob.data
        gi_of = {k: (ob.vertex_groups.find(picked[k]) if k in picked else -1) for k in order}
        dom = []
        bestws = []
        for v in me.vertices:
            best_key, best_w = None, -1.0
            de = {g.group: g.weight for g in v.groups}
            for key in order:
                gi = gi_of[key]
                w = de.get(gi, 0.0) if gi >= 0 else 0.0
                if gi >= 0 and w > best_w:
                    best_w = w; best_key = key
            dom.append(key_index[best_key] if best_key else key_index["root"])
            bestws.append(best_w)
        # 550b: Vertices ohne nennenswertes Gewicht in den Teilknochen (Finger
        # u. a.) fielen auf Root zurueck und blieben in der Bind-Pose stehen
        # (waagerechte Bretter an den Haenden). Naechster Knochenursprung gewinnt.
        mw_dom = arm_inv @ ob.matrix_world
        origins = [(key_index[k], rest_world[k].translation.copy()) for k in order if k in rest_world]
        n_fix = 0
        for vi2, v in enumerate(me.vertices):
            if bestws[vi2] >= 0.10:
                continue
            p = mw_dom @ v.co
            bk, bd = dom[vi2], 1e18
            for ki, o in origins:
                dd = (p - o).length_squared
                if dd < bd:
                    bd = dd; bk = ki
            if bk != dom[vi2]:
                n_fix += 1
            dom[vi2] = bk
        print("CONV550 dom-fix umgeordnet:", n_fix, "von", len(me.vertices))
        mats = []
        for m in me.materials:
            mats.append(m.name if m else "")
        meshes_data.append({"obj": ob.name, "mats": mats, "dom": dom,
                            "orig_count": len(me.vertices)})

    # 574b-v2: UV-Abdeckung des ORIGINAL-Meshes (256x256-Raster) je Objekt -
    # Grundlage der Naht-Assertion in export_lod (kein exportiertes Dreieck
    # darf eine UV-Inselgrenze ueberspannen).
    _uvcov_cache = {}
    def uv_coverage(ob):
        if id(ob) in _uvcov_cache:
            return _uvcov_cache[id(ob)]
        grid = None
        me0 = ob.data
        ouv0 = me0.uv_layers.active.data if me0.uv_layers.active else None
        if ouv0:
            me0.calc_loop_triangles()
            grid = bytearray(256 * 256)
            for lt in me0.loop_triangles:
                pts = []
                for li in lt.loops:
                    uu, vv = ouv0[li].uv
                    pts.append((min(255, max(0, round(uu * 255))),
                                min(255, max(0, round(vv * 255)))))
                (x0, y0), (x1, y1), (x2, y2) = pts
                den = (y1 - y2) * (x0 - x2) + (x2 - x1) * (y0 - y2)
                if abs(den) < 1e-9:
                    continue
                for yy in range(min(y0, y1, y2), max(y0, y1, y2) + 1):
                    for xx in range(min(x0, x1, x2), max(x0, x1, x2) + 1):
                        w0 = ((y1 - y2) * (xx - x2) + (x2 - x1) * (yy - y2)) / den
                        w1 = ((y2 - y0) * (xx - x2) + (x0 - x2) * (yy - y2)) / den
                        w2 = 1.0 - w0 - w1
                        if w0 >= -0.02 and w1 >= -0.02 and w2 >= -0.02:
                            grid[yy * 256 + xx] = 1
        _uvcov_cache[id(ob)] = grid
        return grid

    # 574b-v2 Farbgrenzen-Split: Kanten, ueber die die Diffuse-Textur stark
    # wechselt (Haarlinie, Kragen/Hals, Bund, Schuhkante), werden VOR der
    # Dezimierung topologisch getrennt (Vertex dupliziert je Seite). Die
    # Dezimierung kann dann keine Dreiecke ueber die Farbgrenze ziehen -
    # delimit={'UV'} allein schuetzt nur UV-Nähte, nicht diese Grenzen
    # innerhalb einer Insel. Schwelle = RGB-Distanz der Loop-Farben (0..255).
    # Optional argv[5]=Modus (head|all|off), argv[6]=Schwelle - fuer Tuning-Laeufe.
    FARB_MODUS = argv[5] if len(argv) > 5 else "head"
    # Optional argv[7]="repair" schaltet die Joint-UV-Reparatur ein (Experimente;
    # Standard aus: Messung schlechter als die Dezimier-UV, s. Bericht v2).
    UVREPAIR = len(argv) > 7 and argv[7] == "repair"
    # Optional argv[8]="off" schaltet die Opacity->Head-UV-Projektion ab.
    OPACITY_PROJ = not (len(argv) > 8 and argv[8] == "off")
    FARB_SPLIT_SCHWELLE = float(argv[6]) if len(argv) > 6 else 90.0
    # Texelzugriff NUR ueber gecachte 512er-Kopie als C-Array: img.pixels[i]
    # pro Loop ist in Blender 4.4 pathologisch langsam (11+ min fuer einen
    # Avatar gemessen). 512 reicht fuer die Grenzerkennung laengst (PS2 = 256).
    _pxcache = {}
    def _small_pixels(img):
        if id(img) not in _pxcache:
            c = img.copy(); c.scale(512, 512)
            arr = array('f')
            try:
                c.pixels.foreach_get(arr)
            except Exception:
                arr = array('f', c.pixels[:])
            bpy.data.images.remove(c)
            _pxcache[id(img)] = (arr, 512)
        return _pxcache[id(img)]
    def _texel_rgb(img, u, v):
        arr, W = _small_pixels(img)
        x = min(W - 1, max(0, int(round(u * (W - 1)))))
        y = min(W - 1, max(0, int(round(v * (W - 1)))))
        i = (y * W + x) * 4
        return (arr[i] * 255.0, arr[i + 1] * 255.0, arr[i + 2] * 255.0)
    def farbgrenzen_split(me, matnames):
        uvl = me.uv_layers.active
        if not uvl or bimg is None or himg is None:
            return 0
        hsl = {i for i, n in enumerate(matnames) if "head" in str(n).lower() or "opacity" in str(n).lower()}
        bm = bmesh.new()
        bm.from_mesh(me)
        buv = bm.loops.layers.uv.active
        if buv is None:
            bm.free(); return 0
        def loop_rgb(l):
            uu, vv = l[buv].uv
            img = himg if l.face.material_index in hsl else bimg
            return _texel_rgb(img, uu, vv)
        if FARB_MODUS == "off":
            bm.free(); return 0
        marked = []
        for e in bm.edges:
            if FARB_MODUS == "head" and all(l.face.material_index not in hsl for l in e.link_loops):
                continue
            for l in e.link_loops:
                c1 = loop_rgb(l); c2 = loop_rgb(l.link_loop_next)
                d2 = (c1[0] - c2[0]) ** 2 + (c1[1] - c2[1]) ** 2 + (c1[2] - c2[2]) ** 2
                if d2 > FARB_SPLIT_SCHWELLE * FARB_SPLIT_SCHWELLE:
                    marked.append(e); break
        n = len(marked)
        if marked:
            bmesh.ops.split_edges(bm, edges=marked)
            bm.to_mesh(me)
        bm.free()
        return n

    # 574b-v2 Farbcheck (Ground Truth): Farbe des exportierten Dreiecks
    # (Schwerpunkt-UV in der Diffuse) gegen Farbe des raeumlich naechsten
    # ORIGINAL-Dreiecks (Schwerpunkt-UV in der Diffuse). Distanz >100 =
    # Dreieck malt eine andere Farbe als die Oberflaeche an dieser Stelle
    # (Farbgrenzen-Verletzung durch die Dezimierung). Nur Diagnose/Print.
    _origpoly_cache = {}
    def orig_polys(ob, matnames):
        if id(ob) in _origpoly_cache:
            return _origpoly_cache[id(ob)]
        me0 = ob.data
        ouv0 = me0.uv_layers.active.data if me0.uv_layers.active else None
        hsl = {i for i, n in enumerate(matnames) if "head" in str(n).lower() or "opacity" in str(n).lower()}
        mw0 = arm_inv @ ob.matrix_world
        items = []
        if ouv0:
            for poly in me0.polygons:
                g = B @ (mw0 @ poly.center)
                cen = (g.x * scale, g.y * scale, g.z * scale - zmin * scale)
                cu = cv = 0.0
                for li in poly.loop_indices:
                    cu += ouv0[li].uv[0]; cv += ouv0[li].uv[1]
                nn = max(len(poly.loop_indices), 1)
                img = himg if poly.material_index in hsl else bimg
                items.append((cen, _texel_rgb(img, cu / nn, cv / nn)))
        cell = 25.0
        grid = {}
        for i, (cen, _c) in enumerate(items):
            grid.setdefault((int(cen[0] / cell), int(cen[1] / cell), int(cen[2] / cell)), []).append(i)
        _origpoly_cache[id(ob)] = (items, grid, cell, hsl)
        return _origpoly_cache[id(ob)]

    def farbcheck(ob, matnames, tag, tris_, verts_, uvs_, tags_):
        if bimg is None or himg is None:
            return
        items, grid, cell, hsl = orig_polys(ob, matnames)
        if not items:
            return
        bad = 0; ex = []; bad_head = 0; tot_head = 0
        _op_slots = {i for i, n in enumerate(matnames)
                     if "opacity" in str(n).lower() and "head" not in str(n).lower()}
        for t3 in tris_:
            if tags_[t3[0]] in _op_slots:
                continue  # Opacity-Haar-Schale: Projektion per Konstruktion korrekt
            cen = tuple(sum(verts_[t3[k]][c] for k in range(3)) / 3.0 for c in range(3))
            cx, cy, cz = int(cen[0] / cell), int(cen[1] / cell), int(cen[2] / cell)
            best, bd = 0, 1e18
            for ring in (1, 2, 4, 8, 16):
                for dx in range(-ring, ring + 1):
                    for dy in range(-ring, ring + 1):
                        for dz in range(-ring, ring + 1):
                            if ring > 1 and max(abs(dx), abs(dy), abs(dz)) != ring:
                                continue
                            for i in grid.get((cx + dx, cy + dy, cz + dz), ()):
                                oc = items[i][0]
                                dd = (oc[0] - cen[0]) ** 2 + (oc[1] - cen[1]) ** 2 + (oc[2] - cen[2]) ** 2
                                if dd < bd:
                                    bd = dd; best = i
                if bd < 1e17:
                    break
            cu = sum(uvs_[t3[k]][0] for k in range(3)) / 3.0
            cv = sum(uvs_[t3[k]][1] for k in range(3)) / 3.0
            img = himg if tags_[t3[0]] in hsl else bimg
            cexp = _texel_rgb(img, cu, cv)
            corg = items[best][1]
            d = math.sqrt(sum((cexp[k] - corg[k]) ** 2 for k in range(3)))
            if tags_[t3[0]] in hsl:
                tot_head += 1
                if d > 100.0:
                    bad_head += 1
                    if len(ex) < 5:
                        ex.append(([round(v) for v in cen], [round(v) for v in corg], [round(v) for v in cexp], round(d)))
            if d > 100.0:
                bad += 1
        print("CONV574 farbcheck", tag, ob.name, "abweichend>100:", bad, "von", len(tris_),
              "| Kopf:", bad_head, "von", tot_head, flush=True)
        for e in ex:
            print("CONV574 farbcheck beispiel:", e, flush=True)

    # 574b-v2 Joint-UV-Reparatur: je exportierter Ecke die UV des Original-
    # Loops, der in 3D UND UV gemeinsam am naechsten liegt (Score =
    # d3^2 + (40cm * dUV)^2, gleicher Material-Slot). Die Dezimier-UV allein
    # landet an Farbgrenzen (Haarlinie) auf der falschen Seite; der fruehere
    # 565i-Snap (nur 3D-naechster Vertex) zog Ecken ueber die Grenze.
    # Cache je Mesh: Loops je Original-Vertex/Slot + 2cm-Raster der Positionen.
    _repcache = {}
    def repair_data(ob, orig):
        if id(ob) in _repcache:
            return _repcache[id(ob)]
        me0 = ob.data
        ouv0 = me0.uv_layers.active.data if me0.uv_layers.active else None
        lbv = [dict() for _ in range(len(me0.vertices))]
        if ouv0:
            for poly in me0.polygons:
                sl = poly.material_index
                for li in poly.loop_indices:
                    lp = me0.loops[li]
                    lbv[lp.vertex_index].setdefault(sl, []).append(tuple(ouv0[li].uv))
        rgrid = {}
        for i, p0 in enumerate(orig):
            rgrid.setdefault((int(p0.x / 2.0), int(p0.y / 2.0), int(p0.z / 2.0)), []).append(i)
        _repcache[id(ob)] = (lbv, rgrid)
        return _repcache[id(ob)]

    # 574b-v2 Opacity-Projektion: Slot "opacity" ist die Haar-Schale auf dem
    # Kopf (nur z>~1580, F: lange Haare). Ihre FBX-UVs gehoeren zur Opacity-
    # Textur und treffen in der Kopf-Diffuse Haut-Texel (beige Flecken auf
    # der Krone, im Original-Export per Ecke nachgewiesen: Export-UV ==
    # Original-UV, Originaltextur dort hautfarben). Projektion je DREIECK:
    # das ganze Schalen-Dreieck wird auf das naechste Kopf-Dreieck projiziert
    # (baryzentrische UV-Interpolation auf diesem einen Dreieck) - die UVs
    # bleiben garantiert in einer Insel (Ecken-Projektion zog 12 Dreiecke
    # ueber Naehte, gemessen). Kopfhaut darunter ist Haar gemalt -> Haarfarbe
    # mit Straehnen-Variation.
    def _closest_tri_bary(p, a, b, c):
        ab = b - a; ac = c - a; ap = p - a
        d1 = ab.dot(ap); d2 = ac.dot(ap)
        if d1 <= 0 and d2 <= 0:
            return (1.0, 0.0, 0.0)
        bp = p - b; d3 = ab.dot(bp); d4 = ac.dot(bp)
        if d3 >= 0 and d4 <= d3:
            return (0.0, 1.0, 0.0)
        vc = d1 * d4 - d3 * d2
        if vc <= 0 and d1 >= 0 and d3 <= 0:
            v = d1 / (d1 - d3) if (d1 - d3) else 0.0
            return (1.0 - v, v, 0.0)
        cp = p - c; d5 = ab.dot(cp); d6 = ac.dot(cp)
        if d6 >= 0 and d5 <= d6:
            return (0.0, 0.0, 1.0)
        vb = d5 * d2 - d1 * d6
        if vb <= 0 and d2 >= 0 and d6 <= 0:
            w = d2 / (d2 - d6) if (d2 - d6) else 0.0
            return (1.0 - w, 0.0, w)
        va = d3 * d6 - d5 * d4
        if va <= 0 and (d4 - d3) >= 0 and (d5 - d6) >= 0:
            w = (d4 - d3) / ((d4 - d3) + (d5 - d6)) if ((d4 - d3) + (d5 - d6)) else 0.0
            return (0.0, 1.0 - w, w)
        denom = 1.0 / (va + vb + vc) if (va + vb + vc) else 0.0
        v = vb * denom; w = vc * denom
        return (1.0 - v - w, v, w)

    _headpoly_cache = {}
    def head_polys(ob, head_slots):
        if id(ob) in _headpoly_cache:
            return _headpoly_cache[id(ob)]
        me0 = ob.data
        ouv0 = me0.uv_layers.active.data if me0.uv_layers.active else None
        mw0 = arm_inv @ ob.matrix_world
        items = []
        if ouv0:
            me0.calc_loop_triangles()
            for lt in me0.loop_triangles:
                if lt.material_index not in head_slots:
                    continue
                pa = []
                ua = []
                for li in lt.loops:
                    pa.append(mw0 @ me0.vertices[me0.loops[li].vertex_index].co)
                    ua.append(tuple(ouv0[li].uv))
                cen = (pa[0] + pa[1] + pa[2]) / 3.0
                items.append((cen, pa[0], pa[1], pa[2], ua[0], ua[1], ua[2]))
        grid = {}
        for i, it in enumerate(items):
            cen = it[0]
            grid.setdefault((int(cen.x / 2.0), int(cen.y / 2.0), int(cen.z / 2.0)), []).append(i)
        _headpoly_cache[id(ob)] = (items, grid)
        return _headpoly_cache[id(ob)]

    def project_tri_uvs(ob, cen3, head_slots):
        items, grid = head_polys(ob, head_slots)
        if not items:
            return None
        cx, cy, cz = int(cen3.x / 2.0), int(cen3.y / 2.0), int(cen3.z / 2.0)
        cand = []
        for ring in (1, 2, 4, 8):
            for dx in range(-ring, ring + 1):
                for dy in range(-ring, ring + 1):
                    for dz in range(-ring, ring + 1):
                        if ring > 1 and max(abs(dx), abs(dy), abs(dz)) != ring:
                            continue
                        cand += grid.get((cx + dx, cy + dy, cz + dz), ())
            if cand:
                break
        best = None; bs = 1e18
        for i in cand:
            _cen, pa, pb, pc, ua, ub, uc = items[i]
            bary = _closest_tri_bary(cen3, pa, pb, pc)
            q = pa * bary[0] + pb * bary[1] + pc * bary[2]
            dd = (q - cen3).length_squared
            if dd < bs:
                bs = dd; best = items[i]
        return best

    def project_uv_on_poly(poly, p):
        _cen, pa, pb, pc, ua, ub, uc = poly
        bary = _closest_tri_bary(p, pa, pb, pc)
        return (bary[0] * ua[0] + bary[1] * ub[0] + bary[2] * uc[0],
                bary[0] * ua[1] + bary[1] * ub[1] + bary[2] * uc[1])

    _splitcache = {}
    def export_lod(ob, idx, ratio, tag):
        # Kopie dezimieren (Bind-Pose, ohne Armature-Modifikator anzufassen).
        # Der Farbgrenzen-Split wird je Mesh nur einmal gebaut (Ratio-Suche
        # wuerde ihn sonst je Versuch wiederholen) und dann kopiert.
        if id(ob) not in _splitcache:
            basis = ob.data.copy()
            nfarb = farbgrenzen_split(basis, meshes_data[idx]["mats"])
            print("CONV574 farbsplit", ob.name, "Kanten:", nfarb, flush=True)
            _splitcache[id(ob)] = basis
        me = _splitcache[id(ob)].copy()
        tmp = bpy.data.objects.new("lodtmp", me)
        bpy.context.collection.objects.link(tmp)
        bpy.context.view_layer.objects.active = tmp
        tmp.select_set(True)
        mod = tmp.modifiers.new("dec", "DECIMATE")
        mod.decimate_type = "COLLAPSE"
        # 574b-v2: NIEMALS Kanten ueber UV-Naehte zusammenfallen lassen -
        # sonst entstehen Dreiecke quer ueber zwei UV-Inseln (zerfetzte
        # Haar-/Uniform-Flecken im Spiel, PS2 = 1 UV je Vertex).
        # (delimit NORMAL probiert: Vertexzahl explodiert, kein Bildgewinn -
        # Normalen-Knicke faengt die Neuberechnung unten ab.)
        mod.delimit = {'UV'}
        mod.ratio = ratio
        bpy.ops.object.modifier_apply(modifier=mod.name)
        me.calc_loop_triangles()
        uv = me.uv_layers.active.data if me.uv_layers.active else None
        # Vertices in den Armature-Raum (cm), Dezimater arbeitet lokal
        mw = arm_inv @ ob.matrix_world
        pos = [mw @ v.co for v in me.vertices]
        nrm = [v.normal.copy() for v in me.vertices]
        rotw = mw.to_3x3()
        nrm = [(rotw @ n).normalized() for n in nrm]
        # Dominanter Knochen: naechster Original-Vertex (brute force mit Raster ok)
        orig = [mw @ v.co for v in ob.data.vertices]
        lbv, rgrid = repair_data(ob, orig) if UVREPAIR else (None, None)
        def repair_uv(p, u, tu, slot):
            cx, cy, cz = int(p.x / 2.0), int(p.y / 2.0), int(p.z / 2.0)
            best = None; bs = 1e18
            for ring in (1, 2, 4):
                for dx in range(-ring, ring + 1):
                    for dy in range(-ring, ring + 1):
                        for dz in range(-ring, ring + 1):
                            if ring > 1 and max(abs(dx), abs(dy), abs(dz)) != ring:
                                continue
                            for oi in rgrid.get((cx + dx, cy + dy, cz + dz), ()):
                                cand = lbv[oi].get(slot)
                                if not cand:
                                    continue
                                dd3 = (orig[oi] - p).length_squared
                                for (cu, cv) in cand:
                                    s = dd3 + 1600.0 * ((cu - u) ** 2 + (cv - tu) ** 2)
                                    if s < bs:
                                        bs = s; best = (cu, cv)
                if best is not None:
                    break
            return best if best is not None else (u, tu)
        dom = meshes_data[idx]["dom"]
        # grobes Raster fuer Tempo (Einheiten cm: Zelle 2 cm, Ring-Suche)
        cell = 2.0
        grid = {}
        for i, p in enumerate(orig):
            grid.setdefault((int(p.x / cell), int(p.y / cell), int(p.z / cell)), []).append(i)
        def nearest(p):
            cx, cy, cz = int(p.x / cell), int(p.y / cell), int(p.z / cell)
            best, bd = 0, 1e18
            for ring in (1, 2, 4, 8):
                for dx in range(-ring, ring + 1):
                    for dy in range(-ring, ring + 1):
                        for dz in range(-ring, ring + 1):
                            if ring > 1 and max(abs(dx), abs(dy), abs(dz)) != ring:
                                continue
                            for i in grid.get((cx + dx, cy + dy, cz + dz), ()):
                                d = (orig[i] - p).length_squared
                                if d < bd:
                                    bd = d; best = i
                if bd < 1e17:
                    break
            return best
        near_idx = [nearest(p) for p in pos]
        bone_of = [dom[i] for i in near_idx]
        # 574b-v2: KEIN UV-Snap mehr (der Snap auf den raeumlich naechsten
        # Original-Vertex zog Verts ueber Haar-/Kragennähte auf die falsche
        # Insel = beige/schwarze Flecken). Die dezimierte Loop-UV ist mit
        # delimit={'UV'} inselrein und wird unveraendert uebernommen.
        out_v, out_n, out_b, out_uv, out_tag, out_vi = [], [], [], [], [], []
        vmap = {}
        tris = []
        matname = meshes_data[idx]["mats"]
        _opacity_slots = {i for i, n in enumerate(matname)
                          if "opacity" in str(n).lower() and "head" not in str(n).lower()}
        _head_slots = [i for i, n in enumerate(matname) if "head" in str(n).lower()]
        for lt in me.loop_triangles:
            idxs = []
            _proj_poly = None
            if OPACITY_PROJ and lt.material_index in _opacity_slots and _head_slots and uv:
                _cen3 = Vector((0.0, 0.0, 0.0))
                for li in lt.loops:
                    _cen3 += pos[me.loops[li].vertex_index]
                _cen3 /= 3.0
                _proj_poly = project_tri_uvs(ob, _cen3, _head_slots)
            for li in lt.loops:
                vi = me.loops[li].vertex_index
                u = tu = 0.0
                if uv:
                    u, tu = uv[li].uv
                p = pos[vi]
                su, sv = (repair_uv(p, u, tu, lt.material_index)
                          if (UVREPAIR and uv) else (u, tu))
                if _proj_poly is not None:
                    su, sv = project_uv_on_poly(_proj_poly, p)
                # 574b-v2 UV-Seam-Split: ein Export-Vertex je (dezimierter
                # Vertex, UV-Texel auf dem PS2-255-Raster). Die Normalen
                # werden NACH dem Dreiecksaufbau je Export-Vertex aus den
                # anliegenden Flaechen flaechengewichtet neu gemittelt
                # (s.u.): Die Loop-/Vertex-Normalen des Dezimierers sind
                # nach dem Kollabieren vererbt statt neu gemittelt und
                # stehen an ~1000 Ecken >60 Grad zur Flaeche (dunkle
                # Flecken an Schultern/Aermeln) - gemessen, nicht geraten.
                gn = B @ nrm[vi]
                key = (vi, round(su * 255), round(sv * 255))
                if key not in vmap:
                    g = B @ p
                    vmap[key] = len(out_v)
                    out_v.append([round(g.x * scale, 2), round(g.y * scale, 2),
                                  round(g.z * scale - zmin * scale, 2)])
                    # Fallback-Normale (Vertex-Normale), wird unten durch
                    # die flaechengewichtete Mittelung ersetzt, wo Dreiecke
                    # anliegen.
                    out_n.append([round(gn.x, 4), round(gn.y, 4), round(gn.z, 4)])
                    out_b.append(bone_of[vi])
                    out_uv.append([round(su, 5), round(sv, 5)])
                    out_tag.append(lt.material_index)
                    out_vi.append(vi)
                idxs.append(vmap[key])
            tris.append(idxs)
        # 574b-v2 Winding-Fix: Der Dezimierer kann an duennen Stellen
        # (Hals, Kragen) Dreiecke mit umgekehrter Umlaufrichtung erzeugen.
        # Solche Flaechen stehen gegen die (autoritativ nach aussen
        # zeigenden) Original-Vertex-Normalen in out_n und wuerden im Spiel
        # weggecullt / falsch schattiert. Umlauf umkehren (Eckzuordnung
        # UV/Normale je Vertex bleibt erhalten), dann erst mitteln.
        _nflip = 0
        for _ti in range(len(tris)):
            _t3 = tris[_ti]
            if len(_t3) != 3:
                continue
            _a = Vector(out_v[_t3[0]]); _b = Vector(out_v[_t3[1]]); _c = Vector(out_v[_t3[2]])
            _fn = (_b - _a).cross(_c - _a)
            if _fn.length_squared < 1e-12:
                continue
            _ref = Vector((0.0, 0.0, 0.0))
            for _vi3 in _t3:
                _ref += Vector(out_n[_vi3])
            if _ref.length_squared > 1e-12 and _fn.dot(_ref) < 0.0:
                tris[_ti] = [_t3[0], _t3[2], _t3[1]]
                _nflip += 1
        print("CONV574 v2 windingfix", tag, ob.name, "umgedrehte Dreiecke:", _nflip,
              "von", len(tris), flush=True)
        # 574b-v2 Normalen je Falte (Smooth-by-Angle): Export-Verts an
        # Falten/Knicken (Schulter, Ärmel, Hosenbund) werden je
        # Flächen-Cluster gesplittet (Normalen <55 Grad beieinander),
        # innerhalb des Clusters flächengewichtet gemittelt. Die
        # Mittelung über ALLE anliegenden Flächen (vorheriger Stand)
        # stellte Normalen an 36+ Dreiecken gegen ihre Fläche
        # (dot -0,86..-0,54 an Schulter/Unterarm gemessen) = schwarze
        # Flecken auf Arm/Uniform; die vererbten Dezimierer-Normalen
        # waren noch schlechter. UV-Seam-Split bleibt unverändert.
        _fn_list = []
        for _t3 in tris:
            if len(_t3) != 3:
                _fn_list.append(None)
                continue
            _a = Vector(out_v[_t3[0]]); _b = Vector(out_v[_t3[1]]); _c = Vector(out_v[_t3[2]])
            _fn = (_b - _a).cross(_c - _a)
            _fn_list.append(_fn if _fn.length_squared > 1e-12 else None)
        _inc = [[] for _ in out_v]
        for _ti, _t3 in enumerate(tris):
            if len(_t3) != 3:
                continue
            for _vi3 in _t3:
                _inc[_vi3].append(_ti)
        _COS55 = 0.5736
        _new_v, _new_n, _new_b, _new_uv, _new_tag, _new_vi = [], [], [], [], [], []
        _cmap = {}
        _first = {}
        _nsplit = 0
        for _vi3 in range(len(out_v)):
            _clusters = []
            for _ti in _inc[_vi3]:
                _fn = _fn_list[_ti]
                if _fn is None:
                    continue
                _fnu = _fn.normalized()
                _placed = False
                for _cl in _clusters:
                    if _cl[0].length_squared > 1e-12 and _cl[0].normalized().dot(_fnu) > _COS55:
                        _cl[0] += _fn
                        _cl[1].append(_ti)
                        _placed = True
                        break
                if not _placed:
                    _clusters.append([_fn.copy(), [_ti]])
            if not _clusters:
                _clusters = [[Vector((0.0, 0.0, 0.0)), []]]
            if len(_clusters) > 1:
                _nsplit += 1
            for _cl in _clusters:
                _ni = len(_new_v)
                if _vi3 not in _first:
                    _first[_vi3] = _ni
                _new_v.append(out_v[_vi3])
                _new_b.append(out_b[_vi3])
                _new_uv.append(out_uv[_vi3])
                _new_tag.append(out_tag[_vi3])
                _new_vi.append(out_vi[_vi3])
                if _cl[0].length_squared > 1e-12:
                    _nn = _cl[0].normalized()
                    _new_n.append([round(_nn.x, 4), round(_nn.y, 4), round(_nn.z, 4)])
                else:
                    _new_n.append(out_n[_vi3])
                for _ti in _cl[1]:
                    _cmap[(_vi3, _ti)] = _ni
        tris = [[_cmap.get((_vi3, _ti), _first[_vi3]) for _vi3 in _t3]
                for _ti, _t3 in enumerate(tris)]
        print("CONV574 v2 falten-split", tag, ob.name,
              "verts mit Falte:", _nsplit, "verts vorher", len(out_v), "nachher", len(_new_v), flush=True)
        out_v, out_n, out_b, out_uv, out_tag, out_vi = _new_v, _new_n, _new_b, _new_uv, _new_tag, _new_vi
        # 574b-v2 Naht-Assertion: Innentestpunkte (Schwerpunkt + 3 Naehpunkte)
        # jedes Dreiecks muessen in der Original-UV-Abdeckung liegen
        # (Dilate 3 Texel fuer die Dezimierungs-Glaettung der Inselraender).
        # Ein Dreieck quer ueber zwei Inseln faellt hier zuverlaessig auf.
        grid = uv_coverage(ob)
        if grid is not None:
            bad = 0; mxe = 0.0; badex = []
            for t3 in tris:
                pu = [out_uv[i] for i in t3]
                for ai in range(3):
                    bi = (ai + 1) % 3
                    mxe = max(mxe, math.hypot(pu[ai][0] - pu[bi][0], pu[ai][1] - pu[bi][1]))
                verletzt = False
                # v2 verschaerft: ganzes Dreieck abtasten (Barygrid 1/6 inkl.
                # Raender/Ecken), Dilate 2 Texel gegen Eckenschneiden am
                # Inselrand. Ein Dreieck quer ueber Inseln faellt auch mit
                # weit aussen liegenden Testpunkten auf.
                for ai6 in range(7):
                    for bi6 in range(7 - ai6):
                        wa = ai6 / 6.0; wb = bi6 / 6.0; wc = 1.0 - wa - wb
                        px = min(255, max(0, round((wa * pu[0][0] + wb * pu[1][0] + wc * pu[2][0]) * 255)))
                        py = min(255, max(0, round((wa * pu[0][1] + wb * pu[1][1] + wc * pu[2][1]) * 255)))
                        ok = False
                        for dy in range(-2, 3):
                            for dx in range(-2, 3):
                                gx, gy = px + dx, py + dy
                                if 0 <= gx < 256 and 0 <= gy < 256 and grid[gy * 256 + gx]:
                                    ok = True; break
                            if ok:
                                break
                        if not ok:
                            verletzt = True
                            if len(badex) < 5:
                                badex.append((pu, (px, py)))
                            break
                    if verletzt:
                        break
                if verletzt:
                    bad += 1
            print("CONV574 v2 nahtcheck", tag, ob.name, "verletzte Dreiecke:", bad,
                  "von", len(tris), "maxUVkante %.3f" % mxe)
            for ex in badex:
                print("CONV574 v2 nahtbeispiel:", ex)
            assert bad == 0, "UV-Inselverletzung in %s %s (%d Dreiecke)" % (tag, ob.name, bad)
        farbcheck(ob, matname, tag, tris, out_v, out_uv, out_tag)
        bpy.data.objects.remove(tmp, do_unlink=True)
        bpy.data.objects.remove(me, do_unlink=True) if False else None
        print("CONV550 lod", tag, ob.name, "tris:", len(tris), "verts:", len(out_v))
        return {"obj": ob.name, "verts": out_v, "normals": out_n, "bones": out_b,
                "uvs": out_uv, "mat_of_vert": matname, "slot_of_vert": out_tag,
                "tris": tris}

    def export_target(ob, idx, target, tag):
        # 574b: Ratio-Suche auf Ziel-Dreieckszahl (Decimate-Verhalten je Avatar anders).
        # v2: zusaetzlich Vertex-Deckel (Main-Scratch [2048], Header-Assert 2040;
        # Ziel hier 2000 mit Reserve fuer Extras). Die Vertexzahl streut je
        # nach Ratio stark (Opacity-Projektion spaltet Ecken) - Deckel gewinnt.
        VMAX = 1950  # inkl. Reserve fuer Extras (A Kappe+Abzeichen 83 Verts, B Krawatte 18)
        full_me = ob.data
        full_me.calc_loop_triangles()
        full = max(len(full_me.loop_triangles), 1)
        ratio = min(0.95, max(0.02, target / float(full)))
        best = None; best_ok = None
        for versuch in range(8):
            got = export_lod(ob, idx, ratio, tag)
            n = len(got["tris"]); nv = len(got["verts"])
            print("CONV574 ziel", tag, ob.name, "versuch", versuch, "ratio %.4f tris %d ziel %d verts %d" % (ratio, n, target, nv))
            best = got
            if nv <= VMAX:
                if best_ok is None or n > len(best_ok["tris"]):
                    best_ok = got
                if abs(n - target) <= 0.15 * target or n == 0:
                    break
                # Deckel haelt, Dreiecke zu wenige: moderat nach oben tasten.
                ratio = min(0.98, max(0.01, ratio * min(1.15, target / float(max(n, 1)))))
            else:
                if best_ok is not None:
                    break  # akzeptierter Stand unter dem Deckel existiert
                ratio = min(0.98, max(0.01, ratio * (VMAX / float(nv)) * 0.97))
        if best_ok is not None:
            best = best_ok
        assert len(best["verts"]) <= 2040, "Vertex-Deckel gerissen: %s %s %d" % (tag, ob.name, len(best["verts"]))
        return best

    lod0 = [export_target(ob, i, TRIS_HD, "HD") for i, ob in enumerate(meshes)]
    lod1 = [export_target(ob, i, TRIS_MID, "MID") for i, ob in enumerate(meshes)]
    n0 = sum(len(x["tris"]) for x in lod0); n1 = sum(len(x["tris"]) for x in lod1)
    print("CONV550 tris LOD0:", n0, "LOD1:", n1)

    # ---- Ruhe-Skinmatrizen (Spielraum): bindInv je Knochen (3x4, mm)
    bind_inv = {}
    for key in order:
        rot, t = to_game_mat(rest_world[key])
        m4 = Matrix(((rot[0][0], rot[0][1], rot[0][2], t.x),
                     (rot[1][0], rot[1][1], rot[1][2], t.y),
                     (rot[2][0], rot[2][1], rot[2][2], t.z),
                     (0, 0, 0, 1)))
        inv = m4.inverted()
        bind_inv[key] = [[round(inv[r][c], 6) for c in range(4)] for r in range(3)]

    # ---- Clips backen (15 Hz) ------------------------------------------------
    def bake_clip(fbx_path, tag):
        bpy.ops.wm.read_factory_settings(use_empty=True)
        bpy.ops.import_scene.fbx(filepath=fbx_path)
        src_arm = next((o for o in bpy.data.objects if o.type == "ARMATURE"), None)
        act = None
        if src_arm and src_arm.animation_data and src_arm.animation_data.action:
            act = src_arm.animation_data.action
        else:
            for a in bpy.data.actions:
                act = a
        fr = act.frame_range if act else (0, 1)
        # Avatar-Armature als Szene-Objekt dupliziert mitnehmen (gleiche Namen)
        # Einfach: Pose der Quell-Armature mit Avatar-Resthierarchie auswerten.
        # Wir nutzen die Quell-Armature direkt (gleiche Knochennamen erwartet).
        bones_src = {}
        for key in order:
            if key in picked and src_arm and src_arm.data.bones.get(picked[key]):
                bones_src[key] = src_arm.data.bones[picked[key]]
        fps = bpy.context.scene.render.fps / max(bpy.context.scene.render.fps_base, 0.01)
        step = max(1, int(round(fps / 15.0)))
        frames = []
        f0 = int(fr[0]); f1 = int(fr[1])
        for f in range(f0, f1 + 1, step):
            bpy.context.scene.frame_set(f)
            dg = bpy.context.evaluated_depsgraph_get()
            ev = src_arm.evaluated_get(dg)
            world = {}
            for key, pb_src in list(bones_src.items()):
                pb = ev.pose.bones.get(pb_src.name)
                if pb:
                    world[key] = pb.matrix.copy()  # Armature-Raum (cm), s. oben
            # Eltern-relativ in Spielbasis
            entries = {}
            for key in order:
                if key not in world:
                    continue
                par = parents.get(key)
                if par and par in world:
                    local = world[par].inverted() @ world[key]
                    rot, t = to_game_mat(local, ground=False)
                else:
                    local = world[key]
                    rot, t = to_game_mat(local, ground=True)
                q = rot.to_quaternion()
                if q.w < 0:
                    q = -q
                entries[key] = {"p": [round(t.x, 2), round(t.y, 2), round(t.z, 2)],
                                "q": [round(q.x, 5), round(q.y, 5), round(q.z, 5), round(q.w, 5)]}
            frames.append(entries)
        # In-Place: Wurzel-XY auf Frame 0 einfrieren (kein Gleiten zur Laufzeit)
        if frames and "root" in frames[0]:
            bx, by = frames[0]["root"]["p"][0], frames[0]["root"]["p"][1]
            for fr_e in frames:
                if "root" in fr_e:
                    fr_e["root"]["p"][0] = bx
                    fr_e["root"]["p"][1] = by
        print("CONV550 clip", tag, "frames:", len(frames), "range:", f0, f1, "fps:", fps, "step:", step)
        return {"tag": tag, "frames": frames}

    clips = {"walk": {"tag": "walk", "frames": []}, "run": {"tag": "run", "frames": []}, "idle": {"tag": "idle", "frames": []}}  # 565: Clips werden aus Alt-JSON graftet

    out = {
        "picked": picked, "order": order, "parents": {k: parents.get(k) for k in order},
        "bind_inv": bind_inv, "textures": tex_files,
        "atlas_pal": [list(p) for p in atlas_pal] if atlas_pal else None,
        "atlas_idx_blender_rows": atlas_idx,
        "lod0": lod0, "lod1": lod1,
        "clips": clips,
        "height_m_blender": height_m, "scale": scale,
    }
    with open(OUTJSON, "w", encoding="utf-8") as fh:
        json.dump(out, fh)
    print("CONV550_JSON_OUT", OUTJSON, os.path.getsize(OUTJSON))

main()
