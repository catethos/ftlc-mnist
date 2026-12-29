from pathlib import Path
import sys,subprocess,numpy as np
sys.path.insert(0,str(Path(__file__).resolve().parent.parent/'evolved'))
from evolve import fit,labels
def features(g):
    with open('x_train','rb') as f:
        raw=subprocess.check_output(['./mesh',*map(str,g)],stdin=f)
    x=np.frombuffer(raw,'f').reshape(-1,128)
    return x/np.maximum(np.linalg.norm(x,axis=1,keepdims=True),1e-9)
if __name__=='__main__':
    cases=[(0,0,0),(1,.4,5),(1,.8,5),(1,.6,8),(2,.25,0),(2,.5,0),(3,.35,0),(4,.35,0),(5,.3,0),(5,.5,0)]
    for g in cases:
        x=features(g)
        a=x[:50000]
        W=fit(a,labels[:50000],30,85)
        ok=(x@W).argmax(1)==labels
        print(*g,ok[:50000].sum(),ok[50000:].sum(),flush=True)
