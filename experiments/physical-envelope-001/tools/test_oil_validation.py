import unittest
from capture import validate_oil_records
class OilValidation(unittest.TestCase):
 def test_check_pass(self):
  validate_oil_records('OILCHECK',['BEGIN,OILCHECK','OILCHECK_RESULT,PASS,pixels=921600,scope=full_frame_vs_tiled_independent_oracle','END,OILCHECK'])
 def test_check_fail(self):
  with self.assertRaises(RuntimeError): validate_oil_records('OILCHECK',['BEGIN,OILCHECK','OILCHECK_RESULT,FAIL,pixels=1','END,OILCHECK'])
 def test_frames_require_raw(self):
  with self.assertRaises(RuntimeError): validate_oil_records('OILFRAMES',['BEGIN,OILFRAMES','OIL_CONTEXT,width=320','END,OILFRAMES'])
 def test_stress_heap(self):
  validate_oil_records('OILSTRESS 1',['BEGIN,OILSTRESS,seconds=1,layers=4','OILSTRESS_END,frames=1,stopped=0,heap_ok=1','END,OILSTRESS'])
if __name__=='__main__': unittest.main()
