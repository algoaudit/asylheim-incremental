#!/bin/bash
# pV34shipstep.sh - Schritt (a): Ship-Standardlauf mit PCM-Mitschnitt.
# Laeuft unter EINER flock-Huelle (Aufrufer pV34qa.sh, run_locked ship).
# Kein Warten hier: Platz/Tor prueft der Aufrufer vorher. Timeout 600 nur Emulator.
set +e
cd /var/tmp/ship-release19/renderware/poc-ps2 || exit 70
ISO=$1
V=pV34_verdict.txt
logv(){ echo "$1" | tee -a "$V"; }
ORIG_TMPL=/tmp/poc-ps2-verify-home/.config/PCSX2/inis/PCSX2.ini
umask 077
D=$(mktemp -d "$PWD/pcm27.XXXXXXXX")
export PULSE_RUNTIME_PATH="$D" PULSE_STATE_PATH="$D/state" PULSE_SERVER="unix:$D/native" PULSE_COOKIE="$D/cookie"
mkdir "$D/state"
pulseaudio --daemonize=no --use-pid-file=no --exit-idle-time=-1 -n --load="module-native-protocol-unix socket=$D/native auth-anonymous=1" --load="module-null-sink sink_name=asylqa rate=48000 channels=2" >pV34pulse.log 2>&1 8>&- 9>&- & # Sperr-fd schliessen: kein Waisenprozess darf die Emulatorsperre halten (V27-parec-Lehre, Orchestrator 14:06)
pa=$!
for i in $(seq 1 80); do pactl info >/dev/null 2>&1 && break; sleep .1; done
sed 's/^Backend = Null/Backend = Cubeb/' "$ORIG_TMPL" >"$D/template.ini"
mkdir -p -m700 "$PWD/pV34ship_tmp"
export TMPDIR="$PWD/pV34ship_tmp"
parec --device=asylqa.monitor --format=s16le --rate=48000 --channels=2 --raw >pV34.pcm 2>parec27.log 8>&- 9>&- & # Sperr-fd schliessen (s. pulseaudio oben); Ende nur per gespeicherter PID
PAREC_PID=$!
rm -rf pV34_visual
timeout 600 python3 -B tools/qa_iso_visual_proof.py --iso "$ISO" --boot-timeout-s 38 --ini-template "$D/template.ini" --outdoor-macro LSTICK_DOWN:4.00,RSTICK_RIGHT:3.10 --out-dir "$PWD/pV34_visual" >pV34_visual.log 2>&1
echo "VISUAL_RC=$?"
kill -TERM "$PAREC_PID" 2>/dev/null; wait "$PAREC_PID" 2>/dev/null; PAREC_PID=
ffmpeg -v info -f s16le -ar 48000 -ac 2 -i pV34.pcm -af volumedetect -f null - 2>&1 | grep -E 'max_volume|mean_volume' || true
kill -TERM "$pa" 2>/dev/null; wait "$pa" 2>/dev/null; pa=
if test -n "$(ls -A pV34ship_tmp 2>/dev/null)"; then echo "TMP_REST" >> "$V"; fi
unset TMPDIR
if test -d "$D" && test "${D%/*}" = "$PWD"; then rm -rf -- "$D"; fi
python3 pV34measure.py standard pV34_visual/emulog.txt > pV34ship_measure.txt 2>&1; tail -1 pV34ship_measure.txt > pV34ship_measure.json
jget(){ python3 -c "import json,sys; d=json.load(open(sys.argv[1])); print(eval(sys.argv[2]))" "$1" "$2"; }
logv "SHIP_MEDIAN=$(jget pV34ship_measure.json "d['median_ms']") P95MAX=$(jget pV34ship_measure.json "d['max_ms']") STEADYMAX=$(jget pV34ship_measure.json "d['steady_max_ms']") DROPPED=$(jget pV34ship_measure.json "d['dropped_max']") PKDROP=$(jget pV34ship_measure.json "d['pkdrop_max']") TCSKIPWIN=$(jget pV34ship_measure.json "d['tcskip_windows']") TLB=$(jget pV34ship_measure.json "d['tlb']")"
NB499_MARK=$(grep -c 'markers built collect=30 dests=8 racecps=9' pV34_visual/emulog.txt 2>/dev/null || true)
WARN_CPU=$(grep -c 'WARN cpuBoxes' pV34_visual/emulog.txt 2>/dev/null || true)
logv "NB499_MARKERS=$NB499_MARK WARN_CPU=$WARN_CPU"
test -s pV34ship_measure.json
