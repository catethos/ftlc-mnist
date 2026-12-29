#!/bin/sh
set -eu
src=$(cd "$(dirname "$0")" && pwd)
mkdir -p checks
cd checks
cat > probe.cpp <<'CPP'
#include <cmath>
struct Candidate {int unused;};
Candidate batch[3];
template<int I>struct Detector;
__import("gen.stroke");
int main(){
    unsigned char p[784]={};
    p[101]=5;p[99]=2;p[128]=4;p[102]=9;p[98]=1;
    float x,y;double t;
    Detector<0>::gradient(p,100,0,x,y,t);
    if(x!=3||y!=4||t!=3.75||Detector<0>::response(x,y,0,1,t,0)!=.25)return 1;
    if(Detector<1>::response(x,y,0,1,t,5)!=.5)return 1;
    if(Detector<2>::response(x,y,0,1,t,5)!=1.25)return 1;
    Detector<1>::gradient(p,100,0,x,y,t);
    if(x!=8||y!=4)return 1;
    if(Detector<1>::weight(3,4)!=33||Detector<2>::weight(3,4)!=2)return 1;
}
CPP
printf 'cch4pt4\nwch4sq4\ncch4ir4\n' > gen.stroke
../ftlc-stroke -O3 probe.cpp -o probe
./probe
printf 'cch4?z4\n' > gen.stroke
if ../ftlc-stroke probe.cpp -o bad > error.log 2>&1; then exit 1; fi
grep 'invalid seven-gene' error.log
# Compare original and plugin workers on identical training inputs.
head -2 "$src/../cpp/finalists.csv" > gen.csv
echo cch4pt4 > gen.stroke
../ftlc-csv -O3 -I. "$src/../cpp/kernel.cpp" -o fixed
../ftlc-stroke -O3 -DEVOLVE_STROKE -I. "$src/../cpp/kernel.cpp" -o generated
./fixed 0 500 < ../images | shasum -a 256 > fixed.sum
./generated 0 500 < ../images | shasum -a 256 > generated.sum
cmp fixed.sum generated.sum
