"""Exercise actual capture entry point with fake serial, never real hardware."""
import contextlib,hashlib,io,json,sys,tempfile,types,unittest
from pathlib import Path
from unittest.mock import patch
import capture
from vcr_report import summarize
from test_vcr_validation import fixture,fake_native

MAC='b8:bb:11:82:b2:24'
DIGEST='a'*64

class FakeSerial:
 def __init__(self,image,mac=MAC,digest=DIGEST,bad_grid=False):
  self.image=image;self.mac=mac;self.digest=digest;self.bad_grid=bad_grid
  self.queue=[];self.writes=[];self.is_open=False;self.dtr=None;self.rts=None;self.port=None
 def open(self):
  if self.dtr is not False or self.rts is not False:raise AssertionError('Modem lines not inactive before open')
  self.is_open=True
 def close(self):self.is_open=False
 def flush(self):pass
 def reset_input_buffer(self):self.queue=[]
 def write(self,data):
  command=data.decode().strip();self.writes.append(command)
  if command=='STOP':lines=['OK,STOP,idle']
  elif command=='ID':
   lines=['IDENTITY,model=ESP32-D0WD-V3,cpu_mhz=240,flash_bytes=4194304,flash_hz=40000000,display=ILI9341,write_hz=40000000,read_hz=4000000,profile=graphics-only,opt=O3',
    'PROVENANCE,source_digest='+self.digest+',sketch_md5='+hashlib.md5(self.image).hexdigest(),
    'DEVICE,mac='+self.mac]
  elif command=='VCRFRAMES':
   lines=fixture()
   if self.bad_grid:del lines[next(i for i,x in enumerate(lines) if x.startswith('VTT,'))]
  else:raise AssertionError('Unexpected command '+command)
  self.queue += [(x+'\n').encode() for x in lines]
  return len(data)
 def readline(self):return self.queue.pop(0) if self.queue else b''

class VcrCapture(unittest.TestCase):
 def invoke(self,root,**kwargs):
  image=b'firmware fixture only';firmware=root/'firmware.bin';firmware.write_bytes(image)
  serial=FakeSerial(image,**kwargs);output=root/'capture'
  argv=['capture.py','--output',str(output),'--port','COM77','--expected-mac',MAC,'--source-digest',DIGEST,'--firmware',str(firmware),'--profile','O3','--commands','VCRFRAMES','--timeout','0.1']
  with patch.dict(sys.modules,serial=types.SimpleNamespace(Serial=lambda **kw:serial)),patch.object(sys,'argv',argv),patch.object(capture.time,'sleep',return_value=None),contextlib.redirect_stdout(io.StringIO()):
   capture.main()
  return serial,output,firmware
 def test_complete_capture_and_offline_oracle_report(self):
  with tempfile.TemporaryDirectory() as tmp:
   root=Path(tmp);serial,output,firmware=self.invoke(root)
   self.assertEqual(serial.port,'COM77')
   receipt=json.loads((output/'receipt.json').read_text())
   self.assertEqual(receipt['status'],'complete');self.assertEqual(receipt['capture_kind'],'vcr-001')
   self.assertEqual(receipt['expected_mac'],MAC);self.assertEqual(receipt['expected_source_digest'],DIGEST)
   native=root/'native.log';native.write_text(fake_native())
   rows=summarize(output,root/'report',firmware,native)
   self.assertEqual(len(rows),30);self.assertTrue(all(x['samples']==120 for x in rows))
   receipt['expected_mac']='00:11:22:33:44:55';(output/'receipt.json').write_text(json.dumps(receipt))
   with self.assertRaises(ValueError):summarize(output,root/'wrong-identity',firmware,native)
 def test_wrong_identity_blocks_benchmark_and_failed_grid_stays_incomplete(self):
  for change in ({'mac':'00:11:22:33:44:55'},{'digest':'b'*64},{'bad_grid':True}):
   with self.subTest(change=change),tempfile.TemporaryDirectory() as tmp:
    root=Path(tmp)
    with self.assertRaises((RuntimeError,ValueError)):self.invoke(root,**change)
    receipt=json.loads((root/'capture/receipt.json').read_text())
    self.assertEqual(receipt['status'],'incomplete');self.assertFalse(receipt['completed'])
    tx=[json.loads(x)['tx'] for x in (root/'capture/events.jsonl').read_text().splitlines() if 'tx' in json.loads(x)]
    if not change.get('bad_grid'):self.assertNotIn('VCRFRAMES',tx)
if __name__=='__main__':unittest.main()
