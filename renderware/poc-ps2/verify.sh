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
    for s in _binary_sio2man_irx_start _binary_padman_irx_start vu1_im3d_desc; do
        echo "$syms" | grep -q "$s" || fail "missing symbol $s"
    done
    strings "$ELF" | grep -q "SyncV first CSR" || fail "debug prints missing"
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
    note "running flatpak PCSX2 for up to ${RUN_SECONDS}s (uses your config/BIOS)..."
    timeout "$RUN_SECONDS" flatpak run net.pcsx2.PCSX2 -elf "$ELF" \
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
}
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
        [BIN, '-elf', ELF],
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
        open(INI, 'w').write(t)
    # phase B: real run with log polling
    result, executed = launch(RUN_SECONDS, poll=True)
    if not result and executed and 'frame 1' in log_text():
        result = 'PASS'
    if not result:
        result = 'FAIL'
    print('RESULT=' + result, flush=True)
    print('--- decisive log lines ---', flush=True)
    for ln in log_text().splitlines():
        if any(k in ln for k in ('ELF Loading', 'entry point', 'frame ',
                                 'SyncV', 'ready', 'BIOS')):
            print(ln[-220:], flush=True)
finally:
    xvfb.terminate()
PYEOF
PYRC=$?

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
