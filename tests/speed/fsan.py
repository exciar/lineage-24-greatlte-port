import sys,glob,statistics as st
for f in sorted(glob.glob(sys.argv[1]+'/fs.*')):
    L=open(f,encoding='utf-8',errors='ignore').read().split('\n'); H=None; R=[]
    for l in L:
        if l.startswith('Flags,'): H=l.strip().strip(',').split(',')
        elif H and l[:1].isdigit() and l.count(',')>10:
            v=l.strip().strip(',').split(',')
            if len(v)>=len(H): R.append(dict(zip(H,map(int,v))))
    R=[r for r in R if r['Flags']==0 and r['FrameCompleted']>0]
    if f.endswith('4.base'): print(','.join(H or []))
    if len(R)<8: print(f[-6:],'too few',len(R)); continue
    def seg(a,b): 
        x=sorted((r[b]-r[a])/1e6 for r in R if r.get(b,0)>0 and r.get(a,0)>0); return f'{x[len(x)//2]:5.1f}/{x[int(len(x)*.9)]:5.1f}' if x else '-'
    S=[('IntendedVsync','Vsync'),('Vsync','HandleInputStart'),('HandleInputStart','PerformTraversalsStart'),('PerformTraversalsStart','DrawStart'),('DrawStart','SyncQueued'),('SyncQueued','SyncStart'),('SyncStart','IssueDrawCommandsStart'),('IssueDrawCommandsStart','SwapBuffers'),('SwapBuffers','FrameCompleted'),('SwapBuffers','SwapBuffersCompleted'),('SwapBuffers','GpuCompleted'),('IntendedVsync','FrameCompleted')]
    print(f.split('fs.')[-1],len(R),'frames; median/90 % ms')
    for a,b in S:
        if a in R[0] and b in R[0]: print(f'   {a:>24} -> {b:22} {seg(a,b)}')
    for k in ('DequeueBufferDuration','QueueBufferDuration'):
        if k in R[0]: x=sorted(r[k]/1e6 for r in R); print(f'   {k:26} {x[len(x)//2]:5.1f}/{x[int(len(x)*.9)]:5.1f}')
    t=sorted(r['IntendedVsync'] for r in R); d=[(b-a)/16.67e6 for a,b in zip(t,t[1:])]; print('   gaps in frames:',{k:sum(1 for x in d if round(x)==k) for k in (1,2,3,4)})
