import re,bisect,collections
P=re.compile(r'^\s*(.{1,16})-(\d+)\s+\(?\s*([\d-]+)?\)?\s*\[(\d+)\]\s+\S+\s+([\d.]+): (\w+): (.*)$')
st=[];com=[];fen=[];hv=[];comp=[];pres=[]
for l in open('tr.txt',encoding='utf-8',errors='ignore'):
    m=P.match(l)
    if not m: continue
    t=float(m[5])*1000; a=m[7].strip()
    if m[6]=='sync_timeline' and 'decon0' in a: fen.append(t)
    if m[6]!='tracing_mark_write': continue
    if 'HW_VSYNC_0|' in a: hv.append(t)
    if m[2]!='4919': continue
    if a.startswith('B|'): st.append((a.split('|',2)[2],t))
    elif a.startswith('E') and st:
        n,b=st.pop()
        if re.match(r'commit \d',n): com.append((b,t))
        elif re.match(r'composite \d',n): comp.append((b,t))
        elif n=='HwcPresentDisplay': pres.append((b,t))
cs=[b for b,_ in comp]; r=collections.Counter(); lag=[]; busy=[]
for i,(b,e) in enumerate(com):
    nxt=com[i+1][0] if i+1<len(com) else e+16
    j=bisect.bisect_left(cs,b); done=j<len(cs) and cs[j]<min(nxt,b+16)
    k=bisect.bisect_right(fen,b); after=fen[k]-b if k<len(fen) else 99
    late='fence 0-3 ms after start' if after<3 else 'no fence near'
    r[('drawn' if done else 'SKIPPED',late)]+=1
    if not done and after<3: lag.append(after)
    if done:
        v=bisect.bisect_right(hv,b)-1
        if v>=0: busy.append(comp[j][1]-hv[v])
for k,v in sorted(r.items()): print(k,v)
q=lambda v:[round(sorted(v)[int((len(v)-1)*p)],2) for p in (0,.1,.5,.9,.99,1)] if v else None
print('skipped: fence came after start by ms (min,10,50,90,99,max):',q(lag)); print('composite finished, ms after refresh:',q(busy))
