#!/bin/sh
set -eu
cd "$(dirname "$0")"
export ZIG_GLOBAL_CACHE_DIR="$PWD/../../../work/mnist/web/cache"
zig cc -target wasm32-wasi -std=c23 -O3 -mexec-model=reactor \
    -Wl,--export=f -Wl,--export=pixels -Wl,--strip-all model.c -o classifier.wasm
zig cc -target wasm32-wasi -std=c23 -O3 -mexec-model=reactor \
    -Wl,--export=f -Wl,--export=pixels -Wl,--strip-all jointspin.c -o jointspin.wasm
node build.mjs
