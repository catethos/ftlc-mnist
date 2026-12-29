#!/bin/sh
set -eu
src=$(dirname "$0")
./ftlc-pool -O3 -I. "$src/map.cpp" -o map
# Pick the same combined validation criterion as the C++ search for each pair.
./map $(awk '/^refit/{i=$2;if(!(i in best)||$NF<best[i]){best[i]=$NF;errors[i]=$19}}END{for(i=0;i<4;i++)print errors[i]}' run.log) > pooling.svg
