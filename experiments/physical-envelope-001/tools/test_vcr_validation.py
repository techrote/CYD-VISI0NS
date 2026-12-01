"""Reject incomplete, inconsistent and mis-scoped VCR evidence before promotion."""
import copy,itertools,tempfile,unittest
from pathlib import Path
from vcr_report import VARIANTS,RAW_TAGS,blocks,validate_vcr_records,native_hashes,lcd_summary,validate_selection_order,verify_snapshots

def line(tag,**fields):
 return tag+','+','.join(str(k)+'='+str(v) for k,v in fields.items())

def fixture(command='VCRFRAMES',variant='exact',mode=3,rows=8):
 check=command=='VCRCHECK';compute=command=='VCRCOMPUTE';grid=5084 if variant=='fast' else 19764
 context=dict(version=1,variant=variant,variant_id=VARIANTS.index(variant),mode=mode,worker=int(mode==3),rows=rows,state_bytes=grid+1000,active_field_bytes=grid,reserved_field_bytes=grid)
 heap=dict(integrity=1,free=220000,largest=110000,min_free=210000,worker_stack_free=2048,main_stack_free=5000)
 heap.update({k:context[k] for k in ('state_bytes','active_field_bytes','reserved_field_bytes')})
 result=['BEGIN,'+command]
 if check:
  result+=[line('VCR_CHECK_CONTEXT',**context)]
  for preset in range(3):result+=[line('VCR_CHECK_HASH',preset=preset,frame=17,fnv32='01234567')]
 else:
  context.update(operation='compute' if compute else 'frames',worker_policy='split-prepare-and-raster' if mode==3 else 'serial',width=320,height=240,samples=40,repetitions=3,warmups=3,clock='30_ticks_per_second',interval_scope='completion_including_yield',output='native_rgb565',strategy='no-lcd' if compute else 'pingpong',spi_hz=40000000,payload_bytes=0 if compute else 153600,ideal_wire_us=0 if compute else 30720,pipeline_bytes=20480,worker_stack_bytes=3072,raster_scope='reconstruction+palette+rgb565',submission_scope='native_conversion+driver',ownership_scope='observed_borrow_overlaps_raster',witness_scope='after_total_before_interval')
  result+=[line('VCR_CONTEXT',**context)]
  values=dict(VTT=100000,VTP=27000,VTR=40000,VTS=2000,VTW=30000,VTO=65000,VTI=101000,VTM=35000,VTB=34000,VTJ=500)
  if compute:values.update(VTS=0,VTW=0,VTO=0)
  if mode==2:values.update(VTB=0,VTJ=0)
  for preset,rep in itertools.product(range(3),range(3)):
   for tag in sorted(RAW_TAGS):result.append(','.join([tag,variant,str(preset),str(rows),str(rep),'40']+[str(values[tag])]*40))
   result.append(line('VCR_FRAME_HASH',preset=preset,rep=rep,frame=56+43*rep,fnv32='01234567',scope='post_window_software_raster'))
 result+=[line('VCR_HEAP',**heap),('VCRCHECK_RESULT,PASS,scope=software_hashes_require_native_comparison' if check else 'VCR_RESULT,PASS,scope=software_timing_only'),'END,'+command]
 return result

def fake_native():
 return '\n'.join(line('VCR_NATIVE_HASH',variant=v,preset=p,frame=f,fnv32='01234567') for v,p,f in itertools.product(VARIANTS,range(3),(17,56,99,142)))+'\nPASS,all-vcr-oil-checks\n'

class VcrValidation(unittest.TestCase):
 def test_complete_model_core_row_matrix(self):
  for command,variant,mode,rows in itertools.product(('VCRCHECK','VCRFRAMES','VCRCOMPUTE'),VARIANTS,(2,3),(4,8,16)):
   with self.subTest(command=command,variant=variant,mode=mode,rows=rows):
    self.assertEqual(validate_vcr_records(command,fixture(command,variant,mode,rows))['context']['variant'],variant)
 def test_boundaries_missing_duplicates_and_truncation(self):
  valid=fixture();raw=next(x for x in valid if x.startswith('VTT,'))
  cases=[valid[:-1],valid[1:],valid+[raw],valid[:2]+['BEGIN,VCRCHECK']+valid[2:],valid[:2]+['END,VCRCHECK']+valid[2:],valid+[valid[-2]],valid[:2]+[raw]+valid[2:],[x for x in valid if x!=raw],['NOISE']+valid]
  for index,case in enumerate(cases[:-1]):
   with self.subTest(index=index):
    with self.assertRaises(ValueError):validate_vcr_records('VCRFRAMES',case)
  self.assertEqual(len(blocks(cases[-1])),1)
  truncated=[x.rsplit(',',1)[0] if x==raw else x for x in valid]
  with self.assertRaises(ValueError):validate_vcr_records('VCRFRAMES',truncated)
 def test_mis_scoped_or_failed_evidence(self):
  for old,new in [('variant_id=1','variant_id=2'),('worker=1','worker=0'),('rows=8','rows=7'),('clock=30_ticks_per_second','clock=60_ticks_per_second'),('active_field_bytes=19764','active_field_bytes=19763'),('fnv32=01234567','fnv32=nope'),('integrity=1','integrity=0'),('scope=software_timing_only','scope=physical_scanout'),('scope=post_window_software_raster','scope=timed_frame_pixels'),('operation=frames','operation=compute'),('worker_policy=split-prepare-and-raster','worker_policy=serial'),('PASS,scope=software_timing_only','FAIL,scope=software_timing_only')]:
   with self.subTest(old=old):
    with self.assertRaises(ValueError):validate_vcr_records('VCRFRAMES',[x.replace(old,new) for x in fixture()])
  valid=fixture();valid.insert(-1,'VCR_RESULT,FAIL,scope=software_timing_only')
  with self.assertRaises(ValueError):validate_vcr_records('VCRFRAMES',valid)
 def test_timing_ranges_and_suppressed_work(self):
  for command,mode,tag,value in [('VCRFRAMES',3,'VTT',0),('VCRFRAMES',3,'VTI',1),('VCRFRAMES',3,'VTP',100001),('VCRCOMPUTE',3,'VTS',1),('VCRCOMPUTE',3,'VTW',1),('VCRCOMPUTE',3,'VTO',1),('VCRFRAMES',2,'VTB',1),('VCRFRAMES',2,'VTJ',1)]:
   bad=fixture(command,mode=mode)
   i=next(i for i,x in enumerate(bad) if x.startswith(tag+','))
   cells=bad[i].split(',');cells[6]=str(value);bad[i]=','.join(cells)
   with self.subTest(command=command,tag=tag,mode=mode):
    with self.assertRaises(ValueError):validate_vcr_records(command,bad)
 def test_native_oracle_requires_complete_exact_controls(self):
  with tempfile.TemporaryDirectory() as tmp:
   path=Path(tmp)/'native.log';path.write_text(fake_native())
   self.assertEqual(len(native_hashes(path)[0]),48)
   for bad in [fake_native().replace('PASS,all-vcr-oil-checks',''),fake_native()+'ERROR,bad\n',fake_native().replace('variant=exact,preset=0,frame=17,fnv32=01234567','variant=exact,preset=0,frame=17,fnv32=01234568'),fake_native().replace('VCR_NATIVE_HASH,variant=rich,preset=0,frame=17,fnv32=01234567\n',''),fake_native()+'VCR_NATIVE_HASH,variant=unknown,preset=0,frame=17,fnv32=01234567\n']:
    path.write_text(bad)
    with self.assertRaises(ValueError):native_hashes(path)
 def test_requested_selection_matches_actual_context(self):
  cohort=blocks(fixture())
  validate_selection_order(['MODE 3','ROWS 8','FLOWMODEL exact','VCRFRAMES'],cohort)
  for command in ('MODE 2','ROWS 4','FLOWMODEL fast'):
   with self.assertRaises(ValueError):validate_selection_order([command,'VCRFRAMES'],cohort)
 def test_display_only_sweep_completeness(self):
  records=['BEGIN,LCD']
  for strategy,height in itertools.product(('push-sync','push-dma','wire-dma'),(1,2,4,8,12,16,24,32,48,60,80,120,240)):
   for rep in range(3):
    records.append(','.join(['LCR',strategy,str(height),str(height*640),str(rep),'12']+['32000']*12))
    records.append(','.join(['LCD',strategy,str(height),str(rep),'12','32000','32000','32000','32000','480','153600']))
  records.append('END,LCD')
  self.assertEqual(len(lcd_summary(records)),39)
  self.assertEqual(lcd_summary(records)[0]['prefilled_software_fps'],31.25)
  for broken in (records[:-1],records[:2]+records[3:],records+[records[1]]):
   with self.assertRaises((RuntimeError,ValueError)):lcd_summary(broken)
 def test_full_gram_bytes_require_native_pixel_identity(self):
  pixels=bytes(153600);value=2166136261
  for byte in pixels:value=((value^byte)*16777619)&0xffffffff
  digest=f'{value:08x}'
  context=line('VCR_SNAPSHOT_CONTEXT',version=1,variant='reference',variant_id=0,preset=0,mode=3,worker=1,rows=8)
  records=[context,'BEGIN,SNAP,scene=vcr-oil2,frame=17,width=320,height=240,format=rgb565,source=lcd-gram']
  records += ['LCDROW,'+str(y)+','+'0000'*320 for y in range(240)]
  records += ['SNAP_RESULT,PASS,rows=240,pixels=76800,fnv32='+digest,'END,SNAP']
  command=['SNAP vcr-oil2 17'];oracle={('reference',0,17):digest}
  with tempfile.TemporaryDirectory() as tmp:
   folder=Path(tmp);image=folder/'oil-reference-p0-f000.rgb565le';image.write_bytes(pixels)
   result=verify_snapshots(command,records,oracle,folder)
   self.assertEqual(result[0]['differing_pixels'],0);self.assertEqual(result[0]['pixels'],76800)
   with self.assertRaises(ValueError):verify_snapshots(command,records,oracle,None)
   image.write_bytes(b'\x01'+pixels[1:])
   with self.assertRaises(ValueError):verify_snapshots(command,records,oracle,folder)
if __name__=='__main__':unittest.main()

