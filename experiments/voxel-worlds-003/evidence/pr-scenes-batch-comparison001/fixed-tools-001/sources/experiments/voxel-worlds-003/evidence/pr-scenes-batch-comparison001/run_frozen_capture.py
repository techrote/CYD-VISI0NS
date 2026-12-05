"""Snapshot host code and source fingerprint around one explicit capture child."""
from __future__ import annotations

from datetime import datetime, timezone
from pathlib import Path
import argparse
import hashlib
import json
import signal
import subprocess
import sys

import batch_compare_rig as rig
import capture
import analyze
import generate_oracles


def digest(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def cleanup_child(process: subprocess.Popen) -> dict:
    """Bound child ownership after parent failure; never send a UART command."""
    result = dict(pid=process.pid, actions=[], exit_code=process.poll())
    if result["exit_code"] is not None:
        result["still_running"] = False
        return result
    for name, action, seconds in (
        ("interrupt", lambda: process.send_signal(signal.CTRL_BREAK_EVENT if sys.platform == "win32" else signal.SIGINT), 3),
        ("terminate", process.terminate, 3),
        ("kill", process.kill, 2),
    ):
        attempt = dict(action=name)
        result["actions"].append(attempt)
        try:
            action()
        except OSError as error:
            attempt["signal_error"] = repr(error)
        try:
            result["exit_code"] = process.wait(timeout=seconds)
            result["still_running"] = False
            return result
        except subprocess.TimeoutExpired:
            attempt["wait_timed_out"] = True
        except OSError as error:
            attempt["wait_error"] = repr(error)
    result["exit_code"] = process.poll()
    result["still_running"] = result["exit_code"] is None
    return result


def _local_new_path(path: Path) -> Path:
    target = path.resolve()
    rig.demand(target.is_relative_to(rig.HERE), "tool-freeze receipt must be beneath the new batch-comparison folder")
    rig.demand(not target.exists(), "tool-freeze path already exists; choose a fresh directory")
    return target


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--tool-freeze", type=Path, required=True)
    args, forward = parser.parse_known_args()
    if not forward or forward[0] != "capture":
        parser.error("forward an explicit capture command and its guarded arguments")
    forwarded = argparse.ArgumentParser(add_help=False)
    forwarded.add_argument("command", choices=("capture",))
    forwarded.add_argument("--profile", choices=rig.PROFILES, default="smoke")
    forwarded.add_argument("--repeats", type=int, default=1)
    forwarded.add_argument("--package", type=Path, required=True)
    forwarded.add_argument("--install-receipt", type=Path, required=True)
    forwarded.add_argument("--output", type=Path, required=True)
    forwarded.add_argument("--oracle-manifest", type=Path)
    run_args = forwarded.parse_args(forward)
    capture_output = capture._assert_output_is_local(run_args.output)

    # Importing these modules and reading fingerprints are offline operations;
    # no Link object is constructed here.
    legacy = rig.core.load_legacy()
    files = {
        Path(__file__).resolve(), Path(capture.__file__).resolve(), Path(analyze.__file__).resolve(),
        Path(generate_oracles.__file__).resolve(), Path(rig.__file__).resolve(), Path(rig.baseline.__file__).resolve(),
        Path(rig.core.__file__).resolve(), Path(rig.native_helpers.__file__).resolve(), Path(legacy.__file__).resolve(),
        rig.CATALOG_PATH.resolve(), rig.REPRESENTATIVE_PATH.resolve(),
        rig.HERE / "SOURCE-LINEAGE.json", rig.ROOT / "tools/source_tree_fingerprint.py",
        *(rig.ROOT / Path(patch_input["path"]) for patch_input in rig.OPTIONAL_BATCH_PATCH_INPUTS),
    }
    for module in tuple(sys.modules.values()):
        name = getattr(module, "__file__", None)
        if name:
            path = Path(name).resolve()
            if path.suffix == ".py" and path.is_relative_to(rig.ROOT):
                files.add(path)

    out = _local_new_path(args.tool_freeze)
    rig.demand(out != capture_output and not out.is_relative_to(capture_output) and not capture_output.is_relative_to(out),
               "tool-freeze and capture outputs must be distinct non-nested directories")
    out.mkdir(parents=True, exist_ok=False)
    source_records = {}
    for path in sorted(files):
        relative = path.relative_to(rig.ROOT).as_posix()
        before = path.stat()
        data = path.read_bytes()
        after = path.stat()
        rig.demand((before.st_mtime_ns, before.st_size) == (after.st_mtime_ns, after.st_size), "source changed during pre-run snapshot")
        snapshot = out / "sources" / Path(relative)
        snapshot.parent.mkdir(parents=True, exist_ok=True)
        snapshot.write_bytes(data)
        source_records[relative] = dict(sha256=digest(data), bytes=len(data), mtime_ns=after.st_mtime_ns)

    freeze_receipt_path = out / "receipt.json"
    command = [sys.executable, str(rig.HERE / "capture.py"), *forward,
               "--tool-freeze-receipt", str(freeze_receipt_path)]
    receipt = dict(
        outcome="RUNNING",
        scope="Prelaunch exact host-source snapshot and post-child stability; the child owns physical identity/capture gates",
        started_utc=datetime.now(timezone.utc).isoformat(),
        command=command,
        forwarded_capture_arguments=forward,
        capture_profile=run_args.profile,
        capture_repeats=run_args.repeats,
        capture_output_path=str(capture_output),
        candidate_package_path=str(run_args.package.resolve()),
        install_receipt_path=str(run_args.install_receipt.resolve()),
        python_executable=sys.executable,
        python_version=sys.version,
        python_executable_sha256=digest(Path(sys.executable).read_bytes()),
        firmware_fingerprint_before=rig.native_helpers.load_fingerprint(),
        files=source_records,
    )

    def save() -> None:
        rig.atomic_json(out / "receipt.json", receipt)

    save()
    process = None
    try:
        with (out / "child-output.log").open("x", encoding="utf-8", newline="\n") as log:
            process = subprocess.Popen(
                command,
                cwd=rig.ROOT,
                stdout=subprocess.PIPE,
                stderr=subprocess.STDOUT,
                text=True,
                bufsize=1,
                creationflags=subprocess.CREATE_NEW_PROCESS_GROUP if sys.platform == "win32" else 0,
            )
            try:
                for line in process.stdout:
                    log.write(line)
                    log.flush()
                    print(line, end="", flush=True)
            finally:
                if process.stdout:
                    process.stdout.close()
            code = process.wait()

        changed = []
        for relative, record in source_records.items():
            path = rig.ROOT / Path(relative)
            if not path.is_file() or digest(path.read_bytes()) != record["sha256"] or path.stat().st_mtime_ns != record["mtime_ns"]:
                changed.append(relative)
        after_fingerprint = rig.native_helpers.load_fingerprint()
        receipt.update(
            child_exit_code=code,
            changed_sources=changed,
            firmware_fingerprint_after=after_fingerprint,
            child_output_sha256=digest((out / "child-output.log").read_bytes()),
        )
        rig.demand(not changed, "host source changed during child capture; preserve result as unqualified")
        rig.demand(after_fingerprint == tuple(receipt["firmware_fingerprint_before"]), "firmware source fingerprint changed during capture")
        rig.demand(code == 0, "capture child failed; no retry or restoration was sent")
        receipt["outcome"] = "CAPTURE_AND_SOURCE_FREEZE_PASS"
    except BaseException as error:
        cleanup = cleanup_child(process) if process is not None else None
        receipt.update(
            outcome="FAILED_NO_RETRY",
            error=f"{type(error).__name__}: {error}",
            child_cleanup=cleanup,
            protocol_closure_uncertain=process is not None and process.poll() is None,
            recovery="No retry/restoration command was sent. Confirm child exit and obtain a fresh non-reset identity/status before another physical action.",
        )
        raise
    finally:
        receipt["finished_utc"] = datetime.now(timezone.utc).isoformat()
        save()
    print(receipt["outcome"] + "; " + str(len(source_records)) + " host source artifacts retained")


if __name__ == "__main__":
    main()
