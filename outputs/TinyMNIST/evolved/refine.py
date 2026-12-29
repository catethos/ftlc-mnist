"""Reweight the compression error toward low-margin training examples."""
from train import *
for i in map(int,sys.argv[1:]):
    x=np.load(f'x{grid}_{i}.npy')
    a=x[:50000]
    T=np.load(f't{grid}_{i}.npy')
    scores=a@T
    scores.sort(axis=1)
    gap=scores[:,-1]-scores[:,-2]
    weight=np.exp(-.4*gap)
    weight/=weight.mean()
    C=(a.T@(a*weight[:,None])).astype('d')
    full=((x@T).argmax(1)==labels)[50000:].sum()
    for reg in [.1,.4,1]:
        for scale in [2.3,2.8,3.3]:
            ids=quantize(T,C,reg,scale)
            ok=(x@D[ids]).argmax(1)==labels
            print(i,full,reg,scale,ok[:50000].sum(),ok[50000:].sum(),codes[ids].tobytes().decode(),flush=True)
