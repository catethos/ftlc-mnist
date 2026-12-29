#include "training.h"
const vector<double> choices[]={
    {.65,.7,.75,.8,.85},{.4,.5,.6,.7},{6,8,10,12},{5,6,7},{6,7,8},
    {.7,.75,.8,.85},{0,.1,.2,.3},{97,127,131,251,256},{1664525,69069,22695477,48271},
    {1,2,3},{15,23,31},{.15,.3,.45,.7},{2.4,2.6,2.9,3.2}};
mt19937 rng(412);
int pick(int n){return uniform_int_distribution<int>(0,n-1)(rng);}
Genome child(const vector<Genome>& parents){
    auto g=parents[pick(parents.size())],b=parents[pick(parents.size())];
    for(int k=0;k<13;k++)if(pick(2))g[k]=b[k];
    for(int k:{pick(7),7+pick(6)})g[k]=choices[k][pick(choices[k].size())];
    return g;
}
int main(){
    auto t=Clock::now();
    require(bool(ifstream("y_train",ios::binary).read((char*)labels.data(),60000)),"missing labels");
    require(*max_element(labels.begin(),labels.end())<K,"bad label");
    vector<Genome> parents{start};
    vector<pair<double,Genome>> archive;
    set<Genome> seen;
    for(int gen=0;gen<5;gen++){
        vector<Genome> batch;
        while(batch.size()<8){
            auto g=seen.empty()?start:child(parents);
            if(emit(g,string(384,' ')).size()<1000&&seen.insert(g).second)batch.push_back(g);
        }
        compile(batch,gen);
        for(int i=0;i<8;i++)archive.emplace_back(evaluate(batch[i],i,false,false,false).rank,batch[i]);
        sort(archive.begin(),archive.end());
        parents.clear();
        for(int j=0;j<5;j++)parents.push_back(archive[j].second);
    }
    vector<Genome> finalists{start};
    for(auto& [rank,g]:archive){
        if(none_of(finalists.begin(),finalists.end(),[&](auto& f){return equal(g.begin(),g.begin()+11,f.begin());}))
            finalists.push_back(g);
        if(finalists.size()==4)break;
    }
    compile(finalists,5);
    double best=1e100;int win=0;bool aug=false;
    for(int i=0;i<int(finalists.size());i++)for(bool extra:{false,true}){
        auto r=evaluate(finalists[i],i,extra,false,true);
        if(r.rank<best){best=r.rank;win=i;aug=extra;ofstream("validation.c")<<r.code;}
    }
    auto model=evaluate(finalists[win],win,aug,true,true);
    ofstream("classifier.c")<<model.code;
    cout<<"elapsed seconds "<<chrono::duration<double>(Clock::now()-t).count()<<endl;
}

