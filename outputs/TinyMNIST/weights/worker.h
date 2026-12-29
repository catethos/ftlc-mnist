#include "../cpp/training.h"
#include "../stroke/genes.h"
#include "decoder.h"

const string control="00000";
string render(const string& gene,const string& seeds){
    auto d=Weights::decode(gene);
    auto r=Stroke::decode("cch1pt4",false);
    auto g=start;
    g[7]=stoi(d.radix);
    return emit(g,seeds,r.pool,{r.x,r.y,r.response,r.power},d.step,d.amplitude);
}
void build(const vector<string>& batch){
    ofstream file("gen.weights");
    for(auto& g:batch)file<<g<<'\n';
    file.close();require(bool(file),"decoder manifest");
    auto t=Clock::now();
    run("./ftlc-weights --cache=off -O3 book.cpp -o book");
    cout<<"build "<<batch.size()<<" ms "<<chrono::duration<double,milli>(Clock::now()-t).count()<<endl;
}
void readFloats(FILE* f,Mat& m){
    require(f&&fread(m.data(),sizeof(float),m.size(),f)==m.size(),"incomplete kernel output");
}
