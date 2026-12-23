# -*- coding: utf-8 -*-
"""582: 3x-Crops (NN) der Schau-Paare. Regionen je Motiv-Index (0..4) als
(x0,y0,x1,y1)-Anteile vom Bild; nach Sichtung der R-Bilder angepasst.
Aufruf: python -X utf8 mk582crops.py <tagR> <tagK> [outdir]"""
import pathlib, sys
from PIL import Image

QA = pathlib.Path(r"G:\Arnold\VS-Code\Asylheim-PS2\arbeit\lokal-qa")
ARB = pathlib.Path(__file__).parent
NAMES = ["spieler_vorn", "laub_nah", "strasse_kreuzung", "start_hesepe", "gruppe_halle", "hydrant_nah"]
# Crop-Regionen (Anteile), Default Mitte unten
REG = {
    0: (0.05, 0.25, 0.85, 0.98),
    1: (0.05, 0.20, 0.95, 0.98),
    2: (0.05, 0.20, 0.95, 0.98),
    3: (0.05, 0.20, 0.95, 0.98),
    4: (0.05, 0.20, 0.95, 0.98),
    5: (0.30, 0.45, 0.75, 0.92),
}

def main():
    tagR, tagK = sys.argv[1], sys.argv[2]
    out = pathlib.Path(sys.argv[3]) if len(sys.argv) > 3 else ARB / "crops582"
    out.mkdir(parents=True, exist_ok=True)
    for tag, suf in ((tagR, "R"), (tagK, "K")):
        for i, nm in enumerate(NAMES):
            p = QA / tag / "visual" / ("schau%d.png" % i)
            if not p.exists():
                print("FEHLT", p); continue
            im = Image.open(p).convert("RGB")
            W, H = im.size
            x0, y0, x1, y1 = REG[i]
            crop = im.crop((int(W*x0), int(H*y0), int(W*x1), int(H*y1)))
            big = crop.resize((crop.size[0]*3, crop.size[1]*3), Image.NEAREST)
            dst = out / ("%s_%s_3x.png" % (nm, suf))
            big.save(dst)
            print(dst.name, im.size, "->", big.size)
    print("CROPS582 OK")

if __name__ == "__main__":
    main()
