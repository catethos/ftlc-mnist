"""Sparse linear genetic programming over local feature primitives."""
import random, sys
import numpy as np
from build import terms, specialize, here

y = np.fromfile('y_train','B')[:30000]
for mode in map(int,sys.argv[1:]):
    if mode==2: y = np.fromfile("y_train","B")[30000:]
    rng = random.Random(42)
    data = np.fromfile(f'basis{mode}.bin','f').reshape(len(terms),30000,10)
    def score(program, sl):
        z = data[0,sl].copy()
        for i,c in program:
            z += (c/64)*data[i,sl]
        return int((z.argmin(1)==y[sl]).sum())
    def mutate(p):
        genes = dict(p)
        h = rng.randrange(1,len(terms))
        if genes and rng.random()<.5:
            h = rng.choice(list(genes))
        if h not in genes and len(genes)==3:
            del genes[rng.choice(list(genes))]
        genes[h] = genes.get(h,0)+rng.choice([-1,1])*rng.choice([1,2,4,8,16,32,64])
        return tuple(sorted((i,c) for i,c in genes.items() if c))
    def crossover(a,b):
        pool = list(a+b)
        rng.shuffle(pool)
        return tuple(sorted(dict(pool[:rng.randint(1,3)]).items()))
    archive = {():score((),slice(20000))}
    print('control',mode,archive[()],score((),slice(20000,None)),flush=True)
    elite = [()]
    for gen in range(30):
        target = len(archive)+100
        while len(archive)<target:
            p = rng.choice(elite)
            if rng.random()<.4:
                p = crossover(p,rng.choice(elite))
            p = mutate(p)
            if p not in archive:
                archive[p] = score(p,slice(20000))
        elite = sorted(archive,key=lambda p:archive[p]-2*len(p),reverse=True)[:32]
        print(gen,archive[elite[0]],elite[0],flush=True)
    finalists = set(elite+[()])
    for k in (1,2,3):
        finalists.update(sorted((p for p in archive if len(p)==k),key=archive.get,reverse=True)[:8])
    rows = sorted((score(p,slice(20000,None)),-len(p),p) for p in finalists)
    for n,_,p in rows:
        print('validation',n,p)
    winner = rows[-1][-1]
    expr = terms[0]+''.join(f'{c/64:+g}*({terms[i]})' for i,c in winner)
    print('winner',mode,rows[-1][0],expr,flush=True)
    (here/f'model{mode}.hpp').write_text(specialize(expr,mode))
    if mode==2: (here/'control.hpp').write_text(specialize(terms[0],2))
