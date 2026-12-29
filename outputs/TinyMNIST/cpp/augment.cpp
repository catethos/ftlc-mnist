#include <cstdlib>
#include <cmath>
#include <cstdio>
#include <random>
#include <algorithm>

// Resample the training partition only. No augmentation at prediction time.
int main(int argc,char** argv){
    std::mt19937 rng(789);
    if(argc>1)rng.seed(std::atoi(argv[1]));
    std::uniform_real_distribution<double> u(-1.,1.);
    unsigned char src[784],dst[784];
    for(int n=0;n<50000;n++){
        if(fread(src,1,784,stdin)!=784)return 2;
        double X=.45*u(rng),Y=.45*u(rng),sx=.08*u(rng),sy=.06*u(rng);
        double rot=.14*u(rng),slant=.12*u(rng),A=.55*u(rng),B=.55*u(rng);
        double p=3.14*u(rng),q=3.14*u(rng);
        for(int i=0;i<784;i++){
            int x=i%28-14,y=i/28-14;
            double a=14+X+x*(1+sx)+y*(rot+slant)+A*sin(.38*y+p);
            double b=14+Y+y*(1+sy)-x*rot+B*sin(.38*x+q);
            dst[i]=0;
            if(a>=0&&a<27&&b>=0&&b<27){
                int j=int(b)*28+int(a);
                a-=int(a);b-=int(b);
                dst[i]=std::round((1-b)*((1-a)*src[j]+a*src[j+1])+b*((1-a)*src[j+28]+a*src[j+29]));
            }
        }
        if(fwrite(dst,1,784,stdout)!=784)return 2;
    }
}
