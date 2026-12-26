import numpy as np
from sm import hp
for s in(0,1):
    R=[]
    for p in(0,120,240,360): R.append(np.loadtxt("e%d.%d.txt"%(s,p)))
    print("your clip itself" if s==0 else "your clip with walking shake added","| rejected old %d new %d of %d"%(sum((r[:,1]==0).sum() for r in R),sum((r[:,2]==0).sum() for r in R),sum(map(len,R))))
    for nm,k in(("before",6),("old",9),("new",12)):
        v=[]
        for r in R:
            z=1 if k==6 else 1.15; p=np.cumsum(r[15:,k:k+2]/z,0); t=np.cumsum(r[15:,k+2])[:,None]*57.3
            v.append([*hp(p,.7).std(0)**2,*hp(p,2).std(0)**2,*np.diff(r[15:,k:k+2]/z,axis=0).std(0)**2,hp(np.c_[t,t],.7).std()**2])
        print("  %-7s sway %5.1f %5.1f  shake %5.2f %5.2f  jerk %5.2f %5.2f px  turn %.2f deg"%(nm,*np.sqrt(np.mean(v,0))))
