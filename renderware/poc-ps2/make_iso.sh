#!/usr/bin/env bash
# Baut aus poc_ps2.elf eine bootfaehige PS2-Disc-Datei (ISO 9660).
# Disc-Layout (klassisch, ohne Sony-SDK):
#   SYSTEM.CNF   -> BOOT2 = cdrom0:\SLES_999.99;1  (PAL)
#   SLES_999.99  -> Kopie der ELF (Boot-ELF der Disc)
# Die ELF selbst bleibt unveraendert eine einzelne eigenstaendige Datei:
# Die IOP-Module sio2man.irx und padman.irx sind in ihr eingebettet
# (build/obj/embedded/*_embed.o, siehe Makefile) und werden zur
# Laufzeit aus dem Speicher geladen - sie liegen NICHT lose auf der Disc.
# Ergebnis: poc_ps2.iso (ISO 9660, genisoimage/mkisofs, Ebene 1 = 8.3-Namen).
# CHD wird hier bewusst nicht erzeugt; sie wird getrennt aus der ISO
# gebaut (chdman unter /tmp/asylheim-chd, siehe AUFTRAGSSTAND).
set -euo pipefail

HERE="$(cd "$(dirname "$0")" && pwd)"
ELF="$HERE/poc_ps2.elf"
ISO="$HERE/poc_ps2.iso"
STAGE="$HERE/build/disc"
BOOTNAME="SLES_999.99"

if [ ! -s "$ELF" ]; then
    echo "[make_iso] ELF fehlt, baue sie zuerst mit build.sh ..."
    bash "$HERE/build.sh"
fi

for tool in genisoimage isoinfo file sha256sum; do
    command -v "$tool" >/dev/null 2>&1 || { echo "[make_iso] FAIL: $tool fehlt"; exit 1; }
done

rm -rf "$STAGE"
mkdir -p "$STAGE"
cp "$ELF" "$STAGE/$BOOTNAME"
# Lua-Skriptschicht: SCRIPTS.LUA (8.3) liegt neben der Boot-ELF auf
# der Disc und wird zur Laufzeit ueber cdrom0: geladen (Fallback in
# der ELF: eingebaute Standardwerte).
if [ -f "$HERE/scripts.lua" ]; then
    cp "$HERE/scripts.lua" "$STAGE/SCRIPTS.LUA"
    echo "[make_iso] SCRIPTS.LUA auf die Disc gelegt"
else
    echo "[make_iso] scripts.lua fehlt - Spiel nutzt eingebaute Werte"
fi
# Disc-Datenpack R15: HESEPE.PAK (Chunk-Geometrie + Radio-Tracks,
# tools/gen_hesepe_pak.py). Fehlt sie, wird sie hier erzeugt.
if [ ! -f "$HERE/HESEPE.PAK" ]; then
    echo "[make_iso] HESEPE.PAK fehlt - erzeuge sie mit gen_hesepe_pak.py ..."
    python3 "$HERE/tools/gen_hesepe_pak.py"
fi
if [ -f "$HERE/HESEPE.PAK" ]; then
    cp "$HERE/HESEPE.PAK" "$STAGE/HESEPE.PAK"
    echo "[make_iso] HESEPE.PAK auf die Disc gelegt"
else
    echo "[make_iso] WARNUNG: HESEPE.PAK fehlt - Spiel laeuft ohne Disc-Chunks"
fi
# Audio-Modul: wird zur Laufzeit echt von der Disc geladen
# (cdrom0:\AUDSRV.IRX;1) - im Emulator starten Module aus dem
# Speicher nicht, Disc-Ladungen dagegen schon (belegt).
AUDSRV_SRC="$HERE/../ps2dev-v120/ps2sdk/iop/irx/audsrv.irx"
if [ -f "$AUDSRV_SRC" ]; then
    cp "$AUDSRV_SRC" "$STAGE/AUDSRV.IRX"
    echo "[make_iso] AUDSRV.IRX auf die Disc gelegt"
else
    echo "[make_iso] HINWEIS: audsrv.irx fehlt unter $AUDSRV_SRC - Audio nutzt eingebettete Kopie"
fi
printf 'BOOT2 = cdrom0:\\%s;1\r\nVER = 1.00\r\nVMODE = PAL\r\n' "$BOOTNAME" > "$STAGE/SYSTEM.CNF"

echo "[make_iso] Disc-Struktur: $STAGE"
ls -lh "$STAGE"
cat "$STAGE/SYSTEM.CNF"

# R17: Boot-ELF zuerst auf die Disc legen. Liegt SLES_999.99 hinter dem
# 969-MB-Pack (Sektor ~473000), schlägt der BIOS-loadelf mit "open fail"
# fehl und die Disc startet in PCSX2 nicht (direkter ELF-Start geht).
# genisoimage -sort: hoeheres Gewicht = weiter vorn auf dem Medium.
SORTFILE="$HERE/build/disc-sort.txt"
mkdir -p "$HERE/build"
{
    echo "./SLES_999.99 100000"
    echo "./SYSTEM.CNF 90000"
    echo "./SCRIPTS.LUA 80000"
    echo "./AUDSRV.IRX 70000"
    echo "./HESEPE.PAK 1"
} > "$SORTFILE"
(cd "$STAGE" && genisoimage -o "$ISO" -V "EXKREMENTE_IM_ASYLHEIM" -iso-level 1 -sort "$SORTFILE" .)

echo "[make_iso] ISO-Inhalt:"
isoinfo -i "$ISO" -l
echo "[make_iso] SYSTEM.CNF auf der Disc:"
isoinfo -i "$ISO" -x "/SYSTEM.CNF;1" | tr -d '\r'
echo "[make_iso] Boot-ELF auf der Disc identisch zur ELF:"
isoinfo -i "$ISO" -x "/$BOOTNAME;1" | sha256sum
sha256sum "$ELF"
if isoinfo -i "$ISO" -l 2>/dev/null | grep -q "SCRIPTS.LUA"; then
    echo "[make_iso] SCRIPTS.LUA auf der Disc vorhanden:"
    isoinfo -i "$ISO" -x "/SCRIPTS.LUA;1" | head -3
else
    echo "[make_iso] HINWEIS: keine SCRIPTS.LUA auf der Disc"
fi

ls -lh "$ISO"
file "$ISO"
sha256sum "$ISO"
echo "MAKE_ISO_OK $ISO"
