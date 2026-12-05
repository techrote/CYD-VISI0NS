"""Write stable SHA-256 inventory for all retained horizon-control evidence."""
from hashlib import sha256
from pathlib import Path

ROOT = Path(__file__).resolve().parent
SUMS = ROOT / "SHA256SUMS.txt"
paths = sorted(
    (path for path in ROOT.rglob("*") if path.is_file() and path != SUMS),
    key=lambda path: path.relative_to(ROOT).as_posix(),
)
SUMS.write_text(
    "".join(f"{sha256(path.read_bytes()).hexdigest()}  {path.relative_to(ROOT).as_posix()}\n" for path in paths),
    encoding="ascii",
)
print(f"hashed {len(paths)} files into {SUMS.name}")
