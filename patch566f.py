# -*- coding: utf-8 -*-
"""566f: Typ C (Walmdach, Meshes 115-117) in beide Mains + feat_510.h verdrahten.
Bytegenau (CRLF), nur exakte Zeichenketten. Aufruf:
  python -X utf8 patch566f.py --check   (nur zaehlen, nichts schreiben)
  python -X utf8 patch566f.py --apply"""
import os, sys

WT = r"G:\Arnold\VS-Code\Asylheim-PS2\worktrees\566f"
CRLF = "\r\n"

# (name, alt, neu, erwartete Anzahl je Datei)
MAIN_PATCHES = [
    ("HM_RULE",
     "int hm = (houseIdx++ % 2 == 0) ? MESH_HOUSE_A_HD : MESH_HOUSE_B_HD; // R15 HD-Hauser",
     "int hmPar566f = houseIdx++; int hm = (s_curHouse357 % 3 == 0) ? MESH_HOUSE_C_HD : ((hmPar566f % 2 == 0) ? MESH_HOUSE_A_HD : MESH_HOUSE_B_HD); // 566f: Kit-Walmdach (seed%3==0) Typ C, sonst V68-Paritaet",
     1),
    ("MW",
     "float mw = (hm == MESH_HOUSE_A || hm == MESH_HOUSE_A_HD) ? 7.5f : 7.19f;",
     "float mw = (hm == MESH_HOUSE_A || hm == MESH_HOUSE_A_HD || hm == MESH_HOUSE_C_HD) ? 7.5f : 7.19f;",
     1),
    ("MD",
     "float md = (hm == MESH_HOUSE_A || hm == MESH_HOUSE_A_HD) ? 5.66f : 4.18f;",
     "float md = (hm == MESH_HOUSE_A || hm == MESH_HOUSE_A_HD || hm == MESH_HOUSE_C_HD) ? 5.66f : 4.18f;",
     1),
    ("HSZ",
     "float hsz523 = (hm == MESH_HOUSE_A || hm == MESH_HOUSE_A_HD) ? (w / mw) : 1.82f;",
     "float hsz523 = (hm == MESH_HOUSE_A || hm == MESH_HOUSE_A_HD || hm == MESH_HOUSE_C_HD) ? (w / mw) : 1.82f;",
     1),
    ("HSZCLAMP",
     "if ((hm == MESH_HOUSE_A || hm == MESH_HOUSE_A_HD) && hsz523 > 1.20f) hsz523 = 1.20f;",
     "if ((hm == MESH_HOUSE_A || hm == MESH_HOUSE_A_HD || hm == MESH_HOUSE_C_HD) && hsz523 > 1.20f) hsz523 = 1.20f;",
     1),
    ("HA",
     "bool hA = (hm == MESH_HOUSE_A || hm == MESH_HOUSE_A_HD);",
     "bool hA = (hm == MESH_HOUSE_A || hm == MESH_HOUSE_A_HD || hm == MESH_HOUSE_C_HD);",
     1),
    ("DOORX",
     "float doorOffX = (hm == MESH_HOUSE_A || hm == MESH_HOUSE_A_HD) ? 0.85f : 2.2f;",
     "float doorOffX = (hm == MESH_HOUSE_A || hm == MESH_HOUSE_A_HD || hm == MESH_HOUSE_C_HD) ? 0.85f : 2.2f;",
     1),
    ("DOORY",
     "float doorOffY = (hm == MESH_HOUSE_A || hm == MESH_HOUSE_A_HD) ? 2.60f : 2.05f;",
     "float doorOffY = (hm == MESH_HOUSE_A || hm == MESH_HOUSE_A_HD || hm == MESH_HOUSE_C_HD) ? 2.60f : 2.05f;",
     1),
    ("CHIMX",
     "float chimOffX = (hm == MESH_HOUSE_A || hm == MESH_HOUSE_A_HD) ? 2.2f : -2.4f;",
     "float chimOffX = (hm == MESH_HOUSE_C_HD) ? 0.0f : ((hm == MESH_HOUSE_A || hm == MESH_HOUSE_A_HD) ? 2.2f : -2.4f); // 566f: C-Schornstein x=0",
     1),
    ("CHIMZ",
     "float chimTopZ = ((hm == MESH_HOUSE_A || hm == MESH_HOUSE_A_HD) ? 4.81f : 4.51f) * hsz;",
     "float chimTopZ = ((hm == MESH_HOUSE_A || hm == MESH_HOUSE_A_HD || hm == MESH_HOUSE_C_HD) ? 4.81f : 4.51f) * hsz;",
     1),
    ("COLL",
     "case MESH_HOUSE_A: case MESH_HOUSE_A_HD: w.hx=3.75f; w.hy=2.83f; break;",
     "case MESH_HOUSE_A: case MESH_HOUSE_A_HD: case MESH_HOUSE_C_HD: w.hx=3.75f; w.hy=2.83f; break;",
     1),
    ("SILH_HD",
     "|| id == MESH_HOUSE_A_HD || id == MESH_HOUSE_B_HD" + CRLF + "        || id == MESH_HOUSE566_A",
     "|| id == MESH_HOUSE_A_HD || id == MESH_HOUSE_B_HD || id == MESH_HOUSE_C_HD" + CRLF + "        || id == MESH_HOUSE566_A",
     1),
    ("SILH_566",
     "|| id == MESH_HOUSE566_B || id == MESH_HOUSE566_B_MID",
     "|| id == MESH_HOUSE566_B || id == MESH_HOUSE566_B_MID || id == MESH_HOUSE566_C || id == MESH_HOUSE566_C_MID",
     1),
    ("MAXDIST",
     "if (id == MESH_HOUSE_A || id == MESH_HOUSE_B || id == MESH_HOUSE_A_HD || id == MESH_HOUSE_B_HD || id == MESH_BARN || id == MESH_SILO) return kCullZ;",
     "if (id == MESH_HOUSE_A || id == MESH_HOUSE_B || id == MESH_HOUSE_A_HD || id == MESH_HOUSE_B_HD || id == MESH_HOUSE_C_HD || id == MESH_BARN || id == MESH_SILO) return kCullZ;",
     1),
    ("PROXYOUT",
     "if (id == MESH_HOUSE_A || id == MESH_HOUSE_B || id == MESH_HOUSE_A_HD || id == MESH_HOUSE_B_HD) {",
     "if (id == MESH_HOUSE_A || id == MESH_HOUSE_B || id == MESH_HOUSE_A_HD || id == MESH_HOUSE_B_HD || id == MESH_HOUSE_C_HD) {",
     1),
    ("PROXYBR",
     "} else if (id == MESH_HOUSE_A_HD) { // 475-fernsicht: echte Masse (7,50 m, First 4,81) minus ~7 cm",
     "} else if (id == MESH_HOUSE_A_HD || id == MESH_HOUSE_C_HD) { // 475-fernsicht: echte Masse (7,50 m, First 4,81) minus ~7 cm // 566f: Typ C wie A_HD",
     1),
    ("KIT",
     "((m->meshId==MESH_HOUSE_A||m->meshId==MESH_HOUSE_A_HD)?2.65f:3.08f)",
     "((m->meshId==MESH_HOUSE_A||m->meshId==MESH_HOUSE_A_HD||m->meshId==MESH_HOUSE_C_HD)?2.65f:3.08f)",
     2),
    ("SECST",
     "|| id == MESH_HOUSE_B_HD" + CRLF + "        || id == MESH_TREE_OAK",
     "|| id == MESH_HOUSE_B_HD || id == MESH_HOUSE_C_HD" + CRLF + "        || id == MESH_TREE_OAK",
     1),
    ("REMAPCOND",
     "if ((id == MESH_HOUSE_A_HD || id == MESH_HOUSE_B_HD) && s_qualityLevel <= 1) { // 566: modellierte Haeuser, Nah nur q0",
     "if ((id == MESH_HOUSE_A_HD || id == MESH_HOUSE_B_HD || id == MESH_HOUSE_C_HD) && s_qualityLevel <= 1) { // 566/566f: modellierte Haeuser, Nah nur q0",
     1),
    ("REMAPBODY",
     "            bool istA566 = (id == MESH_HOUSE_A_HD);" + CRLF +
     "            if (s_qualityLevel == 0 && vz <= 22.0f) { id = istA566 ? MESH_HOUSE566_A : MESH_HOUSE566_B; s_566near++; }" + CRLF +
     "            else { id = istA566 ? MESH_HOUSE566_A_MID : MESH_HOUSE566_B_MID; s_566mid++; }",
     "            int typ566 = (id == MESH_HOUSE_C_HD) ? 2 : ((id == MESH_HOUSE_B_HD) ? 1 : 0); // 566f: Typ C" + CRLF +
     "            if (s_qualityLevel == 0 && vz <= 22.0f) { id = typ566 == 2 ? MESH_HOUSE566_C : (typ566 == 1 ? MESH_HOUSE566_B : MESH_HOUSE566_A); s_566near++; }" + CRLF +
     "            else { id = typ566 == 2 ? MESH_HOUSE566_C_MID : (typ566 == 1 ? MESH_HOUSE566_B_MID : MESH_HOUSE566_A_MID); s_566mid++; }",
     1),
    ("FULLDIST",
     "if (id == MESH_HOUSE_A || id == MESH_HOUSE_B || id == MESH_HOUSE_A_HD || id == MESH_HOUSE_B_HD || id == MESH_BARN || id == MESH_SILO) fullDist = 75.0f;",
     "if (id == MESH_HOUSE_A || id == MESH_HOUSE_B || id == MESH_HOUSE_A_HD || id == MESH_HOUSE_B_HD || id == MESH_HOUSE_C_HD || id == MESH_BARN || id == MESH_SILO) fullDist = 75.0f;",
     1),
    ("TEXBASE",
     "if (id >= MESH_HOUSE566_A && id <= MESH_HOUSE566_B_MID)",
     "if (id >= MESH_HOUSE566_A && id <= MESH_HOUSE566_C_MID)",
     1),
]

FEAT_PATCHES = [
    ("FAR510",  # feat_510.h ist LF (kein CRLF)
     "id == MESH_HOUSE_A_HD || id == MESH_HOUSE_B_HD ||\n           id == MESH_BARN;",
     "id == MESH_HOUSE_A_HD || id == MESH_HOUSE_B_HD || id == MESH_HOUSE_C_HD ||\n           id == MESH_BARN;",
     1),
]

def main():
    modus = sys.argv[1] if len(sys.argv) > 1 else "--check"
    assert modus in ("--check", "--apply"), modus
    ziele = [("play469_main.cpp", MAIN_PATCHES), ("pV30r_main.cpp", MAIN_PATCHES),
             ("feat_510.h", FEAT_PATCHES)]
    fehler = 0
    geladen = {}
    for datei, patches in ziele:
        pfad = os.path.join(WT, datei)
        txt = open(pfad, "rb").read().decode("utf-8", "surrogateescape")
        geladen[datei] = txt
        print(f"== {datei} ({len(txt)} Zeichen)")
        for name, alt, neu, soll in patches:
            n = txt.count(alt)
            ok = "OK " if n == soll else "FEHLER"
            if n != soll: fehler += 1
            print(f"  {ok} {name}: gefunden={n} erwartet={soll}")
    if fehler:
        print(f"ABBRUCH: {fehler} Muster stimmen nicht (nichts geschrieben).")
        return 1
    if modus == "--check":
        print("CHECK OK: alle Muster in beiden Mains + feat_510.h wie erwartet.")
        return 0
    for datei, patches in ziele:
        txt = geladen[datei]
        for name, alt, neu, soll in patches:
            assert txt.count(alt) == soll, (datei, name)
            txt = txt.replace(alt, neu)
        pfad = os.path.join(WT, datei)
        open(pfad, "wb").write(txt.encode("utf-8", "surrogateescape"))
        print("GEPATCHT:", datei)
    print("APPLY OK")
    return 0

if __name__ == "__main__":
    sys.exit(main())
