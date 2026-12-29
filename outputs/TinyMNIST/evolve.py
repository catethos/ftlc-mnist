"""Tree GP. Run in the data directory, passing the FTLC executable."""
from pathlib import Path
import random, subprocess, sys

src = Path(__file__).resolve().parent
rng = random.Random(42)
views = 'raw blur sharp root square wide narrow tall shortdigit deskew halfskew center dilate erode'.split()
ops = ['+', '+', '-', 'min', 'max', 'mix']

def generate(depth):
    if not depth or rng.random() < .28:
        return rng.choice(views)
    return rng.choice(ops), generate(depth-1), generate(depth-1)

def nodes(t):
    yield t
    if isinstance(t, tuple):
        yield from nodes(t[1])
        yield from nodes(t[2])

def replace(t, index, new):
    if index == 0:
        return new
    op, a, b = t
    size = len(list(nodes(a)))
    if index <= size:
        return op, replace(a, index-1, new), b
    return op, a, replace(b, index-1-size, new)

def emit(t):
    if isinstance(t, str):
        return f'z[{t}][d]'
    op, a, b = t
    a, b = emit(a), emit(b)
    if op in ('min','max'):
        return f'std::{op}({a},{b})'
    if op == 'mix':
        return f'(0.5f*({a}+{b}))'
    return f'({a}{op}{b})'

def evaluate(trees, start):
    code = ['#include "fitness.hpp"']
    for i,t in enumerate(trees):
        code.append(f'float f{i}(const Row& z,int d){{return {emit(t)};}}')
    code.append('Program p[]={' + ','.join(f'f{i}' for i in range(len(trees))) + '};')
    code.append(f'int main(){{return run(p,{len(trees)},{start});}}')
    Path('batch.cpp').write_text('\n'.join(code))
    subprocess.run([sys.argv[1], '-O3','-I',src,'batch.cpp','-o','batch'],check=True)
    lines = subprocess.check_output(['./batch'],text=True).splitlines()
    return [(int(n),float(loss),len(list(nodes(t))),t)
            for t,line in zip(trees,lines,strict=True) for n,loss in [line.split()]]

archive = {}
pop = dict.fromkeys(views)
for gen in range(20):
    while len(pop)<96:
        if not gen or rng.random()<.15:
            child = generate(4)
        else:
            parent = rng.choice(elite)
            donor = rng.choice(list(nodes(rng.choice(elite)))) if rng.random()<.5 else generate(2)
            child = replace(parent,rng.randrange(len(list(nodes(parent)))),donor)
        if len(list(nodes(child)))<=31 and child not in archive:
            pop[child] = None
    for row in evaluate(pop,0):
        archive[row[3]]=row
    ranked = sorted(archive.values(),key=lambda r:(-r[0]+0.15*r[2],r[1]))
    elite = [r[3] for r in ranked[:24]]
    print(gen,len(archive),ranked[0],flush=True)
    pop = {}

finalists = list(dict.fromkeys(views+elite))
scores = evaluate(finalists,10000)
for row in scores:
    print('validation',row)
winner = min(scores,key=lambda r:(-r[0],r[2],r[1]))[3]
used = [v for v in views if v in list(nodes(winner))]
print('selected',winner)
Path('winner.hpp').write_text('#pragma once\n#include "views.hpp"\n#include <algorithm>\n'
    +'constexpr int used[] = {'+', '.join(used)+'};\n'
    +'inline float evolved(const float z[][10],int d) {\n    return '+emit(winner)+';\n}\n')
