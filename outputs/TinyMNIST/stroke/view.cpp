// Render a real orientation channel, before spatial pooling.
#include "candidate.h"
#include <cstdio>
#include <cmath>
constexpr Candidate batch[]=__load("gen.csv");
template<int I>struct Detector;
__import("gen.stroke");
unsigned char p[784];
double z[5][784];
template<int I>void channel(float a){
    for(int i=29;i<755;i++){
        float x,y;double t;
        Detector<I>::gradient(p,i,a,x,y,t);
        z[I+1][i]=Detector<I>::response(x,y,cos(.1f),sin(.1f),t,p[i]);
    }
}
int main(int argc,char**argv){
    if(argc!=5||fseek(stdin,8*784,SEEK_SET)||fread(p,1,784,stdin)!=784)return 1;
    float m=1,X=0,Y=0,Q=0,R=1;
    for(int i=783;i>=0;i--){
        int x=i%28,y=i/28,t=p[i];z[0][i]=t;
        m+=t;X+=x*t;Y+=y*t;Q+=x*y*t;R+=y*y*t;
    }
    float a=.75*(m*Q-X*Y)/(m*R-Y*Y);
    channel<0>(a);channel<1>(a);channel<2>(a);channel<3>(a);
    puts(R"(<svg xmlns="http://www.w3.org/2000/svg" width="1500" height="570">
<rect width="1500" height="570" fill="#f6f5ee"/>
<g font-family="Helvetica,Arial,sans-serif" fill="#13282d">
<text x="40" y="57" font-size="36" font-weight="bold">Which edges does the detector keep?</text>
<text x="41" y="99" font-size="21">One handwritten five, measured in the nearly horizontal gradient channel. Darker pixels give a stronger response.</text>)");
    double peak=0;
    for(int j=1;j<5;j++)for(double v:z[j])peak=fmax(peak,v);
    for(int j=0;j<5;j++){
        int x=37+294*j;
        printf("<text x='%d' y='157' font-weight='bold' font-size='21'>%s</text>\n",x,j?argv[j]:"Input");
        for(int i=0;i<784;i++){
            double f=z[j][i]/(j?peak:255);
            printf("<rect x='%d' y='%d' width='8.6' height='8.6' fill='%s' opacity='%.4f'/>\n",
                x+9*(i%28),185+9*(i/28),j?"#005a59":"#142530",.065+.935*f);
        }
    }
    puts("<text x='40' y='492' font-size='21'>The two lower thresholds admit more off-angle edges. The offset detector samples one pixel farther to the left.</text>"
         "<text x='40' y='536' font-size='18' fill='#476461'>MNIST test image 9  /  Direction 0.1 rad  /  Shared scale across the four detectors  /  Before pooling</text></g></svg>");
}
