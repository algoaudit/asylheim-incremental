set -eu
cd /var/tmp/ship-release19/renderware/poc-ps2
test "$(df -Pm .|awk 'END{print $4}')" -gt 850
test "$(df -Pm /tmp|awk 'END{print $4}')" -gt 600
# flock /tmp/asylheim_cc.lock wird vom Aufrufer gehalten (compile-Sperre).
touch pV44r_main.cpp
nice -n 10 make -j2 -f pV44r.mk >pV44rcc.log 2>&1 || { tail -15 pV44rcc.log|cut -c1-155; exit 1; }
test -s pV44r.elf
ls -l pV44r.elf
sha256sum pV44r.elf
