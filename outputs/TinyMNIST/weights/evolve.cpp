#include "worker.h"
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
using Rank=pair<int,double>;
struct TrialResult { Rank rank;string code; };
TrialResult trial(const Data& data,int index,string gene,bool sweep,bool full=false){
    Mat book(N*K),norms(N);
    auto file=popen(("./book "+to_string(index)).c_str(),"r");
    readFloats(file,book);
    require(pclose(file)==0,"codebook worker");
    for(int i=0;i<N;i++)for(int j=0;j<K;j++)norms[i]+=book[i*K+j]*book[i*K+j];
    double best=1e100,reg=0,scale=0;
    Model winner;
    auto test=[&](double a,double b){
        auto m=quantize(data.fitted,book,norms,a,b);
        auto loss=score(data.x,data.y,m.w).loss;
        if(loss<best){best=loss;reg=a;scale=b;winner=std::move(m);}
    };
    if(sweep){
        for(double a:{.15,.3,.45,.7})for(double b:{2.6,2.9,3.2,3.5})test(a,b);
    }else test(.15,3.5);
    string code=render(gene,winner.seeds);
    require(code.size()<1000,"byte budget");
    cout<<(full?"final":sweep?"refit":"search")<<" "<<gene<<" "<<code.size()<<" "<<reg<<" "<<scale<<" "<<best;
    if(full){cout<<endl;return {{},code};}
    auto s=score(data.val,data.vy,winner.w);
    cout<<" "<<s.errors<<" "<<s.loss<<endl;
    return {{s.errors,s.loss},code};
}
mt19937 rng(660);
int pick(int n){return uniform_int_distribution<int>(0,n-1)(rng);}
string breed(const vector<string>& parents){
    auto a=parents[pick(parents.size())],b=parents[pick(parents.size())];
    for(int i=0;i<5;i++)if(pick(2))a[i]=b[i];
    int k=pick(5);
    a[k]='0'+pick(Weights::counts[k]);
    return a;
}
int main(int argc,char** argv){
    auto t=Clock::now();
    require(bool(ifstream("y_train",ios::binary).read((char*)labels.data(),60000)),"labels");
    require(*max_element(labels.begin(),labels.end())<K,"label range");
    Mat features(210000*D),original(N*K);
    FILE* pipe=popen("./features 0 210000 < images","r");
    readFloats(pipe,features);readFloats(pipe,original);
    require(pclose(pipe)==0,"feature worker");
    Data data;
    data.prepare(features,false);
    if(argc==2&&string(argv[1])=="--ablate"){
        vector<string> cases={control,"20000","00100","00001","20100","20001","00101","20101"};
        build(cases);
        for(int i=0;i<8;i++)trial(data,i,cases[i],false);
        return 0;
    }
    vector<string> initial={control,"00100","00200","01300","02400","03500","04600","15010"};
    vector<pair<Rank,string>> archive;
    vector<string> parents;
    set<string> seen;
    for(int gen=0;gen<8;gen++){
        vector<string> batch;
        for(int i=0;batch.size()<8;i++){
            require(i<5000,"no eligible decoder");
            string g=gen?breed(parents):initial.at(i);
            if(render(g,string(384,' ')).size()<1000&&seen.insert(g).second)batch.push_back(g);
        }
        build(batch);
        if(!gen){
            Mat check(N*K);
            auto p=popen("./book 0","r");
            readFloats(p,check);
            require(pclose(p)==0&&check==original,"control vectors");
        }
        for(int i=0;i<8;i++)archive.emplace_back(trial(data,i,batch[i],false).rank,batch[i]);
        sort(archive.begin(),archive.end());
        parents.clear();
        for(int i=0;i<6;i++)parents.push_back(archive[i].second);
    }
    vector<string> finalists{control};
    for(auto& [rank,g]:archive){
        if(g!=control)finalists.push_back(g);
        if(finalists.size()==5)break;
    }
    build(finalists);
    Rank best{10001,0};int win=0;
    for(int i=0;i<5;i++){
        auto r=trial(data,i,finalists[i],true);
        if(!i)ofstream("control.c")<<r.code;
        else if(r.rank<best){
            best=r.rank;win=i;
            ofstream("validation.c")<<r.code;
        }
    }
    cout<<"chosen "<<finalists[win]<<endl;
    data.prepare(features,true);
    auto r=trial(data,win,finalists[win],true,true);
    ofstream("classifier.c")<<r.code;
    cout<<"elapsed seconds "<<chrono::duration<double>(Clock::now()-t).count()<<endl;
}
