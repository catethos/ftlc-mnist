#include "plugin/plugin.h"
#include "genes.h"
namespace Stroke {
void provide(const Ftl::Plugin::FileIn& in,Ftl::Plugin::Out& out){
    std::string_view data=in.bytes;
    size_t at=0;
    int n=0;
    while(at<data.size()){
        auto end=data.find('\n',at);
        if(end==data.npos)end=data.size();
        auto r=decode(data.substr(at,end-at),true);
        if(r.x.empty()){in.error(at,"invalid seven-gene stroke detector");return;}
        out.code("template<> struct Detector<"+std::to_string(n++)+">{"
                 "static void gradient(unsigned char*p,int i,float a,float& x,float& y,double& thr){"
                 "x="+r.x+";y="+r.y+"+a*x;thr="+r.inhibit+";}"
                 "static double response(float x,float y,double c,double s,double thr,[[maybe_unused]] int ink){return "+r.response+";}"
                 "static double weight(double u,double v){return "+r.pool+";}"
                 "static double power(double b){return pow(b,"+r.power+");}};",at);
        at=end+1;
    }
    out.code("static_assert(sizeof(batch)/sizeof(Candidate)=="+std::to_string(n)+");",0);
}
}
FTLC_PLUGIN({.name="stroke",.providers={".stroke"},.provide=Stroke::provide});
