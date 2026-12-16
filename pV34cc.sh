set -eu
cd /var/tmp/ship-release19/renderware/poc-ps2
test "$(df -Pm .|awk 'END{print $4}')" -gt 850
test "$(df -Pm /tmp|awk 'END{print $4}')" -gt 600
# flock /tmp/asylheim_cc.lock wird vom Aufrufer gehalten (compile-Sperre).
touch pV34_main.cpp
nice -n 10 make -j2 -f pV34.mk >pV34cc.log 2>&1 || { tail -15 pV34cc.log|cut -c1-155; exit 1; }
test -s pV34.elf
ls -l pV34.elf
sha256sum pV34.elf
