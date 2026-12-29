#include <cstdio>
int main(int argc,char**argv){
    if(argc!=3)return 2;
    unsigned char labels[10000];
    FILE* file=fopen(argv[2],"rb");
    if(!file||fseek(file,-10000,SEEK_END)||fread(labels,1,10000,file)!=10000)return 2;
    int hits=0;
    for(auto label:labels){
        int p=getchar();
        if(p<0||p>9)return 2;
        hits+=label==p;
    }
    if(getchar()!=EOF)return 2;
    printf("%s %d / 10000\n",argv[1],hits);
}
