#include "basis.hpp"
#include <cstdio>
#include <cstdlib>
#include <thread>
#include <vector>

int main(int argc,char** argv) {
    if(argc!=4) return 2;
    int count=std::atoi(argv[1]);
    static unsigned char pixels[30000][784];
    FILE *x=fopen("x_train","rb"), *out=fopen(argv[2],"wb");
    if(!x||!out||fseek(x,std::atoi(argv[3])*784,SEEK_SET)||fread(pixels,784,30000,x)!=30000) return 2;
    std::vector<std::thread> workers;
    std::vector<float> cache(count*30000*10);
    for(int t=0;t<6;t++) workers.emplace_back([&,t](){
        Cranmer net;
        for(int h=t;h<count;h+=6) {
            net.term=h;
            for(int n=0;n<30000;n++) {
                double a[784],f[57],z[10];
                for(int i=0;i<784;i++) a[i]=pixels[n][i];
                net.features(a,f);
                net.scores(f,z);
                for(int d=0;d<10;d++) cache[(h*30000+n)*10+d]=z[d];
            }
        }
    });
    for(auto& worker:workers) worker.join();
    return fwrite(cache.data(),sizeof(float),cache.size(),out)!=cache.size();
}
