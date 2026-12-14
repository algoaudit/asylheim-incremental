# -*- coding: utf-8 -*-
"""Geometrie-Validator fuer die Dorfwelt Hesepe (village.json).

Prueft: Gebaeude gegen Gebaeude, Gebaeude gegen Strassen und
(bei geschlossenen Baukörpern d>=4) gegen Gehwege, Gebaeude gegen
Spawn-/Startpunkte, Item-Pickups gegen massive Gebaeude und
Strassen sowie village.json gegen village_data.h (Synchronitaet).
Exit 0 = 0 FAIL. Die Bushaltestellen stehen im Code (Strassenmoebel);
der Aktenordner-Pickup liegt an der Nordwest-Haltestelle.
"""
import json
import re
import sys
from pathlib import Path

BASE = Path(__file__).resolve().parent.parent
FAIL = 0


def rect(x, y, w, d):
    return (x - w / 2.0, y - d / 2.0, x + w / 2.0, y + d / 2.0)


def overlap(a, b):
    ox = min(a[2], b[2]) - max(a[0], b[0])
    oy = min(a[3], b[3]) - max(a[1], b[1])
    return ox > 0.001 and oy > 0.001


def check(cond, msg):
    global FAIL
    if cond:
        print("PASS " + msg)
    else:
        FAIL += 1
        print("FAIL " + msg)


def main():
    data = json.loads((BASE / "village.json").read_text(encoding="utf-8"))
    geb = data["gebaeude"]
    strassen = {s["id"]: s for s in data["strassen"]}
    roads = [rect(strassen[k]["x"], strassen[k]["y"], strassen[k]["w"],
                  strassen[k]["d"]) for k in ("hauptstrasse", "torweg")
             if k in strassen]
    walks = [rect(strassen[k]["x"], strassen[k]["y"], strassen[k]["w"],
                  strassen[k]["d"]) for k in ("gehweg_nord", "gehweg_sued")
             if k in strassen]
    spawns = {"heim_tuer": (0.0, -8.0), "bulli_parkplatz": (-6.5, -15.5),
              "tor_luecke": (0.0, -14.0), "dorfzentrum": (0.0, -32.0)}
    # Spiegel der InvPickup-Stellen aus main_ps2.cpp (Item, x, y).
    pickups = [("KAFFEE", -11.5, -28.55), ("VERBAND", -19.0, -35.95),
               ("BENZIN", 13.2, -28.2), ("PUTZ", 2.0, -34.9),
               ("WERKZEUGSET", -8.0, -35.85), ("ESSENSKISTE", 11.0, -35.85),
               ("KNOBLAUCH", 29.5, -27.55), ("AKTENORDNER", -34.0, -28.4)]

    rects = {g["id"]: rect(float(g["x"]), float(g["y"]), float(g["w"]),
                          float(g["d"])) for g in geb}
    for i, a in enumerate(geb):
        for b in geb[i + 1:]:
            check(not overlap(rects[a["id"]], rects[b["id"]]),
                  f"no building overlap {a['id']} vs {b['id']}")
    for g in geb:
        r = rects[g["id"]]
        solid = float(g["d"]) >= 4.0
        for ri, road in enumerate(roads):
            check(not overlap(r, road),
                  f"no road overlap {g['id']} strasse[{ri}]")
        if solid:
            for wi, walk in enumerate(walks):
                check(not overlap(r, walk),
                      f"no sidewalk overlap {g['id']} gehweg[{wi}]")
        for name, (sx, sy) in spawns.items():
            inside = r[0] < sx < r[2] and r[1] < sy < r[3]
            check(not inside, f"spawn {name} free of {g['id']}")
    for name, px, py in pickups:
        for g in geb:
            if g["typ"] == "haltestelle":
                continue  # Pickups duerfen im Unterstand liegen
            r = rects[g["id"]]
            inside = r[0] < px < r[2] and r[1] < py < r[3]
            check(not inside, f"pickup {name} free of {g['id']}")
        for ri, road in enumerate(roads):
            inside = road[0] < px < road[2] and road[1] < py < road[3]
            check(not inside, f"pickup {name} off road[{ri}]")

    hdr = (BASE / "village_data.h").read_text(encoding="utf-8")
    rows = re.findall(r'\{"([a-z0-9_]+)",\s*(\d+),', hdr)
    hdr_ids = [r[0] for r in rows]
    json_ids = [g["id"] for g in geb]
    check(hdr_ids == json_ids,
          f"village_data.h ids match village.json ({len(hdr_ids)} vs {len(json_ids)})")
    m = re.search(r"kNumVillageBuildings = (\d+)", hdr)
    check(bool(m) and int(m.group(1)) == len(geb),
          f"kNumVillageBuildings == {len(geb)}")

    print(f"VALIDATE buildings={len(geb)} pickups={len(pickups)} FAIL={FAIL}")
    print("VALIDATE_PASS" if FAIL == 0 else "VALIDATE_FAIL")
    return 0 if FAIL == 0 else 1


if __name__ == "__main__":
    sys.exit(main())
