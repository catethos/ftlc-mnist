#include <cstdio>
struct Loss { double easy,middle,hard; int power; };
constexpr Loss batch[]=__load("loss.csv");
template<int I> void generate(){
    constexpr auto g=batch[I];
    static float table[65537];
    for(int i=0;i<=65536;i++){
        double p=i/65536.,q=1-p,t=q;
        for(int k=1;k<g.power;k*=2)t*=t;
        table[i]=(1+g.easy*p+g.middle*4*p*q)*(1-g.hard*t);
    }
    fwrite(table,sizeof(table),1,stdout);
    if constexpr(I+1<sizeof(batch)/sizeof(Loss))generate<I+1>();
}
int main(){generate<0>();}
