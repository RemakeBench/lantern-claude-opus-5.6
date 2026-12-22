#!/bin/sh
# Compiles the exporter, writes the WAV files to work/audio/wav and the encoded clips to public/audio. Run from anywhere.
set -e
cd "$(dirname "$0")/.."
mkdir -p work/audio/wav public/audio
nice -n 20 clang++ -std=c++20 -O2 -Wall -o work/audio/audio_export audio_export/main.cpp
nice -n 20 work/audio/audio_export work/audio/wav
nice -n 20 env -u PYTHONPATH python3 audio_export/encode.py work/audio/wav public/audio
