#!/bin/sh
set -eu
src=$(cd "$(dirname "$0")" && pwd)
out=$PWD
root=$(cd "$src/../../.." && pwd)
cp "$src/decoder.h" "$out/gen/"
cp "$src/plugin.cpp" "$out/gen/weights.cpp"
cp "$src/../stroke/genes.h" "$out/gen/"
cp "$src/../stroke/plugin.cpp" "$out/gen/stroke.cpp"
printf '#include "data/csv.cpp"\n#include "stroke.cpp"\n#include "weights.cpp"\n' > "$out/gen/ftlc_plugins.inc"
cd "$root/ftlc"
"$root/work/native/ftlc" -O3 -std=c++23 -DFTL_ARCH_A64 -DFTL_OS_MACOS -DFTLC_PLUGINS \
    -Isrc -I"$out/gen" -Iplugins src/unity.cpp -o "$out/ftlc-weights"
"$out/ftlc-weights" --plugins
