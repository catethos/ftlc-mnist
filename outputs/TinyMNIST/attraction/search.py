from pathlib import Path
import sys,random,subprocess,math
import numpy as np
root=Path(__file__).resolve().parent
sys.path.insert(0,str(root.parent/'evolved'))
from evolve import fit,labels

def features(g,n=60000,file='x_train'):
    with open(file,'rb') as f:
        raw=subprocess.check_output(['./density',str(n),*map(str,g)],stdin=f)
    x=np.frombuffer(raw,'f').reshape(n,128)
    return x/np.maximum(1e-9,np.linalg.norm(x,axis=1,keepdims=True))
def evaluate(g):
    x=features(g,28000)
    T=fit(x[:18000],labels[:18000],10,36)
    z=x[18000:]@T
    y=labels[18000:28000]
    target=z[np.arange(len(y)),y]
    z[np.arange(len(y)),y]=-1e6
    gap=target-z.max(1)
    return int((gap<=0).sum()),float(np.logaddexp(0,-gap).sum())
def search():
    rng=random.Random(86)
    seeds=[(1,0,0,0),(1,0,0,.5),(0,1,0,.5),(0,0,1,.5),(1,1,1,.5),(1,1,0,.3),(1,0,1,.3),(0,1,1,.3)]
    parents=seeds
    scores={}
    for gen in range(6):
        while len(scores)<8*(gen+1):
            if gen==0:g=seeds[len(scores)]
            else:
                a,b=rng.choices(parents,k=2)
                child=[rng.choice(pair) for pair in zip(a,b)]
                j=rng.randrange(4)
                child[j]=rng.choice([0,1,2,3,4,6,8] if j<3 else [.1,.2,.25,.3,.4,.5,.6,.7,.8])
                div=math.gcd(*child[:3])
                if not div or not child[3]:continue
                g=(*[k//div for k in child[:3]],child[3])
            if g in scores:continue
            errors,loss=evaluate(g)
            scores[g]=loss+.65*errors
            print(gen,*g,errors,round(loss,4),round(scores[g],4),flush=True)
        parents=sorted(scores,key=scores.get)[:5]
if __name__=='__main__':search()
