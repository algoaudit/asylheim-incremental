set -eu
cd /var/tmp/ship-release19/renderware/poc-ps2
test "$(df -Pm .|awk 'END{print $4}')" -gt 850
test "$(df -Pm /tmp|awk 'END{print $4}')" -gt 600
# flock /tmp/asylheim_cc.lock wird vom Aufrufer gehalten (compile-Sperre).
touch pV30r_main.cpp
nice -n 10 make -j2 -f pV30r.mk >pV30rcc.log 2>&1 || { tail -15 pV30rcc.log|cut -c1-155; exit 1; }
test -s pV30r.elf
ls -l pV30r.elf
sha256sum pV30r.elf
