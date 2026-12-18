# gen560_synth.py - prozedurale Aktionsposen fuer FIG560 (spielerseitig)
# Aufruf: python -X utf8 gen560_synth.py <feat_550.h> <out.json>
# Backbone: Idle-Frame 0 aus feat_550.h (Rocketbox Male_Adult_01, MIT).
# Die Rocketbox-Bibliothek enthaelt keine Schlag-/Wurf-/Ziel-Clips (326
# Static-Clips gesichtet, s. BERICHT_560); Schlag/Schwung/Stich/Wurf/Zielen
# werden daher als Knochen-Offsets auf demselben 21-Knochen-Rig synthetisiert.
# Achsen host-seitig per FK-Suche bestimmt (Handziele), je Pose unten gedruckt:
#   ArmR/ForeR: lokale Z-Achse (Postmultiplikation), negativ = vorwaerts beugen.
#   ArmL/ForeL/Chest: Achse wird per Suche gegen Handziele gewaehlt (Ausgabe).
# Ausgabe: JSON {clips:{punch|swing|thrust|throw|aim:{frames:[{bone:{p,q}}]}}, axes:{...}}
import re, math, json, sys

SRC, OUT = sys.argv[1], sys.argv[2]
H = open(SRC, encoding='utf-8').read()

def get_shorts(name):
    m = re.search(r'static const short ' + name + r'\[\] = \{(.*?)\};', H, re.S)
    return [int(x) for x in re.findall(r'-?\d+', m.group(1))]

PARENT = [-1, 0, 1, 2, 3, 3, 5, 6, 7, 3, 9, 10, 11, 1, 13, 14, 15, 1, 17, 18, 19]
NAMES = ["root", "spine", "chest", "neck", "head", "clavL", "armL", "foreL", "handL",
         "clavR", "armR", "foreR", "handR", "thighL", "calfL", "footL", "toeL",
         "thighR", "calfR", "footR", "toeR"]
IDLE = get_shorts('kFig550Idle')

def base_locals(f=0):
    out = []
    for b in range(21):
        o = (f * 21 + b) * 7
        p = [float(v) for v in IDLE[o:o+3]]
        q = [v / 16000.0 for v in IDLE[o+3:o+7]]
        out.append((p, q))
    return out

def qnorm(q):
    n = math.sqrt(sum(v * v for v in q))
    return [v / n for v in q] if n > 1e-9 else q

def qmul(a, b):
    ax, ay, az, aw = a; bx, by, bz, bw = b
    return [aw*bx + ax*bw + ay*bz - az*by,
            aw*by - ax*bz + ay*bw + az*bx,
            aw*bz + ax*by - ay*bx + az*bw,
            aw*bw - ax*bx - ay*by - az*bz]

def axis_quat(axis, ang):
    s = math.sin(ang / 2.0)
    return [axis[0]*s, axis[1]*s, axis[2]*s, math.cos(ang / 2.0)]

def quat_mat(q):
    x, y, z, w = qnorm(q)
    return [[1-2*(y*y+z*z), 2*(x*y-z*w), 2*(x*z+y*w)],
            [2*(x*y+z*w), 1-2*(x*x+z*z), 2*(y*z-x*w)],
            [2*(x*z-y*w), 2*(y*z+x*w), 1-2*(x*x+y*y)]]

def fk(locals_):
    W = [None] * 21
    for b in range(21):
        p, q = locals_[b]
        R = quat_mat(q)
        par = PARENT[b]
        if par >= 0:
            Rp, tp = W[par]
            Rw = [[sum(Rp[r][k] * R[k][c] for k in range(3)) for c in range(3)] for r in range(3)]
            tw = [tp[r] + sum(Rp[r][k] * p[k] for k in range(3)) for r in range(3)]
        else:
            Rw, tw = R, p[:]
        W[b] = (Rw, tw)
    return W

def clone(loc):
    return [(p[:], q[:]) for p, q in loc]

def rot(loc, bone, axis, deg, premul=False):
    p, q = loc[bone]
    qa = axis_quat(axis, math.radians(deg))
    nq = qmul(qa, q) if premul else qmul(q, qa)
    loc[bone] = (p, qnorm(nq))

BASE = base_locals(0)

def search_axis(bone, hand_bone, target, premul_options=(False,)):
    best = None
    for ai, axis in enumerate([(1, 0, 0), (0, 1, 0), (0, 0, 1)]):
        for premul in premul_options:
            for deg in range(-175, 176, 5):
                loc = clone(BASE)
                rot(loc, bone, axis, deg, premul)
                W = fk(loc)
                d = math.dist(W[hand_bone][1], target)
                if best is None or d < best[0]:
                    best = (d, ai, premul, deg)
    return best

# Linke Seite + Brustdrehung per Suche bestimmen (Ziel: Hand vor Brust bzw. Twist)
sArmL = search_axis(6, 8, (-200, 480, 1350))
sForeL = search_axis(7, 8, (-230, 260, 1150))
sChest = search_axis(2, 12, (180, 70, 880))
print("ArmL best (dist,axis,premul,deg):", sArmL)
print("ForeL best:", sForeL)
print("ChestYaw best (handR-Ziel):", sChest)

def ax(best):
    return [(1, 0, 0), (0, 1, 0), (0, 0, 1)][best[1]], best[2], best[3]

AX_ARM_L, PM_ARM_L, _ = ax(sArmL)
AX_FORE_L, PM_FORE_L, _ = ax(sForeL)
AX_CHEST, PM_CHEST, _ = ax(sChest)
# Vorzeichen der Links-Achsen: Suche liefert Betrag; Beuge-Sinn global positiv
# annehmen und per FK unten pruefen (Hand muss vorwaerts wandern).
SIGN_ARM_L = 1 if sArmL[3] >= 0 else -1
SIGN_FORE_L = 1 if sForeL[3] >= 0 else -1
SIGN_CHEST = 1 if sChest[3] >= 0 else -1
print("Achsen: ArmL", AX_ARM_L, "premul", PM_ARM_L, "sign", SIGN_ARM_L,
      "| ForeL", AX_FORE_L, PM_FORE_L, SIGN_FORE_L,
      "| Chest", AX_CHEST, PM_CHEST, SIGN_CHEST)

ZA = (0, 0, 1)  # rechte Seite: lokale Z-Achse, Postmultiplikation, negativ = vor

def pose(armR, foreR, armL=0, foreL=0, chest=0):
    loc = clone(BASE)
    if armR: rot(loc, 10, ZA, armR, False)
    if foreR: rot(loc, 11, ZA, foreR, False)
    if armL: rot(loc, 6, AX_ARM_L, SIGN_ARM_L * armL, PM_ARM_L)
    if foreL: rot(loc, 7, AX_FORE_L, SIGN_FORE_L * foreL, PM_FORE_L)
    if chest: rot(loc, 2, AX_CHEST, SIGN_CHEST * chest * 0.35, PM_CHEST)
    return loc

def frames_of(poses, tag):
    fr = []
    for i, loc in enumerate(poses):
        W = fk(loc)
        h = W[12][1]; e = W[11][1]; hl = W[8][1]
        print(f"{tag} f{i} handR={[round(v) for v in h]} elbowR={[round(v) for v in e]} handL={[round(v) for v in hl]}")
        ent = {}
        for b in range(21):
            p, q = loc[b]
            q = qnorm(q)
            if q[3] < 0: q = [-v for v in q]
            ent[NAMES[b]] = {"p": [round(v, 2) for v in p], "q": [round(v, 5) for v in q]}
        fr.append(ent)
    return fr

GUARD_L = (35, 55)   # ArmL/ForeL Guard-Betrag (Grad, Sinn per Suche)
clips = {}
clips["punch"] = frames_of([
    pose(-35, -50, *GUARD_L),
    pose(-22, -72, *GUARD_L, chest=-38),
    pose(-84, 20, *GUARD_L, chest=34),
    pose(-86, 24, *GUARD_L, chest=38),
    pose(-55, -30, *GUARD_L, chest=10),
    pose(-35, -50, *GUARD_L),
    pose(-35, -50, *GUARD_L),
    pose(-35, -50, *GUARD_L),
], "punch")
clips["swing"] = frames_of([
    pose(-30, -35, *GUARD_L),
    pose(105, -25, *GUARD_L, chest=-42),
    pose(10, -10, *GUARD_L, chest=0),
    pose(-62, 15, *GUARD_L, chest=40),
    pose(-45, -20, *GUARD_L, chest=18),
    pose(-10, -30, *GUARD_L),
    pose(-30, -35, *GUARD_L),
    pose(-30, -35, *GUARD_L),
], "swing")
clips["thrust"] = frames_of([
    pose(-30, -55, *GUARD_L),
    pose(-45, -70, *GUARD_L, chest=-18),
    pose(-70, 20, *GUARD_L, chest=8),
    pose(-72, 24, *GUARD_L, chest=10),
    pose(-50, -40, *GUARD_L),
    pose(-32, -52, *GUARD_L),
    pose(-32, -52, *GUARD_L),
    pose(-32, -52, *GUARD_L),
], "thrust")
clips["throw"] = frames_of([
    pose(-55, -35, *GUARD_L, chest=-10),
    pose(30, -60, *GUARD_L, chest=-30),
    pose(125, -55, *GUARD_L, chest=-44),
    pose(-70, 15, *GUARD_L, chest=36),
    pose(-38, -25, *GUARD_L, chest=16),
    pose(-25, -45, *GUARD_L),
    pose(-40, -50, *GUARD_L),
    pose(-40, -50, *GUARD_L),
], "throw")
aim_pose = pose(-86, 24, 62, 30, chest=14)
clips["aim"] = frames_of([aim_pose, aim_pose], "aim")

out = {"order": NAMES, "clips": {k: {"tag": k, "frames": v} for k, v in clips.items()},
       "axes": {"armL": list(AX_ARM_L), "armLpremul": PM_ARM_L, "signArmL": SIGN_ARM_L,
                "foreL": list(AX_FORE_L), "foreLpremul": PM_FORE_L, "signForeL": SIGN_FORE_L,
                "chest": list(AX_CHEST), "chestpremul": PM_CHEST, "signChest": SIGN_CHEST}}
with open(OUT, "w", encoding="utf-8") as fh:
    json.dump(out, fh)
print("SYNTH560_OUT", OUT)
