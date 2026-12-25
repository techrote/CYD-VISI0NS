"""Strict closed-capture and candidate native-output audit for batch comparisons."""
from __future__ import annotations

import argparse
import csv
import json
from pathlib import Path

import batch_compare_rig as rig


def _equal_saved(left, right, label: str) -> None:
    rig.demand(
        json.dumps(left, sort_keys=True, separators=(",", ":"), allow_nan=False)
        == json.dumps(right, sort_keys=True, separators=(",", ":"), allow_nan=False),
        "saved/raw/derived mismatch: " + label,
    )


def command_changes(command: str) -> dict:
    parts = command.split()
    name = parts[0]
    fields = {
        "prepare": "prepare_before_wait",
        "hud": "hud",
        "cap": "cap_fps",
        "damage": "damage",
        "transport": "transport",
        "pipeline": "strip_rows",
        "parallel": "parallel",
        "compute": "compute",
        "pause": "paused",
        "batch": "batch_updates",
        "benchsteps": "bench_steps",
        "palette": "palette",
        "preset": "preset",
    }
    if name in fields:
        value = parts[1] if name == "transport" else bool(int(parts[1])) if name in (
            "prepare", "hud", "damage", "parallel", "compute", "pause", "batch"
        ) else int(parts[1])
        change = {fields[name]: value}
        if name == "preset":
            change.update(x=0.5, y=0.5)
        return change
    if name == "scene":
        rows = [row for row in rig.CATALOG["presets"] if row["scene"] == parts[1]]
        rig.demand(bool(rows), "scene outside reviewed 72-preset catalog")
        return dict(scene=parts[1], preset=0, seed=rows[0]["seed"], model="default", x=0.5, y=0.5)
    if command == "horizon auto":
        return {"horizon_override_row": -1}
    if name == "params":
        return dict(x=float(parts[1]), y=float(parts[2]))
    if command == "status":
        return {}
    raise ValueError("unplanned configuration command: " + command)


def planned_transactions(profile: str, repeats: int) -> list[dict]:
    expected = [dict(command="status", kind="status")]
    expected.extend(dict(command=command, kind="status") for command, _ in rig.GLOBAL_COMMANDS)
    timed_command = "bench 96" if rig.protocol(profile) == "fixed" else "trace 96"
    for case in rig.plan(profile, repeats):
        from capture import _planned_configuration
        expected.extend(dict(command=command, kind="status") for command, _ in _planned_configuration(case))
        expected.append(dict(command=timed_command, kind="timed"))
    return expected


def structure(data: dict, package: dict, installation: dict, raw: dict) -> list[tuple[dict, int]]:
    profile = data.get("profile")
    repeats = data.get("repeats")
    protocol = rig.protocol(profile)
    plan = rig.plan(profile, repeats)
    expected_outcome = "CAPTURED_PENDING_ANALYSIS" if protocol == "fixed" else "CAPTURED_PENDING_NATIVE"
    rig.demand(data.get("outcome") == expected_outcome and data.get("finished_utc"), "capture is incomplete")
    rig.demand(data.get("invalid_attempts") == [], "capture contains invalid or retried attempts")
    rig.demand(data.get("port") == rig.PORT, "capture used the reserved root COM port name differently")
    rig.demand(type(data.get("dtr")) is bool and data["dtr"] is False and
               type(data.get("rts")) is bool and data["rts"] is False, "capture DTR/RTS state differs")
    _equal_saved(data.get("hardware_contract"), rig.HARDWARE_CONTRACT, "physical board/clock/memory contract")
    _equal_saved(data.get("build_contract"), rig.BUILD_CONTRACT, "firmware build environment contract")
    _equal_saved(data.get("approved_candidate_source"), rig.APPROVED_CANDIDATE_SOURCE, "root-approved candidate source fingerprint")
    _equal_saved(data.get("rig_package"), package, "candidate package")
    _equal_saved(data.get("rig_installation"), installation, "retained installation")
    rig.demand(data.get("source_tree_sha256") == package["source_tree_sha256"] and
               data.get("firmware_sha256") == package["image_sha256"], "capture candidate identity differs")
    rig.demand(rig.digest(rig.CATALOG_PATH) == data.get("catalog_sha256"), "reviewed catalog changed after capture")
    rig.demand(rig.digest(rig.REPRESENTATIVE_PATH) == data.get("representatives_sha256"), "representative selection changed after capture")
    rig.demand(rig.digest(rig.HERE / "SOURCE-LINEAGE.json") == data.get("source_lineage_sha256"), "lineage receipt changed after capture")
    _equal_saved(data.get("optional_batch_patch_inputs"), rig.OPTIONAL_BATCH_PATCH_INPUTS, "reviewed optional patch inputs")
    _equal_saved(data.get("rig_plan"), plan, "complete capture plan")
    rig.demand(len(data.get("cohorts", [])) == len(plan), "incomplete requested cohort plan")
    rig.demand(data.get("samples_per_cohort") == 96 and data.get("warmup_frames") == 30, "capture sample/warmup count differs")

    actual_transactions = [{key: row[key] for key in ("command", "kind")} for row in data["transactions"]]
    _equal_saved(actual_transactions, planned_transactions(profile, repeats), "complete transaction order")
    raw_transactions = [{key: row[key] for key in ("request_id", "command")} for row in data["transactions"]]
    _equal_saved(raw.get("transactions"), raw_transactions, "raw TX order")
    raw_cohort_order = [cohort["begin"]["request_id"] for cohort in data["cohorts"]]
    _equal_saved(list(raw.get("cohorts", {})), raw_cohort_order, "raw timed cohort order")
    cohort_by_id = {cohort["begin"]["request_id"]: cohort for cohort in data["cohorts"]}
    rig.demand(len(cohort_by_id) == len(plan), "duplicate timed request id")

    expected = {}
    previous_status = None
    mode_state = None
    steps_state = None
    cohort_index = 0
    rows: list[tuple[dict, int]] = []
    exact_outputs: dict[tuple, set[tuple]] = {}
    status_ids = set()
    timed_ids = []

    for transaction in data["transactions"]:
        request_id = transaction["request_id"]
        raw_status = raw.get("statuses", {}).get(request_id)
        rig.demand(raw_status is not None, "raw transaction lacks its full response quartet")
        if transaction["kind"] == "timed":
            timed_ids.append(request_id)
            cohort_value = cohort_by_id[request_id]
            case = plan[cohort_index]
            cohort_index += 1
            for key, value in case.items():
                rig.demand(type(cohort_value["case"].get(key)) is type(value) and cohort_value["case"][key] == value,
                           "saved profile/ABBA case order mismatch: " + key)
            configured_bundle = cohort_value["configured_status"]
            _equal_saved(configured_bundle, previous_status, "immediately preceding configured status")
            _equal_saved(cohort_value["post_status"], raw_status, "post-end status quartet")
            _equal_saved(raw.get("cohorts", {}).get(request_id),
                         {key: cohort_value[key] for key in ("begin", "samples", "end")}, "saved timed raw bodies")
            case_with_baseline = cohort_value["case"]
            rig.demand(case_with_baseline.get("telemetry_drops_baseline") == configured_bundle["status"]["telemetry_drops"],
                       "saved timed telemetry baseline differs")
            _equal_saved(transaction.get("command"), "bench 96" if protocol == "fixed" else "trace 96", "timed command")
            bundle = raw_status
            mode_state = case["batch_updates"]
            steps_state = case["bench_steps"]
            rig.identity(bundle, package, mode_state, steps_state, expected)
            final_steps = rig.cohort(cohort_value, package, profile)
            rig.demand(cohort_value.get("final_App_steps") == final_steps, "saved final App step differs")
            if protocol == "fixed":
                key = (case["scene"], case["preset"], case["palette"], case["seed"], final_steps)
                exact_outputs.setdefault(key, set()).add((cohort_value["end"]["frame_hash"], cohort_value["end"]["state_hash"]))
            previous_status = bundle
            rows.append((cohort_value, final_steps))
        else:
            rig.demand(transaction["kind"] == "status", "unknown transaction kind")
            _equal_saved(transaction.get("bundle"), raw_status, "saved status quartet")
            expected.update(command_changes(transaction["command"]))
            if transaction["command"].startswith("batch "):
                mode_state = bool(int(transaction["command"].split()[1]))
            if transaction["command"].startswith("benchsteps "):
                steps_state = int(transaction["command"].split()[1])
            bundle = raw_status
            rig.identity(bundle, package, mode_state, steps_state, expected)
            status_ids.add(request_id)
            previous_status = bundle

    # Recheck counter continuity independently in transaction order, including
    # the post-end quartets attached to timed commands.
    previous = None
    for transaction in data["transactions"]:
        bundle = raw["statuses"][transaction["request_id"]]
        if previous is not None:
            for field in ("telemetry_drops", "input_drops"):
                rig.demand(bundle["status"][field] == previous["status"][field], "loss counter changed between transactions: " + field)
            for field in ("dropped_steps", "clamped_simulation_us"):
                rig.demand(bundle["status"][field] >= previous["status"][field], "lifetime counter regressed: " + field)
        previous = bundle

    _equal_saved(data.get("initial_status"), raw["statuses"].get(data["transactions"][0]["request_id"]), "initial status")
    _equal_saved(data.get("final_status"), raw["statuses"].get(data["transactions"][-1]["request_id"]), "final status")
    rig.demand(set(raw.get("statuses", {})) == status_ids | set(timed_ids), "raw UART contains missing or extra responses")
    if protocol == "fixed":
        rig.demand(all(len(outputs) == 1 for outputs in exact_outputs.values()),
                   "same fixed final endpoint diverged across batch modes or ABBA positions")
        expected_endpoints = rig.required_native_keys(profile, repeats)
        rig.demand(set(exact_outputs) == expected_endpoints, "fixed endpoint set differs from the planned unique native outputs")
    return rows


def _freeze_check(path: Path, capture: Path, data: dict) -> dict:
    receipt_path = path.resolve() / "receipt.json"
    receipt = json.loads(receipt_path.read_text(encoding="utf-8"))
    rig.demand(receipt.get("outcome") == "CAPTURE_AND_SOURCE_FREEZE_PASS", "source-freeze receipt did not pass")
    rig.demand(receipt.get("changed_sources") == [], "host source changed during capture")
    rig.demand(receipt.get("firmware_fingerprint_before") == receipt.get("firmware_fingerprint_after"), "firmware inputs changed during capture")
    rig.demand(receipt.get("capture_output_path") == str(capture.resolve()) == data.get("capture_output_path"),
               "source-freeze receipt belongs to a different capture output")
    rig.demand(data.get("tool_freeze_receipt_path") == str(receipt_path), "capture did not record the matching prelaunch source-freeze receipt")
    rig.demand(receipt.get("capture_profile") == data.get("profile") and receipt.get("capture_repeats") == data.get("repeats"),
               "source-freeze receipt belongs to a different profile/repeat plan")
    rig.demand(receipt.get("candidate_package_path") == data.get("rig_package", {}).get("path"),
               "source-freeze receipt belongs to a different candidate package")
    rig.demand(receipt.get("install_receipt_path") == data.get("rig_installation", {}).get("path"),
               "source-freeze receipt belongs to a different retained installation")
    snapshots = receipt.get("files", {})
    for relative, record in snapshots.items():
        live = rig.ROOT / Path(relative)
        snapshot = path.resolve() / "sources" / Path(relative)
        rig.demand(snapshot.is_file() and rig.digest(snapshot) == record["sha256"], "saved host source snapshot changed: " + relative)
        rig.demand(live.is_file() and rig.digest(live) == record["sha256"] and live.stat().st_mtime_ns == record["mtime_ns"],
                   "live host source changed after capture: " + relative)
    for relative, sha in data.get("host_tool_sha256", {}).items():
        rig.demand(snapshots.get(relative, {}).get("sha256") == sha, "capture tool hash differs from frozen source receipt: " + relative)
    rig.demand(receipt.get("child_exit_code") == 0 and not receipt.get("protocol_closure_uncertain", False), "frozen capture child did not close cleanly")
    return {"path": str(receipt_path), "sha256": rig.digest(receipt_path), "files": len(snapshots), "outcome": receipt["outcome"]}


def audit(data: dict, package: dict, installation: dict, raw: dict, native: dict, index: dict,
          native_record: dict) -> dict:
    pairs = structure(data, package, installation, raw)
    profile = data["profile"]
    protocol = rig.protocol(profile)
    rig.validate_profile_oracles(profile, data["repeats"], native, index)
    if protocol == "fixed":
        _equal_saved(data.get("native_oracles"), native_record, "pre-capture native manifest")
    else:
        rig.demand(native.get("capture_results_sha256") == rig.digest(Path(data["capture_path"]) / "results.json") and
                   native.get("capture_uart_sha256") == rig.digest(Path(data["capture_path"]) / "uart.jsonl"),
                   "trace native references bind a different closed capture")
        expected_dynamic = {
            rig.oracle_key(cohort_value["begin"]["scene"], cohort_value["begin"]["preset"],
                           cohort_value["begin"]["palette"], cohort_value["begin"]["seed"], final_steps)
            for cohort_value, final_steps in pairs
        }
        rig.demand(set(index) == expected_dynamic, "trace native reference set differs from actual captured endpoints")

    rows = []
    comparisons = []
    trace_counters = []
    batch_keys = {}
    for cohort_value, final_steps in pairs:
        case = cohort_value["case"]
        rig.check_native(cohort_value, final_steps, index)
        row = {key: case[key] for key in (
            "donor_pr", "name", "scene", "preset", "palette", "seed", "batch_updates", "bench_steps", "cap_fps", "repeat", "abba_slot"
        )}
        row.update(final_App_steps=final_steps, **rig.summary(cohort_value["samples"]))
        row.update(
            warmup_frames=30,
            sample_index_first=cohort_value["samples"][0]["i"],
            sample_index_last=cohort_value["samples"][-1]["i"],
            min_heap_free=min(sample["heap_free"] for sample in cohort_value["samples"]),
            min_largest_block=min(sample["largest_block"] for sample in cohort_value["samples"]),
            generated_pixels_per_sample=76800,
            transmitted_pixels_per_sample=76800,
            submissions_per_sample=15,
            skipped_tiles_total=sum(sample["skipped_tiles"] for sample in cohort_value["samples"]),
            configured_telemetry_drops=cohort_value["configured_status"]["status"]["telemetry_drops"],
            post_telemetry_drops=cohort_value["post_status"]["status"]["telemetry_drops"],
            configured_input_drops=cohort_value["configured_status"]["status"]["input_drops"],
            post_input_drops=cohort_value["post_status"]["status"]["input_drops"],
            owner_stack_hwm_bytes=cohort_value["post_status"]["status"]["loop_stack_hwm_bytes"],
            worker_stack_hwm_bytes=cohort_value["post_status"]["status"]["worker_stack_hwm_bytes"],
            final_frame_hash=cohort_value["end"]["frame_hash"],
            final_state_hash=cohort_value["end"]["state_hash"],
        )
        rows.append(row)
        group_key = (case["donor_pr"], case["scene"], case["preset"], case["repeat"])
        batch_keys.setdefault(group_key, {}).setdefault(case["batch_updates"], []).append(row)
        if protocol == "trace":
            begin, end = cohort_value["begin"], cohort_value["end"]
            trace_counters.append(dict(
                request_id=begin["request_id"], donor_pr=case["donor_pr"], scene=case["scene"], preset=case["preset"],
                repeat=case["repeat"], abba_slot=case["abba_slot"], batch_updates=case["batch_updates"], cap_fps=case["cap_fps"],
                warmup_steps=end["app_step_collect_begin"], measured_steps=end["app_step_end"] - end["app_step_collect_begin"],
                final_App_steps=final_steps,
                measured_dropped_steps=end["dropped_steps_end"] - end["dropped_steps_collect_begin"],
                measured_clamped_simulation_us=end["clamped_simulation_us_end"] - end["clamped_simulation_us_collect_begin"],
                whole_trace_dropped_steps=end["dropped_steps_end"] - begin["dropped_steps_begin"],
                whole_trace_clamped_simulation_us=end["clamped_simulation_us_end"] - begin["clamped_simulation_us_begin"],
                measured_app_step_delta=end["app_step_end"] - end["app_step_collect_begin"],
            ))

    for key, modes in batch_keys.items():
        if set(modes) != {False, True}:
            continue
        off_rows, on_rows = modes[False], modes[True]
        expected_pair_count = 1 if profile == "smoke" else 2
        rig.demand(len(off_rows) == len(on_rows) == expected_pair_count,
                   "paired profile has the wrong number of off/on cohorts per representative/repeat")
        off_median = sorted(row["interval_p50_us"] for row in off_rows)[0:]
        on_median = sorted(row["interval_p50_us"] for row in on_rows)[0:]
        off_p50 = sum(off_median) / len(off_median)
        on_p50 = sum(on_median) / len(on_median)
        comparison = dict(
            donor_pr=key[0], scene=key[1], preset=key[2], repeat=key[3],
            off_cohorts=len(off_rows), on_cohorts=len(on_rows),
            interval_p50_off_mean_us=off_p50, interval_p50_on_mean_us=on_p50,
            interval_p50_on_minus_off_us=on_p50 - off_p50,
            interval_p50_off_to_on_reduction_percent=100.0 * (1.0 - on_p50 / off_p50),
            interval_p95_off_max_us=max(row["interval_p95_us"] for row in off_rows),
            interval_p95_on_max_us=max(row["interval_p95_us"] for row in on_rows),
            interval_max_off_max_us=max(row["interval_max_us"] for row in off_rows),
            interval_max_on_max_us=max(row["interval_max_us"] for row in on_rows),
            steps_off=sorted(row["supplied_simulation_steps"] for row in off_rows),
            steps_on=sorted(row["supplied_simulation_steps"] for row in on_rows),
            final_steps_off=sorted(row["final_App_steps"] for row in off_rows),
            final_steps_on=sorted(row["final_App_steps"] for row in on_rows),
        )
        if protocol == "fixed":
            expected_endpoints = [504] * expected_pair_count
            rig.demand(comparison["final_steps_off"] == comparison["final_steps_on"] == expected_endpoints,
                       "fixed comparison endpoints differ")
            comparison["endpoint_relation"] = "same 504-step native endpoint"
        else:
            comparison["endpoint_relation"] = "actual endpoints may differ; this is a timing/work comparison, not same-pixel A/B"
        comparisons.append(comparison)

    scope = (
        "Fixed N4 exact-endpoint software timing; all batch modes finish at 504 App steps and match candidate native frame/state oracles. No LCD GRAM/optical result."
        if protocol == "fixed" else
        "Cap-30 interactive accumulator timing; each cohort is checked against a fresh native reference at its actual final App step. Batch modes can do different simulation work; no same-pixel ordinary A/B or LCD GRAM/optical claim."
    )
    return dict(
        outcome="TIMING_AND_NATIVE_EVIDENCE_VALID",
        profile=profile,
        protocol=protocol,
        cohorts=len(pairs),
        samples=96 * len(pairs),
        groups=rows,
        comparisons=comparisons,
        trace_counters=trace_counters,
        package=package,
        installation=installation,
        native_oracles=native_record,
        results_sha256=rig.digest(Path(data["capture_path"]) / "results.json"),
        uart_sha256=rig.digest(Path(data["capture_path"]) / "uart.jsonl"),
        scope=scope,
    )


def _write_csv(path: Path, rows: list[dict]) -> None:
    if not rows:
        return
    fields = list(dict.fromkeys(key for row in rows for key in row))
    with path.open("x", newline="", encoding="utf-8") as stream:
        writer = csv.DictWriter(stream, fieldnames=fields)
        writer.writeheader()
        writer.writerows(rows)


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--capture", type=Path, required=True)
    parser.add_argument("--package", type=Path, required=True)
    parser.add_argument("--install-receipt", type=Path, required=True)
    parser.add_argument("--oracle-manifest", type=Path, required=True)
    parser.add_argument("--tool-freeze", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()

    package = rig.load_package(args.package, physical_candidate=True)
    installation = rig.candidate_install(args.install_receipt, package)
    native, index, native_record = rig.native_manifest(args.oracle_manifest, package)
    capture_path = args.capture.resolve()
    data_path = capture_path / "results.json"
    uart_path = capture_path / "uart.jsonl"
    data = json.loads(data_path.read_text(encoding="utf-8"))
    data["capture_path"] = str(capture_path)
    raw = rig.raw_uart(uart_path, rig.protocol(data["profile"]))
    rig.demand(data.get("rig_installation") == installation, "retained install record differs")
    rig.demand(data.get("raw_uart_sha256") == rig.digest(uart_path), "raw UART file hash differs from capture receipt")
    _freeze_check(args.tool_freeze, capture_path, data)
    if rig.protocol(data["profile"]) == "fixed":
        rig.demand(data.get("native_oracles") == native_record, "fixed capture native manifest differs")
    else:
        rig.demand(native.get("capture_results_sha256") == rig.digest(data_path) and
                   native.get("capture_uart_sha256") == rig.digest(uart_path), "trace references are not bound to this closed capture")
    result = audit(data, package, installation, raw, native, index, native_record)
    result["tool_freeze"] = {"path": str((args.tool_freeze.resolve() / "receipt.json")),
                             "sha256": rig.digest(args.tool_freeze.resolve() / "receipt.json")}
    result["native_manifest_input"] = native_record

    output = args.output.resolve()
    rig.demand(output.is_relative_to(rig.HERE), "analysis output must remain beneath the new batch-comparison folder")
    output.mkdir(parents=True, exist_ok=False)
    _write_csv(output / "groups.csv", result["groups"])
    _write_csv(output / "comparisons.csv", result["comparisons"])
    _write_csv(output / "trace_counters.csv", result["trace_counters"])
    rig.atomic_json(output / "analysis.json", result)
    print(f"{result['outcome']}: {result['cohorts']} cohorts, {result['samples']} samples; {result['scope']}")


if __name__ == "__main__":
    main()
