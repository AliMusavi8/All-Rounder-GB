#!/bin/bash
# Pack the five 2-by-2 scene sheets, then the hand-painted travel map.
set -euo pipefail
cd "$(dirname "$0")/.."
if [[ "$#" != 6 && "$#" != 7 ]]; then echo "Usage: $0 sheet0.png sheet1.png sheet2.png sheet3.png sheet4.png map.png [sports.png]"; exit 2; fi
mkdir -p assets/trails
palette='split[a][b];[a]palettegen=reserve_transparent=0[p];[b][p]paletteuse=dither=none'
for i in 0 1 2 3 4; do
    ffmpeg -v error -y -i "$1" -vf "scale=1024:576:flags=lanczos,$palette" -frames:v 1 "assets/trails/route$i.png"
    shift
done
ffmpeg -v error -y -i "$1" -vf "scale=316:202:flags=lanczos,$palette" -frames:v 1 assets/trails/map.png
if [[ -n "${2:-}" ]]; then
    ffmpeg -v error -y -i "$2" -vf "scale=1024:576:flags=lanczos,$palette" -frames:v 1 assets/trails/sports.png
fi
