#include "plugin/plugin.h"
#include "expression.h"
namespace Pool {
void provide(const Ftl::Plugin::FileIn& in,Ftl::Plugin::Out& out){
    std::string_view data=in.bytes;
    size_t at=0;
    int n=0;
    out.code("template<int I> double pooling(double u,double v){",0);
    while(at<data.size()){
        auto end=data.find('\n',at);
        if(end==data.npos)end=data.size();
        auto tree=resolve(data.substr(at,end-at));
        Parser parser{tree};
        auto expr=parser.formula();
        if(expr.empty()){
            in.error(at,"invalid pooling expression");
            return;
        }
        out.code("if constexpr(I=="+std::to_string(n++)+")return "+expr+";",at);
        at=end+1;
    }
    out.code("return 0;} static_assert(sizeof(batch)/sizeof(Candidate)=="+std::to_string(n)+");",0);
}
}
FTLC_PLUGIN({.name="pool",.providers={".pool"},.provide=Pool::provide});
