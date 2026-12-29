#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <thread>
#include <vector>

static unsigned char images[60000][784];
static float features[60000][128];

int main(int argc,char**argv){
    if(argc!=6)return 2;
    int n=atoi(argv[1]);
    if(n<1||n>60000||fread(images,784,n,stdin)!=n)return 2;
    double ink=atof(argv[2]),edge=atof(argv[3]),curve=atof(argv[4]),strength=atof(argv[5]);
    std::vector<std::thread> pool;
    for(int id=0;id<6;id++)pool.emplace_back([=]{
        for(int h=id;h<n;h+=6){
            auto p=images[h];
            double m=1,X=0,Y=0,Q=0,R=1,density[755],total=1;
            for(int i=783;i>=0;i--){
                int x=i%28,y=i/28,t=p[i];
                m+=t;X+=x*t;Y+=y*t;Q+=x*y*t;R+=y*y*t;
                if(i>28&&i<755){
                    int l=p[i-1],r=p[i+1],u=p[i-28],d=p[i+28];
                    total+=density[i]=ink*t+edge*hypot(r-l,d-u)+curve*fabs(l+r+u+d-4*t);
                }
            }
            double a=.75*(m*Q-X*Y)/(m*R-Y*Y),sum=0,b[128]={};
            for(int i=754;i>=29;i--){
                sum+=density[i];
                double x=p[i+1]-p[i-1],y=p[i+28]-p[i-28]+a*x;
                if(!x&&!y)continue;
                double v=i/28-Y/m,u=i%28-X/m-a*v;
                v+=strength*(10-20*sum/total-v);
                double dir[8],thr=.75*hypot(x,y);
                for(int j=0;j<8;j++){
                    double t=j*.7853981633974483+.1;
                    dir[j]=fmax(0,x*cos(t)+y*sin(t)-thr);
                }
                for(int j=0;j<16;j++){
                    double w=fmax(0,6-fabs(u+6-j%4*4))*fmax(0,7-fabs(v+9-j/4*6));
                    if(w)for(int k=0;k<8;k++)b[8*j+k]+=w*dir[k];
                }
            }
            for(int i=0;i<128;i++)features[h][i]=pow(b[i],.4);
        }
    });
    for(auto& w:pool)w.join();
    return fwrite(features,sizeof(features[0]),n,stdout)!=size_t(n);
}
