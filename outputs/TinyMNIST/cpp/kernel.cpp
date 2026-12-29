// FTLC's CSV plugin checks the whole generation at compile time.
#include "candidate.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <thread>
#include <vector>
constexpr Candidate batch[]=__load("gen.csv");
#ifdef EVOLVE_POOL
__import("gen.pool");
#endif
#ifdef EVOLVE_STROKE
template<int I> struct Detector;
__import("gen.stroke");
#endif
static unsigned char images[210000][784];
static float features[210000][128];
static float book[93*93*93][10];

template<int I> int run(int n){
    constexpr Candidate g=batch[I];
    static_assert(g.index>=1 && g.index<=3 && g.offset<32 && g.span>0);
    constexpr float shear=g.shear,linear=g.linear,span=g.span,
                    angle=g.angle;
#ifdef EVOLVE_STROKE
    using Filter=Detector<I>;
#endif
    double c[128],s[128];
    for(int k=0;k<128;k++){
        float t=k*.7854+angle;
        c[k]=cos(t);s[k]=sin(t);
    }
    std::vector<std::thread> pool;
    for(int id=0;id<6;id++)pool.emplace_back([=]{
        for(int h=id;h<n;h+=6){
            auto p=images[h];
            float m=1,X=0,Y=0,Q=0,R=1;
            for(int i=783;i>=0;i--){
                int x=i%28,y=i/28,t=p[i];
                m+=t;X+=x*t;Y+=y*t;Q+=x*y*t;R+=y*y*t;
            }
            float a=shear*(m*Q-X*Y)/(m*R-Y*Y);
            R=0;
            for(int i=754;i>=29;i--){
                R+=p[i];
#ifdef EVOLVE_STROKE
                float x,y;
                double thr;
                Filter::gradient(p,i,a,x,y,thr);
#else
                float x=p[i+1]-p[i-1],y=p[i+28]-p[i-28]+a*x;
                double thr=float(g.threshold)*hypot(x,y);
#endif
                if(!x&&!y)continue;
                float v=i/28-Y/m,u=i%28-a*v-X/m;
                v=linear*v+span/2-span*R/m;
                for(int j=0;j<16;j++){
#ifdef EVOLVE_STROKE
                    double w=Filter::weight(u+6-j%4*4,v+9-j/4*6);
#elif defined(EVOLVE_POOL)
                    double w=pooling<I>(u+6-j%4*4,v+9-j/4*6);
#else
                    double w=fmax(0,g.width-fabs(u+6-j%4*4))*fmax(0,g.height-fabs(v+9-j/4*6));
#endif
                    if(w)for(int k=8*j;k<8*j+8;k++)
#ifdef EVOLVE_STROKE
                        features[h][k]+=w*Filter::response(x,y,c[k],s[k],thr,p[i]);
#else
                        features[h][k]+=w*fmax(0,x*c[k]+y*s[k]-thr);
#endif
                }
            }
#ifndef RAW_POOLED
            float norm=0;
            for(float& b:features[h]){
#ifdef EVOLVE_STROKE
                b=Filter::power(b);
#else
                b=pow(b,.4);
#endif
                norm+=b*b;
            }
            if(norm>0)for(float& b:features[h])b/=sqrtf(norm);
#endif
        }
    });
    for(auto& w:pool)w.join();
    int count=0;
    for(int a=32;a<=126;a++)if(a!=34&&a!=92)
    for(int b=32;b<=126;b++)if(b!=34&&b!=92)
    for(int c=32;c<=126;c++)if(c!=34&&c!=92){
        unsigned r=(a*g.radix+b)*g.radix+c;
        float *row=book[count++],sum=0;
        for(int j=0;j<10;j++){
            r*=g.mult;
            row[j]=int(r)*0x1p-31f;
            sum+=row[j];
        }
        float scale=float((g.index==3?a:g.index==2?b:c)-g.offset)/(126-g.offset);
        for(int j=0;j<10;j++)row[j]=(row[j]-sum*.1f)*scale;
    }
    return fwrite(features,sizeof(features[0]),n,stdout)!=size_t(n) ||
           fwrite(book,sizeof(book),1,stdout)!=1;
}
template<int I> int dispatch(int id,int n){
    if(id==I)return run<I>(n);
    if constexpr(I>0)return dispatch<I-1>(id,n);
    return 2;
}
int main(int argc,char**argv){
    if(argc!=3)return 2;
    int n=atoi(argv[2]);
    if(n<1||n>210000||fread(images,784,n,stdin)!=size_t(n))return 2;
    return dispatch<sizeof(batch)/sizeof(Candidate)-1>(atoi(argv[1]),n);
}

