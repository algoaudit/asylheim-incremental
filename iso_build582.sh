#!/bin/bash
# 566 ISO bauen (via slot_lauf): Args: stage_mnt pak_mnt ziel_iso tag
# Baut Ship-ELF (pV68.mk) aus der Stage + Disc, kopiert ISO nach G:.
set -u
STAGE_MNT="$1"; PAK_MNT="$2"; ZIEL="$3"; TAG="$4"; MK="$5"
EMU=/mnt/g/Arnold/VS-Code/Asylheim-PS2/emulator
S=$EMU
stage_dir=/qa/.stage-582$$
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

/qa/build_lauf.sh "$POC" $MK.mk || exit 19
echo BUILD_OK
ls -l "$POC/$MK.elf" || exit 20

OUTDISC=$(/qa/disc_build.sh "$POC" "$POC/$MK.elf" "$POC/world477src.pak" "$POC/${MK}scripts.lua" "$POC/${MK}credits.txt" disc582 "$LAUF/compact415/HESEPE.PAK" "$LAUF/iso" 2>&1)
echo "$OUTDISC" | tail -20
ISO=$(echo "$OUTDISC" | sed -n 's/.*ISO_PATH=\(\S*\).*/\1/p' | head -1)
if [ -z "$ISO" ] || ! echo "$OUTDISC" | grep -q DISC_OK; then
  ISO=$(sed -n 's/^ISO_PATH=\(\S*\).*/\1/p' "$POC/disc582.manifest.txt" 2>/dev/null | head -1)
  if [ -z "$ISO" ] || ! isoinfo -i "$ISO" -x '/WORLD477.PAK;1' | cmp - "$POC/world477src.pak"; then
    echo DISC_FAIL; exit 21
  fi
  echo DISC_VERIFY_OK
fi
echo "ISO=$ISO"
mkdir -p "$(dirname "$ZIEL")"
cp "$ISO" "$ZIEL" && echo ISO_COPY_OK "$ZIEL"
rm -rf "$(dirname "$ISO")" "$POC/disc582" "$POC/disc582.sort" "$POC/disc582.tmpdir" "$POC/disc582.manifest.txt" "$POC/build"
echo ISO566_DONE
