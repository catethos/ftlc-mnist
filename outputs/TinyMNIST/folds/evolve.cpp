#include "fold.h"
struct Codebook {
    Mat book=Mat(N*K),norms=Mat(N);
    explicit Codebook(int id){
        auto file=popen(("./book "+to_string(id)).c_str(),"r");
        readFloats(file,book);
        require(pclose(file)==0,"decoder worker");
        for(int i=0;i<N;i++)for(int j=0;j<K;j++)norms[i]+=book[i*K+j]*book[i*K+j];
    }
    Model compress(const Fold& f,string g){
        const double reg[]={.15,.075,.225,.3,.45};
        const double scale[]={3.5,3.2,3.35,3.65,3.8,4};
        return quantize(f.fitted,book,norms,reg[g[5]-'0'],scale[g[6]-'0']);
    }
};
int main(){
    auto t=Clock::now();
    require(bool(ifstream("y_train",ios::binary).read((char*)labels.data(),60000)),"labels");
    Mat features(210000*D),original(N*K);
    auto file=popen("./features 0 210000 < images","r");
    readFloats(file,features);readFloats(file,original);
    require(pclose(file)==0,"features");
    for(int i=0;i<60000;i++)group[i]=i%folds;
    mt19937 rng(2027);
    shuffle(group.begin(),group.end(),rng);
    ofstream ids("folds.bin",ios::binary);
    for(int g:group)ids.put(g);
    ids.close();
    Fold data[folds];
    for(int i=0;i<folds;i++)data[i].prepare(features,i);
    const string base=control+"00";
    vector<string> batch={base,"2010100","0000100","5020000","0310000","0010000","0000013","0000034"};
    set<string> seen(batch.begin(),batch.end());
    using Rank=pair<double,double>;
    vector<pair<Rank,string>> archive;
    Rank best{1e9,0};
    string chosen;
    int baseline[folds]{};
    for(int gen=0;gen<6;gen++){
        if(gen){
            batch.clear();
            while(batch.size()<8){
                auto a=archive[rng()%6].second,b=archive[rng()%6].second;
                for(int i=0;i<7;i++)if(rng()%2)a[i]=b[i];
                int k=rng()%7;
                a[k]='0'+rng()%(k<5?Weights::counts[k]:k==5?5:6);
                if(render(a.substr(0,5),string(384,' ')).size()<1000&&seen.insert(a).second)
                    batch.push_back(a);
            }
        }
        vector<string> decoders;
        for(auto& g:batch)decoders.push_back(g.substr(0,5));
        build(decoders);
        for(int i=0;i<8;i++){
            auto g=batch[i];
            Codebook cb(i);
            if(g==base)require(cb.book==original,"control codebook");
            double sum=0,ss=0,loss=0;
            string code[folds];
            cout<<"trial "<<gen<<" "<<g;
            for(int j=0;j<folds;j++){
                auto& d=data[j];
                auto m=cb.compress(d,g);
                code[j]=render(decoders[i],m.seeds);
                require(code[j].size()<1000,"source budget");
                auto s=score(d.val,d.vy,m.w);
                if(g==base)baseline[j]=s.errors;
                double delta=s.errors-baseline[j];
                sum+=delta;ss+=delta*delta;loss+=s.loss;
                cout<<" "<<s.errors;
            }
            double mean=sum/folds,sd=sqrt(max(0.,ss/folds-mean*mean));
            Rank rank{mean+.5*sd,loss};
            cout<<" "<<mean<<" "<<sd<<" "<<rank.first<<" "<<loss<<endl;
            archive.emplace_back(rank,g);
            if(g!=base&&rank<best){
                chosen=g;best=rank;
                for(int j=0;j<folds;j++)ofstream("fold"+to_string(j)+".c")<<code[j];
            }
        }
        sort(archive.begin(),archive.end());
    }
    cout<<"chosen "<<chosen<<endl;
    Fold full;full.prepare(features,-1);
    build({control,chosen.substr(0,5)});
    for(int i=0;i<2;i++){
        auto g=i?chosen:base;
        auto m=Codebook(i).compress(full,g);
        ofstream(i?"classifier.c":"baseline.c")<<render(g.substr(0,5),m.seeds);
    }
    cout<<"seconds "<<chrono::duration<double>(Clock::now()-t).count()<<endl;
}
