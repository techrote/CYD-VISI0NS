"""Compare completed physical software-hash cohorts against exact host oracles."""
from __future__ import annotations
import argparse
from collections import Counter
import hashlib
import json
from pathlib import Path
import re

HERE = Path(__file__).resolve().parent
HEX64 = re.compile(r"[0-9a-f]{16}")
def digest(path): return hashlib.sha256(Path(path).read_bytes()).hexdigest()
def demand(condition, message):
    if not condition: raise ValueError(message)
def audit(data, manifest):
    demand(data.get("outcome") == "MEASURED", "results are not completed MEASURED evidence")
    demand(not data.get("invalid_attempts"), "capture contains invalid attempts")
    demand(data.get("source_tree_sha256") == manifest["package_source_tree_sha256"], "source-tree mismatch")
    demand(data.get("firmware_sha256") == manifest["package_image_sha256"], "firmware-image mismatch")
    demand(data.get("samples_per_cohort") == 96, "wrong campaign sample count")
    if "rig_package" in data:
        p = data["rig_package"]
        demand(p.get("source_commit") == manifest["package_source_commit"] and
               p.get("source_tree_sha256") == manifest["package_source_tree_sha256"] and
               p.get("image_sha256") == manifest["package_image_sha256"], "rig package identity mismatch")
    expected = {(r["scene"], r["preset"]): r for r in manifest["records"]}
    demand(len(expected) == len(manifest["records"]), "duplicate host oracle keys")
    cohorts = data.get("cohorts")
    demand(isinstance(cohorts, list) and bool(cohorts), "no cohorts")
    rows, request_ids, counts = [], set(), Counter()
    for c in cohorts:
        begin, end, case, samples = (c[k] for k in ("begin", "end", "case", "samples"))
        key = (begin.get("scene"), begin.get("preset"))
        demand(key in expected, f"no host oracle for {key}")
        oracle = expected[key]
        rid = begin.get("request_id")
        demand(type(rid) is int and rid > 0 and rid not in request_ids, "duplicate/invalid request ID")
        request_ids.add(rid)
        for field, value in {"scene": oracle["scene"], "preset": oracle["preset"],
                             "palette": oracle["palette"], "seed": oracle["seed"]}.items():
            demand(begin.get(field) == value and case.get(field) == value, f"case/begin {field} mismatch")
        for field, value in {"source": manifest["package_source_commit"][:12], "model": "default",
                             "hud": False, "samples": 96, "warmup": 30,
                             "simulation": "one-fixed-step-per-present", "x": .5, "y": .5,
                             "horizon_override_row": -1}.items():
            demand(begin.get(field) == value, f"bench_begin {field} mismatch")
        demand(case.get("param_x") == .5 and case.get("param_y") == .5 and case.get("horizon_row") == -1,
               "case controls differ from host oracle")
        demand(begin.get("compute") in (False, True) and begin.get("parallel") in (False, True), "missing modes")
        demand(begin.get("damage") is False and begin.get("cap_fps") == 0, "not full uncapped raster")
        demand(len(samples) == 96 and end.get("samples") == 96 and end.get("request_id") == rid,
               "missing/mismatched sample window")
        demand(all(s.get("request_id") == rid and s.get("i") == i and s.get("steps") == 1
                   for i, s in enumerate(samples)), "step count or sample order mismatch")
        demand(end.get("external_commands") == 0 and not c.get("malformed_lines"), "modified/invalid cohort")
        demand(end.get("telemetry_drops") == case.get("telemetry_drops_baseline"), "telemetry loss")
        demand(end.get("frame_hash_scope") == "post-window-software-raster", "unsupported hash scope")
        for field in ("frame_hash", "state_hash"):
            value = end.get(field)
            demand(isinstance(value, str) and HEX64.fullmatch(value) is not None, f"invalid {field}")
            demand(value == oracle[field], f"HOST/TARGET {field} mismatch for {key}: {value} != {oracle[field]}")
        rows.append({"request_id": rid, "scene": key[0], "preset": key[1], "palette": oracle["palette"],
                     "seed": oracle["seed"], "transport": begin.get("transport"),
                     "parallel": begin["parallel"], "compute": begin["compute"],
                     "frame_hash": oracle["frame_hash"], "state_hash": oracle["state_hash"],
                     "matches_host": True})
        counts[f"{key[0]}/p{key[1]}"] += 1
    return {"outcome": "HOST_TARGET_SOFTWARE_HASHES_MATCH", "cohorts": len(rows), "samples": len(rows) * 96,
            "oracle_keys_covered": len(counts), "cohorts_per_oracle": dict(sorted(counts.items())),
            "scope": "Completed UART final software-raster/state hashes match exact native references; no LCD GRAM/optical/FPS claim. Raw UART/matrix integrity requires the separate campaign analyzer.",
            "matches": rows}
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--results", type=Path, required=True)
    parser.add_argument("--manifest", type=Path, default=HERE / "manifest.json")
    parser.add_argument("--out", type=Path, required=True)
    args = parser.parse_args()
    if args.out.resolve() in (args.results.resolve(), args.manifest.resolve()):
        raise ValueError("audit output must not replace evidence inputs")
    data = json.loads(args.results.read_text(encoding="utf8"))
    manifest = json.loads(args.manifest.read_text(encoding="utf8"))
    # Verify retained visual bytes too; the report identifies the exact manifest.
    for row in manifest["records"]:
        for field in ("png", "rgb565le"):
            demand(digest(args.manifest.parent / row[field]) == row[field + "_sha256"], "host artifact hash mismatch")
    result = audit(data, manifest)
    result.update({"results": str(args.results.resolve()), "results_sha256": digest(args.results),
                   "manifest_sha256": digest(args.manifest), "audit_script_sha256": digest(__file__)})
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text(json.dumps(result, indent=2) + "\n", encoding="utf8")
    print(json.dumps({k: v for k, v in result.items() if k != "matches"}, indent=2))
if __name__ == "__main__": main()
