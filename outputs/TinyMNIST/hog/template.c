#include<math.h>
#define F(i,n) for(int i=0;i<n;i++)
int f(unsigned char*p){char*s="SEEDS";double S[10]={},m=1e-9,X=0,Y=0,Q=0,R=1e-9,b[128]={};int d=0;
F(i,784){int x=i%28,y=i/28,t=p[i];m+=t;X+=x*t;Y+=y*t;Q+=x*y*t;R+=y*y*t;}
double a=.7*(m*Q-X*Y)/(m*R-Y*Y);
for(int i=29;i<755;i++){double x=p[i+1]-p[i-1],y=p[i+28]-p[i-28]+a*x;
if(x||y)F(k,128){double t=k%8*.78539816;
b[k]+=fmax(0,x*cos(t)+y*sin(t)-.7*hypot(x,y))*fmax(0,6-fabs(i%28-a*(i/28-14)-5-k/8%4*6))*fmax(0,6-fabs(i/28-5-k/32*6.));}}
F(i,128){unsigned r=*s*65536+s[1]*256+s[2];F(j,10)S[j]+=(int)(r*=1664525)*sqrt(b[i])*(*s-31);s+=3;}
F(j,10)if(S[j]>S[d])d=j;return d;}
