"""Owner plan regression: firmware MODE changes reset strip height to sixteen."""
import itertools,unittest
from owner_compare import plan
from vcr_report import COMMANDS
class OwnerPlan(unittest.TestCase):
 def test_every_requested_strip_survives_mode_configuration(self):
  observed=[];mode=None;rows=16;model=None
  for command in plan([4,8,16],['reference','exact','fast','rich'],[2,3],True):
   cells=command.split()
   if cells[0]=='MODE':
    mode=int(cells[1]);rows=16  # Actual configureMode() contract.
   elif cells[0]=='ROWS':rows=int(cells[1])
   elif cells[0]=='FLOWMODEL':model=cells[1]
   elif cells[0] in COMMANDS:observed.append((rows,mode,model,cells[0]))
  expected=list(itertools.product((4,8,16),(2,3),('reference','exact','fast','rich'),('VCRCHECK','VCRCOMPUTE','VCRFRAMES')))
  self.assertEqual(observed,expected)
  self.assertEqual((mode,rows,model),(3,8,'rich'))
if __name__=='__main__':unittest.main()
