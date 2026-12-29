from search import *
from emit import emit,budget
from itertools import product
def book(n):
    codes=np.array(list(product([i for i in range(32,127) if i not in (34,92)],repeat=n)),dtype='B')
    r=codes.astype('I')@np.array([65536,256,1][-n:],'I')
    d=np.empty((len(r),10),'f')
    for j in range(10):
        r*=1664525
        d[:,j]=r.view('i')/2**31
    d-=d.mean(1,keepdims=True)
    d*=(codes[:,-1:]-31)/95
    return codes,d,(d**2).sum(1)
books=[book(2),book(3)]
row=min((root/'search.log').read_text().splitlines(),key=lambda r:float(r.split()[-1])).split()
winner=(*map(int,row[1:4]),float(row[4]))
count=budget(winner)
print('selected',winner,count,flush=True)

def train(g,name,full=False):
    n=60000 if full else 50000
    x=features(g)
    a=np.concatenate([x[:n],features(g,50000,'warped')])
    y=np.concatenate([labels[:n],labels[:50000]])
    T=fit(a,y,30,130)
    scores=a@T
    scores.sort(axis=1)
    weight=np.exp(-.45*(scores[:,-1]-scores[:,-2]))
    weight/=weight.mean()
    C=(a.T@(a*weight[:,None])).astype('d')/2
    best=float('inf')
    for reg in [.15,.3,.45,.7]:
        for scale in [2.4,2.6,2.9,3.2]:
            B=np.linalg.inv(C+np.eye(128)*reg)
            W=B@C@T
            W=(W/(scale*W.std())).astype('f')
            seeds=['']*128
            for h in np.argsort(-C.diagonal()):
                codes,d,q=books[int(h<count)]
                idx=(q-d@(2*W[h])).argmin()
                seeds[h]=codes[idx].tobytes().decode()
                W+=np.outer(B[:,h]/B[h,h],d[idx]-W[h])
                B-=np.outer(B[:,h],B[h])/B[h,h]
            z=(a@W)*90
            z-=z.max(1,keepdims=True)
            loss=float((np.log(np.exp(z).sum(1))-z[np.arange(len(y)),y]).mean())
            if loss<best:
                best=loss
                final=W.copy()
                encoded=''.join(seeds[::-1])
    if not full:
        for title,w in [('float',T),('compact',final)]:
            ok=(x[n:]@w).argmax(1)==labels[n:]
            print(name,title,ok.sum(),flush=True)
    code=emit(g,count,encoded)
    assert len(code.encode())<1000
    (root/(name+'.c')).write_text(code)
    print(name,len(code),flush=True)
for g,name in [((1,0,0,0),'regular'),((1,0,0,winner[3]),'ink'),(winner,'validation')]:
    train(g,name)
train(winner,'classifier',True)
