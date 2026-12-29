#include "../pairs/features.h"

Genome geometry(string g){
    auto a=start;
    const double shear[]={.75,.65,.7,.8,.85};
    const double linear[]={.5,.4,.45,.55,.6};
    const double span[]={10,8,12,6,14};
    a[0]=shear[g[0]-'0'];a[1]=linear[g[1]-'0'];a[2]=span[g[2]-'0'];
    return a;
}
void pool(string g){
    static string previous;
    if(previous==g)return;
    ofstream out("gen.csv");
    out<<"shear,linear,span,width,height,threshold,angle,radix,mult,index,offset,reg,scale\n";
    auto a=geometry(g);
    for(int i=0;i<13;i++)out<<setprecision(12)<<a[i]<<(i==12?'\n':',');
    out.close();require(bool(out),"geometry manifest");
    run("./ftlc-weights --cache=off -O3 -I. -DRAW_POOLED -DEVOLVE_STROKE kernel.cpp -o features");
    run("./features 0 210000 < images > pooled");
    previous=g;
}
int main(){
    auto t=Clock::now();
    require(bool(ifstream("y_train",ios::binary).read((char*)labels.data(),60000)),"labels");
    pool("000");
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
    const string base="000base";
    auto trial=[&](string gene,bool competing){
        auto grid=gene.substr(0,3),pairGene=gene.substr(3);
        pool(grid);
        auto x=transform(pairGene);
        string codes[folds];
        double sum=0,ss=0,loss=0;
        int errors[folds];
        for(int j=0;j<folds;j++){
            Fold d;d.prepare(x,j);
            auto m=compress(d);
            codes[j]=source(pairGene,m.seeds,geometry(grid));
            require(codes[j].size()<1000,"source budget");
            auto v=score(d.val,d.vy,m.w);
            errors[j]=v.errors;
            if(gene==base)baseline[j]=v.errors;
            double delta=v.errors-baseline[j];
            sum+=delta;ss+=delta*delta;loss+=v.loss;
        }
        double mean=sum/folds,sd=sqrt(max(0.,ss/folds-mean*mean));
        Rank rank{mean+.5*sd,loss};
        cout<<(competing?"trial ":"control ")<<gene<<" "<<formula(pairGene)<<" "<<codes[0].size();
        for(auto e:errors)cout<<" "<<e;
        cout<<" "<<rank.first<<" "<<loss<<endl;
        if(!competing)return;
        if(archive.empty()||rank<archive.front().first)
            for(int j=0;j<folds;j++)ofstream("fold"+to_string(j)+".c")<<codes[j];
        archive.emplace_back(rank,gene);
        sort(archive.begin(),archive.end());
    };
    trial(base,false);
    vector<string> batch={"201044","030844","302644","021014"};
    set<string> seen(batch.begin(),batch.end());
    const string options[]={"01234","01234","01234","0678","0123456","345"};
    for(int gen=0;gen<3;gen++){
        if(gen){
            batch.clear();
            while(batch.size()<4){
                auto a=archive[rng()%3].second.substr(0,3)+archive[rng()%3].second.substr(3);
                int k=rng()%6;
                a[k]=options[k][rng()%options[k].size()];
                if(a.substr(0,3)=="000")continue;
                if(source(a.substr(3),string(384,' '),geometry(a)).size()<1000&&seen.insert(a).second)
                    batch.push_back(a);
            }
        }
        cout<<"generation "<<gen<<endl;
        for(auto& g:batch)trial(g,true);
    }
    auto chosen=archive.front().second;
    cout<<"chosen "<<chosen<<endl;
    trial("000"+chosen.substr(3),false);
    trial(chosen.substr(0,3)+"base",false);
    for(auto g:{chosen,base}){
        pool(g.substr(0,3));
        Fold d;d.prepare(transform(g.substr(3)),-1);
        ofstream(g==base?"baseline.c":"classifier.c")<<source(g.substr(3),compress(d).seeds,geometry(g));
    }
    cout<<"seconds "<<chrono::duration<double>(Clock::now()-t).count()<<endl;
}
