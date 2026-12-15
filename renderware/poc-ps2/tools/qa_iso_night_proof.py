#!/usr/bin/env python3
"""PS2-ISO-Nacht-/Abend-Lichtstimmungs-Pruefung (PCSX2 headless).

Aufbau und CLI wie tools/qa_iso_visual_proof.py (v2): PCSX2-Qt mit
isoliertem HOME, eigener Xvfb-Anzeige (--display, Default :93),
gepatchter INI mit harter [Pad1]-Belegung (Start/Select/Cross/
Square/R1/R3 ...), Boot-Messung primaer ab "ELF ... executing"
(Fallback "ELF Loading: cdrom0", per --no-elf-fallback abschaltbar),
Steady-State-FPS-Auswertung (frame >= 1). Nach dem Spielstart
(Cross aus dem Hauptmenue) laeuft das Skript automatisch aus der
Halle nach draussen (wt-147 Tuer-Makro per --outdoor-macro,
Default "LSTICK_DOWN:2.60,RSTICK_RIGHT:1.92": rueckwaerts durch
die physische LAB-Doppeltuer in den Hof, dann Blick SSW;
Spawn (0,-4.8) yaw PI/2, Suedwand y=-8.15, Luecke x -1.7..1.7,
Tuer oeffnet bei Annaeherung - Beweis
_test/test_qa_outdoor_and_night.py; Legacy per --walk-sequence
mit --outdoor-walk-sec bleibt unterstuetzt),
oeffnet den Fotomodus (R3 zweimal, Kamera-Paritaet s.u.) und
schaltet mit R1 durch die
nicht-cheatenden Licht-Presets aus gta_ps2_photo_polish.h
(0 LIVE / 1 GOLDSTUNDE 19:15 klar / 2 STERNENNACHT 23:15 klar /
3 MITTAG 13:00 klar / 4 REGENABEND 19:45 Regen; SQUARE schaltet
den Rahmen REIN -> POSTKARTE -> SUCHER). Es entstehen 4 echte
PCSX2-Screenshots:

  01_goldstunde.png   Preset 1 GOLDSTUNDE 19:15 klar
  02_sternennacht.png Preset 2 STERNENNACHT 23:15 klar (28
                      Strassenlaternen, 28 Fahrzeugscheinwerfer/
                      -ruecklichter, 24 warme Fenster, 5 Neon-
                      Schilder, 8 Lichtkegel, 14 Sterne+Mond-Halo)
  03_postkarte.png    SQUARE -> POSTKARTE-Rahmen im Fotomodus
                      (noch Preset 2, Kino-Balken + Goldrand)
  04_regenabend.png   Preset 4 REGENABEND 19:45 Regen
                      (Regenstreifen & nasse Asphalt-Pfuetzen)

Die Root-Screenshots werden per echter Spielfenster-Geometrie
des eigenen PCSX2-Fensters auf 640x448 zugeschnitten
(319-nightcrop, belegte Korrektur aus 306-menu, s.
extract_game_area); das unveraenderte Root-Bild bleibt als
<shot>_full.png erhalten. Ohne eigenes Fenster bleibt das
Root-Bild unveraendert und der bisherige Zentrumsschnitt in
analyze_images_night ist der Fallback (keine fremden Fenster).

Ausgabe: beschrifteter 2x2-Kontaktbogen qa_night_contact_sheet.png
(dunkler Header-Balken mit ISO-Dateiname, Titel und Preset-Labels)
und qa_night_report.json mit Luminanz-/Farbtemperatur-
Plausibilitaet (Sternennacht dunkler als Goldstunde, Goldstunde
waermer als Sternennacht, Goldstunde R>B warm, kein Voll-Schwarz-
Frame: nonblack >= 15 %), Bootzeit und Steady-State-ms. Dazu
qa_result.json, emulog.txt und pcsx2-stdout.log im --out-dir.
stdout: QA_NIGHT_PASS / QA_NIGHT_FAIL + QA_JSON-Zeile.
Exit 0 = PASS, 1 = FAIL.

--self-test (Alias --dry-run): ohne PCSX2/Xvfb. Erzeugt 4
synthetische Testframes, prueft Kontaktbogen-Layout, Report-JSON,
Metrik-Pruefung, CLI-Parsing, Pad-Sequenz-Planer und Luminanz-
Checks und schreibt dieselben Ausgabe-Dateien in Self-Test-Form.

Cleanup (298-qa-clean): Das von diesem Lauf frisch angelegte
pcsx2-qa-<pid>-HOME wird am Laufende entfernt - nur nach
nachweislich beendetem eigenen PCSX2-Prozess (poll()), nur mit
Marker+Token aus diesem Prozess, niemals fuer vorab vorhandene
oder fremde Verzeichnisse und niemals fuer das --out-dir mit den
Belegen (qa_result.json, qa_night_report.json, PNGs, emulog.txt,
pcsx2-stdout.log). --keep-isolated-home haelt das HOME zur
Inspektion. Der Status steht als isolated_home_cleanup im
Ergebnis (bzw. als QA_CLEANUP-Zeile im Self-Test).
"""
import argparse
import json
import os
import re
import shutil
import statistics
import subprocess
import sys
import tempfile
import time
import uuid

try:
    from PIL import Image, ImageDraw, ImageFont, ImageStat
except ImportError:  # pragma: no cover - VPS braucht Pillow
    Image = ImageDraw = ImageFont = ImageStat = None

GAME_W, GAME_H = 640, 448
# PCSX2-Qt-Standardfenster: 640x480. Der 640x448-GS-Frame wird darin
# vertikal auf 480 gestreckt (Beleg final12-menu_full.png, s. u. bei
# extract_game_area). Kein Spielfenster im Root-Screenshot -> Fallback.
WINDOW_W, WINDOW_H = 640, 480
BOOT_LIMIT_S = 4.0
# Nacht-Szenen duerfen dunkel sein: kein Voll-Schwarz ab 15 %
# nicht-schwarzen Pixeln (max(R,G,B) > 16) erlaubt.
NONBLACK_MIN = 15.0
NONBLACK_THRESHOLD = 16
# Steady-State-FPS-Gates (nur frame >= 1; frame 0 ist Weltaufbau).
STEADY_MEDIAN_LIMIT_MS = 20.5
STEADY_MAX_LIMIT_MS = 21.5
FRAME0_WARN_MS = 40.0
DEFAULT_DISPLAY = ":93"
DEFAULT_OUTDOOR_WALK_SEC = 3.2  # nur Legacy-Pfad (--walk-sequence)

# Aussen-Makro (wt-147, identisch zu qa_iso_visual_proof.py):
# Spawn (0, -4.8) yaw PI/2 (Nord); Suedwand y=-8.15, Luecke
# x -1.7..1.7; Doppeltuer oeffnet automatisch < 2.4 m (3.4 rad/s
# auf 1.85 rad, kein Knopf). Rueckwaerts 2.60 s * 3.4 m/s =
# 8.84 m -> Hof y~-13.6 (Zaun y=-14.5, Torluecke x -2..2), dann
# 1.92 s * 2.0 rad/s = 3.84 rad -> Blick SSW auf Bulli (-6.5)/
# Dorf. Austritt haengt nicht am rechten Stick.
DEFAULT_OUTDOOR_MACRO = "LSTICK_DOWN:2.60,RSTICK_RIGHT:1.92"
OUTDOOR_GEOMETRY = {
    "basis": "3dc39e2 main_ps2.cpp (nur gelesen)",
    "spawn": {"x": 0.0, "y": -4.8, "yaw_rad": 1.5708},
    "door_wall_y": -8.15,
    "door_gap_x": [-1.7, 1.7],
    "leaf_w_m": 1.7,
    "leaf_h_m": 1.70,
    "door_open": "Annaeherung <2.4m, 3.4 rad/s auf 1.85 rad, kein Knopf",
    "walk_mps": 3.4,
    "yaw_rad_s": 2.0,
    "yard_target_y": -13.64,
    "fence_y": -14.5,
    "gate_gap_x": [-2.0, 2.0],
    "bulli": {"x": -6.5, "y": -15.5},
}

DEFAULT_PCSX2 = "/tmp/squashfs-root/usr/bin/pcsx2-qt"
DEFAULT_INI_TEMPLATE = "/tmp/poc-ps2-verify-home/.config/PCSX2/inis/PCSX2.ini"
DEFAULT_BIOS_DIR = "/tmp/poc-ps2-verify-home/.config/PCSX2/bios"

# Licht-Presets aus gta_ps2_photo_polish.h (kPpPresetHour /
# kPpPresetWeather / kPpLightName, Indizes 0..4). Wetter-IDs wie im
# Spiel: 0 klar, 1 bewoelkt, 2 Regen. LIVE (0) liest die echte
# Spieluhr; die Presets 1/2/4 sind reine Fotomodus-Vorschau.
LIGHT_PRESET_NAMES = ("LIVE", "GOLDSTUNDE", "STERNENNACHT", "MITTAG",
                      "REGENABEND")
LIGHT_PRESET_HOURS = (0.0, 19.25, 23.25, 13.0, 19.75)
LIGHT_PRESET_WEATHER = (0, 0, 0, 0, 2)
LIGHT_PRESET_LABELS = ("LIVE", "GOLDSTUNDE 19:15 klar",
                       "STERNENNACHT 23:15 klar", "MITTAG 13:00 klar",
                       "REGENABEND 19:45 Regen")
FRAME_MODE_NAMES = ("REIN", "POSTKARTE", "SUCHER")

# Fotomodus-Eintritt braucht in main_ps2.cpp ZWEI R3-Taps: R3 (oder
# L3-Kurztapp) schaltet thirdPerson um (Spawn/Start true, Z. 1566/
# 6605) und der Fotomodus laeuft nur, wenn der Umschalt auf true
# landet (ppOnEnter, Z. 15618-15626). Tap 1 = Erstperson + ppOnExit
# (Foto AUS), Tap 2 = Schulterkamera + ppOnEnter (Foto AN, LIVE/
# REIN). Mit nur einem Tap blieben alle Shots auf LIVE stehen.
PHOTO_ENTER_R3_TAPS = 2

# Die 4 Nacht-Shots in Reihenfolge. "preset" ist der PpLightPreset-
# Index aus gta_ps2_photo_polish.h, der beim Shot aktiv sein muss.
# 03 laeuft noch auf Preset 2 (STERNENNACHT) und schaltet nur den
# Rahmen per SQUARE von REIN auf POSTKARTE.
SHOT_SPECS = (
    {"file": "01_goldstunde", "preset": 1, "frame": "REIN",
     "label": "01 GOLDSTUNDE 19:15 klar",
     "expect": "warmer Abendhimmel, lange Schatten"},
    {"file": "02_sternennacht", "preset": 2, "frame": "REIN",
     "label": "02 STERNENNACHT 23:15 klar",
     "expect": "28 Strassenlaternen, 28 Fahrzeugscheinwerfer/"
               "-ruecklichter, 24 warme Fenster, 5 Neon-Schilder, "
               "8 Lichtkegel, 14 Sterne & Mond-Halo"},
    {"file": "03_postkarte", "preset": 2, "frame": "POSTKARTE",
     "label": "03 POSTKARTE (Sternennacht + Rahmen)",
     "expect": "Kino-Balken, Goldrand, Caption im Fotomodus"},
    {"file": "04_regenabend", "preset": 4, "frame": "POSTKARTE",
     "label": "04 REGENABEND 19:45 Regen",
     "expect": "Regenstreifen & nasse Asphalt-Pfuetzen"},
)
SHOT_NAMES = tuple(s["file"] for s in SHOT_SPECS)
SHOT_BY_FILE = {s["file"]: s for s in SHOT_SPECS}
CONTACT_SHEET_NAME = "qa_night_contact_sheet.png"
REPORT_NAME = "qa_night_report.json"
SHEET_TITLE = "PS2 Nacht-Proof: Goldstunde / Sternennacht / Postkarte / Regenabend"

# Keyboard->Pad Default wie qa_iso_visual_proof.py v2 (playtest_pad.py
# plus START=Return / SELECT=BackSpace) ergaenzt um R3=r (Fotomodus,
# gta_photo_cheats.h: R3-Kante schaltet den Fotomodus um). "r" ist in
# der Vorlage-Belegung frei. Muss exakt zu PAD1_FORCED passen.
DEFAULT_PAD_KEYS = {
    "CROSS": "k", "CIRCLE": "l", "SQUARE": "j", "TRIANGLE": "i",
    "L1": "q", "R1": "e", "L2": "1", "R2": "3", "R3": "r",
    "START": "Return", "SELECT": "BackSpace",
    "LSTICK_UP": "w", "LSTICK_DOWN": "s",
    "LSTICK_LEFT": "a", "LSTICK_RIGHT": "d",
    "RSTICK_UP": "t", "RSTICK_DOWN": "g",
    "RSTICK_LEFT": "f", "RSTICK_RIGHT": "h",
    "DPAD_UP": "Up", "DPAD_DOWN": "Down",
    "DPAD_LEFT": "Left", "DPAD_RIGHT": "Right",
}

# Erzwungene INI-Schluessel: (Key, Wert, Ziel-Sektion bei Neueintrag).
FORCED_INI = (
    ("Renderer", "13", "EmuCore/GS"),
    ("SetupWizardIncomplete", "false", "UI"),
    ("ConfirmShutdown", "false", "UI"),
    ("EnableFileLogging", "true", "Logging"),
    ("EnableIOPConsole", "true", "Logging"),
)

# Harte [Pad1]-Belegung in der temporaeren PCSX2.ini (Key, Wert).
# Vorlage (qa_iso_visual_proof.py) plus L1/R1/L2/R2/R3: die
# Fotomodus-Steuerung (R3 an/aus, R1 Preset weiter, SQUARE Rahmen)
# muss gegen kaputte Vorlagen (Start = 0 / Select = true) immun sein.
PAD1_FORCED = (
    ("Start", "Keyboard/Return"),
    ("Select", "Keyboard/BackSpace"),
    ("Cross", "Keyboard/K"),
    ("Circle", "Keyboard/L"),
    ("Square", "Keyboard/J"),
    ("Triangle", "Keyboard/I"),
    ("L1", "Keyboard/Q"),
    ("R1", "Keyboard/E"),
    ("L2", "Keyboard/1"),
    ("R2", "Keyboard/3"),
    ("R3", "Keyboard/R"),
    ("Up", "Keyboard/W"),
    ("Down", "Keyboard/S"),
    ("Left", "Keyboard/A"),
    ("Right", "Keyboard/D"),
    ("RightStickUp", "Keyboard/T"),
    ("RightStickDown", "Keyboard/G"),
    ("RightStickLeft", "Keyboard/F"),
    ("RightStickRight", "Keyboard/H"),
)

FRAME_NUM_RE = re.compile(r"\bframe (\d+)\b")
DROPPED_RE = re.compile(r"\bdropped=(\d+)")
PKDROP_RE = re.compile(r"\bpkdrop=(\d+)")
MS_TOT_RE = re.compile(r"\bms_tot=([\d.]+)")
ELF_MARKER = "ELF Loading: cdrom0"
ELF_EXEC_RE = re.compile(r"\bELF\b.*\bexecuting\b")
ELF_RESET_RE = re.compile(r"\bRecompiler Reset\b")
PHOTO_POLISH_RE = re.compile(r"\bphoto polish frame=(\S+) light=(\S+)")


# ---------------------------------------------------------------- INI
def _section_bounds(lines, section):
    """(Header-Index, End-Index exklusiv) fuer [section] oder (None, None)."""
    sec_re = re.compile(r"^\s*\[" + re.escape(section) + r"\]\s*$",
                        re.IGNORECASE)
    header_re = re.compile(r"^\s*\[.*\]\s*$")
    start = None
    for i, ln in enumerate(lines):
        if sec_re.match(ln):
            start = i
            break
    if start is None:
        return None, None
    end = len(lines)
    for i in range(start + 1, len(lines)):
        if header_re.match(lines[i]):
            end = i
            break
    return start, end


def _patch_section_keys(lines, section, items):
    """Setzt (Key, Wert)-Paare nur innerhalb von [section].

    Vorhandene Zeilen in der Sektion werden ersetzt, fehlende direkt
    unter dem Header eingefuegt, die Sektion notfalls am Ende
    angelegt. Zeilen ausserhalb der Sektion bleiben unangetastet.
    """
    lines = list(lines)
    start, _end = _section_bounds(lines, section)
    if start is None:
        lines.append("[%s]" % section)
        start = len(lines) - 1
    inserted = 0
    for key, value in items:
        start, end = _section_bounds(lines, section)
        key_re = re.compile(r"^\s*" + re.escape(key) + r"\s*=",
                            re.IGNORECASE)
        hits = [i for i in range(start + 1, end)
                if key_re.match(lines[i])]
        if hits:
            for i in hits:
                lines[i] = "%s = %s" % (key, value)
        else:
            lines.insert(start + 1 + inserted, "%s = %s" % (key, value))
            inserted += 1
    return lines


def patch_ini_text(text):
    """Erzwingt FORCED_INI- und [Pad1]-Schluessel im PCSX2.ini-Text.

    Wie in qa_iso_visual_proof.py: FORCED_INI ueberall, PAD1_FORCED
    nur innerhalb von [Pad1] (Start/Select/R3/R1/Square/Cross ...).
    """
    lines = text.splitlines()
    for key, value, section in FORCED_INI:
        key_re = re.compile(r"^\s*" + re.escape(key) + r"\s*=")
        hits = [i for i, ln in enumerate(lines) if key_re.search(ln)]
        if hits:
            for i in hits:
                lines[i] = "%s = %s" % (key, value)
            continue
        sec_re = re.compile(r"^\s*\[" + re.escape(section) + r"\]\s*$")
        sec_at = [i for i, ln in enumerate(lines) if sec_re.match(ln)]
        if sec_at:
            lines.insert(sec_at[0] + 1, "%s = %s" % (key, value))
        else:
            lines.append("[%s]" % section)
            lines.append("%s = %s" % (key, value))
    lines = _patch_section_keys(lines, "Pad1", PAD1_FORCED)
    return "\n".join(lines) + "\n"


# X11-Keysyms (OnePad.ini der aelteren PCSX2-Generationen) -> xdotool.
KEYSYM_NAMES = {
    0xFF0D: "Return", 0xFF09: "Tab", 0xFF08: "BackSpace",
    0xFF1B: "Escape", 0xFF52: "Up", 0xFF54: "Down",
    0xFF51: "Left", 0xFF53: "Right", 0x0020: "space",
}
PAD_NAME_TOKENS = (
    ("SELECT", ("select",)), ("START", ("start",)),
    ("CROSS", ("cross",)), ("CIRCLE", ("circle",)),
    ("SQUARE", ("square",)), ("TRIANGLE", ("triangle",)),
    ("L1", ("l1",)), ("R1", ("r1",)), ("L2", ("l2",)), ("R2", ("r2",)),
    ("L3", ("l3",)), ("R3", ("r3",)),
    ("DPAD_UP", ("dpadup",)), ("DPAD_DOWN", ("dpaddown",)),
    ("DPAD_LEFT", ("dpadleft",)), ("DPAD_RIGHT", ("dpadright",)),
)


def decode_ini_key_value(value):
    """Ein INI-Wert -> xdotool-Tastenname oder None (wie Vorlage).

    Erkannt: "Keyboard/<Taste>", X11-Keysym-Hex ("0xff0d") und
    Klartext ("Return", "k"). Kaputte Werte ("0", "true", "false")
    werden als None verworfen, damit der Default greift.
    """
    value = value.strip().strip('"').strip()
    if not value or value == "0" or value.lower() in ("true", "false"):
        return None
    for token in re.split(r"[,\s]+", value):
        if "/" in token:
            key_part = token.rsplit("/", 1)[-1].strip()
            if len(key_part) == 1 and key_part.isalpha():
                return key_part.lower()
            if re.fullmatch(r"[A-Za-z][A-Za-z0-9_]{0,11}", key_part):
                return key_part
            continue
        m = re.fullmatch(r"0[xX]([0-9a-fA-F]+)", token)
        if m:
            code = int(m.group(1), 16)
            if code in KEYSYM_NAMES:
                return KEYSYM_NAMES[code]
            if 0x21 <= code <= 0x7E and code not in (0x2C,):
                return chr(code)
            return None
    if re.fullmatch(r"[A-Za-z][A-Za-z0-9_]{0,11}", value):
        return value
    if len(value) == 1:
        return value
    return None


def parse_pad_keys(ini_text):
    """Pad-Tasten aus einem PCSX2.ini-/OnePad.ini-Text lesen.

    Startet bei DEFAULT_PAD_KEYS; erkennbare Zeilen ueberschreiben
    den Default. Ohne erkennbare Zeile bleibt der Default.
    """
    keys = dict(DEFAULT_PAD_KEYS)
    if not ini_text:
        return keys
    for line in ini_text.splitlines():
        if "=" not in line:
            continue
        name, _, value = line.partition("=")
        norm = re.sub(r"[^a-z0-9]", "", name.lower())
        for pad_name, tokens in PAD_NAME_TOKENS:
            if any(tok in norm for tok in tokens):
                decoded = decode_ini_key_value(value)
                if decoded:
                    keys[pad_name] = decoded
                break
    return keys


def load_pad_keys(ini_path):
    try:
        with open(ini_path, errors="replace") as fh:
            return parse_pad_keys(fh.read())
    except OSError:
        return dict(DEFAULT_PAD_KEYS)


# ---------------------------------------------------------------- Log
def extract_log_timestamp(line):
    """Eingebettete PCSX2-Zeit aus einer Logzeile (Sekunden) oder None."""
    m = re.match(r"^\s*\(\s*(\d+(?:\.\d+)?)\s*\)", line)
    if m:
        return float(m.group(1))
    m = re.match(r"^\s*\[\s*(\d+(?:\.\d+)?)\s*\]", line)
    if m:
        return float(m.group(1))
    m = re.match(r"^\s*(\d{1,2}):(\d{2}):(\d{2})[.,](\d+)", line)
    if m:
        h, mi, s = int(m.group(1)), int(m.group(2)), int(m.group(3))
        frac = float("0." + m.group(4))
        return h * 3600.0 + mi * 60.0 + s + frac
    return None


def _first_marker_time(text, marker_re):
    for line in text.splitlines():
        if marker_re.search(line):
            return extract_log_timestamp(line)
    return None


def _marker_delta(text, marker_re, obs_start, obs_frame0, frame0_re):
    """Zeit Marker -> frame 0, ohne Uhren zu mischen (embedded oder obs)."""
    emb_start = _first_marker_time(text, marker_re)
    emb_f0 = _first_marker_time(text, frame0_re)
    if emb_start is not None and emb_f0 is not None:
        delta = emb_f0 - emb_start
        return delta if delta >= 0 else None
    if obs_start is not None and obs_frame0 is not None:
        delta = obs_frame0 - obs_start
        return delta if delta >= 0 else None
    return None


def parse_boot_times(text, obs_elf=None, obs_executing=None,
                     obs_frame0=None, allow_elf_loading=True):
    """Boot-Zeiten bis "frame 0" aus einem emulog-Text (wie Vorlage).

    Primaer: "ELF ... executing" -> frame 0. Fallback-Reihenfolge:
    "Recompiler Reset", dann (nur wenn allow_elf_loading, CLI
    --elf-fallback / --no-elf-fallback) "ELF Loading: cdrom0".
    Die volle Strecke ELF Loading -> frame 0 wird immer als
    elf_load_to_frame0_s informativ mitgegeben, auch wenn sie nicht
    als primaere Boot-Zeit zaehlt. Gemischte Uhren werden nie
    verrechnet (eingebettete PCSX2-Zeiten oder Beobachtungszeiten).
    """
    frame0_re = re.compile(r"\bframe 0\b")
    elf_re = re.compile(re.escape(ELF_MARKER))
    exec_delta = _marker_delta(text, ELF_EXEC_RE, obs_executing,
                               obs_frame0, frame0_re)
    reset_delta = _marker_delta(text, ELF_RESET_RE, None,
                                obs_frame0, frame0_re)
    load_delta = _marker_delta(text, elf_re, obs_elf,
                               obs_frame0, frame0_re)
    if exec_delta is not None:
        boot_s, boot_from = exec_delta, "executing"
    elif reset_delta is not None:
        boot_s, boot_from = reset_delta, "recompiler_reset"
    elif allow_elf_loading and load_delta is not None:
        boot_s, boot_from = load_delta, "elf_loading"
    else:
        boot_s, boot_from = None, None
    return {
        "boot_s": boot_s,
        "boot_from": boot_from,
        "elf_load_to_frame0_s": load_delta,
        "executing_to_frame0_s": exec_delta,
    }


def parse_boot_time(text, obs_elf=None, obs_frame0=None,
                    allow_elf_loading=True):
    """Primaere Boot-Zeit oder None (Wrapper um parse_boot_times)."""
    return parse_boot_times(text, obs_elf=obs_elf,
                            obs_frame0=obs_frame0,
                            allow_elf_loading=allow_elf_loading)["boot_s"]


def parse_frame_stats(text):
    """Frame-Zeilen auswerten (Format der Vorlage, unveraendert).

    ms_tot_steady_* nur fuer frame >= 1 (Fallback: alle Frames),
    frame0_ms ist der Maximalwert von frame 0, dropped/pkdrop je
    Frame, Frames ohne ms_tot zaehlen nur fuer dropped/pkdrop.
    """
    dropped = []
    pkdrop = []
    ms_tot = []
    ms_frame0 = []
    ms_steady = []
    frames = 0
    for line in text.splitlines():
        m_frame = FRAME_NUM_RE.search(line)
        if not m_frame or "dropped=" not in line:
            continue
        m_drop = DROPPED_RE.search(line)
        m_pk = PKDROP_RE.search(line)
        if not m_drop or not m_pk:
            continue
        frames += 1
        dropped.append(int(m_drop.group(1)))
        pkdrop.append(int(m_pk.group(1)))
        m_ms = MS_TOT_RE.search(line)
        if m_ms:
            try:
                value = float(m_ms.group(1))
            except ValueError:
                continue
            ms_tot.append(value)
            if int(m_frame.group(1)) == 0:
                ms_frame0.append(value)
            else:
                ms_steady.append(value)
    steady = ms_steady if ms_steady else ms_tot
    return {
        "frames": frames,
        "dropped_max": max(dropped) if dropped else None,
        "dropped_sum": sum(dropped) if dropped else None,
        "pkdrop_max": max(pkdrop) if pkdrop else None,
        "pkdrop_sum": sum(pkdrop) if pkdrop else None,
        "ms_tot_max": max(ms_tot) if ms_tot else None,
        "ms_tot_mean": (sum(ms_tot) / len(ms_tot)) if ms_tot else None,
        "ms_tot_median": statistics.median(ms_tot) if ms_tot else None,
        "frame0_ms": max(ms_frame0) if ms_frame0 else None,
        "ms_tot_steady_max": max(steady) if steady else None,
        "ms_tot_steady_median": (statistics.median(steady)
                                 if steady else None),
        "ms_tot_steady_mean": ((sum(steady) / len(steady))
                               if steady else None),
        "steady_frames": len(ms_steady),
    }


def parse_photo_log(text):
    """Fotomodus-Nachweise aus dem Emulator-Log (Spiel-printf).

    Das Spiel meldet jeden Preset-/Rahmenwechsel mit
    "photo polish frame=<NAME> light=<NAME>" (main_ps2.cpp). Fehlt
    eine Stufe, ist der Fotomodus nie erreicht worden (z.B. nur
    ein R3-Tap: Kamera-Paritaet s. PHOTO_ENTER_R3_TAPS).
    """
    frames = []
    lights = []
    for m in PHOTO_POLISH_RE.finditer(text or ""):
        if m.group(1) not in frames:
            frames.append(m.group(1))
        if m.group(2) not in lights:
            lights.append(m.group(2))
    return {
        "frames_seen": frames,
        "lights_seen": lights,
        "goldstunde": "GOLDSTUNDE" in lights,
        "sternennacht": "STERNENNACHT" in lights,
        "postkarte": "POSTKARTE" in frames,
        "regenabend": "REGENABEND" in lights,
    }


# ---------------------------------------------------------------- Bilder
def _require_pil():
    if Image is None:
        raise RuntimeError("Pillow (PIL) fehlt auf diesem System")


def _rgb_bytes(img):
    rgb = img.convert("RGB")
    return rgb.tobytes(), rgb.size


def image_metrics(img, threshold=NONBLACK_THRESHOLD):
    """Ein Durchlauf: Mittelwerte, Luminanz, Warm-Index, nonblack %.

    Luminanz Rec.601 (0.299 R + 0.587 G + 0.114 B). Warm-Index
    (R-B)/(R+G+B) aus den Kanalmitteln: positiv heisst Rot > Blau
    (warme Goldstunde), negativ Blau > Rot (kalte Nacht/Regen).
    nonblack: Anteil Pixel mit max(R,G,B) > threshold, in Prozent.
    """
    _require_pil()
    data, (w, h) = _rgb_bytes(img)
    total = w * h
    if not total:
        return {"mean_luminance": 0.0, "mean_r": 0.0, "mean_g": 0.0,
                "mean_b": 0.0, "warm_index": 0.0, "nonblack_pct": 0.0}
    sum_r = sum_g = sum_b = 0
    bright = 0
    for i in range(0, len(data) - 2, 3):
        r, g, b = data[i], data[i + 1], data[i + 2]
        sum_r += r
        sum_g += g
        sum_b += b
        if r > threshold or g > threshold or b > threshold:
            bright += 1
    mean_r = sum_r / total
    mean_g = sum_g / total
    mean_b = sum_b / total
    denom = mean_r + mean_g + mean_b
    return {
        "mean_luminance": round(0.299 * mean_r + 0.587 * mean_g
                                + 0.114 * mean_b, 3),
        "mean_r": round(mean_r, 3),
        "mean_g": round(mean_g, 3),
        "mean_b": round(mean_b, 3),
        "warm_index": round((mean_r - mean_b) / denom, 4) if denom else 0.0,
        "nonblack_pct": round(100.0 * bright / total, 2),
    }


def mean_luminance(img):
    """Mittlere Rec.601-Luminanz (0 = schwarz)."""
    return image_metrics(img)["mean_luminance"]


def warm_index(img):
    """Farbtemperatur-Proxy (R-B)/(R+G+B) aus den Kanalmitteln."""
    return image_metrics(img)["warm_index"]


def nonblack_percent(img, threshold=NONBLACK_THRESHOLD):
    """Anteil der Pixel mit max(R,G,B) > threshold, in Prozent."""
    return image_metrics(img, threshold)["nonblack_pct"]


def center_gray_fraction(img):
    """Anteil ploetlich grauer Pixel in der Bildmitte (30-70% x 35-65%)."""
    _require_pil()
    w, h = img.size
    box = (int(w * 0.30), int(h * 0.35), int(w * 0.70), int(h * 0.65))
    crop = img.convert("RGB").crop(box)
    data, (cw, ch) = _rgb_bytes(crop)
    total = cw * ch
    gray = 0
    for i in range(0, len(data) - 2, 3):
        r, g, b = data[i], data[i + 1], data[i + 2]
        lum = 0.299 * r + 0.587 * g + 0.114 * b
        if abs(r - g) <= 12 and abs(g - b) <= 12 and 50 <= lum <= 225:
            gray += 1
    return (gray / total) if total else 0.0


def popup_detected(img, gray_min=0.60, std_max=12.0):
    """Qt-Dialog: grosser, gleichmaessig grauer Block in der Mitte."""
    _require_pil()
    if center_gray_fraction(img) < gray_min:
        return False
    w, h = img.size
    box = (int(w * 0.30), int(h * 0.35), int(w * 0.70), int(h * 0.65))
    crop = img.convert("RGB").crop(box).convert("L")
    std = ImageStat.Stat(crop).stddev[0]
    return std < std_max


def crop_game_area(img):
    """Auf 640x448 zentrieren: zuschneiden oder schwarz aufpolstern.

    Nur Fallback (306-menu / 319-nightcrop): LiveRun.shot schneidet
    Root-Screenshots primaer per extract_game_area auf das echte
    Spielfenster zu. Diese Zentrierung gilt nur noch fuer Bilder
    ohne Fenstergeometrie (z. B. Self-Test-Synthetik bzw. der
    analyze_images_night-Pfad, wenn shot() kein eigenes Fenster
    fand); sie setzt ein mittiges Spielfenster voraus und trifft
    das (0,0)-Fenster im 800x600-Root-Bild nicht.
    """
    _require_pil()
    w, h = img.size
    if (w, h) == (GAME_W, GAME_H):
        return img.copy()
    if w >= GAME_W and h >= GAME_H:
        left = (w - GAME_W) // 2
        top = (h - GAME_H) // 2
        return img.crop((left, top, left + GAME_W, top + GAME_H))
    canvas = Image.new(img.mode, (GAME_W, GAME_H), (0, 0, 0))
    canvas.paste(img, ((GAME_W - w) // 2, (GAME_H - h) // 2))
    return canvas


def parse_window_geometry(text):
    """xdotool-getwindowgeometry--shell-Text -> (x, y, w, h) oder None.

    Erwartet Zeilen wie "X=0", "Y=0", "WIDTH=640", "HEIGHT=480"
    (WINDOW= wird ignoriert). Fehlende/unparsbare Werte -> None.
    """
    vals = {}
    for line in str(text).splitlines():
        key, sep, val = line.strip().partition("=")
        if sep and key in ("X", "Y", "WIDTH", "HEIGHT"):
            try:
                vals[key] = int(val.strip())
            except ValueError:
                return None
    if len(vals) != 4:
        return None
    return (vals["X"], vals["Y"], vals["WIDTH"], vals["HEIGHT"])


def pick_window_rect(rects):
    """Aus Fenster-Rechtecken das Spielfenster waehlen oder None.

    Kandidaten muessen mindestens 640x448 gross sein. Bevorzugt wird
    exakt das PCSX2-Standardfenster 640x480 (der Qt-Hauptfenster-
    Kandidat ist groesser und liegt dahinter), sonst das kleinste
    Kandidaten-Rechteck. Leere/ungueltige Liste -> None. Aufrufer
    fuettern diese Funktion nur mit Fenstern des eigenen Emulators
    (LiveRun._game_window_ids); fremde Fenster fallen heraus.
    """
    cands = [r for r in rects if r and r[2] >= GAME_W and r[3] >= GAME_H]
    if not cands:
        return None
    for r in cands:
        if r[2] == WINDOW_W and r[3] == WINDOW_H:
            return r
    return min(cands, key=lambda r: (r[2] * r[3], r[0], r[1]))


def extract_game_area(img, rect):
    """Root-Screenshot auf das echte Spielfenster zuschneiden.

    rect = (x, y, w, h) des Spielfensters im Root-Bild (aus
    xdotool-getwindowgeometry). Das Rechteck wird auf das Bild
    begrenzt, zugeschnitten und auf 640x448 gebracht (das
    640x480-Fenster zeigt den 640x448-Frame vertikal gestreckt).
    Zu kleines/fehlerhaftes Rechteck -> None; der Aufrufer faellt
    dann auf crop_game_area (Zentrierung) zurueck.

    Warum (306-menu, 319-nightcrop identisch uebernommen): Der
    Root-Screenshot (800x600) wurde bisher blind zentriert
    beschnitten (crop_game_area, links=80, oben=76). Das
    spielfuehrende Fenster liegt ohne Window-Manager aber bei
    (0,0) mit 640x480 im Bild (final12-menu_full.png: Menuekante
    Spiel x=80/y=44 bei Bild x=81/y=49, Seitenfluegel Spiel
    x=0/626 bei Bild x=0/626). Der Zentrumsschnitt schnitt daher
    oben 76 px und links 80 px Spielflaeche ab (Titel im Menue
    angeschnitten) und zaehlte Desktop-/Qt-Pixel rechts/unten als
    "nicht schwarz". Das Spiel selbst zeichnet das Menue vollstaen-
    dig innerhalb von 640x448 (main_ps2.cpp: Panel 80,44 480x344,
    Titel bei y=62) - der Fehler lag im Zuschnitt, nicht im Spiel.
    """
    _require_pil()
    if not rect:
        return None
    w, h = img.size
    x, y, rw, rh = (int(v) for v in rect)
    left, top = max(0, x), max(0, y)
    right, bottom = min(w, x + rw), min(h, y + rh)
    if right - left < 64 or bottom - top < 64:
        return None
    crop = img.convert("RGB").crop((left, top, right, bottom))
    if crop.size != (GAME_W, GAME_H):
        resample = getattr(getattr(Image, "Resampling", Image),
                           "LANCZOS", None)
        if resample is None:
            resample = Image.BILINEAR
        crop = crop.resize((GAME_W, GAME_H), resample)
    return crop


def _vgradient(top, mid, bottom):
    """Vertikaler Verlauf: oben top, ab 55 % Hoehe nach bottom."""
    _require_pil()
    img = Image.new("RGB", (GAME_W, GAME_H), top)
    draw = ImageDraw.Draw(img)
    split = int(GAME_H * 0.55)
    for y in range(GAME_H):
        if y < split:
            t = y / max(1, split - 1)
            c = tuple(int(top[i] + (mid[i] - top[i]) * t) for i in range(3))
        else:
            t = (y - split) / max(1, GAME_H - split - 1)
            c = tuple(int(mid[i] + (bottom[i] - mid[i]) * t)
                      for i in range(3))
        draw.line([(0, y), (GAME_W - 1, y)], fill=c)
    return img


def make_synthetic_frames():
    """4 deterministische Testframes (640x448) fuer --self-test.

    Goldstunde warm und hell, Sternennacht dunkel-kalt mit Sternen/
    Mond/Lampen-Punkten, Postkarte = Sternennacht plus Kino-Balken
    und Goldrand (Geometrie aus gta_ps2_photo_polish.h), Regenabend
    mittel-dunkel-kalt mit Streifen und Pfuetzen. Reihenfolge und
    Luminanz-/Warm-Relationen sind so gebaut, dass die
    Plausibilitaets-Gates im Self-Test ehrlich bestehen.
    """
    _require_pil()
    frames = {}
    # 01 Goldstunde: warmer Himmel, Sonne, dunkler Boden/Silhouetten.
    gold = _vgradient((255, 150, 60), (190, 95, 42), (70, 45, 30))
    d = ImageDraw.Draw(gold)
    d.ellipse([430, 60, 500, 130], fill=(255, 215, 130))
    d.rectangle([0, GAME_H - 90, GAME_W, GAME_H], fill=(55, 38, 28))
    for x in range(20, GAME_W, 90):
        d.rectangle([x, GAME_H - 150, x + 34, GAME_H - 90],
                    fill=(40, 28, 22))
    frames["01_goldstunde"] = gold
    # 02 Sternennacht: dunkel-blau, Sterne, Mond-Halo, helle Punkte.
    night = _vgradient((8, 12, 30), (16, 22, 42), (10, 10, 18))
    d = ImageDraw.Draw(night)
    d.ellipse([520, 40, 552, 72], fill=(230, 235, 245))
    d.ellipse([505, 25, 567, 87], outline=(120, 130, 160))
    for i in range(14):
        x = 25 + (i * 173) % 590
        y = 18 + (i * 67) % 180
        d.point((x, y), fill=(255, 255, 255))
        d.point((x + 1, y), fill=(240, 244, 255))
    for i in range(28):  # Strassenlaternen-Punkte (warm)
        x = 15 + (i * 97) % 610
        y = 300 + (i * 53) % 60
        d.ellipse([x, y, x + 5, y + 5], fill=(255, 190, 90))
    for i in range(24):  # warme Fenster
        x = 30 + (i * 131) % 580
        y = 240 + (i * 71) % 110
        d.rectangle([x, y, x + 7, y + 9], fill=(255, 175, 85))
    d.rectangle([0, GAME_H - 70, GAME_W, GAME_H], fill=(10, 10, 17))
    frames["02_sternennacht"] = night
    # 03 Postkarte: Sternennacht + 24-px-Balken + 1-px-Goldrand.
    post = night.copy()
    d = ImageDraw.Draw(post)
    bar = 24
    d.rectangle([0, 0, GAME_W, bar], fill=(8, 8, 10))
    d.rectangle([0, GAME_H - bar, GAME_W, GAME_H], fill=(8, 8, 10))
    gold_line = (255, 210, 90)
    d.line([(0, bar), (GAME_W - 1, bar)], fill=gold_line)
    d.line([(0, GAME_H - bar - 1), (GAME_W - 1, GAME_H - bar - 1)],
           fill=gold_line)
    d.line([(0, bar), (0, GAME_H - bar - 1)], fill=gold_line)
    d.line([(GAME_W - 1, bar), (GAME_W - 1, GAME_H - bar - 1)],
           fill=gold_line)
    frames["03_postkarte"] = post
    # 04 Regenabend: kalt-grau, Regenstreifen, helle Pfuetzen.
    rain = _vgradient((32, 40, 54), (45, 52, 64), (38, 44, 54))
    d = ImageDraw.Draw(rain)
    for i in range(160):
        x = (i * 113) % GAME_W
        y = (i * 197) % (GAME_H - 40)
        d.line([(x, y), (x - 3, y + 14)], fill=(150, 175, 200))
    for i in range(10):
        x = 30 + (i * 149) % 540
        y = 330 + (i * 37) % 80
        d.ellipse([x, y, x + 70, y + 14], fill=(95, 115, 135))
    frames["04_regenabend"] = rain
    return frames


HEADER_H = 54
LABEL_H = 34


def contact_sheet_size():
    """(Breite, Hoehe) des 2x2-Kontaktbogens inkl. Header + Labels."""
    return (GAME_W * 2, HEADER_H + 2 * (GAME_H + LABEL_H))


def _sheet_font():
    try:
        return ImageFont.load_default(size=14)
    except Exception:
        return ImageFont.load_default()


def fmt_cell_label(name, stats=None):
    """Label einer Zelle: Preset-Label plus optional Metriken."""
    spec = SHOT_BY_FILE.get(name, {})
    text = spec.get("label", name)
    if stats:
        lum = stats.get("mean_luminance")
        warm = stats.get("warm_index")
        nb = stats.get("nonblack_pct")
        extra = []
        if lum is not None:
            extra.append("lum=%.1f" % lum)
        if warm is not None:
            extra.append("warm=%+.2f" % warm)
        if nb is not None:
            extra.append("nonblack=%.1f%%" % nb)
        if extra:
            text = text + " | " + " ".join(extra)
    return text


def make_contact_sheet(named_images, label_for=None, out_path=None,
                       iso_name="", title=SHEET_TITLE):
    """2x2-Blatt mit dunklem Header-Balken (Titel + ISO) + Labels.

    Reihenfolge: SHOT_NAMES (soweit vorhanden), sonst die
    Schluessel-Reihenfolge. label_for: None (Preset-Labels),
    Callable name->str oder Dict name->str.
    """
    _require_pil()
    if len(named_images) != 4:
        raise ValueError("genau 4 Bilder erwartet, bekommen: %s"
                         % sorted(named_images.keys()))
    ordered = [n for n in SHOT_NAMES if n in named_images]
    if len(ordered) != 4:
        ordered = list(named_images.keys())
    sheet = Image.new("RGB", contact_sheet_size(), (0, 0, 0))
    draw = ImageDraw.Draw(sheet)
    font = _sheet_font()
    draw.rectangle([0, 0, GAME_W * 2 - 1, HEADER_H - 1], fill=(16, 16, 22))
    draw.text((12, 6), title, fill=(255, 220, 140), font=font)
    iso_text = ("ISO: %s" % iso_name) if iso_name else "ISO: (unbekannt)"
    draw.text((12, 30), iso_text[:150], fill=(200, 200, 215), font=font)
    for idx, name in enumerate(ordered):
        col, row = idx % 2, idx // 2
        x0 = col * GAME_W
        y0 = HEADER_H + row * (GAME_H + LABEL_H)
        sheet.paste(crop_game_area(named_images[name]), (x0, y0))
        draw.rectangle([x0, y0 + GAME_H, x0 + GAME_W - 1,
                        y0 + GAME_H + LABEL_H - 1], fill=(20, 20, 20))
        if label_for is None:
            label = fmt_cell_label(name)
        elif callable(label_for):
            label = label_for(name)
        else:
            label = label_for.get(name, fmt_cell_label(name))
        draw.text((x0 + 8, y0 + GAME_H + 9), label,
                  fill=(255, 255, 120), font=font)
    if out_path:
        sheet.save(out_path)
    return sheet


def make_night_contact_sheet(named_images, iso_name, out_path=None,
                             metrics=None):
    """Kontaktbogen mit Preset-Labels und Metriken (Live + Self-Test)."""
    metrics = metrics or {}

    def _label(name):
        return fmt_cell_label(name, metrics.get(name))

    return make_contact_sheet(named_images, label_for=_label,
                              out_path=out_path, iso_name=iso_name)


# ---------------------------------------------------------------- Pruefung
def _lt(a, b):
    """a < b oder None, wenn ein Wert fehlt (nie mit None vergleichen)."""
    if a is None or b is None:
        return None
    return a < b


def _gt(a, b):
    if a is None or b is None:
        return None
    return a > b


def luminance_plausibility(images, nonblack_min=NONBLACK_MIN):
    """Luminanz-/Farbtemperatur-Plausibilitaet der 4 Nacht-Shots.

    images: {shot: {mean_luminance, warm_index, nonblack_pct}}.
    Geprueft wird: Sternennacht dunkler als Goldstunde, Goldstunde
    waermer als Sternennacht und warm (R>B), kein Voll-Schwarz-
    Frame (jede Szene nonblack >= nonblack_min, Default 15 %).
    Fehlende Werte ergeben None (im Gate ein FAIL, kein Crash).
    """
    gold = images.get("01_goldstunde") or {}
    stern = images.get("02_sternennacht") or {}
    rain = images.get("04_regenabend") or {}

    def _all_nonblack_ok():
        vals = []
        for name in SHOT_NAMES:
            st = images.get(name) or {}
            nb = st.get("nonblack_pct")
            if nb is None:
                return None
            vals.append(nb >= nonblack_min)
        return all(vals) if vals else None

    return {
        "goldstunde_mean_luminance": gold.get("mean_luminance"),
        "sternennacht_mean_luminance": stern.get("mean_luminance"),
        "regenabend_mean_luminance": rain.get("mean_luminance"),
        "goldstunde_warm_index": gold.get("warm_index"),
        "sternennacht_warm_index": stern.get("warm_index"),
        "regenabend_warm_index": rain.get("warm_index"),
        "sternennacht_darker_than_goldstunde": _lt(
            stern.get("mean_luminance"), gold.get("mean_luminance")),
        "goldstunde_warmer_than_sternennacht": _gt(
            gold.get("warm_index"), stern.get("warm_index")),
        "goldstunde_warm_positive": _gt(gold.get("warm_index"), 0.0),
        "no_full_black_frame": _all_nonblack_ok(),
        "nonblack_min_pct": nonblack_min,
    }


def evaluate_night(boot_s, frame_stats, images,
                   boot_limit_s=BOOT_LIMIT_S, nonblack_min=NONBLACK_MIN,
                   steady_median_max_ms=STEADY_MEDIAN_LIMIT_MS,
                   steady_max_max_ms=STEADY_MAX_LIMIT_MS,
                   frame0_warn_ms=FRAME0_WARN_MS, photo_log=None):
    """Alle Nacht-Gates auswerten. Rueckgabe (passed, checks).

    checks: Liste von {name, pass, detail, warn_only}. Fehlende
    Werte (None) sind immer FAIL. Enthaelt die Vorlage-Gates
    (Boot, nonblack, kein Popup, dropped/pkdrop, Steady-State,
    frame0 nur Warnung) plus die Nacht-Plausibilitaet und optional
    die Foto-Log-Gates (photo_log aus parse_photo_log; None = aus).
    """
    checks = []
    frame_stats = frame_stats or {}

    def add(name, ok, detail, warn_only=False):
        checks.append({"name": name, "pass": bool(ok), "detail": detail,
                       "warn_only": bool(warn_only)})

    if boot_s is None:
        add("boot_time", False,
            "keine Zeit ELF executing -> frame 0 messbar")
    else:
        add("boot_time", boot_s <= boot_limit_s,
            "boot_s=%.2f limit=%.1fs" % (boot_s, boot_limit_s))
    for name in SHOT_NAMES:
        st = images.get(name) or {}
        nb = st.get("nonblack_pct")
        add("nonblack_" + name,
            nb is not None and nb >= nonblack_min,
            "nonblack=%s min=%.1f%%" % (nb, nonblack_min))
        add("no_popup_" + name, st.get("popup") is False,
            "popup=%s" % st.get("popup"))
    dropped = frame_stats.get("dropped_max")
    add("dropped_zero", dropped == 0, "dropped_max=%s" % dropped)
    pkdrop = frame_stats.get("pkdrop_sum")
    add("pkdrop_zero", pkdrop == 0, "pkdrop_sum=%s" % pkdrop)
    steady_med = frame_stats.get("ms_tot_steady_median")
    steady_max = frame_stats.get("ms_tot_steady_max")
    add("ms_tot_steady_range",
        steady_med is not None and steady_max is not None
        and steady_med <= steady_median_max_ms
        and steady_max <= steady_max_max_ms,
        "steady_median_ms=%s limit=%.1f steady_max_ms=%s limit=%.1f "
        "frame0_ms=%s" % (steady_med, steady_median_max_ms,
                          steady_max, steady_max_max_ms,
                          frame_stats.get("frame0_ms")))
    frame0_ms = frame_stats.get("frame0_ms")
    add("frame0_ms_warn",
        frame0_ms is None or frame0_ms <= frame0_warn_ms,
        "frame0_ms=%s warn_ab=%.1fms (nur Warnung)" % (frame0_ms,
                                                       frame0_warn_ms),
        warn_only=True)
    plaus = luminance_plausibility(images, nonblack_min)
    add("night_darker_than_gold",
        plaus["sternennacht_darker_than_goldstunde"] is True,
        "sternennacht_lum=%s goldstunde_lum=%s"
        % (plaus["sternennacht_mean_luminance"],
           plaus["goldstunde_mean_luminance"]))
    add("gold_warmer_than_night",
        plaus["goldstunde_warmer_than_sternennacht"] is True,
        "gold_warm=%s stern_warm=%s"
        % (plaus["goldstunde_warm_index"],
           plaus["sternennacht_warm_index"]))
    add("gold_warm_positive",
        plaus["goldstunde_warm_positive"] is True,
        "goldstunde_warm=%s (R>B gefordert)"
        % plaus["goldstunde_warm_index"])
    add("no_full_black_frame",
        plaus["no_full_black_frame"] is True,
        "alle Szenen nonblack >= %.1f%%" % nonblack_min)
    if photo_log is not None:
        for key in ("goldstunde", "sternennacht", "postkarte",
                    "regenabend"):
            add("photo_log_" + key, photo_log.get(key) is True,
                "lights_seen=%s frames_seen=%s"
                % (photo_log.get("lights_seen"),
                   photo_log.get("frames_seen")))
    passed = all(c["pass"] for c in checks if not c.get("warn_only"))
    return passed, checks


# ---------------------------------------------------------- Pad-Planer
def parse_walk_sequence(text):
    """Makro-Text -> Pad-Namen. Leer/None = Sued (LSTICK_DOWN)."""
    if text is None or not str(text).strip():
        return ["LSTICK_DOWN"]
    names = [p.strip().upper() for p in str(text).split(",")]
    names = [n for n in names if n]
    if not names:
        return ["LSTICK_DOWN"]
    for n in names:
        if n not in DEFAULT_PAD_KEYS:
            raise ValueError("unbekannte Pad-Taste im Walk-Makro: %s" % n)
    return names


def parse_outdoor_macro(text):
    """Aussen-Makro-Text -> [(Pad-Name, Sekunden), ...].

    Format: "NAME:SEK,..." (Sekunden optional, Default 1.0;
    Namen wie in DEFAULT_PAD_KEYS, Gross-/Kleinschreibung egal,
    leere Segmente zwischen Kommas werden ueberlesen).
    None/leer = Default DEFAULT_OUTDOOR_MACRO (wt-147
    Tuer-Sequenz fuer 3dc39e2). Unbekannte Namen,
    Sekunden <= 0 oder > 30 und Formatfehler: ValueError.
    """
    if text is None or not str(text).strip():
        text = DEFAULT_OUTDOOR_MACRO
    steps = []
    for part in str(text).split(","):
        part = part.strip()
        if not part:
            continue
        name, sep, secs = part.partition(":")
        name = name.strip().upper()
        if name not in DEFAULT_PAD_KEYS:
            raise ValueError(
                "unbekannte Pad-Taste im Aussen-Makro: %s" % name)
        if sep:
            try:
                secs_f = float(secs.strip())
            except ValueError:
                raise ValueError(
                    "ungueltige Sekunden im Aussen-Makro: %r" % part)
        else:
            secs_f = 1.0
        if not (0.0 < secs_f <= 30.0):
            raise ValueError(
                "Sekunden ausserhalb (0,30] im Aussen-Makro: %r" % part)
        steps.append((name, secs_f))
    if not steps:
        raise ValueError("leeres Aussen-Makro")
    return steps


def build_pad_plan(outdoor_walk_sec=DEFAULT_OUTDOOR_WALK_SEC,
                   walk_sequence=None, outdoor_macro=None):
    """Xdotool/Pad-Sequenz als Schrittliste (tap/hold/sleep/shot).

    Ablauf: CROSS (Hauptmenue -> In-Game), nach draussen laufen,
    R3+R3 Fotomodus AN (Preset LIVE, Rahmen REIN; PHOTO_ENTER_R3_TAPS
    wegen Kamera-Paritaet), R1 -> GOLDSTUNDE
    (Shot 01), R1 -> STERNENNACHT (Shot 02), SQUARE -> POSTKARTE
    (Shot 03), R1+R1 -> MITTAG -> REGENABEND (Shot 04), R3 aus
    (stellt Uhr/Wetter wieder her). Start/Select sind in der
    INI-Belegung enthalten, werden hier nicht getippt.

    Nach draussen (wt-147): ohne --walk-sequence gilt das
    getimtete Tuer-Makro outdoor_macro (Default
    DEFAULT_OUTDOOR_MACRO, identisch zu qa_iso_visual_proof.py).
    Mit explizitem walk_sequence bleibt der Legacy-Pfad aktiv
    (Namen gleichmaessig ueber outdoor_walk_sec verteilt).
    """
    steps = [("tap", "CROSS"), ("sleep", 3.0)]
    if walk_sequence is not None:
        keys = parse_walk_sequence(walk_sequence)
        per_key = float(outdoor_walk_sec) / len(keys)
        for key in keys:
            steps.append(("hold", key, round(per_key, 3)))
    else:
        for pad_name, secs in parse_outdoor_macro(outdoor_macro):
            steps.append(("hold", pad_name, round(secs, 3)))
    steps += [("sleep", 1.0)]
    for _ in range(PHOTO_ENTER_R3_TAPS):
        steps.append(("tap", "R3"))
        steps.append(("sleep", 0.8))
    steps += [
        ("tap", "R1"), ("sleep", 0.8),
        ("shot", "01_goldstunde"),
        ("tap", "R1"), ("sleep", 0.8),
        ("shot", "02_sternennacht"),
        ("tap", "SQUARE"), ("sleep", 0.6),
        ("shot", "03_postkarte"),
        ("tap", "R1"), ("sleep", 0.4),
        ("tap", "R1"), ("sleep", 0.8),
        ("shot", "04_regenabend"),
        ("tap", "R3"),
    ]
    return steps


def planned_sequence_lines(outdoor_walk_sec=DEFAULT_OUTDOOR_WALK_SEC,
                           walk_sequence=None, outdoor_macro=None):
    """Lesbare Plan-Zeilen fuer Report/JSON (aus build_pad_plan)."""
    lines = ["wait ELF executing -> frame 0 (boot_s, limit 4.0s; "
             "elf_load_to_frame0_s informativ)"]
    for step in build_pad_plan(outdoor_walk_sec, walk_sequence,
                               outdoor_macro):
        if step[0] == "tap":
            lines.append("tap %s" % step[1])
        elif step[0] == "hold":
            lines.append("hold %s %.1fs (nach draussen)" % (step[1], step[2]))
        elif step[0] == "shot":
            spec = SHOT_BY_FILE.get(step[1], {})
            lines.append("%s.png (%s)" % (step[1], spec.get("label", "")))
    lines.append("contact sheet 2x2 + gates (nonblack>=15, kein Popup, "
                 "dropped=0, pkdrop=0, steady_median<=20.5ms, "
                 "steady_max<=21.5ms; Sternennacht dunkler als "
                 "Goldstunde, Goldstunde waermer, kein Voll-Schwarz)")
    return lines


def validate_pad_plan(plan):
    """Simuliert die Fotomodus-Paritaet von main_ps2.cpp ueber dem Plan.

    Spawn: thirdPerson=true, Foto aus, Preset LIVE (0), Rahmen REIN
    (0). R3-Tap schaltet thirdPerson um; landet der Umschalt auf
    true, ist der Fotomodus AN (ppOnEnter: Preset/Rahmen zurueck auf
    0), sonst AUS (ppOnExit). R1/L1/SQUARE wirken nur im Fotomodus
    (ppStepInput, Indizes wie PpLightPreset/PpFrameMode).
    Rueckgabe: Liste von Problemen; leer = der Plan erreicht an
    jedem Shot das in SHOT_SPECS vorgesehene Preset/Rahmen-Paar bei
    eingeschaltetem Fotomodus.
    """
    problems = []
    third_person = True
    photo_on = False
    preset = 0
    frame = 0
    shot_state = {}
    for step in plan:
        if step[0] == "tap":
            name = step[1]
            if name == "R3":
                third_person = not third_person
                photo_on = third_person
                preset = 0
                frame = 0
            elif photo_on and name == "R1":
                preset = (preset + 1) % len(LIGHT_PRESET_NAMES)
            elif photo_on and name == "L1":
                preset = (preset - 1) % len(LIGHT_PRESET_NAMES)
            elif photo_on and name == "SQUARE":
                frame = (frame + 1) % len(FRAME_MODE_NAMES)
        elif step[0] == "shot":
            shot_state[step[1]] = (preset, frame, photo_on)
    for spec in SHOT_SPECS:
        want_frame = FRAME_MODE_NAMES.index(spec["frame"])
        got = shot_state.get(spec["file"])
        if got is None:
            problems.append("%s: kein shot-Schritt im Plan"
                            % spec["file"])
        elif not got[2]:
            problems.append("%s: Fotomodus aus (R3-Paritaet)"
                            % spec["file"])
        elif got[0] != spec["preset"] or got[1] != want_frame:
            problems.append(
                "%s: preset=%d frame=%d, erwartet preset=%d frame=%d"
                % (spec["file"], got[0], got[1], spec["preset"],
                   want_frame))
    return problems


# ---------------------------------------------------------- isoliertes HOME
# Cleanup-Vertrag (298-qa-clean): prepare_isolated_home() markiert nur
# ein in diesem Aufruf frisch angelegtes pcsx2-qa-<pid> als eigen
# (Marker-Datei mit PID + Zufalls-Token plus Prozess-Registry).
# cleanup_isolated_home() entfernt ausschliesslich ein so markiertes
# Verzeichnis, nur wenn der eigene Emulator nachweislich beendet ist
# (proc.poll() is not None; proc=None heisst: in diesem Lauf wurde
# gar kein Emulator gestartet, z. B. --dry-run/--self-test).
# Vorab vorhandene/fremde Verzeichnisse, Symlinks und das --out-dir
# (preserve_dirs) werden niemals entfernt. Belege liegen im
# --out-dir und werden vor dem Cleanup dorthin kopiert/geschrieben.
QA_CLEANUP_MARKER = ".asylheim-qa-cleanup.json"
QA_CLEANUP_TOOL = "qa_iso_night_proof"
_QA_HOME_OWNERS = {}
_QA_HOME_RE = re.compile(r"^pcsx2-qa-\d+$")


def _qa_home_key(home):
    return os.path.realpath(os.path.abspath(home))


def _write_qa_home_marker(base, pid, token):
    path = os.path.join(base, QA_CLEANUP_MARKER)
    tmp_path = path + ".tmp-%d" % os.getpid()
    with open(tmp_path, "w") as fh:
        json.dump({"pid": pid, "token": token,
                   "tool": QA_CLEANUP_TOOL}, fh)
    os.replace(tmp_path, path)


def _read_qa_home_marker(base):
    try:
        with open(os.path.join(base, QA_CLEANUP_MARKER)) as fh:
            data = json.load(fh)
    except (OSError, ValueError):
        return None
    return data if isinstance(data, dict) else None


def _proc_has_exited(proc):
    """True nur bei sicher beenditem eigenen Prozess (fail-closed)."""
    if proc is None:
        return True
    poll = getattr(proc, "poll", None)
    if not callable(poll):
        return False
    try:
        return poll() is not None
    except Exception:
        return False


def cleanup_isolated_home(home, proc=None, preserve_dirs=(), keep=False,
                          temp_root=None):
    """Entfernt nur das in diesem Prozess frisch angelegte HOME.

    Rueckgabe (fuer qa_result.json/Logs): "removed",
    "kept:<grund>", "skipped:<grund>" oder "failed:<fehler>".
    Niemals entfernt werden: fremde/vorab vorhandene Verzeichnisse
    (kein Registry-Eintrag bzw. owned=False), Verzeichnisse mit
    laufendem eigenem Emulator, Symlinks, Nicht-pcsx2-qa-Pfade
    ausserhalb des Temp-Wurzelverzeichnisses und preserve_dirs
    (das --out-dir mit den Belegen).
    """
    if keep:
        return "kept:keep_requested"
    if not home:
        return "skipped:no_home"
    home_abs = os.path.abspath(home)
    root = os.path.realpath(temp_root or tempfile.gettempdir())
    home_real = os.path.realpath(home_abs)
    if (os.path.dirname(home_real) != root
            or not _QA_HOME_RE.match(os.path.basename(home_real))):
        return "skipped:not_isolated_home"
    for keep_dir in preserve_dirs or ():
        if keep_dir and home_real == _qa_home_key(keep_dir):
            return "skipped:evidence_dir"
    if os.path.islink(home_abs):
        return "skipped:symlink"
    record = _QA_HOME_OWNERS.get(_qa_home_key(home_abs))
    if record is None:
        return "skipped:not_owned"
    if not record.get("owned"):
        return "skipped:pre_existing"
    if not _proc_has_exited(proc):
        return "skipped:emulator_running"
    marker = _read_qa_home_marker(home_abs)
    if (not marker or marker.get("token") != record.get("token")
            or marker.get("pid") != record.get("pid")):
        return "skipped:marker_mismatch"
    if os.path.islink(home_abs):
        return "skipped:symlink"
    try:
        shutil.rmtree(home_abs)
    except OSError as exc:
        return "failed:%s" % exc
    _QA_HOME_OWNERS.pop(_qa_home_key(home_abs), None)
    return "removed"


def prepare_isolated_home(pid, ini_template, bios_dir):
    """HOME unter <tmp>/pcsx2-qa-<pid> anlegen (BIOS + gepatchte INI).

    Nur ein in diesem Aufruf frisch angelegtes Verzeichnis wird als
    eigen markiert (Marker + Registry). Ein bereits vorhandenes
    Verzeichnis wird wie bisher wiederverwendet, aber nicht als
    eigen registriert - der spaetere Cleanup entfernt es nicht.
    """
    base = os.path.join(tempfile.gettempdir(), "pcsx2-qa-%d" % pid)
    existed_before = os.path.lexists(base)
    ini_dir = os.path.join(base, ".config", "PCSX2", "inis")
    bios_dst = os.path.join(base, ".config", "PCSX2", "bios")
    log_dir = os.path.join(base, ".config", "PCSX2", "logs")
    os.makedirs(ini_dir, exist_ok=True)
    os.makedirs(log_dir, exist_ok=True)
    if existed_before:
        _QA_HOME_OWNERS[_qa_home_key(base)] = {
            "owned": False, "token": "", "pid": pid}
    else:
        token = uuid.uuid4().hex
        try:
            _write_qa_home_marker(base, pid, token)
        except OSError:
            token = ""
        _QA_HOME_OWNERS[_qa_home_key(base)] = {
            "owned": bool(token), "token": token, "pid": pid}
    ini_dst = os.path.join(ini_dir, "PCSX2.ini")
    if ini_template and os.path.isfile(ini_template):
        with open(ini_template, errors="replace") as fh:
            text = fh.read()
    else:
        text = ""
    with open(ini_dst, "w") as fh:
        fh.write(patch_ini_text(text))
    if bios_dir and os.path.isdir(bios_dir) and os.listdir(bios_dir):
        shutil.copytree(bios_dir, bios_dst, dirs_exist_ok=True)
    else:
        os.makedirs(bios_dst, exist_ok=True)
    return base


def emulog_path(home):
    return os.path.join(home, ".config", "PCSX2", "logs", "emulog.txt")


def read_emulog(home, tail_bytes=4 * 1024 * 1024):
    path = emulog_path(home)
    try:
        with open(path, "rb") as fh:
            fh.seek(0, os.SEEK_END)
            size = fh.tell()
            fh.seek(max(0, size - tail_bytes))
            return fh.read().decode(errors="replace").replace("\x00", "")
    except OSError:
        return ""


def _display_parts(display):
    """':93' / '93' / 'localhost:93' -> (xvfb_arg, dispnum, env_display).

    Display-Erkennung wie in der Vorlage; Default ist :93.
    """
    text = str(display).strip()
    m = re.search(r":(\d+)\s*$", text)
    num = int(m.group(1)) if m else 93
    if ":" in text and not text.startswith(":"):
        return ":%d" % num, num, text
    if text.startswith(":"):
        return text, num, text
    return ":%d" % num, num, ":%d" % num


class LiveRun:
    """Xvfb + PCSX2 + xdotool + import. Alles im finally beendet."""

    def __init__(self, args, home, pad_keys):
        self.args = args
        self.home = home
        self.keys = pad_keys
        self.xvfb_arg, self.dispnum, self.env_display = _display_parts(
            args.display)
        self.env = {}
        self.xvfb = None
        self.proc = None
        self.stdout_fh = None
        self.held = set()
        self.obs_elf = None
        self.obs_executing = None
        self.obs_frame0 = None
        self.t_start = None

    def say(self, *a):
        print(*a, flush=True)

    def build_env(self):
        env = dict(os.environ)
        env.update({
            "HOME": self.home,
            "DISPLAY": self.env_display,
            "QT_QPA_PLATFORM": "xcb",
            "LIBGL_ALWAYS_SOFTWARE": "1",
            "DBUS_SESSION_BUS_ADDRESS": "unix:path=/tmp/dbus-none",
            "SDL_AUDIODRIVER": "dummy",
        })
        if os.path.isdir("/tmp/squashfs-root/usr/lib"):
            env["LD_LIBRARY_PATH"] = "/tmp/squashfs-root/usr/lib"
            env["QT_PLUGIN_PATH"] = (
                "/tmp/squashfs-root/usr/lib/qt6/plugins")
        env["VK_ICD_FILENAMES"] = "/usr/share/vulkan/icd.d/lvp_icd.json"
        if os.path.exists("/tmp/fakeudev.so"):
            env["LD_PRELOAD"] = "/tmp/fakeudev.so"
        self.env = env
        return env

    def start(self):
        self.build_env()
        for stale in ("/tmp/.X%d-lock" % self.dispnum,
                      "/tmp/.X11-unix/X%d" % self.dispnum):
            try:
                os.unlink(stale)
            except OSError:
                pass
        self.xvfb = subprocess.Popen(
            ["Xvfb", self.xvfb_arg, "-screen", "0", "800x600x24", "-ac"],
            stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        time.sleep(2)
        self.stdout_fh = open(os.path.join(self.args.out_dir,
                                           "pcsx2-stdout.log"), "wb")
        cwd = "/tmp/squashfs-root" if os.path.isdir(
            "/tmp/squashfs-root") else self.home
        self.t_start = time.monotonic()
        pcsx2 = getattr(self.args, "pcsx2_bin", None) or DEFAULT_PCSX2
        self.proc = subprocess.Popen(
            [pcsx2, "-batch", "-fastboot", self.args.iso],
            stdout=self.stdout_fh, stderr=subprocess.STDOUT,
            env=self.env, cwd=cwd, start_new_session=True)
        self.say("START pcsx2 pid=%d xvfb pid=%d display=%s home=%s"
                 % (self.proc.pid, self.xvfb.pid, self.env_display,
                    self.home))

    def cleanup(self):
        try:
            self.release_all()
        except Exception:
            pass
        if self.proc is not None and self.proc.poll() is None:
            try:
                os.killpg(self.proc.pid, 15)
            except (ProcessLookupError, PermissionError, OSError):
                self.proc.terminate()
            try:
                self.proc.wait(timeout=10)
            except subprocess.TimeoutExpired:
                try:
                    os.killpg(self.proc.pid, 9)
                except (ProcessLookupError, PermissionError, OSError):
                    self.proc.kill()
                try:
                    self.proc.wait(timeout=10)
                except subprocess.TimeoutExpired:
                    # Nicht weiter eskalieren: cleanup_isolated_home()
                    # prueft poll() erneut und behaelt das HOME im
                    # Zweifel (fail-closed), statt es zu loeschen.
                    pass
        if self.stdout_fh is not None:
            try:
                self.stdout_fh.close()
            except Exception:
                pass
        if self.xvfb is not None:
            self.xvfb.terminate()
            try:
                self.xvfb.wait(timeout=5)
            except Exception:
                self.xvfb.kill()
        for stale in ("/tmp/.X%d-lock" % self.dispnum,
                      "/tmp/.X11-unix/X%d" % self.dispnum):
            try:
                os.unlink(stale)
            except OSError:
                pass

    # ---------------- xdotool / Screenshot ----------------
    def xd(self, *argv):
        try:
            r = subprocess.run(["xdotool"] + list(argv), env=self.env,
                               capture_output=True, text=True, timeout=10)
            return r.stdout or ""
        except Exception:
            return ""

    @staticmethod
    def _is_game_window_name(nm):
        nm = nm.strip().lower()
        return ("pcsx2" in nm or "sles" in nm or "poc_ps2" in nm
                or "[" in nm)

    def _game_window_ids(self):
        out = self.xd("search", "--onlyvisible", ".")
        ids = []
        for w in out.split():
            if not w.isdigit():
                continue
            if self._is_game_window_name(self.xd("getwindowname", w)):
                ids.append(w)
        return ids

    def game_window_rect(self):
        """Echtes Spielfenster-Rechteck (x,y,w,h) im Root-Bild oder None.

        Nur Fenster des eigenen Emulators (Namensfilter in
        _game_window_ids) kommen in Frage; ohne eigenes Fenster
        bleibt der Rueckgabewert None und der Aufrufer behaelt das
        Root-Bild unveraendert (Fallback ohne fremde Fenster).
        """
        rects = []
        for w in self._game_window_ids():
            rect = parse_window_geometry(
                self.xd("getwindowgeometry", "--shell", w))
            if rect is not None:
                rects.append(rect)
        return pick_window_rect(rects)

    def focus_game(self):
        for w in self._game_window_ids():
            self.xd("windowfocus", "--sync", w)
            self.xd("windowactivate", "--sync", w)
        time.sleep(0.25)

    def key_down(self, xdotool_key):
        self.xd("keydown", xdotool_key)
        self.held.add(xdotool_key)

    def key_up(self, xdotool_key):
        self.xd("keyup", xdotool_key)
        self.held.discard(xdotool_key)

    def release_all(self):
        for k in list(self.held):
            self.xd("keyup", k)
        self.held.clear()

    def tap_pad(self, pad_name, hold=0.35):
        key = self.keys[pad_name]
        self.focus_game()
        self.key_down(key)
        time.sleep(hold)
        self.key_up(key)
        self.say("TAP %s (%s)" % (pad_name, key))

    def hold_pad(self, pad_name, secs):
        key = self.keys[pad_name]
        self.focus_game()
        self.key_down(key)
        time.sleep(secs)
        self.key_up(key)
        self.say("HOLD %s (%s) %.1fs" % (pad_name, key, secs))

    def shot(self, name):
        path = os.path.join(self.args.out_dir, name + ".png")
        try:
            r = subprocess.run(
                ["import", "-window", "root", "-silent", path],
                env=self.env, stdout=subprocess.DEVNULL,
                stderr=subprocess.DEVNULL, timeout=20)
            ok = r.returncode == 0 and os.path.getsize(path) > 1000
        except Exception as exc:
            self.say("SHOT %s failed %r" % (name, exc))
            ok = False
        if ok:
            # 319-nightcrop (Korrektur aus 306-menu): Root-Bild auf
            # das echte Spielfenster des eigenen Emulators
            # zuschneiden statt blind zu zentrieren (s. o. bei
            # extract_game_area). Das unbeschnittene Root-Bild
            # bleibt als <name>_full.png erhalten; ohne Fenster-
            # geometrie/Pillow bleibt das Root-Bild unveraendert
            # und der alte Zentrumszuschnitt in
            # analyze_images_night als Fallback bestehen.
            rect = self.game_window_rect()
            extracted = None
            if rect is not None:
                try:
                    with Image.open(path) as img:
                        img.load()
                        extracted = extract_game_area(img, rect)
                        if extracted is not None:
                            img.save(os.path.join(
                                self.args.out_dir, name + "_full.png"))
                    if extracted is not None:
                        extracted.save(path)
                except Exception as exc:
                    self.say("SHOT %s window-extract failed %r"
                             % (name, exc))
                    extracted = None
            self.say("SHOT %s.png ok=%s window_rect=%s extracted=%s"
                     % (name, ok, rect, extracted is not None))
        else:
            self.say("SHOT %s.png ok=%s" % (name, ok))
        return ok

    # ---------------- Ablauf ----------------
    def wait_boot(self, timeout_s):
        deadline = time.monotonic() + timeout_s
        while time.monotonic() < deadline:
            text = read_emulog(self.home)
            now = time.monotonic() - self.t_start
            if self.obs_elf is None and ELF_MARKER in text:
                self.obs_elf = now
                self.say("OBS elf_cdrom0 at %.2fs" % now)
            if self.obs_executing is None and ELF_EXEC_RE.search(text):
                self.obs_executing = now
                self.say("OBS elf_executing at %.2fs boot_from=executing"
                         % now)
            if self.obs_frame0 is None and re.search(r"\bframe 0\b", text):
                self.obs_frame0 = now
                self.say("OBS frame0 at %.2fs" % now)
                return True
            if self.proc.poll() is not None:
                self.say("PROC_ENDED rc=%s" % self.proc.poll())
                return self.obs_frame0 is not None
            time.sleep(0.2)
        return self.obs_frame0 is not None

    def execute_step(self, step):
        kind = step[0]
        if kind == "tap":
            self.tap_pad(step[1])
        elif kind == "hold":
            self.hold_pad(step[1], step[2])
        elif kind == "sleep":
            time.sleep(step[1])
        elif kind == "shot":
            self.shot(step[1])
        else:
            raise ValueError("unbekannter Plan-Schritt: %r" % (step,))

    def run_sequence(self):
        ok = self.wait_boot(self.args.boot_timeout_s)
        time.sleep(2.0)
        plan = build_pad_plan(
            self.args.outdoor_walk_sec, self.args.walk_sequence,
            getattr(self.args, "outdoor_macro",
                    DEFAULT_OUTDOOR_MACRO))
        for step in plan:
            self.execute_step(step)
        return ok


# ---------------------------------------------------------------- Auswertung
def analyze_images_night(out_dir, do_crop=True):
    """4 PNGs laden, optional zuschneiden, Metriken pro Bild rechnen.

    Rueckgabe (stats, loaded). stats je Shot: image_metrics plus
    popup/present/size. Fehlende Dateien: alle Werte None.
    """
    _require_pil()
    stats = {}
    loaded = {}
    for name in SHOT_NAMES:
        path = os.path.join(out_dir, name + ".png")
        if not os.path.isfile(path):
            stats[name] = {"nonblack_pct": None, "popup": None,
                           "present": False, "mean_luminance": None,
                           "warm_index": None, "mean_r": None,
                           "mean_g": None, "mean_b": None}
            continue
        img = Image.open(path)
        img.load()
        if do_crop:
            cropped = crop_game_area(img)
            if cropped.size != img.size:
                full_path = os.path.join(out_dir, name + "_full.png")
                img.save(full_path)
                cropped.save(path)
            img = cropped
        loaded[name] = img
        st = image_metrics(img)
        st["popup"] = popup_detected(img)
        st["present"] = True
        st["size"] = list(img.size)
        stats[name] = st
    return stats, loaded


def write_json(path, obj):
    with open(path, "w") as fh:
        json.dump(obj, fh, indent=2, sort_keys=True)
        fh.write("\n")
    return path


def write_result(out_dir, result):
    """qa_result.json (Kompatibilitaet zur Vorlage)."""
    return write_json(os.path.join(out_dir, "qa_result.json"), result)


def write_report(out_dir, result):
    """qa_night_report.json (Nacht-Report inkl. Luminanz-Pruefung)."""
    return write_json(os.path.join(out_dir, REPORT_NAME), result)


def emit(result):
    """Verdict-Zeile + kompaktes JSON auf stdout."""
    verdict = result.get("verdict", "FAIL")
    print("QA_NIGHT_" + verdict, flush=True)
    print("QA_JSON " + json.dumps(result, separators=(",", ":"),
                                   sort_keys=True), flush=True)


def _empty_images():
    return {n: {"nonblack_pct": None, "popup": None, "present": False,
                "mean_luminance": None, "warm_index": None,
                "mean_r": None, "mean_g": None, "mean_b": None}
            for n in SHOT_NAMES}


def _shots_meta():
    out = []
    for spec in SHOT_SPECS:
        p = spec["preset"]
        out.append({
            "file": spec["file"] + ".png",
            "preset": p,
            "preset_name": LIGHT_PRESET_NAMES[p],
            "preset_label": LIGHT_PRESET_LABELS[p],
            "hour": LIGHT_PRESET_HOURS[p],
            "weather": LIGHT_PRESET_WEATHER[p],
            "frame": spec["frame"],
            "label": spec["label"],
            "expect": spec["expect"],
        })
    return out


def _base_result(args, home, pad_keys, mode):
    iso = getattr(args, "iso", None) or ""
    pcsx2 = getattr(args, "pcsx2_bin", None) or DEFAULT_PCSX2
    macro_arg = getattr(args, "outdoor_macro", DEFAULT_OUTDOOR_MACRO)
    plan = build_pad_plan(args.outdoor_walk_sec, args.walk_sequence,
                          macro_arg)
    return {
        "tool": "qa_iso_night_proof",
        "mode": mode,
        "iso": iso,
        "iso_name": os.path.basename(iso) if iso else "self-test-synthetic.iso",
        "out_dir": args.out_dir,
        "isolated_home": home,
        "display": args.display,
        "pcsx2": pcsx2,
        "pcsx2_bin": pcsx2,
        "ini_template": args.ini_template,
        "bios_dir": args.bios_dir,
        "elf_fallback": bool(getattr(args, "elf_fallback", True)),
        "outdoor_walk_sec": args.outdoor_walk_sec,
        "walk_sequence": parse_walk_sequence(args.walk_sequence),
        "outdoor_macro": [list(s) for s in parse_outdoor_macro(
            macro_arg)],
        "outdoor_geometry": dict(OUTDOOR_GEOMETRY),
        "pad_keys": pad_keys,
        "pad_plan": [list(s) for s in plan],
        "planned_sequence": planned_sequence_lines(
            args.outdoor_walk_sec, args.walk_sequence, macro_arg),
        "shots": _shots_meta(),
        "contact_sheet": CONTACT_SHEET_NAME,
        "limits": {"boot_s": args.boot_limit_s,
                   "nonblack_pct": args.nonblack_min,
                   "steady_median_ms": args.steady_median_max_ms,
                   "steady_max_ms": args.steady_max_max_ms,
                   "frame0_warn_ms": FRAME0_WARN_MS},
        "boot_s": None,
        "boot_from": None,
        "elf_load_to_frame0_s": None,
        "executing_to_frame0_s": None,
        "frame_stats": {},
        "steady_state_ms": {"median": None, "max": None, "mean": None,
                            "frame0_ms": None},
        "images": _empty_images(),
        "luminance": luminance_plausibility({}, args.nonblack_min),
        "photo_log": parse_photo_log(""),
        "checks": [],
        "verdict": "FAIL",
    }


def _fill_boot_and_frames(result, boot_times, frame_stats):
    boot_s = boot_times.get("boot_s")

    def _r(v):
        return round(v, 3) if v is not None else None

    result["boot_s"] = _r(boot_s)
    result["boot_from"] = boot_times.get("boot_from")
    result["elf_load_to_frame0_s"] = _r(
        boot_times.get("elf_load_to_frame0_s"))
    result["executing_to_frame0_s"] = _r(
        boot_times.get("executing_to_frame0_s"))
    result["frame_stats"] = frame_stats
    result["steady_state_ms"] = {
        "median": frame_stats.get("ms_tot_steady_median"),
        "max": frame_stats.get("ms_tot_steady_max"),
        "mean": frame_stats.get("ms_tot_steady_mean"),
        "frame0_ms": frame_stats.get("frame0_ms"),
    }
    return boot_s


def _finish(args, result, passed):
    result["verdict"] = "PASS" if passed else "FAIL"
    write_report(args.out_dir, result)
    write_result(args.out_dir, result)
    emit(result)
    return 0 if passed else 1


# ---------------------------------------------------------------- Self-Test
SAMPLE_LOG = (
    "(1.000) ELF Loading: cdrom0:\\SLES_999.99;1\n"
    "(3.000) ELF cdrom0:\\SLES_999.99;1 executing\n"
    "(4.800) frame 0 ms_box=5.00 ms_mesh=20.00 ms_tot=25.00 "
    "dropped=0 pkdrop=0\n"
    "(5.100) frame 1 ms_box=4.00 ms_mesh=12.00 ms_tot=16.00 "
    "dropped=0 pkdrop=0\n"
    "(5.400) frame 2 ms_box=4.10 ms_mesh=12.10 ms_tot=16.20 "
    "dropped=0 pkdrop=0\n"
    "(5.700) frame 3 ms_box=3.90 ms_mesh=11.90 ms_tot=15.80 "
    "dropped=0 pkdrop=0\n"
    "(6.000) frame 4 ms_box=4.00 ms_mesh=12.10 ms_tot=16.10 "
    "dropped=0 pkdrop=0\n"
    "(6.300) photo polish frame=REIN light=GOLDSTUNDE\n"
    "(6.600) photo polish frame=REIN light=STERNENNACHT\n"
    "(6.900) photo polish frame=POSTKARTE light=STERNENNACHT\n"
    "(7.500) photo polish frame=POSTKARTE light=MITTAG\n"
    "(7.900) photo polish frame=POSTKARTE light=REGENABEND\n"
)


def run_self_test(args, home, pad_keys):
    """Ohne PCSX2: synthetische Frames + alle Pruefpfade einmal durch.

    Schreibt die 4 Shot-PNGs, den Kontaktbogen und beide JSONs wie
    ein Live-Lauf (mode=self_test, synthetic=True). Boot/FPS kommen
    aus SAMPLE_LOG ueber dieselben Parser wie im Live-Modus.
    """
    result = _base_result(args, home, pad_keys, mode="self_test")
    result["synthetic"] = True
    frames = make_synthetic_frames()
    for name in SHOT_NAMES:
        frames[name].save(os.path.join(args.out_dir, name + ".png"))
    boot_times = parse_boot_times(
        SAMPLE_LOG, allow_elf_loading=bool(args.elf_fallback))
    boot_s = _fill_boot_and_frames(result, boot_times,
                                   parse_frame_stats(SAMPLE_LOG))
    image_stats, loaded = analyze_images_night(
        args.out_dir, do_crop=not args.no_crop)
    result["images"] = image_stats
    result["luminance"] = luminance_plausibility(
        image_stats, args.nonblack_min)
    if len(loaded) == 4:
        make_night_contact_sheet(
            loaded, result["iso_name"],
            os.path.join(args.out_dir, CONTACT_SHEET_NAME),
            metrics=image_stats)
    plan_problems = validate_pad_plan(build_pad_plan(
        args.outdoor_walk_sec, args.walk_sequence,
        getattr(args, "outdoor_macro", DEFAULT_OUTDOOR_MACRO)))
    passed, checks = evaluate_night(
        boot_s, result["frame_stats"], image_stats,
        boot_limit_s=args.boot_limit_s,
        nonblack_min=args.nonblack_min,
        steady_median_max_ms=args.steady_median_max_ms,
        steady_max_max_ms=args.steady_max_max_ms,
        photo_log=parse_photo_log(SAMPLE_LOG))
    result["photo_log"] = parse_photo_log(SAMPLE_LOG)
    result["checks"] = checks
    passed = passed and not plan_problems
    result["self_test"] = {
        "synthetic_frames": list(SHOT_NAMES),
        "contact_sheet_size": list(contact_sheet_size()),
        "sample_log_boot_from": boot_times.get("boot_from"),
        "pad_plan_problems": plan_problems,
    }
    print("SELFTEST synthetic lum gold=%.1f stern=%.1f regen=%.1f"
          % (image_stats["01_goldstunde"]["mean_luminance"],
             image_stats["02_sternennacht"]["mean_luminance"],
             image_stats["04_regenabend"]["mean_luminance"]), flush=True)
    code = _finish(args, result, passed)
    print("QA_NIGHT_SELF_TEST_OK" if code == 0
          else "QA_NIGHT_SELF_TEST_FAIL", flush=True)
    return code


# ---------------------------------------------------------------- CLI
def build_parser():
    ap = argparse.ArgumentParser(
        description="PS2 Nacht-Proof (Goldstunde/Sternennacht/"
                    "Postkarte/Regenabend, PCSX2 headless)")
    ap.add_argument("--iso", default=None,
                    help="ISO-Pfad (im --self-test optional)")
    ap.add_argument("--out-dir", default="qa_night_out",
                    help="Ausgabeverzeichnis")
    ap.add_argument("--display", default=DEFAULT_DISPLAY,
                    help="Xvfb-Anzeige (:93)")
    ap.add_argument("--pcsx2-bin", "--pcsx2", dest="pcsx2_bin",
                    default=DEFAULT_PCSX2,
                    help="PCSX2-Binary (Alias --pcsx2)")
    ap.add_argument("--ini-template", default=DEFAULT_INI_TEMPLATE)
    ap.add_argument("--bios-dir", default=DEFAULT_BIOS_DIR)
    ap.add_argument("--boot-limit-s", type=float, default=BOOT_LIMIT_S)
    ap.add_argument("--nonblack-min", type=float, default=NONBLACK_MIN,
                    help="Mindest-nonblack %% je Szene (Default 15)")
    ap.add_argument("--steady-median-max-ms", type=float,
                    default=STEADY_MEDIAN_LIMIT_MS,
                    help="Steady-State-median (frame>=1) Obergrenze")
    ap.add_argument("--steady-max-max-ms", type=float,
                    default=STEADY_MAX_LIMIT_MS,
                    help="Steady-State-Maximum (frame>=1) Obergrenze")
    ap.add_argument("--boot-timeout-s", type=float, default=120.0)
    ap.add_argument("--outdoor-walk-sec", type=float,
                    default=DEFAULT_OUTDOOR_WALK_SEC,
                    help="Gehzeit Halle->draussen in s (Default 3.2)")
    ap.add_argument("--walk-sequence", default=None,
                    help="Legacy-Pad-Makro (gleichmaessig ueber "
                         "--outdoor-walk-sec verteilt), z.B. "
                         "LSTICK_DOWN,LSTICK_RIGHT; hat Vorrang "
                         "vor --outdoor-macro")
    ap.add_argument("--outdoor-macro", default=DEFAULT_OUTDOOR_MACRO,
                    help="Getimtetes Aussen-Makro NAME:SEK,... "
                         "(Default wt-147 Tuer-Sequenz fuer "
                         "3dc39e2, identisch zu qa_iso_visual_proof)")
    ap.add_argument("--elf-fallback", dest="elf_fallback",
                    action="store_true", default=True,
                    help="ELF Loading als Boot-Fallback zulassen")
    ap.add_argument("--no-elf-fallback", dest="elf_fallback",
                    action="store_false",
                    help="Boot nur ab ELF executing / Recompiler Reset")
    ap.add_argument("--no-crop", action="store_true",
                    help="keine 640x448-Zuschneidung")
    ap.add_argument("--self-test", action="store_true",
                    help="ohne PCSX2: synthetische Frames + Pruefung")
    ap.add_argument("--dry-run", action="store_true",
                    help="Alias fuer --self-test")
    ap.add_argument("--keep-isolated-home", action="store_true",
                    help="isoliertes pcsx2-qa-<pid>-HOME nach dem Lauf "
                         "behalten (Inspektion statt Cleanup)")
    return ap


def parse_args(argv=None):
    return build_parser().parse_args(argv)


def main(argv=None):
    parser = build_parser()
    args = parser.parse_args(argv)
    self_test = bool(args.self_test or args.dry_run)
    if not self_test and not args.iso:
        parser.error("--iso ist ausserhalb von --self-test erforderlich")
    try:
        parse_walk_sequence(args.walk_sequence)
        parse_outdoor_macro(args.outdoor_macro)
    except ValueError as exc:
        parser.error(str(exc))

    os.makedirs(args.out_dir, exist_ok=True)
    home = prepare_isolated_home(os.getpid(), args.ini_template,
                                 args.bios_dir)
    _live_holder = []

    def _cleanup_home(proc=None):
        live_proc = proc
        if live_proc is None and _live_holder:
            live_proc = _live_holder[0].proc
        status = cleanup_isolated_home(
            home, proc=live_proc, preserve_dirs=(args.out_dir,),
            keep=bool(getattr(args, "keep_isolated_home", False)))
        print("QA_CLEANUP isolated_home=%s status=%s" % (home, status),
              flush=True)
        return status

    pad_keys = load_pad_keys(os.path.join(
        home, ".config", "PCSX2", "inis", "PCSX2.ini"))

    if self_test:
        try:
            rc = run_self_test(args, home, pad_keys)
            _cleanup_home()
            return rc
        except RuntimeError as exc:
            result = _base_result(args, home, pad_keys, mode="self_test")
            result["synthetic"] = True
            result["error"] = str(exc)
            result["isolated_home_cleanup"] = _cleanup_home()
            return _finish(args, result, False)

    result0 = _base_result(args, home, pad_keys, mode="live")
    if not os.path.isfile(args.iso):
        result0["error"] = "iso_missing: %s" % args.iso
        result0["isolated_home_cleanup"] = _cleanup_home()
        return _finish(args, result0, False)
    pcsx2 = args.pcsx2_bin
    if not (os.path.isfile(pcsx2) or shutil.which(pcsx2)):
        result0["error"] = "pcsx2_missing: %s" % pcsx2
        result0["isolated_home_cleanup"] = _cleanup_home()
        return _finish(args, result0, False)

    plan_problems = validate_pad_plan(build_pad_plan(
        args.outdoor_walk_sec, args.walk_sequence,
        getattr(args, "outdoor_macro", DEFAULT_OUTDOOR_MACRO)))
    if plan_problems:
        result0["error"] = "pad_plan: " + "; ".join(plan_problems)
        result0["isolated_home_cleanup"] = _cleanup_home()
        return _finish(args, result0, False)

    run = LiveRun(args, home, pad_keys)
    _live_holder.append(run)
    try:
        run.start()
        run.run_sequence()
    finally:
        run.cleanup()

    log_text = read_emulog(home)
    log_copy = os.path.join(args.out_dir, "emulog.txt")
    with open(log_copy, "w", errors="replace") as fh:
        fh.write(log_text)
    boot_times = parse_boot_times(
        log_text, obs_elf=run.obs_elf, obs_executing=run.obs_executing,
        obs_frame0=run.obs_frame0,
        allow_elf_loading=bool(args.elf_fallback))
    frame_stats = parse_frame_stats(log_text)
    result = _base_result(args, home, pad_keys, mode="live")
    boot_s = _fill_boot_and_frames(result, boot_times, frame_stats)
    try:
        image_stats, loaded = analyze_images_night(
            args.out_dir, do_crop=not args.no_crop)
    except RuntimeError as exc:
        result["error"] = str(exc)
        result["isolated_home_cleanup"] = _cleanup_home()
        return _finish(args, result, False)
    result["images"] = image_stats
    result["luminance"] = luminance_plausibility(
        image_stats, args.nonblack_min)
    if len(loaded) == 4:
        make_night_contact_sheet(
            loaded, result["iso_name"],
            os.path.join(args.out_dir, CONTACT_SHEET_NAME),
            metrics=image_stats)
    passed, checks = evaluate_night(
        boot_s, frame_stats, image_stats,
        boot_limit_s=args.boot_limit_s,
        nonblack_min=args.nonblack_min,
        steady_median_max_ms=args.steady_median_max_ms,
        steady_max_max_ms=args.steady_max_max_ms,
        photo_log=parse_photo_log(log_text))
    result["photo_log"] = parse_photo_log(log_text)
    result["checks"] = checks
    result["isolated_home_cleanup"] = _cleanup_home()
    return _finish(args, result, passed)


if __name__ == "__main__":
    sys.exit(main())
