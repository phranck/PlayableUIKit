#!/usr/bin/env bash
# Export the saved scene and derive PNGs from the approved render.
set -euo pipefail
cd "$(dirname "$0")"
blender -b -t 2 --factory-startup PlayableUIKit.blend --python-exit-code 1 -P export.py
# Blender embeds local file paths in PNG text chunks even without a visible stamp.
magick mogrify -limit thread 2 -define png:exclude-chunk=tEXt,zTXt,iTXt PNG/PlayableUIKit-1024.png
for size in 16 24 32 48 64 96 128 180 192 256 512; do
    magick -limit thread 2 PNG/PlayableUIKit-1024.png -resize "${size}x${size}" \
        -define png:exclude-chunk=tEXt,zTXt,iTXt "PNG32:PNG/PlayableUIKit-${size}.png"
done
