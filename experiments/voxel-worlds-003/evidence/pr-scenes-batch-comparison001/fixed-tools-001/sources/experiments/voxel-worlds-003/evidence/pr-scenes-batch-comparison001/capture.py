"""Offline plan and explicit guarded capture for optional PR-scene batch runs."""
from __future__ import annotations

import argparse
from datetime import datetime, timezone
import json
from pathlib import Path
import sys

import batch_compare_rig as rig


def timed(link, rid: int, profile: str) -> dict:
    protocol = rig.protocol(profile)
    start = len(link.records)
    begin_kind, end_kind = (("bench_begin", "bench_end") if protocol == "fixed" else ("trace_begin", "trace_end"))
    link.send(rid, "bench 96" if protocol == "fixed" else "trace 96")

    def complete(records):
        rows = records[start:]
        allowed = (begin_kind, "sample", end_kind, *rig.STATUS_TYPES)
        rig.demand(len(rows) <= 102, "too many rows in timed response")
        rig.demand(all(row.get("type") in allowed and row.get("request_id") == rid for row in rows),
                   "unexpected, noisy or uncorrelated row in timed response")
        begins = [row for row in rows if row.get("type") == begin_kind]
        ends = [row for row in rows if row.get("type") == end_kind]
        statuses = [row for row in rows if row.get("type") in rig.STATUS_TYPES]
        rig.demand(len(begins) <= 1 and len(ends) <= 1, "duplicate timed begin/end")
        if statuses:
            rig.demand(bool(ends) and rows.index(ends[0]) < rows.index(statuses[0]), "status arrived before timed end")
            rig.demand(len(statuses) <= 4 and len({row.get("type") for row in statuses}) == len(statuses),
                       "duplicate or oversized post-end status quartet")
        if begins and ends and len(statuses) == 4:
            end_index = rows.index(ends[0])
            rig.demand(rows[0].get("type") == begin_kind, "timed begin must be first response row")
            rig.demand(all(row.get("type") == "sample" for row in rows[1:end_index]), "non-sample row inside timed samples")
            rig.demand(all(row.get("type") in rig.STATUS_TYPES for row in rows[end_index + 1:]), "unexpected row after timed end")
            rig.status_rows(statuses, rid)
            return {
                "begin": begins[0],
                "samples": [row for row in rows if row.get("type") == "sample"],
                "end": ends[0],
                "post_status": {row["type"]: row for row in statuses},
            }
        return None

    value = link.wait(complete, 240, "complete PR batch " + profile + " window")
    rig.demand(not link.buffer, "partial UART after timed window closure")
    return value


def _assert_output_is_local(output: Path) -> Path:
    target = output.resolve()
    rig.demand(target.is_relative_to(rig.HERE), "capture output must be beneath the new batch-comparison folder")
    rig.demand(not target.exists(), "capture output already exists; preserve it and choose a new directory")
    return target


def _planned_configuration(case: dict) -> tuple[tuple[str, dict], ...]:
    return (
        ("cap " + str(case["cap_fps"]), {"cap_fps": case["cap_fps"]}),
        ("batch " + str(int(case["batch_updates"])), {"batch_updates": case["batch_updates"]}),
        ("benchsteps " + str(case["bench_steps"]), {"bench_steps": case["bench_steps"]}),
        ("scene " + case["scene"], {"scene": case["scene"], "preset": 0, "seed": case["seed"], "model": "default", "x": 0.5, "y": 0.5}),
        ("preset " + str(case["preset"]), {"preset": case["preset"], "x": 0.5, "y": 0.5}),
        ("palette " + str(case["palette"]), {"palette": case["palette"]}),
    )


def _tool_hashes() -> dict:
    legacy = rig.core.load_legacy()
    files = {
        Path(__file__).resolve(),
        Path(rig.__file__).resolve(),
        Path(rig.baseline.__file__).resolve(),
        Path(rig.core.__file__).resolve(),
        Path(rig.native_helpers.__file__).resolve(),
        Path(legacy.__file__).resolve(),
        rig.CATALOG_PATH.resolve(),
        rig.REPRESENTATIVE_PATH.resolve(),
        rig.HERE / "SOURCE-LINEAGE.json",
        rig.ROOT / "tools/source_tree_fingerprint.py",
        rig.HERE / "analyze.py",
        rig.HERE / "generate_oracles.py",
        rig.HERE / "run_frozen_capture.py",
        *(rig.ROOT / Path(patch_input["path"]) for patch_input in rig.OPTIONAL_BATCH_PATCH_INPUTS),
    }
    return {path.relative_to(rig.ROOT).as_posix(): rig.digest(path) for path in sorted(files)}


def verify_pending_source_freeze(receipt_path: Path, args, package: dict, installation: dict) -> dict:
    path = receipt_path.resolve()
    rig.demand(path.is_relative_to(rig.HERE) and path.name == "receipt.json", "capture requires a source-freeze receipt beneath this folder")
    receipt = json.loads(path.read_text(encoding="utf-8"))
    rig.demand(receipt.get("outcome") == "RUNNING", "source-freeze receipt is not the active prelaunch receipt")
    rig.demand(receipt.get("capture_output_path") == str(args.output.resolve()), "source-freeze receipt output path differs")
    command = receipt.get("command", [])
    receipt_arg = command.index("--tool-freeze-receipt") if "--tool-freeze-receipt" in command else -1
    rig.demand(receipt_arg >= 0 and receipt_arg + 1 < len(command) and command[receipt_arg + 1] == str(path),
               "source-freeze receipt was not supplied to the guarded capture child")
    rig.demand(receipt.get("capture_profile") == args.profile and receipt.get("capture_repeats") == args.repeats,
               "source-freeze receipt profile/repeats differ")
    rig.demand(receipt.get("candidate_package_path") == package["path"], "source-freeze receipt package path differs")
    rig.demand(receipt.get("install_receipt_path") == installation["path"], "source-freeze receipt install path differs")
    snapshots = receipt.get("files", {})
    rig.demand(bool(snapshots), "source-freeze receipt has no host source snapshot")
    legacy = rig.core.load_legacy()
    required_paths = {
        Path(__file__).resolve(), Path(rig.__file__).resolve(), Path(rig.baseline.__file__).resolve(),
        Path(rig.core.__file__).resolve(), Path(rig.native_helpers.__file__).resolve(), Path(legacy.__file__).resolve(),
        rig.CATALOG_PATH.resolve(), rig.REPRESENTATIVE_PATH.resolve(), rig.HERE / "analyze.py",
        rig.HERE / "generate_oracles.py", rig.HERE / "run_frozen_capture.py", rig.HERE / "SOURCE-LINEAGE.json",
        rig.ROOT / "tools/source_tree_fingerprint.py",
        *(rig.ROOT / Path(row["path"]) for row in rig.OPTIONAL_BATCH_PATCH_INPUTS),
    }
    required_names = {item.relative_to(rig.ROOT).as_posix() for item in required_paths}
    rig.demand(required_names <= set(snapshots), "prelaunch source snapshot omits required controller/contract artifacts")
    for relative, record in snapshots.items():
        live = rig.ROOT / Path(relative)
        saved = path.parent / "sources" / Path(relative)
        rig.demand(saved.is_file() and rig.digest(saved) == record.get("sha256"), "prelaunch host snapshot changed: " + relative)
        rig.demand(live.is_file() and rig.digest(live) == record.get("sha256") and
                   live.stat().st_mtime_ns == record.get("mtime_ns"), "host source changed before capture: " + relative)
    fingerprint = rig.native_helpers.load_fingerprint()
    rig.demand(tuple(receipt.get("firmware_fingerprint_before", ())) == fingerprint, "firmware source fingerprint changed after the pre-run snapshot")
    executable = Path(sys.executable)
    rig.demand(receipt.get("python_executable") == str(executable) and
               receipt.get("python_executable_sha256") == rig.digest(executable), "Python executable differs from source-freeze receipt")
    return {"path": str(path), "prelaunch_sha256": rig.digest(path)}


def run(args, package: dict, installation: dict, index: dict | None, native_record: dict | None) -> None:
    output = _assert_output_is_local(args.output)
    legacy = rig.core.load_legacy()
    cases = rig.plan(args.profile, args.repeats)
    mode = rig.protocol(args.profile)
    output.mkdir(parents=True, exist_ok=False)
    result = dict(
        schema=1,
        outcome="RUNNING",
        profile=args.profile,
        protocol=mode,
        hardware_contract=rig.HARDWARE_CONTRACT,
        build_contract=rig.BUILD_CONTRACT,
        approved_candidate_source=rig.APPROVED_CANDIDATE_SOURCE,
        rig_package=package,
        rig_installation=installation,
        native_oracles=native_record,
        repeats=args.repeats,
        catalog_sha256=rig.digest(rig.CATALOG_PATH),
        representatives_sha256=rig.digest(rig.REPRESENTATIVE_PATH),
        source_lineage_sha256=rig.digest(rig.HERE / "SOURCE-LINEAGE.json"),
        optional_batch_patch_inputs=rig.OPTIONAL_BATCH_PATCH_INPUTS,
        rig_plan=cases,
        source_tree_sha256=package["source_tree_sha256"],
        firmware_sha256=package["image_sha256"],
        capture_output_path=str(output),
        tool_freeze_receipt_path=str(args.tool_freeze_receipt.resolve()),
        port=rig.PORT,
        dtr=False,
        rts=False,
        samples_per_cohort=96,
        warmup_frames=30,
        started_utc=datetime.now(timezone.utc).isoformat(),
        transactions=[],
        cohorts=[],
        invalid_attempts=[],
        scope="Software-supplied simulation/update and UART render/submit/transfer timing; no LCD GRAM or optical result",
    )

    def save() -> None:
        rig.atomic_json(output / "results.json", result)

    link = None
    request_id = 70000
    expected = {}
    mode_state = None
    steps_state = None
    previous = None

    def query(command: str = "status", changes: dict | None = None) -> dict:
        nonlocal request_id, mode_state, steps_state, previous
        transaction = dict(request_id=request_id, command=command, kind="status")
        result["transactions"].append(transaction)
        save()
        start = len(link.records)
        bundle = link.status_bundle(request_id, command)
        rig.status_rows(link.records[start:], request_id)
        rig.demand(not link.buffer, "partial UART after complete status response")
        if changes:
            expected.update(changes)
        if command.startswith("batch "):
            mode_state = bool(int(command.split()[1]))
        if command.startswith("benchsteps "):
            steps_state = int(command.split()[1])
        rig.identity(bundle, package, mode_state, steps_state, expected)
        if previous is not None:
            for field in ("telemetry_drops", "input_drops"):
                rig.demand(bundle["status"][field] == previous["status"][field], field + " changed between commands")
            for field in ("dropped_steps", "clamped_simulation_us"):
                rig.demand(bundle["status"][field] >= previous["status"][field], field + " lifetime counter regressed")
        transaction["bundle"] = bundle
        previous = bundle
        request_id += 1
        save()
        return bundle

    save()
    try:
        # The reserved physical link is instantiated only after package/install/oracle/freeze gates
        # in main(); plan and test paths never reach this point.
        link = rig.link_class()(rig.PORT, output / "uart.jsonl")
        initial = query()
        result["initial_status"] = initial
        mode_state = initial["status"]["batch_updates"]
        steps_state = initial["status"]["bench_steps"]
        for command, changes in rig.GLOBAL_COMMANDS:
            query(command, changes)

        begin_kind = "bench 96" if mode == "fixed" else "trace 96"
        for planned in cases:
            case = dict(planned)
            for command, changes in _planned_configuration(case):
                bundle = query(command, changes)
            rig.configured(bundle, package, case)
            rig.demand(bundle["status"].get("seed") == case["seed"], "selected catalog seed differs from configured status")
            case["telemetry_drops_baseline"] = bundle["status"]["telemetry_drops"]
            transaction = dict(request_id=request_id, command=begin_kind, kind="timed")
            result["transactions"].append(transaction)
            save()
            value = timed(link, request_id, args.profile)
            request_id += 1
            value.update(case=case, configured_status=bundle)
            final_steps = rig.cohort(value, package, args.profile)
            if mode == "fixed":
                rig.check_native(value, final_steps, index)
            value["final_App_steps"] = final_steps
            result["cohorts"].append(value)
            previous = value["post_status"]
            save()
            print(
                f"[{len(result['cohorts'])}/{len(cases)}] PR{case['donor_pr']} {case['scene']} p{case['preset']} "
                f"repeat={case['repeat']} slot={case['abba_slot']} batch={int(case['batch_updates'])} "
                f"N={case['bench_steps']} cap={case['cap_fps']} final_App_steps={final_steps}",
                flush=True,
            )

        result["final_status"] = previous
        result["outcome"] = "CAPTURED_PENDING_ANALYSIS" if mode == "fixed" else "CAPTURED_PENDING_NATIVE"
    except BaseException as error:
        result.update(
            outcome="FAILED_NO_RETRY",
            error=f"{type(error).__name__}: {error}",
            recovery="No retry or restoration command was sent. Confirm closure and obtain a fresh non-reset identity/status before another capture.",
        )
        raise
    finally:
        if link is not None:
            link.close()
        result["finished_utc"] = datetime.now(timezone.utc).isoformat()
        result["host_tool_sha256"] = _tool_hashes()
        if (output / "uart.jsonl").exists():
            result["raw_uart_sha256"] = rig.digest(output / "uart.jsonl")
        try:
            save()
        except OSError as write_error:
            if result["outcome"] != "FAILED_NO_RETRY":
                raise
            print("Failure receipt could not be finalized: " + repr(write_error), file=sys.stderr)

    if result["outcome"] not in ("CAPTURED_PENDING_ANALYSIS", "CAPTURED_PENDING_NATIVE"):
        raise ValueError("capture closed without a complete profile")
    import analyze
    data = json.loads((output / "results.json").read_text(encoding="utf-8"))
    try:
        rig.demand(data.get("raw_uart_sha256") == rig.digest(output / "uart.jsonl"), "closed raw UART hash differs")
        raw = rig.raw_uart(output / "uart.jsonl", mode)
        analyze.structure(data, package, installation, raw)
    except Exception as error:
        data.update(outcome="FAILED_POST_CAPTURE_AUDIT", error=f"{type(error).__name__}: {error}")
        rig.atomic_json(output / "results.json", data)
        raise
    print(result["outcome"] + "; raw order and closed cohort structure passed")


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("command", choices=("plan", "capture"))
    parser.add_argument("--profile", choices=rig.PROFILES, default="smoke")
    parser.add_argument("--repeats", type=int, default=1)
    parser.add_argument("--package", type=Path)
    parser.add_argument("--install-receipt", type=Path)
    parser.add_argument("--oracle-manifest", type=Path)
    parser.add_argument("--tool-freeze-receipt", type=Path)
    parser.add_argument("--output", type=Path)
    args = parser.parse_args()
    mode = rig.protocol(args.profile)
    cases = rig.plan(args.profile, args.repeats)
    package = rig.load_package(args.package) if args.package else None
    installation = None
    if args.install_receipt:
        if package is None:
            parser.error("--install-receipt requires --package")
        installation = rig.candidate_install(args.install_receipt, package)
    native, index, native_record = (None, None, None)
    if args.oracle_manifest:
        if package is None:
            parser.error("--oracle-manifest requires --package")
        native, index, native_record = rig.native_manifest(args.oracle_manifest, package)
        rig.validate_profile_oracles(args.profile, args.repeats, native, index)
    if mode == "trace" and args.oracle_manifest:
        parser.error("ordinary trace native references are generated only after the closed capture")

    if args.command == "plan":
        if args.tool_freeze_receipt:
            parser.error("offline plan does not consume a source-freeze receipt")
        planned_commands = ["status"] + [command for command, _ in rig.GLOBAL_COMMANDS]
        for case in cases:
            planned_commands.extend(command for command, _ in _planned_configuration(case))
            planned_commands.append("bench 96" if mode == "fixed" else "trace 96")
        print(json.dumps(dict(
            scope="OFFLINE PLAN; no serial link constructed",
            profile=args.profile,
            protocol=mode,
            hardware_contract=rig.HARDWARE_CONTRACT,
            build_contract=rig.BUILD_CONTRACT,
            approved_candidate_source=rig.APPROVED_CANDIDATE_SOURCE,
            reserved_port=rig.PORT,
            package=package,
            installation=installation,
            native_oracles=native_record,
            catalog_sha256=rig.digest(rig.CATALOG_PATH),
            representatives_sha256=rig.digest(rig.REPRESENTATIVE_PATH),
            source_lineage_sha256=rig.digest(rig.HERE / "SOURCE-LINEAGE.json"),
            optional_batch_patch_inputs=rig.OPTIONAL_BATCH_PATCH_INPUTS,
            cohorts=len(cases),
            timed_samples=96 * len(cases),
            planned_commands=planned_commands,
            expected_transaction_count=len(planned_commands),
            cases=cases,
        ), indent=2))
        return

    if package is None or installation is None or args.output is None:
        parser.error("capture requires a candidate --package, PASS --install-receipt and fresh --output")
    package = rig.load_package(args.package, physical_candidate=True)
    installation = rig.candidate_install(args.install_receipt, package)
    if args.tool_freeze_receipt is None:
        parser.error("physical capture must be launched through run_frozen_capture.py")
    verify_pending_source_freeze(args.tool_freeze_receipt, args, package, installation)
    if mode == "fixed":
        if index is None or native is None:
            parser.error("fixed capture requires a fresh exact-package --oracle-manifest")
        rig.validate_profile_oracles(args.profile, args.repeats, native, index)
    elif args.oracle_manifest:
        parser.error("trace capture forbids pre-capture references; generate actual-endpoint references after closure")
    run(args, package, installation, index, native_record)


if __name__ == "__main__":
    main()
