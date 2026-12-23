# -*- coding: utf-8 -*-
"""586: 3x-Crops (NN) der Schau-Paare. Regionen je Motiv-Index als
(x0,y0,x1,y1)-Anteile vom Bild; nach Sichtung der R-Bilder angepasst.
Aufruf: python -X utf8 mk582crops.py <tagR> <tagK> [outdir]"""
import pathlib, sys
from PIL import Image

QA = pathlib.Path(r"G:\Arnold\VS-Code\Asylheim-PS2\arbeit\lokal-qa")
ARB = pathlib.Path(__file__).parent
NAMES = ["tankstelle", "sparkasse", "thomas_philipps", "bahnhof_hesepe", "strasse_kreuzung", "pak_kern2"]
# Crop-Regionen (Anteile); nach R-Sichtung angepasst
REG = {
    0: (0.05, 0.15, 0.98, 0.98),
    1: (0.05, 0.15, 0.98, 0.98),
    2: (0.05, 0.15, 0.98, 0.98),
    3: (0.05, 0.15, 0.98, 0.98),
    4: (0.05, 0.15, 0.98, 0.98),
    5: (0.05, 0.15, 0.98, 0.98),
}

def main():
    tagR, tagK = sys.argv[1], sys.argv[2]
    out = pathlib.Path(sys.argv[3]) if len(sys.argv) > 3 else ARB / "crops586"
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
    print("CROPS586 OK")

if __name__ == "__main__":
    main()
