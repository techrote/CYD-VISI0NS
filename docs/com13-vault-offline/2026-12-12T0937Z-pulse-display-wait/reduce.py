import json,statistics as s,sys,copy
def eval(x):
  assert x['complete'] and x['restored'] and x['nvs_unchanged']
  nms=x['fields']; table={}
  for w in x['windows']:
    a=w['begin']; assert a['strip_rows']==8 and a['transport']=='stream' and a['cap_fps']==0
    assert len(w['raw'])==48 and w['hashes']==['c687187c1b83b212','a8d568deb3e6454d'] and w['external_commands']==0
    D=[dict(zip(nms,r)) for r in w['raw']]; assert [r['i'] for r in D]==list(range(48))
    table[w['parallel'],w['compute']]={k:s.median(r[k] for r in D) for k in ('raster_us','present_us','wait_us','interval_us')}
    table[w['parallel'],w['compute']]['raster_plus_wait_diagnostic']=s.median(r['raster_us']+r['wait_us'] for r in D)
  return table
d=json.load(open(sys.argv[1])); t=eval(d)
for c in (0,1):
  print(c,{k:t[1,c][k]-t[0,c][k] for k in t[0,c]})
for key,val in [('strip_rows',16),('transport','other')]:
  bad=copy.deepcopy(d);bad['windows'][0]['begin'][key]=val
  try: eval(bad)
  except AssertionError: print('rejected',key)
  else: raise RuntimeError('negative was accepted')
