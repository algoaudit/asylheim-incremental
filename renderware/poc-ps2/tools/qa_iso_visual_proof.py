#!/usr/bin/env python3
"""PS2-ISO-Sichtpruefung in einem Aufruf (PCSX2 headless auf dem VPS).

Startet ein ISO in PCSX2-Qt mit isoliertem HOME, eigener Xvfb-Anzeige
und gepatchter INI, misst die Boot-Zeit von "ELF Loading: cdrom0" bis
"frame 0", nimmt 4 Screenshots (menu / ingame / outdoor / worldmap),
schneidet auf die 640x448-Spielflaeche zu, baut ein 2x2-Uebersichtsblatt
mit Metriken und prueft programmatisch:

  * Boot-Zeit ELF->frame 0 <= 4,5 s (FAIL sonst: 10-s-Black-Screen-Fall)
  * nonblack% >= 60 fuer alle 4 Bilder (kein Black-Screen)
  * kein Qt-Popup-Grau-Block in der Bildmitte
  * dropped == 0 und pkdrop == 0 (keine verlorenen GS-Pakete)
  * ms_tot (Maximum) < 21.0 (keine 50-FPS-Einbrueche)

Ausgabe: QA_ISO_VISUAL_PASS / QA_ISO_VISUAL_FAIL + kompaktes JSON
(zusaetzlich qa_result.json, emulog.txt, qa_contact_sheet.png,
pcsx2-stdout.log im --out-dir). Exit 0 = PASS, 1 = FAIL.

Belegung Keyboard->Pad: Default aus tools/playtest_pad.py ergaenzt um
START=Return / SELECT=Tab (Weltkarte: START oeffnet Pause, SELECT
schaltet die Karte um, siehe main_ps2.cpp/gta_world_map.h). Sobald die
--ini-template vorhanden ist, werden Select/Start/Cross/... daraus
gelesen (Klartext- oder X11-Keysym-Werte) und ueberschreiben Defaults.

--dry-run: ohne PCSX2/Xvfb (fuer lokale Tests). Legt das isolierte HOME
an, patcht die INI, parst die Tasten, schreibt qa_result.json mit
Verdict DRY_RUN und endet mit 0. Kein Sichtbeweis.

PIN: HOME liegt unter tempfile.gettempdir() (= /tmp auf dem VPS) als
pcsx2-qa-<pid>. BIOS und PCSX2.ini werden aus den Vorlagepfaden kopiert.
"""
import argparse
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
import time

try:
    from PIL import Image, ImageDraw, ImageStat
except ImportError:  # pragma: no cover - VPS braucht Pillow
    Image = ImageDraw = ImageStat = None

GAME_W, GAME_H = 640, 448
SHOT_NAMES = ("menu", "ingame", "outdoor", "worldmap")
BOOT_LIMIT_S = 4.5
NONBLACK_MIN = 60.0
MS_TOT_MAX = 21.0

DEFAULT_PCSX2 = "/tmp/squashfs-root/usr/bin/pcsx2-qt"
DEFAULT_INI_TEMPLATE = "/tmp/poc-ps2-verify-home/.config/PCSX2/inis/PCSX2.ini"
DEFAULT_BIOS_DIR = "/tmp/poc-ps2-verify-home/.config/PCSX2/bios"

# Keyboard->Pad Default (playtest_pad.py + START/SELECT aus der Vorlage).
DEFAULT_PAD_KEYS = {
    "CROSS": "k", "CIRCLE": "l", "SQUARE": "j", "TRIANGLE": "i",
    "L1": "q", "R1": "e", "L2": "1", "R2": "3",
    "START": "Return", "SELECT": "Tab",
    "LSTICK_UP": "w", "LSTICK_DOWN": "s",
    "LSTICK_LEFT": "a", "LSTICK_RIGHT": "d",
    "DPAD_UP": "Up", "DPAD_DOWN": "Down",
    "DPAD_LEFT": "Left", "DPAD_RIGHT": "Right",
}

# Erzwungene INI-Schluessel: (Key, Wert, Ziel-Sektion bei Neueintrag).
FORCED_INI = (
    ("Renderer", "13", "GS"),
    ("SetupWizardIncomplete", "false", "UI"),
    ("ConfirmShutdown", "false", "UI"),
    ("EnableFileLogging", "true", "Logging"),
    ("EnableIOPConsole", "true", "Logging"),
)

FRAME_NUM_RE = re.compile(r"\bframe (\d+)\b")
DROPPED_RE = re.compile(r"\bdropped=(\d+)")
PKDROP_RE = re.compile(r"\bpkdrop=(\d+)")
MS_TOT_RE = re.compile(r"\bms_tot=([\d.]+)")
ELF_MARKER = "ELF Loading: cdrom0"


# ---------------------------------------------------------------- INI
def patch_ini_text(text):
    """Erzwingt die FORCED_INI-Schluessel im PCSX2.ini-Text.

    Vorhandene Schluessel werden ueberall ersetzt (gleiche Schluessel in
    mehreren Sektionen kommen vor). Fehlende werden in ihrer Ziel-Sektion
    ergaenzt, die Sektion notfalls am Ende angelegt.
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
    """Ein INI-Wert -> xdotool-Tastenname oder None (nicht erkennbar)."""
    value = value.strip().strip('"').strip()
    if not value:
        return None
    for token in re.split(r"[,\s]+", value):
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


def parse_boot_time(text, obs_elf=None, obs_frame0=None):
    """Zeit von "ELF Loading: cdrom0" bis "frame 0" in Sekunden.

    Bevorzugt die eingebetteten PCSX2-Zeiten beider Zeilen. Fehlt eine,
    werden die Beobachtungszeiten (monoton, beim ersten Auftreten der
    Zeile im Polling) verwendet. Gemischte Uhren werden nie verrechnet.
    Rueckgabe None, wenn keine verwertbaren Zeiten vorliegen.
    """
    elf_re = re.compile(re.escape(ELF_MARKER))
    frame0_re = re.compile(r"\bframe 0\b")
    emb_elf = _first_marker_time(text, elf_re)
    emb_f0 = _first_marker_time(text, frame0_re)
    if emb_elf is not None and emb_f0 is not None:
        delta = emb_f0 - emb_elf
        return delta if delta >= 0 else None
    if obs_elf is not None and obs_frame0 is not None:
        delta = obs_frame0 - obs_elf
        return delta if delta >= 0 else None
    return None


def parse_frame_stats(text):
    """Frame-Zeilen des Spiels auswerten (main_ps2.cpp printf-Format).

    Erkennt beide Generationen: mit ms_box/ms_mesh/ms_tot und die
    aeltere Form aus playtest_pad.py (ohne ms_tot -> None-Werte).
    """
    dropped = []
    pkdrop = []
    ms_tot = []
    frames = 0
    for line in text.splitlines():
        if not FRAME_NUM_RE.search(line) or "dropped=" not in line:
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
                ms_tot.append(float(m_ms.group(1)))
            except ValueError:
                pass
    return {
        "frames": frames,
        "dropped_max": max(dropped) if dropped else None,
        "dropped_sum": sum(dropped) if dropped else None,
        "pkdrop_max": max(pkdrop) if pkdrop else None,
        "pkdrop_sum": sum(pkdrop) if pkdrop else None,
        "ms_tot_max": max(ms_tot) if ms_tot else None,
        "ms_tot_mean": (sum(ms_tot) / len(ms_tot)) if ms_tot else None,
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
    """Auf 640x448 zentrieren: zuschneiden oder schwarz aufpolstern."""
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


def fmt_metrics_line(name, image_stats, boot_s, frame_stats):
    """Kompakte Metrikzeile fuer das Uebersichtsblatt."""
    nb = image_stats.get("nonblack_pct")
    nb_txt = ("%.1f%%" % nb) if nb is not None else "?"
    boot_txt = ("%.2fs" % boot_s) if boot_s is not None else "?s"
    ms = frame_stats.get("ms_tot_max") if frame_stats else None
    ms_txt = ("%.2f" % ms) if ms is not None else "?"
    drop = frame_stats.get("dropped_max") if frame_stats else None
    pk = frame_stats.get("pkdrop_sum") if frame_stats else None
    return ("%s nonblack=%s boot=%s ms_tot=%s dropped=%s pkdrop=%s"
            % (name, nb_txt, boot_txt, ms_txt, drop, pk))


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
             nonblack_min=NONBLACK_MIN, ms_tot_max=MS_TOT_MAX):
    """Alle Gates auswerten. images: {name: {nonblack_pct, popup}}.

    Rueckgabe (passed, checks) mit checks als Liste von
    {name, pass, detail}. Fehlende Werte (None) sind immer FAIL.
    """
    checks = []

    def add(name, ok, detail):
        checks.append({"name": name, "pass": bool(ok), "detail": detail})

    if boot_s is None:
        add("boot_time", False, "keine Zeit ELF cdrom0 -> frame 0 messbar")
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
    ms = frame_stats.get("ms_tot_max")
    add("ms_tot_range", ms is not None and ms < ms_tot_max,
        "ms_tot_max=%s limit=%.1f" % (ms, ms_tot_max))
    passed = all(c["pass"] for c in checks)
    return passed, checks


# ---------------------------------------------------------- isoliertes HOME
def prepare_isolated_home(pid, ini_template, bios_dir):
    """HOME unter <tmp>/pcsx2-qa-<pid> anlegen (BIOS + gepatchte INI)."""
    base = os.path.join(tempfile.gettempdir(), "pcsx2-qa-%d" % pid)
    ini_dir = os.path.join(base, ".config", "PCSX2", "inis")
    bios_dst = os.path.join(base, ".config", "PCSX2", "bios")
    log_dir = os.path.join(base, ".config", "PCSX2", "logs")
    os.makedirs(ini_dir, exist_ok=True)
    os.makedirs(log_dir, exist_ok=True)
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
                self.proc.wait(timeout=10)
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

    def focus_game(self):
        out = self.xd("search", "--onlyvisible", ".")
        for w in out.split():
            if not w.isdigit():
                continue
            nm = self.xd("getwindowname", w).strip().lower()
            if ("pcsx2" in nm or "sles" in nm or "poc_ps2" in nm
                    or "[" in nm):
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
        self.shot("ingame")
        self.hold_pad("LSTICK_DOWN", 4.0)
        time.sleep(1.0)
        self.shot("outdoor")
        self.tap_pad("START")
        time.sleep(1.2)
        self.tap_pad("SELECT")
        time.sleep(1.5)
        self.shot("worldmap")
        self.tap_pad("CIRCLE")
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


PLANNED_SEQUENCE = [
    "wait ELF cdrom0 -> frame 0 (boot_s, limit 4.5s)",
    "menu.png (nach Boot)",
    "tap CROSS -> ingame.png",
    "hold LSTICK_DOWN (Sued) -> outdoor.png",
    "tap START + SELECT -> worldmap.png",
    "contact sheet 2x2 + gates (nonblack>=60, kein Popup, "
    "dropped=0, pkdrop=0, ms_tot<21.0)",
]


def main(argv=None):
    ap = argparse.ArgumentParser(
        description="PS2-ISO-Sichtpruefung (PCSX2 headless, 1 Aufruf)")
    ap.add_argument("--iso", required=True, help="ISO-Pfad")
    ap.add_argument("--out-dir", required=True, help="Ausgabeverzeichnis")
    ap.add_argument("--display", default=":95", help="Xvfb-Anzeige (:95)")
    ap.add_argument("--pcsx2", default=DEFAULT_PCSX2)
    ap.add_argument("--ini-template", default=DEFAULT_INI_TEMPLATE)
    ap.add_argument("--bios-dir", default=DEFAULT_BIOS_DIR)
    ap.add_argument("--boot-limit-s", type=float, default=BOOT_LIMIT_S)
    ap.add_argument("--nonblack-min", type=float, default=NONBLACK_MIN)
    ap.add_argument("--ms-tot-max", type=float, default=MS_TOT_MAX)
    ap.add_argument("--boot-timeout-s", type=float, default=120.0)
    ap.add_argument("--no-crop", action="store_true",
                    help="keine 640x448-Zuschneidung")
    ap.add_argument("--dry-run", action="store_true",
                    help="ohne PCSX2/Xvfb: HOME+INI+Tasten pruefen")
    args = ap.parse_args(argv)

    os.makedirs(args.out_dir, exist_ok=True)
    home = prepare_isolated_home(os.getpid(), args.ini_template,
                                 args.bios_dir)
    pad_keys = load_pad_keys(os.path.join(
        home, ".config", "PCSX2", "inis", "PCSX2.ini"))
    base_result = {
        "iso": args.iso,
        "out_dir": args.out_dir,
        "isolated_home": home,
        "display": args.display,
        "pcsx2": args.pcsx2,
        "ini_template": args.ini_template,
        "bios_dir": args.bios_dir,
        "pad_keys": pad_keys,
        "planned_sequence": PLANNED_SEQUENCE,
        "limits": {"boot_s": args.boot_limit_s,
                   "nonblack_pct": args.nonblack_min,
                   "ms_tot_max": args.ms_tot_max},
    }

    if args.dry_run:
        result = dict(base_result)
        result["verdict"] = "DRY_RUN"
        result["checks"] = []
        write_result(args.out_dir, result)
        emit(result)
        return 0

    if not os.path.isfile(args.iso):
        result = dict(base_result)
        result.update({"verdict": "FAIL", "checks": [],
                       "error": "iso_missing: %s" % args.iso})
        write_result(args.out_dir, result)
        emit(result)
        return 1
    if not (os.path.isfile(args.pcsx2) or shutil.which(args.pcsx2)):
        result = dict(base_result)
        result.update({"verdict": "FAIL", "checks": [],
                       "error": "pcsx2_missing: %s" % args.pcsx2})
        write_result(args.out_dir, result)
        emit(result)
        return 1

    run = LiveRun(args, home, pad_keys)
    try:
        run.start()
        run.run_sequence()
    finally:
        run.cleanup()

    log_text = read_emulog(home)
    log_copy = os.path.join(args.out_dir, "emulog.txt")
    with open(log_copy, "w", errors="replace") as fh:
        fh.write(log_text)
    boot_s = parse_boot_time(log_text, run.obs_elf, run.obs_frame0)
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
                       "boot_s": boot_s, "frame_stats": frame_stats,
                       "images": image_stats})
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
                              ms_tot_max=args.ms_tot_max)
    result = dict(base_result)
    result.update({
        "verdict": "PASS" if passed else "FAIL",
        "boot_s": (round(boot_s, 3) if boot_s is not None else None),
        "frame_stats": frame_stats,
        "images": image_stats,
        "checks": checks,
    })
    write_result(args.out_dir, result)
    emit(result)
    return 0 if passed else 1


if __name__ == "__main__":
    sys.exit(main())
