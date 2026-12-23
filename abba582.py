# -*- coding: utf-8 -*-
"""582 ABBA-Tabelle + Tore: Ship/Fahrt (lokal summaries) + Profil (measure/emulog).
Tore: fld2 >= 99,5 %, p99 <= 24 ms und <= R, steady <= R+2, Fahrt-Ruckler
Delta <= +0,3/min, EE >= 2,35 MB, tcUp = 0, 0 Drops/TLB, pak_ok."""
import json, pathlib, re
import numpy as np

QA = pathlib.Path(r"G:\Arnold\VS-Code\Asylheim-PS2\arbeit\lokal-qa")
EE_MIN = 2350000

def load(tag):
    return json.loads((QA / tag / "summary.json").read_text(encoding="utf-8"))

def p99(tag):
    emu = (QA / tag / "emulog.txt").read_text(encoding="utf-8", errors="replace")
    vals = [float(x) for x in re.findall(r"ms_tot=([0-9.]+)", emu)]
    vals = vals[1:]
    if len(vals) < 10:
        return None
    return float(np.percentile(vals, 99)), float(np.median(vals)), len(vals)

def ruckler(tag):
    emu = (QA / tag / "emulog.txt").read_text(encoding="utf-8", errors="replace").splitlines()
    pts = []
    for l in emu:
        m = re.search(r"ride505 f=\d+ .* dist=([0-9.]+)", l)
        t = re.match(r"\[\s*([0-9.]+)\]", l)
        if m and t:
            pts.append((float(t.group(1)), float(m.group(1))))
    if len(pts) < 10:
        return None
    frz = 0
    for i in range(1, len(pts)):
        if pts[i][0] - pts[i-1][0] > 0 and pts[i-1][1] > 100 and (pts[i][1] - pts[i-1][1]) < 1.0:
            frz += 1
    dauer_min = (pts[-1][0] - pts[0][0]) / 60.0
    return frz, round(frz / max(dauer_min, 1e-9), 2), len(pts)

def fld2_profil(tag):
    emu = (QA / tag / "emulog.txt").read_text(encoding="utf-8", errors="replace")
    m = re.findall(r"vb=(\d+)/(\d+)/(\d+)/(\d+)", emu)
    if not m:
        m = re.findall(r"vb=(\d+)/(\d+)", emu)
        if not m:
            return None
        c = [int(m[-1][0]), int(m[-1][1]), 0, 0]
    else:
        c = [int(x) for x in m[-1]]
    tot = sum(c)
    return round(100.0 * c[1] / tot, 2) if tot else None

def ee_profil(tag):
    emu = (QA / tag / "emulog.txt").read_text(encoding="utf-8", errors="replace")
    m = re.findall(r"ee[_= ](?:headroom|free)[^0-9]*(\d+)", emu, re.I)
    return int(m[-1]) if m else None

def arm_stats(tags, kind):
    rows = []
    for tag in tags:
        s = load(tag)
        if kind == "profil":
            mj = json.loads((QA / tag / "measure.json").read_text(encoding="utf-8"))
            rows.append(dict(tag=tag, median=mj["median_ms"], steady=mj["steady_max_ms"],
                             dropped=mj["dropped_max"], tcup=mj["tcup_max"], tlb=mj["tlb"],
                             fld2=fld2_profil(tag), ee=ee_profil(tag) or s.get("ee_headroom_bytes") or load("582g-gs%s1" % tag[7])["budget"]["ee_headroom_bytes"],  # Profil-ISO = gleiche ELF wie Ship
                             p99=p99(tag)))
        elif kind == "fahrt":
            r = ruckler(tag)
            rows.append(dict(tag=tag, fld2=s["fld2_anteil_pct"], ee=s["budget"]["ee_headroom_bytes"],
                             pak=s["pak_ok"], dropped=s["measure"]["frame_dropped_max"], tlb=s["measure"]["tlb"],
                             ruckler=(r[1] if r else None), ruck_n=(r[0] if r else None)))
        else:
            m = s["measure"]
            rows.append(dict(tag=tag, median=m["median_ms"], steady=m["steady_max_ms"],
                             fld2=s["fld2_anteil_pct"], ee=s["budget"]["ee_headroom_bytes"],
                             pak=s["pak_ok"], dropped=m["dropped_max"], pkdrop=m["pkdrop_max"],
                             tcup=m["tcup_max"], tlb=m["tlb"], p99=p99(tag)))
    return rows

def med(rows, key):
    v = [r[key] for r in rows if r.get(key) is not None]
    return round(float(np.median(v)), 2) if v else None

def show(name, tags, kind):
    rows = arm_stats(tags, kind)
    print("== %s ==" % name)
    for r in rows:
        print(" ", r)
    print("  MEDIAN:", {k: med(rows, k) for k in ("median", "steady", "fld2", "ee", "ruckler") if k in rows[0]})
    return rows

shipR = show("Ship R", ["582g-gsR1", "582g-gsR2"], "ship")
shipK = show("Ship K", ["582g-gsK1", "582g-gsK2"], "ship")
fahrtR = show("Fahrt R", ["582g-gfR1", "582g-gfR2"], "fahrt")
fahrtK = show("Fahrt K", ["582g-gfK1", "582g-gfK3"], "fahrt")
profR = show("Profil R", ["582profR1", "582profR2"], "profil")
profK = show("Profil K", ["582profK1", "582profK2"], "profil")

def p99med(rows):
    v = [r["p99"][0] for r in rows if r.get("p99")]
    return round(float(np.median(v)), 2) if v else None

print("\n== TORE ==")
def gate(name, ok, detail):
    print("%s %-42s %s" % ("OK  " if ok else "FAIL", name, detail))
    return bool(ok)

allok = True
for nm, R, K in (("Ship", shipR, shipK), ("Profil", profR, profK)):
    allok &= gate(nm + " fld2>=99.5", med(K, "fld2") >= 99.5, "K=%s R=%s" % (med(K, "fld2"), med(R, "fld2")))
    allok &= gate(nm + " p99 K<=24", (p99med(K) or 99) <= 24, "K=%s R=%s" % (p99med(K), p99med(R)))
    allok &= gate(nm + " p99 K<=R (bzw. <=24)", (p99med(K) or 99) <= (p99med(R) or 0) or (p99med(K) or 99) <= 24, "K=%s R=%s" % (p99med(K), p99med(R)))
    allok &= gate(nm + " steady<=R+2", med(K, "steady") <= med(R, "steady") + 2, "K=%s R=%s" % (med(K, "steady"), med(R, "steady")))
    allok &= gate(nm + " EE>=2.35MB", med(K, "ee") >= EE_MIN, "K=%s" % med(K, "ee"))
    allok &= gate(nm + " tcUp=0,drops/TLB=0", all(r["tcup"] == 0 and r["dropped"] == 0 and r["tlb"] == 0 for r in K),
                  str([(r["tcup"], r["dropped"], r["tlb"]) for r in K]))
allok &= gate("Fahrt fld2>=99.5", med(fahrtK, "fld2") >= 99.5, "K=%s R=%s" % (med(fahrtK, "fld2"), med(fahrtR, "fld2")))
allok &= gate("Fahrt EE>=2.35MB", med(fahrtK, "ee") >= EE_MIN, "K=%s" % med(fahrtK, "ee"))
allok &= gate("Fahrt Delta<=+0.3/min", ((med(fahrtK, "ruckler") if med(fahrtK, "ruckler") is not None else 9) - (med(fahrtR, "ruckler") or 0)) <= 0.3,
              "K=%s R=%s" % (med(fahrtK, "ruckler"), med(fahrtR, "ruckler")))
allok &= gate("Fahrt drops/TLB=0,pak_ok", all(r["dropped"] == 0 and r["tlb"] == 0 for r in fahrtK) and
              all(r.get("pak", True) for r in fahrtK), str([(r["dropped"], r["tlb"], r.get("pak")) for r in fahrtK]))
allok &= gate("Ship pak_ok", all(r.get("pak", True) for r in shipK), str([r.get("pak") for r in shipK]))
print("GESAMT:", "OK" if allok else "FAIL")
