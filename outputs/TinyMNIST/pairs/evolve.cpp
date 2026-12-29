#include "features.h"
int main(){
    auto t=Clock::now();
    require(bool(ifstream("y_train",ios::binary).read((char*)labels.data(),60000)),"labels");
    Mat book(N*K),norms(N);
    ifstream raw("pooled",ios::binary);
    raw.seekg(210000*D*sizeof(float));
    require(bool(raw.read((char*)book.data(),book.size()*sizeof(float))),"book");
    for(int i=0;i<N;i++)for(int j=0;j<K;j++)norms[i]+=book[i*K+j]*book[i*K+j];
    for(int i=0;i<60000;i++)group[i]=i%folds;
    mt19937 rng(2027);
    shuffle(group.begin(),group.end(),rng);
    ofstream ids("folds.bin",ios::binary);
    for(int g:group)ids.put(g);
    ids.close();
    auto compress=[&](Fold& d){return quantize(d.fitted,book,norms,.15,3.5);};
    int baseline[folds]{};
    using Rank=pair<double,double>;
    vector<pair<Rank,string>> archive;
    vector<string> batch={"base","024","134","312","454"};
    set<string> seen(batch.begin(),batch.end());
    for(int gen=0;gen<3;gen++){
        if(gen){
            batch.clear();
            while(batch.size()<4){
                auto a=archive[rng()%3].second,b=archive[rng()%3].second;
                if(rng()%2)a[1]=b[1];
                int k=rng()%3;
                a[k]=k==0?'0'+rng()%6:k==1?'0'+rng()%7:'2'+rng()%4;
                if(source(a,string(384,' ')).size()<1000&&seen.insert(a).second)batch.push_back(a);
            }
        }
        for(auto gene:batch){
            auto x=transform(gene);
            string codes[folds];
            double sum=0,ss=0,loss=0;
            int errors[folds];
            for(int j=0;j<folds;j++){
                Fold d;d.prepare(x,j);
                auto m=compress(d);
                codes[j]=source(gene,m.seeds);
                require(codes[j].size()<1000,"source budget");
                auto v=score(d.val,d.vy,m.w);
                errors[j]=v.errors;
                if(gene=="base")baseline[j]=v.errors;
                double delta=v.errors-baseline[j];
                sum+=delta;ss+=delta*delta;loss+=v.loss;
            }
            double mean=sum/folds,sd=sqrt(max(0.,ss/folds-mean*mean));
            Rank rank{mean+.5*sd,loss};
            cout<<"trial "<<gen<<" "<<gene<<" "<<formula(gene)<<" "<<codes[0].size();
            for(auto e:errors)cout<<" "<<e;
            cout<<" "<<rank.first<<" "<<loss<<endl;
            if(gene=="base")continue;
            if(archive.empty()||rank<archive.front().first)
                for(int j=0;j<folds;j++)ofstream("fold"+to_string(j)+".c")<<codes[j];
            archive.emplace_back(rank,gene);
            sort(archive.begin(),archive.end());
        }
    }
    auto chosen=archive.front().second;
    cout<<"chosen "<<chosen<<endl;
    for(auto g:{string("base"),chosen}){
        Fold d;d.prepare(transform(g),-1);
        ofstream(g=="base"?"baseline.c":"classifier.c")<<source(g,compress(d).seeds);
    }
    cout<<"seconds "<<chrono::duration<double>(Clock::now()-t).count()<<endl;
}
