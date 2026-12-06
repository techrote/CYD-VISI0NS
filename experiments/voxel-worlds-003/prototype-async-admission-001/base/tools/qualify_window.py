#!/usr/bin/env python3
"""Execute the real Windows smoke test and bind its files to the executed EXE."""
from __future__ import annotations
import argparse
import json
import math
import re
import shutil
import subprocess
import tempfile
from pathlib import Path
from package import file_record, load_object, validate_bmp, validate_native_window_receipt


def qualify(executable: Path, output: Path, allow_dirty: bool = False, timeout: float = 30) -> dict:
    executable, output = executable.resolve(), output.resolve()
    proof_path = output.with_name(output.name + ".json")
    raw_path = output.with_name(output.name + ".raw.json")
    if executable in (output, proof_path, raw_path):
        raise ValueError("Qualification output cannot overwrite its executable")
    if not math.isfinite(timeout) or timeout <= 0:
        raise ValueError("Execution timeout must be finite and positive")
    output.parent.mkdir(parents=True, exist_ok=True)
    receipt = {"schema": 1, "evidence": "native-Windows-GDI-execution", "pass": False,
               "physical_cyd": "NOT-RUN", "wrapper_status": "RUNNING"}
    # Invalidate an earlier success immediately. The native test runs in a new
    # private directory, so stale captures cannot satisfy this invocation.
    proof_path.write_text(json.dumps(receipt, indent=2) + "\n", encoding="utf-8")
    output.unlink(missing_ok=True)
    raw_path.unlink(missing_ok=True)
    try:
        before = file_record(executable)
        catalog_run = subprocess.run([str(executable), "list"], capture_output=True, text=True, timeout=timeout)
        if catalog_run.returncode:
            raise RuntimeError("Native list failed: " + catalog_run.stdout + catalog_run.stderr)
        catalog = json.loads(catalog_run.stdout)
        if (not isinstance(catalog, dict) or type(catalog.get("schema")) is not int or catalog["schema"] != 1
                or type(catalog.get("source_dirty")) is not bool):
            raise ValueError("Native list did not return a source identity")
        source, dirty = catalog.get("source"), catalog["source_dirty"]
        if not isinstance(source, str) or not source:
            raise ValueError("Native list source is missing")
        if not dirty and not re.fullmatch(r"[0-9a-f]{12}", source):
            raise ValueError("Clean Windows execution requires a committed source identity")
        identity = {"source": source, "source_dirty": dirty,
                    "build_identity": "VISIONS_BUILD:" + source + (":dirty" if dirty else ":clean")}
        if catalog.get("build_identity") != identity["build_identity"]:
            raise ValueError("Native list build marker is inconsistent")
        if dirty and not allow_dirty:
            raise ValueError("Dirty native execution requires --allow-dirty and remains a local unqualified result")
        receipt.update(source=source, source_dirty=dirty)
        with tempfile.TemporaryDirectory(prefix="visions-window-", dir=output.parent) as temporary:
            generated = Path(temporary) / output.name
            generated_proof = generated.with_name(generated.name + ".json")
            try:
                run = subprocess.run([str(executable), "window-smoke", "--out", str(generated)],
                                     capture_output=True, text=True, timeout=timeout)
            finally:
                # Keep current failure diagnostics too, without using a
                # previous run's files or claiming successful execution.
                if generated.is_file(): shutil.copy2(generated, output)
                if generated_proof.is_file(): shutil.copy2(generated_proof, raw_path)
        after = file_record(executable)
        if before != after:
            raise ValueError("Executable changed between identity query and completed Windows execution")
        if run.returncode:
            raise RuntimeError("Windows smoke execution failed: " + run.stdout + run.stderr)
        native = load_object(raw_path)
        validate_native_window_receipt(native, source)
        validate_bmp(output)
        receipt.update(native)
        receipt.update(source_dirty=dirty, wrapper_status="PASS")
        receipt["artifact_binding"] = {
            "schema": 1, "catalog_identity": identity,
            "executable_before": before, "executable_after": after,
            "capture": file_record(output), "native_receipt": file_record(raw_path),
            "list_exit_code": catalog_run.returncode, "window_exit_code": run.returncode,
            "wrapper_sha256": file_record(Path(__file__))["sha256"],
        }
        proof_path.write_text(json.dumps(receipt, indent=2) + "\n", encoding="utf-8")
        return receipt
    except Exception as error:
        receipt.update({"pass": False, "wrapper_status": "FAIL", "wrapper_error": repr(error)})
        proof_path.write_text(json.dumps(receipt, indent=2) + "\n", encoding="utf-8")
        raise


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--exe", type=Path, required=True)
    parser.add_argument("--out", type=Path, required=True, help="BMP path; .json and .raw.json receipts accompany it")
    parser.add_argument("--allow-dirty", action="store_true", help="Explicit local execution; dirty source remains unqualified for distribution")
    parser.add_argument("--timeout", type=float, default=30)
    args = parser.parse_args()
    receipt = qualify(args.exe, args.out, args.allow_dirty, args.timeout)
    print(json.dumps({"pass": True, "source": receipt["source"], "source_dirty": receipt["source_dirty"],
                      "executable_sha256": receipt["artifact_binding"]["executable_after"]["sha256"],
                      "capture": str(args.out), "physical_cyd": "NOT-RUN"}))


if __name__ == "__main__":
    main()
