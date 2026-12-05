#!/usr/bin/env python3
"""Select the verified same-pixel stream transport on the mission CYD."""
from __future__ import annotations

import importlib.util
import json
from pathlib import Path
import sys


ROOT = Path(__file__).resolve().parents[6]
HERE = Path(__file__).resolve().parent
TOOL = ROOT / "experiments/voxel-worlds-003/evidence/voxel-scene-29fps-001/capture_scene_matrix.py"
PACKAGE = ROOT / "experiments/voxel-worlds-003/evidence/stormglass-v2-registered-001/ota-app-only"


def load_capture_tool():
    spec = importlib.util.spec_from_file_location("capture_scene_matrix", TOOL)
    if spec is None or spec.loader is None:
        raise RuntimeError(f"cannot load capture helper {TOOL}")
    module = importlib.util.module_from_spec(spec)
    sys.modules[spec.name] = module
    spec.loader.exec_module(module)
    return module


def main() -> int:
    capture = load_capture_tool()
    manifest = json.loads((PACKAGE / "manifest.json").read_text(encoding="utf-8"))
    output = HERE / "selected-runtime-configuration-001"
    output.mkdir(parents=True, exist_ok=False)
    raw_path = output / "uart.jsonl"
    link = None
    record = {"target_mac": capture.TARGET_MAC, "source_tree_sha256": manifest["source_tree_sha256"],
              "selected_transport": "stream", "scene": "stormglass-v2a"}
    try:
        link = capture.Link("COM28", raw_path)
        before = link.status_bundle(1200)
        capture.verify_identity(before, manifest["source_tree_sha256"])
        status = before["status"]
        if status.get("scene") != "stormglass-v2a" or status.get("hud") is not False:
            raise RuntimeError(f"unexpected audition state; no change sent: {status}")
        record["before"] = before

        selected = link.status_bundle(1201, "transport stream")
        capture.verify_identity(selected, manifest["source_tree_sha256"])
        if selected["status"].get("transport") != "stream":
            raise RuntimeError(f"stream selection not acknowledged: {selected['status']}")
        record["selection_ack"] = selected

        final = link.status_bundle(1202)
        capture.verify_identity(final, manifest["source_tree_sha256"])
        if final["status"].get("transport") != "stream" or \
                final["status"].get("scene") != "stormglass-v2a":
            raise RuntimeError(f"final runtime state mismatch: {final['status']}")
        record["final"] = final
        record["outcome"] = "SELECTED_AND_VERIFIED"
    except Exception as error:
        record["outcome"] = "FAILED"
        record["error"] = f"{type(error).__name__}: {error}"
        raise
    finally:
        if link is not None:
            link.close()
        (output / "status.json").write_text(json.dumps(record, indent=2) + "\n", encoding="utf-8")
    print(json.dumps({"outcome": record["outcome"],
                      "scene": record["final"]["status"]["scene"],
                      "transport": record["final"]["status"]["transport"],
                      "mac": record["final"]["status"]["mac"],
                      "ready": record["final"]["status"]["ready"]}, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
