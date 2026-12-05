"""Write a stable SHA-256 manifest for the prototype and checked captures."""
from hashlib import sha256
from pathlib import Path


ROOT = Path(__file__).parent
FILES = (
    "README.md",
    "make_contact.py",
    "target-prototype/CMakeLists.txt",
    "target-prototype/abyssal_archive_voxel.h",
    "target-prototype/abyssal_archive_voxel.cpp",
    "target-prototype/capture.cpp",
    "evidence-native-001/native-capture.txt",
    "evidence-native-001/target-compile.txt",
    "evidence-native-001/contact.png",
    "evidence-native-001/preview-preset0.png",
    "evidence-native-001/preview-preset1.png",
    "evidence-native-001/preview-preset2.png",
)


def main() -> None:
    rows = []
    for rel in FILES:
        digest = sha256((ROOT / rel).read_bytes()).hexdigest()
        rows.append(f"{digest}  {rel}")
    (ROOT / "evidence-native-001" / "SHA256SUMS.txt").write_text(
        "\n".join(rows) + "\n", encoding="utf-8"
    )


if __name__ == "__main__":
    main()
