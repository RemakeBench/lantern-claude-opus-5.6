#!/bin/bash
# Full-length low-resolution film with sound: tools/animatic.sh <pod tag> <name> [size] [spp]
set -e; cd "$(dirname "$0")/.."; P=$1; N=$2; SZ=${3:-960x540}; SPP=${4:-16}; mkdir -p work/animatic
TAIL=2 tools/gpu.sh $P ani_$N work/animatic/$N film --start 1 --end 2250 --size $SZ --spp $SPP --slices 2 --crf 16 --preset fast -o OUT/video.mp4
work/build_mac/lantern sound -o work/animatic/sound.wav; ffmpeg -y -loglevel error -i work/animatic/$N/video.mp4 -i work/animatic/sound.wav -c:v copy -c:a aac -b:a 192k work/animatic/$N.mp4; ls -la work/animatic/$N.mp4
