#!/usr/bin/env bash
# Baut poc_ps2.chd aus poc_ps2.iso mit chdman (System-PATH oder /tmp/asylheim-chd).
set -euo pipefail

HERE="$(cd "$(dirname "$0")" && pwd)"
ISO="$HERE/poc_ps2.iso"
CHD="$HERE/poc_ps2.chd"

if [ ! -s "$ISO" ]; then
    echo "[make_chd] FAIL: $ISO fehlt" >&2
    exit 1
fi

CHDMAN=""
if command -v chdman >/dev/null 2>&1; then
    CHDMAN="$(command -v chdman)"
elif [ -x /tmp/asylheim-chd/tools/usr/bin/chdman ]; then
    CHDMAN="/tmp/asylheim-chd/tools/usr/bin/chdman"
    export LD_LIBRARY_PATH="/tmp/asylheim-chd/lib/usr/lib/x86_64-linux-gnu:${LD_LIBRARY_PATH:-}"
else
    echo "[make_chd] FAIL: chdman nicht gefunden" >&2
    exit 1
fi

"$CHDMAN" createcd --force -i "$ISO" -o "$CHD"
"$CHDMAN" verify -i "$CHD"
"$CHDMAN" info -i "$CHD"
ls -lh "$CHD"
sha256sum "$CHD"
echo "MAKE_CHD_OK $CHD"
