import csv, glob, json, statistics
timeline=None
matrix={}
for fn in sorted(glob.glob('pr*-c*.csv')):
    rows=list(csv.DictReader(open(fn)))
    assert len(rows)==96
    for mode in ('serial','two-host-threads'):
        group=[r for r in rows if r['worker']==mode]
        assert len(group)==48
        assert all(r['scene']=='vault-kinetic-machina' and r['preset']==r['palette']=='0' and r['seed']=='1447842891' and r['rows']=='8' and r['warmup']=='30' and r['submissions']=='30' and r['exact']=='1' and r['generated_pixels']==r['transmitted_pixels']=='76800' for r in group)
        witness=[(int(r['simulation_step']),r['state_hash'],r['frame_hash']) for r in group]
        assert [x[0] for x in witness]==list(range(31,79))
        if timeline is None: timeline=witness
        assert timeline==witness
        matrix[fn[:-4]+'/'+mode]={k:statistics.median(int(r[k]) for r in group) for k in ('simulation_us','present_us','raster_us','join_us')}
print(json.dumps({'host_only':True,'matched_groups':len(matrix),'matched_ticks_per_group':len(timeline),'final':[str(x) for x in timeline[-1]],'median_us':matrix},indent=2))
