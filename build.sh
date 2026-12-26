#!/bin/bash
set -eo pipefail
cd "$(dirname "$0")"
root="${GB_SDK_ROOT:-$HOME/Developer/web-game}"
export EMSDK_QUIET=1
source "$root/emsdk/emsdk_env.sh"
ray="$root/raylib-web/src"
if [[ ! -f "$ray/libraylib.web.a" ]]; then
    make -C "$ray" -j4 PLATFORM=PLATFORM_WEB GRAPHICS=GRAPHICS_API_OPENGL_ES3
fi
for n in 0 1 2; do
    if [[ "maps/field$n.tmx" -nt "maps/field$n.csv" ]]; then
        tiled --export-map csv "maps/field$n.tmx" "maps/field$n.csv"
    fi
done
python3 tools/pack_maps.py
args=(-std=c++17 -O3 -I"$ray" src/*.cpp "$ray/libraylib.web.a" -sUSE_GLFW=3
      -sMIN_WEBGL_VERSION=2 -sMAX_WEBGL_VERSION=2 -sALLOW_MEMORY_GROWTH=1
      -sINITIAL_MEMORY=67108864 -sSTACK_SIZE=1048576 -sENVIRONMENT=web
      --shell-file shell.html --embed-file assets --embed-file build/ground.bin@maps/ground.bin)
case "${1:-all}" in
    test) mkdir -p build; em++ "${args[@]}" -DTEST_HOOKS -sSINGLE_FILE=1 -o build/check.html ;;
    all|web|local)
        if [[ "${1:-all}" != local ]]; then
            mkdir -p dist
            em++ "${args[@]}" -o dist/index.html
            python3 tools/web_release.py
        fi
        if [[ "${1:-all}" != web ]]; then
            em++ "${args[@]}" -sSINGLE_FILE=1 -o 'All-Rounder GB.html'
        fi ;;
    *) echo 'Usage: ./build.sh [all|web|local|test]' >&2; exit 2 ;;
esac
