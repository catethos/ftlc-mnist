#!/bin/sh
set -eu
src=$(dirname "$0")
for seed in 790 791; do
    sed "s/rng(789)/rng($seed)/" "$src/../evolved/augment.cpp" > coaugment.cpp
    ../native/ftlc -O3 coaugment.cpp -o coaugment
    ./coaugment < x_train > warped$seed
done
