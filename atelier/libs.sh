#!/bin/bash
# SPDX-License-Identifier: Apache-2.0
# Copyright 2026 orilaxnet. See LICENSE.
# libs.sh - fetches the optional library, Open Image Denoise, in a fixed version into lib/ (not in git), checks it, keeps only what the processor needs.
# After it: make. Without lib/ the engine builds and draws as ever; --denoise then says what is missing.
# It needs glibc 2.27 and a processor with AVX2: Ubuntu 20.04 (glibc 2.31) and newer will do. Licence: NOTICE.
set -e; cd "$(dirname "$0")"; mkdir -p lib
fetch() { local name=$1 file=$2 sum=$3 url=$4 strip=$5; shift 5; [ -f "lib/$name/ok-$sum" ] && { echo "$name: there"; return; }
  local d; d=$(mktemp -d lib/.get.XXXX); trap 'rm -rf "$d"' RETURN; curl -fSL --retry 4 -o "$d/$file" "$url"; echo "$sum  $d/$file" | sha256sum -c - || { echo "$name: wrong checksum, not used"; exit 1; }
  mkdir "$d/x"; tar xzf "$d/$file" -C "$d/x" --strip-components="$strip" --wildcards "$@"; rm -rf "lib/$name"; mv "$d/x" "lib/$name"; touch "lib/$name/ok-$sum"; echo "$name: fetched, $(du -sh "lib/$name" | cut -f1)"; }
want=${1:-all}
if [ "$want" = all ] || [ "$want" = oidn ]; then fetch oidn oidn.tgz 743c3e2aff8c220d5d70fe6cb970fb3d36f2702d2693c61d1d148e404cf37cd6 https://github.com/RenderKit/oidn/releases/download/v2.5.1/oidn-2.5.1.x86_64.linux.tar.gz 1 '*/include/*' '*/lib/libOpenImageDenoise.so*' '*/lib/libOpenImageDenoise_core.so*' '*/lib/libOpenImageDenoise_device_cpu.so*' '*/lib/libtbb.so*' '*/doc/LICENSE.txt' '*/doc/third-party*'; fi
