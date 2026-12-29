#include "../cpp/training.h"
#include "genes.h"

const string control="cch4pt4";
mt19937 rng(142);
int pick(int n){return uniform_int_distribution<int>(0,n-1)(rng);}
string breed(const vector<string>& parents){
    auto g=parents[pick(parents.size())],d=parents[pick(parents.size())];
    int cut=1+pick(6);
    g.replace(cut,7-cut,d.substr(cut));
    const string options[]={"cwlrfb","cfbLR","hxyli","012345","psi","tqr","3456"};
    int k=pick(7);
    g[k]=options[k][pick(options[k].size())];
    return g;
}
DetectorCode detector(const Stroke::Rule& r){return {r.x,r.y,r.response,r.power};}
void build(const vector<string>& genes,int gen){
    ofstream f("gen.stroke");
    for(auto& g:genes)f<<g<<'\n';
    f.close();require(bool(f),"writing genes");
    compile(vector<Genome>(genes.size(),start),gen,false,true);
}
Result trial(const string& g,int id,bool extra,bool full,bool sweep){
    auto r=Stroke::decode(g,false);
    cout<<"detector "<<id<<" "<<g<<" "<<r.x<<" "<<r.y<<" "<<r.response<<endl;
    if(g==control)return evaluate(start,id,extra,full,sweep);
    return evaluate(start,id,extra,full,sweep,r.pool,detector(r));
}
int main(){
    auto begin=Clock::now();
    require(bool(ifstream("y_train",ios::binary).read((char*)labels.data(),60000)),"missing labels");
    require(*max_element(labels.begin(),labels.end())<K,"bad labels");
    vector<string> initial={control,"wch4pt4","lch4pt4","rch4pt4","cfh4pt4","cch4st4","cch4it4","ccl0pr4"};
    using Rank=pair<int,double>;
    auto rank=[](Score s){return Rank{s.errors,s.loss};};
    vector<pair<Rank,string>> archive;
    vector<string> parents;
    set<string> seen;
    for(int gen=0;gen<5;gen++){
        vector<string> batch;
        for(int attempts=0;batch.size()<8;attempts++){
            require(attempts<5000,"no feasible offspring");
            auto g=gen?breed(parents):initial.at(attempts);
            auto r=Stroke::decode(g,false);
            require(!r.x.empty(),"invalid detector");
            if(emit(start,string(384,' '),r.pool,detector(r)).size()>=1000||!seen.insert(g).second)continue;
            batch.push_back(g);
        }
        build(batch,gen);
        for(int i=0;i<8;i++){
            auto r=trial(batch[i],i,false,false,false);
            archive.push_back({rank(r.validation),batch[i]});
        }
        sort(archive.begin(),archive.end());
        parents.clear();
        for(int i=0;i<5;i++)parents.push_back(archive[i].second);
    }
    // Require a change in the stroke detector, not only the pooling or power.
    vector<string> finalists{control};
    set<string> types{control.substr(0,5)};
    for(auto& [score,g]:archive){
        if(types.insert(g.substr(0,5)).second)finalists.push_back(g);
        if(finalists.size()==4)break;
    }
    require(finalists.size()==4,"too few distinct detectors");
    build(finalists,5);
    Rank best{10001,0};
    int win=0;bool aug=false;
    for(int i=0;i<4;i++)for(bool extra:{false,true}){
        auto r=trial(finalists[i],i,extra,false,true);
        if(!i&&!extra)ofstream("control.c")<<r.code;
        if(i&&rank(r.validation)<best){
            best=rank(r.validation);win=i;aug=extra;
            ofstream("validation.c")<<r.code;
        }
    }
    cout<<"chosen "<<finalists[win]<<" "<<best.first<<" errors"<<endl;
    auto r=trial(finalists[win],win,aug,true,true);
    ofstream("classifier.c")<<r.code;
    cout<<"elapsed seconds "<<chrono::duration<double>(Clock::now()-begin).count()<<endl;
}
