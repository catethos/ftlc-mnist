from pathlib import Path
root=Path(__file__).resolve().parent
template=(root/'template.c').read_text()
def best(file,field):
    return max((root/file).read_text().splitlines(),key=lambda line:(int(line.split()[field]),-int(line.split()[0])))
_,_,_,a,b,s=best('refine.log',2).split(' ',5)
assert len(s)==171
wide=template.replace('29:64',a+':64').replace('11*fabs',b+'*fabs').replace('SEEDS',s)
mode,_,_,_,a,b,c,t=best('byte.log',3).split(' ',7)
assert mode=='1' and c=='0' and len(t)==57
small=template[:template.index('F(i,57)')]+'''F(i,57){unsigned long long r=1;F(k,10)r*=s[i];F(j,10)S[j]-=(long long)(r*=s[i])*b[i];}
F(j,10)if(S[j]>S[d])d=j;return d;}
'''
small=small.replace('29:64',a+':64').replace('11*fabs',b+'*fabs').replace('SEEDS',t)
for file,code in [('classifier.c',wide),('byte.c',small)]:
    assert len(code.encode('ascii'))<1000
    (root/file).write_text(code)
    print(file,len(code))
print('seed triplets changed during refinement:',sum(s[i:i+3]!= (root/'refine.log').read_text().splitlines()[0].split(' ',5)[5][i:i+3] for i in range(0,171,3)))
