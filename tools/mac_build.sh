#!/bin/zsh
# Mac smoke-test build (CPU preview backend only). usage: tools/mac_build.sh [build dir]
cd "$(dirname "$0")/.." && B=${1:-work/build_mac}
CM=work/venv/bin/cmake; [ -x $CM ] || CM=cmake
[ -f $B/Makefile ] || $CM -S . -B $B > /dev/null || exit 1
nice -n 20 make -C $B -j6 2>&1 | grep -E "error|warning: unused|Error|\*\*\*" ; [ ${pipestatus[1]} -eq 0 ] && echo "build ok"
