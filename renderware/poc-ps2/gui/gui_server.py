#!/usr/bin/env python3
"""Werkzeug-Fenster-Server fuer den PS2/RenderWare-Testraum.

Nur stdlib, bindet ausschliesslich an 127.0.0.1 (kein Netz nach aussen).
GET  /            -> gui/fortschritt.html (Live Studio v10)
GET  /index.html  -> Szenen-Editor (Plan + Auswahl + Muster-Vorschau)
GET  /fortschritt.html -> Dia-Show: Raumplan, Emulator, Texturen, Stand
GET  /api/scene   -> aktuelle Szene (scene.json neben main_ps2.cpp)
GET  /api/status  -> Build-/Emulator-Stand fuer die Fortschritts-Ansicht
GET  /api/dashboard -> Management-Dashboard: liest bei jedem Abruf
                     Auftragsstand, Szene (roh), Dorf, Audio und
                     Artefakt-Zeitstaende frisch von der Platte.
                     Nur lesend, keine erfundenen Prozentwerte ausser
                     dem benannten Gesamtfortschritt aus den Aufgaben.
GET  /api/emulator.png -> frisches Emulator-Fensterbild, sonst Standbild
GET  /api/system    -> echte VPS-Systemdaten (Last, RAM, Platte; nur lesend)
GET  /api/screenshots -> Spiel-Screenshots (*.png direkt in poc-ps2/)
GET  /api/shot?name=<datei.png> -> ein Screenshot (strikt geprueft)
GET  /api/live/<datei> -> HLS-Playlist/Segmente vom lokalen Medien-Server
                     (echter Live-Strom, nur ueber diese GUI)
GET  /api/download/<iso|chd|elf|zip> -> Artefakt streamen (Whitelist)
HEAD /api/download/<iso|chd|elf|zip> -> wie GET, ohne Koerper (200 mit
                     Content-Length, Content-Disposition und
                     X-Artifact-SHA256; fuer Download-Manager und Pruefung)
HEAD /api/dashboard -> wie GET /api/dashboard, ohne Koerper (200)
POST /api/scene   -> validiert, schreibt scene.json und erzeugt daraus
                     scene_tweaks.h fuer den naechsten PS2-Build.
Studio (Ansicht in fortschritt.html, Datei studio.js):
GET  /api/village -> Dorfwelt Hesepe (village.json, validiert)
POST /api/village -> schreibt village.json + village_data.h (Backup)
GET  /api/hesepe-map -> 1:1-Karte Bramsche-Hesepe (hesepe_map_data.json,
                     frisch gelesen, nur lesend; ohne die Datei ein
                     Fallback aus village.json, Kennung im Feld source).
                     Studio v8: Pass-3-Schichten namedPois (11 benannte
                     POIs), hecken, stichkanal, wirtschaftswege und
                     kanalLinien werden aus den Typ-/Kind-Codes der
                     1:1-Datei abgeleitet und mitgeliefert.
GET  /api/release-health -> Build-/Artefakt-Stand (nur lesend):
                     Existenz, Groesse und Zeitstempel von
                     poc_ps2.elf/.iso/.chd/.zip, scripts.lua und
                     hesepe_map_data.json plus die letzten fuenf
                     Arbeitsprotokoll-Eintraege aus AUFTRAGSSTAND.md.
                     Keine Geheimnisse, keine absoluten Pfade.
GET  /api/qa-proofs -> Studio v12 Dual-QA: QA-Sichtpruefung, nur lesend.
                     Listet ausschliesslich whitelisted PNGs
                     (*_contact.png, *_preview.png, qa_*.png) aus
                     _preview/ und run/ (strikte Namens-Regex, realpath
                     im erlaubten Ordner) plus bereinigte Kennzahlen aus
                     qa_report.json (Standard) und qa_night_report.json
                     (Nacht/Fotomodus). Optionaler Modus-Filter
                     ?modus=standard|nacht (tag = standard).
GET  /api/qa-proof-img?dir=preview|run&name=<datei.png>[&modus=...]
                     -> ein QA-Bild (strikt geprueft: 400 bei falschem
                     dir/Modus, 403 bei Traversal/Nicht-Whitelist oder
                     Modus-Mismatch, 404 wenn nicht da).
GET  /api/proportions -> Studio v15: 1:1-Proportions-Telemetrie
                     (Dual-Plattform), nur lesend. Das bestehende
                     PS2-Feld bleibt abwaertskompatibel (dynamisch
                     tools/audit_ps2_proportions.py unter
                     renderware/poc-ps2/, sonst eingebauter Fallback
                     auf main_ps2.cpp und die Prop-Header). Neu das
                     Feld web_proportions: node
                     tools/audit_web_proportions.mjs --root <Wurzel>
                     --json (8 s Zeitgrenze, fester Befehlsaufbau ohne
                     Shell, Fallback auf src/main.js und
                     src/hesepe_world.js) mit pass_count, warn_count,
                     fail_count, status und checks[]. Plus
                     dual_verdict: PASS nur, wenn PS2 und Web 3D
                     beide PASS sind (PS2-Auditor 17/17, Web 18/18;
                     ps2_status_text/web_status_text als
                     "PASS (17/17)" bzw. "PASS (18/18)"). Dazu
                     scale_landmarks: kompakte 1:1-Hoehenmarken fuer
                     den visuellen Hoehenvergleich (Spieler 1,75 m
                     bis St.-Martin-Kirche 25,7-26,3 m). JSON je
                     Pruefung: Ist (m), Soll, PASS/WARN/FAIL, Ampel
                     gruen/gelb/rot plus Gesamtstatus. Referenz:
                     Spieler 1,75 m, Bulli 2,15 m.
GET  /api/ps2-modules -> Studio v19: PS2-Modul- & Grafik-Pfeiler-Matrix
                     (60 Pfeiler: PS2-Header plus Web-3D-Erkennung
                     vorhanden/geplant je Pfeiler), nur lesend. Listet
                     per sicherem glob ausschliesslich gta_*.h- und
                     hesepe_*.h-Dateien direkt in poc-ps2/ (keine
                     Unterverzeichnisse) mit Groesse, Zeilenzahl,
                     Live-Status (aktiv/vorhanden/bereit),
                     Box-Aufruf-Budget (addBox) je Modul und
                     Pfeiler-Gruppierung plus dem
                     textures_embedded_v2.h-Status (Texturen v3).
GET  /api/pillars    -> wie /api/ps2-modules (Kurzname, Studio v19).
GET  /api/perf-budget -> Studio v19: PS2 50-FPS- & Box-Budget (nur lesend):
                     echtes MAX_CPU_BOXES-Limit aus main_ps2.cpp
                     (24576), Spatial-Turbo-Status mit Version
                     spatial_turbo_version (0 = aus, 1 = 16x16-
                     Raumgitter v1, 2 = Frustum-Cell-Culling &
                     Large-Precheck v2, sobald Frustum-Marker/
                     Funktionen in gta_ps2_box_spatial_turbo.h
                     oder main_ps2.cpp stehen) und Label
                     INAKTIV / TURBO v1 AKTIV / TURBO v2 FRUSTUM
                     (aktiv nur bei #include von
                     gta_ps2_box_spatial_turbo.h in main_ps2.cpp),
                     R17-Disc-Pack-Erkennung pak_window_boxes
                     (PAK_BOX_WIN_START in main_ps2.cpp) und
                     pak_ambient_ready (pakAmbBuf und
                     pakDirOff[512] in main_ps2.cpp; ehrlich falsch,
                     wenn die Marker fehlen),
                     Meilenstein-Fortschritt als
                     milestone_progress_pct (Anteil der aktiven
                     Pfeiler von 60, in Prozent), Zaehler der
                     aktiven PS2-Grafik-Header (gta_ps2_gfx_*.h),
                     statische addBox-Aufrufe gegen das Limit mit
                     Reserve sowie das PAL-50-FPS-Ziel (20,0 ms je
                     Bild). Auch HEAD.
GET  /api/textures -> CC0-Texturen in textures-cc0/ (nur *.png oben)
GET  /api/texture?name=... -> eine CC0-Textur (strikt geprueft)
GET  /api/lua-config -> CFG + MISSIONEN aus scripts.lua geparst
POST /api/lua-config -> Werte chirurgisch in scripts.lua zurueck (Backup)
GET  /api/assets-catalog -> 3D-Modelle, Schilder und v2-CC0-Texturen
                     live aus den eingebetteten Dateien und
                     textures-cc0/ gelesen (nur lesend)
GET  /api/lua-blocks -> Regel-Bloecke aus scripts.lua (Baukasten-Katalog)
POST /api/lua-blocks -> Bloecke validiert in scripts.lua schreiben (Backup)
POST /api/lua-blocks/simulate -> Testlauf der Bloecke ohne Spielstart
                     (nur lesend, keine Datei wird veraendert)
GET  /api/mesh-geometry?name=... -> Ecken/Dreiecke/Farben eines 3D-Meshes
GET  /api/lua -> wie /api/lua-config (Kurzname)
POST /api/studio/build -> fester Build (all|iso), Single-Flight, sonst 409
GET  /api/studio/build-status -> Laufstand + Log der letzten Build-Runde
Start:  python3 gui_server.py   (Port 4174, env GUI_PORT)
Dann:   http://127.0.0.1:4174/  und nach dem Speichern ../build.sh
"""
import glob
import hashlib
import http.client
import json
import math
import os
import re
import shutil
import subprocess
import threading
import time
from datetime import datetime, timezone
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from urllib.parse import parse_qs, quote, urlsplit

HERE = Path(__file__).resolve().parent
POC = HERE.parent
# Studio v14: Repo-Wurzel (zwei Ebenen ueber poc-ps2/) fuer den
# Web-3D-Proportionswaechter tools/audit_web_proportions.mjs und die
# Web-Quellen src/main.js bzw. src/hesepe_world.js. Alle Pfade sind
# fest aus dieser Datei abgeleitet; Nutzereingaben kommen nie in
# einen Befehl oder Dateipfad (kein Shell-Aufruf, feste Argumente).
REPO_ROOT = POC.parent.parent
WEB_PROPORTIONS_AUDIT_FILE = REPO_ROOT / "tools" / "audit_web_proportions.mjs"
WEB_SRC_MAIN_FILE = REPO_ROOT / "src" / "main.js"
WEB_SRC_HESEPE_FILE = REPO_ROOT / "src" / "hesepe_world.js"
WEB_PROPORTIONS_TIMEOUT_S = 8
SCENE_FILE = POC / "scene.json"
HEADER_FILE = POC / "scene_tweaks.h"
ELF_FILE = POC / "poc_ps2.elf"
LIVE_FRAME = HERE / ".live-frame.png"
STILL_FRAME = POC / "screenshot-start.png"
LIVE_MAX_AGE = 120  # Sekunden; aeltere Bilder gelten als Standbild
RENDERER_STATE = HERE / ".renderer.state"
# PCSX2-Log des Emulator-Hosts (wird beim Verify-Lauf geschrieben).
EMULOG_CANDIDATES = [
    "/tmp/poc-ps2-verify-home/.config/PCSX2/logs/emulog.txt",
    "/tmp/asylheim-live/pcsx2.log",
]
# Echter Live-Strom: HLS vom lokalen Medien-Server (127.0.0.1:8888),
# nur ueber diese GUI ausgeliefert (Route /api/live/...). Der
# Medien-Server selbst ist nie direkt nach aussen erreichbar.
LIVE_UPSTREAM = ("127.0.0.1", 8888)
LIVE_PATH = "/live/asylheim"
_live_cookie = []  # Cookie des Medien-Servers (einmalige Pruefung)

# Dashboard-Quellen (alle nur gelesen, bei jedem Abruf frisch).
AUFTRAGSSTAND_FILE = POC / "AUFTRAGSSTAND.md"
VILLAGE_FILE = POC / "village.json"
# Studio v7: echte 1:1-Karte Bramsche-Hesepe (nur lesend, bei jedem Abruf
# frisch von der Platte). Fehlt die Datei, liefert /api/hesepe-map einen
# Fallback aus der validierten Dorfwelt (village.json).
HESEPE_MAP_FILE = POC / "hesepe_map_data.json"
HESEPE_MAP_MAX_BYTES = 2 * 1024 * 1024
# Studio v8: Release-Gesundheit (nur lesend, feste Dateinamen in poc-ps2/,
# keine Pfade aus der Anfrage). Je Eintrag: (Dateiname, Anzeige-Name, Kind).
RELEASE_FILES = [
    ("poc_ps2.elf", "PS2-Build (ELF)", "elf"),
    ("poc_ps2.iso", "Disc-Datei (ISO)", "iso"),
    ("poc_ps2.chd", "CHD-Datei", "chd"),
    ("poc_ps2.zip", "ZIP-Paket", "zip"),
    ("scripts.lua", "Spielregeln (scripts.lua)", None),
    ("hesepe_map_data.json", "1:1-Karte Bramsche-Hesepe", None),
]
# Studio v9: PS2-QA-Sichtpruefung (nur lesend). Erlaubt sind nur die
# zwei festen QA-Ordner unter poc-ps2/ und nur PNG-Dateinamen mit
# strikt gepruefter Form: *_contact.png, *_preview.png oder qa_*.png.
# Jeder angefragte Name muss die Regex unten voll erfuellen (kein
# Slash, kein Backslash, keine ..) und der aufgeloeste Pfad
# (realpath, folgt Symlinks) muss direkt im erlaubten Ordner liegen.
# So kommt kein Aufrufer aus _preview/ oder run/ heraus -- keine
# Geheimdateien, keine fremden Verzeichnisse, kein Path-Traversal.
QA_DIRS = {"preview": POC / "_preview", "run": POC / "run"}
QA_NAME_RE = re.compile(r"^[A-Za-z0-9_.-]+\.png$")
QA_REPORT_NAME = "qa_report.json"
# Studio v11: Nacht-/Fotomodus-Kennzahlen (gleiche strikte Pruefung
# und gleiche bereinigte Feld-Whitelist wie der Standard-Report).
QA_NIGHT_REPORT_NAME = "qa_night_report.json"
QA_MODI = ("standard", "nacht")
QA_REPORT_MAX_BYTES = 1024 * 1024
QA_IMG_MAX_BYTES = 100 * 1024 * 1024
QA_PNG_MAGIC = b"\x89PNG\r\n\x1a\n"
ARTIFACTS = [
    ("PS2-Build (ELF)", ELF_FILE),
    ("Disc-Datei (ISO)", POC / "poc_ps2.iso"),
    ("CHD-Datei", POC / "poc_ps2.chd"),
    ("ZIP-Paket", POC / "poc_ps2.zip"),
]
PATTERN_NAMES = ["Einfach", "Karo", "Streifen", "Bretter", "Stein", "Rauten"]
AUDIO_MANIFEST = POC / "audio_src" / "MANIFEST.md"
AUDIO_WAV_DIR = POC / "audio_src" / "wav"
AUDIO_OUT_DIR = POC / "audio_src" / "out"

# Studio: Download-Hub (strikte Whitelist Kind -> Datei + Downloadname).
DOWNLOADS = {
    "iso": (POC / "poc_ps2.iso", "exkremente-im-asylheim-ps2.iso"),
    "chd": (POC / "poc_ps2.chd", "exkremente-im-asylheim-ps2.chd"),
    "elf": (POC / "poc_ps2.elf", "exkremente-im-asylheim-ps2.elf"),
    "zip": (POC / "poc_ps2.zip", "exkremente-im-asylheim-ps2.zip"),
}
DOWNLOAD_KIND_BY_FILE = {v[0].name: k for k, v in DOWNLOADS.items()}
# Studio: Dorfwelt, CC0-Texturen, Lua-Regeln, Sicherungen.
VILLAGE_HEADER_FILE = POC / "village_data.h"
TEX_DIR = POC / "textures-cc0"
LUA_FILE = POC / "scripts.lua"
# Eingebettete Spielinhalte fuer den Asset-Katalog (nur gelesen).
MESHES_FILE = POC / "meshes_embedded.h"
SIGNS_FILE = POC / "signs_embedded.h"
TEXTURES_V2_FILE = POC / "textures_embedded_v2.h"
# Engine-Quellen fuer die Telemetrie-Karte (nur gelesen, ehrlich erkannt).
MAKEFILE_FILE = POC / "Makefile"
AUDIO_V2_FILE = POC / "audio_sfx_v2.h"
FONT_FILE = POC / "font_embedded.h"
TELEFON_FILE = POC / "telefon_pcm.h"
MAIN_FILE = POC / "main_ps2.cpp"
if os.name == "nt":
    STUDIO_BACKUP_DIR = HERE / ".studio-backups"
else:
    STUDIO_BACKUP_DIR = Path("/tmp/gui-studio-backups")
BUILD_SCRIPTS_ALL = ["build.sh", "make_iso.sh", "make_chd.sh"]
BUILD_SCRIPTS_ISO = ["make_iso.sh", "make_chd.sh"]

# Reihenfolge wie in main_ps2.cpp (Boden zuerst, dann die 9 Zonen).
DEFAULTS = [
    {"id": "boden", "name": "Boden", "x": 0.0, "y": 0.0, "z0": -0.16,
     "w": 28.4, "d": 16.4, "h": 0.16, "r": 185, "g": 176, "b": 155,
     "r2": 150, "g2": 140, "b2": 120, "pattern": 0},
    {"id": "schlaf", "name": "Schlafzimmer", "x": -8.5, "y": 4.0, "z0": 0.0,
     "w": 11.0, "d": 7.0, "h": 0.05, "r": 147, "g": 164, "b": 135,
     "r2": 110, "g2": 130, "b2": 100, "pattern": 0},
    {"id": "kueche", "name": "Kueche", "x": 8.5, "y": 4.5, "z0": 0.0,
     "w": 9.0, "d": 6.0, "h": 0.07, "r": 217, "g": 164, "b": 65,
     "r2": 180, "g2": 130, "b2": 45, "pattern": 0},
    {"id": "duschen", "name": "Duschen", "x": 11.0, "y": 0.5, "z0": 0.0,
     "w": 6.0, "d": 8.0, "h": 0.09, "r": 159, "g": 198, "b": 201,
     "r2": 120, "g2": 165, "b2": 170, "pattern": 0},
    {"id": "beratung", "name": "Beratung", "x": 9.0, "y": -4.5, "z0": 0.0,
     "w": 8.0, "d": 6.0, "h": 0.11, "r": 168, "g": 184, "b": 160,
     "r2": 130, "g2": 150, "b2": 125, "pattern": 0},
    {"id": "polizei", "name": "Polizeibuero", "x": -11.0, "y": -5.0, "z0": 0.0,
     "w": 6.0, "d": 6.0, "h": 0.13, "r": 176, "g": 141, "b": 122,
     "r2": 140, "g2": 110, "b2": 95, "pattern": 0},
    {"id": "eingang", "name": "Eingang", "x": 0.0, "y": -7.5, "z0": 0.0,
     "w": 4.4, "d": 1.2, "h": 0.04, "r": 199, "g": 186, "b": 150,
     "r2": 160, "g2": 150, "b2": 125, "pattern": 4},
    {"id": "anmeldung", "name": "Anmeldung", "x": -8.0, "y": -4.5, "z0": 0.0,
     "w": 6.0, "d": 4.0, "h": 0.15, "r": 150, "g": 170, "b": 160,
     "r2": 110, "g2": 135, "b2": 125, "pattern": 0},
    {"id": "warten", "name": "Warten", "x": -1.5, "y": -5.9, "z0": 0.0,
     "w": 8.0, "d": 2.0, "h": 0.17, "r": 165, "g": 175, "b": 190,
     "r2": 125, "g2": 135, "b2": 155, "pattern": 2},
    {"id": "werkstatt", "name": "Werkstatt", "x": 0.8, "y": 6.0, "z0": 0.0,
     "w": 5.0, "d": 3.4, "h": 0.19, "r": 178, "g": 140, "b": 95,
     "r2": 140, "g2": 105, "b2": 70, "pattern": 3},
]
RANGES = {"x": (-30, 30), "y": (-25, 25), "z0": (-1, 1), "w": (0.5, 40),
          "d": (0.5, 40), "h": (0.02, 1.0)}
COLORS = ("r", "g", "b", "r2", "g2", "b2")
# Live-Szene (scene.json) hat 11 Elemente: die Synagoge kam als eigene
# Zone dazu (Reihenfolge wie in scene.json). Die alte Fassung mit 10
# Elementen bleibt gueltig, damit der bisherige Editor weiter laeuft.
SYNAGOGE_DEFAULT = {"id": "synagoge", "name": "Synagoge", "x": 9.5,
                    "y": -9.9, "z0": 0.0, "w": 5.0, "d": 3.6, "h": 0.21,
                    "r": 66, "g": 84, "b": 124, "r2": 198, "g2": 152,
                    "b": 64, "pattern": 5}
DEFAULTS11 = DEFAULTS[:9] + [SYNAGOGE_DEFAULT] + DEFAULTS[9:]


def _texture_files():
    """Echte CC0-PNGs direkt in textures-cc0/ (nicht rekursiv)."""
    out = []
    try:
        if TEX_DIR.is_dir():
            out = sorted(p for p in TEX_DIR.glob("*.png") if p.is_file())
    except Exception:
        out = []
    return out


def _texture_name_set():
    return {p.name for p in _texture_files()}


def _clean_textur(value, wo):
    """Optionales Texturfeld: leer oder genau eine gelistete CC0-PNG."""
    if value is None:
        return ""
    if not isinstance(value, str):
        raise ValueError(f"{wo}: Textur muss ein Dateiname sein.")
    t = value.strip()
    if not t:
        return ""
    if (t != Path(t).name or "/" in t or "\\" in t or ".." in t
            or t.startswith(".") or Path(t).suffix != ".png"
            or t not in _texture_name_set()):
        raise ValueError(f"{wo}: Textur '{t}' ist nicht in textures-cc0/ gelistet.")
    return t


def validate(data):
    els = data.get("elements") if isinstance(data, dict) else None
    if not isinstance(els, list) or len(els) not in (len(DEFAULTS), len(DEFAULTS11)):
        raise ValueError("Szene muss 10 Elemente (alt, ohne Synagoge) oder "
                         "11 Elemente (mit Synagoge) haben.")
    wants = DEFAULTS if len(els) == len(DEFAULTS) else DEFAULTS11
    out = []
    for want, got in zip(wants, els):
        if not isinstance(got, dict) or got.get("id") != want["id"]:
            raise ValueError(f"Reihenfolge/ID falsch, erwartet: {want['id']}")
        el = {"id": want["id"], "name": want["name"]}
        for k, (lo, hi) in RANGES.items():
            v = float(got[k])
            if not math.isfinite(v) or not lo <= v <= hi:
                raise ValueError(f"{want['name']}: {k}={v} ausserhalb {lo}..{hi}")
            el[k] = round(v, 2)
        for k in COLORS:
            v = int(got[k])
            if not 0 <= v <= 255:
                raise ValueError(f"{want['name']}: {k}={v} ausserhalb 0..255")
            el[k] = v
        p = int(got["pattern"])
        if not 0 <= p <= 5:
            raise ValueError(f"{want['name']}: Muster {p} ungueltig (0..5)")
        el["pattern"] = p
        textur = _clean_textur(got.get("textur", ""), want["name"])
        if textur:
            el["textur"] = textur
        out.append(el)
    return {"elements": out}


def f2(v):
    return f"{v:.2f}f"


def render_header(scene):
    els = scene["elements"]
    def row(e):
        return ('    {%s, %s, %s, %s, %s, %s, %s, %d, %d, %d, %d, %d, %d, %d},'
                % (json.dumps(e["id"]), f2(e["x"]), f2(e["y"]), f2(e["z0"]),
                   f2(e["w"]), f2(e["d"]), f2(e["h"]), e["r"], e["g"], e["b"],
                   e["r2"], e["g2"], e["b2"], e["pattern"]))
    floor = els[0]
    lines = [
        "// Erzeugt von gui/gui_server.py aus scene.json. Nicht von Hand aendern:",
        "// GUI oeffnen, aendern, speichern, dann neu bauen (../build.sh).",
        "// Muster: 0 einfach, 1 Karo, 2 Streifen, 3 Bretter, 4 Stein, 5 Rauten.",
        "#ifndef ASYLHEIM_SCENE_TWEAKS_H", "#define ASYLHEIM_SCENE_TWEAKS_H", "",
        "struct ZoneTweak {",
        "    const char *id;",
        "    float x, y, z0, w, d, h;",
        "    int r, g, b, r2, g2, b2, pattern;",
        "};", "",
        'static const ZoneTweak kFloorTweak = {"boden", %s, %s, %s, %s, %s, %s, %d, %d, %d, %d, %d, %d, %d};'
        % (f2(floor["x"]), f2(floor["y"]), f2(floor["z0"]), f2(floor["w"]),
           f2(floor["d"]), f2(floor["h"]), floor["r"], floor["g"], floor["b"],
           floor["r2"], floor["g2"], floor["b2"], floor["pattern"]),
        "static const ZoneTweak kZoneTweaks[] = {",
        *[row(e) for e in els[1:]],
        "};",
        "static const int kNumZoneTweaks = %d;" % (len(els) - 1),
        "", "#endif // ASYLHEIM_SCENE_TWEAKS_H",
        "",
    ]
    return "\n".join(lines)


def save(scene):
    tmp = SCENE_FILE.with_suffix(".json.tmp")
    tmp.write_text(json.dumps(scene, indent=2) + "\n", encoding="utf-8")
    tmp.replace(SCENE_FILE)
    tmp_h = HEADER_FILE.with_suffix(".h.tmp")
    tmp_h.write_text(render_header(scene), encoding="utf-8")
    tmp_h.replace(HEADER_FILE)


def load():
    if SCENE_FILE.exists():
        try:
            return validate(json.loads(SCENE_FILE.read_text(encoding="utf-8")))
        except Exception:
            pass
    return validate({"elements": DEFAULTS11})


# ---------------- Studio: Hash, Sicherungen, Dorfwelt ----------------
_SHA_CACHE = {}


def _sha256(path):
    """SHA-256 einer Datei, gecacht nach (Pfad, mtime_ns, Groesse)."""
    try:
        st = path.stat()
    except Exception:
        return None
    key = (str(path), st.st_mtime_ns, st.st_size)
    if key in _SHA_CACHE:
        return _SHA_CACHE[key]
    h = hashlib.sha256()
    try:
        with open(path, "rb") as fh:
            while True:
                chunk = fh.read(262144)
                if not chunk:
                    break
                h.update(chunk)
    except Exception:
        return None
    digest = h.hexdigest()
    if len(_SHA_CACHE) > 32:
        _SHA_CACHE.clear()
    _SHA_CACHE[key] = digest
    return digest


def _backup_files(paths):
    """Kopien der genannten Dateien nach /tmp/gui-studio-backups/."""
    names = []
    try:
        STUDIO_BACKUP_DIR.mkdir(parents=True, exist_ok=True)
        ts = datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%SZ")
        for p in paths:
            if p.is_file():
                dest = STUDIO_BACKUP_DIR / f"{p.stem}.{ts}{p.suffix}"
                shutil.copyfile(p, dest)
                names.append(dest.name)
    except Exception:
        pass
    return names


def _num2(v, wo, lo, hi):
    f = float(v)
    if not math.isfinite(f) or not lo <= f <= hi:
        raise ValueError(f"{wo}: Wert {v} ausserhalb {lo}..{hi}")
    f = round(f, 2)
    return int(f) if f == int(f) else f


def _color3(v, wo):
    if not isinstance(v, (list, tuple)) or len(v) != 3:
        raise ValueError(f"{wo}: Farbe muss [r, g, b] sein.")
    out = []
    for x in v:
        n = int(x)
        if not 0 <= n <= 255:
            raise ValueError(f"{wo}: Farbwert {x} ausserhalb 0..255")
        out.append(n)
    return out


def _point2(v, wo):
    if not isinstance(v, (list, tuple)) or len(v) != 2:
        raise ValueError(f"{wo}: Punkt muss [x, y] sein.")
    return [_num2(v[0], wo, -100, 100), _num2(v[1], wo, -100, 100)]


STRASSEN_IDS = ["torweg", "hauptstrasse", "gehweg_nord", "gehweg_sued"]
STRASSEN_NAMEN = {
    "torweg": "Weg Tor zum Dorfzentrum (Im-Rehhagen-Anteil)",
    "hauptstrasse": "Ost-West-Strasse Dorfzentrum (Haupt-/Ostland-Anteil)",
    "gehweg_nord": "Gehweg Nordseite",
    "gehweg_sued": "Gehweg Suedseite",
}
TYP_NACH_NAME = {"bank": 0, "baumarkt": 1, "markt": 2, "tankstelle": 3,
                "haus": 4}
TYP_NAME = {v: k for k, v in TYP_NACH_NAME.items()}
NPC_NACH_NAME = {"": -1, "BERATER": 6, "VERKAEUFER": 7, "KASSIERER": 8,
                 "TANKWART": 9}
# Schildfarben je Typ (nur Ersatz, wenn der alte Header keine hat).
AKZENT_NACH_TYP = {0: (198, 152, 64), 1: (178, 58, 46), 2: (70, 150, 80),
                   3: (220, 120, 40), 4: (150, 95, 78)}
VILLAGE_HINWEIS = (
    "Datenquelle der Dorfwelt Hesepe. Die PS2-ELF liest dieselben Werte "
    "als Tabelle aus village_data.h (wird beim Speichern aus dieser Datei "
    "erzeugt). Neues Gebaeude = neue Zeile in beiden Dateien plus "
    "Einrichtungsfall in main_ps2.cpp. Koordinaten: x Ost, y Nord "
    "(Sued ist negativ), Meter im Spielmassstab (Weg Heim-Dorfzentrum "
    "verkuerzt, siehe QUELLEN_UND_LUECKEN_DORF_HESEPE.md).")
# Kanonische Reihenfolge + Auslieferungswerte wie village.json (Stand).
# Live Studio v4: alle 37 Gebaeude der aktuellen village.json
# (inkl. haus7-haus30, Kirche, Schule, Bahnhof und Ringstrassen).
GEBAEUDE_IDS = ["bank", "baumarkt", "markt", "tankstelle",
                "haus1", "haus2", "haus3", "haus4", "haus5", "haus6",
                "haus7", "haus8", "haus9", "haus10", "haus11", "kirche",
                "haus12", "haus13", "haus14", "haus15", "haus16",
                "schule", "bahnhof",
                "haus17", "haus18", "haus19", "haus20", "haus21", "haus22",
                "haus23", "haus24", "haus25", "haus26", "haus27", "haus28",
                "haus29", "haus30"]
VILLAGE_DEFAULT = {
    "hinweis": VILLAGE_HINWEIS,
    "strassen": [
        {"id": "torweg", "name": STRASSEN_NAMEN["torweg"], "x": 0, "y": -27,
         "w": 3.6, "d": 10},
        {"id": "hauptstrasse", "name": STRASSEN_NAMEN["hauptstrasse"],
         "x": 0, "y": -32, "w": 76, "d": 5},
        {"id": "gehweg_nord", "name": STRASSEN_NAMEN["gehweg_nord"],
         "x": 0, "y": -29.2, "w": 76, "d": 1.2},
        {"id": "gehweg_sued", "name": STRASSEN_NAMEN["gehweg_sued"],
         "x": 0, "y": -34.8, "w": 76, "d": 1.2},
    ],
    "gebaeude": [
        {"id": "bank", "typ": "bank", "name": "Bankfiliale", "x": -19,
         "y": -40, "w": 12, "d": 7, "tuer": "nord", "farbe": [205, 198, 178],
         "ansprechperson": "BERATER", "kaufpunkt": [-19, -40.7],
         "person": [-19, -42.9]},
        {"id": "baumarkt", "typ": "baumarkt", "name": "Baumarkt", "x": -5.5,
         "y": -40.5, "w": 13, "d": 8, "tuer": "nord",
         "farbe": [196, 188, 168], "ansprechperson": "VERKAEUFER",
         "kaufpunkt": [-2, -41.8], "person": [-2, -44.1]},
        {"id": "markt", "typ": "markt", "name": "Nahversorger", "x": 8,
         "y": -40, "w": 12, "d": 7, "tuer": "nord", "farbe": [210, 204, 186],
         "ansprechperson": "KASSIERER", "kaufpunkt": [11, -41.4],
         "person": [11, -43.3]},
        {"id": "tankstelle", "typ": "tankstelle", "name": "Tankstelle",
         "x": 20, "y": -25.1, "w": 10, "d": 6, "tuer": "sued",
         "farbe": [215, 210, 196], "ansprechperson": "TANKWART",
         "kaufpunkt": [20, -25.2], "person": [20, -23]},
    ] + [
        {"id": f"haus{i}", "typ": "haus", "name": "Wohnhaus", "x": x,
         "y": y, "w": w, "d": 6, "tuer": tuer, "farbe": farbe,
         "ansprechperson": "", "kaufpunkt": [0, 0], "person": [0, 0]}
        for i, x, y, w, tuer, farbe in [
            (1, -30, -39.5, 8, "nord", [214, 196, 168]),
            (2, -12, -49, 8, "nord", [196, 186, 166]),
            (3, 4, -49, 8, "nord", [212, 198, 178]),
            (4, 18.5, -39.5, 7, "nord", [200, 190, 172]),
            (5, -24, -24.5, 8, "sued", [208, 194, 176]),
            (6, 28, -39.5, 8, "nord", [202, 192, 170]),
            (7, -28, -49, 8, "nord", [206, 194, 172]),
            (8, -20, -49, 8, "nord", [198, 188, 168]),
            (9, 12, -49, 8, "nord", [210, 198, 176]),
            (10, 20, -49, 8, "nord", [202, 190, 170]),
            (11, 30, -49, 8, "nord", [214, 200, 178]),
            (12, 47, -39.5, 8, "nord", [204, 192, 172]),
            (13, 52, -39.5, 8, "nord", [200, 190, 170]),
            (14, 44, -24.5, 8, "sued", [208, 196, 174]),
            (15, 52, -24.5, 8, "sued", [202, 192, 170]),
            (16, -36, -24.5, 8, "sued", [212, 198, 176]),
            (17, -39, -39.5, 8, "nord", [214, 200, 176]),
            (18, -48, -39.5, 8, "nord", [198, 186, 166]),
            (19, 35.5, -39.5, 6, "nord", [206, 194, 172]),
            (20, -12, -24.5, 8, "sued", [200, 190, 170]),
            (21, 8, -24.5, 8, "sued", [212, 198, 176]),
            (22, 32, -24.5, 8, "sued", [198, 188, 168]),
            (23, -36, -49, 8, "nord", [208, 196, 174]),
            (24, -45, -49, 8, "nord", [214, 202, 180]),
            (25, -4, -49, 8, "nord", [202, 192, 170]),
        ]
    ] + [
        {"id": "kirche", "typ": "haus", "name": "Kirche Hesepe", "x": 40,
         "y": -49.5, "w": 9, "d": 11, "tuer": "nord",
         "farbe": [222, 214, 196], "ansprechperson": "",
         "kaufpunkt": [0, 0], "person": [0, 0]},
        {"id": "schule", "typ": "haus", "name": "Grundschule Hesepe",
         "x": -47, "y": -22.5, "w": 11, "d": 8, "tuer": "sued",
         "farbe": [226, 216, 192], "ansprechperson": "",
         "kaufpunkt": [0, 0], "person": [0, 0]},
        {"id": "bahnhof", "typ": "haus", "name": "Bahnhof Hesepe",
         "x": 50, "y": -58, "w": 10, "d": 6, "tuer": "nord",
         "farbe": [214, 206, 188], "ansprechperson": "",
         "kaufpunkt": [0, 0], "person": [0, 0]},
        {"id": "haus26", "typ": "haus", "name": "Wohnhaus Ringstrasse West",
         "x": -44, "y": -11.8, "w": 8, "d": 6, "tuer": "sued",
         "farbe": [206, 194, 172], "ansprechperson": "",
         "kaufpunkt": [0, 0], "person": [0, 0]},
        {"id": "haus27", "typ": "haus", "name": "Wohnhaus Ringstrasse West",
         "x": -36, "y": -11.8, "w": 8, "d": 6, "tuer": "sued",
         "farbe": [198, 188, 168], "ansprechperson": "",
         "kaufpunkt": [0, 0], "person": [0, 0]},
        {"id": "haus28", "typ": "haus", "name": "Wohnhaus Ringstrasse Ost",
         "x": 36, "y": -11.8, "w": 8, "d": 6, "tuer": "sued",
         "farbe": [210, 198, 176], "ansprechperson": "",
         "kaufpunkt": [0, 0], "person": [0, 0]},
        {"id": "haus29", "typ": "haus", "name": "Wohnhaus Ringstrasse Ost",
         "x": 44, "y": -11.8, "w": 8, "d": 6, "tuer": "sued",
         "farbe": [202, 192, 172], "ansprechperson": "",
         "kaufpunkt": [0, 0], "person": [0, 0]},
        {"id": "haus30", "typ": "haus", "name": "Wohnhaus Ringstrasse Ost",
         "x": 52, "y": -11.8, "w": 8, "d": 6, "tuer": "sued",
         "farbe": [214, 200, 178], "ansprechperson": "",
         "kaufpunkt": [0, 0], "person": [0, 0]},
    ],
}


def _name_text(v, wo, maxlen=60, pflicht=True):
    if not isinstance(v, str):
        raise ValueError(f"{wo}: Name muss Text sein.")
    t = v.strip()
    if pflicht and not t:
        raise ValueError(f"{wo}: Name fehlt.")
    if len(t) > maxlen:
        raise ValueError(f"{wo}: Name zu lang (max. {maxlen} Zeichen).")
    return t


def validate_village(data):
    if not isinstance(data, dict):
        raise ValueError("Dorfwelt muss ein Objekt sein.")
    strassen_in = data.get("strassen")
    gebaeude_in = data.get("gebaeude")
    if not isinstance(strassen_in, list) or not isinstance(gebaeude_in, list):
        raise ValueError("Dorfwelt braucht Listen 'strassen' und 'gebaeude'.")
    if sorted(str(s.get("id")) for s in strassen_in if isinstance(s, dict)) \
            != sorted(STRASSEN_IDS):
        raise ValueError("Strassen: genau diese Kennungen noetig: "
                         + ", ".join(STRASSEN_IDS) + ".")
    ids_in = [str(g.get("id")) for g in gebaeude_in if isinstance(g, dict)]
    if len(ids_in) != len(gebaeude_in):
        raise ValueError("Gebaeude: jeder Eintrag braucht eine Kennung.")
    if len(set(ids_in)) != len(ids_in):
        raise ValueError("Gebaeude: Kennungen doppelt.")
    unbekannt = [i for i in ids_in if i not in GEBAEUDE_IDS]
    if unbekannt:
        raise ValueError("Gebaeude: unbekannte Kennungen: "
                         + ", ".join(unbekannt) + ". Erlaubt: "
                         + ", ".join(GEBAEUDE_IDS) + ".")
    # Fehlende Gebaeude aus der aktuellen Datei ergaenzen: ein altes
    # Sende-Paket (nur die frueheren 10 Gebaeude) darf die 2026-12-14
    # hinzugefuegten Haeuser nie loeschen. Unbekannte Kennungen bleiben
    # oben strikt abgelehnt; Loeschen ist weiterhin nicht vorgesehen.
    by_id_g = {g["id"]: g for g in gebaeude_in}
    fehlt_g = [gid for gid in GEBAEUDE_IDS if gid not in by_id_g]
    if fehlt_g and VILLAGE_FILE.is_file():
        try:
            alt_dorf = json.loads(VILLAGE_FILE.read_text(encoding="utf-8"))
        except Exception:
            alt_dorf = None
        if isinstance(alt_dorf, dict):
            for g in alt_dorf.get("gebaeude") or []:
                if isinstance(g, dict) and g.get("id") in fehlt_g:
                    by_id_g[g["id"]] = g
            fehlt_g = [gid for gid in GEBAEUDE_IDS if gid not in by_id_g]
    if fehlt_g:
        raise ValueError("Gebaeude fehlen: " + ", ".join(fehlt_g) + ".")
    by_id_s = {s["id"]: s for s in strassen_in}
    strassen = []
    for sid in STRASSEN_IDS:
        s = by_id_s[sid]
        strassen.append({
            "id": sid,
            "name": _name_text(s.get("name") or STRASSEN_NAMEN[sid], sid, 80),
            "x": _num2(s["x"], sid, -80, 80), "y": _num2(s["y"], sid, -90, 40),
            "w": _num2(s["w"], sid, 0.5, 120), "d": _num2(s["d"], sid, 0.5, 120),
        })
    gebaeude = []
    for gid in GEBAEUDE_IDS:
        g = by_id_g[gid]
        typ = str(g.get("typ", "")).strip().lower()
        if typ not in TYP_NACH_NAME:
            raise ValueError(f"{gid}: Typ '{typ}' ungueltig "
                             "(bank, baumarkt, markt, tankstelle, haus).")
        tuer = str(g.get("tuer", "")).strip().lower()
        if tuer not in ("nord", "sued"):
            raise ValueError(f"{gid}: Tuer muss 'nord' oder 'sued' sein.")
        person = str(g.get("ansprechperson", "") or "").strip().upper()
        if person not in NPC_NACH_NAME:
            raise ValueError(f"{gid}: Ansprechperson '{person}' ungueltig "
                             "(leer, BERATER, VERKAEUFER, KASSIERER, TANKWART).")
        el = {
            "id": gid, "typ": typ,
            "name": _name_text(g.get("name"), gid, 40),
            "x": _num2(g["x"], gid, -80, 80), "y": _num2(g["y"], gid, -90, 40),
            "w": _num2(g["w"], gid, 0.5, 40), "d": _num2(g["d"], gid, 0.5, 40),
            "tuer": tuer, "farbe": _color3(g.get("farbe"), gid),
            "ansprechperson": person,
            "kaufpunkt": _point2(g.get("kaufpunkt"), gid + " Kaufpunkt"),
            "person": _point2(g.get("person"), gid + " Person"),
        }
        textur = _clean_textur(g.get("textur", ""), gid)
        if textur:
            el["textur"] = textur
        gebaeude.append(el)
    hinweis = VILLAGE_HINWEIS
    try:
        if VILLAGE_FILE.is_file():
            alt = json.loads(VILLAGE_FILE.read_text(encoding="utf-8"))
            if isinstance(alt, dict) and isinstance(alt.get("hinweis"), str) \
                    and alt["hinweis"].strip():
                hinweis = alt["hinweis"]
            elif isinstance(data.get("hinweis"), str) and data["hinweis"].strip():
                hinweis = data["hinweis"].strip()[:600]
    except Exception:
        pass
    return {"hinweis": hinweis, "strassen": strassen, "gebaeude": gebaeude}


def _f1(v):
    return f"{float(v):5.1f}f"


def _f1w(v):
    # Breite im bestehenden Header enger ausgerichtet als x/y.
    return f"{float(v):4.1f}f"


def _f1d(v):
    # Tiefe im bestehenden Header ohne Fuellung.
    return f"{float(v):.1f}f"


def _akzente_aus_header():
    """Schildfarben (sr, sg, sb) je Gebaeude-Kennung aus dem alten
    Header lesen: village.json fuehrt sie nicht, also bleiben sie beim
    Neugenerieren erhalten statt verloren zu gehen."""
    out = {}
    try:
        text = VILLAGE_HEADER_FILE.read_text(encoding="utf-8")
    except Exception:
        return out
    for m in re.finditer(
            r'\{\s*"([^"]+)"\s*,\s*(-?\d+)\s*,[^,]+,[^,]+,[^,]+,[^,]+,'
            r'\s*(-?\d+)\s*,\s*(-?\d+)\s*,\s*(-?\d+)\s*,\s*(-?\d+)\s*,'
            r'\s*(-?\d+)\s*,\s*(-?\d+)\s*,\s*(-?\d+)\s*,', text):
        out[m.group(1)] = (int(m.group(7)), int(m.group(8)), int(m.group(9)))
    return out


def render_village_header(village):
    akzente = _akzente_aus_header()
    rows = []
    for g in village["gebaeude"]:
        typ = TYP_NACH_NAME[g["typ"]]
        tuer_nord = 1 if g["tuer"] == "nord" else 0
        wr, wg, wb = g["farbe"]
        sr, sg, sb = akzente.get(g["id"], AKZENT_NACH_TYP.get(typ, (150, 95, 78)))
        npc = NPC_NACH_NAME[g["ansprechperson"]]
        id_feld = (json.dumps(g["id"]) + ",").ljust(14)
        rows.append(
            "    {%s%d, %s, %s, %s, %s, %d, %d, %d, %d, %3d, %3d, %3d, %2d, "
            "%s, %s, %s, %s},"
            % (id_feld, typ, _f1(g["x"]), _f1(g["y"]), _f1w(g["w"]),
               _f1d(g["d"]), tuer_nord, wr, wg, wb, sr, sg, sb, npc,
               _f1(g["person"][0]), _f1(g["person"][1]),
               _f1(g["kaufpunkt"][0]), _f1(g["kaufpunkt"][1])))
    lines = [
        "// Dorfwelt Hesepe: Gebaeudetabelle (datengetrieben).",
        "// Quelle: village.json in diesem Ordner (wird von gui/gui_server.py",
        "// daraus erzeugt; Schildfarben bleiben aus dem alten Header erhalten).",
        "// main_ps2.cpp baut daraus Strassen, Waende mit Tuerluecken, Innen-",
        "// raeume (Theke/Regale/Zapfsäulen) und die Ansprechpersonen. Typen:",
        "// 0 Bank, 1 Baumarkt, 2 Nahversorger, 3 Tankstelle, 4 Wohnhaus",
        "// (Kulisse). tuerNord=1: Tuer in der Nordwand, sonst in der Suedwand.",
        "// npcKind: 6 Berater, 7 Verkaeufer, 8 Kassierer, 9 Tankwart, -1 keiner.",
        "#ifndef ASYLHEIM_VILLAGE_DATA_H",
        "#define ASYLHEIM_VILLAGE_DATA_H",
        "",
        "struct VillageBuilding {",
        "    const char *id;",
        "    int typ;",
        "    float x, y, w, d;",
        "    int tuerNord;",
        "    int wr, wg, wb;      // Wandfarbe",
        "    int sr, sg, sb;      // Schild-/Akzentfarbe (Funktion erkennbar)",
        "    int npcKind;",
        "    float npcX, npcY;",
        "    float buyX, buyY;",
        "};",
        "",
        "static const VillageBuilding kVillageBuildings[] = {",
        *rows,
        "};",
        f"static const int kNumVillageBuildings = {len(rows)};",
        "",
        "#endif // ASYLHEIM_VILLAGE_DATA_H",
        "",
    ]
    return "\n".join(lines)


def save_village(village):
    backup = _backup_files([VILLAGE_FILE, VILLAGE_HEADER_FILE])
    tmp = VILLAGE_FILE.with_suffix(".json.tmp")
    tmp.write_text(json.dumps(village, indent=2, ensure_ascii=False) + "\n",
                   encoding="utf-8")
    tmp.replace(VILLAGE_FILE)
    tmp_h = VILLAGE_HEADER_FILE.with_suffix(".h.tmp")
    tmp_h.write_text(render_village_header(village), encoding="utf-8")
    tmp_h.replace(VILLAGE_HEADER_FILE)
    return backup


def load_village():
    if VILLAGE_FILE.is_file():
        try:
            return validate_village(
                json.loads(VILLAGE_FILE.read_text(encoding="utf-8")))
        except Exception:
            pass
    return validate_village(VILLAGE_DEFAULT)


# ---------------- Studio v7: 1:1-Karte Bramsche-Hesepe (nur lesend) ----------------
# Die 1:1-Datei darf ihre Eintraege in eigenen Feldnamen fuehren
# (breite/tiefe statt w/d, roads/buildings statt strassen/gebaeude,
# Punkte als [x, y] oder {x, y}); der Endpunkt vereinheitlicht alles auf
# die Studio-Felder id/name/x/y/w/d/farbe und behaelt Zusatzfelder bei.
# Ohne (oder mit defekter) 1:1-Datei kommt ein Fallback aus der
# validierten village.json: Gebaeude und Strassen sind dann echt, Zonen,
# Bahnlinie und Haltestellen daraus abgeleitete Rahmen (im Text gesagt).

def _hs_num(wert, standard=0.0):
    if isinstance(wert, bool):
        return float(standard)
    try:
        v = float(wert)
    except (TypeError, ValueError):
        return float(standard)
    return v if math.isfinite(v) else float(standard)


def _hs_wert(eintrag, schluessel, standard=None):
    for s in schluessel:
        if isinstance(eintrag, dict) and s in eintrag \
                and eintrag[s] is not None:
            return eintrag[s]
    return standard


def _hs_punkt(wert):
    if isinstance(wert, (list, tuple)) and len(wert) >= 2:
        return [_hs_num(wert[0]), _hs_num(wert[1])]
    if isinstance(wert, dict):
        x = _hs_wert(wert, ("x", "ost", "X"))
        y = _hs_wert(wert, ("y", "nord", "Y"))
        if x is not None and y is not None:
            return [_hs_num(x), _hs_num(y)]
    return None


def _hs_farbe(wert):
    if isinstance(wert, (list, tuple)) and len(wert) >= 3:
        try:
            return [max(0, min(255, int(round(float(v)))))
                    for v in wert[:3]]
        except (TypeError, ValueError):
            return None
    if isinstance(wert, str) \
            and re.fullmatch(r"#[0-9a-fA-F]{6}", wert.strip()):
        h = wert.strip()[1:]
        return [int(h[i:i + 2], 16) for i in (0, 2, 4)]
    return None


def _hs_liste(roh, schluessel):
    wert = _hs_wert(roh, schluessel, [])
    return wert if isinstance(wert, list) else []


def _hs_karte_eintrag(eintrag, art, idx, standard_w=8.0, standard_d=6.0):
    aus = dict(eintrag)
    eid_roh = _hs_wert(eintrag, ("id", "kennung"), "")
    eid = str(eid_roh).strip() if eid_roh is not None else ""
    if not eid:
        eid = f"{art}{idx + 1}"
    name = str(_hs_wert(eintrag, ("name", "titel"), "") or "").strip() \
        or eid
    punkt = _hs_punkt(_hs_wert(
        eintrag, ("mittelpunkt", "zentrum", "position", "pos",
                  "koordinate")))
    if punkt is None:
        punkt = _hs_punkt(eintrag)
    x_r = _hs_wert(eintrag, ("x", "ost"))
    y_r = _hs_wert(eintrag, ("y", "nord"))
    if punkt is None and (isinstance(x_r, (list, tuple, dict))
                          or isinstance(y_r, (list, tuple, dict))):
        punkt = _hs_punkt(x_r) or _hs_punkt(y_r)
    x = _hs_num(x_r, punkt[0] if punkt else 0.0)
    y = _hs_num(y_r, punkt[1] if punkt else 0.0)
    w = _hs_num(_hs_wert(eintrag, ("w", "breite", "width"), standard_w),
                standard_w)
    d = _hs_num(_hs_wert(eintrag, ("d", "tiefe", "depth", "laenge"),
                         standard_d), standard_d)
    aus.update({"id": eid, "name": name[:80],
                "x": round(x, 2), "y": round(y, 2),
                "w": round(max(0.5, w), 2), "d": round(max(0.5, d), 2)})
    farbe = _hs_farbe(_hs_wert(eintrag, ("farbe", "color", "colour")))
    if farbe is not None:
        aus["farbe"] = farbe
    elif "farbe" in aus:
        aus.pop("farbe", None)
    return aus


def _hs_gebaeude_norm(eintrag, idx, role_labels=None):
    aus = _hs_karte_eintrag(eintrag, "gebaeude", idx)
    typ = str(_hs_wert(eintrag, ("typ", "type", "art"), "haus")
              or "haus").strip().lower() or "haus"
    aus["typ"] = typ
    zone_roh = _hs_wert(eintrag, ("zone", "zoneId", "zone_id"))
    aus["zone"] = str(zone_roh).strip() if zone_roh is not None else ""
    rolle = str(_hs_wert(eintrag, ("rolle", "funktion"), "")
                or "").strip()
    if not rolle and isinstance(role_labels, dict):
        role_id = _hs_wert(eintrag, ("roleId", "rollen_id"))
        if role_id is not None:
            rolle = str(role_labels.get(str(role_id), "") or "").strip()
    aus["rolle"] = rolle or typ
    person = str(_hs_wert(eintrag, ("ansprechperson", "npc"), "")
                 or "").strip()
    if person:
        aus["ansprechperson"] = person
    tuer = str(_hs_wert(eintrag, ("tuer",), "") or "").strip().lower()
    if tuer in ("nord", "sued"):
        aus["tuer"] = tuer
    return aus


def _hs_zone_norm(eintrag, idx):
    aus = _hs_karte_eintrag(eintrag, "zone", idx, 30.0, 30.0)
    # Pass-3-Zonen kommen als Box minX/minY/maxX/maxY: Mittelpunkt und
    # Groesse daraus ableiten (sonst landen alle Zonen in (0, 0)).
    minx = _hs_wert(eintrag, ("minX", "min_x", "west"))
    miny = _hs_wert(eintrag, ("minY", "min_y", "sued", "south"))
    maxx = _hs_wert(eintrag, ("maxX", "max_x", "ost", "east"))
    maxy = _hs_wert(eintrag, ("maxY", "max_y", "nord", "north"))
    if None not in (minx, miny, maxx, maxy):
        x0, x1 = _hs_num(minx), _hs_num(maxx)
        y0, y1 = _hs_num(miny), _hs_num(maxy)
        aus.update({
            "x": round((x0 + x1) / 2, 2), "y": round((y0 + y1) / 2, 2),
            "w": round(max(0.5, abs(x1 - x0)), 2),
            "d": round(max(0.5, abs(y1 - y0)), 2),
            "minX": round(min(x0, x1), 2), "maxX": round(max(x0, x1), 2),
            "minY": round(min(y0, y1), 2), "maxY": round(max(y0, y1), 2),
        })
    aus["typ"] = str(_hs_wert(eintrag, ("typ", "type", "art"), "zone")
                     or "zone").strip() or "zone"
    return aus


def _hs_haltestelle_norm(eintrag, idx):
    aus = _hs_karte_eintrag(eintrag, "haltestelle", idx, 2.0, 2.0)
    typ = str(_hs_wert(eintrag, ("typ", "type", "art"), "")
              or "").strip().lower()
    if typ not in ("bus", "bahn"):
        text = (aus["id"] + " " + aus["name"]).lower()
        typ = "bahn" if "bahn" in text else "bus"
    aus["typ"] = typ
    linie = str(_hs_wert(eintrag, ("linie", "route"), "") or "").strip()
    if linie:
        aus["linie"] = linie[:40]
    return aus


def _hs_strasse_norm(eintrag, idx, art="strasse"):
    """Strasse vereinheitlichen: Pass-3-Segmente (x1/y1/x2/y2) behalten
    und Mittelpunkt, Begrenzung und Laenge ergaenzen; Dorf-Strassen
    (x/y/w/d aus village.json) bleiben unveraendert."""
    aus = _hs_karte_eintrag(eintrag, art, idx)
    x1 = _hs_wert(eintrag, ("x1", "startX", "vonX"))
    y1 = _hs_wert(eintrag, ("y1", "startY", "vonY"))
    x2 = _hs_wert(eintrag, ("x2", "endeX", "bisX"))
    y2 = _hs_wert(eintrag, ("y2", "endeY", "bisY"))
    if None not in (x1, y1, x2, y2):
        ax, ay, bx, by = _hs_num(x1), _hs_num(y1), _hs_num(x2), _hs_num(y2)
        aus.update({
            "x1": round(ax, 2), "y1": round(ay, 2),
            "x2": round(bx, 2), "y2": round(by, 2),
            "x": round((ax + bx) / 2, 2), "y": round((ay + by) / 2, 2),
            "w": round(max(0.5, abs(bx - ax)), 2),
            "d": round(max(0.5, abs(by - ay)), 2),
            "laengeM": round(math.hypot(bx - ax, by - ay), 2),
        })
        breite = _hs_num(_hs_wert(eintrag, ("width", "breite"), 0), 0)
        if breite > 0:
            aus["width"] = round(breite, 2)
        typ_roh = _hs_wert(eintrag, ("typ", "type"))
        if typ_roh is not None:
            aus["typ"] = typ_roh
    return aus


def _hs_named_poi_norm(eintrag, idx):
    """Benannter Pass-3-POI vereinheitlichen (namedPois der 1:1-Datei).

    Kennung poi1..poiN in Dateireihenfolge; Abstand vom LAB (0, 0) wird
    hier gleich mitgeliefert (das Studio zeigt ihn im Tooltip)."""
    aus = dict(eintrag)
    x = _hs_num(_hs_wert(eintrag, ("x", "ost")))
    y = _hs_num(_hs_wert(eintrag, ("y", "nord")))
    name = str(_hs_wert(eintrag, ("name", "titel"), "") or "").strip() \
        or f"POI {idx + 1}"
    kind_name = str(_hs_wert(eintrag, ("kindName", "kind_name", "art"),
                              "") or "").strip()
    zone_roh = _hs_wert(eintrag, ("zoneId", "zone_id", "zone"))
    aus.update({
        "id": f"poi{idx + 1}", "name": name[:80],
        "x": round(x, 2), "y": round(y, 2), "w": 2.0, "d": 2.0,
        "distLabM": round(math.hypot(x, y), 1),
    })
    if kind_name:
        aus["kindName"] = kind_name[:40]
    if zone_roh is not None:
        aus["zoneId"] = zone_roh
    return aus


def _hs_land_norm(eintrag, idx):
    aus = _hs_karte_eintrag(eintrag, "flaeche", idx)
    yaw = _hs_wert(eintrag, ("yawDeg", "yaw", "winkel"))
    if yaw is not None:
        aus["yawDeg"] = round(_hs_num(yaw), 1)
    kind_roh = _hs_wert(eintrag, ("kind", "type", "typ"))
    if kind_roh is not None:
        aus["kind"] = kind_roh
    return aus


def _hs_pass3_schichten(strassen_roh, land_roh):
    """Pass-3-Ebenen aus den Typ-/Kind-Codes der 1:1-Datei ableiten.

    Belegt am Pass-3-Diff gegen die lokale Datei: Wirtschaftswege sind
    Strassen-Segmente mit typ 8 (SW-Feldwege, Breite 4 m), Kanallinien
    typ 6 (Stichkanal-Verlauf, Tempo 0), Stichkanal-Wasser Landschafts-
    Flaechen mit kind 5 und Hecken duenne Landschafts-Flaechen mit
    kind 4 (schmale Seite hoechstens 15 m; grosse kind-4-Flaechen sind
    Aecker und bleiben aussen vor)."""
    wirtschaftswege, kanal_linien = [], []
    for i, s in enumerate(strassen_roh if isinstance(strassen_roh, list)
                          else []):
        if not isinstance(s, dict):
            continue
        typ = _hs_num(_hs_wert(s, ("typ", "type"), -1), -1)
        if typ == 8:
            wirtschaftswege.append(_hs_strasse_norm(
                s, len(wirtschaftswege), "wirtschaftsweg"))
        elif typ == 6:
            kanal_linien.append(_hs_strasse_norm(
                s, len(kanal_linien), "kanallinie"))
    hecken, stichkanal = [], []
    for i, p in enumerate(land_roh if isinstance(land_roh, list) else []):
        if not isinstance(p, dict):
            continue
        kind = _hs_num(_hs_wert(p, ("kind", "type", "typ"), -1), -1)
        if kind == 5:
            stichkanal.append(_hs_land_norm(p, len(stichkanal)))
        elif kind == 4:
            aus = _hs_land_norm(p, len(hecken))
            if min(aus["w"], aus["d"]) <= 15:
                hecken.append(aus)
    return hecken, stichkanal, wirtschaftswege, kanal_linien


def _hs_bahn_norm(roh):
    if roh is None:
        return None
    if isinstance(roh, list):
        punkte = []
        for item in roh:
            if isinstance(item, dict) and _hs_wert(
                    item, ("punkte", "verlauf", "koordinaten")) is not None:
                inner = _hs_bahn_norm(item)
                if inner and inner.get("punkte"):
                    punkte.extend(inner["punkte"])
                continue
            p = _hs_punkt(item)
            if p is not None:
                punkte.append([round(p[0], 2), round(p[1], 2)])
        if len(punkte) < 2:
            return None
        return {"name": "Bahnstrecke", "punkte": punkte}
    if isinstance(roh, dict):
        aus = dict(roh)
        quelle = _hs_wert(roh, ("punkte", "verlauf", "koordinaten",
                                "pts", "linie"))
        punkte = []
        if isinstance(quelle, list):
            for item in quelle:
                p = _hs_punkt(item)
                if p is not None:
                    punkte.append([round(p[0], 2), round(p[1], 2)])
        aus["punkte"] = punkte
        aus["name"] = str(_hs_wert(roh, ("name", "titel"), "")
                          or "Bahnstrecke")[:80]
        return aus
    return None


def _hs_bounds(strassen, gebaeude, zonen, bahn, flaechen=(), pois=()):
    xs, ys = [], []
    for e in list(strassen) + list(gebaeude) + list(zonen) \
            + list(flaechen):
        if "x1" in e and "x2" in e:
            xs += [e["x1"], e["x2"]]
            ys += [e["y1"], e["y2"]]
        xs += [e["x"] - e["w"] / 2, e["x"] + e["w"] / 2]
        ys += [e["y"] - e["d"] / 2, e["y"] + e["d"] / 2]
    for e in pois:
        xs.append(e["x"])
        ys.append(e["y"])
    if bahn:
        for p in bahn.get("punkte", []):
            xs.append(p[0])
            ys.append(p[1])
    if not xs:
        return [-70.0, -75.0, 70.0, 15.0]
    return [round(min(xs) - 5, 1), round(min(ys) - 5, 1),
            round(max(xs) + 5, 1), round(max(ys) + 5, 1)]


def _hs_meta(name, datei, stand_pfad, bounds, strassen, gebaeude, zonen,
             haltestellen, named_pois=(), hecken=(), stichkanal=(),
             wirtschaftswege=(), pass_nr=None):
    stand = None
    try:
        if stand_pfad is not None and stand_pfad.is_file():
            stand = _iso(stand_pfad.stat().st_mtime)
    except Exception:
        stand = None
    return {"name": name, "datei": datei, "stand": stand,
            "bounds": bounds, "pass": pass_nr,
            "anzahl_gebaeude": len(gebaeude),
            "anzahl_strassen": len(strassen),
            "anzahl_zonen": len(zonen),
            "anzahl_haltestellen": len(haltestellen),
            "anzahl_named_pois": len(named_pois),
            "anzahl_hecken": len(hecken),
            "anzahl_stichkanal": len(stichkanal),
            "anzahl_wirtschaftswege": len(wirtschaftswege)}


# Fallback-Rahmen aus village.json (keine neue Vermessung): vier Zonen-
# Boxen ueber dem Dorfgebiet, die Bahnlinie als Linie suedlich des
# Bahnhofs und drei naheliegende Haltestellen aus vorhandenen Marken.
_HS_FALLBACK_ZONEN = [
    {"id": "bahnhofsumfeld", "name": "Bahnhofsumfeld", "x": 47.5,
     "y": -59, "w": 35, "d": 18, "typ": "bahn", "farbe": [154, 127, 212]},
    {"id": "hesepe_west", "name": "Hesepe-West", "x": -45, "y": -32.5,
     "w": 50, "d": 55, "typ": "dorf", "farbe": [93, 168, 93]},
    {"id": "dorfzentrum", "name": "Dorfzentrum", "x": 0, "y": -32.5,
     "w": 40, "d": 55, "typ": "dorf", "farbe": [217, 164, 65]},
    {"id": "hesepe_ost", "name": "Hesepe-Ost", "x": 45, "y": -32.5,
     "w": 50, "d": 55, "typ": "dorf", "farbe": [77, 163, 181]},
]
_HS_ROLLE = {"bank": "Bank", "baumarkt": "Baumarkt", "markt": "Nahversorger",
             "tankstelle": "Tankstelle", "haus": "Wohnhaus"}
_HS_SONDER_ROLLE = {"kirche": "Kirche", "schule": "Schule",
                    "bahnhof": "Bahnhof", "platz": "Dorfplatz"}


def _hs_zone_fuer(x, y):
    for z in _HS_FALLBACK_ZONEN:
        if abs(x - z["x"]) <= z["w"] / 2 and abs(y - z["y"]) <= z["d"] / 2:
            return z["id"]
    return ""


def _hs_fallback_payload(village, warnung=None):
    strassen = []
    for i, s in enumerate(village.get("strassen") or []):
        aus = _hs_karte_eintrag(s, "strasse", i)
        aus["klasse"] = "gehweg" if str(s.get("id", "")).startswith(
            "gehweg") else "strasse"
        strassen.append(aus)
    gebaeude = []
    for i, g in enumerate(village.get("gebaeude") or []):
        aus = _hs_gebaeude_norm(g, i)
        aus["zone"] = _hs_zone_fuer(aus["x"], aus["y"])
        aus["rolle"] = _HS_SONDER_ROLLE.get(
            aus["id"], _HS_ROLLE.get(aus.get("typ", "haus"), "Gebaeude"))
        gebaeude.append(aus)
    zonen = [dict(z) for z in _HS_FALLBACK_ZONEN]
    bh = next((g for g in gebaeude if g["id"] == "bahnhof"), None)
    bahn_y = round(bh["y"] - bh["d"] / 2 - 4, 2) if bh else -65.0
    bahn = {"name": "Bahnstrecke (Fallback: suedlich Bahnhof Hesepe)",
            "punkte": [[-70.0, bahn_y], [70.0, bahn_y]]}
    haltestellen = []
    if bh:
        haltestellen.append({
            "id": "bahnhof_hesepe", "name": "Bahnhof Hesepe",
            "typ": "bahn", "linie": "Bahn",
            "x": bh["x"], "y": bh["y"], "w": 2.0, "d": 2.0})
    haltestellen += [
        {"id": "bus_hauptstrasse_west", "name": "Hauptstrasse West",
         "typ": "bus", "linie": "Bus", "x": -30.0, "y": -32.0,
         "w": 2.0, "d": 2.0},
        {"id": "bus_hauptstrasse_ost", "name": "Hauptstrasse Ost",
         "typ": "bus", "linie": "Bus", "x": 30.0, "y": -32.0,
         "w": 2.0, "d": 2.0},
        {"id": "bus_torweg", "name": "Torweg / Rehhagen",
         "typ": "bus", "linie": "Bus", "x": 0.0, "y": -27.0,
         "w": 2.0, "d": 2.0},
    ]
    bounds = _hs_bounds(strassen, gebaeude, zonen, bahn)
    payload = {
        "ok": True,
        "source": "village_fallback",
        "hinweis": ("Noch keine hesepe_map_data.json: Gebaeude und "
                    "Strassen stammen echt aus village.json (die "
                    "validierte Dorfwelt); Zonen, Bahnlinie und "
                    "Haltestellen sind daraus abgeleitete Rahmen."),
        "meta": _hs_meta("Bramsche-Hesepe (Dorf-Fallback)", "village.json",
                         VILLAGE_FILE, bounds, strassen, gebaeude, zonen,
                         haltestellen),
        "strassen": strassen,
        "gebaeude": gebaeude,
        "zonen": zonen,
        "bahnlinie": bahn,
        "haltestellen": haltestellen,
        "namedPois": [],
        "hecken": [],
        "stichkanal": [],
        "wirtschaftswege": [],
        "kanalLinien": [],
    }
    if warnung:
        payload["warnung"] = warnung
    return payload


def hesepe_map_info():
    """1:1-Karte Bramsche-Hesepe frisch von der Platte (nur lesend).

    Fester Dateiname direkt in poc-ps2/ (kein Nutzereingriff in den Pfad),
    Groessen-Grenze und JSON-Pruefung; bei jedem Fehler sauberer Fallback
    aus der Dorfwelt statt eines Fehlers im Studio."""
    if HESEPE_MAP_FILE.is_file():
        try:
            if HESEPE_MAP_FILE.resolve().parent != POC.resolve():
                raise ValueError("Dateipfad ausserhalb von poc-ps2/")
            if HESEPE_MAP_FILE.stat().st_size > HESEPE_MAP_MAX_BYTES:
                raise ValueError("1:1-Datei zu gross.")
            roh = json.loads(HESEPE_MAP_FILE.read_text(encoding="utf-8"))
            if not isinstance(roh, dict):
                raise ValueError("1:1-Datei muss ein Objekt sein.")
            strassen_roh = _hs_liste(
                roh, ("strassen", "roads", "strassen_1to1"))
            strassen = [_hs_strasse_norm(s, i)
                        for i, s in enumerate(strassen_roh)
                        if isinstance(s, dict)]
            role_labels = roh.get("roleLabels") \
                if isinstance(roh.get("roleLabels"), dict) else None
            gebaeude = [_hs_gebaeude_norm(g, i, role_labels)
                        for i, g in enumerate(_hs_liste(
                            roh, ("gebaeude", "buildings", "gebaeude_1to1")))
                        if isinstance(g, dict)]
            zonen = [_hs_zone_norm(z, i)
                     for i, z in enumerate(_hs_liste(
                         roh, ("zonen", "zones", "zonen_1to1")))
                     if isinstance(z, dict)]
            bahn = _hs_bahn_norm(_hs_wert(
                roh, ("bahnlinie", "railway", "schienen", "bahn")))
            haltestellen = [_hs_haltestelle_norm(h, i)
                            for i, h in enumerate(_hs_liste(
                                roh, ("haltestellen", "stops",
                                      "stationen")))
                            if isinstance(h, dict)]
            named_pois = [_hs_named_poi_norm(p, i)
                          for i, p in enumerate(_hs_liste(
                              roh, ("namedPois", "named_pois",
                                    "benanntePois")))
                          if isinstance(p, dict)]
            land_roh = _hs_liste(
                roh, ("landPatches", "land_flaechen", "landPatches_1to1"))
            hecken, stichkanal, wirtschaftswege, kanal_linien = \
                _hs_pass3_schichten(strassen_roh, land_roh)
            meta_roh = roh.get("meta") \
                if isinstance(roh.get("meta"), dict) else {}
            pass_nr = meta_roh.get("pass")
            bounds = _hs_bounds(strassen, gebaeude, zonen, bahn,
                                flaechen=hecken + stichkanal,
                                pois=named_pois)
            name = str(_hs_wert(roh, ("name", "titel"), "")
                       or "Bramsche-Hesepe 1:1").strip()[:80] \
                or "Bramsche-Hesepe 1:1"
            payload = {
                "ok": True,
                "source": "hesepe_1to1",
                "hinweis": ("Echte 1:1-Karte Bramsche-Hesepe aus "
                            "hesepe_map_data.json (frisch gelesen, nur "
                            "lesend). Pass-3-Schichten namedPois, hecken, "
                            "stichkanal, wirtschaftswege und kanalLinien "
                            "sind aus den Typ-/Kind-Codes abgeleitet "
                            "(siehe _hs_pass3_schichten)."),
                "meta": _hs_meta(name, "hesepe_map_data.json",
                                 HESEPE_MAP_FILE, bounds, strassen,
                                 gebaeude, zonen, haltestellen,
                                 named_pois=named_pois, hecken=hecken,
                                 stichkanal=stichkanal,
                                 wirtschaftswege=wirtschaftswege,
                                 pass_nr=pass_nr),
                "strassen": strassen,
                "gebaeude": gebaeude,
                "zonen": zonen,
                "bahnlinie": bahn,
                "haltestellen": haltestellen,
                "namedPois": named_pois,
                "hecken": hecken,
                "stichkanal": stichkanal,
                "wirtschaftswege": wirtschaftswege,
                "kanalLinien": kanal_linien,
            }
            if not gebaeude and not strassen:
                payload["warnung"] = ("1:1-Datei enthaelt keine Gebaeude "
                                      "oder Strassen.")
            return payload
        except Exception as e:
            warnung = ("1:1-Datei nicht lesbar (" + str(e)[:120]
                       + "); Dorf-Fallback aktiv.")
            return _hs_fallback_payload(load_village(), warnung)
    return _hs_fallback_payload(load_village())


def _letzte_meilensteine(text, anzahl=5):
    """Die letzten fuenf Eintraege aus dem Arbeitsprotokoll von
    AUFTRAGSSTAND.md (je hoechstens 400 Zeichen, nur Anzeige-Text)."""
    for abschnitt, bullets in _blocks(text).items():
        if abschnitt.lower().startswith("arbeitsprotokoll"):
            return [b[:400] for b in bullets[-anzahl:]]
    return []


def release_health_info():
    """Build-/Artefakt-Gesundheit frisch von der Platte (nur lesend).

    Feste Dateinamen direkt in poc-ps2/ (kein Nutzereingriff in den
    Pfad): je vorhanden, Groesse in Bytes und Zeitstempel. Plus die
    letzten fuenf Arbeitsprotokoll-Eintraege aus AUFTRAGSSTAND.md.
    Es werden ausdruecklich keine Geheimnisse, Tokens oder absoluten
    Pfade geliefert, nur Basis-Dateinamen und Anzeige-Texte."""
    artefakte = []
    iso_bytes = None
    for datei, label, kind in RELEASE_FILES:
        pfad = POC / datei
        if pfad.is_file():
            st = pfad.stat()
            eintrag = {"datei": datei, "name": label, "vorhanden": True,
                       "bytes": st.st_size, "stand": _iso(st.st_mtime)}
            if datei == "poc_ps2.iso":
                iso_bytes = st.st_size
            if kind:
                eintrag["kind"] = kind
                eintrag["download_url"] = f"/api/download/{kind}"
        else:
            eintrag = {"datei": datei, "name": label, "vorhanden": False,
                       "bytes": None, "stand": None}
            if kind:
                eintrag["kind"] = kind
                eintrag["download_url"] = None
        artefakte.append(eintrag)
    vorhanden_as = AUFTRAGSSTAND_FILE.is_file()
    stand_as = None
    meilensteine = []
    if vorhanden_as:
        try:
            stand_as = _iso(AUFTRAGSSTAND_FILE.stat().st_mtime)
            meilensteine = _letzte_meilensteine(
                AUFTRAGSSTAND_FILE.read_text(encoding="utf-8"))
        except Exception:
            meilensteine = []
    return {"ok": True, "zeit_utc": _iso(time.time()),
            "iso_bytes": iso_bytes, "artefakte": artefakte,
            "auftragsstand": {"datei": "AUFTRAGSSTAND.md",
                              "vorhanden": vorhanden_as,
                              "stand": stand_as},
            "meilensteine": meilensteine,
            "hinweis": ("Nur lesend: Groessen und Zeitstaende der "
                        "Build-Artefakte in poc-ps2/ plus die letzten "
                        "fuenf Arbeitsprotokoll-Eintraege. Keine "
                        "Geheimnisse, keine absoluten Pfade.")}


def textures_info():
    out = []
    for p in _texture_files():
        st = p.stat()
        motiv = p.name.replace("_ps2_256.png", "").replace("_256.png", "")
        out.append({
            "name": p.name, "bytes": st.st_size, "stand": _iso(st.st_mtime),
            "motiv": motiv,
            "fassung": "ps2" if "_ps2_" in p.name else "original",
            "url": "/api/texture?name=" + p.name,
        })
    return {"anzahl": len(out), "texturen": out,
            "hinweis": ("CC0-Bilder aus textures-cc0/ (Poly Haven, CC0 1.0): "
                        "7 Motive, je Original- und PS2-Fassung (256 px)."),
            "zeit_utc": _iso(time.time())}


# ---------------- Studio: Asset-Katalog (nur lesend) ----------------
# Anzeige-Namen und Gruppen zu den Kennungen aus den Dateien. Anzahl,
# Dreiecke, Ecken, UVs und Vorschau-Dateien kommen bei jedem Abruf
# frisch aus den eingebetteten Dateien und aus textures-cc0/.
MESH_NAMEN = {
    "MESH_CAR_SEDAN": "Limousine", "MESH_CAR_VAN": "Kleinbus (Heim-Bulli)",
    "MESH_CAR_POLICE": "Polizeiwagen", "MESH_CAR_HATCH": "Kleinwagen",
    "MESH_TREE_OAK": "Eiche", "MESH_TREE_PINE": "Kiefer",
    "MESH_BUSH": "Busch", "MESH_ROCK": "Felsblock",
    "MESH_CHAR_FULL": "Figur komplett",
    "MESH_CHAR_TORSO_HEAD": "Figur Oberkoerper und Kopf",
    "MESH_CHAR_ARM": "Figur Arm", "MESH_CHAR_LEG": "Figur Bein",
    "MESH_BED": "Bett", "MESH_DESK": "Schreibtisch", "MESH_CHAIR": "Stuhl",
    "MESH_COMPUTER": "Computer", "MESH_STOVE": "Herd",
    "MESH_FRIDGE": "Kuehlschrank", "MESH_SINK": "Waschbecken",
    "MESH_SHOWER": "Dusche", "MESH_TOILET": "WC", "MESH_SHELF": "Regal",
    "MESH_BENCH": "Bank", "MESH_TABLE": "Tisch", "MESH_CRATE": "Kiste",
    "MESH_POT": "Topf", "MESH_TRASH_BIN": "Muelltonne",
    "MESH_LAMP_FLOOR": "Stehlampe", "MESH_STREET_LAMP": "Strassenlaterne",
    "MESH_HYDRANT": "Hydrant", "MESH_STREET_SIGN": "Strassenschild",
    "MESH_CONE": "Leitkegel", "MESH_HOUSE_A": "Haus A",
    "MESH_HOUSE_B": "Haus B", "MESH_BARRIER": "Absperrung",
    "MESH_UTILITY_BOX": "Verteilerkasten",
}
MESH_GRUPPEN = (
    ("Fahrzeuge", ("MESH_CAR_SEDAN", "MESH_CAR_VAN", "MESH_CAR_POLICE",
                   "MESH_CAR_HATCH")),
    ("Natur", ("MESH_TREE_OAK", "MESH_TREE_PINE", "MESH_BUSH", "MESH_ROCK")),
    ("Figuren", ("MESH_CHAR_FULL", "MESH_CHAR_TORSO_HEAD", "MESH_CHAR_ARM",
                 "MESH_CHAR_LEG")),
    ("Heim", ("MESH_BED", "MESH_DESK", "MESH_CHAIR", "MESH_COMPUTER",
              "MESH_STOVE", "MESH_FRIDGE", "MESH_SINK", "MESH_SHOWER",
              "MESH_TOILET", "MESH_SHELF", "MESH_BENCH", "MESH_TABLE",
              "MESH_CRATE", "MESH_POT", "MESH_TRASH_BIN", "MESH_LAMP_FLOOR")),
    ("Dorf", ("MESH_STREET_LAMP", "MESH_HYDRANT", "MESH_STREET_SIGN",
              "MESH_CONE", "MESH_HOUSE_A", "MESH_HOUSE_B", "MESH_BARRIER",
              "MESH_UTILITY_BOX")),
)
MESH_GRUPPE_VON = {k: g for g, ks in MESH_GRUPPEN for k in ks}
# Slot (TEX_*) -> CC0-Bildname ohne Endung in textures-cc0/ (Reihenfolge
# wie im Kopfkommentar von textures_embedded_v2.h).
TEXTUR_V2_ASSET = {
    "TEX_STONE": "square_cobblestone", "TEX_PLASTER": "painted_plaster_wall",
    "TEX_ASPHALT": "asphalt_01", "TEX_WOOD": "oak_wood_planks",
    "TEX_ROOF": "clay_roof_tiles_02", "TEX_BRICK": "red_brick",
    "TEX_GRASS": "sparse_grass", "TEX_FLOOR_TILE": "interior_tiles",
    "TEX_HEDGE": "forest_leaves_03", "TEX_METAL": "corrugated_iron",
}
TEXTUR_V2_NAMEN = {
    "TEX_STONE": "Kopfsteinpflaster", "TEX_PLASTER": "Putz",
    "TEX_ASPHALT": "Asphalt", "TEX_WOOD": "Bretter",
    "TEX_ROOF": "Dachziegel", "TEX_BRICK": "Ziegel", "TEX_GRASS": "Gras",
    "TEX_FLOOR_TILE": "Innenraum-Fliesen", "TEX_HEDGE": "Hecke und Laub",
    "TEX_METAL": "Wellblech",
}


def _header_block(text, marker):
    """Text zwischen dem ersten '{' nach marker und dem naechsten '};'."""
    start = text.index(marker)
    start = text.index("{", start)
    ende = text.index("};", start)
    return text[start:ende]


def _parse_meshes_catalog():
    text = MESHES_FILE.read_text(encoding="utf-8", errors="replace")
    kennungen = {}
    for m in re.finditer(r"\b(MESH_\w+)\s*=\s*(\d+)", text):
        if m.group(1) != "MESH_COUNT":
            kennungen[int(m.group(2))] = m.group(1)
    werte = [int(x) for x in re.findall(
        r"-?\d+", _header_block(text, "g_ps2MeshVerts"))]
    verts = [werte[i:i + 3] for i in range(0, len(werte) - 2, 3)]
    defs = {}
    for m in re.finditer(
            r"\{\s*(-?\d+)\s*,\s*(-?\d+)\s*,\s*(-?\d+)\s*,\s*(-?\d+)\s*,"
            r"\s*([\d.]+)f?\s*,\s*([\d.]+)f?\s*\}",
            _header_block(text, "g_ps2Meshes")):
        defs[len(defs)] = m
    modelle = []
    for index in sorted(kennungen):
        m = defs.get(index)
        if m is None:
            continue
        v_off, v_count = int(m.group(1)), int(m.group(2))
        t_count = int(m.group(4))
        teil = verts[v_off:v_off + v_count]
        if teil:
            masse = {achse: round((max(v[i] for v in teil)
                                   - min(v[i] for v in teil)) / 1000.0, 3)
                     for i, achse in enumerate(("x", "y", "z"))}
        else:
            masse = {"x": 0, "y": 0, "z": 0}
        kennung = kennungen[index]
        modelle.append({
            "index": index, "kennung": kennung,
            "name": MESH_NAMEN.get(kennung, kennung),
            "gruppe": MESH_GRUPPE_VON.get(kennung, "Dorf"),
            "dreiecke": t_count, "ecken": v_count,
            "masse_m": masse,
            "radius_m": float(m.group(5)),
            "halbe_hoehe_m": float(m.group(6)),
        })
    return modelle


_MESH_GEO_CACHE = {"stand": None, "daten": None}


def _mesh_rohdaten():
    """Ecken, Dreiecke und Defs aus meshes_embedded.h (Cache je Dateistand)."""
    stand = MESHES_FILE.stat().st_mtime
    if _MESH_GEO_CACHE["stand"] == stand and _MESH_GEO_CACHE["daten"]:
        return _MESH_GEO_CACHE["daten"]
    text = MESHES_FILE.read_text(encoding="utf-8", errors="replace")
    kennungen = {}
    for m in re.finditer(r"\b(MESH_\w+)\s*=\s*(\d+)", text):
        if m.group(1) != "MESH_COUNT":
            kennungen[m.group(1)] = int(m.group(2))
    werte = [int(x) for x in re.findall(
        r"-?\d+", _header_block(text, "g_ps2MeshVerts"))]
    verts = [werte[i:i + 3] for i in range(0, len(werte) - 2, 3)]
    tris = [[int(x) for x in m.groups()] for m in re.finditer(
        r"\{\s*(-?\d+)\s*,\s*(-?\d+)\s*,\s*(-?\d+)\s*,\s*(-?\d+)\s*,"
        r"\s*(-?\d+)\s*,\s*(-?\d+)\s*,\s*(-?\d+)\s*,\s*(-?\d+)\s*,"
        r"\s*(-?\d+)\s*\}",
        _header_block(text, "g_ps2MeshTris"))]
    defs = [[int(m.group(1)), int(m.group(2)), int(m.group(3)),
             int(m.group(4)), float(m.group(5)), float(m.group(6))]
            for m in re.finditer(
                r"\{\s*(-?\d+)\s*,\s*(-?\d+)\s*,\s*(-?\d+)\s*,"
                r"\s*(-?\d+)\s*,\s*([\d.]+)f?\s*,\s*([\d.]+)f?\s*\}",
                _header_block(text, "g_ps2Meshes"))]
    daten = {"kennungen": kennungen, "verts": verts, "tris": tris,
             "defs": defs}
    _MESH_GEO_CACHE.update({"stand": stand, "daten": daten})
    return daten


def mesh_geometry(name):
    """Ein Mesh als JSON (Ecken in Metern, Dreiecke, Farben, Normalen).

    name: Kennung (MESH_...), Index oder Anzeige-Name aus dem Katalog.
    None, wenn das Mesh unbekannt ist.
    """
    name = str(name or "").strip()
    if not name:
        return None
    daten = _mesh_rohdaten()
    kennung = None
    if name.isdigit():
        index_soll = int(name)
        for k, v in daten["kennungen"].items():
            if v == index_soll:
                kennung = k
                break
    elif name in daten["kennungen"]:
        kennung = name
    else:
        for k, anzeige in MESH_NAMEN.items():
            if anzeige.lower() == name.lower():
                kennung = k
                break
    if kennung is None or kennung not in daten["kennungen"]:
        return None
    index = daten["kennungen"][kennung]
    if index >= len(daten["defs"]):
        return None
    v_off, v_count, t_off, t_count, radius, half_z = daten["defs"][index]
    ecken_mm = daten["verts"][v_off:v_off + v_count]
    dreiecke_roh = daten["tris"][t_off:t_off + t_count]
    if ecken_mm:
        masse = {achse: round((max(v[i] for v in ecken_mm)
                               - min(v[i] for v in ecken_mm)) / 1000.0, 3)
                for i, achse in enumerate(("x", "y", "z"))}
    else:
        masse = {"x": 0, "y": 0, "z": 0}
    return {
        "ok": True,
        "kennung": kennung,
        "index": index,
        "name": MESH_NAMEN.get(kennung, kennung),
        "gruppe": MESH_GRUPPE_VON.get(kennung, "Dorf"),
        "einheit": "Meter (Header-Ecken in Millimeter / 1000)",
        "ecken": [[round(v[0] / 1000.0, 4), round(v[1] / 1000.0, 4),
                   round(v[2] / 1000.0, 4)] for v in ecken_mm],
        "dreiecke": [[tri[0] - v_off, tri[1] - v_off, tri[2] - v_off]
                     for tri in dreiecke_roh],
        "farben": [[tri[6], tri[7], tri[8]] for tri in dreiecke_roh],
        "normalen": [[tri[3], tri[4], tri[5]] for tri in dreiecke_roh],
        "anzahl": {"ecken": v_count, "dreiecke": t_count},
        "masse_m": masse,
        "radius_m": radius,
        "halbe_hoehe_m": half_z,
        "zeit_utc": _iso(time.time()),
    }


def _parse_signs_catalog():
    text = SIGNS_FILE.read_text(encoding="utf-8", errors="replace")
    eintraege = {}
    for m in re.finditer(r"\b(SIGN_\w+)\s*=\s*(\d+)\s*,"
                         r"\s*//\s*([^\r\n]+)", text):
        if m.group(1) != "SIGN_COUNT":
            eintraege[int(m.group(2))] = (m.group(1), m.group(3).strip())
    uvs = [[float(x) for x in m.groups()] for m in re.finditer(
        r"\{\s*([\d.]+)f?\s*,\s*([\d.]+)f?\s*,\s*([\d.]+)f?\s*,"
        r"\s*([\d.]+)f?\s*\}", _header_block(text, "kSignUv["))]
    schilder = []
    for index in sorted(eintraege):
        kennung, schrift = eintraege[index]
        schilder.append({
            "index": index, "kennung": kennung, "text": schrift,
            "uv": uvs[index] if index < len(uvs) else None,
        })
    return schilder


def _parse_textures_v2_catalog():
    text = TEXTURES_V2_FILE.read_text(encoding="utf-8", errors="replace")
    kopf = text.split("kCc0Pal", 1)[0]
    slots = {}
    for m in re.finditer(r"\b(\d+)\s+(TEX_\w+)\b", kopf):
        slots.setdefault(int(m.group(1)), m.group(2))
    namen = _texture_name_set()
    out = []
    for index in sorted(slots):
        slot = slots[index]
        asset = TEXTUR_V2_ASSET.get(slot, "")
        datei = f"{asset}_256.png" if asset and f"{asset}_256.png" in namen else None
        bytes_ = None
        if datei:
            try:
                bytes_ = (TEX_DIR / datei).stat().st_size
            except Exception:
                bytes_ = None
        out.append({
            "index": index, "slot": slot,
            "name": TEXTUR_V2_NAMEN.get(slot, slot),
            "asset": asset, "datei": datei,
            "url": "/api/texture?name=" + datei if datei else None,
            "bytes": bytes_,
        })
    return out


def _quellen_info(path):
    try:
        st = path.stat()
        return {"datei": path.name, "bytes": st.st_size,
                "stand": _iso(st.st_mtime)}
    except Exception:
        return {"datei": path.name, "bytes": None, "stand": None}


def assets_catalog():
    """Modelle, Schilder und v2-Texturen frisch aus den Dateien lesen."""
    modelle = _parse_meshes_catalog()
    schilder = _parse_signs_catalog()
    texturen_v2 = _parse_textures_v2_catalog()
    gruppen = {}
    for modell in modelle:
        gruppen[modell["gruppe"]] = gruppen.get(modell["gruppe"], 0) + 1
    cc0 = textures_info()
    return {
        "ok": True,
        "zeit_utc": _iso(time.time()),
        "quellen": {
            "modelle": _quellen_info(MESHES_FILE),
            "schilder": _quellen_info(SIGNS_FILE),
            "texturen_v2": _quellen_info(TEXTURES_V2_FILE),
        },
        "modelle_anzahl": len(modelle),
        "modelle": modelle,
        "gruppen": gruppen,
        "schilder_anzahl": len(schilder),
        "schilder": schilder,
        "texturen_v2_anzahl": len(texturen_v2),
        "texturen_v2": texturen_v2,
        "texturen_cc0_anzahl": cc0["anzahl"],
        "texturen_cc0": cc0["texturen"],
        "hinweis": ("Live gelesen: Modelle aus meshes_embedded.h "
                    "(Ecken, Dreiecke, Masse in Metern aus den Ecken), "
                    "Schilder aus signs_embedded.h, v2-Texturen aus "
                    "textures_embedded_v2.h mit Vorschau aus "
                    "textures-cc0/."),
    }


# ---------------- Studio: Lua-Regeln (scripts.lua) ----------------
# Bereichsgrenzen wie der Leser in main_ps2.cpp (luaCfgNum-Klemmen).
LUA_SPEC = [
    ("tag_dauer_sek", "int", 120, 3600, "tempo",
     "Voller Tag (Sekunden)"),
    ("steuer_woche_sek", "int", 60, 600, "tempo",
     "Steuerwoche (Sekunden)"),
    ("ziel_dauer_sek", "int", 60, 600, "tempo",
     "Ziel-Verweildauer (Sekunden)"),
    ("woche_sekunden", "int", 10, 3600, "steuer", "Wochenlänge (Sekunden)"),
    ("wochengeld_pro_bewohner", "int", 0, 1000, "steuer",
     "Wochengeld je Bewohner (EUR)"),
    ("betreuer_kosten", "int", 0, 100000, "steuer", "Betreuer einstellen (EUR)"),
    ("zuweisungs_kosten", "int", 0, 100000, "steuer", "Betreuer zuweisen (EUR)"),
    ("beschwerde_antwort", "int", 0, 100000, "steuer",
     "Beschwerde beantworten (EUR)"),
    ("beschwerde_zahlen", "int", 0, 100000, "steuer", "Beschwerde zahlen (EUR)"),
    ("anzeige_zahlen", "int", 0, 100000, "steuer", "Anzeige zahlen (EUR)"),
    ("bankkredit_limit", "int", 0, 100000, "steuer", "Bankkredit-Limit Halle (EUR)"),
    ("bankkredit_an", "bool", 0, 1, "steuer", "Bankkredit in der Halle erlaubt"),
    ("dorf_bank_kredit", "int", 0, 100000, "handel", "Dorf-Bankkredit (EUR)"),
    ("dorf_bank_strafe", "int", 0, 100000, "handel",
     "Dorf-Kreditstrafe bei Rückzahlung (EUR)"),
    ("dorf_reinigung", "int", 0, 100000, "handel",
     "Kaufpreis Reinigung Baumarkt (EUR)"),
    ("dorf_werkzeug", "int", 0, 100000, "handel",
     "Kaufpreis Werkzeug Baumarkt (EUR)"),
    ("dorf_essen", "int", 0, 100000, "handel",
     "Kaufpreis Essen Nahversorger (EUR)"),
    ("dorf_sprit", "int", 0, 100000, "handel",
     "Kaufpreis Sprit Tankstelle (EUR)"),
    ("dorf_liefer_reinigung", "int", 0, 100000, "handel",
     "Lieferbelohnung Reinigung (EUR)"),
    ("dorf_liefer_werkzeug", "int", 0, 100000, "handel",
     "Lieferbelohnung Werkzeug (EUR)"),
    ("dorf_liefer_kueche", "int", 0, 100000, "handel",
     "Lieferbelohnung Küche (EUR)"),
    ("dorf_liefer_fahrzeug", "int", 0, 100000, "handel",
     "Lieferbelohnung Fahrzeug (EUR)"),
    ("upgrade_betten", "int", 0, 100000, "upgrades",
     "Upgrade Betten-Ausbau (EUR)"),
    ("upgrade_tempo", "int", 0, 100000, "upgrades",
     "Upgrade Arbeitstempo (EUR)"),
    ("upgrade_bot", "int", 0, 100000, "upgrades",
     "Upgrade Betreuer-Bot (EUR)"),
    ("upgrade_qualitaet", "int", 0, 100000, "upgrades",
     "Upgrade Qualität (EUR)"),
    ("synagoge_belohnung_geld", "int", 0, 100000, "synagoge",
     "Synagoge vertreiben: Geld (EUR)"),
    ("synagoge_belohnung_ruf", "int", 0, 1000, "synagoge",
     "Synagoge vertreiben: Rufpunkte"),
    ("synagoge_ruf_kosten", "int", 0, 100000, "synagoge",
     "Synagoge: Security rufen (EUR)"),
    ("synagoge_wiederholung", "int", 5, 3600, "synagoge",
     "Synagoge-Wiederholung (Sekunden)"),
    ("telefon_erster_anruf", "int", 1, 3600, "synagoge",
     "Telefon: erster Anruf nach (Sekunden)"),
    ("telefon_wiederholung", "int", 5, 3600, "synagoge",
     "Telefon-Wiederholung (Sekunden)"),
    ("preis_messer", "int", 0, 100000, "waffen",
     "Messer im Baumarkt (EUR)"),
    ("preis_schlaeger", "int", 0, 100000, "waffen",
     "Schläger im Baumarkt (EUR)"),
    ("kartoffel_min", "int", 1, 200, "kartoffel",
     "Kartoffel-Strafe: Anzahl min"),
    ("kartoffel_max", "int", 1, 200, "kartoffel",
     "Kartoffel-Strafe: Anzahl max"),
    ("kartoffel_sek", "float", 0.5, 60, "kartoffel",
     "Kartoffel-Strafe: Sekunden je Kartoffel"),
    ("kartoffel_lohn_cent", "int", 0, 99, "kartoffel",
     "Kartoffel-Lohn (Cent)"),
    ("kartoffel_ruf_schwelle", "int", 0, 100, "kartoffel",
     "Schalpflicht-Auslöser: Ruf unter Schwelle"),
    ("kartoffel_lv1", "int", 0, 100000, "kartoffel",
     "Schäler Stufe 1 (EUR)"),
    ("kartoffel_lv2", "int", 0, 100000, "kartoffel",
     "Schäler Stufe 2 (EUR)"),
    ("kartoffel_lv3", "int", 0, 100000, "kartoffel",
     "Schäler Stufe 3 (EUR)"),
    ("kartoffel_lv4", "int", 0, 100000, "kartoffel",
     "Schäler Stufe 4 (EUR)"),
    ("kartoffel_lv5", "int", 0, 100000, "kartoffel",
     "Schäler Stufe 5 (EUR)"),
    ("eisencode_chance", "int", 0, 100, "kartoffel",
     "Herr Eisencode: Besuchschance (%)"),
    ("eisencode_sek", "int", 30, 1800, "kartoffel",
     "Herr Eisencode: Frist (Sekunden)"),
    ("eisencode_bonus_geld", "int", 0, 100000, "kartoffel",
     "Herr Eisencode: Bonus Geld (EUR)"),
    ("eisencode_bonus_ruf", "int", 0, 1000, "kartoffel",
     "Herr Eisencode: Bonus Ruf"),
    ("eisencode_strafe_geld", "int", 0, 100000, "kartoffel",
     "Herr Eisencode: Strafe Geld (EUR)"),
    ("eisencode_strafe_ruf", "int", 0, 1000, "kartoffel",
     "Herr Eisencode: Strafe Ruf (Abzug)"),
    ("roulette_intervall_sek", "int", 10, 3600, "roulette",
     "Roulette: Tisch-Intervall (Sekunden)"),
    ("roulette_erster_sek", "int", 10, 3600, "roulette",
     "Roulette: erster Tisch nach (Sekunden)"),
    ("roulette_zeit_sek", "int", 10, 3600, "roulette",
     "Roulette: Tisch steht (Sekunden)"),
    ("roulette_melde_strafe", "int", 0, 100000, "roulette",
     "Roulette melden: Landkreis-Strafe (EUR)"),
    ("roulette_melde_ruf", "int", -100, 0, "roulette",
     "Roulette melden: Ruf (Abzug)"),
    ("roulette_aggr_schwelle", "int", 1, 100, "roulette",
     "Roulette: Aggressions-Schwelle"),
    ("roulette_raub_prozent", "int", 0, 100, "roulette",
     "Roulette Abwehr verloren: Raub (%)"),
    ("roulette_beschmutzt_sek", "int", 1, 3600, "roulette",
     "Roulette: beschmutzt-Dauer (Sekunden)"),
    ("roulette_abwehr_taps", "int", 1, 100, "roulette",
     "Roulette Abwehr: Taps in 5 s"),
    ("roulette_beschwerde_chance", "int", 0, 100, "roulette",
     "Roulette melden: Beschwerde (%)"),
    ("roulette_einsatz1", "int", 1, 100000, "roulette",
     "Roulette Einsatz 1 (EUR)"),
    ("roulette_einsatz2", "int", 1, 100000, "roulette",
     "Roulette Einsatz 2 (EUR)"),
    ("roulette_einsatz3", "int", 1, 100000, "roulette",
     "Roulette Einsatz 3 (EUR)"),
    ("priv_haus_stufe1", "int", 0, 100000, "privat",
     "Privathaus Stufe 1 (EUR)"),
    ("priv_haus_stufe2", "int", 0, 100000, "privat",
     "Privathaus Stufe 2 (EUR)"),
    ("priv_haus_stufe3", "int", 0, 100000, "privat",
     "Privathaus Stufe 3 (EUR)"),
    ("priv_auto_stufe1", "int", 0, 100000, "privat",
     "Privatauto Stufe 1 (EUR)"),
    ("priv_auto_stufe2", "int", 0, 100000, "privat",
     "Privatauto Stufe 2 (EUR)"),
    ("priv_auto_stufe3", "int", 0, 100000, "privat",
     "Privatauto Stufe 3 (EUR)"),
    ("ueberfall_basis_pct", "int", 0, 100, "privat",
     "Überfall: Basis-Risiko (%)"),
    ("ueberfall_skala", "int", 10, 100000, "privat",
     "Überfall: Wohlstands-Skala (EUR)"),
    ("ueberfall_max_pct", "int", 0, 100, "privat",
     "Überfall: Risiko-Maximum (%)"),
    ("folge_chance_pct", "int", 0, 100, "privat",
     "Folge-Störung nach Überfall (%)"),
    ("raub_verhandeln_pct", "int", 0, 100, "privat",
     "Raub: Verhandeln gelingt (%)"),
    ("raub_abwehr_basis_pct", "int", 0, 100, "privat",
     "Raub: Abwehr Basis (%)"),
    ("raub_abwehr_stamina_pct", "int", 0, 100, "privat",
     "Raub: Abwehr Ausdauer-Bonus (%)"),
    ("raub_flucht_pct", "int", 0, 100, "privat",
     "Raub: Flucht gelingt (%)"),
    ("raub_teil_pct", "int", 0, 100, "privat",
     "Raub: Teilverlust-Anteil (%)"),
    ("raub_diebstahl_pct", "int", 0, 100, "privat",
     "Raub: Diebstahl-Anteil (%)"),
    ("raub_schaden_pct", "int", 0, 100, "privat",
     "Raub: Schaden-Anteil (%)"),
    ("seminar_kosten", "int", 0, 100000, "privat",
     "Reha-Seminar Kosten (EUR)"),
    ("seminar_tage", "int", 1, 30, "privat",
     "Reha-Seminar Dauer (Tage)"),
    ("gutachten_erfolg_pct", "int", 0, 100, "privat",
     "Gutachten Erfolg (%)"),
    ("entzug_dauer_sek", "int", 5, 3600, "privat",
     "Entzug Dauer (Sekunden)"),
    ("zig_kosten", "int", 0, 100000, "privat",
     "Zigaretten Preis (EUR)"),
    ("alkohol_kosten", "int", 0, 100000, "privat",
     "Alkohol Preis (EUR)"),
    ("haus_schlaf_ruf", "int", 0, 100, "privat",
     "Zuhause schlafen: Ruf"),
    ("haus_essen_ruf", "int", 0, 100, "privat",
     "Zuhause essen: Ruf"),
    ("haus_dusche_ruf", "int", 0, 100, "privat",
     "Zuhause duschen: Ruf"),
    ("personal_kueche", "int", 0, 100000, "kern",
     "Personal Küche Einstieg (EUR)"),
    ("personal_putz", "int", 0, 100000, "kern",
     "Personal Putz Einstieg (EUR)"),
    ("personal_sicherheit", "int", 0, 100000, "kern",
     "Personal Sicherheit Einstieg (EUR)"),
    ("personal_sach", "int", 0, 100000, "kern",
     "Personal Sachbearbeitung Einstieg (EUR)"),
    ("personal_kueche_eur1", "int", 0, 1000, "kern",
     "Küche passiv Stufe 1 (EUR/min)"),
    ("personal_kueche_eur2", "int", 0, 1000, "kern",
     "Küche passiv Stufe 2 (EUR/min)"),
    ("personal_kueche_eur3", "int", 0, 1000, "kern",
     "Küche passiv Stufe 3 (EUR/min)"),
    ("personal_putz_eur1", "int", 0, 1000, "kern",
     "Putz passiv Stufe 1 (EUR/min)"),
    ("personal_putz_eur2", "int", 0, 1000, "kern",
     "Putz passiv Stufe 2 (EUR/min)"),
    ("personal_putz_eur3", "int", 0, 1000, "kern",
     "Putz passiv Stufe 3 (EUR/min)"),
    ("personal_sach_eur1", "int", 0, 1000, "kern",
     "Sachbearbeitung passiv Stufe 1 (EUR/min)"),
    ("personal_sach_eur2", "int", 0, 1000, "kern",
     "Sachbearbeitung passiv Stufe 2 (EUR/min)"),
    ("personal_sach_eur3", "int", 0, 1000, "kern",
     "Sachbearbeitung passiv Stufe 3 (EUR/min)"),
    ("personal_kueche_sek1", "int", 1, 3600, "kern",
     "Küche Arbeitsdauer Stufe 1 (Sekunden)"),
    ("personal_kueche_sek2", "int", 1, 3600, "kern",
     "Küche Arbeitsdauer Stufe 2 (Sekunden)"),
    ("personal_kueche_sek3", "int", 1, 3600, "kern",
     "Küche Arbeitsdauer Stufe 3 (Sekunden)"),
    ("personal_putz_reinig_sek1", "int", 1, 3600, "kern",
     "Putz Reinigungsdauer Stufe 1 (Sekunden)"),
    ("personal_putz_reinig_sek2", "int", 1, 3600, "kern",
     "Putz Reinigungsdauer Stufe 2 (Sekunden)"),
    ("personal_putz_reinig_sek3", "int", 1, 3600, "kern",
     "Putz Reinigungsdauer Stufe 3 (Sekunden)"),
    ("personal_putz_ruf_sek", "int", 5, 3600, "kern",
     "Putz Ruf-Arbeit Dauer (Sekunden)"),
    ("personal_sach_sek1", "int", 1, 3600, "kern",
     "Sachbearbeitung Dauer Stufe 1 (Sekunden)"),
    ("personal_sach_sek2", "int", 1, 3600, "kern",
     "Sachbearbeitung Dauer Stufe 2 (Sekunden)"),
    ("personal_sach_sek3", "int", 1, 3600, "kern",
     "Sachbearbeitung Dauer Stufe 3 (Sekunden)"),
    ("personal_sicherheit_zeit_prozent", "int", 0, 200, "kern",
     "Sicherheit Zeitgewinn (%)"),
    ("meilenstein_geld1", "int", 0, 1000000, "kern",
     "Meilenstein-Geldschwelle 1 (EUR)"),
    ("meilenstein_geld4", "int", 0, 1000000, "kern",
     "Meilenstein-Geldschwelle 4 (EUR)"),
    ("meilenstein_geld7", "int", 0, 1000000, "kern",
     "Meilenstein-Geldschwelle 7 (EUR)"),
    ("meilenstein_geld9", "int", 0, 1000000, "kern",
     "Meilenstein-Geldschwelle 9 (EUR)"),
    ("meilenstein_ruf", "int", 0, 100, "kern",
     "Meilenstein Ruf-Schwelle (gesamt)"),
    ("meilenstein_bonus_prozent", "int", 0, 50, "kern",
     "Meilenstein Bonus je Stufe (%)"),
    ("tanz_event_intervall", "int", 20, 3600, "kern",
     "Tanz-Event Intervall (Sekunden)"),
    ("tanz_belohnung_geld", "int", 0, 100000, "kern",
     "Tanz beruhigen: Geld (EUR)"),
    ("tanz_belohnung_ruf", "int", 0, 1000, "kern",
     "Tanz beruhigen: Ruf"),
    ("essence_bonus_ab", "float", 1.0, 5.0, "kern",
     "Essence-App: Wochenbonus ab (Sterne)"),
    ("essence_strafe_unter", "float", 1.0, 5.0, "kern",
     "Essence-App: Strafe unter (Sterne)"),
]
LUA_KATEGORIEN = [("tempo", "Spieltempo & Tagesuhr"),
                  ("steuer", "Steuer & Geld"), ("handel", "Dorf-Handel & Margen"),
                  ("waffen", "Waffen & Baumarkt"),
                  ("synagoge", "Synagoge & Events"),
                  ("upgrades", "Upgrades an Werkbank & Anmeldung"),
                  ("kartoffel", "Kartoffel-Strafe & Herr Eisencode"),
                  ("roulette", "Illegales Roulette (Halle)"),
                  ("privat", "Privathaus, Auto, Einbruch & Reha"),
                  ("kern", "Personal, Meilensteine & Events")]
# Tempo-Schluessel: fehlen sie in einem alten Sende-Paket, bleibt der
# Wert aus scripts.lua (sonst der ruhige Standard) erhalten, statt zu
# scheitern. Alle anderen Schluessel bleiben Pflicht wie bisher.
LUA_TEMPO_OPTIONAL = {"tag_dauer_sek": 720, "steuer_woche_sek": 240,
                      "ziel_dauer_sek": 180}
# Neue Live-Studio-v4-Schluessel: fehlen sie in einem alten Sende-Paket
# (z. B. noch offene alte Studio-Ansicht im Browser), bleibt der Wert
# aus scripts.lua erhalten (sonst der hier hinterlegte Live-Standard),
# statt die ganze Speicherung zu verwerfen. So kann ein alter Client
# die neuen Systeme nie versehentlich auf Null setzen.
LUA_NEUE_OPTIONAL = {
    "preis_messer": 25, "preis_schlaeger": 40,
    "kartoffel_min": 22, "kartoffel_max": 38, "kartoffel_sek": 4.5,
    "kartoffel_lohn_cent": 3, "kartoffel_ruf_schwelle": 55,
    "kartoffel_lv1": 45, "kartoffel_lv2": 95, "kartoffel_lv3": 190,
    "kartoffel_lv4": 360, "kartoffel_lv5": 650,
    "eisencode_chance": 50, "eisencode_sek": 300,
    "eisencode_bonus_geld": 35, "eisencode_bonus_ruf": 6,
    "eisencode_strafe_geld": 30, "eisencode_strafe_ruf": 10,
    "roulette_intervall_sek": 150, "roulette_erster_sek": 90,
    "roulette_zeit_sek": 120, "roulette_melde_strafe": 25,
    "roulette_melde_ruf": -8, "roulette_aggr_schwelle": 60,
    "roulette_raub_prozent": 35, "roulette_beschmutzt_sek": 45,
    "roulette_abwehr_taps": 12, "roulette_beschwerde_chance": 30,
    "roulette_einsatz1": 5, "roulette_einsatz2": 10,
    "roulette_einsatz3": 20,
    "priv_haus_stufe1": 350, "priv_haus_stufe2": 900,
    "priv_haus_stufe3": 2200, "priv_auto_stufe1": 250,
    "priv_auto_stufe2": 750, "priv_auto_stufe3": 1800,
    "ueberfall_basis_pct": 1, "ueberfall_skala": 1200,
    "ueberfall_max_pct": 65, "folge_chance_pct": 70,
    "raub_verhandeln_pct": 55, "raub_abwehr_basis_pct": 45,
    "raub_abwehr_stamina_pct": 30, "raub_flucht_pct": 65,
    "raub_teil_pct": 10, "raub_diebstahl_pct": 25,
    "raub_schaden_pct": 20, "seminar_kosten": 1500,
    "seminar_tage": 3, "gutachten_erfolg_pct": 60,
    "entzug_dauer_sek": 180, "zig_kosten": 5, "alkohol_kosten": 8,
    "haus_schlaf_ruf": 2, "haus_essen_ruf": 1, "haus_dusche_ruf": 1,
    "personal_kueche": 120, "personal_putz": 140,
    "personal_sicherheit": 180, "personal_sach": 220,
    "personal_kueche_eur1": 6, "personal_kueche_eur2": 12,
    "personal_kueche_eur3": 20, "personal_putz_eur1": 5,
    "personal_putz_eur2": 10, "personal_putz_eur3": 18,
    "personal_sach_eur1": 12, "personal_sach_eur2": 25,
    "personal_sach_eur3": 45, "personal_kueche_sek1": 20,
    "personal_kueche_sek2": 14, "personal_kueche_sek3": 10,
    "personal_putz_reinig_sek1": 30, "personal_putz_reinig_sek2": 25,
    "personal_putz_reinig_sek3": 20, "personal_putz_ruf_sek": 45,
    "personal_sach_sek1": 45, "personal_sach_sek2": 30,
    "personal_sach_sek3": 20, "personal_sicherheit_zeit_prozent": 40,
    "meilenstein_geld1": 100, "meilenstein_geld4": 500,
    "meilenstein_geld7": 1500, "meilenstein_geld9": 3000,
    "meilenstein_ruf": 85, "meilenstein_bonus_prozent": 5,
    "tanz_event_intervall": 210, "tanz_belohnung_geld": 12,
    "tanz_belohnung_ruf": 3, "essence_bonus_ab": 4.2,
    "essence_strafe_unter": 2.5,
}
LUA_OPTIONAL_DEFAULTS = dict(LUA_TEMPO_OPTIONAL)
LUA_OPTIONAL_DEFAULTS.update(LUA_NEUE_OPTIONAL)
LUA_SPEC_BY_KEY = {e[0]: e for e in LUA_SPEC}


def _lua_block_span(text, name):
    """Start- und Endindex der Tabelle `name = { ... }` (Klammerzaehlung)."""
    m = re.search(r"\b" + re.escape(name) + r"\s*=\s*\{", text)
    if not m:
        return None
    depth = 0
    for i in range(m.end() - 1, len(text)):
        if text[i] == "{":
            depth += 1
        elif text[i] == "}":
            depth -= 1
            if depth == 0:
                return m.start(), i + 1
    return None


def _lua_block(text, name):
    span = _lua_block_span(text, name)
    if span is None:
        return None
    return text[span[0]:span[1]]


def _parse_missionen(text, fehler):
    """Alle Missionen der MISSIONEN-Tabelle in Reihenfolge der Datei.

    Pro Eintrag werden id und titel getrennt gelesen, damit Anzahl
    (6, 10 oder mehr) und genaue Feldlage im Eintrag keine Rolle
    spielen. Unvollstaendige Eintraege landen als Fehlerhinweis in
    `fehler`, statt still zu verschwinden."""
    span = _lua_block_span(text, "MISSIONEN")
    if span is None:
        fehler.append("MISSIONEN-Tabelle fehlt")
        return []
    block = text[span[0]:span[1]]
    missionen = []
    for eintrag in re.finditer(r"\{[^{}]*\}", block):
        roh = eintrag.group(0)
        idm = re.search(r'\bid\s*=\s*"([^"]+)"', roh)
        titelm = re.search(r'\btitel\s*=\s*"([^"]*)"', roh)
        if not idm or not titelm:
            fehler.append("Missionen: Eintrag ohne id/titel "
                          "uebersprungen")
            continue
        eintrag = {"id": idm.group(1), "titel": titelm.group(1)}
        # Optionale Belohnung im Eintrag (falls je vorhanden) mitlesen,
        # damit die Story-Karten EUR/Ruf aus den Daten zeigen koennen.
        gm = re.search(r"\b(?:geld|belohnung_geld)\s*=\s*(-?\d+(?:\.\d+)?)",
                       roh)
        if gm:
            eintrag["geld"] = int(float(gm.group(1)))
        rm = re.search(r"\b(?:ruf|belohnung_ruf)\s*=\s*(-?\d+(?:\.\d+)?)",
                       roh)
        if rm:
            eintrag["ruf"] = int(float(rm.group(1)))
        missionen.append(eintrag)
    id_anzahl = len(re.findall(r'\bid\s*=\s*"[^"]+"', block))
    if id_anzahl != len(missionen):
        fehler.append("Missionen: Eintraege konnten nicht "
                      "vollstaendig gelesen werden")
    return missionen


def parse_lua(text):
    cfg_block = _lua_block(text, "CFG")
    if cfg_block is None:
        raise ValueError("scripts.lua: CFG-Tabelle nicht gefunden.")
    cfg = {}
    fehler = []
    for key, art, lo, hi, kat, label in LUA_SPEC:
        m = re.search(r"\b" + re.escape(key) + r"\s*=\s*(-?\d+(?:\.\d+)?|true|false)",
                      cfg_block)
        if not m:
            cfg[key] = None
            fehler.append(f"{key} fehlt in CFG")
            continue
        roh = m.group(1)
        if art == "bool":
            cfg[key] = roh == "true"
        else:
            cfg[key] = int(float(roh)) if "." not in roh else float(roh)
    missionen = _parse_missionen(text, fehler)
    return cfg, missionen, fehler


def lua_config_info():
    if not LUA_FILE.is_file():
        raise ValueError("scripts.lua nicht gefunden.")
    text = LUA_FILE.read_text(encoding="utf-8")
    cfg, missionen, fehler = parse_lua(text)
    st = LUA_FILE.stat()
    return {
        "cfg": {e[0]: {"wert": cfg.get(e[0]), "art": e[1], "min": e[2],
                       "max": e[3], "kategorie": e[4], "label": e[5]}
                for e in LUA_SPEC},
        "marginen_hinweise": [
            {"kauf": "dorf_reinigung", "lieferung": "dorf_liefer_reinigung",
             "label": "Reinigung (Baumarkt) → Lieferung Reinigung"},
            {"kauf": "dorf_werkzeug", "lieferung": "dorf_liefer_werkzeug",
             "label": "Werkzeug (Baumarkt) → Lieferung Werkzeug"},
            {"kauf": "dorf_essen", "lieferung": "dorf_liefer_kueche",
             "label": "Essen (Nahversorger) → Lieferung Küche"},
            {"kauf": "dorf_sprit", "lieferung": "dorf_liefer_fahrzeug",
             "label": "Sprit (Tankstelle) → Lieferung Fahrzeug"},
        ],
        "missionen": missionen,
        "missionen_anzahl": len(missionen),
        "kategorien": [{"id": k, "label": v} for k, v in LUA_KATEGORIEN],
        "fehler": fehler,
        "quelltext": text,
        "quelle": {"datei": "scripts.lua", "bytes": st.st_size,
                   "stand": _iso(st.st_mtime)},
        "studio_version": "v6",
        "zeit_utc": _iso(time.time()),
    }


def _lua_wert_token(key, wert):
    _k, art, lo, hi, _kat, _label = LUA_SPEC_BY_KEY[key]
    if art == "bool":
        if not isinstance(wert, bool):
            raise ValueError(f"{key}: muss true/false sein.")
        return "true" if wert else "false"
    if isinstance(wert, bool) or not isinstance(wert, (int, float)):
        raise ValueError(f"{key}: muss eine Zahl sein.")
    f = float(wert)
    if not math.isfinite(f) or not lo <= f <= hi:
        raise ValueError(f"{key}: Wert {wert} ausserhalb {lo}..{hi}")
    return str(int(f)) if f == int(f) else str(f)


def build_lua_text(text, cfg_neu, missionen_neu):
    """Nur die CFG-Zahlen und die Missionstitel ersetzen; alles andere
    im Lua-Quelltext bleibt unveraendert (Funktionen, Kommentare)."""
    if not isinstance(cfg_neu, dict):
        raise ValueError("Lua-Config braucht ein Objekt 'cfg'.")
    cfg_neu = dict(cfg_neu)
    unbekannt = sorted(set(cfg_neu) - set(LUA_SPEC_BY_KEY))
    if unbekannt:
        raise ValueError("Unbekannte CFG-Schluessel: " + ", ".join(unbekannt))
    cfg_alt, missionen_alt, _f = parse_lua(text)
    # Alte Pakete ohne die neuen Tempo- und v4-Schluessel bleiben
    # gueltig: fehlende Werte kommen aus der Datei (sonst Standard).
    for key, standard in LUA_OPTIONAL_DEFAULTS.items():
        if key not in cfg_neu:
            wert_alt = cfg_alt.get(key)
            cfg_neu[key] = (wert_alt if isinstance(wert_alt, (int, float))
                            and not isinstance(wert_alt, bool) else standard)
    fehlt = [e[0] for e in LUA_SPEC if e[0] not in cfg_neu]
    if fehlt:
        raise ValueError("CFG-Schluessel fehlen: " + ", ".join(fehlt))
    # Querpruefung wie im Spiel-Leser: Schalpflicht-Untergrenze darf
    # die Obergrenze nicht uebersteigen (sonst leere Zufallsmenge).
    try:
        kmin = float(cfg_neu.get("kartoffel_min"))
        kmax = float(cfg_neu.get("kartoffel_max"))
    except (TypeError, ValueError):
        raise ValueError("kartoffel_min/max: muss eine Zahl sein.")
    if kmin > kmax:
        raise ValueError("kartoffel_min darf nicht groesser als "
                         "kartoffel_max sein.")
    if not isinstance(missionen_neu, list):
        raise ValueError("Lua-Config braucht eine Liste 'missionen'.")
    alt_ids = [m["id"] for m in missionen_alt]
    neu_by_id = {}
    for m in missionen_neu:
        if not isinstance(m, dict) or not isinstance(m.get("id"), str):
            raise ValueError("Mission ohne gueltige Kennung.")
        titel = m.get("titel")
        if (not isinstance(titel, str) or not titel.strip()
                or len(titel) > 80 or '"' in titel or "\\" in titel
                or "\n" in titel or "\r" in titel
                or "{" in titel or "}" in titel):
            raise ValueError(f"Mission {m['id']}: Titel ungueltig "
                             "(1..80 Zeichen, kein Anführungszeichen, "
                             "keine Klammern).")
        if m["id"] in neu_by_id:
            raise ValueError(f"Mission {m['id']}: Kennung doppelt "
                             "gesendet.")
        neu_by_id[m["id"]] = titel.strip()
    if sorted(neu_by_id) != sorted(alt_ids):
        raise ValueError("Missionen: Kennungen muessen genau bleiben: "
                         + ", ".join(alt_ids) + ".")
    neu = text
    # CFG-Werte nur innerhalb der CFG-Tabelle ersetzen, damit
    # Kommentare und Funktionskoerper unveraendert bleiben.
    cfg_span = _lua_block_span(neu, "CFG")
    if cfg_span is None:
        raise ValueError("CFG-Tabelle in scripts.lua nicht gefunden.")
    cfg_block = neu[cfg_span[0]:cfg_span[1]]
    for key in LUA_SPEC_BY_KEY:
        token = _lua_wert_token(key, cfg_neu[key])
        pat = re.compile(r"(\b" + re.escape(key) + r"\s*=\s*)[^,\n}]+")
        cfg_block, n = pat.subn(lambda m: m.group(1) + token,
                                cfg_block, count=1)
        if n != 1:
            raise ValueError(f"{key}: Zuordnung in scripts.lua "
                             "nicht gefunden.")
    neu = neu[:cfg_span[0]] + cfg_block + neu[cfg_span[1]:]
    # Missionstitel nur innerhalb ihres Eintrags ersetzen. So bleibt
    # die Eintragsform (Leerzeichen, Feldlage, Reihenfolge) erhalten,
    # egal wie viele Missionen die Tabelle enthaelt.
    miss_span = _lua_block_span(neu, "MISSIONEN")
    if miss_span is None:
        raise ValueError("MISSIONEN-Tabelle in scripts.lua nicht "
                         "gefunden.")

    def _titel_ersetzen(eintrag):
        roh = eintrag.group(0)
        idm = re.search(r'\bid\s*=\s*"([^"]+)"', roh)
        if not idm or idm.group(1) not in neu_by_id:
            return roh
        mid = idm.group(1)
        neu_roh, n = re.subn(
            r'(\btitel\s*=\s*")[^"]*(")',
            lambda m: m.group(1) + neu_by_id[mid] + m.group(2),
            roh, count=1)
        if n != 1:
            raise ValueError(f"Mission {mid}: Titel in scripts.lua "
                             "nicht gefunden.")
        return neu_roh

    miss_block_neu = re.sub(r"\{[^{}]*\}", _titel_ersetzen,
                            neu[miss_span[0]:miss_span[1]])
    neu = neu[:miss_span[0]] + miss_block_neu + neu[miss_span[1]:]
    # Selbstprobe: Der neue Text muss exakt die gewollten Werte ergeben.
    cfg_probe, missionen_probe, fehler = parse_lua(neu)
    if fehler:
        raise ValueError("Neue scripts.lua ungueltig: " + "; ".join(fehler))
    for key in LUA_SPEC_BY_KEY:
        soll = cfg_neu[key]
        ist = cfg_probe.get(key)
        if isinstance(soll, bool):
            ok = ist is soll
        else:
            ok = ist is not None and float(ist) == float(soll)
        if not ok:
            raise ValueError(f"Selbstprobe fehlgeschlagen bei {key}.")
    if len(missionen_probe) != len(alt_ids):
        raise ValueError("Selbstprobe fehlgeschlagen bei der "
                         "Missionen-Anzahl.")
    for m in missionen_probe:
        if neu_by_id.get(m["id"]) != m["titel"]:
            raise ValueError(f"Selbstprobe fehlgeschlagen bei Mission {m['id']}.")
    return neu


def save_lua(cfg_neu, missionen_neu):
    if not LUA_FILE.is_file():
        raise ValueError("scripts.lua nicht gefunden.")
    text = LUA_FILE.read_text(encoding="utf-8")
    neu = build_lua_text(text, cfg_neu, missionen_neu)
    backup = _backup_files([LUA_FILE])
    tmp = LUA_FILE.with_suffix(".lua.tmp")
    tmp.write_text(neu, encoding="utf-8")
    tmp.replace(LUA_FILE)
    return backup, neu


# ---------------- Studio: Regel-Bloecke (scripts.lua, on_event) ----------------
# Baukasten-Schnittmenge: feste Ausloeser, Bedingungen und Aktionen. Die
# erzeugten Bloecke stehen in on_event(name, a, b) zwischen den Markern
# STUDIO_BLOCKS_START/END; Handcode ausserhalb bleibt immer unveraendert.
# Spurwerte (Geld/Ruf/Tag) liest der erzeugte Lua-Code live aus dem
# Spielstand (spiel_stand); die belegten Nutzlasten a/b bleiben als
# Rueckfall. Aktionen wirken echt im Spiel ueber die Bruecke
# (spiel_geld/spiel_ruf/spiel_ton, je mit type-Guard) und zeigen
# HUD-Meldungen; nur der Bonus-Multiplikator bleibt ein Lua-Zaehler.
BLOCK_AUSLOESER = [
    ("woche_ende", "tax_week", "Woche endet (Steuerpruefung)"),
    ("beschwerde_neu", "roulette_complaint", "Neue Beschwerde (Roulette)"),
    ("synagoge_start", "synagogue_triggered", "Synagoge startet"),
    ("mission_erledigt", "mission_done", "Mission erledigt"),
    ("bulli_fahrt", "bulli_unload", "Bulli-Fahrt abgeschlossen (Abladen)"),
    ("tageskreis_fertig", "tageskreis_complete", "Tageskreis fertig"),
    ("kauf_dorf", "village_buy", "Kauf im Dorf"),
    ("roulette_start", "roulette_triggered", "Roulette startet"),
]
BLOCK_AUSLOESER_IDS = {e[0] for e in BLOCK_AUSLOESER}
BLOCK_AUSLOESER_EREIGNIS = {e[0]: e[1] for e in BLOCK_AUSLOESER}
BLOCK_AUSLOESER_LABEL = {e[0]: e[2] for e in BLOCK_AUSLOESER}
BLOCK_BEDINGUNGEN = [
    ("ruf_lt", "Ruf kleiner als"), ("ruf_ge", "Ruf mindestens"),
    ("geld_lt", "Geld kleiner als"), ("geld_ge", "Geld mindestens"),
    ("tag_ge", "Tag mindestens"), ("immer", "immer"),
]
BLOCK_BEDINGUNG_IDS = {e[0] for e in BLOCK_BEDINGUNGEN}
BLOCK_BEDINGUNG_LABEL = dict(BLOCK_BEDINGUNGEN)
BLOCK_AKTIONEN = [
    ("geld", "Geld in EUR (plus/minus)"), ("ruf", "Ruf (plus/minus)"),
    ("meldung", "HUD-Meldung"), ("ton", "Ton abspielen"),
    ("bonus", "Bonus-Multiplikator"),
]
BLOCK_AKTION_IDS = {e[0] for e in BLOCK_AKTIONEN}
BLOCK_AKTION_LABEL = dict(BLOCK_AKTIONEN)
BLOCK_TOENE = ("Click", "Event", "Cash", "Warn", "Upgrade")
# Ton-Kennung -> echte Mixer-ID der C++-Bruecke (spiel_ton):
# audioTone 0/1/2 und sfxPlay 6/7 (C++ klemmt ungueltige IDs weg).
BLOCK_TON_IDS = {"Click": 0, "Event": 1, "Warn": 2, "Cash": 6, "Upgrade": 7}
BLOCK_MARKER_START = "-- STUDIO_BLOCKS_START"
BLOCK_MARKER_END = "-- STUDIO_BLOCKS_END"
BLOCK_MAX_ANZAHL = 50
BLOCK_MAX_AKTIONEN = 8
BLOCK_ID_RE = re.compile(r"^[a-z0-9][a-z0-9\-]{0,39}$")
# Ereignisse, deren b-Wert der aktuelle Geldstand ist (belegt in C++):
BLOCK_GELD_EVENTS = (
    "boot", "caregiver_hired", "bank_credit", "village_talk", "village_bank",
    "phone_call", "weapon_buy", "supply_buy", "seminar_start", "home_action",
    "priv_house_buy", "priv_car_buy", "synagogue_timeout",
    "assessment_pass", "assessment_fail", "roulette_complaint",
    "roulette_timeout",
)
BLOCK_VORLAGEN = [
    {"id": "vorlage-willkommens-bonus", "name": "Willkommens-Bonus",
     "aktiv": True, "ausloeser": "woche_ende",
     "bedingung": {"art": "immer", "wert": 0},
     "aktionen": [{"art": "geld", "wert": 20}, {"art": "ruf", "wert": 2},
                  {"art": "meldung", "wert": "Willkommen in Hesepe!"},
                  {"art": "ton", "wert": "Click"}]},
    {"id": "vorlage-ruf-rettung", "name": "Ruf-Rettung",
     "aktiv": True, "ausloeser": "beschwerde_neu",
     "bedingung": {"art": "ruf_lt", "wert": 40},
     "aktionen": [{"art": "ruf", "wert": 5},
                  {"art": "meldung", "wert": "Ruf gerettet - weiter so!"},
                  {"art": "ton", "wert": "Upgrade"}]},
    {"id": "vorlage-fleiss-praemie", "name": "Fleiss-Praemie",
     "aktiv": True, "ausloeser": "tageskreis_fertig",
     "bedingung": {"art": "immer", "wert": 0},
     "aktionen": [{"art": "geld", "wert": 15},
                  {"art": "ton", "wert": "Cash"}]},
    {"id": "vorlage-hesepe-nachtzuschlag", "name": "Hesepe-Nachtzuschlag",
     "aktiv": True, "ausloeser": "woche_ende",
     "bedingung": {"art": "geld_lt", "wert": 100},
     "aktionen": [{"art": "geld", "wert": 30},
                  {"art": "bonus", "wert": 1.5}]},
    {"id": "vorlage-musterheim-belohnung", "name": "Musterheim-Belohnung",
     "aktiv": True, "ausloeser": "mission_erledigt",
     "bedingung": {"art": "immer", "wert": 0},
     "aktionen": [{"art": "geld", "wert": 50}, {"art": "ruf", "wert": 3},
                  {"art": "meldung", "wert": "Musterheim-Belohnung!"},
                  {"art": "ton", "wert": "Upgrade"}]},
]


def _block_text(wert, wo, max_laenge=80):
    if (not isinstance(wert, str) or not wert.strip()
            or len(wert) > max_laenge or '"' in wert or "\\" in wert
            or "\n" in wert or "\r" in wert or "{" in wert or "}" in wert):
        raise ValueError(
            f"{wo}: Text ungueltig (1..{max_laenge} Zeichen, ohne "
            "Anfuehrungszeichen und Sonderzeichen).")
    return wert


def _block_int(wert, wo, lo, hi):
    if isinstance(wert, bool) or not isinstance(wert, (int, float)):
        raise ValueError(f"{wo}: muss eine ganze Zahl sein.")
    f = float(wert)
    if not math.isfinite(f) or f != int(f) or not lo <= f <= hi:
        raise ValueError(f"{wo}: Wert {wert} ausserhalb {lo}..{hi}.")
    return int(f)


def validate_blocks(data):
    """Baukasten-Bloecke strikt pruefen und zu kanonischen Eintraegen formen."""
    if not isinstance(data, list):
        raise ValueError("Regel-Bloecke brauchen eine Liste 'bloecke'.")
    if len(data) > BLOCK_MAX_ANZAHL:
        raise ValueError(f"Hoestens {BLOCK_MAX_ANZAHL} Bloecke erlaubt.")
    out = []
    ids = set()
    for pos, roh in enumerate(data):
        wo = f"Block {pos + 1}"
        if not isinstance(roh, dict):
            raise ValueError(f"{wo}: muss ein Objekt sein.")
        unbekannt = set(roh) - {"id", "aktiv", "name", "ausloeser",
                                "bedingung", "aktionen"}
        if unbekannt:
            raise ValueError(f"{wo}: unbekannte Felder: "
                             + ", ".join(sorted(unbekannt)))
        bid = roh.get("id")
        if bid is None or bid == "":
            bid = f"block-{pos + 1}"
        if not isinstance(bid, str) or not BLOCK_ID_RE.match(bid):
            raise ValueError(f"{wo}: Kennung '{bid}' ungueltig (a-z, 0-9, "
                             "Bindestrich, bis 40 Zeichen).")
        if bid in ids:
            raise ValueError(f"{wo}: Kennung '{bid}' doppelt.")
        ids.add(bid)
        aktiv = roh.get("aktiv", True)
        if not isinstance(aktiv, bool):
            raise ValueError(f"{wo}: 'aktiv' muss true/false sein.")
        name = roh.get("name") or ""
        if name:
            name = _block_text(name, wo + " Name", 40)
        ausloeser = roh.get("ausloeser")
        if ausloeser not in BLOCK_AUSLOESER_IDS:
            raise ValueError(f"{wo}: Ausloeser '{ausloeser}' ungueltig.")
        bed_roh = roh.get("bedingung")
        if not isinstance(bed_roh, dict) or set(bed_roh) - {"art", "wert"}:
            raise ValueError(f"{wo}: Bedingung braucht 'art' und 'wert'.")
        bart = bed_roh.get("art")
        if bart not in BLOCK_BEDINGUNG_IDS:
            raise ValueError(f"{wo}: Bedingung '{bart}' ungueltig.")
        if bart == "immer":
            bwert = 0
        elif bart.startswith("ruf_"):
            bwert = _block_int(bed_roh.get("wert"), wo + " Ruf-Schwelle",
                               0, 10000)
        elif bart.startswith("geld_"):
            bwert = _block_int(bed_roh.get("wert"), wo + " Geld-Schwelle",
                               0, 1000000)
        else:
            bwert = _block_int(bed_roh.get("wert"), wo + " Tag-Schwelle",
                               0, 100000)
        akt_roh = roh.get("aktionen")
        if (not isinstance(akt_roh, list)
                or not 1 <= len(akt_roh) <= BLOCK_MAX_AKTIONEN):
            raise ValueError(f"{wo}: 1..{BLOCK_MAX_AKTIONEN} Aktionen "
                             "noetig.")
        aktionen = []
        for apos, akt in enumerate(akt_roh):
            awo = f"{wo} Aktion {apos + 1}"
            if not isinstance(akt, dict) or set(akt) - {"art", "wert"}:
                raise ValueError(f"{awo}: braucht 'art' und 'wert'.")
            aart = akt.get("art")
            awert = akt.get("wert")
            if aart not in BLOCK_AKTION_IDS:
                raise ValueError(f"{awo}: Aktion '{aart}' ungueltig.")
            if aart == "geld":
                awert = _block_int(awert, awo, -100000, 100000)
            elif aart == "ruf":
                awert = _block_int(awert, awo, -10000, 10000)
            elif aart == "meldung":
                awert = _block_text(awert, awo, 80)
            elif aart == "ton":
                if awert not in BLOCK_TOENE:
                    raise ValueError(f"{awo}: Ton '{awert}' ungueltig.")
            else:  # bonus
                if (isinstance(awert, bool)
                        or not isinstance(awert, (int, float))
                        or not math.isfinite(float(awert))
                        or not 0.1 <= float(awert) <= 10):
                    raise ValueError(f"{awo}: Bonus-Multiplikator muss "
                                     "zwischen 0.1 und 10 liegen.")
                awert = round(float(awert), 2)
            aktionen.append({"art": aart, "wert": awert})
        out.append({
            "id": bid, "name": name, "aktiv": aktiv,
            "ausloeser": ausloeser,
            "bedingung": {"art": bart, "wert": bwert},
            "aktionen": aktionen,
        })
    return out


def _block_bedingung_lua(bed):
    art, wert = bed["art"], bed["wert"]
    if art == "immer":
        return None
    if art == "ruf_lt":
        return f"studio_ruf ~= nil and studio_ruf < {wert}"
    if art == "ruf_ge":
        return f"studio_ruf ~= nil and studio_ruf >= {wert}"
    if art == "geld_lt":
        return f"studio_geld ~= nil and studio_geld < {wert}"
    if art == "geld_ge":
        return f"studio_geld ~= nil and studio_geld >= {wert}"
    return f"(studio_tag or 0) >= {wert}"


def _block_aktion_lua(akt):
    art, wert = akt["art"], akt["wert"]
    if art == "geld":
        zeichen = "+" if wert >= 0 else ""
        return [f'if type(spiel_geld) == "function" then spiel_geld({wert}) end',
                f'spiel_info("Studio: {zeichen}{wert} EUR Bonus")']
    if art == "ruf":
        zeichen = "+" if wert >= 0 else ""
        return [f'if type(spiel_ruf) == "function" then spiel_ruf({wert}) end',
                f'spiel_info("Studio: {zeichen}{wert} Ruf")']
    if art == "meldung":
        return [f'spiel_info("{wert}")']
    if art == "ton":
        return [f'if type(spiel_ton) == "function" then '
                f'spiel_ton({BLOCK_TON_IDS[wert]}) end',
                f'spiel_log("Studio-Ton: {wert}")']
    return [f"studio_bonus_multi = (studio_bonus_multi or 1) * {wert:g}",
            'spiel_log("Studio-Bonus-Multiplikator: " '
            '.. tostring(studio_bonus_multi))']


def blocks_to_lua(bloecke):
    """Kanonische Bloecke zu Lua-Zeilen (mit Markern) uebersetzen."""
    zeilen = [
        BLOCK_MARKER_START,
        "-- Regel-Bloecke aus der Studio-Oberflaeche (WENN/FALLS/DANN).",
        "-- Handcode ausserhalb der Marker bleibt unveraendert.",
        "  -- Live-Spielstand (spiel_stand) hat Vorrang, sonst Nutzlasten (a/b):",
    ]
    teile = [f'name == "{e}"' for e in BLOCK_GELD_EVENTS]
    for i in range(0, len(teile), 4):
        chunk = " or ".join(teile[i:i + 4])
        praefix = "  if " if i == 0 else "     or "
        suffix = " then" if i + 4 >= len(teile) else ""
        zeilen.append(praefix + chunk + suffix)
    zeilen += [
        "    studio_geld = b",
        "  end",
        '  if name == "tageskreis_complete" then',
        "    studio_geld = a",
        "    studio_ruf = b",
        "    studio_tag = (studio_tag or 0) + 1",
        "  end",
        '  if name == "seminar_checkin" then',
        "    if b > (studio_tag or 0) then studio_tag = b end",
        "  end",
    ]
    zeilen += [
        '  local st = (type(spiel_stand) == "function") and spiel_stand() or {}',
        "  if st.geld ~= nil then studio_geld = st.geld end",
        "  if st.ruf ~= nil then studio_ruf = st.ruf end",
        "  if st.tag ~= nil then studio_tag = st.tag end",
    ]
    for block in bloecke:
        zeilen.append("-- @@BLOCK " + json.dumps(
            block, ensure_ascii=False, separators=(",", ":")))
        label = block.get("name") or BLOCK_AUSLOESER_LABEL[block["ausloeser"]]
        if not block["aktiv"]:
            zeilen.append(f"  -- Block inaktiv: {block['id']} ({label})")
            continue
        if block["ausloeser"] == "beschwerde_neu":
            kopf = 'if name == "roulette_complaint" or name == "complaint_new" then'
        else:
            ereignis = BLOCK_AUSLOESER_EREIGNIS[block["ausloeser"]]
            kopf = f'if name == "{ereignis}" then'
        zeilen.append("  " + kopf)
        zeilen.append(f"    -- {label} [{block['id']}]")
        bed_lua = _block_bedingung_lua(block["bedingung"])
        innen = "    "
        if bed_lua:
            zeilen.append(f"{innen}if {bed_lua} then")
            innen = "      "
        for akt in block["aktionen"]:
            for zl in _block_aktion_lua(akt):
                zeilen.append(innen + zl)
        if bed_lua:
            zeilen.append("    end")
        zeilen.append("  end")
    zeilen.append(BLOCK_MARKER_END)
    return "\n".join(zeilen) + "\n"


def splice_blocks(text, bloecke):
    """Erzeugten Abschnitt in scripts.lua einsetzen (vorhandene Marker
    ersetzen, sonst vor dem on_event-Abschluss einfuegen)."""
    neu_block = blocks_to_lua(bloecke).rstrip("\n")
    start = text.find(BLOCK_MARKER_START)
    ende = text.find(BLOCK_MARKER_END)
    if start >= 0 and ende > start:
        ende_mitte = ende + len(BLOCK_MARKER_END)
        return text[:start] + neu_block + text[ende_mitte:]
    if start >= 0 or ende >= 0:
        raise ValueError("Studio-Marker in scripts.lua unvollstaendig "
                         "(nur einer der beiden Marker gefunden).")
    kern = text.rstrip("\n")
    if not kern.endswith("end"):
        raise ValueError("scripts.lua endet nicht mit der on_event-Funktion.")
    pos = kern.rfind("\nend")
    if pos < 0:
        raise ValueError("on_event-Abschluss in scripts.lua nicht gefunden.")
    return kern[:pos] + "\n" + neu_block + kern[pos:] + "\n"


def parse_blocks(text):
    """Bloecke aus den @@BLOCK-Zeilen zwischen den Markern lesen."""
    start = text.find(BLOCK_MARKER_START)
    ende = text.find(BLOCK_MARKER_END)
    if start < 0 or ende < 0 or ende < start:
        return [], False
    bloecke = []
    for zeile in text[start:ende].splitlines():
        z = zeile.strip()
        if z.startswith("-- @@BLOCK "):
            bloecke.append(json.loads(z[len("-- @@BLOCK "):]))
    return validate_blocks(bloecke), True


def lua_blocks_info():
    if not LUA_FILE.is_file():
        raise ValueError("scripts.lua nicht gefunden.")
    text = LUA_FILE.read_text(encoding="utf-8")
    bloecke, vorhanden = parse_blocks(text)
    st = LUA_FILE.stat()
    return {
        "ok": True,
        "bloecke": bloecke,
        "marker_vorhanden": vorhanden,
        "katalog": {
            "ausloeser": [{"id": e[0], "ereignis": e[1], "label": e[2]}
                          for e in BLOCK_AUSLOESER],
            "bedingungen": [{"id": e[0], "label": e[1]}
                            for e in BLOCK_BEDINGUNGEN],
            "aktionen": [{"id": e[0], "label": e[1]}
                         for e in BLOCK_AKTIONEN],
            "toene": list(BLOCK_TOENE),
        },
        "vorlagen": BLOCK_VORLAGEN,
        "limits": {"bloecke_max": BLOCK_MAX_ANZAHL,
                   "aktionen_max": BLOCK_MAX_AKTIONEN},
        "studio_version": "v6",
        "quelle": {"datei": "scripts.lua", "bytes": st.st_size,
                   "stand": _iso(st.st_mtime)},
        "zeit_utc": _iso(time.time()),
    }


def save_lua_blocks(bloecke):
    if not LUA_FILE.is_file():
        raise ValueError("scripts.lua nicht gefunden.")
    text = LUA_FILE.read_text(encoding="utf-8")
    neu = splice_blocks(text, bloecke)
    backup = _backup_files([LUA_FILE])
    tmp = LUA_FILE.with_suffix(".lua.tmp")
    tmp.write_text(neu, encoding="utf-8")
    tmp.replace(LUA_FILE)
    return backup, neu


# ---------------- Studio v6: Regel-Simulator (nur lesend) ----------------
# Gleiche Auswertung wie das erzeugte Lua: Bedingungen lesen den Stand
# vor dem Ereignis, Aktionen sammeln Geld/Ruf-Deltas, HUD-Meldungen
# (Geld/Ruf-Aktionen melden wie im Spiel zusaetzlich kurz), Toene und
# den Bonus-Multiplikator. Die Oberflaeche rechnet dieselbe Logik
# zusaetzlich direkt im Browser (studio.js, v6-LOGIK-Abschnitt).

def _sim_bedingung(bed, geld, ruf, tag):
    """(erfuellt, Grund) einer Bedingung gegen den simulierten Stand."""
    art, wert = bed["art"], bed["wert"]
    if art == "immer":
        return True, "Bedingung immer erfuellt"
    if art == "ruf_lt":
        if ruf < wert:
            return True, f"Bedingung erfuellt: ruf {ruf} < {wert}"
        return False, f"ruf {ruf} >= {wert} nicht erfuellt"
    if art == "ruf_ge":
        if ruf >= wert:
            return True, f"Bedingung erfuellt: ruf {ruf} >= {wert}"
        return False, f"ruf {ruf} < {wert} nicht erfuellt"
    if art == "geld_lt":
        if geld < wert:
            return True, f"Bedingung erfuellt: geld {geld} < {wert}"
        return False, f"geld {geld} >= {wert} nicht erfuellt"
    if art == "geld_ge":
        if geld >= wert:
            return True, f"Bedingung erfuellt: geld {geld} >= {wert}"
        return False, f"geld {geld} < {wert} nicht erfuellt"
    if tag >= wert:
        return True, f"Bedingung erfuellt: tag {tag} >= {wert}"
    return False, f"tag {tag} < {wert} nicht erfuellt"


def simulate_blocks(bloecke, ereignis, geld, ruf, tag):
    """Testlauf ueber kanonische Bloecke (validate_blocks-Ausgabe)."""
    if ereignis not in BLOCK_AUSLOESER_IDS:
        raise ValueError(f"Ereignis '{ereignis}' ungueltig.")
    ergebnisse = []
    sum_geld = sum_ruf = 0
    bonus_faktor = 1.0
    sum_meldungen = []
    sum_toene = []
    for block in bloecke:
        erg = {"id": block["id"], "name": block.get("name") or "",
               "aktiv": bool(block["aktiv"]),
               "ausloeser": block["ausloeser"],
               "status": "uebersprungen", "grund": "",
               "geld_delta": 0, "ruf_delta": 0,
               "meldungen": [], "toene": [], "bonus_faktoren": []}
        if not block["aktiv"]:
            erg["status"] = "inaktiv"
            erg["grund"] = "Block ist deaktiviert"
        elif block["ausloeser"] != ereignis:
            label = BLOCK_AUSLOESER_LABEL[block["ausloeser"]]
            erg["status"] = "anderes_ereignis"
            erg["grund"] = (f"wartet auf Ereignis '{label}' "
                            f"({block['ausloeser']})")
        else:
            ok, grund = _sim_bedingung(block["bedingung"], geld, ruf, tag)
            erg["grund"] = grund
            if ok:
                erg["status"] = "treffer"
                for akt in block["aktionen"]:
                    aart, awert = akt["art"], akt["wert"]
                    if aart == "geld":
                        erg["geld_delta"] += awert
                        zeichen = "+" if awert >= 0 else ""
                        erg["meldungen"].append(
                            f"Studio: {zeichen}{awert} EUR Bonus")
                    elif aart == "ruf":
                        erg["ruf_delta"] += awert
                        zeichen = "+" if awert >= 0 else ""
                        erg["meldungen"].append(
                            f"Studio: {zeichen}{awert} Ruf")
                    elif aart == "meldung":
                        erg["meldungen"].append(awert)
                    elif aart == "ton":
                        erg["toene"].append(awert)
                    else:  # bonus
                        erg["bonus_faktoren"].append(awert)
                        bonus_faktor *= float(awert)
                sum_geld += erg["geld_delta"]
                sum_ruf += erg["ruf_delta"]
                sum_meldungen.extend(erg["meldungen"])
                sum_toene.extend(erg["toene"])
        ergebnisse.append(erg)
    return {
        "ok": True,
        "ereignis": ereignis,
        "stand": {"geld": geld, "ruf": ruf, "tag": tag},
        "ergebnisse": ergebnisse,
        "summen": {"geld_delta": sum_geld, "ruf_delta": sum_ruf,
                   "bonus_faktor": round(bonus_faktor, 4),
                   "meldungen": sum_meldungen, "toene": sum_toene},
        "studio_version": "v6",
    }


# ---------------- Studio: Bauen & Paketieren ----------------
_BUILD_LOCK = threading.Lock()
_BUILD_STATE_LOCK = threading.Lock()
_BUILD_STATE = {"laeuft": False, "target": None, "phase": None,
                "gestartet": None, "beendet": None, "exit_code": None,
                "log": []}


def _build_snapshot():
    with _BUILD_STATE_LOCK:
        snap = dict(_BUILD_STATE)
        snap["log"] = list(_BUILD_STATE["log"])
    # Eigener laufender Build steht schon im Zustand; ein zusaetzlicher
    # fremder Lauf wird nur gemeldet, wenn hier keiner laeuft.
    snap["externer_build"] = [] if snap["laeuft"] else _proc_build_pids()
    return snap


def _build_append(line):
    with _BUILD_STATE_LOCK:
        _BUILD_STATE["log"].append(line)
        del _BUILD_STATE["log"][:-600]


def _proc_build_pids():
    """PIDs laufender fester Build-Skripte (fremde Laeufe erkennen)."""
    out = []
    try:
        for p in Path("/proc").iterdir():
            if not p.name.isdigit():
                continue
            try:
                cmd = (p / "cmdline").read_bytes().replace(b"\0", b" ") \
                    .decode("utf-8", "ignore")
            except Exception:
                continue
            if "gui_server" in cmd:
                continue
            if any(mk in cmd for mk in ("build.sh", "make_iso.sh",
                                        "make_chd.sh", "ee-g++")):
                out.append(int(p.name))
    except Exception:
        pass
    return sorted(out)


def _run_build(target):
    skripte = BUILD_SCRIPTS_ALL if target == "all" else BUILD_SCRIPTS_ISO
    rc = 0
    try:
        for name in skripte:
            with _BUILD_STATE_LOCK:
                _BUILD_STATE["phase"] = name
            _build_append(f"$ bash {name}  (Ziel: {target})")
            proc = subprocess.Popen(
                ["bash", str(POC / name)], cwd=str(POC),
                stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                text=True, errors="replace", bufsize=1)
            assert proc.stdout is not None
            for line in proc.stdout:
                _build_append(line.rstrip("\n"))
            rc = proc.wait()
            _build_append(f"[{name}] Exit-Code {rc}")
            if rc != 0:
                break
    except Exception as e:
        _build_append(f"Build-Abbruch: {e}")
        rc = 1
    finally:
        with _BUILD_STATE_LOCK:
            _BUILD_STATE["laeuft"] = False
            _BUILD_STATE["beendet"] = _iso(time.time())
            _BUILD_STATE["exit_code"] = rc
            _BUILD_STATE["phase"] = None
        _BUILD_LOCK.release()


def start_build(target):
    """(HTTP-Code, Antwort). Nur feste Skripte, nie freie Eingabe."""
    if target not in ("all", "iso"):
        return 400, {"ok": False,
                     "error": "Ziel muss 'all' oder 'iso' sein."}
    if _BUILD_LOCK.locked():
        return 409, {"ok": False,
                     "error": "Ein Build laeuft bereits. Bitte warten, "
                              "bis er fertig ist.",
                     "build": _build_snapshot()}
    fremd = _proc_build_pids()
    if fremd:
        return 409, {"ok": False,
                     "error": "Auf dem Host laeuft bereits ein Build "
                              f"(PID {', '.join(str(p) for p in fremd)}).",
                     "build": _build_snapshot()}
    if not _BUILD_LOCK.acquire(blocking=False):
        return 409, {"ok": False,
                     "error": "Ein Build laeuft bereits. Bitte warten.",
                     "build": _build_snapshot()}
    with _BUILD_STATE_LOCK:
        _BUILD_STATE.update({
            "laeuft": True, "target": target,
            "phase": (BUILD_SCRIPTS_ALL if target == "all"
                      else BUILD_SCRIPTS_ISO)[0],
            "gestartet": _iso(time.time()), "beendet": None,
            "exit_code": None, "log": [],
        })
    _build_append(f"Build gestartet (Ziel: {target}).")
    threading.Thread(target=_run_build, args=(target,), daemon=True).start()
    return 202, {"ok": True, "target": target,
                 "message": f"Build '{target}' laeuft. Fortschritt unter "
                            "/api/studio/build-status oder im Studio."}


TYPES = {".html": "text/html; charset=utf-8", ".js": "text/javascript",
         ".css": "text/css; charset=utf-8", ".md": "text/plain; charset=utf-8",
         ".png": "image/png"}


def _iso(ts):
    return datetime.fromtimestamp(ts, timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ")


def frame_info():
    """(Pfad, Quelle, Alter in Sekunden) fuer /api/emulator.png und Status."""
    now = time.time()
    if LIVE_FRAME.is_file():
        age = now - LIVE_FRAME.stat().st_mtime
        if age < LIVE_MAX_AGE:
            return LIVE_FRAME, "live", round(age)
    if STILL_FRAME.is_file():
        return STILL_FRAME, "standbild", round(now - STILL_FRAME.stat().st_mtime)
    return None, "keins", None


def stream_mode():
    """Von start-live.sh geschrieben: 'hls' (echter Strom) oder 'png'."""
    try:
        m = (HERE / ".live-state" / "stream-mode.txt").read_text(
            encoding="utf-8").strip()
    except Exception:
        return "standbild"
    return m if m in ("hls", "png") else "standbild"


def live_fetch(name, query=""):
    """(Status, Content-Type, Bytes) fuer Playlist/Segment vom
    lokalen Medien-Server. Folgt der Cookie-Weiterleitung des Servers;
    laeuft eine Sitzung ab (Neustart des Stroms), wird sie verworfen
    und frisch begonnen, statt einen Fehler durchzureichen."""
    path = f"{LIVE_PATH}/{name}" + (("?" + query) if query else "")
    cookie = _live_cookie[0] if _live_cookie else None
    for _ in range(5):
        headers = {"Cookie": cookie} if cookie else {}
        conn = http.client.HTTPConnection(LIVE_UPSTREAM[0],
                                          LIVE_UPSTREAM[1], timeout=15)
        conn.request("GET", path, headers=headers)
        resp = conn.getresponse()
        neues_cookie = (resp.getheader("Set-Cookie") or "").split(";")[0]
        if neues_cookie:
            cookie = neues_cookie
            _live_cookie[:] = [cookie]
        if resp.status in (301, 302, 303, 307, 308):
            loc = resp.getheader("Location") or ""
            resp.read()
            conn.close()
            if loc.startswith("/"):
                path = loc
                continue
            break
        if resp.status in (401, 403) and cookie:
            # Sitzung des Servers abgelaufen (z. B. Strom neu gestartet):
            # Cookie verwerfen und ohne Cookie neu beginnen.
            resp.read()
            conn.close()
            cookie = None
            _live_cookie[:] = []
            continue
        data = resp.read()
        ctype = resp.getheader("Content-Type") or "application/octet-stream"
        status_code = resp.status
        conn.close()
        return status_code, ctype, data
    return 502, "application/json", b'{"ok": false, "error": "Live-Strom leer"}'


def renderer_info():
    """Welcher Grafik-Renderer den Emulator auf diesem Host treibt.

    Bevorzugt die Zustandsdatei von start-live.sh, sonst das PCSX2-Log.
    Ehrliche Aussage: Im Emulator-Fenster laeuft die Software-
    Darstellung (Mesa llvmpipe ueber OpenGL), weil hier kein
    Vulkan-Treiber und keine durchgereichte Hardware-GPU vorhanden
    sind; das PCSX2-Log meldet den Vulkan-Fehlstart und das
    OpenGL-Softwaregeraet.
    """
    try:
        if RENDERER_STATE.is_file():
            txt = RENDERER_STATE.read_text(encoding="utf-8").strip()
            if txt:
                return txt
    except Exception:
        pass
    vulkan_fehlstart = False
    for cand in EMULOG_CANDIDATES:
        try:
            with open(cand, encoding="utf-8", errors="ignore") as fh:
                for line in fh:
                    if "GL_RENDERER:" in line:
                        dev = line.split("GL_RENDERER:", 1)[1].strip()
                        extra = " (Vulkan-Start fehlgeschlagen)." if vulkan_fehlstart else "."
                        return ("Software-Rendering auf diesem Host: OpenGL "
                                f"({dev}), kein Vulkan-Treiber aktiv{extra}")
                    if "vkCreateInstance failed" in line:
                        vulkan_fehlstart = True
        except Exception:
            continue
    if vulkan_fehlstart:
        return ("Vulkan auf diesem Host nicht verfuegbar (kein kompatibler "
                "Treiber); PCSX2 faellt auf OpenGL-Software (llvmpipe) zurueck.")
    return ("Software-Rendering auf diesem Host (OpenGL/llvmpipe); "
            "keine Hardware-GPU fuer den Emulator aktiv.")


def _artifact_info(label, path):
    kind = DOWNLOAD_KIND_BY_FILE.get(path.name)
    if path.is_file():
        st = path.stat()
        return {"name": label, "datei": path.name, "vorhanden": True,
                "bytes": st.st_size, "stand": _iso(st.st_mtime),
                "mtime": st.st_mtime, "kind": kind,
                "download_url": f"/api/download/{kind}" if kind else None,
                "download_name": DOWNLOADS[kind][1] if kind else None,
                "sha256": _sha256(path), "aelter_als_elf": None}
    return {"name": label, "datei": path.name, "vorhanden": False,
            "bytes": None, "stand": None, "mtime": None, "kind": kind,
            "download_url": None, "download_name": None, "sha256": None,
            "aelter_als_elf": None}


def _blocks(text):
    """Abschnitte ## ... mit jeweils zusammengefassten Bullet-Texten."""
    out = {}
    for part in re.split(r"^## ", text, flags=re.M)[1:]:
        lines = part.splitlines()
        titel = lines[0].strip() if lines else ""
        bullets, cur = [], None
        for line in lines[1:]:
            if line.startswith("- "):
                if cur is not None:
                    bullets.append(cur)
                cur = line[2:].strip()
            elif cur is not None and line.strip():
                cur += " " + line.strip()
        if cur is not None:
            bullets.append(cur)
        out[titel] = bullets
    return out


def _parse_auftragsstand(text):
    sections = _blocks(text)
    aufgaben = []
    abschnitt_zaehlung = {}
    for abschnitt, bullets in sections.items():
        low = abschnitt.lower()
        if low.startswith("erledigt"):
            basis, abschnitt_key = "erledigt", "Erledigt"
        elif low.startswith("laufend"):
            basis, abschnitt_key = "laufend", "Laufend"
        elif low.startswith("blockiert"):
            basis, abschnitt_key = "blockiert", "Blockiert"
        elif low.startswith("nicht gestartet"):
            basis, abschnitt_key = "nicht gestartet", "Nicht gestartet"
        else:
            continue
        abschnitt_zaehlung[abschnitt_key] = len(bullets)
        for b in bullets:
            m = re.match(r"\*\*(.+?)\*\*\s*(.*)", b, flags=re.S)
            titel = m.group(1).strip() if m else b[:90]
            rest = m.group(2).strip() if m else ""
            status = basis
            vermerk = ""
            if basis == "laufend" and "inzwischen erledigt" in b.lower():
                status = "erledigt"
                vermerk = "Abschnitt Laufend, Vermerk: inzwischen erledigt (siehe Arbeitsprotokoll)."
            aufgaben.append({
                "titel": titel, "text": rest, "abschnitt": abschnitt_key,
                "status": status, "vermerk": vermerk,
                "aktuell": status == "laufend",
            })
    status_zaehlung = {}
    for a in aufgaben:
        status_zaehlung[a["status"]] = status_zaehlung.get(a["status"], 0) + 1
    gesamt = len(aufgaben)
    erledigt = status_zaehlung.get("erledigt", 0)
    prozent = round(erledigt * 100.0 / gesamt, 1) if gesamt else 0.0
    protokoll = []
    for abschnitt, bullets in sections.items():
        if abschnitt.lower().startswith("arbeitsprotokoll"):
            protokoll = bullets[-6:]
    verify_lines = [ln.strip() for ln in text.splitlines()
                    if "VERIFY_PASS" in ln]
    return {
        "aufgaben": aufgaben,
        "abschnitt_zaehlung": abschnitt_zaehlung,
        "status_zaehlung": status_zaehlung,
        "gesamt": gesamt, "erledigt": erledigt, "prozent": prozent,
        "basis": ("Gesamtfortschritt = erledigte Aufgaben x 100 / alle "
                  "Aufgaben in den Abschnitten Erledigt, Laufend, "
                  "Blockiert und Nicht gestartet. Eintraege im Abschnitt "
                  "Laufend mit Vermerk 'inzwischen erledigt' zaehlen als "
                  "erledigt. Laufend, blockiert und nicht gestartet "
                  "zaehlen nicht als erledigt."),
        "protokoll_neueste": protokoll,
        "verify_pass_zeilen": verify_lines,
        "stand": _iso(AUFTRAGSSTAND_FILE.stat().st_mtime)
        if AUFTRAGSSTAND_FILE.is_file() else None,
    }


def _hex(e, prefix):
    try:
        return "#%02x%02x%02x" % (int(e[prefix + "r"]), int(e[prefix + "g"]),
                                  int(e[prefix + "b"]))
    except Exception:
        return "#000000"


def _raw_scene():
    """Szenenflaechen roh aus scene.json (keine Validierung, kein Zurueck-
    fallen auf Auslieferungswerte): zeigt den belegten Ist-Stand, auch
    wenn die Werkzeug-Validierung noch die alte Elementzahl erwartet."""
    data = json.loads(SCENE_FILE.read_text(encoding="utf-8"))
    els = data.get("elements") if isinstance(data, dict) else data
    flaechen = []
    muster = {}
    for e in els or []:
        p = int(e.get("pattern", 0))
        pname = PATTERN_NAMES[p] if 0 <= p < len(PATTERN_NAMES) else "?"
        ort = ("Hallenboden (28,4 x 16,4 m Grundflaeche, Szene in scene.json)"
               if e.get("id") == "boden"
               else "Zonenflaeche in der Halle (scene.json)")
        flaechen.append({
            "id": e.get("id"), "name": e.get("name"), "zone": e.get("name"),
            "muster": pname, "pattern": p,
            "farbeA": _hex(e, ""), "farbeB": _hex(e, "2"),
            "breite_m": e.get("w"), "tiefe_m": e.get("d"),
            "verwendung": ort,
        })
        muster.setdefault(pname, []).append(e.get("name"))
    uebersicht = [{"muster": PATTERN_NAMES[i] if i < len(PATTERN_NAMES) else str(i),
                   "anzahl": len(muster.get(
                       PATTERN_NAMES[i] if i < len(PATTERN_NAMES) else str(i), [])),
                   "zonen": muster.get(
                       PATTERN_NAMES[i] if i < len(PATTERN_NAMES) else str(i), [])}
                  for i in range(6)]
    return flaechen, uebersicht


def _audio_manifest():
    rows = []
    if AUDIO_MANIFEST.is_file():
        for line in AUDIO_MANIFEST.read_text(
                encoding="utf-8", errors="ignore").splitlines():
            cells = [c.strip() for c in line.strip().strip("|").split("|")]
            if len(cells) >= 3 and cells[0].endswith(".wav"):
                rows.append({"datei": cells[0], "zweck": cells[1],
                             "dauer": cells[2],
                             "peak": cells[3] if len(cells) > 3 else "",
                             "groesse_manifest": cells[4] if len(cells) > 4 else ""})
    return rows


def _dir_listing(folder):
    out = []
    if folder.is_dir():
        for p in sorted(folder.iterdir()):
            if p.is_file():
                st = p.stat()
                out.append({"name": p.name, "bytes": st.st_size,
                            "stand": _iso(st.st_mtime)})
    return out


def _disk(path):
    try:
        u = shutil.disk_usage(path)
        return {"gesamt_bytes": u.total, "frei_bytes": u.free,
                "belegt_bytes": u.used}
    except Exception:
        return {"gesamt_bytes": None, "frei_bytes": None,
                "belegt_bytes": None}


def system_info():
    """Echte VPS-Systemdaten, nur lesend (keine Secrets, keine Fake-Werte)."""
    out = {"zeit_utc": _iso(time.time())}
    try:
        out["cpu_last"] = [round(float(v), 2) for v in os.getloadavg()]
    except Exception:
        out["cpu_last"] = None
    try:
        out["cpu_anzahl"] = os.cpu_count()
    except Exception:
        out["cpu_anzahl"] = None
    out["ram_gesamt_bytes"] = None
    out["ram_verfuegbar_bytes"] = None
    try:
        vals = {}
        for line in Path("/proc/meminfo").read_text(
                encoding="utf-8", errors="ignore").splitlines():
            parts = line.split()
            if len(parts) >= 2 and parts[0] in ("MemTotal:", "MemAvailable:"):
                vals[parts[0]] = int(parts[1]) * 1024
        out["ram_gesamt_bytes"] = vals.get("MemTotal:")
        out["ram_verfuegbar_bytes"] = vals.get("MemAvailable:")
    except Exception:
        pass
    try:
        out["uptime_sekunden"] = int(
            float(Path("/proc/uptime").read_text(
                encoding="utf-8").split()[0]))
    except Exception:
        out["uptime_sekunden"] = None
    out["plattform"] = os.name
    if os.name == "nt":
        try:
            import ctypes
            class _SpeicherStand(ctypes.Structure):
                _fields_ = [("laenge", ctypes.c_ulong),
                            ("auslastung", ctypes.c_ulong),
                            ("gesamt_phys", ctypes.c_ulonglong),
                            ("frei_phys", ctypes.c_ulonglong),
                            ("gesamt_seite", ctypes.c_ulonglong),
                            ("frei_seite", ctypes.c_ulonglong),
                            ("gesamt_virtuell", ctypes.c_ulonglong),
                            ("frei_virtuell", ctypes.c_ulonglong),
                            ("frei_erweitert", ctypes.c_ulonglong)]
            stand = _SpeicherStand()
            stand.laenge = ctypes.sizeof(_SpeicherStand)
            if ctypes.windll.kernel32.GlobalMemoryStatusEx(
                    ctypes.byref(stand)):
                out["ram_gesamt_bytes"] = int(stand.gesamt_phys)
                out["ram_verfuegbar_bytes"] = int(stand.frei_phys)
        except Exception:
            pass
    out["platte_root"] = _disk("/")
    out["platte_tmp"] = _disk("/tmp" if os.name != "nt" else str(HERE))
    return out


def screenshots_info():
    """Spiel-Screenshots: *.png direkt in poc-ps2/ (nicht rekursiv)."""
    out = []
    try:
        for p in POC.glob("*.png"):
            if p.is_file():
                st = p.stat()
                out.append({"name": p.name, "bytes": st.st_size,
                            "stand": _iso(st.st_mtime),
                            "mtime": st.st_mtime})
    except Exception:
        pass
    out.sort(key=lambda x: x["mtime"], reverse=True)
    for s in out:
        s.pop("mtime", None)
    return {"anzahl": len(out), "screenshots": out,
            "zeit_utc": _iso(time.time())}


# ---------------- Studio v9: PS2-QA-Sichtpruefung (nur lesend) ----------------

def _qa_typ(name):
    """Art eines erlaubten QA-Bildnamens oder None (nicht erlaubt)."""
    if not isinstance(name, str) or not name:
        return None
    if name.startswith("qa_night_"):
        return "night_contact" if "contact" in name else "night"
    if name.endswith("_contact.png") or "contact_sheet" in name:
        return "contact"
    if name.endswith("_preview.png"):
        return "preview"
    if name.startswith("qa_"):
        return "qa"
    return None


def _qa_name_ok(name):
    """Strikte QA-Dateinamen-Pruefung (kein Pfad, nur Whitelist-Form).

    Erlaubt ist nur ein blosser Dateiname ohne Slash/Backslash, ohne
    fuehrenden Punkt und ohne "..", der die Regex
    ^[A-Za-z0-9_.-]+\\.png$ voll erfuellt und auf *_contact.png,
    *_preview.png oder qa_*.png passt. Alles andere (Traversal wie
    ../ und ..%2f nach dem URL-Decodieren, absolute Pfade, fremde
    Endungen wie .txt/.json, versteckte Dateien) faellt durch."""
    if not isinstance(name, str) or not name:
        return False
    if name.startswith(".") or ".." in name:
        return False
    if "/" in name or "\\" in name or "%" in name or ":" in name or "\x00" in name:
        return False
    if not QA_NAME_RE.fullmatch(name):
        return False
    return _qa_typ(name) is not None


def _qa_modus(name):
    """QA-Modus eines Dateinamens: qa_night_* ist nacht, sonst standard."""
    if isinstance(name, str) and name.startswith("qa_night_"):
        return "nacht"
    return "standard"


def _qa_modus_norm(modus):
    """Modus-Eingabe normalisieren: tag/None/leer -> standard bzw. None."""
    if modus is None or modus == "":
        return None
    if modus == "tag":
        return "standard"
    return modus


def _qa_report_fuer(base, dateiname=QA_REPORT_NAME):
    """Bereinigte Kennzahlen aus qa_report.json im QA-Ordner oder None.

    Nur skalare Felder (Text, Zahl oder Wahrheitswert) mit sauberem Schluessel
    werden uebernommen (hoechstens 24, Text auf 160 Zeichen gekappt):
    Boot-Zeit, Steady-State-ms und Verdict stehen dann als Felder im
    Report. Verschachtelte Objekte, Listen und Pfad-artige Texte aus
    fremden Quellen kommen nicht ins Ergebnis."""
    try:
        pfad = (base / dateiname).resolve()
        if pfad.parent != base.resolve() or not pfad.is_file():
            return None
        if pfad.stat().st_size > QA_REPORT_MAX_BYTES:
            return None
        roh = json.loads(pfad.read_text(encoding="utf-8"))
    except Exception:
        return None
    if not isinstance(roh, dict):
        return None
    felder = {}
    for schluessel in list(roh.keys())[:24]:
        if not isinstance(schluessel, str) or not re.fullmatch(
                r"[A-Za-z0-9_.-]{1,60}", schluessel):
            continue
        wert = roh[schluessel]
        if isinstance(wert, bool):
            felder[schluessel] = wert
        elif isinstance(wert, (int, float)):
            felder[schluessel] = wert if math.isfinite(float(wert)) else None
            if felder[schluessel] is None:
                felder.pop(schluessel)
        elif isinstance(wert, str):
            felder[schluessel] = wert.strip()[:160]
    try:
        stand = _iso(pfad.stat().st_mtime)
    except Exception:
        stand = None
    return {"datei": dateiname, "stand": stand, "felder": felder}


def qa_proofs_info(modus=None):
    """QA-Kontaktboegen/Vorschaubilder frisch von der Platte (nur lesend).

    Studio v12 Dual-QA: Listet in _preview/ und run/ ausschliesslich
    Dateien, deren Name _qa_name_ok erfuellt; echte Verzeichnisseintraege
    werden nie aus Nutzereingaben gebaut. Je Ordner kommen die bereinigten
    Reports qa_report.json (Standard) und qa_night_report.json
    (Nacht/Fotomodus) mit (oder None). Jedes Bild traegt sein Feld
    modus (standard/nacht; qa_night_* zaehlt als nacht). Mit modus=
    standard/nacht wird die Bildliste auf diesen Modus gefiltert und
    qa_report zeigt den passenden Report; ohne Modus kommen alle Bilder
    plus beide Reports (reports.standard/reports.nacht). Fehlende Ordner
    ergeben einfach leere Listen."""
    modus = _qa_modus_norm(modus)
    if modus not in (None,) + QA_MODI:
        modus = None
    bilder = []
    quellen = []
    for schluessel in ("preview", "run"):
        base = QA_DIRS[schluessel]
        vorhanden = False
        report = None
        nacht_report = None
        eintraege = []
        try:
            vorhanden = base.is_dir()
        except Exception:
            vorhanden = False
        if vorhanden:
            report = _qa_report_fuer(base)
            nacht_report = _qa_report_fuer(base, QA_NIGHT_REPORT_NAME)
            try:
                for p in base.iterdir():
                    try:
                        if not p.is_file() or not _qa_name_ok(p.name):
                            continue
                        st = p.stat()
                    except Exception:
                        continue
                    eintraege.append({
                        "name": p.name, "dir": schluessel,
                        "typ": _qa_typ(p.name), "modus": _qa_modus(p.name),
                        "bytes": st.st_size,
                        "stand": _iso(st.st_mtime), "mtime": st.st_mtime,
                        "url": "/api/qa-proof-img?dir=" + schluessel
                        + "&name=" + quote(p.name, safe="")})
            except Exception:
                eintraege = []
        eintraege.sort(key=lambda e: e["mtime"], reverse=True)
        for e in eintraege:
            e.pop("mtime", None)
        quellen.append({"dir": schluessel, "ordner": base.name,
                        "vorhanden": vorhanden, "anzahl": len(eintraege),
                        "anzahl_standard": sum(
                            1 for e in eintraege if e["modus"] == "standard"),
                        "anzahl_nacht": sum(
                            1 for e in eintraege if e["modus"] == "nacht"),
                        "qa_report": report,
                        "qa_night_report": nacht_report})
        bilder.extend(eintraege)
    bilder.sort(key=lambda e: e.get("stand") or "", reverse=True)
    modi = {"standard": {"anzahl": sum(
                1 for b in bilder if b["modus"] == "standard")},
            "nacht": {"anzahl": sum(
                1 for b in bilder if b["modus"] == "nacht")}}
    if modus is not None:
        bilder = [b for b in bilder if b["modus"] == modus]
        for q in quellen:
            q["anzahl"] = q["anzahl_nacht"] if modus == "nacht" \
                else q["anzahl_standard"]
    haupt_report = None
    haupt_nacht = None
    for q in quellen:
        if haupt_report is None and q["qa_report"]:
            haupt_report = q["qa_report"]
        if haupt_nacht is None and q["qa_night_report"]:
            haupt_nacht = q["qa_night_report"]
    aktiv_report = haupt_nacht if modus == "nacht" else haupt_report
    return {"ok": True, "studio": "v12", "zeit_utc": _iso(time.time()),
            "modus": modus or "alle", "modi": modi,
            "anzahl": len(bilder), "bilder": bilder, "quellen": quellen,
            "qa_report": aktiv_report, "qa_night_report": haupt_nacht,
            "reports": {"standard": haupt_report, "nacht": haupt_nacht},
            "hinweis": ("Nur whitelisted QA-PNGs aus _preview/ und run/ "
                        "(*_contact.png, *_preview.png, qa_*.png), "
                        "Kennzahlen aus qa_report.json und "
                        "qa_night_report.json (nur skalare Felder). "
                        "Modus-Filter ?modus=standard|nacht. Keine "
                        "Pfade, keine Geheimnisse.")}



def qa_proof_path(dir_schluessel, name, modus=None):
    """(Pfad, Status) fuer /api/qa-proof-img mit strikter Pruefung.

    400 bei unbekanntem dir oder ungueltigem Modus, 403 bei jedem Namen
    ausserhalb der Whitelist (Traversal, absolute Pfade, falsche Endung,
    "..", fuehrender Punkt, URL-codierte Reste wie %, Nullbyte) und wenn
    der aufgeloeste Pfad nicht direkt im erlaubten Ordner liegt, sowie
    403 bei Modus-Mismatch (qa_night_* nur mit modus=nacht, Standard-
    namen nur mit modus=standard/tag), 404 wenn die Datei nicht da ist."""
    modus = _qa_modus_norm(modus)
    if modus is not None and modus not in QA_MODI:
        return None, 400
    if dir_schluessel not in QA_DIRS:
        return None, 400
    if not _qa_name_ok(name):
        return None, 403
    if modus is not None and _qa_modus(name) != modus:
        return None, 403
    base = QA_DIRS[dir_schluessel].resolve()
    try:
        candidate = (base / name).resolve()
    except Exception:
        return None, 403
    if candidate.parent != base:
        return None, 403
    if not candidate.is_file():
        return None, 404
    return candidate, 200




# ---------------- Studio v12: PS2-Modul- & Grafik-Pfeiler-Matrix ----------------

PS2_MODUL_RE = re.compile(r"^(?:gta|hesepe)_[a-z0-9_]+\.h$")
PS2_TEXTUR_DATEI = "textures_embedded_v2.h"
PS2_MAIN_FILE = POC / "main_ps2.cpp"
# Grafik-Pfeiler 1-60 (Welle 10 + Studio-v12-Pfeiler 17-24 +
# Studio-v13-Pfeiler 25-28 + Studio-v14-Pfeiler 29-33 +
# Studio-v15-Pfeiler 34-42 + Studio-v16-Pfeiler 43-48 +
# Studio-v17-Pfeiler 49-50 + Studio-v18-Pfeiler 51-54 +
# Studio-v19-Pfeiler 55-60): feste
# Pfeiler-Reihenfolge, dynamische Zuordnung ueber Dateinamen-
# Schluessel (PS2) und Web-Marker (src/main.js und
# src/hesepe_world.js, Kleinschreibung). Pfeiler ohne passende
# PS2-Datei stehen mit Status "bereit" in der Matrix, ohne
# passenden Web-Marker mit Web-Status "geplant" (kein erfundener
# Bestand auf beiden Plattformen).
PS2_PFEILER = [
    {"nr": 1, "name": "Beleuchtung & Schatten",
     "schluessel": ("gfx_lighting",),
     "web_schluessel": ("evening-windows", "fensterlicht", "shadow")},
    {"nr": 2, "name": "Straßenmarkierungen & Fenster",
     "schluessel": ("gfx_details", "roadmark", "strassenmarkierung"),
     "web_schluessel": ("road_marking", "roadmarking")},
    {"nr": 3, "name": "Texturen v3", "schluessel": (),
     "web_schluessel": ("textureloader", "textures_embedded",
                        "textures-cc0")},
    {"nr": 4, "name": "Partikel", "schluessel": ("particles",),
     "web_schluessel": ("bulli-particles", "fireflies", "particle")},
    {"nr": 5, "name": "Wasser, Fahnen & Neon",
     "schluessel": ("water_flags",),
     "web_schluessel": ("wavingflags", "flag_cfg", "shop-neon",
                        "canal-water")},
    {"nr": 6, "name": "Hof-Props", "schluessel": ("courtyard_props",),
     "web_schluessel": ("courtyard-props", "courtyard_prop")},
    {"nr": 7, "name": "Regen-Pfützen", "schluessel": ("rain_puddles",),
     "web_schluessel": ("rainpuddles", "rain_puddle")},
    {"nr": 8, "name": "Himmels-Halos & Sterne",
     "schluessel": ("sky_celestials", "sky_fx", "horizon_atmosphere"),
     "web_schluessel": ("night-starfield", "moon-halo",
                        "night-stars")},
    {"nr": 9, "name": "28 Fahrzeuglichter",
     "schluessel": ("traffic_lights",),
     "web_schluessel": ("trafficnightlights", "trafficlights")},
    {"nr": 10, "name": "Bäume, Hecken & Zäune",
     "schluessel": ("foliage_fences",),
     "web_schluessel": ("generatetrees", "hedge_lines", "hecken")},
    {"nr": 11, "name": "Hallen-Innenraum",
     "schluessel": ("hall_interior",),
     "web_schluessel": ("halleninnenraum", "raumteiler",
                        "trennwand")},
    {"nr": 12, "name": "6 Bus-Häuschen",
     "schluessel": ("bus_shelter", "bushaltestellen", "glasbus"),
     "web_schluessel": ("bus-shelters", "bushaltestellen")},
    {"nr": 13, "name": "3D-Bulli-Upgrades",
     "schluessel": ("bulli_upgrade",),
     "web_schluessel": ("bulli-upgrades", "bulli_upgrades",
                        "bulliupgrade")},
    {"nr": 14, "name": "B68-Leitplanken & Leitpfosten",
     "schluessel": ("guardrail", "leitplank"),
     "web_schluessel": ("guardrails", "leitplanken", "guard-posts")},
    {"nr": 15, "name": "3D-Heim-Ausbauten",
     "schluessel": ("heim_expansion", "heim_ausbau"),
     "web_schluessel": ("heim-expansions", "heim_ausbau",
                        "heimausbau")},
    {"nr": 16, "name": "Bahnübergang & Kirchturm-Uhr",
     "schluessel": ("crossing_clock", "bahnuebergang", "kirchturm",
                    "railway_crossing"),
     "web_schluessel": ("crossing-barrier", "church-clock",
                        "bahnuebergang")},
    {"nr": 17, "name": "Niedersachsen-Dorfcharme",
     "schluessel": ("gfx_village_charm", "village_charm"),
     "web_schluessel": ("village-charm", "villagecharm",
                        "dorfcharme")},
    {"nr": 18, "name": "Campus-Hero-Polish",
     "schluessel": ("gfx_hero_polish", "hero_polish"),
     "web_schluessel": ("campus-hero-polish", "hero-polish",
                        "campushero")},
    {"nr": 19, "name": "Granit-Bordsteine & Schaufenster",
     "schluessel": ("gfx_streetlife", "streetlife_p19"),
     "web_schluessel": ("streetlife", "granit-bordsteine",
                        "bordsteine")},
    {"nr": 20, "name": "Bauernhöfe, Silos & Strohballen",
     "schluessel": ("gfx_rural_farm", "rural_farm_p20"),
     "web_schluessel": ("farm-tractor", "strohballen",
                        "rural_farm")},
    {"nr": 21, "name": "PostFX: Lens-Flare, Vignette & Regentropfen",
     "schluessel": ("gfx_postfx", "postfx_p21"),
     "web_schluessel": ("postfx", "lens-flare", "vignette")},
    {"nr": 22, "name": "Stichkanal-Anleger, Signale & Biergarten",
     "schluessel": ("gfx_canal_biergarten", "canal_biergarten_p22"),
     "web_schluessel": ("canal-biergarten", "biergarten")},
    {"nr": 23, "name": "Bolzplatz & Feuerwehr",
     "schluessel": ("gfx_sport_feuerwehr", "sport_feuerwehr_p23"),
     "web_schluessel": ("bolzplatz", "feuerwehr")},
    {"nr": 24, "name": "Spielplatz, Pavillon & Litfaßsäulen",
     "schluessel": ("gfx_park_kiosks", "park_kiosks_p24"),
     "web_schluessel": ("pavillon", "litfasssaeule", "park-kiosk",
                        "spielplatz")},
    {"nr": 25, "name": "Historische Windmühle & Sägewerk",
     "schluessel": ("windmill_mill_p25", "windmuehle", "saegewerk",
                    "windmill"),
     "web_schluessel": ("windmill_mill", "windmuehle", "windmill")},
    {"nr": 26, "name": "Kleingärten & Obstwiese",
     "schluessel": ("kleingaerten", "kleingaerten_p26", "obstwiese",
                    "kleingarten"),
     "web_schluessel": ("kleingarten", "kleingaerten", "obstwiese")},
    {"nr": 27, "name": "Gewerbe-Hub",
     "schluessel": ("commercial_hub_p27", "gewerbe_hub", "gewerbehub"),
     "web_schluessel": ("commercial_hub", "gewerbe-hub",
                        "gewerbehub")},
    {"nr": 28, "name": "B68-Lärmschutzwände, Brücken & Kapelle",
     "schluessel": ("soundwall_chapel_p28", "laermschutz", "soundwall",
                    "kapelle"),
     "web_schluessel": ("laermschutz", "soundwall",
                        "laermschutzwand")},
    {"nr": 29, "name": "LAB-Torhaus & Eingangs-Pylon",
     "schluessel": ("campus_gate_p29", "campus_gate", "torhaus",
                    "pfoertnerhaus"),
     "web_schluessel": ("campus-gate-p29", "campusgatep29",
                        "campus_gate_p29")},
    {"nr": 30, "name": "Stichkanal-Schleuse & Wertstoffhof",
     "schluessel": ("canal_lock_p30", "canal_lock", "schleuse",
                    "wertstoffhof"),
     "web_schluessel": ("canal-lock-p30", "canallockp30",
                        "canal_lock_p30")},
    {"nr": 31, "name": "1:1-Obergeschoss-Fassaden & Oberlichter",
     "schluessel": ("upper_facades_p31", "upper_facades",
                    "oberfassaden", "oberlicht"),
     "web_schluessel": ("upper-facades-p31", "upperfacadesp31",
                        "upper_facades_p31")},
    {"nr": 32, "name": "6,2-m-LAB-Hallenarchitektur & Empore",
     "schluessel": ("hall_arch_p32", "hallenarchitektur", "empore",
                    "hall_arch"),
     "web_schluessel": ("hall-arch-p32", "hallarchp32",
                        "hallenarchitektur", "hall_arch_p32")},
    {"nr": 33, "name": "Dorf-Bäckerei, Holzbrücke, Hofladen & Kirchenvorplatz",
     "schluessel": ("village_crafts_p33", "dorfhandwerk",
                    "baeckerei", "holzbruecke", "hofladen",
                    "kirchenvorplatz", "village_crafts"),
     "web_schluessel": ("village-crafts-p33", "villagecraftsp33",
                        "dorfhandwerk", "kirchenvorplatz")},
    {"nr": 34, "name": "Bahnhof Hesepe RB18",
     "schluessel": ("bahnhof_p34", "bahnhof_rb18", "bahnhof"),
     "web_schluessel": ("bahnhof-hesepe", "bahnhof_rb18", "rb18")},
    {"nr": 35, "name": "B68/B218-Schilderbrücken & Ententeich",
     "schluessel": ("gantry_pond_p35", "schilderbruecken",
                    "schilderbruecke", "ententeich", "gantry"),
     "web_schluessel": ("schilderbruecke", "schilderbruecken",
                        "ententeich", "gantry")},
    {"nr": 36, "name": "Dorfkern Apotheke, Café, Kiosk & Schilder",
     "schluessel": ("dorfkern_p36", "village_core_p36",
                    "gfx_village_core", "apotheke", "cafe_kiosk",
                    "dorfkern"),
     "web_schluessel": ("apotheke", "dorfkern-p36", "dorfkern_p36")},
    {"nr": 37, "name": "17,8-m-Mühle, 7,5-m-Preismast & 9,2-m-Feuerwehr",
     "schluessel": ("landmark_heights_p37", "landmarks_p37",
                    "gfx_landmarks", "preismast_p37",
                    "wahrzeichen_p37", "preismast"),
     "web_schluessel": ("preismast", "feuerwehrturm",
                        "wahrzeichen-p37")},
    {"nr": 38, "name": "Schulhof, Sportplatztribüne & Altglas",
     "schluessel": ("schulhof_p38", "schoolyard_p38",
                    "gfx_schoolyard", "sportplatz_tribuene",
                    "altglas", "schulhof"),
     "web_schluessel": ("schulhof", "tribuene", "altglas",
                        "schulhof-p38")},
    {"nr": 39, "name": "6,8-m-Scheunen, 8,6-m-Silos & Strohballen",
     "schluessel": ("scheunen_silos_p39", "rural_farm_p39",
                    "gfx_rural_farm_p39", "gebaeude_hoehen_p39",
                    "scheunen_p39"),
     "web_schluessel": ("scheunen-silos-p39", "scheunen_silos_p39")},
    {"nr": 40, "name": "Kanalanleger, Biergarten, Park & Litfaßsäulen",
     "schluessel": ("kanal_park_p40", "biergarten_park_p40",
                    "gfx_biergarten_park", "anleger_park_p40",
                    "kanalanleger_p40"),
     "web_schluessel": ("kanalanleger", "kanal-park-p40",
                        "kanal_park_p40")},
    {"nr": 41, "name": "Kleingärten, 3,8-m-Lärmschutzwand & Wegkapelle",
     "schluessel": ("kleingaerten_wand_p41", "kleingaerten_p41",
                    "gfx_kleingaerten_p41", "wegkapelle_p41",
                    "laermschutz_wand_p41"),
     "web_schluessel": ("wegkapelle", "kleingaerten-wand-p41",
                        "laermschutz-wand-p41")},
    {"nr": 42, "name": "GTA-PS2 PostFX Lens-Flare, Vignette & Regentropfen",
     "schluessel": ("postfx_p42", "gfx_postfx_p42",
                    "regentropfen_p42"),
     "web_schluessel": ("postfx-p42", "postfx_p42",
                        "regentropfen-p42")},
    {"nr": 43, "name": "Dorf-Maibaum (7,8 m), Dorffest-Pavillon, Hydranten & Wanderkarte",
     "schluessel": ("maibaum_p43", "gfx_maibaum", "maibaum"),
     "web_schluessel": ("maibaum-p43", "maibaum_p43", "maibaum")},
    {"nr": 44, "name": "Klinker-Trafoturm (7,2 m), Busdepot-Carport & Zebrastreifen-Warnmasten",
     "schluessel": ("trafoturm_p44", "gfx_trafoturm", "trafoturm"),
     "web_schluessel": ("trafoturm-p44", "trafoturm_p44",
                        "trafoturm")},
    {"nr": 45, "name": "Funkturm (14,5 m) mit Flugwarnlicht, Willkommensportal & Wartehäuschen",
     "schluessel": ("radio_mast_p45", "gfx_radio_mast", "funkmast",
                    "radio_mast"),
     "web_schluessel": ("radio-mast-p45", "radio_mast_p45",
                        "funkturm")},
    {"nr": 46, "name": "Bücherzellen (2,35 m), Traktor-Unterstand, Bachdurchlass & Fahrplan-Stelen",
     "schluessel": ("buecherzelle_p46", "gfx_buecherzelle",
                    "buecherzelle"),
     "web_schluessel": ("buecherzelle-p46", "buecherzelle_p46",
                        "buecherzellen")},
    {"nr": 47, "name": "Dorfladen-Ausleger, Schwengelpumpe, Streugut-Depot & Wegweiser",
     "schluessel": ("trade_totems_p47", "gfx_trade_totems",
                    "trade_totems"),
     "web_schluessel": ("trade-totems-p47", "trade_totems_p47",
                        "schwengelpumpe")},
    {"nr": 48, "name": "PS2 50-FPS Spatial Box-Bucket Turbo",
     "schluessel": ("box_spatial_turbo", "spatial_turbo"),
     "web_schluessel": ("box-spatial-turbo", "spatial-turbo",
                        "spatial_turbo")},
    {"nr": 49, "name": "Historisches 4,2-m-Brunnenhaus mit Uhrtürmchen, 5,6-m-Mosterei-Scheune, 2 E-Bike-Ladestationen & Rankpergolen",
     "schluessel": ("wellhouse_p49", "gfx_wellhouse", "wellhouse"),
     "web_schluessel": ("wellhouse-p49", "wellhouse_p49",
                        "wellhouseP49", "brunnenhaus-p49")},
    {"nr": 50, "name": "Meilenstein 50: 3,5-m-Sportheim-Pergola mit Pokalvitrine, 3,3-m-E-Auto-Schnellladesäulen (HPC 150 kW), Sandstein-Flurkreuz & 3× 3,1-m-Digital-Busstelen",
     "schluessel": ("milestone_p50", "gfx_milestone"),
     "web_schluessel": ("milestone-p50", "milestone_p50",
                        "milestoneP50")},
    {"nr": 51, "name": "St.-Martin-Steinbogen, Laternenbogen, Heuwagen & P-Schilder",
     "schluessel": ("church_arch_p51", "gfx_church_arch",
                    "church_arch"),
     "web_schluessel": ("church-arch-p51", "church_arch_p51",
                        "createChurchArchP51")},
    {"nr": 52, "name": "9,6-m-Aussichtsturm KANALBLICK, Vogelhütten, Blühwiesen-Pavillon & Solar-Poller",
     "schluessel": ("watchtower_p52", "gfx_watchtower",
                    "watchtower"),
     "web_schluessel": ("watchtower-p52", "watchtower_p52",
                        "createWatchtowerP52")},
    {"nr": 53, "name": "Heseper Wochenmarkt-Stände, Sandstein-Dorfbrunnen, Schaukasten & Granit-Poller",
     "schluessel": ("wochenmarkt_p53", "gfx_wochenmarkt",
                    "wochenmarkt"),
     "web_schluessel": ("wochenmarkt-p53", "wochenmarkt_p53",
                        "createWochenmarktP53")},
    {"nr": 54, "name": "Bahnhof Hesepe Bahnsteigdach, Bahnhofsuhr-Portal, Fahrkartenautomat & Fahrradboxen",
     "schluessel": ("bahnhof_platform_p54", "gfx_bahnhof_platform",
                    "bahnhof_platform"),
     "web_schluessel": ("bahnhof-platform-p54",
                        "bahnhof_platform_p54",
                        "createBahnhofPlatformP54")},
    {"nr": 55, "name": "Sportheim-Kiosk, Tennisplatz, Calisthenics & Wegleuchten",
     "schluessel": ("gfx_sportheim_tennis_p55", "sportheim_tennis_p55",
                    "gfx_sportheim_tennis", "sportheim_tennis"),
     "web_schluessel": ("sportheim-tennis-p55",
                        "sportheim_tennis_p55",
                        "createSportheimTennisP55")},
    {"nr": 56, "name": "Kanu-Bootshaus, Einstiegssteg, DLRG-Rettung & Anglerstege",
     "schluessel": ("gfx_canal_boathouse_p56", "canal_boathouse_p56",
                    "gfx_canal_boathouse", "canal_boathouse"),
     "web_schluessel": ("canal-boathouse-p56",
                        "canal_boathouse_p56",
                        "createCanalBoathouseP56")},
    {"nr": 57, "name": "Friedhofs-Sandsteintor, Holz-Glockenturm, Wasserstelle & Zypressen",
     "schluessel": ("gfx_cemetery_belfry_p57", "cemetery_belfry_p57",
                    "gfx_cemetery_belfry", "cemetery_belfry"),
     "web_schluessel": ("cemetery-belfry-p57",
                        "cemetery_belfry_p57",
                        "createCemeteryBelfryP57")},
    {"nr": 58, "name": "Feuerwehr-Steigerturm, E57-Sirenenmast, Hydranten-Insel & Geräteschuppen",
     "schluessel": ("gfx_fire_training_p58", "fire_training_p58",
                    "gfx_fire_training", "fire_training"),
     "web_schluessel": ("fire-training-p58",
                        "fire_training_p58",
                        "createFireTrainingP58")},
    {"nr": 59, "name": "Dorfgasthof-Grillpavillon, Boule-Bahn, Dorf-Backhaus & Fass-Tische",
     "schluessel": ("gfx_dorfgasthof_hof_p59", "dorfgasthof_hof_p59",
                    "gfx_dorfgasthof_hof", "dorfgasthof_hof"),
     "web_schluessel": ("dorfgasthof-hof-p59",
                        "dorfgasthof_hof_p59",
                        "createDorfgasthofHofP59")},
    {"nr": 60, "name": "Meilenstein 60: Windschöpfwerk, Dorf-Uhr-Obelisk, Klinker-Busunterstand & Eichenallee-Kandelaber",
     "schluessel": ("gfx_milestone_p60", "milestone_p60"),
     "web_schluessel": ("milestone-p60", "milestone_p60",
                        "createMilestoneP60")},
]


def _ps2_datei_status(pfad):
    """Groesse, Zeilenzahl und addBox-Aufrufzahl einer Header-Datei (nur lesend)."""
    st = pfad.stat()
    with pfad.open("rb") as fh:
        daten = fh.read()
    zeilen = daten.count(b"\n")
    if daten and not daten.endswith(b"\n"):
        zeilen += 1
    return st.st_size, zeilen, daten.count(b"addBox(")


def _ps2_pfeiler_nr(name):
    """Pfeiler-Nummer (1-60) zu einem Dateinamen oder None (weitere).

    Studio v19: Bei mehreren Treffern gewinnt der jeweils
    laengste Schluessel (spezifisch vor generisch, z. B.
    gfx_rural_farm_p39 vor gfx_rural_farm und
    gfx_milestone_p60 vor gfx_milestone des Pfeilers 50) - so
    landen die P39-/P41-/P42-/P60-Header bei ihrem eigenen
    Pfeiler statt beim frueheren Oberbegriff. Gleichstand:
    fruehere Pfeiler-Nummer."""
    klein = name.lower()
    best_nr, best_laenge = None, -1
    for pfeiler in PS2_PFEILER:
        for schluessel in pfeiler["schluessel"]:
            if schluessel in klein and len(schluessel) > best_laenge:
                best_nr, best_laenge = pfeiler["nr"], len(schluessel)
    return best_nr


def _ps2_aktiv_namen():
    """Header-Namen, die main_ps2.cpp per #include aktiv einbindet."""
    try:
        text = PS2_MAIN_FILE.read_text(encoding="utf-8", errors="ignore")
    except Exception:
        return set()
    return set(re.findall(
        r'#include\s+"((?:gta|hesepe)_[a-z0-9_]+\.h)"', text))


def _web_quelltexte():
    """(Kleingeschriebener Web-Quelltext, gelesene Dateinamen).

    Studio v14: nur die zwei festen Web-Quellen unter der
    Repo-Wurzel (src/main.js, src/hesepe_world.js), begrenzt
    gelesen. Kein Pfad aus der Anfrage, keine Unterordner-Suche."""
    texte, namen = [], []
    for pfad, anzeige in ((WEB_SRC_MAIN_FILE, "src/main.js"),
                          (WEB_SRC_HESEPE_FILE, "src/hesepe_world.js")):
        try:
            if pfad.is_file():
                texte.append(pfad.read_text(encoding="utf-8",
                                            errors="replace")[:8000000])
                namen.append(anzeige)
        except Exception:
            continue
    return "\n".join(texte).lower(), namen


def _web_pfeiler_status(pdef, web_text):
    """Web-3D-Stand eines Pfeilers: (vorhanden/geplant, Marker).

    Gefunden heisst: einer der festen Web-Marker des Pfeilers
    steht (klein geschrieben) in den Web-Quellen. Sonst gilt der
    Pfeiler als geplant - kein erfundener Web-Bestand."""
    for marker in pdef.get("web_schluessel", ()):
        klein = str(marker).lower()
        if klein and klein in web_text:
            return "vorhanden", klein
    return "geplant", None


def ps2_modules_info():
    """PS2-Engine-Module und Grafik-Pfeiler-Stand frisch von der Platte.

    Studio v19: Sicherer glob ueber gta_*.h und hesepe_*.h direkt in
    poc-ps2/ (kein **, keine Unterverzeichnisse, keine Nutzereingabe im
    Pfad). Jede Fundstelle muss die Namens-Regex erfuellen und nach dem
    Aufloesen direkt in poc-ps2/ liegen. Je Modul: Groesse, Zeilen,
    Live-Status (aktiv = per #include in main_ps2.cpp eingebunden,
    vorhanden = Datei da, noch nicht eingebunden, bereit = reservierter
    Pfeiler-Platz ohne Datei) und Pfeiler-Zuordnung 1-60. Dazu der
    Status von textures_embedded_v2.h als Pfeiler 3 (Texturen v3) und
    je Pfeiler der Web-3D-Stand vorhanden/geplant aus festen
    Web-Markern in src/main.js und src/hesepe_world.js.
    Zaehler: anzahl/gesamt_bytes zaehlen nur gta_*/hesepe_*-Module
    (wie v10); header_gesamt_mit_textur und pfeiler_module_anzahl
    schliessen den Textur-Eintrag mit ein, sodass
    pfeiler_module_anzahl + weitere_anzahl == header_gesamt_mit_textur
    gilt. Keine absoluten Pfade und keine Geheimnisse in der Antwort."""
    module = []
    gesamt_bytes = 0
    base = POC.resolve()
    aktiv_namen = _ps2_aktiv_namen()
    for muster in ("gta_*.h", "hesepe_*.h"):
        for roh in glob.glob(str(base / muster)):
            try:
                pfad = Path(roh).resolve()
                if pfad.parent != base or not pfad.is_file():
                    continue
                if not PS2_MODUL_RE.fullmatch(pfad.name):
                    continue
                bytes_zahl, zeilen, boxen = _ps2_datei_status(pfad)
            except Exception:
                continue
            nr = _ps2_pfeiler_nr(pfad.name)
            if pfad.name in aktiv_namen:
                status = "aktiv"
            elif bytes_zahl > 0:
                status = "vorhanden"
            else:
                status = "bereit"
            module.append({"name": pfad.name, "bytes": bytes_zahl,
                           "zeilen": zeilen, "status": status,
                           "boxen_aufrufe": boxen,
                           "pfeiler": nr})
            gesamt_bytes += bytes_zahl
    module.sort(key=lambda e: e["name"])
    textur = {"datei": PS2_TEXTUR_DATEI, "vorhanden": False,
              "bytes": 0, "zeilen": 0, "stand": "fehlt"}
    try:
        tpfad = (base / PS2_TEXTUR_DATEI).resolve()
        if tpfad.parent == base and tpfad.is_file():
            bytes_zahl, zeilen, _boxen = _ps2_datei_status(tpfad)
            with tpfad.open("rb") as fh:
                kopf = fh.read(4096)
            textur.update({
                "vorhanden": True, "bytes": bytes_zahl, "zeilen": zeilen,
                "stand": "v3 (Kopfzeile)" if b"_v3" in kopf else "v2"})
    except Exception:
        pass
    namen_nach_nr = {p["nr"]: p["name"] for p in PS2_PFEILER}
    for e in module:
        e["kategorie"] = (namen_nach_nr.get(e["pfeiler"])
                          if e["pfeiler"] else "Weitere Module")
    web_text, web_namen = _web_quelltexte()
    pfeiler_liste = []
    for pdef in PS2_PFEILER:
        eintraege = [e for e in module if e["pfeiler"] == pdef["nr"]]
        if pdef["nr"] == 3 and textur["vorhanden"]:
            eintraege = [{"name": PS2_TEXTUR_DATEI,
                          "bytes": textur["bytes"],
                          "zeilen": textur["zeilen"], "status": "aktiv",
                          "pfeiler": 3, "kategorie": pdef["name"],
                          "boxen_aufrufe": 0, "textur": True}] + eintraege
        if any(e["status"] == "aktiv" for e in eintraege):
            pstatus = "aktiv"
        elif eintraege:
            pstatus = "vorhanden"
        else:
            pstatus = "bereit"
        web_status, web_marker = _web_pfeiler_status(pdef, web_text)
        pfeiler_liste.append({
            "nr": pdef["nr"], "name": pdef["name"], "status": pstatus,
            "web_status": web_status, "web_marker": web_marker,
            "anzahl": len(eintraege),
            "bytes": sum(e["bytes"] for e in eintraege),
            "boxen_aufrufe": sum(e.get("boxen_aufrufe", 0)
                                   for e in eintraege),
            "module": eintraege})
    weitere = [e for e in module if e["pfeiler"] is None]
    pfeiler_module = sum(p["anzahl"] for p in pfeiler_liste)
    header_mit_textur = len(module) + (1 if textur["vorhanden"] else 0)
    return {"ok": True, "studio": "v19", "zeit_utc": _iso(time.time()),
            "ordner": base.name, "anzahl": len(module),
            "gesamt_bytes": gesamt_bytes,
            "boxen_aufrufe_gesamt": sum(
                e.get("boxen_aufrufe", 0) for e in module),
            "aktiv_anzahl": sum(1 for e in module
                                if e["status"] == "aktiv"),
            "module": module,
            "pfeiler_anzahl": len(pfeiler_liste),
            "pfeiler": pfeiler_liste, "grafik_pfeiler": pfeiler_liste,
            "pfeiler_module_anzahl": pfeiler_module,
            "weitere_module": {
                "anzahl": len(weitere),
                "bytes": sum(e["bytes"] for e in weitere),
                "module": weitere},
            "header_gesamt_mit_textur": header_mit_textur,
            "textures_embedded_v2": textur,
            "web_quellen": web_namen,
            "web_vorhanden_anzahl": sum(
                1 for p in pfeiler_liste
                if p.get("web_status") == "vorhanden"),
            "web_geplant_anzahl": sum(
                1 for p in pfeiler_liste
                if p.get("web_status") == "geplant"),
            "pfeiler_live_anzahl": sum(
                1 for p in pfeiler_liste
                if p.get("status") in ("aktiv", "vorhanden")),
            "pfeiler_bereit_anzahl": sum(
                1 for p in pfeiler_liste
                if p.get("status") == "bereit"),
            "hinweis": ("Nur gta_*.h und hesepe_*.h direkt in poc-ps2/ "
                        "(sicherer glob, keine Unterverzeichnisse), "
                        "Groesse, Zeilenzahl und Live-Status je Modul, "
                        "Grafik-Pfeiler 1-60 plus weitere Module und "
                        "textures_embedded_v2.h-Stand (Texturen v3) und "
                        "Box-Aufruf-Budget (addBox) je Modul und Pfeiler "
                        "(Pfeiler 25 Windmuehle/Saegewerk, 26 Kleingaerten/"
                        "Obstwiese, 27 Gewerbe-Hub, 28 Laermschutz/"
                        "Bruecken/Kapelle, 29 LAB-Torhaus & Eingangs-Pylon, "
                        "30 Stichkanal-Schleuse & Wertstoffhof, "
                        "31 1:1-Obergeschoss-Fassaden & Oberlichter, "
                        "32 6,2-m-LAB-Hallenarchitektur & Empore, "
                        "33 Dorf-Baeckerei, Holzbruecke, Hofladen & "
                        "Kirchenvorplatz, 34 Bahnhof Hesepe RB18, "
                        "35 B68/B218-Schilderbruecken & Ententeich, "
                        "36 Dorfkern Apotheke/Cafe/Kiosk & Schilder, "
                        "37 17,8-m-Muehle/7,5-m-Preismast/"
                        "9,2-m-Feuerwehr, 38 Schulhof/"
                        "Sportplatztribuene/Altglas, "
                        "39 6,8-m-Scheunen/8,6-m-Silos/Strohballen, "
                        "40 Kanalanleger/Biergarten/Park/Litfasssaeulen, "
                        "41 Kleingaerten/3,8-m-Laermschutzwand/"
                        "Wegkapelle, 42 GTA-PS2 PostFX "
                        "Lens-Flare/Vignette/Regentropfen, "
                        "43 Dorf-Maibaum (7,8 m)/Dorffest-Pavillon/"
                        "Hydranten/Wanderkarte, 44 Klinker-Trafoturm "
                        "(7,2 m)/Busdepot-Carport/Zebrastreifen-"
                        "Warnmasten, 45 Funkturm (14,5 m) mit "
                        "Flugwarnlicht/Willkommensportal/"
                        "Wartehaeuschen, 46 Buecherzellen (2,35 m)/"
                        "Traktor-Unterstand/Bachdurchlass/"
                        "Fahrplan-Stelen, 47 Dorfladen-Ausleger/"
                        "Schwengelpumpe/Streugut-Depot/Wegweiser, "
                        "48 PS2 50-FPS Spatial Box-Bucket Turbo, "
                        "49 Historisches 4,2-m-Brunnenhaus mit "
                        "Uhrtuermchen/5,6-m-Mosterei-Scheune/"
                        "2 E-Bike-Ladestationen/Rankpergolen, "
                        "50 Meilenstein 50 mit 3,5-m-Sportheim-"
                        "Pergola/Pokalvitrine, 3,3-m-E-Auto-"
                        "Schnellladesaeulen (HPC 150 kW), "
                        "Sandstein-Flurkreuz und 3x 3,1-m-"
                        "Digital-Busstelen, 51 St.-Martin-"
                        "Steinbogen/Laternenbogen/Heuwagen/"
                        "P-Schilder, 52 9,6-m-Aussichtsturm "
                        "KANALBLICK/Vogelhuetten/Bluehwiesen-"
                        "Pavillon/Solar-Poller, 53 Heseper "
                        "Wochenmarkt-Staende/Sandstein-"
                        "Dorfbrunnen/Schaukasten/Granit-Poller, "
                        "54 Bahnhof Hesepe Bahnsteigdach/"
                        "Bahnhofsuhr-Portal/Fahrkartenautomat/"
                        "Fahrradboxen, 55 Sportheim-Kiosk/"
                        "Tennisplatz/Calisthenics/Wegleuchten, "
                        "56 Kanu-Bootshaus/Einstiegssteg/"
                        "DLRG-Rettung/Anglerstege, 57 Friedhofs-"
                        "Sandsteintor/Holz-Glockenturm/Wasserstelle/"
                        "Zypressen, 58 Feuerwehr-Steigerturm/"
                        "E57-Sirenenmast/Hydranten-Insel/"
                        "Geraeteschuppen, 59 Dorfgasthof-"
                        "Grillpavillon/Boule-Bahn/Dorf-Backhaus/"
                        "Fass-Tische, 60 Meilenstein 60 mit "
                        "Windschopfwerk/Dorf-Uhr-Obelisk/"
                        "Klinker-Busunterstand/Eichenallee-"
                        "Kandelaber) plus "
                        "Web-3D-Status je Pfeiler "
                        "(vorhanden/geplant aus src/main.js und "
                        "src/hesepe_world.js). "
                        "Keine Pfade, keine Geheimnisse.")}



# ---------------- Studio v19: PS2 50-FPS- & Box-Budget ----------------
SPATIAL_TURBO_DATEI = "gta_ps2_box_spatial_turbo.h"
# Studio v19: R17-Disc-Pack-Erkennung in main_ps2.cpp (nur lesend,
# gross/klein wie im C++-Quelltext). Fenster-Boxen des Disc-Packs
# (pak_window_boxes) stehen am Marker PAK_BOX_WIN_START; die
# Ambient-Bereitschaft (pak_ambient_ready) braucht beide Bausteine
# pakAmbBuf und pakDirOff[512] - fehlt einer, bleibt sie ehrlich
# falsch, statt eine lauffaehige Ambient-Strecke vorzutäuschen.
PAK_WINDOW_BOXES_MARKER = "PAK_BOX_WIN_START"
PAK_AMBIENT_BUF_MARKER = "pakAmbBuf"
PAK_DIR_OFF_512_RE = re.compile(r"pakDirOff\s*\[\s*512\s*\]")


def _pak_window_boxes(text):
    """Disc-Pack-Fenster-Boxen vorhanden? (PAK_BOX_WIN_START)."""
    return PAK_WINDOW_BOXES_MARKER in (text or "")


def _pak_ambient_buf_vorhanden(text):
    """Ambient-Puffer pakAmbBuf im Quelltext vorhanden?"""
    return PAK_AMBIENT_BUF_MARKER in (text or "")


def _pak_dir_off_512_vorhanden(text):
    """Direktory-Offset-Feld pakDirOff[512] im Quelltext vorhanden?"""
    return bool(PAK_DIR_OFF_512_RE.search(text or ""))


def _pak_ambient_ready(text):
    """Disc-Pack-Ambient bereit? Braucht pakAmbBuf UND pakDirOff[512]."""
    quelle = text or ""
    return (_pak_ambient_buf_vorhanden(quelle)
            and _pak_dir_off_512_vorhanden(quelle))


# Studio v18: Frustum-Cell-Culling & Large-Precheck (v2) wird an
# diesen Markern in gta_ps2_box_spatial_turbo.h oder main_ps2.cpp
# erkannt (Kleinschreibung). Bewusst keine blossen "frustum"-
# Teilwoerter: ein Kommentar ueber Frustumebenen allein loest v2
# nicht aus, nur konkrete Culling-/Precheck-Funktionen oder eine
# explizite Versionsangabe 2.
SPATIAL_TURBO_V2_MARKER = (
    "frustumcell", "frustum_cell", "cellfrustum", "cell_frustum",
    "frustumcull", "frustum_cull", "frustum-cull",
    "cellculling", "cell_culling", "cell-culling",
    "largeprecheck", "large_precheck", "large-precheck",
    "precheck_large", "turbo_v2", "turbo v2", "spatial_turbo_v2",
)
SPATIAL_TURBO_V2_VERSION_RE = re.compile(
    r"(?:#define\s+spatial_turbo_version\s+2\b"
    r"|spatial_turbo_version\s*=\s*2\b"
    r"|spatial_turbo_version\s*:\s*2\b)")


def _spatial_turbo_v2_marker(text):
    """V2-Marker (oder None) in einem Quelltext, Kleinschreibung."""
    klein = (text or "").lower()
    if not klein:
        return None
    if SPATIAL_TURBO_V2_VERSION_RE.search(klein):
        return "spatial_turbo_version=2"
    for marker in SPATIAL_TURBO_V2_MARKER:
        if marker in klein:
            return marker
    return None


def _spatial_turbo_version(header_text, aktiv, haupt_text=""):
    """(Version 0/1/2, v2-Marker, Fundstelle) des Spatial-Turbos.

    0 = aus (Header nicht in main_ps2.cpp eingebunden), 1 =
    16x16-Raumgitter v1 (eingebunden, keine v2-Marker), 2 =
    Frustum-Cell-Culling & Large-Precheck v2 (eingebunden und
    Frustum-Marker/Funktionen oder explizite Version 2 im Header
    oder in main_ps2.cpp vorhanden). Ein v2-Marker wird auch ohne
    Einbindung gemeldet (Code vorhanden, aber aus) - erlogen wird
    nichts: ohne Header und ohne Marker bleibt die Version 0/1."""
    marker = _spatial_turbo_v2_marker(header_text)
    fundstelle = "header" if marker else None
    if marker is None and haupt_text:
        marker = _spatial_turbo_v2_marker(haupt_text)
        if marker:
            fundstelle = "main_ps2.cpp"
    if not aktiv:
        return 0, marker, fundstelle
    return (2 if marker else 1), marker, fundstelle


def perf_budget_info(mods=None):
    """PS2 50-FPS- & Box-Budget frisch von der Platte (nur lesend).

    Studio v19: Liest das echte MAX_CPU_BOXES-Limit aus
    main_ps2.cpp (24576), erkennt per #include, ob der Spatial
    Box-Bucket Turbo (gta_ps2_box_spatial_turbo.h, Pfeiler 48)
    eingebunden ist, und leitet daraus plus den Frustum-
    Markern im Header oder in main_ps2.cpp die Version
    spatial_turbo_version ab (0 = aus, 1 = 16x16-Raumgitter v1,
    2 = Frustum-Cell-Culling & Large-Precheck v2) mit dem Label
    INAKTIV / TURBO v1 AKTIV / TURBO v2 FRUSTUM
    (spatial_turbo_label) und Details in spatial_turbo_detail;
    ein gefundener v2-Marker wird getrennt als
    spatial_turbo_v2_marker/_vorhanden/_fundstelle gemeldet,
    auch wenn der Turbo noch nicht eingebunden ist. Dazu die
    R17-Disc-Pack-Erkennung aus main_ps2.cpp: pak_window_boxes
    (Marker PAK_BOX_WIN_START) und pak_ambient_ready (beide
    Marker pakAmbBuf und pakDirOff[512] noetig; die Teilmarker
    werden als pak_ambient_buf_vorhanden und
    pak_dir_off_512_vorhanden einzeln gemeldet). Meldet den
    Meilenstein-Fortschritt als milestone_progress_pct (aktive
    Pfeiler von 60 in Prozent), zaehlt die PS2-Grafik-Header
    (gta_ps2_gfx_*.h direkt in poc-ps2/, sicherer glob wie bei
    der Pfeiler-Matrix) und stellt die statischen addBox-Aufrufe
    aus der Modul-Matrix gegen das Limit (mit Reserve und
    Prozentanteil). PAL-Ziel fest: 50 FPS = 20,0 ms je Bild.
    Keine absoluten Pfade, keine Geheimnisse. Der optionale
    mods-Parameter erlaubt der Status-API, die bereits gelesene
    Matrix wiederzuverwenden statt doppelt zu lesen."""
    try:
        haupt = PS2_MAIN_FILE.read_text(encoding="utf-8",
                                        errors="ignore")
    except Exception:
        haupt = ""
    treffer = re.search(r"#define\s+MAX_CPU_BOXES\s+(\d+)", haupt)
    max_boxes = int(treffer.group(1)) if treffer else None
    base = POC.resolve()
    turbo_pfad = (base / SPATIAL_TURBO_DATEI).resolve()
    turbo_datei = bool(turbo_pfad.parent == base
                       and turbo_pfad.is_file())
    turbo_aktiv = SPATIAL_TURBO_DATEI in _ps2_aktiv_namen()
    turbo_text = ""
    if turbo_datei:
        try:
            with turbo_pfad.open("rb") as fh:
                turbo_text = fh.read(2000000).decode(
                    "utf-8", "ignore")
        except Exception:
            turbo_text = ""
    turbo_version, turbo_v2_marker, turbo_v2_fundstelle = \
        _spatial_turbo_version(turbo_text, turbo_aktiv, haupt)
    turbo_label = {0: "INAKTIV", 1: "TURBO v1 AKTIV",
                   2: "TURBO v2 FRUSTUM"}[turbo_version]
    turbo_detail = {
        0: "aus: gta_ps2_box_spatial_turbo.h nicht eingebunden",
        1: "Spatial-Turbo v1: 16x16-Raumgitter aktiv",
        2: "Spatial-Turbo v2: Frustum-Cell-Culling & "
           "Large-Precheck aktiv"}[turbo_version]
    gfx_anzahl = 0
    for roh in glob.glob(str(base / "gta_ps2_gfx_*.h")):
        try:
            pfad = Path(roh).resolve()
            if (pfad.parent == base and pfad.is_file()
                    and PS2_MODUL_RE.fullmatch(pfad.name)):
                gfx_anzahl += 1
        except Exception:
            continue
    if mods is None:
        mods = ps2_modules_info()
    pfeiler = mods.get("pfeiler") or []
    pfeiler_live = sum(1 for p in pfeiler
                       if p.get("status") in ("aktiv", "vorhanden"))
    boxen = mods.get("boxen_aufrufe_gesamt") or 0
    reserve = (max_boxes - boxen) if max_boxes is not None else None
    anteil = (round(boxen * 1000 / max_boxes) / 10
              if max_boxes else None)
    pfeiler_gesamt = len(pfeiler)
    return {"ok": True, "studio": "v19", "zeit_utc": _iso(time.time()),
            "ordner": base.name,
            "max_cpu_boxes": max_boxes,
            "max_cpu_boxes_vorhanden": treffer is not None,
            "spatial_turbo_active": bool(turbo_aktiv),
            "spatial_turbo_version": turbo_version,
            "spatial_turbo_label": turbo_label,
            "spatial_turbo_detail": turbo_detail,
            "spatial_turbo_v2_marker_vorhanden":
                turbo_v2_marker is not None,
            "spatial_turbo_v2_marker": turbo_v2_marker,
            "spatial_turbo_v2_fundstelle": turbo_v2_fundstelle,
            "spatial_turbo_datei": SPATIAL_TURBO_DATEI,
            "spatial_turbo_datei_vorhanden": turbo_datei,
            "pak_window_boxes": _pak_window_boxes(haupt),
            "pak_window_boxes_marker": (
                PAK_WINDOW_BOXES_MARKER
                if _pak_window_boxes(haupt) else None),
            "pak_ambient_ready": _pak_ambient_ready(haupt),
            "pak_ambient_buf_vorhanden": _pak_ambient_buf_vorhanden(haupt),
            "pak_dir_off_512_vorhanden": _pak_dir_off_512_vorhanden(haupt),
            "gfx_header_anzahl": gfx_anzahl,
            "header_anzahl": mods.get("anzahl"),
            "aktiv_anzahl": mods.get("aktiv_anzahl"),
            "boxen_aufrufe_gesamt": boxen,
            "box_reserve": reserve,
            "boxen_anteil_prozent": anteil,
            "box_reserve_prozent": (round(1000 - anteil * 10) / 10
                                    if anteil is not None else None),
            "pal_fps_ziel": 50,
            "pal_frame_budget_ms": 20.0,
            "pfeiler_gesamt": pfeiler_gesamt,
            "pfeiler_live_anzahl": pfeiler_live,
            "pfeiler_bereit_anzahl": pfeiler_gesamt - pfeiler_live,
            "milestone_progress_pct": (
                round(pfeiler_live * 1000 / pfeiler_gesamt) / 10
                if pfeiler_gesamt else None),
            "hinweis": ("Studio v19 PS2 50-FPS- & Box-Budget: "
                        "MAX_CPU_BOXES aus main_ps2.cpp (24576), "
                        "Spatial-Turbo-Version "
                        "spatial_turbo_version (0 aus, 1 "
                        "16x16-Raumgitter v1, 2 Frustum-Cell-"
                        "Culling & Large-Precheck v2 mit "
                        "Frustum-Markern im Header "
                        "gta_ps2_box_spatial_turbo.h oder in "
                        "main_ps2.cpp; Pfeiler 48, Engine-"
                        "Beschleuniger fuer ueber 10.000 Boxen "
                        "bei stabilen 50 FPS PAL; Label "
                        "INAKTIV / TURBO v1 AKTIV / "
                        "TURBO v2 FRUSTUM, aktiv nur bei "
                        "#include), R17-Disc-Pack "
                        "pak_window_boxes (PAK_BOX_WIN_START "
                        "in main_ps2.cpp) und pak_ambient_ready "
                        "(pakAmbBuf und pakDirOff[512] in "
                        "main_ps2.cpp, beide Marker noetig; "
                        "fehlen sie, bleibt die Anzeige ehrlich "
                        "falsch), Meilenstein-Fortschritt "
                        "in Prozent (aktive Pfeiler von 60), "
                        "Grafik-"
                        "Header gta_ps2_gfx_*.h direkt in poc-ps2/, "
                        "statische addBox-Aufrufe gegen das Limit "
                        "mit Reserve, PAL-Ziel 50 FPS = 20,0 ms je "
                        "Bild. Keine Pfade, keine Geheimnisse.")}


# ---------------- Studio v15: 1:1-Proportions-Telemetrie (Dual) ----------------
# Referenzmasse: Spieler 1,75 m, Bulli 2,15 m. PS2-Seite (v13, bleibt
# abwaertskompatibel): dynamische Quelle ist
# tools/audit_ps2_proportions.py unter renderware/poc-ps2/ (falls
# vorhanden); sonst greift die eingebaute Fallback-Pruefung unten auf
# main_ps2.cpp und die Prop-Header zu. Web-Seite (v14): dynamisch
# node tools/audit_web_proportions.mjs --root <Repo-Wurzel> --json
# (fester Befehlsaufbau ohne Shell, 8 s Zeitgrenze); fehlt Skript
# oder Node, greift der eingebaute Web-Fallback auf src/main.js und
# src/hesepe_world.js mit denselben 18 Pruefungen und Soll-Werten.
# Status je Pruefung: PASS (Ist erfuellt Soll), WARN (knapp darunter,
# ab 90 % des Solls) oder FAIL. Ampel dazu: PASS = gruen, WARN =
# gelb, FAIL = rot. dual_verdict ist PASS nur, wenn beide Seiten
# PASS sind. Keine absoluten Pfade und keine Geheimnisse in der
# Antwort; nur Dateinamen.
PROPORTIONS_AUDIT_FILE = POC / "tools" / "audit_ps2_proportions.py"
PROP_PLAYER_H_M = 1.75
PROP_BULLI_H_M = 2.15
# Studio v15: kompakte 1:1-Hoehenmarken fuer den visuellen
# Hoehenvergleich im Frontend (Spieler 1,75 m als Referenz gegen
# LAB-Halle 6,20 m, Trennwand 3,00 m, Laeden 5,00-5,60 m,
# Wohnhaeuser 6,80-7,40 m, Windmuehle 17,8 m und
# St.-Martin-Kirche 25,7-26,3 m). hoehe_m ist der Balkenwert im
# Diagramm (bei Bereichen ein fester Repräsentativwert aus den
# Auditor-Ist-Werten: Laeden 5,4 m, Haeuser 7,2 m, Kirche 25,7 m);
# von_m/bis_m geben die echte Bereichsspanne an.
PROP_SCALE_LANDMARKS = [
    {"id": "spieler", "name": "Spieler (Referenz)",
     "hoehe_m": 1.75, "von_m": 1.75, "bis_m": 1.75,
     "hoehe_text": "1,75 m", "referenz": True},
    {"id": "bulli", "name": "Bulli",
     "hoehe_m": 2.15, "von_m": 2.15, "bis_m": 2.15,
     "hoehe_text": "2,15 m", "referenz": False},
    {"id": "lab_tuer", "name": "LAB-Tür",
     "hoehe_m": 2.55, "von_m": 2.55, "bis_m": 2.55,
     "hoehe_text": "2,55 m", "referenz": False},
    {"id": "lab_trennwand", "name": "LAB-Trennwand",
     "hoehe_m": 3.0, "von_m": 3.0, "bis_m": 3.0,
     "hoehe_text": "3,00 m", "referenz": False},
    {"id": "laeden", "name": "Läden",
     "hoehe_m": 5.4, "von_m": 5.0, "bis_m": 5.6,
     "hoehe_text": "5,00–5,60 m", "referenz": False},
    {"id": "lab_halle", "name": "LAB-Halle",
     "hoehe_m": 6.2, "von_m": 6.2, "bis_m": 6.2,
     "hoehe_text": "6,20 m", "referenz": False},
    {"id": "wohnhaeuser", "name": "Wohnhäuser",
     "hoehe_m": 7.2, "von_m": 6.8, "bis_m": 7.4,
     "hoehe_text": "6,80–7,40 m", "referenz": False},
    {"id": "laternen", "name": "Laternen",
     "hoehe_m": 7.0, "von_m": 7.0, "bis_m": 7.0,
     "hoehe_text": "7,0 m", "referenz": False},
    {"id": "baeume", "name": "Bäume",
     "hoehe_m": 10.5, "von_m": 10.5, "bis_m": 10.5,
     "hoehe_text": "10,5 m", "referenz": False},
    {"id": "windmuehle", "name": "Windmühle",
     "hoehe_m": 17.8, "von_m": 17.8, "bis_m": 17.8,
     "hoehe_text": "17,8 m", "referenz": False},
    {"id": "kirche", "name": "St.-Martin-Kirche",
     "hoehe_m": 25.7, "von_m": 25.7, "bis_m": 26.3,
     "hoehe_text": "25,7–26,3 m", "referenz": False},
]


def _prop_soll_text(soll):
    if isinstance(soll, dict):
        if "min_m" in soll:
            return ">= %.2f m" % soll["min_m"]
        if "range" in soll:
            lo, hi = soll["range"]
            return ("%.2f m" % lo) if lo == hi else ("%.2f..%.2f m" % (lo, hi))
        if "exact" in soll:
            return "== %s" % soll["exact"]
        if "text" in soll:
            return soll["text"]
    return "?"


def _prop_ampel(status):
    return {"PASS": "gruen", "WARN": "gelb", "FAIL": "rot"}.get(status, "rot")


def _prop_normalize(checks, quelle, scanned):
    # Einheitliches JSON fuer dynamische und Fallback-Pruefungen.
    out = []
    summary = {"pass": 0, "warn": 0, "fail": 0}
    for c in checks or []:
        if not isinstance(c, dict):
            continue
        status = str(c.get("status") or "FAIL").upper()
        if status not in ("PASS", "WARN", "FAIL"):
            status = "FAIL"
        summary[status.lower()] += 1
        soll = c.get("soll") if isinstance(c.get("soll"), dict) else {}
        gruppe = c.get("group") or c.get("gruppe") or ""
        quelle_c = c.get("source") or c.get("quelle") or ""
        out.append({
            "id": c.get("id"), "gruppe": gruppe, "group": gruppe,
            "label": c.get("label") or c.get("id") or "",
            "ist_m": c.get("ist_m"), "soll": soll,
            "soll_text": _prop_soll_text(soll), "status": status,
            "ampel": _prop_ampel(status), "source": quelle_c,
            "quelle": quelle_c, "detail": c.get("detail") or "",
        })
    gesamtstatus = ("FAIL" if summary["fail"]
                    else ("WARN" if summary["warn"] else "PASS"))
    return {
        "gesamtstatus": gesamtstatus, "gesamt_status": gesamtstatus,
        "status_gesamt": gesamtstatus, "ampel": _prop_ampel(gesamtstatus),
        "summary": {"pass": summary["pass"], "warn": summary["warn"],
                    "fail": summary["fail"],
                    "gesamt": summary["pass"] + summary["warn"]
                    + summary["fail"]},
        "checks": out, "pruefungen": out,
        "quelle": quelle,
        "files_scanned": [Path(n).name for n in (scanned or [])],
    }


def _prop_spieler_check():
    return {
        "id": "player_height", "group": "Referenz",
        "label": "Spieler (Referenzhoehe)",
        "soll": {"range": [PROP_PLAYER_H_M, PROP_PLAYER_H_M]},
        "ist_m": PROP_PLAYER_H_M, "status": "PASS",
        "source": "Referenzmass 1,75 m (Bulli 2,15 m)",
        "detail": "Alle Soll-Werte sind echte Strassen- und Bau-Masse "
                  "im Verhaeltnis zum 1,75-m-Spieler.",
    }


def _prop_fnum(token):
    token = str(token).strip()
    if token.endswith("f"):
        token = token[:-1]
    try:
        return float(token)
    except ValueError:
        return None


def _prop_split_args(inner):
    parts, depth, in_str, cur, i = [], 0, False, [], 0
    while i < len(inner):
        ch = inner[i]
        if in_str:
            cur.append(ch)
            if ch == "\\" and i + 1 < len(inner):
                cur.append(inner[i + 1])
                i += 2
                continue
            if ch == '"':
                in_str = False
        elif ch == '"':
            in_str = True
            cur.append(ch)
        elif ch in "([{":
            depth += 1
            cur.append(ch)
        elif ch in ")]}":
            depth -= 1
            cur.append(ch)
        elif ch == "," and depth == 0:
            parts.append("".join(cur).strip())
            cur = []
        else:
            cur.append(ch)
        i += 1
    parts.append("".join(cur).strip())
    return parts


def _prop_find_calls(text, name, start=0, end=None):
    if end is None:
        end = len(text)
    out = []
    for m in re.finditer(r"\b" + re.escape(name) + r"\s*\(", text[start:end]):
        open_idx = start + m.end() - 1
        depth, in_str, i = 0, False, open_idx
        while i < end:
            ch = text[i]
            if in_str:
                if ch == "\\":
                    i += 2
                    continue
                if ch == '"':
                    in_str = False
            elif ch == '"':
                in_str = True
            elif ch == "(":
                depth += 1
            elif ch == ")":
                depth -= 1
                if depth == 0:
                    out.append(_prop_split_args(text[open_idx + 1:i]))
                    break
            i += 1
    return out


def _prop_table_rows(text):
    return [_prop_split_args(m.group(0)[1:-1])
            for m in re.finditer(r"\{[^{}]*\}", text or "", re.S)]


def _prop_read(name):
    # Nur fester Dateiname direkt in poc-ps2/ (kein Pfad von aussen).
    try:
        pfad = (POC / Path(name).name).resolve()
        if pfad.parent != POC.resolve() or not pfad.is_file():
            return ""
        return pfad.read_text(encoding="utf-8", errors="replace")
    except Exception:
        return ""


def _prop_status_min(ist, soll):
    if ist is None:
        return "FAIL"
    if ist >= soll:
        return "PASS"
    if ist >= soll * 0.90:
        return "WARN"
    return "FAIL"


def _prop_check(cid, gruppe, label, soll, ist, source, detail):
    status = _prop_status_min(ist, soll["min_m"]) if "min_m" in soll \
        else soll.get("_status", "FAIL")
    if "range" in soll:
        lo, hi = soll["range"]
        if ist is None:
            status = "FAIL"
        elif lo <= ist <= hi:
            status = "PASS"
        elif abs(ist - lo) <= 0.15 or abs(ist - hi) <= 0.15:
            status = "WARN"
        else:
            status = "FAIL"
    soll_out = {k: v for k, v in soll.items() if not k.startswith("_")}
    return {"id": cid, "group": gruppe, "label": label, "soll": soll_out,
            "ist_m": (round(ist, 4) if ist is not None else None),
            "status": status, "source": source, "detail": detail}


def _prop_fallback_checks():
    # Eingebaute Pruefung auf main_ps2.cpp und die Prop-Header.
    # Gleiche Soll-Werte wie tools/audit_ps2_proportions.py.
    main = _prop_read("main_ps2.cpp")
    village = _prop_read("village_data.h")
    bus = _prop_read("gta_ps2_gfx_bus_shelters.h")
    charm = _prop_read("gta_ps2_gfx_village_charm.h")
    guard = _prop_read("gta_ps2_gfx_guardrails_posts.h")
    foliage = _prop_read("gta_ps2_gfx_foliage_fences.h")
    hallhdr = _prop_read("gta_ps2_gfx_hall_interior.h")
    heim3d = _prop_read("gta_ps2_gfx_heim_expansions_3d.h")
    lamps = _prop_read("gta_hesepe_night_lamps.h")
    scanned = [n for n in ("main_ps2.cpp", "village_data.h",
                           "gta_ps2_gfx_bus_shelters.h",
                           "gta_ps2_gfx_village_charm.h",
                           "gta_ps2_gfx_guardrails_posts.h",
                           "gta_ps2_gfx_foliage_fences.h",
                           "gta_ps2_gfx_hall_interior.h",
                           "gta_ps2_gfx_heim_expansions_3d.h",
                           "gta_hesepe_night_lamps.h")
               if (POC / n).is_file()]
    checks = []
    ceiling = None
    ceiling_src = "main_ps2.cpp buildRoom Querbalken"
    m = re.search(r"addBox\(0,\s*-6\.0f\s*\+\s*\(float\)bi\s*\*\s*3\.0f,\s*([0-9.]+)f", main)
    if m:
        ceiling = float(m.group(1))
    else:
        m = re.search(r"Querbalken-Unterseite z\s*=\s*([0-9]+(?:[.,][0-9]+)?)\s*m", hallhdr)
        if m:
            ceiling = float(m.group(1).replace(",", "."))
            ceiling_src = "gta_ps2_gfx_hall_interior.h Kopfkommentar"
    checks.append(_prop_check(
        "hall_ceiling", "LAB-Halle", "Deckenhoehe (Querbalken-Unterseite)",
        {"min_m": 5.8}, ceiling, ceiling_src,
        "Soll >= 5,80 m bei 1,75-m-Spieler; Ist = Binder-Unterkante."))
    part_min, part_detail = None, "keine Room-dividers gefunden"
    div_idx = main.find("Room dividers")
    if div_idx >= 0:
        heights = []
        for args in _prop_find_calls(main, "addWallBoxPTex", div_idx, div_idx + 1600):
            if len(args) >= 5:
                h = _prop_fnum(args[4])
                if h is not None:
                    heights.append(h)
        if heights:
            part_min = min(heights)
            part_detail = "Trennwand-Hoehen: " + ", ".join("%.2f" % h for h in heights)
    checks.append(_prop_check(
        "hall_partition_min", "LAB-Halle", "niedrigste Innen-Trennwand",
        {"min_m": 2.4}, part_min, "main_ps2.cpp buildRoom Room dividers",
        part_detail + " (Alarm bei Stummelwaenden!)."))
    hall_door, shop_door, shop_door_n = None, None, 0
    for args in _prop_find_calls(main, "registerDoor"):
        if len(args) > 8:
            v = _prop_fnum(args[8])
            if v is None:
                continue
            if args[0].strip().strip('"') == "heim-halle":
                hall_door = v if hall_door is None else min(hall_door, v)
            if "b->id" in args[0]:
                shop_door_n += 1
                shop_door = v if shop_door is None else min(shop_door, v)
    checks.append(_prop_check(
        "hall_door", "LAB-Halle", "physische Tuerhoehe (LAB-Halle)",
        {"min_m": 2.45}, hall_door, 'main_ps2.cpp registerDoor "heim-halle"',
        "Blatthoehe der Hallen-Doppeltuer."))
    shop_wh = None
    m = re.search(r"const float wh\s*=\s*([0-9.]+)f", main)
    if m:
        shop_wh = float(m.group(1))
    checks.append(_prop_check(
        "shop_wallh", "Dorf/Gewerbe/OSM", "Laden-wallH",
        {"min_m": 5.0}, shop_wh, "main_ps2.cpp const float wh",
        "Begehbare Laeden Typ 0..3."))
    house_ist, haus_detail = shop_wh, ""
    m = re.search(r'float wallH = isKirche \? ([0-9.]+)f : \(!strcmp\(b->id, "haus1"\) \? ([0-9.]+)f : ([0-9.]+)f\)', main)
    if m:
        kirche_w, haus1_w, house_w = float(m.group(1)), float(m.group(2)), float(m.group(3))
        vals = [v for v in (shop_wh, haus1_w, house_w) if v is not None]
        house_ist = min(vals) if vals else None
        haus_detail = "haus1 %.2f m, Wohnhaus %.2f m (Kirche-Nave %.2f m separat Turm-Pruefung)" % (haus1_w, house_w, kirche_w)
    osm_vals = []
    for parts in _prop_table_rows(village):
        if len(parts) == 20 and parts[1] == "7":
            v = _prop_fnum(parts[19])
            if v is not None and v > 0.5:
                osm_vals.append(v)
    if osm_vals:
        haus_detail += "; OSM-hoehe min %.2f m (%d Haeuser, Detail)" % (min(osm_vals), len(osm_vals))
    checks.append(_prop_check(
        "house_bank_wallh", "Dorf/Gewerbe/OSM", "Wohnhaus/Bank wallH",
        {"min_m": 6.5}, house_ist, "main_ps2.cpp wallH-Ternaer + Laden-wh",
        haus_detail or "keine wallH-Zuweisungen gefunden."))
    tower_top = None
    t_idx = main.find("Kirchturm mit Spitzhelm")
    if t_idx >= 0:
        t_end = main.find("R12: Strebepfeiler", t_idx)
        if t_end < 0:
            t_end = t_idx + 3000
        tops = []
        for args in _prop_find_calls(main, "addBox", t_idx, t_end):
            if len(args) >= 6 and args[0].strip() == "tx2":
                z0, hz = _prop_fnum(args[2]), _prop_fnum(args[5])
                if z0 is not None and hz is not None:
                    tops.append(z0 + hz)
        if tops:
            tower_top = max(tops)
    checks.append(_prop_check(
        "church_tower", "Dorf/Gewerbe/OSM", "Kirchturm (inkl. Kreuz)",
        {"min_m": 22.0}, tower_top, "main_ps2.cpp Kirchturm addBox(tx2,...)",
        "Oberste Turm-Boxenoberkante."))
    checks.append(_prop_check(
        "shop_doors", "Dorf/Gewerbe/OSM", "Laden-Tueren (Blatthoehe)",
        {"min_m": 2.45}, shop_door, "main_ps2.cpp registerDoor(b->id,...)",
        "%d b->id-Tueren." % shop_door_n))

    roof_bottoms = []
    for parts in _prop_table_rows(bus):
        if len(parts) == 12 and parts[11] == "0":
            z, hz = _prop_fnum(parts[2]), _prop_fnum(parts[6])
            if z is not None and hz is not None:
                roof_bottoms.append(z - hz)
    checks.append(_prop_check(
        "bus_shelter_roof", "Ausstattung & Umwelt", "Bushaltestellen-Dach (Unterkante)",
        {"min_m": 2.65}, (min(roof_bottoms) if roof_bottoms else None),
        "gta_ps2_gfx_bus_shelters.h kind=0 (Dach)",
        "%d Daecher; Kopffreiheit ueber 1,75-m-Spieler." % len(roof_bottoms)))
    sign_tops = []
    for parts in _prop_table_rows(charm):
        if len(parts) >= 8 and parts[1] == "VC_PART_SIGN_PANEL":
            cz, hz = _prop_fnum(parts[4]), _prop_fnum(parts[7])
            if cz is not None and hz is not None:
                sign_tops.append(cz + hz)
    checks.append(_prop_check(
        "town_sign_height", "Ausstattung & Umwelt", "Ortsschilder (Tafel-Oberkante)",
        {"min_m": 2.80}, (min(sign_tops) if sign_tops else None),
        "gta_ps2_gfx_village_charm.h VC_PART_SIGN_PANEL",
        "%d Tafeln HESEPE/STADT BRAMSCHE." % len(sign_tops)))
    post_hs = []
    for parts in _prop_table_rows(guard):
        if len(parts) == 13 and parts[12] == "1":
            hz = _prop_fnum(parts[6])
            if hz is not None:
                post_hs.append(2.0 * hz)
    checks.append(_prop_check(
        "delineator_post", "Ausstattung & Umwelt", "Leitpfosten (Reflektor)",
        {"min_m": 0.95}, (min(post_hs) if post_hs else None),
        "gta_ps2_gfx_guardrails_posts.h kind=1",
        "%d Pfosten; Hoehe = 2*hz." % len(post_hs)))
    tree_tops = []
    for parts in _prop_table_rows(foliage):
        if parts and parts[-1] == "FFX_KIND_CROWN_TOP" and len(parts) >= 6:
            z0, h = _prop_fnum(parts[2]), _prop_fnum(parts[5])
            if z0 is not None and h is not None:
                tree_tops.append(z0 + h)
    checks.append(_prop_check(
        "trees", "Ausstattung & Umwelt", "Baeume (Kronenoberkante)",
        {"min_m": 8.0}, (min(tree_tops) if tree_tops else None),
        "gta_ps2_gfx_foliage_fences.h FFX_KIND_CROWN_TOP",
        "%d Oberkronen; Ist = niedrigste Baumspitze." % len(tree_tops)))
    lamp_top = None
    mz = re.search(r"#define NL_HEAD_Z ([0-9.]+)f", lamps)
    mh = re.search(r"#define NL_HEAD_HZ ([0-9.]+)f", lamps)
    if mz and mh:
        lamp_top = float(mz.group(1)) + float(mh.group(1))
    checks.append(_prop_check(
        "street_lamps", "Ausstattung & Umwelt", "Strassenlaternen (Leuchtkopf-Oberkante)",
        {"min_m": 6.4}, lamp_top, "gta_hesepe_night_lamps.h NL_HEAD_Z/HZ",
        "Leuchtkopf-Oberkante = NL_HEAD_Z + NL_HEAD_HZ."))
    solar_bottoms = []
    for parts in _prop_table_rows(heim3d):
        if len(parts) >= 9 and parts[1] == "HE3D_PART_SOLAR_MODULE":
            cz, hz = _prop_fnum(parts[5]), _prop_fnum(parts[8])
            if cz is not None and hz is not None:
                solar_bottoms.append(cz - hz)
    solar_ist = min(solar_bottoms) if solar_bottoms else None
    if solar_ist is not None and ceiling is not None and solar_ist > ceiling:
        solar_status, solar_note = "PASS", "Solar-Unterkante ueber Hallendecke."
    elif solar_ist is None:
        solar_status, solar_note = "FAIL", "keine Solarmodule gefunden."
    else:
        solar_status, solar_note = "FAIL", "Solarmodule NICHT ueber der Hallendecke!"
    solar_soll = {"_status": solar_status,
                  "above_ceiling_m": ceiling,
                  "text": ("> Decke %.2f m" % ceiling if ceiling is not None else "> Decke")}
    checks.append(_prop_check(
        "hall_solar_above_ceiling", "LAB-Halle", "Solardach ueber Hallendecke",
        solar_soll, solar_ist, "gta_ps2_gfx_heim_expansions_3d.h HE3D_PART_SOLAR_MODULE",
        solar_note))
    rail_tops, curve_czs = [], []
    for parts in _prop_table_rows(guard):
        if len(parts) == 13 and parts[12] == "0":
            z, hz = _prop_fnum(parts[2]), _prop_fnum(parts[6])
            if z is not None and hz is not None:
                rail_tops.append(z + hz)
        elif len(parts) == 13 and parts[12] == "2":
            z = _prop_fnum(parts[2])
            if z is not None:
                curve_czs.append(z)
    checks.append(_prop_check(
        "guardrail_top", "Ausstattung & Umwelt", "Leitplanke (Oberkante, Zusatz)",
        {"min_m": 0.90}, (max(rail_tops) if rail_tops else None),
        "gta_ps2_gfx_guardrails_posts.h kind=0",
        "%d Planken; deutsche Normhoehe ~0,90 m." % len(rail_tops)))
    checks.append(_prop_check(
        "curve_sign_height", "Ausstattung & Umwelt", "Kurven-Richtungstafeln Mitte (Zusatz)",
        {"range": [2.15, 2.55]}, (min(curve_czs) if curve_czs else None),
        "gta_ps2_gfx_guardrails_posts.h kind=2",
        "%d Tafeln; Soll 2,15..2,55 m (ueber PKW-Dach)." % len(curve_czs)))
    column_tops, dhl_tops = [], []
    for parts in _prop_table_rows(charm):
        if len(parts) >= 8 and parts[1] == "VC_PART_FOUNT_COLUMN":
            cz, hz = _prop_fnum(parts[4]), _prop_fnum(parts[7])
            if cz is not None and hz is not None:
                column_tops.append(cz + hz)
        if len(parts) >= 8 and parts[2].startswith("838"):
            cz, hz = _prop_fnum(parts[4]), _prop_fnum(parts[7])
            if cz is not None and hz is not None:
                dhl_tops.append(cz + hz)
    checks.append(_prop_check(
        "fountain_column", "Ausstattung & Umwelt", "Brunnensaeule bis (Zusatz)",
        {"min_m": 2.45}, (min(column_tops) if column_tops else None),
        "gta_ps2_gfx_village_charm.h VC_PART_FOUNT_COLUMN",
        "Dorfbrunnen Kirchplatz; Soll-Oberkante 2,45 m."))
    checks.append(_prop_check(
        "dhl_station_height", "Ausstattung & Umwelt", "DHL-Paketstation gesamt (Zusatz)",
        {"range": [2.25, 2.25]}, (max(dhl_tops) if dhl_tops else None),
        "gta_ps2_gfx_village_charm.h Post-Punkte x=838",
        "Gesamthoehe Soll exakt 2,25 m."))
    return checks, scanned


def _prop_via_audit_datei():
    # Dynamisch: tools/audit_ps2_proportions.py laden und ausfuehren.
    # Rueckgabe (checks, scanned, quelle) oder None bei jedem Fehler.
    try:
        if not PROPORTIONS_AUDIT_FILE.is_file():
            return None
        import importlib.util
        spec = importlib.util.spec_from_file_location(
            "studio_audit_ps2_proportions", PROPORTIONS_AUDIT_FILE)
        if spec is None or spec.loader is None:
            return None
        modul = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(modul)
        bericht = modul.run_audit(POC)
        scanned = [Path(n).name for n in bericht.get("files_scanned", [])]
        return (bericht.get("checks") or [], scanned,
                "audit_ps2_proportions.py (dynamisch geladen)")
    except Exception:
        return None


# ---------------- Studio v14: Web-3D-Proportionswaechter ----------------
# Dynamisch zuerst: node tools/audit_web_proportions.mjs --root
# <Repo-Wurzel> --json mit 8 s Zeitgrenze. Der Befehl ist fest
# aufgebaut (Liste, shell=False, keine Nutzereingabe): Skriptpfad,
# Wurzel und Flags stehen in den Konstanten oben. Fehlt Skript oder
# Node oder liefert es kein brauchbares JSON, greift der eingebaute
# Fallback mit denselben 18 Pruefungen, IDs und Soll-Werten auf
# src/main.js und src/hesepe_world.js. Der absolute Wurzelpfad aus
# dem Auditor-Bericht wird nie ausgegeben (nur relative Dateien).

def _web_read_fixed(pfad):
    # Nur die zwei festen Web-Quellen unter der Repo-Wurzel lesen.
    try:
        sicher = pfad.resolve()
        if REPO_ROOT.resolve() not in sicher.parents:
            return ""
        if not sicher.is_file():
            return ""
        return sicher.read_text(encoding="utf-8",
                                errors="replace")[:8000000]
    except Exception:
        return ""


def _web_slice(text, start_marker, end_marker=None, maxlen=None):
    try:
        i = (text or "").find(start_marker)
    except Exception:
        return ""
    if i < 0:
        return ""
    ende = len(text)
    if end_marker:
        j = text.find(end_marker, i + len(start_marker))
        if j >= 0:
            ende = j
    if maxlen:
        ende = min(ende, i + maxlen)
    return text[i:ende]


def _web_num(text, muster):
    m = re.search(muster, text or "")
    if not m:
        return None
    try:
        return float(str(m.group(1)).replace(",", "."))
    except Exception:
        return None


def _web_check(cid, gruppe, label, soll, ist, source, detail,
               status=None):
    if status is None:
        if isinstance(soll, dict) and "_status" in soll:
            status = soll["_status"]
        elif isinstance(soll, dict) and "min_m" in soll:
            status = _prop_status_min(ist, soll["min_m"])
        else:
            status = "FAIL"
    soll_out = {k: v for k, v in (soll or {}).items()
                if not k.startswith("_")}
    return {"id": cid, "group": gruppe, "label": label, "soll": soll_out,
            "ist_m": (round(ist, 4) if isinstance(ist, (int, float))
                      else ist),
            "status": status, "source": source, "detail": detail}


def _web_fallback_checks():
    # Eingebaute Web-Pruefung: gleiche 18 Pruefungen und Soll-Werte
    # wie tools/audit_web_proportions.mjs, ehrlich auf die beiden
    # Web-Quellen gelesen (fehlende Werte bleiben FAIL mit Text).
    main = _web_read_fixed(WEB_SRC_MAIN_FILE)
    hes = _web_read_fixed(WEB_SRC_HESEPE_FILE)
    scanned = [n for n, t in (("src/main.js", main),
                              ("src/hesepe_world.js", hes)) if t]
    checks = []
    outer = _web_num(main, r"const LAB_HALL_H = ([\d.]+);")
    outer_src = "src/main.js LAB_HALL_H"
    if outer is None:
        outer = _web_num(main, r"function wall\(w, d, x, z, h = ([\d.]+)\)")
        outer_src = "src/main.js wall()-Defaulthoehe"
    checks.append(_web_check(
        "hall_outer_walls", "LAB-Halle", "Aussenwaende (Defaulthoehe)",
        {"min_m": 5.8}, outer, outer_src,
        "Soll >= 5,80 m bei 1,75-m-Spieler."))
    part = _web_num(main, r"const LAB_PART_H = ([\d.]+);")
    part_src = "src/main.js LAB_PART_H"
    if part is not None:
        part_detail = "Trennwand-Hoehe %.2f m (partitionWall)." % part
    else:
        block = _web_slice(main, "function wall(", "function tree(",
                           20000)
        hs = []
        for m in re.finditer(r"wall\(([^)]*)\)", block):
            args = [a.strip() for a in m.group(1).split(",")]
            if len(args) == 5:
                v = _prop_fnum(args[4])
                if v is not None:
                    hs.append(v)
        if hs:
            part = min(hs)
            part_src = "src/main.js wall(...)-Trennwaende im Hallenblock"
            part_detail = ("Explizite Trennwand-Hoehen: "
                           + ", ".join("%.2f" % h for h in hs) + ".")
        else:
            part_detail = "keine Innen-Trennwaende gefunden"
    stummel = part is not None and part <= 1.5
    checks.append(_web_check(
        "hall_partition_min", "LAB-Halle",
        "niedrigste Innen-Trennwand", {"min_m": 2.8}, part, part_src,
        part_detail + (" STUMMELWAND-ALARM: <= 1,50 m ist keine "
                       "Raumwand!" if stummel
                       else " (Alarm bei <= 1,50 m)."),
        status=("FAIL" if stummel else None)))
    hall_door = _web_num(main, r"const LAB_DOOR_H = ([\d.]+);")
    checks.append(_web_check(
        "hall_doors", "LAB-Halle", "physische Hallentueren",
        {"min_m": 2.45}, hall_door,
        "src/main.js LAB_DOOR_H" if hall_door is not None
        else "src/main.js partitionWall",
        "Oeffnungshoehe der Hallentueren (Ziel 2,55 m)."
        if hall_door is not None
        else "keine partitionWall-Tueroeffnungen gefunden."))
    gate = _web_num(main, r"LAB_HALL_H - ([\d.]+)")
    gate_src = "src/main.js Eingangs-Sturz (LAB_HALL_H - Torhoehe)"
    if gate is None:
        gate = _web_num(main, r"box\(scene,\s*0\.\d+,\s*([\d.]+),\s*0\.\d+,[^)]*FLOOR_Y \+ [\d.]+,\s*7\.9\)")
        gate_src = "src/main.js Torpfosten am Eingang (z = 7,9)"
    checks.append(_web_check(
        "hall_gate", "LAB-Halle", "Eingangstor (lichte Hoehe)",
        {"min_m": 3.4}, gate, gate_src,
        "Soll >= 3,40 m (Tor fuer Bulli-Einfahrt)."))
    ceiling_y = _web_num(hes, r"hall:\s*\{[^}]*ceilingY:\s*([\d.]+)")
    checks.append(_web_check(
        "hall_ceiling", "LAB-Halle", "Hallendecke (Plattenhoehe)",
        {"min_m": 5.8}, ceiling_y if ceiling_y is not None else outer,
        "src/hesepe_world.js hall.ceilingY" if ceiling_y is not None
        else "src/main.js LAB_HALL_H",
        "Decken-Unterkante/Platte ueber der Halle."))
    panel_y = _web_num(hes, r"solardach:\s*\{[\s\S]{0,300}?panelY:\s*([\d.]+)")
    solar_ok = (panel_y is not None and ceiling_y is not None
                and panel_y > ceiling_y and panel_y >= 6.4)
    checks.append(_web_check(
        "hall_solar_roof", "LAB-Halle", "Solardach ueber Hallendecke",
        {"_status": "PASS" if solar_ok else "FAIL", "min_m": 6.4,
         "above_ceiling_m": ceiling_y,
         "text": "ueber Decke, >= 6,40 m"},
        panel_y, "src/hesepe_world.js solardach.panelY",
        "Modul-Mitte liegt ueber der Decke." if solar_ok
        else "Solardach muss ueber der Hallendecke bei >= 6,40 m "
             "liegen."))
    room_block = _web_slice(main, "const ROOM_CFG = {", "};", 400)
    room_h = _web_num(room_block, r"\bh:\s*([\d.]+)")
    checks.append(_web_check(
        "portal_ceiling", "Portal-Raeume",
        "Portal-Raumdecke (ROOM_CFG.h)", {"min_m": 4.2}, room_h,
        "src/main.js ROOM_CFG.h",
        "Innenraum-Decke der Portal-Raeume."))
    portal_door = _web_num(room_block, r"doorH:\s*([\d.]+)")
    portal_detail = "ROOM_CFG.doorH (echte Oeffnungshoehe)."
    if portal_door is None and room_h is not None:
        lintel = _web_num(main, r"box\(g, ROOM_CFG\.doorHalf \* 2,\s*([\d.]+),\s*ROOM_CFG\.wallT")
        if lintel is not None:
            portal_door = room_h - lintel
            portal_detail = ("abgeleitet: Decke %.2f m minus Sturz "
                             "%.2f m (kein doorH)." % (room_h, lintel))
    checks.append(_web_check(
        "portal_doors", "Portal-Raeume", "Portal-Tueren (lichte Hoehe)",
        {"min_m": 2.45}, portal_door, "src/main.js ROOM_CFG doorH/Sturz",
        portal_detail))
    wall_alt = _web_num(main, r"box\(g, w,\s*([\d.]+),\s*d,\s*wallMat")
    shop_wall = _web_num(main, r"shop && id !== 'bank' \? ([\d.]+)")
    checks.append(_web_check(
        "village_shops", "Dorf/Kirche", "Dorf-Laeden (Wandhoehe)",
        {"min_m": 5.0}, shop_wall if shop_wall is not None else wall_alt,
        "src/main.js wallH-Zaweig shop" if shop_wall is not None
        else "src/main.js villageBuilding box(g,w,H,d)",
        "Begehbare Laeden (Baumarkt, Nahversorger, Tankstelle)."))
    wall_h_slice = _web_slice(main, "const wallH =", "const roofH", 500)
    house_else = _web_num(wall_h_slice, r":\s*([\d.]+);")
    checks.append(_web_check(
        "village_houses_bank", "Dorf/Kirche",
        "Wohnhaeuser/Bank (Wandhoehe)", {"min_m": 6.8},
        house_else if house_else is not None else wall_alt,
        "src/main.js wallH-Elsezweig (Bank)" if house_else is not None
        else "src/main.js villageBuilding",
        "2-geschossige Wohnhaeuser und Bank."))
    kirche_wall = _web_num(wall_h_slice, r"id === 'kirche' \? ([\d.]+)")
    checks.append(_web_check(
        "church_nave", "Dorf/Kirche", "St.-Martin-Kirche Schiff",
        {"min_m": 9.0},
        kirche_wall if kirche_wall is not None else wall_alt,
        "src/main.js wallH kirche" if kirche_wall is not None
        else "src/main.js villageBuilding",
        "Schiff-Wandhoehe der Dorfkirche."))
    kirche_block = _web_slice(main, "if (id === 'kirche') {",
                              "scene.add(g);", 2500)
    tower_top = None
    for m in re.finditer(r"box\(g,\s*([\d.]+),\s*([\d.]+),\s*([\d.]+),\s*[\w.$]+,\s*(-?[\d.]+)\s*,\s*(-?[\d.]+)\s*,", kirche_block):
        # Gruppen: 1=w, 2=h, 3=d, 4=x, 5=y.
        try:
            w_top, h_top, d_top = float(m.group(1)), float(m.group(2)), float(m.group(3))
            y_top = float(m.group(5))
        except Exception:
            continue
        if w_top >= 1 and d_top >= 1:
            top = y_top + h_top / 2
            tower_top = top if tower_top is None else max(tower_top, top)
    checks.append(_web_check(
        "church_tower", "Dorf/Kirche", "Kirchturm (Schaft-Oberkante)",
        {"min_m": 24.0}, tower_top,
        "src/main.js villageBuilding Kirche box (Schaft)",
        "Oberkante des Turmschafts (ohne Spitzhelm/Kreuz)."))
    tree_fn = _web_slice(main, "function tree(", None, 4000)
    cluster_fn = _web_slice(main, "function treeCluster(", None, 4000)
    cone_pos = _web_num(tree_fn, r"c1\.position\.y = ([\d.]+) \* s")
    cone_h = _web_num(tree_fn, r"ConeGeometry\([^,]+,\s*([\d.]+) \* s")
    tree_scales = []
    for m in re.finditer(r"(?<![\w.])tree\((-?[\d.]+),\s*(-?[\d.]+),\s*([\d.]+)\)", main):
        try:
            tree_scales.append(float(m.group(3)))
        except Exception:
            pass
    tree_tops = []
    if cone_pos is not None and cone_h is not None and tree_scales:
        tree_tops.append((cone_pos + cone_h / 2) * min(tree_scales))
    blob = re.search(r"const blobs = \[\[0,\s*([\d.]+),\s*0,\s*([\d.]+)\]", cluster_fn)
    cluster_scales = []
    for m in re.finditer(r"(?<![\w.])treeCluster\((-?[\d.]+),\s*(-?[\d.]+),\s*([\d.]+)\)", main):
        try:
            cluster_scales.append(float(m.group(3)))
        except Exception:
            pass
    if blob and cluster_scales:
        tree_tops.append((float(blob.group(1)) + float(blob.group(2)))
                         * min(cluster_scales))
    tree_min = min(tree_tops) if tree_tops else None
    checks.append(_web_check(
        "trees", "Ausstattung", "Baeume (kleinste Spitze)",
        {"min_m": 8.0}, tree_min, "src/main.js tree()/treeCluster()",
        "Niedrigster Baum aus den skalierten Baum-Aufrufen."
        if tree_min is not None else "keine Baum-Geometrie gefunden."))
    lamp_fn = _web_slice(main, "function streetLamp(", None, 4000)
    lamp_tops = []
    cyl_m = re.search(r"cyl\(g,\s*[\d.]+,\s*[\d.]+,\s*([\d.]+),[^)]*,\s*0,\s*([\d.]+),\s*0\)", lamp_fn)
    if cyl_m:
        lamp_tops.append(float(cyl_m.group(2)) + float(cyl_m.group(1)) / 2)
    head_y = _web_num(lamp_fn, r"head\.position\.y = ([\d.]+)")
    head_r = _web_num(lamp_fn, r"SphereGeometry\(([\d.]+),")
    if head_y is not None:
        lamp_tops.append(head_y + (head_r or 0.0))
    for m in re.finditer(r"box\(g,\s*[\w.$]+,\s*([\d.]+),\s*[\w.$]+,\s*[\w.$]+,\s*0,\s*([\d.]+),\s*0\)", lamp_fn):
        lamp_tops.append(float(m.group(2)) + float(m.group(1)) / 2)
    checks.append(_web_check(
        "street_lamps", "Ausstattung", "Strassenlaternen (Oberkante)",
        {"min_m": 6.5}, (max(lamp_tops) if lamp_tops else None),
        "src/main.js streetLamp()",
        "Hoechste Laternen-Komponente (Mast/Kopf/Kappe)."))
    fence_h = _web_num(hes, r"fenceMesh = new THREE\.InstancedMesh\(new THREE\.CylinderGeometry\(0\.07, 0\.07,\s*([\d.]+),\s*6\)")
    checks.append(_web_check(
        "campus_fence", "Ausstattung", "Campus-Zaun (Pfostenhoehe)",
        {"min_m": 2.1}, fence_h,
        "src/hesepe_world.js fenceMesh (LAB-Campus)",
        "Zaunpfosten des LAB-Campus-Zauns."
        if fence_h is not None
        else "kein fenceMesh-Campus-Zaun gefunden."))
    cam = _web_num(main, r"THIRD_PERSON_CAM = \{\s*dist:\s*([\d.]+)")
    cam_src = "src/main.js THIRD_PERSON_CAM.dist"
    if cam is None:
        cam = _web_num(main, r"if \(optThirdPerson\) \{\s*const dist = ([\d.]+)")
        cam_src = "src/main.js 3rd-Person dist (inline)"
    checks.append(_web_check(
        "camera_distance", "Ausstattung", "Kamera-Abstand (3. Person)",
        {"min_m": 5.5}, cam, cam_src,
        "Folgeabstand der 3rd-Person-Kamera."))
    bulli_slice = _web_slice(main, "const bulliGroup", None, 3500)
    bulli_top = None
    for m in re.finditer(r"box\(bulliGroup,\s*([\d.]+),\s*([\d.]+),\s*([\d.]+),\s*[\w.$]+,\s*(-?[\d.]+)\s*,\s*(-?[\d.]+)\s*,", bulli_slice):
        try:
            top = float(m.group(5)) + float(m.group(2)) / 2
        except Exception:
            continue
        bulli_top = top if bulli_top is None else max(bulli_top, top)
    checks.append(_web_check(
        "bulli_roof", "Ausstattung", "Bulli-Dachhoehe (Oberkante)",
        {"min_m": 2.05}, bulli_top, "src/main.js bulliGroup box()",
        "Hoechste Bulli-Karosserie-Box (Dach)."))
    pl_count = len(re.findall(r"new THREE\.PointLight", hes))
    checks.append(_web_check(
        "pointlights_hesepe", "Ausstattung",
        "PointLights in hesepe_world.js",
        {"exact": 0, "_status": "PASS" if pl_count == 0 else "FAIL"},
        pl_count, "src/hesepe_world.js new THREE.PointLight",
        "Zaehler der PointLight-Konstruktoren; Soll exakt 0. "
        "Gefunden: %d." % pl_count,
        status=("PASS" if pl_count == 0 else "FAIL")))
    return checks, scanned


def _web_via_node():
    # Dynamisch: node tools/audit_web_proportions.mjs --root
    # <Repo-Wurzel> --json. Fester Listen-Befehl ohne Shell
    # (shell=False), 8 s Zeitgrenze. Rueckgabe (checks, scanned,
    # quelle) oder None bei jedem Fehler (Fehlt Skript/Node, kein
    # JSON, falsche Form) - dann greift der Web-Fallback oben.
    try:
        if not WEB_PROPORTIONS_AUDIT_FILE.is_file():
            return None
        node = shutil.which("node")
        if not node:
            return None
        proc = subprocess.run(
            [node, str(WEB_PROPORTIONS_AUDIT_FILE), "--root",
             str(REPO_ROOT), "--json"],
            capture_output=True, text=True, encoding="utf-8",
            errors="replace", timeout=WEB_PROPORTIONS_TIMEOUT_S,
            shell=False, cwd=str(REPO_ROOT))
        ausgabe = (proc.stdout or "").strip()
        if not ausgabe:
            return None
        try:
            bericht = json.loads(ausgabe)
        except ValueError:
            start, ende = ausgabe.find("{"), ausgabe.rfind("}")
            if start < 0 or ende <= start:
                return None
            bericht = json.loads(ausgabe[start:ende + 1])
        if (not isinstance(bericht, dict)
                or not isinstance(bericht.get("checks"), list)):
            return None
        scanned = []
        for n in bericht.get("files_scanned", []) or []:
            s = str(n).replace("\\", "/")
            teile = [t for t in s.split("/") if t not in ("", ".")]
            if (not teile or ".." in teile or ":" in teile[0]
                    or Path(s).is_absolute()):
                continue
            scanned.append("/".join(teile))
        return (bericht.get("checks") or [], scanned,
                "audit_web_proportions.mjs (node, --json)")
    except Exception:
        return None


def _web_proportions():
    # Studio v14: Web-3D-Seite der Dual-Ampel, einheitlich
    # normalisiert (Status, Ampel, Zaehler pass/warn/fail plus
    # pass_count/warn_count/fail_count und checks[]).
    dynamisch = _web_via_node()
    if dynamisch is not None:
        checks, scanned, quelle = dynamisch
    else:
        checks, scanned = _web_fallback_checks()
        quelle = ("eingebauter Web-Fallback "
                  "(src/main.js + src/hesepe_world.js)")
    basis = _prop_normalize(checks, quelle, scanned)
    # Web-Dateien relativ behalten (src/main.js statt nur Basisname);
    # die Liste ist oben bereits auf relative Pfade bereinigt.
    basis["files_scanned"] = list(scanned)
    summe = basis["summary"]
    basis.update({
        "ok": True, "source": quelle,
        "pass_count": summe["pass"], "warn_count": summe["warn"],
        "fail_count": summe["fail"],
        "status": basis["gesamtstatus"],
        "player_h_m": PROP_PLAYER_H_M,
        "hinweis": ("Web-3D-Proportionen in 18 Pruefungen: LAB-Halle, "
                    "Portal-Raeume, Dorf/Kirche und Ausstattung gegen "
                    "den 1,75-m-Spieler. Je Pruefung Ist in m, Soll "
                    "und PASS/WARN/FAIL mit Ampel. Nur lesend, keine "
                    "Pfade, keine Geheimnisse."),
    })
    return basis


def proportions_info():
    # Studio v15: 1:1-Proportions-Telemetrie frisch von der Platte,
    # Dual-Plattform. Die PS2-Seite oben (Top-Level-Felder checks,
    # summary, gesamtstatus, quelle, files_scanned) bleibt zu 100 %
    # abwaertskompatibel zu v13: dynamische Quelle zuerst, sonst
    # eingebauter Fallback; der Spieler-Referenzcheck (1,75 m) steht
    # immer an erster Stelle. Neu daneben web_proportions (Web 3D,
    # 18 Pruefungen), dual_verdict (PASS nur wenn beide PASS; die
    # Zaehler ps2/web sind die reinen Auditor-Werte 17 bzw. 18
    # Pruefungen ohne den Referenzcheck, ps2_mit_referenz bewahrt
    # den v14-Zaehler 18) und scale_landmarks fuer den 1:1-
    # Hoehenvergleich.
    dynamisch = _prop_via_audit_datei()
    if dynamisch is not None:
        checks, scanned, quelle = dynamisch
    else:
        checks, scanned = _prop_fallback_checks()
        quelle = "eingebauter Fallback (main_ps2.cpp + Prop-Header)"
    basis = _prop_normalize([_prop_spieler_check()] + list(checks),
                            quelle, scanned)
    web = _web_proportions()
    ps2_status = basis["gesamtstatus"]
    web_status = web["gesamtstatus"]
    # Studio v15: reine Auditor-Zaehler ohne den prepended
    # Spieler-Referenzcheck (PS2-Auditor: 17 Pruefungen, Web: 18).
    # basis["summary"] (Top-Level, v13-kompatibel) zaehlt den
    # Referenzcheck mit und bleibt unveraendert stehen.
    ps2_audit_checks = [c for c in basis["checks"]
                        if c.get("id") != "player_height"]
    ps2_audit_summary = {
        "pass": sum(1 for c in ps2_audit_checks
                    if c.get("status") == "PASS"),
        "warn": sum(1 for c in ps2_audit_checks
                    if c.get("status") == "WARN"),
        "fail": sum(1 for c in ps2_audit_checks
                    if c.get("status") == "FAIL"),
        "gesamt": len(ps2_audit_checks)}
    web_summary = dict(web["summary"])
    if ps2_status == "PASS" and web_status == "PASS":
        dual_status = "PASS"
    elif ps2_status == "FAIL" or web_status == "FAIL":
        dual_status = "FAIL"
    else:
        dual_status = "WARN"
    basis.update({
        "ok": True, "studio": "v19", "zeit_utc": _iso(time.time()),
        "player_h_m": PROP_PLAYER_H_M, "bulli_h_m": PROP_BULLI_H_M,
        "scale_landmarks": [dict(e) for e in PROP_SCALE_LANDMARKS],
        "ps2_audit": {
            "status": ps2_status, "gesamtstatus": ps2_status,
            "summary": dict(ps2_audit_summary),
            "pass_count": ps2_audit_summary["pass"],
            "warn_count": ps2_audit_summary["warn"],
            "fail_count": ps2_audit_summary["fail"],
            "gesamt": ps2_audit_summary["gesamt"],
            "quelle": quelle,
            "status_text": ("%s (%d/%d)" % (ps2_status,
                ps2_audit_summary["pass"],
                ps2_audit_summary["gesamt"]))},
        "web_proportions": web,
        "dual_verdict": {
            "status": dual_status, "gesamtstatus": dual_status,
            "gesamt_status": dual_status,
            "ampel": _prop_ampel(dual_status),
            "ps2_status": ps2_status, "web_status": web_status,
            "ps2_status_text": ("%s (%d/%d)" % (ps2_status,
                ps2_audit_summary["pass"],
                ps2_audit_summary["gesamt"])),
            "web_status_text": ("%s (%d/%d)" % (web_status,
                web_summary.get("pass", 0),
                web_summary.get("gesamt", 0))),
            "ps2": dict(ps2_audit_summary),
            "ps2_mit_referenz": dict(basis["summary"]),
            "web": web_summary},
        "dual_status": dual_status,
        "dual_ampel": _prop_ampel(dual_status),
        "hinweis": ("Dual-Ampel (Studio v15): PS2- und Web-3D-"
                    "1:1-Architektur-Metriken gegen den 1,75-m-"
                    "Spieler. PS2 bleibt das v13-Feld (LAB-Decke, "
                    "niedrigste Hallen-Trennwand, Hallen- und "
                    "Laden-Tueren, Laden-wallH, Wohnhaus/Bank, "
                    "Kirchturm, Baeume, Laternen, Bushaltestellen und "
                    "Ortsschilder); web_proportions bringt dieselbe "
                    "Ansicht fuer Web 3D mit pass_count, warn_count, "
                    "fail_count, status und checks[]. Je Pruefung "
                    "Ist in m, Soll und PASS/WARN/FAIL mit Ampel "
                    "gruen/gelb/rot; dual_verdict ist PASS nur, wenn "
                    "beide Plattformen PASS sind (reine "
                    "Auditor-Zaehler: PS2 17 Pruefungen, Web 18 "
                    "Pruefungen; ps2_mit_referenz zaehlt den "
                    "Spieler-Referenzcheck mit). scale_landmarks "
                    "liefert die festen 1:1-Hoehenmarken fuer den "
                    "visuellen Hoehenvergleich. Nur lesend, keine "
                    "Pfade, keine Geheimnisse."),
    })
    return basis


def _file_text(path, limit=None):
    with path.open(encoding="utf-8", errors="replace") as fh:
        return fh.read(limit) if limit else fh.read()


def engine_telemetrie():
    """Live aus den Engine-Dateien gelesen (Makefile, Header, scripts.lua):
    Render-Turbo, vorberechneter Audio-Cache, HUD-Schrift, 3D-Modelle,
    deutsche Telefon-Stimme und das eingestellte Spieltempo. Fehlt eine
    Quelle, steht dort vorhanden=false mit Hinweis statt erfundener
    Werte. Alles nur lesend, bei jedem Abruf frisch."""
    out = {"zeit_utc": _iso(time.time())}
    # 50-FPS-Render-Turbo: Flags direkt aus dem Makefile lesen.
    try:
        text = _file_text(MAKEFILE_FILE)
        flags = [f for f in ("-O3", "-fsingle-precision-constant")
                 if f in text]
        out["render_turbo"] = {
            "vorhanden": len(flags) == 2, "flags": flags,
            "fps_ziel": 50,
            "detail": ("Makefile-CXXFLAGS gelesen: " + ", ".join(flags)
                       + " (Render-Turbo, 50 FPS-Ziel)")
            if len(flags) == 2 else "Turbo-Flags im Makefile nicht gefunden.",
            "quelle": _quellen_info(MAKEFILE_FILE),
        }
    except Exception as e:
        out["render_turbo"] = {"vorhanden": False, "flags": [],
                               "fps_ziel": 50, "detail": f"nicht lesbar: {e}",
                               "quelle": _quellen_info(MAKEFILE_FILE)}
    # Vorberechneter Audio-Cache: 1024-LUT im Header, Cache in main_ps2.cpp.
    try:
        text = _file_text(AUDIO_V2_FILE)
        lut_treffer = re.search(r"g_sfxV2SinLut\[(\d+)\]", text)
        lut = int(lut_treffer.group(1)) if lut_treffer else None
        sfx_anzahl = len(re.findall(r"#define\s+SFX_\w+\s+\d+", text))
        main_text = _file_text(MAIN_FILE)
        bg_treffer = re.search(r"bgMusicCache\[(\d+)\]\[(\d+)\]", main_text)
        sfx_treffer = re.search(r"\bsfxCache\[(\d+)\]\[(\d+)\]", main_text)
        cache_ok = bool(bg_treffer and sfx_treffer
                        and "buildAudioCache" in main_text)
        detail = "Cache im Hauptprogramm nicht gefunden."
        if cache_ok:
            detail = (f"Vorberechneter RAM-Cache: {sfx_treffer.group(1)} "
                      f"SFX-Klaenge und {bg_treffer.group(1)} "
                      f"Hintergrund-Schritte zu je {bg_treffer.group(2)} "
                      "Samples, einmalig vor dem Spiel aufgebaut.")
        out["audio_cache"] = {
            "vorhanden": lut == 1024 and cache_ok, "lut_eintraege": lut,
            "sfx_anzahl": sfx_anzahl, "detail": detail,
            "quelle": _quellen_info(AUDIO_V2_FILE),
        }
    except Exception as e:
        out["audio_cache"] = {"vorhanden": False, "lut_eintraege": None,
                              "sfx_anzahl": None,
                              "detail": f"nicht lesbar: {e}",
                              "quelle": _quellen_info(AUDIO_V2_FILE)}
    # HUD-Schrift: Schrift-Atlas aus font_embedded.h.
    try:
        text = _file_text(FONT_FILE, 65536)
        atlas = re.search(r"Atlas\s+(\d+)x(\d+)", text)
        vorhanden = "kFontPal" in text and atlas is not None
        out["schrift"] = {
            "vorhanden": vorhanden,
            "atlas": (f"{atlas.group(1)}x{atlas.group(2)}" if atlas else None),
            "detail": ("Anti-aliased Glass-HUD-Schrift, Atlas "
                       + (f"{atlas.group(1)}x{atlas.group(2)}" if atlas else "?")
                       + ", proportional mit echtem Alpha.")
            if vorhanden else "Schrift-Atlas nicht erkannt.",
            "quelle": _quellen_info(FONT_FILE),
        }
    except Exception as e:
        out["schrift"] = {"vorhanden": False, "atlas": None,
                          "detail": f"nicht lesbar: {e}",
                          "quelle": _quellen_info(FONT_FILE)}
    # Echte 3D-Modelle: Anzahl und Dreiecke aus meshes_embedded.h.
    try:
        modelle = _parse_meshes_catalog()
        out["modelle_3d"] = {
            "vorhanden": bool(modelle), "anzahl": len(modelle),
            "dreiecke_gesamt": sum(m["dreiecke"] for m in modelle),
            "ecken_gesamt": sum(m["ecken"] for m in modelle),
            "detail": (f"{len(modelle)} eingebettete 3D-Modelle mit "
                       f"{sum(m['dreiecke'] for m in modelle)} Dreiecken "
                       "gesamt (live aus den Modelldaten gezaehlt)."),
            "quelle": _quellen_info(MESHES_FILE),
        }
    except Exception as e:
        out["modelle_3d"] = {"vorhanden": False, "anzahl": 0,
                             "dreiecke_gesamt": 0, "ecken_gesamt": 0,
                             "detail": f"nicht lesbar: {e}",
                             "quelle": _quellen_info(MESHES_FILE)}
    # Deutsche Telefon-Stimme: Samples und Stimme aus telefon_pcm.h.
    try:
        text = _file_text(TELEFON_FILE, 8192)
        samples_treffer = re.search(r"kTelefonSamples\s*=\s*(\d+)", text)
        pcm_treffer = re.search(r"kTelefonPcm\[(\d+)\]", text)
        stimme_treffer = re.search(r"Stimme:\s*([^\r\n]+)", text)
        samples = int(samples_treffer.group(1)) if samples_treffer else None
        vorhanden = samples is not None and "de-DE" in text
        out["stimme_de"] = {
            "vorhanden": vorhanden, "samples": samples,
            "pcm_bytes": int(pcm_treffer.group(1)) if pcm_treffer else None,
            "dauer_sek": round(samples / 22050.0, 2) if samples else None,
            "stimme": stimme_treffer.group(1).strip() if stimme_treffer else None,
            "detail": ("Deutsche Telefon-Stimme (de-DE), PCM "
                       f"22050 Hz, {samples} Samples"
                       f" = {round(samples / 22050.0, 2)} Sekunden.")
            if vorhanden else "Deutsche Stimme nicht erkannt.",
            "quelle": _quellen_info(TELEFON_FILE),
        }
    except Exception as e:
        out["stimme_de"] = {"vorhanden": False, "samples": None,
                            "pcm_bytes": None, "dauer_sek": None,
                            "stimme": None, "detail": f"nicht lesbar: {e}",
                            "quelle": _quellen_info(TELEFON_FILE)}
    # Eingestelltes Spieltempo: live aus scripts.lua (CFG).
    try:
        cfg, _missionen, _fehler = parse_lua(
            LUA_FILE.read_text(encoding="utf-8"))
        tempo = {k: cfg.get(k) for k in
                 ("tag_dauer_sek", "steuer_woche_sek", "ziel_dauer_sek",
                  "woche_sekunden")}
        out["spieltempo"] = {
            "vorhanden": all(v is not None for v in tempo.values()),
            **tempo,
            "detail": ("Ruhiges Tempo aus scripts.lua: voller Tag "
                       f"{tempo.get('tag_dauer_sek')} s, Steuerwoche "
                       f"{tempo.get('steuer_woche_sek')} s, Ziel bleibt "
                       f"mindestens {tempo.get('ziel_dauer_sek')} s."),
        }
    except Exception as e:
        out["spieltempo"] = {"vorhanden": False, "tag_dauer_sek": None,
                             "steuer_woche_sek": None, "ziel_dauer_sek": None,
                             "woche_sekunden": None,
                             "detail": f"nicht lesbar: {e}"}
    # 8-Kanal-Mixer: Kopfzeile im Hauptprogramm ehrlich nachlesen.
    try:
        main_text = _file_text(MAIN_FILE)
        mixer_ok = "8-Kanal" in main_text and "Software-Mixer" in main_text
        out["mixer_8kanal"] = {
            "vorhanden": mixer_ok,
            "kanaele": 8 if mixer_ok else None,
            "detail": ("8-Kanal Echtzeit-Software-Mixer: Hintergrundmusik "
                       "(und Bulli-Motor) + deutsche Sprache mit "
                       "Auto-Ducking + bis zu 6 gleichzeitige SFX-Kanaele "
                       "in Ganzzahl-Arithmetik, live aus dem "
                       "Hauptprogramm erkannt.")
            if mixer_ok else "Mixer-Kopfzeile im Hauptprogramm nicht gefunden.",
            "quelle": _quellen_info(MAIN_FILE),
        }
    except Exception as e:
        out["mixer_8kanal"] = {"vorhanden": False, "kanaele": None,
                               "detail": f"nicht lesbar: {e}",
                               "quelle": _quellen_info(MAIN_FILE)}
    # COP0-Budget: cpu_ticks-Taktung und Tick-Profiler aus dem
    # Hauptprogramm; 50 FPS-Ziel ergibt 20 ms Frame-Budget.
    try:
        main_text = _file_text(MAIN_FILE)
        tick_m = re.search(r"(\d+)\s*Ticks/ms", main_text)
        ticks_ms = int(tick_m.group(1)) if tick_m else None
        cop0_ok = ("cpu_ticks()" in main_text and ticks_ms is not None
                   and "COP0" in main_text)
        out["cop0_budget"] = {
            "vorhanden": cop0_ok,
            "ticks_pro_ms": ticks_ms,
            "fps_ziel": 50,
            "budget_ms": 20,
            "detail": (f"COP0-Count-Taktung (cpu_ticks, {ticks_ms} "
                       "Ticks/ms = halbe EE-Taktfrequenz) mit "
                       "Tick-Profiler je Phase. Das 50-FPS-Ziel gibt "
                       "20 ms Frame-Budget vor (Hyper-Turbo-Flags siehe "
                       "Render-Turbo-Karte).")
            if cop0_ok else "COP0-Taktung im Hauptprogramm nicht erkannt.",
            "quelle": _quellen_info(MAIN_FILE),
        }
    except Exception as e:
        out["cop0_budget"] = {"vorhanden": False, "ticks_pro_ms": None,
                              "fps_ziel": 50, "budget_ms": 20,
                              "detail": f"nicht lesbar: {e}",
                              "quelle": _quellen_info(MAIN_FILE)}
    # Welt-Zahlen: Hallenzonen, Hesepe-Gebaeude/-Strassen und Modelle
    # live aus scene.json, village.json und den Modelldaten zaehlen.
    try:
        szene = json.loads(SCENE_FILE.read_text(encoding="utf-8"))
        dorf = json.loads(VILLAGE_FILE.read_text(encoding="utf-8"))
        zonen = szene.get("elements") or []
        gebaeude = dorf.get("gebaeude") or []
        strassen = dorf.get("strassen") or []
        modelle = _parse_meshes_catalog()
        out["welt_zahlen"] = {
            "vorhanden": bool(zonen or gebaeude),
            "hallenzonen": len(zonen),
            "dorf_gebaeude": len(gebaeude),
            "dorf_strassen": len(strassen),
            "modelle_3d": len(modelle),
            "detail": (f"{len(zonen)} Hallenzonen aus scene.json, "
                       f"{len(gebaeude)} Hesepe-Gebaeude und "
                       f"{len(strassen)} Strassenabschnitte aus "
                       "village.json, dazu "
                       f"{len(modelle)} eingebettete 3D-Modelle – "
                       "live gezaehlt, nichts geschaetzt."),
            "quelle": _quellen_info(VILLAGE_FILE),
        }
    except Exception as e:
        out["welt_zahlen"] = {"vorhanden": False, "hallenzonen": 0,
                              "dorf_gebaeude": 0, "dorf_strassen": 0,
                              "modelle_3d": 0,
                              "detail": f"nicht lesbar: {e}",
                              "quelle": _quellen_info(VILLAGE_FILE)}
    out["hinweis"] = ("Live gelesen: Turbo-Flags aus dem Makefile, "
                     "1024er-Sinus-Tabelle und RAM-Cache aus Audio-Header "
                     "und Hauptprogramm, Schrift-Atlas, 3D-Modelldaten, "
                     "de-DE-Stimme, Tempo-Werte aus scripts.lua, "
                     "8-Kanal-Mixer und COP0-Taktung aus dem "
                     "Hauptprogramm sowie Welt-Zahlen aus scene.json "
                     "und village.json. Nichts davon wird geschaetzt.")
    return out


def dashboard():
    """Frischer Ist-Stand aus Auftragsstand, Szene, Dorf, Audio und
    Artefakten. Jeder Teil ist einzeln abgesichert: Fehlt eine Quelle,
    steht dort ein ehrlicher Fehler-Hinweis statt erfundener Werte."""
    erg = {"zeit_utc": _iso(time.time()), "studio_version": "v6"}
    # Aufgaben + Gesamtfortschritt
    try:
        text = AUFTRAGSSTAND_FILE.read_text(encoding="utf-8")
        erg["auftragsstand"] = _parse_auftragsstand(text)
    except Exception as e:
        erg["auftragsstand"] = {"fehler": f"nicht lesbar: {e}", "aufgaben": [],
                                "gesamt": 0, "erledigt": 0, "prozent": 0.0,
                                "status_zaehlung": {}, "abschnitt_zaehlung": {},
                                "basis": "", "protokoll_neueste": [],
                                "verify_pass_zeilen": [], "stand": None}
    # Szene / Texturen (roh)
    try:
        flaechen, uebersicht = _raw_scene()
        erg["texturen"] = {"flaechen": flaechen, "muster": uebersicht,
                           "anzahl_flaechen": len(flaechen)}
        erg["szene_roh_anzahl"] = len(flaechen)
        erg["szene_hinweis"] = (
            f"{len(flaechen)} Elemente roh aus scene.json gelesen. "
            "Die Werkzeug-Validierung (/api/scene) akzeptiert die alte "
            f"Fassung mit {len(DEFAULTS)} Elementen (ohne Synagoge) und die "
            f"aktuelle mit {len(DEFAULTS11)} Elementen (mit Synagoge); "
            "bei Abweichung liefert /api/scene Auslieferungswerte. "
            "Dieses Dashboard zeigt bewusst die Rohdaten der Szene.")
    except Exception as e:
        erg["texturen"] = {"fehler": f"nicht lesbar: {e}", "flaechen": [],
                           "muster": [], "anzahl_flaechen": 0}
        erg["szene_roh_anzahl"] = 0
        erg["szene_hinweis"] = ""
    # Dorfzone + Figuren (village.json)
    try:
        v = json.loads(VILLAGE_FILE.read_text(encoding="utf-8"))
        geb = v.get("gebaeude", [])
        strassen = v.get("strassen", [])
        figuren = []
        for g in geb:
            if g.get("ansprechperson"):
                figuren.append({"name": g["ansprechperson"],
                                "ort": g.get("name", ""),
                                "gebaeude_id": g.get("id")})
        erg["dorfzone"] = {
            "strassen": [{"name": s.get("name"), "id": s.get("id"),
                          "breite_m": s.get("w"), "laenge_m": s.get("d")}
                         for s in strassen],
            "gebaeude": [{"id": g.get("id"), "name": g.get("name"),
                          "typ": g.get("typ"), "x": g.get("x"),
                          "y": g.get("y"), "breite_m": g.get("w"),
                          "tiefe_m": g.get("d"),
                          "ansprechperson": g.get("ansprechperson") or "",
                          "art": ("mit Ansprechperson und Kaufpunkt in "
                                  "village.json" if g.get("ansprechperson")
                                  else "Wohnhaus ohne Ansprechperson in "
                                       "village.json (Kulisse)")}
                         for g in geb],
            "anzahl_gebaeude": len(geb), "anzahl_strassen": len(strassen),
            "stand": _iso(VILLAGE_FILE.stat().st_mtime),
        }
        erg["figuren"] = figuren
    except Exception as e:
        erg["dorfzone"] = {"fehler": f"nicht lesbar: {e}", "strassen": [],
                           "gebaeude": [], "anzahl_gebaeude": 0,
                           "anzahl_strassen": 0, "stand": None}
        erg["figuren"] = []
    # Audio (audio_src)
    wav = _dir_listing(AUDIO_WAV_DIR)
    out = _dir_listing(AUDIO_OUT_DIR)
    wav_namen = {w["name"]: w for w in wav}
    manifest = []
    for r in _audio_manifest():
        w = wav_namen.get(r["datei"])
        manifest.append({**r, "vorhanden_wav": w is not None,
                         "bytes_wav": w["bytes"] if w else None,
                         "stand_wav": w["stand"] if w else None})
    erg["audio"] = {"manifest": manifest, "wav": wav, "umgewandelt": out,
                    "anzahl_wav": len(wav), "anzahl_umgewandelt": len(out)}
    # Artefakte + Zahlen
    artefakte = [_artifact_info(n, p) for n, p in ARTIFACTS]
    by_datei = {a["datei"]: a for a in artefakte}
    elf = by_datei.get("poc_ps2.elf", {})
    hinweise = []
    iso = by_datei.get("poc_ps2.iso", {})
    chd = by_datei.get("poc_ps2.chd", {})
    if elf.get("mtime") and iso.get("mtime"):
        hinweise.append("ISO-Zeitstand ist neuer oder gleich der ELF."
                        if iso["mtime"] >= elf["mtime"]
                        else "ISO ist aelter als die ELF (Neuabbau noetig).")
    if elf.get("mtime") and chd.get("mtime") and chd["mtime"] < elf["mtime"]:
        hinweise.append("CHD ist aelter als die aktuelle ELF.")
    if not shutil.which("chdman"):
        hinweise.append("chdman auf dieser Maschine nicht vorhanden (CHD-Neubau blockiert).")
    # Rueckwaertskompatible Zusatzfelder: je Artefakt, ob es aelter ist
    # als die aktuelle ELF (ISO/CHD muessen sonst neu gebaut werden).
    elf_mtime = elf.get("mtime")
    for a in artefakte:
        if a["datei"] == "poc_ps2.elf" or elf_mtime is None \
                or a.get("mtime") is None:
            a["aelter_als_elf"] = None
        else:
            a["aelter_als_elf"] = bool(a["mtime"] < elf_mtime)
    for a in artefakte:
        a.pop("mtime", None)
    path, quelle, alter = frame_info()
    erg["projektzahlen"] = {
        "artefakte": artefakte, "hinweise": hinweise,
        "elf_stand": elf.get("stand"),
        "iso_aelter_als_elf": iso.get("stand") is not None
        and elf.get("stand") is not None
        and any(a["datei"] == "poc_ps2.iso" and a["aelter_als_elf"]
                for a in artefakte),
        "chd_aelter_als_elf": chd.get("stand") is not None
        and elf.get("stand") is not None
        and any(a["datei"] == "poc_ps2.chd" and a["aelter_als_elf"]
                for a in artefakte),
        "chdman_vorhanden": shutil.which("chdman") is not None,
        "pcsx2_vorhanden": os.path.exists("/tmp/squashfs-root/usr/bin/pcsx2-qt"),
        "renderer": renderer_info(),
        "stream_modus": stream_mode(),
        "emulator_bild": {"quelle": quelle, "alter_sekunden": alter,
                          "stand": _iso(path.stat().st_mtime) if path else None,
                          "bytes": path.stat().st_size if path else None},
    }
    # Engine-Telemetrie (live aus Makefile, Headern, Hauptprogramm, Lua).
    try:
        erg["engine_telemetrie"] = engine_telemetrie()
    except Exception as e:
        erg["engine_telemetrie"] = {
            "fehler": f"nicht lesbar: {e}", "zeit_utc": _iso(time.time()),
            "render_turbo": {"vorhanden": False},
            "audio_cache": {"vorhanden": False},
            "schrift": {"vorhanden": False},
            "modelle_3d": {"vorhanden": False, "anzahl": 0,
                           "dreiecke_gesamt": 0},
            "stimme_de": {"vorhanden": False, "samples": None},
            "spieltempo": {"vorhanden": False, "tag_dauer_sek": None,
                           "steuer_woche_sek": None, "ziel_dauer_sek": None},
            "hinweis": ""}
    erg["system"] = system_info()
    return erg


def status():
    path, quelle, alter = frame_info()
    elf = None
    if ELF_FILE.is_file():
        st = ELF_FILE.stat()
        elf = {"name": "poc_ps2.elf", "bytes": st.st_size, "stand": _iso(st.st_mtime)}
    szene = None
    if SCENE_FILE.is_file():
        szene = {"stand": _iso(SCENE_FILE.stat().st_mtime),
                 "elemente": len(load()["elements"])}
    modus = stream_mode()
    # Studio v19: kompakte 60-Pfeiler-Paritaetsuebersicht in der
    # Status-API (gleiche Live-Daten wie /api/pillars, nur Zaehler
    # und Kurzliste ohne Modul-Details; keine Pfade, keine
    # Geheimnisse) plus kompakter Budget-Stand aus
    # /api/perf-budget (gleiche Matrix, keine zweite Lesung).
    # Schlaegt die Live-Erfassung fehl, bleibt die
    # feste Pfeileranzahl aus der Matrix stehen.
    try:
        _mods = ps2_modules_info()
        _liste = _mods.get("pfeiler") or []
        pfeiler_stand = {
            "anzahl": len(_liste),
            "ps2_aktiv": sum(1 for p in _liste
                             if p.get("status") == "aktiv"),
            "ps2_vorhanden": sum(1 for p in _liste
                                 if p.get("status") == "vorhanden"),
            "ps2_bereit": sum(1 for p in _liste
                              if p.get("status") == "bereit"),
            "web_vorhanden": _mods.get("web_vorhanden_anzahl", 0),
            "web_geplant": _mods.get("web_geplant_anzahl", 0),
            "pfeiler": [{"nr": p.get("nr"), "name": p.get("name"),
                         "status": p.get("status"),
                         "web_status": p.get("web_status"),
                         "anzahl": p.get("anzahl", 0)}
                        for p in _liste]}
        perf_stand = perf_budget_info(_mods)
    except Exception:
        pfeiler_stand = {"anzahl": len(PS2_PFEILER)}
        perf_stand = None
    return {
        "studio": "v19",
        "grafik_pfeiler": pfeiler_stand,
        "perf_budget": perf_stand,
        "elf": elf,
        "szene": szene,
        "stream_modus": modus,
        "live_hls_url": "/api/live/index.m3u8" if modus == "hls" else None,
        "emulator_bild": {"quelle": quelle, "alter_sekunden": alter,
                          "stand": _iso(path.stat().st_mtime) if path else None,
                          "bytes": path.stat().st_size if path else None},
        "pcsx2_vorhanden": os.path.exists("/tmp/squashfs-root/usr/bin/pcsx2-qt"),
        "renderer": renderer_info(),
        "zeit_utc": _iso(time.time()),
    }


class Handler(BaseHTTPRequestHandler):
    def log_message(self, *a):
        pass

    def send_body(self, code, body, ctype="application/json"):
        data = body if isinstance(body, bytes) else body.encode("utf-8")
        self.send_response(code)
        self.send_header("Content-Type", ctype)
        self.send_header("Content-Length", str(len(data)))
        self.send_header("Cache-Control", "no-store")
        self.end_headers()
        self.wfile.write(data)

    def send_head_only(self, code, body, ctype="application/json",
                       extra=()):
        """Nur Kopfzeilen senden (HEAD): Content-Length wie bei GET,
        aber kein Koerper. So antworten Download-Manager, Browser und
        Pruefungen mit 200 statt 501."""
        data = body if isinstance(body, bytes) else body.encode("utf-8")
        self.send_response(code)
        self.send_header("Content-Type", ctype)
        self.send_header("Content-Length", str(len(data)))
        self.send_header("Cache-Control", "no-store")
        for name, wert in extra:
            self.send_header(name, wert)
        self.end_headers()

    def send_download(self, kind, head_only=False):
        """Artefakt aus der Whitelist als Anhang streamen (in Haeppen,
        die Datei wird nie komplett in den Speicher geladen). Mit
        head_only nur die Kopfzeilen (HEAD), ohne den Dateiinhalt."""
        entry = DOWNLOADS.get(kind)
        if entry is None:
            body = json.dumps({"ok": False, "error": "nicht gefunden"})
            if head_only:
                self.send_head_only(404, body)
            else:
                self.send_body(404, body)
            return
        path, dl_name = entry
        if not path.is_file():
            body = json.dumps(
                {"ok": False, "error": f"{path.name} nicht vorhanden"})
            if head_only:
                self.send_head_only(404, body)
            else:
                self.send_body(404, body)
            return
        size = path.stat().st_size
        digest = _sha256(path)
        self.send_response(200)
        self.send_header("Content-Type", "application/octet-stream")
        self.send_header("Content-Disposition",
                         f'attachment; filename="{dl_name}"')
        self.send_header("Content-Length", str(size))
        self.send_header("Cache-Control", "no-store")
        if digest:
            self.send_header("X-Artifact-SHA256", digest)
            self.send_header("X-Content-SHA256", digest)
        self.end_headers()
        if head_only:
            return
        with open(path, "rb") as fh:
            while True:
                chunk = fh.read(262144)
                if not chunk:
                    break
                self.wfile.write(chunk)
        self.wfile.flush()

    def read_json_body(self, limit=1048576):
        n = int(self.headers.get("Content-Length", "0") or 0)
        if n < 0 or n > limit:
            raise ValueError("Anfrage zu gross.")
        raw = self.rfile.read(n) if n else b""
        return json.loads(raw.decode("utf-8"))

    def do_GET(self):
        route = self.path.split("?")[0]
        if route == "/api/scene":
            self.send_body(200, json.dumps(load(), indent=2))
            return
        if route == "/api/status":
            self.send_body(200, json.dumps(status(), indent=2))
            return
        if route == "/api/dashboard":
            self.send_body(200, json.dumps(dashboard(), indent=2))
            return
        if route == "/api/system":
            self.send_body(200, json.dumps(system_info(), indent=2))
            return
        if route == "/api/screenshots":
            self.send_body(200, json.dumps(screenshots_info(), indent=2))
            return
        if route == "/api/shot":
            name = (parse_qs(urlsplit(self.path).query)
                    .get("name") or [""])[0]
            # Strikt: nur eine .png-Datei direkt in poc-ps2/, kein Pfad.
            if (not name or name != Path(name).name or "/" in name
                    or "\\" in name or ".." in name
                    or name.startswith(".")
                    or Path(name).suffix != ".png"):
                self.send_body(404, json.dumps(
                    {"ok": False, "error": "nicht gefunden"}))
                return
            candidate = (POC / name).resolve()
            if candidate.parent != POC.resolve() or not candidate.is_file():
                self.send_body(404, json.dumps(
                    {"ok": False, "error": "nicht gefunden"}))
                return
            self.send_body(200, candidate.read_bytes(), "image/png")
            return
        if route.startswith("/api/live/"):
            name = route[len("/api/live/"):]
            if not name or "/" in name or "\\" in name or ".." in name:
                self.send_body(404, json.dumps({"ok": False,
                                                "error": "nicht gefunden"}))
                return
            query = self.path.split("?", 1)[1] if "?" in self.path else ""
            try:
                code, ctype, data = live_fetch(name, query)
            except Exception:
                self.send_body(502, json.dumps(
                    {"ok": False, "error": "Live-Strom nicht erreichbar"}))
                return
            self.send_body(code, data, ctype)
            return
        if route == "/api/emulator.png":
            path, _quelle, _alter = frame_info()
            if path is None:
                self.send_body(404, json.dumps({"ok": False,
                                                "error": "kein Emulator-Bild vorhanden"}))
                return
            self.send_body(200, path.read_bytes(), "image/png")
            return
        if route == "/api/village":
            try:
                self.send_body(200, json.dumps(load_village(), indent=2,
                                               ensure_ascii=False))
            except Exception as e:
                self.send_body(500, json.dumps({"ok": False, "error": str(e)}))
            return
        if route == "/api/hesepe-map":
            # Nur lesend: fester Dateiname in poc-ps2/ (siehe
            # hesepe_map_info); ohne 1:1-Datei Dorf-Fallback (source).
            try:
                self.send_body(200, json.dumps(hesepe_map_info(), indent=2,
                                               ensure_ascii=False))
            except Exception as e:
                self.send_body(500, json.dumps({"ok": False, "error": str(e)}))
            return
        if route == "/api/release-health":
            # Nur lesend: feste Dateinamen in poc-ps2/ plus die letzten
            # Arbeitsprotokoll-Eintraege (siehe release_health_info).
            try:
                self.send_body(200, json.dumps(release_health_info(),
                                               indent=2,
                                               ensure_ascii=False))
            except Exception as e:
                self.send_body(500, json.dumps({"ok": False, "error": str(e)}))
            return
        if route == "/api/qa-proofs":
            # Studio v12 Dual-QA, nur lesend: whitelisted QA-PNGs +
            # bereinigte qa_report.json/qa_night_report.json-Kennzahlen
            # (siehe qa_proofs_info). Optional ?modus=standard|nacht.
            modus = (parse_qs(urlsplit(self.path).query)
                     .get("modus") or [None])[0]
            if modus not in (None, "", "standard", "tag", "nacht"):
                self.send_body(400, json.dumps(
                    {"ok": False, "error": "ungueltiger Modus"}))
                return
            try:
                self.send_body(200, json.dumps(qa_proofs_info(modus),
                                               indent=2, ensure_ascii=False))
            except Exception as e:
                self.send_body(500, json.dumps({"ok": False, "error": str(e)}))
            return
        if route == "/api/qa-proof-img":
            qs = parse_qs(urlsplit(self.path).query)
            dir_schluessel = (qs.get("dir") or [""])[0]
            name = (qs.get("name") or [""])[0]
            modus = (qs.get("modus") or [None])[0]
            # Strikt: dir nur preview|run, Name nur Whitelist-Form mit
            # realpath direkt im QA-Ordner plus Modus-Abgleich (siehe
            # qa_proof_path).
            pfad, code = qa_proof_path(dir_schluessel, name, modus)

            if pfad is None:
                self.send_body(code, json.dumps(
                    {"ok": False, "error": "nicht gefunden"}))
                return
            try:
                if pfad.stat().st_size > QA_IMG_MAX_BYTES:
                    raise ValueError("QA-Bild zu gross.")
                daten = pfad.read_bytes()
            except Exception:
                self.send_body(404, json.dumps(
                    {"ok": False, "error": "nicht gefunden"}))
                return
            if not daten.startswith(QA_PNG_MAGIC):
                self.send_body(404, json.dumps(
                    {"ok": False, "error": "nicht gefunden"}))
                return
            self.send_body(200, daten, "image/png")
            return
        if route == "/api/ps2-modules":
            # Studio v15, nur lesend: sicherer glob ueber gta_*.h und
            # hesepe_*.h direkt in poc-ps2/ plus Web-3D-Stand je
            # Pfeiler (siehe ps2_modules_info).
            try:
                self.send_body(200, json.dumps(ps2_modules_info(), indent=2,
                                               ensure_ascii=False))
            except Exception as e:
                self.send_body(500, json.dumps({"ok": False, "error": str(e)}))
            return
        if route == "/api/pillars":
            # Studio v19 Kurzname: gleiche 60-Pfeiler-Matrix wie
            # /api/ps2-modules, nur lesend (siehe ps2_modules_info).
            try:
                self.send_body(200, json.dumps(ps2_modules_info(), indent=2,
                                               ensure_ascii=False))
            except Exception as e:
                self.send_body(500, json.dumps({"ok": False, "error": str(e)}))
            return
        if route == "/api/proportions":
            # Studio v15, nur lesend: Dual-Proportions-Telemetrie
            # (PS2 v13-Feld + web_proportions + dual_verdict, siehe
            # proportions_info). Keine Nutzereingabe im Pfad.
            try:
                self.send_body(200, json.dumps(proportions_info(), indent=2,
                                               ensure_ascii=False))
            except Exception as e:
                self.send_body(500, json.dumps({"ok": False, "error": str(e)}))
            return
        if route == "/api/perf-budget":
            # Studio v19, nur lesend: PS2 50-FPS- & Box-Budget
            # (MAX_CPU_BOXES-Limit, Spatial-Turbo-Version, R17-
            # Disc-Pack-Marker, Grafik-Header-Zaehler, PAL-50-FPS-
            # Ziel, siehe perf_budget_info). Keine Nutzereingabe
            # im Pfad.
            try:
                self.send_body(200, json.dumps(perf_budget_info(), indent=2,
                                               ensure_ascii=False))
            except Exception as e:
                self.send_body(500, json.dumps({"ok": False, "error": str(e)}))
            return
        if route == "/api/textures":
            self.send_body(200, json.dumps(textures_info(), indent=2))
            return
        if route == "/api/texture":
            name = (parse_qs(urlsplit(self.path).query)
                    .get("name") or [""])[0]
            # Strikt: nur eine gelistete *.png direkt in textures-cc0/.
            if (not name or name != Path(name).name or "/" in name
                    or "\\" in name or ".." in name
                    or name.startswith(".")
                    or Path(name).suffix != ".png"
                    or name not in _texture_name_set()):
                self.send_body(404, json.dumps(
                    {"ok": False, "error": "nicht gefunden"}))
                return
            candidate = (TEX_DIR / name).resolve()
            if candidate.parent != TEX_DIR.resolve() or not candidate.is_file():
                self.send_body(404, json.dumps(
                    {"ok": False, "error": "nicht gefunden"}))
                return
            self.send_body(200, candidate.read_bytes(), "image/png")
            return
        if route == "/api/lua":
            try:
                self.send_body(200, json.dumps(lua_config_info(), indent=2,
                                               ensure_ascii=False))
            except Exception as e:
                self.send_body(500, json.dumps({"ok": False, "error": str(e)}))
            return
        if route == "/api/gallery":
            self.send_body(200, json.dumps(screenshots_info(), indent=2))
            return
        if route == "/api/lua-config":
            try:
                self.send_body(200, json.dumps(lua_config_info(), indent=2,
                                               ensure_ascii=False))
            except Exception as e:
                self.send_body(500, json.dumps({"ok": False, "error": str(e)}))
            return
        if route == "/api/assets-catalog":
            try:
                self.send_body(200, json.dumps(assets_catalog(), indent=2,
                                               ensure_ascii=False))
            except Exception as e:
                self.send_body(500, json.dumps({"ok": False, "error": str(e)}))
            return
        if route == "/api/mesh-geometry":
            name = (parse_qs(urlsplit(self.path).query)
                    .get("name") or [""])[0]
            try:
                geo = mesh_geometry(name)
            except (FileNotFoundError, KeyError, ValueError):
                geo = None
            except Exception as e:
                self.send_body(500, json.dumps({"ok": False, "error": str(e)}))
                return
            if geo is None:
                self.send_body(404, json.dumps(
                    {"ok": False, "error": "Mesh nicht gefunden: "
                     + name[:60]}))
                return
            self.send_body(200, json.dumps(geo, ensure_ascii=False))
            return
        if route == "/api/lua-blocks":
            try:
                self.send_body(200, json.dumps(lua_blocks_info(), indent=2,
                                               ensure_ascii=False))
            except Exception as e:
                self.send_body(500, json.dumps({"ok": False, "error": str(e)}))
            return
        if route == "/api/studio/build-status":
            snap = _build_snapshot()
            snap["ok"] = True
            self.send_body(200, json.dumps(snap, indent=2))
            return
        if route.startswith("/api/download/"):
            self.send_download(route[len("/api/download/"):])
            return
        rel = ("fortschritt.html" if self.path.split("?")[0] in ("/", "")
               else self.path.lstrip("/").split("?")[0])
        path = (HERE / rel).resolve()
        if HERE not in path.parents or not path.is_file():
            self.send_body(404, "nicht gefunden", "text/plain; charset=utf-8")
            return
        # Studio v14 Geheimnis-Sperre (zusaetzlich zur Ordner-Grenze
        # oben): Punktdateien/-ordner und die Tunnel-Schluesseldateien
        # werden nie statisch ausgeliefert - .tunnel_token und
        # TUNNEL_LINK.txt bleiben tabu, ebenso jeden Punkt-Teil im
        # relativen Pfad (z. B. .studio-backups/...).
        if (path.name in (".tunnel_token", "TUNNEL_LINK.txt")
                or any(teil.startswith(".")
                       for teil in path.relative_to(HERE).parts)):
            self.send_body(404, "nicht gefunden", "text/plain; charset=utf-8")
            return
        self.send_body(200, path.read_bytes(), TYPES.get(path.suffix, "application/octet-stream"))

    def do_HEAD(self):
        route = self.path.split("?")[0]
        if route == "/api/perf-budget":
            try:
                body = json.dumps(perf_budget_info(), indent=2,
                                  ensure_ascii=False).encode("utf-8")
                self.send_head_only(200, body)
            except Exception as e:
                body = json.dumps({"ok": False, "error": str(e)})
                self.send_head_only(500, body)
            return
        if route == "/api/proportions":
            try:
                body = json.dumps(proportions_info(), indent=2,
                                  ensure_ascii=False).encode("utf-8")
                self.send_head_only(200, body)
            except Exception as e:
                body = json.dumps({"ok": False, "error": str(e)})
                self.send_head_only(500, body)
            return
        if route == "/api/ps2-modules":
            try:
                body = json.dumps(ps2_modules_info(), indent=2,
                                  ensure_ascii=False).encode("utf-8")
                self.send_head_only(200, body)
            except Exception as e:
                body = json.dumps({"ok": False, "error": str(e)})
                self.send_head_only(500, body)
            return
        if route == "/api/pillars":
            try:
                body = json.dumps(ps2_modules_info(), indent=2,
                                  ensure_ascii=False).encode("utf-8")
                self.send_head_only(200, body)
            except Exception as e:
                body = json.dumps({"ok": False, "error": str(e)})
                self.send_head_only(500, body)
            return
        if route == "/api/qa-proofs":
            modus = (parse_qs(urlsplit(self.path).query)
                     .get("modus") or [None])[0]
            try:
                body = json.dumps(qa_proofs_info(modus), indent=2,
                                  ensure_ascii=False).encode("utf-8")
                self.send_head_only(200, body)
            except Exception as e:
                body = json.dumps({"ok": False, "error": str(e)})
                self.send_head_only(500, body)
            return
        if route == "/api/release-health":
            try:
                body = json.dumps(release_health_info(), indent=2,
                                  ensure_ascii=False).encode("utf-8")
                self.send_head_only(200, body)
            except Exception as e:
                body = json.dumps({"ok": False, "error": str(e)})
                self.send_head_only(500, body)
            return
        if route == "/api/hesepe-map":
            try:
                body = json.dumps(hesepe_map_info(), indent=2,
                                  ensure_ascii=False).encode("utf-8")
                self.send_head_only(200, body)
            except Exception as e:
                body = json.dumps({"ok": False, "error": str(e)})
                self.send_head_only(500, body)
            return
        if route == "/api/dashboard":
            # Wie GET /api/dashboard, aber ohne Koerper ausliefern:
            # 200 mit Content-Length fuer Gesundheits-Pruefungen.
            try:
                body = json.dumps(dashboard(), indent=2).encode("utf-8")
                self.send_head_only(200, body)
            except Exception as e:
                body = json.dumps({"ok": False, "error": str(e)})
                self.send_head_only(500, body)
            return
        if route.startswith("/api/download/"):
            self.send_download(route[len("/api/download/"):],
                               head_only=True)
            return
        self.send_head_only(404, json.dumps(
            {"ok": False, "error": "nicht gefunden"}))

    def do_POST(self):
        route = self.path.split("?")[0]
        if route == "/api/lua-blocks/simulate":
            # Nur lesend: Bloecke aus dem Koerper pruefen und einen
            # Testlauf rechnen. Es wird nichts in scripts.lua geschrieben.
            try:
                body = self.read_json_body()
                if not isinstance(body, dict):
                    raise ValueError("Simulations-Koerper muss ein Objekt sein.")
                unbekannt = set(body) - {"bloecke", "ereignis", "geld",
                                         "ruf", "tag"}
                if unbekannt:
                    raise ValueError("Unbekannte Felder: "
                                     + ", ".join(sorted(unbekannt)))
                bloecke = validate_blocks(body.get("bloecke"))
                payload = simulate_blocks(
                    bloecke,
                    body.get("ereignis"),
                    _block_int(body.get("geld", 0), "Simuliertes Geld",
                               -100000, 1000000),
                    _block_int(body.get("ruf", 0), "Simulierter Ruf",
                               0, 10000),
                    _block_int(body.get("tag", 0), "Simulierter Tag",
                               0, 100000))
            except Exception as e:
                self.send_body(400, json.dumps({"ok": False, "error": str(e)}))
                return
            self.send_body(200, json.dumps(payload, indent=2,
                                           ensure_ascii=False))
            return
        if route == "/api/studio/build":
            try:
                body = self.read_json_body()
                target = body.get("target") if isinstance(body, dict) else None
            except Exception as e:
                self.send_body(400, json.dumps({"ok": False, "error": str(e)}))
                return
            code, payload = start_build(target)
            self.send_body(code, json.dumps(payload, indent=2))
            return
        if route not in ("/api/scene", "/api/village", "/api/lua-config",
                         "/api/lua-blocks"):
            self.send_body(404, "nicht gefunden", "text/plain; charset=utf-8")
            return
        try:
            if route == "/api/scene":
                # Wie bisher: Content-Length lesen, validieren, schreiben.
                n = int(self.headers.get("Content-Length", "0"))
                scene = validate(json.loads(self.rfile.read(n).decode("utf-8")))
                save(scene)
                self.send_body(200, json.dumps({"ok": True,
                                                 "message": "scene.json + scene_tweaks.h geschrieben. Jetzt ../build.sh ausfuehren."}))
            elif route == "/api/village":
                village = validate_village(self.read_json_body())
                backup = save_village(village)
                self.send_body(200, json.dumps({
                    "ok": True,
                    "message": "village.json + village_data.h geschrieben "
                               f"(Sicherung: {', '.join(backup) or 'keine'}). "
                               "Jetzt neu bauen.",
                    "backup": backup}))
            elif route == "/api/lua-blocks":
                body = self.read_json_body()
                if not isinstance(body, dict):
                    raise ValueError("Regel-Bloecke brauchen ein Objekt.")
                unbekannt = set(body) - {"bloecke", "blocks", "dry_run"}
                if unbekannt:
                    raise ValueError("Unbekannte Felder: "
                                     + ", ".join(sorted(unbekannt)))
                bloecke = validate_blocks(
                    body.get("bloecke", body.get("blocks")))
                if body.get("dry_run") is True:
                    if not LUA_FILE.is_file():
                        raise ValueError("scripts.lua nicht gefunden.")
                    neu = splice_blocks(
                        LUA_FILE.read_text(encoding="utf-8"), bloecke)
                    self.send_body(200, json.dumps({
                        "ok": True, "dry_run": True, "bloecke": bloecke,
                        "lua": blocks_to_lua(bloecke),
                        "quelltext": neu}, indent=2, ensure_ascii=False))
                else:
                    backup, neu = save_lua_blocks(bloecke)
                    self.send_body(200, json.dumps({
                        "ok": True,
                        "message": "Regel-Bloecke in scripts.lua "
                                   f"geschrieben (Sicherung: {', '.join(backup) or 'keine'}). "
                                   "Wirkt ab dem naechsten Spielstart.",
                        "backup": backup, "bloecke": bloecke,
                        "lua": blocks_to_lua(bloecke)}, indent=2,
                        ensure_ascii=False))
            else:  # /api/lua-config
                body = self.read_json_body()
                if not isinstance(body, dict):
                    raise ValueError("Lua-Config muss ein Objekt sein.")
                backup, neu = save_lua(body.get("cfg"), body.get("missionen"))
                self.send_body(200, json.dumps({
                    "ok": True,
                    "message": "scripts.lua aktualisiert "
                               f"(Sicherung: {', '.join(backup) or 'keine'}). "
                               "Wirkt ab dem naechsten Spielstart bzw. Disc-Bau.",
                    "backup": backup, "quelltext": neu}))
        except Exception as e:
            self.send_body(400, json.dumps({"ok": False, "error": str(e)}))


def main():
    port = int(os.environ.get("GUI_PORT") or os.environ.get("PORT") or "4174")
    server = ThreadingHTTPServer(("127.0.0.1", port), Handler)
    print(f"Asylheim-Werkzeug: http://127.0.0.1:{port}/  (nur lokal)", flush=True)
    server.serve_forever()


if __name__ == "__main__":
    main()
