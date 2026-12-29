#include "cranmer.hpp"
#include <cstdio>
#include <algorithm>

int main(){
    Cranmer model;
    FILE *x=fopen("x_test","rb"), *y=fopen("y_test","rb");
    FILE *ref=fopen("reference","rb"), *pred=fopen("pred","rb");
    if(!x||!y||!ref||!pred) return 2;
    int correct=0, mismatches=0;
    double error=0;
    for(int n=0;n<10000;n++) {
        double a[784],f[57],expected[57],score[10];
        for(double& v:a) v=fgetc(x);
        model.features(a,f);
        if(fread(expected,8,57,ref)!=57) return 2;
        for(int i=0;i<57;i++) error=std::max(error,std::abs(f[i]-expected[i]));
        model.scores(f,score);
        int d=std::min_element(score,score+10)-score;
        correct+=d==fgetc(y);
        mismatches+=d!=fgetc(pred);
    }
    printf("FTLC correct %d/10000, prediction mismatches %d, max feature error %.12g\n",correct,mismatches,error);
    return correct!=9511 || mismatches || error>1e-8;
}
