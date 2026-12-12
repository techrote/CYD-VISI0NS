import csv,json,re
def read(p):return {int(r['id']):r for r in csv.DictReader(open(p))}
a,b=read('scenes.csv'),read('unpiped.csv')
done={17,104,105,133,135}
done.update(map(int,re.findall(r'fx(\d+)-',open('tested.txt').read())))
pairs=[]
for i,r in a.items():
 if i not in b or i in done:continue
 x,y=int(r['interval_p95_us']),int(b[i]['interval_p95_us'])
 pairs.append(dict(id=i,name=r['name'],p95_40_pipe_us=x,p95_40_unpiped_us=y,pipe_advantage_us=y-x))
pairs.sort(key=lambda p:(-p['pipe_advantage_us'],p['id']))
assert pairs[0]['id']==106 and pairs[1]['id']==118
print(json.dumps({'excluded_ids':sorted(done),'eligible':len(pairs),'lead':next(p for p in pairs if p['id']==115),'high_historical_pipeline_advantage':pairs[:5],'low':pairs[-3:]},indent=2))
