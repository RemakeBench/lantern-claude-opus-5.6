#!/bin/bash
# Part of a review package, so finished areas can render while another is still being built.
#   tools/review_part.sh <pod> <round> survey <id,id,...>      tools/review_part.sh <pod> <round> film|clay <frame,frame,...>
set -e; cd "$(dirname "$0")/.."; export SRCDIR=work/good; P=$1; R=work/review$2; K=$3; L=$4; T=$R/part_$1_$K; mkdir -p $R/survey $R/film $R/film_clay
case $K in
 survey) TAIL=400 tools/gpu.sh $P rev_$K $T survey tools/survey.tsv --only $L --spp 80 -o OUT | grep -E "rror|WARN|no asset" || true; mv $T/*.jpg $R/survey/;;
 clay) TAIL=400 tools/gpu.sh $P rev_$K $T frame $L --size 1920x1080 --spp 48 --clay --jpg -o OUT | grep -E "rror|WARN" || true; mv $T/*.jpg $R/film_clay/;;
 film) TAIL=400 tools/gpu.sh $P rev_$K $T frame $L --size 3840x2160 --spp ${FSPP:-48} --slices 5 --jpg -o OUT | grep -E "rror|WARN" || true; for f in $T/f*.jpg; do nice ffmpeg -v error -y -i $f -vf scale=2560:-1:flags=lanczos -q:v 2 $R/film/$(basename $f); done;;
esac
rm -rf $T; echo "$K done $(date -u +%H:%M)"; ls $R/survey | wc -l; ls $R/film | wc -l; ls $R/film_clay | wc -l
