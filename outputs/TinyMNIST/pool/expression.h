#pragma once
#include <string>
#include <string_view>

// Prefix trees. The alphabet is closed so a genome cannot inject C++.
namespace Pool {
inline int arity(char c){
    if(c=='p'||c=='s'||c=='a')return 1;
    if(c=='+'||c=='-'||c=='*'||c=='h'||c=='m'||c=='M')return 2;
    return 0;
}
struct Parser {
    std::string_view tree;
    size_t pos=0;

    std::string parse(int precedence=0){
        if(pos==tree.size())return {};
        char c=tree[pos++];
        if(c=='u'||c=='v')return std::string(1,c);
        if(c>='1'&&c<='9')return std::string(1,c);
        if(c=='A')return "36";
        if(c=='B')return "49";
        if(c=='C')return "64";
        if(c=='D')return ".7";
        if(c=='E')return ".5";
        if(!arity(c))return {};
        int level=c=='*'?2:c=='+'||c=='-'?1:0;
        auto x=parse(level);
        if(x.empty())return {};
        if(c=='p')return "fmax(0,"+x+")";
        if(c=='a')return "fabs("+x+")";
        if(c=='s')return "sqrt("+x+")";
        auto y=parse(level+(c=='-'));
        if(y.empty())return {};
        if(c=='h')return "hypot("+x+","+y+")";
        if(c=='m')return "fmin("+x+","+y+")";
        if(c=='M')return "fmax("+x+","+y+")";
        auto expr=x+c+y;
        return level<precedence?"("+expr+")":expr;
    }
    std::string formula(){
        if(tree.empty()||tree.size()>40)return {};
        auto result=parse(2);
        return pos==tree.size()?result:"";
    }
};
// A marked parent and a donor subtree, e.g. p-7@huv:+auav.
// Consume exactly one complete subtree at the marked position.
inline size_t endOf(std::string_view s,size_t i){
    int slots=1;
    while(slots&&i<s.size())slots+=arity(s[i++])-1;
    return slots?s.npos:i;
}
inline std::string resolve(std::string_view recipe){
    auto i=recipe.find('@');
    if(i==recipe.npos)return std::string(recipe);
    auto sep=recipe.find(':');
    if(sep==recipe.npos||sep<=i)return {};
    auto left=recipe.substr(0,sep),donor=recipe.substr(sep+1);
    auto end=endOf(left,i+1);
    if(end==recipe.npos||Parser{donor}.formula().empty())return {};
    std::string parent(left);
    parent.erase(i,1);
    if(Parser{parent}.formula().empty())return {};
    return std::string(left.substr(0,i))+std::string(donor)+std::string(left.substr(end));
}
}
