#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <thread>
#include <vector>
#ifndef GRID
#define GRID 4
#endif
constexpr int dim=GRID*GRID*8;
using Image=unsigned char[784];
static Image images[60000];
static float features[60000][dim];

int main(int argc,char**argv){
    if(argc!=13)return 2;
    int n=atoi(argv[1]);
    if(n>60000||fread(images,784,n,stdin)!=n)return 2;
    double skew=atof(argv[2]),sx=atof(argv[3]),sy=atof(argv[4]),wx=atof(argv[5]),wy=atof(argv[6]),
        cx=atof(argv[7]),cy=atof(argv[8]),cut=atof(argv[9]),angle=atof(argv[10]),power=atof(argv[11]);
    int step=atoi(argv[12]);
    double c[8],s[8];
    for(int j=0;j<8;j++){
        double t=j*.78539816+angle;
        c[j]=cos(t);s[j]=sin(t);
    }
    std::vector<std::thread> workers;
    for(int id=0;id<6;id++) workers.emplace_back([=](){
        for(int h=id;h<n;h+=6){
            auto p=images[h];
            double m=1,X=0,Y=0,Q=0,R=1;
            for(int i=0;i<784;i++){
                int x=i%28,y=i/28,t=p[i];
                m+=t;X+=x*t;Y+=y*t;Q+=x*y*t;R+=y*y*t;
            }
            double a=skew*(m*Q-X*Y)/(m*R-Y*Y);
            double b[dim]={};
            for(int i=29*step;i<784-29*step;i++){
                double x=p[i+step]-p[i-step],y=p[i+28*step]-p[i-28*step]+a*x;
                if(x==0&&y==0)continue;
                #ifdef CENTER
                double u=i%28-a*(i/28-Y/m)-X/m+cx,v=i/28-Y/m+cy;
#else
                double u=i%28-a*(i/28-14)-cx,v=i/28-cy;
#endif
                double dir[8],thr=cut*sqrt(x*x+y*y);
                for(int j=0;j<8;j++)dir[j]=fmax(0,x*c[j]+y*s[j]-thr);
                for(int l=0;l<GRID;l++){
                    double w=wy-fabs(v-l*sy);
                    if(w<=0)continue;
                    for(int k=0;k<GRID;k++){
                        double z=wx-fabs(u-k*sx);
                        if(z>0)for(int j=0;j<8;j++)b[l*8*GRID+k*8+j]+=dir[j]*z*w;
                    }
                }
            }
            for(int k=0;k<dim;k++)features[h][k]=power==.5?sqrt(b[k]):pow(b[k],power);
        }
    });
    for(auto& w:workers)w.join();
    return fwrite(features,sizeof(features[0]),n,stdout)!=size_t(n);
}
