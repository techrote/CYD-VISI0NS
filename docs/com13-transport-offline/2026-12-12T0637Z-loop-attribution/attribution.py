from dataclasses import dataclass
@dataclass(frozen=True)
class Loop:
    epoch:int
    n:int
    entry:int
    stamp:int
    sim_done:int
    present_done:int

def decompose(rows):
    out=[]
    for prev,cur in zip(rows,rows[1:]):
        if prev.epoch!=cur.epoch or cur.n!=prev.n+1:raise ValueError('epoch or adjacency gap')
        if not prev.entry<=prev.stamp<=prev.sim_done<=prev.present_done<=cur.entry<=cur.stamp:raise ValueError('timestamp order')
        a=prev.sim_done-prev.stamp
        b=prev.present_done-prev.sim_done
        c=cur.entry-prev.present_done
        d=cur.stamp-cur.entry
        elapsed=cur.stamp-prev.stamp
        assert a+b+c+d==elapsed
        out.append((elapsed,a,b,c,d,max(0,elapsed-100000)))
    return out

early=[Loop(1,0,0,10_000,20_000,40_000),Loop(1,1,42_000,170_000,185_000,204_000)]
late=[Loop(1,0,0,10_000,128_000,148_000),Loop(1,1,150_000,170_000,185_000,204_000)]
good=[decompose(early)[0],decompose(late)[0]]
assert good[0][0]==good[1][0]==160000 and good[0][-1]==good[1][-1]==60000
assert good[0][4]>good[0][1] and good[1][1]>good[1][4]
for bad in [[early[0],Loop(2,1,42_000,170_000,185_000,204_000)],[early[0],Loop(1,2,42_000,170_000,185_000,204_000)],[early[0],Loop(1,1,38_000,170_000,185_000,204_000)]]:
    try:decompose(bad)
    except ValueError:pass
    else:raise AssertionError('bad attribution accepted')
print('fixture,elapsed_us,prior_sim_us,prior_present_us,prior_tail_us,current_ingress_us,clamped_us')
for k,v in zip(('late-ingress','prior-simulation'),good):print(k,*v,sep=',')
