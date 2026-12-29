from pathlib import Path
import random,sys,subprocess
import numpy as np
from functools import lru_cache
root=Path(__file__).resolve().parent
sys.path.insert(0,str(root.parent/'evolved'))
from train import codes,fit,labels
base=(root.parent/'mesh/classifier.c').read_text()
def num(v):return ('%g'%v).lstrip('0') or '0'
def emit(g,seeds):
    shear,linear,span,width,height,threshold,angle,radix,mult,index,offset,reg,scale=g
    return (base.replace(base.split('"')[1],seeds)
        .replace('=.75*','='+num(shear)+'*').replace('-.75*','-'+num(threshold)+'*')
        .replace('+.1;', '+'+num(angle)+';').replace('6-fabs',str(width)+'-fabs')
        .replace('7-fabs',str(height)+'-fabs')
        .replace('(i/28-Y/m)/2+14-10',f'{num(linear)}*(i/28-Y/m)+{9+span//2}-{span}')
        .replace('r*256',f'r*{radix}').replace('1664525',str(mult))
        .replace('s[-3]-31',f's[-{index}]-{offset}'))

@lru_cache(2)
def book(radix,mult,index,offset):
    r=codes.astype('I')@np.array([radix**2,radix,1],'I')
    D=np.empty((len(r),10),'f')
    for j in range(10):
        r*=mult
        D[:,j]=r.view('i')/2**31
    D-=D.mean(1,keepdims=True)
    D*=(codes[:,3-index:4-index]-offset)/(126-offset)
    return D,(D*D).sum(1)

def extract(geometry,files):
    with subprocess.Popen(['cat',*files],stdout=subprocess.PIPE) as stream:
        buf=subprocess.check_output(['./cofeatures',*map(str,geometry)],stdin=stream.stdout)
    x=np.frombuffer(buf,'f').reshape(-1,128)
    return x/np.maximum(1e-9,np.linalg.norm(x,axis=1,keepdims=True))

@lru_cache(3)
def prepare(geometry,full,extra=False):
    x=extract(geometry,['x_train','warped'])
    n=60000 if full else 50000
    a=np.concatenate((x[:n],x[60000:]))
    y=np.r_[labels[:n],labels[:50000]]
    if extra:
        aug=extract(geometry,['warped790','warped791','x_train'])[:100000]
        a=np.concatenate([a,x[:n],aug])
        y=np.r_[y,labels[:n],labels[:50000],labels[:50000]]
    T=fit(a,y,75 if extra else 30,130 if full or extra else 85)
    z=np.sort(a@T,axis=1)
    weight=np.exp(-.45*(z[:,-1]-z[:,-2]))
    C=(a.T@(a*(weight/weight.mean())[:,None])).astype('d')/2
    return a,y,x[50000:60000],T,C/(2.5 if extra else 1)

def quantize(T,C,D,q,reg,scale):
    B=np.linalg.inv(C+np.eye(128)*reg)
    W=B@C@T
    W=(W/(scale*W.std())).astype('f')
    ids=np.zeros(128,int)
    for h in np.argsort(-C.diagonal()):
        ids[h]=(q-D@(2*W[h])).argmin()
        W+=np.outer(B[:,h]/B[h,h],D[ids[h]]-W[h])
        B-=np.outer(B[:,h],B[h])/B[h,h]
    return ids

def score(x,y,W):
    z=(x@W)*90
    errors=int((z.argmax(1)!=y).sum())
    z-=z.max(1,keepdims=True)
    return errors,float((np.log(np.exp(z).sum(1))-z[np.arange(len(y)),y]).sum())

start=(.75,.5,10,6,7,.75,.1,256,1664525,3,31,.3,2.6)
options=[[.65,.7,.75,.8,.85],[.4,.5,.6,.7],[6,8,10,12],[5,6,7],[6,7,8],
         [.7,.75,.8,.85],[0,.1,.2,.3],[97,127,131,251,256],[1664525,69069,22695477,48271],
         [1,2,3],[15,23,31],[.15,.3,.45,.7],[2.4,2.6,2.9,3.2]]
def search():
    rng=random.Random(412)
    parents=[start]
    scores={}
    for gen in range(5):
        while len(scores)<8*(gen+1):
            p,b=rng.choices(parents,k=2)
            g=[rng.choice(pair) for pair in zip(p,b)]
            for lo,hi in [(0,7),(7,13)]:
                i=rng.randrange(lo,hi)
                g[i]=rng.choice(options[i])
            g=tuple(g) if scores else start
            if g in scores or len(emit(g,' '*384))>=1000:continue
            a,y,x,T,C=prepare(g[:7],False)
            D,q=book(*g[7:11])
            ids=quantize(T,C,D,q,*g[-2:])
            errors,loss=score(x,labels[50000:],D[ids])
            trainloss=score(a,y,D[ids])[1]
            scores[g]=errors+loss*.3+trainloss*.02
            print(gen,*g,errors,round(loss,3),round(trainloss,3),round(scores[g],5),flush=True)
        parents=sorted(scores,key=scores.get)[:5]
if __name__=='__main__':search()
