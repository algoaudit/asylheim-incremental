#!/bin/bash
# pV39build.sh - VPS-Bau V33 OHNE Emulator (Neuregelung 16.12. 19:25):
# Ship+Ride-ELF sind vom Aufrufer gebaut (cc-Sperre). Hier: Ship-Disc,
# Release-ISO nach /var/tmp/asylheim-iso/release/, Disc415, ELF450,
# Budget. Messung/Bilder laufen lokal (lokal_lauf.py --prio / schaufenster).
# Kein pcsx2, keine Emulatorsperre. Helfer-Aufrauemen nur per PID.
set +e
cd /var/tmp/ship-release19/renderware/poc-ps2 || exit 70
V=pV39_build_verdict.txt
: > "$V"
logv(){ echo "$1" | tee -a "$V"; }
space_ok(){ test "$(df -Pm /dev/shm|awk 'END{print $4}')" -gt 1500 && test "$(df -Pm /tmp|awk 'END{print $4}')" -gt 600 && test "$(df -Pm .|awk 'END{print $4}')" -gt 200; }
fail(){ logv "ABBRUCH $2"; echo "rc=$1 $2" > /tmp/pV39_build.done; exit "$1"; }
rm -f /tmp/pV39_build.done
bash /var/tmp/ship-release19/asylheim_platz.sh tor >/dev/null 2>&1 || fail 70 "tor zu vor start"
space_ok || fail 70 "platz vor start"
SHIP_PAK=pV39world505.pak
test -s "$SHIP_PAK" || fail 72 "pak fehlt $SHIP_PAK"
test -s pV39.elf && test -s pV39r.elf || fail 72 "elf fehlt"
logv "BUILD_START $(date -u +%FT%TZ)"
ISO_PATH_OUT=
build_disc(){ # elf pak stage tag
  space_ok || { echo "SPACE_FAIL $4"; return 70; }
  export ELF_SRC="$PWD/$1" WORKBASE="$PWD" SYSTEM_CNF_SRC="$PWD/udf19/SYSTEM.CNF" STAGE_NAME="$3"
  export SCRIPTS_SRC="$PWD/pV39scripts.lua"
  export CANON_PAK="$PWD/compact415/HESEPE.PAK" EXPECTED_PAK_SIZE=711293218
  export EXPECTED_PAK_SHA256=d598b4ce4a8ff44d482099395a9e84765cada6bd29921c4c2e7140f355ab0276
  mkdir -p /var/tmp/asylheim-iso/work /var/tmp/asylheim-iso/release
  export DISK_STAGE_MIN_MIB=256 ALLOW_NON_TMPFS=1 TMPFS_DIR=/var/tmp/asylheim-iso/work ISO_TMP_PREFIX="pV39$4."
  if test -e "$3.manifest.txt"; then
    if grep -qsx STATE=TRANSFER_PENDING "$3.manifest.txt"; then echo "TRANSFER_PENDING $3"; return 72; fi
    rm -f "$3.manifest.txt"
  fi
  test -s "$ELF_SRC" && test -s "$2" && test -s pV39scripts.lua && test -s pV39credits.txt || { echo "DISC_INPUT_FEHLT $4"; return 72; }
  sed -e '/^ln .*STAGE\/HESEPE.PAK"/a ln "$WORKBASE/'"$2"'" "$STAGE/WORLD477.PAK"' -e '/^ln .*STAGE\/HESEPE.PAK"/a ln "$WORKBASE/pV39credits.txt" "$STAGE/CREDITS.TXT"' ../../fullstorage-build.sh >"pV39disc$4.sh" || return 72
  bash -n "pV39disc$4.sh" || return 72
  bash "pV39disc$4.sh" || return 72
  I=$(sed -n 's/^ISO_PATH=//p' "$3.manifest.txt")
  test -s "$I" || return 72
  isoinfo -i "$I" -x '/WORLD477.PAK;1' | cmp - "$2" || return 72
  isoinfo -i "$I" -x '/SCRIPTS.LUA;1' | cmp - pV39scripts.lua || return 72
  isoinfo -i "$I" -x '/CREDITS.TXT;1' | cmp - pV39credits.txt || return 72
  ISO_PATH_OUT="$I"
  echo "DISC_OK $4 $I"
}
release_disc(){ # stage iso
  if test -n "$2" && fuser -s "$2"; then echo "ISO_OFFEN $1"; return 75; fi
  rm -f "$1/WORLD477.PAK" "$1/SCRIPTS.LUA" "$1/CREDITS.TXT"
  test -e "$1.manifest.txt" && bash ../../fullstorage-release.sh "$PWD/$1.manifest.txt" --abort-failed 2>"pV39rel-$1.err"
  return 0
}
build_disc_safe(){ # wie build_disc, raeumt bei Fehlschlag Stage+ISO selbst ab
  build_disc "$@" && return 0
  local rc=$?
  release_disc "$3" ""
  if test -d "$3"; then rm -f "$3/DVDPAD.BIN" "$3/SYSTEM.CNF"; find "$3" -maxdepth 1 -type f -links +1 -delete; rmdir "$3" 2>/dev/null; fi
  return $rc
}

# --- Ship-Disc (Release-ISO) + Disc/ELF-Pruefer + Budget ---
if build_disc_safe pV39.elf "$SHIP_PAK" pV39dvd ship; then
  SHIP_ISO="$ISO_PATH_OUT"
  mkdir -p /var/tmp/asylheim-iso/release
  if cp "$ISO_PATH_OUT" /var/tmp/asylheim-iso/release/pV39-release.iso 2>pV39cp.err; then
    sha256sum /var/tmp/asylheim-iso/release/pV39-release.iso | tee pV39-release.sha256
    ls -l /var/tmp/asylheim-iso/release/pV39-release.iso
    logv "RELEASE_ISO=/var/tmp/asylheim-iso/release/pV39-release.iso"
  else
    logv "RELEASE_COPY_FAIL"
  fi
  ./compact415/build415 verify "$ISO_PATH_OUT" compact415/HESEPE.PAK >pV39-disc415.log 2>&1; echo "DISC415_RC=$?" >> pV39-disc415.log
  ELFSHA=$(sha256sum pV39.elf | cut -d' ' -f1)
  echo "ELF_SHA=$ELFSHA" >> "$V"
  python3 pV39elf450.py "$ISO_PATH_OUT" --expect-elf-sha256 "$ELFSHA" >pV39-elf450.log 2>&1; echo "ELF450_RC=$?" >> pV39-elf450.log
  tail -3 pV39-disc415.log | cut -c1-160; tail -3 pV39-elf450.log | cut -c1-160
  python3 pV39budget.py --elf pV39.elf --src . >pV39budget.log 2>&1; echo "BUDGET_RC=$?"
  tail -5 pV39budget.log | cut -c1-160
  release_disc pV39dvd "$SHIP_ISO"
  logv "BUILD_DISC_OK=1"
else
  logv "BUILD_DISC_OK=0"
fi
logv "BUILD_END $(date -u +%FT%TZ)"
cp "$V" /tmp/pV39_build_verdict.txt 2>/dev/null || true
echo "rc=0 done $(date -u +%FT%TZ)" > /tmp/pV39_build.done
exit 0
