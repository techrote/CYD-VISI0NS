"""Stable hash of CYD firmware inputs plus the relevant OTA package contract."""

from __future__ import annotations

import hashlib
from pathlib import Path
import subprocess

PREFIXES = ("src/", "include/", "tools/")
EXACT_PATHS = {
    "platformio.ini",
    "partitions.csv",
    "experiments/voxel-worlds-003/serial-ota-prototype/README.md",
    "experiments/voxel-worlds-003/serial-ota-prototype/partitions-dual-ota.csv",
    "experiments/voxel-worlds-003/serial-ota-prototype/protocol.py",
    "experiments/voxel-worlds-003/serial-ota-prototype/uploader.py",
    "experiments/voxel-worlds-003/serial-ota-prototype/test_protocol.py",
    "experiments/voxel-worlds-003/serial-ota-prototype/test_uploader.py",
    "experiments/voxel-worlds-003/serial-ota-prototype/test_partition_layout.py",
    "experiments/voxel-worlds-003/serial-ota-prototype/package_candidate.py",
    "experiments/voxel-worlds-003/research/serial-ota-loader.md",
}
STATUS_PATHS = (
    "src", "include", "tools", "platformio.ini", "partitions.csv",
    *sorted(EXACT_PATHS),
)


def source_tree_sha256(root: Path) -> str:
    """Hash relevant tracked and untracked inputs; ignore generated output trees.

    The allowlist intentionally never descends into `.git`, `.pio`, `out`,
    `build*`, `__pycache__`, or evidence/package directories. That keeps the
    fingerprint stable when the image and its manifest are copied into a new
    candidate output folder.
    """
    root = root.resolve()
    raw = subprocess.check_output(
        ["git", "-C", str(root), "ls-files", "-z", "--cached", "--others", "--exclude-standard"]
    )
    names = raw.decode("utf-8", errors="surrogateescape").split("\0")
    selected: list[tuple[str, Path]] = []
    for name in names:
        if not name:
            continue
        normalized = name.replace("\\", "/")
        if normalized.startswith(PREFIXES) or normalized in EXACT_PATHS:
            selected.append((normalized, root / Path(name)))

    digest = hashlib.sha256()
    for normalized, path in sorted(selected, key=lambda entry: entry[0]):
        content = path.read_bytes()
        name_bytes = normalized.encode("utf-8", errors="surrogateescape")
        digest.update(len(name_bytes).to_bytes(4, "little"))
        digest.update(name_bytes)
        digest.update(len(content).to_bytes(8, "little"))
        digest.update(content)
    return digest.hexdigest()


def source_tree_dirty(root: Path) -> bool:
    """Return whether any firmware/OTA source input differs from HEAD.

    Generated binary evidence and other unrelated workspace files are not
    passed as pathspecs and cannot turn an otherwise clean source build dirty.
    """
    root = root.resolve()
    result = subprocess.check_output(
        ["git", "-C", str(root), "status", "--porcelain", "--untracked-files=normal", "--", *STATUS_PATHS],
        text=True,
    )
    return bool(result.strip())
