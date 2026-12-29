#include "../cpp/training.h"
#include "expression.h"

const string control="*p-6aup-7av";
mt19937 rng(782);
int pick(int n){return uniform_int_distribution<int>(0,n-1)(rng);}
string formula(const string& tree){
    // The control inlines both coordinates directly, saving six bytes.
    if(tree==control)return {};
    auto s=Pool::Parser{tree}.formula();
    require(!s.empty(),"invalid tree");
    return s;
}
vector<int> sites(const string& tree){
    vector<int> r;
    for(int i=3;i<int(tree.size());i++)
        if(string("ahM+*").find(tree[i])!=string::npos)r.push_back(i);
    return r;
}
string mutate(const vector<string>& parents){
    string p=parents[pick(parents.size())],d=parents[pick(parents.size())];
    int i=2;
    string part;
    if(pick(5)==0)part=string(1,"56789ABC"[pick(8)]);
    else{
        auto a=sites(p),b=sites(d);
        i=a[pick(a.size())];
        int j=b[pick(b.size())];
        if(pick(2))part=d.substr(j,Pool::endOf(d,j)-j);
        else{
            static const vector<string> atoms={"au","av","*uu","*vv","huv","h*Duv","hu*Dv",
                "Mauav","+auav","+*uu*vv","*Dau","*Dav","*D*uu","*D*vv","*E*uu","*E*vv"};
            part=atoms[pick(atoms.size())];
        }
    }
    return p.insert(i,"@")+":"+part;
}
void build(const vector<string>& recipes,int gen){
    ofstream f("gen.pool");
    for(auto& line:recipes)f<<line<<'\n';
    f.close();require(bool(f),"writing plugin input");
    compile(vector<Genome>(recipes.size(),start),gen,true);
}
int main(){
    auto begin=Clock::now();
    require(bool(ifstream("y_train",ios::binary).read((char*)labels.data(),60000)),"missing labels");
    require(*max_element(labels.begin(),labels.end())<K,"bad label");
    vector<string> initial={control,"p-6huv","p-7huv","p-8+auav","p-BM*uu*vv","p-B+*uu*vv","p-6hu*Dv","p-7h*Duv"};
    vector<pair<double,string>> archive;
    vector<string> parents;
    set<string> seen;
    for(int gen=0;gen<5;gen++){
        vector<string> recipes;
        for(int trials=0;recipes.size()<8;trials++){
            require(trials<10000,"no new feasible trees");
            string line=gen?mutate(parents):initial.at(trials);
            auto tree=Pool::resolve(line);
            if(tree.find('u')==string::npos||tree.find('v')==string::npos)continue;
            if(emit(start,string(384,' '),formula(tree)).size()>=1000||!seen.insert(tree).second)continue;
            recipes.push_back(line);
        }
        build(recipes,gen);
        for(int i=0;i<8;i++){
            string tree=Pool::resolve(recipes[i]);
            cout<<"tree "<<gen<<" "<<i<<" "<<recipes[i]<<" "<<tree<<" "<<Pool::Parser{tree}.formula()<<endl;
            auto result=evaluate(start,i,false,false,false,formula(tree));
            if(tree!=control)archive.emplace_back(result.rank,tree);
        }
        sort(archive.begin(),archive.end());
        parents.clear();
        for(int i=0;i<5;i++)parents.push_back(archive[i].second);
    }
    // Select one challenger without consulting public test labels.
    vector<string> finalists={control,parents[0],parents[1],parents[2]};
    build(finalists,5);
    double best=1e100;
    int win=0;bool aug=false;
    for(int i=0;i<4;i++)for(bool extra:{false,true}){
        auto r=evaluate(start,i,extra,false,true,formula(finalists[i]));
        if(!i&&!extra)ofstream("control.c")<<r.code;
        if(i&&r.rank<best){
            best=r.rank;win=i;aug=extra;
            ofstream("validation.c")<<r.code;
        }
    }
    cout<<"chosen "<<finalists[win]<<" "<<formula(finalists[win])<<endl;
    auto r=evaluate(start,win,aug,true,true,formula(finalists[win]));
    ofstream("classifier.c")<<r.code;
    cout<<"elapsed seconds "<<chrono::duration<double>(Clock::now()-begin).count()<<endl;
}
