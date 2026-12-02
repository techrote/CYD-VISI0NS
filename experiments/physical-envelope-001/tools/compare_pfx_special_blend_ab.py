"""Strictly compare PFX baseline and specialized-blend physical sweeps."""
from __future__ import annotations

import argparse
import json
from pathlib import Path

import compare_pfx_cache_ab as common


ROOT = Path(__file__).resolve().parents[1]
BASELINE_MANIFEST = ROOT / "evidence" / "retro-param-control-rig-001" / "build-manifest.json"
CANDIDATE_MANIFEST = ROOT / "evidence" / "retro-pfx-special-blend-001" / "build-manifest.json"


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--baseline", type=Path, action="append", required=True,
                        help="completed baseline sweep directory; repeat for each workload")
    parser.add_argument("--candidate", type=Path, action="append", required=True,
                        help="completed specialized-kernel sweep directory; repeat for each workload")
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()

    baseline, baseline_sha, identity, baseline_source = common.load_runs(args.baseline)
    candidate, candidate_sha, candidate_identity, candidate_source = common.load_runs(args.candidate)
    base_manifest = json.loads(BASELINE_MANIFEST.read_text(encoding="utf-8"))
    cand_manifest = json.loads(CANDIDATE_MANIFEST.read_text(encoding="utf-8"))
    expected = (
        base_manifest["images"]["O3"]["sha256"],
        base_manifest["source_digest"],
        cand_manifest["images"]["O3"]["sha256"],
        cand_manifest["embedded_firmware_source_digest"],
    )
    if (baseline_sha, baseline_source, candidate_sha, candidate_source) != expected:
        raise SystemExit("physical captures do not match the packaged baseline/candidate image and source digests")
    if identity != candidate_identity:
        raise SystemExit("baseline and candidate target identities differ")

    baseline_transports = {json.dumps(item.get("transport", {}), sort_keys=True)
                           for _, item in baseline}
    candidate_transports = {json.dumps(item.get("transport", {}), sort_keys=True)
                            for _, item in candidate}
    if baseline_transports != candidate_transports:
        raise SystemExit("baseline and candidate transfer/rows/pipe settings differ")

    base_groups, base_snaps = common.aggregate(baseline)
    cand_groups, cand_snaps = common.aggregate(candidate)
    if base_groups.keys() != cand_groups.keys():
        raise SystemExit(f"A/B parameter tuples differ; baseline={len(base_groups)} candidate={len(cand_groups)}")

    rows = []
    for key in sorted(base_groups):
        params = key[:len(common.FIELDS)]
        transport_key = key[-1]
        transport = json.loads(transport_key)
        before = base_groups[key]
        after = cand_groups[key]
        b = common.summarize(before)
        c = common.summarize(after)
        b_frames = sorted({int(row["frames"]) for row in before})
        c_frames = sorted({int(row["frames"]) for row in after})
        if b["repeats"] != c["repeats"] or b_frames != c_frames:
            raise SystemExit(f"repeat count or frame count differs for tuple {params}")
        base_frame = b["frame_hashes"][0] if len(b["frame_hashes"]) == 1 else None
        cand_frame = c["frame_hashes"][0] if len(c["frame_hashes"]) == 1 else None
        snapshots = {}
        for snap_key, frame, snap_transport in set(base_snaps) | set(cand_snaps):
            if snap_key != params or snap_transport != transport_key:
                continue
            bs = base_snaps.get((snap_key, frame, snap_transport), [])
            cs = cand_snaps.get((snap_key, frame, snap_transport), [])
            bset = {json.dumps(item, sort_keys=True) for item in bs}
            cset = {json.dumps(item, sort_keys=True) for item in cs}
            snapshots[str(frame)] = {"match": bool(bset and cset and len(bset) == 1 and
                                                            len(cset) == 1 and bset == cset),
                                     "baseline_captures": len(bs), "candidate_captures": len(cs)}
        bmax = b["interval_p95_max_us"]
        cmax = c["interval_p95_max_us"]
        rows.append({
            **dict(zip(common.FIELDS, params)),
            "transport": transport,
            "baseline": b,
            "candidate": c,
            "interval_p95_delta_us": cmax - bmax,
            "interval_p95_change_percent": round(100.0 * (cmax - bmax) / bmax, 3),
            "speedup_percent": round(100.0 * (bmax - cmax) / bmax, 3),
            "frame_hash_match": bool(base_frame and base_frame == cand_frame),
            "baseline_frame_hash": base_frame,
            "candidate_frame_hash": cand_frame,
            "snapshots": snapshots,
        })

    all_frames = all(row["frame_hash_match"] for row in rows)
    all_gram = all(bool(row["snapshots"]) and all(s["match"] for s in row["snapshots"].values())
                   for row in rows)
    all_heap = all(row["baseline"]["heap_integrity_all"] and row["candidate"]["heap_integrity_all"]
                   for row in rows)
    all_faster = all(row["candidate"]["interval_p95_max_us"] <
                     row["baseline"]["interval_p95_max_us"] for row in rows)
    status = ("A_B_COMPLETE_EQUIVALENT_SPEEDUP" if all_frames and all_gram and all_heap and all_faster
              else "A_B_COMPLETE_REVIEW_REQUIRED")
    summary = {
        "schema": 1,
        "classification": "Matched physical PFX O3 kernel A/B; completed-frame service intervals, not optical scanout",
        "status": status,
        "identity": baseline[0][1]["identity"],
        "baseline": {"firmware_sha256": baseline_sha, "source_digest": baseline_source,
                     "directories": [str(path) for path, _ in baseline]},
        "candidate": {"firmware_sha256": candidate_sha, "source_digest": candidate_source,
                      "directories": [str(path) for path, _ in candidate]},
        "parameter_tuples": len(rows),
        "all_frame_hashes_match": all_frames,
        "all_gram_snapshots_match": all_gram,
        "all_heap_checks_pass": all_heap,
        "all_workloads_faster": all_faster,
        "results": rows,
    }
    args.output.mkdir(parents=True, exist_ok=True)
    (args.output / "summary.json").write_text(json.dumps(summary, indent=2) + "\n", encoding="utf-8")
    lines = [
        "# PFX specialized-blend physical A/B", "",
        "Matched O3 firmware comparison on the mission ESP32-D0WD-V3. Both sides use phase 0, speed 8, hue 128, scale 512, stream16/PIPE1, 120 frames × 5 repeats per tuple, fixed LCD SPI 40 MHz and CPU 240 MHz. Raw UART and snapshot artifacts are checksum-validated by the analyzer before timing aggregation.", "",
        f"Status: **{status}**  ",
        f"Baseline O3: `{baseline_sha}`  ",
        f"Specialized O3: `{candidate_sha}`  ",
        f"Exact RGB565 frame hashes: **{all_frames}**  ",
        f"Before/after and cross-image GRAM matches: **{all_gram}**  ",
        f"Heap integrity in every repeat: **{all_heap}**  ",
        f"Every tested workload faster: **{all_faster}**", "",
        "| Workload | Blend | Repeats | Baseline p95 ms | Specialized p95 ms | Frame time change | Speedup | Hash/GRAM | Free heap B→C | Largest block B→C |",
        "| --- | --- | ---: | ---: | ---: | ---: | ---: | :---: | ---: | ---: |",
    ]
    for row in rows:
        b, c = row["baseline"], row["candidate"]
        workload = f"{row['layers']}×{row['detail']}"
        mode = common.BLENDS.get(row["blend"], "unknown")
        gram = "yes" if row["snapshots"] and all(item["match"] for item in row["snapshots"].values()) else "no"
        lines.append(
            f"| {workload} | {mode} | {min(b['repeats'], c['repeats'])} | "
            f"{b['interval_p95_max_us']/1000:.3f} | {c['interval_p95_max_us']/1000:.3f} | "
            f"{row['interval_p95_change_percent']:+.2f}% | {row['speedup_percent']:+.2f}% | "
            f"{'yes' if row['frame_hash_match'] and gram == 'yes' else 'no'} | "
            f"{b['heap_free_min']}→{c['heap_free_min']} | {b['heap_largest_min']}→{c['heap_largest_min']} |"
        )
    lines += ["", "## Interpretation", "",
              "This optimization spends flash on four compile-time blend variants and keeps the same framebuffer and parameter math. Judge the result by both the lower-load 1×1 rows and the compute-bound 4×2/8×4 rows. These are completed-frame service intervals; LCD scanout cadence and subjective smoothness are separate observations.", "",
              "The raw evidence and exact build provenance remain in the sibling baseline/candidate cohort directories and `build-manifest.json`.", ""]
    (args.output / "README.md").write_text("\n".join(lines), encoding="utf-8")
    print(json.dumps({key: summary[key] for key in (
        "status", "parameter_tuples", "all_frame_hashes_match", "all_gram_snapshots_match",
        "all_heap_checks_pass", "all_workloads_faster")}, indent=2))


if __name__ == "__main__":
    main()
