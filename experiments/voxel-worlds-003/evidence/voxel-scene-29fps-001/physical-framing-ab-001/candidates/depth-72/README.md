# Saltglass depth 72 build candidate

Exact nested app-only package emitted by package_candidate.py for an optional max-depth comparison. The compile-time setting changes only the maximum projection depth; default full-quality depth remains 72. Physical install and measurement status are recorded in the parent evidence report.

- Build environment: $(@{schema=1; package_type=full-system-hold; status=HOLD_BUILD_EVIDENCE_ONLY; qualification_fault=False; source_commit=1671aa12eabf3c48362a38bd02579a01575ad5e7; source_dirty=True; source_tree_sha256=ecb014ae275ebe0176319b0b60b49b5ff912b29eabf603a41d056f028416d23f; target_mac=b8:bb:11:82:b2:24; hardware=; build=; partition_table=; installation_images=System.Object[]; files=}.build.environment)
- VISIONS_SALTGLASS_MAX_DEPTH: 72 units, 2-unit step
- Source commit: $(@{schema=1; package_type=resident-serial-ota-app-only; status=HOLD_BUILD_EVIDENCE_ONLY; source_commit=1671aa12eabf3c48362a38bd02579a01575ad5e7; source_dirty=True; source_tree_sha256=ecb014ae275ebe0176319b0b60b49b5ff912b29eabf603a41d056f028416d23f; target_mac=b8:bb:11:82:b2:24; qualification_fault=False; hardware=; ota_slot_bytes=1572864; installation_images=System.Object[]; files=}.source_commit) (dirty development tree)
- Source-tree SHA-256: $(@{schema=1; package_type=resident-serial-ota-app-only; status=HOLD_BUILD_EVIDENCE_ONLY; source_commit=1671aa12eabf3c48362a38bd02579a01575ad5e7; source_dirty=True; source_tree_sha256=ecb014ae275ebe0176319b0b60b49b5ff912b29eabf603a41d056f028416d23f; target_mac=b8:bb:11:82:b2:24; qualification_fault=False; hardware=; ota_slot_bytes=1572864; installation_images=System.Object[]; files=}.source_tree_sha256)
- App SHA-256: $(@{bytes=622736; sha256=bd241542e986a061536fc5541a446bdfeb090b0f6ff38f8967ca34423039987c}.sha256)
- App size: 622736 bytes
- Target: mission classic ESP32 CYD, MAC $(@{schema=1; package_type=resident-serial-ota-app-only; status=HOLD_BUILD_EVIDENCE_ONLY; source_commit=1671aa12eabf3c48362a38bd02579a01575ad5e7; source_dirty=True; source_tree_sha256=ecb014ae275ebe0176319b0b60b49b5ff912b29eabf603a41d056f028416d23f; target_mac=b8:bb:11:82:b2:24; qualification_fault=False; hardware=; ota_slot_bytes=1572864; installation_images=System.Object[]; files=}.target_mac)
- Target clocks: 240 MHz CPU / 40 MHz LCD; O2
- Current disposition: build verified; physical qualification is tracked separately

manifest.json and irmware/firmware.bin are copied byte-for-byte from out/voxel-saltglass-depth72-001/ota-app-only/. The parent full package manifest records the exact build environment and remains under ignored out/.
