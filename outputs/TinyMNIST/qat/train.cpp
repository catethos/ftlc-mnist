#include "../cpp/training.h"
#include "../stroke/genes.h"
void readFloats(FILE* f,Mat& m){
    require(f&&fread(m.data(),sizeof(float),m.size(),f)==m.size(),"incomplete kernel output");
}
struct Data {
    Mat x,val;
    Labels y,vy;
    Fit fitted;
    void prepare(const Mat& features,bool full){
        int n=full?60000:50000;
        x.clear();y.clear();
        x.reserve((2*n+150000)*D);
        auto add=[&](int offset,int count){
            x.insert(x.end(),features.begin()+offset*D,features.begin()+(offset+count)*D);
            y.insert(y.end(),labels.begin(),labels.begin()+count);
        };
        add(0,n);add(60000,50000);add(0,n);add(110000,50000);add(160000,50000);
        val.assign(features.begin()+50000*D,features.begin()+60000*D);
        vy.assign(labels.begin()+50000,labels.end());
        fitted=fit(x,y,true,full);
    }
};

// Frozen rows and columns of the conditional inverse covariance are zero.
// Their actual decoded weights still participate in every forward pass.
struct Schedule {int block,steps;float rate;double scale;};
Model train(const Data& d,const Mat& book,const Mat& norms,Schedule s){
    auto update=[&](Mat& w,const Gram& b,int remaining,double temperature){
        if(remaining%s.block)return;
        Mat pre(b.begin(),b.end());
        int n=d.y.size(),count=n*K;
        for(int it=0;it<s.steps;it++){
            auto p=product(d.x,w,n);
            for(int i=0;i<n;i++){
                float* r=&p[i*K],m=*max_element(r,r+K);
                for(int j=0;j<K;j++)r[j]=(r[j]-m)*temperature;
            }
            vvexpf(p.data(),p.data(),&count);
            for(int i=0;i<n;i++){
                float* r=&p[i*K],sum=accumulate(r,r+K,0.f);
                for(int j=0;j<K;j++)r[j]/=sum;
                r[d.y[i]]-=1;
            }
            auto grad=product(pre,transposeProduct(d.x,p,n,K),D);
            for(int k=0;k<D*K;k++)w[k]-=s.rate/temperature*grad[k];
        }
    };
    auto m=quantize(d.fitted,book,norms,.15,s.scale,update);
    // Check the trainer actually scored the exported seed vectors.
    string alphabet;
    for(int i=32;i<=126;i++)if(i!=34&&i!=92)alphabet+=char(i);
    for(int h=0;h<D;h++){
        int id=0;
        for(int j=0;j<3;j++)id=id*93+alphabet.find(m.seeds[(D-1-h)*3+j]);
        require(equal(&m.w[h*K],&m.w[h*K]+K,&book[id*K]),"frozen row changed");
    }
    return m;
}
string render(const Model& m){
    auto r=Stroke::decode("cch1pt4",false);
    auto code=emit(start,m.seeds,r.pool,{r.x,r.y,r.response,r.power});
    require(code.size()==992,"source size");
    return code;
}
int main(){
    auto t=Clock::now();
    require(bool(ifstream("y_train",ios::binary).read((char*)labels.data(),60000)),"labels");
    Mat features(210000*D),book(N*K),norms(N);
    auto f=popen("./features 0 210000 < images","r");
    readFloats(f,features);readFloats(f,book);
    require(pclose(f)==0,"FTLC worker");
    for(int i=0;i<N;i++)for(int j=0;j<K;j++)norms[i]+=book[i*K+j]*book[i*K+j];
    Data d;
    d.prepare(features,false);
    auto report=[&](Schedule s,const Model& m,bool full){
        auto a=score(d.x,d.y,m.w);
        cout<<(full?"final ":"validation ")<<s.block<<" "<<s.steps<<" "<<s.rate<<" "<<s.scale<<" "<<a.errors<<" "<<a.loss;
        Score v{};
        if(!full){
            v=score(d.val,d.vy,m.w);
            cout<<" "<<v.errors<<" "<<v.loss;
        }
        cout<<endl;
        return pair{v.errors,v.loss};
    };
    Schedule base{128,0,0,3.5},best{};
    auto control=train(d,book,norms,base);
    ofstream("control.c")<<render(control);
    report(base,control,false);
    pair<int,double> rank{10001,0};
    for(double scale:{3.5,3.2,3.8})for(int block:{32,16,8})
    for(auto [steps,rate]:{pair{1,.25f},pair{2,.5f},pair{4,1.f}}){
        Schedule s{block,steps,rate,scale};
        auto m=train(d,book,norms,s);
        auto v=report(s,m,false);
        if(v<rank){
            best=s;rank=v;
            ofstream("validation.c")<<render(m);
        }
    }
    d.prepare(features,true);
    for(auto s:{base,best}){
        auto m=train(d,book,norms,s);
        report(s,m,true);
        ofstream(s.steps?"classifier.c":"baseline.c")<<render(m);
    }
    cout<<"seconds "<<chrono::duration<double>(Clock::now()-t).count()<<endl;
}
