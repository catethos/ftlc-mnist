from pathlib import Path
root=Path(__file__).resolve().parent
def render(n,params,seeds):
    a,sx,sy,wx,wy,cx,cy,cut,angle,power,step=params
    assert step=='1'
    def dec(v):return v.lstrip('0')
    phase='' if angle=='0' else '+'+dec(angle)
    activation='sqrt(b[i])' if power=='0.5' else 'pow(b[i],'+dec(power)+')'
    dim=n*n*8
    size=len(seeds)//dim
    assert len(seeds)==dim*size
    seed='*s*65536+s[1]*256+s[2]' if n==4 else '*s*256+s[1]'
    seeds=''.join(seeds[i:i+size] for i in range(len(seeds)-size,-1,-size))
    code=f"""#include<math.h>
#define F(i,n) for(int i=n;i--;)
int f(unsigned char*p){{char*s="{seeds}";double S[10]={{}},m=1,X=0,Y=0,Q=0,R=1,b[{dim}]={{}};int d=0;
F(i,784){{int x=i%28,y=i/28,t=p[i];m+=t;X+=x*t;Y+=y*t;Q+=x*y*t;R+=y*y*t;}}
double a={dec(a)}*(m*Q-X*Y)/(m*R-Y*Y);
for(int i=29;i<755;i++){{double x=p[i+1]-p[i-1],y=p[i+28]-p[i-28]+a*x;
if(x||y)F(k,{dim}){{double t=k%8*.78539816{phase};
b[k]+=fmax(0,x*cos(t)+y*sin(t)-{dec(cut)}*hypot(x,y))*fmax(0,{wx}-fabs(i%28-a*(i/28-14)-{cx}-k/8%{n}*{sx}))*fmax(0,{wy}-fabs(i/28-{cy}-k/{8*n}*{sy}));}}}}
F(i,{dim}){{unsigned r={seed};F(j,10)S[j]+=(int)(r*=1664525)*{activation}*(*s-31);s+={size};}}
F(j,10)if(S[j]>S[d])d=j;return 9-d;}}"""
    header,macro,*lines=code.splitlines()
    return header+'\n'+macro+'\n'+''.join(lines)+'\n'

def candidates():
    for n in (4,5):
        lines=[l.split() for l in (root/f'evolution{n}.log').read_text().splitlines()]
        pool=sorted(lines,key=lambda l:float(l[2])+.65*int(l[1]))
        for path in sorted(root.glob(f'*{n}.log')):
            if path.name.startswith('evolution'):continue
            for line in path.read_text().splitlines():
                idx,full,reg,scale,train,val,seeds=line.split(' ',6)
                g=pool[int(idx)][3:]
                code=render(n,g,seeds)
                yield int(val),int(train),len(code),path.name,idx,reg,scale,g,code
if __name__=='__main__':
    rows=sorted(candidates(),reverse=True)
    for row in rows[:10]:print(*row[:-1])
    best=next(r for r in rows if r[2]<1000)
    print('selected',*best[:-1])
    (root/'first.c').write_text(best[-1])
