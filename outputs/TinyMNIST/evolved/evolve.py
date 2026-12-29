"""Mutate and recombine HOG settings. Rank on an internal training split."""
import numpy as np
import subprocess,random,os
from pathlib import Path
grid=int(os.getenv("GRID","4"))
dim=grid*grid*8
center=os.getenv('CENTER')=='1'
rng=random.Random(121 if center else 99)
labels=np.fromfile('y_train','B')
def extract(g,n,file='x_train'):
    with open(file,'rb') as f:
        buf=subprocess.check_output([f'./geom{grid}'+('c' if center else ''),str(n),*map(str,g)],stdin=f)
    x=np.frombuffer(buf,'f').reshape(n,dim)
    return x/np.maximum(1e-9,np.linalg.norm(x,axis=1,keepdims=True))

def fit(x,y,reg,iterations):
    n=len(y)
    w,v=np.linalg.eigh(x.T@x)
    mat=v/np.sqrt(w.clip(0)+reg)*np.sqrt(float(n)).astype('f')
    z=x@mat
    theta=np.zeros((dim,10),'f')
    prev=theta
    target=np.eye(10,dtype='f')[y]
    for i in range(iterations):
        u=theta+(theta-prev)*(i/(i+3))
        l=z@u
        l-=l.max(1,keepdims=True)
        np.exp(l,out=l)
        l/=l.sum(1,keepdims=True)
        prev,theta=theta,u-z.T@(l-target)*(5.5/n)-u*.00015
    return mat@theta

def evaluate(g):
    x=extract(g,22000,"split" if center else "x_train")
    lab=labels[25000:47000] if center else labels
    W=fit(x[:14000],lab[:14000],6,22)
    l=x[14000:]@W
    y=lab[14000:22000]
    m=l[np.arange(len(y)),y]
    l[np.arange(len(y)),y]=-1e6
    gap=m-l.max(1)
    return int((gap<=0).sum()),float(np.logaddexp(0,-gap).sum())

def evolve():
    baseline=(.7,6,6,6,6,5,5,.7,0,.5,1)
    options=[[.4,.55,.65,.7,.8,.9,1], [4,4.5,5,5.5,6], [4,5,5.5,6,6.5],
             [4,5,6,7,8],[4,5,6,7,8], [5,6,7,8],[4,5,6,7],
             [.45,.55,.65,.7,.75,.8,.85,.9],[0,.1,.2,.3,.4,.5,.6,.7],
             [.35,.4,.5,.6,.7,.8],[1,2]]
    if grid==5:
        baseline=(.8,4,5,5,6,6,4,.7,0,.4,1)
        options[1:7]=[[3,3.5,4,4.5,5],[4,4.5,5,5.5],[4,5,6,7],[4,5,6,7],[4,5,6,7],[3,4,5,6]]
    if center:
        baseline=(.75,5,6,6,7,7.5,9,.75,0,.4,1)
        options[5:7]=[[6,7,7.5,8,9],[7,8,9,10]]
        options[9]=[.25,.3,.35,.4,.45,.5]
        options[10]=[1]
    archive={}
    parents=[baseline]
    for generation in range(8):
        while len(archive)<(generation+1)*14:
            g=list(rng.choice(parents))
            other=rng.choice(parents)
            if rng.random()<.6:
                g=[v if rng.random()<.5 else w for v,w in zip(g,other)]
            for _ in range(rng.randint(1,5)):
                j=rng.randrange(len(g))
                g[j]=rng.choice(options[j])
            if not archive:g=list(baseline)
            g=tuple(g)
            if g in archive:continue
            n,loss=evaluate(g)
            archive[g]=loss+.65*n
            print(generation,n,round(loss,4),*g,flush=True)
        parents=sorted(archive,key=archive.get)[:8]
if __name__=='__main__':evolve()
