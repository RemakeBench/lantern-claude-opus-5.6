#!/bin/bash
# GPU preview of your own assets on the shared dev pod (1280x720 is fine; keep it under ~20 images per call).
#   tools/gview.sh <you> "<your globs>" asset <name> --view az,el:az,el --zoom .3 [--clay] [--size 1280x720] [--spp 48] -o OUT/x.png
#   -> files land in work/<you>/gpu/   (OUT is replaced by the remote output folder; that local folder is emptied on every call)
cd "$(dirname "$0")/.."; N=$1; G=$2; shift 2; ONLY="$G" TAIL=30 tools/gpu.sh ${POD:-dev1} v_$N work/$N/gpu "$@" 2>&1 | grep -vE "^  trace|^GPU backend"
