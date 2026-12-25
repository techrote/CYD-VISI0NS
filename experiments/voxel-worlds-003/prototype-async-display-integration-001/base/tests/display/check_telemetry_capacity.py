#!/usr/bin/env python3
"""Bound target status/finish payloads from source; this does not operate UART."""
import hashlib
import json
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[2]
MAIN = ROOT / "src/platform/esp32/main.cpp"
TELEMETRY = ROOT / "src/platform/esp32/telemetry.h"
LITERAL = r'"(?:\\.|[^"\\])*"'
CALL = re.compile(r'telemetry\.(?:tryLine|line)\(\s*((?:' + LITERAL + r'\s*)+)')
SPECIFIER = re.compile(r'%(?:\.\d+)?(?:0?\d+)?(?:llu|llx|u|s|f|d)')

def unit_float_bound(token):
    """Finite unit controls include signed zero preserved by App std::clamp."""
    assert token in ('%.5f','%.6f'), 'Unreviewed control precision'
    return '-0.' + '0' * int(token[2])


def formats(source):
    for match in CALL.finditer(source):
        text = "".join(json.loads(part) for part in re.findall(LITERAL, match[1]))
        kind = re.search(r'"type":"([a-z_]+)"', text)
        assert kind, "Every reviewed record must have a literal type"
        yield kind[1], text


def main():
    source, telemetry = MAIN.read_text(encoding="utf-8"), TELEMETRY.read_text(encoding="utf-8")
    registries = [ROOT / "src/population/population.cpp", ROOT / "src/kernel_scenes/registry.cpp"]
    scene_ids = [name for path in registries for name in re.findall(r'^\s*,?\{"([a-z][a-z0-9-]*)",', path.read_text(), re.M)]
    assert scene_ids
    fatal_formats = re.findall(r'\bfail\(\s*((?:' + LITERAL + r'\s*)+)\)', source)
    assert len(fatal_formats) == len(re.findall(r'\bfail\(', source)) - 1, "A dynamic fatal reason needs an explicit bound"
    fatal_reasons = ["".join(json.loads(part) for part in re.findall(LITERAL, text)) for text in fatal_formats]
    fatal_reasons.extend(json.loads(text) for text in re.findall(r'failure_reason\s*=\s*(' + LITERAL + r')', source))
    assert fatal_reasons
    strings = {
        "source": "a" * 40, "source_commit": "a" * 40,
        "source_tree_sha256": "b" * 64, "source_dirty": "false",
        "build_identity": "VISIONS_BUILD:" + "a" * 40 + ":clean:" + "b" * 64,
        # Maximum classic model name in pinned Arduino Esp.cpp; S2/S3 are not
        # part of this board contract. Unknown future strings fail the check.
        "chip": "ESP32-PICO-V3-02", "mac": "ff:ff:ff:ff:ff:ff",
        "scene": max(scene_ids, key=len), "transport": "window",
        "model": max(("default", "q15", "float", "maccormack", "first-order"), key=len),
        "failure": max(fatal_reasons, key=len), "ready": "false",
        # horizon_override_row is -1 or in the validated row range 32..144.
        "horizon_override_row": "144", "image_state": "-2147483648",
        "state_result": "-2147483648", "qualification_reject": "false",
        "simulation": "one-fixed-step-per-present",
        **{key: "false" for key in ("paused", "hud", "parallel", "compute", "damage", "prepare_before_wait", "batch_updates", "touch_ready", "cpu_sampler", "compute_supported")},
    }
    status_source = source[source.index("void status()"):source.index("void pollTouch()")]
    selected = list(formats(status_source))
    # Bound every timed record, with alternative finish types kept separate.
    timed_types = {"bench_begin", "trace_begin", "sample", "bench_end", "trace_end"}
    timed = [(kind, fmt) for kind, fmt in formats(source) if kind in timed_types]
    assert len(timed) == len(timed_types) and {kind for kind, _ in timed} == timed_types
    selected.extend(timed)
    bounds = {}
    for kind, fmt in selected:
        def substitute(match):
            field = re.findall(r'"([a-z_]+)":', fmt[:match.start()])[-1]
            token = match[0]
            if token == "%s":
                return strings[field]
            if token == "%u":
                return str(2**32 - 1)
            if token == "%d":
                return strings[field]
            if token == "%llu":
                return str(2**64 - 1)
            if token == "%016llx":
                return "f" * 16
            if token in ("%.5f", "%.6f") and field in ("x", "y"):
                return unit_float_bound(token)
            raise AssertionError(f"Unbounded format field: {field} {token}")
        text = SPECIFIER.sub(substitute, fmt)
        assert "%" not in text, "Unrecognized conversion"
        json.loads(text)
        assert kind not in bounds, "Duplicate record type requires separate accounting"
        bounds[kind] = {"payload_bytes": len(text.encode()), "ring_bytes": len(text.encode()) + 1,
                        "format_sha256": hashlib.sha256(fmt.encode()).hexdigest()}
    temporary_bytes = int(re.search(r'char text\[(\d+)\]', telemetry)[1])
    ring_bytes = int(re.search(r'kCapacity\s*=\s*(\d+)', telemetry)[1])
    threshold = int(re.search(r'BenchState::Finish\s*&&\s*telemetry.free\(\)\s*>\s*(\d+)', source)[1])
    status_total = sum(bounds[kind]["ring_bytes"] for kind in
                       ("status", "touch_status", "resource_status", "ota_status"))
    finish_cases = {kind: status_total + bounds[kind]["ring_bytes"]
                    for kind in ("bench_end", "trace_end")}
    total = max(finish_cases.values())
    assert all(record["payload_bytes"] < temporary_bytes - 1 for record in bounds.values()), "Formatting buffer can reject a record"
    assert threshold < ring_bytes - 1, "Finish admission must remain reachable"
    assert status_total <= ring_bytes - 1, "Status burst cannot fit an empty ring"
    assert total <= threshold + 1, "Finish admission does not reserve every end/status case"
    sources = [MAIN, TELEMETRY, ROOT / "include/visions/build.h", *registries]
    print(json.dumps({"status": "PASS", "evidence": "source format/capacity bound; no UART execution",
                      "physical": "NOT-RUN", "integer_bounds": "full uint32/uint64 decimal widths",
                      "string_bounds": strings, "records": bounds, "format_buffer_bytes": temporary_bytes,
                      "ring_usable_bytes": ring_bytes - 1, "finish_free_greater_than": threshold,
                      "finish_batch_bytes": total, "minimum_remaining_ring_bytes": threshold + 1 - total,
                      "status_burst_bytes": status_total, "finish_case_bytes": finish_cases,
                      "source_sha256": {str(path.relative_to(ROOT)): hashlib.sha256(path.read_bytes()).hexdigest() for path in sources}}, indent=2))


if __name__ == "__main__":
    main()
