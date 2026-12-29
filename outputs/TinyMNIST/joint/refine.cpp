// (1 + lambda) search. A mutation changes either the extractor or a seed triplet.
#include <algorithm>
#include <cstdio>
#include <cmath>
#include <random>
#include <string>
#include <vector>
#include <bit>

static float data[60000][4][57];
static unsigned char label[60000];
struct Model {
    std::string seeds;
    int a=29,b=11;
    float w[57][10];
    void decode(){
        for(int h=0;h<57;h++){
            auto s=seeds.data()+3*h;
            unsigned r=s[0]*65536+s[1]*256+s[2];
            for(float& v:w[h]) v=std::bit_cast<int>(r*=1664525)*0x1p-31f*(s[0]-31);
        }
    }
};
struct Row {float f[57],score[10];};
static Row rows[60000];
void project(Model& p){
    p.decode();
    for(int n=0;n<60000;n++){
        auto& r=rows[n];
        auto& x=data[n];
        float norm=0;
        for(int h=0;h<57;h++){
            r.f[h]=64*x[0][h]+p.a*x[1][h]+p.b*x[2][h];
            norm+=r.f[h]*r.f[h];
        }
        norm=1/std::sqrt(norm+1e-20f);
        for(float& z:r.score)z=0;
        for(int h=0;h<57;h++){
            r.f[h]*=norm;
            for(int d=0;d<10;d++)r.score[d]+=r.f[h]*p.w[h][d];
        }
    }
}
float margin(int n,int h,const float* delta){
    auto& r=rows[n];
    float best=-1e9f,target=0;
    for(int d=0;d<10;d++){
        float z=r.score[d]+r.f[h]*delta[d];
        if(d==label[n])target=z;
        else best=std::max(z,best);
    }
    return target-best;
}
int main(){
    FILE *f=fopen("joint1.bin","rb"),*y=fopen("y_train","rb");
    if(!f||!y||fread(data,sizeof(data),1,f)!=1||fread(label,1,60000,y)!=60000)return 2;
    Model p;
    p.seeds.resize(171);
    if(fread(p.seeds.data(),1,171,stdin)!=171)return 2;
    std::mt19937 rng(57);
    float zero[10]={};
    for(int gen=0;gen<=10;gen++){
        project(p);
        int train=0,val=0;
        std::vector<int> hard;
        float width=gen<5?3:1.5;
        for(int i=0;i<60000;i++){
            float m=margin(i,0,zero);
            if(m>0)(i<50000?train:val)++;
            if(i<50000 && m<12)hard.push_back(i);
        }
        printf("%d %d %d %d %d %s\n",gen,train,val,p.a,p.b,p.seeds.c_str());
        fflush(stdout);
        if(gen==10)break;
        std::shuffle(hard.begin(),hard.end(),rng);
        hard.resize(std::min<size_t>(hard.size(),3500));
        auto loss=[&](int h,const float* delta){
            float total=0;
            for(int n:hard)total+=std::clamp(1-margin(n,h,delta)/width,0.f,5.f);
            return total;
        };
        for(int h=0;h<57;h++){
            float low=loss(h,zero);
            Model best=p;
            for(int t=0;t<160;t++){
                Model q=p;
                for(int i=0;i<=t%3;i++){
                    char c=32+rng()%95;
                    if(c!=34&&c!=92)q.seeds[3*h+rng()%3]=c;
                }
                q.decode();
                float delta[10];
                for(int d=0;d<10;d++)delta[d]=q.w[h][d]-p.w[h][d];
                float err=loss(h,delta);
                if(err<low){best=q;low=err;}
            }
            for(int n:hard)for(int d=0;d<10;d++)
                rows[n].score[d]+=rows[n].f[h]*(best.w[h][d]-p.w[h][d]);
            p=best;
        }
        Model best=p;
        float low=loss(0,zero);
        for(int t=0;t<8;t++){
            Model q=p;
            q.a+=int(rng()%7)-3;
            q.b+=int(rng()%5)-2;
            project(q);
            float err=loss(0,zero);
            if(err<low){best=q;low=err;}
        }
        p=best;
    }
}
