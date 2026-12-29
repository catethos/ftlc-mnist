#include "winner.hpp"
#include <cstdio>

int main() {
    Cranmer model;
    FILE *x=fopen("x_test","rb"), *y=fopen("y_test","rb");
    if(!x||!y) return 2;
    int base=0,single=0,mean=0,gp=0,fixed=0,broken=0;
    for(int n=0;n<10000;n++) {
        double a[784],f[57],original[10];
        for(double& v:a) v=fgetc(x);
        int truth=fgetc(y);
        if(feof(x) || truth<0) return 2;
        model.features(a,f);
        model.scores(f,original);
        bool before=std::min_element(original,original+10)-original==truth;
        float z[view_count][10]={},sum[10]={},score[10];
        for(int view:used) {
            evaluate_view(model,a,view,z[view]);
            for(int d=0;d<10;d++) sum[d]+=z[view][d];
        }
        float half[10];
        evaluate_view(model,a,halfskew,half);
        for(int d=0;d<10;d++) score[d]=evolved(z,d);
        bool after=std::max_element(score,score+10)-score==truth;
        base+=before;
        single+=std::max_element(half,half+10)-half==truth;
        mean+=std::max_element(sum,sum+10)-sum==truth;
        gp+=after;
        fixed+=!before && after;
        broken+=before && !after;
    }
    printf("N=10000 baseline=%d halfskew=%d equal_mix=%d evolved=%d fixed=%d broken=%d\n",
           base,single,mean,gp,fixed,broken);
    return base!=9511 || gp-base!=fixed-broken;
}
