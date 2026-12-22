#!/bin/bash
# Publish shared code (render, film, core, main) from the private tree work/lead to src with a three-way merge, so nobody's edit is lost.
cd "$(dirname "$0")/.."; B=work/lead_base; bad=0
for f in $(cd work/lead/src && find render film core main.cpp -type f); do
  cmp -s work/lead/src/$f src/$f && continue; mkdir -p "$(dirname work/tmp/pub/$f)"; [ -f $B/$f ] || cp src/$f work/tmp/pub/base; BF=$B/$f; [ -f $BF ] || BF=work/tmp/pub/base
  if cmp -s $BF src/$f; then cp work/lead/src/$f src/$f; echo "copy  $f"; else git merge-file -p work/lead/src/$f $BF src/$f > work/tmp/pub/m && cp work/tmp/pub/m src/$f && echo "merge $f" || { echo "CONFLICT $f"; bad=1; }; fi
done
for f in src/render/cpu.cpp src/render/common.cpp src/core/scene.cpp src/film/shots.cpp src/main.cpp; do clang++ -std=c++20 -fsyntax-only -w $f || bad=1; done
[ $bad = 0 ] && rsync -a --delete src/ work/lead/src/ && mkdir -p $B && rsync -a --delete src/render src/film src/core src/main.cpp $B/ && echo published
