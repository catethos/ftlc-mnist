"""Compare the control and mesh with the same training and compression recipe."""
from compare import features,labels,fit,Path
from train import quantize,codes,D
import numpy as np, subprocess
root=Path(__file__).resolve().parent
def run(mode,full=False):
    n=60000 if full else 50000
    x=features((mode,0,0))
    with open('warped','rb') as f:
        buf=subprocess.check_output(['./mesh',str(mode),'0','0'],input=f.read()+bytes(7840000))
    z=np.frombuffer(buf,'f').reshape(-1,128)[:50000]
    a=np.concatenate([x[:n],z/np.maximum(1e-9,np.linalg.norm(z,axis=1,keepdims=True))])
    y=np.concatenate([labels[:n],labels[:50000]])
    T=fit(a,y,30,130)
    scores=a@T
    scores.sort(axis=1)
    weight=np.exp(-.45*(scores[:,-1]-scores[:,-2]))
    weight/=weight.mean()
    C=(a.T@(a*weight[:,None])).astype('d')/2
    best=float('inf')
    for reg in [.15,.3,.45,.7]:
        for scale in [2.4,2.6,2.9,3.2]:
            ids=quantize(T,C,reg,scale)
            logits=(a@D[ids])*90
            logits-=logits.max(1,keepdims=True)
            loss=float((np.log(np.exp(logits).sum(1))-logits[np.arange(len(y)),y]).mean())
            if loss<best:
                best=loss
                winner=ids.copy()
    print(mode,n,best,flush=True)
    if not full:
        for weights in [T,D[winner]]:
            ok=(x[n:]@weights).argmax(1)==labels[n:]
            print('correct',ok.sum(),flush=True)
            ok.tofile(f'flags{mode}')
    seeds=codes[winner][::-1].tobytes().decode()
    s=(root.parent/'evolved/classifier.c').read_text()
    s=s.replace(s.split('"')[1],seeds)
    if mode==6:
        s=s.replace('double','float').replace('k%8*.78539816','k*.7854').replace('for(int i=29;i<755;i++){','F(i,755)if(i>28){R+=p[i];').replace('Y*Y);','Y*Y);R=0;').replace('i/28-Y/m+9-k/32*6','(i/28-Y/m)/2+14-10*R/m-k/32*6').replace('unsigned r=*s*65536+s[1]*256+s[2];','unsigned r=0;F(j,3)r=r*256+*s++;').replace('(*s-31);s+=3;', '(s[-3]-31);').replace('R=1,b','R=1,a,b').replace('float a=.75','a=.75')
    assert len(s.encode())<1000
    (root/'classifier.c' if full else Path(f'val{mode}.c')).write_text(s)
for args in [(6,False),(0,False),(6,True)]:run(*args)
