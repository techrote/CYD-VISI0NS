"""Print the derived firmware-input SHA-256 for an opt-in native build."""
from pathlib import Path
import argparse
from source_tree_fingerprint import source_tree_sha256

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--root',type=Path,required=True)
    args=parser.parse_args()
    print(source_tree_sha256(args.root.resolve()))

if __name__=='__main__':main()
