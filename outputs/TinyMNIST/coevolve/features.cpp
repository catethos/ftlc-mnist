#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <thread>
#include <vector>

static unsigned char images[110000][784];
static float features[110000][128];

int main(int argc,char**argv){
    if(argc!=8||fread(images,784,110000,stdin)!=110000)return 2;
    float shear=atof(argv[1]),linear=atof(argv[2]),span=atof(argv[3]),
          width=atof(argv[4]),height=atof(argv[5]),threshold=atof(argv[6]),angle=atof(argv[7]);
    double c[128],s[128];
    for(int k=0;k<128;k++){
        float t=k*.7854+angle;
        c[k]=cos(t);s[k]=sin(t);
    }
    std::vector<std::thread> pool;
    for(int id=0;id<6;id++)pool.emplace_back([=]{
        for(int h=id;h<110000;h+=6){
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
                float x=p[i+1]-p[i-1],y=p[i+28]-p[i-28]+a*x;
                if(!x&&!y)continue;
                float v=i/28-Y/m,u=i%28-a*v-X/m;
                v=linear*v+span/2-span*R/m;
                double thr=threshold*hypot(x,y);
                for(int j=0;j<16;j++){
                    double w=fmax(0,width-fabs(u+6-j%4*4))*fmax(0,height-fabs(v+9-j/4*6));
                    if(w)for(int k=8*j;k<8*j+8;k++)
                        features[h][k]+=w*fmax(0,x*c[k]+y*s[k]-thr);
                }
            }
            for(float& b:features[h])b=pow(b,.4);
        }
    });
    for(auto& w:pool)w.join();
    return fwrite(features,sizeof(features),1,stdout)!=1;
}
