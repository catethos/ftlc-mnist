from pathlib import Path
base=(Path(__file__).resolve().parent.parent/'mesh/classifier.c').read_text()
def number(v):return ('%g'%v).lstrip('0') or '0'
def emit(g,count,seeds):
    ink,edge,curve,s=g
    terms=['t','hypot(p[i+1]-p[i-1],p[i+28]-p[i-28])','fabs(p[i+1]+p[i-1]+p[i+28]+p[i-28]-4*t)']
    expr='+'.join(('' if a==1 else str(a)+'*')+v for a,v in zip(g,terms) if a)
    v='(i/28-Y/m)/2' if s==.5 else number(1-s)+'*(i/28-Y/m)'
    warp=f'{v}+{number(9+10*s)}-{number(20*s)}*R/T' if s else 'i/28-Y/m+9'
    code=base.replace(base.split('"')[1],seeds).replace('a,b[','a,T=1,h[755],b[')
    code=code.replace('R+=y*y*t;',f'R+=y*y*t;if(i>28&&i<755)T+=h[i]={expr};').replace('R+=p[i]','R+=h[i]')
    code=code.replace('(i/28-Y/m)/2+14-10*R/m',warp)
    return code.replace('F(j,3)',f'F(j,2+(i<{count}))').replace('s[-3]','s[-1]')
def budget(g):
    return max(k for k in range(129) if len(emit(g,k,'x'*(256+k)))<1000)
