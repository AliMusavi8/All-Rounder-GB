#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
ray="${GB_SDK_ROOT:-$HOME/Developer/web-game}/raylib-web/src"
temp=$(mktemp -d)
trap 'rm -rf "$temp"' EXIT
for unit in battle puzzle sports workshop; do
  "${CXX:-clang++}" -std=c++17 -I"$ray" -Isrc "tests/${unit}_test.cpp" -o "$temp/$unit"
  "$temp/$unit"
  echo "$unit checks passed"
done
python3 tests/paths.py
