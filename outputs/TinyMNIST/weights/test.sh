#!/bin/sh
set -eu
mkdir -p checks
cd checks
cat > probe.cpp <<'CPP'
#include <cstdlib>
__import("gen.weights");
int main(){
    float row[10];
    float amp=generate(0,"ABC",row);
    if(amp!=41.f/102)return 1;
    unsigned r=(65*131+66)*131+67;
    for(int k=0;k<10;k++){
        r=r*1664525+1;
        if(row[k]!=int(r)*0x1p-31f)return 2;
    }
    generate(1,"ABC",row);
    r=(65*256+66)*256+67;
    for(int k=0;k<10;k++){
        r=r*1664525+(9-k);
        if(row[k]!=int(r)*0x1p-31f)return 3;
    }
    return 0;
}
CPP
printf '20101\n00200\n' > gen.weights
../ftlc-weights -O3 probe.cpp -o probe
./probe
echo 00800 >gen.weights
if ../ftlc-weights probe.cpp -o bad > diagnostic.log 2>&1; then exit 1; fi
grep 'invalid weight decoder' diagnostic.log
