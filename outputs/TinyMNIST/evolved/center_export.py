from export import root,render

def ranked():
    lines=[l.split() for l in (root/'center.log').read_text().splitlines()]
    pool=sorted(lines,key=lambda l:float(l[2])+.65*int(l[1]))
    results=[]
    for line in (root/'centered.log').read_text().splitlines():
        idx,reg,scale,first,last,train,seeds=line.split(' ',6)
        g=pool[int(idx)][3:]
        src=centered(g,seeds)
        results.append((int(first)+int(last),int(train),len(src),g,reg,scale,src))
    return sorted(results,reverse=True)

def centered(g,seeds):
    src=render(4,g,seeds)
    src=src.replace('i/28-14)-','i/28-Y/m)-X/m+').replace('fabs(i/28-','fabs(i/28-Y/m+')
    if len(src)>=1000:src=src.replace('if(x||y)','')
    if len(src)>=1000:src=src.replace('k%8*.78539816','k*.78539816')
    return src
if __name__=='__main__':
    for row in ranked()[:5]:print(*row[:-1])
    # Rebuild the final classifier directly from the lowest training-loss record.
    record=min((root/'refit.log').read_text().splitlines(),key=lambda s:float(s.split()[2]))
    code=centered(ranked()[0][3],record.split(' ',3)[3])
    assert code.encode('ascii')==(root/'classifier.c').read_bytes()
