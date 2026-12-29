#include "../cpp/training.h"
#include "../stroke/genes.h"
#include <map>

using Rank=pair<int,double>;
map<string,Mat> tables;
void readFloats(FILE* f,Mat& m){
    require(f&&fread(m.data(),sizeof(float),m.size(),f)==m.size(),"worker output");
}
void build(const vector<string>& batch){
    const double easy[]={0,-.2,-.5,-.75,.25,.5,1};
    const double middle[]={0,-.1,-.25,.1,.25,.5,1};
    const double hard[]={0,.1,.25,.5,.75,.9,-.25};
    ofstream out("loss.csv");
    out<<"easy,middle,hard,power\n";
    for(auto g:batch)out<<easy[g[0]-'0']<<","<<middle[g[1]-'0']<<","<<hard[g[2]-'0']<<","<<(1<<(2*(g[3]-'0')))<<'\n';
    out.close();require(bool(out),"writing losses");
    auto t=Clock::now();
    run("./ftlc-csv --cache=off -O3 loss.cpp -o loss");
    cout<<"build ms "<<chrono::duration<double,milli>(Clock::now()-t).count()<<endl;
    FILE* f=popen("./loss","r");
    for(auto g:batch){
        auto& table=tables[g];table.resize(65537);
        readFloats(f,table);
        for(float v:table)require(v>0&&isfinite(v),"invalid gradient");
    }
    require(pclose(f)==0,"loss worker");
}
int main(int argc,char** argv){
    auto t=Clock::now();
    require(bool(ifstream("y_train",ios::binary).read((char*)labels.data(),60000)),"labels");
    Mat all(210000*D),book(N*K);
    auto pipe=popen("./features 0 210000 < images","r");
    readFloats(pipe,all);readFloats(pipe,book);
    require(pclose(pipe)==0,"feature worker");
    auto r=Stroke::decode("cch1pt4",false);
    auto g=start;g[11]=.15;g[12]=3.5;
    auto trial=[&](string gene,bool sweep,bool full){
        cout<<"objective "<<gene<<" ";
        return evaluateFeatures(all,book,tables.at(gene),g,0,true,full,sweep,r.pool,{r.x,r.y,r.response,r.power});
    };
    if(argc==2&&string(argv[1])=="--ablate"){
        vector<string> cases={"0000","1000","0053","1053"};
        build(cases);
        for(auto gene:cases)trial(gene,false,false);
        return 0;
    }
    mt19937 rng(184);
    vector<pair<Rank,string>> archive;
    vector<string> batch={"0000","2000","0400","0032","0121","1053"};
    set<string> seen(batch.begin(),batch.end());
    for(int gen=0;gen<5;gen++){
        if(gen){
            batch.clear();
            while(batch.size()<6){
                auto a=archive[rng()%5].second,b=archive[rng()%5].second;
                for(int k=0;k<4;k++)if(rng()%2)a[k]=b[k];
                int k=rng()%4;
                a[k]='0'+rng()%(k==3?4:7);
                if(a[2]=='0')a[3]='0';
                if(seen.insert(a).second)batch.push_back(a);
            }
        }
        build(batch);
        for(auto gene:batch){
            auto result=trial(gene,false,false);
            if(gene=="0000")ofstream("control.c")<<result.code;
            archive.push_back({{result.validation.errors,result.validation.loss},gene});
        }
        sort(archive.begin(),archive.end());
    }
    Rank best{10001,0};string chosen;
    int count=0;
    for(auto& [rank,gene]:archive){
        if(gene=="0000")continue;
        auto result=trial(gene,true,false);
        Rank score{result.validation.errors,result.validation.loss};
        if(score<best){
            chosen=gene;best=score;
            ofstream("validation.c")<<result.code;
        }
        if(++count==4)break;
    }
    cout<<"chosen "<<chosen<<endl;
    ofstream("classifier.c")<<trial(chosen,true,true).code;
    ofstream("baseline.c")<<trial("0000",true,true).code;
    cout<<"elapsed seconds "<<chrono::duration<double>(Clock::now()-t).count()<<endl;
}
