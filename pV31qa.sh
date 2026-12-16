#!/bin/bash
# pV31qa.sh - Release-Kette V30 (Integrator, Basis V29 + freigegebene Pakete).
# EIN Emulatorschritt = EINE Sperre: jeder Emulatorlauf nimmt
# /tmp/asylheim_release.lock einzeln (flock -w je Lauf, Neuer Takt 16.12. 17:05).
# Disc-Bau und Verifier laufen ausserhalb der Sperre.
# Reihenfolge: Ship-Disc + Verifier -> (a) Ship+PCM -> (b) Fahrt -> (c) optional EIN eigener Versuch.
# RAM-Regel 12:40: ISOs nur unter /var/tmp/asylheim-iso/ (Platte), nie /dev/shm.
# Vorpruefung ausserhalb der Sperre: kein fremder pcsx2-qt, /tmp>=1300 MB,
# /dev/shm>=1600 MB, keine eigene alte Stage, Platz-Tor offen; erst dann je
# Schritt flock -w 3600. Timeout nur je Emulatorjob (600/900 s).
set +e
cd /var/tmp/ship-release19/renderware/poc-ps2 || exit 70
V=pV31_verdict.txt
TS=$(date -u +%H%M%S)
if test -s "$V"; then cp "$V" "pV31_verdict_prev_$TS.txt"; fi
for mf in pV31ship_measure.txt pV31ship_measure.json pV31r_measure.txt pV31r_measure.json pV31s_measure.txt pV31s_measure.json; do test -s "$mf" && cp "$mf" "$mf.prev_$TS"; done
for vd in pV31_visual pV31r_visual pV31s_visual; do test -d "$vd" && mv "$vd" "${vd}_keep_$TS"; done
: > "$V"
logv(){ echo "$1" | tee -a "$V"; }
space_ok(){ test "$(df -Pm /dev/shm|awk 'END{print $4}')" -gt 1500 && test "$(df -Pm /tmp|awk 'END{print $4}')" -gt 600 && test "$(df -Pm .|awk 'END{print $4}')" -gt 200; }
fail(){ logv "ABBRUCH $2"; echo "rc=$1 $2" > /tmp/pV31_qa.done; rm -f /tmp/pV31_qa_wartet; exit "$1"; }
rm -f /tmp/pV31_qa.done
# Kein _wartet-Marker: Release-Lane (eigene Sperre), Agentenlane laeuft parallel.
for st in pV31dvd pV31rdvd pV31dvdtest; do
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
  for st in pV31dvd pV31rdvd pV31dvdtest; do test -d "$st" && alt=1; done
  if test "$(pgrep -x pcsx2-qt | wc -l)" -le 1 && test "$fr_tmp" -ge 1300 && test "$fr_shm" -ge 1600 && test "$alt" = 0; then break; fi
  sleep 30
done
bash /var/tmp/ship-release19/asylheim_platz.sh tor >/dev/null 2>&1 || fail 70 "tor zu vor start"
space_ok || fail 70 "platz vor start"
ORIG_TMPL=/tmp/poc-ps2-verify-home/.config/PCSX2/inis/PCSX2.ini
test -s "$ORIG_TMPL" || fail 72 "ini-template fehlt"
SHIP_PAK=pV31world505.pak
logv "PAK_CHOICE=505 SHIP_PAK=$SHIP_PAK"
test -s "$SHIP_PAK" || fail 72 "pak fehlt $SHIP_PAK"
test -s pV31.elf && test -s pV31r.elf || fail 72 "elf fehlt"
logv "CHAIN_START $(date -u +%FT%TZ)"
ISO_PATH_OUT=
build_disc(){ # elf pak stage tag
  space_ok || { echo "SPACE_FAIL $4"; return 70; }
  export ELF_SRC="$PWD/$1" WORKBASE="$PWD" SYSTEM_CNF_SRC="$PWD/udf19/SYSTEM.CNF" STAGE_NAME="$3"
  export SCRIPTS_SRC="$PWD/pV31scripts.lua"
  export CANON_PAK="$PWD/compact415/HESEPE.PAK" EXPECTED_PAK_SIZE=711293218
  export EXPECTED_PAK_SHA256=d598b4ce4a8ff44d482099395a9e84765cada6bd29921c4c2e7140f355ab0276
  mkdir -p /var/tmp/asylheim-iso/work /var/tmp/asylheim-iso/release
  export DISK_STAGE_MIN_MIB=256 ALLOW_NON_TMPFS=1 TMPFS_DIR=/var/tmp/asylheim-iso/work ISO_TMP_PREFIX="pV31$4."
  if test -e "$3.manifest.txt"; then
    if grep -qsx STATE=TRANSFER_PENDING "$3.manifest.txt"; then echo "TRANSFER_PENDING $3"; return 72; fi
    rm -f "$3.manifest.txt"
  fi
  test -s "$ELF_SRC" && test -s "$2" && test -s pV31scripts.lua && test -s pV31credits.txt || { echo "DISC_INPUT_FEHLT $4"; return 72; }
  sed -e '/^ln .*STAGE\/HESEPE.PAK"/a ln "$WORKBASE/'"$2"'" "$STAGE/WORLD477.PAK"' -e '/^ln .*STAGE\/HESEPE.PAK"/a ln "$WORKBASE/pV31credits.txt" "$STAGE/CREDITS.TXT"' ../../fullstorage-build.sh >"pV31disc$4.sh" || return 72
  bash -n "pV31disc$4.sh" || return 72
  bash "pV31disc$4.sh" || return 72
  I=$(sed -n 's/^ISO_PATH=//p' "$3.manifest.txt")
  test -s "$I" || return 72
  isoinfo -i "$I" -x '/WORLD477.PAK;1' | cmp - "$2" || return 72
  isoinfo -i "$I" -x '/SCRIPTS.LUA;1' | cmp - pV31scripts.lua || return 72
  isoinfo -i "$I" -x '/CREDITS.TXT;1' | cmp - pV31credits.txt || return 72
  ISO_PATH_OUT="$I"
  echo "DISC_OK $4 $I"
}
release_disc(){ # stage iso
  if test -n "$2" && fuser -s "$2"; then echo "ISO_OFFEN $1"; return 75; fi
  rm -f "$1/WORLD477.PAK" "$1/SCRIPTS.LUA" "$1/CREDITS.TXT"
  test -e "$1.manifest.txt" && bash ../../fullstorage-release.sh "$PWD/$1.manifest.txt" --abort-failed 2>"pV31rel-$1.err"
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
  while test "$(pgrep -x pcsx2-qt | wc -l)" -gt 1; do
    test "$n" -ge 20 && return 71
    n=$((n+1)); sleep 30
  done
  return 0
}
run_locked(){ # tag timeout befehl... : EIN Schritt unter EINER Sperre
  local tag=$1; shift
  local to=$1; shift
  pre_emu_wait || { logv "PREEMU_FAIL $tag fremder pcsx2 laeuft"; return 71; }
  flock -w 3600 /tmp/asylheim_release.lock timeout "$to" "$@"
  return $?
}
jget(){ python3 -c "import json,sys; d=json.load(open(sys.argv[1])); print(eval(sys.argv[2]))" "$1" "$2"; }

# --- Ship-Disc (Release-ISO) + Disc/ELF-Pruefer, ausserhalb der Sperre ---
SHIP_RC=0
SHIP_HELD=0
SHIP_ISO=
if build_disc_safe pV31.elf "$SHIP_PAK" pV31dvd ship; then
  SHIP_ISO="$ISO_PATH_OUT"
  mkdir -p /var/tmp/asylheim-iso/release
  if cp "$ISO_PATH_OUT" /var/tmp/asylheim-iso/release/pV31-release.iso 2>pV31cp.err; then
    sha256sum /var/tmp/asylheim-iso/release/pV31-release.iso | tee pV31-release.sha256
    ls -l /var/tmp/asylheim-iso/release/pV31-release.iso
    logv "RELEASE_ISO=/var/tmp/asylheim-iso/release/pV31-release.iso"
  else
    SHIP_HELD=1; logv "RELEASE_COPY_FAIL (Disc gehalten: pV31dvd)"
  fi
  ./compact415/build415 verify "$ISO_PATH_OUT" compact415/HESEPE.PAK >pV31-disc415.log 2>&1; echo "DISC415_RC=$?" >> pV31-disc415.log
  ELFSHA=$(sha256sum pV31.elf | cut -d' ' -f1)
  echo "ELF_SHA=$ELFSHA" >> "$V"
  python3 pV31elf450.py "$ISO_PATH_OUT" --expect-elf-sha256 "$ELFSHA" >pV31-elf450.log 2>&1; echo "ELF450_RC=$?" >> pV31-elf450.log
  tail -3 pV31-disc415.log | cut -c1-160; tail -3 pV31-elf450.log | cut -c1-160
else
  SHIP_RC=72; logv "SHIP_DISC_FAIL"
fi

# --- (a) Ship-Standardlauf mit PCM: ein Schritt, eine Sperre ---
SHIP_OK=0
if test "$SHIP_RC" = 0; then
  if run_locked ship 900 bash pV31shipstep.sh "$SHIP_ISO"; then SHIP_OK=1; fi
  logv "SHIP_STEP_OK=$SHIP_OK"
  if test "$SHIP_HELD" = 1; then logv "SHIP_DISC_HELD=1 manifest=pV31dvd.manifest.txt"; else release_disc pV31dvd "$SHIP_ISO"; fi
fi

# --- (b) Fahrt: Ride-Hook (511-A1: Stillstaende + Ladesumme aus dem Emulog) ---
F_OK=0
if build_disc_safe pV31r.elf "$SHIP_PAK" pV31rdvd r; then
  rm -rf pV31r_visual "pV31rtmp"; mkdir -p -m700 "pV31rtmp"
  export TMPDIR="$PWD/pV31rtmp"
  run_locked r 900 python3 -B pV31qaride.py --ini-template "$ORIG_TMPL" --iso "$ISO_PATH_OUT" --boot-timeout-s 38 --outdoor-macro LSTICK_DOWN:4.00,RSTICK_RIGHT:3.10 --out-dir "$PWD/pV31r_visual" >pV31r_visual.log 2>&1
  echo "TOOL_RC r=$?"
  unset TMPDIR
  rm -rf "pV31rtmp"
  python3 pV31measure.py ride pV31r_visual/emulog.txt > pV31r_measure.txt 2>&1; tail -1 pV31r_measure.txt > pV31r_measure.json
  F_OK=$(jget pV31r_measure.json "1 if d['ride_dist_max']>=2050 and d['ride_maxstep']<25 and d['frame_dropped_max']==0 and d['frame_pkdrop_max']==0 and d['tlb']==0 else 0")
  logv "FAHRT_OK=$F_OK dist=$(jget pV31r_measure.json "d['ride_dist_max']") maxstep=$(jget pV31r_measure.json "d['ride_maxstep']")"
  release_disc pV31rdvd "$ISO_PATH_OUT"
else logv "FAHRT_OK=0 (disc)"; fi

# --- (c) 518df-A4-Probe: Kartoffel-Fortsetzung + Einsteigen-Skip (QA-ELF pV31q) ---
EXTRA_OK=0
if build_disc_safe pV31q.elf "$SHIP_PAK" pV31qdvd q; then
  rm -rf pV31q_visual "pV31qtmp"; mkdir -p -m700 "pV31qtmp"
  export TMPDIR="$PWD/pV31qtmp"
  run_locked q 900 python3 -B tools/qa_iso_visual_proof.py --iso "$ISO_PATH_OUT" --boot-timeout-s 38 --ini-template "$ORIG_TMPL" --outdoor-macro LSTICK_DOWN:2.00,RSTICK_RIGHT:60.00 --out-dir "$PWD/pV31q_visual" >pV31q_visual.log 2>&1
  echo "TOOL_RC q=$?"
  unset TMPDIR; rm -rf "pV31qtmp"
  LB=$(grep -n "qav30 potato walk-break" pV31q_visual/emulog.txt 2>/dev/null | head -1 | cut -d: -f1)
  LP=$(grep -n "potato peeled 1/3" pV31q_visual/emulog.txt 2>/dev/null | head -1 | cut -d: -f1)
  if test -n "$LB" && test -n "$LP" && test "$LP" -gt "$LB" && grep -q "qav30 entry OK driving" pV31q_visual/emulog.txt 2>/dev/null; then EXTRA_OK=1; fi
  logv "EXTRA_OK=$EXTRA_OK break_line=${LB:-0} peel_line=${LP:-0}"
  grep -E "qav30|potato peeled" pV31q_visual/emulog.txt 2>/dev/null | head -20 | cut -c1-160
  release_disc pV31qdvd "$ISO_PATH_OUT"
else logv "EXTRA_OK=0 (disc)"; fi
logv "CHAIN_END $(date -u +%FT%TZ)"
cp "$V" /tmp/pV31_qa_verdict.txt 2>/dev/null || true
rm -f /tmp/pV31_qa_wartet
echo "rc=0 done $(date -u +%FT%TZ) elf=pV31.elf pak=$SHIP_PAK ship_ok=$SHIP_OK fahrt_ok=$F_OK extra_ok=$EXTRA_OK" > /tmp/pV31_qa.done
exit 0
