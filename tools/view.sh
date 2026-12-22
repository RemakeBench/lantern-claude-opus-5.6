#!/bin/zsh
# Build only your asset files and render small previews on the Mac.
#   tools/view.sh <name> "<globs>" [lantern args...]
# e.g. tools/view.sh robot "robot*.cpp" asset robot/full --view -40,20 --zoom .5 -o work/robot/a.png
cd "$(dirname "$0")/.." || exit 1
N=$1; G=$2; shift 2; B=work/build_$N; mkdir -p work/$N; CM=work/venv/bin/cmake
[ -f $B/Makefile ] || $CM -S . -B $B "-DONLY=$G" > /dev/null || exit 1
nice -n 20 make -C $B -j4 > $B/log.txt 2>&1 || { grep -E -A3 "error" $B/log.txt | head -60; exit 1; }
[ $# -gt 0 ] && nice -n 20 $B/lantern "$@" --threads 6
exit 0
