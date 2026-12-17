"""539a (W2.0b): PAL8-Erzeugung fuer das Wandbild (TEX_WAND, 1024x256).

Quelle ist die 32-Bit-Quelle kWandbildPx aus wandbild_embedded.h
(tools/gen_wandbild.py, nicht im Repo - liegt im Build-Seed).
Aufruf:  python gen_wandbild_pal8.py [pfad_wandbild_embedded.h] [ausgabe.h]
Default: wandbild_embedded.h neben diesem Skript bzw. im aktuellen
Ordner suchen; Ausgabe wandbild_pal8_embedded.h neben diesem Skript.

Verfahren (bewusst KEIN freies Median-Cut mit beliebiger Reihenfolge):
Die GS filtert palettierte Texturen im Index-Raum (Bericht 502, b8:
57-70 % Pixel >2 daneben, Font zerstoert). Freie Palettenreihenfolge
macht bilineares Filtern damit wertlos (Simulation 539a: gefiltert
PSNR 13-34 dB, Max-Fehler bis 182). Das Wandbild ist zweifarbig
(Beige-Grund mit Korn, dunkelblaue Schrift, 2029 Einzelfarben,
alle nahe an einer Linie im RGB-Raum). Deshalb:

- Hauptachse = 1. Hauptkomponente (PCA) aller 262144 Texel.
- Palette = 256 gleichmaessige Schritte exakt auf dieser Linie
  (affine Rampe: pal[k] = A + k*(B-A)/255, gerundet).
  Index-Bilinear einer affinen Palette ist (bis Rundung <=1 Stufe)
  identisch zur Farb-Bilinear der 32-Bit-Quelle: kein Index-Bluten
  an Textkanten moeglich, Fehler je Texel nur der Abstand zur
  Hauptachse (Simulation: gefiltert PSNR 44-46 dB, max 10).
- Texel -> naechster Rampenpunkt (euklidisch).

Ausgabe: kWandbildPal[768] (RGB-Tripel), kWandbildIdx[262144].
Metriken (Quantisierung und gefiltert) druckt das Skript.
"""
import re
import sys
import pathlib

import numpy as np

HERE = pathlib.Path(__file__).resolve().parent
W, HH = 1024, 256


def lade_rgb(pfad):
    txt = pathlib.Path(pfad).read_text(errors="replace")
    vals = re.findall(r"0x([0-9a-fA-F]+)u", txt)
    arr = np.array([int(v, 16) for v in vals], dtype=np.uint32)
    if len(arr) != W * HH:
        raise SystemExit("539a: %s enthaelt %d Worte, erwartet %d"
                         % (pfad, len(arr), W * HH))
    rgb = np.stack([arr & 0xFF, (arr >> 8) & 0xFF, (arr >> 16) & 0xFF],
                   axis=1).astype(np.float64)
    return rgb


def main():
    src = sys.argv[1] if len(sys.argv) > 1 else None
    if not src:
        for kand in (HERE / "wandbild_embedded.h",
                     pathlib.Path.cwd() / "wandbild_embedded.h"):
            if kand.is_file():
                src = str(kand)
                break
    if not src or not pathlib.Path(src).is_file():
        raise SystemExit("539a: wandbild_embedded.h nicht gefunden "
                         "(Pfad als Argument geben)")
    out = pathlib.Path(sys.argv[2]) if len(sys.argv) > 2 else HERE / "wandbild_pal8_embedded.h"

    pix = lade_rgb(src)
    mean = pix.mean(axis=0)
    x = pix - mean
    cov = x.T @ x / len(x)
    _w, v = np.linalg.eigh(cov)
    axis = v[:, -1]
    t = x @ axis
    ts = t.min() + (t.max() - t.min()) * np.arange(256) / 255.0
    pal = np.clip(np.round(mean + np.outer(ts, axis)), 0, 255).astype(np.int32)

    idx = np.empty(len(pix), dtype=np.int32)
    for s in range(0, len(pix), 32768):
        d = ((pix[s:s + 32768, None, :] - pal[None, :, :]) ** 2).sum(axis=2)
        idx[s:s + 32768] = np.argmin(d, axis=1)

    # Metriken: Quantisierung + gefiltert (Mitte X/Y und 4er-Mitte,
    # GS-Index-Bilinear gegen Farb-Bilinear des Originals).
    img = pix.reshape(HH, W, 3)
    quant = pal[idx].reshape(HH, W, 3).astype(np.float64)
    idxi = idx.reshape(HH, W)

    def met(ref, got):
        err = np.abs(ref - got)
        mse = ((ref - got) ** 2).mean()
        return (err.mean(), err.max(), (err.max(axis=-1) > 2).mean() * 100,
                (err.max(axis=-1) > 10).mean() * 100,
                10 * np.log10(255 * 255 / mse) if mse else 99.0)

    for name, ref, got in (
            ("quant", img, quant),
            ("midX gefiltert", (img[:, :-1] + img[:, 1:]) / 2,
             pal[np.round((idxi[:, :-1] + idxi[:, 1:]) / 2).astype(int)]),
            ("midY gefiltert", (img[:-1] + img[1:]) / 2,
             pal[np.round((idxi[:-1] + idxi[1:]) / 2).astype(int)])):
        m = met(ref, np.asarray(got, dtype=np.float64))
        print("539a %s: meanAbs=%.3f max=%.0f >2=%.2f%% >10=%.3f%% PSNR=%.2f"
              % (name, *m))

    with out.open("w", newline="\n") as f:
        f.write("// Erzeugt von gen_wandbild_pal8.py (539a, W2.0b) - nicht von Hand aendern.\n")
        f.write("// Wandbild TEX_WAND als GS_PSM_8: affine PCA-Rampe 256xRGB + 1024x256 Indizes.\n")
        f.write("// Affine Palette: GS-Index-Bilinear == Farb-Bilinear (s. Generator-Kommentar).\n")
        f.write("static const unsigned char kWandbildPal[256 * 3] = {\n")
        for i in range(256):
            f.write("%d,%d,%d,%s" % (pal[i, 0], pal[i, 1], pal[i, 2],
                                     "\n" if i == 255 else " "))
        f.write("};\n")
        f.write("static const unsigned char kWandbildIdx[%d] = {\n" % (W * HH))
        for r in range(HH):
            zeile = idx[r * W:(r + 1) * W]
            for s in range(0, W, 32):
                f.write(",".join(str(int(v)) for v in zeile[s:s + 32]) + ",\n")
        f.write("};\n")
    print("539a geschrieben:", out, out.stat().st_size, "Bytes")


if __name__ == "__main__":
    main()
