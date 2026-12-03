# Offline SNAPBLOCK2 readback decoder

The new tools/decode_block2_snapshot.py consumes an existing capture directory.
It only reads and writes files. It does not import a serial library, enumerate
ports, reset hardware, flash firmware, or invoke capture.py. Physical capture
remains Luna's operation.

## Decode a retained capture

From experiments/physical-envelope-001:

~~~bash
python tools/decode_block2_snapshot.py \
  evidence/luna-block2-ice-row16 \
  --output evidence/luna-block2-decoded
~~~

For a completed SNAPBLOCK2 ice 17 command this writes:

- ice-block2-t017.rgb565le — the exact 153,600 decoded RGB565 little-endian bytes.
- ice-block2-t017.png — a viewable image converted from those bytes.
- ice-block2-t017.json — source receipt, identity/provenance, command/context,
  FNV-1a, receipt/raw/image SHA-256 values, dimensions, and output names.

The output names always include block2. Existing files are refused, and malformed
captures are rejected before output creation. Canonical SNAP captures belong to
the existing screenshots.py decoder and are intentionally rejected here.

Validation requires a complete receipt, exact requested/completed command
agreement, exactly one SNAPBLOCK2 command, a valid firmware SHA-256 field,
matching serial-rx.bin SHA-256, and identity/provenance lines that agree with the
retained serial stream. The snapshot must identify ice, mercury, or lava; the
requested uint32 tick; 320x240 RGB565; LCD GRAM; and quality=block2. All 240 rows
must occur once in order, with complete 320-pixel hexadecimal payloads. The
PASS result, pixel/row coverage, FNV-1a, and END boundary must agree.

The decoder preserves the original receipt verbatim as a JSON object and
records its original byte hash. It does not independently prove hardware
identity, running firmware identity, or optical display cadence; those remain
the scope of the acquisition and physical qualification procedures.

## Compare the three frame-17 references

After Luna has separately captured and decoded all three scenes:

~~~bash
python - <<'PY'
import hashlib
import json
from pathlib import Path
base = Path("evidence/cyd-24fps-performance-001")
references = json.loads((base / "block2-reference-frame17.json").read_text())
decoded = Path("evidence/luna-block2-decoded")
for item in references["frames"]:
    path = decoded / (item["effect"] + "-block2-t017.rgb565le")
    data = path.read_bytes()
    if len(data) != item["bytes"] or hashlib.sha256(data).hexdigest() != item["sha256"]:
        raise SystemExit("BLOCK2 reference mismatch: " + str(path))
    print(item["effect"], "exact reference match")
PY
~~~

Use separate captures for MATERIALFRAMES timing and LCD readback. The serial
readback workload is not a frame-cadence measurement. Canonical full-quality
SNAP images retain their existing references.

## Validation and benchmark interfaces

The new tests use clearly labeled mathematical synthetic fixtures. They do not
represent material images, controller captures, or physical evidence. Thirteen
tests passed locally, covering positive byte/PNG/hash/provenance recovery,
default and boundary ticks, incomplete receipts, unmatched identities, wrong
modes/scenes, malformed rows, missing/duplicate/out-of-order rows, bad checksums,
duplicate boundaries/results, reported failures, and overwrite refusal.

~~~bash
python -m unittest discover -s tools -p 'test_block2_snapshot_decoder.py' -v
~~~

The optional-mode native benchmark source is
tools/material_block2_bench.cpp. It takes no arguments and writes CSV to stdout.
Build it without sanitizers for timing; correctness has a separate sanitizer
checker:

~~~bash
g++ -std=c++11 -O3 -Wall -Wextra -Werror \
  src/material_*.cpp tools/material_block2_bench.cpp -o /tmp/block2-bench
/tmp/block2-bench > /tmp/block2-native.csv
~~~

It reports full/BLOCK2, 4/8/16-row cohorts, four repetitions, three warmups,
40 measured samples per repetition, preparation/raster/total elapsed host
wall time, separate process CPU time, and frame FNV hashes. It performs no
display or serial operation. These numbers cannot certify the target's
41,667-microsecond p95 completion-interval gate.

## Regenerated host evidence after executor recovery

The current frozen C++ sources at Git head
88478ac234ea2960c75e3eddf5e48aa1267daeb6 regenerated all 72 BLOCK2 frames.
All three frame-17 SHA-256 values matched the previously retained references.
Source hashes, generator-log hash, compiler version, and benchmark recipe are
in [block2-regeneration-receipt.json](block2-regeneration-receipt.json).

The new unsanitized O3 host benchmark retained all 2,880 samples in
[the raw CSV](block2/candidate-88478ac-o3.csv). Median/p95/p99/worst values,
individual repetitions, and the 72 image-hash pairs are in
[block2-evidence.json](block2/block2-evidence.json).

For the 16-row cohort, with 160 measured samples per scene and quality mode:

| Scene | Full raster median, host us | BLOCK2 raster median, host us | Full preparation+raster median, host us | BLOCK2 preparation+raster median, host us |
| --- | ---: | ---: | ---: | ---: |
| Ice | 578.111 | 424.966 | 1104.186 | 933.594 |
| Mercury | 1419.150 | 542.239 | 2001.007 | 1103.115 |
| Lava | 1254.208 | 460.498 | 2370.792 | 1571.034 |

These are elapsed wall times of this x86_64 host process. The CSV also retains
separate process CPU durations and run-to-run noise. There is no display
transfer in this program; these numbers must not be converted into CYD frame
cadence estimates.

The regenerated contact sheet and animated comparisons were visually checked.
Fine ice facets and fractures become coarse; narrow mercury contours lose
continuity; lava edges become stepped. Ice's smaller incremental host saving
after the exact kernel improvements makes its quality tradeoff particularly
questionable. Full quality remains the default and the first physical
qualification priority.

