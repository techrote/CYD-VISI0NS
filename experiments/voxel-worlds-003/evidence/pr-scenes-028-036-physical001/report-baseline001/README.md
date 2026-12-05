# PR28/30–36 baseline report tools

`report.py` reads the archived `results.json`, UART log, closed strict analysis,
native oracle manifest and native PNGs. It never opens serial or invokes the
hardware. Generated files and reports are restricted to this directory.

The closed fixed-work output is currently available in
[`fixed-report-002/FIXED-RESULTS.md`](fixed-report-002/FIXED-RESULTS.md) and the
[`atlas-fixed-n126`](atlas-fixed-n126/) directory. It is labeled as N1 fixed
work at step 126 and carries the recovered-runner loaded-vs-finally attribution
caveat. Ordinary trace and combined report generation waits for its closed
72-case analysis and actual-endpoint native references.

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

After both campaign analyzers report strict native PASS and the trace oracle
manifest is bound to the closed trace results and UART, run `report.py report`
with those six fixed/trace input paths. It refuses partial captures. See the
final `REPORT.md` for the full command, output table links and scope limits.
