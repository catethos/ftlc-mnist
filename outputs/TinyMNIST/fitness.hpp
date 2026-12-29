#pragma once
#include "views.hpp"
#include <cstdio>
#include <algorithm>

using Row = float[view_count][10];
using Program = float (*)(const Row&, int);
static Row data[20000];
static unsigned char label[20000];

int run(const Program* programs,int count,int start) {
    FILE *cache=fopen("views.bin","rb"),*y=fopen("y_train","rb");
    if(!cache || !y || fread(data,sizeof(Row),20000,cache)!=20000 ||
       fread(label,1,20000,y)!=20000) return 2;
    for(int i=0;i<count;i++) {
        int correct=0;
        double loss=0;
        for(int n=start;n<start+10000;n++) {
            float best=-1e30f,other=-1e30f,target=0;
            int winner=-1;
            for(int d=0;d<10;d++) {
                float v=programs[i](data[n],d);
                if(v>best) { best=v; winner=d; }
                if(d==label[n]) target=v;
                else other=std::max(other,v);
            }
            correct+=winner==label[n];
            loss+=std::max(0.f,0.2f-target+other);
        }
        printf("%d %.8f\n",correct,loss);
    }
    return 0;
}
