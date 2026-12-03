"""Resolve retained application images after a capture changes checkout or OS.

Historical receipts keep the machine path used during acquisition. Relocation
does not rewrite that evidence: candidate paths are bounded to familiar package
locations and every returned image must match the receipt's SHA-256.
"""
import hashlib
from pathlib import Path, PurePosixPath, PureWindowsPath
import re


def resolve_firmware(capture, receipt, experiment_root=None):
    capture = Path(capture).resolve()
    root = (Path(experiment_root) if experiment_root is not None
            else Path(__file__).resolve().parents[1]).resolve()
    recorded = str(receipt.get('firmware_path', '')).replace('\\', '/')
    expected = str(receipt.get('firmware_sha256', '')).lower()
    if not re.fullmatch(r'[0-9a-f]{64}', expected):
        raise ValueError('source firmware SHA-256 is missing or invalid')
    parts = PurePosixPath(recorded).parts
    if not parts or '..' in parts:
        raise ValueError('source firmware path is missing or contains parent traversal')
    filename = parts[-1]
    candidates = []
    # Rebase the original evidence/package suffix in a relocated checkout.
    if 'evidence' in parts:
        suffix = parts[parts.index('evidence'):]
        candidates.append(root.joinpath(*suffix))
    candidates.extend((capture / filename, capture.parent / filename))
    windows_absolute = PureWindowsPath(recorded).is_absolute()
    native = Path(recorded)
    if not native.is_absolute() and not windows_absolute:
        candidates.extend((capture / native, root / native))
    # Keep support for the acquisition machine and explicit standalone fixtures.
    # On POSIX, a Windows drive path must not become a relative C: directory.
    if native.is_absolute() or (windows_absolute and native.drive):
        candidates.append(native)
    inspected = set()
    for candidate in candidates:
        candidate = candidate.resolve()
        if candidate in inspected:
            continue
        inspected.add(candidate)
        if candidate.is_file():
            digest = hashlib.sha256(candidate.read_bytes()).hexdigest()
            if digest == expected:
                return candidate
    raise ValueError('source firmware image is missing or SHA-256 mismatch in retained package')
