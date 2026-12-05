# PR28/30–36 baseline report tools

`report.py` reads the archived `results.json`, UART log, closed strict analysis,
native oracle manifest and native PNGs. It never opens serial or invokes the
hardware. Generated files and reports are restricted to this directory.

The canonical closed combined baseline report is available at
[`report-002/REPORT.md`](report-002/REPORT.md). It has both fixed N1 and ordinary
accumulator results, 72-row preset detail, phase budgets and peer/source
bindings. Earlier combined outputs are retained in [`report-001`](report-001/).
The closed fixed-only section remains in
[`fixed-report-002/FIXED-RESULTS.md`](fixed-report-002/FIXED-RESULTS.md) and the
[`atlas-fixed-n126`](atlas-fixed-n126/) directory. It is labeled as N1 fixed
work at step 126 and carries the recovered-runner loaded-vs-finally attribution
caveat. Combined fixed and actual ordinary endpoint atlases are in
[`report-002`](report-002/).

Build the fixed-only section:

```powershell
python report.py fixed `
  --capture ..\fixed-072-001 `
  --analysis ..\fixed-analysis001\analysis.json `
  --oracles ..\fixed-oracles-001\manifest.json `
  --output fixed-report-002
```

Build an atlas from a complete 72-image native manifest:

```powershell
python report.py atlas `
  --oracle-manifest ..\fixed-oracles-001\manifest.json `
  --profile fixed `
  --tag "fixed N1, 126 steps" `
  --output atlas-fixed-n126
```

`report.py report` refuses partial captures and verifies independent fixed and
trace peer receipts, actual endpoint oracle binding, and source-freeze receipts.
The complete command and input/output hashes are in the combined report's
`manifest.json`.
