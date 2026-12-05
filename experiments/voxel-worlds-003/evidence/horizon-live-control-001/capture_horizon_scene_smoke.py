"""Exercise horizon commands across every view scene using resident UART only."""
from __future__ import annotations

from datetime import datetime, timezone
import json
from pathlib import Path

from capture_horizon_campaign import Link, check_identity

OUT = Path(__file__).resolve().parent
SCENES = ("voxel", "voxelworld", "tidelock", "squallglass", "canopy", "riftvoxel", "solarflux", "gate")


def checked_status(link: Link, request_id: int, command: str) -> dict:
    bundle = link.status_bundle(request_id, command)
    check_identity(bundle)
    return bundle["status"]


def main() -> None:
    result = {
        "schema": 1,
        "started_utc": datetime.now(timezone.utc).isoformat(),
        "port": "COM28",
        "dtr": False,
        "rts": False,
        "physical_scope": "scene selection and horizon command/status only; no LCD GRAM readback or timing",
        "scenes": [],
        "outcome": "RUNNING",
    }
    link = Link("COM28", OUT / "horizon-scene-smoke-r2-uart.jsonl")
    request_id = 700
    try:
        initial = link.status_bundle(request_id)
        check_identity(initial)
        result["initial_identity"] = initial["ota_status"]
        request_id += 1

        for command in ("hud 0", "cap 30", "pause 1", "horizon 54"):
            checked_status(link, request_id, command)
            request_id += 1

        for name in SCENES:
            horizon = checked_status(link, request_id, "horizon 54")
            request_id += 1
            if horizon.get("horizon_override_row") != 54:
                raise RuntimeError(f"could not set explicit row before selecting {name}: {horizon}")
            selected = checked_status(link, request_id, f"scene {name}")
            request_id += 1
            if selected.get("scene") != name:
                raise RuntimeError(f"scene selection failed for {name}: {selected}")
            if selected.get("horizon_override_row") != 54:
                raise RuntimeError(f"explicit horizon did not persist into {name}: {selected}")
            rows = []
            for command, expected in (("horizon 32", 32), ("horizon 144", 144), ("horizon auto", -1)):
                status = checked_status(link, request_id, command)
                request_id += 1
                if status.get("scene") != name or status.get("horizon_override_row") != expected:
                    raise RuntimeError(f"{command} failed while on {name}: {status}")
                rows.append({"command": command, "row": status["horizon_override_row"]})
            result["scenes"].append({
                "scene": name,
                "explicit_row_persisted_on_select": 54,
                "rows": rows,
                "paused": True,
                "2d_noop_visual_behavior": "native tests only" if name == "gate" else None,
            })

        result["outcome"] = "PASS"
    except Exception as error:
        result["outcome"] = "FAIL"
        result["error"] = f"{type(error).__name__}: {error}"
        raise
    finally:
        # Leave the physical display in the accepted animated Canopy default.
        try:
            for command in ("scene canopy", "horizon auto", "pause 0", "cap 30", "parallel 1", "compute 1", "hud 0"):
                status = checked_status(link, request_id, command)
                request_id += 1
            result["final_status"] = link.status_bundle(request_id)
            check_identity(result["final_status"])
        except Exception as restore_error:
            result["restore_error"] = f"{type(restore_error).__name__}: {restore_error}"
            result["outcome"] = "FAIL"
        link.close()
        result["finished_utc"] = datetime.now(timezone.utc).isoformat()
        (OUT / "horizon-scene-smoke-r2-results.json").write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
    if result["outcome"] != "PASS":
        raise SystemExit(result.get("error", result.get("restore_error", "scene smoke failed")))
    print(json.dumps({"outcome": result["outcome"], "scenes": [row["scene"] for row in result["scenes"]],
                      "final_scene": result["final_status"]["status"].get("scene"),
                      "final_horizon_override_row": result["final_status"]["status"].get("horizon_override_row")}, indent=2))


if __name__ == "__main__":
    main()
