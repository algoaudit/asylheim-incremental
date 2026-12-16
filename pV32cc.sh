set -eu
cd /var/tmp/ship-release19/renderware/poc-ps2
test "$(df -Pm .|awk 'END{print $4}')" -gt 850
test "$(df -Pm /tmp|awk 'END{print $4}')" -gt 600
# flock /tmp/asylheim_cc.lock wird vom Aufrufer gehalten (compile-Sperre).
touch pV32_main.cpp
nice -n 10 make -j2 -f pV32.mk >pV32cc.log 2>&1 || { tail -15 pV32cc.log|cut -c1-155; exit 1; }
test -s pV32.elf
ls -l pV32.elf
sha256sum pV32.elf
