from __future__ import annotations

import hashlib
import json
from datetime import datetime, timezone
from pathlib import Path


ROOT = Path(__file__).resolve().parent


def digest(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main() -> None:
    original_manifest = ROOT / "packet-manifest.json"
    original_checksums = ROOT / "SHA256SUMS.txt"
    errata = ROOT / "README-ERRATA-001.md"
    generator = Path(__file__).resolve()
    original_data = json.loads(original_manifest.read_text(encoding="utf-8"))
    new_manifest = {
        "schema": 1,
        "revision": 2,
        "kind": "additive erratum; original packet preserved",
        "created_utc": datetime.now(timezone.utc).isoformat(),
        "base_manifest_sha256": digest(original_manifest),
        "base_checksums_sha256": digest(original_checksums),
        "base_source_commit": original_data["source_commit"],
        "base_source_tree": original_data["source_tree"],
        "errata_file": {
            "path": errata.name,
            "bytes": errata.stat().st_size,
            "sha256": digest(errata),
        },
        "manifest_generator": {
            "path": generator.name,
            "bytes": generator.stat().st_size,
            "sha256": digest(generator),
        },
        "corrections": [
            "native timing range column is seven independent process runs, not three",
            "Git tree 8bdf009e... differs from firmware-input fingerprint 9b46c192...",
        ],
        "scope": "documentation only; original code, generated source, measurements, binaries, and checksums unchanged",
    }
    manifest_path = ROOT / "packet-manifest-002.json"
    manifest_path.write_text(json.dumps(new_manifest, indent=2, sort_keys=True)+"\n", encoding="utf-8")

    checksum_lines = original_checksums.read_text(encoding="ascii").splitlines()
    additions = [original_checksums, errata, generator, manifest_path]
    for path in additions:
        checksum_lines.append(f"{digest(path)}  {path.name}")
    checksums2 = ROOT / "SHA256SUMS-002.txt"
    checksums2.write_text("\n".join(checksum_lines)+"\n", encoding="ascii")
    print(f"Original manifest preserved: {digest(original_manifest)}")
    print(f"Original checksums preserved: {digest(original_checksums)}")
    print(f"Erratum SHA-256: {digest(errata)}")
    print(f"packet-manifest-002.json SHA-256: {digest(manifest_path)}")
    print(f"SHA256SUMS-002.txt SHA-256: {digest(checksums2)}")


if __name__ == "__main__":
    main()
