#include "views.hpp"
#include <cstdio>

int main(){
    Cranmer model;
    FILE *x=fopen("x_train","rb"), *cache=fopen("views.bin","wb");
    if(!x||!cache) return 2;
    for(int n=0;n<20000;n++) {
        double a[784];
        for(double& v:a) v=fgetc(x);
        if(feof(x)) return 2;
        for(int j=0;j<view_count;j++) {
            float z[10];
            evaluate_view(model,a,j,z);
            if(fwrite(z,sizeof(float),10,cache)!=10) return 2;
        }
    }
    return fclose(cache);
}
