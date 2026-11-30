"""Negative evidence tests; no serial access."""
import hashlib,itertools,json,tempfile,unittest,sys,types
from pathlib import Path
from unittest import mock
import capture
from capture import OIL_CHECK_ORACLE_HASHES,OIL_RAW_TAGS,validate_oil_records
from oil_report import load_capture,summarize

def mem(l,s):return 'MASK_MEMORY,stage=%s,layers=%s,plane_bytes=9600,payload_bytes=%s,free=200000,largest=100000'%(s,l,int(l)*9600 if s=='allocated' else 0)
def check():
 v=['BEGIN,OILCHECK','OILCHECK_CONTEXT,width=320,height=240,rows=8,mode=2,layers=1:2:4,phases=0:1:17:255,oracle=independent_pixel_ops']
 for l in ('1','2','4'):
  v.append(mem(l,'allocated'))
  for f in ('0','1','17','255'):v.append('OIL_CHECK_HASH,%s,%s,%s'%(l,f,OIL_CHECK_ORACLE_HASHES[(l,f)]))
  v.append(mem(l,'released'))
 return v+['OILCHECK_RESULT,PASS,pixels=921600,scope=independent_operator_oracle_and_tile_partitions,heap_ok=1','END,OILCHECK']
def frames():
 v=['BEGIN,OILFRAMES','OIL_CONTEXT,width=320,height=240,plane_bytes=9600,layers=1:2:4,rows=8,mode=2,samples=40,repetitions=3,mask_policies=regenerated:persistent,timing=base|mask|apply|submit_wait|total|interval,warmups=3,interval_scope=completion_including_yield,worker=0,output=native_rgb565,strategy=pingpong']
 for l in ('1','2','4'):
  v.append(mem(l,'allocated'))
  for p,r in itertools.product(('regenerated','persistent'),('0','1','2')):
   for tag in sorted(OIL_RAW_TAGS):
    n={'OFR':1000,'OFI':2000,'OFB':100,'OFM':50 if p=='regenerated' else 0,'OFA':200,'OFW':300}[tag]
    v.append('%s,%s,%s,0,%s,40,%s'%(tag,p,l,r,','.join([str(n)]*40)))
   v.append('OIL_FRAME_HASH,%s,%s,0,%s,01234567'%(p,l,r))
  v.append(mem(l,'released'))
 return v+['OIL_HEAP,integrity=1,free=210000,largest=110000,min_free=160000,free_before=210000,largest_before=110000','END,OILFRAMES']
def stress():return ['BEGIN,OILSTRESS,seconds=1,layers=4,mode=2,rows=8',mem('4','allocated'),mem('4','released'),'OILSTRESS_END,frames=20,elapsed_us=1000300,stopped=0,heap_before=210000,heap_after=210000,largest_before=110000,largest_after=110000,min_free=160000,heap_ok=1','END,OILSTRESS']
class OilValidation(unittest.TestCase):
 def test_valid(self):
  for cmd,v in [('OILCHECK',check()),('OILFRAMES',frames()),('OILSTRESS 1',stress())]:validate_oil_records(cmd,v)
 def test_check_hash_heap_coverage(self):
  for old,new in [('pixels=921600','pixels=1'),('heap_ok=1','heap_ok=0'),('000f1771','000f1772'),('rows=8','rows=7')]:
   with self.subTest(old=old),self.assertRaises(RuntimeError):validate_oil_records('OILCHECK',[x.replace(old,new) for x in check()])
 def test_missing_duplicate_truncated(self):
  v=frames();i=next(i for i,x in enumerate(v) if x.startswith('OFR,'))
  for bad in [v[:i]+v[i+1:],v+[v[i]],v[:i]+[v[i].rsplit(',',1)[0]]+v[i+1:]]:
   with self.assertRaises(RuntimeError):validate_oil_records('OILFRAMES',bad)
 def test_context_timing_heap(self):
  for old,new in [('samples=40','samples=39'),('worker=0','worker=1'),('OIL_HEAP,integrity=1','OIL_HEAP,integrity=0'),('OFM,persistent,1,0,0,40,0,','OFM,persistent,1,0,0,40,1,')]:
   with self.subTest(old=old),self.assertRaises(RuntimeError):validate_oil_records('OILFRAMES',[x.replace(old,new) for x in frames()])
 def test_boundary_memory_hash(self):
  v=frames()
  for bad in [v[:-1],['OFR,x,1,0,0,1,1']+v,[x for x in v if not x.startswith('MASK_MEMORY,stage=released,layers=4,')],[x for x in v if not x.startswith('OIL_FRAME_HASH,regenerated,1,0,0,')]]:
   with self.assertRaises(RuntimeError):validate_oil_records('OILFRAMES',bad)
 def test_stress(self):
  for old,new in [('elapsed_us=1000300','elapsed_us=900000'),('heap_ok=1','heap_ok=0'),('frames=20','frames=0'),('largest_after=110000','largest_after=310000')]:
   with self.subTest(old=old),self.assertRaises(RuntimeError):validate_oil_records('OILSTRESS 1',[x.replace(old,new) for x in stress()])
  with self.assertRaises(RuntimeError):validate_oil_records('OILSTRESS 2',stress())
 def fixture(self,p):
  image=p/'firmware.bin';image.write_bytes(b'test image')
  ident='IDENTITY,model=ESP32-D0WD-V3,cpu_mhz=240,flash_bytes=4194304,flash_hz=40000000,display=ILI9341,write_hz=40000000,read_hz=4000000,profile=graphics-only,opt=O3'
  prov='PROVENANCE,source_digest='+('a'*64)+',sketch_md5='+hashlib.md5(image.read_bytes()).hexdigest()
  v=['OK,STOP,idle',ident,prov]+frames()+['OK,STOP,idle'];raw=('\r\n'.join(v)+'\r\n').encode();(p/'serial-rx.bin').write_bytes(raw)
  r={'port':'COM28','commands':['OILFRAMES'],'completed':['OILFRAMES'],'status':'complete','firmware_sha256':hashlib.sha256(image.read_bytes()).hexdigest(),'start_unix':1,'end_unix':2,'serial_rx_sha256':hashlib.sha256(raw).hexdigest(),'identity':ident,'provenance':prov};(p/'receipt.json').write_text(json.dumps(r))
  e=[{'tx':'STOP'},{'tx':'ID'}]+[{'rx':x} for x in v[:3]]+[{'tx':'OILFRAMES'}]+[{'rx':x} for x in v[3:-1]]+[{'tx':'STOP'},{'rx':v[-1]}];(p/'events.jsonl').write_text('\n'.join(json.dumps(x) for x in e)+'\n');return image
 def test_report_pooling_and_raw_integrity(self):
  with tempfile.TemporaryDirectory() as tmp:
   p=Path(tmp);image=self.fixture(p);v=summarize(p,p/'report',image)
   self.assertEqual(len(v),36);self.assertTrue(all(x['n']==120 for x in v));self.assertTrue((p/'report/report.md').exists())
   with (p/'serial-rx.bin').open('ab') as f:f.write(b'changed\n')
   with self.assertRaises(ValueError):load_capture(p,image)
 def test_report_events_receipt_image(self):
  with tempfile.TemporaryDirectory() as tmp:
   p=Path(tmp)
   for kind in ('events','receipt','image'):
    image=self.fixture(p)
    if kind=='events':(p/'events.jsonl').write_text('{}\n')
    elif kind=='receipt':
     r=json.loads((p/'receipt.json').read_text());r['completed']=[];(p/'receipt.json').write_text(json.dumps(r))
    else:image.write_bytes(b'wrong')
    with self.subTest(kind=kind),self.assertRaises(ValueError):load_capture(p,image)
 def fake_main(self,path,commands,oil_rows=None,reset=False,leave=False):
  image=self.fixture(path);r=json.loads((path/'receipt.json').read_text())
  responses={'STOP':['OK,STOP,idle'],'ID':[r['identity'],r['provenance']],
   'OILCHECK':oil_rows or check(),'DEMO oil':['OK,DEMO,oil']+(['READY'] if reset else [])}
  writes=[];self.fake_writes=writes
  class Serial:
   is_open=False
   def __init__(self,**kwargs):self.queue=[]
   def open(self):self.is_open=True
   def close(self):self.is_open=False
   def flush(self):pass
   def reset_input_buffer(self):self.queue=[]
   def write(self,data):
    writes.append(data.decode().strip());self.queue.extend((x+'\n').encode() for x in responses[data.decode().strip()])
   def readline(self):return self.queue.pop(0) if self.queue else b''
  argv=['capture','--output',str(path/'live'),'--firmware',str(image),'--profile','O3','--demo-seconds','0.02']+(['--leave-demo'] if leave else [])+['--commands']+commands
  tick=itertools.count()
  with mock.patch.dict(sys.modules,serial=types.SimpleNamespace(Serial=Serial)),mock.patch.object(sys,'argv',argv),mock.patch.object(capture.time,'sleep'),mock.patch.object(capture.time,'monotonic',side_effect=lambda:next(tick)*.005):capture.main()
 def test_live_validator_is_invoked(self):
  with tempfile.TemporaryDirectory() as tmp:
   p=Path(tmp)
   with self.assertRaises(RuntimeError):self.fake_main(p,['OILCHECK'],['BEGIN,OILCHECK','OILCHECK_RESULT,PASS,pixels=1','END,OILCHECK'])
   r=json.loads((p/'live/receipt.json').read_text());self.assertEqual(r['status'],'incomplete');self.assertEqual(r['completed'],[])
 def test_demo_hold_and_restart_detection(self):
  for reset in (False,True):
   with tempfile.TemporaryDirectory() as tmp:
    p=Path(tmp)
    if reset:
     with self.assertRaises(RuntimeError):self.fake_main(p,['DEMO oil','STOP'],reset=True)
    else:self.fake_main(p,['DEMO oil','STOP'])
    r=json.loads((p/'live/receipt.json').read_text());self.assertEqual(r['status'],'incomplete' if reset else 'complete')
    self.assertEqual(r['demo_holds'][0]['status'],'failed' if reset else 'complete')
    self.assertGreater(r['demo_holds'][0]['elapsed_seconds'],0)
 def test_leave_demo_success_failure_and_invalid_command(self):
  with tempfile.TemporaryDirectory() as tmp:
   p=Path(tmp);self.fake_main(p,['DEMO oil'],leave=True)
   r=json.loads((p/'live/receipt.json').read_text());self.assertEqual(r['end_state'],'live_demo');self.assertEqual(r['leave_demo'],'DEMO oil');self.assertEqual(self.fake_writes,['STOP','ID','DEMO oil'])
  with tempfile.TemporaryDirectory() as tmp:
   p=Path(tmp)
   with self.assertRaises(RuntimeError):self.fake_main(p,['DEMO oil'],leave=True,reset=True)
   self.assertEqual(self.fake_writes[-1],'STOP');self.assertEqual(json.loads((p/'live/receipt.json').read_text())['status'],'incomplete')
  with tempfile.TemporaryDirectory() as tmp:
   p=Path(tmp)
   with mock.patch.object(sys,'stderr'),self.assertRaises(SystemExit):self.fake_main(p,['ID'],leave=True)
   self.assertFalse((p/'live').exists())
if __name__=='__main__':unittest.main()
