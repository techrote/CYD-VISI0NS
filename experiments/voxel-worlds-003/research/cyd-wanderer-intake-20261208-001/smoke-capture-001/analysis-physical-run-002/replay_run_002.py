#!/usr/bin/env python3
"""Independently replay the closed WANDERER smoke capture (read-only)."""

from __future__ import annotations

import hashlib
import json
import math
import re
from pathlib import Path


MISSION_REL = Path("experiments/voxel-worlds-003/research/cyd-wanderer-intake-20261208-001")
SMOKE_REL = MISSION_REL / "smoke-capture-001"
RUN_REL = SMOKE_REL / "physical-run-002"
EXPECTED_MAC = "b4:a6:4a:7a:fd:a8"
EXPECTED_COMMIT = "8a5cab55e814993361ba0aa3724746eacaa110a4"
EXPECTED_TREE = "3b75333361c2826498520ef2a18dd76845cc1bfa3039df050f2c4a949ace259e"
EXPECTED_APP = "b3d1c6150de5d8d716b009e31b24fcef4c80c5b12e6b45f55769395fc16fe4f2"
EXPECTED_INSTALL_RECEIPT = "2246eb69278f0a9e63b30fa0e6dd0e64b1305124a52c9fcf0dccc2dfebdecdad"
EXPECTED_ADAPTER = "27fdcf064af39ee579b849b31a0cc01fab89785ea1bdf210cdcdb964a3ca3798"
STATUS_ORDER = ("status", "wander_perf", "wander_pose", "touch_status", "resource_status", "ota_status")
TAGGED_TX = re.compile(rb"@([0-9]+) ([^\r\n]+)\n")
RAW_COMMANDS = {
    "fx 55", "fx 64", "fx 89", "steer left", "steer right", "steer reverse",
}


def reject_duplicate_pairs(pairs):
    output = {}
    for key, value in pairs:
        if key in output:
            raise ValueError(f"duplicate JSON key: {key!r}")
        output[key] = value
    return output


def load_json(path: Path):
    return json.loads(path.read_text(encoding="utf-8"), object_pairs_hook=reject_duplicate_pairs)


def sha256(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def require(condition: bool, message: str) -> None:
    if not condition:
        raise ValueError(message)


def repo_root() -> Path:
    here = Path(__file__).resolve()
    for parent in here.parents:
        if (parent / "AGENTS.md").is_file() and (parent / "experiments").is_dir():
            return parent
    raise RuntimeError("could not locate source244 worktree root")


def identity_check(bundle: dict, context: str) -> None:
    status = bundle["status"]
    ota = bundle["ota_status"]
    require(status["mac"] == EXPECTED_MAC, f"{context}: wrong live MAC")
    require(status["source"] == EXPECTED_COMMIT[:12], f"{context}: wrong source prefix")
    require(status["source_dirty"] is True, f"{context}: source_dirty changed")
    require(status["build_identity"] ==
            f"VISIONS_BUILD:{EXPECTED_COMMIT[:12]}:dirty:{EXPECTED_TREE}",
            f"{context}: build identity mismatch")
    require(status["board"] == "ESP32-2432S028R-ILI9341", f"{context}: wrong board")
    require(status["chip"] == "ESP32-D0WD-V3", f"{context}: wrong chip")
    require(status["flash_bytes"] == 4_194_304 and status["psram_bytes"] == 0,
            f"{context}: wrong flash/PSRAM profile")
    require(ota["source_commit"] == EXPECTED_COMMIT and ota["source_tree_sha256"] == EXPECTED_TREE,
            f"{context}: wrong OTA source/tree")
    require(ota["running_offset"] == 0x190000 and ota["selected_offset"] == 0x190000,
            f"{context}: wrong running/selected slot")
    require(ota["image_state"] == 2 and ota["state_result"] == 0 and
            ota["qualification_reject"] is False, f"{context}: image not VALID")


def main() -> int:
    root = repo_root()
    smoke = root / SMOKE_REL
    run = root / RUN_REL
    analysis_dir = Path(__file__).resolve().parent
    results_path = run / "results.json"
    raw_path = run / "uart.jsonl"
    results_bytes = results_path.read_bytes()
    raw_bytes = raw_path.read_bytes()
    results = json.loads(results_bytes.decode("utf-8"), object_pairs_hook=reject_duplicate_pairs)
    raw_sha = sha256(raw_bytes)

    require(results["outcome"] == "CAPTURED_AND_AUDITED", "run did not close successfully")
    require(results["postrun_host_freeze"] == "PASS_UNCHANGED", "post-run host freeze failed")
    require(results["raw_uart_sha256"] == raw_sha, "result raw UART hash differs from frozen raw file")
    require(results["host_adapter_sha256"] == EXPECTED_ADAPTER, "captured adapter hash mismatch")
    require(results["dtr"] is False and results["rts"] is False, "DTR/RTS were not disabled")
    require(results["target"]["mac"] == EXPECTED_MAC and
            results["target"]["source_commit"] == EXPECTED_COMMIT and
            results["target"]["source_tree_sha256"] == EXPECTED_TREE and
            results["target"]["app_sha256"] == EXPECTED_APP and
            results["target"]["running_offset"] == 0x190000 and
            results["target"]["image_state"] == 2, "target receipt identity mismatch")
    require(results["actual_serial_settings"] == {
        "port": "COM28", "baud": 115200, "dtr": False, "rts": False,
    }, "serial settings differ from run record")

    # Recheck all prelaunch-frozen host inputs by content, size, and timestamp.
    frozen_inputs = results["prelaunch_host_freeze"]
    require(len(frozen_inputs) == 15, "unexpected prelaunch input freeze inventory")
    freeze_failures = []
    for raw_name, expected in frozen_inputs.items():
        path = Path(raw_name)
        if not path.is_absolute():
            path = root / path
        stat = path.stat()
        actual = {
            "sha256": sha256(path.read_bytes()),
            "mtime_ns": stat.st_mtime_ns,
            "bytes": stat.st_size,
        }
        if actual != expected:
            freeze_failures.append({"path": raw_name, "expected": expected, "actual": actual})
    require(not freeze_failures, "one or more prelaunch-frozen inputs changed")
    adapter_entry = next((v for k, v in frozen_inputs.items() if k.endswith("smoke_capture.py")), None)
    require(adapter_entry is not None and adapter_entry["sha256"] == EXPECTED_ADAPTER,
            "frozen adapter entry is missing or mismatched")

    # Bind the historical successful candidate install receipt and package files.
    mission = smoke.parent
    install_receipt_path = mission / "install-candidate-002" / "receipt.json"
    install_receipt_bytes = install_receipt_path.read_bytes()
    install_receipt = json.loads(install_receipt_bytes.decode("utf-8"),
                                 object_pairs_hook=reject_duplicate_pairs)
    require(sha256(install_receipt_bytes) == EXPECTED_INSTALL_RECEIPT,
            "candidate install receipt hash mismatch")
    passing_first_frame = any(
        case.get("self_test_event", {}).get("type") == "ota_self_test" and
        case.get("self_test_event", {}).get("pass") is True
        for case in install_receipt["cases"]
    )
    receipt_ota = install_receipt["last_valid_snapshot"]["ota_status"]
    require(results["install_receipt"]["sha256"] == EXPECTED_INSTALL_RECEIPT and
            install_receipt["outcome"] == "PASS" and passing_first_frame and
            receipt_ota["image_state"] == 2 and receipt_ota["running_offset"] == 0x190000 and
            receipt_ota["source_tree_sha256"] == EXPECTED_TREE,
            "run does not bind the passing install receipt")
    candidate = mission / "new-board-rift-candidate-002"
    manifest_bytes = (candidate / "ota-app-only" / "manifest.json").read_bytes()
    app_bytes = (candidate / "ota-app-only" / "firmware" / "firmware.bin").read_bytes()
    package_receipt_bytes = (candidate / "receipt.json").read_bytes()
    archive_bytes = (candidate / "source-inputs.zip").read_bytes()
    package = results["package"]
    require(sha256(manifest_bytes) == package["manifest_sha256"], "candidate manifest hash mismatch")
    require(sha256(app_bytes) == EXPECTED_APP == package["image_sha256"],
            "candidate app image hash mismatch")
    require(len(app_bytes) == package["image_bytes"] == 710_928, "candidate image size mismatch")
    require(sha256(package_receipt_bytes) == package["package_receipt_sha256"],
            "candidate package receipt hash mismatch")
    require(sha256(archive_bytes) == package["source_archive_sha256"] and
            package["source_archive_sha256"] == "33862bff396196d74326652381486c1c602581feafc036be3989f6498b4cc81c",
            "candidate source archive hash mismatch")
    require(package["source_input_count"] == 129 and package["source_dirty"] is True,
            "candidate package admission differs from the qualified build")

    # Replay complete raw UART bytes. Raw RX is concatenated in wire order,
    # then compared event-for-event with the saved status bundles.
    rows = []
    for line_no, line in enumerate(raw_bytes.decode("ascii").splitlines(), 1):
        row = json.loads(line, object_pairs_hook=reject_duplicate_pairs)
        require(set(row) == {"t_ns", "direction", "hex"}, f"raw row {line_no}: wrong schema")
        require(type(row["t_ns"]) is int and row["direction"] in {"tx", "rx"},
                f"raw row {line_no}: malformed timestamp/direction")
        rows.append(row)
    require(all(rows[i]["t_ns"] <= rows[i + 1]["t_ns"] for i in range(len(rows) - 1)),
            "raw UART timestamps moved backwards")
    rx_bytes = b"".join(bytes.fromhex(row["hex"]) for row in rows if row["direction"] == "rx")
    require(rx_bytes.endswith(b"\n"), "raw RX stream ends in a partial JSON event")
    rx_events = [json.loads(line, object_pairs_hook=reject_duplicate_pairs)
                 for line in rx_bytes.decode("ascii").splitlines()]
    require(len(rx_events) == 204, "unexpected retained RX event count")

    bundles_by_id = {entry["request_id"]: entry["bundle"] for entry in results["status_bundles"]}
    require(len(bundles_by_id) == len(results["status_bundles"]), "duplicate saved tagged response id")
    custom_iter = iter(results["custom_status_bursts"])
    expected_rx = []
    consumed_ids = []
    for transaction in results["transactions"]:
        request_id = transaction["request_id"]
        if request_id is None:
            require(transaction["command"] in RAW_COMMANDS, "unapproved untagged command in plan")
            if transaction["command"].startswith("fx "):
                custom = next(custom_iter)
                require(custom["command"] == transaction["command"], "raw FX/status burst order mismatch")
                bundle = custom["bundle"]
            else:
                require(transaction["command"].startswith("steer "),
                        "untagged command has no documented no-ACK behavior")
                continue
        else:
            require(type(request_id) is int, "malformed tagged request id")
            require(transaction["command"] not in RAW_COMMANDS, "custom command was incorrectly tagged")
            require(request_id in bundles_by_id, f"missing saved response for request {request_id}")
            bundle = bundles_by_id[request_id]
            consumed_ids.append(request_id)
        require(set(bundle) == set(STATUS_ORDER), "saved status bundle schema mismatch")
        identity_check(bundle, f"request {request_id}")
        expected_rx.extend(bundle[name] for name in STATUS_ORDER)
    require(list(custom_iter) == [], "unconsumed saved raw status bursts")
    require(set(consumed_ids) == set(bundles_by_id), "unmatched saved tagged response bundle")
    require(rx_events == expected_rx, "raw UART RX payload differs from saved response bundles")
    require(results["async_transfers"] == [], "asynchronous route transfers occurred")

    # Decode every physical TX frame and compare it with both the capture plan
    # and the auditor's persisted TX/timestamp list.
    tx = []
    for row in rows:
        if row["direction"] != "tx":
            continue
        wire = bytes.fromhex(row["hex"])
        match = TAGGED_TX.fullmatch(wire)
        if match:
            record = {
                "request_id": int(match.group(1)),
                "command": match.group(2).decode("ascii"),
                "t_ns": row["t_ns"],
            }
        else:
            command = wire.decode("ascii").rstrip("\n")
            require(wire.endswith(b"\n") and command in RAW_COMMANDS,
                    "raw TX is outside the reviewed command set")
            record = {"request_id": None, "command": command, "t_ns": row["t_ns"]}
        tx.append(record)
    expected_tx = [(x["request_id"], x["command"]) for x in results["transactions"]]
    actual_tx = [(x["request_id"], x["command"]) for x in tx]
    require(actual_tx == expected_tx, "raw TX sequence differs from the saved plan")
    require(tx == results["uart_audit"]["tx_commands"], "saved UART auditor TX list differs from raw replay")
    require(len(tx) == results["uart_audit"]["host_tx_count"] == 38, "TX count mismatch")

    # Only windows whose exact bounds were serialized can be independently
    # timestamp-checked here. The runtime auditor also recorded 11 total.
    retained_windows = [cohort["window"] for cohort in results["quiet_cohorts"]]
    for trial in results["steer_trials"]:
        retained_windows.extend((trial["hold_no_tx"], trial["post_release_no_tx"]))
    tx_inside_retained = [
        {"command": item["command"], "t_ns": item["t_ns"], "window": window["label"]}
        for item in tx
        for window in retained_windows
        if window["start_ns"] <= item["t_ns"] < window["end_ns"]
    ]
    require(not tx_inside_retained, "raw TX fell in a persisted no-TX interval")
    require(len(retained_windows) == 7, "unexpected persisted no-TX interval count")
    require(results["uart_audit"]["quiet_windows"] == 11 and
            results["uart_audit"]["tx_during_quiet_windows"] == 0,
            "recorded in-run no-TX audit did not pass")

    scenes = []
    expected_scenes = [(55, "voxelworld"), (64, "canopy"), (89, "stormglass-v2b")]
    require([(x["fx"], x["scene"]) for x in results["quiet_cohorts"]] == expected_scenes,
            "scene order or selected scene identity differs")
    for cohort in results["quiet_cohorts"]:
        before, after = cohort["before"], cohort["after"]
        identity_check(before, f"FX{cohort['fx']} before")
        identity_check(after, f"FX{cohort['fx']} after")
        require(cohort["route_transfer_seen"] is False, "route transfer contaminates a scene cohort")
        require(before["status"]["scene"] == cohort["scene"] ==
                after["status"]["scene"] == before["resource_status"]["scene"] ==
                after["resource_status"]["scene"], "scene identity differs across cohort")
        require(before["status"]["input_drops"] == after["status"]["input_drops"] == 0 and
                before["status"]["telemetry_drops"] == after["status"]["telemetry_drops"] == 0,
                "input or telemetry loss occurred in a scene cohort")
        perf = after["wander_perf"]
        count = perf["interval_count"]
        interval_sum = perf["interval_sum_us"]
        require(type(count) is int and count > 0 and type(interval_sum) is int and interval_sum > 0,
                "invalid firmware timing counters")
        mean_us = interval_sum / count
        rate_hz = count * 1_000_000 / interval_sum
        require(math.isclose(mean_us, cohort["summary"]["mean_completion_interval_us"], rel_tol=1e-12) and
                math.isclose(rate_hz, cohort["summary"]["mean_completion_rate_hz"], rel_tol=1e-12),
                "saved per-scene timing summary does not recompute")
        before_status = before["status"]
        after_status = after["status"]
        before_resources = before["resource_status"]
        after_resources = after["resource_status"]
        allocation_fields = set(before_resources) - {"request_id"}
        require({key: before_resources[key] for key in allocation_fields} ==
                {key: after_resources[key] for key in allocation_fields},
                "resource allocation changed across the scene window")
        require(before_status["heap_free"] == after_status["heap_free"],
                "free heap changed across the scene window")
        scenes.append({
            "fx": cohort["fx"],
            "scene": cohort["scene"],
            "preset": cohort["preset"],
            "palette": cohort["palette"],
            "seed": cohort["seed"],
            "quiet_window_elapsed_ns": cohort["window"]["elapsed_ns"],
            "interval_count": count,
            "interval_sum_us": interval_sum,
            "mean_interval_us": mean_us,
            "mean_interval_ms": mean_us / 1000,
            "mean_completion_rate_hz": rate_hz,
            "max_interval_us": perf["max_interval_us"],
            "max_interval_ms": perf["max_interval_us"] / 1000,
            "memory": {
                "heap_free_before": before_status["heap_free"],
                "heap_free_after": after_status["heap_free"],
                "heap_min": after_status["heap_min"],
                "largest_block": after_status["largest_block"],
                "loop_stack_hwm_bytes": after_status["loop_stack_hwm_bytes"],
                "worker_stack_hwm_bytes": after_status["worker_stack_hwm_bytes"],
                "scene_object_heap_bytes": after_resources["scene_object_heap_bytes"],
                "app_object_heap_bytes": after_resources["app_object_heap_bytes"],
                "arena_heap_bytes": after_resources["arena_heap_bytes"],
                "strip_heap_bytes": after_resources["strip_heap_bytes"],
                "benchmark_static_bytes": after_resources["benchmark_static_bytes"],
                "uart_driver_tx_bytes": after_resources["uart_driver_tx_bytes"],
            },
        })

    steer_checks = []
    for trial in results["steer_trials"]:
        baseline = trial["baseline"]["wander_pose"]["heading"]
        held = trial["held"]["wander_pose"]["heading"]
        boundary = trial["release_boundary"]["wander_pose"]["heading"]
        released = trial["released"]["wander_pose"]["heading"]
        expected_sign = trial["expected_heading_sign"]
        computed_delta = ((held - baseline + 32768) & 0xFFFF) - 32768
        require(computed_delta == trial["held_signed_heading_delta"], "stored steer heading delta mismatch")
        require(computed_delta * expected_sign > 0, "steer input moved in the wrong heading direction")
        require(trial["hold_observation_elapsed_ms"] < 900, "held heading sampled after 900 ms auto-release")
        require(trial["held"]["wander_pose"]["steps"] > 0 and
                trial["released"]["wander_pose"]["steps"] > 0, "steer trial did not progress")
        require(boundary == released, "heading continued changing after release")
        require(trial["check"] == "PASS_SERIAL_INJECTED_APP_INPUT; physical touch not tested",
                "steering scope/check label changed")
        steer_checks.append({
            "command": trial["command"],
            "baseline_heading": baseline,
            "held_heading": held,
            "signed_held_delta": computed_delta,
            "hold_observation_elapsed_ms": trial["hold_observation_elapsed_ms"],
            "release_boundary_heading": boundary,
            "released_heading": released,
            "held_window_ms": trial["hold_no_tx"]["elapsed_ns"] / 1_000_000,
            "post_release_window_ms": trial["post_release_no_tx"]["elapsed_ns"] / 1_000_000,
            "result": "PASS_SERIAL_INJECTED_APP_INPUT",
        })
    require([x["command"] for x in steer_checks] == ["steer left", "steer right"],
            "unexpected steering command order")

    reverse_checks = []
    require(len(results["reverse_trials"]) == 2, "expected exactly two reverse toggles")
    for trial in results["reverse_trials"]:
        pose = trial["observed"]
        require(pose["reverse"] is trial["wanted"], "reverse toggle result mismatch")
        require(pose["fx"] == 55, "reverse toggle left the expected steering scene")
        reverse_checks.append({
            "index": trial["index"],
            "wanted": trial["wanted"],
            "observed": pose["reverse"],
            "heading": pose["heading"],
            "result": "PASS",
        })
    require([x["observed"] for x in reverse_checks] == [True, False],
            "reverse toggle sequence did not turn on then off")

    final = results["final_status"]
    identity_check(final, "final status")
    final_status = final["status"]
    require(final_status["input_drops"] == 0 and final_status["telemetry_drops"] == 0,
            "final status reports input or telemetry loss")
    require(results["fixed_runtime_profile"] == {
        "parallel": True, "compute": True, "strip_rows": 16, "transport": "stream",
        "damage": False, "cap_fps": 0, "hud": False,
    }, "fixed runtime profile differs from capture plan")
    require(final_status["paused"] is False and final_status["model"] == "default",
            "final runtime profile differs from capture plan")

    analysis = {
        "schema": 1,
        "analysis": "independent read-only replay of physical-run-002",
        "run_directory": str(run.relative_to(root)),
        "run_outcome": results["outcome"],
        "run_started_utc": results["started_utc"],
        "run_finished_utc": results["finished_utc"],
        "hashes": {
            "results_json_sha256": sha256(results_bytes),
            "uart_jsonl_sha256": raw_sha,
            "host_adapter_sha256": results["host_adapter_sha256"],
            "install_receipt_sha256": EXPECTED_INSTALL_RECEIPT,
            "app_sha256": EXPECTED_APP,
            "source_tree_sha256": EXPECTED_TREE,
        },
        "target": {
            **results["target"],
            "chip": "ESP32-D0WD-V3",
            "flash_bytes": 4_194_304,
            "psram_bytes": 0,
            "app_slot": "App1",
            "image_state": "VALID",
        },
        "runtime_profile": {
            **results["fixed_runtime_profile"],
            "paused": False,
            "model": final_status["model"],
        },
        "replay": {
            "raw_uart_rows": len(rows),
            "rx_json_events": len(rx_events),
            "tx_count": len(tx),
            "tx_plan_exact_match": True,
            "all_15_prelaunch_inputs_match_hash_size_mtime": True,
            "postrun_host_freeze": results["postrun_host_freeze"],
            "status_bundle_payloads_match_raw_uart": True,
            "asynchronous_transfers": 0,
            "recorded_in_run_audit": results["uart_audit"],
            "persisted_no_tx_intervals_independently_checked": len(retained_windows),
            "persisted_no_tx_intervals_with_tx": len(tx_inside_retained),
            "run_audit_windows_not_serialized_as_exact_bounds":
                results["uart_audit"]["quiet_windows"] - len(retained_windows),
            "no_tx_replay_limit":
                "The run record reports all 11 intervals clear. Exact bounds are persisted for only 7; "
                "the 2 release-boundary and 2 reverse no-TX intervals cannot be independently "
                "timestamp-replayed from these immutable artifacts.",
        },
        "scenes": scenes,
        "steering": steer_checks,
        "reverse": reverse_checks,
        "final_loss_counters": {
            "input_drops": final_status["input_drops"],
            "telemetry_drops": final_status["telemetry_drops"],
        },
        "limits": [
            "wander_perf completion cadence is firmware software timing, not LCD scanout, optical output, or physical FPS.",
            "Each rate is count divided by firmware interval_sum_us in a status-bracketed aggregate; the saved quiet host window is a separate duration.",
            "No whole-application native endpoint hash was generated for this dirty WANDERER build.",
            "Steering is serial-injected App input. Physical touch and contact latency were not tested.",
            "wander_pose has no request_id; it is associated only by ordered sequential status bursts.",
            "Physical external input cannot be excluded from host records; operator panel untouched is an operator attestation.",
            "No comparison or performance-gain claim against another board, source build, or capture context is made.",
        ],
    }
    output = analysis_dir / "analysis.json"
    output.write_text(json.dumps(analysis, indent=2, sort_keys=True) + "\n", encoding="utf-8")
    print(f"PASS: replayed {len(rows)} raw rows, {len(rx_events)} RX events, {len(tx)} TX commands")
    print(f"PASS: checked {len(retained_windows)}/7 persisted no-TX intervals; run audit records 11 total")
    for scene in scenes:
        print(f"FX{scene['fx']} {scene['scene']}: {scene['mean_completion_rate_hz']:.2f} Hz, "
              f"max {scene['max_interval_ms']:.3f} ms, heap free "
              f"{scene['memory']['heap_free_before']} -> {scene['memory']['heap_free_after']} B")
    print(f"Wrote {output}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
