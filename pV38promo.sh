#!/bin/bash
# pV38promo.sh - Strassenszenen V26 (Ship-ELF pV38.elf, Release-Disc 505, echte 494-Spawns).
set +e
cd /var/tmp/ship-release19/renderware/poc-ps2 || exit 70
V=pV38promo_verdict.txt
: > "$V"
logv(){ echo "$1" | tee -a "$V"; }
space_ok(){ test "$(df -Pm /dev/shm|awk 'END{print $4}')" -gt 1500 && test "$(df -Pm /tmp|awk 'END{print $4}')" -gt 600 && test "$(df -Pm .|awk 'END{print $4}')" -gt 200; }
: > /tmp/pV38_qa_wartet
for st in pV38promodvd; do
  if test -e "$st.manifest.txt"; then
    iso_alt=$(sed -n 's/^ISO_PATH=//p' "$st.manifest.txt")
    if test -z "$iso_alt" || ! fuser -s "$iso_alt"; then
      rm -f "$st/WORLD477.PAK" "$st/SCRIPTS.LUA" "$st/CREDITS.TXT" 2>/dev/null
      bash ../../fullstorage-release.sh "$PWD/$st.manifest.txt" --abort-failed >/dev/null 2>&1 || true
    fi
  fi
  test -d "$st" && find "$st" -maxdepth 1 -type f -links +1 -delete 2>/dev/null
  rmdir "$st" 2>/dev/null
done
while true; do
  fr_tmp=$(df -Pm /tmp|awk 'END{print $4}')
  fr_shm=$(df -Pm /dev/shm|awk 'END{print $4}')
  alt=0
  for st in pV38promodvd; do test -d "$st" && alt=1; done
  if ! pgrep -x pcsx2-qt >/dev/null && test "$fr_tmp" -ge 1300 && test "$fr_shm" -ge 1600 && test "$alt" = 0; then break; fi
  sleep 30
done
exec 8>/tmp/asylheim_pcsx2.lock
flock -w 3600 8 || { logv "FLOCK_TIMEOUT"; echo "rc=73 flock timeout" > /tmp/pV38promo.done; rm -f /tmp/pV38_qa_wartet; exit 73; }
rm -f /tmp/pV38_qa_wartet
if pgrep -x pcsx2-qt >/dev/null; then logv "PCSX2 Fremdlauf aktiv"; echo "rc=71 fremder pcsx2 nach Sperre" > /tmp/pV38promo.done; exit 71; fi
if ! space_ok; then logv "STOP space in Sperre"; echo "rc=70 platz in sperre" > /tmp/pV38promo.done; exit 70; fi
ORIG_TMPL=/tmp/poc-ps2-verify-home/.config/PCSX2/inis/PCSX2.ini
logv "PROMO_START $(date -u +%FT%TZ)"
ISO_PATH_OUT=
build_disc(){ # elf pak stage tag
  space_ok || { echo "SPACE_FAIL $4"; return 70; }
  export ELF_SRC="$PWD/$1" WORKBASE="$PWD" SYSTEM_CNF_SRC="$PWD/udf19/SYSTEM.CNF" STAGE_NAME="$3"
  export SCRIPTS_SRC="$PWD/pV38scripts.lua"
  export CANON_PAK="$PWD/compact415/HESEPE.PAK" EXPECTED_PAK_SIZE=711293218
  export EXPECTED_PAK_SHA256=d598b4ce4a8ff44d482099395a9e84765cada6bd29921c4c2e7140f355ab0276
  export DISK_STAGE_MIN_MIB=256 TMPFS_DIR=/dev/shm ISO_TMP_PREFIX="pV38$4."
  if test -e "$3.manifest.txt"; then
    if grep -qsx STATE=TRANSFER_PENDING "$3.manifest.txt"; then echo "TRANSFER_PENDING $3"; return 72; fi
    rm -f "$3.manifest.txt"
  fi
  test -s "$ELF_SRC" && test -s "$2" && test -s pV38scripts.lua && test -s pV38credits.txt || { echo "DISC_INPUT_FEHLT $4"; return 72; }
  sed -e '/^ln .*STAGE\/HESEPE.PAK"/a ln "$WORKBASE/'"$2"'" "$STAGE/WORLD477.PAK"' -e '/^ln .*STAGE\/HESEPE.PAK"/a ln "$WORKBASE/pV38credits.txt" "$STAGE/CREDITS.TXT"' ../../fullstorage-build.sh >"pV38disc$4.sh" || return 72
  bash "pV38disc$4.sh" || return 72
  I=$(sed -n 's/^ISO_PATH=//p' "$3.manifest.txt")
  test -s "$I" || return 72
  isoinfo -i "$I" -x '/WORLD477.PAK;1' | cmp - "$2" || return 72
  isoinfo -i "$I" -x '/SCRIPTS.LUA;1' | cmp - pV38scripts.lua || return 72
  isoinfo -i "$I" -x '/CREDITS.TXT;1' | cmp - pV38credits.txt || return 72
  ISO_PATH_OUT="$I"
  echo "DISC_OK $4 $I"
}
release_disc(){ # stage iso
  if test -n "$2" && fuser -s "$2"; then echo "ISO_OFFEN $1"; return 75; fi
  rm -f "$1/WORLD477.PAK" "$1/SCRIPTS.LUA" "$1/CREDITS.TXT"
  test -e "$1.manifest.txt" && bash ../../fullstorage-release.sh "$PWD/$1.manifest.txt" --abort-failed 2>"pV38rel-$1.err"
  return 0
}
build_disc_safe(){ # wie build_disc, raeumt bei Fehlschlag Stage+ISO selbst ab
  build_disc "$@" && return 0
  local rc=$?
  release_disc "$3" ""
  if test -d "$3"; then rm -f "$3/DVDPAD.BIN" "$3/SYSTEM.CNF"; find "$3" -maxdepth 1 -type f -links +1 -delete; rmdir "$3" 2>/dev/null; fi
  return $rc
}
run_tool(){ # tag tool iso outdir template timeout
  rm -rf "$4" "pV38$1tmp"
  mkdir -p -m700 "pV38$1tmp"
  export TMPDIR="$PWD/pV38$1tmp"
  timeout "$6" python3 -B "$2" --ini-template "$5" --iso "$3" --boot-timeout-s 38 --outdoor-macro LSTICK_DOWN:4.00,RSTICK_RIGHT:3.10 --out-dir "$PWD/$4" >"$4.log" 2>&1
  echo "TOOL_RC $1=$?"
  unset TMPDIR
}
run_out(){ # tag macro outdir
  rm -rf "$3" "pV38$1tmp"
  mkdir -p -m700 "pV38$1tmp"
  export TMPDIR="$PWD/pV38$1tmp"
  timeout 600 python3 -B tools/qa_iso_visual_proof.py --iso "$ISO_PATH_OUT" --boot-timeout-s 38 --ini-template "$ORIG_TMPL" --outdoor-macro "$2" --out-dir "$PWD/$3" >"$3.log" 2>&1
  echo "TOOL_RC $1=$?"
  unset TMPDIR
  rmdir "pV38$1tmp" 2>/dev/null
}
if build_disc_safe pV38.elf pV38world505.pak pV38promodvd promo; then
  logv "PROMO_DISC_OK"
  run_out w1 "LSTICK_DOWN:14.00,RSTICK_RIGHT:3.10" pV38promo1_visual
  logv "PROMO1_FERTIG"
  run_out w2 "LSTICK_DOWN:26.00,RSTICK_RIGHT:3.10" pV38promo2_visual
  logv "PROMO2_FERTIG"
  release_disc pV38promodvd "$ISO_PATH_OUT"
else
  logv "PROMO_DISC_FAIL"
fi
cp "$V" /tmp/pV38promo_verdict.txt 2>/dev/null || true
rm -f /tmp/pV38_qa_wartet
echo "rc=0 done $(date -u +%FT%TZ) promo26" > /tmp/pV38promo.done
exit 0
