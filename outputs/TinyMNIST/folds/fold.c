#include <stdio.h>
#include "model.c"
int main(void){
    FILE *ids=fopen("folds.bin","rb"), *labels=fopen("y_train","rb");
    if(!ids||!labels)return 1;
    int errors=0,n=0;
    unsigned char p[784];
    for(int i=0;i<60000;i++){
        int id=fgetc(ids),label=fgetc(labels);
        if(fread(p,1,784,stdin)!=784||id<0||id>=5||label<0||label>=10)return 1;
        if(id==HELD){errors+=f(p)!=label;n++;}
    }
    if(n!=12000)return 1;
    printf("fold %d errors %d / %d\n",HELD,errors,n);
}
