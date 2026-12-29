// Evaluate the exact same FTLC plugin expansion used in the final refit.
#include <cmath>
#include <cstdio>
#include "candidate.h"
constexpr Candidate batch[]=__load("gen.csv");
__import("gen.pool");

int main(int argc,char**argv){
    if(argc!=5)return 2;
    double (*weight[])(double,double)={pooling<0>,pooling<1>,pooling<2>,pooling<3>};
    puts(R"(<svg xmlns="http://www.w3.org/2000/svg" width="1440" height="562" viewBox="0 0 1440 562">
<rect width="1440" height="562" fill="#f6f5ee"/>
<g font-family="Helvetica,Arial,sans-serif" fill="#13282d">
<text x="41" y="58" font-size="36" font-weight="bold">How much does a nearby stroke count?</text>
<text x="42" y="98" font-size="21">Each square spans 20 × 20 pixels around one grid point. Darker cells carry more weight.</text>)");
    for(int i=0;i<4;i++){
        int x=42+i*350;
        printf("<text x='%d' y='152' font-size='22' font-weight='bold'>%s</text>\n",x,i? "Challenger":"Original");
        if(i)printf("<text x='%d' y='152' font-size='22' font-weight='bold'>%d</text>\n",x+122,i);
        double peak=weight[i](0,0);
        for(int r=0;r<40;r++)for(int c=0;c<40;c++){
            double z=weight[i](.5*c-9.75,.5*r-9.75)/peak;
            printf("<rect x='%d' y='%d' width='7' height='7' fill='#005c5a' opacity='%.3f'/>\n",x+7*c,175+7*r,.055+.945*z);
        }
        printf("<circle cx='%d' cy='315' r='4' fill='#ff6433' stroke='white'/>\n",x+140);
        printf("<text x='%d' y='495' font-size='19'>%s validation errors</text>\n",x,argv[i+1]);
    }
    puts("<text x='42' y='540' fill='#485b5b' font-size='17'>Each panel is normalized to its center. Errors are for the selected fit on 10,000 validation digits.</text></g></svg>");
}
