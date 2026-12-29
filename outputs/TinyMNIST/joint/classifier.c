#include<math.h>
#define F(i,n) for(int i=0;i<n;i++)
int f(unsigned char*p){char*s="iqkM,5@+UYFUE(_Jy(gGJ^S{p+o|%p]h<~X7]U]s>!j`iu.!L@-TsojEV`tMoasv'sEH-O_{X+IpD%gx/}-_qL)7t~BkOWUS|5z{.GDk}U!l_}Jqcw}_=wX0o&x](Mj={I!<liuv_5w$8|5Dl#mv2Uy~7rU&o%HSu+h$(Yy^vHM";double a[7][784]={},m=1e-9,X=0,Y=0,Q=0,R=0,b[57]={},S[10]={};int d=0;
F(i,784){int x=i%28,y=i/28,t=p[i];m+=t;X+=x*t;Y+=y*t;Q+=x*y*t;R+=y*y*t;}
F(i,784){double z=i%28+.75*(m*Q-X*Y)/(m*R-Y*Y+1e-9)*(i/28-Y/m);int j=i/28*28+(int)z;if(z>=0&&z<27)a[0][i]=p[j]+(z-(int)z)*(p[j+1]-p[j]);}
F(j,6)F(i,784){int t=j==0||j==2||j==3?28:1,x=i/t%28;double*q=a[j<2?0:1+j%2]+i;a[j+1][i]=(q[x<27?t:0]-q[x?-t:0])/(1+(x&&x<27));}
F(i,784)F(j,6){double v=j<2?a[2][i]-a[1][i]:a[j+1][i],z=v*(a[0][i]*(j<2?28:64)+12*fabs(v));if(z)F(k,57)b[k]+=z*cos(.00831109168*(k/18*(i%28)*14+k/6%3*(i/28)*27+k/3%2*(j%2)*378+k%3*(j/2)*252));}
F(i,57){unsigned r=*s*65536+s[1]*256+s[2];F(j,10)S[j]+=(int)(r*=1664525)*b[i]*(*s-31);s+=3;}
F(j,10)if(S[j]>S[d])d=j;return d;}
