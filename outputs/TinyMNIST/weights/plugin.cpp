#include "plugin/plugin.h"
#include "decoder.h"
namespace Weights {
void provide(const Ftl::Plugin::FileIn& in,Ftl::Plugin::Out& out){
    std::string_view data=in.bytes;
    int n=0;
    out.code("static float generate(int id,const char*s,float*row){switch(id){",0);
    for(size_t at=0;at<data.size();){
        auto end=data.find('\n',at);
        if(end==data.npos)end=data.size();
        auto d=decode(data.substr(at,end-at));
        if(d.step.empty()){in.error(at,"invalid weight decoder");return;}
        out.code("case "+std::to_string(n++)+":{"
                 "unsigned r=0;for(int k=0;k<3;k++)r=r*"+d.radix+"+*s++;"
                 "for(int j=9;j>=0;j--)row[9-j]=int("+d.step+")*0x1p-31f;"
                 "return float("+d.amplitude+")/"+std::to_string(d.norm)+";}",at);
        at=end+1;
    }
    out.code("}std::abort();}",0);
}
}
FTLC_PLUGIN({.name="weights",.providers={".weights"},.provide=Weights::provide});
