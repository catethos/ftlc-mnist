#!/bin/sh
set -eu
mkdir -p checks
cd checks
cat > probe.cpp <<'CPP'
#include <cmath>
struct Candidate { int unused; };
Candidate batch[3];
__import("test.pool");
int main(){
    return !(pooling<0>(3,4)==9 && pooling<1>(3,4)==2 && pooling<2>(3,4)==0);
}
CPP
printf '%s\n' '*p-6aup-7av' 'p-7huv' 'p-7@huv:+auav' > test.pool
../ftlc-pool --plugin-trace probe.cpp -o probe
./probe
printf '%s\n' 'p-7@huv:+au' > test.pool
if ../ftlc-pool probe.cpp -o bad > error.log 2>&1; then exit 1; fi
grep 'invalid pooling expression' error.log
