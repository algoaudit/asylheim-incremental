#!/bin/bash
# pV45drytest.sh - Ship-Disc-Trockenlauf AUSSEERHALB der Sperre (Vorlage pV24drytest.sh).
# Baut die Ship-Disc einmal, prueft isoinfo/cmp in build_disc und gibt per fullstorage-release frei.
# Start nur sinnvoll, wenn /tmp/pV28_qa.done existiert (Platten-ISO unter /var/tmp/asylheim-iso/work).
# Kein Emulatorlauf, keine Sperre.
set +e
cd /var/tmp/ship-release19/renderware/poc-ps2 || exit 70
V=/dev/null
: > "$V"
logv(){ echo "$1" | tee -a "$V"; }
space_ok(){ test "$(df -Pm /dev/shm|awk 'END{print $4}')" -gt 1500 && test "$(df -Pm /tmp|awk 'END{print $4}')" -gt 600 && test "$(df -Pm .|awk 'END{print $4}')" -gt 200; }
if ! space_ok; then logv "STOP space before flock"; exit 70; fi
ORIG_TMPL=/tmp/poc-ps2-verify-home/.config/PCSX2/inis/PCSX2.ini
logv "CHAIN_START $(date -u +%FT%TZ)"
ISO_PATH_OUT=
build_disc(){ # elf pak stage tag
  space_ok || { echo "SPACE_FAIL $4"; return 70; }
  export ELF_SRC="$PWD/$1" WORKBASE="$PWD" SYSTEM_CNF_SRC="$PWD/udf19/SYSTEM.CNF" STAGE_NAME="$3"
  export SCRIPTS_SRC="$PWD/pV45scripts.lua"
  export CANON_PAK="$PWD/compact415/HESEPE.PAK" EXPECTED_PAK_SIZE=711293218
  export EXPECTED_PAK_SHA256=d598b4ce4a8ff44d482099395a9e84765cada6bd29921c4c2e7140f355ab0276
  mkdir -p /var/tmp/asylheim-iso/work
  export DISK_STAGE_MIN_MIB=256 ALLOW_NON_TMPFS=1 TMPFS_DIR=/var/tmp/asylheim-iso/work ISO_TMP_PREFIX="pV45$4."
  if test -e "$3.manifest.txt"; then
    if grep -qsx STATE=TRANSFER_PENDING "$3.manifest.txt"; then echo "TRANSFER_PENDING $3"; return 72; fi
    rm -f "$3.manifest.txt"
  fi
  test -s "$ELF_SRC" && test -s "$2" && test -s pV45scripts.lua && test -s pV45credits.txt || { echo "DISC_INPUT_FEHLT $4"; return 72; }
  sed -e '/^ln .*STAGE\/HESEPE.PAK"/a ln "$WORKBASE/'"$2"'" "$STAGE/WORLD477.PAK"' -e '/^ln .*STAGE\/HESEPE.PAK"/a ln "$WORKBASE/pV45credits.txt" "$STAGE/CREDITS.TXT"' ../../fullstorage-build.sh >"pV45disc$4.sh" || return 72
  bash "pV45disc$4.sh" || return 72
  I=$(sed -n 's/^ISO_PATH=//p' "$3.manifest.txt")
  test -s "$I" || return 72
  isoinfo -i "$I" -x '/WORLD477.PAK;1' | cmp - "$2" || return 72
  isoinfo -i "$I" -x '/SCRIPTS.LUA;1' | cmp - pV45scripts.lua || return 72
  isoinfo -i "$I" -x '/CREDITS.TXT;1' | cmp - pV45credits.txt || return 72
  ISO_PATH_OUT="$I"
  echo "DISC_OK $4 $I"
}
release_disc(){ # stage iso
  if test -n "$2" && fuser -s "$2"; then echo "ISO_OFFEN $1"; return 75; fi
  rm -f "$1/WORLD477.PAK" "$1/SCRIPTS.LUA" "$1/CREDITS.TXT"
  test -e "$1.manifest.txt" && bash ../../fullstorage-release.sh "$PWD/$1.manifest.txt" --abort-failed 2>"pV45rel-$1.err"
  return 0
}
build_disc_safe(){ # wie build_disc, raeumt bei Fehlschlag Stage+ISO selbst ab
  build_disc "$@" && return 0
  local rc=$?
  release_disc "$3" ""
  if test -d "$3"; then rm -f "$3/DVDPAD.BIN" "$3/SYSTEM.CNF"; find "$3" -maxdepth 1 -type f -links +1 -delete; rmdir "$3" 2>/dev/null; fi
  return $rc
}
if build_disc_safe pV45.elf pV45world21.pak pV45dvdtest test; then echo "TROCKEN_OK $ISO_PATH_OUT"; isoinfo -i "$ISO_PATH_OUT" -f | tr "\n" " "; echo; release_disc pV45dvdtest "$ISO_PATH_OUT"; else echo "TROCKEN_FAIL rc=$?"; fi
