"""Offline replay and ABBA summary for closed fixed-N1 Radiance runs."""
from __future__ import annotations

import argparse
from collections import defaultdict
import importlib.util
import json
import math
from pathlib import Path
import sys

HERE = Path(__file__).resolve().parent
EVIDENCE = HERE.parents[1]
CAPTURE = EVIDENCE / "capture.py"
EXPECTED_PHASES = ("A1", "B1", "B2", "A2")
PHASE_PROFILE = {"A1": "baseline", "B1": "combined", "B2": "combined", "A2": "baseline"}
TIMING_FIELDS = (
    "sim_us", "raster_us", "compose_us", "submit_us", "wait_us", "present_us",
    "main_render_us", "worker_render_us", "join_us", "service_gap_us", "service_us",
    "compare_us", "transfer_ownership_us", "completion_observed_us", "prepare_us",
)
DEADLINE_DEFAULT_US = 83333
HARD_LOWER_BOUND_10FPS_US = 100000

spec = importlib.util.spec_from_file_location("radiance_abba_capture", CAPTURE)
if spec is None or spec.loader is None:
    raise RuntimeError("cannot load pinned Radiance capture validator")
rig = importlib.util.module_from_spec(spec)
spec.loader.exec_module(rig)


def require(condition: bool, message: str) -> None:
    if not condition:
        raise ValueError(message)


def read_json(path: Path) -> dict:
    return rig.load_json(path)


def percentile_summary(values: list[int]) -> dict:
    require(bool(values) and all(type(value) is int for value in values), "integer sample series required")
    ordered = sorted(values)
    return dict(
        p50=ordered[(len(ordered) - 1) // 2],
        p95=ordered[math.ceil(0.95 * len(ordered)) - 1],
        p99=ordered[math.ceil(0.99 * len(ordered)) - 1],
        min=ordered[0],
        max=ordered[-1],
    )


def paths_from_snapshot(saved: dict) -> tuple[Path, ...]:
    paths = []
    for name in saved:
        path = Path(name)
        paths.append(path if path.is_absolute() else (rig.ROOT / path).resolve())
    return tuple(paths)


def validate_global_commands(result: dict, package: dict) -> dict:
    transactions = result["transactions"]
    require(len(transactions) >= 1 + len(rig.GLOBAL_COMMANDS), "capture omits initial/global commands")
    require(transactions[0]["command"] == "status", "first host command was not read-only status")
    initial = result["initial_status"]
    require(transactions[0].get("bundle") == initial, "initial status/bundle evidence differs")
    rig.validate_bundle(initial, package, expected={}, strict_profile=False)
    installation = rig.load_install_receipt(Path(result["installation"]["path"]), package)
    require(installation == result["installation"], "retained install receipt differs")
    rig.validate_live_install_slot(initial, installation, package)

    expected: dict = {}
    previous = initial
    for row, (command, changes) in zip(
            transactions[1:1 + len(rig.GLOBAL_COMMANDS)], rig.GLOBAL_COMMANDS, strict=True):
        require(row["command"] == command, "global setup command order differs")
        require(command != "model default", "unsupported model command appeared in global setup")
        expected.update(changes)
        rig.validate_bundle(row["bundle"], package, expected=expected, request_id=row["request_id"])
        for field in ("input_drops", "telemetry_drops"):
            rig._exact(row["bundle"]["status"], field, previous["status"][field],
                       "loss counter during global setup")
        previous = row["bundle"]
    target = {key: value for key, value in rig.COMMON_STATUS.items() if key != "model"}
    require(expected == target, "global setup fold differs from COMMON_STATUS minus model")
    require(result.get("fixed_runtime_profile") == target, "saved global runtime profile differs")
    return target


def summarize_cohort(phase: str, run_id: str, profile: str, result: dict,
                     case: dict, cohort: dict, summary: dict, deadline_us: int) -> dict:
    samples = cohort["samples"]
    intervals = [row["interval_us"] for row in samples]
    phases = {field: percentile_summary([row[field] for row in samples]) for field in TIMING_FIELDS}
    heap_free = [row["heap_free"] for row in samples]
    largest_block = [row["largest_block"] for row in samples]
    window = next(row for row in result["no_tx_windows"]
                  if row["request_id"] == cohort["begin"]["request_id"])
    def deadline_stats(period_us: int) -> dict:
        misses = sum(value > period_us for value in intervals)
        return dict(period_us=period_us, equivalent_fps=round(1_000_000 / period_us, 4),
                    misses=misses, samples=len(intervals), miss_percent=round(100 * misses / len(intervals), 2),
                    slack_at_observed_max_us=period_us - max(intervals),
                    interpretation="observed sample window only; not an all-times guarantee")

    return dict(
        phase=phase, run_id=run_id, profile=profile, mode=result["mode"],
        cohort_ordinal=case["cohort_ordinal"], repeat=case["repeat"],
        case=dict(scene=case["scene"], preset=case["preset"], palette=case["palette"], seed=case["seed"],
                  app_step_end=rig.APP_STEP_END),
        fixed_n1=dict(warmup_frames=rig.WARMUP_FRAMES, samples=rig.SAMPLES,
                      bench_steps=case["bench_steps"], batch_updates=case["batch_updates"]),
        interval_us=percentile_summary(intervals),
        deadline_12fps=deadline_stats(deadline_us),
        deadline_10fps_lower_bound=deadline_stats(HARD_LOWER_BOUND_10FPS_US),
        firmware_interval_fps_equivalent=round(1_000_000 / summary["interval_p50_us"], 4),
        timing_us=phases,
        memory_bytes=dict(heap_free_p50=percentile_summary(heap_free)["p50"], heap_free_min=min(heap_free),
                          largest_block_p50=percentile_summary(largest_block)["p50"],
                          largest_block_min=min(largest_block),
                          heap_min_status=cohort["post_status"]["status"]["heap_min"]),
        endpoint=dict(frame_hash=cohort["end"]["frame_hash"], state_hash=cohort["end"]["state_hash"],
                      scope=cohort["end"]["frame_hash_scope"],
                      native_rgb565le_sha256=cohort["native_oracle"]["rgb565le_sha256"],
                      native_frame_hash=cohort["native_oracle"]["frame_hash"],
                      native_state_hash=cohort["native_oracle"]["state_hash"]),
        no_tx_window=dict(request_id=window["request_id"], state=window["state"],
                          tx_blocked=window["tx_blocked"], start_ns=window["start_ns"],
                          end_ns=window["end_ns"], elapsed_ns=window["elapsed_ns"],
                          first_rx_ns=window["first_rx_ns"], last_rx_ns=window["last_rx_ns"],
                          event_count=window["end_event_index"] - window["start_event_index"]),
    )


def verify_run(entry: dict, deadline_us: int, native_index: dict) -> dict:
    run_id, phase = entry["run_id"], entry["phase"]
    run_dir = (HERE / entry["path"]).resolve()
    result_path, uart_path = run_dir / "results.json", run_dir / "uart.jsonl"
    result = read_json(result_path)
    require(result.get("outcome") == "CAPTURED_AND_AUDITED", run_id + " is not a closed passing capture")
    require(result.get("postrun_host_freeze") == "PASS_UNCHANGED", run_id + " host freeze did not pass")
    require(result.get("profile", {}).get("profile") == PHASE_PROFILE[phase], run_id + " profile/phase mismatch")
    require(result.get("target", {}).get("image_sha256") == result["profile"]["image_sha256"],
            run_id + " target/profile app hashes differ")
    package = rig.load_package(PHASE_PROFILE[phase])
    require(result["profile"]["image_sha256"] == package["image_sha256"], run_id + " package SHA differs")
    require(result["profile"]["manifest_sha256"] == package["manifest_sha256"], run_id + " package manifest differs")
    native, index, native_record = rig.load_native_manifest()
    require(result["native_oracles"] == native_record, run_id + " native oracle record differs")

    frozen = result.get("prelaunch_host_freeze")
    require(type(frozen) is dict and bool(frozen), run_id + " omitted prelaunch host freeze")
    current_freeze = rig.snapshot_inputs(paths_from_snapshot(frozen))
    require(current_freeze == frozen, run_id + " frozen input hashes/mtimes changed")
    require(result.get("candidate_source_fingerprint_before") == result.get("candidate_source_fingerprint_after"),
            run_id + " candidate source fingerprint changed")

    global_profile = validate_global_commands(result, package)
    planned = rig.cases_for(result["mode"], package["profile"])
    require(len(result["cases"]) == len(planned) == len(result["cohorts"]), run_id + " planned/cohort count differs")
    expected_commands = ["status", *[command for command, _ in rig.GLOBAL_COMMANDS]]
    for case in planned:
        expected_commands.extend(("scene " + case["scene"], "preset " + str(case["preset"]),
                                  "palette " + str(case["palette"]), f"bench {rig.SAMPLES}"))
    require([row["command"] for row in result["transactions"]] == expected_commands,
            run_id + " transaction sequence differs from its capture plan")
    require(rig.sha256(uart_path) == result.get("raw_uart_sha256"), run_id + " raw UART SHA differs")
    raw_audit = rig.audit_raw_uart(
        uart_path,
        [{"request_id": row["request_id"], "command": row["command"]} for row in result["transactions"]],
        result["no_tx_windows"],
    )
    require(raw_audit == result.get("raw_uart_audit"), run_id + " raw UART independent replay differs")
    require(raw_audit["samples"] == len(planned) * rig.SAMPLES, run_id + " raw sample count differs")

    global_tx_count = 1 + len(rig.GLOBAL_COMMANDS)
    expected_case_state = dict(global_profile)
    summarized = []
    for ordinal, (case, saved_case, cohort) in enumerate(zip(planned, result["cases"], result["cohorts"], strict=True)):
        for field in ("scene", "preset", "palette", "seed", "steps", "arena_bytes", "repeat", "cohort_ordinal"):
            require(saved_case[field] == case[field], run_id + f" case plan differs: {field}")
        for field in ("scene", "preset", "palette", "seed"):
            expected_case_state.pop(field, None)
        scene_command, preset_command, palette_command, _bench = expected_commands[
            global_tx_count + ordinal * 4: global_tx_count + (ordinal + 1) * 4]
        expected_case_state.update(scene=case["scene"], preset=0, seed=case["seed"], model="default")
        rig.validate_bundle(result["transactions"][global_tx_count + ordinal * 4]["bundle"], package,
                            expected=expected_case_state,
                            request_id=result["transactions"][global_tx_count + ordinal * 4]["request_id"])
        require(scene_command == "scene " + case["scene"], run_id + " scene command differs")
        expected_case_state["preset"] = case["preset"]
        rig.validate_bundle(result["transactions"][global_tx_count + ordinal * 4 + 1]["bundle"], package,
                            expected=expected_case_state,
                            request_id=result["transactions"][global_tx_count + ordinal * 4 + 1]["request_id"])
        require(preset_command == "preset " + str(case["preset"]), run_id + " preset command differs")
        expected_case_state["palette"] = case["palette"]
        configured = result["transactions"][global_tx_count + ordinal * 4 + 2]["bundle"]
        rig.validate_bundle(configured, package, expected=expected_case_state,
                            request_id=result["transactions"][global_tx_count + ordinal * 4 + 2]["request_id"])
        require(palette_command == "palette " + str(case["palette"]), run_id + " palette command differs")
        require(cohort["configured_status"] == configured, run_id + " configured status bundle differs")
        oracle_key = (case["scene"], case["preset"], case["palette"], case["seed"], rig.APP_STEP_END)
        summary = rig.validate_timed(cohort, case, package, index[oracle_key])
        require(cohort["summary"] == summary, run_id + " cohort summary differs from sample recomputation")
        require(cohort["native_oracle"]["frame_hash"] == index[oracle_key]["frame_hash"] and
                cohort["native_oracle"]["state_hash"] == index[oracle_key]["state_hash"] and
                cohort["native_oracle"]["rgb565le_sha256"] == index[oracle_key]["rgb565le_sha256"],
                run_id + " saved native endpoint metadata differs")
        summarized.append(summarize_cohort(phase, run_id, package["profile"], result,
                                           case, cohort, summary, deadline_us))

    return dict(phase=phase, run_id=run_id, mode=result["mode"], profile=package["profile"],
                image_sha256=package["image_sha256"], source_commit=rig.SOURCE_COMMIT,
                source_tree_sha256=rig.SOURCE_TREE, results_sha256=rig.sha256(result_path),
                raw_uart_sha256=rig.sha256(uart_path), raw_uart_replay=raw_audit,
                prelaunch_paths=len(frozen), frozen_inputs_pass=True, cohorts=summarized)


def aggregate(manifest_path: Path) -> dict:
    manifest = read_json(manifest_path)
    require(manifest.get("schema") == 1, "run manifest schema differs")
    expected_phases = manifest.get("expected_abba_phases", list(EXPECTED_PHASES))
    require(tuple(expected_phases) == EXPECTED_PHASES, "expected ABBA phase order differs")
    deadline_us = manifest.get("deadline_us", DEADLINE_DEFAULT_US)
    require(type(deadline_us) is int and deadline_us > 0, "deadline must be a positive integer in microseconds")
    entries = manifest.get("runs", [])
    require(type(entries) is list and bool(entries), "at least one closed run entry is required")
    phases = []
    for entry in entries:
        phase = entry.get("phase")
        require(phase in PHASE_PROFILE, "unknown ABBA phase: " + str(phase))
        if not phases or phases[-1] != phase:
            phases.append(phase)
    expected_prefix = list(EXPECTED_PHASES[:len(phases)])
    require(phases == expected_prefix, "run manifest is not in physical ABBA phase order")
    required_modes = {phase: {"stellar-repeat", "matrix"} for phase in EXPECTED_PHASES}

    native, native_index, native_record = rig.load_native_manifest()
    runs = [verify_run(entry, deadline_us, native_index) for entry in entries]
    modes_by_phase = {phase: {run["mode"] for run in runs if run["phase"] == phase} for phase in EXPECTED_PHASES}
    phase_coverage = {
        phase: dict(observed_modes=sorted(modes_by_phase[phase]),
                    required_modes=sorted(required_modes[phase]),
                    complete=required_modes[phase].issubset(modes_by_phase[phase]))
        for phase in EXPECTED_PHASES
    }
    abba_complete = phases == list(EXPECTED_PHASES) and all(row["complete"] for row in phase_coverage.values())
    all_cohorts = [cohort for run in runs for cohort in run["cohorts"]]
    endpoint_groups: dict[tuple, dict[str, list[dict]]] = defaultdict(lambda: defaultdict(list))
    for cohort in all_cohorts:
        case = cohort["case"]
        key = (case["scene"], case["preset"], case["palette"], case["seed"], case["app_step_end"])
        endpoint_groups[key][cohort["profile"]].append(cohort)
    comparisons = []
    mismatch_count = 0
    for key in sorted(endpoint_groups):
        variants = endpoint_groups[key]
        frames = {profile: sorted({row["endpoint"]["frame_hash"] for row in rows})
                  for profile, rows in variants.items()}
        states = {profile: sorted({row["endpoint"]["state_hash"] for row in rows})
                  for profile, rows in variants.items()}
        profile_unique = {profile: len(frames[profile]) == len(states[profile]) == 1
                          for profile in variants}
        cross_variant = "baseline" in variants and "combined" in variants
        equal = all(profile_unique.values()) and (not cross_variant or
                 (frames["baseline"] == frames["combined"] and states["baseline"] == states["combined"]))
        mismatch_count += 0 if equal else 1
        comparisons.append(dict(case=dict(scene=key[0], preset=key[1], palette=key[2], seed=key[3], steps=key[4]),
                                profile_windows={profile: len(rows) for profile, rows in variants.items()},
                                frame_hashes=frames, state_hashes=states,
                                same_within_and_across_variants=equal,
                                whole_frame_hash_scope="firmware full-window RGB565 FNV64; native endpoint also retains RGB565LE SHA256"))

    phase_case: dict[tuple, dict[str, list[dict]]] = defaultdict(lambda: defaultdict(list))
    for cohort in all_cohorts:
        case = cohort["case"]
        key = (case["scene"], case["preset"], case["palette"], case["seed"], case["app_step_end"])
        phase_case[key][cohort["phase"]].append(cohort)
    phase_comparisons = []
    for key in sorted(phase_case):
        rows_by_phase = phase_case[key]
        if "A1" not in rows_by_phase or "B1" not in rows_by_phase:
            continue
        medians = {phase: percentile_summary([row["interval_us"]["p50"] for row in rows])["p50"]
                   for phase, rows in rows_by_phase.items()}
        a1, b1 = medians["A1"], medians["B1"]
        phase_comparisons.append(dict(case=dict(scene=key[0], preset=key[1], palette=key[2], seed=key[3], steps=key[4]),
                                       cohort_counts={phase: len(rows) for phase, rows in rows_by_phase.items()},
                                       median_of_cohort_p50_us=medians,
                                       b1_minus_a1_us=b1 - a1,
                                       b1_change_percent=round(100 * (b1 - a1) / a1, 3),
                                       interpretation="firmware fixed-N1 frame interval only; not optical display cadence"))

    deadline_summary = {}
    for budget_name, field in (("target_12fps", "deadline_12fps"),
                               ("hard_lower_bound_10fps", "deadline_10fps_lower_bound")):
        by_phase = {}
        for phase in phases:
            phase_cohorts = [cohort for cohort in all_cohorts if cohort["phase"] == phase]
            samples = sum(cohort[field]["samples"] for cohort in phase_cohorts)
            misses = sum(cohort[field]["misses"] for cohort in phase_cohorts)
            by_phase[phase] = dict(samples=samples, misses=misses,
                                   miss_percent=round(100 * misses / samples, 2) if samples else 0.0,
                                   observed_max_us=max(cohort["interval_us"]["max"] for cohort in phase_cohorts),
                                   worst_slack_us=min(cohort[field]["slack_at_observed_max_us"]
                                                      for cohort in phase_cohorts))
        total_samples = sum(cohort[field]["samples"] for cohort in all_cohorts)
        total_misses = sum(cohort[field]["misses"] for cohort in all_cohorts)
        deadline_summary[budget_name] = dict(
            period_us=all_cohorts[0][field]["period_us"],
            equivalent_fps=all_cohorts[0][field]["equivalent_fps"],
            samples=total_samples, misses=total_misses,
            miss_percent=round(100 * total_misses / total_samples, 2) if total_samples else 0.0,
            observed_max_us=max(cohort["interval_us"]["max"] for cohort in all_cohorts),
            worst_slack_us=min(cohort[field]["slack_at_observed_max_us"] for cohort in all_cohorts),
            per_phase=by_phase,
            interpretation="observed fixed-N1 sample windows; not an all-times guarantee",
        )

    return dict(
        schema=1,
        outcome="PASS_CLOSED_RUN_REPLAY" if mismatch_count == 0 else "FAIL_ENDPOINT_MISMATCH",
        scope="Offline replay of closed Radiance fixed-N1 captures; never an LCD/optical cadence test",
        expected_abba_phases=list(EXPECTED_PHASES), observed_abba_phases=phases,
        abba_complete=abba_complete, phase_coverage=phase_coverage,
        deadline_budgets=dict(target_12fps_us=deadline_us,
                              hard_lower_bound_10fps_us=HARD_LOWER_BOUND_10FPS_US),
        deadline_summary=deadline_summary,
        deadline_semantics="observed sample-window interval misses and maxima only; no unbounded at-all-times guarantee",
        timing_semantics="p50/p95/p99/max are recomputed from each cohort's 96 samples; phase values are separate and may overlap, so do not add them",
        native_oracles=dict(sha256=native_record["sha256"], endpoint_count=native_record["endpoint_count"],
                            source_commit=rig.SOURCE_COMMIT, source_tree_sha256=rig.SOURCE_TREE,
                            native_features=native.get("native_features"), actual_catalog_identical=False),
        runs=runs, per_cohort=all_cohorts, endpoint_comparisons=comparisons,
        phase_timing_comparisons=phase_comparisons,
        a1_b1_timing_comparisons=phase_comparisons,
        endpoint_mismatch_cases=mismatch_count,
    )


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--manifest", type=Path, default=HERE / "runs.json")
    parser.add_argument("--output", type=Path, default=HERE / "aggregate-current.json")
    args = parser.parse_args()
    output = args.output.resolve()
    require(output.is_relative_to(HERE.resolve()), "analysis output must stay in this analysis folder")
    report = aggregate(args.manifest.resolve())
    output.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8", newline="\n")
    print(json.dumps(dict(outcome=report["outcome"], observed_abba_phases=report["observed_abba_phases"],
                          abba_complete=report["abba_complete"], run_count=len(report["runs"]),
                          cohort_count=len(report["per_cohort"]), deadline_budgets=report["deadline_budgets"],
                          deadline_summary=report["deadline_summary"],
                          endpoint_mismatch_cases=report["endpoint_mismatch_cases"],
                          a1_b1_timing_comparisons=report["a1_b1_timing_comparisons"],
                          output=str(output)), indent=2))
    return 0 if report["outcome"] == "PASS_CLOSED_RUN_REPLAY" else 2


if __name__ == "__main__":
    raise SystemExit(main())
