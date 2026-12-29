#pragma once
#include <string>
#include <string_view>

namespace Stroke {
// Same decoder for the FTLC specialization and the final C23 program.
// Seven positions select two differences, inhibition, strength, activation,
// spatial weighting, and the exponent after pooling.
struct Rule {
    std::string x,y,inhibit,response,pool,power;
};
inline Rule decode(std::string_view g,bool native){
    if(g.size()!=7)return {};
    const char* sets[]={"cwlrfb","cfbLR","hxyli","012345","psi","tqr","3456"};
    for(int i=0;i<7;i++)if(std::string_view(sets[i]).find(g[i])==g.npos)return {};
    Rule r;
    switch(g[0]){
        case 'c':r.x="p[i+1]-p[i-1]";break;
        case 'w':r.x="p[i+2]-p[i-2]";break;
        case 'l':r.x="p[i+1]-p[i-2]";break;
        case 'r':r.x="p[i+2]-p[i-1]";break;
        case 'f':r.x="p[i+1]-p[i]";break;
        case 'b':r.x="p[i]-p[i-1]";break;
    }
    switch(g[1]){
        case 'c':r.y="p[i+28]-p[i-28]";break;
        case 'f':r.y="p[i+28]-p[i]";break;
        case 'b':r.y="p[i]-p[i-28]";break;
        case 'L':r.y="p[i+27]-p[i-27]";break;
        case 'R':r.y="p[i+29]-p[i-29]";break;
    }
    const char* factor[]={".5",".6",".65",".7",".75",".8"};
    r.inhibit=std::string(factor[g[3]-'0'])+(native?"f*":"*");
    switch(g[2]){
        case 'h':r.inhibit+="hypot(x,y)";break;
        case 'x':r.inhibit+="fabs(x)";break;
        case 'y':r.inhibit+="fabs(y)";break;
        case 'l':r.inhibit+="(fabs(x)+fabs(y))";break;
        case 'i':r.inhibit+="p[i]";break;
    }
    r.response=native?"fmax(0,x*c+y*s-thr)":"fmax(0,x*cos(t)+y*sin(t)-"+r.inhibit+")";
    if(g[4]=='s')r.response="sqrt("+r.response+")";
    if(g[4]=='i')r.response+=native?"*ink":"*p[i]";
    if(g[5]=='q')r.pool="fmax(0,49-fmax(u*u,v*v))";
    if(g[5]=='r')r.pool="fmax(0,7-hypot(u,v))";
    if(g[5]=='t'&&native)r.pool="fmax(0,6-fabs(u))*fmax(0,7-fabs(v))";
    r.power=std::string(".")+g[6];
    return r;
}
}
