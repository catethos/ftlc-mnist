#include <cmath>
#include <cstdlib>
#include <cstdio>
#include <thread>
#include <vector>
static unsigned char images[60000][784];
static float features[60000][128];
int main(int argc,char**argv){
    if(argc!=4||fread(images,784,60000,stdin)!=60000)return 2;
    int mode=atoi(argv[1]);
    double strength=atof(argv[2]),radius=atof(argv[3]);
    std::vector<std::thread> pool;
    for(int id=0;id<6;id++)pool.emplace_back([=]{
        for(int h=id;h<60000;h+=6){
            auto p=images[h];
            double m=1,X=0,Y=0,Q=0,R=1,col[28]={},row[28]={};
            for(int i=0;i<784;i++){
                int x=i%28,y=i/28,t=p[i];
                m+=t;X+=x*t;Y+=y*t;Q+=x*y*t;R+=y*y*t;
                col[x]+=t;row[y]+=t;
            }
            double a=.75*(m*Q-X*Y)/(m*R-Y*Y);
            for(int j=1;j<28;j++){col[j]+=col[j-1];row[j]+=row[j-1];}
            double dx[16]={},dy[16]={},mass[16]={};
            if(mode==1)for(int i=0;i<784;i++)if(p[i]){
                double v=i/28-Y/m+9,u=i%28-X/m-a*(v-9)+6;
                for(int j=0;j<16;j++){
                    double x=u-j%4*4,y=v-j/4*6;
                    double w=p[i]*fmax(0,radius-fabs(x))*fmax(0,radius-fabs(y));
                    dx[j]+=w*x;dy[j]+=w*y;mass[j]+=w;
                }
            }
            for(int j=0;j<16;j++){
                dx[j]*=strength/(mass[j]+1000);
                dy[j]*=strength/(mass[j]+1000);
            }
            double b[128]={},sum=0;
            for(int k=29;k<755;k++){
                int i=mode==6?783-k:k;
                sum+=p[i];
                double x=p[i+1]-p[i-1],y=p[i+28]-p[i-28]+a*x;
                if(!x&&!y)continue;
                double v=i/28-Y/m,u=i%28-X/m-a*v;
                if(mode==2||mode==3) v+=strength*((row[i/28]+(i/28?row[i/28-1]:0)-m)*10/m-v);
                if(mode==2||mode==4) u+=strength*((col[i%28]+(i%28?col[i%28-1]:0)-m)*7/m-u);
                if(mode==6)v=v*.5+5-10*sum/m;
                if(mode==5)v=(1-strength)*v+strength*(20*sum/m-10);
                double dir[8];
                for(int j=0;j<8;j++){
                    double t=j*.78539816+.1;
                    dir[j]=fmax(0,x*cos(t)+y*sin(t)-.75*hypot(x,y));
                }
                for(int j=0;j<16;j++){
                    double w=fmax(0,6-fabs(u+6-j%4*4-dx[j]))*fmax(0,7-fabs(v+9-j/4*6-dy[j]));
                    if(w)for(int k=0;k<8;k++)b[8*j+k]+=w*dir[k];
                }
            }
            for(int i=0;i<128;i++)features[h][i]=pow(b[i],.4);
        }
    });
    for(auto& w:pool)w.join();
    return fwrite(features,sizeof(features),1,stdout)!=1;
}
