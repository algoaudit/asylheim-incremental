#!/usr/bin/env bash
# Baut den RenderWare/librw-Testraum fuer die PlayStation 2.
# Voraussetzung: ps2dev-Toolchain unter renderware/ps2dev.
# Fehlt sie, wird das fertige Paket von ps2dev geladen und entpackt:
#   https://github.com/ps2dev/ps2dev/releases/download/latest/ps2dev-ubuntu-latest.tar.gz
set -euo pipefail

HERE="$(cd "$(dirname "$0")" && pwd)"
PS2DEV_DIR="$HERE/../ps2dev-v120"

if [ ! -x "$PS2DEV_DIR/ee/bin/ee-g++" ]; then
    echo "ps2dev v1.2.0 toolchain missing, downloading prebuilt tarball..."
    mkdir -p "$HERE/../dl" "$PS2DEV_DIR"
    curl -L --fail -o "$HERE/../dl/ps2dev-v120.tar.gz" \
        https://github.com/ps2dev/ps2dev/releases/download/v1.2.0/ps2dev-ubuntu-latest.tar.gz
    tar -xzf "$HERE/../dl/ps2dev-v120.tar.gz" --strip-components 1 -C "$PS2DEV_DIR"
fi

# The VU assembler is called ee-dvp-as by librw's build rules.
ln -sf "../../dvp/bin/dvp-as" "$PS2DEV_DIR/ee/bin/ee-dvp-as"
cd "$HERE"

make -j"$(nproc)" PS2DEV="$PS2DEV_DIR" "$@"

# Result is a single self-contained file: the IOP boot modules
# (sio2man, padman) are embedded in the ELF and loaded from memory.
ls -lh poc_ps2.elf
file poc_ps2.elf
