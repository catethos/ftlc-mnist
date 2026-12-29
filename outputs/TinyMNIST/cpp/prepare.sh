#!/bin/sh
set -eu
src=$(dirname "$0")
# This exact archive has four contiguous uint8 arrays with 80-byte .npy headers.
echo "731c5ac602752760c8e48fbffcf8c3b850d9dc2a2aedcf2cc48468fc17b673d1  $1" | shasum -a 256 -c -
for name in x_train y_train x_test y_test; do
    unzip -p "$1" "$name.npy" | tail -c +81 > "$name"
done
./ftlc-csv -O3 "$src/../evolved/augment.cpp" -o augment
cp x_train images
for seed in 789 790 791; do
    ./augment "$seed" < x_train >> images
done
test "$(wc -c < images)" -eq 164640000
