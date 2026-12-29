#include "../folds/fold.h"

// Genes choose a mixing rule, XOR partner and power in tenths.
string formula(string gene){
    if(gene=="base")return "pow(b[i],.4)";
    const int mask[]={1,2,4,8,16,32,64};
    string y="b[i^"+to_string(mask[gene[1]-'0'])+"]";
    string expr[]={"b[i]+.01*"+y,"b[i]+.1*"+y,"b[i]+.3*"+y,
                   "b[i]*(b[i]+"+y+")","b[i]/(1+"+y+")","b[i]*(1+"+y+")","b[i]+.02*"+y,"b[i]+.05*"+y,"b[i]+.005*"+y};
    return "pow("+expr[gene[0]-'0']+",."+gene[2]+")";
}
string source(string gene,string seeds,const Genome& geometry=start){
    auto r=Stroke::decode("cch1pt4",false);
    auto code=emit(geometry,seeds,r.pool,{r.x,r.y,r.response,r.power});
    if(gene=="base")return code;
    auto replace=[&](string a,string b){code.replace(code.find(a),a.size(),b);};
    replace("F(i,n) for","F(i,n)for");
    replace("int x=i%28,y=i/28,t=p[i];m+=t;","x=i%28;y=i/28;m+=t=p[i];");
    replace("pow(b[i],.4)",formula(gene));
    return code;
}
Mat transform(string gene){
    ofstream("formula.h")<<"double pairFeature(float*b,int i){return "<<formula(gene)<<";}\n";
    run("./ftlc-csv --cache=off -O3 transform.cpp -o transform");
    Mat x(210000*D);
    auto f=popen("./transform < pooled","r");
    readFloats(f,x);
    require(pclose(f)==0,"pair transform");
    return x;
}
