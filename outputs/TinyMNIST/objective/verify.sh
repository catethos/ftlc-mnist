#!/bin/sh
set -eu
src=$(cd "$(dirname "$0")" && pwd)
cmp control.c "$src/../stroke/validation.c"
cmp baseline.c "$src/../stroke/classifier.c"
echo "Both controls match the original stroke sources"
sh "$src/../cpp/verify.sh"
sed 's/classifier.c/baseline.c/' "$src/../coevolve/cli.c" > baseline-main.c
./ftlc-csv -std=c23 -O3 baseline-main.c -o baseline
./baseline < x_test > baseline.pred
./check baseline y_test < baseline.pred
for f in y_test baseline.pred ftlc.pred; do
    od -An -v -tu1 "$f" | awk '{for(i=1;i<=NF;i++) print $i}' > "$f.txt"
done
paste y_test.txt baseline.pred.txt ftlc.pred.txt | awk '{fixed+=($1!=$2 && $1==$3); lost+=($1==$2 && $1!=$3)}
    END {if(NR!=10000)exit 1; print "corrected",fixed,"introduced",lost}'
