#!/usr/bin/env bash
# Fixture-Tests fuer den 323-disc-Patch von make_iso.sh.
# Aufruf (Git-Bash oder Linux):  bash test_make_iso.sh [make_iso.sh]
# Ohne Argument wird die make_iso.sh neben dieser Datei getestet.
# genisoimage/isoinfo werden durch Stubs ersetzt, die dieselben
# Aufrufformen bedienen (-o, -sort, -l, -x). Geprueft werden:
# Hardlink-Nutzung, Kopier-Fallback, atomare ISO-Ersetzung,
# Parallel-Laeufe, Aufraeumen, Quell-Integritaet, Fehlfaelle.
# Alle Testdaten liegen in einem eigenen mktemp-Ordner unter /tmp
# und werden am Ende entfernt. Es wird nichts ausserhalb angefasst.
set -uo pipefail

PASS=0; FAIL=0
ok()   { PASS=$((PASS+1)); echo "PASS $1"; }
bad()  { FAIL=$((FAIL+1)); echo "FAIL $1"; }
check() { local name="$1"; shift; if "$@" >/dev/null 2>&1; then ok "$name"; else bad "$name"; fi; }

SELF_DIR="$(cd "$(dirname "$0")" && pwd)"
SCRIPT_UNDER_TEST="${1:-$SELF_DIR/make_iso.sh}"
[ -f "$SCRIPT_UNDER_TEST" ] || { echo "FAIL setup: $SCRIPT_UNDER_TEST fehlt"; exit 1; }

SB="$(mktemp -d /tmp/makeiso323.XXXXXXXX)"
cleanup_sb() {
    case "$SB" in
        /tmp/makeiso323.*) rm -rf -- "$SB" ;;
    esac
}
trap cleanup_sb EXIT

HERE_SB="$SB/src"
STUBBIN="$SB/bin"
mkdir -p "$HERE_SB/tools" "$SB/ps2dev-v120/ps2sdk/iop/irx" "$STUBBIN" "$SB/bin-nolink" "$SB/emptybin"
cp -- "$SCRIPT_UNDER_TEST" "$HERE_SB/make_iso.sh"
chmod +x "$HERE_SB/make_iso.sh"

# --- Fixtures (Textzeilen, damit die Stub-Extraktion bytegenau ist) ---
awk 'BEGIN{for(i=0;i<20000;i++) print "ELF-LINE-"i}' > "$HERE_SB/poc_ps2.elf"
awk 'BEGIN{for(i=0;i<30000;i++) print "PAK-LINE-"i}' > "$HERE_SB/HESEPE.PAK"
printf 'print("fixture")\n' > "$HERE_SB/scripts.lua"
printf 'AUDSRV-FIXTURE\n' > "$SB/ps2dev-v120/ps2sdk/iop/irx/audsrv.irx"
cat > "$HERE_SB/tools/gen_hesepe_pak.py" <<'EOF'
import os
here = os.path.dirname(os.path.abspath(__file__))
poc = os.path.dirname(here)
with open(os.path.join(poc, "HESEPE.PAK"), "wb") as f:
    for i in range(30000):
        f.write(b"PAK-LINE-%d\n" % i)
open(os.path.join(os.path.dirname(poc), "genpak-called"), "w").close()
EOF
printf '#!/usr/bin/env bash\necho would-build-elf >&2\nexit 9\n' > "$HERE_SB/build.sh"
mkdir -p "$HERE_SB/build/disc"
printf 'legacy-sentinel\n' > "$HERE_SB/build/disc/SENTINEL"

# --- Stubs ---
cat > "$STUBBIN/genisoimage" <<'EOS'
#!/usr/bin/env bash
out=""; sortfile=""; stage=""
while [ $# -gt 0 ]; do
  case "$1" in
    -o) out="$2"; shift 2;;
    -sort) sortfile="$2"; shift 2;;
    -V|-iso-level) shift 2;;
    *) stage="$1"; shift;;
  esac
done
if [ -n "${FAKE_GENISO_SLEEP:-}" ]; then sleep "$FAKE_GENISO_SLEEP"; fi
{
  echo "FAKEISO323"
  echo "SORTFILE-BEGIN"
  cat "$sortfile"
  echo "SORTFILE-END"
  echo "INODES-BEGIN"
  for f in "$stage"/*; do stat -c '%i %s %n' -- "$f"; done
  echo "INODES-END"
  for f in "$stage"/*; do
    echo "===FILE $(basename -- "$f")"
    cat -- "$f"
    echo "===END $(basename -- "$f")"
  done
} > "$out"
if [ -n "${FAKE_GENISO_FAIL:-}" ]; then echo "stub-genisoimage-fail" >&2; exit 3; fi
EOS
cat > "$STUBBIN/isoinfo" <<'EOS'
#!/usr/bin/env bash
iso=""; mode=""; path=""
while [ $# -gt 0 ]; do
  case "$1" in
    -i) iso="$2"; shift 2;;
    -l) mode="list"; shift;;
    -x) mode="extract"; path="$2"; shift 2;;
    *) shift;;
  esac
done
name="${path#/}"; name="${name%%;*}"
if [ "$mode" = list ]; then
  grep '^===FILE ' "$iso" | sed 's/^===FILE //'
elif [ "$mode" = extract ]; then
  awk -v n="$name" 'BEGIN{on=0} $0=="===FILE "n{on=1;next} $0=="===END "n{exit} on{print}' "$iso"
fi
EOS
printf '#!/usr/bin/env bash\necho "fakeiso: $1"\n' > "$STUBBIN/file"
printf '#!/usr/bin/env bash\nexit 1\n' > "$SB/bin-nolink/ln"
chmod +x "$STUBBIN/genisoimage" "$STUBBIN/isoinfo" "$STUBBIN/file" "$SB/bin-nolink/ln"
# Echtes python3 sicherstellen (manche Umgebungen haben nur einen Stub).
PYBIN=""
for cand in "$(command -v python3 || true)" "$(command -v python || true)"; do
    if [ -n "$cand" ] && "$cand" -c 'import sys' >/dev/null 2>&1; then PYBIN="$cand"; break; fi
done
if [ -n "$PYBIN" ]; then
    printf '#!/usr/bin/env bash\nexec "%s" "$@"\n' "$PYBIN" > "$STUBBIN/python3"
    chmod +x "$STUBBIN/python3"
fi
# Fuer T9: dirname-Wrapper mit absoluten Pfaden (symlinkte MSYS-Exes
# finden ihre Laufzeit-DLL unter beschraenktem PATH nicht sicher).
printf '#!%s\nexec "%s" "$@"\n' "$(command -v bash)" "$(command -v dirname)" > "$SB/emptybin/dirname"
chmod +x "$SB/emptybin/dirname"

extract() { PATH="$STUBBIN:$PATH" isoinfo -i "$HERE_SB/poc_ps2.iso" -x "$1"; }
src_hashes() { sha256sum "$HERE_SB/poc_ps2.elf" "$HERE_SB/HESEPE.PAK" "$HERE_SB/scripts.lua" "$SB/ps2dev-v120/ps2sdk/iop/irx/audsrv.irx"; }
HASHES_BEFORE="$(src_hashes)"
no_leftovers() {
    [ -z "$(find "$HERE_SB/build" -maxdepth 1 -name '.make-iso.*' -print -quit)" ] \
    && ! ls "$HERE_SB"/.poc_ps2.iso.tmp.* >/dev/null 2>&1
}

echo "== T1 happy path =="
PATH="$STUBBIN:$PATH" bash "$HERE_SB/make_iso.sh" > "$SB/t1.log" 2>&1; rc=$?
[ $rc -eq 0 ] && ok "T1 exit 0" || bad "T1 exit 0 (rc=$rc)"
check "T1 ISO vorhanden" test -s "$HERE_SB/poc_ps2.iso"
extract "/SLES_999.99;1" > "$SB/t1.elf"; check "T1 Boot-ELF bytegleich" cmp -s "$HERE_SB/poc_ps2.elf" "$SB/t1.elf"
extract "/HESEPE.PAK;1" > "$SB/t1.pak"; check "T1 HESEPE.PAK bytegleich" cmp -s "$HERE_SB/HESEPE.PAK" "$SB/t1.pak"
extract "/SCRIPTS.LUA;1" > "$SB/t1.lua"; check "T1 SCRIPTS.LUA bytegleich" cmp -s "$HERE_SB/scripts.lua" "$SB/t1.lua"
extract "/AUDSRV.IRX;1" > "$SB/t1.irx"; check "T1 AUDSRV.IRX bytegleich" cmp -s "$SB/ps2dev-v120/ps2sdk/iop/irx/audsrv.irx" "$SB/t1.irx"
extract "/SYSTEM.CNF;1" | tr -d '\r' > "$SB/t1.cnf"
printf 'BOOT2 = cdrom0:\\SLES_999.99;1\nVER = 1.00\nVMODE = PAL\n' > "$SB/t1.cnf.want"
check "T1 SYSTEM.CNF Inhalt" cmp -s "$SB/t1.cnf.want" "$SB/t1.cnf"
for w in "./SLES_999.99 100000" "./SYSTEM.CNF 90000" "./SCRIPTS.LUA 80000" "./AUDSRV.IRX 70000" "./HESEPE.PAK 1"; do
    grep -qxF "$w" "$HERE_SB/poc_ps2.iso" && ok "T1 Sort-Gewicht: $w" || bad "T1 Sort-Gewicht: $w"
done
l_sles=$(grep -n 'SLES_999.99 100000' "$HERE_SB/poc_ps2.iso" | head -1 | cut -d: -f1)
l_pak=$(grep -n 'HESEPE.PAK 1' "$HERE_SB/poc_ps2.iso" | head -1 | cut -d: -f1)
[ -n "$l_sles" ] && [ -n "$l_pak" ] && [ "$l_sles" -lt "$l_pak" ] && ok "T1 Reihenfolge ELF vor PAK" || bad "T1 Reihenfolge ELF vor PAK"
check "T1 keine Reste" no_leftovers
check "T1 Alt-Ordner unangetastet" test "$(cat "$HERE_SB/build/disc/SENTINEL")" = "legacy-sentinel"
[ "$(src_hashes)" = "$HASHES_BEFORE" ] && ok "T1 Quellen unveraendert" || bad "T1 Quellen unveraendert"
staged_inode=$(awk '/INODES-BEGIN/{f=1;next} /INODES-END/{f=0} f && /SLES_999.99/{print $1}' "$HERE_SB/poc_ps2.iso")
src_inode=$(stat -c %i -- "$HERE_SB/poc_ps2.elf")
if [ "$staged_inode" = "$src_inode" ]; then ok "T1 Hardlink genutzt (gleiche Inode)"; else bad "T1 Hardlink genutzt (Inode staged=$staged_inode src=$src_inode)"; fi
ISO_HASH_T1=$(sha256sum "$HERE_SB/poc_ps2.iso" | awk '{print $1}')

echo "== T5 ln-Fallback (Kopie) =="
PATH="$SB/bin-nolink:$STUBBIN:$PATH" bash "$HERE_SB/make_iso.sh" > "$SB/t5.log" 2>&1; rc=$?
[ $rc -eq 0 ] && ok "T5 exit 0 trotz ln-Fehlschlag" || bad "T5 exit 0 trotz ln-Fehlschlag (rc=$rc)"
grep -q "Hardlink nicht moeglich" "$SB/t5.log" && ok "T5 Fallback geloggt" || bad "T5 Fallback geloggt"
extract "/SLES_999.99;1" > "$SB/t5.elf"; check "T5 Boot-ELF bytegleich" cmp -s "$HERE_SB/poc_ps2.elf" "$SB/t5.elf"
check "T5 keine Reste" no_leftovers
[ "$(src_hashes)" = "$HASHES_BEFORE" ] && ok "T5 Quellen unveraendert" || bad "T5 Quellen unveraendert"

echo "== T6 genisoimage-Fehler behaelt alte ISO =="
ISO_HASH_PRE6=$(sha256sum "$HERE_SB/poc_ps2.iso" | awk '{print $1}')
FAKE_GENISO_FAIL=1 PATH="$STUBBIN:$PATH" bash "$HERE_SB/make_iso.sh" > "$SB/t6.log" 2>&1; rc=$?
[ $rc -ne 0 ] && ok "T6 exit ungleich 0" || bad "T6 exit ungleich 0"
[ "$(sha256sum "$HERE_SB/poc_ps2.iso" | awk '{print $1}')" = "$ISO_HASH_PRE6" ] && ok "T6 alte ISO unveraendert" || bad "T6 alte ISO unveraendert"
check "T6 keine Reste" no_leftovers

echo "== T7 Parallel-Laeufe =="
( PATH="$STUBBIN:$PATH" FAKE_GENISO_SLEEP=1 bash "$HERE_SB/make_iso.sh" > "$SB/t7a.log" 2>&1 ) & pa=$!
( PATH="$STUBBIN:$PATH" FAKE_GENISO_SLEEP=1 bash "$HERE_SB/make_iso.sh" > "$SB/t7b.log" 2>&1 ) & pb=$!
wait $pa; ra=$?; wait $pb; rb=$?
[ $ra -eq 0 ] && [ $rb -eq 0 ] && ok "T7 beide Laeufe exit 0" || bad "T7 beide Laeufe exit 0 (ra=$ra rb=$rb)"
extract "/SLES_999.99;1" > "$SB/t7.elf"; check "T7 finale ISO gueltig" cmp -s "$HERE_SB/poc_ps2.elf" "$SB/t7.elf"
check "T7 keine Reste" no_leftovers
[ "$(src_hashes)" = "$HASHES_BEFORE" ] && ok "T7 Quellen unveraendert" || bad "T7 Quellen unveraendert"

echo "== T8 optionale Eingaben fehlen =="
mv "$HERE_SB/scripts.lua" "$SB/scripts.lua.bak"
mv "$SB/ps2dev-v120/ps2sdk/iop/irx/audsrv.irx" "$SB/audsrv.irx.bak"
PATH="$STUBBIN:$PATH" bash "$HERE_SB/make_iso.sh" > "$SB/t8.log" 2>&1; rc=$?
[ $rc -eq 0 ] && ok "T8 exit 0 ohne Lua/Audsrv" || bad "T8 exit 0 ohne Lua/Audsrv (rc=$rc)"
if extract "/SCRIPTS.LUA;1" | grep -q .; then bad "T8 SCRIPTS.LUA fehlt auf Disc"; else ok "T8 SCRIPTS.LUA fehlt auf Disc"; fi
grep -q "scripts.lua fehlt" "$SB/t8.log" && ok "T8 Hinweis geloggt" || bad "T8 Hinweis geloggt"
check "T8 keine Reste" no_leftovers
mv "$SB/scripts.lua.bak" "$HERE_SB/scripts.lua"
mv "$SB/audsrv.irx.bak" "$SB/ps2dev-v120/ps2sdk/iop/irx/audsrv.irx"

echo "== T8b HESEPE.PAK wird erzeugt =="
mv "$HERE_SB/HESEPE.PAK" "$SB/HESEPE.PAK.bak"; rm -f "$SB/genpak-called"
PATH="$STUBBIN:$PATH" bash "$HERE_SB/make_iso.sh" > "$SB/t8b.log" 2>&1; rc=$?
[ $rc -eq 0 ] && ok "T8b exit 0" || bad "T8b exit 0 (rc=$rc)"
check "T8b Generator lief" test -f "$SB/genpak-called"
check "T8b neue PAK liegt vor" test -s "$HERE_SB/HESEPE.PAK"
extract "/HESEPE.PAK;1" > "$SB/t8b.pak"; check "T8b PAK auf Disc = neue PAK" cmp -s "$HERE_SB/HESEPE.PAK" "$SB/t8b.pak"
check "T8b keine Reste" no_leftovers
mv "$SB/HESEPE.PAK.bak" "$HERE_SB/HESEPE.PAK"

echo "== T9 Werkzeug fehlt (Negativkontrolle) =="
ISO_HASH_PRE=$(sha256sum "$HERE_SB/poc_ps2.iso" | awk '{print $1}')
env PATH="$SB/emptybin" "$(command -v bash)" "$HERE_SB/make_iso.sh" > "$SB/t9.log" 2>&1; rc=$?
[ $rc -ne 0 ] && ok "T9 exit ungleich 0" || bad "T9 exit ungleich 0"
grep -q "FAIL: genisoimage fehlt" "$SB/t9.log" && ok "T9 FAIL-Meldung" || bad "T9 FAIL-Meldung"
[ "$(sha256sum "$HERE_SB/poc_ps2.iso" | awk '{print $1}')" = "$ISO_HASH_PRE" ] && ok "T9 ISO unveraendert" || bad "T9 ISO unveraendert"
check "T9 kein Staging angelegt" no_leftovers
check "T9 Alt-Ordner weiter unangetastet" test "$(cat "$HERE_SB/build/disc/SENTINEL")" = "legacy-sentinel"

echo "SUMMARY pass=$PASS fail=$FAIL"
[ $FAIL -eq 0 ]
