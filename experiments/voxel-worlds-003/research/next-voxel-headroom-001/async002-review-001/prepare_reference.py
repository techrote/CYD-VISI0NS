"""Materialize a fresh immutable reference; no shared edits, network or UART."""
import argparse
import hashlib
import io
import json
from pathlib import Path
import subprocess
import zipfile

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[4]
REVISION = "6802b11316588576eb86d6a4c81a35572256b740"
PATHS = ("include", "src/population/stormglass_lmn_m.cpp",
         "src/population/stormglass_lmn/v2m.inc",
         "src/population/stormglass_lmn/stormglass_v2m.h",
         "src/display/pipeline.cpp", "src/app/palette.cpp", "src/population/sine.cpp")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, default=HERE / "reference-6802")
    output = parser.parse_args().output.resolve()
    expected = json.loads((HERE / "review.json").read_text(encoding="utf8"))["immutable_reference_sha256"]
    blob = subprocess.check_output(["git", "archive", "--format=zip", REVISION, *PATHS], cwd=ROOT)
    with zipfile.ZipFile(io.BytesIO(blob)) as archive:
        actual = {name: hashlib.sha256(archive.read(name)).hexdigest()
                  for name in archive.namelist() if not name.endswith("/")}
        if actual != expected:
            raise ValueError("Git reference bytes differ from the frozen review")
        for name in archive.namelist():
            if not (output / name).resolve().is_relative_to(output):
                raise ValueError("Archive path leaves the fresh output")
        output.mkdir(parents=True, exist_ok=False)
        archive.extractall(output)
    print(json.dumps({"status": "PASS", "source": REVISION,
                      "files": len(actual), "output": str(output),
                      "scope": "Immutable native reference bytes only; no target or UART"}, indent=2))


if __name__ == "__main__":
    main()
