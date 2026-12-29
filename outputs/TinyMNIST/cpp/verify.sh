#!/bin/sh
set -eu
src=$(dirname "$0")
./ftlc-csv -O3 "$src/check.cpp" -o check
for model in validation classifier; do
    bytes=$(wc -c < "$model.c")
    test "$bytes" -lt 1000
    echo "$model $((bytes)) bytes"
    sed "s/classifier.c/$model.c/" "$src/../coevolve/cli.c" > main.c
    ./ftlc-csv -std=c23 -O3 main.c -o digit
    if [ "$model" = validation ]; then
        tail -c 7840000 x_train | ./digit > val.pred
        ./check validation y_train < val.pred
    else
        clang -std=c23 -O3 main.c -o digit-clang
        ./digit-clang < x_test > clang.pred &
        pid=$!
        ./digit < x_test > ftlc.pred
        wait "$pid"
        cmp ftlc.pred clang.pred
        ./check test y_test < ftlc.pred
        echo "FTLC and Clang agreed on every test image"
    fi
done
