# Third-party notices

Original CYD-VISI0NS code has the status described in [LICENSE_STATUS.md](LICENSE_STATUS.md). The following third-party terms remain attached to their respective components.

| Component | License / notice | Use |
|---|---|---|
| Diviner reference | MIT, copyright 2026 numbpill3d; [retained notice](third_party/notices/Diviner-MIT.txt) | Hardware pin/orientation facts and algorithmic reference; no external font asset copied |
| LovyanGFX 1.2.32 | FreeBSD/BSD-style terms plus upstream component notices; [complete supplied notice](third_party/notices/LovyanGFX-1.2.32.txt) | Target display driver, fetched by pinned build |
| XPT2046_Touchscreen v1.4 | MIT, copyright 2015 Paul Stoffregen; [source-header notice](third_party/notices/XPT2046-v1.4.txt) | Target resistive touch driver, pinned full commit |
| Arduino ESP32 core | LGPL-2.1-or-later as declared by pinned package; [license text](third_party/notices/LGPL-2.1.txt) | Target framework; source available through the exact PlatformIO framework package |
| ESP-IDF components | Component-specific terms, predominantly Apache-2.0; [Apache text](third_party/notices/Apache-2.0.txt) | SDK functions in the pinned Arduino framework; retained source headers identify individual components |

The repository supplies source and reproducible build instructions for its original firmware and wrappers. It does not relicense third-party source, SDK libraries, fonts or assets. Framework and library sources are retrieved from their pinned upstream packages; source redistribution and licensing remain distinct from owner evaluation and target compilation.

For the Foundation mission, no code or assets were imported from USBaudio-ESP32S3, Xenovection, Xenocean, CyberSand or CYD SYNTH VIBEWARE. Their inspected licensing status did not grant a blanket reuse permission. Its portable mathematical implementations, generated lookup values and visual models were written independently.

The independent physical laboratory has a separate [notice](experiments/physical-envelope-001/NOTICE.md)
and [shader-reference provenance](experiments/physical-envelope-001/research/shader-reference/INDEX.md).
In particular, the [CyberSand oil card](experiments/physical-envelope-001/research/shader-reference/cybersand-oil.md)
records the owner-directed shader adaptation and source identifiers. The
Foundation statement above does not reclassify that adaptation or grant reuse
permission for donor code. Check the relevant source and notice per component.
