import numpy as np,sys
y=np.fromfile('y_train','B')
Y=np.eye(10,dtype='f')[y[:50000]]
def load(file):
 x=np.fromfile(file,'f').reshape(60000,-1)
 return x/np.linalg.norm(x,axis=1,keepdims=True)
def fit(x,r):
 a=x[:50000]
 w,v=np.linalg.eigh(a.T@a)
 mat=v/np.sqrt(w.clip(0)+r)*224
 z=x@mat
 theta=np.zeros((x.shape[1],10),'f')
 prev=theta
 for i in range(85):
    u=theta+(theta-prev)*(i/(i+3))
    l=z[:50000]@u
    l-=l.max(1,keepdims=True)
    np.exp(l,out=l)
    l/=l.sum(1,keepdims=True)
    prev,theta=theta,u-z[:50000].T@(l-Y)*.00011-u*.00015
 W=mat@theta
 print(r,((x@W).argmax(1)==y).reshape(6,-1).mean(1),W.std(),flush=True)
 return W
if __name__=='__main__':
 for file in sys.argv[1:]:
    print(file,flush=True)
    x=load(file)
    for r in [1,30]:
        np.save(file+'_'+str(r),fit(x,r))
