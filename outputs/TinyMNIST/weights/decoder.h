#pragma once
#include <string>
#include <string_view>
namespace Weights {
// radix, multiplier, recurrence, amplitude byte, amplitude offset
constexpr int counts[]={6,8,7,3,5};
struct Decoder {std::string radix,step,amplitude;int norm;};
inline Decoder decode(std::string_view gene){
    if(gene.size()!=5)return {};
    for(int k=0;k<5;k++)if(gene[k]<'0'||gene[k]>='0'+counts[k])return {};
    const char* bases[]={"256","97","131","251","257","997"};
    const char* factors[]={"1664525","48271","69069","16807","65539","22695477","314159","214013"};
    int offsets[]={31,24,16,8,0};
    auto m=std::string(factors[gene[1]-'0']);
    std::string steps[]={"r*="+m,"r=r*"+m+"+1","r=r*"+m+"+j","r=r*"+m+"^r>>9",
                         "r=r*"+m+"+r/97","r*=r+"+m,"r=r*"+m+"^j"};
    int off=offsets[gene[4]-'0'];
    auto ch="s[-"+std::to_string(3-(gene[3]-'0'))+"]";
    return {bases[gene[0]-'0'],steps[gene[2]-'0'],off?"("+ch+"-"+std::to_string(off)+")":ch,126-off};
}
}
