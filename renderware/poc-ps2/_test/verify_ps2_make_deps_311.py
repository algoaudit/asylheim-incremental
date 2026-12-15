#!/usr/bin/env python3
"""Regressionstest 311-deps: Makefile-Abhaengigkeiten von main_ps2.o.

Hintergrund: Die Regel fuer main_ps2.o listete nur 37 Header, obwohl
main_ps2.cpp 86 lokale Header direkt per #include "..." einbindet.
Aenderungen an den fehlenden 48 Dateien loesten keinen Rebuild aus.

Deckt ab (nur Quell-Scan, kein Compiler, kein SDK noetig):
  * Vollstaendigkeit: Jeder lokal transitive benutzte Header (direkte
    Includes aus main_ps2.cpp plus Lua-Kette -> luaconf.h) steht in
    MAINPS2_HDRS bzw. in der main_ps2.o-Regel.
  * Exaktheit: Keine ungenutzten/eingeschleppten Header, keine
    Duplikate, kein Wildcard, keine SDK-Header (<...>-Includes).
  * Foto-Header gta_ps2_photo_polish.h genau einmal (Stand 308).
  * Pruefanker P69-P76 explizit sowie Toolchain-Anker der alten
    PS2-Toolchain (ps2dev-v120, ee-g++/ee-gcc/ee-ar).
  * skeleton.h als einzige externe Abhaengigkeit ueber
    $(LIBRW)/skeleton/skeleton.h; compat.o mit seinen 3 compat-Headern.

Aufruf: python verify_ps2_make_deps_311.py [POC_PS2_DIR]
Exit 0 = alles OK, 1 = FAIL. Fuer Negativkontrollen koennen
DEPS_POC_DIR / DEPS_MAKEFILE / DEPS_MAIN_CPP gesetzt werden.
"""
import os
import re
import sys
from collections import Counter

HERE = os.path.dirname(os.path.abspath(__file__))
POC = os.path.abspath(
    sys.argv[1] if len(sys.argv) > 1
    else os.environ.get("DEPS_POC_DIR") or os.path.normpath(os.path.join(HERE, ".."))
)
MAKEFILE = os.environ.get("DEPS_MAKEFILE") or os.path.join(POC, "Makefile")
MAIN = os.environ.get("DEPS_MAIN_CPP") or os.path.join(POC, "main_ps2.cpp")

P69_P76 = [
    "gta_ps2_gfx_ziegelei_p69.h", "gta_ps2_gfx_molkerei_p70.h",
    "gta_ps2_gfx_reitstall_p71.h", "gta_ps2_gfx_saegewerk_p72.h",
    "gta_ps2_gfx_gaertnerei_p73.h", "gta_ps2_gfx_imkerei_p74.h",
    "gta_ps2_gfx_mosterei_p75.h", "gta_ps2_gfx_toepferei_p76.h",
]
SDK_BASENAMES = {
    "kernel.h", "libpad.h", "graph.h", "draw.h", "dma.h", "packet.h",
    "audsrv.h", "timer.h", "gif_tags.h", "gs_gp.h", "gs_psm.h", "rw.h",
    "eetypes.h", "tamtypes.h", "sifrpc.h", "loadfile.h",
}
COMPAT_HDRS = ["compat/libdma.h", "compat/libgraph.h", "compat/libpc.h"]
PHOTO_HDR = "gta_ps2_photo_polish.h"
SKELETON_TOK = "$(LIBRW)/skeleton/skeleton.h"

RESULTS = []


def check(name, ok, detail=""):
    RESULTS.append(bool(ok))
    line = "%s %s" % ("PASS" if ok else "FAIL", name)
    if detail:
        line += " -- " + detail
    print(line)


def quoted_includes(path):
    out = []
    with open(path, encoding="utf-8", errors="replace") as fh:
        for line in fh:
            if line.strip().startswith("//"):
                continue
            m = re.search(r'#include\s*"([^"]+)"', line)
            if m:
                out.append(m.group(1))
    return out


def norm_rel(root, path):
    return os.path.relpath(path, root).replace(os.sep, "/")


def expected_closure():
    """Lokale Header (poc-relativ) + externe Includes ab main_ps2.cpp."""
    expected, external, seen = set(), set(), set()
    queue = [os.path.abspath(MAIN)]
    while queue:
        path = queue.pop(0)
        if path in seen:
            continue
        seen.add(path)
        base = os.path.dirname(path)
        for inc in quoted_includes(path):
            cand = os.path.normpath(os.path.join(base, inc))
            if not os.path.isfile(cand):
                cand2 = os.path.normpath(os.path.join(POC, inc))
                cand = cand2 if os.path.isfile(cand2) else None
            if cand is None:
                external.add(inc)
                continue
            if os.path.commonpath([cand, POC]) != POC:
                external.add(inc)
                continue
            rel = norm_rel(POC, cand)
            expected.add(rel)
            queue.append(cand)
    return expected, external


def logical_lines(text):
    lines, buf = [], ""
    for raw in text.splitlines():
        buf += raw.rstrip()
        if buf.endswith("\\"):
            buf = buf[:-1] + " "
        else:
            lines.append(buf)
            buf = ""
    if buf:
        lines.append(buf)
    return lines


def rule_tokens(lines, target_substr):
    for line in lines:
        s = line.strip()
        if s.startswith(target_substr + ":") or s.startswith(target_substr + " :"):
            rest = s.split(":", 1)[1]
            return rest.split()
    return None


def var_tokens(lines, name):
    toks = []
    for line in lines:
        m = re.match(r"\s*" + re.escape(name) + r"\s*:?=\s*(.*)$", line)
        if m:
            toks.extend(m.group(1).split())
    return toks


def main():
    print("POC:     %s" % POC)
    print("Makefile: %s" % MAKEFILE)
    print("main:    %s" % MAIN)
    if not os.path.isfile(MAKEFILE) or not os.path.isfile(MAIN):
        check("Makefile und main_ps2.cpp vorhanden", False,
              "Makefile=%s main=%s" % (os.path.isfile(MAKEFILE),
                                       os.path.isfile(MAIN)))
        print("ERGEBNIS: %d/%d PASS" % (sum(RESULTS), len(RESULTS)))
        return 1
    mk_text = open(MAKEFILE, encoding="utf-8", errors="replace").read()
    lines = logical_lines(mk_text)
    expected, external = expected_closure()

    hdr_toks = var_tokens(lines, "MAINPS2_HDRS")
    rule_toks = rule_tokens(lines, "$(OBJDIR)/main_ps2.o") or []
    if hdr_toks:
        actual_raw = hdr_toks
        check("main_ps2.o-Regel nutzt $(MAINPS2_HDRS)",
              "$(MAINPS2_HDRS)" in rule_toks)
    else:
        actual_raw = [t for t in rule_toks if t != "main_ps2.cpp"]
        check("main_ps2.o-Regel nutzt $(MAINPS2_HDRS)", False,
              "Variable fehlt (Fallback: Regel-Tokens geprueft)")

    actual = [t.replace("\\", "/") for t in actual_raw
              if not t.startswith("$(") and t != "main_ps2.cpp"]
    actual_set = set(actual)

    missing = sorted(expected - actual_set)
    check("Alle benutzten lokalen Header in MAINPS2_HDRS (%d erwartet)"
          % len(expected), not missing,
          ("fehlen: " + ", ".join(missing)) if missing else "komplett")

    extra = sorted(actual_set - expected)
    check("Keine ungenutzten Header in MAINPS2_HDRS", not extra,
          ("extra: " + ", ".join(extra)) if extra else "exakt")

    dupes = sorted(t for t, c in Counter(actual).items() if c > 1)
    check("Keine Duplikate", not dupes,
          ("doppelt: " + ", ".join(dupes)) if dupes else "sauber")

    junk = [t for t in actual_raw
            if "*" in t or "PS2SDK" in t
            or os.path.basename(t) in SDK_BASENAMES]
    check("Kein Wildcard/keine SDK-Abhaengigkeiten", not junk,
          ("junk: " + ", ".join(junk)) if junk else "sauber")

    check("Foto-Header genau einmal", actual.count(PHOTO_HDR) == 1,
          "Anzahl=%d" % actual.count(PHOTO_HDR))

    fehlende_p = [h for h in P69_P76 if h not in actual_set]
    check("Pruefanker P69-P76 explizit vorhanden", not fehlende_p,
          ("fehlen: " + ", ".join(fehlende_p)) if fehlende_p
          else "P69-P76 komplett")

    anker = [a for a in ("ps2dev-v120", "ee-g++", "ee-gcc", "ee-ar")
             if a not in mk_text]
    check("Toolchain-Anker alte PS2-Toolchain erhalten", not anker,
          ("fehlen: " + ", ".join(anker)) if anker else "alle da")

    check("skeleton.h ueber $(LIBRW)/skeleton/skeleton.h",
          SKELETON_TOK in actual_raw)
    check("Einzige externe Abhaengigkeit ist skeleton.h",
          external == {"skeleton.h"},
          "extern=%s" % sorted(external))

    compat_toks = rule_tokens(lines, "$(OBJDIR)/compat.o") or []
    fehlende_c = [h for h in COMPAT_HDRS if h not in compat_toks]
    check("compat.o mit compat-Headern", not fehlende_c,
          ("fehlen: " + ", ".join(fehlende_c)) if fehlende_c else "komplett")

    nicht_da = [t for t in actual_set
                if not os.path.isfile(os.path.join(POC, t.replace("/", os.sep)))]
    check("Alle gelisteten lokalen Header existieren", not nicht_da,
          ("fehlen auf Platte: " + ", ".join(sorted(nicht_da))) if nicht_da
          else "%d Dateien" % len(actual_set))

    print("ERGEBNIS: %d/%d PASS" % (sum(RESULTS), len(RESULTS)))
    return 0 if all(RESULTS) else 1


if __name__ == "__main__":
    sys.exit(main())
