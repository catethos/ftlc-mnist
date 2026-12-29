#pragma once
#include "cranmer.hpp"

enum View { raw, blur, sharp, root, square, wide, narrow, tall, shortdigit,
            deskew, halfskew, center, dilate, erode, view_count };

inline double sample(const double* a,double x,double y) {
    if(x<0 || y<0 || x>=27 || y>=27) return 0;
    int i=int(y)*28+int(x);
    x-=int(x);
    y-=int(y);
    return (1-y)*((1-x)*a[i]+x*a[i+1])+y*((1-x)*a[i+28]+x*a[i+29]);
}

// Return standardized class scores, higher is better.
inline void evaluate_view(const Cranmer& model,const double* a,int view,float* out) {
    double image[784],f[57],z[10];
    double mx=0,my=0,xy=0,yy=0,mass=0;
    if(view==deskew || view==halfskew || view==center) {
        for(int i=0;i<784;i++) {
            int x=i%28,y=i/28;
            mx+=x*a[i]; my+=y*a[i]; mass+=a[i];
            xy+=x*y*a[i]; yy+=y*y*a[i];
        }
        mx/=mass; my/=mass;
    }
    for(int i=0;i<784;i++) {
        int x=i%28,y=i/28;
        double p=a[i],l=x?a[i-1]:0,r=x<27?a[i+1]:0,u=y?a[i-28]:0,d=y<27?a[i+28]:0;
        switch(view) {
        case blur: p=(4*p+l+r+u+d)/8; break;
        case sharp: p+=(4*p-l-r-u-d)/4; break;
        case root: p=std::sqrt(p); break;
        case square: p*=p; break;
        case wide: case narrow: p=sample(a,14+(x-14)*(view==wide?.88:1.12),y); break;
        case tall: case shortdigit: p=sample(a,x,14+(y-14)*(view==tall?.9:1.1)); break;
        case deskew: case halfskew: {
            double slope=(xy-mass*mx*my)/(yy-mass*my*my);
            p=sample(a,x+(y-my)*slope*(view==deskew?1:.5),y);
            break;
        }
        case center: p=sample(a,x+mx-14,y+my-14); break;
        case dilate: p=std::fmax(p,std::fmax(std::fmax(l,r),std::fmax(u,d))); break;
        case erode: p=std::fmin(p,std::fmin(std::fmin(l,r),std::fmin(u,d))); break;
        }
        image[i]=p;
    }
    model.features(image,f);
    model.scores(f,z);
    double avg=0,var=0;
    for(double v:z) avg+=v/10;
    for(double v:z) var+=(v-avg)*(v-avg)/10;
    for(int j=0;j<10;j++) out[j]=(avg-z[j])/std::sqrt(var+1e-30);
}
