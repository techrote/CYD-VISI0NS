"""Read-only replay of the closed baseline Stellar fixed-N1 capture."""
from __future__ import annotations

import importlib.util
import json
from pathlib import Path

HERE = Path(__file__).resolve().parent
EVIDENCE = HERE.parents[1]
CAPTURE = EVIDENCE / "capture.py"
RUN = EVIDENCE / "stellar-baseline-a1-002"
RESULTS = RUN / "results.json"
UART = RUN / "uart.jsonl"

spec = importlib.util.spec_from_file_location("radiance_capture_replay", CAPTURE)
assert spec is not None and spec.loader is not None
rig = importlib.util.module_from_spec(spec)
spec.loader.exec_module(rig)


def require(condition: bool, message: str) -> None:
    if not condition:
        raise AssertionError(message)


result = rig.load_json(RESULTS)
require(result.get("outcome") == "CAPTURED_AND_AUDITED", "closed capture did not pass all gates")
require(result.get("mode") == "stellar-once", "capture mode differs")
require(result.get("profile", {}).get("profile") == "baseline", "capture profile differs")
require(result.get("postrun_host_freeze") == "PASS_UNCHANGED", "host input freeze did not close cleanly")
require(result.get("candidate_source_fingerprint_before") == result.get("candidate_source_fingerprint_after"),
        "candidate source fingerprint changed across capture")

package = rig.load_package("baseline")
installation = rig.load_install_receipt(Path(result["installation"]["path"]), package)
require(installation == result["installation"], "retained baseline install receipt changed")
native, native_index, native_record = rig.load_native_manifest()
require(result["native_oracles"] == native_record, "native oracle manifest/provenance differs")

paths = rig.capture_input_paths(package, installation, native_index)
live_freeze = rig.snapshot_inputs(paths)
require(live_freeze == result["prelaunch_host_freeze"], "prelaunch host hash+mtime snapshot differs")
require(rig.current_firmware_fingerprint() == (rig.SOURCE_COMMIT, rig.SOURCE_TREE, False),
        "candidate source is no longer the pinned clean tree")

initial = result["initial_status"]
rig.validate_bundle(initial, package, expected={}, strict_profile=False)
rig.validate_live_install_slot(initial, installation, package)
require(initial["status"]["arena_used"] == 101376,
        "initial default Amber status unexpectedly used a Radiance-sized arena")
transactions = result["transactions"]
require(len(transactions) == 1 + len(rig.GLOBAL_COMMANDS) + 4,
        "unexpected setup/configuration transaction count")
require(transactions[0]["command"] == "status" and transactions[0]["bundle"] == initial,
        "first read-only status transaction differs")
require(all(row["command"] != "model default" for row in transactions),
        "unsupported global model command was sent")

expected_state: dict = {}
previous = initial
for row, (command, changes) in zip(
        transactions[1:1 + len(rig.GLOBAL_COMMANDS)], rig.GLOBAL_COMMANDS, strict=True):
    require(row["command"] == command, "global command order differs")
    expected_state.update(changes)
    rig.validate_bundle(row["bundle"], package, expected=expected_state, request_id=row["request_id"])
    for field in ("input_drops", "telemetry_drops"):
        rig._exact(row["bundle"]["status"], field, previous["status"][field],
                   "loss counter during global setup")
    previous = row["bundle"]
global_expected = {key: value for key, value in rig.COMMON_STATUS.items() if key != "model"}
require(expected_state == global_expected, "global command fold differs from COMMON_STATUS minus model")
require(result["fixed_runtime_profile"] == global_expected, "saved fixed runtime profile differs")

case = rig.cases_for("stellar-once", "baseline")[0]
case_row = result["cases"][0]
for field in ("scene", "preset", "palette", "seed", "steps", "arena_bytes", "repeat", "cohort_ordinal"):
    require(case_row[field] == case[field], "planned Stellar case differs at " + field)
case_state = dict(expected_state)
for command, changes in (
        ("scene " + case["scene"], {"scene": case["scene"], "preset": 0,
                                    "seed": case["seed"], "model": "default"}),
        ("preset " + str(case["preset"]), {"preset": case["preset"]}),
        ("palette " + str(case["palette"]), {"palette": case["palette"]}),
):
    row = next(item for item in transactions if item["command"] == command)
    case_state.update(changes)
    rig.validate_bundle(row["bundle"], package, expected=case_state, request_id=row["request_id"])
    if command == "palette " + str(case["palette"]):
        configured = row["bundle"]

bench_tx = [row for row in transactions if row["command"] == f"bench {rig.SAMPLES}"]
require(len(bench_tx) == 1, "exactly one Stellar benchmark command is required")
cohort = result["cohorts"][0]
oracle_key = (case["scene"], case["preset"], case["palette"], case["seed"], rig.APP_STEP_END)
summary = rig.validate_timed(cohort, case, package, native_index[oracle_key])
require(cohort["configured_status"] == configured, "configured status bundle differs")
require(cohort["summary"] == summary, "saved sample summary differs from recomputation")
require(bench_tx[0]["frame_hash"] == cohort["end"]["frame_hash"] and
        bench_tx[0]["state_hash"] == cohort["end"]["state_hash"],
        "saved transaction endpoint differs from bench_end")

require(rig.sha256(UART) == result["raw_uart_sha256"], "raw UART file hash differs")
windows = result["no_tx_windows"]
require(len(windows) == 1, "one persistent no-TX window is required")
audit = rig.audit_raw_uart(
    UART,
    [{"request_id": row["request_id"], "command": row["command"]} for row in transactions],
    windows,
)
require(audit == result["raw_uart_audit"], "independent raw UART replay differs from saved audit")
window = windows[0]
require(window["state"] == "CLOSED" and window["tx_blocked"] is True,
        "timed no-TX window did not close with TX blocked")
require(type(window["start_ns"]) is int and type(window["end_ns"]) is int and
        window["elapsed_ns"] == window["end_ns"] - window["start_ns"],
        "persistent window bounds are invalid")

require(result["actual_serial_settings"]["timestamp_clock"] == "time.monotonic_ns()-Link.start_ns",
        "raw UART/window clock origin differs")
require(result["profile"]["image_sha256"] == rig.PROFILES["baseline"]["image_sha256"],
        "captured baseline application hash differs")
require(result["target"]["image_sha256"] == package["image_sha256"],
        "target identity app image differs from retained baseline package")

report = dict(
    schema=1,
    outcome="PASS_INDEPENDENT_OFFLINE_REPLAY",
    scope="Replayed saved baseline Stellar status/configuration, fixed-N1 samples, native endpoint, UART quartets, no-TX bounds, and frozen host inputs; no device access",
    capture_results_sha256=rig.sha256(RESULTS),
    raw_uart_sha256=rig.sha256(UART),
    package=dict(profile="baseline", image_sha256=package["image_sha256"], image_bytes=package["image_bytes"],
                 source_commit=rig.SOURCE_COMMIT, source_tree_sha256=rig.SOURCE_TREE),
    initial_status=dict(scene=initial["status"]["scene"], arena_used=initial["status"]["arena_used"],
                        live_running_offset=initial["ota_status"]["running_offset"],
                        receipt_running_offset=installation["installation_snapshot"]["running_offset"],
                        receipt_slot_match=True),
    global_setup=dict(commands=[row["command"] for row in transactions[1:1 + len(rig.GLOBAL_COMMANDS)]],
                                expected_fold=global_expected,
                                actual_status_quartets=1 + len(rig.GLOBAL_COMMANDS),
                                model_command_sent=False, amber_arena_stable=True),
    cohort=dict(scene=case["scene"], preset=case["preset"], palette=case["palette"], seed=case["seed"],
                app_step_end=rig.APP_STEP_END, interval_p50_us=summary["interval_p50_us"],
                interval_p95_us=summary["interval_p95_us"], interval_p99_us=summary["interval_p99_us"],
                interval_max_us=summary["interval_max_us"], sim_p50_us=summary["sim_p50_us"],
                raster_p50_us=summary["raster_p50_us"], present_p50_us=summary["present_p50_us"],
                frame_hash=summary["frame_hash"], state_hash=summary["state_hash"],
                native_frame_hash=native_index[oracle_key]["frame_hash"],
                native_state_hash=native_index[oracle_key]["state_hash"],
                samples=summary["samples"], warmup_frames=summary["warmup_frames"]),
    raw_uart_replay=audit,
    no_tx_window=window,
    host_input_freeze=dict(paths=len(paths), prelaunch_matches_current=True,
                           source_fingerprint_matches=True),
    candidate_capture_adapter_sha256=result["capture_adapter_sha256"],
    native_oracle_manifest_sha256=native_record["sha256"],
    physical_claims="none; firmware timing/software output only, no LCD or optical claim",
)

destination = HERE / "replay-result.json"
destination.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8", newline="\n")
print(json.dumps(report, indent=2))
