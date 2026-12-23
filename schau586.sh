#!/bin/bash
# 586 Pin-Lauf in der Distro (via slot_lauf): Args: stage_mnt pak_mnt tag modus(DUMP|R|K)
# Baut Laufbaum + Schau-ELF + Disc, Proof je Modus mit eigener INI/Umgebung.
# DUMP: OGL 1x + DumpReplaceableTextures (PCSX2-586-DUMP.ini), Texturen werden
#   aus dem isolierten HOME geerntet.
# R: OGL upscale 3, INI ohne Texturersatz (PCSX2-586-R.ini), kein Texturordner.
# K: OGL upscale 3, INI mit Texturersatz+Precache (PCSX2-586-K.ini) + textures/
#   aus QA_TXDIR (582 arbeit/hdliefer586).
set -u
STAGE_MNT="$1"; PAK_MNT="$2"; TAG="$3"; MODUS="${4:-R}"
EMU=/mnt/g/Arnold/VS-Code/Asylheim-PS2/emulator
S=$EMU
T586=/mnt/c/Users/arnje/AppData/Local/Temp/asylheim-patches/586-hesepe-wahrzeichen
stage_dir=/qa/.stage-586$$
mkdir -p "$stage_dir" || exit 11
cp "$S/scripts/seed_poc.sh" "$S/scripts/disc_build.sh" "$S/scripts/build_lauf.sh" \
   "$S/scripts/run_ride.sh" "$S/scripts/run_ship.sh" "$stage_dir/" || exit 12
mv "$stage_dir/seed_poc.sh" /qa/seed_poc.sh
mv "$stage_dir/disc_build.sh" /qa/disc_build.sh
mv "$stage_dir/build_lauf.sh" /qa/build_lauf.sh
mv "$stage_dir/run_ride.sh" /qa/run_ride.sh
mv "$stage_dir/run_ship.sh" /qa/run_ship.sh
cp "$S/scripts/budget.py" "$stage_dir/budget.py" && mv "$stage_dir/budget.py" /qa/budget.py
mkdir -p /qa/tools
cp "$S/disc/fullstorage-build.sh" "$stage_dir/fullstorage-build.sh" && mv "$stage_dir/fullstorage-build.sh" /qa/fullstorage-build.sh
cp "$S/disc/fullstorage-release.sh" "$stage_dir/fullstorage-release.sh" && mv "$stage_dir/fullstorage-release.sh" /qa/fullstorage-release.sh
cp "$S/scripts/qa_iso_visual_proof.py" "$stage_dir/qa_iso_visual_proof.py" && mv "$stage_dir/qa_iso_visual_proof.py" /qa/tools/qa_iso_visual_proof.py
chmod 755 /qa/*.sh
rm -rf "$stage_dir"
if [ ! -d /work/seed/poc ]; then /qa/seed_poc.sh || exit 13; fi
test -f /qa/qaride.py || cp /work/seed/poc/pV29qaride.py /qa/qaride.py

LAUF=/work/lauf/$TAG
POC=$LAUF/renderware/poc
OUTD=$LAUF/out
SEED_CANON=/work/build29/compact415/HESEPE.PAK
CANON_MNT=$EMU/downloads/compact415/HESEPE.PAK
rm -rf "$LAUF"; mkdir -p "$LAUF/renderware" "$LAUF/compact415" /work/iso-base || exit 14
cp -a /work/seed/poc "$POC" || exit 15
ln -s /work/build29/renderware/ps2dev-v120 "$LAUF/renderware/ps2dev-v120"
ln -s /work/build29/renderware/librw "$LAUF/renderware/librw"
(cd "$STAGE_MNT" && tar -cf - --exclude=build --exclude=.git --exclude='*.elf' --exclude='*.pak' --exclude='*.iso' --exclude='*.pcm' .) | (cd "$POC" && tar -xf -) || exit 16
cp "$PAK_MNT" "$POC/world477src.pak" || exit 17
if [ ! -s "$SEED_CANON" ]; then cp "$CANON_MNT" "$SEED_CANON"; fi
ln "$SEED_CANON" "$LAUF/compact415/HESEPE.PAK" || exit 18
echo LAUFBAUM_OK

/qa/build_lauf.sh "$POC" p521schau.mk || exit 19
echo SCHAU_BUILD_OK
ls -l "$POC/p521schau.elf" || exit 20

OUTDISC=$(/qa/disc_build.sh "$POC" "$POC/p521schau.elf" "$POC/world477src.pak" "$POC/pV80scripts.lua" "$POC/pV80credits.txt" disc586 "$LAUF/compact415/HESEPE.PAK" "$LAUF/iso" 2>&1)
echo "$OUTDISC" | tail -20
ISO=$(echo "$OUTDISC" | sed -n 's/.*ISO_PATH=\(\S*\).*/\1/p' | head -1)
if [ -z "$ISO" ] || ! echo "$OUTDISC" | grep -q DISC_OK; then
  ISO=$(sed -n 's/^ISO_PATH=\(\S*\).*/\1/p' "$POC/disc586.manifest.txt" 2>/dev/null | head -1)
  if [ -z "$ISO" ] || ! isoinfo -i "$ISO" -x '/WORLD477.PAK;1' | cmp - "$POC/world477src.pak"; then
    echo DISC_FAIL; exit 21
  fi
  echo DISC_VERIFY_OK
fi
echo "ISO=$ISO"

ORIG_TMPL=/tmp/poc-ps2-verify-home/.config/PCSX2/inis/PCSX2.ini
TMPL="$ORIG_TMPL"
KEEP_ARG=""
export QA_RENDERER=13 QA_UPSCALE=1
if [ "$MODUS" = "DUMP" ]; then
  TMPL="$T586/PCSX2-586-DUMP.ini"
  export QA_RENDERER=12 QA_UPSCALE=1 LIBGL_ALWAYS_SOFTWARE=1
  KEEP_ARG="--keep-isolated-home"
elif [ "$MODUS" = "R" ]; then
  TMPL="$T586/PCSX2-586-R.ini"
  export QA_RENDERER=12 QA_UPSCALE=3 LIBGL_ALWAYS_SOFTWARE=1
elif [ "$MODUS" = "K" ]; then
  TMPL="$T586/PCSX2-586-K.ini"
  export QA_RENDERER=12 QA_UPSCALE=3 LIBGL_ALWAYS_SOFTWARE=1
  export QA_TXDIR="$T586/hdliefer586"
fi
export QA_TXDIR="${QA_TXDIR:-}"
echo "MODUS=$MODUS TMPL=$TMPL RENDERER=$QA_RENDERER UPSCALE=$QA_UPSCALE TXDIR=${QA_TXDIR:-}"

mkdir -p -m700 "/work/tmp-$TAG" "$OUTD"
TMPDIR="/work/tmp-$TAG" nice -n 10 taskset -c "$CPUS" python3 -B "$POC/p521proof.py" \
  --iso "$ISO" --boot-timeout-s 300 $KEEP_ARG \
  --ini-template "$TMPL" \
  --display "$QA_DISPLAY" --out-dir "$OUTD" > "$LAUF/proof-stdout.log" 2>&1
echo "PROOF_RC=$?"
tail -c 3000 "$LAUF/proof-stdout.log"

# DUMP-Ernten: Texturen aus dem isolierten HOME (juengstes pcsx2-qa-*)
if [ "$MODUS" = "DUMP" ]; then
  mkdir -p "$OUTD/dumps-home"
  HOME_DIR=$(ls -td /work/tmp-$TAG/pcsx2-qa-* 2>/dev/null | head -1)
  echo "HOME_DIR=$HOME_DIR"
  if [ -n "$HOME_DIR" ] && [ -d "$HOME_DIR/.config/PCSX2/textures" ]; then
    cp -a "$HOME_DIR/.config/PCSX2/textures/." "$OUTD/dumps-home/" && echo DUMP_COPY_OK
    find "$OUTD/dumps-home" -type f | head -80
  else
    echo DUMP_HOME_FEHLT
  fi
  if [ -n "$HOME_DIR" ]; then
    cp "$HOME_DIR/.config/PCSX2/inis/PCSX2.ini" "$OUTD/isolated.ini" 2>/dev/null
  fi
fi

mkdir -p "/mnt/g/Arnold/VS-Code/Asylheim-PS2/arbeit/lokal-qa/$TAG/visual"
cp -a "$OUTD"/. "/mnt/g/Arnold/VS-Code/Asylheim-PS2/arbeit/lokal-qa/$TAG/visual/" && echo COPY_OK
cp "$LAUF/proof-stdout.log" "/mnt/g/Arnold/VS-Code/Asylheim-PS2/arbeit/lokal-qa/$TAG/proof-stdout.log" 2>/dev/null
rm -rf "$(dirname "$ISO")" "$POC/disc586" "$POC/disc586.sort" "$POC/disc586.tmpdir" "$POC/disc586.manifest.txt" "$POC/build"
echo SCHAU586_DONE
