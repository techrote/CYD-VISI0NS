"""Flow evidence completeness, oracle comparison and report integrity; no serial."""
import hashlib,itertools,json,tempfile,unittest
from pathlib import Path
from capture import FLOW_RAW_TAGS,validate_flow_records
from flow_report import native_hashes,summarize
import test_oil_validation as oil_tests
HASHES=('3db6142e','e8d39a2e','6418ae66')
DYNAMIC_STATE='PASS,oil-flow-state,bytes=21183,allocation=model-transition-only,layout=dynamic_fields_v1,pointer_bytes=8,size_t_bytes=8,active_grid_bytes=19764,reserved_grid_bytes=19764'

def check(rows='8'):
 return ['BEGIN,FLOWCHECK']+['FLOW_CHECK_HASH,preset=%d,frame=17,rows=%s,fnv32=%s'%(i,rows,h) for i,h in enumerate(HASHES)]+['FLOWCHECK_RESULT,PASS,scope=hashes_require_native_comparison,state_bytes=20542','END,FLOWCHECK']
def frames(rows='8'):
 v=['BEGIN,FLOWFRAMES','FLOW_CONTEXT,width=320,height=240,rows='+rows+',presets=0:1:2,worker=0,samples=40,repetitions=3,clock=30_ticks_per_second,warmups=3,interval_scope=completion_including_yield,output=native_rgb565,strategy=pingpong']
 for preset,rep in itertools.product(('0','1','2'),('0','1','2')):
  for tag in sorted(FLOW_RAW_TAGS):
   n={'FLR':1000,'FLI':2000,'FLG':100,'FLA':200,'FLW':300}[tag]
   v.append('%s,flow,%s,%s,%s,40,%s'%(tag,preset,rows,rep,','.join([str(n)]*40)))
 return v+['FLOW_HEAP,integrity=1,free=210000,largest=110000,state_bytes=20542','END,FLOWFRAMES']
class FlowValidation(unittest.TestCase):
 def test_rows_and_complete_grid(self):
  for rows in ('4','8','16'):
   validate_flow_records('FLOWCHECK',check(rows));validate_flow_records('FLOWFRAMES',frames(rows))
 def test_check_missing_duplicate_bad_rows_and_heap(self):
  v=check()
  for bad in [v[:-1],v+[v[1]],[x.replace('rows=8','rows=7') for x in v],[x.replace('state_bytes=20542','state_bytes=0') for x in v],v[:2]+v[3:]]:
   with self.assertRaises(RuntimeError):validate_flow_records('FLOWCHECK',bad)
 def test_timing_grid_context_ownership(self):
  v=frames();i=next(i for i,x in enumerate(v) if x.startswith('FLR,'))
  for bad in [v[:i]+v[i+1:],v+[v[i]],v[:i]+[v[i].rsplit(',',1)[0]]+v[i+1:],['FLR,flow,0,8,0,1,1']+v]:
   with self.assertRaises(RuntimeError):validate_flow_records('FLOWFRAMES',bad)
  for old,new in [('worker=0','worker=1'),('samples=40','samples=1'),('integrity=1','integrity=0'),('largest=110000','largest=310000'),('FLI,flow,0,8,0,40,2000,','FLI,flow,0,8,0,40,1,')]:
   with self.subTest(old=old),self.assertRaises(RuntimeError):validate_flow_records('FLOWFRAMES',[x.replace(old,new) for x in v])
 def fixture(self,path,target_bytes=20542,native_state=None,last_check_bytes=None):
  image=oil_tests.OilValidation().fixture(path);old=json.loads((path/'receipt.json').read_text())
  chunks=[[line.replace('state_bytes=20542','state_bytes='+str(target_bytes)) for line in block] for block in [check(),frames(),check()]]
  if last_check_bytes is not None:chunks[-1]=[line.replace('state_bytes='+str(target_bytes),'state_bytes='+str(last_check_bytes)) for line in chunks[-1]]
  commands=['FLOWCHECK','FLOWFRAMES','FLOWCHECK'];v=['OK,STOP,idle',old['identity'],old['provenance']]+sum(chunks,[])+['OK,STOP,idle']
  raw=('\r\n'.join(v)+'\r\n').encode();(path/'serial-rx.bin').write_bytes(raw)
  old.update(commands=commands,completed=commands,serial_rx_sha256=hashlib.sha256(raw).hexdigest());(path/'receipt.json').write_text(json.dumps(old))
  events=[{'tx':'STOP'},{'tx':'ID'}]+[{'rx':x} for x in v[:3]]
  for command,chunk in zip(commands,chunks):events+=[{'tx':command}]+[{'rx':x} for x in chunk]
  events+=[{'tx':'STOP'},{'rx':'OK,STOP,idle'}];(path/'events.jsonl').write_text('\n'.join(json.dumps(x) for x in events)+'\n')
  if native_state is None:native_state='PASS,oil-flow-state,bytes=20542,allocation=none'
  native=path/'native.log';native.write_text('\n'.join('FLOW_NATIVE_HASH,preset=%d,frame=17,fnv32=%s'%(i,h) for i,h in enumerate(HASHES))+'\n'+native_state+'\nPASS,all-oil-flow-checks\n')
  return image,native
 def test_report_native_match_and_percentiles(self):
  with tempfile.TemporaryDirectory() as tmp:
   p=Path(tmp);image,native=self.fixture(p);v=summarize(p,p/'report',image,native)
   self.assertEqual(len(v),15);self.assertTrue(all(x['n']==120 for x in v));self.assertTrue((p/'report/evidence.json').exists())
 def test_report_rejects_native_mismatch_and_incomplete(self):
  with tempfile.TemporaryDirectory() as tmp:
   p=Path(tmp)
   for old,new in [('3db6142e','3db6142f'),('bytes=20542','bytes=20544'),('PASS,all-oil-flow-checks','')]:
    image,native=self.fixture(p);native.write_text(native.read_text().replace(old,new))
    with self.subTest(old=old),self.assertRaises(ValueError):summarize(p,p/'report',image,native)
 def test_dynamic_layout_keeps_native_and_target_accounting_separate(self):
  with tempfile.TemporaryDirectory() as tmp:
   p=Path(tmp);image,native=self.fixture(p,target_bytes=21163,native_state=DYNAMIC_STATE)
   hashes,count,_=native_hashes(native)
   self.assertEqual(count,21183);self.assertEqual(len(hashes),3)
   summarize(p,p/'report',image,native)
   evidence=json.loads((p/'report/evidence.json').read_text())
   self.assertEqual(evidence['state_bytes'],21163)
   self.assertEqual(evidence['native_state_bytes'],21183)
   self.assertEqual(evidence['native_state']['pointer_bytes'],8)
   self.assertEqual(evidence['native_state']['size_t_bytes'],8)
   self.assertEqual(evidence['native_state']['active_grid_bytes'],19764)
   self.assertEqual(evidence['state_byte_comparison'],'architecture_specific_totals_reported_separately')
   self.assertIn('21163 target kernel-reported',(p/'report/report.md').read_text())
 def test_dynamic_layout_requires_complete_valid_metadata(self):
  changes=[('layout=dynamic_fields_v1','layout=unknown'),(',pointer_bytes=8',''),
           ('pointer_bytes=8','pointer_bytes=16'),('size_t_bytes=8','size_t_bytes=0'),
           ('active_grid_bytes=19764','active_grid_bytes=5084'),
           ('reserved_grid_bytes=19764','reserved_grid_bytes=19765'),
           ('bytes=21183','bytes=19763'),('bytes=21183','bytes=invalid'),
           ('allocation=model-transition-only','allocation=none'),
           ('allocation=model-transition-only','allocation=unbounded')]
  with tempfile.TemporaryDirectory() as tmp:
   p=Path(tmp)
   for old,new in changes:
    _,native=self.fixture(p,native_state=DYNAMIC_STATE.replace(old,new))
    with self.subTest(old=old,new=new),self.assertRaises(ValueError):native_hashes(native)
   _,native=self.fixture(p,native_state=DYNAMIC_STATE+'\n'+DYNAMIC_STATE)
   with self.assertRaises(ValueError):native_hashes(native)
   _,native=self.fixture(p,native_state=DYNAMIC_STATE+',pointer_bytes=4')
   with self.assertRaises(ValueError):native_hashes(native)
 def test_dynamic_native_does_not_waive_target_consistency_or_field_capacity(self):
  with tempfile.TemporaryDirectory() as tmp:
   p=Path(tmp)
   for target,last in [(21163,21167),(19763,None)]:
    image,native=self.fixture(p,target_bytes=target,native_state=DYNAMIC_STATE,last_check_bytes=last)
    with self.subTest(target=target,last=last),self.assertRaises(ValueError):summarize(p,p/'report',image,native)
 def test_static_history_keeps_strict_size_equality(self):
  with tempfile.TemporaryDirectory() as tmp:
   p=Path(tmp);image,native=self.fixture(p)
   summarize(p,p/'report',image,native)
   evidence=json.loads((p/'report/evidence.json').read_text())
   self.assertEqual(evidence['state_byte_comparison'],'legacy_static_equal')
   self.assertEqual(evidence['state_bytes'],evidence['native_state_bytes'])
if __name__=='__main__':unittest.main()
