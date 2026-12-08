from __future__ import annotations

import hashlib
import json
import subprocess
from datetime import datetime, timezone
from pathlib import Path


ROOT = Path(__file__).resolve().parent
SOURCE = Path(
    r"C:\cyd-diviner\_radiance-exact-hotpath-20261208-001\src\population\radiance_voxel.cpp"
)
EXCLUDED = {"packet-manifest.json", "SHA256SUMS.txt"}


def digest(path: Path) -> str:
    h = hashlib.sha256()
    with path.open("rb") as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b""):
            h.update(block)
    return h.hexdigest()


def main() -> None:
    generation = json.loads((ROOT / "generation.json").read_text(encoding="utf-8"))
    files = []
    for path in sorted(p for p in ROOT.rglob("*") if p.is_file() and p.name not in EXCLUDED):
        files.append({
            "path": path.relative_to(ROOT).as_posix(),
            "bytes": path.stat().st_size,
            "sha256": digest(path),
        })
    manifest = {
        "schema": 1,
        "created_utc": datetime.now(timezone.utc).isoformat(),
        "source_commit": generation["source_commit"],
        "source_tree": generation["source_tree"],
        "source_file_sha256": generation["source_file_sha256"],
        "generated_source_sha256": generation["generated_source_sha256"],
        "scope": "offline-only portable reconstruction kernel experiment; no R source edit, target firmware build, hardware, or serial use",
        "files": files,
    }
    manifest_path = ROOT / "packet-manifest.json"
    manifest_path.write_text(json.dumps(manifest, indent=2, sort_keys=True) + "\n", encoding="utf-8")
    checksum_paths = sorted(p for p in ROOT.rglob("*") if p.is_file() and p.name != "SHA256SUMS.txt")
    checksum_text = "".join(
        f"{digest(path)}  {path.relative_to(ROOT).as_posix()}\n"
        for path in checksum_paths
    )
    (ROOT / "SHA256SUMS.txt").write_text(checksum_text, encoding="ascii")
    print(f"Wrote packet manifest for {len(files)} files.")
    print(f"packet-manifest.json SHA-256 {digest(manifest_path)}")
    print(f"SHA256SUMS.txt SHA-256 {digest(ROOT / 'SHA256SUMS.txt')}")


if __name__ == "__main__":
    main()
