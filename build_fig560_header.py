# build_fig560_header.py - Clip-JSONs (convert560 + gen560_synth) -> feat_560.h
# Aufruf: python -X utf8 build_fig560_header.py <fig560.json> <synth560.json> <feat_560.h>
# Format je Clip: short je Knochen (px,py,pz mm + qx,qy,qz,qw *16000), wie feat_550.
# Echte Rocketbox-Clips (MIT): grab = m_documents_take F16..46 (Greifen/Heben),
# door = m_try_door_inwards F4..34 (Tuer aufdruecken). Synthese: punch/swing/
# thrust/throw/aim aus gen560_synth.py (Rocketbox hat keine Kampf-Clips).
import json, sys

REAL, SYNTH, OUT = sys.argv[1], sys.argv[2], sys.argv[3]
real = json.load(open(REAL, encoding='utf-8'))
synth = json.load(open(SYNTH, encoding='utf-8'))
ORDER = synth["order"]

def clamp(v, lo, hi):
    return lo if v < lo else (hi if v > hi else v)

def pack(frames):
    vals = []
    for fr in frames:
        for b in ORDER:
            e = fr[b]
            vals += [clamp(int(round(e["p"][0])), -32000, 32000),
                     clamp(int(round(e["p"][1])), -32000, 32000),
                     clamp(int(round(e["p"][2])), -32000, 32000)]
            vals += [clamp(int(round(c * 16000)), -32000, 32000) for c in e["q"]]
    return vals

def emit(name, frames):
    vals = pack(frames)
    lines = ["static const short %s[] = {" % name]
    for i in range(0, len(vals), 21):
        lines.append(",".join(str(v) for v in vals[i:i+21]) + ",")
    lines.append("}; // %d Frames x 21 Knochen x 7" % len(frames))
    return lines, len(frames)

grab = real["clips"]["grab"]["frames"][16:47]
door = real["clips"]["doorin"]["frames"][4:35]
out = []
out.append("// feat_560.h - generiert von build_fig560_header.py (convert560.py + gen560_synth.py).")
out.append("// Quelle: Microsoft Rocketbox (MIT) m_documents_take/m_try_door_inwards (15 Hz,")
out.append("// 21 Koerperknochen wie feat_550) + synthetische Oberkoerperposen Schlag/Schwung/")
out.append("// Stich/Wurf/Zielen (Achsen per FK-Probe, s. gen560_synth.py). Nur Spieler-Overlay.")
out.append("#ifndef FEAT_560_H")
out.append("#define FEAT_560_H")
counts = {}
for name, frames in (("kFig560Grab", grab), ("kFig560Door", door),
                     ("kFig560Punch", synth["clips"]["punch"]["frames"]),
                     ("kFig560Swing", synth["clips"]["swing"]["frames"]),
                     ("kFig560Thrust", synth["clips"]["thrust"]["frames"]),
                     ("kFig560Throw", synth["clips"]["throw"]["frames"]),
                     ("kFig560Aim", synth["clips"]["aim"]["frames"])):
    ls, n = emit(name, frames)
    out += ls
    counts[name] = n
for name, n in counts.items():
    out.append("#define %s_FRAMES %d" % (name.upper(), n))
out.append("#define FIG560_GRAB_SEC 1.0f")
out.append("#define FIG560_DOOR_SEC 1.1f")
out.append("#define FIG560_AIM_PITCHK 0.8f")
out.append("#endif // FEAT_560_H")
open(OUT, "w", encoding="utf-8", newline="\r\n").write("\n".join(out) + "\n")
print("FEAT560_OUT", OUT, counts)
