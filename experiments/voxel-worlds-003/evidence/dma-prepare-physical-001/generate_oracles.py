"""Run the established oracle generator into a fresh, image-bound directory."""
import argparse
from pathlib import Path
import sys
import rig

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--exe',required=True,type=Path)
    p.add_argument('--package',required=True,type=Path)
    p.add_argument('--output',required=True,type=Path)
    args=p.parse_args()
    args.output=args.output.resolve();args.output.mkdir(parents=True,exist_ok=False)
    generator=rig.load('dma_native_generator',rig.OLD/'host-oracles-001/generate.py')
    generator.HERE=args.output
    sys.argv=[str(generator.__file__),'--exe',str(args.exe.resolve()),'--package',str(args.package.resolve())]
    generator.main()
    rig.oracles(args.output/'manifest.json',rig.core.load_package(args.package))

if __name__=='__main__':main()
