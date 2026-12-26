import re,sys,collections as C
P=re.compile(r'^\s*(.{1,16})-(\d+)\s+\(?\s*([\d-]+)?\)?\s*\[(\d+)\]\s+\S+\s+([\d.]+): (\w+): (.*)$')
run={}; tot=C.Counter(); slices=C.defaultdict(list); cur=C.defaultdict(list); names={}; states={}; blocked=C.defaultdict(lambda:[0,0,0])
runacc=C.Counter(); last={}; waits=C.Counter()
t0=None
for l in open(sys.argv[1],encoding='utf-8',errors='ignore'):
    m=P.match(l)
    if not m: continue
    comm,tid,tg,cpu,t,ev,a=m.groups(); t=float(t)*1000; tid=int(tid); t0=t0 or t; t1=t
    if ev=='sched_switch':
        x=re.search(r'prev_comm=(.*?) prev_pid=(\d+) .*prev_state=(\S+) ==> next_comm=(.*?) next_pid=(\d+)',a)
        if not x: continue
        p,n=int(x[2]),int(x[5]); names[p]=x[1]; names[n]=x[4]
        if p in last: runacc[p]+=t-last.pop(p)
        last[n]=t
    elif ev=='tracing_mark_write':
        r=runacc[tid]+(t-last[tid] if tid in last else 0); names[tid]=comm.strip()
        if a[:2]=='B|': cur[tid].append((a.split('|',2)[2],t,r))
        elif a[:1]=='E' and cur[tid]:
            nm,b,rb=cur[tid].pop(); slices[(tid,re.sub(r'[\d#x]{2,}.*|0x\S+|- .*','',nm)[:46])].append((t-b,r-rb))
print(f'{(t1-t0)/1000:.1f} s'); 
want=sys.argv[2] if len(sys.argv)>2 else 'RenderThread|surfaceflinger|composer|RenderEngine'
print('busy threads (ms running):',[(names[k],k,round(v)) for k,v in runacc.most_common(16) if 'swapper' not in names[k]])
rows=[]
for (tid,n),v in slices.items():
    if re.search(want,names.get(tid,'')): rows.append((sum(x for x,_ in v),names[tid],tid,n,len(v),sum(r for _,r in v),sorted(x for x,_ in v)))
for s,c,tid,n,k,r,d in sorted(rows,reverse=True)[:44]: print(f'{c[:15]:15} {tid:6} {n:46} n={k:4} wall {s:7.0f} run {r:6.0f} med {d[len(d)//2]:5.1f} p90 {d[int(len(d)*.9)]:5.1f}')
