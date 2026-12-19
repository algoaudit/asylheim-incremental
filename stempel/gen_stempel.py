#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Generator fuer die Stempel-Storydaten.

Liest stempel_story.json (UTF-8) und erzeugt daraus:
  - play469_stempel_data.h          (PS2, C++98, ASCII-transliteriert)
  - web/stempel_story_data.js       (Web, UTF-8, ES-Modul)

Nur Python-3-Standardbibliothek. Deterministisch, keine Zeitstempel.
Aufruf:
  python gen_stempel.py           erzeugt beide Dateien
  python gen_stempel.py --check   prueft, ob beide Dateien dem Stand entsprechen
"""
import json
import os
import sys
import unicodedata

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
ROOT_DIR = os.path.dirname(SCRIPT_DIR)
STORY_JSON = os.path.join(SCRIPT_DIR, "stempel_story.json")
CPP_OUT = os.path.join(ROOT_DIR, "play469_stempel_data.h")
JS_OUT = os.path.join(SCRIPT_DIR, "web", "stempel_story_data.js")

EVENT_ARTEN = {"story": 0, "boss": 1, "karte": 2, "schwelle": 3}
EFFEKT_KEYS = {"geld", "ruf", "chaos", "leichen", "papiere", "betten",
               "bewohner", "gewaltpegel", "flags"}

ERWARTETE_STUFE1_WOERTER = ["Scheiße", "Arschloch", "Wichser", "Hurensohn",
                            "Bastard", "Dreckspack", "Spast", "Missgeburt"]
ERWARTETE_VOLLGAAS_WOERTER = ["Kanake", "Zigeuner", "Kartoffel", "Fotze",
                              "Nutte", "Parasit", "Sozialschmarotzer",
                              "Wirtschaftsflüchtling"]
ERWARTETE_FIGUREN_IDS = ["herr_k", "landrat_bornemann", "frau_mueller",
                         "frau_kessler", "hermann", "waffen_willi",
                         "schamane", "praktikant_kevin", "sachbearbeiter",
                         "muellmann", "busfahrer", "erzaehler"]
ERWARTETE_PERSONAL = [
    ("praktikant_kevin", "Praktikant Kevin", 25),
    ("kuechenhilfe", "Küchenhilfe", 80),
    ("putzkraft", "Putzkraft", 120),
    ("sicherheitskraft", "Sicherheitskraft", 180),
    ("sachbearbeiter", "Sachbearbeiter", 220),
    ("muellwerker", "Müllwerker", 500),
    ("schamane", "Schamane", 2500),
    ("amtssimulator_2000", "Amtssimulator 2000", 50000),
]
ERWARTETE_SKILL_BAEUME = {
    "Bürokratie": ["Stempel-Salve", "Kettenduldung", "Aktenvernichter",
                   "Fax aus der Hölle", "Beamtenstatus"],
    "Küche & Hygiene": ["Pansen-Pampe", "Schnitzel-Diplomatie", "Duschvorhang",
                        "Toiletten-Notstand", "Kaffee statt Deutschkurs"],
    "Sicherheit & Gewalt": ["Stock & Knoblauch", "Klappe zu Affe tot",
                             "Rasiermesser-Ritual", "Waffen-Willi-Rabatt",
                             "Sprengwesten-Notknopf"],
    "Rausch & Aberglaube": ["Bierpreis-Deckel", "Kippenpause", "Roulette-Abend",
                            "Schamanen-Schicht", "Geister-Kantine"],
}
ERWARTETE_SCHRITTE_AKT0 = ["stempel", "bett", "tageskreis",
                          "erste_leichenabholung", "erster_beschwerdebrief"]
ERWARTETE_SCHRITTE_AKT1 = ["frau_kessler", "steuerwoche", "aktenstau",
                          "sachbearbeiter", "erste_skills", "audit_drei_maengel"]


def _fehler(errors, msg):
    errors.append(msg)


def _ist_int_wert(x):
    return isinstance(x, int) and not isinstance(x, bool)


def validate(data):
    errors = []
    if not isinstance(data, dict):
        return ["Wurzel muss ein JSON-Objekt sein"]

    meta = data.get("meta")
    if not isinstance(meta, dict):
        _fehler(errors, "meta fehlt oder ist kein Objekt")
        meta = {}
    if meta.get("schemaVersion") != 1:
        _fehler(errors, "meta.schemaVersion muss 1 sein")
    if meta.get("sprache") != "de":
        _fehler(errors, "meta.sprache muss 'de' sein")
    if not meta.get("titel"):
        _fehler(errors, "meta.titel fehlt")

    stufen = data.get("schimpfwortstufen")
    if not isinstance(stufen, list) or len(stufen) != 3:
        _fehler(errors, "schimpfwortstufen muss genau 3 Stufen haben")
        stufen = stufen if isinstance(stufen, list) else []
    levels = sorted(s.get("level") for s in stufen if isinstance(s, dict))
    if levels != [0, 1, 2]:
        _fehler(errors, "Schimpfwortstufen brauchen die Level 0, 1, 2 (gefunden: %r)" % (levels,))
    ids = [s.get("id") for s in stufen if isinstance(s, dict)]
    if len(ids) != len(set(ids)):
        _fehler(errors, "Doppelte IDs bei schimpfwortstufen")
    nach_level = {s.get("level"): s for s in stufen if isinstance(s, dict)}
    w1 = nach_level.get(1, {}).get("woerter", [])
    for w in ERWARTETE_STUFE1_WOERTER:
        if w not in w1:
            _fehler(errors, "Stufe 'Asylheim' (Level 1) fehlt Wort: %s" % w)
    w2 = nach_level.get(2, {}).get("woerter", [])
    for w in ERWARTETE_VOLLGAAS_WOERTER:
        if w not in w2:
            _fehler(errors, "Stufe 'Vollgas' (Level 2) fehlt Zusatzwort: %s" % w)
    for s in stufen:
        if not isinstance(s, dict) or not s.get("woerter"):
            _fehler(errors, "Schimpfwortstufe ohne Woerter: %r" % (s.get("id") if isinstance(s, dict) else s,))

    regeln = data.get("sprachregeln")
    if not isinstance(regeln, dict) or "nie beleidigt" not in str(regeln.get("busfahrer", "")):
        _fehler(errors, "sprachregeln.busfahrer muss festlegen, dass der Busfahrer nie beleidigt wird")

    figuren = data.get("figuren")
    if not isinstance(figuren, list):
        _fehler(errors, "figuren fehlt")
        figuren = []
    fids = [f.get("id") for f in figuren if isinstance(f, dict)]
    if len(fids) != len(set(fids)):
        _fehler(errors, "Doppelte IDs bei figuren")
    for fid in ERWARTETE_FIGUREN_IDS:
        if fid not in fids:
            _fehler(errors, "Figur fehlt: %s" % fid)
    for f in figuren:
        if not isinstance(f, dict):
            _fehler(errors, "Figureneintrag ist kein Objekt: %r" % (f,))
            continue
        for feld in ("name", "rolle", "beschreibung", "sprachstil"):
            if not f.get(feld):
                _fehler(errors, "Figur %s: Feld %s fehlt" % (f.get("id"), feld))
        if f.get("typischeStufe") not in (0, 1, 2):
            _fehler(errors, "Figur %s: typischeStufe muss 0, 1 oder 2 sein" % f.get("id"))

    akte = data.get("akte")
    if not isinstance(akte, list) or len(akte) != 8:
        _fehler(errors, "akte muss genau 8 Eintraege haben")
        akte = akte if isinstance(akte, list) else []
    aids = [a.get("id") for a in akte if isinstance(a, dict)]
    if aids != list(range(8)):
        _fehler(errors, "Akte-IDs muessen 0..7 in Reihenfolge sein (gefunden: %r)" % (aids,))
    for a in akte:
        if not isinstance(a, dict):
            _fehler(errors, "Akte-Eintrag ist kein Objekt: %r" % (a,))
            continue
        for feld in ("titel", "beschreibung", "eroeffnungstext"):
            if not a.get(feld):
                _fehler(errors, "Akte %s: Feld %s fehlt" % (a.get("id"), feld))
        if not a.get("ziele"):
            _fehler(errors, "Akte %s: keine Ziele" % a.get("id"))
        if not isinstance(a.get("freischaltbedingungen"), dict):
            _fehler(errors, "Akte %s: freischaltbedingungen muss ein Objekt sein" % a.get("id"))
    if len(akte) >= 2:
        s0 = [s.get("id") for s in akte[0].get("schritte", []) if isinstance(s, dict)]
        for sid in ERWARTETE_SCHRITTE_AKT0:
            if sid not in s0:
                _fehler(errors, "Akte 0: Schritt fehlt: %s" % sid)
        s1 = [s.get("id") for s in akte[1].get("schritte", []) if isinstance(s, dict)]
        for sid in ERWARTETE_SCHRITTE_AKT1:
            if sid not in s1:
                _fehler(errors, "Akte 1: Schritt fehlt: %s" % sid)

    endings = data.get("endings")
    if not isinstance(endings, list) or len(endings) != 5:
        _fehler(errors, "endings muss genau 5 Eintraege haben")
        endings = endings if isinstance(endings, list) else []
    eids = [e.get("id") for e in endings if isinstance(e, dict)]
    if len(eids) != len(set(eids)):
        _fehler(errors, "Doppelte IDs bei endings")
    geheim = [e.get("id") for e in endings if isinstance(e, dict) and e.get("geheim")]
    if geheim != ["hermann"]:
        _fehler(errors, "Genau ein geheimes Ending ('hermann') wird erwartet (gefunden: %r)" % (geheim,))
    for e in endings:
        if not isinstance(e, dict):
            _fehler(errors, "Ending-Eintrag ist kein Objekt: %r" % (e,))
            continue
        for feld in ("titel", "text"):
            if not e.get(feld):
                _fehler(errors, "Ending %s: Feld %s fehlt" % (e.get("id"), feld))
        if not isinstance(e.get("bedingungen"), dict) or not e.get("bedingungen"):
            _fehler(errors, "Ending %s: bedingungen muss ein nichtleeres Objekt sein" % e.get("id"))

    events = data.get("events")
    if not isinstance(events, list) or not events:
        _fehler(errors, "events fehlt oder ist leer")
        events = events if isinstance(events, list) else []
    evids = [e.get("id") for e in events if isinstance(e, dict)]
    if len(evids) != len(set(evids)):
        _fehler(errors, "Doppelte IDs bei events")
    for n in range(1, 8):
        if "hermann_0%d" % n not in evids:
            _fehler(errors, "Event fehlt: hermann_0%d" % n)
    for e in events:
        if not isinstance(e, dict):
            _fehler(errors, "Event-Eintrag ist kein Objekt: %r" % (e,))
            continue
        eid = e.get("id", "?")
        if e.get("akt") not in range(8):
            _fehler(errors, "Event %s: akt muss 0..7 sein" % eid)
        if e.get("art") not in EVENT_ARTEN:
            _fehler(errors, "Event %s: art muss story/boss/karte/schwelle sein" % eid)
        for feld in ("titel", "sprecher", "text"):
            if not e.get(feld):
                _fehler(errors, "Event %s: Feld %s fehlt" % (eid, feld))
        opts = e.get("optionen")
        if not isinstance(opts, list) or not opts:
            _fehler(errors, "Event %s: keine Optionen" % eid)
            continue
        if e.get("art") == "karte" and len(opts) < 2:
            _fehler(errors, "Event %s: Karten brauchen mindestens 2 Optionen" % eid)
        tn = e.get("texteNachStufe")
        if tn is not None:
            if not isinstance(tn, dict) or any(k not in ("0", "2") for k in tn):
                _fehler(errors, "Event %s: texteNachStufe darf nur die Stufen 0 und 2 enthalten" % eid)
        for o in opts:
            if not isinstance(o, dict) or not o.get("text"):
                _fehler(errors, "Event %s: Option ohne Text" % eid)
                continue
            eff = o.get("effekte", {})
            if not isinstance(eff, dict):
                _fehler(errors, "Event %s: effekte muss ein Objekt sein" % eid)
                continue
            for k, v in eff.items():
                if k not in EFFEKT_KEYS:
                    _fehler(errors, "Event %s: unbekannter Effekt-Schluessel %s" % (eid, k))
                elif k == "flags":
                    if not isinstance(v, list) or any(not isinstance(x, str) for x in v):
                        _fehler(errors, "Event %s: flags muss eine Liste von Strings sein" % eid)
                elif not _ist_int_wert(v):
                    _fehler(errors, "Event %s: Effekt %s muss eine ganze Zahl sein" % (eid, k))

    balance = data.get("balance")
    if not isinstance(balance, dict):
        _fehler(errors, "balance fehlt")
        balance = {}
    sw = balance.get("startwerte", {})
    erwartet_sw = {"geld": 200, "betten": 4, "bewohner": 0, "ruf": 50, "chaos": 10, "leichen": 0}
    if sw != erwartet_sw:
        _fehler(errors, "balance.startwerte muss %r sein (gefunden: %r)" % (erwartet_sw, sw))
    if balance.get("kopfpauschaleEuroProSekunde") != 0.25:
        _fehler(errors, "balance.kopfpauschaleEuroProSekunde muss 0.25 sein")
    stw = balance.get("steuerwoche", {})
    if stw.get("sekunden") != 180 or stw.get("euroJeBewohner") != 25:
        _fehler(errors, "balance.steuerwoche braucht 180 Sekunden und 25 Euro je Bewohner")
    if stw.get("aktenstauSchwelle") != 0.2 or stw.get("aktenstauStrafeProzent") != 0.1 \
            or stw.get("aktenstauRufMalus") != -3:
        _fehler(errors, "balance.steuerwoche: Aktenstau-Regeln muessen 0.20 / 0.10 / -3 sein")
    personal = balance.get("personal")
    if not isinstance(personal, list) or len(personal) != 8:
        _fehler(errors, "balance.personal muss genau 8 Generatoren haben")
        personal = personal if isinstance(personal, list) else []
    gefunden = [(p.get("id"), p.get("name"), p.get("startpreis")) for p in personal if isinstance(p, dict)]
    if gefunden != ERWARTETE_PERSONAL:
        _fehler(errors, "balance.personal Reihenfolge/Preise falsch (gefunden: %r)" % (gefunden,))
    for p in personal:
        if isinstance(p, dict) and p.get("maxStufe") != 10:
            _fehler(errors, "Generator %s: maxStufe muss 10 sein" % p.get("id"))
    if balance.get("personalKostenFormel", {}).get("faktor") != 1.16:
        _fehler(errors, "balance.personalKostenFormel.faktor muss 1.16 sein")
    betten = balance.get("betten", {})
    if betten.get("startpreis") != 80 or betten.get("wachstumsfaktor") != 1.28:
        _fehler(errors, "balance.betten braucht Startpreis 80 und Faktor 1.28")
    baeume = balance.get("skills", {}).get("baeume", [])
    if len(baeume) != 4:
        _fehler(errors, "balance.skills muss genau 4 Baeume haben")
    for b in baeume:
        if not isinstance(b, dict):
            _fehler(errors, "Skill-Baum ist kein Objekt: %r" % (b,))
            continue
        name = b.get("name")
        if ERWARTETE_SKILL_BAEUME.get(name) != b.get("skills"):
            _fehler(errors, "Skill-Baum %s: Skills falsch (gefunden: %r)" % (name, b.get("skills")))
    upgrades = balance.get("upgrades", [])
    if not isinstance(upgrades, list) or len(upgrades) < 6:
        _fehler(errors, "balance.upgrades braucht mindestens 6 Eintraege")
    upids = [u.get("id") for u in upgrades if isinstance(u, dict)]
    if len(upids) != len(set(upids)):
        _fehler(errors, "Doppelte IDs bei balance.upgrades")
    for u in upgrades:
        if isinstance(u, dict):
            for feld in ("name", "effekt", "nebenwirkung"):
                if not u.get(feld):
                    _fehler(errors, "Upgrade %s: Feld %s fehlt" % (u.get("id"), feld))
    schw = balance.get("schwellen", [])
    schwids = [s.get("id") for s in schw if isinstance(s, dict)]
    for sid in ("ruf_meute", "ruf_spenden", "chaos_skandal", "chaos_razzia",
                "leichen_schamane", "leichen_gesundheitsamt", "aktenstau_strafe"):
        if sid not in schwids:
            _fehler(errors, "Schwelle fehlt: %s" % sid)
    pre = balance.get("prestige", {})
    frei = pre.get("freischaltung", {})
    if frei.get("akteAb") != 6 or frei.get("gesamtumsatzAb") != 1000000:
        _fehler(errors, "balance.prestige.freischaltung muss Akte 6 / 1000000 Euro sein")
    for feld in ("reset", "bleibt"):
        if not isinstance(pre.get(feld), list) or not pre.get(feld):
            _fehler(errors, "balance.prestige.%s muss eine nichtleere Liste sein" % feld)
    if pre.get("einnahmenJePunktProzent") != 4 or pre.get("startbettAlleXPunkte") != 5:
        _fehler(errors, "balance.prestige braucht 4 Prozent je Punkt und Startbett alle 5 Punkte")
    if pre.get("ngPlusName") != "Endlos-Amt":
        _fehler(errors, "balance.prestige.ngPlusName muss 'Endlos-Amt' sein")
    off = balance.get("offline", {})
    if off.get("maxStunden") != 8 or off.get("ertragAnteil") != 0.5 \
            or off.get("upgradeName") != "Faxgerät mit Standby" \
            or off.get("upgradeMaxStunden") != 24 or off.get("upgradeErtragAnteil") != 1.0:
        _fehler(errors, "balance.offline muss 8h/50% und Upgrade 24h/100% (Faxgeraet mit Standby) sein")
    if balance.get("keinGameOver") is not True:
        _fehler(errors, "balance.keinGameOver muss true sein")
    return errors


# ---------------------------------------------------------------------------
# ASCII-Transliteration fuer die PS2-Fassung
# ---------------------------------------------------------------------------

ASCII_MAP = {
    "ä": "ae", "ö": "oe", "ü": "ue",
    "Ä": "Ae", "Ö": "Oe", "Ü": "Ue",
    "ß": "ss",
    "€": "Euro",
    "–": "-", "—": "-",
    "„": '"', "“": '"', "”": '"', "«": '"', "»": '"',
    "‚": "'", "‘": "'", "’": "'",
    "…": "...",
    "·": "-", "•": "-",
}


def to_ascii(text):
    out = []
    for ch in text:
        if ch in ASCII_MAP:
            out.append(ASCII_MAP[ch])
        elif ord(ch) < 128:
            out.append(ch)
        else:
            rest = unicodedata.normalize("NFKD", ch)
            rest = "".join(c for c in rest if ord(c) < 128)
            out.append(rest if rest else "?")
    return "".join(out)


def cpp_escape(text):
    s = to_ascii(text)
    s = s.replace("\\", "\\\\").replace('"', '\\"')
    s = s.replace("\n", "\\n").replace("\r", "\\r").replace("\t", "\\t")
    return s


def cpp_literal(text, indent, maxlen=76):
    """Erzeugt einen (ggf. mehrzeiligen) C-String-Literal-Block."""
    esc = cpp_escape(text)
    lines = []
    rest = esc
    while len(rest) > maxlen:
        cut = rest.rfind(" ", 0, maxlen)
        if cut < maxlen // 2:
            cut = rest.find(" ", maxlen)
            if cut == -1:
                cut = maxlen
        else:
            cut += 1
        lines.append('"' + rest[:cut] + '"')
        rest = rest[cut:]
    lines.append('"' + rest + '"')
    pad = " " * indent
    return ("\n" + pad).join(lines)


# ---------------------------------------------------------------------------
# C++-Header
# ---------------------------------------------------------------------------

def gen_cpp(data):
    bal = data["balance"]
    sw = bal["startwerte"]
    stw = bal["steuerwoche"]
    pre = bal["prestige"]
    off = bal["offline"]

    events = data["events"]
    optionen = []
    for e in events:
        for o in e["optionen"]:
            optionen.append((e["id"], o))

    L = []
    L.append("// play469_stempel_data.h - erzeugt von stempel/gen_stempel.py aus")
    L.append("// stempel/stempel_story.json. Nicht von Hand aendern, Quelle ist die JSON.")
    L.append("// ASCII-transliteriert (ae/oe/ue/ss), C++98, nur statische Daten.")
    L.append("#ifndef PLAY469_STEMPEL_DATA_H")
    L.append("#define PLAY469_STEMPEL_DATA_H")
    L.append("")
    L.append("struct StempelAkteData {")
    L.append("    int id;")
    L.append("    const char *titel;")
    L.append("    const char *beschreibung;")
    L.append("    const char *eroeffnungstext;")
    L.append("};")
    L.append("")
    L.append("struct StempelEndingData {")
    L.append("    const char *id;")
    L.append("    const char *titel;")
    L.append("    int geheim;")
    L.append("    const char *text;")
    L.append("};")
    L.append("")
    L.append("struct StempelFigurData {")
    L.append("    const char *id;")
    L.append("    const char *name;")
    L.append("    const char *rolle;")
    L.append("    const char *beschreibung;")
    L.append("    const char *sprachstil;")
    L.append("    int typischeStufe;")
    L.append("};")
    L.append("")
    L.append("struct StempelGeneratorData {")
    L.append("    const char *id;")
    L.append("    const char *name;")
    L.append("    int startpreis;")
    L.append("    int maxStufe;")
    L.append("};")
    L.append("")
    L.append("struct StempelSkillData {")
    L.append("    const char *baum;")
    L.append("    const char *name;")
    L.append("};")
    L.append("")
    L.append("struct StempelSchimpfwortData {")
    L.append("    const char *id;")
    L.append("    const char *name;")
    L.append("    int level;")
    L.append("    int priority;")
    L.append("    const char *woerter; // kommagetrennt, ohne Kommas in den Woertern selbst")
    L.append("};")
    L.append("")
    L.append("enum { STEMPEL_EVENT_STORY = 0, STEMPEL_EVENT_BOSS = 1,")
    L.append("         STEMPEL_EVENT_KARTE = 2, STEMPEL_EVENT_SCHWELLE = 3 };")
    L.append("")
    L.append("struct StempelEventData {")
    L.append("    const char *id;")
    L.append("    int akt;")
    L.append("    int art; // STEMPEL_EVENT_*")
    L.append("    const char *titel;")
    L.append("    const char *sprecher;")
    L.append("    const char *textStufe0;")
    L.append("    const char *textStufe1;")
    L.append("    const char *textStufe2;")
    L.append("    int optionenAnzahl;")
    L.append("};")
    L.append("")
    L.append("struct StempelOptionData {")
    L.append("    const char *eventId;")
    L.append("    const char *text;")
    L.append("    int geld;")
    L.append("    int ruf;")
    L.append("    int chaos;")
    L.append("    int leichen;")
    L.append("    int papiere;")
    L.append("    int betten;")
    L.append("    int bewohner;")
    L.append("    int gewaltpegel;")
    L.append("    const char *flags; // Semikolon-getrennt, leer wenn keine")
    L.append("};")
    L.append("")
    L.append("struct StempelUpgradeData {")
    L.append("    const char *id;")
    L.append("    const char *name;")
    L.append("    const char *effekt;")
    L.append("    const char *nebenwirkung;")
    L.append("};")
    L.append("")
    L.append("static const int STEMPEL_AKTE_ANZAHL = %d;" % len(data["akte"]))
    L.append("static const int STEMPEL_ENDING_ANZAHL = %d;" % len(data["endings"]))
    L.append("static const int STEMPEL_FIGUREN_ANZAHL = %d;" % len(data["figuren"]))
    L.append("static const int STEMPEL_SCHIMPFWORT_ANZAHL = %d;" % len(data["schimpfwortstufen"]))
    L.append("static const int STEMPEL_GENERATOREN_ANZAHL = %d;" % len(bal["personal"]))
    nskills = sum(len(b["skills"]) for b in bal["skills"]["baeume"])
    L.append("static const int STEMPEL_SKILLS_ANZAHL = %d;" % nskills)
    L.append("static const int STEMPEL_EVENTS_ANZAHL = %d;" % len(events))
    L.append("static const int STEMPEL_OPTIONEN_ANZAHL = %d;" % len(optionen))
    L.append("static const int STEMPEL_UPGRADES_ANZAHL = %d;" % len(bal["upgrades"]))
    L.append("")
    L.append("// Startwerte und Balance-Konstanten (Quelle: balance in der JSON).")
    L.append("static const int STEMPEL_START_GELD = %d;" % sw["geld"])
    L.append("static const int STEMPEL_START_BETTEN = %d;" % sw["betten"])
    L.append("static const int STEMPEL_START_BEWOHNER = %d;" % sw["bewohner"])
    L.append("static const int STEMPEL_START_RUF = %d;" % sw["ruf"])
    L.append("static const int STEMPEL_START_CHAOS = %d;" % sw["chaos"])
    L.append("static const int STEMPEL_START_LEICHEN = %d;" % sw["leichen"])
    L.append("static const float STEMPEL_KOPFPAUSCHALE = %.2ff; // Euro pro Sekunde und Bewohner" % bal["kopfpauschaleEuroProSekunde"])
    L.append("static const int STEMPEL_STEUERWOCHE_SEKUNDEN = %d;" % stw["sekunden"])
    L.append("static const int STEMPEL_STEUERWOCHE_EURO_JE_BEWOHNER = %d;" % stw["euroJeBewohner"])
    L.append("static const float STEMPEL_AKTENSTAU_SCHWELLE = %.2ff;" % stw["aktenstauSchwelle"])
    L.append("static const float STEMPEL_AKTENSTAU_STRAFE = %.2ff;" % stw["aktenstauStrafeProzent"])
    L.append("static const int STEMPEL_AKTENSTAU_RUF_MALUS = %d;" % stw["aktenstauRufMalus"])
    L.append("static const float STEMPEL_PERSONAL_KOSTEN_FAKTOR = %.2ff;" % bal["personalKostenFormel"]["faktor"])
    L.append("static const int STEMPEL_PERSONAL_MAX_STUFE = %d;" % bal["personalKostenFormel"]["maxStufe"])
    L.append("static const int STEMPEL_BETTEN_STARTPREIS = %d;" % bal["betten"]["startpreis"])
    L.append("static const float STEMPEL_BETTEN_FAKTOR = %.2ff;" % bal["betten"]["wachstumsfaktor"])
    L.append("static const int STEMPEL_PRESTIGE_AKTE_AB = %d;" % pre["freischaltung"]["akteAb"])
    L.append("static const int STEMPEL_PRESTIGE_UMSATZ_AB = %d;" % pre["freischaltung"]["gesamtumsatzAb"])
    L.append("static const int STEMPEL_PRESTIGE_EINNAHMEN_JE_PUNKT_PROZENT = %d;" % pre["einnahmenJePunktProzent"])
    L.append("static const int STEMPEL_PRESTIGE_STARTBETT_ALLE = %d;" % pre["startbettAlleXPunkte"])
    L.append("static const int STEMPEL_OFFLINE_MAX_STUNDEN = %d;" % off["maxStunden"])
    L.append("static const float STEMPEL_OFFLINE_ERTRAG = %.2ff;" % off["ertragAnteil"])
    L.append("static const int STEMPEL_OFFLINE_UPGRADE_STUNDEN = %d;" % off["upgradeMaxStunden"])
    L.append("static const float STEMPEL_OFFLINE_UPGRADE_ERTRAG = %.2ff;" % off["upgradeErtragAnteil"])
    L.append("// Schwellen: Ruf unter MEUTE = Meute, ueber SPENDEN = Spenden; Chaos ab")
    L.append("// SKANDAL loest Skandal-Events aus, bei CHAOS_RAZZIA kommt das Amt.")
    L.append("static const int STEMPEL_SCHWELLE_RUF_MEUTE = 20;")
    L.append("static const int STEMPEL_SCHWELLE_RUF_SPENDEN = 80;")
    L.append("static const int STEMPEL_SCHWELLE_CHAOS_SKANDAL = 80;")
    L.append("static const int STEMPEL_SCHWELLE_CHAOS_RAZZIA = 100;")
    L.append("static const int STEMPEL_SCHWELLE_LEICHEN_SCHAMANE = 5; // ab mehr als dieser Anzahl")
    L.append("static const int STEMPEL_SCHWELLE_LEICHEN_GESUNDHEITSAMT = 10; // ab mehr als dieser Anzahl")
    L.append("")
    L.append("static const StempelAkteData kStempelAkte[STEMPEL_AKTE_ANZAHL] = {")
    for a in data["akte"]:
        L.append("    {%d," % a["id"])
        L.append("     " + cpp_literal(a["titel"], 5) + ",")
        L.append("     " + cpp_literal(a["beschreibung"], 5) + ",")
        L.append("     " + cpp_literal(a["eroeffnungstext"], 5) + "},")
    L.append("};")
    L.append("")
    L.append("static const StempelEndingData kStempelEndings[STEMPEL_ENDING_ANZAHL] = {")
    for e in data["endings"]:
        L.append("    {" + cpp_literal(e["id"], 5) + ",")
        L.append("     " + cpp_literal(e["titel"], 5) + ",")
        L.append("     %d," % (1 if e.get("geheim") else 0))
        L.append("     " + cpp_literal(e["text"], 5) + "},")
    L.append("};")
    L.append("")
    L.append("static const StempelFigurData kStempelFiguren[STEMPEL_FIGUREN_ANZAHL] = {")
    for f in data["figuren"]:
        L.append("    {" + cpp_literal(f["id"], 5) + ", " + cpp_literal(f["name"], 5) + ",")
        L.append("     " + cpp_literal(f["rolle"], 5) + ",")
        L.append("     " + cpp_literal(f["beschreibung"], 5) + ",")
        L.append("     " + cpp_literal(f["sprachstil"], 5) + ",")
        L.append("     %d}," % f["typischeStufe"])
    L.append("};")
    L.append("")
    L.append("static const StempelSchimpfwortData kStempelSchimpfwortstufen[STEMPEL_SCHIMPFWORT_ANZAHL] = {")
    for s in data["schimpfwortstufen"]:
        woerter = ",".join(s["woerter"])
        L.append("    {" + cpp_literal(s["id"], 5) + ", " + cpp_literal(s["name"], 5) + ",")
        L.append("     %d, %d," % (s["level"], s["priority"]))
        L.append("     " + cpp_literal(woerter, 5) + "},")
    L.append("};")
    L.append("")
    L.append("static const StempelGeneratorData kStempelGeneratoren[STEMPEL_GENERATOREN_ANZAHL] = {")
    for p in bal["personal"]:
        L.append("    {" + cpp_literal(p["id"], 5) + ", " + cpp_literal(p["name"], 5) + ",")
        L.append("     %d, %d}," % (p["startpreis"], p["maxStufe"]))
    L.append("};")
    L.append("")
    L.append("static const StempelSkillData kStempelSkills[STEMPEL_SKILLS_ANZAHL] = {")
    for b in bal["skills"]["baeume"]:
        for sk in b["skills"]:
            L.append("    {" + cpp_literal(b["name"], 5) + ", " + cpp_literal(sk, 5) + "},")
    L.append("};")
    L.append("")
    L.append("static const StempelUpgradeData kStempelUpgrades[STEMPEL_UPGRADES_ANZAHL] = {")
    for u in bal["upgrades"]:
        L.append("    {" + cpp_literal(u["id"], 5) + ", " + cpp_literal(u["name"], 5) + ",")
        L.append("     " + cpp_literal(u["effekt"], 5) + ",")
        L.append("     " + cpp_literal(u["nebenwirkung"], 5) + "},")
    L.append("};")
    L.append("")
    L.append("static const StempelEventData kStempelEvents[STEMPEL_EVENTS_ANZAHL] = {")
    for e in events:
        tn = e.get("texteNachStufe", {})
        t0 = tn.get("0", e["text"])
        t2 = tn.get("2", e["text"])
        L.append("    {" + cpp_literal(e["id"], 5) + ", %d, %d," % (e["akt"], EVENT_ARTEN[e["art"]]))
        L.append("     " + cpp_literal(e["titel"], 5) + ", " + cpp_literal(e["sprecher"], 5) + ",")
        L.append("     " + cpp_literal(t0, 5) + ",")
        L.append("     " + cpp_literal(e["text"], 5) + ",")
        L.append("     " + cpp_literal(t2, 5) + ",")
        L.append("     %d}," % len(e["optionen"]))
    L.append("};")
    L.append("")
    L.append("static const StempelOptionData kStempelOptionen[STEMPEL_OPTIONEN_ANZAHL] = {")
    for eid, o in optionen:
        eff = o.get("effekte", {})
        flags = ";".join(eff.get("flags", []))
        L.append("    {" + cpp_literal(eid, 5) + ",")
        L.append("     " + cpp_literal(o["text"], 5) + ",")
        L.append("     %s, %s, %s, %s, %s, %s, %s, %s," % (
            eff.get("geld", 0), eff.get("ruf", 0), eff.get("chaos", 0),
            eff.get("leichen", 0), eff.get("papiere", 0), eff.get("betten", 0),
            eff.get("bewohner", 0), eff.get("gewaltpegel", 0)))
        L.append("     " + cpp_literal(flags, 5) + "},")
    L.append("};")
    L.append("")
    L.append("#endif // PLAY469_STEMPEL_DATA_H")
    text = "\n".join(L) + "\n"
    return text


def gen_js(data):
    body = json.dumps(data, ensure_ascii=False, indent=2)
    return ("// stempel_story_data.js - erzeugt von gen_stempel.py aus "
            "stempel_story.json.\n"
            "// Nicht von Hand aendern, Quelle ist die JSON.\n"
            "export const STEMPEL_STORY = " + body + ";\n")


def main(argv):
    check = "--check" in argv[1:]
    try:
        with open(STORY_JSON, "r", encoding="utf-8") as fh:
            data = json.load(fh)
    except (OSError, ValueError) as exc:
        sys.stderr.write("FEHLER: stempel_story.json nicht lesbar: %s\n" % exc)
        return 2
    errors = validate(data)
    if errors:
        for e in errors:
            sys.stderr.write("FEHLER: %s\n" % e)
        return 2
    cpp_bytes = gen_cpp(data).encode("ascii").replace(b"\n", b"\r\n")
    js_bytes = gen_js(data).encode("utf-8")
    if check:
        rc = 0
        for path, want in ((CPP_OUT, cpp_bytes), (JS_OUT, js_bytes)):
            try:
                with open(path, "rb") as fh:
                    have = fh.read()
            except OSError:
                sys.stderr.write("FEHLER: %s fehlt (Generator laufen lassen)\n" % path)
                rc = 1
                continue
            if have != want:
                sys.stderr.write("FEHLER: %s weicht vom Generatorergebnis ab\n" % path)
                rc = 1
        if rc == 0:
            print("OK: beide erzeugten Dateien entsprechen stempel_story.json")
        return rc
    web_dir = os.path.dirname(JS_OUT)
    if not os.path.isdir(web_dir):
        os.makedirs(web_dir)
    with open(CPP_OUT, "wb") as fh:
        fh.write(cpp_bytes)
    with open(JS_OUT, "wb") as fh:
        fh.write(js_bytes)
    print("geschrieben: %s (%d Bytes)" % (CPP_OUT, len(cpp_bytes)))
    print("geschrieben: %s (%d Bytes)" % (JS_OUT, len(js_bytes)))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
