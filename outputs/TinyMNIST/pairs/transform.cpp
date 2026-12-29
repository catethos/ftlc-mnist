#include <cmath>
#include <cstdio>
#include "formula.h"
int main(){
    float b[128],out[128];
    for(int h=0;h<210000;h++){
        if(fread(b,sizeof(b),1,stdin)!=1)return 1;
        float norm=0;
        for(int i=0;i<128;i++){
            out[i]=pairFeature(b,i);
            norm+=out[i]*out[i];
        }
        if(norm>0)for(float& v:out)v/=sqrtf(norm);
        if(fwrite(out,sizeof(out),1,stdout)!=1)return 1;
    }
}
