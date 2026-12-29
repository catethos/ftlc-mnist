#pragma once
#include <cmath>
#include <cstdint>
#include <bit>

struct Cranmer {
    // Four retained horizontal frequencies. Account for the conjugate half.
    double re[4][28], im[4][28], c[18][6][28], s[18][6][28], w[10][57];
    Cranmer() {
        constexpr double tau = 6.283185307179586;
        for(int k=0;k<4;k++) for(int x=0;x<28;x++) {
            double m = (x==0 || x==27 ? 1. : 2.) / (54*28*6);
            re[k][x]=m*std::cos(tau*k*x/54);
            im[k][x]=m*std::sin(tau*k*x/54);
        }
        for(int i=0;i<18;i++) for(int j=0;j<6;j++) for(int y=0;y<28;y++) {
            double phase = tau*((i/6)*y/28. + (i/3%2)*(j%2)/2. + (i%3)*(j/2)/3.);
            c[i][j][y]=std::cos(phase);
            s[i][j][y]=std::sin(phase);
        }
        constexpr char seeds[]="+0GZe1hI-YUmra./_J&UyWxx=xq3f+2_e|#p&fw&0 &SsG-R.b%]Ho@9P";
        static_assert(sizeof(seeds)==58);
        for(int i=0;i<57;i++) {
            uint64_t p=1;
            for(int n=1;n<=20;n++) {
                p*=seeds[i];
                if(n>=11) w[n-11][i]=std::bit_cast<int64_t>(p)*0x1p-63;
            }
        }
    }
    static double diff(const double* p,int x,int stride) {
        if(x==0) return p[stride]-*p;
        if(x==27) return *p-p[-stride];
        return (p[stride]-p[-stride])*0.5;
    }
    void features(const double* a,double* f) const {
        double g[2][784],m=0,X=0,Y=0,Q=0,R=0;
        for(int i=0;i<784;i++) {
            int x=i%28-14,y=i/28-14;
            m+=a[i]; X+=x*a[i]; Y+=y*a[i]; Q+=x*y*a[i]; R+=y*y*a[i];
            g[0][i]=diff(a+i,i/28,28);
            g[1][i]=diff(a+i,i%28,1);
        }
        // gradient(stack(gy,gx)) has three axes, including the stack axis.
        double r[4][6][28]={}, b[4][6][28]={};
        for(int y=0;y<28;y++) for(int x=0;x<28;x++) {
            int i=28*y+x;
            double v[]={g[1][i]-g[0][i],g[1][i]-g[0][i],
                        diff(g[0]+i,y,28),diff(g[1]+i,y,28),
                        diff(g[0]+i,x,1),diff(g[1]+i,x,1)};
            for(int j=0;j<6;j++) {
                double z=a[i]*v[j]+0.25*(v[j]*(v[2]+v[5]))-0.3125*(a[i]*v[j]*(j<2))+0.125*(g[0][i]*g[1][i]);
                for(int k=0;k<4;k++) {
                    r[k][j][y]+=z*re[k][x];
                    b[k][j][y]+=z*im[k][x];
                }
            }
        }
        double slope=(m*Q-X*Y)/(m*R-Y*Y+1e-20);
        for(int y=0;y<28;y++) for(int k=1;k<4;k++) {
            double t=-6.283185307179586*k*(X/(m+1e-20)+0.6*slope*(y-14-Y/(m+1e-20)))/54;
            double u=std::cos(t),v=std::sin(t);
            for(int j=0;j<6;j++) {
                double p=r[k][j][y],q=b[k][j][y];
                r[k][j][y]=p*u-q*v;
                b[k][j][y]=p*v+q*u;
            }
        }
        // Real part of the separable inverse DFT in NumPy's transposed order.
        for(int h=0;h<57;h++) {
            int k=h/18,i=h%18;
            double z=0;
            for(int j=0;j<6;j++) for(int y=0;y<28;y++)
                z+=r[k][j][y]*c[i][j][y]-b[k][j][y]*s[i][j][y];
            f[h]=z;
        }
    }
    void scores(const double* f,double* out) const {
        for(int d=0;d<10;d++) {
            out[d]=0;
            for(int i=0;i<57;i++) out[d]+=w[d][i]*f[i];
        }
    }
};
