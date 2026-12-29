#include <cstdio>
#include <algorithm>
#include <bit>
#include <cstdint>
#include <cmath>
#include <random>
#include <thread>
#include <string>

constexpr int train=50000, N=60000;
static unsigned char y[N];
static float weights[127][10];
struct Features {float a[4][57];};
struct State {
    std::string seed="+0GZe1hI-YUmra./_J&UyWxx=xq3f+2_e|#p&fw&0 &SsG-R.b%]Ho@9P";
    int coeff[4]={64,42,10,-1};
};
struct Row {float f[57],score[10];};
void evolve(int mode){
    char path[]="joint0.bin"; path[5]+=mode;
    FILE* in=fopen(path,"rb");
    std::vector<Features> data(N);
    if(!in||fread(data.data(),sizeof(Features),N,in)!=N) std::abort();
    std::vector<Row> rows(N);
    std::mt19937 rng(937+mode);
    State p;
    auto update=[&](const State& q,int n){
        const auto& a=data[n].a;
        Row& r=rows[n];
        float scale=0;
        for(int h=0;h<57;h++){
            float f=0;
            for(int j=0;j<4;j++) f+=q.coeff[j]*a[j][h];
            r.f[h]=f;
            scale+=f*f;
        }
        scale=1/std::sqrt(scale+1e-20f);
        for(float& v:r.score)v=0;
        for(int h=0;h<57;h++){
            float f=r.f[h]*=scale;
            for(int d=0;d<10;d++)r.score[d]+=f*weights[(int)q.seed[h]][d];
        }
    };
    auto margin=[&](int n,const float* delta,int h){
        const Row& r=rows[n];
        float best=1e9f,target=0;
        for(int d=0;d<10;d++){
            float s=r.score[d]+delta[d]*r.f[h];
            if(d==y[n]) target=s;
            else best=std::min(best,s);
        }
        return best-target;
    };
    float zero[10]={};
    std::vector<int> ids(train);
    for(int i=0;i<train;i++) ids[i]=i;
    for(int epoch=0;epoch<=20;epoch++){
        int correct=0,val=0;
        for(int n=0;n<N;n++){
            update(p,n);
            if(margin(n,zero,0)>0) (n<train?correct:val)++;
        }
        printf("%d %d %d %d %d %d %d %s\n",mode,epoch,correct,val,p.coeff[1],p.coeff[2],p.coeff[3],p.seed.c_str());
        fflush(stdout);
        if(epoch==20)break;
        float width=epoch<6?.16f:epoch<13?.09f:.045f;
        auto loss=[&](float m){float l=std::clamp(1-m/width,0.f,4.f);return l;};
        std::shuffle(ids.begin(),ids.end(),rng);
        int order[57];
        for(int h=0;h<57;h++)order[h]=h;
        std::shuffle(order,order+57,rng);
        int count=epoch<12?5500:14000;
        for(int h:order){
            int old=p.seed[h],best=old;
            float low=0;
            for(int i=0;i<count;i++)low+=loss(margin(ids[i],zero,h));
            for(int c=32;c<=126;c++){
                if(c==old||c==34||c==92)continue;
                float delta[10],err=0;
                for(int d=0;d<10;d++)delta[d]=weights[c][d]-weights[old][d];
                for(int i=0;i<count && err<low;i++)err+=loss(margin(ids[i],delta,h));
                if(err<low){low=err;best=c;}
            }
            p.seed[h]=best;
            if(best!=old)for(int i=0;i<count;i++){
                Row& r=rows[ids[i]];
                for(int d=0;d<10;d++) r.score[d]+=(weights[best][d]-weights[old][d])*r.f[h];
            }
        }
        for(int t=0;t<22;t++){
            State q=p;
            int j=1+rng()%3;
            q.coeff[j]+=(rng()%2?1:-1)*(1<<(rng()%(j==1?5:3)));
            float before=0,after=0;
            for(int i=0;i<3000;i++){
                int n=ids[i];
                update(p,n); before+=loss(margin(n,zero,0));
                update(q,n); after+=loss(margin(n,zero,0));
            }
            if(after<before)p=q;
        }
    }
}
int main(){
    FILE* file=fopen("y_train","rb");
    if(!file||fread(y,1,N,file)!=N)return 2;
    for(int c=32;c<=126;c++){
        uint64_t r=1;
        for(int k=1;k<=20;k++){
            r*=c;
            if(k>=11)weights[c][k-11]=std::bit_cast<int64_t>(r)*0x1p-63;
        }
    }
    std::thread a(evolve,0),b(evolve,1),c(evolve,2),d(evolve,3);
    evolve(4);
    a.join();b.join();c.join();d.join();
}
