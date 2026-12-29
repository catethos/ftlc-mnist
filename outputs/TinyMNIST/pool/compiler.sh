#!/bin/sh
set -eu
src=$(cd "$(dirname "$0")" && pwd)
out=$PWD
root=$(cd "$src/../../.." && pwd)
cp "$src/expression.h" "$src/plugin.cpp" "$out/gen/"
printf '#include "data/csv.cpp"\n#include "plugin.cpp"\n' > "$out/gen/ftlc_plugins.inc"
cd "$root/ftlc"
"$root/work/native/ftlc" -O3 -std=c++23 -DFTL_ARCH_A64 -DFTL_OS_MACOS -DFTLC_PLUGINS \
    -Isrc -I"$out/gen" -Iplugins src/unity.cpp -o "$out/ftlc-pool"
"$out/ftlc-pool" --plugins
