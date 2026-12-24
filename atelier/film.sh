#!/bin/bash
# SPDX-License-Identifier: Apache-2.0
# Copyright 2026 orilaxnet. See LICENSE.
# film.sh NAME [options of the scene] - draws all frames (those already there are kept) and joins them to out/NAME/NAME.mp4. SOUND=voice.wav adds sound.
set -e; cd "$(dirname "$0")"; n=$1; shift; make -s "bin/$n"; "bin/$n" --size 1080x1920 --out "out/$n/frames" "$@"
ffmpeg -v error -y -framerate "${FPS:-30}" -pattern_type glob -i "out/$n/frames/f*.png" ${SOUND:+-i "$SOUND" -c:a aac -shortest} -c:v libx264 -preset slow -crf 16 -pix_fmt yuv420p -movflags +faststart "out/$n/$n.mp4"; ls -la "out/$n/$n.mp4"
