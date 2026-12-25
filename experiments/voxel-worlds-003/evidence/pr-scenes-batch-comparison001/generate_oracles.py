"""Generate exact candidate-native references before fixed or after ordinary captures."""
from __future__ import annotations

import argparse
import json
from pathlib import Path
import subprocess

from PIL import Image

import batch_compare_rig as rig
import analyze


def requests_for(profile: str, repeats: int, capture_path: Path | None, package: dict, installation: dict) -> tuple[list[tuple], dict]:
    protocol = rig.protocol(profile)
    bindings = {}
    if protocol == "fixed":
        requests = {
            rig.oracle_key(case["scene"], case["preset"], case["palette"], case["seed"], 126 * case["bench_steps"])
            for case in rig.plan(profile, repeats)
        }
        return sorted(requests), bindings

    if capture_path is None:
        raise ValueError("ordinary trace references require a closed capture")
    capture_path = capture_path.resolve()
    data_path = capture_path / "results.json"
    uart_path = capture_path / "uart.jsonl"
    data = json.loads(data_path.read_text(encoding="utf-8"))
    if data.get("profile") != profile:
        raise ValueError("trace capture profile differs from requested ordinary profile")
    if data.get("repeats") != repeats:
        raise ValueError("trace capture repeat count differs from requested oracle plan")
    if data.get("rig_installation") != installation:
        raise ValueError("closed trace capture uses a different retained installation")
    if data.get("raw_uart_sha256") != rig.digest(uart_path):
        raise ValueError("closed trace raw UART hash differs")
    raw = rig.raw_uart(uart_path, "trace")
    cohorts = analyze.structure(data, package, installation, raw)
    requests = {
        rig.oracle_key(
            cohort["begin"]["scene"], cohort["begin"]["preset"], cohort["begin"]["palette"],
            cohort["begin"]["seed"], final_steps,
        )
        for cohort, final_steps in cohorts
    }
    bindings.update(
        capture_results_sha256=rig.digest(data_path),
        capture_uart_sha256=rig.digest(uart_path),
    )
    return sorted(requests), bindings


def marker(package: dict, native_source_dirty: bool) -> str:
    return rig.native_build_marker(package, native_source_dirty)


def generate(exe: Path, package: dict, requests: list[tuple], output: Path, profile: str, plan_profile: str,
             plan_repeats: int, bindings: dict) -> dict:
    tree, dirty = rig.native_helpers.load_fingerprint()
    rig.demand(tree == package["source_tree_sha256"] and dirty is False, "native executable firmware source differs from clean candidate package")
    output = output.resolve()
    rig.demand(output.is_relative_to(rig.HERE), "oracle output must remain beneath the new batch-comparison folder")
    output.mkdir(parents=True, exist_ok=False)
    records = []
    commands = []
    native_source_dirty = None
    native_build_identity = None
    for scene, preset, palette, seed, steps in requests:
        stem = f"{scene}-p{preset}-pal{palette}-s{seed}-f{steps}"
        metadata = []
        for compute in (0, 1):
            ppm = output / f"{stem}-c{compute}.ppm"
            command = [
                str(exe), "render", "--scene", scene, "--preset", str(preset), "--palette", str(palette),
                "--seed", str(seed), "--frames", str(steps), "--x", "0.5", "--y", "0.5",
                "--compute", str(compute), "--out", str(ppm),
            ]
            stdout = subprocess.check_output(command, cwd=rig.ROOT, text=True)
            meta = json.loads(stdout)
            actual_dirty, actual_marker = rig.validate_native_identity(meta, package)
            if native_source_dirty is None:
                native_source_dirty = actual_dirty
                native_build_identity = actual_marker
            else:
                rig.demand(actual_dirty is native_source_dirty and actual_marker == native_build_identity,
                           "native evaluator identity changed across render commands")
            rig.demand(type(meta.get("schema")) is int and meta["schema"] == 1 and
                       meta.get("evidence") == "native-host",
                       "native evaluator evidence/schema marker differs")
            for field, value in dict(
                scene=scene, preset=preset, palette=palette, steps=steps, model="default", compute=bool(compute),
            ).items():
                rig.demand(type(meta.get(field)) is type(value) and meta[field] == value, "native evaluator metadata differs: " + field)
            rig.demand(type(meta.get("seed")) is int and meta["seed"] == seed, "native evaluator seed differs")
            budget = next(row["arena_bytes"] for row in rig.CATALOG["presets"] if row["scene"] == scene)
            rig.demand(type(meta.get("arena_bytes")) is int and 0 < meta["arena_bytes"] <= budget, "native arena exceeds reviewed bound")
            for field in ("frame_hash", "state_hash"):
                rig.demand(type(meta.get(field)) is str and rig.HEX64.fullmatch(meta[field]),
                           "native evaluator has invalid " + field)
            with Image.open(ppm) as image:
                pixels = rig.native_helpers.rgb565(image)
                rig.demand(image.size == (320, 240) and len(pixels) == 153600, "native output is not 320x240 RGB565")
                rig.demand(rig.native_helpers.fnv(pixels) == meta.get("frame_hash"), "native RGB565 reconstruction/hash mismatch")
                if compute:
                    image.save(output / f"{stem}.png")
                    (output / f"{stem}.rgb565le").write_bytes(pixels)
            ppm.unlink()
            metadata.append(meta)
            commands.append(dict(command=command, stdout=meta))
        rig.demand(all(metadata[0].get(field) == metadata[1].get(field) for field in ("seed", "steps", "frame_hash", "state_hash")),
                   "native compute 0/1 state or frame output differs")
        row = {field: metadata[1][field] for field in (
            "scene", "preset", "palette", "seed", "steps", "arena_bytes", "frame_hash", "state_hash"
        )}
        row.update(
            params=[0.5, 0.5], horizon_row=-1, hud=False, compute_modes_match=[0, 1],
            png=f"{stem}.png", rgb565le=f"{stem}.rgb565le",
        )
        for field in ("png", "rgb565le"):
            row[field + "_sha256"] = rig.digest(output / row[field])
        records.append(row)

    rig.demand(rig.native_helpers.load_fingerprint() == (tree, dirty), "firmware inputs changed during native generation")
    commands_path = output / "native-commands.jsonl"
    commands_path.write_text("".join(json.dumps(row, separators=(",", ":")) + "\n" for row in commands), encoding="utf-8")
    manifest = dict(
        scope="NATIVE HOST SOFTWARE ORACLES; no physical FPS/LCD/optical result",
        profile=profile,
        plan_profile=plan_profile,
        plan_repeats=plan_repeats,
        package_source_commit=package["source_commit"],
        package_source_tree_sha256=tree,
        firmware_inputs_dirty=dirty,
        native_source_dirty=native_source_dirty,
        native_build_identity=native_build_identity,
        package_image_sha256=package["image_sha256"],
        native_executable=str(exe.resolve()),
        native_executable_sha256=rig.digest(exe),
        generator_sha256=rig.digest(Path(__file__)),
        native_commands_sha256=rig.digest(commands_path),
        source_lineage_sha256=rig.digest(rig.HERE / "SOURCE-LINEAGE.json"),
        optional_batch_patch_inputs=rig.OPTIONAL_BATCH_PATCH_INPUTS,
        helper_sha256={
            path.resolve().relative_to(rig.ROOT).as_posix(): rig.digest(path)
            for path in (
                Path(rig.__file__), Path(rig.baseline.__file__), Path(rig.core.__file__),
                Path(rig.native_helpers.__file__), rig.ROOT / "tools/source_tree_fingerprint.py",
            )
        },
        native_dirty_note=("Native executable dirty flag is recorded independently: unrelated host-tree changes may set it; "
                           "the full native commit/tree marker and clean target firmware fingerprint must still match."),
        records=records,
        **bindings,
    )
    rig.atomic_json(output / "manifest.json", manifest)
    native, index, record = rig.native_manifest(output / "manifest.json", package)
    rig.demand(native.get("profile") == profile and len(index) == len(requests), "generated native manifest coverage mismatch")
    print(f"PASS: {len(records)} actual-endpoint native references; compute 0/1 parity; no hardware accessed")
    return dict(manifest=native, index=index, record=record)


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--profile", choices=rig.PROFILES, required=True)
    parser.add_argument("--repeats", type=int, default=1)
    parser.add_argument("--exe", type=Path, required=True)
    parser.add_argument("--package", type=Path, required=True)
    parser.add_argument("--install-receipt", type=Path, required=True)
    parser.add_argument("--capture", type=Path)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    rig.plan(args.profile, args.repeats)
    package = rig.load_package(args.package, physical_candidate=True)
    installation = rig.candidate_install(args.install_receipt, package)
    protocol = rig.protocol(args.profile)
    if protocol == "fixed" and args.capture:
        parser.error("fixed native references are generated before the capture")
    if protocol == "trace" and not args.capture:
        parser.error("ordinary trace references are generated after a closed --capture")
    requests, bindings = requests_for(args.profile, args.repeats, args.capture, package, installation)
    rig.demand(bool(requests), "no native endpoint requests")
    generate(args.exe, package, requests, args.output, protocol, args.profile, args.repeats, bindings)


if __name__ == "__main__":
    main()
