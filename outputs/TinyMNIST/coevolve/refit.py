from search import *
from itertools import product

def refit(g,extra,full=False):
    a,y,x,T,C=prepare(g[:7],full,extra)
    D,q=book(*g[7:11])
    best=float('inf')
    for reg,scale in product([.15,.3,.45,.7],[2.6,2.9,3.2,3.5]):
        ids=quantize(T,C,D,q,reg,scale)
        loss=score(a,y,D[ids])[1]/len(y)
        if loss<best:
            best=loss
            winner=ids
            params=reg,scale
    code=emit(g,codes[winner][::-1].tobytes().decode())
    assert len(code.encode('ascii'))<1000
    print('full' if full else 'validation',*g[:11],extra,*params,round(best,6),end=' ',flush=True)
    if full:
        print(len(code),flush=True)
        (root/'classifier.c').write_text(code)
        return
    err,loss=score(x,labels[50000:],D[winner])
    print(err,round(loss,3),flush=True)
    return err+.12*loss,code

def contenders():
    yield start
    lines=(root/'search.log').read_text().splitlines()
    assert len(lines)==40
    seen={start[:11]}
    for line in sorted(lines,key=lambda l:float(l.split()[-1])):
        g=tuple(float(v) if '.' in v else int(v) for v in line.split()[1:14])
        if g[:11] not in seen:
            yield g
            seen.add(g[:11])
        if len(seen)==4:break

if __name__=='__main__':
    best=float('inf')
    for g in contenders():
        for extra in (False,True):
            rank,code=refit(g,extra)
            if g==start and not extra:(root/'control.c').write_text(code)
            if rank<best:
                best=rank
                winner=g,extra
                selected=code
    (root/'validation.c').write_text(selected)
    refit(*winner,full=True)
