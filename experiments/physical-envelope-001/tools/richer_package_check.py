"""Verify immutable richer source archives, image hashes and embedded identity."""
import argparse,hashlib,json,zipfile
from pathlib import Path

def require(value,message):
    if not value: raise ValueError(message)

def verify(directory):
    manifest=json.loads((directory/'build-manifest.json').read_text())
    archive=directory/manifest['source_archive']['file']
    require(hashlib.sha256(archive.read_bytes()).hexdigest()==manifest['source_archive']['sha256'],'source archive hash mismatch')
    digest=hashlib.sha256()
    with zipfile.ZipFile(archive) as stream:
        for record in manifest['source_inputs']:
            data=stream.read(record['path'])
            require(len(data)==record['bytes'],'source length mismatch: '+record['path'])
            require(hashlib.sha256(data).hexdigest()==record['sha256'],'source input hash mismatch: '+record['path'])
            digest.update(record['path'].encode()+b'\0'+data)
    require(digest.hexdigest()==manifest['source_digest'],'source digest mismatch')
    images={}
    for profile,record in manifest['images'].items():
        data=(directory/record['file']).read_bytes()
        require(len(data)==record['bytes'],'image length mismatch')
        require(hashlib.sha256(data).hexdigest()==record['sha256'],'image SHA mismatch')
        require(hashlib.md5(data).hexdigest()==record['md5'],'image MD5 mismatch')
        require(manifest['source_digest'].encode() in data,'image does not embed expected source identity')
        images[profile]=record['sha256']
    return dict(package=str(directory),sources=len(manifest['source_inputs']),source_digest=manifest['source_digest'],images=images,result='PASS')

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('directories',nargs='+',type=Path)
    args=parser.parse_args();print(json.dumps([verify(d) for d in args.directories],indent=2))
