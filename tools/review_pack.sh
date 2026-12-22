#!/bin/bash
# Renders everything an independent reviewer sees: survey sheets for every family, film frames in colour and clay.
#   tools/review_pack.sh <survey pod> <film pod> <round>   ->  work/review<round>/{survey,film,film_clay}
# Film frames are rendered at the final 3840x2160 and shown at 2560x1440.
set -e; cd "$(dirname "$0")/.."; export SRCDIR=work/good; P=$1; Q=$2; R=work/review$3; F=30,150,280,330,430,520,570,640,690,735,790,870,930,960,1040,1075,1120,1170,1205,1240,1290,1345,1390,1430,1470,1500,1550,1580,1620,1700,1770,1835,1880,1925,1960,2020,2060,2100,2150,2200
mkdir -p $R
( TAIL=400 tools/gpu.sh $P rev $R/survey survey tools/survey.tsv --spp 80 -o OUT | grep -E "rror|WARN|no asset" || true
  TAIL=400 tools/gpu.sh $P rev $R/film_clay frame $F --size 1920x1080 --spp 48 --clay --jpg -o OUT | grep -E "rror|WARN" || true ) &
TAIL=400 tools/gpu.sh $Q revf $R/film4k frame $F --size 3840x2160 --spp 40 --slices 5 --jpg -o OUT | grep -E "rror|WARN" || true
mkdir -p $R/film; for f in $R/film4k/f*.jpg; do nice ffmpeg -v error -y -i $f -vf scale=2560:-1:flags=lanczos -q:v 2 $R/film/$(basename $f); done; rm -rf $R/film4k
wait; ls $R/survey | wc -l; ls $R/film | wc -l; ls $R/film_clay | wc -l; du -sh $R
