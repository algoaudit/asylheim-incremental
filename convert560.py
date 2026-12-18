# convert560.py - Rocketbox-Aktionsclips -> JSON (Zwischenformat fuer feat_560.h)
# Blender 4.4 headless, nur Import von Daten. Aufruf:
# blender -b --factory-startup --python convert560.py -- avatar.fbx aus.json clip1.fbx:tag1 clip2.fbx:tag2 ...
# Quelle: Microsoft Rocketbox Male_Adult_01 + Static-Clips (MIT, LICENSE.md in
# assets_quellen\560\rocketbox). Gleiches Bip01-Rig wie 550: 21 Koerperknochen,
# Eltern-relative Orts+Quaternionen bei 15 Hz, Basis/Skalierung wie convert550c.
# Zusaetzlich FK-Probe: Hand-Weltpositionen (Spielraum mm) je gebackenem Frame.
import bpy, sys, os, json
from mathutils import Matrix, Vector

argv = sys.argv[sys.argv.index("--") + 1:]
AVATAR, OUTJSON = argv[0], argv[1]
CLIPS = []
for a in argv[2:]:
    path, tag = a.rsplit(":", 1)
    CLIPS.append((path, tag))

def norm(s):
    return "".join(ch for ch in s.lower() if ch.isalnum())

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
PARENT_HINT = {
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
    r = f.cross(up); r.normalize()
    u = r.cross(f)
    return r, f, u

def main():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=AVATAR)
    arm = next(o for o in bpy.data.objects if o.type == "ARMATURE")
    meshes = [o for o in bpy.data.objects if o.type == "MESH"]
    picked = pick_bones(arm)
    missing = [k for k, _ in WANTED if k not in picked]
    print("CONV560 picked:", picked, "missing:", missing)
    key_by_name = {v: k for k, v in picked.items()}
    parents = {}
    for key, bname in picked.items():
        b = arm.data.bones[bname]
        p = b.parent
        while p is not None and p.name not in key_by_name:
            p = p.parent
        parents[key] = key_by_name[p.name] if p else PARENT_HINT.get(key)
    order = [k for k, _ in WANTED]
    rest_world = {key: arm.data.bones[bname].matrix_local.copy() for key, bname in picked.items()}
    arm_inv = arm.matrix_world.inverted()
    fl = rest_world["footL"].translation; tl = rest_world["toeL"].translation
    fr = rest_world["footR"].translation; tr = rest_world["toeR"].translation
    fwd = (tl - fl) + (tr - fr)
    Rr, Fw, Up = basis_from_forward(fwd)
    B = Matrix(((Rr.x, Rr.y, Rr.z), (Fw.x, Fw.y, Fw.z), (Up.x, Up.y, Up.z)))
    zmin = 1e9; zmax = -1e9
    for ob in meshes:
        m2a = arm_inv @ ob.matrix_world
        for v in ob.data.vertices:
            wz = (m2a @ v.co).z
            zmin = min(zmin, wz); zmax = max(zmax, wz)
    scale = 1800.0 / max(zmax - zmin, 0.1)

    def to_game_mat(m, ground=True):
        rot = B @ m.to_3x3() @ B.transposed()
        t = B @ m.translation
        zo = zmin * scale if ground else 0.0
        return rot, Vector((t.x * scale, t.y * scale, t.z * scale - zo))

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
        bones_src = {}
        for key in order:
            if key in picked and src_arm and src_arm.data.bones.get(picked[key]):
                bones_src[key] = src_arm.data.bones[picked[key]]
        fps = bpy.context.scene.render.fps / max(bpy.context.scene.render.fps_base, 0.01)
        step = max(1, int(round(fps / 15.0)))
        frames = []
        probe = {"handR": [], "handL": [], "chest": []}
        f0 = int(fr[0]); f1 = int(fr[1])
        for f in range(f0, f1 + 1, step):
            bpy.context.scene.frame_set(f)
            dg = bpy.context.evaluated_depsgraph_get()
            ev = src_arm.evaluated_get(dg)
            world = {}
            for key, pb_src in list(bones_src.items()):
                pb = ev.pose.bones.get(pb_src.name)
                if pb:
                    world[key] = pb.matrix.copy()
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
            for pk, key in (("handR", "handR"), ("handL", "handL"), ("chest", "chest")):
                if key in world:
                    _, tw = to_game_mat(world[key], ground=True)
                    probe[pk].append([round(tw.x, 1), round(tw.y, 1), round(tw.z, 1)])
                else:
                    probe[pk].append(None)
        if frames and "root" in frames[0]:
            bx, by = frames[0]["root"]["p"][0], frames[0]["root"]["p"][1]
            for fr_e in frames:
                if "root" in fr_e:
                    fr_e["root"]["p"][0] = bx
                    fr_e["root"]["p"][1] = by
        print("CONV560 clip", tag, "frames:", len(frames), "range:", f0, f1, "fps:", fps, "step:", step)
        return {"tag": tag, "frames": frames}, probe

    clips = {}
    probes = {}
    for path, tag in CLIPS:
        try:
            clips[tag], probes[tag] = bake_clip(path, tag)
        except Exception as e:
            print("CONV560 clip fail", tag, e)
            clips[tag] = {"tag": tag, "frames": []}
            probes[tag] = {}
    out = {"picked": picked, "order": order,
           "parents": {k: parents.get(k) for k in order},
           "clips": clips, "probe": probes, "scale": scale}
    with open(OUTJSON, "w", encoding="utf-8") as fh:
        json.dump(out, fh)
    print("CONV560_JSON_OUT", OUTJSON, os.path.getsize(OUTJSON))

main()
