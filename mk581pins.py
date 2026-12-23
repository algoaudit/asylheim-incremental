# -*- coding: utf-8 -*-
"""581 Pins: 4 Innenraummotive (574b) + pak_kern2 Aussen-Kontrolle (579)."""
import json, pathlib

BASE = pathlib.Path(r"C:\Users\arnje\AppData\Local\Temp\asylheim-patches")

def load(p):
    d = json.loads(pathlib.Path(p).read_text(encoding="utf-8"))
    return {m["name"]: m for m in d["motive"]}

p574 = load(BASE / "574b-figuren-hd/pins574b.json")
pbeam = load(BASE / "574b-figuren-hd/pins574beam.json")
p579 = load(BASE / "579-boden-strassen-hd/pins579.json")

def take(src, name, unterschrift):
    m = dict(src[name])
    m["unterschrift"] = unterschrift
    m["warten_bilder"] = 300
    return m

paar = [
    take(p574, "bewohnerin_nah", "581 Innen: Bewohnerin an Beratungstheke (Moebel)"),
    take(p574, "polizist_nah", "581 Innen: Polizist im Polizeibuero (Moebel)"),
    take(pbeam, "beamter_vorn", "581 Innen: Beamter/Beratung (Moebel)"),
    take(p574, "gruppe_halle", "581 Innen: Halle Wartebereich/Betten (Moebel)"),
    take(p579, "pak_kern2", "581 Aussen-Kontrolle PAK kern2 (unveraendert erwartet)"),
]
out = BASE / "581-innenraeume-hd/pins581.json"
out.write_text(json.dumps(
    {"titel": "581 Pflichtmotive 4 Innen + pak_kern2 (Standard R/K)", "motive": paar},
    ensure_ascii=False, indent=1), encoding="utf-8")
print("paar:", [m["name"] for m in paar])
