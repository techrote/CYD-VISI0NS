# Additive erratum 001

This note supplements the original frozen probe packet. The original
`README.md`, `packet-manifest.json` and `SHA256SUMS.txt` were not changed; their
hashes remain the ones recorded in `packet-manifest-002.json`.

1. In the native timing table, the heading `Three-run range` is a typo. The
   prose and retained logs show seven independent process medians; read the
   column as **Seven-run range**. The table values themselves are unchanged.
2. The pinned R source has two different tree hashes in different domains:
   - Git commit tree: `8bdf009e4a7efb632ff14a937f343f4ddf824f49`.
   - Firmware build-input/source fingerprint: `9b46c1921c5095f39b24d4eac64d9616be8eb378627faf84434e07327aafc185`.

   The second value is recorded in the R firmware manifests and is not the Git
   tree object ID. The single-file `radiance_voxel.cpp` SHA-256 remains
   `c6de33671cfbe9bec42b4f25baa6d526262875c1ff91a27efcca9797b4f13952`.

This correction changes no probe code, generated source, measurements, object,
or original packet checksum. `packet-manifest-002.json` and
`SHA256SUMS-002.txt` add hashes for this erratum while retaining references to
the original manifest and checksum file.
