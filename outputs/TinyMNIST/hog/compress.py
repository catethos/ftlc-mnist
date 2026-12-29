"""Quantize fitted columns with error compensation for correlated features."""
import numpy as np
from itertools import product
codes=np.array(list(product([i for i in range(32,127) if i not in (34,92)],repeat=3)),dtype='B')
r=codes.astype('I')@np.array([65536,256,1],'I')
D=np.empty((len(r),10),'f')
for j in range(10):
    r*=1664525
    D[:,j]=r.view('i')/2**31
D-=D.mean(1,keepdims=True)
D*=(codes[:,:1]-31)/95
q=(D**2).sum(1)
y=np.fromfile('y_train','B')
from learn import load
import sys
for file in sys.argv[1:]:
 x=load(file)
 C=(x[:50000].T@x[:50000]).astype('d')
 for base in [1,30]:
    teacher=np.load(file+'_'+str(base)+'.npy')
    for reg in [1,5,15]:
        H=np.linalg.inv(C+np.eye(128)*reg)
        T=H@C@teacher
        for scale in [2.3,3.0]:
            W=(T/(scale*T.std())).astype('f')
            B=H.copy()
            ids=np.zeros(128,int)
            for h in np.argsort(-C.diagonal()):
                ids[h]=(q-D@(2*W[h])).argmin()
                W+=np.outer(B[:,h]/B[h,h],D[ids[h]]-W[h])
                B-=np.outer(B[:,h],B[h])/B[h,h]
            correct=(x@D[ids]).argmax(1)==y
            print(file,correct[:50000].sum(),correct[50000:].sum(),base,reg,scale,codes[ids].tobytes().decode(),flush=True)
