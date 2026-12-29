import numpy as np
from evolve import labels,extract,fit,dim,grid
from itertools import product
from pathlib import Path
import sys

root=Path(__file__).resolve().parent
codes=np.array(list(product([i for i in range(32,127) if i not in (34,92)],repeat=3 if grid==4 else 2)),dtype='B')
r=codes.astype('I')@np.array([65536,256,1] if grid==4 else [256,1],'I')
D=np.empty((len(r),10),'f')
for j in range(10):
    r*=1664525
    D[:,j]=r.view('i')/2**31
D-=D.mean(1,keepdims=True)
D*=(codes[:,:1]-31)/95
q=(D**2).sum(1)
def quantize(T,C,reg,scale):
    B=np.linalg.inv(C+np.eye(dim)*reg)
    W=B@C@T
    W=(W/(scale*W.std())).astype('f')
    ids=np.zeros(dim,int)
    for h in np.argsort(-C.diagonal()):
        ids[h]=(q-D@(2*W[h])).argmin()
        W+=np.outer(B[:,h]/B[h,h],D[ids[h]]-W[h])
        B-=np.outer(B[:,h],B[h])/B[h,h]
    return ids

def shortlist():
    lines=[l.split() for l in (root/f'evolution{grid}.log').read_text().splitlines()]
    return [list(map(float,l[3:])) for l in sorted(lines,key=lambda l:float(l[2])+.65*int(l[1]))[:8]]

def train(g,i):
    x=extract(g,60000)
    a=x[:50000]
    T=fit(a,labels[:50000],30,85)
    C=(a.T@a).astype('d')
    full=((x@T).argmax(1)==labels)[50000:].sum()
    np.save(f'x{grid}_{i}',x)
    np.save(f't{grid}_{i}',T)
    for reg,scale in [(.4,2.8),(1,3),(1,2.3),(2,2.6)]:
        ids=quantize(T,C,reg,scale)
        ok=(x@D[ids]).argmax(1)==labels
        print(i,full,reg,scale,ok[:50000].sum(),ok[50000:].sum(),codes[ids].tobytes().decode(),flush=True)
if __name__=='__main__':
    for i,g in enumerate(shortlist()):train(g,i)
