import copy,json,unittest
from pathlib import Path
from audit_retro_receipts import audit
class TestGuardReceipt(unittest.TestCase):
    def setUp(self):self.x=json.loads(Path("first105.json").read_text())
    def read(self,q):return audit(q,105,"retro32-pixel-rainbow")
    def reject(self,mutate):
        q=copy.deepcopy(self.x);mutate(q)
        with self.assertRaises(ValueError):self.read(q)
    def test_published_positive(self):self.assertEqual(self.read(self.x)["hash"],"19cab2b6")
    def test_interrupted(self):self.reject(lambda q:q.update(complete=False))
    def test_partial(self):self.reject(lambda q:q["rows"].pop())
    def test_stale_source(self):self.reject(lambda q:q.update(source="deadbeef"))
    def test_stale_fx_in_oracle(self):self.reject(lambda q:q["rows"][1]["receipts"].__setitem__(4,"BENCH_ORACLE,scene=104,frame17=19cab2b6"))
    def test_mixed_clock(self):self.reject(lambda q:q["rows"][1]["receipts"].__setitem__(0,"BENCH_CLOCK,write_hz=40000000,dual_rows=0"))
    def test_stale_extra_clock_line(self):self.reject(lambda q:q["rows"][1]["receipts"].insert(1,q["rows"][0]["receipts"][0]))
    def test_mismatched_frame(self):self.reject(lambda q:q["rows"][1].update(frame17="11111111"))
    def test_cross_window_substitution(self):
        def mutate(q):
            w=q["rows"][1];w["frame17"]="deadbeef";w["receipts"]=[s.replace("19cab2b6","deadbeef") for s in w["receipts"]]
        self.reject(mutate)
    def test_p95_missing(self):self.reject(lambda q:q["rows"][1].pop("p95_us"))
    def test_bad_restore(self):self.reject(lambda q:q["restored"].update(write_hz="80000000",lease_ms="5"))
    def test_unexpected_requalification(self):self.reject(lambda q:q.update(qualification_reused=False,probe={"pass":"1"}))
    def test_wrong_transport(self):self.reject(lambda q:q["rows"][1]["receipts"].__setitem__(1,q["rows"][1]["receipts"][1].replace("rows=16","rows=8")))
if __name__=="__main__":unittest.main()
