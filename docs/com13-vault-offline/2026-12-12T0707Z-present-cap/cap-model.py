import csv,sys
DT=16667
LIMIT=100000
def run(cap, intervals):
    now=present=acc=steps=drops=clamp=frames=early=0
    for elapsed in intervals:
        now+=elapsed;acc+=min(elapsed,LIMIT);clamp+=max(0,elapsed-LIMIT)
        if cap and now-present<1000000//cap:
            early+=1;continue
        n=min(4,acc//DT);steps+=n;acc-=n*DT
        drops+=acc//DT;acc%=DT
        frames+=1;present=now
    assert now==(steps+drops)*DT+clamp+acc
    return frames,early,steps,drops,clamp,acc
test=lambda cap:run(cap,[1000]*12000)
assert test(0)[3]==test(20)[3]==0 and test(15)[3]>0
assert test(10)[0]==120 and test(10)[3]==239 and test(10)[4]==0
assert run(0,[160000]*75)[3]>0 and run(0,[160000]*75)[4]>0
w=csv.writer(sys.stdout)
w.writerow(('workload','cap','presents','capped_returns','executed_steps','dropped_steps','clamped_us','carry_us'))
for cap in (0,10,12,15,20,30):
 w.writerow(('12s_at_1ms',cap,*test(cap)))
for cap in (0,20):w.writerow(('12s_at_160ms',cap,*run(cap,[160000]*75)))
