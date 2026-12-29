#include <cstdio>
#include <cstdlib>
static float rows[93*93*93][10];
__import("gen.weights");
int main(int argc,char**argv){
    if(argc!=2)return 2;
    int id=atoi(argv[1]),count=0;
    for(int a=32;a<=126;a++)if(a!=34&&a!=92)
    for(int b=32;b<=126;b++)if(b!=34&&b!=92)
    for(int c=32;c<=126;c++)if(c!=34&&c!=92){
        char seed[]={char(a),char(b),char(c)};
        auto row=rows[count++];
        float scale=generate(id,seed,row),sum=0;
        for(int j=0;j<10;j++)sum+=row[j];
        for(int j=0;j<10;j++)row[j]=(row[j]-sum*.1f)*scale;
    }
    return fwrite(rows,sizeof(rows),1,stdout)!=1;
}
