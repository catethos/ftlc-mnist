from train import *
for i in (5,0,1):
    g=shortlist()[i]
    x=extract(g,60000)
    a=np.concatenate((x[:50000],extract(g,50000,'warped')))
    T=fit(a,np.tile(labels[:50000],2),40,85)
    scores=a@T
    scores.sort(axis=1)
    weight=np.exp(-.4*(scores[:,-1]-scores[:,-2]))
    weight/=weight.mean()
    C=(a.T@(a*weight[:,None])).astype('d')/2
    full=((x@T).argmax(1)==labels)[50000:].sum()
    np.save(f'aug{i}',T)
    for reg in [.1,.4,1]:
        for scale in [2.3,2.8,3.3]:
            ids=quantize(T,C,reg,scale)
            ok=(x@D[ids]).argmax(1)==labels
            print(i,full,reg,scale,ok[:50000].sum(),ok[50000:].sum(),codes[ids].tobytes().decode(),flush=True)
