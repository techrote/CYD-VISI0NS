"""Strict resident-UART capture adapter; plan is offline and status is read-only."""
from __future__ import annotations
import argparse
import hashlib
import importlib.util
import itertools
import json
from pathlib import Path
import re
import sys

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[3]
LEGACY = ROOT / "experiments/voxel-worlds-003/evidence/voxel-scene-29fps-001/capture_scene_matrix.py"
MAC = "b8:bb:11:82:b2:24"
LMN = ("stormglass-v2l", "stormglass-v2m", "stormglass-v2n")
L_ALIASES = ("stormglass-v2l-reference", "stormglass-v2l-visibility")
N_ALIASES = ("stormglass-v2n-interleaved", "stormglass-v2n-grouped4")
PALETTES = {LMN[0]: (2, 2, 1), LMN[1]: (1, 1, 1), LMN[2]: (2, 1, 7),
            **{s: (2, 2, 1) for s in L_ALIASES}, **{s: (2, 1, 7) for s in N_ALIASES}}
METRICS = ("interval_us", "sim_us", "raster_us", "compose_us", "submit_us", "wait_us", "present_us")

def digest(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()

def load_package(path):
    path = Path(path).resolve()
    m = json.loads((path / "manifest.json").read_text(encoding="utf-8"))
    if m.get("package_type") != "resident-serial-ota-app-only" or m.get("target_mac") != MAC or m.get("qualification_fault") is not False:
        raise ValueError("normal mission app-only package required")
    for field, length in (("source_tree_sha256", 64), ("source_commit", 40)):
        if not re.fullmatch("[0-9a-f]{" + str(length) + "}", m.get(field, "")):
            raise ValueError(f"invalid package {field}")
    if type(m.get("source_dirty")) is not bool:
        raise ValueError("explicit source dirty state required")
    image, info = path / "firmware/firmware.bin", m["files"]["firmware/firmware.bin"]
    if image.stat().st_size != info["bytes"] or digest(image) != info["sha256"] or m["ota_slot_bytes"] != 1572864 or image.stat().st_size > m["ota_slot_bytes"]:
        raise ValueError("image bytes/hash/slot mismatch")
    return {"path": str(path), "source_commit": m["source_commit"], "source_tree_sha256": m["source_tree_sha256"],
            "source_dirty": m["source_dirty"], "image_sha256": info["sha256"], "image_bytes": info["bytes"], "manifest_sha256": digest(path / "manifest.json")}

def verify_identity(bundle, package):
    s, o = bundle["status"], bundle["ota_status"]
    expected = {"mac": MAC, "board": "ESP32-2432S028R-ILI9341", "chip": "ESP32-D0WD-V3", "cores": 2,
                "cpu_mhz": 240, "lcd_hz": 40000000, "flash_hz": 40000000, "flash_bytes": 4194304,
                "psram_bytes": 0, "width": 320, "height": 240, "rotation": 5, "ready": True, "source_dirty": package["source_dirty"]}
    wrong = {k: (s.get(k), v) for k, v in expected.items() if s.get(k) != v}
    if wrong:
        raise ValueError(f"board/status mismatch: {wrong}")
    if any(o.get(k) != package[k] for k in ("source_commit", "source_tree_sha256")):
        raise ValueError("live commit/tree differs from package")
    if o.get("image_state") != 2 or o.get("state_result") != 0 or o.get("qualification_reject") is not False:
        raise ValueError("live image not normal VALID")
    running, selected, inactive = (o.get(k) for k in ("running_offset", "selected_offset", "inactive_offset"))
    if running not in (0x10000, 0x190000) or selected != running or inactive not in (0x10000, 0x190000) or inactive == running or o.get("slot_bytes") != 1572864:
        raise ValueError("unexpected selected/running/inactive OTA slots")

def verify_install(path, package):
    path = Path(path).resolve()
    r = json.loads(path.read_text(encoding="utf-8"))
    if r.get("outcome") != "PASS" or r.get("expected_mac") != MAC:
        raise ValueError("PASS retained-session mission install receipt required")
    for key in ("source_commit", "source_tree_sha256", "source_dirty", "image_sha256", "image_bytes"):
        if r.get("good_package", {}).get(key) != package[key]:
            raise ValueError(f"install/package mismatch: {key}")
    accepted = [c for c in r.get("cases", []) if c.get("self_test_event", {}).get("pass") is True and c.get("snapshot_after")]
    if not accepted:
        raise ValueError("receipt lacks first-frame self-test PASS/final snapshot")
    verify_identity(accepted[-1]["snapshot_after"], package)
    return {"path": str(path), "sha256": digest(path), "self_test_pass": True}

def profile_options(profile):
    if profile == "kernels":
        return (LMN[0],) + L_ALIASES + (LMN[2],) + N_ALIASES, (0,), ("window",), (1,), (0, 1)
    if profile == "smoke":
        return LMN, (0,), ("stream",), (1,), (1,)
    if profile == "cores":
        return LMN, (0, 1, 2), ("window", "stream"), (0, 1), (0, 1)
    return LMN, (0, 1, 2), ("window", "stream"), (1,), (1,)

def make_plan(profile, repeats):
    if profile not in ("smoke", "qualification", "kernels", "cores") or type(repeats) is not int or not 1 <= repeats <= 6:
        raise ValueError("unknown profile or out-of-range repeat count")
    scenes, presets, transports, parallels, computes = profile_options(profile)
    return [{"scene": s, "preset": p, "palette": PALETTES[s][p], "transport": t, "parallel": a,
             "compute": c, "pipeline": 16, "param_x": .5, "param_y": .5, "horizon_row": -1, "repeat": r}
            for s, p, t, a, c, r in itertools.product(scenes, presets, transports, parallels, computes, range(repeats))]

def load_legacy():
    spec = importlib.util.spec_from_file_location("voxel_scene_capture", LEGACY)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module

def validate_cohort(cohort, package):
    case, begin, end, samples = (cohort[k] for k in ("case", "begin", "end", "samples"))
    rid = begin.get("request_id")
    if type(rid) is not int or rid <= 0 or end.get("request_id") != rid or len(samples) != 96:
        raise ValueError("cohort request/count mismatch")
    expected = {"scene": case["scene"], "preset": case["preset"], "palette": case["palette"], "seed": case["seed"],
                "source": package["source_commit"][:12], "samples": 96, "warmup": 30,
                "simulation": "one-fixed-step-per-present", "model": "default", "hud": False,
                "damage": False, "cap_fps": 0, "strip_rows": 16, "parallel": bool(case["parallel"]),
                "compute": bool(case["compute"]), "transport": case["transport"], "x": case["param_x"],
                "y": case["param_y"], "horizon_override_row": -1}
    for key, value in expected.items():
        if begin.get(key) != value:
            raise ValueError(f"bench_begin {key} mismatch: {begin.get(key)!r} != {value!r}")
    if end.get("samples") != 96 or end.get("external_commands") != 0 or end.get("telemetry_drops") != case["telemetry_drops_baseline"]:
        raise ValueError("bench_end incomplete, externally modified or telemetry lost")
    if not end.get("frame_hash") or not end.get("state_hash") or cohort.get("malformed_lines"):
        raise ValueError("missing hashes or malformed rows")
    for i, row in enumerate(samples):
        if row.get("request_id") != rid or row.get("i") != i or row.get("steps") != 1:
            raise ValueError("sample request/order/step mismatch")
        for field in METRICS + ("heap_free", "largest_block"):
            if type(row.get(field)) is not int or row[field] < 0:
                raise ValueError(f"sample lacks unsigned integer metric {field}")
        if row["interval_us"] <= 0 or row["heap_free"] <= 0 or row["largest_block"] <= 0:
            raise ValueError("nonpositive interval or memory")
        if row.get("generated_pixels") != 76800 or row.get("transmitted_pixels") != 76800 or row.get("submissions") != 15 or row.get("skipped_tiles") != 0:
            raise ValueError("sample not full native 320x240 / 16-row transfer")

def hardware(args, package, installation, plan):
    module = load_legacy()
    base = module.Link
    class SafeLink(base):
        bench_active = False

        def status_bundle(self, *values, **kwargs):
            if self.bench_active:
                raise RuntimeError("uncertain benchmark completion; refusing further UART commands")
            return super().status_bundle(*values, **kwargs)

        def bench(self, request_id, case):
            if self.bench_active:
                raise RuntimeError("cannot restart an uncompleted timed cohort")
            self.bench_active = True
            start = len(self.records)
            try:
                cohort = super().bench(request_id, case)
                timed = self.records[start:]
                if sum(r.get("type") == "bench_begin" for r in timed) != 1 or sum(r.get("type") == "bench_end" for r in timed) != 1:
                    raise ValueError("duplicate begin/end in timed window")
                if any(r.get("type") in ("malformed_json", "non_json", "error") for r in timed):
                    raise ValueError("invalid UART row in timed window")
                validate_cohort({**cohort, "case": case}, package)
                return cohort
            finally:
                self.bench_active = not any(r.get("type") == "bench_end" and r.get("request_id") == request_id for r in self.records[start:])
    module.Link = SafeLink
    old_verify = module.verify_identity
    def strict_verify(bundle, expected_tree):
        old_verify(bundle, expected_tree)
        verify_identity(bundle, package)
    module.verify_identity = strict_verify
    if args.command == "status":
        args.output.mkdir(parents=True, exist_ok=False)
        link = SafeLink("COM28", args.output / "uart.jsonl")
        try:
            bundle = link.status_bundle(20000)
            verify_identity(bundle, package)
            result = {"outcome": "STATUS_VERIFIED", "package": package, "installation": installation, "status": bundle}
            (args.output / "status.json").write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
            print(json.dumps(result, indent=2))
        finally:
            link.close()
        return
    module.GALLERY_PALETTES.update(PALETTES)
    scenes, presets, transports, parallels, computes = profile_options(args.profile)
    argv = [str(LEGACY), "--package", str(args.package), "--output", str(args.output),
            "--repeats", str(args.repeats), "--fps-target", "12", "--gallery-palettes", "--leave-scene", "stormglass-v2n"]
    for option, values in (("--scene", scenes), ("--preset", presets), ("--transport", transports),
                           ("--parallel", parallels), ("--compute", computes)):
        for value in values:
            argv += [option, str(value)]
    previous = sys.argv
    try:
        sys.argv = argv
        module.main()
    finally:
        sys.argv = previous
        path = args.output / "results.json"
        if path.exists():
            data = json.loads(path.read_text(encoding="utf-8"))
            data.update({"rig_profile": args.profile, "rig_plan": plan, "rig_package": package,
                         "rig_installation": installation, "rig_tools": {"campaign.py": digest(__file__), "legacy_capture": digest(LEGACY)}})
            path.write_text(json.dumps(data, indent=2) + "\n", encoding="utf-8")

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("command", choices=("plan", "status", "capture"))
    parser.add_argument("--package", required=True, type=Path)
    parser.add_argument("--install-receipt", type=Path)
    parser.add_argument("--profile", choices=("smoke", "qualification", "kernels", "cores"), default="qualification")
    parser.add_argument("--repeats", type=int, choices=range(1, 7), default=2)
    parser.add_argument("--output", type=Path)
    args = parser.parse_args()
    args.package = args.package.resolve()
    package = load_package(args.package)
    plan = make_plan(args.profile, args.repeats)
    installation = verify_install(args.install_receipt, package) if args.install_receipt else None
    if args.command == "plan":
        print(json.dumps({"scope": "OFFLINE PLAN; no serial access", "package": package,
                          "installation": installation, "cohorts": len(plan), "samples": len(plan) * 96,
                          "profile": args.profile, "cases": plan}, indent=2))
        return
    if not installation or not args.output:
        parser.error("status/capture require --install-receipt and a new --output directory")
    args.output = args.output.resolve()
    hardware(args, package, installation, plan)

if __name__ == "__main__":
    main()
