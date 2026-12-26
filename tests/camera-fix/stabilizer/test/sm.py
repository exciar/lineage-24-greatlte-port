import numpy as np
K=np.loadtxt("k8.txt"); old=np.loadtxt("est.txt")[:,4:]; mv=np.c_[K[:,5]/1.12,K[:,6]/1.12]; okold=old[:,1]>0
out=np.vstack([[0,0],np.cumsum(mv,0)]); n=len(out)       # the path that the finished clip really has
def margin(z): return np.array([(z-1)/2/z*.9*1920,(z-1)/2/z*.9*1080])
def gauss(path,i,M,sb=15.,back=45):
    a=max(0,i-back); d=np.arange(a,i+1)-i; q=np.exp(-.5*(d/sb)**2); t=(q[:,None]*path[a:i+1]).sum(0)/q.sum()-path[i]; return M*np.tanh(t/M)
# undo what the old stabilizer did: find the raw path whose stabilized version is `out` (a failed frame counted as no movement)
M=margin(1.15); z=1.15; raw=np.zeros((n,2)); meas=np.zeros((n,2)); c=np.zeros((n,2))
for i in range(1,n):
    lo=out[i]/z; r=raw[i-1].copy()
    for _ in range(60):
        meas[i]=meas[i-1]+((r-raw[i-1]) if okold[i-1] else 0); c[i]=gauss(meas,i,M); e=lo-(r+c[i]); r=r+.7*e
        if abs(e).max()<1e-3: break
    raw[i]=r
def hp(p,f):
    s=30/(2*np.pi*f); r=int(3*s); k=np.exp(-.5*(np.arange(-r,r+1)/s)**2); k/=k.sum(); return p-np.stack([np.convolve(np.pad(p[:,j],r,"reflect",reflect_type="odd"),k,"valid") for j in(0,1)],1)
def score(nm,p,c=None,M=None):
    a=hp(p,.7)[15:-15]; b=hp(p,2)[15:-15]; j=np.diff(p,2,axis=0)[15:-15]; s="%-34s sway %.1f %.1f  shake %.2f %.2f  jerk %.2f %.2f"%(nm,*a.std(0),*b.std(0),*j.std(0))
    if c is not None: s+="  over 80%% of the margin %.0f%%"%((abs(c)>.8*M).any(1).mean()*100)
    print(s)
def g(sb,back): return lambda P,M:np.array([gauss(P,i,M,sb,back) for i in range(len(P))])
def adapt(slow,fast,pw,order=2):
    # follows slowly, faster the closer the picture gets to its margin
    def f(P,M):
        s=P[0].copy(); v=np.zeros(2); C=np.zeros_like(P); s2=s.copy()
        for i in range(len(P)):
            u=np.minimum(1,abs(s2-P[i])/M)**pw; a=slow+(fast-slow)*u
            s=s+a*(P[i]-s); s2=s2+a*(s-s2) if order==2 else s; C[i]=np.clip(s2-P[i],-M,M); 
        return C
    return f
def run(tag,P,flags=None):
    print("---",tag); score("raw camera path",P)
    for z in(1.15,1.2):
        M=margin(z)
        for nm,f in(("old filter",g(15,45)),("longer 25",g(25,75)),("longer 40",g(40,110)),("adaptive .04-.3^2",adapt(.04,.3,2)),("adaptive .06-.4^2",adapt(.06,.4,2)),("adaptive .06-.4^3",adapt(.06,.4,3)),("adaptive .08-.5^3",adapt(.08,.5,3)),("adaptive1 .03-.3^2",adapt(.03,.3,2,1)),("adaptive1 .04-.3^3",adapt(.04,.3,3,1))):
            C=f(P,M); score("%.2f %s"%(z,nm),P+C,C,M)
if __name__=="__main__":
    score("your clip as recorded",out/1.15); np.save("raw.npy",raw)
    run("your walk, path before stabilizing",raw)
    t=np.arange(n)/30; w=np.c_[25*np.sin(6.28*t)+6*np.sin(6.28*2.1*t+1),22*abs(np.sin(6.28*t))+8*np.sin(6.28*1.4*t)]; pan=np.c_[np.interp(t,[0,4,6,9,10,16],[0,0,900,900,0,0]),0*t]; run("made-up walk with two pans",w+pan)
