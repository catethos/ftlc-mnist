#include "../cranmer.hpp"
#define Cranmer Evolved
#include "model2.hpp"
#undef Cranmer
#define Cranmer Control
#include "control.hpp"
#undef Cranmer
#define Cranmer Local
#include "model0.hpp"
#undef Cranmer
#include <algorithm>
#include <cstdio>

template<class T> int predict(const T& model,const double* a) {
    double f[57],z[10];
    model.features(a,f);
    model.scores(f,z);
    return std::min_element(z,z+10)-z;
}
int main(){
    Cranmer original;
    Evolved evolved; Control control; Local local;
    int c=0,l=0,gain=0,loss=0;
    FILE *x=fopen("x_test","rb"),*y=fopen("y_test","rb"),*p=fopen("pred","rb");
    FILE *output=fopen("single.pred","wb");
    if(!x||!y||!p||!output) return 2;
    int base=0,win=0,fixed=0,broken=0;
    for(int n=0;n<10000;n++){
        double a[784];
        for(double& v:a) v=fgetc(x);
        int truth=fgetc(y),b=predict(original,a),e=predict(evolved,a);
        if(feof(x)||truth<0||b!=fgetc(p)) return 2;
        fputc(e,output);
        int h=predict(control,a);
        c+=h==truth;
        l+=predict(local,a)==truth;
        gain+=h!=truth && e==truth;
        loss+=h==truth && e!=truth;
        base+=b==truth;
        win+=e==truth;
        fixed+=b!=truth && e==truth;
        broken+=b==truth && e!=truth;
    }
    printf("original %d evolved %d fixed %d broken %d\n",base,win,fixed,broken);
    printf("local %d control %d GP fixed %d GP broke %d\n",l,c,gain,loss);
    return fclose(output);
}
