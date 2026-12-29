"""Refit the selected geometry on all training images. No test inputs here."""
from train import *
from center_export import ranked,centered
from evolve import center
assert center and grid==4
g=ranked()[0][3]
x=extract(g,60000)
a=np.concatenate([x,extract(g,50000,'warped')])
y=np.concatenate([labels,labels[:50000]])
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
        seeds=codes[ids].tobytes().decode()
        print(reg,scale,loss,seeds,flush=True)
        if loss<best:
            best=loss
            winner=centered(g,seeds)
assert len(winner.encode('ascii'))<1000
(root/'classifier.c').write_text(winner)
