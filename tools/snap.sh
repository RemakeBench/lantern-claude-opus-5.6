#!/bin/bash
# Refresh work/good (last source state that compiles): asset groups are copied only if every file of the group passes a syntax check.
cd "$(dirname "$0")/.."; G=work/good; mkdir -p $G/src; cp CMakeLists.txt $G/; for d in core render film; do rsync -a --delete src/$d $G/src/; done; cp src/main.cpp $G/src/; [ -e $G/third_party ] || ln -s ../../third_party $G/third_party; [ -e $G/tools ] || ln -s ../../tools $G/tools
cp src/assets/{assets.h,modules.h,modules_stub.cpp,plants_stub.cpp,kit_demo.cpp,earth_demo.cpp} $G/src/assets/
for grp in "ext_spine ext_ring" "ext_mirror dock tug_ext" "cockpit" "corridor" "avionics" "greenhouse cupola" "plants" "robot" "suit tablet"; do
  fs=(); for p in $grp; do for f in src/assets/$p*; do [ -e "$f" ] && fs+=("$f"); done; done; ok=1; pids=(); 
  for f in "${fs[@]}"; do case $f in *stub.cpp) ;; *.cpp) nice -n 20 clang++ -std=c++20 -fsyntax-only -w -Werror=return-type "$f" 2>/dev/null & pids+=($!);; esac; done; for p in "${pids[@]}"; do wait $p || ok=0; done
  if [ $ok = 1 ]; then for p in $grp; do rsync -a --delete --include="$p*" --exclude='*' src/assets/ $G/src/assets/; done; echo "ok   $grp"; else echo "KEEP $grp (does not compile now)"; fi
done
