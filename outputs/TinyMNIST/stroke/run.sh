#!/bin/sh
set -eu
src=$(cd "$(dirname "$0")" && pwd)
cpp="$src/../cpp"
root=$(cd "$src/../../.." && pwd)
sh "$cpp/build.sh" "$root"
sh "$src/compiler.sh"
sh "$cpp/prepare.sh" "$root/work/mnist/mnist.npz"
sh "$src/test.sh"
cp "$cpp/kernel.cpp" "$cpp/candidate.h" .
clang++ -O3 -std=c++20 -isystem "$(xcrun --show-sdk-path)/usr/include/c++/v1" \
    "$src/evolve.cpp" -framework Accelerate -o evolve
./evolve > run.log
cmp control.c "$cpp/validation.c"
sh "$cpp/verify.sh" > verification.log
cat verification.log
