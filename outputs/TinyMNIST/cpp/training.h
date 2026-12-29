#include <iomanip>
#include "fit.h"
#include <chrono>
#include <fstream>
#include <random>
#include <set>
#include <sstream>
#include <iostream>
using Clock=chrono::steady_clock;
using Genome=array<double,13>;
const Genome start={.75,.5,10,6,7,.75,.1,256,1664525,3,31,.3,2.6};
string num(double v){
    ostringstream s;s<<fixed<<setprecision(2)<<v;
    string a=s.str();
    while(a.back()=='0')a.pop_back();
    if(a.back()=='.')a.pop_back();
    return a.starts_with("0.")?a.substr(1):a;
}
struct DetectorCode {string x,y,response,power;};
string emit(const Genome& g,const string& seeds,const string& pooling={},const DetectorCode& detector={},
            string step={},string amplitude={}){
    if(step.empty())step="r*="+num(g[8]);
    if(amplitude.empty())amplitude="(s[-"+num(g[9])+"]-"+num(g[10])+")";
    string u="i%28-a*(i/28-Y/m)-X/m+6-k/8%4*4";
    string v=num(g[1])+"*(i/28-Y/m)+"+num(9+g[2]/2)+"-"+num(g[2])+"*R/m-k/32*6";
    string locals=pooling.empty()?"":",u="+u+",v="+v;
    string weight=pooling.empty()?"fmax(0,"+num(g[3])+"-fabs("+u+"))*fmax(0,"+
        num(g[4])+"-fabs("+v+"))":pooling;
    bool custom=!detector.x.empty();
    string temps=custom?",x,y,t"+string(pooling.empty()?"":",u,v"):"";
    string gradients=custom?"x="+detector.x+";y="+detector.y:"float x=p[i+1]-p[i-1],y=p[i+28]-p[i-28]";
    string response=custom?detector.response:"fmax(0,x*cos(t)+y*sin(t)-"+num(g[5])+"*hypot(x,y))";
    return "#include<math.h>\n#define F(i,n) for(int i=n;i--;)\n"
      "int f(unsigned char*p){char*s=\""+seeds+"\";float S[10]={},m=1,X=0,Y=0,Q=0,R=1,a"+temps+",b[128]={};int d=0;"
      "F(i,784){int x=i%28,y=i/28,t=p[i];m+=t;X+=x*t;Y+=y*t;Q+=x*y*t;R+=y*y*t;}"
      "a="+num(g[0])+"*(m*Q-X*Y)/(m*R-Y*Y);R=0;F(i,755)if(i>28){R+=p[i];"
      +gradients+"+a*x;F(k,128){"+(custom?"":"float ")+"t=k*.7854+"+num(g[6])+locals+";"
      "b[k]+="+response+"*"+weight+";}}"
      "F(i,128){unsigned r=0;F(j,3)r=r*"+num(g[7])+"+*s++;F(j,10)S[j]+=(int)("+step+
      ")*pow(b[i],"+(custom?detector.power:".4")+")*"+amplitude+";}F(j,10)if(S[j]>S[d])d=j;return 9-d;}\n";
}
void run(string cmd){require(system(cmd.c_str())==0,"native command failed");}
void compile(const vector<Genome>& batch,int gen,bool expressions=false,bool stroke=false){
    ofstream out("gen.csv");
    out<<"shear,linear,span,width,height,threshold,angle,radix,mult,index,offset,reg,scale\n";
    for(auto& g:batch)
        for(int j=0;j<13;j++)out<<setprecision(12)<<g[j]<<(j==12?'\n':',');
    out.close();require(bool(out),"writing generation");
    auto t=Clock::now();
    run(string(stroke?"./ftlc-stroke -DEVOLVE_STROKE":expressions?"./ftlc-pool -DEVOLVE_POOL":"./ftlc-csv")+" --cache=off -O3 -I. kernel.cpp -o kernel");
    cout<<"build "<<gen<<" candidates "<<batch.size()<<" ms "
        <<chrono::duration<double,milli>(Clock::now()-t).count()<<endl;
}
Labels labels(60000);
struct Result {double rank;string code;Score validation{};};
Result evaluateFeatures(const Mat& all,const Mat& book,const Mat& objective,Genome g,int id,bool extra,bool full,bool sweep,const string& pooling,const DetectorCode& detector){
    Mat norms(N);
    for(int i=0;i<N;i++)for(int j=0;j<K;j++)norms[i]+=book[i*K+j]*book[i*K+j];
    Mat x,val;Labels y,vy;
    auto append=[&](int from,int count){
        x.insert(x.end(),all.begin()+from*D,all.begin()+(from+count)*D);
        y.insert(y.end(),labels.begin(),labels.begin()+count);
    };
    append(0,full?60000:50000);
    append(60000,50000);
    if(extra){append(0,full?60000:50000);append(110000,50000);append(160000,50000);}
    if(!full){
        val.assign(all.begin()+50000*D,all.begin()+60000*D);
        vy.assign(labels.begin()+50000,labels.end());
    }
    auto trained=fit(x,y,extra,full,objective);
    double best=1e100;
    Model winner;
    auto test=[&](double reg,double scale){
        auto m=quantize(trained,book,norms,reg,scale);
        double loss=score(x,y,m.w).loss;
        if(loss<best){best=loss;winner=std::move(m);g[11]=reg;g[12]=scale;}
    };
    if(sweep){
        for(double reg:{.15,.3,.45,.7})for(double scale:{2.6,2.9,3.2,3.5})test(reg,scale);
    }else test(g[11],g[12]);
    auto code=emit(g,winner.seeds,pooling,detector);
    require(code.size()<1000,"source budget");
    cout<<(full?"final":sweep?"refit":"search")<<" "<<id<<" "<<extra;
    for(double v:g)cout<<" "<<setprecision(10)<<v;
    cout<<" "<<code.size()<<" "<<best;
    if(full){cout<<endl;return {0,code};}
    auto s=score(val,vy,winner.w);
    double rank=s.errors+(sweep?.12*s.loss:.3*s.loss+.02*best);
    cout<<" "<<s.errors<<" "<<s.loss<<" "<<rank<<endl;
    return {rank,code,s};
}


Result evaluate(Genome g,int id,bool extra,bool full,bool sweep,const string& pooling={},const DetectorCode& detector={}){
    int n=extra?210000:110000;
    Mat all(n*D),book(N*K);
    string cmd="./kernel "+to_string(id)+" "+to_string(n)+" < images";
    auto pipe=popen(cmd.c_str(),"r");
    require(pipe,"starting kernel");
    bool ok=fread(all.data(),4,all.size(),pipe)==all.size()&&fread(book.data(),4,book.size(),pipe)==book.size();
    require(pclose(pipe)==0&&ok,"reading FTLC output");
    return evaluateFeatures(all,book,{},g,id,extra,full,sweep,pooling,detector);
}
