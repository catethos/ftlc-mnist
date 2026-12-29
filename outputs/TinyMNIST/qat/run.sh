#!/bin/sh
set -eu
src=$(cd "$(dirname "$0")" && pwd)
cpp="$src/../cpp"
root=$(cd "$src/../../.." && pwd)
sh "$cpp/build.sh" "$root"
sh "$src/../stroke/compiler.sh"
sh "$cpp/prepare.sh" "$root/work/mnist/mnist.npz"
head -2 "$cpp/finalists.csv" > gen.csv
echo cch1pt4 > gen.stroke
./ftlc-stroke -O3 -I. -DEVOLVE_STROKE "$cpp/kernel.cpp" -o features
clang++ -O3 -std=c++20 -isystem "$(xcrun --show-sdk-path)/usr/include/c++/v1" \
    "$src/train.cpp" -framework Accelerate -o train
./train > run.log
sh "$src/../objective/verify.sh" > verification.log
cat verification.log
