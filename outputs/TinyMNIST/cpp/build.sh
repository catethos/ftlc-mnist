#!/bin/sh
# Run in the experiment's build directory, with the workspace root as argument.
set -eu
out=$PWD
cd "$1"
ft=$PWD/work/native/ftlc
cd ftlc
mkdir -p "$out/gen"
echo '#include "data/csv.cpp"' > "$out/gen/ftlc_plugins.inc"
build() {
    "$ft" -O3 -std=c++23 -DFTL_ARCH_A64 -DFTL_OS_MACOS -Isrc -I"$out/gen" "$@"
}
"$ft" -O3 -std=c++23 src/tools/mkembed.cpp -o "$out/mkembed"
"$out/mkembed" src "$out/gen" a64-macos
build src/tools/mkimage.cpp -o "$out/mkimage"
"$out/mkimage" "$out/gen/libimage.bin" "$out/gen/libimage_embed.cpp"
build -DFTLC_PLUGINS -Iplugins src/unity.cpp -o "$out/ftlc-csv"
"$out/ftlc-csv" --plugins
