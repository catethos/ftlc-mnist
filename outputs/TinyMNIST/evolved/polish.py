"""Coordinate descent on hard training cases with complete seed-triplet replacements."""
from train import *
alphabet=[i for i in range(32,127) if i not in (34,92)]
rng=np.random.default_rng(123)
for i in (5,0,1):
    g=shortlist()[i]
    x=extract(g,60000)
    a=np.concatenate((x[:50000],extract(g,50000,'warped')))
    y=np.tile(labels[:50000],2)
    lines=[s.split(' ',6) for s in (root/'aug4.log').read_text().splitlines() if s.startswith(str(i)+' ')]
    for row in sorted(lines,key=lambda l:int(l[4]),reverse=True)[:2]:
        digits=[alphabet.index(ord(c)) for c in row[-1]]
        ids=np.array(digits).reshape(-1,3)@[93**2,93,1]
        for epoch in range(4):
            temp=100
            logits=(a@D[ids])*temp
            z=logits.copy()
            z[np.arange(len(y)),y]=-1e6
            hard=np.argpartition(logits[np.arange(len(y)),y]-z.max(1),8000)[:8000]
            l=logits[hard]
            target=y[hard]
            A=(a[hard].T*temp).copy()
            for h in rng.permutation(128):
                p=np.exp(l-l.max(1,keepdims=True))
                p/=p.sum(1,keepdims=True)
                u=A[h]
                grad=u@p-np.bincount(target,weights=u,minlength=10)
                curvature=(u*u)@(p*(1-p))
                H=np.diag((u*u)@p)-(p.T*(u*u))@p
                H+=np.eye(10)*(curvature.mean()*.3+5)
                step=np.linalg.solve(H,grad)
                aim=(D[ids[h]]-step).astype('f')
                dist=q-D@(2*aim)
                # Find nearby codes in blocks, keeping the current one as a fallback.
                blocks=dist[:804352].reshape(-1,256)
                choices=blocks.argmin(1)+np.arange(len(blocks))*256
                choices=np.r_[ids[h],choices[np.argpartition(dist[choices],24)[:24]],dist.argmin()]
                delta=D[choices]-D[ids[h]]
                cost=delta@grad+.5*((delta@H)*delta).sum(1)
                j=cost.argmin()
                if j:
                    ids[h]=choices[j]
                    l+=u[:,None]*delta[j]
            ok=(x@D[ids]).argmax(1)==labels
            print(i,row[1],row[2],row[3],ok[:50000].sum(),ok[50000:].sum(),codes[ids].tobytes().decode(),flush=True)
