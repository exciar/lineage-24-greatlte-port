import struct,sys
def boxes(d,a,b):
    while a+8<=b:
        n,t=struct.unpack_from(">I4s",d,a); h=8
        if n==1: n,=struct.unpack_from(">Q",d,a+8); h=16
        if n<8: break
        yield t.decode("latin1"),a+h,min(a+n,b); a+=n
def f(d,p,a,b):
    r=[(a,b)]
    for t in p.split("/"): r=[(x,y) for (q,w) in r for (tt,x,y) in boxes(d,q,w) if tt==t]
    return r
for fn in sys.argv[1:]:
    d=open(fn,"rb").read(); out=[]
    for a,b in f(d,"moov/trak",0,len(d)):
        ts=struct.unpack_from(">I",d,f(d,"mdia/mdhd",a,b)[0][0]+12)[0]; hd=d[f(d,"mdia/hdlr",a,b)[0][0]+8:][:4].decode(); s=f(d,"mdia/minf/stbl/stts",a,b)[0][0]; n,=struct.unpack_from(">I",d,s+4); L=[]
        for i in range(n): c,v=struct.unpack_from(">II",d,s+8+8*i); L+=[v*1000/ts]*c
        out.append("%s %d frames %.2f s, max gap %.0f ms"%(hd,len(L),sum(L)/1000,max(L or [0])))
    print(fn.split("/")[-1],len(d)//1024,"KB |"," | ".join(out) or "NOT FINISHED")
