#include<math.h>
int f(unsigned char*p){
double a[7][784],m=0,X=0,Y=0,Q=0,R=0,c[756],b[57]={0},u=1e99;
int i,j,k,x,y,h,t,d=0;
for(i=0;i<784;i++){
x=i%28-14;y=i/28-14;t=p[i];
m+=t;X+=x*t;Y+=y*t;Q+=x*y*t;R+=y*y*t;}
for(i=0;i<784;i++){
double z=i%28+.5*(m*Q-X*Y)/(m*R-Y*Y+1e-20)*(i/28-Y/(m+1e-20)-14);
j=i/28*28+(int)z;
a[0][i]=z<0||z>=27?0:p[j]+(z-(int)z)*(p[j+1]-p[j]);}
for(j=1;j<7;j++)for(i=0;i<784;i++){
t=j==1||j==3||j==4?28:1;
x=i/t%28;
double*q=a[j<3?0:2-j%2]+i;
a[j][i]=(q[x<27?t:0]-q[x?-t:0])/(1+(x&&x<27));}
for(i=0;i<756;i++)c[i]=cos(i*6.283185307179586/756);
for(i=0;i<784;i++)for(j=0;j<6;j++){
double v=j<2?a[2][i]-a[1][i]:a[j+1][i],w=a[0][i];
double z=(w*v*(j<2?42:64)+10*v*fabs(v)-w*a[6][i])*(i%28&&i%28<27?2:1);
if(z)for(h=0;h<57;h++)b[h]+=z*c[(h/18*(i%28)*14+h/6%3*(i/28)*27+h/3%2*(j%2)*378+h%3*(j/2)*252)%756];}
for(j=0;j<10;j++){
double s=0;
for(h=0;h<57;h++){
unsigned long long r=1;
for(k=0;k<11+j;k++)r*="+0GZe1hI-YUmra./_J&UyWxx=xq3f+2_e|#p&fw&0 &SsG-R.b%]Ho@9P"[h];
s+=(long long)r*b[h];}
if(s<u)u=s,d=j;}
return d;}
