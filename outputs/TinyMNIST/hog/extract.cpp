#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <thread>
#include <vector>
static unsigned char images[60000][784];
static float features[60000][128];
int main(int argc,char**argv){
    if(argc!=6||fread(images,784,60000,stdin)!=60000)return 2;
    double skew=atof(argv[1]),step=atof(argv[2]),width=atof(argv[3]),power=atof(argv[4]),orient=atof(argv[5]);
    std::vector<std::thread> workers;
    for(int id=0;id<6;id++) workers.emplace_back([=](){
        for(int n=id;n<60000;n+=6){
            auto p=images[n];
            double m=1e-9,X=0,Y=0,Q=0,R=0;
            for(int i=0;i<784;i++){
                int x=i%28,y=i/28,t=p[i];
                m+=t;X+=x*t;Y+=y*t;Q+=x*y*t;R+=y*y*t;
            }
            double a=skew*(m*Q-X*Y)/(m*R-Y*Y+1e-9);
            double b[128]={};
            for(int i=29;i<755;i++){
                double x=p[i+1]-p[i-1],y=p[i+28]-p[i-28]+a*x;
                if(x==0&&y==0)continue;
                double u=i%28-a*(i/28-14)-14,v=i/28-14;
                double dir[8];
                for(int j=0;j<8;j++){
                    double t=j*.7853981633974483;
                    dir[j]=fmax(0,x*cos(t)+y*sin(t));
                    if(orient==2)dir[j]*=dir[j];
                    if(orient==3)dir[j]=fmax(0,dir[j]-0.7*sqrt(x*x+y*y));
                }
                for(int h=0;h<16;h++){
                    double z=(width-fabs(u-(h%4-1.5)*step));
                    double w=(width-fabs(v-(h/4-1.5)*step));
                    if(z>0&&w>0)for(int j=0;j<8;j++) b[8*h+j]+=dir[j]*z*w;
                }
            }
            for(int k=0;k<128;k++) features[n][k]=pow(b[k],power);
        }
    });
    for(auto& w:workers)w.join();
    return fwrite(features,sizeof(features),1,stdout)!=1;
}
