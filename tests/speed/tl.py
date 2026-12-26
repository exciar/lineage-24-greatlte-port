import re,sys
P=re.compile(r'^\s*(.{1,16})-(\d+)\s+\(?\s*([\d-]+)?\)?\s*\[(\d+)\]\s+\S+\s+([\d.]+): (\w+): (.*)$')
rt=int(sys.argv[2]); cur={}; ev=[]
W={rt:re.compile('^(DrawFrames|dequeueBuffer|waitForBufferRelease|Clear|flush commands|queueBuffer|eglSwap|Drawing )'),4919:re.compile('^(commit|composite|HwcPresentDisplay|latchBuffer|frameIsEarly|Backpressure|releaseBuffer)')}
cnt={}
for l in open(sys.argv[1],encoding='utf-8',errors='ignore'):
    m=P.match(l)
    if not m or m[6]!='tracing_mark_write': continue
    tid=int(m[2]); t=float(m[5])*1000; a=m[7]
    if a.startswith('C|'):
        n=a.split('|')
        if re.search(r'VSYNC|HW_VSYNC|BufferTX|QueuedBuffer|acquired|pending',n[2]) : ev.append((t,'C',n[2][-46:]+'='+n[3].strip()))
        continue
    if tid not in W: continue
    s=cur.setdefault(tid,[])
    if a.startswith('B|'): s.append((a.split('|',2)[2].strip(),t))
    elif a.startswith('E') and s:
        n,b=s.pop()
        if W[tid].match(n) and t-b>0.15: ev.append((b,'app' if tid==rt else '   SF',f'{n[:44]} {t-b:.1f}'))
ev.sort(); k=[i for i,e in enumerate(ev) if e[1]=='app' and e[2].startswith('DrawFrames')]
s=ev[k[len(k)//2]][0]
for t,w,x in ev:
    if s-2<=t<=s+130: print(f'{t-s:7.1f} {w:6} {x}')
