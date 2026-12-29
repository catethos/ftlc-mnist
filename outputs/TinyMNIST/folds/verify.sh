#!/bin/sh
set -eu
src=$(cd "$(dirname "$0")" && pwd)
cmp baseline.c "$src/../stroke/classifier.c"
echo "Full control matches stroke classifier"
pids=""
for i in 0 1 2 3 4; do
    test "$(wc -c < fold$i.c)" -lt 1000
    sed "s/model.c/fold$i.c/" "$src/fold.c" > fold-main.c
    ./ftlc-csv -O3 -std=c23 -DHELD=$i fold-main.c -o fold$i
    ./fold$i < x_train > fold$i.log &
    pids="$pids $!"
done
for model in baseline classifier; do
    bytes=$(wc -c < "$model.c")
    test "$bytes" -lt 1000
    echo "$model $((bytes)) bytes"
    sed "s/classifier.c/$model.c/" "$src/../coevolve/cli.c" > main.c
    ./ftlc-csv -std=c23 -O3 main.c -o "$model"
    "./$model" < x_test > "$model.pred" &
    pids="$pids $!"
done
clang -std=c23 -O3 main.c -o digit-clang
./digit-clang < x_test > clang.pred
for pid in $pids; do wait "$pid"; done
cat fold[0-4].log
cmp classifier.pred clang.pred
echo "FTLC and Clang agreed on every test prediction"
./ftlc-csv -O3 "$src/../cpp/check.cpp" -o check
./check baseline y_test < baseline.pred
./check classifier y_test < classifier.pred
for f in y_test baseline.pred classifier.pred; do
    od -An -v -tu1 "$f" | awk '{for(i=1;i<=NF;i++) print $i}' > "$f.txt"
done
paste y_test.txt baseline.pred.txt classifier.pred.txt | awk '{fixed+=($1!=$2 && $1==$3); lost+=($1==$2 && $1!=$3)}
    END {if(NR!=10000)exit 1; print "corrected",fixed,"introduced",lost}'
