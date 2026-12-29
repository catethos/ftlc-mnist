#include "extract.hpp"
#include <cstdio>
#include <thread>
#include <vector>

static unsigned char x[60000][784];
static float data[60000][4][57];
int main(){
    FILE* in=fopen("x_train","rb");
    if(!in||fread(x,784,60000,in)!=60000) return 2;
    for(int mode=0;mode<5;mode++){
        std::vector<std::thread> pool;
        for(int t=0;t<6;t++) pool.emplace_back([=](){
            Cranmer m;
            m.skew=mode==0?.5:mode==1?.75:mode==2?1:mode==3?.65:.85;
            m.center=mode>=3?1:0;
            for(int n=t;n<60000;n+=6){
                double a[784],f[57];
                for(int i=0;i<784;i++) a[i]=x[n][i];
                for(m.term=0;m.term<4;m.term++){
                    m.features(a,f);
                    for(int h=0;h<57;h++) data[n][m.term][h]=f[h];
                }
            }
        });
        for(auto& worker:pool) worker.join();
        char path[]="joint0.bin";
        path[5]+=mode;
        FILE* out=fopen(path,"wb");
        if(!out||fwrite(data,sizeof(data),1,out)!=1||fclose(out))return 2;
    }
}
