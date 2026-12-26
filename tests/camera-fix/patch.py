"""patch.py original slot.bin caves.bin output : patch Samsung's libexynoscamera3.so (Galaxy Note8). See README.md"""
import sys,hashlib,struct
src,slot,caves,dst=sys.argv[1:5]; d=bytearray(open(src,"rb").read())
assert hashlib.sha256(d).hexdigest().startswith("4149f431326e9b22"),"not the original library"
ph,=struct.unpack_from("<I",d,28); n,=struct.unpack_from("<H",d,44); seg=[struct.unpack_from("<8I",d,ph+32*i) for i in range(n)]
def off(v): return next(v-s[2]+s[1] for s in seg if s[0]==1 and s[2]<=v<s[2]+s[4])
def put(v,old,new):  # old: the bytes expected there, as hex
    o=off(v); old=bytes.fromhex(old); assert d[o:o+len(old)]==old,(hex(v),d[o:o+len(old)].hex()); d[o:o+len(new)]=new
def br(at,to,op):  # Thumb-2 branch: op 0xd000 = bl, 0x9000 = b.w
    x=to-(at+4); s=(x>>24)&1; i1=(x>>23)&1; i2=(x>>22)&1
    return struct.pack("<HH",0xf000|s<<10|(x>>12)&0x3ff,op|(1-(i1^s))<<13|(1-(i2^s))<<11|(x>>1)&0x7ff)
# 1. ServiceExynosCameraBufferManager::getIndexByHandle -> slot.c, with the two additions of caves.S behind it
F,SIZE=0x766bc,292; c=bytearray(open(slot,"rb").read()); c+=b"\0"*(-len(c)%4); base=F+len(c); k=bytearray(open(caves,"rb").read())
for n,to in (1,0x99824),(2,0x99776),(3,0x997b4):
    m=struct.pack("<HH",0xf7f0,0xa000|n); assert k.count(m)==1; i=k.index(m); k[i:i+4]=br(base+i,to,0x9000)
VT=0xe3d50  # class table of ExynosCamera3Stream
i=k.index(struct.pack("<I",0x5ab1e000)); notify=next(j for j in range(0,len(k),4) if k[j+2:j+4]==b"\x7a\x44"); struct.pack_into("<I",k,i,(VT-(base+notify+2+4))&0xffffffff)
c+=k; assert len(c)<=SIZE; put(F,"2de9f043",c+b"\x00\xbf"*((SIZE-len(c))//2))
# 2. give every buffer back on flush, 3. ignore deleted streams at closing
put(0x99772,"feb11998",br(0x99772,base,0x9000)); put(0x84b3e,"4a6a31469047",br(0x84b3e,base+notify,0xd000)+b"\x00\xbf")
# 4. offer 3840x2160 instead of 2880x2160 (which no app uses) so that 4K video can be recorded
put(0xfc508+7*12,struct.pack("<iii",2880,2160,1).hex(),struct.pack("<iii",3840,2160,0))
open(dst,"wb").write(d); print("code",len(c),"of",SIZE,"sha256",hashlib.sha256(d).hexdigest())
