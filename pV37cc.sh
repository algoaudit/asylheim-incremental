set -eu
cd /var/tmp/ship-release19/renderware/poc-ps2
test "$(df -Pm .|awk 'END{print $4}')" -gt 850
test "$(df -Pm /tmp|awk 'END{print $4}')" -gt 600
# flock /tmp/asylheim_cc.lock wird vom Aufrufer gehalten (compile-Sperre).
touch pV37_main.cpp
nice -n 10 make -j2 -f pV37.mk >pV37cc.log 2>&1 || { tail -15 pV37cc.log|cut -c1-155; exit 1; }
test -s pV37.elf
ls -l pV37.elf
sha256sum pV37.elf
