#!/usr/bin/env bash
# Verification for the PS2 test room on THIS machine:
#   1. build the ELF
#   2. static ELF checks (entry point, symbols, embedded modules)
#   3. run it in PCSX2 and check its log for real execution:
#      entry point reached, "ready" printed, first frames printed
# Exit codes: 0 = PASS, 1 = FAIL, 2 = BLOCKED (e.g. no BIOS file here)
#
# PCSX2 is found in this order:
#   $PCSX2_BIN            native binary path
#   flatpak net.pcsx2.PCSX2 (uses your existing config incl. BIOS)
#   $PCSX2_APPIMAGE       AppImage file (extracted automatically)
#   /tmp/squashfs-root/usr/bin/pcsx2-qt (already extracted AppImage)
# Set SKIP_BUILD=1 to skip step 1. Set RUN_SECONDS to change the
# emulator run time (default 60).
set -u

HERE="$(cd "$(dirname "$0")" && pwd)"
ELF="$HERE/poc_ps2.elf"
PS2DEV_DIR="$HERE/../ps2dev-v120"
RUN_SECONDS="${RUN_SECONDS:-60}"
VERDICT=""

note() { echo "[verify] $*"; }
fail() { echo "[verify] FAIL: $*"; VERDICT=FAIL; }
blocked() { echo "[verify] BLOCKED: $*"; VERDICT=BLOCKED; }

# ---------------------------------------------------------------- build
if [ "${SKIP_BUILD:-0}" != "1" ]; then
    note "1/3 building PS2 ELF"
    if ! bash "$HERE/build.sh" > /tmp/poc-ps2-verify-build.log 2>&1; then
        fail "build failed, see /tmp/poc-ps2-verify-build.log"
        tail -5 /tmp/poc-ps2-verify-build.log
        echo "VERIFY_FAIL"
        exit 1
    fi
else
    note "1/3 build skipped (SKIP_BUILD=1)"
fi
[ -s "$ELF" ] || fail "ELF missing: $ELF"

# ---------------------------------------------------------- static checks
note "2/3 static ELF checks"
READELF="$PS2DEV_DIR/ee/bin/ee-readelf"
NM="$PS2DEV_DIR/ee/bin/ee-nm"
if [ -x "$READELF" ] && [ -f "$ELF" ]; then
    hdr="$($READELF -h "$ELF" 2>/dev/null)"
    echo "$hdr" | grep -q "Class:.*ELF32" || fail "not ELF32"
    echo "$hdr" | grep -q "Machine:.*MIPS" || fail "not MIPS"
    entry="$(echo "$hdr" | grep "Entry point" | grep -oE "0x[0-9a-f]+" | head -1)"
    [ -n "$entry" ] && [ "$entry" != "0x0" ] || fail "no entry point"
    note "entry point: $entry"
    syms="$($NM "$ELF" 2>/dev/null)"
    for s in _binary_sio2man_irx_start _binary_padman_irx_start vu1_im3d_desc \
             _binary_audsrv_irx_start _binary_libsd_irx_start _binary_cdfs_irx_start; do
        echo "$syms" | grep -q "$s" || fail "missing symbol $s"
    done
    for s in audsrv_init audsrv_play_audio padRead padInit luaL_newstate luaL_loadbuffer; do
        echo "$syms" | grep -q "$s" || fail "missing engine symbol $s"
    done
    strings "$ELF" | grep -q "SyncV first CSR" || fail "debug prints missing"
    strings "$ELF" | grep -q "tax audit week" || fail "weekly tax audit missing"
    strings "$ELF" | grep -q "tax_checks" || fail "accelerated week test missing"
    strings "$ELF" | grep -q "STEUERPRUEFUNG WOCHE" || fail "tax audit dialog missing"
    strings "$ELF" | grep -q "synagogue_checks" || fail "synagogue event checks missing"
    strings "$ELF" | grep -q "KNOBLAUCHZEHE" || fail "synagogue garlic item missing"
    strings "$ELF" | grep -q "SYNAGOGE WIEDER SICHER" || fail "synagogue resolve dialog missing"
    strings "$ELF" | grep -q "village_checks" || fail "village world checks missing"
    strings "$ELF" | grep -q "village buy building=" || fail "village shops missing"
    strings "$ELF" | grep -q "village deliver place=" || fail "village delivery missing"
    strings "$ELF" | grep -q "BERATER" || fail "village contact persons missing"
    strings "$ELF" | grep -q "phone event" || fail "phone side event missing"
    strings "$ELF" | grep -q "Hannel-Ohre" || fail "phone sentence missing"
    strings "$ELF" | grep -q "phone speech enqueue" || fail "phone speech path missing"
    strings "$ELF" | grep -q "telefon16le" || fail "telefon 16-bit decode missing"
    strings "$ELF" | grep -q "pak section load" || fail "disc chunk streaming missing"
    strings "$ELF" | grep -q "pak audio track" || fail "disc radio tracks missing"
    strings "$ELF" | grep -q "pak ambience" || fail "disc ambience missing"
    strings "$ELF" | grep -q "meshdefs count=" || fail "HD mesh defs missing"
    strings "$ELF" | grep -q "wandbild ready" || fail "wall picture texture missing"
    strings "$ELF" | grep -q "shot fired ammo=" || fail "shot sound/muzzle missing"
    strings "$ELF" | grep -q "wvm_checks" || fail "weapon visual self-test missing"
    strings "$ELF" | grep -q "corpse_checks" || fail "corpse/Muellabfuhr checks missing"
    strings "$ELF" | grep -q "corpse dead resident=" || fail "resident death output missing"
    strings "$ELF" | grep -q "MUELLABFUHR" || fail "Muellabfuhr call missing"
    strings "$ELF" | grep -q "STAATSBUERG" || fail "citizen fine missing"
    strings "$ELF" | grep -q "door enter" || fail "physical door enter missing"
    strings "$ELF" | grep -q "door exit" || fail "physical door exit missing"
    strings "$ELF" | grep -q "door open building=" || fail "physical door opening missing"
    strings "$ELF" | grep -q "door_checks" || fail "door self-test missing"
    strings "$ELF" | grep -q "section load" || fail "section streaming missing"
    strings "$ELF" | grep -q "limits meshes" || fail "engine limits summary missing"
    strings "$ELF" | grep -q "ovf=" || fail "overflow counters missing"
    strings "$ELF" | grep -q "osm world ready" || fail "real OSM Hesepe ring missing"
    strings "$ELF" | grep -q "interiors=8" || fail "8 physical-door interiors missing"
    if strings "$ELF" | grep -q "portal enter building="; then fail "portal teleport still present"; fi
    if strings "$ELF" | grep -q "portal exit building="; then fail "portal teleport still present"; fi
    if strings "$ELF" | grep -q "PORTAL-MARKER"; then fail "pink portal marker still present"; fi
    strings "$ELF" | grep -q "heim-halle" || fail "hall door transition missing"
    strings "$ELF" | grep -q "lauf_tempo" || fail "walk tempo lua config missing"
    strings "$ELF" | grep -q "voice clip enqueue clip=" || fail "voice bank missing"
    strings "$ELF" | grep -q "mission voice start idx=" || fail "mission start voices missing"
    strings "$ELF" | grep -q "mission voice mid idx=" || fail "mission mid voices missing"
    strings "$ELF" | grep -q "mission voice fail idx=" || fail "mission fail voices missing"
    strings "$ELF" | grep -q "kirche" || fail "Hesepe church missing"
    strings "$ELF" | grep -q "bahnhof" || fail "Hesepe station missing"
    strings "$ELF" | grep -q "OSTLANDSTRASSE" || fail "Ostlandstrasse sign missing"
    strings "$ELF" | grep -q "ALFHAUSENER STRASSE" || fail "Dichte2 Alfhausener sign missing"
    strings "$ELF" | grep -q "BRAMSCHER STRASSE" || fail "Dichte2 Bramscher sign missing"
    strings "$ELF" | grep -q "haus41" || fail "Dichte2 new houses missing"
    strings "$ELF" | grep -q "audio ready" || fail "audio layer missing"
    strings "$ELF" | grep -q "textures ready" || fail "texture upload missing"
    strings "$ELF" | grep -q "pad_direct ready" || fail "direct pad layer missing"
    strings "$ELF" | grep -q "lua script ready" || fail "lua layer missing"
    strings "$ELF" | grep -q "bank credit hired" || fail "bank credit missing"
    strings "$ELF" | grep -q "player moved" || fail "movement log missing"
    strings "$ELF" | grep -q "player pitch" || fail "view pitch log missing"
    strings "$ELF" | grep -q "rom0:PADMAN" || fail "rom0 padman load missing"
    strings "$ELF" | grep -q "AUDSRV.IRX" || fail "disc audsrv load missing"
    strings "$ELF" | grep -q "mission done idx=" || fail "lua missions missing"
    strings "$ELF" | grep -q "MISSION %d/10" || fail "mission HUD line missing"
    strings "$ELF" | grep -q "traffic ready" || fail "traffic layer missing"
    strings "$ELF" | grep -q "traffic honk" || fail "traffic honk missing"
    strings "$ELF" | grep -q "walker talk" || fail "walker talk missing"
    strings "$ELF" | grep -q "camera thirdperson" || fail "camera toggle missing"
    strings "$ELF" | grep -q "pause open" || fail "pause panel missing"
    strings "$ELF" | grep -q "rank up" || fail "rank system missing"
    strings "$ELF" | grep -q "HESEPE-LEGENDE" || fail "top rank missing"
    strings "$ELF" | grep -q "resident joined" || fail "resident join missing"
    strings "$ELF" | grep -q "upgrade bought idx=" || fail "incremental upgrades missing"
    strings "$ELF" | grep -q "incremental_checks" || fail "incremental self-test missing"
    strings "$ELF" | grep -q "bulli_weather_checks" || fail "bulli/weather self-test missing"
    strings "$ELF" | grep -q "bulli upgrade kind=" || fail "bulli upgrades missing"
    strings "$ELF" | grep -q "weather state=" || fail "weather cycle missing"
    strings "$ELF" | grep -q "staff hired" || fail "staff hiring missing"
    strings "$ELF" | grep -q "milestone unlocked" || fail "milestones missing"
    strings "$ELF" | grep -q "MEILENSTEIN" || fail "milestone toast missing"
    strings "$ELF" | grep -q "staff passive tick" || fail "staff passive missing"
    strings "$ELF" | grep -q "SELECT=SECURITY" || fail "synagogue SELECT call missing"
    strings "$ELF" | grep -q "synagogue timeout" || fail "synagogue timeout missing"
    strings "$ELF" | grep -q "complaint banner resident=" || fail "complaint banner missing"
    strings "$ELF" | grep -q "tageskreis channel start" || fail "tageskreis channel missing"
    strings "$ELF" | grep -q "story chapter done idx=" || fail "storyline chapters missing"
    strings "$ELF" | grep -q "story complete chapters=6" || fail "storyline finale missing"
    strings "$ELF" | grep -q "dpad active=" || fail "dpad single-direction filter missing"
    strings "$ELF" | grep -q "quality level=" || fail "frame-stable quality level missing"
    strings "$ELF" | grep -q "what=voice queued" || fail "voice queue handover missing"
    strings "$ELF" | grep -q "what=speech queued" || fail "speech queue handover missing"
    strings "$ELF" | grep -q "dpad inventory scroll" || fail "dpad inventory scroll missing"
    strings "$ELF" | grep -q "player jump chain=" || fail "jump missing"
    strings "$ELF" | grep -q "player land fall=" || fail "jump landing missing"
    strings "$ELF" | grep -q "player hurt dmg=" || fail "player damage missing"
    strings "$ELF" | grep -q "melee hit npc=" || fail "melee damage missing"
    strings "$ELF" | grep -q "shot person wound" || fail "person shot wound missing"
    strings "$ELF" | grep -q "car stolen idx=" || fail "car theft missing"
    strings "$ELF" | grep -q "notoriety stars=" || fail "notoriety missing"
    strings "$ELF" | grep -q "player busted" || fail "bust missing"
    strings "$ELF" | grep -q "police car pursuit" || fail "police car pursuit missing"
    strings "$ELF" | grep -q "select pressed weapon=faust_only" || fail "SELECT feedback missing"
    strings "$ELF" | grep -q "wealth_checks" || fail "private wealth checks missing"
    strings "$ELF" | grep -q "priv house bought" || fail "private house buy missing"
    strings "$ELF" | grep -q "priv car bought" || fail "private car buy missing"
    strings "$ELF" | grep -q "robbery triggered" || fail "robbery event missing"
    strings "$ELF" | grep -q "FOLGESTOERUNG" || fail "robbery consequence missing"
    strings "$ELF" | grep -q "withdrawal active" || fail "withdrawal missing"
    strings "$ELF" | grep -q "seminar enrolled" || fail "rehab seminar missing"
    strings "$ELF" | grep -q "assessment pass" || fail "psychological assessment missing"
    strings "$ELF" | grep -q "Wohlstand" || fail "wealth display missing"
    strings "$ELF" | grep -q "clock hour=" || fail "clock hour log missing"
    strings "$ELF" | grep -q "STORY K%d" || fail "story HUD/hint missing"
    strings "$ELF" | grep -q "darkhumor_c1c3_checks" || fail "darkhumor C1-C3 self-test missing"
    strings "$ELF" | grep -q "HERMANN HAT SICH VERLAUFT" || fail "demenz warning missing"
    strings "$ELF" | grep -q "HERMANN WIEDER DA" || fail "demenz resolve missing"
    strings "$ELF" | grep -q "HERMANN STEHT IM FLUR" || fail "demenz timeout missing"
    strings "$ELF" | grep -q "demenz_start" || fail "demenz start log missing"
    strings "$ELF" | grep -q "demenz_ok" || fail "demenz_ok log missing"
    strings "$ELF" | grep -q "KOT IM FLUR" || fail "kot hallway warning missing"
    strings "$ELF" | grep -q "WEGGEWISCHT" || fail "kot clean dialog missing"
    strings "$ELF" | grep -q "WC WIEDER FREI" || fail "kot resolved dialog missing"
    strings "$ELF" | grep -q "DIE HALLE STINKT" || fail "kot stink complaint missing"
    strings "$ELF" | grep -q "kot_spawn" || fail "kot spawn log missing"
    strings "$ELF" | grep -q "SPRENGWESTE" || fail "sprengweste event missing"
    strings "$ELF" | grep -q "weste_entschaerft" || fail "weste defuse log missing"
    strings "$ELF" | grep -q "weste_exploded" || fail "weste explosion log missing"
    strings "$ELF" | grep -q "weste_countdown" || fail "weste countdown log missing"
    strings "$ELF" | grep -q "bed_arson_checks" || fail "bed arson self-test missing"
    strings "$ELF" | grep -q "BETTBRAND" || fail "bed fire message missing"
    strings "$ELF" | grep -q "BRANDSTIFTER" || fail "arsonist HUD missing"
    strings "$ELF" | grep -q "FEUERWEHRINSPEKTOR" || fail "fire inspector event missing"
    strings "$ELF" | grep -q "gambling_den_checks" || fail "gambling den checks missing"
    strings "$ELF" | grep -q "gambling_den built" || fail "gambling den build missing"
    strings "$ELF" | grep -q "ASYLANTEN-CASINO" || fail "gambling den sign missing"
    strings "$ELF" | grep -q "gambling_den spin" || fail "gambling den spin missing"
    strings "$ELF" | grep -q "ROULETTE-HINTERZIMMER" || fail "gambling den room missing"
    strings "$ELF" | grep -q "mob_mentality_checks" || fail "mob mentality checks missing"
    strings "$ELF" | grep -q "DIE MEUTE KOMMT" || fail "mob banner missing"
    strings "$ELF" | grep -q "PRUEGELSTRAFE" || fail "mob penalty missing"
    strings "$ELF" | grep -q "\[mob\] member hit" || fail "mob member hit missing"
    strings "$ELF" | grep -q "mob_checkpoint_checks" || fail "mob checkpoint roundtrip missing"
    strings "$ELF" | grep -q "combat_expansion_checks" || fail "combat expansion self-test missing"
    strings "$ELF" | grep -q "substance_checks" || fail "substance self-test missing"
    strings "$ELF" | grep -q "razor_checks" || fail "razor self-test missing"
    strings "$ELF" | grep -q "ghost_checks" || fail "ghost self-test missing"
    strings "$ELF" | grep -q "air_checks" || fail "air-shot staffel self-test missing"
    strings "$ELF" | grep -q "WAFFEN-WILLI" || fail "weapon dealer Willi missing"
    strings "$ELF" | grep -q "SCHLAGRING" || fail "brass-ring slot missing"
    strings "$ELF" | grep -q "ELEKTROSCHOCKER" || fail "taser slot missing"
    strings "$ELF" | grep -q "HINTERHOF-BOXKAMPF" || fail "backyard boxing bout missing"
else
    fail "readelf/nm not found under $PS2DEV_DIR"
fi
[ -z "$VERDICT" ] && note "static checks ok"
if [ -n "$VERDICT" ]; then
    echo "VERIFY_FAIL"
    exit 1
fi

# -------------------------------------------------------- emulator search
note "3/3 emulator run"
MODE=""
PCSX2_BIN_FOUND=""
if [ -n "${PCSX2_BIN:-}" ] && [ -x "${PCSX2_BIN:-}" ]; then
    MODE=native; PCSX2_BIN_FOUND="$PCSX2_BIN"
elif command -v flatpak >/dev/null 2>&1 && flatpak list --app 2>/dev/null | grep -q net.pcsx2.PCSX2; then
    MODE=flatpak; PCSX2_BIN_FOUND=flatpak
elif [ -x /tmp/squashfs-root/usr/bin/pcsx2-qt ]; then
    MODE=appimage; PCSX2_BIN_FOUND=/tmp/squashfs-root/usr/bin/pcsx2-qt
elif [ -n "${PCSX2_APPIMAGE:-}" ] && [ -f "${PCSX2_APPIMAGE:-}" ]; then
    (cd /tmp && "$PCSX2_APPIMAGE" --appimage-extract >/dev/null 2>&1)
    MODE=appimage; PCSX2_BIN_FOUND=/tmp/squashfs-root/usr/bin/pcsx2-qt
else
    note "no PCSX2 found (set PCSX2_BIN or PCSX2_APPIMAGE). Static checks only."
    echo "VERIFY_STATIC_ONLY"
    exit 0
fi
note "emulator mode: $MODE ($PCSX2_BIN_FOUND)"

if [ "$MODE" = flatpak ]; then
    LOG_FILE="$HOME/.var/app/net.pcsx2.PCSX2/config/PCSX2/logs/emulog.txt"
    FINI="$HOME/.var/app/net.pcsx2.PCSX2/config/PCSX2/inis/PCSX2.ini"
    if [ -f "$FINI" ]; then
        # EE printf reaches emulog only with IOP console + file logging
        sed -i 's/^EnableIOPConsole = false/EnableIOPConsole = true/; s/^EnableFileLogging = false/EnableFileLogging = true/' "$FINI" 2>/dev/null
        grep -q "^\[Logging\]" "$FINI" || printf '\n[Logging]\nEnableIOPConsole = true\nEnableFileLogging = true\n' >> "$FINI"
    fi
    note "running flatpak PCSX2 for up to ${RUN_SECONDS}s (uses your config/BIOS)..."
    timeout "$RUN_SECONDS" flatpak run net.pcsx2.PCSX2 "$ELF" \
        > /tmp/poc-ps2-verify-pcsx2.log 2>&1
    if [ -f "$LOG_FILE" ] && grep -q "frame 0" "$LOG_FILE" 2>/dev/null; then
        echo "VERIFY_PASS"; exit 0
    fi
    if [ -f "$LOG_FILE" ]; then
        grep -E "ELF Loading|entry point|frame |SyncV|ready|BIOS" "$LOG_FILE" | tail -8
        grep -q "with entry point at 0x" "$LOG_FILE" || fail "ELF did not reach execution in emulator log"
        [ -z "$VERDICT" ] && fail "no frame lines in log (hangs before first frame)"
    else
        fail "no emulog found at $LOG_FILE"
    fi
    echo "VERIFY_FAIL"; exit 1
fi

# native/appimage: python helper manages Xvfb (TCP) + PCSX2 + log polling.
# Two phases: first launch creates the full config (wizard may appear),
# then the wizard flag is switched off and the real run happens.
note "running PCSX2 via python helper for up to ${RUN_SECONDS}s..."
python3 - "$PCSX2_BIN_FOUND" "$ELF" "$RUN_SECONDS" <<'PYEOF'
import os
import subprocess
import sys
import time

BIN, ELF, RUN_SECONDS = sys.argv[1], sys.argv[2], int(sys.argv[3])
VHOME = '/tmp/poc-ps2-verify-home'
INI = VHOME + '/.config/PCSX2/inis/PCSX2.ini'
LOG = VHOME + '/.config/PCSX2/logs/emulog.txt'
os.makedirs(VHOME, exist_ok=True)
os.makedirs(os.path.dirname(INI), exist_ok=True)
os.makedirs(os.path.dirname(LOG), exist_ok=True)

env = {
    **os.environ,
    'HOME': VHOME,
    'DISPLAY': 'localhost:99',
    'QT_QPA_PLATFORM': 'xcb',
    'LIBGL_ALWAYS_SOFTWARE': '1',
    'VK_ICD_FILENAMES': '/usr/share/vulkan/icd.d/lvp_icd.json',
    'LD_LIBRARY_PATH': '/tmp/squashfs-root/usr/lib',
    'QT_PLUGIN_PATH': '/tmp/squashfs-root/usr/lib/qt6/plugins',
    'DBUS_SESSION_BUS_ADDRESS': 'unix:path=/tmp/dbus-none',
    'SDL_AUDIODRIVER': 'dummy',
}
for stale in ('/tmp/.X99-lock', '/tmp/.X11-unix/X99'):
    try:
        os.unlink(stale)
    except Exception:
        pass
xvfb = subprocess.Popen(
    ['Xvfb', ':99', '-screen', '0', '1280x800x24', '-listen', 'tcp', '-ac'],
    stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
time.sleep(2)


def log_text():
    try:
        return open(LOG, errors='replace').read()
    except Exception:
        return ''


def launch(wait_seconds, poll):
    proc = subprocess.Popen(
        [BIN, ELF],
        stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
        env=env, cwd='/tmp/squashfs-root')
    result = None
    executed = False
    deadline = time.time() + wait_seconds
    try:
        while time.time() < deadline:
            if poll:
                text = log_text()
                if 'with entry point at 0x' in text:
                    executed = True
                if 'frame 0' in text:
                    result = 'PASS'
                    break
                if 'requires a PlayStation 2 BIOS' in text:
                    result = 'BLOCKED'
                    break
            if proc.poll() is not None:
                break
            time.sleep(1)
    finally:
        if proc.poll() is None:
            proc.terminate()
            try:
                proc.wait(timeout=5)
            except Exception:
                proc.kill()
    return result, executed


try:
    # phase A: let PCSX2 create its full config/wizard state
    # (first launch needs ~35s here before it writes its ini)
    launch(35, poll=False)
    # switch the setup wizard off in the created ini
    if os.path.exists(INI):
        t = open(INI).read()
        t = t.replace('SetupWizardIncomplete = true',
                      'SetupWizardIncomplete = false')
        t = t.replace('SetupWizardIncomplete=true',
                      'SetupWizardIncomplete=false')
        # EE printf reaches emulog only with IOP console + file logging
        if '[Logging]' in t:
            t = t.replace('EnableIOPConsole = false', 'EnableIOPConsole = true')
            t = t.replace('EnableIOPConsole=false', 'EnableIOPConsole=true')
            t = t.replace('EnableFileLogging = false', 'EnableFileLogging = true')
            t = t.replace('EnableFileLogging=false', 'EnableFileLogging=true')
            if 'EnableIOPConsole' not in t:
                t = t.replace('[Logging]', '[Logging]\nEnableIOPConsole = true\nEnableFileLogging = true', 1)
        else:
            t += '\n[Logging]\nEnableIOPConsole = true\nEnableFileLogging = true\n'
        # Null audio backend: hosts without a sound device otherwise get
        # a modal Cubeb error dialog that blocks the emulator window.
        t = t.replace('Backend = Cubeb', 'Backend = Null')
        t = t.replace('Backend=Cubeb', 'Backend=Null')
        if '[SPU2/Output]' in t and 'Backend' not in t.split('[SPU2/Output]', 1)[1].split('[', 1)[0]:
            t = t.replace('[SPU2/Output]', '[SPU2/Output]\nBackend = Null', 1)
        open(INI, 'w').write(t)
    # phase B: real run with log polling
    result, executed = launch(RUN_SECONDS, poll=True)
    if not result and executed and 'frame 1' in log_text():
        result = 'PASS'
    if not result:
        result = 'FAIL'
    if result == 'PASS':  # Dunkelhumor-Welle 2: Boot-Selbsttests muessen fail=0 melden
        import re
        for name in ('substance_checks', 'razor_checks', 'ghost_checks'):
            m = re.search(name + r' pass=(\d+) fail=(\d+)', log_text())
            print(name.upper() + '=' + (m.group(0) if m else 'MISSING'), flush=True)
            if not m or m.group(2) != '0':
                result = 'FAIL'
        if 'air_checks ok=1' not in log_text():
            print('AIR_CHECKS=MISSING', flush=True)
            result = 'FAIL'
    print('RESULT=' + result, flush=True)
    if result == 'FAIL':
        sys.exit(1)
    print('--- decisive log lines ---', flush=True)
    for ln in log_text().splitlines():
        if any(k in ln for k in ('ELF Loading', 'entry point', 'frame ',
                                 'SyncV', 'ready', 'BIOS')):
            print(ln[-220:], flush=True)
finally:
    xvfb.terminate()
PYEOF
PYRC=$?
if [ "$PYRC" != "0" ]; then
    echo "VERIFY_FAIL (emulator/selftest failed, see RESULT above)"
    exit 1
fi

# ---------------------------------------------------------- ISO-Gleichheit
# Die Boot-ELF auf der Disc (SLES_999.99) muss hashgleich zur gebauten
# poc_ps2.elf sein. Nur geprueft, wenn ISO und isoinfo vorhanden sind;
# sonst Hinweis ohne Fehler (Disc wird mit make_iso.sh gebaut).
ISO="$HERE/poc_ps2.iso"
if [ -s "$ISO" ] && command -v isoinfo >/dev/null 2>&1; then
    DISC_SHA=$(isoinfo -i "$ISO" -x "/SLES_999.99;1" 2>/dev/null | sha256sum | cut -d' ' -f1)
    ELF_SHA=$(sha256sum "$ELF" | cut -d' ' -f1)
    if [ "$DISC_SHA" = "$ELF_SHA" ]; then
        note "ISO boot ELF identical to poc_ps2.elf ($ELF_SHA)"
    else
        fail "ISO boot ELF differs from poc_ps2.elf"
    fi
else
    note "ISO check skipped (no ISO or no isoinfo)"
fi

LOGF=/tmp/poc-ps2-verify-home/.config/PCSX2/logs/emulog.txt
if grep -q "frame 0" "$LOGF" 2>/dev/null; then
    echo "VERIFY_PASS"; exit 0
fi
if grep -q "requires a PlayStation 2 BIOS" "$LOGF" 2>/dev/null; then
    blocked "PCSX2 here has no BIOS file (legal PS2 BIOS required)"
    echo "VERIFY_BLOCKED"; exit 2
fi
fail "emulator run did not reach first frame (see log above)"
echo "VERIFY_FAIL"
exit 1
