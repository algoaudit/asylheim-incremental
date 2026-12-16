#!/bin/bash
# pV29qa.sh - Release-Kette V29 (Integrator, Basis V28 + 509 Fahrzeugmodelle).
# EIN Emulatorschritt = EINE Sperre: jeder Emulatorlauf nimmt
# /tmp/asylheim_pcsx2.lock einzeln (flock -w je Lauf, Regel 16.12. 11:15).
# Disc-Bau und Verifier laufen ausserhalb der Sperre.
# Reihenfolge: Ship-Disc + Verifier -> (a) Ship+PCM -> (b) Fahrt -> (c) Schaufenster V29 -> (d) Basis-Gasse.
# RAM-Regel 12:40: ISOs nur unter /var/tmp/asylheim-iso/ (Platte), nie /dev/shm.
# Vorpruefung ausserhalb der Sperre: kein fremder pcsx2-qt, /tmp>=1300 MB,
# /dev/shm>=1600 MB, keine eigene alte Stage, Platz-Tor offen; erst dann je
# Schritt flock -w 3600. Timeout nur je Emulatorjob (600/900 s).
set +e
cd /var/tmp/ship-release19/renderware/poc-ps2 || exit 70
V=pV29_verdict.txt
TS=$(date -u +%H%M%S)
if test -s "$V"; then cp "$V" "pV29_verdict_prev_$TS.txt"; fi
for mf in pV29ship_measure.txt pV29ship_measure.json pV29r_measure.txt pV29r_measure.json pV29s_measure.txt pV29s_measure.json; do test -s "$mf" && cp "$mf" "$mf.prev_$TS"; done
for vd in pV29_visual pV29r_visual pV29s_visual; do test -d "$vd" && mv "$vd" "${vd}_keep_$TS"; done
: > "$V"
logv(){ echo "$1" | tee -a "$V"; }
space_ok(){ test "$(df -Pm /dev/shm|awk 'END{print $4}')" -gt 1500 && test "$(df -Pm /tmp|awk 'END{print $4}')" -gt 600 && test "$(df -Pm .|awk 'END{print $4}')" -gt 200; }
fail(){ logv "ABBRUCH $2"; echo "rc=$1 $2" > /tmp/pV29_qa.done; rm -f /tmp/pV29_qa_wartet; exit "$1"; }
rm -f /tmp/pV29_qa.done
echo "$(date -u +%FT%TZ) pV29qa.sh" > /tmp/pV29_qa_wartet
for st in pV29dvd pV29rdvd pV29wdvd pV29bdvd pV29dvdtest; do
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
logv "WARTET freie Bahn $(date -u +%FT%TZ)"
while true; do
  fr_tmp=$(df -Pm /tmp|awk 'END{print $4}')
  fr_shm=$(df -Pm /dev/shm|awk 'END{print $4}')
  alt=0
  for st in pV29dvd pV29rdvd pV29wdvd pV29bdvd pV29dvdtest; do test -d "$st" && alt=1; done
  if ! pgrep -x pcsx2-qt >/dev/null && test "$fr_tmp" -ge 1300 && test "$fr_shm" -ge 1600 && test "$alt" = 0; then break; fi
  sleep 30
done
bash /var/tmp/ship-release19/asylheim_platz.sh tor >/dev/null 2>&1 || fail 70 "tor zu vor start"
space_ok || fail 70 "platz vor start"
ORIG_TMPL=/tmp/poc-ps2-verify-home/.config/PCSX2/inis/PCSX2.ini
test -s "$ORIG_TMPL" || fail 72 "ini-template fehlt"
SHIP_PAK=pV29world505.pak
logv "PAK_CHOICE=505 SHIP_PAK=$SHIP_PAK"
test -s "$SHIP_PAK" || fail 72 "pak fehlt $SHIP_PAK"
test -s pV29.elf && test -s pV29r.elf && test -s pV29w.elf && test -s pV29b.elf || fail 72 "elf fehlt"
logv "CHAIN_START $(date -u +%FT%TZ)"
ISO_PATH_OUT=
build_disc(){ # elf pak stage tag
  space_ok || { echo "SPACE_FAIL $4"; return 70; }
  export ELF_SRC="$PWD/$1" WORKBASE="$PWD" SYSTEM_CNF_SRC="$PWD/udf19/SYSTEM.CNF" STAGE_NAME="$3"
  export SCRIPTS_SRC="$PWD/pV29scripts.lua"
  export CANON_PAK="$PWD/compact415/HESEPE.PAK" EXPECTED_PAK_SIZE=711293218
  export EXPECTED_PAK_SHA256=d598b4ce4a8ff44d482099395a9e84765cada6bd29921c4c2e7140f355ab0276
  mkdir -p /var/tmp/asylheim-iso/work /var/tmp/asylheim-iso/release
  export DISK_STAGE_MIN_MIB=256 ALLOW_NON_TMPFS=1 TMPFS_DIR=/var/tmp/asylheim-iso/work ISO_TMP_PREFIX="pV29$4."
  if test -e "$3.manifest.txt"; then
    if grep -qsx STATE=TRANSFER_PENDING "$3.manifest.txt"; then echo "TRANSFER_PENDING $3"; return 72; fi
    rm -f "$3.manifest.txt"
  fi
  test -s "$ELF_SRC" && test -s "$2" && test -s pV29scripts.lua && test -s pV29credits.txt || { echo "DISC_INPUT_FEHLT $4"; return 72; }
  sed -e '/^ln .*STAGE\/HESEPE.PAK"/a ln "$WORKBASE/'"$2"'" "$STAGE/WORLD477.PAK"' -e '/^ln .*STAGE\/HESEPE.PAK"/a ln "$WORKBASE/pV29credits.txt" "$STAGE/CREDITS.TXT"' ../../fullstorage-build.sh >"pV29disc$4.sh" || return 72
  bash -n "pV29disc$4.sh" || return 72
  bash "pV29disc$4.sh" || return 72
  I=$(sed -n 's/^ISO_PATH=//p' "$3.manifest.txt")
  test -s "$I" || return 72
  isoinfo -i "$I" -x '/WORLD477.PAK;1' | cmp - "$2" || return 72
  isoinfo -i "$I" -x '/SCRIPTS.LUA;1' | cmp - pV29scripts.lua || return 72
  isoinfo -i "$I" -x '/CREDITS.TXT;1' | cmp - pV29credits.txt || return 72
  ISO_PATH_OUT="$I"
  echo "DISC_OK $4 $I"
}
release_disc(){ # stage iso
  if test -n "$2" && fuser -s "$2"; then echo "ISO_OFFEN $1"; return 75; fi
  rm -f "$1/WORLD477.PAK" "$1/SCRIPTS.LUA" "$1/CREDITS.TXT"
  test -e "$1.manifest.txt" && bash ../../fullstorage-release.sh "$PWD/$1.manifest.txt" --abort-failed 2>"pV29rel-$1.err"
  return 0
}
build_disc_safe(){ # wie build_disc, raeumt bei Fehlschlag Stage+ISO selbst ab
  build_disc "$@" && return 0
  local rc=$?
  release_disc "$3" ""
  if test -d "$3"; then rm -f "$3/DVDPAD.BIN" "$3/SYSTEM.CNF"; find "$3" -maxdepth 1 -type f -links +1 -delete; rmdir "$3" 2>/dev/null; fi
  return $rc
}
pre_emu_wait(){ # ausserhalb der Sperre bis 10 min auf freien Emulator warten
  local n=0
  while pgrep -x pcsx2-qt >/dev/null; do
    test "$n" -ge 20 && return 71
    n=$((n+1)); sleep 30
  done
  return 0
}
run_locked(){ # tag timeout befehl... : EIN Schritt unter EINER Sperre
  local tag=$1; shift
  local to=$1; shift
  pre_emu_wait || { logv "PREEMU_FAIL $tag fremder pcsx2 laeuft"; return 71; }
  flock -w 3600 /tmp/asylheim_pcsx2.lock timeout "$to" "$@"
  return $?
}
jget(){ python3 -c "import json,sys; d=json.load(open(sys.argv[1])); print(eval(sys.argv[2]))" "$1" "$2"; }

# --- Ship-Disc (Release-ISO) + Disc/ELF-Pruefer, ausserhalb der Sperre ---
SHIP_RC=0
SHIP_HELD=0
SHIP_ISO=
if build_disc_safe pV29.elf "$SHIP_PAK" pV29dvd ship; then
  SHIP_ISO="$ISO_PATH_OUT"
  mkdir -p /var/tmp/asylheim-iso/release
  if cp "$ISO_PATH_OUT" /var/tmp/asylheim-iso/release/pV29-release.iso 2>pV29cp.err; then
    sha256sum /var/tmp/asylheim-iso/release/pV29-release.iso | tee pV29-release.sha256
    ls -l /var/tmp/asylheim-iso/release/pV29-release.iso
    logv "RELEASE_ISO=/var/tmp/asylheim-iso/release/pV29-release.iso"
  else
    SHIP_HELD=1; logv "RELEASE_COPY_FAIL (Disc gehalten: pV29dvd)"
  fi
  ./compact415/build415 verify "$ISO_PATH_OUT" compact415/HESEPE.PAK >pV29-disc415.log 2>&1; echo "DISC415_RC=$?" >> pV29-disc415.log
  ELFSHA=$(sha256sum pV29.elf | cut -d' ' -f1)
  echo "ELF_SHA=$ELFSHA" >> "$V"
  python3 pV29elf450.py "$ISO_PATH_OUT" --expect-elf-sha256 "$ELFSHA" >pV29-elf450.log 2>&1; echo "ELF450_RC=$?" >> pV29-elf450.log
  tail -3 pV29-disc415.log | cut -c1-160; tail -3 pV29-elf450.log | cut -c1-160
else
  SHIP_RC=72; logv "SHIP_DISC_FAIL"
fi

# --- (a) Ship-Standardlauf mit PCM: ein Schritt, eine Sperre ---
SHIP_OK=0
if test "$SHIP_RC" = 0; then
  if run_locked ship 900 bash pV29shipstep.sh "$SHIP_ISO"; then SHIP_OK=1; fi
  logv "SHIP_STEP_OK=$SHIP_OK"
  if test "$SHIP_HELD" = 1; then logv "SHIP_DISC_HELD=1 manifest=pV29dvd.manifest.txt"; else release_disc pV29dvd "$SHIP_ISO"; fi
fi

# --- (b) Fahrt: Ride-Hook (511-A1: Stillstaende + Ladesumme aus dem Emulog) ---
F_OK=0
if build_disc_safe pV29r.elf "$SHIP_PAK" pV29rdvd r; then
  rm -rf pV29r_visual "pV29rtmp"; mkdir -p -m700 "pV29rtmp"
  export TMPDIR="$PWD/pV29rtmp"
  run_locked r 900 python3 -B pV29qaride.py --ini-template "$ORIG_TMPL" --iso "$ISO_PATH_OUT" --boot-timeout-s 38 --outdoor-macro LSTICK_DOWN:4.00,RSTICK_RIGHT:3.10 --out-dir "$PWD/pV29r_visual" >pV29r_visual.log 2>&1
  echo "TOOL_RC r=$?"
  unset TMPDIR
  rm -rf "pV29rtmp"
  python3 pV29measure.py ride pV29r_visual/emulog.txt > pV29r_measure.txt 2>&1; tail -1 pV29r_measure.txt > pV29r_measure.json
  F_OK=$(jget pV29r_measure.json "1 if d['ride_dist_max']>=2050 and d['ride_maxstep']<25 and d['frame_dropped_max']==0 and d['frame_pkdrop_max']==0 and d['tlb']==0 else 0")
  logv "FAHRT_OK=$F_OK dist=$(jget pV29r_measure.json "d['ride_dist_max']") maxstep=$(jget pV29r_measure.json "d['ride_maxstep']")"
  release_disc pV29rdvd "$ISO_PATH_OUT"
else logv "FAHRT_OK=0 (disc)"; fi

# --- (c) Schaufenster V29: Motive Bulli/Kleinwagen-Tuer + Gasse (509-ELF) ---
W_OK=0
if build_disc_safe pV29w.elf "$SHIP_PAK" pV29wdvd w; then
  rm -rf pV29w_visual "pV29wtmp"; mkdir -p -m700 "pV29wtmp"
  export TMPDIR="$PWD/pV29wtmp"
  run_locked w 600 python3 -B pV29proofshow.py --iso "$ISO_PATH_OUT" --boot-timeout-s 38 --ini-template "$ORIG_TMPL" --outdoor-macro LSTICK_DOWN:4.00,RSTICK_RIGHT:3.10 --out-dir "$PWD/pV29w_visual" >pV29w_visual.log 2>&1
  echo "TOOL_RC w=$?"
  unset TMPDIR; rm -rf "pV29wtmp"
  W_OK=$(test -s pV29w_visual/m1b.png && test -s pV29w_visual/m2c.png && grep -q 'TEST509 q=' pV29w_visual/emulog.txt && echo 1 || echo 0)
  logv "SHOW_OK=$W_OK frames=$(ls pV29w_visual/*.png 2>/dev/null | wc -l)"
  release_disc pV29wdvd "$ISO_PATH_OUT"
else logv "SHOW_OK=0 (disc)"; fi

# --- (d) Basis-Gasse A3: reine V28-Basis, gleiche Zeitleiste/Kamera ---
B_OK=0
if build_disc_safe pV29b.elf "$SHIP_PAK" pV29bdvd b; then
  rm -rf pV29b_visual "pV29btmp"; mkdir -p -m700 "pV29btmp"
  export TMPDIR="$PWD/pV29btmp"
  run_locked b 600 python3 -B pV29proofshow.py --iso "$ISO_PATH_OUT" --boot-timeout-s 38 --ini-template "$ORIG_TMPL" --outdoor-macro LSTICK_DOWN:4.00,RSTICK_RIGHT:3.10 --out-dir "$PWD/pV29b_visual" >pV29b_visual.log 2>&1
  echo "TOOL_RC b=$?"
  unset TMPDIR; rm -rf "pV29btmp"
  B_OK=$(test -s pV29b_visual/gasse2.png && grep -q 'TEST509 q=' pV29b_visual/emulog.txt && echo 1 || echo 0)
  logv "BASIS_OK=$B_OK frames=$(ls pV29b_visual/*.png 2>/dev/null | wc -l)"
  release_disc pV29bdvd "$ISO_PATH_OUT"
else logv "BASIS_OK=0 (disc)"; fi
logv "509_DRIN=1"
logv "CHAIN_END $(date -u +%FT%TZ)"
cp "$V" /tmp/pV29_qa_verdict.txt 2>/dev/null || true
rm -f /tmp/pV29_qa_wartet
echo "rc=0 done $(date -u +%FT%TZ) elf=pV29.elf pak=$SHIP_PAK ship_ok=$SHIP_OK fahrt_ok=$F_OK show_ok=$W_OK base_ok=$B_OK" > /tmp/pV29_qa.done
exit 0
