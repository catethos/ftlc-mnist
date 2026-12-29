import numpy as np
y=np.fromfile('y_train','B')
Y=np.eye(10,dtype='f')[y]
def fit(x):
 a=x[:50000]
 w,v=np.linalg.eigh(a.T@a/50000)
 z=x@(v/np.sqrt(w.clip(1e-6)))
 theta=np.zeros((57,10),'f')
 prev=theta
 for i in range(101):
    u=theta+(theta-prev)*(i/(i+3))
    l=z[:50000]@u
    l-=l.max(1,keepdims=True)
    l=np.exp(l)
    l/=l.sum(1,keepdims=True)
    prev,theta=theta,u-z[:50000].T@(l-Y[:50000])*.0001-u*.0001
 print((z@theta).argmax(1).reshape(6,-1).__eq__(y.reshape(6,-1)).mean(1),flush=True)
 return v/np.sqrt(w.clip(1e-6))@theta
if __name__=='__main__':
 for mode in [1,3,4]:
    a=np.fromfile(f'joint{mode}.bin','f').reshape(-1,4,57)
    x=a[:,0]+.45*a[:,1]+.17*a[:,2]
    x/=np.linalg.norm(x,axis=1,keepdims=True)
    np.save(f'fit{mode}',fit(x))
