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
#
# Speichersparender Lauf (Patch 323-disc):
# - Pro Lauf ein privater mktemp-Ordner unter build/ statt des festen
#   build/disc. Parallel-Laufe stoeren sich nicht gegenseitig.
# - Unveraenderliche Eingaben (ELF, scripts.lua, HESEPE.PAK, audsrv.irx)
#   werden hart verlinkt statt kopiert. Schlaegt der Link fehl (z. B.
#   fremdes Dateisystem), faellt der Lauf auf eine Kopie zurueck.
#   Staging-Dateien werden danach nie beschrieben; die Originale
#   bleiben unveraendert, die Disc-Reihenfolge (Sortierung) ebenso.
# - Die ISO wird unter eigenem Temp-Namen gebaut, geprueft und erst
#   dann atomar an ihre Stelle bewegt. Ein Fehlschlag laesst die
#   vorhandene poc_ps2.iso unveraendert.
# - Der private Ordner wird per Trap immer entfernt (nur nach
#   Eigentumsnachweis ueber die Markerdatei). Es bleibt nichts liegen.
# - Ein alter Ordner build/disc wird bewusst nicht angefasst. Er ist
#   ein reines Duplikat der alten Fassung und kann von Hand entfernt
#   werden; dieses Skript loescht keine fremden oder festen Pfade.
set -euo pipefail

HERE="$(cd "$(dirname "$0")" && pwd)"
ELF="$HERE/poc_ps2.elf"
ISO="$HERE/poc_ps2.iso"
BUILD="$HERE/build"
BOOTNAME="SLES_999.99"

if [ ! -s "$ELF" ]; then
    echo "[make_iso] ELF fehlt, baue sie zuerst mit build.sh ..."
    bash "$HERE/build.sh"
fi

for tool in genisoimage isoinfo file sha256sum; do
    command -v "$tool" >/dev/null 2>&1 || { echo "[make_iso] FAIL: $tool fehlt"; exit 1; }
done

# --- Privater Staging-Ordner fuer genau diesen Lauf ---
mkdir -p "$BUILD"
TMPROOT="$(mktemp -d "$BUILD/.make-iso.XXXXXXXX")"
STAGE="$TMPROOT/disc"
mkdir -p "$STAGE"
printf '%s\n' "$$" > "$TMPROOT/.make-iso-owner"
# Temp-ISO im Zielverzeichnis: das spaetere mv ist dann ein atomares
# Rename auf demselben Dateisystem.
ISO_TMP="$(mktemp "$HERE/.poc_ps2.iso.tmp.XXXXXX")"

cleanup() {
    # Nur den eigenen, per Marker nachgewiesenen Ordner entfernen.
    case "${TMPROOT:-}" in
        "$BUILD"/.make-iso.*) ;;
        *) TMPROOT="" ;;
    esac
    if [ -n "${TMPROOT:-}" ] && [ -d "$TMPROOT" ] \
        && [ -f "$TMPROOT/.make-iso-owner" ] \
        && [ "$(cat "$TMPROOT/.make-iso-owner" 2>/dev/null)" = "$$" ]; then
        rm -rf -- "$TMPROOT"
    fi
    if [ -n "${ISO_TMP:-}" ] && [ -f "$ISO_TMP" ]; then
        rm -f -- "$ISO_TMP"
    fi
}
trap cleanup EXIT
trap 'exit 130' INT
trap 'exit 143' TERM

if [ -e "$BUILD/disc" ]; then
    echo "[make_iso] HINWEIS: $BUILD/disc gehoert zur alten Fassung, wird nicht benutzt und nicht geloescht"
fi

# Eingabe ins Staging legen: erst Hardlink (0 Bytes Zusatz), dann Kopie
# als Fallback fuer getrennte Dateisysteme. Die verlinkten Dateien
# werden hier und im Folgenden niemals beschrieben.
link_or_copy() {
    local src="$1" dst="$2"
    if ln -- "$src" "$dst" 2>/dev/null; then
        return 0
    fi
    echo "[make_iso] Hardlink nicht moeglich, kopiere: $src"
    rm -f -- "$dst"
    cp -- "$src" "$dst"
}

check_size() {
    local src="$1" dst="$2" s_size d_size
    s_size="$(stat -c %s -- "$src")"
    d_size="$(stat -c %s -- "$dst")"
    if [ "$s_size" != "$d_size" ]; then
        echo "[make_iso] FAIL: Staging-Groesse abweichend: $src ($s_size) != $dst ($d_size)" >&2
        exit 1
    fi
}

link_or_copy "$ELF" "$STAGE/$BOOTNAME"
check_size "$ELF" "$STAGE/$BOOTNAME"
# Lua-Skriptschicht: SCRIPTS.LUA (8.3) liegt neben der Boot-ELF auf
# der Disc und wird zur Laufzeit ueber cdrom0: geladen (Fallback in
# der ELF: eingebaute Standardwerte).
if [ -f "$HERE/scripts.lua" ]; then
    link_or_copy "$HERE/scripts.lua" "$STAGE/SCRIPTS.LUA"
    check_size "$HERE/scripts.lua" "$STAGE/SCRIPTS.LUA"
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
    link_or_copy "$HERE/HESEPE.PAK" "$STAGE/HESEPE.PAK"
    check_size "$HERE/HESEPE.PAK" "$STAGE/HESEPE.PAK"
    echo "[make_iso] HESEPE.PAK auf die Disc gelegt"
else
    echo "[make_iso] WARNUNG: HESEPE.PAK fehlt - Spiel laeuft ohne Disc-Chunks"
fi
# Audio-Modul: wird zur Laufzeit echt von der Disc geladen
# (cdrom0:\AUDSRV.IRX;1) - im Emulator starten Module aus dem
# Speicher nicht, Disc-Ladungen dagegen schon (belegt).
AUDSRV_SRC="$HERE/../ps2dev-v120/ps2sdk/iop/irx/audsrv.irx"
if [ -f "$AUDSRV_SRC" ]; then
    link_or_copy "$AUDSRV_SRC" "$STAGE/AUDSRV.IRX"
    check_size "$AUDSRV_SRC" "$STAGE/AUDSRV.IRX"
    echo "[make_iso] AUDSRV.IRX auf die Disc gelegt"
else
    echo "[make_iso] HINWEIS: audsrv.irx fehlt unter $AUDSRV_SRC - Audio nutzt eingebettete Kopie"
fi
printf 'BOOT2 = cdrom0:\\%s;1\r\nVER = 1.00\r\nVMODE = PAL\r\n' "$BOOTNAME" > "$STAGE/SYSTEM.CNF"

echo "[make_iso] Disc-Struktur: $STAGE"
ls -lh "$STAGE"
cat "$STAGE/SYSTEM.CNF"

# R17: Boot-ELF zuerst auf die Disc legen. Liegt SLES_999.99 hinter dem
# 969-MB-Pack (Sektor ~473000), schlaegt der BIOS-loadelf mit "open fail"
# fehl und die Disc startet in PCSX2 nicht (direkter ELF-Start geht).
# genisoimage -sort: hoeheres Gewicht = weiter vorn auf dem Medium.
SORTFILE="$TMPROOT/disc-sort.txt"
{
    # Reserve sector 257 for the PS2 DVD driver's little-endian path table.
    if [ -f "$STAGE/HESEPE.PAK" ] && [ "$(stat -c %s "$STAGE/HESEPE.PAK")" -gt 700000000 ]; then
        dd if=/dev/zero of="$STAGE/DVDPAD.BIN" bs=2048 count=240 status=none
        echo "./DVDPAD.BIN 110000"
    fi
    echo "./SLES_999.99 100000"
    echo "./SYSTEM.CNF 90000"
    echo "./SCRIPTS.LUA 80000"
    echo "./AUDSRV.IRX 70000"
    echo "./HESEPE.PAK 1"
} > "$SORTFILE"
(cd "$STAGE" && genisoimage -o "$ISO_TMP" -V "EXKREMENTE_IM_ASYLHEIM" -iso-level 1 -sort "$SORTFILE" .)

if [ -f "$STAGE/DVDPAD.BIN" ]; then
    python3 - "$ISO_TMP" <<'PYDVD'
import sys
with open(sys.argv[1], 'r+b') as f:
    def sector(n):
        f.seek(n*2048)
        return f.read(2048)
    def u32(b, pos):
        return int.from_bytes(b[pos:pos+4], 'little')
    pvd = sector(16)
    if pvd[1:6] != b'CD001' or not 0 < u32(pvd,132) <= 2048:
        sys.exit('unexpected ISO path table')
    table = sector(u32(pvd,140))
    root = u32(pvd,158)
    if table[:2] != bytes([1,0]) or u32(table,2) != root:
        sys.exit('invalid root in path table')
    directory = sector(root)
    pos = 0
    while pos < len(directory) and directory[pos]:
        rec = directory[pos:pos+directory[pos]]
        if rec[33:33+rec[32]] == b'DVDPAD.BIN;1':
            start = u32(rec,2)
            if start <= 257 < start + u32(rec,10)//2048:
                break
        pos += len(rec)
    else:
        sys.exit('sector 257 not reserved')
    if sector(257) != bytes(2048):
        sys.exit('sector 257 occupied')
    f.seek(257*2048)
    f.write(table)
    f.seek(16*2048+140)
    f.write((257).to_bytes(4,'little'))
    if sector(257) != table:
        sys.exit('DVD path table verification failed')
PYDVD
fi
echo "[make_iso] ISO-Inhalt:"
isoinfo -i "$ISO_TMP" -l
echo "[make_iso] SYSTEM.CNF auf der Disc:"
isoinfo -i "$ISO_TMP" -x "/SYSTEM.CNF;1" | tr -d '\r'
echo "[make_iso] Boot-ELF auf der Disc identisch zur ELF:"
isoinfo -i "$ISO_TMP" -x "/$BOOTNAME;1" | sha256sum
sha256sum "$ELF"
isoinfo -i "$ISO_TMP" -x "/$BOOTNAME;1" | cmp - "$ELF"
if isoinfo -i "$ISO_TMP" -l 2>/dev/null | grep -q "SCRIPTS.LUA"; then
    echo "[make_iso] SCRIPTS.LUA auf der Disc vorhanden:"
    isoinfo -i "$ISO_TMP" -x "/SCRIPTS.LUA;1" | sed -n '1,3p'
else
    echo "[make_iso] HINWEIS: keine SCRIPTS.LUA auf der Disc"
fi

ISO_SHA="$(sha256sum "$ISO_TMP" | awk '{print $1}')"
mv -- "$ISO_TMP" "$ISO"
echo "[make_iso] ISO atomar ersetzt: $ISO"

ls -lh "$ISO"
file "$ISO"
echo "$ISO_SHA  $ISO"
echo "MAKE_ISO_OK $ISO"
