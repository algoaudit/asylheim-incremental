"""573 LAB-Behoerdenschild: Master 2048x512, Normal 512x128 PAL8, Header p573_signs.h.
Aufruf: python -X utf8 gen_lab573.py [--preview-only]
Quellen: assets_quellen\\573 (DIN 1451 Wiegel OFL, Wappen Niedersachsen PD)."""
import pathlib, sys
from PIL import Image, ImageDraw, ImageFont

QT = pathlib.Path(r"G:\Arnold\VS-Code\Asylheim-PS2\assets_quellen\573")
WT = pathlib.Path(r"G:\Arnold\VS-Code\Asylheim-PS2\worktrees\573-lab-schild")
ARBEIT = pathlib.Path(__file__).resolve().parent.parent / "arbeit"
FONT = QT / "din1451_wiegel" / "uDIN1451Mittelschrift.ttf"
WAPPEN = QT / "wappen_niedersachsen" / "Coat_of_arms_of_Lower_Saxony_1024.png"

W, H = 2048, 512
BG = (248, 246, 240)
INK = (22, 22, 22)
L1 = "Landesaufnahmebehörde Niedersachsen"
L2 = "Standort Bramsche · Hesepe"


def fit_font(text, target_w, start=120):
    size = start
    while size > 20:
        f = ImageFont.truetype(str(FONT), size)
        if f.getlength(text) <= target_w:
            return f, size
        size -= 2
    return f, size


def build_master():
    img = Image.new("RGB", (W, H), BG)
    d = ImageDraw.Draw(img)
    # Aussenlinie (schlichte Behoerden-Linie)
    d.rectangle([16, 16, W - 17, H - 17], outline=INK, width=7)
    # Wappen links (Alpha, Originalfarben unveraendert)
    wappen = Image.open(WAPPEN).convert("RGBA")
    bbox = wappen.getchannel("A").getbbox()
    wappen = wappen.crop(bbox)
    wh = 352
    ww = round(wappen.width * wh / wappen.height)
    wappen = wappen.resize((ww, wh), Image.LANCZOS)
    wx, wy = 64, (H - wh) // 2
    img.paste(wappen, (wx, wy), wappen)
    # Vertikale Linie Wappen | Text
    d.line([(432, 96), (432, H - 96)], fill=INK, width=6)
    # Textspalte
    tx0, tx1 = 492, W - 56
    tw = tx1 - tx0
    f1, s1 = fit_font(L1, tw)
    f2, s2 = fit_font(L2, tw, start=64)
    print(f"L1 {s1}px len={f1.getlength(L1):.0f}  L2 {s2}px len={f2.getlength(L2):.0f}  Ziel={tw}")
    d.text((tx0, 136), L1, font=f1, fill=INK)
    d.line([(tx0, 258), (tx1, 258)], fill=INK, width=5)
    d.text((tx0, 300), L2, font=f2, fill=INK)
    return img


def build_normal(master):
    small = master.resize((512, 128), Image.LANCZOS)
    q = small.quantize(colors=256, method=Image.MEDIANCUT)
    pal = q.getpalette()[:256 * 3]
    colors = [tuple(pal[i * 3:i * 3 + 3]) for i in range(256)]
    raw = q.tobytes()
    used = sorted(set(raw))
    print(f"genutzte Palettenindizes: {len(used)}")
    # Luminanz-sortieren (Bilinear der PAL8-Textur laeuft im Indexraum)
    def lum(c):
        return 0.299 * c[0] + 0.587 * c[1] + 0.114 * c[2]
    order = sorted(range(256), key=lambda i: -lum(colors[i]))
    remap = [0] * 256
    newpal = []
    for ni, oi in enumerate(order):
        remap[oi] = ni
        newpal.append(colors[oi])
    idx = bytes(remap[v] for v in raw)
    return newpal, idx, small


def write_header(pal, idx):
    lines = []
    lines.append("// p573_signs.h - 573 LAB-Behoerdenschild (TEX_LAB573, 512x128 PAL8)")
    lines.append("// Generator gen_lab573.py (Master 2048x512: DIN 1451 Mittelschrift")
    lines.append("// Wiegel OFL + Landeswappen Niedersachsen Public Domain, s. Bericht 573).")
    lines.append("// Palette luminanz-sortiert (Index 0 = hellste Farbe).")
    lines.append("")
    lines.append("#ifndef P573_SIGNS_H")
    lines.append("#define P573_SIGNS_H")
    lines.append("")
    lines.append("static const unsigned char kLab573Pal[256][3] __attribute__((unused)) = {")
    for r in range(0, 256, 8):
        row = ", ".join("{%d,%d,%d}" % pal[i] for i in range(r, r + 8))
        lines.append("    " + row + ("," if r < 248 else ""))
    lines.append("};")
    lines.append("")
    lines.append("static const unsigned char kLab573Idx[65536] __attribute__((unused)) = {")
    for r in range(0, len(idx), 64):
        row = ", ".join(str(b) for b in idx[r:r + 64])
        lines.append("    " + row + ("," if r + 64 < len(idx) else ""))
    lines.append("};")
    lines.append("")
    lines.append("#endif // P573_SIGNS_H")
    out = WT / "p573_signs.h"
    out.write_bytes(("\r\n".join(lines) + "\r\n").encode("utf-8"))
    print("Header:", out, out.stat().st_size)


def main():
    ARBEIT.mkdir(parents=True, exist_ok=True)
    master = build_master()
    master_path = ARBEIT / "lab573_master_2048x512.png"
    master.save(master_path)
    print("Master:", master_path, master.size)
    preview = master.resize((1024, 256), Image.LANCZOS)
    preview.save(ARBEIT / "lab573_vorschau_1024.png")
    pal, idx, small = build_normal(master)
    small.save(ARBEIT / "lab573_normal_512x128.png")
    # Sichtpruefung Normal: auf palettierter Fassung + 3x.
    nimg = Image.frombytes("P", (512, 128), bytes(idx))
    nimg.putpalette([v for c in pal for v in c])
    nimg.convert("RGB").resize((1536, 384), Image.NEAREST).save(ARBEIT / "lab573_normal_3x.png")
    if "--preview-only" in sys.argv:
        print("Nur Vorschau.")
        return 0
    write_header(pal, idx)
    return 0


if __name__ == "__main__":
    sys.exit(main())
