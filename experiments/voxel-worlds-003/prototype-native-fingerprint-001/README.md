# Optional native firmware-input fingerprint

This isolated patch strengthens native oracle provenance. Shared sources are
unchanged by preparing it. It adds no rendering path, pixel storage, target
runtime work or hardware access.

`VISIONS_NATIVE_SOURCE_FINGERPRINT` defaults **OFF**. Default CMake builds keep
the existing `VISIONS_BUILD:<short commit>:<clean|dirty>` identity and add no
new Python lookup or dependency. The existing Windows test lane with
`VISIONS_BUILD_TESTS=ON` already requires Python 3.10. When fingerprinting is
explicitly ON, CMake finds a Python interpreter and
the source-identity target invokes the tiny new helper with `--root`. The
helper derives SHA-256 through the existing `tools/source_tree_fingerprint.py`
allowlist. No operator-supplied hash is accepted. Failed derivation, nonzero
exit, wrong length or invalid hex fails before publishing a generated header.

Opt-in headers add `VISIONS_SOURCE_TREE_SHA256` and
`VISIONS_BUILD_HAS_SOURCE_TREE=1`; `build.h` appends that hash to native identity.
The existing `VISIONS_SERIAL_OTA_EXPERIMENT` condition selects the same full
OTA marker. The input allowlist is unchanged: source, headers, tools and exact
OTA contract paths contribute; generated output and documentation do not.
Native dirty state still covers the whole Git worktree, so its dirty label may
differ from the firmware-input dirty flag even when full input hashes match.

Candidate sources are in `candidate/`, the reviewable change is
[`native-fingerprint.patch`](native-fingerprint.patch), and baseline/candidate
hashes are in [`source-provenance.json`](source-provenance.json). Root has now
applied this candidate to shared source and owns committing/building the next
target package. The patch commands below reproduce it on the matching original
baseline; do not reapply it to an already integrated working copy.

```powershell
git apply --check experiments/voxel-worlds-003/prototype-native-fingerprint-001/native-fingerprint.patch
git apply experiments/voxel-worlds-003/prototype-native-fingerprint-001/native-fingerprint.patch
cmake -S . -B build-batch-fingerprinted -DVISIONS_STORMGLASS_LMN_EXPERIMENT=ON -DVISIONS_NATIVE_SOURCE_FINGERPRINT=ON
cmake --build build-batch-fingerprinted --config Release --target visions
```

On this host `cmake` may need the absolute path from an existing CMake cache.
The probe driver can discover the cached path:

```powershell
python experiments/voxel-worlds-003/prototype-native-fingerprint-001/test_probe.py --output experiments/voxel-worlds-003/prototype-native-fingerprint-001/evidence/probe-NEW
```

The [actual host results](evidence/probe-001/results.json) and
[retained commands](evidence/probe-001/commands.jsonl) pass. A temporary Git
source tree copies the real candidate SourceIdentity script and build header
plus the existing fingerprint implementation. Actual CMake/Visual Studio
configuration, C++ compilation and execution verify:

- OFF emits the legacy marker and no opt-in macro.
- ON emits the derived full tree in the header and executable.
- The OTA condition still includes a derived source-tree value.
- Documentation and generated outputs leave the tree unchanged.
- A changed firmware source input changes the tree and compiled identity.
- Invalid helper output fails the CMake identity target closed.

This is an isolated identity/build test, not full application or CYD
qualification. The target package and full native evaluator still require
normal builds, retained installation/self-test/VALID gates and fresh image-bound
references. Old references keep their original documented identity boundary
and are not retroactively relabelled.
