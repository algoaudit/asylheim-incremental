# convert550.py - Rocketbox FBX -> JSON (Zwischenformat fuer feat_550.h)
# Blender 4.4 headless, nur Import/Export von Daten. Aufruf:
# blender -b --factory-startup --python convert550.py -- avatar.fbx walk.fbx run.fbx idle.fbx out.json workdir
# Schritte: Avatar laden, Knochen-Teilmenge + Hierarchie, Vorwaerts aus
# Fuss/Zehen-Knochen, Dezimierung LOD0/LOD1 (Vertexgruppen per Naechst-
# Nachbar vom Original uebernommen, dominant = rigid), Clips als
# Eltern-relative Orts+Quaternionen bei 15 Hz gebacken, Farbtexturen als
# PNG in workdir. Koordinaten danach: x=rechts, y=vor, z=hoch (mm).
import bpy, sys, os, json, math
from mathutils import Matrix, Vector, Quaternion

argv = sys.argv[sys.argv.index("--") + 1:]
AVATAR, OUTJSON, WORKDIR = argv[0], argv[1], argv[2]
TRIS_HD = int(argv[3]) if len(argv) > 3 else 2300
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

    def export_lod(ob, idx, ratio, tag):
        # Kopie dezimieren (Bind-Pose, ohne Armature-Modifikator anzufassen)
        me = ob.data.copy()
        tmp = bpy.data.objects.new("lodtmp", me)
        bpy.context.collection.objects.link(tmp)
        bpy.context.view_layer.objects.active = tmp
        tmp.select_set(True)
        mod = tmp.modifiers.new("dec", "DECIMATE")
        mod.decimate_type = "COLLAPSE"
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
        # 574b UV-Snap: UVs des naechsten Original-Vertex (je dessen Loop-UV,
        # naechste zur dezimierten UV) statt Dezimier-Interpolation ueber die
        # Haarlinie hinweg (Haarflecken 565i). Original-Loop-UVs je Vertex:
        orig_uvs = {}
        ouv = ob.data.uv_layers.active.data if ob.data.uv_layers.active else None
        if ouv:
            for lp in ob.data.loops:
                orig_uvs.setdefault(lp.vertex_index, []).append(tuple(ouv[lp.index].uv))
        out_v, out_n, out_b, out_uv, out_tag = [], [], [], [], []
        vmap = {}
        tris = []
        matname = meshes_data[idx]["mats"]
        for lt in me.loop_triangles:
            idxs = []
            for li in lt.loops:
                vi = me.loops[li].vertex_index
                u = tu = 0.0
                if uv:
                    u, tu = uv[li].uv
                p = pos[vi]
                key = (vi, round(u, 4), round(tu, 4))
                if key not in vmap:
                    g = B @ p
                    gn = B @ nrm[vi]
                    vmap[key] = len(out_v)
                    out_v.append([round(g.x * scale, 2), round(g.y * scale, 2),
                                  round(g.z * scale - zmin * scale, 2)])
                    out_n.append([round(gn.x, 4), round(gn.y, 4), round(gn.z, 4)])
                    out_b.append(bone_of[vi])
                    su, sv = u, tu
                    cand = orig_uvs.get(near_idx[vi])
                    if cand:
                        bd2, buv = 1e18, None
                        for (cu, cv) in cand:
                            dd2 = (cu - u) * (cu - u) + (cv - tu) * (cv - tu)
                            if dd2 < bd2:
                                bd2, buv = dd2, (cu, cv)
                        if buv is not None and bd2 < 0.0625:
                            su, sv = buv
                    out_uv.append([round(su, 5), round(sv, 5)])
                    out_tag.append(lt.material_index)
                idxs.append(vmap[key])
            tris.append(idxs)
        bpy.data.objects.remove(tmp, do_unlink=True)
        bpy.data.objects.remove(me, do_unlink=True) if False else None
        print("CONV550 lod", tag, ob.name, "tris:", len(tris), "verts:", len(out_v))
        return {"obj": ob.name, "verts": out_v, "normals": out_n, "bones": out_b,
                "uvs": out_uv, "mat_of_vert": matname, "slot_of_vert": out_tag,
                "tris": tris}

    def export_target(ob, idx, target, tag):
        # 574b: Ratio-Suche auf Ziel-Dreieckszahl (Decimate-Verhalten je Avatar anders).
        full_me = ob.data
        full_me.calc_loop_triangles()
        full = max(len(full_me.loop_triangles), 1)
        ratio = min(0.95, max(0.02, target / float(full)))
        best = None
        for versuch in range(4):
            got = export_lod(ob, idx, ratio, tag)
            n = len(got["tris"])
            print("CONV574 ziel", tag, ob.name, "versuch", versuch, "ratio %.4f tris %d ziel %d" % (ratio, n, target))
            best = got
            if abs(n - target) <= 0.15 * target or n == 0:
                break
            ratio = min(0.98, max(0.01, ratio * (target / float(n))))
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
