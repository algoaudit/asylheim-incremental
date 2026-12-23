# -*- coding: utf-8 -*-
"""584: Werkzeuge aus 582/579-Vorlagen ableiten (Label V79, WORLD572P, Spur 584)."""
import pathlib

ARB = pathlib.Path(r"C:\Users\arnje\AppData\Local\Temp\asylheim-patches\584-hof-architektur-hd")
W582 = pathlib.Path(r"G:\Arnold\VS-Code\Asylheim-PS2\worktrees\582-aussen-props-hd")
T582 = pathlib.Path(r"C:\Users\arnje\AppData\Local\Temp\asylheim-patches\582-aussen-props-hd")

def wr(name, text, lf=True):
    if lf:
        text = text.replace("\r\n", "\n")
    (ARB / name).write_bytes(text.encode("utf-8"))
    print(name, len(text))

def sub(text, pairs, name):
    for a, b in pairs:
        if a not in text:
            print(f"WARN {name}: Anker fehlt: {a[:90]!r}")
        text = text.replace(a, b)
    return text

# --- schau584.sh aus schau582.sh ---
t = (T582 / "schau582.sh").read_text(encoding="utf-8", errors="replace")
t = sub(t, [
    ("T582=/mnt/c/Users/arnje/AppData/Local/Temp/asylheim-patches/582-aussen-props-hd",
     "T584=/mnt/c/Users/arnje/AppData/Local/Temp/asylheim-patches/584-hof-architektur-hd"),
    ("stage-582$$", "stage-584$$"),
    ("pV76scripts.lua", "pV79scripts.lua"), ("pV76credits.txt", "pV79credits.txt"),
    ("disc582", "disc584"),
    ("PCSX2-582-DUMP.ini", "PCSX2-584-DUMP.ini"), ("PCSX2-582-R.ini", "PCSX2-584-R.ini"),
    ("PCSX2-582-K.ini", "PCSX2-584-K.ini"),
    ("$T582/", "$T584/"),
    ("hdliefer582", "hdliefer582"),  # K-Modus ungenutzt, bleibt harmlos
    ("SCHAU582_DONE", "SCHAU584_DONE"),
    ("# 582 Pin-Lauf", "# 584 Pin-Lauf"),
], "schau584.sh")
wr("schau584.sh", t)

# --- iso_build584.sh / ship584.sh ---
for src, dst in (("iso_build582.sh", "iso_build584.sh"), ("ship582.sh", "ship584.sh")):
    t = (W582 / src).read_text(encoding="utf-8", errors="replace")
    t = sub(t, [("stage-582$$", "stage-584$$"), ("disc582", "disc584"),
                ("SHIP582", "SHIP584"), ("566", "566")], dst)
    wr(dst, t)

# --- INIs aus 582 ---
for mode in ("R", "K", "DUMP"):
    t = (T582 / f"PCSX2-582-{mode}.ini").read_text(encoding="utf-8", errors="replace")
    t = t.replace("582", "584")
    wr(f"PCSX2-584-{mode}.ini", t)

# --- mkstage584.py aus mkstage582.py ---
t = (W582 / "mkstage582.py").read_text(encoding="utf-8", errors="replace")
t = sub(t, [
    ('"""582: R/K-Roh-Exporte + Gate-Stages (pin q0, WORLD569) aus den Branches."""',
     '"""584: R/K-Roh-Exporte (Label V79) aus den Branches."""'),
    ("582-aussen-props-hd", "584-hof-architektur-hd"),
    ('PAK569 = pathlib.Path(r"G:\\Arnold\\VS-Code\\Asylheim-PS2\\arbeit\\569\\gen\\WORLD569.PAK")',
     'PAK = pathlib.Path(r"G:\\Arnold\\VS-Code\\Asylheim-PS2\\arbeit\\572p\\gen\\WORLD572P.PAK")'),
    ('release.export_stage(ref, "V76", raw)', 'release.export_stage(ref, "V79", raw)'),
    ('stage("rel/V76", "582-rawR76")', 'stage("rel/V79", "584-rawR79")'),
    ('stage("paket/582-aussen-props-hd", "582-rawK76")', 'stage("paket/584-hof-architektur-hd", "584-rawK79")'),
    ("# Gate-Stages (stage582Rg76/Kg76, ohne Pin) legt gate582.py selbst an.",
     "# Gate-Stages legt gate584.py selbst an (Label V79)."),
    ("MKSTAGE582 FERTIG", "MKSTAGE584 FERTIG"),
    ("LOG = ARB / \"mkstage582.log\"", "LOG = ARB / \"mkstage584.log\""),
], "mkstage584.py")
wr("mkstage584.py", t)

# --- schau584_run.py aus schau582_run.py ---
t = (W582 / "schau582_run.py").read_text(encoding="utf-8", errors="replace")
t = sub(t, [
    ('"""582 Pin-Lauf-Treiber (slot_lauf): Schau-Stage je Arm bauen + Modus R laufen.',
     '"""584 Pin-Lauf-Treiber (slot_lauf): Schau-Stage je Arm bauen + Modus R laufen.'),
    ("R und K sind reine Code-Arme (V76-Export vs 582-Branch-Export), beide mit",
     "R und K sind reine Code-Arme (V79-Export vs 584-Branch-Export), beide mit"),
    ("Basis PAK WORLD569.PAK wie V76/579.", "Basis PAK WORLD572P.PAK wie V79."),
    ("Von schau579_run.py abgeleitet (SRC je Arm, kein TXDIR-Hook noetig).",
     "Von schau582_run.py abgeleitet (pV79, WORLD572P)."),
    ("582-aussen-props-hd", "584-hof-architektur-hd"),
    ('PAK = pathlib.Path(r"G:\\Arnold\\VS-Code\\Asylheim-PS2\\arbeit\\569\\gen\\WORLD569.PAK")',
     'PAK = pathlib.Path(r"G:\\Arnold\\VS-Code\\Asylheim-PS2\\arbeit\\572p\\gen\\WORLD572P.PAK")'),
    ('SH = ARB / "schau582.sh"', 'SH = ARB / "schau584.sh"'),
    ('"582-rawR76" if arm == "R" else "582-rawK76"', '"584-rawR79" if arm == "R" else "584-rawK79"'),
    ('stage = ARB / ("stage582-paar" + arm)', 'stage = ARB / ("stage584-paar" + arm)'),
    ("pins582.json", "pins584.json"),
    ('(stage / "pV76_main.cpp")', '(stage / "pV79_main.cpp")'),
    ('(stage / "pV76.mk")', '(stage / "pV79.mk")'),
    ('make_schau521.schau_mk(mk_src, "pV76")', 'make_schau521.schau_mk(mk_src, "pV79")'),
    ('"--spur", "582"', '"--spur", "584"'),
], "schau584_run.py")
wr("schau584_run.py", t)

# --- gate584.py aus gate582.py ---
t = (W582 / "gate582.py").read_text(encoding="utf-8", errors="replace")
t = sub(t, [
    ('"""582 ABBA-Gates gegen V76: Ship RKKR + Fahrt RKKR (lokal_lauf) und',
     '"""584 ABBA-Gates gegen V79: Ship RKKR + Fahrt RKKR (lokal_lauf) und'),
    ("Profil EE300 RKKR (slot_lauf, ISOs aus Roh-Stages). Beide Arme WORLD569.PAK",
     "Profil EE300 RKKR (slot_lauf, ISOs aus Roh-Stages). Beide Arme WORLD572P.PAK"),
    ("(582 aendert keine PAK). Tags 582g-* / 582prof*.",
     "(584 aendert keine PAK). Tags 584g-* / 584prof*."),
    ('Aufruf: python -X utf8 gate582.py [shipfahrt|profil|alle]"""',
     'Aufruf: python -X utf8 gate584.py [shipfahrt|profil|alle]"""'),
    ("582-aussen-props-hd", "584-hof-architektur-hd"),
    ('PAK569 = pathlib.Path(r"G:\\Arnold\\VS-Code\\Asylheim-PS2\\arbeit\\569\\gen\\WORLD569.PAK")',
     'PAK = pathlib.Path(r"G:\\Arnold\\VS-Code\\Asylheim-PS2\\arbeit\\572p\\gen\\WORLD572P.PAK")'),
    ("PAK569", "PAK"),
    ('"--spur", "582"', '"--spur", "584"'),
    ('if not (dst / "pV76.mk").exists():', 'if not (dst / "pV79.mk").exists():'),
    ('release.export_stage(ref, "V76", raw)', 'release.export_stage(ref, "V79", raw)'),
    ('STAGE["R"] = stage("rel/V76", "stage582Rg76", "582-rawRg76")',
     'STAGE["R"] = stage("rel/V79", "stage584Rg79", "584-rawRg79")'),
    ('STAGE["K"] = stage("paket/582-aussen-props-hd", "stage582Kg76", "582-rawKg76")',
     'STAGE["K"] = stage("paket/584-hof-architektur-hd", "stage584Kg79", "584-rawKg79")'),
    ("582g-", "584g-"),
    ('raw = {"R": ARB / "582-rawRg76", "K": ARB / "582-rawKg76"}',
     'raw = {"R": ARB / "584-rawRg79", "K": ARB / "584-rawKg79"}'),
    ('"disc582%s.iso" % arm', '"disc584%s.iso" % arm'),
    ('ARB / "iso_build582.sh"', 'ARB / "iso_build584.sh"'),
    ('"582-isobau" + arm', '"584-isobau" + arm'),
    ('"pV76")', '"pV79")'),
    ('tag = "582prof%s%d" % (arm, zaehler[arm])', 'tag = "584prof%s%d" % (arm, zaehler[arm])'),
    ('ARB / "ship582.sh"', 'ARB / "ship584.sh"'),
    ("SHIPFAHRT582 FERTIG", "SHIPFAHRT584 FERTIG"),
    ("PROFIL582 FERTIG", "PROFIL584 FERTIG"),
    ("GATE582 FERTIG", "GATE584 FERTIG"),
    ('LOG = ARB / "gate582.log"', 'LOG = ARB / "gate584.log"'),
], "gate584.py")
wr("gate584.py", t)

# --- abba584.py aus abba579.py ---
wt584 = pathlib.Path(r"G:\Arnold\VS-Code\Asylheim-PS2\worktrees\584-hof-architektur-hd")
t = (wt584 / "abba579.py").read_text(encoding="utf-8", errors="replace")
t = t.replace("579g-", "584g-").replace("579prof", "584prof").replace("ABBA579", "ABBA584").replace("579", "584")
wr("abba584.py", t)

# --- mk584crops.py aus mk582crops.py ---
t = (W582 / "mk582crops.py").read_text(encoding="utf-8", errors="replace")
t = sub(t, [
    ('"""582: 3x-Crops (NN) der Schau-Paare. Regionen je Motiv-Index (0..4) als',
     '"""584: 3x-Crops (NN) der Schau-Paare. Regionen je Motiv-Index als'),
    ('NAMES = ["spieler_vorn", "laub_nah", "strasse_kreuzung", "start_hesepe", "gruppe_halle", "hydrant_nah"]',
     'NAMES = ["start_hesepe", "laub_nah", "spieler_vorn", "behoerdenhof", "hydrant_nah", "strasse_kreuzung"]'),
    ('if len(sys.argv) > 3 else ARB / "crops582"', 'if len(sys.argv) > 3 else ARB / "crops584"'),
    ('print("CROPS582 OK")', 'print("CROPS584 OK")'),
], "mk584crops.py")
wr("mk584crops.py", t)
print("MK584TOOLS OK")
