from dataclasses import dataclass
MASK=(1<<32)-1
@dataclass(frozen=True)
class Stamp:
    epoch:int
    seq:int
    tick:int
    us:int
    slot:int
    kind:str

def audit(records,*,epoch,first,n,offered,dropped,start_tick,readback,ref):
    if offered!=n or dropped or n<3 or readback!=ref:return ('invalid-coverage-or-image',None)
    # Never combine a late callback from an older sample window.
    if any(x.epoch!=epoch for x in records):return ('stale-epoch',None)
    bins={}
    for x in records:
        k=(x.seq-first)&MASK
        if k>=n or x.tick!=(start_tick+k)&MASK:return ('stale-phase',None)
        if x.kind not in ('submit','complete') or x.slot not in (0,1):return ('malformed',None)
        b=bins.setdefault(k,{})
        if x.kind in b:return ('duplicate',None)
        b[x.kind]=x
    if len(bins)!=n or any(set(x)!=set(('submit','complete')) for x in bins.values()):return ('missing-pair',None)
    p=[(bins[i]['submit'],bins[i]['complete']) for i in range(n)]
    if any(a.slot!=b.slot or b.us<a.us for a,b in p):return ('mispaired',None)
    # Last-strip completion from frame i must precede next last-strip submission.
    # This does not forbid overlap with CPU work on that next frame.
    if any(b.us>c.us for (_,b),(c,_) in zip(p,p[1:])):return ('fence-overlap',None)
    intervals=[b.us-a.us for a,b in zip([j[1] for j in p],[j[1] for j in p][1:])]
    return ('complete', sorted(intervals)[(95*len(intervals)+99)//100-1])

def fixture():
    e=3; first=MASK-2; start=MASK-1; out=[]
    for k in range(120):
        seq=(first+k)&MASK;t=(start+k)&MASK;u=1000+k*15410
        out+=[Stamp(e,seq,t,u,k%2,'submit'),Stamp(e,seq,t,u+1024,k%2,'complete')]
    return out

def run():
    from dataclasses import replace
    a=fixture()
    k=dict(epoch=3,first=MASK-2,n=120,offered=120,dropped=0,start_tick=MASK-1,readback='53a5f76f',ref='53a5f76f')
    tests=[('normal',a,{},'complete'),('out of arrival order',a[::-1],{},'complete'),
      ('drop',a,{'dropped':1},'invalid-coverage-or-image'),('wrong hash',a,{'readback':'deadbeef'},'invalid-coverage-or-image'),
      ('wrong offered',a,{'offered':119},'invalid-coverage-or-image'),('missing complete',a[:-1],{},'missing-pair'),
      ('duplicate completion',a+[a[-1]],{},'duplicate'),('stale epoch',a[:-1]+[replace(a[-1],epoch=2)],{},'stale-epoch'),
      ('stale phase',a[:-1]+[replace(a[-1],tick=0)],{},'stale-phase'),
      ('wrong slot',a[:-1]+[replace(a[-1],slot=1-a[-1].slot)],{},'mispaired'),
      ('future timestamp overlaps fence',a[:1]+[replace(a[1],us=a[2].us+1)]+a[2:],{},'fence-overlap')]
    for title,src,opts,want in tests:
        got,p95=audit(src,**(k|opts));assert got==want,(title,got,want)
        if want=='complete':assert p95==15410
        else:assert p95 is None
        print(title+','+got+','+('' if p95 is None else str(p95)))
if __name__=='__main__':run()
