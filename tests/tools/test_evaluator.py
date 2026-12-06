import copy
import hashlib
import importlib.util
import json
import sys
import tempfile
import unittest
from pathlib import Path
from types import SimpleNamespace
from unittest.mock import patch

TOOLS = Path(__file__).resolve().parents[2]/"tools"
sys.path.insert(0,str(TOOLS))
from evaluate import normalize_mac, require_status, validate_begin, validate_window, validate_kernels, capture_kernels, matched_oracle, KERNEL_CASES, KERNEL_CHECKS, KERNEL_WORKLOADS, KERNEL_LIMITS, Link, SCENES, plan
from analyse_capture import nearest_rank, summarize, lifecycle_summary
from package import manifest_for, verify

def fixture():
    begin={"type":"bench_begin","request_id":12,"samples":3,"seed":1,"palette":0,"x":0.5,"y":0.5,"cap_fps":0,"simulation":"one-fixed-step-per-present",
           "scene":"gate","preset":0,"model":"default","strip_rows":8,"parallel":False,"compute":False,"transport":"window","damage":False,"hud":False,"warmup":30,"dt":0.016666667,"source":"123456789abc"}
    samples=[]
    for i in range(3):
        record={k:10 for k in ("sim_us","raster_us","compose_us","submit_us","wait_us","present_us",
                               "main_render_us","worker_render_us","join_us","service_gap_us","service_us","compare_us","transfer_ownership_us","completion_observed_us")}
        record.update(type="sample",request_id=12,i=i,interval_us=1000*(i+1),heap_free=10000-i,largest_block=5000-i,steps=1,
                      generated_pixels=76800,transmitted_pixels=76800,submissions=30,skipped_tiles=0)
        samples.append(record)
    end={"type":"bench_end","request_id":12,"samples":3,"state_hash":"0123456789abcdef","telemetry_drops":0,"external_commands":0,
         "frame_hash":"123456789abcdef0","frame_hash_scope":"post-window-software-raster",
         "cpu_sampler":True,"cpu_begin":[100,20,100,40],"cpu_end":[200,50,200,100]}
    return {"case":{"scene":"gate","preset":0,"rows":8,"parallel":0},"before":{"telemetry_drops":0,"seed":1,"source":"123456789abc"},"begin":begin,"samples":samples,"end":end}

class CaptureTests(unittest.TestCase):
    def test_mac(self):
        self.assertEqual(normalize_mac("AA-BB-CC-00-11-22"),"aa:bb:cc:00:11:22")
        for value in ("COM3","abc","00:11:22:33:44:55:66"):
            with self.assertRaises(ValueError):normalize_mac(value)
    def test_status_bundle_correlates_all_records(self):
        link=object.__new__(Link);link.request_id=7
        records=iter([{"type":"status","request_id":6,"scene":"wrong"},
                      {"type":"status","request_id":7,"scene":"gate"},
                      {"type":"touch_status","request_id":6},
                      {"type":"touch_status","request_id":7,"queue_high_water":2},
                      {"type":"resource_status","request_id":7,"scene":"gate","arena_heap_bytes":84672}])
        link.record=lambda timeout:next(records)
        status=link.status_bundle()
        self.assertEqual(status["scene"],"gate")
        self.assertEqual(status["touch"]["queue_high_water"],2)
        self.assertEqual(status["resources"]["arena_heap_bytes"],84672)
    def test_identity(self):
        s={"type":"status","schema":1,"ready":True,"failure":"","board":"ESP32-2432S028R-ILI9341","chip":"ESP32-D0WD-V3",
           "mac":"aa:bb:cc:00:11:22","width":320,"height":240,"flash_bytes":4194304,"psram_bytes":0,"source":"123456789abc",
           "source_dirty":False,"build_identity":"VISIONS_BUILD:123456789abc:clean","cores":2,"cpu_mhz":240,"lcd_hz":40000000,"flash_hz":40000000}
        require_status(s,s["mac"],"123456789abcdef")
        for key,value in (("ready",False),("ready",1),("ready",None),("chip","ESP32-S3"),("chip","ESP32-C3"),("chip","ESP32-S2"),("chip","ESP32-C6"),("chip","ESP32-unknown"),("width",240),("flash_bytes",8388608),("psram_bytes",2097152),("source","000000000000")):
            wrong=dict(s);wrong[key]=value
            with self.assertRaises(ValueError):require_status(wrong,s["mac"],"123456789abcdef")
    def test_exact_samples(self):
        w=fixture();validate_window(w["begin"],w["samples"],w["end"],3)
        for mutation in (lambda x:x["samples"].pop(),lambda x:x["samples"][1].update(i=0),
                         lambda x:x["samples"][0].update(sim_us=-1),lambda x:x["samples"][0].update(steps=2),
                         lambda x:x["end"].update(samples=4),lambda x:x["samples"][0].update(largest_block=20000),
                         lambda x:x["end"].update(request_id=11),lambda x:x["samples"][0].update(request_id=11),
                         lambda x:x["samples"][0].update(transmitted_pixels=76799),lambda x:x["samples"][0].update(generated_pixels=76799),
                         lambda x:x["samples"][0].update(completion_observed_us=11)):
            w=fixture();mutation(w)
            with self.assertRaises(ValueError):validate_window(w["begin"],w["samples"],w["end"],3)
    def test_authoritative_begin(self):
        w=fixture();validate_begin(w["begin"],w["case"],w["before"])
        for key,value in (("scene","plasma"),("preset",1),("seed",2),("palette",1),("x",0.6),("y",0.6),("hud",True),
                          ("warmup",0),("dt",0.0333),("transport","stream"),("damage",True),("parallel",True),("compute",True),("strip_rows",16),
                          ("cap_fps",30),("source","wrong"),("simulation","wall-clock"),("model","float")):
            begin=dict(w["begin"]);begin[key]=value
            with self.assertRaises(ValueError):validate_begin(begin,w["case"],w["before"])
    def test_partial_window(self):
        w=fixture();w["begin"]["damage"]=True
        for s in w["samples"]:s.update(transmitted_pixels=12800,generated_pixels=12800)
        validate_window(w["begin"],w["samples"],w["end"],3)
    def test_matched_workloads_require_state_and_frame(self):
        w=fixture();references={}
        self.assertEqual(matched_oracle(w["begin"],w["end"],references),"reference")
        w["begin"].update(parallel=True,compute=True,strip_rows=16,transport="stream")
        self.assertEqual(matched_oracle(w["begin"],w["end"],references),"exact")
        for key in ("state_hash","frame_hash"):
            end=dict(w["end"]);end[key]="ffffffffffffffff"
            with self.assertRaises(ValueError):matched_oracle(w["begin"],end,references)
        w["begin"]["preset"]=1
        self.assertEqual(matched_oracle(w["begin"],w["end"],references),"reference")
        w["begin"].update(scene="morphogen",model="float")
        self.assertEqual(matched_oracle(w["begin"],w["end"],references),"reference")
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
        self.assertEqual(len(SCENES),102)
        self.assertEqual(len(plan("portfolio")),len(SCENES)*3)
        portfolio = plan("portfolio")
        expected = ["plasma", "interference", "warp", "spectral", "fractal", "gate", "ashfire", "kaleido",
                    "glyphfall", "attractor", "flowfield", "morphogen", "excitable", "organism", "feedback",
                    "voxel", "reticulum", "fluid", "voxelworld", "tidelock",
                    "squallglass", "canopy", "riftvoxel", "solarflux", "saltglass", "stormglass", "verdantsink", "citadelpass", "stormglass-v2a", "stormglass-v2b", "renaissance", "expedition", "atlas-celestial", "atlas-biomes", "atlas-voyager", "strata-depths", "strata-skyworks", "strata-frontier", "volume-relics", "volume-life", "volume-horizons", "kinetic-cosmos", "kinetic-life", "kinetic-machina", "aether-storm", "aether-ecology", "aether-cosmos", "hydro-mirror", "hydro-shoals", "hydro-rivers", "nimbus-skies", "nimbus-climes", "nimbus-expeditions", "radiance-polar", "radiance-nebula", "radiance-expeditions", "prism-gates", "prism-life", "prism-expeditions", "prism-topology", "prism-architecture", "prism-harmonics", "prism-voyages", "prism-manifolds", "prism-monuments", "prism-resonance", "prism-gravity", "prism-polyhedra", "prism-arcades", "prism-fields", "prism-infinity", "prism-curvature", "prism-megastructures", "prism-weaves", "prism-deepflight", "prism-vector-assault", "prism-tunnel-wars", "prism-battlezone-horizons", "prism-arcade-flux", "prism-space-battle", "prism-vector-racing", "prism-vector-mazes", "prism-planetary", "vault-depths", "vault-relics", "vault-expeditions", "vault-bastions", "vault-machina", "vault-living", "vault-deepways", "vault-skylines", "vault-geology", "vault-infrastructure", "vault-xeno", "vault-kinetic-machina", "vault-transforming", "vault-biomechanics", "vault-dynamic-expeditions", "vault-velocity-machina", "vault-adaptive-structures", "vault-rapid-biosystems", "vault-fast-descents"]
        self.assertEqual([(c["scene"], c["preset"]) for c in portfolio],
                         [(scene, preset) for scene in expected for preset in range(3)])
        self.assertEqual(len(portfolio), 306)
        prism = plan("prism")
        self.assertEqual(len(prism), 162)
        vault = plan("vault")
        self.assertEqual(len(vault), 114)
        self.assertEqual([(c["cycle"], c["scene"], c["preset"]) for c in vault], [(r,s,p) for r in range(2) for s in ("vault-depths", "vault-relics", "vault-expeditions", "vault-bastions", "vault-machina", "vault-living", "vault-deepways", "vault-skylines", "vault-geology", "vault-infrastructure", "vault-xeno", "vault-kinetic-machina", "vault-transforming", "vault-biomechanics", "vault-dynamic-expeditions", "vault-velocity-machina", "vault-adaptive-structures", "vault-rapid-biosystems", "vault-fast-descents") for p in range(3)])
        self.assertTrue(all((c["rows"],c["parallel"],c["compute"],c["transport"])==(16,1,1,"stream") for c in vault))
        self.assertEqual([(c["cycle"], c["scene"], c["preset"]) for c in prism], [(r,s,p) for r in range(2) for s in ("prism-gates", "prism-life", "prism-expeditions", "prism-topology", "prism-architecture", "prism-harmonics", "prism-voyages", "prism-manifolds", "prism-monuments", "prism-resonance", "prism-gravity", "prism-polyhedra", "prism-arcades", "prism-fields", "prism-infinity", "prism-curvature", "prism-megastructures", "prism-weaves", "prism-deepflight", "prism-vector-assault", "prism-tunnel-wars", "prism-battlezone-horizons", "prism-arcade-flux", "prism-space-battle", "prism-vector-racing", "prism-vector-mazes", "prism-planetary") for p in range(3)])
        self.assertTrue(all((c["rows"],c["parallel"],c["compute"],c["transport"])==(16,1,1,"stream") for c in prism))
        radiance = plan("radiance")
        self.assertEqual(len(radiance), 18)
        self.assertEqual([(c["cycle"], c["scene"], c["preset"]) for c in radiance], [(r,s,p) for r in range(2) for s in ("radiance-polar", "radiance-nebula", "radiance-expeditions") for p in range(3)])
        self.assertTrue(all((c["rows"],c["parallel"],c["compute"],c["transport"])==(16,1,1,"stream") for c in radiance))
        nimbus = plan("nimbus")
        self.assertEqual(len(nimbus), 18)
        self.assertEqual([(c["cycle"], c["scene"], c["preset"]) for c in nimbus], [(r,s,p) for r in range(2) for s in ("nimbus-skies", "nimbus-climes", "nimbus-expeditions") for p in range(3)])
        self.assertTrue(all((c["rows"],c["parallel"],c["compute"],c["transport"])==(16,1,1,"stream") for c in nimbus))
        hydro = plan("hydrosphere")
        self.assertEqual(len(hydro), 18)
        self.assertEqual([(c["cycle"], c["scene"], c["preset"]) for c in hydro], [(r,s,p) for r in range(2) for s in ("hydro-mirror", "hydro-shoals", "hydro-rivers") for p in range(3)])
        self.assertTrue(all((c["rows"],c["parallel"],c["compute"],c["transport"])==(16,1,1,"stream") for c in hydro))
        aether = plan("aether")
        self.assertEqual(len(aether), 18)
        self.assertEqual([(c["cycle"], c["scene"], c["preset"]) for c in aether], [(r,s,p) for r in range(2) for s in ("aether-storm", "aether-ecology", "aether-cosmos") for p in range(3)])
        self.assertTrue(all((c["rows"],c["parallel"],c["compute"],c["transport"])==(16,1,1,"stream") for c in aether))
        kinetic = plan("kinetic")
        self.assertEqual(len(kinetic), 18)
        self.assertEqual([(c["cycle"], c["scene"], c["preset"]) for c in kinetic], [(r,s,p) for r in range(2) for s in ("kinetic-cosmos", "kinetic-life", "kinetic-machina") for p in range(3)])
        self.assertTrue(all((c["rows"],c["parallel"],c["compute"],c["transport"])==(16,1,1,"stream") for c in kinetic))
        volume = plan("volume")
        self.assertEqual(len(volume), 18)
        self.assertEqual([(c["cycle"], c["scene"], c["preset"]) for c in volume], [(r,s,p) for r in range(2) for s in ("volume-relics", "volume-life", "volume-horizons") for p in range(3)])
        self.assertTrue(all((c["rows"],c["parallel"],c["compute"],c["transport"])==(16,1,1,"stream") for c in volume))
        strata = plan("strata")
        self.assertEqual(len(strata), 18)
        self.assertEqual([(c["cycle"], c["scene"], c["preset"]) for c in strata], [(r,s,p) for r in range(2) for s in ("strata-depths", "strata-skyworks", "strata-frontier") for p in range(3)])
        self.assertTrue(all((c["rows"],c["parallel"],c["compute"],c["transport"])==(16,1,1,"stream") for c in strata))
        atlas = plan("atlas")
        self.assertEqual(len(atlas), 18)
        self.assertEqual([(c["cycle"], c["scene"], c["preset"]) for c in atlas],
                         [(r,s,p) for r in range(2) for s in ("atlas-celestial", "atlas-biomes", "atlas-voyager") for p in range(3)])
        self.assertTrue(all((c["rows"],c["parallel"],c["compute"],c["transport"])==(16,1,1,"stream") for c in atlas))
        for name, scenes in (("voxelreference", ("voxelworld", "tidelock")),
                             ("voxelrenaissance", ("renaissance", "expedition"))):
            cohort = plan(name)
            self.assertEqual(len(cohort), 12)
            self.assertEqual([(c["cycle"], c["scene"], c["preset"]) for c in cohort],
                             [(cycle, scene, preset) for cycle in range(2) for scene in scenes for preset in range(3)])
            self.assertTrue(all((c["rows"], c["parallel"], c["compute"], c["transport"]) == (16, 1, 1, "stream")
                                for c in cohort))
        self.assertEqual(len(plan("endurance")),3*len(plan("portfolio")))
        self.assertEqual({c["cycle"] for c in plan("endurance")},{0,1,2})
        self.assertEqual(len(plan("display")),28)
        self.assertEqual(len(plan("quick")),6)
        self.assertEqual(len(plan("transport")),36)
        self.assertEqual(len(plan("damage")),18)
        self.assertEqual(len(plan("compute")),36)
        self.assertEqual(len(plan("models")),42)
        self.assertTrue(all(case["compute"]==0 for case in plan("models") if case["model"]=="float"))
        self.assertEqual({case["compute"] for case in plan("models") if case["model"]=="first-order"},{0,1})

    def test_lifecycle_revisits_compare_only_matching_workloads(self):
        windows=[]
        for heap,largest in ((10000,8000),(9990,7000),(10000,8000)):
            w=fixture();w["after"]={"heap_free":heap,"largest_block":largest,"loop_stack_hwm_bytes":3000,"worker_stack_hwm_bytes":0}
            windows.append(w)
        result=lifecycle_summary(windows)
        self.assertEqual(result["repeated_cohorts"],1)
        cohort=result["cohorts"][0]
        self.assertEqual(cohort["visits"],3)
        self.assertEqual(cohort["heap_free_delta"],0)
        self.assertEqual(cohort["heap_free_min"],9990)
        self.assertTrue(cohort["decrease_observed"])
        windows[1]["begin"]["parallel"]=True
        result=lifecycle_summary(windows)
        self.assertEqual(result["cohorts"][0]["visits"],2)
        self.assertFalse(result["cohorts"][0]["decrease_observed"])
        windows[2]["after"]["largest_block"]=20000
        with self.assertRaises(ValueError):lifecycle_summary(windows)
    def test_package_checksum_and_paths(self):
        with tempfile.TemporaryDirectory() as tmp:
            p=Path(tmp);(p/"file.bin").write_bytes(b"actual output")
            manifest={"files":manifest_for(p)};verify(p,manifest)
            (p/"file.bin").write_bytes(b"wrong output")
            with self.assertRaises(ValueError):verify(p,manifest)
            with self.assertRaises(ValueError):verify(p,{"files":{"../file.bin":{"sha256":"x","bytes":1}}})
    def test_kernel_campaign(self):
        # Synthetic protocol fixture only. It is not a performance observation.
        fixture={"identity":{"source":"123456789abc","telemetry_drops":0},
                 "begin":{"type":"kernels_begin","request_id":3,"source":"123456789abc","repetitions":3,
                          "timer_resolution_ns":1000,"clock":"esp_timer_get_time_us_times_1000","arena_capacity":84672,
                          "uart_driver_tx_bytes":0,"uart_barrier":"uart_wait_tx_done_after_unbuffered_writes","display_active":False,"simulation_active":False,"core":1},
                 "end":{"type":"kernels_end","request_id":3,"pass":True,"arena_used":57696,"telemetry_drops":0,
                        "uart_completion_pass":True,"numerical_pass":True,"rx_pending_bytes":0,"checks":len(KERNEL_CHECKS),"cases":len(KERNEL_CASES)},
                 "checks":[{"name":name,"pass":True,"observed":0,"limit":KERNEL_LIMITS[name]} for name in sorted(KERNEL_CHECKS)],
                 "results":[],"samples":[]}
        for name in sorted(KERNEL_CASES):
            units,workload,equivalence=KERNEL_WORKLOADS[name]
            fixture["results"].append({"id":name,"repetitions":3,"work_units":units,"workload":workload,"equivalence":equivalence,
                                       "median_ns":2000,"p95_ns":3000,"max_ns":3000,"output_hash":"0123456789abcdef"})
            fixture["samples"].extend({"id":name,"i":i,"ns":ns} for i,ns in enumerate((3000,1000,2000)))
        validate_kernels(fixture,3)
        for mutate in (lambda w:w["samples"].pop(),lambda w:w["results"][0].update(median_ns=1000),
                       lambda w:w["checks"][0].update({"pass":False}),
                       lambda w:w["checks"][0].update(observed=w["checks"][0]["limit"]+1),
                       lambda w:w["samples"][0].update(ns=1234),
                       lambda w:w["end"].update(telemetry_drops=1),lambda w:w["end"].update(request_id=4),
                       lambda w:w["checks"].pop(),lambda w:w["results"][0].update(output_hash="oops"),
                       lambda w:w["checks"][0].update(limit=1000),
                       lambda w:w["results"][0].update(work_units=w["results"][0]["work_units"]+1),
                       lambda w:w["results"][0].update(equivalence="including pack/unpack"),
                       lambda w:next(r for r in w["results"] if r["id"]=="oscillator_unrolled").update(output_hash="fedcba9876543210")):
            changed=copy.deepcopy(fixture);mutate(changed)
            # Exercise the actual protocol key. update(pass_=False) silently
            # adds an unrelated field, and a fixed observed=2 can still pass
            # the rotation gate's limit=3 depending on set iteration order.
            with self.subTest(mutation=mutate), self.assertRaises(ValueError):validate_kernels(changed,3)
    def test_failed_kernel_cohort_still_observes_restore(self):
        class FakeLink:
            def __init__(self):self.observed=[];self.closed=False
            def send(self,text):self.observed.append(text)
            def status_bundle(self):return {"telemetry_drops":0}
            def until(self,kind,*args):self.observed.append(kind);return {"type":kind,"pass":True}
            def record(self,*args):return {"type":"kernels_end","telemetry_drops":0}
            def close(self):self.closed=True
        link=FakeLink()
        with tempfile.TemporaryDirectory() as tmp:
            folder=Path(tmp)/"failed-cohort"
            args=SimpleNamespace(expected_source="a"*40,out=folder,expected_mac="aa:bb:cc:00:11:22",port="FAKE",repetitions=3,timeout=1)
            with patch("evaluate.Link",return_value=link),patch("evaluate.require_status"),patch("evaluate.validate_kernels",side_effect=ValueError("numerical gate failed")):
                with self.assertRaisesRegex(ValueError,"numerical gate failed"):capture_kernels(args)
            receipt=json.loads((folder/"kernels.json").read_text())
            self.assertEqual(receipt["status"],"FAIL")
            self.assertFalse(receipt["cohort_validation"]["pass"])
            self.assertTrue(receipt["restore"]["pass"])
            self.assertIn("after",receipt)
            self.assertIn("kernels_restore",link.observed)
            self.assertTrue(link.closed)

if __name__=="__main__":unittest.main()
