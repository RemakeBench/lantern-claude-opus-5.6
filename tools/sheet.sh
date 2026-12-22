#!/bin/bash
# Tile images into one contact sheet: tools/sheet.sh out.png cols a.png b.png ...   (cell 640x360; set CELL=960x540 to change)
O=$1; C=$2; shift 2; n=$#; W=${CELL:-640x360}; w=${W%x*}; h=${W#*x}; in=(); for f in "$@"; do in+=(-i "$f"); done
if [ $n -eq 1 ]; then ffmpeg -y -loglevel error -i "$1" -vf "scale=${w}:${h}:flags=lanczos" -frames:v 1 "$O"; echo "$O"; exit; fi
f=""; for ((i=0;i<n;i++)); do f+="[${i}:v]setsar=1,scale=${w}:${h}:flags=lanczos,format=rgb24[v${i}];"; done
for ((i=0;i<n;i++)); do f+="[v${i}]"; done; f+="xstack=inputs=${n}:fill=black:layout="
for ((i=0;i<n;i++)); do f+="$((i%C*w))_$((i/C*h))"; [ $i -lt $((n-1)) ] && f+="|"; done
ffmpeg -y -loglevel error "${in[@]}" -filter_complex "$f" -frames:v 1 "$O" && echo "$O"
