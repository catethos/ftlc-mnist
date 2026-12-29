#!/bin/sh
# Run from an experiment directory. This creates and overwrites build products there.
set -eu
src=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$src/../../.." && pwd)
sh "$src/build.sh" "$root"
sh "$src/prepare.sh" "$root/work/mnist/mnist.npz"
cp "$src/kernel.cpp" "$src/candidate.h" .
clang++ -std=c++20 -O3 -isystem "$(xcrun --show-sdk-path)/usr/include/c++/v1" \
    "$src/search.cpp" -framework Accelerate -o search
./search > run.log
sh "$src/verify.sh" > verification.log
cat verification.log
