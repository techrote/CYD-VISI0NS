def replay(intervals):
    acc=completed=discarded=clamped=0
    for elapsed in intervals:
        acc+=min(100_000,elapsed)
        clamped+=max(0,elapsed-100_000)
        n=min(4,acc//16_667)
        completed+=n
        acc-=n*16_667
        discarded+=acc//16_667
        acc%=16_667
    assert sum(intervals)==(completed+discarded)*16_667+clamped+acc
    return completed,discarded,clamped,acc

case=[('steady', [16_667]*60),('only clamp difference', [100_000]*60),('more raw delay, same reported drops', [160_000]*60),('serial-heavy outlier', [30_000]*30+[260_000]),('same total wall, smaller iterations',[40_000]*29)]
assert replay(case[0][1])==(60,0,0,0)
assert replay(case[1][1])[1]==replay(case[2][1])[1]
assert replay(case[1][1])[2]!=replay(case[2][1])[2]
assert sum(case[3][1])==sum(case[4][1])
assert replay(case[3][1])!=replay(case[4][1])
for n,i in case:print(n,sum(i),*replay(i),sep=',')
