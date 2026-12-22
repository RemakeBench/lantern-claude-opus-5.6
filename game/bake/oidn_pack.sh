#!/bin/bash
# Fetches OIDN 2.3.3 once on the Mac and keeps only its CUDA parts: oidn_pack.sh <cache folder>  ->  <cache folder>/oidn_cuda.tgz
# run.sh sends this file to the pod, because GitHub downloads crawl on some hosts.
set -e; D=$1; V=2.3.3; T=oidn-$V.x86_64.linux; mkdir -p "$D"; [ -s "$D/oidn_cuda.tgz" ] && exit 0
[ -s "$D/oidn.tgz" ] || curl -sfL --retry 3 -o "$D/oidn.tgz" https://github.com/RenderKit/oidn/releases/download/v$V/$T.tar.gz
rm -rf "$D/x"; mkdir "$D/x"; tar xzf "$D/oidn.tgz" -C "$D/x" $T/include $T/lib; find "$D/x/$T/lib" \( -name '*sycl*' -o -name '*hip*' -o -name '*device_cpu*' -o -name 'libur_*' -o -name 'libtbbbind*' -o -name cmake \) -prune -exec rm -rf {} +
COPYFILE_DISABLE=1 tar --no-xattrs --no-mac-metadata -czf "$D/oidn_cuda.tmp" -C "$D/x" $T; mv "$D/oidn_cuda.tmp" "$D/oidn_cuda.tgz"; rm -rf "$D/x" "$D/oidn.tgz"
