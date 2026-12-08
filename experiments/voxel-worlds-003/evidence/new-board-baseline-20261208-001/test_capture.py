"""Synthetic-only guard tests; no serial object is constructed."""
from __future__ import annotations

import json
from pathlib import Path
import tempfile
import unittest

import capture as rig


def json_type(value: object) -> str:
    if value is None:
        return "null"
    if type(value) is bool:
        return "boolean"
    if type(value) is int:
        return "integer"
    if type(value) is float:
        return "number"
    if type(value) is str:
        return "string"
    if type(value) is list:
        return "array"
    if type(value) is dict:
        return "object"
    raise TypeError(type(value))


def status_bundle(request_id: int, overrides: dict | None = None) -> dict:
    status = dict(type="status", schema=1, request_id=request_id, **rig.HARDWARE,
                  source=rig.SOURCE_COMMIT[:12], source_dirty=False,
                  build_identity=f"VISIONS_BUILD:{rig.SOURCE_COMMIT[:12]}:clean:{rig.SOURCE_TREE}",
                  ready=True, failure="", touch_ready=True, scene="atlas-biomes", preset=0,
                  model="default", palette=3, seed=1096043586, step=5, x=0.5, y=0.5,
                  horizon_override_row=-1, paused=False, hud=False, arena_capacity=101376,
                  arena_used=101376, strip_bytes=20480, heap_free=120000, heap_min=115000,
                  largest_block=85000, loop_stack_hwm_bytes=4000, worker_stack_hwm_bytes=3000,
                  parallel=True, compute=True, strip_rows=16, transport="window", damage=False,
                  cap_fps=0, prepare_before_wait=True, batch_updates=True, bench_steps=1,
                  dropped_steps=0, clamped_simulation_us=0, input_drops=0, telemetry_drops=0,
                  cpu_ticks=[1, 2, 3, 4])
    status.update(overrides or {})
    return dict(
        status=status,
        touch_status=dict(type="touch_status", request_id=request_id, input_drops=status["input_drops"]),
        resource_status=dict(type="resource_status", request_id=request_id, scene=status["scene"],
                             uart_driver_tx_bytes=0),
        ota_status=dict(type="ota_status", request_id=request_id, source_commit=rig.SOURCE_COMMIT,
                        source_tree_sha256=rig.SOURCE_TREE, image_state=rig.VALID, state_result=0,
                        qualification_reject=False, running_offset=0x190000, selected_offset=0x190000,
                        inactive_offset=0x10000, slot_bytes=rig.SLOT_BYTES),
    )


def timed_fixture() -> tuple[dict, dict, dict]:
    case = rig.plan_cases()[0]
    package = dict(image_sha256=rig.APP_SHA256)
    configured = status_bundle(100)
    configured["status"].update({key: case[key] for key in ("scene", "preset", "palette", "seed")})
    configured["resource_status"]["scene"] = case["scene"]
    begin = dict(type="bench_begin", request_id=101, source=rig.SOURCE_COMMIT[:12], samples=96,
                 warmup=30, simulation="one-fixed-step-per-present", dt=0.016666667,
                 steps_per_present=1,
                 **{key: case[key] for key in ("scene", "preset", "palette", "seed")}, **rig.BENCH_CONTEXT)
    oracle = dict(frame_hash="1234567890abcdef", state_hash="fedcba0987654321")
    sample_fields = dict(steps=1, interval_us=40000, heap_free=110000, largest_block=80000,
                         sim_us=1000, raster_us=12000, compose_us=20, submit_us=100,
                         wait_us=26000, present_us=40000, main_render_us=9000,
                         worker_render_us=10000, join_us=100, service_gap_us=20,
                         service_us=500, compare_us=20, transfer_ownership_us=10,
                         completion_observed_us=10, prepare_us=100, generated_pixels=76800,
                         transmitted_pixels=76800, submissions=15, skipped_tiles=0)
    samples = [dict(type="sample", request_id=101, i=index, **sample_fields) for index in range(96)]
    end = dict(type="bench_end", request_id=101, samples=96, external_commands=0,
               telemetry_drops=0, frame_hash_scope="post-window-software-raster",
               frame_hash=oracle["frame_hash"], state_hash=oracle["state_hash"],
               batch_updates=True, bench_steps=1, steps_per_present=1, app_step_end=126)
    post = status_bundle(101, {"step": 126})
    post["status"].update({key: case[key] for key in ("scene", "preset", "palette", "seed")})
    post["resource_status"]["scene"] = case["scene"]
    return dict(begin=begin, end=end, samples=samples, configured_status=configured, post_status=post), case, oracle


def raw_records() -> list[dict]:
    rows = []
    ticks = 0

    def add(direction: str, data: bytes) -> None:
        nonlocal ticks
        ticks += 1
        rows.append(dict(t_ns=ticks, direction=direction, hex=data.hex()))

    def tx(rid: int, command: str) -> None:
        add("tx", f"@{rid} {command}\n".encode("ascii"))

    def rx(events: list[dict]) -> None:
        add("rx", b"".join((json.dumps(event, separators=(",", ":")) + "\n").encode() for event in events))

    rx_status = lambda rid: [dict(type=kind, request_id=rid) for kind in
                             ("status", "touch_status", "resource_status", "ota_status")]
    tx(93000, "status")
    rx(rx_status(93000))
    for rid in (93001, 93002, 93003):
        tx(rid, "bench 96")
        begin = dict(type="bench_begin", request_id=rid)
        samples = [dict(type="sample", request_id=rid, i=index) for index in range(96)]
        end = dict(type="bench_end", request_id=rid)
        rx([begin, *samples, end, *rx_status(rid)])
    return rows


class CaptureGuards(unittest.TestCase):
    def test_plan_is_three_bounded_fixed_workloads(self):
        cases = rig.plan_cases()
        self.assertEqual(len(cases), 3)
        self.assertEqual(sum(case["samples"] for case in cases), 288)
        commands = [command for command, _ in rig.GLOBAL_COMMANDS]
        self.assertNotIn("model default", commands)
        planned = rig.plan_document(
            {key: "synthetic" for key in ("path", "source_commit", "source_tree_sha256", "image_sha256", "image_bytes")},
            {"outcome": "PASS"}, {"path": "synthetic", "sha256": "0" * 64},
        )["planned_commands"]
        self.assertNotIn("model default", planned)
        self.assertEqual(planned.count("params 0.500000 0.500000"), 1)
        for case in cases:
            self.assertEqual((case["warmup_frames"], case["batch_updates"], case["bench_steps"], case["cap_fps"]),
                             (30, True, 1, 0))
            scene_command, scene_expectation = rig.scene_configuration_commands(case)[0]
            self.assertEqual(scene_command, "scene " + case["scene"])
            self.assertEqual(scene_expectation["model"], "default")
            self.assertEqual(case["model"], "default")

    def test_offline_plan_does_not_construct_link(self):
        package = {key: "synthetic" for key in ("path", "source_commit", "source_tree_sha256", "image_sha256")}
        package["image_bytes"] = rig.APP_BYTES
        installation = {"outcome": "PASS", "self_test_pass": True}
        oracle = {"path": "synthetic", "sha256": "0" * 64}
        link_factory = rig.load_generic_link_class
        try:
            rig.load_generic_link_class = lambda: self.fail("offline planning must not load serial transport")
            document = rig.plan_document(package, installation, oracle)
        finally:
            rig.load_generic_link_class = link_factory
        self.assertEqual(document["cohort_count"], 3)
        self.assertIn("no COM link is constructed", document["scope"])

    def test_live_identity_accepts_only_new_mac_and_valid_source244_slot(self):
        bundle = status_bundle(42)
        rig.validate_bundle(bundle, {"image_sha256": rig.APP_SHA256})
        for mutation in (
            lambda b: b["status"].update(mac="b8:bb:11:82:b2:24"),
            lambda b: b["ota_status"].update(source_tree_sha256="0" * 64),
            lambda b: b["ota_status"].update(image_state=1),
            lambda b: b["status"].update(flash_bytes=2097152),
            lambda b: b["ota_status"].update(running_offset=0x10000),
        ):
            bad = status_bundle(42)
            mutation(bad)
            with self.assertRaises(ValueError):
                rig.validate_bundle(bad, {"image_sha256": rig.APP_SHA256})

    def test_real_new_board_audition_quartet_passes_live_identity_contract(self):
        fixture = rig.load_json(rig.HERE / "status-fixture-001.json")
        rig.validate_bundle(fixture, {"image_sha256": rig.APP_SHA256}, request_id=97000)
        self.assertEqual(fixture["resource_status"]["strip_heap_bytes"], [10240, 10240])
        wrong_model = {key: dict(row) for key, row in fixture.items()}
        wrong_model["status"]["model"] = "float"
        with self.assertRaisesRegex(ValueError, "model"):
            rig.validate_bundle(wrong_model, {"image_sha256": rig.APP_SHA256},
                                expected={"model": "default"}, request_id=97000)

    def test_native_endpoint_key_rejects_bool_and_float_aliases(self):
        row = dict(scene="atlas-biomes", preset=0, palette=3, seed=1096043586, steps=126)
        self.assertEqual(rig.native_record_key(row), ("atlas-biomes", 0, 3, 1096043586, 126))
        for field, value in (("preset", False), ("palette", 3.0), ("steps", 126.0)):
            bad = dict(row)
            bad[field] = value
            with self.assertRaises(ValueError):
                rig.native_record_key(bad)

    def test_duplicate_json_keys_are_rejected(self):
        with self.assertRaisesRegex(ValueError, "duplicate JSON"):
            json.loads('{"type":"status","type":"fake"}', object_pairs_hook=rig._reject_duplicate_pairs)

    def test_prelaunch_snapshot_covers_tools_and_detects_drift(self):
        package = rig.load_package()
        installation = rig.load_install_receipt(package=package)
        native, index, oracle = rig.load_native_manifest(rig.HERE / "native-oracles-002/manifest.json", package)
        self.assertEqual(native["native_executable_sha256"], rig.NATIVE_EXE_SHA256)
        paths = rig._capture_input_paths(package, installation, oracle, index)
        snapshot = rig._snapshot_inputs(paths)
        names = set(snapshot)
        self.assertIn((rig.HERE / "capture.py").relative_to(rig.ROOT).as_posix(), names)
        self.assertIn((rig.HERE / "generate_oracles.py").relative_to(rig.ROOT).as_posix(), names)
        self.assertIn(rig.GENERIC_LINK_SOURCE.relative_to(rig.ROOT).as_posix(), names)
        self.assertIn((rig.HERE / "native-oracles-002/manifest.json").relative_to(rig.ROOT).as_posix(), names)
        rig._assert_frozen_inputs(paths, snapshot, "in the synthetic test")
        changed = dict(snapshot)
        first = next(iter(changed))
        changed[first] = dict(changed[first], sha256="0" * 64)
        with self.assertRaisesRegex(ValueError, "inputs changed"):
            rig._assert_frozen_inputs(paths, changed, "in the synthetic test")

    def test_fixed_window_requires_all_samples_and_native_endpoint_hashes(self):
        cohort, case, oracle = timed_fixture()
        summary = rig.validate_timed(cohort, case, {"image_sha256": rig.APP_SHA256}, oracle)
        self.assertEqual(summary["final_App_step"], 126)
        self.assertEqual(summary["samples"], 96)
        cohort["samples"][17]["i"] = 18
        with self.assertRaises(ValueError):
            rig.validate_timed(cohort, case, {"image_sha256": rig.APP_SHA256}, oracle)

    def test_timed_contract_matches_retained_source244_wire_schema(self):
        fixture = rig.load_json(rig.HERE / "source244-bench-schema-001.json")
        self.assertEqual(fixture["schema"], 1)
        self.assertEqual(fixture["provenance"]["source_commit"], rig.SOURCE_COMMIT)
        self.assertEqual(fixture["provenance"]["source_tree_sha256"], rig.SOURCE_TREE)
        self.assertEqual(fixture["provenance"]["event_source"], rig.SOURCE_COMMIT[:12])
        self.assertEqual(fixture["provenance"]["historical_target_mac"], "b8:bb:11:82:b2:24")
        self.assertIn("Schema-only", fixture["scope"])
        events = fixture["events"]

        begin_contract = dict(type="bench_begin", request_id=1, source=rig.SOURCE_COMMIT[:12],
                              scene="atlas-biomes", preset=0, palette=3, seed=1096043586,
                              samples=96, warmup=30, simulation="one-fixed-step-per-present",
                              dt=0.016666667, steps_per_present=1, **rig.BENCH_CONTEXT)
        self.assertNotIn("paused", begin_contract)
        for field, value in begin_contract.items():
            self.assertIn(field, events["bench_begin"]["keys"], "source244 bench_begin missing " + field)
            self.assertEqual(events["bench_begin"]["types"][field], json_type(value),
                             "source244 bench_begin type differs for " + field)
        self.assertNotIn("paused", events["bench_begin"]["keys"])

        end_contract = dict(type="bench_end", request_id=1, samples=96, external_commands=0,
                            telemetry_drops=0, frame_hash_scope="post-window-software-raster",
                            frame_hash="0" * 16, state_hash="0" * 16, batch_updates=True,
                            bench_steps=1, steps_per_present=1, app_step_end=126)
        for field, value in end_contract.items():
            self.assertIn(field, events["bench_end"]["keys"], "source244 bench_end missing " + field)
            self.assertEqual(events["bench_end"]["types"][field], json_type(value),
                             "source244 bench_end type differs for " + field)

        sample_contract = dict(type="sample", request_id=1, i=0,
                               **{field: 0 for field in rig.SAMPLE_INTEGER_FIELDS})
        for field, value in sample_contract.items():
            self.assertIn(field, events["sample"]["keys"], "source244 sample missing " + field)
            self.assertEqual(events["sample"]["types"][field], json_type(value),
                             "source244 sample type differs for " + field)

    def test_raw_uart_audit_proves_no_tx_inside_window(self):
        with tempfile.TemporaryDirectory(prefix="synthetic-", dir=rig.HERE) as temporary:
            path = Path(temporary) / "uart.jsonl"
            rows = raw_records()
            path.write_text("".join(json.dumps(row) + "\n" for row in rows), encoding="ascii")
            audit = rig.audit_raw_uart(path)
            self.assertEqual(audit["timed_windows"], 3)
            self.assertEqual(audit["tx_during_window"], 0)
            self.assertEqual(audit["samples"], 288)
            timed_rx = next(index for index, row in enumerate(rows)
                            if row["direction"] == "rx" and b'"request_id":93001' in bytes.fromhex(row["hex"]))
            payload = bytes.fromhex(rows[timed_rx]["hex"]).splitlines(keepends=True)
            rows[timed_rx:timed_rx + 1] = [dict(t_ns=rows[timed_rx]["t_ns"], direction="rx",
                                                hex=b"".join(payload[:8]).hex()),
                                           dict(t_ns=rows[timed_rx]["t_ns"] + 1, direction="tx",
                                                hex=b"@93004 status\n".hex()),
                                           dict(t_ns=rows[timed_rx]["t_ns"] + 2, direction="rx",
                                                hex=b"".join(payload[8:]).hex())]
            for ordinal, row in enumerate(rows, 1):
                row["t_ns"] = ordinal
            path.write_text("".join(json.dumps(row) + "\n" for row in rows), encoding="ascii")
            with self.assertRaises(ValueError):
                rig.audit_raw_uart(path)

    def test_capture_path_must_be_fresh_and_local(self):
        with tempfile.TemporaryDirectory(prefix="path-guard-", dir=rig.HERE) as temporary:
            fresh = Path(temporary) / "capture"
            self.assertEqual(rig._output_path(fresh), fresh.resolve())
            fresh.mkdir()
            with self.assertRaises(ValueError):
                rig._output_path(fresh)
            with self.assertRaises(ValueError):
                rig._output_path(Path(tempfile.gettempdir()) / "outside-new-board")


if __name__ == "__main__":
    unittest.main()
