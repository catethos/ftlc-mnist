from train import *
from evolve import center
assert center and grid==4
lines=[l.split() for l in (root/'center.log').read_text().splitlines()]
pool=sorted(lines,key=lambda l:float(l[2])+.65*int(l[1]))
for i in range(5):
    g=list(map(float,pool[i][3:]))
    x=extract(g,60000)
    a=np.concatenate([x[10000:50000],extract(g,50000,'warped')[10000:]])
    T=fit(a,np.tile(labels[10000:50000],2),22,120)
    scores=a@T
    scores.sort(axis=1)
    weight=np.exp(-.45*(scores[:,-1]-scores[:,-2]))
    weight/=weight.mean()
    C=(a.T@(a*weight[:,None])).astype('d')/2
    for reg,scale in [(.1,2.8),(.25,3.1),(.4,2.6),(.7,2.9)]:
        ids=quantize(T,C,reg,scale)
        ok=(x@D[ids]).argmax(1)==labels
        print(i,reg,scale,ok[:10000].sum(),ok[50000:].sum(),ok[10000:50000].sum(),codes[ids].tobytes().decode(),flush=True)
