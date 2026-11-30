import copy
import hashlib
import importlib.util
import json
import sys
import tempfile
import unittest
from pathlib import Path

TOOLS = Path(__file__).resolve().parents[2]/"tools"
sys.path.insert(0,str(TOOLS))
from evaluate import normalize_mac, require_status, validate_window, plan
from analyse_capture import nearest_rank, summarize
from package import manifest_for, verify

def fixture():
    begin={"type":"bench_begin","samples":3,"seed":1,"palette":0,"x":0.5,"y":0.5,"cap_fps":0,"simulation":"one-fixed-step-per-present"}
    samples=[]
    for i in range(3):
        record={k:10 for k in ("sim_us","raster_us","compose_us","submit_us","wait_us","present_us",
                               "main_render_us","worker_render_us","join_us","service_gap_us")}
        record.update(type="sample",i=i,interval_us=1000*(i+1),heap_free=10000-i,largest_block=5000-i,steps=1)
        samples.append(record)
    end={"type":"bench_end","samples":3,"state_hash":"0123456789abcdef","telemetry_drops":0,
         "cpu_sampler":True,"cpu_begin":[100,20,100,40],"cpu_end":[200,50,200,100]}
    return {"case":{"scene":"gate","preset":0,"rows":8,"parallel":0},"before":{"telemetry_drops":0},"begin":begin,"samples":samples,"end":end}

class CaptureTests(unittest.TestCase):
    def test_mac(self):
        self.assertEqual(normalize_mac("AA-BB-CC-00-11-22"),"aa:bb:cc:00:11:22")
        for value in ("COM3","abc","00:11:22:33:44:55:66"):
            with self.assertRaises(ValueError):normalize_mac(value)
    def test_identity(self):
        s={"type":"status","schema":1,"board":"ESP32-2432S028R-ILI9341","chip":"ESP32-D0WD-V3",
           "mac":"aa:bb:cc:00:11:22","width":320,"height":240,"flash_bytes":4194304,"psram_bytes":0,"source":"123456789abc"}
        require_status(s,s["mac"],"123456789abcdef")
        for key,value in (("chip","ESP32-S3"),("chip","ESP32-C3"),("width",240),("flash_bytes",8388608),("psram_bytes",2097152),("source","000000000000")):
            wrong=dict(s);wrong[key]=value
            with self.assertRaises(ValueError):require_status(wrong,s["mac"],"123456789abcdef")
    def test_exact_samples(self):
        w=fixture();validate_window(w["begin"],w["samples"],w["end"],3)
        for mutation in (lambda x:x["samples"].pop(),lambda x:x["samples"][1].update(i=0),
                         lambda x:x["samples"][0].update(sim_us=-1),lambda x:x["samples"][0].update(steps=2),
                         lambda x:x["end"].update(samples=4),lambda x:x["samples"][0].update(largest_block=20000)):
            w=fixture();mutation(w)
            with self.assertRaises(ValueError):validate_window(w["begin"],w["samples"],w["end"],3)
    def test_summary(self):
        s=summarize(fixture())
        self.assertEqual(s["present_fps"],500)
        self.assertEqual(s["interval_us_p50"],2000)
        self.assertEqual(s["interval_us_p99"],3000)
        self.assertEqual(s["core0_busy_tick_percent"],30)
        self.assertEqual(s["core1_busy_tick_percent"],60)
    def test_lost_telemetry(self):
        w=fixture();w["end"]["telemetry_drops"]=1
        with self.assertRaises(ValueError):summarize(w)
    def test_rank(self):
        self.assertEqual(nearest_rank([4,1,3,2],50),2)
        self.assertEqual(nearest_rank([1],99),1)
        with self.assertRaises(ValueError):nearest_rank([],99)
    def test_plans(self):
        self.assertEqual(len(plan("portfolio")),48)
        self.assertEqual(len(plan("display")),28)
        self.assertEqual(len(plan("quick")),6)
    def test_package_checksum_and_paths(self):
        with tempfile.TemporaryDirectory() as tmp:
            p=Path(tmp);(p/"file.bin").write_bytes(b"actual output")
            manifest={"files":manifest_for(p)};verify(p,manifest)
            (p/"file.bin").write_bytes(b"wrong output")
            with self.assertRaises(ValueError):verify(p,manifest)
            with self.assertRaises(ValueError):verify(p,{"files":{"../file.bin":{"sha256":"x","bytes":1}}})

if __name__=="__main__":unittest.main()
