#!/usr/bin/env python3
"""PS2-ISO-Sichtpruefung in einem Aufruf (PCSX2 headless auf dem VPS).

Startet ein ISO in PCSX2-Qt mit isoliertem HOME, eigener Xvfb-Anzeige
und gepatchter INI, misst die Boot-Zeit primaer von
"ELF ... executing" bis "frame 0" (Fallback: "ELF Loading: cdrom0";
die volle Strecke ELF Loading -> frame 0 wird als
elf_load_to_frame0_s informativ mitgeloggt), nimmt 4 Screenshots
(menu / ingame / outdoor / worldmap), schneidet auf die 640x448-
Spielflaeche zu (306-menu: per echter Spielfenster-Geometrie aus
dem Root-Bild, nicht blind zentriert; s. extract_game_area), baut
ein 2x2-Uebersichtsblatt mit Metriken und
prueft programmatisch:

  * Boot-Zeit executing->frame 0 <= 4,0 s (FAIL sonst:
    10-s-Black-Screen-Fall)
  * nonblack% >= 60 fuer alle 4 Bilder (kein Black-Screen)
  * kein Qt-Popup-Grau-Block in der Bildmitte
  * dropped == 0 und pkdrop == 0 (keine verlorenen GS-Pakete)
  * outdoor.png entsteht DRAUSSEN vor dem LAB (physische Tuer)

Aussen-Sequenz (wt-147, Basis 3dc39e2, nur lesend aus main_ps2.cpp
abgeleitet): NEUES SPIEL startet bei Spieler (0, -4.8) mit
Blick yaw=+PI/2 (Nord, in die Halle). Die Hallen-Suedwand liegt bei
y=-8.15; die physische Doppeltuer (zwei Blaetter a 1.7 m an Angeln
bei x=-1.7/+1.7, Luecke x -1.7..1.7) oeffnet automatisch bei
Annaeherung (< 2.4 m, Schwenk 3.4 rad/s auf 1.85 rad) - kein
Knopfdruck noetig. Das Default-Makro --outdoor-macro
"LSTICK_DOWN:2.60,RSTICK_RIGHT:1.92" laeuft rueckwaerts (Blick
Nord, also nach Sued) 2.60 s * 3.4 m/s = 8.84 m durch die Tuer in
den Hof (Ziel y~-13.6, vor dem Zaun y=-14.5 mit Torluecke x -2..2)
und dreht danach 1.92 s * 2.0 rad/s = 3.84 rad nach rechts-suedlich
(Blick SSW auf Bulli/Dorf). Der Austritt haengt nicht am rechten
Stick: schlaegt die RSTICK-Belegung fehl, steht die Figur trotzdem
draussen (nur der Blick bliebe Nord). Geometrie-Beweis:
_test/test_qa_outdoor_and_night.py.
  * Steady-State-FPS: ms_tot-Median (frame >= 1) <= 20,5 ms und
    ms_tot-Maximum (frame >= 1) <= 21,5 ms. Der einmalige
    frame-0-Spike (Weltaufbau, 21-29 ms) wird nur informativ
    geloggt und warnt erst ab > 40 ms; er faellt das Gate nicht.

Ausgabe: QA_ISO_VISUAL_PASS / QA_ISO_VISUAL_FAIL + kompaktes JSON
(zusaetzlich qa_result.json, emulog.txt, qa_contact_sheet.png,
pcsx2-stdout.log im --out-dir). Exit 0 = PASS, 1 = FAIL.

Belegung Keyboard->Pad: Default aus tools/playtest_pad.py ergaenzt um
START=Return / SELECT=BackSpace (Weltkarte: START oeffnet Pause, SELECT
schaltet die Karte um, siehe main_ps2.cpp/gta_world_map.h). Die
temporaere PCSX2.ini wird zusaetzlich im Abschnitt [Pad1] hart auf
genau diese Tasten gepatcht (Start/Select/Cross/Circle/Square/
Triangle/Up/Down/Left/Right als Keyboard/<Taste>), damit
Start = 0 / Select = true aus einer defekten Vorlage den Lauf nicht
mehr brechen. Gelesen werden die Tasten aus der bereits gepatchten
INI ("Keyboard/<Taste>", Klartext- oder X11-Keysym-Werte), der
gepatchte Wert gewinnt immer gegen die Vorlage.

--dry-run: ohne PCSX2/Xvfb (fuer lokale Tests). Legt das isolierte HOME
an, patcht die INI, parst die Tasten, schreibt qa_result.json mit
Verdict DRY_RUN und endet mit 0. Kein Sichtbeweis.

PIN: HOME liegt unter tempfile.gettempdir() (= /tmp auf dem VPS) als
pcsx2-qa-<pid>. BIOS und PCSX2.ini werden aus den Vorlagepfaden kopiert.

Cleanup (298-qa-clean): Das von diesem Lauf frisch angelegte
pcsx2-qa-<pid>-HOME wird am Laufende entfernt - nur nach
nachweislich beendetem eigenen PCSX2-Prozess (poll()), nur mit
Marker+Token aus diesem Prozess, niemals fuer vorab vorhandene
oder fremde Verzeichnisse und niemals fuer das --out-dir mit den
Belegen (qa_result.json, PNGs, emulog.txt, pcsx2-stdout.log).
--keep-isolated-home haelt das HOME zur Inspektion. Der Status
steht als isolated_home_cleanup im Ergebnis (bzw. als
QA_CLEANUP-Zeile im Self-Test, der sein Ergebnis selbst schreibt).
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
    from PIL import Image, ImageDraw, ImageStat
except ImportError:  # pragma: no cover - VPS braucht Pillow
    Image = ImageDraw = ImageStat = None

GAME_W, GAME_H = 640, 448
# PCSX2-Qt-Standardfenster: 640x480. Der 640x448-GS-Frame wird darin
# vertikal auf 480 gestreckt (Beleg final12-menu_full.png, s. u. bei
# extract_game_area). Kein Spielfenster im Root-Screenshot -> Fallback.
WINDOW_W, WINDOW_H = 640, 480
SHOT_NAMES = ("menu", "ingame", "outdoor", "worldmap")
BOOT_LIMIT_S = 4.0
NONBLACK_MIN = 60.0
# Steady-State-FPS-Gates (nur frame >= 1; frame 0 ist Weltaufbau).
STEADY_MEDIAN_LIMIT_MS = 20.5
STEADY_MAX_LIMIT_MS = 21.5
# frame-0-Spike: nur Warnung ab dieser Grenze, kein FAIL-Gate.
FRAME0_WARN_MS = 40.0

# Aussen-Makro + Geometrie (wt-147, Basis 3dc39e2 main_ps2.cpp):
# Spawn (NEUES SPIEL) (0, -4.8), yaw PI/2 (Nord). Hallen-Suedwand
# y=-8.15, Tuerluecke x -1.7..1.7, Doppeltuer-Blatt je 1.7 m
# (oeffent automatisch < 2.4 m, kein Knopf). Laufen 3.4 m/s
# (cfgWalkTempo/lauf_tempo), Drehen 2.0 rad/s (RSTICK x).
# Rueckwaerts 2.60 s = 8.84 m -> Hof y~-13.6 (Zaun y=-14.5,
# Torluecke x -2..2), dann 1.92 s Rechtsdrehung = 3.84 rad ->
# Blick SSW (Bulli bei (-6.5, -15.5), Dorf suedlich).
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

# LAB522 (LAB-c): Heimhalle an LAB-03 (Im Rehhagen 8). Dieselbe
# Transformation wie lab522World in play469_main.cpp (kLab522C/S,
# HC=kLab522HCx/y). Nur mit --lab (oder QA_LAB=1) aktiv; ohne bleibt
# alles beim Altort-Stand oben. Die Fahrtstrecke (ride505) startet
# unabhaengig vom Hallen-Spawn an fester Position - siehe Bericht LAB-c.
LAB522_C, LAB522_S = 0.704626, 0.709579
LAB522_HCX, LAB522_HCY = -827.4509, 558.7380
LAB_OUTDOOR_MACRO = "LSTICK_DOWN:11.00,RSTICK_RIGHT:0.32"


def lab522_world(u, v):
    """LAB-lokal (u=NE, v=NW) -> Welt, wie lab522World im Spiel."""
    return (LAB522_HCX + u * LAB522_C - v * LAB522_S,
            LAB522_HCY + u * LAB522_S + v * LAB522_C)


def _lab_outdoor_geometry():
    sx, sy = lab522_world(0.0, -4.8)
    dlx, dly = lab522_world(-1.7, -8.15)
    drx, dry = lab522_world(1.7, -8.15)
    bx, by = lab522_world(-6.5, -15.5)
    yx, yy = lab522_world(0.0, -20.0)
    return {
        "basis": "LAB522 lab522World (play469_main.cpp)",
        "spawn": {"x": sx, "y": sy, "yaw_rad": 2.359696},
        "door_wall_local_v": -8.15,
        "door_gap_u": [-1.7, 1.7],
        "door_gap_world": [[dlx, dly], [drx, dry]],
        "leaf_w_m": 1.7,
        "leaf_h_m": 1.70,
        "door_open": "Annaeherung <2.4m, 3.4 rad/s auf 1.85 rad, kein Knopf",
        "walk_mps": 3.4,
        "yaw_rad_s": 2.0,
        "yard_target_local": [0.0, -20.0],
        "yard_target_world": [yx, yy],
        "bulli": {"x": bx, "y": by},
    }


def outdoor_geometry(lab=False):
    """Report-Geometrie: LAB-Frame nur im LAB-Modus, sonst Bestand."""
    return _lab_outdoor_geometry() if lab else dict(OUTDOOR_GEOMETRY)

DEFAULT_PCSX2 = "/tmp/squashfs-root/usr/bin/pcsx2-qt"
DEFAULT_INI_TEMPLATE = "/tmp/poc-ps2-verify-home/.config/PCSX2/inis/PCSX2.ini"
DEFAULT_BIOS_DIR = "/tmp/poc-ps2-verify-home/.config/PCSX2/bios"

# Keyboard->Pad Default (playtest_pad.py + START/SELECT). Muss exakt
# zu PAD1_FORCED passen: was hier per xdotool gesendet wird, muss in
# der gepatchten PCSX2.ini als Keyboard/<Taste> gebunden sein.
DEFAULT_PAD_KEYS = {
    "CROSS": "k", "CIRCLE": "l", "SQUARE": "j", "TRIANGLE": "i",
    "L1": "q", "R1": "e", "L2": "1", "R2": "3",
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
# Nur innerhalb von [Pad1] gesetzt/ersetzt; andere Sektionen und
# SettingsVersion bleiben unangetastet. Werte entsprechen exakt den
# xdotool-Tasten aus DEFAULT_PAD_KEYS (CROSS=k -> Keyboard/K usw.),
# Up/Down/Left/Right sind der linke Stick (W/S/A/D wie playtest_pad).
PAD1_FORCED = (
    ("Start", "Keyboard/Return"),
    ("Select", "Keyboard/BackSpace"),
    ("Cross", "Keyboard/K"),
    ("Circle", "Keyboard/L"),
    ("Square", "Keyboard/J"),
    ("Triangle", "Keyboard/I"),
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
# Primaerer Boot-Start: Disc laeuft ab "ELF ... executing" (z. B.
# "ELF cdrom0:\SLES_999.99;1 executing"). "ELF Loading:" liegt ~2 s
# davor (CD-Lesen), der Recompiler-Reset ist die naechste Alternative.
ELF_EXEC_RE = re.compile(r"\bELF\b.*\bexecuting\b")
ELF_RESET_RE = re.compile(r"\bRecompiler Reset\b")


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

    Vorhandene Zeilen in der Sektion werden ersetzt (kanonischer
    Key-Name, case-erhaltend), fehlende direkt unter dem Header
    eingefuegt, die Sektion notfalls am Ende angelegt. Zeilen ausser-
    halb der Sektion bleiben unangetastet (SettingsVersion & Co.).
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

    Vorhandene FORCED_INI-Schluessel werden ueberall ersetzt (gleiche
    Schluessel in mehreren Sektionen kommen vor). Fehlende werden in
    ihrer Ziel-Sektion ergaenzt, die Sektion notfalls am Ende angelegt.
    Die [Pad1]-Belegung (PAD1_FORCED) wird nur innerhalb von [Pad1]
    gesetzt, damit kaputte Werte wie Start = 0 / Select = true aus
    der Vorlage zuverlaessig durch die xdotool-Tasten ersetzt werden.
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
)


def decode_ini_key_value(value):
    """Ein INI-Wert -> xdotool-Tastenname oder None (nicht erkennbar).

    Erkannt: "Keyboard/<Taste>" (gepatchte PCSX2.ini), X11-Keysym-Hex
    ("0xff0d") und Klartext ("Return", "k"). Unbelegte/kaputte Werte
    aus defekten Vorlagen ("0", "true", "false") sind kein xdotool-Key
    und werden als None verworfen, damit der Default greift.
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

    Startet bei DEFAULT_PAD_KEYS; Zeilen wie "Button Select = Tab" oder
    "Keyboard Select = 0xff09,..." ueberschreiben den Default. Ohne
    erkennbare Zeile bleibt der Default (playtest_pad.py / Vorlage).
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
    """Eingebettete PCSX2-Zeit aus einer Logzeile (Sekunden) oder None.

    Erkannt: "(12.345) ...", "[   12.345] ..." und "12:34:56.789 ...".
    Gast-printf-Zeilen (frame ...) tragen keine PCSX2-Zeit; fuer sie
    greift parse_boot_time auf die Beobachtungszeiten zurueck.
    """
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
                     obs_frame0=None):
    """Boot-Zeiten bis "frame 0" aus einem emulog-Text.

    Primaer zaehlt "ELF ... executing" -> frame 0 (echter Disc-Start);
    Fallback in dieser Reihenfolge: "Recompiler Reset", dann
    "ELF Loading: cdrom0". Die volle Strecke ELF Loading -> frame 0
    wird zusaetzlich als elf_load_to_frame0_s zurueckgegeben, damit
    die ~2 s CD-Lesephase vor dem Disc-Start transparent bleiben.
    Bevorzugt werden die eingebetteten PCSX2-Zeiten beider Zeilen,
    sonst die Beobachtungszeiten (monoton, Polling). Gemischte
    Uhren werden nie verrechnet. Rueckgabe-Dict mit boot_s (primaer),
    boot_from, elf_load_to_frame0_s, executing_to_frame0_s.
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
    elif load_delta is not None:
        boot_s, boot_from = load_delta, "elf_loading"
    else:
        boot_s, boot_from = None, None
    return {
        "boot_s": boot_s,
        "boot_from": boot_from,
        "elf_load_to_frame0_s": load_delta,
        "executing_to_frame0_s": exec_delta,
    }


def parse_boot_time(text, obs_elf=None, obs_frame0=None):
    """Primaere Boot-Zeit (executing -> frame 0, Fallback ELF Loading).

    Rueckgabe None, wenn keine verwertbaren Zeiten vorliegen.
    """
    return parse_boot_times(text, obs_elf=obs_elf,
                            obs_frame0=obs_frame0)["boot_s"]


def parse_frame_stats(text):
    """Frame-Zeilen des Spiels auswerten (main_ps2.cpp printf-Format).

    Erkennt beide Generationen: mit ms_box/ms_mesh/ms_tot und die
    aeltere Form aus playtest_pad.py (ohne ms_tot -> None-Werte).
    Die Frame-Nummer trennt frame 0 (Weltaufbau, einmaliger Spike
    moeglich) von den Steady-State-Frames (frame >= 1, echte 50 FPS):
    ms_tot_max/ms_tot_median bleiben die Gesamtwerte ueber alle
    Frames, ms_tot_steady_max/ms_tot_steady_median gelten nur fuer
    frame >= 1 (Fallback: alle Frames, falls kein frame >= 1
    vorhanden ist) und frame0_ms ist der Maximalwert von frame 0.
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


# ---------------------------------------------------------------- Bilder
def _require_pil():
    if Image is None:
        raise RuntimeError("Pillow (PIL) fehlt auf diesem System")


def _rgb_bytes(img):
    rgb = img.convert("RGB")
    return rgb.tobytes(), rgb.size


def nonblack_percent(img, threshold=16):
    """Anteil der Pixel mit max(R,G,B) > threshold, in Prozent."""
    _require_pil()
    data, (w, h) = _rgb_bytes(img)
    total = w * h
    bright = 0
    for i in range(0, len(data) - 2, 3):
        if data[i] > threshold or data[i + 1] > threshold \
                or data[i + 2] > threshold:
            bright += 1
    return (100.0 * bright / total) if total else 0.0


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

    Nur Fallback (306-menu): LiveRun.shot schneidet Root-Screenshots
    primaer per extract_game_area auf das echte Spielfenster zu.
    Diese Zentrierung gilt nur noch fuer Bilder ohne Fenster-
    geometrie (z. B. Self-Test-Synthetik); sie setzt ein mittiges
    Spielfenster voraus und trifft das (0,0)-Fenster im 800x600-
    Root-Bild nicht.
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
    Kandidaten-Rechteck. Leere/ungueltige Liste -> None.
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

    Warum (306-menu): Der Root-Screenshot (800x600) wurde bisher
    blind zentriert beschnitten (crop_game_area, links=80, oben=76).
    Das spielfuehrende Fenster liegt ohne Window-Manager aber bei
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


def fmt_metrics_line(name, image_stats, boot_s, frame_stats):
    """Kompakte Metrikzeile fuer das Uebersichtsblatt."""
    nb = image_stats.get("nonblack_pct")
    nb_txt = ("%.1f%%" % nb) if nb is not None else "?"
    boot_txt = ("%.2fs" % boot_s) if boot_s is not None else "?s"
    stats = frame_stats or {}

    def _ms(key):
        val = stats.get(key)
        return ("%.2f" % val) if val is not None else "?"

    drop = stats.get("dropped_max")
    pk = stats.get("pkdrop_sum")
    return ("%s nonblack=%s boot=%s ms_steady_med=%s ms_steady_max=%s "
            "frame0=%s ms_tot=%s dropped=%s pkdrop=%s"
            % (name, nb_txt, boot_txt, _ms("ms_tot_steady_median"),
               _ms("ms_tot_steady_max"), _ms("frame0_ms"),
               _ms("ms_tot_max"), drop, pk))


def make_contact_sheet(named_images, label_for, out_path=None):
    """2x2-Blatt (Reihenfolge wie uebergeben) mit Beschriftungszeilen."""
    _require_pil()
    names = list(named_images.keys())
    if len(names) != 4:
        raise ValueError("genau 4 Bilder erwartet, bekommen: %s" % names)
    label_h = 30
    cell_w, cell_h = GAME_W, GAME_H + label_h
    sheet = Image.new("RGB", (cell_w * 2, cell_h * 2), (0, 0, 0))
    draw = ImageDraw.Draw(sheet)
    for idx, name in enumerate(names):
        col, row = idx % 2, idx // 2
        x0, y0 = col * cell_w, row * cell_h
        sheet.paste(crop_game_area(named_images[name]), (x0, y0))
        draw.rectangle([x0, y0 + GAME_H, x0 + cell_w - 1, y0 + cell_h - 1],
                       fill=(20, 20, 20))
        draw.text((x0 + 8, y0 + GAME_H + 8), label_for(name),
                  fill=(255, 255, 120))
    if out_path:
        sheet.save(out_path)
    return sheet


# ---------------------------------------------------------------- Pruefung
def evaluate(boot_s, frame_stats, images, boot_limit_s=BOOT_LIMIT_S,
             nonblack_min=NONBLACK_MIN,
             steady_median_max_ms=STEADY_MEDIAN_LIMIT_MS,
             steady_max_max_ms=STEADY_MAX_LIMIT_MS,
             frame0_warn_ms=FRAME0_WARN_MS):
    """Alle Gates auswerten. images: {name: {nonblack_pct, popup}}.

    Rueckgabe (passed, checks) mit checks als Liste von
    {name, pass, detail}. Fehlende Werte (None) sind immer FAIL.
    FPS-Gate ist der Steady-State (frame >= 1): Median und Maximum
    aus parse_frame_stats. Der frame-0-Spike ist nur eine Warnung
    (warn_only, faellt das Urteil nicht).
    """
    checks = []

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
    passed = all(c["pass"] for c in checks if not c.get("warn_only"))
    return passed, checks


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
QA_CLEANUP_TOOL = "qa_iso_visual_proof"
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


# ---------------------------------------------------------------- Live-Lauf
def _display_parts(display):
    """':95' / '95' / 'localhost:95' -> (xvfb_arg, dispnum, env_display)."""
    text = str(display).strip()
    m = re.search(r":(\d+)\s*$", text)
    num = int(m.group(1)) if m else 95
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
        self.proc = subprocess.Popen(
            [self.args.pcsx2, "-batch", "-fastboot", self.args.iso],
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
        """Echtes Spielfenster-Rechteck (x,y,w,h) im Root-Bild oder None."""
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
            # 306-menu: Root-Bild auf das echte Spielfenster
            # zuschneiden statt blind zu zentrieren (s. o. bei
            # extract_game_area). Das unbeschnittene Root-Bild
            # bleibt als <name>_full.png erhalten; ohne Fenster-
            # geometrie/Pillow bleibt der alte Zentrumszuschnitt
            # in analyze_images als Fallback bestehen.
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

    def run_sequence(self):
        ok = self.wait_boot(self.args.boot_timeout_s)
        time.sleep(2.0)
        self.shot("menu")
        self.tap_pad("CROSS")
        time.sleep(3.0)
        time.sleep(3.0)
        self.shot("ingame")
        def _ride_dist():
            import re as _re
            best=-1.0
            try:
                txt=read_emulog(self.home)
            except Exception:
                return -1.0
            for ln in txt.splitlines():
                if 'ride505' in ln:
                    m=_re.search(r'dist=([0-9.]+)', ln)
                    if m: best=max(best,float(m.group(1)))
            return best
        _dl=time.monotonic()+650; _mid=False
        while time.monotonic()<_dl:
            _d=_ride_dist()
            if _d>1000 and not _mid: _mid=True; self.shot("ride_mid")
            if _d>2050: break
            time.sleep(2.0)
        self.shot("ride_end")
        return ok


# ---------------------------------------------------------------- Auswertung
def analyze_images(out_dir, do_crop=True):
    """4 PNGs laden, optional zuschneiden, Metriken pro Bild rechnen."""
    _require_pil()
    stats = {}
    loaded = {}
    for name in SHOT_NAMES:
        path = os.path.join(out_dir, name + ".png")
        if not os.path.isfile(path):
            stats[name] = {"nonblack_pct": None, "popup": None,
                           "present": False}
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
        stats[name] = {
            "nonblack_pct": round(nonblack_percent(img), 2),
            "popup": popup_detected(img),
            "present": True,
            "size": list(img.size),
        }
    return stats, loaded


def write_result(out_dir, result):
    path = os.path.join(out_dir, "qa_result.json")
    with open(path, "w") as fh:
        json.dump(result, fh, indent=2, sort_keys=True)
        fh.write("\n")
    return path


def emit(result):
    """Verdict-Zeile + kompaktes JSON auf stdout."""
    verdict = result.get("verdict", "FAIL")
    print("QA_ISO_VISUAL_" + verdict, flush=True)
    print("QA_JSON " + json.dumps(result, separators=(",", ":"),
                                   sort_keys=True), flush=True)


def planned_sequence_lines(macro_steps, lab=False):
    """Lesbare Plan-Zeilen fuer JSON (aus dem Aussen-Makro)."""
    spawn_txt = ("Spawn LAB (-824.04,555.36) yaw 2.3597, SE-Tuer"
                 if lab else "Spawn 0/-4.8 yaw PI/2")
    lines = [
        "wait ELF executing -> frame 0 (boot_s, limit 4.0s; "
        "elf_load_to_frame0_s informativ)",
        "menu.png (nach Boot)",
        "tap CROSS -> ingame.png (NEUES SPIEL, %s)" % spawn_txt,
    ]
    for pad_name, secs in macro_steps:
        lines.append("hold %s %.2fs (Aussen-Makro)" % (pad_name, secs))
    lines += [
        "outdoor.png (draussen vor dem LAB, Hof/Bulli/Dorf)",
        "tap START + SELECT -> worldmap.png",
        "contact sheet 2x2 + gates (nonblack>=60, kein Popup, "
        "dropped=0, pkdrop=0, steady_median<=20.5ms, steady_max<=21.5ms; "
        "frame0-Spike nur Warnung ab 40ms)",
    ]
    return lines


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
)


def _synthetic_shot(seed):
    """Deterministischer Farb-Testframe (640x448, nie Popup-grau)."""
    _require_pil()
    img = Image.new("RGB", (GAME_W, GAME_H), (30, 40, 60))
    draw = ImageDraw.Draw(img)
    cols = [(200, 60, 50), (60, 200, 80), (70, 90, 220), (220, 190, 60)]
    for yy in range(0, GAME_H, 32):
        for xx in range(0, GAME_W, 32):
            col = cols[((xx // 32) + (yy // 32) + seed) % 4]
            draw.rectangle([xx, yy, xx + 31, yy + 31], fill=col)
    return img


def run_self_test(args, home, pad_keys):
    """Ohne PCSX2: synthetische Frames + alle Pruefpfade einmal durch.

    Schreibt die 4 Shot-PNGs + Kontaktbogen + qa_result.json wie ein
    Live-Lauf (mode=self_test). Interner Negativ-Check: ein
    Steady-Median von 20.6 ms muss das Gate fallen (20.5 ms).
    """
    _require_pil()
    steps = parse_outdoor_macro(args.outdoor_macro)
    result = {
        "tool": "qa_iso_visual_proof",
        "mode": "self_test",
        "synthetic": True,
        "lab_mode": bool(getattr(args, "lab", False)),
        "iso": args.iso or "",
        "out_dir": args.out_dir,
        "isolated_home": home,
        "display": args.display,
        "pcsx2": args.pcsx2,
        "ini_template": args.ini_template,
        "bios_dir": args.bios_dir,
        "pad_keys": pad_keys,
        "planned_sequence": planned_sequence_lines(
            steps, lab=bool(getattr(args, "lab", False))),
        "outdoor_macro": [list(s) for s in steps],
        "outdoor_geometry": outdoor_geometry(
            bool(getattr(args, "lab", False))),
        "limits": {"boot_s": args.boot_limit_s,
                   "nonblack_pct": args.nonblack_min,
                   "steady_median_ms": args.steady_median_max_ms,
                   "steady_max_ms": args.steady_max_max_ms,
                   "frame0_warn_ms": FRAME0_WARN_MS},
    }
    for idx, name in enumerate(SHOT_NAMES):
        _synthetic_shot(idx).save(
            os.path.join(args.out_dir, name + ".png"))
    boot_times = parse_boot_times(SAMPLE_LOG)
    boot_s = boot_times["boot_s"]
    frame_stats = parse_frame_stats(SAMPLE_LOG)
    image_stats, loaded = analyze_images(
        args.out_dir, do_crop=not args.no_crop)
    if len(loaded) == 4:
        make_contact_sheet(
            loaded,
            lambda n: fmt_metrics_line(n, image_stats[n], boot_s,
                                       frame_stats),
            os.path.join(args.out_dir, "qa_contact_sheet.png"))
    passed, checks = evaluate(
        boot_s, frame_stats, image_stats,
        boot_limit_s=args.boot_limit_s,
        nonblack_min=args.nonblack_min,
        steady_median_max_ms=args.steady_median_max_ms,
        steady_max_max_ms=args.steady_max_max_ms)
    neg_stats = dict(frame_stats)
    neg_stats["ms_tot_steady_median"] = (
        args.steady_median_max_ms + 0.1)
    neg_passed, _neg = evaluate(
        boot_s, neg_stats, image_stats,
        boot_limit_s=args.boot_limit_s,
        nonblack_min=args.nonblack_min,
        steady_median_max_ms=args.steady_median_max_ms,
        steady_max_max_ms=args.steady_max_max_ms)
    ok = bool(passed and not neg_passed)
    result.update({
        "verdict": "PASS" if ok else "FAIL",
        "boot_s": (round(boot_s, 3) if boot_s is not None else None),
        "boot_from": boot_times["boot_from"],
        "elf_load_to_frame0_s": (
            round(boot_times["elf_load_to_frame0_s"], 3)
            if boot_times["elf_load_to_frame0_s"] is not None else None),
        "executing_to_frame0_s": (
            round(boot_times["executing_to_frame0_s"], 3)
            if boot_times["executing_to_frame0_s"] is not None
            else None),
        "frame_stats": frame_stats,
        "images": image_stats,
        "checks": checks,
        "self_test": {"synthetic_frames": list(SHOT_NAMES),
                      "negative_median_gate_fails": not neg_passed},
    })
    write_result(args.out_dir, result)
    emit(result)
    print("QA_VISUAL_SELF_TEST_OK" if ok
          else "QA_VISUAL_SELF_TEST_FAIL", flush=True)
    return 0 if ok else 1


def main(argv=None):
    ap = argparse.ArgumentParser(
        description="PS2-ISO-Sichtpruefung (PCSX2 headless, 1 Aufruf)")
    ap.add_argument("--iso", default=None, help="ISO-Pfad")
    ap.add_argument("--out-dir", required=True, help="Ausgabeverzeichnis")
    ap.add_argument("--display", default=":95", help="Xvfb-Anzeige (:95)")
    ap.add_argument("--pcsx2", default=DEFAULT_PCSX2)
    ap.add_argument("--ini-template", default=DEFAULT_INI_TEMPLATE)
    ap.add_argument("--bios-dir", default=DEFAULT_BIOS_DIR)
    ap.add_argument("--boot-limit-s", type=float, default=BOOT_LIMIT_S)
    ap.add_argument("--nonblack-min", type=float, default=NONBLACK_MIN)
    ap.add_argument("--steady-median-max-ms", type=float,
                    default=STEADY_MEDIAN_LIMIT_MS,
                    help="Steady-State-median (frame>=1) Obergrenze")
    ap.add_argument("--steady-max-max-ms", type=float,
                    default=STEADY_MAX_LIMIT_MS,
                    help="Steady-State-Maximum (frame>=1) Obergrenze")
    ap.add_argument("--boot-timeout-s", type=float, default=120.0)
    ap.add_argument("--no-crop", action="store_true",
                    help="keine 640x448-Zuschneidung")
    ap.add_argument("--dry-run", action="store_true",
                    help="ohne PCSX2/Xvfb: HOME+INI+Tasten pruefen")
    ap.add_argument("--outdoor-macro", default=None,
                    help="Aussen-Makro NAME:SEK,... (Default: "
                         "LSTICK_DOWN:2.60,RSTICK_RIGHT:1.92; "
                         "wt-147 Tuer-Sequenz fuer 3dc39e2; "
                         "LAB-Modus: LAB_OUTDOOR_MACRO)")
    ap.add_argument("--lab", action="store_true",
                    help="LAB522-Modus (LAB-c): Halle LAB-03, Spawn "
                         "(-824.04,555.36) yaw 2.3597, SE-Tuer; "
                         "LAB-Geometrie + LAB-Makro-Default. Ohne "
                         "Schalter (und ohne QA_LAB=1) unveraendert")
    ap.add_argument("--self-test", action="store_true",
                    help="ohne PCSX2: synthetische Frames + Pruefung")
    ap.add_argument("--keep-isolated-home", action="store_true",
                    help="isoliertes pcsx2-qa-<pid>-HOME nach dem Lauf "
                         "behalten (Inspektion statt Cleanup)")
    args = ap.parse_args(argv)
    # LAB522 (LAB-c): --lab oder QA_LAB=1 schalten den LAB-Modus;
    # ohne beides bleibt Makro-Default und Geometrie der Bestand.
    args.lab = bool(getattr(args, "lab", False)) or os.environ.get("QA_LAB") == "1"
    if not args.outdoor_macro:
        args.outdoor_macro = (LAB_OUTDOOR_MACRO if args.lab
                              else DEFAULT_OUTDOOR_MACRO)
    self_test = bool(getattr(args, "self_test", False))
    if not self_test and not args.iso:
        ap.error("--iso ist ausserhalb von --self-test erforderlich")
    try:
        parse_outdoor_macro(args.outdoor_macro)
    except ValueError as exc:
        ap.error(str(exc))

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
    base_result = {
        "lab_mode": bool(args.lab),
        "iso": args.iso,
        "out_dir": args.out_dir,
        "isolated_home": home,
        "display": args.display,
        "pcsx2": args.pcsx2,
        "ini_template": args.ini_template,
        "bios_dir": args.bios_dir,
        "pad_keys": pad_keys,
        "planned_sequence": planned_sequence_lines(
            parse_outdoor_macro(args.outdoor_macro), lab=args.lab),
        "outdoor_macro": [list(s) for s in parse_outdoor_macro(
            args.outdoor_macro)],
        "outdoor_geometry": outdoor_geometry(args.lab),
        "limits": {"boot_s": args.boot_limit_s,
                   "nonblack_pct": args.nonblack_min,
                   "steady_median_ms": args.steady_median_max_ms,
                   "steady_max_ms": args.steady_max_max_ms,
                   "frame0_warn_ms": FRAME0_WARN_MS},
    }

    if self_test:
        try:
            rc = run_self_test(args, home, pad_keys)
            _cleanup_home()
            return rc
        except RuntimeError as exc:
            result = dict(base_result)
            result.update({"verdict": "FAIL", "checks": [],
                           "mode": "self_test", "synthetic": True,
                           "error": str(exc)})
            result["isolated_home_cleanup"] = _cleanup_home()
            write_result(args.out_dir, result)
            emit(result)
            print("QA_VISUAL_SELF_TEST_FAIL", flush=True)
            return 1

    if args.dry_run:
        result = dict(base_result)
        result["verdict"] = "DRY_RUN"
        result["checks"] = []
        result["isolated_home_cleanup"] = _cleanup_home()
        write_result(args.out_dir, result)
        emit(result)
        return 0

    if not os.path.isfile(args.iso):
        result = dict(base_result)
        result.update({"verdict": "FAIL", "checks": [],
                       "error": "iso_missing: %s" % args.iso})
        result["isolated_home_cleanup"] = _cleanup_home()
        write_result(args.out_dir, result)
        emit(result)
        return 1
    if not (os.path.isfile(args.pcsx2) or shutil.which(args.pcsx2)):
        result = dict(base_result)
        result.update({"verdict": "FAIL", "checks": [],
                       "error": "pcsx2_missing: %s" % args.pcsx2})
        result["isolated_home_cleanup"] = _cleanup_home()
        write_result(args.out_dir, result)
        emit(result)
        return 1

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
    boot_times = parse_boot_times(log_text, obs_elf=run.obs_elf,
                                  obs_executing=run.obs_executing,
                                  obs_frame0=run.obs_frame0)
    boot_s = boot_times["boot_s"]
    frame_stats = parse_frame_stats(log_text)
    try:
        image_stats, loaded = analyze_images(
            args.out_dir, do_crop=not args.no_crop)
    except RuntimeError as exc:
        image_stats, loaded = {}, {}
        for name in SHOT_NAMES:
            image_stats[name] = {"nonblack_pct": None, "popup": None,
                                 "present": False}
        result = dict(base_result)
        result.update({"verdict": "FAIL", "checks": [], "error": str(exc),
                       "boot_s": boot_s,
                       "boot_from": boot_times["boot_from"],
                       "elf_load_to_frame0_s": boot_times[
                           "elf_load_to_frame0_s"],
                       "frame_stats": frame_stats,
                       "images": image_stats})
        result["isolated_home_cleanup"] = _cleanup_home()
        write_result(args.out_dir, result)
        emit(result)
        return 1

    if len(loaded) == 4:
        make_contact_sheet(
            loaded,
            lambda n: fmt_metrics_line(n, image_stats[n], boot_s,
                                       frame_stats),
            os.path.join(args.out_dir, "qa_contact_sheet.png"))
    passed, checks = evaluate(boot_s, frame_stats, image_stats,
                              boot_limit_s=args.boot_limit_s,
                              nonblack_min=args.nonblack_min,
                              steady_median_max_ms=(
                                  args.steady_median_max_ms),
                              steady_max_max_ms=args.steady_max_max_ms)
    result = dict(base_result)
    result.update({
        "verdict": "PASS" if passed else "FAIL",
        "boot_s": (round(boot_s, 3) if boot_s is not None else None),
        "boot_from": boot_times["boot_from"],
        "elf_load_to_frame0_s": (
            round(boot_times["elf_load_to_frame0_s"], 3)
            if boot_times["elf_load_to_frame0_s"] is not None else None),
        "executing_to_frame0_s": (
            round(boot_times["executing_to_frame0_s"], 3)
            if boot_times["executing_to_frame0_s"] is not None else None),
        "frame_stats": frame_stats,
        "images": image_stats,
        "checks": checks,
        "isolated_home_cleanup": _cleanup_home(),
    })
    write_result(args.out_dir, result)
    emit(result)
    return 0 if passed else 1


if __name__ == "__main__":
    sys.exit(main())
