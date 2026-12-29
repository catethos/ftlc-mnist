#!/bin/sh
set -eu
src=$(cd "$(dirname "$0")" && pwd)
cpp="$src/../cpp"
root=$(cd "$src/../../.." && pwd)
sh "$cpp/build.sh" "$root"
sh "$src/compiler.sh"
sh "$src/test.sh"
sh "$cpp/prepare.sh" "$root/work/mnist/mnist.npz"
head -2 "$cpp/finalists.csv" > gen.csv
echo cch1pt4 > gen.stroke
./ftlc-weights -O3 -I. -DEVOLVE_STROKE "$cpp/kernel.cpp" -o features
cp "$src/book.cpp" .
clang++ -O3 -std=c++20 -isystem "$(xcrun --show-sdk-path)/usr/include/c++/v1" \
    "$src/evolve.cpp" -framework Accelerate -o evolve
./evolve > run.log
cmp control.c "$src/../stroke/validation.c"
sh "$cpp/verify.sh" > verification.log
cat verification.log
