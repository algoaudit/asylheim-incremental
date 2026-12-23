#!/bin/bash
# 566 Ship-Lauf in der Distro (via slot_lauf): Args: ISO TMPL TAG
# Wie shipk568: Proof mit freier INI-Vorlage (EE-Takt), dann Measure.
set -u
ISO="$1"; TMPL="$2"; TAG="$3"
MACRO="LSTICK_DOWN:4.00,RSTICK_RIGHT:3.10"
OUTD="/work/lauf/$TAG/out"
mkdir -p -m700 "/work/tmp-$TAG" "$OUTD" "/mnt/g/Arnold/VS-Code/Asylheim-PS2/arbeit/lokal-qa/$TAG"
export TMPDIR="/work/tmp-$TAG"
echo "SHIP581 tag=$TAG iso=$ISO tmpl=$TMPL display=$QA_DISPLAY cpus=$CPUS $(date -u +%FT%TZ)"
nice -n 10 taskset -c "$CPUS" python3 -B /qa/tools/qa_iso_visual_proof.py \
  --iso "$ISO" --boot-timeout-s 300 --ini-template "$TMPL" \
  --display "$QA_DISPLAY" \
  --outdoor-macro "$MACRO" \
  --out-dir "$OUTD"
echo "PROOF_RC=$?"
python3 /qa/pV28measure.py standard "$OUTD/emulog.txt" > "$OUTD/measure.txt" 2>&1 || true
tail -1 "$OUTD/measure.txt" > "$OUTD/measure.json" 2>/dev/null || true
cat "$OUTD/measure.json" 2>/dev/null || true
cp -a "$OUTD"/. "/mnt/g/Arnold/VS-Code/Asylheim-PS2/arbeit/lokal-qa/$TAG/" && echo COPY_OK
echo SHIP581_DONE
