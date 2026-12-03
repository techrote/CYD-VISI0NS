"""Archive the exact source inputs that identify the packaged cache candidate."""
import hashlib
import argparse
import json
from pathlib import Path
import zipfile


ROOT = Path(__file__).resolve().parents[1]
EVIDENCE = ROOT / 'evidence'
DEFAULT_CANDIDATE = 'retro-phase-index-cache-001'


def sha256(data):
    return hashlib.sha256(data).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--candidate', default=DEFAULT_CANDIDATE)
    parser.add_argument('--output', type=Path,
                        help='candidate directory under evidence/; defaults to evidence/<candidate>')
    args = parser.parse_args()
    out = (args.output if args.output else EVIDENCE / args.candidate).resolve()
    if EVIDENCE.resolve() not in out.parents:
        raise SystemExit('output must remain inside the experiment evidence directory')
    version = args.candidate.rsplit('-', 1)[-1]
    manifest_path = out / 'build-manifest.json'
    archive_path = out / f'source-inputs-v{version}.zip'
    archive_manifest_path = out / f'source-archive-v{version}.json'
    manifest = json.loads(manifest_path.read_text(encoding='utf-8'))
    if manifest.get('candidate') != args.candidate:
        raise SystemExit('candidate name does not match build manifest')
    records = []
    digest = hashlib.sha256()
    payloads = []
    for relative in manifest['source_digest_inputs']:
        path = ROOT / Path(relative)
        data = path.read_bytes()
        actual = sha256(data)
        expected = manifest['source_sha256'].get(relative)
        if actual != expected:
            raise SystemExit(f'source input differs from package manifest: {relative}')
        digest.update(Path(relative).as_posix().encode() + b'\0' + data)
        records.append({'path': Path(relative).as_posix(), 'bytes': len(data), 'sha256': actual})
        payloads.append((Path(relative).as_posix(), data))
    if digest.hexdigest() != manifest['source_digest']:
        raise SystemExit('combined source digest differs from package manifest')

    with zipfile.ZipFile(archive_path, 'w') as archive:
        for name, data in payloads:
            info = zipfile.ZipInfo(name, date_time=(1980, 1, 1, 0, 0, 0))
            info.compress_type = zipfile.ZIP_DEFLATED
            info.external_attr = 0o100644 << 16
            archive.writestr(info, data)
    result = {
        'candidate': manifest['candidate'],
        'source_digest': manifest['source_digest'],
        'archive': archive_path.name,
        'archive_bytes': archive_path.stat().st_size,
        'archive_sha256': sha256(archive_path.read_bytes()),
        'inputs': records,
    }
    archive_manifest_path.write_text(json.dumps(result, indent=2) + '\n', encoding='utf-8')
    print(json.dumps({k: v for k, v in result.items() if k != 'inputs'}, indent=2))


if __name__ == '__main__':
    main()
